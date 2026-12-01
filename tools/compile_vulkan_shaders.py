#!/usr/bin/env python3
"""Compile the recovered GLSL (switch/shaders) to Vulkan SPIR-V for the shared
Vulkan back end (src/render/vulkan: PS5 and Linux ports); no game files needed."""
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
parser.add_argument('--optimizer', default='spirv-opt')
parser.add_argument('--profile-cache', action='append', type=Path, default=[], help='Optional private runtime pipeline cache; bake its observed program combinations')
parser.add_argument('--pipeline-states', type=Path, help='Portable pipeline keys to prepare at startup')
args = parser.parse_args()
root = Path(__file__).resolve().parent.parent
backend = root / 'src/render/vulkan'
shaders = root / 'switch/shaders'
args.output.parent.mkdir(parents=True, exist_ok=True)
sources = {}
for name, source_name in [('ffp', 'pc_ffp_fsh.glsl'), ('ps11', 'pc_ps11_uber_fsh.glsl'), ('ps14', 'pc_ps14_uber_fsh.glsl')]:
    source = (shaders / source_name).read_text()
    source = re.sub(r'layout\(binding=(\d+)\)( uniform sampler)', lambda m: f'layout(set=0,binding={int(m[1])+3}){m[2]}', source)
    if name == 'ffp':
        source = source.replace('layout(location=6) in float in_fog;', 'layout(location=10) in float in_fog;')
        source = source.replace('layout(location=10) in float in_fog;',
            'layout(location=7) in vec4 in_t5;\nlayout(location=8) in vec4 in_t6;\nlayout(location=9) in vec4 in_t7;\nlayout(location=10) in float in_fog;')
        source = source.replace('diffuse=in_d0;specular=in_d1;current=diffuse;',
            'diffuse=in_d0;specular=in_d1;if(gl_FrontFacing&&all(lessThan(in_t5,vec4(-7)))){diffuse=in_t6;specular.rgb=in_t7.rgb;}current=diffuse;')
    else:
        declaration = 'ivec4 program[4];ivec4 info;'
        assert declaration in source
        source = source.replace(declaration, 'ivec4 unused_program[4];ivec4 unused_info;')
        constants = ''.join(f'layout(constant_id={i}) const int blob{i}=-1;\n' for i in range(16))
        constants += 'layout(constant_id=16) const int blob_count=0;\n'
        # The fixed-function state after the program as constants of the pipeline (-1: read from
        # PsFixed / PsProgram as before): fixed_alpha 0 = no alpha test (off, or a function that
        # rejects nothing: ALWAYS, GREATEREQUAL 0), 1..7 its D3DCMPFUNC (the reference stays a
        # uniform); fixed_fog the fog mode of fog_params.x; fixed_kinds bit k = stage k a cube.
        # The Vulkan device never sets the console diagnostic (alpha_test.w 0).
        constants += 'layout(constant_id=17) const int fixed_alpha=-1;\n'
        constants += 'layout(constant_id=18) const int fixed_fog=-1;\n'
        constants += 'layout(constant_id=19) const int fixed_kinds=-1;\n'
        for old, new in (('alpha_test.w', '(fixed_alpha<0?alpha_test.w:0.0)'),
                         ('alpha_test.x!=0.0', '(fixed_alpha<0?alpha_test.x!=0.0:fixed_alpha>0)'),
                         ('int f=int(alpha_test.z);', 'int f=fixed_alpha<0?int(alpha_test.z):fixed_alpha;'),
                         ('fog_params.x!=0.0', '(fixed_fog<0?fog_params.x!=0.0:fixed_fog>0)'),
                         ('int mode=int(fog_params.x);', 'int mode=fixed_fog<0?int(fog_params.x):fixed_fog;')):
            assert old in source, old
            source = source.replace(old, new)
        source, kinds = re.subn(r'stage_kind\[(\d)\]\[(\d)\]==1',
                                lambda m: f'(fixed_kinds<0?stage_kind[{m[1]}][{m[2]}]==1:(fixed_kinds&{1<<(int(m[1])*4+int(m[2]))})!=0)', source)
        assert kinds == 6
        # The recovered dispatch is already unrolled. Refer to scalar
        # specialization constants directly (global const arrays are forbidden).
        source = re.sub(r'program\[(\d)\]\.([xyzw])', lambda m: f'blob{int(m[1])*4+"xyzw".index(m[2])}', source)
        source = source.replace('info.x', 'blob_count')
        at = source.index('\n', source.index('uniform PsProgram')) + 1
        source = source[:at] + constants + source[at:]
    sources[name+'.frag'] = source
