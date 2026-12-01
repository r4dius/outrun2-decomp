#include "platform/records_owner_reset.hpp"
#include "platform/race_ghosts_runtime.hpp"
#include "platform/race_end_modes.hpp"
#include "platform/bulk_fallback.hpp"
#include <algorithm>
#include <stdexcept>
namespace outrun::platform {
std::uint32_t records_owner_reset_47f1e0(NativeGhostRuntime& owner,PcRaceContext& caller,const PcRaceCall& call){
    if(call.pc!=0x47f1e0u)throw std::invalid_argument("record reset: entry is not 47F1E0");
    if(!call.argc)throw std::invalid_argument("record reset: flag argument is absent");
    if(owner.fault)throw std::logic_error("record reset: owner has a latched fault");
    constexpr auto base=PcRecordState::BlockBase;
    constexpr auto end=PcRecordState::BlockEnd;
    for(const auto& r:caller.m.regions()){
        const auto lo=std::max<std::uint64_t>(base,r.base);
        const auto hi=std::min<std::uint64_t>(end,std::uint64_t(r.base)+r.size);
        if(lo>=hi)continue;
        if(!r.writable||!r.data||r.data+(lo-r.base)!=owner.records.block.data()+(lo-base))
            throw std::invalid_argument("record reset: incompatible prior record view");
    }
    struct Restore {
        PcRaceMemory& memory;std::size_t mark;
        ~Restore(){memory.release(mark);}
    } restore{caller.m,caller.m.mark()};
    caller.m.map(base,owner.records.block.data(),owner.records.block.size());
    return bulk_call(caller.m,caller.service,call,&caller.matrices,nullptr,&bulk_pure_callees());
}
}
