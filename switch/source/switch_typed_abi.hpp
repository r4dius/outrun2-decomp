#pragma once
// The typed renderer's GPU layout on the Switch: the layout shared by the native backends (render/typed_gpu_abi.hpp).
#include "render/typed_gpu_abi.hpp"
namespace outrun::switch_runtime {
namespace typed_abi=render::typed_gpu;

inline std::uint32_t instance_uniform_flags(const render::typed::InstanceStyle& style){
    return (style.mirrored?typed_abi::Mirrored:0u)|(style.near_glass?typed_abi::NearGlass:0u)|
           (style.near_part?typed_abi::NearPart:0u)|(style.reflection_sky?typed_abi::ReflectionSky:0u)|
           (style.reflection_sky_fade?typed_abi::ReflectionSkyFade:0u);
}

// The generator checks that the instance block reads only flags and weights.
// Matrix, palette and material selection still uses each draw's own indices.
inline bool same_instance_uniforms(const render::typed::Instance& a,const render::typed::Instance& b){
    return instance_uniform_flags(a.style)==instance_uniform_flags(b.style)&&
           std::memcmp(a.animation_weights.data(),b.animation_weights.data(),sizeof(float)*2u)==0;
}
}
