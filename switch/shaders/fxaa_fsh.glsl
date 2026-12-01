#version 460
// Port post-process (not original code): FXAA on the 3D scene while it is
// copied (and upscaled) from the offscreen image to the frame, before the 2D
// layer. dst = frame rectangle, src = scene rectangle (pixels, x y w h).
layout(location=0) out vec4 outColor;
layout(binding=0) uniform sampler2D scene;
layout(binding=1) uniform sampler2D bloom;   // the folded bloom composite (texel.w), over the scene rectangle
layout(std140,binding=0) uniform Params { vec4 dst; vec4 src; vec4 texel; vec4 tuning; vec4 region; };   // tuning: subpixel (Quality only), contrast and dark thresholds; region: the bloom's part (x y w h)

vec3 at(vec2 q){
    q=clamp(q,src.xy+0.5,src.xy+src.zw-0.5);
    return textureLod(scene,q*texel.xy,0.0).rgb;
}
float luma(vec3 c){return dot(c,vec3(0.299,0.587,0.114));}
// The bloom composite (pc_glare 415ED0, its pass-through shader) added here instead of its own full-frame
// pass: ONE + ONE, or SRCALPHA + ONE when texel.z is set.
vec3 bloom_over(vec2 q,vec3 c){
    if(texel.w<0.5)return c;
    const vec4 b=textureLod(bloom,region.xy+(q-src.xy)/src.zw*region.zw,0.0);
    return texel.z>1.5?c+b.rgb*(1.0-c):c+(texel.z>0.5?b.rgb*b.a:b.rgb);   // 2: INVDESTCOLOR + ONE (the cabinet's screen blend)
}

void main(){
    const vec2 q=src.xy+(gl_FragCoord.xy-dst.xy)*(src.zw/dst.zw);   // scene pixel
    const vec3 cM=at(q);
    const float lNW=luma(at(q+vec2(-1.0,-1.0))),lNE=luma(at(q+vec2(1.0,-1.0)));
    const float lSW=luma(at(q+vec2(-1.0,1.0))),lSE=luma(at(q+vec2(1.0,1.0)));
    const float lM=luma(cM);
    const float lMin=min(lM,min(min(lNW,lNE),min(lSW,lSE)));
    const float lMax=max(lM,max(max(lNW,lNE),max(lSW,lSE)));
    vec2 dir=vec2(-((lNW+lNE)-(lSW+lSE)),(lNW+lSW)-(lNE+lSE));
    const float reduce=max((lNW+lNE+lSW+lSE)*(0.25/8.0),1.0/128.0);
    const float rcpMin=1.0/(min(abs(dir.x),abs(dir.y))+reduce);
    dir=clamp(dir*rcpMin,vec2(-8.0),vec2(8.0));
    const vec3 a=0.5*(at(q+dir*(1.0/3.0-0.5))+at(q+dir*(2.0/3.0-0.5)));
    const vec3 b=a*0.5+0.25*(at(q+dir*-0.5)+at(q+dir*0.5));
    const float lB=luma(b);
    const vec3 aa=(lB<lMin||lB>lMax)?a:b;
    // low contrast: the centre pixel unchanged (no early return)
    outColor=vec4(bloom_over(q,(lMax-lMin<max(tuning.z,lMax*tuning.y))?cM:aa),1.0);
}
