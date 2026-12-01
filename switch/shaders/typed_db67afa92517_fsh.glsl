#version 460
// Generic effect stage cascade, 4 texture set(s) (tools/generate_switch_typed_shaders.py). Do not edit.
layout(location=0) in vec4 in_d0;
layout(location=2) in vec4 in_t0;
layout(location=3) in vec4 in_t1;
layout(location=4) in vec4 in_t2;
layout(location=5) in vec4 in_t3;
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
layout(binding=1) uniform sampler2D tex1;
layout(binding=2) uniform sampler2D tex2;
layout(binding=3) uniform sampler2D tex3;
vec4 current,temp,texel,diffuse,specular,tfactor;
vec4 TFOG_P,TFOG_C;
vec4 coord(uint t){
    if(t==1u)return in_t1;
    if(t==2u)return in_t2;
    if(t==3u)return in_t3;
    return in_t0;
}
vec4 arg_value(uint a,int s){
    vec4 r;
    switch(a&15u){
    case 0u:r=diffuse;break;case 1u:r=current;break;case 2u:r=texel;break;case 3u:r=tfactor;break;
    case 4u:r=specular;break;case 5u:r=temp;break;
    case 6u:r=s==0?M_.layers[0].constant_a:s==1?M_.layers[1].constant_a:s==2?M_.layers[2].constant_a:current;break;
    default:r=current;break;}
    if((a&16u)!=0u)r=vec4(1.0)-r;
    if((a&32u)!=0u)r=vec4(r.w);
    return r;}
vec4 op_value(uint o,vec4 a0,vec4 p,vec4 q){
    switch(o){
    case 3u:return q;
    case 4u:return p*q;
    case 5u:return p*q*2.0;
    case 6u:return p*q*4.0;
    case 7u:return p+q;
    case 8u:return p+q-vec4(0.5);
    case 9u:return (p+q-vec4(0.5))*2.0;
    case 10u:return p-q;
    case 11u:return p+q-p*q;
    case 12u:return mix(q,p,diffuse.w);
    case 13u:return mix(q,p,texel.w);
    case 14u:return mix(q,p,tfactor.w);
    case 15u:return p+q*(1.0-texel.w);
    case 16u:return mix(q,p,current.w);
    case 18u:return p+vec4(p.w)*q;
    case 19u:return p*q+vec4(p.w);
    case 20u:return p+vec4(1.0-p.w)*q;
    case 21u:return (vec4(1.0)-p)*q+vec4(p.w);
    case 24u:return vec4(4.0*dot(p.xyz-vec3(0.5),q.xyz-vec3(0.5)));
    case 25u:return a0+p*q;
    case 26u:return a0*p+(vec4(1.0)-a0)*q;
    default:return p;}
}
void main(){
    TFOG_P=(int(M_.variant.y)&8)!=0?PS_.fog_params:vec4(0.0);TFOG_C=PS_.fog_colour;
    diffuse=in_d0;specular=vec4(0.0);current=diffuse;temp=vec4(0.0);tfactor=M_.final_stage_colour;
    const uint count=floatBitsToUint(M_.layers[2].bump_luminance.z),mask=floatBitsToUint(M_.layers[2].bump_luminance.w);
    if(count>0u){uvec4 w=floatBitsToUint(M_.layers[0].bump);
     uint ca1=w.y&255u,ca2=(w.y>>8)&255u,ca0=(w.y>>16)&255u,res=(w.y>>24)&255u;
     uint aa1=w.w&255u,aa2=(w.w>>8)&255u,aa0=(w.w>>16)&255u,tci=(w.w>>24)&255u;
     texel=((mask>>0u)&1u)!=0u?texture(tex0,coord(tci).xy):vec4(1.0);
     vec4 r=clamp(op_value(w.x,arg_value(ca0,0),arg_value(ca1,0),arg_value(ca2,0)),0.0,1.0);
     if(w.z<=1u)r.w=current.w;else if(w.x==24u)r.w=r.x;
     else r.w=clamp(op_value(w.z,arg_value(aa0,0),arg_value(aa1,0),arg_value(aa2,0)).w,0.0,1.0);
     if(res==5u)temp=r;else current=r;}
    if(count>1u){uvec4 w=floatBitsToUint(M_.layers[1].bump);
     uint ca1=w.y&255u,ca2=(w.y>>8)&255u,ca0=(w.y>>16)&255u,res=(w.y>>24)&255u;
     uint aa1=w.w&255u,aa2=(w.w>>8)&255u,aa0=(w.w>>16)&255u,tci=(w.w>>24)&255u;
     texel=((mask>>1u)&1u)!=0u?texture(tex1,coord(tci).xy):vec4(1.0);
     vec4 r=clamp(op_value(w.x,arg_value(ca0,1),arg_value(ca1,1),arg_value(ca2,1)),0.0,1.0);
     if(w.z<=1u)r.w=current.w;else if(w.x==24u)r.w=r.x;
     else r.w=clamp(op_value(w.z,arg_value(aa0,1),arg_value(aa1,1),arg_value(aa2,1)).w,0.0,1.0);
     if(res==5u)temp=r;else current=r;}
    if(count>2u){uvec4 w=floatBitsToUint(M_.layers[2].bump);
     uint ca1=w.y&255u,ca2=(w.y>>8)&255u,ca0=(w.y>>16)&255u,res=(w.y>>24)&255u;
     uint aa1=w.w&255u,aa2=(w.w>>8)&255u,aa0=(w.w>>16)&255u,tci=(w.w>>24)&255u;
     texel=((mask>>2u)&1u)!=0u?texture(tex2,coord(tci).xy):vec4(1.0);
     vec4 r=clamp(op_value(w.x,arg_value(ca0,2),arg_value(ca1,2),arg_value(ca2,2)),0.0,1.0);
     if(w.z<=1u)r.w=current.w;else if(w.x==24u)r.w=r.x;
     else r.w=clamp(op_value(w.z,arg_value(aa0,2),arg_value(aa1,2),arg_value(aa2,2)).w,0.0,1.0);
     if(res==5u)temp=r;else current=r;}
    if(count>3u){uvec4 w=floatBitsToUint(vec4(M_.layers[0].bump_luminance.zw,M_.layers[1].bump_luminance.zw));
     uint ca1=w.y&255u,ca2=(w.y>>8)&255u,ca0=(w.y>>16)&255u,res=(w.y>>24)&255u;
     uint aa1=w.w&255u,aa2=(w.w>>8)&255u,aa0=(w.w>>16)&255u,tci=(w.w>>24)&255u;
     texel=((mask>>3u)&1u)!=0u?texture(tex3,coord(tci).xy):vec4(1.0);
     vec4 r=clamp(op_value(w.x,arg_value(ca0,3),arg_value(ca1,3),arg_value(ca2,3)),0.0,1.0);
     if(w.z<=1u)r.w=current.w;else if(w.x==24u)r.w=r.x;
     else r.w=clamp(op_value(w.z,arg_value(aa0,3),arg_value(aa1,3),arg_value(aa2,3)).w,0.0,1.0);
     if(res==5u)temp=r;else current=r;}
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
