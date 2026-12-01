"""Contract for the two optional, exact untextured UP specializations."""
from pathlib import Path
import importlib.util
import json
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('observed_up_generator',ROOT/'tools/generate_switch_ffp_observed_up.py')
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
for path,text in module.outputs().items():
    assert path.read_text()==text, f'Stale generated input: {path}'
shader=(ROOT/'switch/shaders/pc_ffp_observed_up_fsh.glsl').read_text()
body=shader[shader.index('void main(){'):]
assert 'const int mode=2;' in body and 'f=exp(-(fog_params.z*d)*(fog_params.z*d));' in body
assert all(t not in shader for t in ('discard','early_fragment_tests','gl_FragDepth','gl_SampleMask','imageStore','atomic'))
assert all(t not in body for t in ('texture(', 'sample_stage(', 'op[', 'arg[', 'misc[', 'tfactor', 'flags['))
assert shader.count('#version 460')==1
keys=module.states()
assert len(keys)==2 and all(all(k[s*11+10]==0 for s in range(4))for k in keys)
assert keys[1][45]==7, 'Retain the captured rejecting-test identity; only the runtime endpoint proof may omit it'
source=(ROOT/'switch/source/switch_d3d9_spec.cpp').read_text()
ordinary=source[source.index('const DkShader* SwitchD3D9Device::ffp_vsin_shader'):source.index('// DrawPrimitiveUP without shaders:')]
up=source[source.index('const DkShader* SwitchD3D9Device::ffp_up_shader'):source.index('void SwitchD3D9Device::trace_ffp_fallback')]
assert 'ffp_observed_up_' not in ordinary
assert up.index('if(g_pc_ffp_hot&&early)')<up.index('ffp_observed_up_.select')
assert up.index('ffp_hot_shader(true')<up.index('ffp_observed_up_.select')<up.index('std::lower_bound')
assert 'colour_target_!=BackBuffer||fb_ms_==DkMsMode_1x' in up
assert 'render[d3d9::RS_ALPHAFUNC],render[d3d9::RS_ALPHAREF]' in up
assert 'if(stages_live)*stages_live=false;' in up
mandatory=source[source.index('void SwitchD3D9Device::spec_variant_paths'):source.index('// The state key of a pixel variant:')]
assert 'observed_up' not in mandatory, 'Optional modules must not enter mandatory initialization/code allocation'
device=(ROOT/'switch/source/switch_d3d9.cpp').read_text()
assert device.index('if(queue_)dkQueueWaitIdle(queue_);',device.index('void SwitchD3D9Device::shutdown()'))<device.index('ffp_observed_up_.shutdown(nullptr)')
assert 'result.reserved_gpu_pool_bytes+=ffp_observed_up_.reserved_bytes();' in device
owner=(ROOT/'switch/source/switch_ffp_observed_up.cpp').read_text()
assert 'platform::ffp_alpha_test_can_reject' in owner and 'if(!single_sample||!key||count!=47u||key[46]!=2u)' in owner
assert 'if(ready())return true;' in owner and 'if(attempted_)return false;' in owner
assert 'catch(...)' in owner and 'return ready()?&shader_:nullptr;' in owner
assert 'pc_ffp_observed_up_fsh' in (ROOT/'switch/Makefile').read_text()
print('Observed UP FFP contract PASS: two exact kind-zero keys, live EXP2, NoReject only, optional code and unchanged VSIN/MSAA/catalogues')
