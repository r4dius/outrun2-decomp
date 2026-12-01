#!/usr/bin/env python3
"""Translate the retained shader expressions to MSL; no retail EXE needed.
Only the already generated expressions are rewritten. Unknown layout or
constructs fail the build instead of inventing an instruction translation.
"""
import re
import sys
from pathlib import Path
from generate_metal_vertices import vertex_source

root = Path(__file__).resolve().parents[2]
header = r'''#include <metal_stdlib>
#pragma clang fp contract(off)
using namespace metal;
constant int4 pc_program0 [[function_constant(0)]];
constant int4 pc_program1 [[function_constant(1)]];
constant int4 pc_program2 [[function_constant(2)]];
constant int4 pc_program3 [[function_constant(3)]];
struct Input { packed_float4 p,d0,d1,t0,t1,t2,t3,t4,t5,t6,t7; float fog; };
struct Varying { float4 p [[position]]; float4 d0,d1,t0,t1,t2,t3,t4,t5,t6,t7; float fog; };
// transparency_supersampling: the same inputs interpolated at each MSAA sample (the _ss entries).
struct VaryingSample { float4 p [[position]];
 float4 d0 [[sample_perspective]],d1 [[sample_perspective]],t0 [[sample_perspective]],t1 [[sample_perspective]];
 float4 t2 [[sample_perspective]],t3 [[sample_perspective]],t4 [[sample_perspective]],t5 [[sample_perspective]];
 float4 t6 [[sample_perspective]],t7 [[sample_perspective]]; float fog [[sample_perspective]]; };
Varying at_sample(VaryingSample s){
 Varying v; v.p=s.p; v.d0=s.d0;v.d1=s.d1;v.t0=s.t0;v.t1=s.t1;v.t2=s.t2;v.t3=s.t3;
 v.t4=s.t4;v.t5=s.t5;v.t6=s.t6;v.t7=s.t7;v.fog=s.fog;return v;
}
struct Uniforms {
 float4 PC[8]; int4 program[4],info,stage_kind[2]; float4 bump[8],lum[2];
 int4 op[4],arg[4],misc[4]; float4 konst[4],tfactor; int4 flags;
 float4 fog_colour,fog_params,alpha_test; float lod_bias[6];
};
struct IO {
 array<texture2d<float>,6> tex2d;
 array<texturecube<float>,6> texcube;
 array<sampler,6> smp;
};
vertex Varying pc_vertex(uint i [[vertex_id]],const device Input* v [[buffer(0)]]) {
 Varying o; o.p=v[i].p; o.d0=v[i].d0;o.d1=v[i].d1;
 o.t0=v[i].t0;o.t1=v[i].t1;o.t2=v[i].t2;o.t3=v[i].t3;
 o.t4=v[i].t4;o.t5=v[i].t5;o.t6=v[i].t6;o.t7=v[i].t7;o.fog=v[i].fog;return o;
}
float4 greaterThan(float4 a,float4 b){return select(float4(0),float4(1),a>b);}
float4 greaterThanEqual(float4 a,float4 b){return select(float4(0),float4(1),a>=b);}
bool4 lessThan(float4 a,float4 b){return a<b;}
Varying arcade_face(Varying v,bool front){
 if(front&&all(v.t5<float4(-7))){v.d0=v.t6;v.d1.rgb=v.t7.rgb;}return v;
}
'''
fields = 'PC program info stage_kind bump lum op arg misc konst tfactor flags fog_colour fog_params alpha_test'.split()
parts = [header, vertex_source(root)]
for name, file in [('ffp','pc_ffp_fsh.glsl'),('ps11','pc_ps11_uber_fsh.glsl'),('ps14','pc_ps14_uber_fsh.glsl')]:
    source = (root/'switch/shaders'/file).read_text()   # the PS5 copies are identical
    source = re.sub(r'^layout\([^\n]+\n', '', source, flags=re.M)
    source = re.sub(r'^#version[^\n]+\n', '', source, flags=re.M)
    source = source.replace('void main()', 'float4 evaluate()')
    source = re.sub(r'out_colour=([^;]+);return;', r'return \1;', source)
    source = source.replace('out_colour=c;', 'return clamp(c,0.0f,1.0f);')
    source = source.replace('discard;', 'discard_fragment();')
    source = source.replace('gl_FragCoord', 'v.p')
    source = source.replace('gl_FrontFacing', 'front')
    source = source.replace('gl_SampleID', 'int(sid)')   # OR2_SAMPLE_SHADING blocks (the _ss evaluator)
    for field in fields:
        source = re.sub(r'\b'+field+r'\b', 'u.'+field, source)
    source = re.sub(r'u\.program\[([0-3])\]', r'pc_program\1', source)
    source = re.sub(r'\bin_([dt][0-7]|fog)\b', r'v.\1', source)
    for typ,metal in [('ivec4','int4'),('vec4','float4'),('vec3','float3'),('vec2','float2')]:
        source = re.sub(r'\b'+typ+r'\b', metal, source)
    source = source.replace('uintBitsToFloat(', 'as_type<float>(').replace('inversesqrt(', 'rsqrt(')
    # Texture resources are dynamic, but stage indices remain authored constants.
    source = re.sub(r'texture\((tex2d|texcube)(\d),([^;]+?)\)', lambda m:f'io.{m[1]}[{m[2]}].sample(io.smp[{m[2]}],{m[3]},bias(u.lod_bias[{m[2]}]))', source)
    source = re.sub(r'texture\((tex|cube)(\d),([^;]+?)\)', lambda m:f'io.{"tex2d" if m[1]=="tex" else "texcube"}[{m[2]}].sample(io.smp[{m[2]}],{m[3]},bias(u.lod_bias[{m[2]}]))', source)
    if 'layout(' in source or 'texture(' in source or 'out_colour' in source or 'gl_' in source:
        raise ValueError(f'untranslated shader construct in {file}')
    parts.append(f'struct Eval_{name} {{\n constant Uniforms& u; Varying v; IO io; bool front;\n'+source+'\n};\n')
    parts.append(f'''fragment float4 pc_{name}(Varying v [[stage_in]],bool front [[front_facing]],constant Uniforms& u [[buffer(0)]],
 array<texture2d<float>,6> t [[texture(0)]],array<texturecube<float>,6> c [[texture(6)]],
 array<sampler,6> s [[sampler(0)]]) {{ Eval_{name} e{{u,arcade_face(v,front),{{t,c,s}},front}};return e.evaluate(); }}\n''')
    # Port: transparency_supersampling: the program once per sample ([[sample_id]]).
    parts.append(f'#define OR2_SAMPLE_SHADING\nstruct Eval_{name}_ss {{\n constant Uniforms& u; Varying v; IO io; uint sid; bool front;\n'+source+'\n};\n#undef OR2_SAMPLE_SHADING\n')
    parts.append(f'''fragment float4 pc_{name}_ss(VaryingSample v [[stage_in]],uint sid [[sample_id]],bool front [[front_facing]],constant Uniforms& u [[buffer(0)]],
 array<texture2d<float>,6> t [[texture(0)]],array<texturecube<float>,6> c [[texture(6)]],
 array<sampler,6> s [[sampler(0)]]) {{ Eval_{name}_ss e{{u,arcade_face(at_sample(v),front),{{t,c,s}},sid,front}};return e.evaluate(); }}\n''')
source='\n'.join(parts)
out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
out.write_text('#pragma once\nnamespace outrun::mac { inline constexpr const char* PcMetalSource=R"OR2MSL('+source+')OR2MSL"; }\n')
