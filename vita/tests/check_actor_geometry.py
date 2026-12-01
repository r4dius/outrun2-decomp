#!/usr/bin/env python3
"""Compare oriented PSP triangles with the independently read prepared PMT buffers.

Checks vertex welding / strip stitching, every morph stream, texture assignment
and material diffuse colour. Also measures BC texture error against PSP pixels.
"""
from pathlib import Path
from collections import Counter
from io import BytesIO
import argparse, json, struct, sys, zlib
from PIL import Image, ImageChops, ImageStat
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from psp_actor_pack import Pmt, ge_draws, vertices, words, raw, texture_decode

def triangles(indices, fetch):
    for j in range(len(indices)-2):
        a,b,c=indices[j:j+3]
        if j&1:a,b=b,a
        a,b,c=fetch(a),fetch(b),fetch(c)
        if a==b or b==c or a==c:continue
        yield min((a,b,c),(b,c,a),(c,a,b))

def compare(source,target,aliases=None):
    p=Pmt(raw(source));p.h2=0 if not p.h3 else p.h2
    table=[p.w(p.objects_n*56+i*4) for i in range(p.textures_n)];textures={v:i for i,v in enumerate(table)}
    b=raw(target);oc,tc,ss,vs=words(b,0,4);s=b[16:16+ss];v=b[16+ss:];count=0
    if aliases is None:aliases=list(range(p.objects_n))
    assert oc==len(aliases)
    for oi,original in enumerate(aliases):
        o=p.objects[original];q=words(s,24+oi*60,15);h=words(s,q[5],13)
        for mesh_index,mesh in enumerate(p.meshes(o)):
            for pas in range(2):
                expected=Counter();actual=Counter()
                if mesh[pas] and not mesh[2+pas]&2:
                    for n,primitive,st in ge_draws(p,mesh[2+pas]&~1,pas):
                        if n<3:continue
                        assert primitive==4
                        layout,streams=vertices(p,st,n);stride=layout[1]
                        tex=st.get('texture');textured=bool(st.get(0x1e,1))
                        ti=p.textures_n if tex=='environment' and textured else textures[tex] if textured and tex is not None else 0xffffffff
                        dm=st.get(0x56,0x7f7f7f);alpha=st.get(0x58,255)&255
                        colour=struct.pack('<4f',(dm&255)/127.,((dm>>8)&255)/127.,((dm>>16)&255)/127.,alpha/255.)
                        def fetch(i):return b''.join(stream[i*stride:(i+1)*stride] for stream in streams)
                        additive=tex=='environment' and textured
                        blend=(0x1400 if st.get(0xdf,0x32)==0xa2 else 0x5400)|(0x80000000 if additive else 0)
                        for triangle in triangles(list(range(n)),fetch):expected[(layout,ti,colour,blend,triangle)]+=1
                first,nprim=words(s,q[8]+mesh_index*8,2)
                for pi in range(first,first+nprim):
                    gi,fd0,fd1,nd0,nd1=words(s,q[9]+pi*20,5);fd,nd=(fd1,nd1) if pas else (fd0,nd0)
                    group=words(s,q[12]+gi*44,11);frames,stride=group[0],group[9];layout=(group[8],stride,frames)
                    vb=[words(s,words(s,q[2]+gi*16+fi*4)+4) for fi in range(frames)]
                    ib=words(s,words(s,q[1]+gi*4)+4)
                    for di in range(fd,fd+nd):
                        base,mi,ri,nr=words(s,q[10]+di*32,4);assert nr==1
                        typ,start,n,polys=words(s,q[11]+ri*16,4);assert typ==6
                        indices=struct.unpack_from('<%dH'%(n+2),s,ib+start*2)
                        mat=q[13]+mi*88;ci=words(s,mat);ti=words(s,mat+24);colour=s[q[14]+ci*72:q[14]+ci*72+16]
                        def fetch(i):return b''.join(v[off+(base+i)*stride:off+(base+i+1)*stride] for off in vb)
                        blend=words(s,mat+4)&0x8000ff00
                        for triangle in triangles(indices,fetch):actual[(layout,ti,colour,blend,triangle)]+=1
                assert expected==actual, (target.name,oi,mesh_index,pas,sum(expected.values()),sum(actual.values()),len(expected-actual),len(actual-expected))
                count+=sum(actual.values())
    tr=24+oc*60+4*(tc+1)+12;errors=[]
    for i,lst in enumerate(table):
        w,h,pixels,fmt,swz=texture_decode(p,lst)
        off=words(s,tr+i*20+4);size=128+words(s,tr+i*20+16)
        decoded=Image.open(BytesIO(v[off:off+size])).convert('RGBA');assert decoded.size==(w,h)
        diff=ImageChops.difference(Image.frombytes('RGBA',(w,h),pixels),decoded)
        stat=ImageStat.Stat(diff);errors.append(dict(mean=stat.mean,extrema=stat.extrema))
    return count,errors

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('psp',type=Path);ap.add_argument('pack',type=Path);ap.add_argument('report',type=Path);args=ap.parse_args()
    source={p.relative_to(args.psp).as_posix().lower():p for p in args.psp.rglob('*.sz')}
    report=json.loads((args.pack/'report.json').read_text());total=0;errors=[]
    for name in report['files']:
        aliases=[1,0,0,0,2,2,2,2,3,3,3,3,3] if name=='driver/obj_driver_rival_pmt.sz' else None
        n,e=compare(source[name],args.pack/name,aliases);total+=n;errors+=e
    result=dict(models=len(report['files']),oriented_triangles_checked=total,textures_checked=len(errors),
                compression_mean_absolute_channel_error=[sum(e['mean'][c] for e in errors)/len(errors) for c in range(4)],
                maximum_texture_mean_absolute_channel_error=[max(e['mean'][c] for e in errors) for c in range(4)],
                maximum_alpha_error=max(e['extrema'][3][1] for e in errors),
                geometry='Same nondegenerate oriented triangles, UVs, normals, weights, morph streams, texture IDs, diffuse colours and PSP blend factors; additive reflection enable retained inside opaque lists; opaque draw order may differ; alpha order retained within each vertex group')
    args.report.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result))
if __name__=='__main__':main()
