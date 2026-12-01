#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>

namespace outrun::platform {
struct PcAnimationBlendValue {
    std::uint32_t frame{};
    std::array<float,4> constant{};
};
// Four authored animation samples account for the repeated coastal blends.
// Exact keys include the arithmetic environment; overflow simply replaces an
// entry. The caller still validates and reads the current source on every use.
class PcAnimationBlendCache {
    struct Entry {std::uint32_t sample{},environment{};PcAnimationBlendValue value;};
    std::array<Entry,4> entries_{};
    unsigned size_{},next_{};
public:
    static constexpr bool finite(std::uint32_t sample){return (sample&0x7f800000u)!=0x7f800000u;}
    bool find(std::uint32_t sample,unsigned environment,PcAnimationBlendValue& result)const{
        if(!finite(sample))return false;
        for(unsigned i=0;i<size_;++i)if(entries_[i].sample==sample&&entries_[i].environment==environment){
            result=entries_[i].value;return true;
        }
        return false;
    }
    void remember(std::uint32_t sample,unsigned environment,const PcAnimationBlendValue& result){
        if(!finite(sample))return;
        entries_[next_]={sample,environment,result};next_=(next_+1u)%entries_.size();
        if(size_<entries_.size())++size_;
    }
};
static_assert(sizeof(PcAnimationBlendCache)<=128,"Animation reuse must remain small and allocation-free");

#if OR2_GAMEPLAY_DIAGNOSTICS
inline std::atomic<std::uint64_t> g_animation_blend_samples{},g_animation_blend_computations{},g_animation_blend_hits{};
class PcAnimationBlendObservation {
    bool enabled_{};
    std::uint64_t samples_{},computations_{},hits_{};
public:
    explicit PcAnimationBlendObservation(bool enabled):enabled_(enabled){}
    // Flush state copies used by intrusive validation are snapshots, not owners
    // of additional observed work. Only the executing instance publishes totals.
    PcAnimationBlendObservation(const PcAnimationBlendObservation&){}
    ~PcAnimationBlendObservation(){if(enabled_&&samples_){
        g_animation_blend_samples.fetch_add(samples_,std::memory_order_relaxed);
        g_animation_blend_computations.fetch_add(computations_,std::memory_order_relaxed);
        g_animation_blend_hits.fetch_add(hits_,std::memory_order_relaxed);
    }}
    void sample(){if(enabled_)++samples_;}
    void computed(){if(enabled_)++computations_;}
    void hit(){if(enabled_)++hits_;}
};
inline void pc_animation_blend_report(std::FILE* file,bool enabled){
    if(file)std::fprintf(file,"[animation blend] enabled=%u observed-samples=%llu computations=%llu reused=%llu; cumulative diagnostic work-counter observations, not milliseconds\n",
        unsigned(enabled),(unsigned long long)g_animation_blend_samples.load(std::memory_order_relaxed),
        (unsigned long long)g_animation_blend_computations.load(std::memory_order_relaxed),
        (unsigned long long)g_animation_blend_hits.load(std::memory_order_relaxed));
}
#else
struct PcAnimationBlendObservation {
    explicit PcAnimationBlendObservation(bool){}
    void sample(){}void computed(){}void hit(){}
};
inline void pc_animation_blend_report(std::FILE*,bool){}
#endif
}
