"""Capture the welcome screen's exit dialog with explicit font selection.

Use before/after folders inside the current menu workshop diagnostic campaign.
The fixed Windows executable is serialized and options/saves are restored.
"""
from pathlib import Path
import argparse
import hashlib
import json
import os
import re
import subprocess
import capture_font_menus as menus


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('output',type=Path)
    parser.add_argument('--font',choices=['experimental','original','default'],default='experimental')
    parser.add_argument('--install-build',action='store_true')
    args=parser.parse_args();output=args.output.resolve()
    if output.exists():raise RuntimeError('Retire the previous generated capture before replacing it')
    with menus.capture.capture_lock():
        if args.install_build:menus.capture.install_stable_executable()
        output.mkdir(parents=True)
        env={k:v for k,v in os.environ.items()if not k.startswith('OR2_')}
        actions=menus.START[:3]+[(300,'B')]
        env.update(OR2_HOST_SCRIPT=','.join(f'{t}-{t+2}:{key}'for t,key in actions),
                   OR2_HOST_FRAMES='512',OR2_HOST_FIXEDCLOCK='1',
                   OR2_WINDOWS_HIDDEN='1',OR2_MUTE='1',
                   OR2_D3D11_SCREENSHOT_DIR=str(output),
                   OR2_D3D11_SCREENSHOT_FROM='480',OR2_D3D11_SCREENSHOT_TO='495',
                   OR2_D3D11_SCREENSHOT_EVERY='1',OR2_WINDOWS_SIZE='1920x1080')
        if args.font=='experimental':env['OR2_HOST_CUSTOM_MENU_FONT']='1'
        if args.font=='original':env['OR2_HOST_ORIGINAL_MENU_FONT']='1'
        with menus.unchanged_runtime():
            with (output/'runtime.log').open('wb')as log:
                result=subprocess.run([str(menus.capture.STABLE_EXE)],cwd=menus.capture.STABLE_HOME,
                                      env=env,stdout=log,stderr=log,timeout=60)
        report=(output/'runtime.log').read_text(errors='replace')
        if result.returncode and not ('runtime rc=0' in report and re.search(r'Windows renderer frames=\d+ failed=0',report)):
            raise RuntimeError('Exit dialog capture failed')
        images=sorted(output.glob('frame-*.jpg'))
        if len(images)!=16:raise RuntimeError('Expected 16 consecutive dialog frames')
        (output/'manifest.json').write_text(json.dumps(dict(font=args.font,
            executableSha256=hashlib.sha256(menus.capture.STABLE_EXE.read_bytes()).hexdigest(),
            actions=actions,images=[dict(file=p.name,sha256=hashlib.sha256(p.read_bytes()).hexdigest())for p in images]),indent=2)+'\n',encoding='utf-8')
        print(output)


if __name__=='__main__':main()