sources['pc.vert'] = '''#version 450
layout(location=0) in vec4 p;layout(location=1) in vec4 d0;layout(location=2) in vec4 d1;
layout(location=0) out vec4 od0;layout(location=1) out vec4 od1;
''' + ''.join(f'layout(location={3+i}) in vec4 t{i};layout(location={2+i}) out vec4 ot{i};\n' for i in range(8)) + '''
layout(location=11) in float fog;layout(location=10) out float ofog;
void main(){gl_Position=vec4(p.x,-p.y,p.z,p.w);od0=d0;od1=d1;ofog=fog;
''' + ''.join(f'ot{i}=t{i};' for i in range(8)) + '}\n'
# Reuse the recovered Switch vertex blob equations without changing that port.
# Vulkan specializes the linked instruction list per pipeline, so the driver
# can remove the other blobs and all interpreter dispatch at pipeline creation.
native = (shaders / 'pc_vs_uber_vsh.glsl').read_text()
native = native.replace('#version 460', '#version 450')
# Check every recovered equation, including programs not present in profiles.
# Never silently truncate a new/dynamically indexed constant reference.
count_header=(backend/'vk_context.hpp').read_text()
native_constant_count=int(re.search(r'NativeVertexConstantCount=(\d+)',count_header)[1])
refs=re.findall(r'C\[([^\]]+)\]',native.split('void main(){',1)[0])
assert refs[0]=='256' and all(r.isdecimal() and int(r)<native_constant_count for r in refs[1:]),'Recovered vertex constants exceed the compact upload'
native=native.replace('vec4 C[256];',f'vec4 C[{native_constant_count}];')
native = native.replace(f'layout(std140,binding=0) uniform VsConstants{{vec4 C[{native_constant_count}];vec4 P[4];}};',
                        f'layout(std140,set=0,binding=15) uniform VsConstants{{vec4 C[{native_constant_count}];}};')
native = native.replace('layout(std140,binding=2) uniform VsFix{vec4 clip_fix;};',
                        'layout(std140,set=0,binding=16) uniform VsFix{vec4 clip_fix;};')
