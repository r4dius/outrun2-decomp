#pragma once
// Shared actual helper: only a known-open-write COLD registration refusal arms
// retry. Ordinary source writes never arm it. Zero is permanent epoch poison.
#include <atomic>
#include <cstdint>
#include <limits>
namespace outrun::switch_runtime {
class SwitchNativePassWriteEpoch final {
    std::atomic<bool> blocked_{false};
public:
    void blocked_by_open_write()noexcept{blocked_.store(true,std::memory_order_release);}
    bool known_close(std::atomic<std::uint64_t>& epoch)noexcept{
        if(!blocked_.exchange(false,std::memory_order_acq_rel))return false;
        auto old=epoch.load(std::memory_order_acquire);
        while(old){
            const auto next=old==std::numeric_limits<std::uint64_t>::max()?0u:old+1u;
            if(epoch.compare_exchange_weak(old,next,std::memory_order_acq_rel))return true;
        }
        return false;
    }
};
}
