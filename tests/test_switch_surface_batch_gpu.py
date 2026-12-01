"""Compare ordered batch transport with the original generated game shaders.

Host OpenGL only: this checks the actual alpha/fog pixel epilogue and vertex
expressions, not complete game-state compatibility or Switch performance.
"""
from pathlib import Path
import argparse
import hashlib
import importlib.util
import json
import re
import sys
import moderngl
import numpy as np

ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('surface_generator',ROOT/'tools/generate_switch_surface_batch.py')
generator=importlib.util.module_from_spec(spec);spec.loader.exec_module(generator)

def verify_unorm(ctx):
    target=ctx.simple_framebuffer((1,1));target.use()
    values=np.arange(256,dtype='u4');colors=(values<<16)|((255-values)<<8)|((values*73)%256)|(((values+91)%256)<<24)
    vertices=np.zeros((256,9),dtype='u4');vertices[:,6]=colors;data=ctx.buffer(vertices.tobytes());data.bind_to_storage_buffer(0)
    reference=ctx.program(vertex_shader='#version 460\nlayout(location=0) in vec4 c;out vec4 result;void main(){gl_Position=vec4(0,0,0,1);result=c.zyxw;}',varyings=['result'])
    vao=ctx.vertex_array(reference,[(data,'24x 4f1 8x','c')]);out=ctx.buffer(reserve=4096);vao.transform(out,mode=moderngl.POINTS,vertices=256);expected=out.read()
    old='vec4 surface_color(uint frame){uint c=surface_word(frame,surface_vertex*9u+6u);return vec4(float((c>>16u)&255u),float((c>>8u)&255u),float(c&255u),float(c>>24u))/255.0;}\nvec2 surface_uv'
    before=re.sub(r'vec4 surface_color\(uint frame\)\{.*?\nvec2 surface_uv',old,generator.STORAGE,flags=re.S)
    mismatches=[]
    for storage in (before,generator.STORAGE):
        source='#version 460\n'+storage+'\nout vec4 result;void main(){surface_vertex=uint(gl_VertexID);gl_Position=vec4(0,0,0,1);result=surface_color(0u);}'
        program=ctx.program(vertex_shader=source,varyings=['result']);vao=ctx.vertex_array(program,[]);vao.transform(out,mode=moderngl.POINTS,vertices=256)
        mismatches.append(int(np.count_nonzero(np.frombuffer(expected,dtype='u4')!=np.frombuffer(out.read(),dtype='u4'))))
    assert mismatches[0]>0 and mismatches[1]==0
    return {'byte_codes':256,'components':1024,'direct_division_mismatches':mismatches[0],'corrected_mismatches':0}

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--vertex-source',type=Path,default=ROOT/'switch/shaders/pc_spec_vs_26_vsh.glsl')
    parser.add_argument('--pixel-source',type=Path,default=ROOT/'switch/shaders/pc_spec_ps14_163_fsh.glsl')
    parser.add_argument('--pixel-no-discard-source',type=Path)
    args=parser.parse_args()
    vertex=args.vertex_source.read_text();pixel=args.pixel_source.read_text()
    ctx=moderngl.create_standalone_context(require=460)
    unorm=verify_unorm(ctx)
    # D3DCOLOR vertex attributes are BGRA UNORM in the Switch declaration.
    # OpenGL's normalized byte input is RGBA; reproduce the native BGRA format.
    reference_vertex=vertex.replace('V[5]=in_v5;','V[5]=in_v5.zyxw;').replace('V[15]=in_v15;','V[15]=in_v15.zyxw;')
    original=ctx.program(vertex_shader=reference_vertex,fragment_shader=pixel)
    batch=ctx.program(vertex_shader=generator.generate_vertex(vertex),fragment_shader=generator.generate_pixel(pixel))
    nd_source=args.pixel_no_discard_source or args.pixel_source.with_name(args.pixel_source.name.replace('_fsh.glsl','_nd_fsh.glsl'))
    nd_pixel=generator.generate_pixel(nd_source.read_text());assert not re.search(r'\bdiscard\s*;',nd_pixel)
    batch_nd=ctx.program(vertex_shader=generator.generate_vertex(vertex),fragment_shader=nd_pixel)
    rng=np.random.default_rng(0x4f523253);vertex_count=378;record_count=51;indices_per_record=163;width=128;height=96
    dtype=np.dtype([('position','f4',(3,)),('normal','f4',(3,)),('color','u4'),('uv','f4',(2,))]);assert dtype.itemsize==36
    buffers=[]
    for frame in range(4):
        data=np.zeros(vertex_count,dtype=dtype);data['position']=rng.random((vertex_count,3),dtype='f4')*.5;data['position'][:,1]=frame*.05
        data['normal'][:,1]=1;data['color']=rng.integers(0,2**32,vertex_count,dtype='u4');data['uv']=rng.random((vertex_count,2),dtype='f4')*2.5-.5
        buffer=ctx.buffer(data.tobytes());buffer.bind_to_storage_buffer(frame);buffers.append(buffer)
    metadata=np.zeros((record_count,28),dtype='u4');source_indices=[];vaos=[];index_buffers=[];encoded=[]
    attributes={0:'in_v0',3:'in_v3',5:'in_v5',7:'in_v7',13:'in_v13',14:'in_v14',15:'in_v15',11:'in_v11'}
    for record in range(record_count):
        matrix=np.array([[2.5,0,0,-.75],[0,0,2.5,-.75],[0,0,0,.5],[0,0,0,1]],dtype='f4');matrix[0,3]+=record*.002
        weight=float(rng.random());metadata[record,:16]=matrix.reshape(-1).view('u4')
        metadata[record,16:20]=np.array([weight,1-weight,0,0],dtype='f4').view('u4')
        metadata[record,20:24]=(rng.random(4,dtype='f4')*.25).view('u4');metadata[record,24:28]=[record%4,(record+1)%4,record%2,0]
        metadata[record,21]=np.array([-.2-float(rng.random())*.8],dtype='f4').view('u4')[0]
        indices=rng.integers(0,vertex_count,indices_per_record,dtype='u4');source_indices.append(indices)
        if record:encoded.append(0xffffffff)
        encoded.extend(((record<<9)|indices).tolist());ib=ctx.buffer(indices.tobytes());index_buffers.append(ib)
        # Preserve the actual active attributes; unused normal/UV inputs can be
        # optimized out by a different supplied program.
        content=[]
        for frame,registers in ((int(metadata[record,24]),(0,3,5,7)),(int(metadata[record,25]),(13,14,15,11))):
            parts=[];names=[]
            for register,size in zip(registers,(3,3,4,2)):
                name=attributes[register]
                if register==registers[2]:parts.append('4f1' if name in original else '4x')
                else:parts.append(f'{size}f' if name in original else f'{size*4}x')
                if name in original:names.append(name)
            content.append((buffers[frame],' '.join(parts),*names))
        vaos.append(ctx.vertex_array(original,content,index_buffer=ib,index_element_size=4))
    meta_buffer=ctx.buffer(metadata.tobytes());meta_buffer.bind_to_storage_buffer(4)
    batch_indices=ctx.buffer(np.array(encoded,dtype='u4').tobytes());batch_vao=ctx.vertex_array(batch,[],index_buffer=batch_indices,index_element_size=4)
    batch_nd_vao=ctx.vertex_array(batch_nd,[],index_buffer=batch_indices,index_element_size=4)
    constants=np.zeros((256,4),dtype='f4');constants[0]=[0,0,0,1];constants[12,3]=0
    constants[16]=[1,1,1,.4];constants[18]=[.8,.7,.6,.15];constants[19]=[.2,.3,.4,.3];constants[20]=[.1,.1,.1,.4];constants[21]=[.8,.8,.8,.15]
    constants[26]=[.3,.4,.2,.6];constants[27]=[.2,.3,.4,.2]
    shared_registers=[0,12,16,20,21,26,27]
    batch_constants=np.full((256,4),np.nan,dtype='f4');batch_constants[shared_registers]=constants[shared_registers]
    # All interpreter/sampling words are dead after exact stage0-2D admission.
    dead_program=np.full(68,0x7fc00000,dtype='u4');dead_program[20]=1
    vs_constants=ctx.buffer(reserve=0x1100);vs_constants.bind_to_uniform_block(0)
    clip=ctx.buffer(np.array([1/width,1/height,0,0],dtype='f4').tobytes());clip.bind_to_uniform_block(2)
    ps_constants=ctx.buffer(bytes(128));program=ctx.buffer(bytes(272));fixed=ctx.buffer(reserve=48)
    # Vertex and fragment UBO bindings share an OpenGL namespace. Relocate only
    # the fragment bindings for this host test; native deko3d keeps stages separate.
    for shader in (original,batch,batch_nd):
        for name,binding in [('PsConstants',8),('PsProgram',9),('PsFixed',10)]:
            if name in shader:shader[name].binding=binding
    ps_constants.bind_to_uniform_block(8);program.bind_to_uniform_block(9);fixed.bind_to_uniform_block(10)
    textures=[]
    for material in range(2):
        texture=ctx.texture((32,32),4,rng.integers(0,256,32*32*4,dtype='u1').tobytes(),dtype='f1');texture.build_mipmaps()
        texture.filter=(moderngl.LINEAR_MIPMAP_LINEAR,moderngl.LINEAR);texture.repeat_x=True;texture.repeat_y=material==0;textures.append(texture)
        texture.anisotropy=16.0
    targets=[ctx.texture((width,height),4,dtype='f1') for _ in range(2)]
    depth=[ctx.depth_texture((width,height)) for _ in range(2)]
    fbos=[ctx.framebuffer([targets[i]],depth[i]) for i in range(2)]
    ctx.viewport=(0,0,width,height);ctx.enable(moderngl.BLEND|moderngl.DEPTH_TEST);ctx.depth_func='<='
    ctx.blend_func=(moderngl.SRC_ALPHA,moderngl.ONE_MINUS_SRC_ALPHA);ctx.blend_equation=moderngl.FUNC_ADD
    # Compare every transformed output bit before rasterization as well. This
    # catches color conversion differences too small to affect most RGBA8 pixels.
    varying=['gl_Position','out_d0','out_t0','out_fog','surface_material']
    legacy_tf=reference_vertex.replace('void main(){','layout(location=11) flat out uint surface_material;\nuniform uint record_material;\nvoid main(){surface_material=record_material;')
    lp=ctx.program(vertex_shader=legacy_tf,varyings=varying);bp=ctx.program(vertex_shader=generator.generate_vertex(vertex),varyings=varying)
    feedback=[]
    for record in range(record_count):
        content=[]
        for frame,names in ((int(metadata[record,24]),('in_v0','in_v3','in_v5','in_v7')),(int(metadata[record,25]),('in_v13','in_v14','in_v15','in_v11'))):
            content.append((buffers[frame],'3f 3f 4f1 2f',*names))
        index=ctx.buffer(source_indices[record].tobytes());vao=ctx.vertex_array(lp,content,index_buffer=index,index_element_size=4)
        current=constants.copy();current[7]=metadata[record,16:20].view('f4');current[37]=metadata[record,20:24].view('f4');current[64:68]=metadata[record,:16].view('f4').reshape(4,4)
        vs_constants.write(current.tobytes()+bytes(0x100));lp['record_material'].value=int(metadata[record,26]);output=ctx.buffer(reserve=indices_per_record*56)
        vao.transform(output,mode=moderngl.POINTS,vertices=indices_per_record);feedback.append(output.read())
        vao.release();index.release();output.release()
    point_indices=np.array([i for i in encoded if i!=0xffffffff],dtype='u4');index=ctx.buffer(point_indices.tobytes());vao=ctx.vertex_array(bp,[],index_buffer=index,index_element_size=4)
    vs_constants.write(batch_constants.tobytes()+bytes(0x100));output=ctx.buffer(reserve=len(point_indices)*56);vao.transform(output,mode=moderngl.POINTS,vertices=len(point_indices))
    assert output.read()==b''.join(feedback),'Actual vertex/color/record outputs differ before rasterization'
    feedback_bytes=len(point_indices)*56;vao.release();index.release();output.release()
    compared=0;cases=0;covered=0
    configurations=[(fog,function,1,96,batch_vao) for fog in range(7) for function in range(1,9)]
    configurations +=[(fog,function,enabled,reference,batch_nd_vao) for fog in range(7) for enabled,function,reference in [(0,1,96),(1,7,0),(1,4,255),(1,8,96)]]
    for fog,alpha_function,enabled,reference,selected_batch in configurations:
        values=np.array([[.1,.2,.3,.9],[fog,.1,.8,1],[enabled,reference,alpha_function,0]],dtype='f4');fixed.write(values.tobytes())
        for which in range(2):
            fbos[which].use();fbos[which].clear(.12,.2,.3,.4,depth=1)
            if not which:
                program.write(bytes(272));ps_constants.write(bytes(128))
                for record,vao in enumerate(vaos):
                    current=constants.copy();current[7]=metadata[record,16:20].view('f4');current[37]=metadata[record,20:24].view('f4');current[64:68]=metadata[record,:16].view('f4').reshape(4,4)
                    vs_constants.write(current.tobytes()+bytes(0x100));textures[int(metadata[record,26])].use(0)
                    vao.render(mode=moderngl.TRIANGLE_STRIP,vertices=indices_per_record)
            else:
                vs_constants.write(batch_constants.tobytes()+bytes(0x100));program.write(dead_program.tobytes());ps_constants.write(np.full(32,np.nan,dtype='f4').tobytes())
                for slot,texture in enumerate(textures):texture.use(slot)
                ctx.enable_direct(0x8d69)
                selected_batch.render(mode=moderngl.TRIANGLE_STRIP,vertices=len(encoded));ctx.disable_direct(0x8d69)
        expected=fbos[0].read(components=4,alignment=1);actual=fbos[1].read(components=4,alignment=1)
        if actual!=expected:raise AssertionError(f'RGBA differs: fog={fog}, alpha={alpha_function}, components={np.count_nonzero(np.frombuffer(actual,dtype="u1")!=np.frombuffer(expected,dtype="u1"))}')
        assert depth[0].read()==depth[1].read(),f'depth differs: fog={fog}, alpha={alpha_function}'
        clear=np.array([round(v*255) for v in (.12,.2,.3,.4)],dtype='u1')
        covered=max(covered,int(np.count_nonzero(np.any(np.frombuffer(actual,dtype='u1').reshape(height,width,4)!=clear,axis=2))))
        compared+=width*height;cases+=1
    assert covered>width*height//10
    def pin(path):return {'path':str(path.resolve()),'sha256':hashlib.sha256(path.read_bytes()).hexdigest()}
    result={'scope':__doc__.strip(),'renderer':ctx.info['GL_RENDERER'],'cases':cases,'compared_rgba_pixels':compared,'depth_exact':True,'rgba_exact':True,
            'legacy_draws_per_case':record_count,'batch_draws_per_case':1,'restart_separators':record_count-1,'coverage_pixels':covered,
            'no_discard_cases':28,'no_discard_source_has_discard':False,
            'vertex_feedback_bytes_exact':feedback_bytes,'unorm':unorm,'anisotropy':16,
            'shared_vertex_registers':shared_registers,'unused_vs_and_pixel_blocks_poisoned':True,
            'sources':[pin(args.vertex_source),pin(args.pixel_source),pin(nd_source),pin(ROOT/'tools/generate_switch_surface_batch.py'),pin(Path(__file__))]}
    args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2))

if __name__=='__main__':main()
