"""Measure the exit prompt's subpixel movement in a supplied capture.

The ink region is explicit evidence, not an automatic global motion detector.
For the supplied 1920x1088 video it covers the first A on the message line.
"""
from pathlib import Path
import argparse
import hashlib
import json
import os
import sys
import numpy as np
from PIL import Image


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('video',type=Path)
    parser.add_argument('output',type=Path)
    parser.add_argument('--region',nargs=4,type=int,default=[630,508,22,50],metavar=('X','Y','WIDTH','HEIGHT'))
    args=parser.parse_args()
    try:import imageio_ffmpeg
    except ImportError:
        sys.path.insert(0,str(Path(os.environ['LOCALAPPDATA'])/'Codex/menu-editor-qa'))
        import imageio_ffmpeg
    stream=imageio_ffmpeg.read_frames(str(args.video),pix_fmt='rgb24')
    metadata=next(stream);width,height=metadata['size']
    x,y,w,h=args.region
    if x<0 or y<0 or x+w>width or y+h>height:raise ValueError('Ink region is outside the video')
    coordinates=[]
    try:
        for index,data in enumerate(stream):
            image=np.frombuffer(data,np.uint8).reshape(height,width,3)
            gray=image[y:y+h,x:x+w].mean(axis=2)
            mass=np.maximum(0,100-gray)
            if mass.sum()==0:raise ValueError('Ink region contains no dark text')
            coordinates.append(dict(frame=index,x=float((mass*np.arange(w)[None,:]).sum()/mass.sum())+x))
    finally:stream.close()
    positions=np.array([c['x']for c in coordinates])
    # Compare repeated phases, rather than treating background motion as pen motion.
    phases=[float(positions[i::8].mean())for i in range(8)]
    residual=float(np.sqrt(np.mean((positions-np.array(phases)[np.arange(len(positions))%8])**2)))
    result=dict(video=str(args.video.resolve()),sha256=hashlib.sha256(args.video.read_bytes()).hexdigest(),
                metadata=metadata,region=args.region,frames=coordinates,
                horizontalRangePixels=float(positions.max()-positions.min()),
                meanXByEightFramePhase=phases,eightPhaseResidualPixels=residual)
    args.output.write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:result[k]for k in ['horizontalRangePixels','meanXByEightFramePhase','eightPhaseResidualPixels']}))


if __name__=='__main__':main()
