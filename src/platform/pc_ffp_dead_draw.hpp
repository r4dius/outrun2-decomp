#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace outrun::platform {
inline bool ffp_diffuse_texture_pair(std::uint32_t a,std::uint32_t b){
    return (a==0u&&b==2u)||(a==2u&&b==0u);
}
inline bool ffp_zero_alpha_vertices(const void* data,std::uint32_t vertices,std::uint32_t stride){
    if(stride!=28u||!data||!vertices)return false;
    const auto* bytes=static_cast<const std::uint8_t*>(data);
    for(std::uint32_t i=0;i<vertices;++i){
        const auto* v=bytes+std::size_t(i)*stride;std::uint32_t colour;std::memcpy(&colour,v+16,4);
        if(colour>>24)return false;
        for(unsigned at: {0u,4u,8u,12u,20u,24u}){
            float x;std::memcpy(&x,v+at,4);if(!std::isfinite(x)||(at==12u&&!(x>0.f)))return false;
        }
    }
    return true;
}

// Strict identity proof for one common UI layout. The backend must guarantee
// finite normalized texture samples. A zero source alpha under SRCALPHA with
// ONE/INVSRCALPHA destinations and ADD preserves every target channel. Depth,
// stencil and near-fade alpha writes are excluded; unknown stage cascades fall
// back. This does not remove visible translucency or read texture contents.
template<class Render,class Stages>
inline bool ffp_zero_alpha_up_can_skip(const Render& render,const Stages& stage,
    std::uint32_t pixel_shader,std::uint32_t fvf,const void* data,std::uint32_t vertices,std::uint32_t stride,bool samples_observed){
    if(samples_observed||pixel_shader||fvf!=0x144u)return false;
    if((render[7]&&render[14])||render[52]||render[28]||render[206]||render[26]||render[194]||
       !render[27]||render[19]!=5u||(render[20]!=2u&&render[20]!=6u)||render[171]!=1u)return false;
    const auto& s=stage[0];
    if(s[1]!=4u||s[4]!=4u||stage[1][1]>1u||s[28]==5u)return false;
    return ffp_diffuse_texture_pair(s[2],s[3])&&ffp_diffuse_texture_pair(s[5],s[6])&&
           ffp_zero_alpha_vertices(data,vertices,stride);
}
}
