// sky_glow capture in one pass (SwitchD3D9Device::stretch_rect_twice, platform/glow_capture.hpp):
// the two linear blits back buffer -> intermediate -> glow target. Each target texel mixes, with the
// second blit's bilinear weights, the four intermediate texels around its centre; each of those is
// the first blit's bilinear sample of the back buffer at the intermediate texel's centre.
// Drawn with the pc_particle_comp_vsh triangle into the glow target.
#version 460
layout(std140,binding=3) uniform Capture{
    vec4 k;     // xy: source / intermediate scale, zw: intermediate / target scale
    vec4 src;   // xy: the back buffer rectangle's origin in the image
    vec4 mid;   // xy: the intermediate edge, z: cabinet single-sample path
};
layout(binding=0) uniform sampler2D scene;
layout(location=0) out vec4 out_colour;
// A bilinear sample of the source at p (rectangle pixels, texel centres at .5).
vec4 at(vec2 p){return texture(scene,(src.xy+p)/vec2(textureSize(scene,0)));}
void main(){
    if(mid.z>0.0){out_colour=at(gl_FragCoord.xy*k.xy);return;}
    vec2 u=max(gl_FragCoord.xy*k.zw-0.5,vec2(0.0));   // gl_FragCoord: the target texel's centre
    vec2 m0=min(floor(u),mid.xy),m1=min(m0+1.0,mid.xy),t=u-m0;
    vec2 a=(m0+0.5)*k.xy,b=(m1+0.5)*k.xy;
    vec4 top=mix(at(vec2(a.x,a.y)),at(vec2(b.x,a.y)),t.x);
    vec4 bot=mix(at(vec2(a.x,b.y)),at(vec2(b.x,b.y)),t.x);
    out_colour=mix(top,bot,t.y);
}
