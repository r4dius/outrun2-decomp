#version 460
// Particle stage cascade 4/01000002/4/00000002 3/01000100/3/00000100 3/01000100/3/00000100 3/01000100/3/00000100, textured stages 1 (tools/generate_switch_typed_shaders.py). Do not edit.
layout(location=0) in vec4 in_d0;
layout(location=2) in vec4 in_t0;
layout(location=10) in float in_fog;
layout(location=0) out vec4 out_colour;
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
layout(binding=0) uniform sampler2D tex0;
vec4 current,temp,texel,diffuse,specular,tfactor;
vec4 TFOG_P,TFOG_C;
void main(){
    TFOG_P=(int(M_.variant.y)&8)!=0?PS_.fog_params:vec4(0.0);TFOG_C=PS_.fog_colour;
    diffuse=in_d0;specular=vec4(0.0);current=diffuse;temp=vec4(0.0);tfactor=M_.final_stage_colour;
    texel=texture(tex0,in_t0.xy);
    {vec4 r;{vec4 a0=diffuse,p=texel,q=diffuse;r=clamp(p*q,0.0,1.0);}
     {vec4 a0=diffuse,p=texel,q=diffuse;r.w=clamp((p*q).w,0.0,1.0);}
     current=r;}
    texel=vec4(1.0);
    {vec4 r;{vec4 a0=diffuse,p=diffuse,q=current;r=clamp(q,0.0,1.0);}
     {vec4 a0=diffuse,p=diffuse,q=current;r.w=clamp((q).w,0.0,1.0);}
     current=r;}
    texel=vec4(1.0);
    {vec4 r;{vec4 a0=diffuse,p=diffuse,q=current;r=clamp(q,0.0,1.0);}
     {vec4 a0=diffuse,p=diffuse,q=current;r.w=clamp((q).w,0.0,1.0);}
     current=r;}
    texel=vec4(1.0);
    {vec4 r;{vec4 a0=diffuse,p=diffuse,q=current;r=clamp(q,0.0,1.0);}
     {vec4 a0=diffuse,p=diffuse,q=current;r.w=clamp((q).w,0.0,1.0);}
     current=r;}
    vec4 c=clamp(current,0.0,1.0);
    if(M_.power_alpha.w!=8.0){float a=floor(c.a*255.0+0.5);float ref=M_.power_alpha.z;int f=int(M_.power_alpha.w);
        bool pass=f==8||(f==2&&a<ref)||(f==3&&a==ref)||(f==4&&a<=ref)||(f==5&&a>ref)||(f==6&&a!=ref)||(f==7&&a>=ref);
        if(!pass)discard;}
#ifdef OR2_SAMPLE_SHADING
    // Port (transparency_supersampling, enhancements/tweaks.hpp): reading gl_SampleID runs this
    // shader once per MSAA sample, so each sample takes its own alpha test (smooth cut-out edges).
    if(gl_SampleID<0)discard;
#endif
    if(TFOG_P.x!=0.0){float fz=gl_FragCoord.z;float fw=1.0/gl_FragCoord.w;float d=TFOG_P.w!=0.0?fw:fz;float f;
        int mode=int(TFOG_P.x);
        if(mode==3)f=(TFOG_C.w-d)/max(TFOG_C.w-TFOG_P.y,1e-20);
        else if(mode==1)f=exp(-TFOG_P.z*d);
        else if(mode==2)f=exp(-(TFOG_P.z*d)*(TFOG_P.z*d));
        else if(mode>=5){f=clamp((fw-TFOG_P.y)*TFOG_P.z,0.0,1.0);if(mode==6)f*=TFOG_C.w;}   // port: near fade, view depth past FOGSTART times FOGDENSITY (6: times FOGEND)
        else f=in_fog;
        f=clamp(f,0.0,1.0);c.rgb=mix(TFOG_C.rgb,c.rgb,f);if(mode==5)c.a=f;else if(mode==6)c.a*=f;}   // port: fog modes 5 / 6 = near fade (pc_render_flush 404700): the alpha (5) or its scale (6)
    out_colour=c;
}
