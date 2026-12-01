#!/usr/bin/env python3
"""Regenerate the small, portable stencil-only Vulkan shader module."""
import argparse
import struct
import subprocess
import tempfile
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument('--compiler', default='glslangValidator')
parser.add_argument('--validator', default='spirv-val')
args = parser.parse_args()
backend = Path(__file__).resolve().parents[1] / 'src/render/vulkan'
with tempfile.TemporaryDirectory() as directory:
    binary = Path(directory) / 'stencil.spv'
    subprocess.run([args.compiler, '-V', '--target-env', 'vulkan1.0', '-o', str(binary), str(backend/'stencil.frag')], check=True)
    subprocess.run([args.validator, '--target-env', 'vulkan1.0', str(binary)], check=True)
    data = binary.read_bytes()
words = struct.unpack('<' + 'I'*(len(data)//4), data)
lines = ['#pragma once', '// Generated from stencil.frag by tools/compile_stencil_shader.py.',
    '#include <cstdint>', 'namespace outrun::render::vulkan::shaders {', 'inline constexpr std::uint32_t stencil_frag[]={']
lines += [','.join(f'0x{x:08x}' for x in words[i:i+12])+',' for i in range(0, len(words), 12)]
lines += ['};', '}', '']
(backend/'vk_stencil_shader.hpp').write_text('\n'.join(lines))
