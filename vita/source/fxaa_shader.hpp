#pragma once
namespace outrun::vita_runtime {
// Same directional FXAA filter as switch/shaders/fxaa_fsh.glsl. UVs address
// the complete scene image; clamping to texel centres avoids sampling borders.
inline constexpr const char* FxaaFragment=R"CG(
uniform sampler2D image;
uniform float2 texel;
float4 fxaa_sample(float2 q){
    return tex2D(image,clamp(q,texel*0.5,float2(1.0,1.0)-texel*0.5));
}
float3 fxaa_at(float2 q){return fxaa_sample(q).rgb;}
float fxaa_luma(float3 c){return dot(c,float3(0.299,0.587,0.114));}
float4 main(float2 uv : TEXCOORD0) : COLOR {
    float4 centre=fxaa_sample(uv);
    float3 cM=centre.rgb;
    float lNW=fxaa_luma(fxaa_at(uv+texel*float2(-1.0,-1.0)));
    float lNE=fxaa_luma(fxaa_at(uv+texel*float2(1.0,-1.0)));
    float lSW=fxaa_luma(fxaa_at(uv+texel*float2(-1.0,1.0)));
    float lSE=fxaa_luma(fxaa_at(uv+texel*float2(1.0,1.0)));
    float lM=fxaa_luma(cM);
    float lMin=min(lM,min(min(lNW,lNE),min(lSW,lSE)));
    float lMax=max(lM,max(max(lNW,lNE),max(lSW,lSE)));
    float2 dir=float2(-((lNW+lNE)-(lSW+lSE)),(lNW+lSW)-(lNE+lSE));
    float reduce=max((lNW+lNE+lSW+lSE)*(0.25/8.0),1.0/128.0);
    float rcpMin=1.0/(min(abs(dir.x),abs(dir.y))+reduce);
    dir=clamp(dir*rcpMin,float2(-8.0,-8.0),float2(8.0,8.0))*texel;
    float3 a=0.5*(fxaa_at(uv+dir*(1.0/3.0-0.5))+fxaa_at(uv+dir*(2.0/3.0-0.5)));
    float3 b=a*0.5+0.25*(fxaa_at(uv-dir*0.5)+fxaa_at(uv+dir*0.5));
    float lB=fxaa_luma(b);
    float3 aa=(lB<lMin||lB>lMax)?a:b;
    return float4((lMax-lMin<max(0.0312,lMax*0.125))?cM:aa,centre.a);
}
)CG";
}
