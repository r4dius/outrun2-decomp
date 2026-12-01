#include "gl_shaders.hpp"
#include "gl_display.hpp"
#include <algorithm>
#include <cstdio>
namespace outrun::vita_runtime {
namespace {
#include "vita_blobs.inc"
std::string number(std::uint32_t v){return std::to_string(v);}
// D3DTOP for an argument (D3DTA_*: 0 diffuse, 1 current, 2 texture, 3 tfactor,
// 4 specular, 5 temp, 6 constant; +16 complement, +32 alpha replicate).
std::string arg(std::uint32_t a,unsigned s){
    std::string r;
    switch(a&15u){case 0:r="diffuse";break;case 1:r="current";break;case 2:r="texel";break;case 3:r="tfactor";break;
        case 4:r="specular";break;case 5:r="temp";break;case 6:r="konst"+std::to_string(s);break;default:r="current";break;}
    if(a&16u)r="(1.0-"+r+")";
    if(a&32u)r="("+r+").wwww";
    return r;
}
std::string op(std::uint32_t o,const std::string& a0,const std::string& p,const std::string& q){
    switch(o){
    case 3:return q;
    case 4:return p+"*"+q;
    case 5:return p+"*"+q+"*2.0";
    case 6:return p+"*"+q+"*4.0";
    case 7:return p+"+"+q;
    case 8:return p+"+"+q+"-0.5";
    case 9:return "("+p+"+"+q+"-0.5)*2.0";
    case 10:return p+"-"+q;
    case 11:return p+"+"+q+"-"+p+"*"+q;
    case 12:return "lerp("+q+","+p+",diffuse.w)";
    case 13:return "lerp("+q+","+p+",texel.w)";
    case 14:return "lerp("+q+","+p+",tfactor.w)";
    case 15:return p+"+"+q+"*(1.0-texel.w)";
    case 16:return "lerp("+q+","+p+",current.w)";
    case 18:return p+"+("+p+").wwww*"+q;
    case 19:return p+"*"+q+"+("+p+").wwww";
    case 20:return p+"+(1.0-("+p+").wwww)*"+q;
    case 21:return "(1.0-"+p+")*"+q+"+("+p+").wwww";
    case 24:return "((float4)(4.0*dot(("+p+").xyz-0.5,("+q+").xyz-0.5)))";
    case 25:return a0+"+"+p+"*"+q;
    case 26:return a0+"*"+p+"+(1.0-"+a0+")*"+q;
    default:return p;
    }
}
const char* Helpers=
    "float4 d3d_rcp(float v){float f=v==1.0?1.0:(v==0.0?3.402823e38:1.0/v);return f.xxxx;}\n"
    "float4 d3d_rsq(float v){v=abs(v);float f=v==1.0?1.0:(v==0.0?3.402823e38:rsqrt(v));return f.xxxx;}\n"
    "float4 d3d_lit(float4 s){float4 d=float4(1.0,0.0,0.0,1.0);float p=clamp(s.w,-127.9961,127.9961);\n"
    "    if(s.x>0.0){d.y=s.x;if(s.y>0.0)d.z=pow(s.y,p);}return d;}\n"
    "float4 d3d_dst(float4 a,float4 b){return float4(1.0,a.y*b.y,a.z,b.w);}\n";
// Alpha test (D3DCMP on the 0..255 alpha) and fog of the D3D9 pixel pipeline.
std::string epilogue(const FragmentKey& k){
    std::string s;
    if(g_vita_debug==9u)return "    c=float4(saturate(c.aaa),1.0);\n";   // diagnostic mode 9: the output alpha as grey, no alpha test
    if(k.alpha_func!=8u){
        s+="    {float a=floor(saturate(c.a)*255.0+0.5);float ref=alpha_ref;\n";
        const char* test="false";
        switch(k.alpha_func){case 1:test="false";break;case 2:test="a<ref";break;case 3:test="a==ref";break;case 4:test="a<=ref";break;
            case 5:test="a>ref";break;case 6:test="a!=ref";break;case 7:test="a>=ref";break;default:test="true";break;}
        s+=std::string("     if(!(")+test+"))discard;}\n";
    }
    if(k.fog_mode){
        s+="    {float f;\n";
        if(k.fog_mode==4)s+="     f=v_fog;\n";
        else{
            s+=k.fog_depth_w?"     float d=v_zw.y;\n":"     float d=v_zw.x/v_zw.y;\n";
            if(k.fog_mode==3)s+="     f=(fog_colour.w-d)/max(fog_colour.w-fog_params.y,1e-20);\n";
            else if(k.fog_mode==1)s+="     f=exp(-fog_params.z*d);\n";
            else s+="     f=exp(-(fog_params.z*d)*(fog_params.z*d));\n";
        }
        s+="     c.rgb=lerp(fog_colour.rgb,c.rgb,saturate(f));}\n";
    }
    return s;
}
std::string inputs(std::uint32_t v){
    std::string s="float4 v_d0 : COLOR0";
    if(v&VarySpecular)s+=",float4 v_d1 : COLOR1";
    for(unsigned i=0;i<8;++i)if(v&(1u<<i))s+=",float4 v_t"+number(i)+" : TEXCOORD"+number(i);
    if(v&VaryDepth)s+=",float2 v_zw : TEXCOORD8";
    if(v&VaryFog)s+=",float v_fog : TEXCOORD9";
    return s;
}
// A cube stage the game renders: its six faces as 2D textures cfN_0..5 and the cube lookup
// (major axis, then the face coordinates of the D3D9 / GL cube map table).
std::string split_cube(unsigned i){
    const std::string n=number(i),f="cf"+n+"_";
    std::string s;
    for(unsigned k=0;k<6;++k)s+="uniform sampler2D "+f+number(k)+";\n";
    s+="float4 cube"+n+"_lookup(float3 r){float3 a=abs(r);\n"
       "    if(a.x>=a.y&&a.x>=a.z){if(r.x>0.0)return tex2D("+f+"0,float2(-r.z,-r.y)/a.x*0.5+0.5);return tex2D("+f+"1,float2(r.z,-r.y)/a.x*0.5+0.5);}\n"
       "    if(a.y>=a.z){if(r.y>0.0)return tex2D("+f+"2,float2(r.x,r.z)/a.y*0.5+0.5);return tex2D("+f+"3,float2(r.x,-r.z)/a.y*0.5+0.5);}\n"
       "    if(r.z>0.0)return tex2D("+f+"4,float2(r.x,-r.y)/a.z*0.5+0.5);return tex2D("+f+"5,float2(-r.x,-r.y)/a.z*0.5+0.5);}\n";
    return s;
}
}
std::string FragmentKey::text()const{
    std::string s=number(kind)+"|"+number(alpha_func)+"|"+number(fog_mode)+(fog_depth_w?"w":"z")+"c"+number(split_cube);
    if(kind==0){
        s+="|"+number(stage_count)+(specular_add?"s":"");
        for(unsigned i=0;i<stage_count;++i){const auto& t=stages[i];
            s+="|"+number(t.colour_op)+","+number(t.colour_arg[0])+","+number(t.colour_arg[1])+","+number(t.colour_arg[2])+","+
               number(t.alpha_op)+","+number(t.alpha_arg[0])+","+number(t.alpha_arg[1])+","+number(t.alpha_arg[2])+","+
               number(t.result)+","+number(t.coord)+","+number(t.texture);}
    }else{
        s+="|"+number(texture_2d)+","+number(texture_cube)+"|";
        for(auto b:blobs)s+=std::to_string(b)+",";
    }
    return s;
}
std::uint32_t FragmentKey::varyings()const{
    std::uint32_t v=0;
    if(kind==0){
        for(unsigned i=0;i<stage_count;++i){const auto& t=stages[i];
            if(t.texture)v|=1u<<(t.coord&7u);
            for(auto a:{t.colour_arg[0],t.colour_arg[1],t.colour_arg[2],t.alpha_arg[0],t.alpha_arg[1],t.alpha_arg[2]})if((a&15u)==4u)v|=VarySpecular;}
        if(specular_add)v|=VarySpecular;
    }else v|=VarySpecular|(kind==1?0x0fu:0x3fu);
    if(fog_mode==4)v|=VaryFog;else if(fog_mode)v|=VaryDepth;
    return v;
}
std::string vertex_cg(std::uint32_t v){
    // Inputs: only the attributes the varyings need (the device packs them per draw).
    std::string s="void main(float4 a_pos,float4 a_d0";
    if(v&VarySpecular)s+=",float4 a_d1";
    for(unsigned i=0;i<8;++i)if(v&(1u<<i))s+=",float4 a_t"+number(i);
    if(v&VaryFog)s+=",float a_fog";
    s+=",\n          out float4 o_pos : POSITION,out float4 o_d0 : COLOR0";
    if(v&VarySpecular)s+=",out float4 o_d1 : COLOR1";
    for(unsigned i=0;i<8;++i)if(v&(1u<<i))s+=",out float4 o_t"+number(i)+" : TEXCOORD"+number(i);
    if(v&VaryDepth)s+=",out float2 o_zw : TEXCOORD8";
    if(v&VaryFog)s+=",out float o_fog : TEXCOORD9";
    // D3D9 clip space as it is: sceGxm clips 0 <= z <= w like D3D9 (vitaGL does not remap a GL z,
    // so z = -w is clipped away); y negated (every target is a texture stored top row first, as D3D9 and the DDS files have it).
    const std::string y=g_vita_debug==3u?"":"-";   // diagnostic mode 3: no y flip
    s+="){\n    o_pos=float4(a_pos.x,"+y+"a_pos.y,a_pos.z,a_pos.w);o_d0=a_d0;\n";
    if(v&VarySpecular)s+="    o_d1=a_d1;\n";
    for(unsigned i=0;i<8;++i)if(v&(1u<<i))s+="    o_t"+number(i)+"=a_t"+number(i)+";\n";
    if(v&VaryDepth)s+="    o_zw=float2(a_pos.z,a_pos.w);\n";
    if(v&VaryFog)s+="    o_fog=a_fog;\n";
    s+="}\n";
    return s;
}
std::string vertex_ffp_cg(std::uint32_t fvf,std::uint32_t v){
    const bool rhw=(fvf&4u)!=0u,diffuse=(fvf&0x040u)!=0u,specular=(fvf&0x080u)!=0u;const unsigned sets=std::min(8u,(fvf>>8)&0xfu);
    std::string s="uniform float4 W[4];uniform float4 clip_fix;\nvoid main("+std::string(rhw?"float4":"float3")+" a_v0";
    if(diffuse)s+=",float4 a_v1";
    if(specular)s+=",float4 a_v2";
    for(unsigned i=0;i<sets;++i)if(v&(1u<<i))s+=",float4 a_v"+number(3+i);
    s+=",\n          out float4 o_pos : POSITION,out float4 o_d0 : COLOR0";
    if(v&VarySpecular)s+=",out float4 o_d1 : COLOR1";
    for(unsigned i=0;i<8;++i)if(v&(1u<<i))s+=",out float4 o_t"+number(i)+" : TEXCOORD"+number(i);
    if(v&VaryDepth)s+=",out float2 o_zw : TEXCOORD8";
    if(v&VaryFog)s+=",out float o_fog : TEXCOORD9";
    // D3D9 row vectors (x, y, z, 1) x WVP, then the pixel centres, clip space and depth bias of vertex_native_cg.
    s+="){\n    float4 p=a_v0.x*W[0]+a_v0.y*W[1]+a_v0.z*W[2]+W[3];\n";
    // XYZRHW already names pixel centres; W supplies the CPU path's viewport mapping.
    s+=rhw?"    p/=a_v0.w;\n":"    p=float4(p.x+clip_fix.x*p.w,p.y-clip_fix.y*p.w,p.z,p.w);\n";
    s+="    o_pos=float4(p.x,"+std::string(g_vita_debug==3u?"":"-")+"p.y,lerp(p.z,p.w*0.99999,clip_fix.z)+clip_fix.w*p.w,p.w);\n";
    s+=diffuse?"    o_d0=a_v1.zyxw;\n":"    o_d0=float4(1.0,1.0,1.0,1.0);\n";   // D3DCOLOR: B,G,R,A bytes
    if(v&VarySpecular)s+=specular?"    o_d1=float4(a_v2.zyx,0.0);\n":"    o_d1=float4(0.0,0.0,0.0,0.0);\n";
    for(unsigned i=0;i<8;++i)if(v&(1u<<i))s+=i<sets?"    o_t"+number(i)+"=a_v"+number(3+i)+";\n":"    o_t"+number(i)+"=float4(0.0,0.0,0.0,1.0);\n";
    if(v&VaryDepth)s+="    o_zw=float2(p.z,p.w);\n";
    if(v&VaryFog)s+=specular?"    o_fog=a_v2.w;\n":"    o_fog=1.0;\n";
    s+="}\n";
    return s;
}
std::string VertexKey::text()const{
    std::string s="v"+number(inputs)+","+number(colours)+"|";
    for(auto b:blobs)s+=std::to_string(b)+",";
    return s;
}
std::string vertex_native_cg(const VertexKey& k,std::uint32_t v){
    std::string s="uniform float4 C["+number(NativeVertexConstants)+"];uniform float4 clip_fix;\n"
                  "static float4 R[12];static float4 V[16];static float4 oPos;static float4 oFog;static float4 oPts;static float4 oD[2];static float4 oT[8];\n";
    s+=Helpers;
    std::vector<bool> emitted(k_vs_blob_count);
    for(auto b:k.blobs)if(b>=0&&unsigned(b)<k_vs_blob_count&&!emitted[unsigned(b)]){
        emitted[unsigned(b)]=true;s+="void f"+number(unsigned(b))+"(){\n"+k_vs_blobs[b]+"}\n";}
    s+="void main(";bool first=true;
    for(unsigned r=0;r<16;++r)if(k.inputs&(1u<<r)){s+=std::string(first?"":",")+"float4 a_v"+number(r);first=false;}
    s+=std::string(first?"":",")+"\n          out float4 o_pos : POSITION,out float4 o_d0 : COLOR0";
    if(v&VarySpecular)s+=",out float4 o_d1 : COLOR1";
    for(unsigned i=0;i<8;++i)if(v&(1u<<i))s+=",out float4 o_t"+number(i)+" : TEXCOORD"+number(i);
    if(v&VaryDepth)s+=",out float2 o_zw : TEXCOORD8";
    if(v&VaryFog)s+=",out float o_fog : TEXCOORD9";
    s+="){\n    for(int k=0;k<12;++k)R[k]=float4(0.0,0.0,0.0,0.0);\n";
    for(unsigned r=0;r<16;++r){
        if(!(k.inputs&(1u<<r)))s+="    V["+number(r)+"]=float4(0.0,0.0,0.0,1.0);\n";
        else if(k.colours&(1u<<r))s+="    V["+number(r)+"]=a_v"+number(r)+".zyxw;\n";   // D3DCOLOR: B,G,R,A bytes
        else s+="    V["+number(r)+"]=a_v"+number(r)+";\n";
    }
    s+="    oPos=float4(0.0,0.0,0.0,0.0);oFog=float4(1.0,1.0,1.0,1.0);oPts=oPos;oD[0]=oPos;oD[1]=oPos;\n"
       "    for(int k=0;k<8;++k)oT[k]=float4(0.0,0.0,0.0,0.0);\n";
    for(auto b:k.blobs)if(b>=0&&unsigned(b)<k_vs_blob_count)s+="    f"+number(unsigned(b))+"();\n";
    // D3D9 pixel centres (x + 1/w, y - 1/h, times w; clip_fix.xy), then the GL clip space as vertex_cg.
    s+="    float4 p=float4(oPos.x+clip_fix.x*oPos.w,oPos.y-clip_fix.y*oPos.w,oPos.z,oPos.w);\n"
       "    o_pos=float4(p.x,"+std::string(g_vita_debug==3u?"":"-")+"p.y,lerp(p.z,p.w*0.99999,clip_fix.z)+clip_fix.w*p.w,p.w);o_d0=saturate(oD[0]);\n";   // clip_fix.z 1: Z off, at the far plane; clip_fix.w: D3DRS_DEPTHBIAS in clip z (the sceGxm device)
    if(v&VarySpecular)s+="    o_d1=saturate(oD[1]);\n";
    for(unsigned i=0;i<8;++i)if(v&(1u<<i))s+="    o_t"+number(i)+"=oT["+number(i)+"];\n";
    if(v&VaryDepth)s+="    o_zw=float2(p.z,p.w);\n";
    if(v&VaryFog)s+="    o_fog=saturate(oFog.x);\n"
        "    float fogDepth=oPos.z;float fogDistance=C[12].x*fogDepth;\n"
        "    if(C[12].w==1.0)o_fog=saturate(exp2(-fogDistance));\n"
        "    if(C[12].w==2.0)o_fog=saturate(exp2(-fogDistance*fogDistance));\n"
        "    if(C[12].w==3.0)o_fog=saturate((C[12].z-fogDepth)/(C[12].z-C[12].y));\n";
    s+="}\n";
    return s;
}
std::string fragment_cg(const FragmentKey& k,std::uint32_t v){
    // Diagnostic modes 5 (every draw magenta) and 6 (the vertex colour only).
    if(g_vita_debug==5u)return "float4 main("+inputs(v)+") : COLOR {return float4(1.0,0.0,1.0,1.0);}\n";
    if(g_vita_debug==6u)return "float4 main("+inputs(v)+") : COLOR {return float4(v_d0.rgb,1.0);}\n";
    std::string s;
    s+="uniform float4 fog_colour;uniform float4 fog_params;uniform float alpha_ref;\n";
    if(k.kind==0){
        s+="uniform float4 tfactor;uniform float4 konst0;uniform float4 konst1;uniform float4 konst2;uniform float4 konst3;\n";
        for(unsigned i=0;i<k.stage_count;++i){
            if(k.stages[i].texture==1)s+="uniform sampler2D tex"+number(i)+";\n";
            else if(k.stages[i].texture==2&&(k.split_cube&(1u<<i)))s+=split_cube(i);
            else if(k.stages[i].texture==2)s+="uniform samplerCUBE cube"+number(i)+";\n";
        }
        s+="float4 main("+inputs(v)+") : COLOR {\n";
        s+="    float4 diffuse=v_d0;float4 specular="+std::string(v&VarySpecular?"v_d1":"float4(0.0,0.0,0.0,0.0)")+";\n";
        s+="    float4 current=diffuse;float4 temp=float4(0.0,0.0,0.0,0.0);float4 texel=float4(1.0,1.0,1.0,1.0);float4 r;\n";
        for(unsigned i=0;i<k.stage_count;++i){
            const auto& t=k.stages[i];const auto c=number(t.coord&7u);
            if(t.texture==1)s+="    texel=tex2D(tex"+number(i)+",v_t"+c+".xy);\n";
            else if(t.texture==2&&(k.split_cube&(1u<<i)))s+="    texel=cube"+number(i)+"_lookup(v_t"+c+".xyz);\n";
            else if(t.texture==2)s+="    texel=texCUBE(cube"+number(i)+",v_t"+c+".xyz);\n";
            else s+="    texel=float4(1.0,1.0,1.0,1.0);\n";
            s+="    r=saturate("+op(t.colour_op,arg(t.colour_arg[2],i),arg(t.colour_arg[0],i),arg(t.colour_arg[1],i))+");\n";
            if(t.alpha_op<=1u)s+="    r.w=current.w;\n";
            else if(t.colour_op==24u)s+="    r.w=r.x;\n";
            else s+="    r.w=saturate(("+op(t.alpha_op,arg(t.alpha_arg[2],i),arg(t.alpha_arg[0],i),arg(t.alpha_arg[1],i))+").w);\n";
            s+=t.result==5u?"    temp=r;\n":"    current=r;\n";
        }
        if(k.specular_add)s+="    current.rgb+=specular.rgb;\n";
        s+="    float4 c=saturate(current);\n";
    }else{
        const bool ps14=k.kind==2;
        const unsigned stages=ps14?6u:4u;
        s+="uniform float4 PC[8];\n";
        if(!ps14)s+="uniform float4 bump[4];uniform float4 lum[2];\n";
        for(unsigned i=0;i<stages;++i){
            if(k.split_cube&(1u<<i))s+=split_cube(i);
            else if(k.texture_cube&(1u<<i))s+="uniform samplerCUBE texcube"+number(i)+";\n";
            else if(k.texture_2d&(1u<<i))s+="uniform sampler2D tex2d"+number(i)+";\n";
        }
        s+=ps14?"static float4 R[6];static float4 T[6];static float4 VC[2];\n"
               :"static float4 R[2];static float4 T[4];static float4 TC[4];static float4 VC[2];static float M3[4];\n";
        s+=Helpers;
        s+="float4 sample_stage(int n,float4 c){\n";
        for(unsigned i=0;i<stages;++i){
            if(k.split_cube&(1u<<i))s+="    if(n=="+number(i)+")return cube"+number(i)+"_lookup(c.xyz);\n";
            else if(k.texture_cube&(1u<<i))s+="    if(n=="+number(i)+")return texCUBE(texcube"+number(i)+",c.xyz);\n";
            else if(k.texture_2d&(1u<<i))s+="    if(n=="+number(i)+")return tex2D(tex2d"+number(i)+",c.xy);\n";
        }
        s+="    return float4(0.0,0.0,0.0,1.0);}\n";
        if(!ps14){
            s+="float4 sample_bump(int n,float4 tc,float4 t){\n"
               "    float4 m=bump[n];float2 uv=tc.xy+float2(m.x*t.x+m.z*t.y,m.y*t.x+m.w*t.y);\n"
               "    float4 c=sample_stage(n,float4(uv,0.0,1.0));float4 l=lum[n/2];float s=(n==0||n==2)?l.x:l.z;float o=(n==0||n==2)?l.y:l.w;\n"
               "    c.rgb*=saturate(t.z*s+o);return c;}\n"
               "float4 sample_vspec(int n,float3 nrm,float3 eye){float3 r=2.0*nrm*dot(nrm,eye)/dot(nrm,nrm)-eye;return sample_stage(n,float4(r,1.0));}\n";
        }
        const auto* table=ps14?k_ps14_blobs:k_ps11_blobs;const unsigned count=ps14?k_ps14_blob_count:k_ps11_blob_count;
        std::vector<bool> emitted(count);
        for(auto b:k.blobs)if(b>=0&&unsigned(b)<count&&!emitted[unsigned(b)]){
            emitted[unsigned(b)]=true;s+="void f"+number(unsigned(b))+"(){\n"+table[b]+"}\n";}
        s+="float4 main("+inputs(v)+") : COLOR {\n";
        if(ps14){
            s+="    for(int k=0;k<6;++k)R[k]=float4(0.0,0.0,0.0,0.0);\n";
            for(unsigned i=0;i<6;++i)s+="    T["+number(i)+"]=v_t"+number(i)+";\n";
        }else{
            s+="    R[0]=float4(0.0,0.0,0.0,0.0);R[1]=R[0];for(int k=0;k<4;++k){T[k]=float4(0.0,0.0,0.0,0.0);M3[k]=0.0;}\n";
            for(unsigned i=0;i<4;++i)s+="    TC["+number(i)+"]=v_t"+number(i)+";\n";
        }
        s+="    VC[0]=v_d0;VC[1]=v_d1;\n";
        for(auto b:k.blobs)if(b>=0&&unsigned(b)<count)s+="    f"+number(unsigned(b))+"();\n";
        s+="    float4 c=R[0];\n";
    }
    s+=epilogue(k);
    s+="    return c;\n}\n";
    return s;
}
}
