"""Validate the zero-alpha identity against the actual generic Switch FFP GLSL.

This checks host GPU color results, not Switch performance or native execution.
"""
from pathlib import Path
import argparse,hashlib,json,struct
import moderngl
import numpy as np
ROOT=Path(__file__).resolve().parents[1]
VERTEX='''#version 460
layout(location=0) out vec4 in_d0;
layout(location=1) out vec4 in_d1;
layout(location=2) out vec4 in_t0;
layout(location=3) out vec4 in_t1;
layout(location=4) out vec4 in_t2;
layout(location=5) out vec4 in_t3;
layout(location=6) out float in_fog;
uniform vec4 diffuse;
void main(){vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));
gl_Position=vec4(p*2.-1.,0.,1.);in_d0=diffuse;in_d1=vec4(0.);
in_t0=vec4(p,0.,1.);in_t1=in_t2=in_t3=in_t0;in_fog=1.;}
'''
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--output',type=Path);args=parser.parse_args()
    ctx=moderngl.create_standalone_context(require=460);source=ROOT/'switch/shaders/pc_ffp_fsh.glsl'
    program=ctx.program(vertex_shader=VERTEX,fragment_shader=source.read_text());vao=ctx.vertex_array(program,[])
    w,h=83,61;rng=np.random.default_rng(0x2dff00)
    tex=ctx.texture((w,h),4,dtype='f1');tex.filter=(moderngl.LINEAR,moderngl.LINEAR);tex.repeat_x=tex.repeat_y=False;tex.use(0)
    target=ctx.texture((w,h),4,dtype='f1');fbo=ctx.framebuffer([target]);fbo.use();ctx.viewport=(0,0,w,h)
    ctx.enable(moderngl.BLEND);ctx.blend_equation=moderngl.FUNC_ADD
    stage_ubo=ctx.buffer(reserve=288);stage_ubo.bind_to_uniform_block(1)
    fixed_ubo=ctx.buffer(reserve=48);fixed_ubo.bind_to_uniform_block(2)
    pixels=cases=0
    for order in range(2):
        op=np.zeros((4,4),dtype='i4');arg=op.copy();misc=op.copy()
        op[0]=[4,2 if order else 0,0 if order else 2,4];op[1,0]=1
        arg[0,:2]=[2 if order else 0,0 if order else 2];misc[0]=[0,0,1,0]
        stage_ubo.write(op.tobytes()+arg.tobytes()+misc.tobytes()+bytes(64)+struct.pack('4f',1,1,1,1)+bytes(16))
        for destination in (moderngl.ONE,moderngl.ONE_MINUS_SRC_ALPHA):
            ctx.blend_func=(moderngl.SRC_ALPHA,destination,moderngl.SRC_ALPHA,destination)
            for pattern in range(4):
                texture=rng.integers(0,256,(h,w,4),dtype='u1')
                if pattern==0:texture[:]=255
                elif pattern==1:texture[:]=0
                elif pattern==2:texture[...,3]=0
                tex.write(texture.tobytes())
                original=rng.integers(0,256,(h,w,4),dtype='u1')
                rgb=rng.random(3);program['diffuse'].value=(*map(float,rgb),0.0)
                for function in range(1,9):
                    for reference in (0,128,255):
                        fixed_ubo.write(struct.pack('12f',*([0.0]*8),1,float(reference),float(function),0))
                        target.write(original.tobytes());vao.render(vertices=3)
                        result=np.frombuffer(fbo.read(components=4,alignment=1),dtype='u1').reshape(h,w,4)
                        assert np.array_equal(result,original),(order,destination,pattern,function,reference)
                        pixels+=w*h;cases+=1
    # An occlusion counter can still observe a color-identity draw. The
    # runtime must keep the original draw while such a query is active.
    fixed_ubo.write(struct.pack('12f',*([0.0]*8),0,0,8,0));program['diffuse'].value=(1,1,1,0)
    query=ctx.query(samples=True)
    with query:vao.render(vertices=3)
    assert query.samples>0,'Transparent draw unexpectedly invisible to sample counter'
    observed_samples=query.samples
    multisample_cases=0
    for samples in (2,4):
        color=ctx.renderbuffer((w,h),4,samples=samples,dtype='f1');ms=ctx.framebuffer([color])
        for destination in (moderngl.ONE,moderngl.ONE_MINUS_SRC_ALPHA):
            ctx.blend_func=(moderngl.SRC_ALPHA,destination,moderngl.SRC_ALPHA,destination)
            ms.use();ms.clear(.2,.4,.6,.8);ctx.copy_framebuffer(fbo,ms)
            before=fbo.read(components=4,alignment=1)
            ms.use();vao.render(vertices=3);ctx.copy_framebuffer(fbo,ms)
            assert fbo.read(components=4,alignment=1)==before,('MSAA',samples,destination)
            multisample_cases+=1
        ms.release();color.release()
    fbo.use()
    # A control draw with nonzero alpha must change the target; this also
    # verifies that the raster/texture/blend pipeline actually ran above.
    fixed_ubo.write(struct.pack('12f',*([0.0]*8),0,0,8,0));program['diffuse'].value=(1,1,1,.5)
    tex.write(bytes([255])*(w*h*4));target.write(bytes(w*h*4));vao.render(vertices=3)
    assert any(fbo.read(components=4,alignment=1)),'Control draw produced no pixels'
    result={'scope':'Actual generic Switch FFP GLSL on host OpenGL; no native execution or cost inference.',
            'renderer':ctx.info['GL_RENDERER'],'identity_cases':cases,'identity_pixels':pixels,
            'destination_rgba_exact':True,'nonzero_alpha_control_changes_target':True,
            'multisample_identity_cases':multisample_cases,'transparent_draw_occlusion_samples':observed_samples,
            'shader':{'path':str(source),'sha256':hashlib.sha256(source.read_bytes()).hexdigest()}}
    if args.output:args.output.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(result,indent=2))
if __name__=='__main__':main()
