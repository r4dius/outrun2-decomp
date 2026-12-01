"""Execute the generated Switch SMAA/CMAA2 pipelines on an OpenGL 4.6 GPU.

Requires numpy, moderngl and glcontext. This validates host integration and
resource reuse; it does not establish Switch performance or visual superiority.
"""
from pathlib import Path
import argparse
import json
import re
import struct
import moderngl
import numpy as np

ROOT=Path(__file__).resolve().parents[1]
VERTEX="""#version 460
void main(){vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));gl_Position=vec4(p*2.0-1.0,0.0,1.0);}
"""


def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--output',type=Path);args=parser.parse_args()
    ctx=moderngl.create_standalone_context(require=460)
    def source(name):
        text=(ROOT/'switch/shaders'/name).read_text()
        return re.sub(r'/\*.*?\*/|//[^\n]*','',text,flags=re.S)
    graphics={}
    for key,name in [('edge','smaa_edge_fsh.glsl'),('weights','smaa_weights_fsh.glsl'),('blend','smaa_blend_fsh.glsl'),('copy','post_aa_copy_fsh.glsl')]:
        program=ctx.program(vertex_shader=VERTEX,fragment_shader=source(name));graphics[key]=ctx.vertex_array(program,[])
    compute={key:ctx.compute_shader(source(f'cmaa_{key}_csh.glsl')) for key in ('edge','args','shapes','apply')}
    def lookup(name,w,h,components):
        text=(ROOT/'switch/shaders/third_party'/name).read_text().split('Bytes[] = {',1)[1].split('}',1)[0]
        data=bytes(int(x,16) for x in re.findall(r'0x([0-9a-fA-F]{2})',text))
        assert len(data)==w*h*components
        texture=ctx.texture((w,h),components,data,dtype='f1');texture.filter=(moderngl.LINEAR,moderngl.LINEAR)
        texture.repeat_x=texture.repeat_y=False;return texture
    area=lookup('AreaTex.h',160,560,2);search=lookup('SearchTex.h',64,16,1)
    rng=np.random.default_rng(0xcaa2)
    results={};changed={'smaa':0,'cmaa2':0};total=0
    for w,h in ((64,48),(37,23),(1,1),(83,61)):
        texture=ctx.texture((w,h),4,dtype='f1');texture.filter=(moderngl.LINEAR,moderngl.LINEAR);texture.repeat_x=texture.repeat_y=False
        edge=ctx.texture((w,h),2,dtype='f1');weight=ctx.texture((w,h),4,dtype='f1')
        for t in (edge,weight):t.filter=(moderngl.LINEAR,moderngl.LINEAR);t.repeat_x=t.repeat_y=False
        edge_fbo=ctx.framebuffer([edge]);weight_fbo=ctx.framebuffer([weight])
        ce=ctx.texture(((w+1)//2,h),1,dtype='u1');heads=ctx.texture(((w+1)//2,(h+1)//2),1,dtype='u4')
        capacity=((w+27)//28*28)*((h+27)//28*28)
        buffers={2:ctx.buffer(reserve=capacity*4),3:ctx.buffer(reserve=((w+1)//2)*((h+1)//2)*4),4:ctx.buffer(reserve=capacity*8),6:ctx.buffer(bytes(64)),7:ctx.buffer(bytes(16))}
        def draw_graphics(key,fbo,ow,oh):
            fbo.use();ctx.viewport=(0,0,ow,oh)
            uniform=ctx.buffer(struct.pack('8f',1/w,1/h,w,h,0,0,ow,oh));uniform.bind_to_uniform_block(0)
            graphics[key].render(vertices=3);ctx.memory_barrier();uniform.release()
        def run(kind,pixels,ow,oh):
            texture.write(pixels.tobytes());texture.use(0)
            output=ctx.texture((ow,oh),4,dtype='f1');fbo=ctx.framebuffer([output])
            if kind=='smaa':
                edge.use(1);area.use(2);search.use(3);weight.use(4)
                edge_fbo.clear();draw_graphics('edge',edge_fbo,w,h)
                draw_graphics('weights',weight_fbo,w,h)
                draw_graphics('blend',fbo,ow,oh)
            else:
                ce.bind_to_image(1,read=True,write=True);heads.bind_to_image(5,read=True,write=True)
                texture.bind_to_image(0,read=True,write=True)
                for slot,buffer in buffers.items():buffer.bind_to_storage_buffer(slot)
                buffers[6].write(struct.pack('13I',capacity,buffers[3].size//4,capacity,*([0]*10)));ctx.memory_barrier()
                compute['edge'].run((w+27)//28,(h+27)//28,1);ctx.memory_barrier()
                compute['args'].run(2,1,1);ctx.memory_barrier()
                compute['shapes'].run_indirect(buffers[7]);ctx.memory_barrier()
                compute['args'].run(1,2,1);ctx.memory_barrier()
                compute['apply'].run_indirect(buffers[7]);ctx.memory_barrier()
                overflow=struct.unpack_from('I',buffers[6].read(),52)[0]
                assert overflow==0,('CMAA2 list overflow',w,h,overflow)
                draw_graphics('copy',fbo,ow,oh)
            result=np.frombuffer(fbo.read(components=4,alignment=1),dtype='u1').reshape(oh,ow,4).copy()
            fbo.release();output.release();return result
        yy,xx=np.mgrid[:h,:w]
        for pattern in range(8):
            pixels=np.empty((h,w,4),dtype='u1');pixels[...,3]=255
            if pattern in (0,6):pixels[...,:3]=[51,102,178]
            elif pattern==1:pixels[...,:3]=(((xx+2*yy)%17<7)*255)[...,None]
            elif pattern==2:pixels[...,:3]=np.stack(((xx%2)*255,(yy%2)*255,((xx+yy)%2)*255),axis=-1)
            elif pattern==3:pixels[...,:3]=rng.integers(0,256,(h,w,3),dtype='u1')
            elif pattern==4:pixels[...,:3]=0
            elif pattern==5:pixels[...,:3]=255
            else:pixels[...,:3]=np.where((xx>yy)[...,None],[255,0,0],[0,0,255])
            for kind in ('smaa','cmaa2'):
                actual=run(kind,pixels,w,h)
                assert np.all(actual[...,3]==255),(kind,'alpha')
                if pattern in (0,4,5,6):
                    assert np.max(np.abs(actual.astype('i2')-pixels.astype('i2')))<=1,(kind,w,h,pattern,'flat color')
                else:changed[kind]+=int(np.count_nonzero(actual[...,:3]!=pixels[...,:3]))
                repeat=run(kind,pixels,w,h)
                # Concurrent CMAA2 list ordering may change its weighted float
                # sum by a quantization unit, but must not expose stale frames.
                assert np.max(np.abs(actual.astype('i2')-repeat.astype('i2')))<=1,(kind,'repeat')
                scaled=run(kind,pixels,w*2,h*2)
                assert scaled.shape==(h*2,w*2,4) and np.all(scaled[...,3]==255)
                total+=w*h
        for resource in [edge_fbo,weight_fbo,texture,edge,weight,ce,heads,*buffers.values()]:resource.release()
    assert all(n>100 for n in changed.values()),('AA pipeline did not modify test edges',changed)
    results={'scope':'Host OpenGL 4.6 multi-pass integration only; physical Switch validation pending','renderer':ctx.info['GL_RENDERER'],'tested_pixels':total,'changed_components':changed,'flat_colors_preserved':True,'opaque_composite_alpha':True,'repeat_and_resize_checks':True,'cmaa_overflow':0}
    if args.output:args.output.write_text(json.dumps(results,indent=2)+'\n')
    print(json.dumps(results,indent=2))


if __name__=='__main__':main()
