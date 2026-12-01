"""Conservative final-fragment identity and ordinary-path source contracts."""
from pathlib import Path
import hashlib,importlib.util,json,re,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
generator=ROOT/'tools/generate_switch_pixel_uniform_usage.py'
spec=importlib.util.spec_from_file_location('pixel_usage_generator',generator);module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
description=module.description(ROOT);assert len(description['modules'])==11
for row in description['modules']:
    assert row['constants']in[0,128]and not row['tail']
    native=ROOT/'switch/romfs/shaders'/row['module']
    if native.exists():assert hashlib.sha256(native.read_bytes()).hexdigest()==row['native_sha256']
for path,text in module.outputs(ROOT).items():assert path.read_text()==text
source=(ROOT/'switch/source/switch_d3d9.cpp').read_text();header=(ROOT/'switch/source/switch_d3d9.hpp').read_text()
helper=(ROOT/'switch/source/switch_pixel_uniform_usage.cpp').read_text();usage=(ROOT/'switch/source/switch_pixel_uniform_usage.hpp').read_text()
assert 'using platform::g_pixel_uniform_usage;'in usage
assert 'constants{255};bool tail{true},known{}'in usage
assert 'source->loads!=1u'in helper and 'source->bytes>limit-source->offset'in helper
assert 'platform::sha256'not in helper or'sha256(bytes,source->bytes)==expected.digest'in helper
assert 'source->checked_block!=code'in helper
assert 'pixel_uniform_slots_={};'in source
assert 'usage_slot{PixelUniformUnknown}'in header
assert source.count('g_pixel_uniform_usage&&g_pc_dead_uniforms?&pixel_usage_source:nullptr')==2
assert 'shaders[1]==original_pixel?pixel_uniform_usage'in source
assert 'shaders[1]==specialized_pixel?pixel_uniform_usage'in source
assert 'pixel_bound_.usage_trial==g_pixel_uniform_usage&&!pixel_usage_shader_changed'in source
assert 'bound_.shader[1]!=shaders[1]'in source
start=source.index('void SwitchD3D9Device::push_pixel_program_used');end=source.index('// Textures:',start);body=source[start:end]
assert 'struct Tail'not in body and 'struct Program'not in body
assert '!usage.known'in body and 'usage.tail'in body and 'usage.constants!=0u&&usage.constants!=128u'in body
assert 'push_pixel_program(ps,interpreter_header);return;'in body
assert '++pixel_uniform_stats.used_refreshes'in body and '++pixel_uniform_stats.used_pc7_refreshes'in body
assert '7u*16u,16u,ps_constants[7].data()'in body
assert '__attribute__((noinline))\n#endif\nvoid SwitchD3D9Device::push_pixel_program_used'in source
ordinary=source[source.index('void SwitchD3D9Device::push_pixel_program('):start]
assert 'pixel_uniform_stats'not in ordinary and 'g_pixel_uniform_usage'not in ordinary
assert 'push_ps_fixed();'in body and 'bind_pixel_textures();'in body
assert '[pixel uniforms]'in source and '192u*uniform_usage.used_refreshes'in source
assert '128u*uniform_usage.used_refreshes-16u*uniform_usage.used_pc7_refreshes'in source
print('PASS final native identity, unknown/full fallback, final-override memo, independent control and refresh accounting contracts')
