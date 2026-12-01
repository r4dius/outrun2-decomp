#pragma once
// Bounded presentation intervals. Called only for an explicitly requested
// capture; no per-event clocks, allocation or file IO while collecting.
#include <algorithm>
#include <array>
#include <cstdint>

namespace outrun::vita_runtime {
struct FrameMetrics {
    static constexpr unsigned Capacity=2048;
    static constexpr std::uint64_t DurationUs=30000000;
    std::array<std::uint32_t,Capacity> intervals{};
    std::uint64_t first{},last{},elapsed{},record_us{},present_us{};
    unsigned count{},width{},height{},rate{};bool done{};
    static constexpr unsigned WorkCounters=19;
    std::array<std::uint64_t,WorkCounters> work{},previous_work{};
    // Called at the same completed-present boundary as sample(). Gaps re-anchor
    // without including menus or a different AA/size context in the work totals.
    void sample_work(const std::array<std::uint64_t,WorkCounters>& current,bool interval){
        if(interval)for(unsigned i=0;i<WorkCounters;++i)work[i]+=current[i]-previous_work[i];
        previous_work=current;
    }
    void context(unsigned w,unsigned h,unsigned cap){
        if(width==w&&height==h&&rate==cap)return;
        *this=FrameMetrics{};width=w;height=h;rate=cap;
    }
    void interrupt(){last=0;}
    bool sample(std::uint64_t now,std::uint64_t record,std::uint64_t present){
        if(done)return false;
        if(!last||now<=last){last=now;if(!first)first=now;return false;}
        const auto dt=now-last;last=now;
        intervals[count++]=std::uint32_t(std::min<std::uint64_t>(dt,UINT32_MAX));
        elapsed+=dt;record_us+=record;present_us+=present;
        done=elapsed>=DurationUs||count==Capacity;
        return done;
    }
    double fps()const{return elapsed?double(count)*1000000./double(elapsed):0.;}
    unsigned over(std::uint32_t us)const{
        unsigned n=0;for(unsigned i=0;i<count;++i)n+=intervals[i]>us;return n;
    }
    std::uint32_t percentile(unsigned p)const{
        if(!count)return 0;
        auto sorted=intervals;std::sort(sorted.begin(),sorted.begin()+count);
        const unsigned rank=std::max(1u,(count*std::min(p,100u)+99u)/100u);
        return sorted[rank-1u];
    }
};
}
