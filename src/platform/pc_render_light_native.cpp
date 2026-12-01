#include "platform/pc_render_light_native.hpp"
#include "platform/structural_cpu_trials.hpp"
#include <cstdio>
#if defined(__SWITCH__) && defined(__aarch64__)
#include <arm_neon.h>
#endif
namespace outrun::platform {
namespace {PcRenderLightNativeStats stats;}
bool pc_render_light_native_supported() noexcept {
#if defined(__SWITCH__) && defined(__aarch64__)
    return true;
#else
    return false;
#endif
}
#if defined(__SWITCH__) && defined(__aarch64__)
using Vec=std::array<float,3>;using Matrix=std::array<float,16>;
bool pc_render_light_native(const Vec& v,const Matrix& inverse,Vec& out) noexcept {
    // Vectorized, bounded input guard once for this render constant. Never used
    // for physics, traversal, culling, LOD or an inverse-matrix decision.
    const float32x4_t a=vld1q_f32(inverse.data()),b=vld1q_f32(inverse.data()+4),c=vld1q_f32(inverse.data()+8);
    const auto magnitude=[](float32x4_t q){return vandq_u32(vreinterpretq_u32_f32(q),vdupq_n_u32(0x7fffffffu));};
    const float32x4_t direction{v[0],v[1],v[2],0.f};
    const auto bad_input=[&](float32x4_t q){const auto bits=magnitude(q);
        const auto maximum=uint32x4_t{0x40800000u,0x40800000u,0x40800000u,0u};
        return vorrq_u32(vcgtq_u32(bits,maximum),vandq_u32(vcltq_u32(bits,vdupq_n_u32(0x3b800000u)),vcgtq_u32(bits,vdupq_n_u32(0u))));};
    // Nonzero lanes lie in [2^-8,4]. Their exact product grid is no finer
    // than2^-62, so cancellation, squaring and accepted normalization cannot
    // introduce subnormal arithmetic. Ignored inverse column3 must be zero;
    // evaluating a discarded NaN/subnormal SIMD lane is not harmless.
    const auto bad=vorrq_u32(vorrq_u32(bad_input(a),bad_input(b)),vorrq_u32(bad_input(c),bad_input(direction)));
    if(vmaxvq_u32(bad))return false;
    float32x4_t transformed=vmulq_n_f32(a,v[0]);
    transformed=vfmaq_n_f32(transformed,b,v[1]);
    transformed=vfmaq_n_f32(transformed,c,v[2]);
    transformed=vsetq_lane_f32(0.f,transformed,3);
    const auto square=vmulq_f32(transformed,transformed);
    const float squared=(vgetq_lane_f32(square,0)+vgetq_lane_f32(square,1))+vgetq_lane_f32(square,2);
    if(!(squared>=0x1p-8f&&squared<=0x1p16f))return false;
    const float32x4_t s=vdupq_n_f32(squared);
    float32x4_t scale=vrsqrteq_f32(s);
    scale=vmulq_f32(scale,vrsqrtsq_f32(vmulq_f32(s,scale),scale));
    scale=vmulq_f32(scale,vrsqrtsq_f32(vmulq_f32(s,scale),scale));
    const auto normalized=vmulq_f32(transformed,scale);
    vst1_f32(out.data(),vget_low_f32(normalized));out[2]=vgetq_lane_f32(normalized,2);
    return true;
}

#else
bool pc_render_light_native(const std::array<float,3>&,const std::array<float,16>&,
    std::array<float,3>&) noexcept {return false;}
#endif
void pc_render_light_native_observe(bool available,std::uint64_t attempts,
    std::uint64_t accepted,std::uint64_t fallbacks) noexcept {
    if(!available){++stats.unavailable_flushes;return;}
    ++stats.flushes;stats.attempts+=attempts;stats.accepted+=accepted;stats.fallbacks+=fallbacks;
}
const PcRenderLightNativeStats& pc_render_light_native_stats() noexcept{return stats;}
std::string pc_render_light_native_report(){char text[384];
    const bool supported=pc_render_light_native_supported();
    std::snprintf(text,sizeof text,"[native light] supported=%u requested=%u enabled=%u flushes=%llu attempts=%llu accepted=%llu fallbacks=%llu unavailable_flushes=%llu",
        unsigned(supported),unsigned(g_render_light_native),unsigned(supported&&g_render_light_native),
        static_cast<unsigned long long>(stats.flushes),static_cast<unsigned long long>(stats.attempts),
        static_cast<unsigned long long>(stats.accepted),static_cast<unsigned long long>(stats.fallbacks),
        static_cast<unsigned long long>(stats.unavailable_flushes));return text;
}
}
