"""Execute actual FFP vertex code with the captured original/reduced UI states.

The command fixture exercises the production SwitchUpViewport owner. This is a
focused host shader/state check, not native Switch or full-backend acceptance.
"""
from pathlib import Path
import argparse
import hashlib
import json
import moderngl
import numpy as np

ROOT = Path(__file__).resolve().parents[1]

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--trace', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    source = ROOT / 'switch/source/switch_d3d9.cpp'
    text = source.read_text().split('void SwitchD3D9Device::draw_primitive_up(', 1)[1].split('void SwitchD3D9Device::Sprite::draw_now(', 1)[0]
    assert 'full_frame,!half_draw);' in text
    assert text.count('ui_rect.restore_before_indexed();') == 2
    assert 'struct UiRect' not in text
    trace = json.loads(args.trace.read_text())
    ctx = moderngl.create_standalone_context(require=460)
    shader = ROOT / 'switch/shaders/pc_ffp_vsh.glsl'
    vertex = shader.read_text()
    pixel = '''#version 460
layout(location=0) in vec4 out_d0;layout(location=2) in vec4 out_t0;
layout(binding=0) uniform sampler2D image;layout(location=0) out vec4 colour;
void main(){colour=texture(image,out_t0.xy)*out_d0;}
'''
    program = ctx.program(vertex_shader=vertex, fragment_shader=pixel)
    rng = np.random.default_rng(0x55495650)
    image = ctx.texture((32, 32), 4, rng.integers(0,256,(32,32,4),dtype='u1').tobytes())
    image.use(0);image.filter=(moderngl.LINEAR,moderngl.LINEAR)
    # The native input formats provide the same four scalar/vector attributes;
    # only position/diffuse/UV survive linking this FFP program's outputs.
    positions = np.array([[-50,-30,.5,1],[690,-30,.5,1],[-50,510,.5,1],[690,510,.5,1]],dtype='f4')
    data = np.zeros((4,12),dtype='f4');data[:,:4]=positions
    data[:,4:8]=[.8,.4,.9,.65];data[:,8:]=[[0,0,0,1],[2.5,0,0,1],[0,2.5,0,1],[2.5,2.5,0,1]]
    buffer=ctx.buffer(data.tobytes());vao=ctx.vertex_array(program,[(buffer,'4f 4f 4f','in_pos','in_diffuse','in_t0')])
    uniform=ctx.buffer(reserve=112);uniform.bind_to_uniform_block(0)
    ctx.enable(moderngl.BLEND | moderngl.DEPTH_TEST);ctx.blend_func=(moderngl.SRC_ALPHA,moderngl.ONE_MINUS_SRC_ALPHA)
    pixels=0;owned_targets=[];coverage=0
    for samples in (0,2,4):
        targets=[ctx.framebuffer([ctx.texture((320,180),4,samples=samples)],ctx.depth_texture((320,180),samples=samples)) for _ in range(2)]
        resolved=ctx.framebuffer([ctx.texture((320,180),4)],ctx.depth_texture((320,180)))
        owned_targets.extend([*targets,resolved])
        error=ctx.error
        assert error=='GL_NO_ERROR',('create',samples,error)
        for case in trace['cases']:
            output=[]
            for kind,target in zip(('reference','candidate'),targets):
                target.use();ctx.scissor=None;target.clear(.12,.17,.21,.75,depth=.9)
                state=case[kind];uniform.write(np.asarray(state['uniform_words'],dtype='u4').tobytes())
                ctx.viewport=tuple(round(x) for x in state['viewport'][:4]);ctx.scissor=tuple(state['scissor'])
                image.use(0)
                vao.render(mode=moderngl.TRIANGLE_STRIP,vertices=4)
                error=ctx.error
                assert error=='GL_NO_ERROR',('draw',samples,kind,error)
                if samples:
                    ctx.scissor=None;ctx.copy_framebuffer(resolved,target);read=resolved
                    error=ctx.error
                    assert error=='GL_NO_ERROR',('resolve',samples,kind,error)
                else:
                    read=target
                output.append((read.read(components=4),read.depth_attachment.read()))
                error=ctx.error
                assert error=='GL_NO_ERROR',(samples,kind,error)
            assert output[0]==output[1]
            coverage=max(coverage,int(np.count_nonzero(np.frombuffer(output[0][1],dtype='f4')<.89)))
            pixels+=320*180
    assert coverage>1000,'Fixture must rasterize visible UI and write its depth'
    inputs=[source,ROOT/'switch/source/switch_up_viewport.hpp',shader,args.trace,Path(__file__)]
    result={'scope':__doc__,'cases':len(trace['cases'])*3,'samples':[1,2,4],'rgba_pixels_exact':pixels,'depth_exact':True,
            'coverage_pixels':coverage,
            'removed_state_commands_in_trace':trace['removed_state_commands'],
            'renderer':ctx.info['GL_RENDERER'],
            'inputs':[{'path':str(p.resolve()),'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in inputs]}
    args.output.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps({k:v for k,v in result.items() if k!='inputs'},indent=2))

if __name__=='__main__':
    main()
