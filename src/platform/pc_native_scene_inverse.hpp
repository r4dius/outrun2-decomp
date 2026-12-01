#pragma once
#include "platform/pc_render_cpu_cache.hpp"
#include <cstdlib>
#include <cstdio>
namespace outrun::platform {
inline bool pc_scene_inverse_cache_enabled()noexcept{
    static const bool enabled=[]{const auto* value=std::getenv("OR2_NATIVE_SCENE_INVERSE_CACHE");return !value||*value!='0';}();return enabled;
}
inline PcWorldInverseCache::Counters* pc_scene_inverse_observer(PcWorldInverseCache::Counters& counters)noexcept{
#if (defined(OR2_GAMEPLAY_DIAGNOSTICS)&&OR2_GAMEPLAY_DIAGNOSTICS)||defined(OR2_DEV_REPLAY)||defined(OR2_DEV_HOST_HOOKS)
    return &counters;
#else
    (void)counters;return nullptr;
#endif
}
inline PcWorldInverseCache::Counters& pc_scene_producer_inverse_stats(){static PcWorldInverseCache::Counters counters;return counters;}
inline void pc_scene_inverse_report(std::FILE* output,const char* owner,const PcWorldInverseCache::Counters& counters){
    if(output)std::fprintf(output,"[native scene inverse] owner=%s enabled=%u requests=%llu hits=%llu calculations=%llu failure_hits=%llu raw_unprepared=%llu\n",owner,unsigned(pc_scene_inverse_cache_enabled()),
        (unsigned long long)counters.requests,(unsigned long long)counters.hits,(unsigned long long)counters.calculations,(unsigned long long)counters.failure_hits,(unsigned long long)counters.raw_unprepared);
}
}
