#pragma once
#include <array>
#include <chrono>
#include <cstdint>
namespace outrun::render::vulkan {
// Measure one draw out of 256. Rotating the phase each frame avoids always
// measuring the same material in a stationary scene. No logging or clocks
// are used by the other draws; statistics are read by the coarse reporter.
struct CpuPreparationProfile {
    enum Stage { Prepare,Scene,Uniforms,Textures,Geometry,History,Descriptors,Pass,Pipeline,Commands,Count };
    struct Counters {std::array<std::uint64_t,Count> ns{};std::uint64_t draws{},samples{};};
    Counters counters;
    bool enabled{};
    unsigned phase{};
    std::uint64_t timer_baseline_ns{};bool calibrated{};
    using Clock=std::chrono::steady_clock;
    struct Sample {
        CpuPreparationProfile* owner{};Clock::time_point last{};
        explicit Sample(CpuPreparationProfile* p=nullptr):owner(p){if(owner){++owner->counters.samples;last=Clock::now();}}
        void mark(Stage stage){if(owner){const auto now=Clock::now();
            const auto elapsed=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(now-last).count());
            owner->counters.ns[stage]+=elapsed>owner->timer_baseline_ns?elapsed-owner->timer_baseline_ns:0;last=now;}}
    };
    Sample begin(){
        if(!enabled)return Sample{};
        if(!calibrated){
            // The timer itself is relatively expensive on consoles. Remove
            // its minimum back-to-back cost before extrapolating to a frame.
            timer_baseline_ns=~std::uint64_t(0);
            for(unsigned i=0;i<32;++i){const auto a=Clock::now(),b=Clock::now();
                const auto ns=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(b-a).count());
                if(ns<timer_baseline_ns)timer_baseline_ns=ns;}
            calibrated=true;
        }
        ++counters.draws;return Sample{(phase++&255u)==0u?this:nullptr};
    }
    void next_frame(){phase+=17u;}
};
}
