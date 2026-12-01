#include "platform/gpu_free_ranges.hpp"
#include <cstdio>
#include <random>
#include <stdexcept>
using outrun::platform::GpuFreeRanges;
int main(){try{
    GpuFreeRanges pool;unsigned checks=0;
    auto check=[&](bool b){++checks;if(!b)throw std::runtime_error("GPU range reuse regression");};
    pool.give({0,0,4096});pool.give({1,0,4096});
    std::vector<GpuFreeRanges::Range> live;std::mt19937 rng(0x4096u);
    for(unsigned i=0;i<20000;++i){
        if(!live.empty()&&(rng()%3==0)){const auto at=rng()%live.size();pool.give(live[at]);live.erase(live.begin()+at);}
        else{GpuFreeRanges::Range r;const unsigned alignment=1u<<(rng()%9),size=1u+unsigned(rng()%512);
            if(pool.take(size,alignment,r)){
                check(r.offset%alignment==0&&r.offset+r.size<=4096&&r.size==size);
                for(const auto& other:live)check(r.block!=other.block||r.offset+r.size<=other.offset||other.offset+other.size<=r.offset);
                live.push_back(r);
            }
        }
    }
    for(const auto r:live)pool.give(r);
    GpuFreeRanges::Range a,b;
    check(pool.take(4096,4096,a)&&pool.take(4096,4096,b)&&a.block!=b.block&&a.offset==0&&b.offset==0);
    check(!pool.take(1,1,a));
    pool.give({7,0xfffff000u,4095});check(!pool.take(4096,4096,a));
    std::printf("GPU free ranges: %u alignment, overlap, coalescing and exhaustion checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}}
