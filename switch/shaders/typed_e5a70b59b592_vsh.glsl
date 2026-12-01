#version 460
// Pretransformed quad for effect 4 (tools/generate_switch_typed_shaders.py). Do not edit.
struct TLight{vec4 diffuse,specular,ambient,position,direction,scaled_specular,range_falloff_theta_phi,attenuation,attenuation_terms,cone_terms;};
layout(std140,binding=0) uniform TPass{
    vec4 view[4],projection[4],view_projection[4],inverse_view[4],environment[4];vec4 world_position;TLight lights[5];
    vec4 fog_colour,fog_params,fog_vertex_terms;vec4 light_colour,ambient,ambient_lit,environment_diffuse,environment_ambient,lighting_scale;
    vec4 reflection_projection,reflection_colours[4];vec4 glow_bright_tint,glow_light_direction,glow_ambient_tint;
    vec4 flags,near_glass,viewport_fix,screen;}PS_;
struct TInstance{uvec4 a;uvec4 b;vec4 w;};
struct TTransform{vec4 clip[4];vec4 object_eye;vec4 object_light_directions[5],object_light_positions[5];uvec4 masks;};
struct TColour{vec4 diffuse,ambient,specular,emissive,power_exposure;vec4 material_light_specular[5],ambient_terms[3],layer_colours[6];vec4 final_stage_colour,lighting_scale;};
struct TLayer{vec4 ops,constant_a,constant_b,bump,bump_luminance;};
struct TMaterial{vec4 diffuse,ambient,specular,emissive,power_alpha;TLayer layers[3];vec4 reflection_colour,final_stage_colour,vertex_colour_a,vertex_colour_b,variant,stage_kinds;};
// The draw's records, bound per draw as uniform ranges of the submission tables (switch_typed_frame.cpp).
layout(std140,binding=2) uniform TInstanceRecord{TInstance I_;};
layout(std140,binding=3) uniform TTransformRecord{TTransform X_;};
layout(std140,binding=4) uniform TColourRecord{TColour K_;};
layout(std140,binding=5) uniform TMaterialRecord{TMaterial M_;};
// The draw's texture-coordinate record (4 matrices as shader rows) and palette (4 object-relative matrices), also
// uniform ranges: every per-draw input is read as a constant, as the retail programs read c[].
layout(std140,binding=6) uniform TTexCoordRecord{vec4 texcoords[16];};
layout(std140,binding=7) uniform TPaletteRecord{vec4 palette[16];};
invariant gl_Position;
layout(location=0) in vec4 in_a0;
layout(location=2) in vec4 in_a2;
layout(location=4) in vec4 in_a4;
layout(location=5) in vec4 in_a5;
layout(location=6) in vec4 in_a6;
layout(location=7) in vec4 in_a7;
layout(location=1) out vec4 out_d1;
layout(location=2) out vec4 out_t0;
layout(location=3) out vec4 out_t1;
layout(location=4) out vec4 out_t2;
layout(location=5) out vec4 out_t3;
layout(location=10) out float out_fog;
void main(){
    const float w=1.0/in_a0.w;
    vec4 oPos=vec4(((in_a0.x+PS_.screen.z)*PS_.screen.x-1.0)*w,(1.0-(in_a0.y+PS_.screen.w)*PS_.screen.y)*w,in_a0.z*w,w);
    gl_Position=vec4(oPos.x+PS_.viewport_fix.x*oPos.w,oPos.y-PS_.viewport_fix.y*oPos.w,oPos.z,oPos.w);
    out_d1=vec4(0.0);out_t0=vec4(in_a4.xy,0.0,1.0);out_t1=vec4(in_a5.xy,0.0,1.0);out_t2=vec4(in_a6.xy,0.0,1.0);out_t3=vec4(in_a7.xy,0.0,1.0);out_fog=1.0;
}
