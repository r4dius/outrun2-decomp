#pragma once
// Included after the native robot, traffic and AREA owner declarations.
// A temporary negative-membership proof; no retained pointer or layout cache.
namespace outrun::platform {
struct RobotRacerPrefixCounters {
    std::uint64_t attempts{},eligible{},empty{},noncanonical{},lazy_refused{},overlap_refused{};
    std::uint64_t prefix_regions{},original_membership_calls{},negative_scans_omitted{};
};
inline bool robot_racer_prefix_absent(const NativeRuntimeContext& c,const PcRaceMemory& memory,
        const PcRaceMemory& area,bool enabled,RobotRacerPrefixCounters* stats=nullptr){
    if(!enabled)return false;
    if(stats)++stats->attempts;
    // A fill callback could mutate later tokens or the robot's mapped prefix.
    if(area.current_prefix_view().reads_may_fill){if(stats)++stats->lazy_refused;return false;}
    std::uint64_t lo=~std::uint64_t{},hi=0;
    for(std::uint32_t i=0;i<26u;++i){
        const auto event=0x11au+i;const auto& slot=c.event_state.slots[event];
        if((slot.flags&3u)!=2u)continue;
        const auto expected=std::uint64_t(NativeRaceTraffic::ObjectWorkBase)+std::uint64_t(event)*NativeRaceTraffic::ObjectWorkSlot;
        if(!slot.work_token||slot.work_token!=expected){if(stats)++stats->noncanonical;return false;}
        lo=std::min(lo,expected);hi=std::max(hi,expected+0x3f4u);
    }
    static_assert(0x3f4u<=NativeRaceTraffic::ObjectWorkSlot,"Racer imports must occupy disjoint canonical slots");
    static_assert(0x799b38ull+0x133ull*0x3cull+4ull<NativeRaceTraffic::ObjectWorkBase,"Racer record cells must stay outside object work");
    if(!hi){if(stats)++stats->empty;return false;}
    const auto prefix=memory.current_prefix_view();
    for(std::size_t k=0;k<prefix.size;++k){
        if(stats)++stats->prefix_regions;
        const auto& r=prefix.data[k];
        if(r.size&&std::uint64_t(r.base)<hi&&lo<std::uint64_t(r.base)+r.size){if(stats)++stats->overlap_refused;return false;}
    }
    // The loop only appends disjoint scalar cells and canonical work slots.
    // Its AREA mapped()/at() calls and map_const() cannot invoke callbacks.
    if(stats)++stats->eligible;return true;
}
inline bool robot_racer_prefix_mapped(const PcRaceMemory& memory,std::uint32_t work,bool absent,
        RobotRacerPrefixCounters* stats=nullptr){
    if(absent){if(stats)++stats->negative_scans_omitted;return false;}
    if(stats)++stats->original_membership_calls;
    return memory.mapped(work,0x3f4u);
}
}
