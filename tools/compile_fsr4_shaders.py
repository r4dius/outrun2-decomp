#!/usr/bin/env python3
"""Build the pinned AMD FSR 4 INT8 Quality network and fused pre/post passes.

Only generated tensor extents/strides/arena offsets become specialization
constants. Compare all three AMD resolution variants before adapting them;
weights, quantization and operator code are preserved. Downloaded SDK files
remain unchanged. Generated source/binaries stay inside the build directory.
"""
import argparse
from fractions import Fraction
from pathlib import Path
import re,struct,subprocess

def code(s):
    return re.sub(r'/\*.*?\*/|//[^\n]*','',s,flags=re.S)

def dimensions(a,b,c):
    sources=[code(s) for s in (a,b,c)]
    matches=[list(re.finditer(r'\b(?:0x[0-9a-fA-F]+|\d+)\b',s)) for s in sources]
    templates=[re.sub(r'\b(?:0x[0-9a-fA-F]+|\d+)\b','#',s) for s in sources]
    assert len(set(re.sub(r'\s+','',s) for s in templates))==1,'AMD tensor variants diverged structurally'
    assert len({len(m) for m in matches})==1
    out=[];at=0
    for items in zip(*matches):
        values=[x.group() for x in items];replacement=values[0]
        if len(set(values))!=1:
            assert all(v.isdecimal() for v in values),values
            n,m,k=map(int,values)
            assert n>0
            if (m,k)==(n*4,n*16):
                ratio=Fraction(n,1920*1080)
                replacement=f'(or2_width * or2_height * {ratio.numerator}u / {ratio.denominator}u)'
            elif (m,k)==(n*2,n*4):
                # Tensor width/row strides derive from 1920; height from 1080.
                axis='height' if n%135==0 and n%240!=0 else 'width'
                ratio=Fraction(n,1080 if axis=='height' else 1920)
                replacement=f'(or2_{axis} * {ratio.numerator}u / {ratio.denominator}u)'
            else:
                raise RuntimeError(f'Unsupported tensor dimension sequence: {values}')
        out+=[sources[0][at:items[0].start()],replacement];at=items[0].end()
    out.append(sources[0][at:]);return ''.join(out)

def select_resolution(s):
    pattern=r'#if FFX_MLSR_RESOLUTION == RESOLUTION_1080\s*(.*?)#elif FFX_MLSR_RESOLUTION == RESOLUTION_2160\s*(.*?)#elif FFX_MLSR_RESOLUTION == RESOLUTION_4320\s*(.*?)#endif'
    return re.sub(pattern,lambda m:dimensions(*m.groups()),s,flags=re.S)

