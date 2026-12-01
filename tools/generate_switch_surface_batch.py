"""Generate an ordered four-frame/two-material transport from exact game shaders.

This does not authorize a runtime family. Device guards must additionally prove
the actual declaration/input mapping, constant compatibility and texture types.
The original generated arithmetic and pixel epilogue are preserved.
"""
from pathlib import Path
import argparse
import hashlib
import importlib.util
import json
import re

ROOT=Path(__file__).resolve().parents[1]
STORAGE="""
struct SurfaceRecord {vec4 wvp[4];vec4 blend;vec4 light;uvec4 frame_material;};
layout(std430,binding=0) readonly buffer SurfaceFrame0 {uint data0[];};
layout(std430,binding=1) readonly buffer SurfaceFrame1 {uint data1[];};
layout(std430,binding=2) readonly buffer SurfaceFrame2 {uint data2[];};
layout(std430,binding=3) readonly buffer SurfaceFrame3 {uint data3[];};
layout(std430,binding=4) readonly buffer SurfaceDraws {SurfaceRecord records[];};
layout(location=11) flat out uint surface_material;
uint surface_record,surface_vertex;
uint surface_word(uint frame,uint offset){
    if(frame==0u)return data0[offset];if(frame==1u)return data1[offset];
    if(frame==2u)return data2[offset];return data3[offset];
}
vec3 surface_position(uint frame){uint at=surface_vertex*9u;
    return vec3(uintBitsToFloat(surface_word(frame,at)),uintBitsToFloat(surface_word(frame,at+1u)),uintBitsToFloat(surface_word(frame,at+2u)));}
vec3 surface_normal(uint frame){uint at=surface_vertex*9u+3u;
    return vec3(uintBitsToFloat(surface_word(frame,at)),uintBitsToFloat(surface_word(frame,at+1u)),uintBitsToFloat(surface_word(frame,at+2u)));}
vec4 surface_color(uint frame){uint c=surface_word(frame,surface_vertex*9u+6u);
    // A direct /255 is lowered to an inexact reciprocal multiply. This exact
    // byte-domain decomposition matches hardware UNORM, including all 256 codes.
    precise vec4 base=vec4(float((c>>16u)&255u),float((c>>8u)&255u),float(c&255u),float(c>>24u))*(1.0/256.0);
    precise vec4 result=base+base*(1.0/255.0);return result;}
vec2 surface_uv(uint frame){uint at=surface_vertex*9u+7u;
    return vec2(uintBitsToFloat(surface_word(frame,at)),uintBitsToFloat(surface_word(frame,at+1u)));}
"""
# This is an explicit declaration contract, not inferred from a vertex format.
# Runtime acceptance must match all these actual PcShaderProgram inputs.
DEFAULT_INPUTS={0:(0,'position'),3:(0,'normal'),5:(0,'color'),7:(0,'uv'),
                13:(1,'position'),14:(1,'normal'),15:(1,'color'),11:(1,'uv')}

def once(pattern,replacement,text,description,flags=0):
    text,count=re.subn(pattern,replacement,text,flags=flags)
    if count!=1:raise ValueError(f'{description}: expected one match, got {count}')
    return text

def generate_vertex(original,inputs=DEFAULT_INPUTS):
    body=once(r'    V\[0\]=in_v0;.*?V\[15\]=in_v15;\n','',original,'attribute loads',re.S)
    # Find reads after removing the old input-loading block. Every register that
    # the generated program actually reads must be provided by the contract.
    read={int(value) for value in re.findall(r'\bV\[(\d+)\]',re.sub(r'\bvec4 V\[16\];','',body))}
    if not read<=inputs.keys():raise ValueError(f'unsupported vertex inputs: {sorted(read-inputs.keys())}')
    loads=['    surface_record=uint(gl_VertexID)>>9u;surface_vertex=uint(gl_VertexID)&511u;',
           '    uint surface_a=records[surface_record].frame_material.x,surface_b=records[surface_record].frame_material.y;',
           '    for(int k=0;k<16;++k)V[k]=vec4(0.0,0.0,0.0,1.0);']
    for register,(frame,kind) in sorted(inputs.items()):
        source='surface_a' if frame==0 else 'surface_b'
        value=f'surface_{kind}({source})'
        if kind in ('position','normal'):value=f'vec4({value},1.0)'
        elif kind=='uv':value=f'vec4({value},0.0,1.0)'
        elif kind!='color':raise ValueError(f'unsupported input kind: {kind}')
        loads.append(f'    V[{register}]={value};')
    loads.append('    surface_material=records[surface_record].frame_material.z;')
    result=once(r'    V\[0\]=in_v0;.*?V\[15\]=in_v15;\n','\n'.join(loads)+'\n',original,'attribute replacement',re.S)
    result=re.sub(r'^layout\(location=\d+\) in vec4 in_v\d+;\n','',result,flags=re.M)
    for register,replacement in [(7,'records[surface_record].blend'),(37,'records[surface_record].light')]+[(64+i,f'records[surface_record].wvp[{i}]') for i in range(4)]:
        result=result.replace(f'C[{register}]',replacement)
    result=once(r'(#version 460\n)',r'\1'+STORAGE,result,'vertex storage declarations')
    return result

