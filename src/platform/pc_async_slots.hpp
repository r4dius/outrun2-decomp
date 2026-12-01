#pragma once
#include "platform/race_area_runtime.hpp"
#include <string_view>
namespace outrun::platform {
// Original 44F8B0 (in-flight equal file names), then 44F920 (free slot).
// A completed slot is not an in-flight duplicate. No free slot returns null.
inline std::uint32_t race_async_slot_index_44fd20(const NativeRaceAreaRuntime& area,std::string_view name){
    for(unsigned i=0;i<RaceAreaSlotCount;++i){const auto& s=area.slots[i];
        if(s.pc.word0&&s.pc.state!=4u&&s.name==name)return i;
    }
    for(unsigned i=0;i<RaceAreaSlotCount;++i)if(!area.slots[i].pc.word0)return i;
    return RaceAreaSlotCount;
}
}
