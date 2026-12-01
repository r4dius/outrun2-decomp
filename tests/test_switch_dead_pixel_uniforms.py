"""Prove dead pixel interpreter headers and guarded hot-FFP stage blocks."""
from pathlib import Path
import argparse,hashlib,json,re,struct
import moderngl
import numpy as np
ROOT=Path(__file__).resolve().parents[1]
def strip(text):return re.sub(r'/\*.*?\*/|//[^\n]*','',text,flags=re.S)
def vertex(fragment):
    outputs=re.findall(r'layout\(location=(\d+)\) in (vec4|float) (\w+);',fragment)
    text='#version 460\n'+''.join(f'layout(location={slot}) out {kind} {name};\n' for slot,kind,name in outputs)
    text+='void main(){vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));gl_Position=vec4(p*2.-1.,0.,1.);\n'
    for _,kind,name in outputs:
        value='1.' if kind=='float' else 'vec4(.2,.4,.6,.8)' if name.startswith('in_d') else 'vec4(p,.25,1.)'
        text+=f'{name}={value};\n'
    return text+'}\n'
def reachable(source):
    functions={}
    for m in re.finditer(r'^\w+ (\w+)\([^;]*?\)\{',source,re.M):
        at=m.end();depth=1
        while depth and at<len(source):
            if source[at]=='{':depth+=1
            elif source[at]=='}':depth-=1
            at+=1
        assert depth==0
        functions[m.group(1)]=source[m.end():at-1]
    assert 'main' in functions
    found={'main'};pending=['main']
    while pending:
        body=functions[pending.pop()]
        for name in functions:
            if name not in found and re.search(r'\b'+name+r'\s*\(',body):found.add(name);pending.append(name)
    return '\n'.join(functions[name] for name in sorted(found))
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--output',type=Path);args=parser.parse_args()
    pixel_sources=sorted((ROOT/'switch/shaders').glob('pc_spec_ps*_fsh.glsl'));hot_sources=sorted((ROOT/'switch/shaders').glob('pc_hot_ffp_*_fsh.glsl'))
    assert pixel_sources and len(hot_sources)==6
    digest=hashlib.sha256()
    for source in pixel_sources:
        data=source.read_bytes();digest.update(source.name.encode()+b'\0'+data)
        text=strip(data.decode());text,n=re.subn(r'layout\(std140,binding=1\) uniform PsProgram\{ivec4 program\[4\];ivec4 info;ivec4 stage_kind\[2\];vec4 bump\[8\];vec4 lum\[2\];\};','',text)
        assert n==1 and not re.search(r'\b(?:program|info)\b',text),source
    for source in hot_sources:
        text=reachable(strip(source.read_text()))
        assert not re.search(r'\b(?:op|arg|misc|konst|tfactor|flags)\b',text),source
    ctx=moderngl.create_standalone_context(require=460);w,h=37,23;rng=np.random.default_rng(0x505348)
    output=ctx.texture((w,h),4,dtype='f4');fbo=ctx.framebuffer([output]);fbo.use();ctx.viewport=(0,0,w,h)
    textures=[]
    for slot in range(6):
        tex=ctx.texture((8,8),4,rng.integers(0,256,8*8*4,dtype='u1').tobytes(),dtype='f1');tex.filter=(moderngl.LINEAR,moderngl.LINEAR);tex.use(slot);textures.append(tex)
    for slot in range(6,12):
        tex=ctx.texture_cube((4,4),4,rng.integers(0,256,4*4*4*6,dtype='u1').tobytes(),dtype='f1');tex.filter=(moderngl.LINEAR,moderngl.LINEAR);tex.use(slot);textures.append(tex)
    constants=ctx.buffer((rng.random((8,4),dtype='f4')*.25).tobytes()+bytes(128));constants.bind_to_uniform_block(0)
    stage=ctx.buffer(reserve=512);stage.bind_to_uniform_block(1)
    fixed=ctx.buffer(struct.pack('12f',.1,.2,.3,2.,0.,0.,.1,1.,0.,0.,8.,0.));fixed.bind_to_uniform_block(2)
    def image(vao,bytes_):
        stage.write(bytes_+bytes(512-len(bytes_)));vao.render(vertices=3);return fbo.read(components=4,dtype='f4',alignment=1)
    hot_cases=0
    for source in hot_sources:
        text=source.read_text();program=ctx.program(vertex_shader=vertex(text),fragment_shader=text);vao=ctx.vertex_array(program,[])
        reference=image(vao,bytes(288))
        for _ in range(4):
            poison=rng.integers(0,2**32,72,dtype='u4').tobytes();assert image(vao,poison)==reference,source;hot_cases+=1
        vao.release();program.release()
    ps_cases=generic_controls=tail_controls=0
    selected=[]
    for kind in ('ps11','ps14'):
        candidates=[p for p in pixel_sources if re.fullmatch(f'pc_spec_{kind}_[0-9]+_fsh.glsl',p.name)]
        selected.extend((kind,p) for p in sorted(candidates,key=lambda p:int(p.name.split('_')[3]))[:3])
    for kind,source in selected:
        text=source.read_text();program=ctx.program(vertex_shader=vertex(text),fragment_shader=text);vao=ctx.vertex_array(program,[])
        blobs=list(map(int,re.search(r'for blobs ([\d ]+) \(',text).group(1).split()))
        header=struct.pack('20i',*(blobs+[-1]*(16-len(blobs))+[len(blobs),0,0,0]))
        tail=bytes(32)+(rng.random((8,4),dtype='f4')*.1).tobytes()+np.full((2,4),.25,dtype='f4').tobytes()
        reference=image(vao,header+tail)
        live_tail=struct.pack('8i',1,1,1,1,1,1,1,1)+tail[32:]
        if image(vao,header+live_tail)!=reference:tail_controls+=1
        for _ in range(4):
            poison=rng.integers(0,2**32,20,dtype='u4').tobytes()
            assert image(vao,poison+tail)==reference,source;ps_cases+=1
        # The corresponding actual interpreter is a negative control: stale
        # program IDs are observable, so its header must always be refreshed.
        generic=(ROOT/f'switch/shaders/pc_{kind}_uber_fsh.glsl').read_text()
        gp=ctx.program(vertex_shader=vertex(generic),fragment_shader=generic);gv=ctx.vertex_array(gp,[])
        fresh=image(gv,header+tail);empty=image(gv,struct.pack('20i',*([-1]*20))+tail)
        assert fresh!=empty,(source,'Interpreter did not consume header')
        generic_controls+=1;gv.release();gp.release();vao.release();program.release()
    assert ps_cases>=12 and generic_controls>=3 and tail_controls>0
    result={'scope':'Reachable source contracts and actual fragment GLSL execution on host GPU. No native cost or rendering acceptance inferred.',
            'specialized_pixel_sources':len(pixel_sources),'pixel_source_set_sha256':digest.hexdigest(),'hot_ffp_sources':len(hot_sources),
            'hot_ffp_poisoned_block_cases':hot_cases,'pixel_poisoned_header_cases':ps_cases,'uber_header_controls':generic_controls,
            'live_sampling_tail_controls':tail_controls,
            'unused_data_outputs_exact':True,'renderer':ctx.info['GL_RENDERER']}
    if args.output:args.output.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(result,indent=2))
if __name__=='__main__':main()
