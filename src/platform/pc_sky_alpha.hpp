#pragma once
// Alpha-output specialization of the exact retail sky shader family. Sampling,
// interpolated alpha and the alpha test are retained; texture opacity is unused.
#include "platform/pc_shader_programs.hpp"
#include <algorithm>
#include <array>

namespace outrun::platform {
struct PcSkyAlphaState {
    unsigned colour_write{},fog_mode{},fill_mode{},shade_mode{};
    unsigned source_blend{},destination_blend{},blend_operation{};
    bool main_target{},single_sample{},texture_2d{};
    bool query_active{},stencil{},diagnostic{},per_sample{},separate_alpha{};
};
inline bool pc_sky_alpha_programs_supported(const PcShaderProgram& vertex,const PcShaderProgram& pixel){
    static constexpr std::array<std::uint32_t,1> Vertex{70u};
    static constexpr std::array<std::uint32_t,4> Pixel{2u,15u,37u,43u};
    if(vertex.version!=0xfffe0101u||pixel.version!=0xffff0104u||vertex.blobs.size()!=Vertex.size()||pixel.blobs.size()!=Pixel.size()||
       !std::equal(vertex.blobs.begin(),vertex.blobs.end(),Vertex.begin())||
       !std::equal(pixel.blobs.begin(),pixel.blobs.end(),Pixel.begin()))return false;
    return true;
}
inline bool pc_sky_alpha_only_eligible(const PcShaderProgram& vertex,const PcShaderProgram& pixel,const PcSkyAlphaState& state){
    if(!pc_sky_alpha_programs_supported(vertex,pixel))return false;
    const auto blend=[](unsigned value){return (value>=1u&&value<=11u)||value==14u||value==15u;};
    return state.colour_write==8u&&state.fog_mode<=4u&&state.fill_mode==3u&&state.shade_mode==2u&&
        blend(state.source_blend)&&blend(state.destination_blend)&&state.blend_operation>=1u&&state.blend_operation<=5u&&
        state.main_target&&state.single_sample&&state.texture_2d&&!state.query_active&&!state.stencil&&
        !state.diagnostic&&!state.per_sample&&!state.separate_alpha;
}
}