def generate_pixel(original):
    # Every restarted original strip has one material, flat over its primitive.
    # This keeps derivative flow primitive-uniform and retains the original
    # implicit sampling instructions (explicit gradients can round differently).
    sampling="""
layout(location=11) flat in uint surface_material;
vec4 surface_sample(vec2 uv){
    if(surface_material==0u)return texture(tex2d0,uv);
    return texture(tex2d1,uv);
}
"""
    if 'texture(tex2d0,c.xy)' not in original:raise ValueError('unsupported stage0 sample expression')
    result=original.replace('stage_kind[0][0]==1?texture(texcube0,c.xyz):','').replace('texture(tex2d0,c.xy)','surface_sample(c.xy)')
    result=once(r'(vec4 R\[\d+\];)',lambda match:sampling+match[0],result,'pixel transport declarations')
    # Only a stage0 2D program is allowed. Declarations and dormant helpers are
    # harmless; the runtime verifies the original program's sampled-stage mask.
    return result

def hlsl_programs(vertex,pixel,pixel_nd):
    """Use the existing expression translator; substitute data transport only."""
    spec=importlib.util.spec_from_file_location('game_hlsl',ROOT/'tools/generate_hlsl_shaders.py')
    translate=importlib.util.module_from_spec(spec);spec.loader.exec_module(translate)
    # Running the GLSL generator first enforces its input-register contract.
    generate_vertex(vertex)
    vs=translate.translate_vertex(vertex.replace('invariant gl_Position;\n',''))
    storage="""
Buffer<uint> surface_frame0:register(t0);Buffer<uint> surface_frame1:register(t1);
Buffer<uint> surface_frame2:register(t2);Buffer<uint> surface_frame3:register(t3);
Buffer<uint> surface_records:register(t4);
static uint surface_record;static uint surface_vertex;
uint surface_word(uint frame,uint offset){if(frame==0u)return surface_frame0[offset];if(frame==1u)return surface_frame1[offset];
    if(frame==2u)return surface_frame2[offset];return surface_frame3[offset];}
float4 surface_constant(uint offset){uint at=surface_record*28u+offset;
    return asfloat(uint4(surface_records[at],surface_records[at+1u],surface_records[at+2u],surface_records[at+3u]));}
float3 surface_position(uint frame){uint at=surface_vertex*9u;
    return asfloat(uint3(surface_word(frame,at),surface_word(frame,at+1u),surface_word(frame,at+2u)));}
float3 surface_normal(uint frame){uint at=surface_vertex*9u+3u;
    return asfloat(uint3(surface_word(frame,at),surface_word(frame,at+1u),surface_word(frame,at+2u)));}
float4 surface_color(uint frame){uint c=surface_word(frame,surface_vertex*9u+6u);
    precise float4 base=float4(float((c>>16u)&255u),float((c>>8u)&255u),float(c&255u),float(c>>24u))*(1.0/256.0);
    precise float4 result=base+base*(1.0/255.0);return result;}
float2 surface_uv(uint frame){uint at=surface_vertex*9u+7u;return asfloat(uint2(surface_word(frame,at),surface_word(frame,at+1u)));}
"""
    for register,offset in [(7,16),(37,20)]+[(64+i,i*4) for i in range(4)]:vs=vs.replace(f'C[{register}]',f'surface_constant({offset}u)')
    vs=storage+vs
    vs=once(r'(struct Varying\{[^}]+)(\};)',r'\1nointerpolation uint surface_material:TEXCOORD9;\2',vs,'HLSL vertex varying')
    loads=['surface_record=encoded>>9u;surface_vertex=encoded&511u;',
           'uint a=surface_records[surface_record*28u+24u],b=surface_records[surface_record*28u+25u];']
    for register,(frame,kind) in sorted(DEFAULT_INPUTS.items()):
        value=f'surface_{kind}({"a" if frame==0 else "b"})'
        if kind in ('position','normal'):value=f'float4({value},1.0)'
        elif kind=='uv':value=f'float4({value},0.0,1.0)'
        loads.append(f'in_v{register}={value};')
    copy=''.join(f'o.{name}=out_{name};' for name in ['d0','d1']+[f't{i}' for i in range(8)])
    entry='Varying vs_surface(uint encoded:SV_VertexID){Varying o;'+''.join(loads)+'evaluate();o.p=g_position;'+copy+'o.fog=out_fog;o.surface_material=surface_records[surface_record*28u+26u];return o;}\n'
    vs=once(r'Varying vs_native\(NativeIn v\)\{.*?\}\n',entry,vs,'HLSL vertex entry',re.S)
    def fragment(original):
        # Actual admitted textures are both 2D. This also makes the interpreter
        # program/sampling block dead, just as its runtime guard proves.
        ps=translate.translate('surface_batch',original.replace('stage_kind[0][0]==1?texture(texcube0,c.xyz):',''))
        ps=once(r'(struct Varying\{[^}]+)(\};)',r'\1nointerpolation uint surface_material:TEXCOORD9;\2',ps,'HLSL pixel varying')
        sample="""
static uint surface_material;
float4 surface_sample(float2 uv){
    if(surface_material==0u)return tex2d0.Sample(smp0,uv);
    return tex2d1.Sample(smp1,uv);
}
"""
        if 'tex2d0.Sample(smp0,c.xy)' not in ps:raise ValueError('HLSL stage0 sample expression')
        ps=ps.replace('tex2d0.Sample(smp0,c.xy)','surface_sample(c.xy)')
        ps=once(r'(static float4 R\[\d+\];)',lambda m:sample+m[0],ps,'HLSL pixel sample helper')
        ps=once(r'(float4 ps_main\(Varying v,bool front:SV_IsFrontFace\):SV_Target\{)',r'\1surface_material=v.surface_material;',ps,'HLSL pixel material')
        return ps
    return {'vertex':vs,'pixel':fragment(pixel),'pixel_nd':fragment(pixel_nd)}

