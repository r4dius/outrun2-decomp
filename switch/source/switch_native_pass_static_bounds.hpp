#pragma once
// Cold proof for the closed primitive frame set. Stream1 on a single-frame
// primitive is inherited source state and deliberately remains a runtime case.
#include <array>
#include <cstdint>
#include <limits>

namespace outrun::switch_runtime {
struct SwitchNativePassStaticBoundsInput {
    std::int32_t base{};
    std::uint32_t low{},high{},frames{},stride{},stream_mask{};
    std::array<std::uint32_t,2> ends{};
    std::array<std::uint64_t,4> bytes{};
};
struct SwitchNativePassStaticBoundsResult {
    bool valid{},sticky_stream1{};
    unsigned stage{~0u},frame{~0u};
    std::uint64_t required{};
};
inline SwitchNativePassStaticBoundsResult switch_native_pass_static_bounds(
        const SwitchNativePassStaticBoundsInput& in)noexcept{
    SwitchNativePassStaticBoundsResult out;
    if(!in.frames||in.frames>in.bytes.size()||!in.stride||(in.stream_mask&~3u)||in.low>in.high||
       std::int64_t(in.base)+in.low<0)return out;
    const auto last=std::uint64_t(std::int64_t(in.base)+in.high);
    out.sticky_stream1=in.frames==1u&&(in.stream_mask&2u);
    for(unsigned stage=0;stage<2u;++stage)if(in.stream_mask&(1u<<stage)){
        if(stage==1u&&out.sticky_stream1)continue;
        out.stage=stage;
        if(last>(std::numeric_limits<std::uint64_t>::max()-in.ends[stage])/in.stride)return out;
        out.required=last*in.stride+in.ends[stage];
        for(unsigned frame=0;frame<in.frames;++frame){out.frame=frame;if(out.required>in.bytes[frame])return out;}
    }
    out.valid=true;return out;
}
}
