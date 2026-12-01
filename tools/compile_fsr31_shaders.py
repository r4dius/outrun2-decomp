#!/usr/bin/env python3
"""Compile AMD FSR 3.1 GLSL and emit its Vulkan shader blobs/reflection.

Initial profile: LDR, conventional depth, render-resolution unjittered motion
vectors, FP32 math. NativeAA and all quality ratios share the same shaders.
No runtime shader compilation or Windows DLL is required.
"""
import argparse
import json
from pathlib import Path
import struct
import shutil
import subprocess

PASSES = ('prepare_inputs', 'luma_pyramid', 'shading_change_pyramid',
          'shading_change', 'prepare_reactivity', 'luma_instability',
          'accumulate', 'accumulate', 'rcas', 'debug_view', 'autogen_reactive')
CATEGORIES = ('cbv', 'srvTexture', 'uavTexture', 'srvBuffer', 'uavBuffer', 'sampler', 'rtAccelStruct')

def reflect(data):
    words = struct.unpack('<%dI' % (len(data)//4), data)
    names, decorations, types, variables, constants = {}, {}, {}, [], {}
    index = 5
    while index < len(words):
        count, opcode = words[index] >> 16, words[index] & 65535
        if not count or index+count > len(words):
            raise ValueError('Malformed SPIR-V')
        args = words[index+1:index+count]
        if opcode == 5:
            names[args[0]] = struct.pack('<%dI' % (len(args)-1), *args[1:]).split(b'\0')[0].decode()
        elif opcode == 71:
            decorations.setdefault(args[0], {})[args[1]] = args[2:]
        elif 19 <= opcode <= 33:
            types[args[0]] = (opcode, args[1:])
        elif opcode == 43:
            constants[args[1]] = args[2]
        elif opcode == 59:
            variables.append(args[:3])
        index += count
    result = {key: [] for key in CATEGORIES}
    for pointer, ident, storage in variables:
        deco = decorations.get(ident, {})
        if 33 not in deco:
            continue
        binding, space = deco[33][0], deco.get(34, (0,))[0]
        target = types[pointer][1][1]
        count = 1
        if types[target][0] == 28:
            element, size = types[target][1]
            count, target = constants[size], element
        opcode, args = types[target]
        name = names.get(ident, '')
        if storage == 2 and opcode == 30 and 2 in decorations.get(target, {}):
            category = 'cbv'
            name = names.get(target, name)
            name = {'cbFSR3UPSCALER_t': 'cbFSR3Upscaler', 'cbSPD_t': 'cbSPD',
                    'cbRCAS_t': 'cbRCAS', 'cbGenerateReactive_t': 'cbGenerateReactive'}.get(name, name)
        elif opcode == 30 and storage == 12:
            category = "uavBuffer" if name.startswith("rw_") else "srvBuffer"
        elif opcode == 25:
            category = 'uavTexture' if args[5] == 2 else 'srvTexture'
        elif opcode == 26:
            category = 'sampler'
        else:
            raise ValueError(f'Unsupported FSR descriptor {name}: type={opcode}, storage={storage}')
        if space:
            raise ValueError('FSR backend expects descriptor set zero')
        result[category].append((name, binding, count, space))
    for group in result.values():
        group.sort(key=lambda item: item[1])
    return result

def emit_blob(out, label, data, reflection):
    words = struct.unpack('<%dI' % (len(data)//4), data)
    out.append('alignas(4) static const std::uint32_t '+label+'_words[] = {')
    for at in range(0, len(words), 12):
        out.append(','.join(hex(word) for word in words[at:at+12])+',')
    out.append('};')
    pointers = []
    for category in CATEGORIES:
        group = reflection[category]
        if not group:
            pointers.extend(['nullptr'] * 4)
            continue
        prefix = label+'_'+category
        out.append('static const char* '+prefix+'_names[] = {'+','.join(json.dumps(row[0]) for row in group)+'};')
        for field, index in (('bindings',1),('counts',2),('spaces',3)):
            out.append('static const std::uint32_t '+prefix+'_'+field+'[] = {'+','.join(str(row[index]) for row in group)+'};')
        pointers.extend(prefix+'_'+field for field in ('names','bindings','counts','spaces'))
    fields = ['reinterpret_cast<const std::uint8_t*>('+label+'_words)', str(len(data))]
    fields += [str(len(reflection[key])) for key in CATEGORIES]
    fields += pointers
    out.append('static const FfxShaderBlob '+label+' = {'+','.join(fields)+'};')

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--sdk', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--compiler', default='glslangValidator')
    parser.add_argument('--validator', default='spirv-val')
    args = parser.parse_args()
    gpu = args.sdk/'sdk/include/FidelityFX/gpu'
    sources = args.sdk/'sdk/src/backends/vk/shaders/fsr3upscaler'
    args.output.parent.mkdir(parents=True, exist_ok=True)
    # SDK 1.1.4 creates luma history as RGBA16F; its GLSL callback incorrectly
    # declares RGBA8. Adapt only a generated include, preserving pinned sources.
    overlay = args.output.parent/'fsr31-includes'
    shutil.copytree(gpu, overlay, dirs_exist_ok=True)
    callback_path = overlay/'fsr3upscaler/ffx_fsr3upscaler_callbacks_glsl.h'
    callback = callback_path.read_text()
    old = 'FSR3UPSCALER_BIND_UAV_LUMA_HISTORY, rgba8'
    if old not in callback:
        raise ValueError('Pinned SDK luma history declaration changed')
    callback_path.write_text(callback.replace(old, 'FSR3UPSCALER_BIND_UAV_LUMA_HISTORY, rgba16f'))
    out = ['// Generated from pinned AMD shaders. Preserve the SDK LICENSE.txt with distributions.',
           '#include "ffx_shader_blobs.h"', '#include <cstring>', '#include <cstdint>',
           '#ifdef OR2_FSR_FRAMEGEN',
           'FfxErrorCode or2GetFrameGenerationBlob(FfxEffect,FfxPass,FfxBindStage,std::uint32_t,FfxShaderBlob*);',
           '#endif']
    labels = []
    for pass_id, name in enumerate(PASSES):
        pair = []
        for lut in (0,1):
            label = f'fsr31_{pass_id}_{lut}'
            binary = args.output.parent/(label+'.spv')
            flags = {'FFX_GLSL': 1, 'FFX_GPU': 1, 'FFX_HALF': 0,
                     'FFX_FSR3UPSCALER_OPTION_REPROJECT_USE_LANCZOS_TYPE': lut,
                     'FFX_FSR3UPSCALER_OPTION_HDR_COLOR_INPUT': 0,
                     'FFX_FSR3UPSCALER_OPTION_LOW_RESOLUTION_MOTION_VECTORS': 1,
                     'FFX_FSR3UPSCALER_OPTION_JITTERED_MOTION_VECTORS': 0,
                     'FFX_FSR3UPSCALER_OPTION_INVERTED_DEPTH': 0,
                     'FFX_FSR3UPSCALER_OPTION_APPLY_SHARPENING': int(pass_id == 7)}
            command = [args.compiler, '-V', '--target-env', 'vulkan1.1', '-S', 'comp', '-Os',
                       '-I'+str(overlay), '-I'+str(overlay/'fsr3upscaler'), '-o', str(binary)]
            command += ['-D'+key+'='+str(value) for key,value in flags.items()]
            command += [str(sources/('ffx_fsr3upscaler_'+name+'_pass.glsl'))]
            compiled = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            if compiled.returncode:
                print(compiled.stdout.decode(errors='replace'), flush=True)
                raise SystemExit(compiled.returncode)
            subprocess.run([args.validator, '--target-env', 'vulkan1.1', str(binary)], check=True)
            data = binary.read_bytes()
            reflection = reflect(data)
            emit_blob(out, label, data, reflection)
            pair.append('&'+label)
        labels.append('{'+','.join(pair)+'}')
    out.append('static const FfxShaderBlob* blobs[][2] = {'+','.join(labels)+'};')
    out.append('''FfxErrorCode ffxGetPermutationBlobByIndex(FfxEffect effect,FfxPass pass,FfxBindStage stage,std::uint32_t options,FfxShaderBlob* out){
    if(!out)return FFX_ERROR_INVALID_POINTER;
#ifdef OR2_FSR_FRAMEGEN
    if(effect==FFX_EFFECT_FRAMEINTERPOLATION||effect==FFX_EFFECT_OPTICALFLOW)return or2GetFrameGenerationBlob(effect,pass,stage,options,out);
#endif
    if(effect!=FFX_EFFECT_FSR3UPSCALER||stage!=FFX_BIND_COMPUTE_SHADER_STAGE||pass>=11||(options&4)==0||(options&26)!=0)
        return FFX_ERROR_INVALID_ARGUMENT;
    std::memcpy(out,blobs[pass][options&1],sizeof(*out));return FFX_OK;
}
FfxErrorCode ffxIsWave64(FfxEffect effect,std::uint32_t,bool& out){
    out=false;return (effect==FFX_EFFECT_FSR3UPSCALER||effect==FFX_EFFECT_FRAMEINTERPOLATION||effect==FFX_EFFECT_OPTICALFLOW)?FFX_OK:FFX_ERROR_INVALID_ARGUMENT;
}''')
    args.output.write_text('\n'.join(out)+'\n')
    print('FSR 3.1: compiled and validated 22 SPIR-V shaders')

if __name__ == '__main__':
    main()