def hlsl_header(programs):
    parts=['#pragma once\n// Generated expression-preserving surface transport.\nnamespace outrun::render::surface_hlsl {\n']
    for name,text in programs.items():parts.append(f'inline constexpr const char* {name}=R"OR2SURFACE({text})OR2SURFACE";\n')
    return ''.join(parts)+'}\n'

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--vertex-source',type=Path,required=True)
    parser.add_argument('--pixel-source',type=Path,required=True)
    parser.add_argument('--pixel-no-discard-source',type=Path)
    parser.add_argument('--output-directory',type=Path,required=True)
    parser.add_argument('--prefix',default='pc_surface_batch')
    parser.add_argument('--hlsl-header',type=Path)
    args=parser.parse_args();args.output_directory.mkdir(parents=True,exist_ok=True)
    outputs=[]
    sources=[('vsh',args.vertex_source,generate_vertex),('fsh',args.pixel_source,generate_pixel)]
    if args.pixel_no_discard_source:sources.append(('nd_fsh',args.pixel_no_discard_source,generate_pixel))
    for kind,source,generate in sources:
        text=generate(source.read_text());output=args.output_directory/f'{args.prefix}_{kind}.glsl'
        output.write_text('// Generated by tools/generate_switch_surface_batch.py; original arithmetic retained.\n'+text)
        outputs.append({'input':str(source.resolve()),'input_sha256':hashlib.sha256(source.read_bytes()).hexdigest(),
                        'output':str(output.resolve()),'output_sha256':hashlib.sha256(output.read_bytes()).hexdigest()})
    (args.output_directory/f'{args.prefix}-inputs.json').write_text(json.dumps(outputs,indent=2)+'\n')
    if args.hlsl_header:
        if not args.pixel_no_discard_source:parser.error('--hlsl-header requires --pixel-no-discard-source')
        programs=hlsl_programs(args.vertex_source.read_text(),args.pixel_source.read_text(),args.pixel_no_discard_source.read_text())
        args.hlsl_header.parent.mkdir(parents=True,exist_ok=True);args.hlsl_header.write_text(hlsl_header(programs))

if __name__=='__main__':main()
