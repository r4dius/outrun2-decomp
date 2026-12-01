#include "enhancements/sky_glow.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/video.hpp"
#include <algorithm>
#include <cstring>

namespace outrun::enhancements {
bool sky_glow_on(){return tweak_on(Tweak::SkyGlow);}
bool glow_exposure_on(){return sky_glow_on()||glow_strength()>0u;}
bool sky_glow_exposure_op(std::uint32_t op,std::uint32_t arg){return op==0x10101230u&&arg==0x4c00u;}
void sky_glow_exposure_fragment(std::vector<std::uint32_t>& out,bool ps14,bool arcade){
    if(arcade){
        // Original opaque arcade FP: CMP alpha-0.5, zero, exposure.
        // D3D CMP selects its second source for a nonnegative condition.
        for(const std::uint32_t t:{0x58u,ps14?0x80080004u:0x80080000u,
            ps14?0x82ff0004u:0x82ff0000u,0xa0ff0007u,0xa0000007u})out.push_back(t);
        return;
    }
    // mul (5), destination r.a (write mask 8), source r.a (.wwww), c7.a
    for(const std::uint32_t t:{0x00000005u,ps14?0x80080004u:0x80080000u,ps14?0x80ff0004u:0x80ff0000u,0xa0ff0007u})out.push_back(t);
}
std::uint32_t sky_glow_alpha_ref(bool writes_exposure,std::uint32_t exposure){
    return writes_exposure?std::max(1u,exposure/2u):1u;
}
std::uint32_t sky_glow_clear_colour(std::uint32_t colour,float glow_param0){
    const int a=std::clamp(int(0.25f*glow_param0*255.f),0,255);
    return (colour&0xffffffu)|(std::uint32_t(a)<<24);
}
namespace {SkyGlowTarget g_target{};GlowQuality g_target_quality=GlowQuality::High;}
SkyGlowTarget sky_glow_target_for_extent(std::uint32_t width,std::uint32_t height,GlowQuality quality){
    if(quality==GlowQuality::Low)return {200,120};
    if(quality==GlowQuality::Medium)return {400,240};
    const auto divisor=quality==GlowQuality::VeryHigh?2u:4u;
    return {std::max(200u,width/divisor),std::max(120u,height/divisor)};
}
namespace {
// Sampling quality is shared by both lighting profiles. Only the sampling
// grid changes; the material/exposure rules and authored blur radius do not.
SkyGlowTarget wanted(){
    unsigned width=0,height=0;
    if(auto* v=video_backend()){const auto s=v->current();const auto r=render_size(s.resolution,s);
        width=r.width;height=r.height;}
    return sky_glow_target_for_extent(width,height,glow_quality());
}
}
SkyGlowTarget sky_glow_target(){g_target=wanted();g_target_quality=glow_quality();return g_target;}
SkyGlowTarget sky_glow_reduce(const SkyGlowTarget& t){
    return {t.width*2u,t.height*2u};
}
bool sky_glow_target_stale(){const auto t=wanted();return g_target_quality!=glow_quality()||t.width!=g_target.width||t.height!=g_target.height;}
void sky_glow_quad(std::vector<std::uint8_t>& q,std::uint32_t x1,std::uint32_t y2,std::uint32_t x3,std::uint32_t y3){
    const float w=float(g_target.width),h=float(g_target.height);
    for(const auto [at,v]:{std::pair{x1,w},std::pair{y2,h},std::pair{x3,w},std::pair{y3,h}})
        if(at+4u<=q.size())std::memcpy(q.data()+at,&v,4);
}
}
