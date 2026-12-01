"""Reject stale generated tables and missing PC/arcade program specialisations."""
from pathlib import Path
import hashlib
import re
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / 'tools'))
import generate_pc_spec_shaders as shaders
import generate_switch_typed_shaders as typed_shaders

marker = '// Inputs SHA-256: ' + shaders.input_fingerprint()
for name in ('pc_spec_shaders.inc', 'pc_spec_variants.inc', 'pc_ffp_variants.inc', 'pc_ffp_up_variants.inc'):
    text = (root / 'switch/source' / name).read_text()
    assert marker in text, f'{name} is stale; run tools/generate_pc_spec_shaders.py'

table = (root / 'switch/source/pc_spec_shaders.inc').read_text()
kinds = {0: 'vs', 1: 'ps11', 2: 'ps14'}
present = {(kinds[int(kind)], tuple(map(int, words.split(',')))[:int(count)])
           for kind, count, words in re.findall(r'\{(\d+),(\d+),\{([0-9,]+)\},', table)}
required = {program for draw in shaders.catalogue() for program in (draw['vs'], draw['ps']) if program}
assert required <= present, f'Missing specialised programs: {sorted(required - present)}'
print(f'Shader catalogue: {len(required)} used PC/arcade programs covered; generated inputs current')

# Constant material flags are properties of the vertex program. In particular,
# the original environment-map coordinates are not an arcade sentinel.
vertex_source = (root / 'switch/shaders/pc_vs_uber_vsh.glsl').read_text()
assert shaders.vertex_material_flags(vertex_source, [0]) == 0
assert shaders.vertex_material_flags(vertex_source, [73, 77]) == 3
assert shaders.vertex_material_flags(vertex_source, [74, 77]) == 3
assert shaders.vertex_material_flags(vertex_source, [76]) == 6
assert shaders.vertex_material_flags(vertex_source, [61]) is None
assert shaders.vertex_material_flags(vertex_source, [61, 77]) == 1

entries = (root / 'switch/source/pc_spec_variants.inc').read_text()
pixel_states = {(int(program), int(key)): path for program, key, path in re.findall(
    r'\{1,(\d+),(\d+),\d+,"romfs:/shaders/([^"]+)\.dksh"', entries)}
fast_states = [(program, key, path) for (program, key), path in pixel_states.items()
               if key & shaders.MATERIAL_KNOWN]
assert fast_states, 'No constant-material variants generated'
for program, key, path in fast_states:
    assert (program, key & 0xfff) in pixel_states, 'Generic fallback missing'
    text = (root / 'switch/shaders' / (path + '.glsl')).read_text()
    assert 'in_t4.w < -3.0' not in text
    assert 'in_t4.w<-3.0' not in text
    assert 'all(lessThan(in_t5,vec4(-7.0)))' not in text
    assert 'all(lessThan(in_t5,vec4(-15.0)))' not in text
for program, key in pixel_states:
    for fog in range(7):
        assert (program, (key & ~0xf0) | fog << 4) in pixel_states, 'Runtime fog transition would use a generic shader'
print(f'Shader materials: {len(fast_states)} variants retain generic fallbacks; unknown writers stay generic')

# The source uploads a complete 4x4 matrix at each of slots 7 through 9.
# The next matrix starts after four rows even if a vertex program reads only three.
for slot in range(7, 10):
    for row in range(4):
        register = 0x38 + 4 * slot + row
        expected = 4 * (slot - 7) + row
        assert typed_shaders.vertex_constant(register, 'ModelCombiner', None) == f'palette[{expected}]'

state_manifest = set(typed_shaders.state_variant_rows())
state_table = (root / 'switch/source/switch_typed_state_programs.inc').read_text()
state_pattern = r'^\{0x([0-9a-f]{8})u,(\d+)u,(\d+)u,(.*)\},$'
state_rows = re.findall(state_pattern, state_table, re.M)
identities = {(int(key, 16), int(alpha), int(fog)) for key, alpha, fog, _ in state_rows}
assert len(state_rows) == len(identities) and identities == state_manifest, 'Native state catalogue is stale'

base_table = (root / 'switch/source/switch_typed_programs.inc').read_text()
base_stages = {
    key: re.findall(r'romfs:/shaders/(\w+)\.dksh', stages)
    for key, stages in re.findall(r'^\{0x([0-9a-f]{8})u,(.*)\},$', base_table, re.M)
}
usage = (root / 'switch/source/switch_typed_uniform_usage.inc').read_text()
shared_row_stages = {stage for stages in base_stages.values() for stage in stages}
compact_table = (root / 'switch/source/switch_typed_compact_programs.inc').read_text()
shared_row_stages.update(re.findall(r'romfs:/shaders/(\w+)\.dksh', compact_table + state_table))
for name in shared_row_stages:
    typed_shaders.uniform_usage((root / 'switch/shaders' / (name + '.glsl')).read_text())
for key, alpha, fog, paths in state_rows:
    stages = re.findall(r'romfs:/shaders/(typed_([0-9a-f]{12})_(?:vsh|fsh|ss_fsh))\.dksh', paths)
    assert len(stages) == len(base_stages[key]), f'Native state {key}/{alpha}/{fog} changed sample-shading coverage'
    for name, digest in stages:
        source = (root / 'switch/shaders' / (name + '.glsl')).read_text()
        assert hashlib.sha256(source.encode()).hexdigest().startswith(digest), f'Stale content-addressed stage {name}'
        assert f'"romfs:/shaders/{name}.dksh"' in usage, f'Uniform usage missing for {name}'
        if name.endswith('_fsh'):
            assert 'M_.power_alpha.w' not in source and 'I_.b.y' not in source
print(f'Native shader states: {len(state_rows)} variants with matching stage identities and sample shading')
