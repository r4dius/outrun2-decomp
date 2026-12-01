#pragma once
// PS Vita (vita/opt): profiling zones named by a PC address, opened where a ported owner dispatches
// a call to another PC function ("traffic svc 4A2400"), so the sampling profiler (sample-only)
// and the timing profile ("zones" in vita-profile.txt: ms and calls per frame) split an owner's
// time by callee. Nothing is looked up in normal play (neither sampling nor zone timing on).
// Game-thread dispatchers only (one table, not locked).
#include "system/perf.hpp"
#include <cstdint>
#include <cstdio>
#include <optional>

namespace outrun::platform {
inline PcPerfZone* vita_call_zone(const char* prefix,std::uint32_t pc){
#if defined(__vita__)
    if(!pc_sampling()&&!pc_perf_enabled())return nullptr;
#else
    if(!pc_perf_enabled())return nullptr;
#endif
    struct Entry { const char* prefix; std::uint32_t pc; PcPerfZone* zone; };
    constexpr unsigned Size=2048;
    static Entry table[Size]{};
    unsigned h=((pc*2654435761u)^std::uint32_t(reinterpret_cast<std::uintptr_t>(prefix)))>>21;
    for(unsigned n=0;n<Size;++n,h=(h+1u)&(Size-1u)){
        auto& e=table[h];
        if(e.zone&&e.pc==pc&&e.prefix==prefix)return e.zone;
        if(!e.zone){
            char* name=new char[48];std::snprintf(name,48,"%s %06X",prefix,unsigned(pc));
            e={prefix,pc,new PcPerfZone(name)};return e.zone;   // never freed: the reports name them
        }
    }
    return nullptr;
}
struct VitaCallScope {
    std::optional<PcPerfScope> scope;
    VitaCallScope(const char* prefix,std::uint32_t pc){if(auto* z=vita_call_zone(prefix,pc))scope.emplace(*z);}
};
}
#define OR2_VITA_CALL_ZONE(prefix,pc) const ::outrun::platform::VitaCallScope OR2_PERF_CAT(or2_call_zone_,__LINE__)(prefix,pc)
