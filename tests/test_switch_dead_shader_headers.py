"""Prove specialized VS programs do not consume the interpreter header."""
from pathlib import Path
import argparse,hashlib,json,re,struct
import moderngl
import numpy as np
ROOT=Path(__file__).resolve().parents[1]
def strip(text):return re.sub(r'/\*.*?\*/|//[^\n]*','',text,flags=re.S)
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--output',type=Path);args=parser.parse_args()
    all_sources=sorted((ROOT/'switch/shaders').glob('pc_spec_vs_*_vsh.glsl'))
    assert all_sources
    digest=hashlib.sha256()
    for source in all_sources:
        data=source.read_bytes();digest.update(source.name.encode()+b'\0'+data)
        text=strip(data.decode())
        text,count=re.subn(r'layout\(std140,binding=0\) uniform VsConstants\{vec4 C\[256\];vec4 P\[4\];\};','',text)
        assert count==1 and not re.search(r'\bP\b',text),(source,'Interpreter data consumed by specialized VS')
    ctx=moderngl.create_standalone_context(require=460)
    dummy=ctx.simple_framebuffer((1,1));dummy.use()
    constants=ctx.buffer(reserve=0x1100);constants.bind_to_uniform_block(0)
    fix=ctx.buffer(bytes(16));fix.bind_to_uniform_block(2)
    rng=np.random.default_rng(0x565348)
    values=rng.random((256,4),dtype='f4')*.25
    values[0]=[0,0,0,1]
    values[64:68]=np.eye(4,dtype='f4')
    payload=values.tobytes()
    checked=0;poisoned=0
    uber_source=ROOT/'switch/shaders/pc_vs_uber_vsh.glsl'
    uber=ctx.program(vertex_shader=uber_source.read_text(),varyings=['gl_Position','out_d0','out_t0','out_fog'])
    def inputs(program):
        buffers=[];description=[]
        for i in range(16):
            name=f'in_v{i}'
            if name not in program:continue
            a=rng.random((3,4),dtype='f4')*.5
            if i==0:a[:,3]=1
            buffers.append(ctx.buffer(a.tobytes()));description.append((buffers[-1],'4f',name))
        return ctx.vertex_array(program,description),buffers
    def result(vao,header):
        constants.write(payload+header+bytes(0x1100-len(payload)-len(header)))
        out=ctx.buffer(reserve=3*13*4);vao.transform(out,mode=moderngl.POINTS,vertices=3)
        value=out.read();out.release();return value
    # Validate representative authored, material-flag, skinned and animated
    # programs. Source contracts above cover every generated specialization.
    for index in (0,25,70,100,103,113,150):
        source=ROOT/f'switch/shaders/pc_spec_vs_{index}_vsh.glsl'
        if not source.exists():continue
        program=ctx.program(vertex_shader=source.read_text(),varyings=['gl_Position','out_d0','out_t0','out_fog'])
        vao,buffers=inputs(program)
        blob_text=re.search(r'for blobs ([\d ]+) \(',source.read_text()).group(1)
        blobs=[int(v) for v in blob_text.split()]
        header=struct.pack('20f',*(blobs+[-1]*(16-len(blobs))+[len(blobs),0,0,0]))
        reference=result(vao,header)
        for mode in range(4):
            poison=(rng.integers(0,2**32,20,dtype='u4').tobytes() if mode<3 else struct.pack('20f',*([-1]*20)))
            assert result(vao,poison)==reference,(index,'Poisoned unused interpreter header changed output')
            poisoned+=1
        # Restore fresh interpreter IDs before running the actual uber shader.
        # It must consume header state; keeping stale data there is not allowed.
        generic_description=[];generic_buffers=[]
        for name in (f'in_v{i}' for i in range(16)):
            if name not in uber:continue
            # Independent generic input is sufficient for the stale-header
            # control, which compares the same VAO with fresh/empty programs.
            b=ctx.buffer(np.full((3,4),.25,dtype='f4').tobytes());generic_buffers.append(b);generic_description.append((b,'4f',name))
        generic_vao=ctx.vertex_array(uber,generic_description)
        actual=result(generic_vao,header);empty=result(generic_vao,struct.pack('20f',*([-1]*20)))
        assert actual!=empty,(index,'Uber fallback did not consume interpreter IDs')
        checked+=1
        generic_vao.release();vao.release();program.release()
        for b in buffers+generic_buffers:b.release()
    assert checked>=5
    result_data={'scope':'Generated-source contract plus actual specialized/uber GLSL vertex execution on host GPU. Does not establish native gain or deko3d acceptance.',
                 'specialized_sources_without_header_reads':len(all_sources),'source_set_sha256':digest.hexdigest(),
                 'gpu_programs':checked,'poisoned_header_cases':poisoned,'specialized_outputs_exact':True,'uber_fallback_requires_fresh_header':True,
                 'renderer':ctx.info['GL_RENDERER']}
    if args.output:args.output.write_text(json.dumps(result_data,indent=2)+'\n')
    print(json.dumps(result_data,indent=2))
if __name__=='__main__':main()