def run(args):
    p=subprocess.run(args,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    if p.returncode:raise RuntimeError(p.stdout.decode(errors='replace'))
    return p.stdout.decode(errors='replace')

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--sources',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
    p.add_argument('--dxc',required=True);p.add_argument('--validator',default='spirv-val');p.add_argument('--disassembler',default='spirv-dis')
    p.add_argument('--sdk31',type=Path,required=True);p.add_argument('--glslang',default='glslangValidator')
    args=p.parse_args();root=args.sources/'Kits/FidelityFX/upscalers/fsr4'
    shader=root/'internal/shaders/fsr4_model_v07_i8_quality';headers=root/'include/gpu/fsr4'
    gen=args.output.parent/'fsr4';gen.mkdir(parents=True,exist_ok=True)
    spec='[[vk::constant_id(0)]] const uint or2_width = 1920;\n[[vk::constant_id(1)]] const uint or2_height = 1080;\n'
    model=dimensions(*[(shader/f'passes_{res}.hlsl').read_text() for res in (1080,2160,4320)])
    # Some archived fused decoder operators omit bounds checks for dispatch
    # tails. Reject invocations outside each pass's input/output pixel domain
    # before they access the shared arena (including valid-buffer row aliases).
    for index in range(1,13):
        scale=2 if index<=2 or index==12 else 4 if index<=5 or index in (10,11) else 8
        pattern=r'(void fsr4_model_v07_i8_pass'+str(index)+r'\([^)]*\)\s*\{)'
        model,count=re.subn(pattern,lambda m:m.group(1)+f'\n    if(ml2c_dispatchThreadId.x >= or2_width/{scale}u || ml2c_dispatchThreadId.y >= or2_height/{scale}u)return;\n',model)
        assert count==1,(index,count)
    dot_header=Path(__file__).resolve().parents[1]/'src/enhancements/fsr_build/packed_int8_dot.hlsli'
    (gen/'packed_int8_dot.hlsli').write_text(dot_header.read_text())
    dot_include='#include "packed_int8_dot.hlsli"\n'
    (gen/'model.hlsl').write_text(spec+dot_include+model)
    (gen/'pre.hlsl').write_text(dot_include+(shader/'pre.hlsl').read_text())
    for name in ('pre_common.hlsli','post_common.hlsli'):
        (gen/name).write_text(spec+select_resolution((headers/name).read_text()))
    # Name the otherwise implicit second cbuffer explicitly, avoiding a DXC
    # automatic b0 collision with MLSR_Optimized_Constants.
    s=(gen/'pre_common.hlsli').read_text().replace('cbuffer cbPass_Weights','cbuffer cbPass_Weights : register(b1)')
    # The SDK assumes linear compute quads. Use explicit shared-memory quad
    # sums instead of requiring the newer compute-derivatives extension.
    # All lanes reach the barrier, including the partial bottom/right tile.
    s=s.replace('groupshared float myArray[16][16][16];','groupshared float myArray[16][256];')
    s=s.replace('if (dtid.x >= width || dtid.y >= height)\n        return;', 'bool in_bounds = dtid.x < width && dtid.y < height;')
    s=s.replace('rw_reprojected_color[dtid.xy] = DATA_TYPE3(history);', 'if(in_bounds)rw_reprojected_color[dtid.xy] = float4(history, 1.0f);')
    s=s.replace('accumulators[f] += QuadReadAcrossX(accumulators[f]);\n            accumulators[f] += QuadReadAcrossY(accumulators[f]);', 'myArray[f][LocalThreadId.x] = accumulators[f];')
    s=s.replace('if (all(downscaleLocalID == 0))', '''GroupMemoryBarrierWithGroupSync();
        uint quad_lane = LocalThreadId.x & ~3u;
        for(uint f=0;f<16;++f)
            accumulators[f] = (myArray[f][quad_lane]+myArray[f][quad_lane+1]) + (myArray[f][quad_lane+2]+myArray[f][quad_lane+3]);
        if (dtid.x < or2_width && dtid.y < or2_height && all(downscaleLocalID == 0))''')
    assert 'QuadRead' not in s
    (gen/'pre_common.hlsli').write_text(s)
    # Stable RGBA8 output is required by ports. Preserve the AMD RGB result
    # while writing an opaque alpha component and avoiding RGB storage formats.
    resources=(headers/'ffx_fsr4_upscale_resources.h').read_text()
    resources=resources.replace('Texture2D<DATA_TYPE3>','Texture2D<float3>').replace('Texture2D<DATA_TYPE_VECTOR>','Texture2D<float4>')
    resources=resources.replace('RWTexture2D<float3>                   rw_mlsr_output_color','RWTexture2D<float4>                   rw_mlsr_output_color')
    for name,format in [('rw_mlsr_output_color','rgba16f'),('rw_history_color','rgba16f'),('rw_reprojected_color','rgba16f'),('rw_recurrent_0','rgba8')]:
        resources,count=re.subn(r'RWTexture2D<float[34]>\s+'+name+r'\b','[[vk::image_format("'+format+'")]] RWTexture2D<float4> '+name,resources)
        assert count==1,(name,count)
    (gen/'ffx_fsr4_upscale_resources.h').write_text(resources)
    includes=(headers/'mlsr_optimized_includes.hlsli').read_text().replace('rw_mlsr_output_color[iPxPos] = color;','rw_mlsr_output_color[iPxPos] = float4(color, 1.0f);')
    includes=includes.replace('float2 LoadInputVelocity(int2 pos)', 'Texture2D<float> or2_reactive : register(t21);\nfloat2 LoadInputVelocity(int2 pos)')
    includes=includes.replace('float2 velocity = r_velocity[pos].xy * mv_scale;', 'pos = clamp(pos, int2(0,0), int2(width_lr-1,height_lr-1));\n    if(or2_reactive[pos] > 0.99f)return float2(1000001.f,1000001.f);\n    float2 velocity = r_velocity[pos].xy * mv_scale;')
    (gen/'mlsr_optimized_includes.hlsli').write_text(includes)
    post=(gen/'post_common.hlsli').read_text().replace('rw_mlsr_output_color[tid] = final_color;','rw_mlsr_output_color[tid] = float4(final_color, 1.0f);')
    post=post.replace('rw_history_color[tid] = model_color;', 'rw_history_color[tid] = float4(model_color, 1.0f);')
    post=post.replace('const uint2 tid = dispatchThreadID.xy * 2 + pk;', 'const uint2 tid = dispatchThreadID.xy * 2 + pk;\n        if(tid.x>=width || tid.y>=height)continue;')
    (gen/'post_common.hlsli').write_text(post)
    post_shader=select_resolution((shader/'post.hlsl').read_text())
    post_shader=post_shader.replace('const uint3 ml2c_numThreads = uint3(8, 8, 1);','if(ml2c_dispatchThreadId.x>=or2_width/2u || ml2c_dispatchThreadId.y>=or2_height/2u)return;\n    const uint3 ml2c_numThreads = uint3(8, 8, 1);')
    (gen/'post.hlsl').write_text(dot_include+post_shader)
    # The archived source only publishes the INT8 Quality weights. Use those
    # unchanged; do not silently invent weights for the other presets.
    stages=[(gen/'pre.hlsl','main',None)]
    stages += [(gen/'model.hlsl',f'fsr4_model_v07_i8_pass{i}',f'MLSR_PASS_{i}=1') for i in range(1,13)]
    stages += [(gen/'post.hlsl','main',None)]
    blobs=[]
    for variant in (0,1):
        for stage,(source,entry,guard) in enumerate(stages):
            index=stage+variant*14
            spv=gen/f'pass{index}.spv'
            command=[args.dxc,'-spirv','-fspv-target-env=vulkan1.1','-fvk-use-dx-layout','-enable-16bit-types','-HV','2021','-T','cs_6_6','-E',entry,
                     '-fvk-u-shift','32','0','-fvk-b-shift','64','0','-fvk-s-shift','80','0',
                     '-D',f'OR2_FSR4_DOT_MODE={variant}','-D','_Static_assert(A,B)=','-D','FFX_MLSR_RESOLUTION=0','-D','FFX_MLSR_COLORSPACE=1',
                     '-D','FFX_MLSR_LOW_RES_MV=1','-D','FFX_MLSR_DEPTH_INVERTED=0','-D','FFX_MLSR_JITTERED_MOTION_VECTORS=0',
                     '-D','FFX_MLSR_AUTOEXPOSURE_ENABLED=0','-D','FFX_DEBUG_VISUALIZE=0',
                     '-I',str(gen),'-I',str(headers),'-I',str(root/'dx12'),'-Fo',str(spv),str(source)]
            if guard:command+=['-D',guard]
            log=run(command);run([args.validator,'--target-env','vulkan1.1',str(spv)])
            dis=run([args.disassembler,str(spv)]);(gen/f'pass{index}.asm').write_text(dis)
            names=dict(re.findall(r'OpName (%\w+) "([^"]+)"',dis))
            bindings=[]
            for var,binding in re.findall(r'OpDecorate (%\w+) Binding (\d+)',dis):
                name=names[var]
                if name in ('ScratchBuffer','InitializerBuffer'):kind='VK_DESCRIPTOR_TYPE_STORAGE_BUFFER'
                elif name in ('MLSR_Optimized_Constants','cbPass_Weights'):kind='VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER'
                elif name=='g_history_sampler':kind='VK_DESCRIPTOR_TYPE_SAMPLER'
                elif name.startswith('rw_'):kind='VK_DESCRIPTOR_TYPE_STORAGE_IMAGE'
                elif name.startswith('r_') or name=='or2_reactive':kind='VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE'
                else:raise RuntimeError(f'Unknown descriptor {name}')
                bindings.append((int(binding),kind,name))
            capabilities=re.findall(r'OpCapability (\w+)',dis)
            assert set(capabilities)<= {'Shader','Float16','Int8','Int16','DotProduct','DotProductInput4x8BitPacked','GroupNonUniform','GroupNonUniformQuad','StorageImageWriteWithoutFormat','StorageImageExtendedFormats','ImageQuery'},capabilities
            words=struct.unpack('<'+'I'*(spv.stat().st_size//4),spv.read_bytes())
            blobs.append((entry,words,bindings))
            print(f'FSR4 {"paired16" if variant else "driver"} pass {stage}: validated, {len(bindings)} descriptors',flush=True)
    rcas=gen/'pass28.spv'
    run([args.glslang,'-V','--target-env','vulkan1.1','-S','comp','-Os','-I'+str(args.sdk31/'sdk/include/FidelityFX/gpu'),'-o',str(rcas),str(Path(__file__).resolve().parents[1]/'src/enhancements/fsr_build/fsr4_rcas.comp')])
    run([args.validator,'--target-env','vulkan1.1',str(rcas)])
    words=struct.unpack('<'+'I'*(rcas.stat().st_size//4),rcas.read_bytes())
    blobs.append(('main',words,[(0,'VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE','r_rcas_input'),(32,'VK_DESCRIPTOR_TYPE_STORAGE_IMAGE','rw_final_output_color'),(64,'VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER','MLSR_Optimized_Constants')]))
    out=['// Generated from pinned AMD FSR 4 INT8 source; AMD MIT licence accompanies the distribution.\n#include "enhancements/fsr4_blobs.hpp"\nnamespace outrun::enhancements::fsr4 {\n']
    for i,(entry,words,bindings) in enumerate(blobs):
        out.append(f'const std::uint32_t words{i}[]={{'+','.join(hex(w) for w in words)+'};\n')
        out.append(f'const Binding bindings{i}[]={{'+','.join('{'+str(b)+','+k+',"'+n+'"}' for b,k,n in bindings)+'};\n')
    # Both arithmetic variants share descriptor layouts and final RCAS.
    assert len(blobs)==29
    for stage in range(14):
        assert blobs[stage][0]==blobs[stage+14][0] and blobs[stage][2]==blobs[stage+14][2]
    for name,first in (('shaders',0),('paired_shaders',14)):
        indexes=[*range(first,first+14),28]
        out.append('const Shader '+name+'[15]={'+','.join('{words'+str(i)+',sizeof(words'+str(i)+'),"'+blobs[i][0]+'",bindings'+str(i)+','+str(len(blobs[i][2]))+'}' for i in indexes)+'};\n')
    weights=re.search(r'embedded_encoder1_DownscaleStridedConv2x2_downscale_conv_weight_dwords\[256\] = \{(.*?)\};',code((shader/'pre.hlsl').read_text()),re.S).group(1)
    out.append('const std::uint32_t pre_weights[256]={'+weights+'};\n')
    data=(shader/'initializers.bin').read_bytes();out.append('const std::uint32_t initializers[]={' + ','.join(hex(w) for w in struct.unpack('<'+'I'*(len(data)//4),data)) + '};\n')
    out.append('const std::size_t initializer_bytes=sizeof(initializers);\n}\n')
    args.output.write_text(''.join(out))
if __name__=='__main__':main()
