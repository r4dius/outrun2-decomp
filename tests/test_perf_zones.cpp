#include "system/perf.hpp"
#include <array>
#include <atomic>
#include <memory>
#include <thread>
#include <stdexcept>
namespace {void lazy_zone(){OR2_PERF_ZONE("lazy zone registration");}}
int main(){try{
    using namespace outrun::platform;
    PcPerfZone shared("shared audit test");
    std::array<std::unique_ptr<PcPerfZone>,8> local;
    std::array<std::thread,8> threads;
    std::atomic<unsigned> ready{0};std::atomic<bool> go{false};
    pc_perf_enabled()=true;
    for(unsigned i=0;i<threads.size();++i)threads[i]=std::thread([&,i]{
        ++ready;while(!go.load(std::memory_order_acquire))std::this_thread::yield();
        local[i]=std::make_unique<PcPerfZone>("registered from worker");
        for(unsigned n=0;n<10000u;++n){PcPerfScope a(shared);PcPerfScope b(*local[i]);}
    });
    while(ready!=threads.size())std::this_thread::yield();go.store(true,std::memory_order_release);
    for(auto& t:threads)t.join();pc_perf_enabled()=false;
    if(shared.calls.load()!=80000u)throw std::runtime_error("Concurrent scopes lost samples");
    for(const auto& zone:local)if(zone->calls.load()!=10000u)throw std::runtime_error("Worker zone count mismatch");
    const auto registered=pc_perf_zones();
    for(const auto& zone:local)if(std::count(registered.begin(),registered.end(),zone.get())!=1)
        throw std::runtime_error("Concurrent zone registration is incomplete");
    pc_perf_reset();
    if(shared.calls.load()!=0||shared.ticks.load()!=0)throw std::runtime_error("Audit reset retained old samples");
    {PcPerfScope ignored(shared);}
    if(shared.calls.load()!=0)throw std::runtime_error("Disabled profiling recorded samples");
    const auto before=pc_perf_zones().size();lazy_zone();
    if(pc_perf_zones().size()!=before)throw std::runtime_error("Disabled scope initialized a zone guard");
    pc_perf_enabled()=true;lazy_zone();lazy_zone();pc_perf_enabled()=false;
    if(pc_perf_zones().size()!=before+1||pc_perf_zones().back()->calls.load()!=2)
        throw std::runtime_error("Lazy scope registration or recording failed");
    std::puts("Performance zones: concurrent registration, 80000 shared scopes, reset and disabled mode passed");return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
