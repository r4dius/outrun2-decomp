// pc_particle_lean_fsh.glsl for a 2D texture, fog off and an alpha test that rejects nothing
// (off, ALWAYS, or GREATEREQUAL 0, as 419DC0 draws): the same image without the branches on
// the stage kind, the fog cascade and the alpha test (SwitchD3D9Device::particle_shader).
#version 460
layout(std140,binding=1) uniform PsProgram{ivec4 program[4];ivec4 info;ivec4 stage_kind[2];vec4 bump[8];vec4 lum[2];};
layout(std140,binding=2) uniform PsFixed{vec4 fog_colour;vec4 fog_params;vec4 alpha_test;};
layout(location=0) in vec4 in_d0;
layout(location=2) in vec4 in_t0;
layout(location=10) in float in_fog;
layout(location=0) out vec4 out_colour;
layout(binding=0) uniform sampler2D tex2d0;
void main(){
    vec4 T0=texture(tex2d0,in_t0.xy);
    vec4 R0=clamp(T0*in_d0,0.0,1.0);
    vec4 t1=(vec4(1.0)-R0.wwww)*(vec4(1.0)-R0.wwww);
    R0.w=clamp(t1,0.0,1.0).w;
    R0.w=(vec4(1.0)-R0.wwww).w;
    R0.xyz=(R0*R0.wwww).xyz;
    vec4 c=R0;
    out_colour=c;
}
