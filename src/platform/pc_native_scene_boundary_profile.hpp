#pragma once
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
namespace outrun::platform {
enum class PcSceneBoundaryPhase:unsigned {Reduce,Inverse,Object,Colour,Restore,PixelBlock,Count};
struct PcSceneBoundaryCounter {std::uint64_t calls{},nanoseconds{};};
inline auto& pc_scene_boundary_profile(){static std::array<PcSceneBoundaryCounter,unsigned(PcSceneBoundaryPhase::Count)> counters;return counters;}
class PcSceneBoundaryScope {
    using Clock=std::chrono::steady_clock;
    PcSceneBoundaryCounter* counter_{};Clock::time_point start_;
public:
    PcSceneBoundaryScope(PcSceneBoundaryPhase phase,bool enabled){if(enabled){counter_=&pc_scene_boundary_profile()[unsigned(phase)];start_=Clock::now();}}
    void finish(){if(counter_){counter_->nanoseconds+=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start_).count());++counter_->calls;counter_=nullptr;}}
    ~PcSceneBoundaryScope(){finish();}
};
inline void pc_scene_boundary_report(std::FILE* output,bool enabled){
    if(!output||!enabled)return;
    static constexpr const char* names[]{"reduce","inverse","object","colour","restore","pixel_block"};
    const auto& counters=pc_scene_boundary_profile();
    for(unsigned k=0;k<counters.size();++k){const auto& counter=counters[k];if(counter.calls)std::fprintf(output,"[native scene boundary cpu] phase=%s calls=%llu total_ms=%.6f us_call=%.6f\n",names[k],
        (unsigned long long)counter.calls,double(counter.nanoseconds)*1e-6,double(counter.nanoseconds)*1e-3/double(counter.calls));}
}
}
