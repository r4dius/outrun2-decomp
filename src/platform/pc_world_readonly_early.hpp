#pragma once
// Early fragment tests retain alpha discard only while depth is read-only.
#include "platform/pc_shader_programs.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace outrun::platform {
struct PcWorldEarlyState {
    unsigned depth_enable{},depth_write{},stencil_enable{},fill_mode{},shade_mode{},colour_mask{};
    bool gameplay{},indexed{},main_target{},single_sample{},query_active{},per_sample{},diagnostic{};
};
inline bool pc_world_early_program_supported(const PcShaderProgram& pixel)noexcept{
    static constexpr std::array<std::uint32_t,4> expected{2u,45u,37u,43u};
    return pixel.version==0xffff0104u&&pixel.blobs.size()==expected.size()&&
        std::equal(pixel.blobs.begin(),pixel.blobs.end(),expected.begin());
}
inline bool pc_world_readonly_early_eligible(const PcShaderProgram& pixel,const PcWorldEarlyState& state)noexcept{
    return state.depth_enable==1u&&state.depth_write==0u&&state.stencil_enable==0u&&
        state.fill_mode==3u&&state.shade_mode==2u&&state.colour_mask<=15u&&
        state.gameplay&&state.indexed&&state.main_target&&state.single_sample&&!state.query_active&&
        !state.per_sample&&!state.diagnostic&&pc_world_early_program_supported(pixel);
}
// Validate the bounded single-program DKSH container before optional code enters
// dkShaderInitialize. Layout follows deko3d source/dksh.h. The generator separately
// proves the source has no depth/sample-mask export or memory side effects.
inline bool pc_world_early_module_valid(const std::uint8_t* bytes,std::size_t size)noexcept{
    if(!bytes||size<88u||size>65536u)return false;
    const auto word=[&](unsigned at){std::uint32_t value;std::memcpy(&value,bytes+at,4);return value;};
    const auto control=word(8),code=word(12),program=word(16);
    if(word(0)!=0x48534b44u||word(4)!=24u||word(20)!=1u||program!=24u||
       control<88u||(control&255u)||!code||(code&255u)||std::uint64_t(control)+code!=size)return false;
    if(word(program)!=1u||word(program+4)>=code||(word(program+4)&7u)||!word(program+8)||word(program+8)>255u)return false;
    if(word(program+12)>code||word(program+16)>code-word(program+12))return false;
    return bytes[program+25]==1u&&bytes[program+26]==0u&&bytes[program+27]==0u;
}
}
