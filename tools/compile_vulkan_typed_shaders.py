#!/usr/bin/env python3
"""The typed renderer's native programs for Vulkan (PC / PS5): the SAME generated GLSL as the Switch
(switch/shaders/typed_*_{vsh,fsh}.glsl, table switch/source/switch_typed_programs.inc, both written by
tools/generate_switch_typed_shaders.py), adapted to Vulkan's descriptor sets and clip convention, compiled to SPIR-V,
validated, and embedded compressed (zlib) in OUTPUT_HEADER for src/render/vulkan/vk_typed.cpp.

Adaptations (nothing else changes, so both backends run the same arithmetic):
  * one descriptor set: the uniform blocks keep their bindings (0 pass, 2 instance, 3 transform, 4 colour row,
    5 material, 6 texture-coordinate record, 7 palette), the samplers move to 8 + their binding (8..19);
  * clip space: Vulkan's +y is down, so the vertex position's y is negated (as tools/compile_vulkan_shaders.py does for
    the compatibility route's programs); the rasterizer keeps the D3D9 winding (front face clockwise).

    python3 tools/compile_vulkan_typed_shaders.py OUTPUT_HEADER [--compiler glslangValidator] [--validator spirv-val]
"""
import argparse
import re
import struct
import subprocess
import zlib
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument('output', type=Path)
parser.add_argument('--compiler', default='glslangValidator')
parser.add_argument('--validator', default='spirv-val')
args = parser.parse_args()
root = Path(__file__).resolve().parent.parent
shaders = root / 'switch/shaders'
table_path = root / 'switch/source/switch_typed_programs.inc'
row_pattern = re.compile(r'\{0x([0-9a-f]{8})u,"romfs:/shaders/(typed_\w+)\.dksh","romfs:/shaders/(typed_\w+)\.dksh",(?:"romfs:/shaders/(typed_\w+)\.dksh"|nullptr)\}')


def read_catalogue():
    # Freeze the inputs before starting external compilers. The publisher can
    # prune stages from the old table after replacing it with the new table.
    for _ in range(3):
        table = table_path.read_text()
        rows = row_pattern.findall(table)
        names = dict.fromkeys(name for _, *stages in rows for name in stages if name)
        try:
            inputs = {name: (shaders / (name + '.glsl')).read_text() for name in names}
        except FileNotFoundError:
            if table == table_path.read_text():
                raise
            continue
        if table == table_path.read_text():
            return table, rows, inputs
    raise SystemExit('The native shader catalogue changed repeatedly during input capture')


table, rows, stage_sources = read_catalogue()
work = args.output.parent / 'vk_typed_work'
work.mkdir(parents=True, exist_ok=True)


def vulkan(text, stage):
    text, n = re.subn(r'layout\(std140,binding=(\d)\) uniform', lambda m: 'layout(std140,set=0,binding=%s) uniform' % m[1], text)
    text = re.sub(r'layout\(binding=(\d+)\) uniform (sampler2D|samplerCube)', lambda m: 'layout(set=0,binding=%d) uniform %s' % (int(m[1]) + 8, m[2]), text)
    if stage == 'vert':
        old = 'gl_Position=vec4(oPos.x+PS_.viewport_fix.x*oPos.w,oPos.y-PS_.viewport_fix.y*oPos.w,oPos.z,oPos.w);'
        if text.count(old) != 1:
            raise SystemExit('typed vertex position line not found')
        text = text.replace(old, 'gl_Position=vec4(oPos.x+PS_.viewport_fix.x*oPos.w,-oPos.y+PS_.viewport_fix.y*oPos.w,oPos.z,oPos.w);')
    if re.search(r'layout\((std140|std430),binding=|layout\(binding=', text):
        raise SystemExit('a binding without a set remains')
    return text


stages = {}
reads_texcoord = {}
for key, vs, fs, ss in rows:
    for name, stage in ((vs, 'vert'), (fs, 'frag'), (ss, 'frag')):
        if not name or name in stages:
            continue
        source = work / (name + '.' + stage)
        text = stage_sources[name]
        source.write_text(vulkan(text, stage), newline='\n')
        binary = source.with_suffix(source.suffix + '.spv')
        subprocess.run([args.compiler, '-V', '--target-env', 'vulkan1.0', '-o', str(binary), str(source)], check=True,
                       stdout=subprocess.DEVNULL)
        subprocess.run([args.validator, '--target-env', 'vulkan1.0', str(binary)], check=True)
        inputs = sum(1 << int(m) for m in re.findall(r'layout\(location=(\d+)\) in vec4 in_a\1;', text)) if stage == 'vert' else 0
        source_code = re.sub(r'//[^\n]*|/\*.*?\*/', '', text, flags=re.S)
        body, blocks = re.subn(r'\buniform\s+TTexCoordRecord\s*\{\s*vec4\s+texcoords\s*\[16\]\s*;\s*\}\s*;', '', source_code)
        # A coordinate row index is host metadata. Treat unrecognized block layouts as readers.
        reads_texcoord[name] = blocks != 1 or bool(re.search(r'\btexcoords\b|\bI_\s*\.\s*b\b(?!\s*\.\s*[yzw]\b)', body))
        stages[name] = (len(stages), binary.read_bytes(), inputs)

ordered = sorted(stages.values())
blob = b''.join(data for _, data, _ in ordered)
offsets, at = [], 0
for _, data, inputs in ordered:
    offsets.append((at // 4, len(data) // 4, inputs))
    at += len(data)
packed = zlib.compress(blob, 9)
out = ['#pragma once', '// Generated by tools/compile_vulkan_typed_shaders.py from the typed programs. Do not edit.',
       '#include <cstddef>', '#include <cstdint>', 'namespace outrun::render::vulkan::typed_shaders {',
       'inline constexpr std::size_t SpirvWords=%d;' % (len(blob) // 4),
       '// zlib stream of every stage\'s SPIR-V words, back to back.',
       'inline constexpr unsigned char Packed[]={']
for i in range(0, len(packed), 32):
    out.append(','.join(str(b) for b in packed[i:i + 32]) + ',')
out.append('};')
out.append('// first SPIR-V word, word count, and for a vertex stage the native input locations it reads (bit per location).')
out.append('struct Stage { std::uint32_t first,count,inputs; };')
out.append('inline constexpr Stage Stages[]={' + ','.join('{%d,%d,0x%xu}' % o for o in offsets) + '};')
out.append('// fragment_sample: the per-sample stage of an alpha-tested program (transparency_supersampling), ~0u: none.')
out.append('struct Program { std::uint32_t key,vertex,fragment,fragment_sample; };')
out.append('inline constexpr Program Programs[]={')
for key, vs, fs, ss in rows:
    out.append('{0x%su,%d,%d,%s},' % (key, stages[vs][0], stages[fs][0], '%du' % stages[ss][0] if ss else '~0u'))
out.append('};')
out.append('struct TextureCoordinates { std::uint32_t key; bool read; };')
out.append('inline constexpr TextureCoordinates TextureCoordinateUsage[]={')
for key, vs, fs, ss in sorted(rows):
    read = any(reads_texcoord[name] for name in (vs, fs, ss) if name)
    out.append('{0x%su,%s},' % (key, 'true' if read else 'false'))
out.append('};')
out.append('}')
if table != table_path.read_text():
    raise SystemExit('The native shader catalogue was republished during compilation')
args.output.write_text('\n'.join(out) + '\n', newline='\n')
print('%d programs, %d stages, %d SPIR-V bytes, %d packed' % (len(rows), len(stages), len(blob), len(packed)))
