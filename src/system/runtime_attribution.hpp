#pragma once
// Optional per-service report counters. They do not participate in dispatch or
// fault handling, and are compiled out of ordinary shipped runtimes.
#include "system/dev_hooks.hpp"
#include <atomic>
#include <cstdint>

namespace outrun::platform {
#if defined(OR2_GAMEPLAY_DIAGNOSTICS) && OR2_GAMEPLAY_DIAGNOSTICS
inline constexpr bool RuntimeAttributionAvailable=true;
#else
inline constexpr bool RuntimeAttributionAvailable=!ReleaseBuild;
#endif
inline std::atomic<bool> g_runtime_attribution{OR2_ENV_ON("OR2_RUNTIME_ATTRIBUTION")};
inline bool runtime_attribution_enabled(){
    if constexpr(!RuntimeAttributionAvailable)return false;
    return g_runtime_attribution.load(std::memory_order_relaxed);
}
inline bool runtime_attribution_set(bool on){
    if constexpr(!RuntimeAttributionAvailable)return false;
    g_runtime_attribution.store(on,std::memory_order_relaxed);return true;
}
template<class Map> void runtime_attribution_count(Map& counts,std::uint32_t pc){
    if(runtime_attribution_enabled())++counts[pc];
}
template<class Map,class Key,class Value> void runtime_attribution_value(Map& values,Key key,Value value){
    if(runtime_attribution_enabled())values[key]=value;
}
}