constants = ''.join(f'layout(constant_id={i}) const int instruction{i}=-1;\n' for i in range(32))
constants += 'layout(constant_id=32) const int colour_inputs=0;\n'
native = native[:native.index('void main(){')] + constants + '''void main(){
    for(int k=0;k<12;++k)R[k]=vec4(0.0);
''' + ''.join(f'V[{i}]=in_v{i};if((colour_inputs & {1<<i})!=0)V[{i}]=V[{i}].zyxw;\n' for i in range(16)) + '''
    oPos=vec4(0.0);oFog=vec4(1.0);oPts=vec4(0.0);oD[0]=vec4(0.0);oD[1]=vec4(0.0);
    for(int k=0;k<8;++k)oT[k]=vec4(0.0);
''' + ''.join(f'if(instruction{i}>=0)run(instruction{i});\n' for i in range(32)) + '''
    gl_Position=vec4(oPos.x+clip_fix.x*oPos.w,-oPos.y+clip_fix.y*oPos.w,oPos.z,oPos.w);
    out_d0=clamp(oD[0],0.0,1.0);out_d1=clamp(oD[1],0.0,1.0);
''' + ''.join(f'out_t{i}=oT[{i}];' for i in range(8)) + '''
    out_fog=clamp(arcade_vertex_fog(oFog.x,C[12],oPos),0.0,1.0);
}
'''
sources['native.vert'] = native
# A linkable entry calls each recovered void blob once to keep every function
# in the module. Runtime replaces those call targets with the actual program,
# and pads unused slots with a void no-op. No compiler runs on the console.
from fsr_vulkan_shaders import add_fsr_sources
add_fsr_sources(sources,native,native_constant_count)
templates = {}
for name in ('native.vert', 'ps11.frag', 'ps14.frag', 'native_fsr.vert', 'ps11_fsr.frag', 'ps14_fsr.frag'):
    source = sources[name]
    functions = sorted(map(int, re.findall(r'void f(\d+)\(\)', source)))
    dispatch = ''.join(f'f{i}();' for i in functions) + 'or2_noop();'
    entry='void shade(){' if name.endswith('_fsr.frag') else 'void main(){'
    before, main = source.split(entry, 1)
    pattern = r'if\((?:instruction\d+|blob\d+)>=0\)run\((?:instruction\d+|blob\d+)\);'
    main, count = re.subn(pattern, '', main)
    assert count == (64 if name == 'native_fsr.vert' else 32 if name == 'native.vert' else 16)
    # Dispatch follows input-register initialization, before output conversion.
    marker = '    fsr_current=' if name == 'native_fsr.vert' else '    gl_Position=' if name == 'native.vert' else '    vec4 c=R[0];'
    assert marker in main
    main = main.replace(marker, dispatch+'\n'+marker, 1)
    if name == 'native_fsr.vert': main=main.replace('// FSR_PREVIOUS_DISPATCH',dispatch)
    template_name = 'link_'+name
    sources[template_name] = before+'void or2_noop(){}\n'+entry+main
    templates[template_name] = functions
