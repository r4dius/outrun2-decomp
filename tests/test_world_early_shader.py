"""Exact shader-source and cold optional-owner contracts, without a Switch SDK."""
from pathlib import Path
import importlib.util
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('world_early_generator',ROOT/'tools/generate_switch_world_early.py')
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
for before,after in module.PAIRS:
    source=(ROOT/'switch/shaders'/before).read_text();candidate=(ROOT/'switch/shaders'/after).read_text()
    assert candidate==module.generate(source)
    assert candidate.replace('\nlayout(early_fragment_tests) in;','',1)==source
    assert candidate.count('layout(early_fragment_tests) in;')==1 and 'discard;' in candidate
    assert '#define OR2_SAMPLE_SHADING' not in candidate
for token in ('gl_FragDepth','gl_SampleMask','imageStore','atomic','buffer '):
    try:module.generate('#version 460\n'+token)
    except ValueError:pass
    else:raise AssertionError('Unsupported fragment side effect accepted: '+token)
source=(ROOT/'switch/source/switch_d3d9.cpp').read_text()
start=source.index('    if(g_pc_world_early&&sky_alpha_allowed)');end=source.index('\n#endif',start)
body=source[start:end]
for text in ('mode==16u||mode==18u','colour_target_==BackBuffer&&depth_target_==DepthBuffer&&!ui_layer_',
             'state.query_active=queries_begun_!=0','g_gpu_phases','world_early_.select(shaders[1])'):
    assert text in body,text
assert all(token not in body for token in ('set_render_state(','set_texture(','set_vertex_shader_constant','set_pixel_shader_constant','dkCmdBufDraw'))
assert source.index('if(world_early_selected_){++world_early_draws_;++world_early_total_;}')>source.index('dkCmdBufDrawIndexed(cmd_,type==5?')
assert source.index('world_early_.shutdown(nullptr)')<source.index('for(auto* b:{&code_,')
print('World early shader/selection contract PASS: exact copied expressions, original VS/read mask and draw, lazy default-Off owner')