sources['display.vert'] = '''#version 450
layout(location=0) in vec2 p;layout(location=1) in vec4 c;layout(location=2) in vec2 t;
layout(location=0) out vec4 colour;layout(location=1) out vec2 uv;
void main(){gl_Position=vec4(p.x,-p.y,0,1);colour=c;uv=t;}
'''
sources['display.frag'] = '''#version 450
layout(location=0) in vec4 colour;layout(location=1) in vec2 uv;
layout(set=0,binding=3) uniform sampler2D image;layout(location=0) out vec4 pixel;
void main(){pixel=texture(image,uv)*colour;}
'''
sources['full.vert'] = '''#version 450
void main(){vec2 p=vec2(float((gl_VertexIndex<<1)&2),float(gl_VertexIndex&2));gl_Position=vec4(p*2.0-1.0,0,1);}
'''
# The PS5 GL FXAA equation (src/render/vulkan/fxaa.frag).
sources['fxaa.frag'] = (backend / 'fxaa.frag').read_text().replace('layout(binding=0)', 'layout(set=0,binding=3)')
sources['generation_stability.frag']=(root/'src/enhancements/fsr_build/frame_generation_stability.frag').read_text()
header = ['#pragma once', '#include <cstdint>', '#include <cstddef>', '#include <array>', '#include "vk_shader_link.hpp"', 'namespace outrun::render::vulkan::shaders {']
binaries = {}
def emit(symbol, data):
    words = struct.unpack('<'+'I'*(len(data)//4), data)
    header.append(f'inline constexpr std::uint32_t {symbol}[]={{')
    for i in range(0, len(words), 12):
        header.append(','.join(f'0x{w:08x}' for w in words[i:i+12])+',')
    header.append('};')
for name, source in sources.items():
    path = args.output.parent / name
    path.write_text(source)
    binary = path.with_suffix(path.suffix+'.spv')
    subprocess.run([args.compiler, '-V', '--target-env', 'vulkan1.0', '-o', str(binary), str(path)], check=True)
    subprocess.run([args.validator, '--target-env', 'vulkan1.0', str(binary)], check=True)
    data = binary.read_bytes()
    binaries[name]=binary
    symbol = name.replace('.', '_')
    emit(symbol,data)
    if name in templates:
        words = struct.unpack('<'+'I'*(len(data)//4), data)
        names = {}; calls = []; active = None
        instructions = []; offset = 5
        while offset < len(words):
            length, opcode = words[offset] >> 16, words[offset] & 0xffff
            assert length and offset+length <= len(words)
            instructions.append((offset, length, opcode))
            if opcode == 5:
                names[words[offset+1]] = struct.pack('<'+'I'*(length-2), *words[offset+2:offset+length]).split(b'\0')[0].decode()
            offset += length
        function_ids = {int(re.match(r'f(\d+)\(', value)[1]): key for key, value in names.items() if re.match(r'f(\d+)\(', value)}
        noop = next(key for key, value in names.items() if value.startswith('or2_noop('))
        main_id = next(key for key, value in names.items() if value.startswith('shade(') if name.endswith('_fsr.frag')) if name.endswith('_fsr.frag') else next(key for key,value in names.items() if value=='main')
        for offset, length, opcode in instructions:
            if opcode == 54: active = words[offset+2]
            elif opcode == 56: active = None
            elif opcode == 57 and active == main_id and words[offset+3] in {*function_ids.values(), noop}:
                assert length == 4
                calls.append(offset+3)
        functions = templates[name]
        assert set(function_ids) == set(functions)
        repeats=2 if name=='link_native_fsr.vert' else 1
        assert [words[at] for at in calls] == ([function_ids[i] for i in functions]+[noop])*repeats
        ids = [function_ids.get(i, 0) for i in range(max(functions)+1)]
        header.append(f'inline constexpr std::uint32_t {symbol}_functions[]={{'+','.join(map(str, ids))+'};')
        header.append(f'inline constexpr std::uint32_t {symbol}_calls[]={{'+','.join(map(str, calls))+'};')
        header.append(f'inline constexpr ShaderTemplate {symbol}_template{{{symbol},std::size({symbol}),{symbol}_functions,std::size({symbol}_functions),{symbol}_calls,std::size({symbol}_calls),{noop},{repeats}}};')
        # Validate the same target rewrite used on-console, including repeated
        # blobs, holes, negative entries and padding after the actual program.
        for case, program in enumerate((functions[:3], [functions[-1], functions[0], functions[-1]], [-1, max(functions)+1])):
            linked = list(words)
            for i, at in enumerate(calls):
                slot=i % (len(calls)//repeats)
                linked[at] = function_ids.get(program[slot], noop) if slot < len(program) else noop
            output = binary.with_name(binary.name+f'.linked{case}')
            output.write_bytes(struct.pack('<'+'I'*len(linked), *linked))
            subprocess.run([args.validator, '--target-env', 'vulkan1.0', str(output)], check=True)

def fnv(data):
    result=0xcbf29ce484222325
    for byte in data:result=((result^byte)*0x100000001b3)&0xffffffffffffffff
    return result

# Only render states and shader-program IDs are taken from profiles. Driver
# binaries, textures, executable code and game assets are never included.
# Unseen programs keep the existing specialization path. Frozen constants and
# offline dead-code removal avoid asking RADV to optimize the entire uber shader
# again for every vertex layout, blend/depth state or MSAA sample count.
programs=set()
pipeline_states=set()
def add_pipeline_state(key, source):
    if key[361] not in range(4) or key[362] not in (1,2,4) or key[363] not in (0,1) or key[364] not in (37,44):
        raise ValueError(f'Invalid pipeline state in {source}')
    pipeline_states.add(tuple(value & 0xffffffff for value in key))
    # The distributable state catalogue is sufficient for offline preparation;
    # a clean checkout must not depend on optional private driver profiles.
    signed = tuple((value & 0xffffffff) - (0x100000000 if value & 0x80000000 else 0) for value in key)
    if key[361] == 3:
        programs.add((3, signed[273:306]))
    if key[361] in (0, 3) and key[360] in (1, 2):
        programs.add((key[360], signed[256:273] + tuple(signed[i] for i in (251, 252, 253))))

if args.pipeline_states:
    data = zlib.decompress(args.pipeline_states.read_bytes())
    magic, size, count = struct.unpack_from('<8sII', data)
    if magic != b'OR2VKPS1' or size != 1460 or not 0 < count <= 8192 or len(data) != 16 + size * count:
        raise ValueError(f'Invalid pipeline state catalogue: {args.pipeline_states}')
    for key in struct.iter_unpack('<365I', memoryview(data)[16:]):
        add_pipeline_state(key, args.pipeline_states)
    if len(pipeline_states) != count:
        raise ValueError(f'Duplicate pipeline state in {args.pipeline_states}')

for profile in args.profile_cache:
    data=profile.read_bytes()
    if len(data)<40:raise ValueError(f'Truncated pipeline profile: {profile}')
    magic,version,size,count,cache_bytes,_,checksum=struct.unpack_from('<8sIIIIQQ',data)
    if magic!=b'OR2VKPC2' or version!=2 or size!=1460 or count>8192 or len(data)!=40+count*size+cache_bytes or fnv(data[40:])!=checksum:
        raise ValueError(f'Invalid pipeline profile: {profile}')
    for i in range(count):
        key=struct.unpack_from('<365i',data,40+i*size)
        add_pipeline_state(key, profile)
# Bake both scene variants from the same observed programs: switching FSR
# must not reintroduce full uber-shader optimization on the console CPU.
programs.update((kind+1 if kind==3 else kind+5,key) for kind,key in list(programs))
prepared=[]
for index,(kind,key) in enumerate(sorted(programs)):
    name={1:'ps11.frag',2:'ps14.frag',3:'native.vert',4:'native_fsr.vert',6:'ps11_fsr.frag',7:'ps14_fsr.frag'}[kind]
    constant_values=' '.join(f'{i}:{value-1 if i>=17 and kind not in (3,4) else value}' for i,value in enumerate(key))
    symbol=f'prepared_{index}'
    output=args.output.parent/(symbol+'.spv')
    subprocess.run([args.optimizer,str(binaries[name]),'--set-spec-const-default-value',constant_values,
                    '--freeze-spec-const','--fold-spec-const-op-composite','-O','-o',str(output)],check=True)
    subprocess.run([args.validator,'--target-env','vulkan1.0',str(output)],check=True)
    data=output.read_bytes();emit(symbol,data)
    padded=tuple(key)+(0,)*(33-len(key))
    prepared.append('{'+str(kind)+',{{'+','.join(map(str,padded))+'}},'+symbol+',sizeof('+symbol+')}')
    print(f'Offline shader {index}: kind={kind}, {binaries[name].stat().st_size} -> {len(data)} bytes')
header.append('struct PreparedShader {unsigned kind;std::array<std::int32_t,33> key;const std::uint32_t* words;std::size_t bytes;};')
header.append('inline constexpr std::array<PreparedShader,'+str(len(prepared))+'> prepared_shaders{{'+','.join(prepared)+'}};')
# Captured render states can be warmed even on a fresh console.
# Device-specific binaries are still compiled locally and stored in its cache.
header.append('inline constexpr std::array<std::array<std::uint32_t,365>,'+str(len(pipeline_states))+'> prepared_pipeline_states{{')
for key in sorted(pipeline_states):header.append('{{'+','.join(str(value)+'u' for value in key)+'}},')
header.append('}};')
header.append('}')
args.output.write_text('\n'.join(header)+'\n')
