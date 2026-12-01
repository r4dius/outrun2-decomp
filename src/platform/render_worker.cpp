#include "system/port_fault.hpp"
#include "platform/render_worker.hpp"
#include "system/perf.hpp"
#include "runtime/frame_profile.hpp"
#include <chrono>
#if defined(_MSC_VER)
#include <intrin.h>
#endif
#if defined(__vita__)
#include <psp2/kernel/threadmgr.h>
#endif
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <map>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>

namespace outrun::platform {
std::atomic<bool> g_render_worker_running{false};
const void* g_render_worker_fence_site=nullptr;
#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)
void* g_render_worker_tls=nullptr;
#else
namespace {thread_local bool t_render_worker_thread=false;}
bool render_worker_thread(){return t_render_worker_thread;}
#endif
namespace render_worker_detail {
std::atomic<std::uint32_t> head{0},tail{0};
}
namespace {
using namespace render_worker_detail;
constexpr std::uint32_t RingSlots=4096;   // power of two
constexpr unsigned SpinRounds=2000;       // polls before a side sleeps
struct Worker {
    std::vector<Slot> ring=std::vector<Slot>(RingSlots);
    std::mutex m;
    std::condition_variable wake,idle;
    std::atomic<bool> worker_sleeping{false},main_waiting{false},stop{false},thread_alive{false};
    std::exception_ptr error;            // the first command failure, rethrown by the next fence
    std::uint32_t waits=0,commands=0;double wait_ms=0;
    std::atomic<bool> capture_sites{false};
    std::atomic<std::uint64_t> busy_ticks{0};   // stutter log: the worker's command time since the last main-thread wait
    bool site_trace=std::getenv("OR2_RENDER_WORKER_SITES")!=nullptr;std::uint32_t site_waits=0;
    std::map<std::intptr_t,std::pair<std::uint32_t,double>> sites;
    std::map<std::pair<std::intptr_t,std::uint64_t>,std::pair<std::uint32_t,double>> site_scopes;   // (site, game-thread scope)
};
Worker& worker(){static Worker* w=new Worker;return *w;}   // never destroyed: the thread may outlive main
inline void cpu_relax(){
#if defined(__arm__)||defined(__aarch64__)
    __asm__ __volatile__("yield");
#elif defined(__x86_64__)||defined(__i386__)
    __builtin_ia32_pause();
#endif
}
void run(void*){
#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)
    {void* t;__asm__("mrs %0, tpidrro_el0":"=r"(t));g_render_worker_tls=t;}
#else
    t_render_worker_thread=true;
#endif
#if defined(__vita__)
    std::uint32_t thread_id;__asm__ volatile("mrc p15, 0, %0, c13, c0, 3":"=r"(thread_id));
    pc_sample_stack(2).owner=thread_id;pc_sample_stack(2).kernel_id=sceKernelGetThreadId();
#endif
    auto& w=worker();
    for(;;){
        const std::uint32_t t=tail.load(std::memory_order_relaxed);
        if(t==head.load(std::memory_order_acquire)){
            if(w.stop.load(std::memory_order_acquire))break;
            bool got=false;
            for(unsigned k=0;k<SpinRounds&&!got;++k){cpu_relax();got=t!=head.load(std::memory_order_acquire);}
            if(got)continue;
            std::unique_lock<std::mutex> lock(w.m);
            w.worker_sleeping.store(true,std::memory_order_seq_cst);
            w.wake.wait(lock,[&]{return t!=head.load(std::memory_order_seq_cst)||w.stop.load();});
            w.worker_sleeping.store(false,std::memory_order_relaxed);
            continue;
        }
        Slot& s=w.ring[t&(RingSlots-1u)];
        const bool timed=outrun::runtime::frame_profile_hitches();const std::uint64_t c0=timed?OR2_PROFILE_TICK():0u;
        try{s.run(s.buffer);}catch(...){OR2_PORT_FAULT();std::lock_guard<std::mutex> g(w.m);if(!w.error)w.error=std::current_exception();}
        if(timed)w.busy_ticks.fetch_add(OR2_PROFILE_TICK()-c0,std::memory_order_relaxed);
        s.destroy(s.buffer);
        tail.store(t+1u,std::memory_order_seq_cst);
        ++w.commands;
        if(w.main_waiting.load(std::memory_order_seq_cst)&&t+1u==head.load(std::memory_order_acquire)){
            std::lock_guard<std::mutex> lock(w.m);w.idle.notify_all();}
    }
    w.thread_alive.store(false);
    std::lock_guard<std::mutex> lock(w.m);w.idle.notify_all();
}
// The main thread waits until tail reaches `target` (spin, then sleep).
void wait_tail(std::uint32_t target){
    auto& w=worker();
    for(unsigned k=0;k<SpinRounds;++k){if(tail.load(std::memory_order_acquire)==target)return;cpu_relax();}
    std::unique_lock<std::mutex> lock(w.m);
    w.main_waiting.store(true,std::memory_order_seq_cst);
    w.idle.wait(lock,[&]{return tail.load(std::memory_order_seq_cst)==target||!w.thread_alive.load();});
    w.main_waiting.store(false,std::memory_order_relaxed);
}
}
namespace render_worker_detail {
Slot& acquire(){
    const std::uint32_t h=head.load(std::memory_order_relaxed);
    if(h-tail.load(std::memory_order_acquire)>=RingSlots){   // full: wait for one slot
        OR2_PERF_WAIT("traversal ring wait");
        auto& w=worker();
        const std::uint64_t h0=outrun::runtime::frame_profile_hitches()?OR2_PROFILE_TICK():0u;
        while(h-tail.load(std::memory_order_acquire)>=RingSlots){
            if(w.worker_sleeping.load()){std::lock_guard<std::mutex> lock(w.m);w.wake.notify_one();}
            cpu_relax();
        }
        if(h0)outrun::runtime::hitch_frame().add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,3022u,0u),OR2_PROFILE_TICK()-h0);   // stutter log "ev3022": ring full
    }
    return worker().ring[h&(RingSlots-1u)];
}
void publish(){
    head.store(head.load(std::memory_order_relaxed)+1u,std::memory_order_seq_cst);
    auto& w=worker();
    if(w.worker_sleeping.load(std::memory_order_seq_cst)){std::lock_guard<std::mutex> lock(w.m);w.wake.notify_one();}
}
}
RenderWorkerRequest& render_worker_request(){static RenderWorkerRequest r;return r;}
RenderWorkerViewMirror& render_worker_view_mirror(){static RenderWorkerViewMirror m;return m;}
void render_worker_start(void (*spawn)(void (*entry)(void*),void* arg)){
    if constexpr(!RenderWorkerAvailable)throw std::logic_error("Render traversal worker is disabled in this build");
    auto& w=worker();
    if(w.thread_alive.load())return;
    w.stop.store(false);w.thread_alive.store(true);render_worker_view_mirror().valid=false;render_worker_view_mirror().inverse_valid=false;
    g_render_worker_running=true;
    if(spawn)spawn(run,nullptr);
    else std::thread(run,nullptr).detach();
}
void render_worker_stop(){
    if constexpr(!RenderWorkerAvailable)return;
    auto& w=worker();
    if(!w.thread_alive.load())return;
    render_worker_fence_slow();
    g_render_worker_running=false;
    {std::lock_guard<std::mutex> lock(w.m);w.stop.store(true);w.wake.notify_all();}
    std::unique_lock<std::mutex> lock(w.m);
    w.idle.wait(lock,[&]{return !w.thread_alive.load();});
}
bool render_worker_active(){return render_worker_running()&&worker().thread_alive.load();}
void render_worker_fence_slow(){
    if constexpr(!RenderWorkerAvailable)return;
    if(render_worker_thread())return;
    auto& w=worker();
    const std::uint32_t target=head.load(std::memory_order_relaxed);
    if(tail.load(std::memory_order_acquire)!=target){
        OR2_PERF_WAIT("render worker fence");
        const auto t0=std::chrono::steady_clock::now();
        const std::uint64_t h0=outrun::runtime::frame_profile_hitches()?OR2_PROFILE_TICK():0u;
        wait_tail(target);
        if(h0){   // stutter log "ev3020": the main thread's wait, "ev3021": the worker's command time up to it
            auto& h=outrun::runtime::hitch_frame();
            h.add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,3020u,0u),OR2_PROFILE_TICK()-h0);
            h.add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,3021u,0u),w.busy_ticks.exchange(0,std::memory_order_relaxed));
        }
        const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
        ++w.waits;w.wait_ms+=ms;
        if(w.site_trace||w.capture_sites.load(std::memory_order_relaxed)){
            std::lock_guard<std::mutex> sites_lock(w.m);   // OR2_RENDER_WORKER_SITES: the code that had to wait (return addresses, relative to this function)
#if defined(_MSC_VER)
            // MSVC exposes the immediate return address; the GCC level-one
            // diagnostic below is not a portable intrinsic.
            const void* return_address=_ReturnAddress();
#else
            static const bool caller=[]{const char* p=std::getenv("OR2_RENDER_WORKER_SITES");return p&&p[0]=='2';}();   // =2: one frame further up
            const void* return_address=caller?__builtin_return_address(1):__builtin_return_address(0);
#endif
            if(g_render_worker_fence_site)return_address=g_render_worker_fence_site;   // a device getter's caller
            const auto ra=reinterpret_cast<std::intptr_t>(return_address)-reinterpret_cast<std::intptr_t>(&render_worker_fence_slow);
            auto& e=w.sites[ra];++e.first;e.second+=ms;
            {std::uint64_t scope=0;   // the waiting thread's innermost profiling scope (Vita sampler tags)
#if defined(__vita__)
             if(auto* st=pc_sample_mine()){const std::uint32_t d=st->depth<=32u?st->depth:32u;if(d>=2u)scope=st->tags[d-2u];}   // below the fence's own zone
#endif
             auto& f=w.site_scopes[{ra,scope}];++f.first;f.second+=ms;}
            if(w.site_trace&&++w.site_waits%5000u==0u){
                std::fprintf(stderr,"render worker waits:");for(auto& [a,v]:w.sites)std::fprintf(stderr," %lx:%u/%.1fms",(long)a,v.first,v.second);
                std::fputc(10,stderr);w.sites.clear();}
        }
    }
    std::exception_ptr e;
    {std::lock_guard<std::mutex> lock(w.m);e=w.error;w.error=nullptr;}
    if(e)std::rethrow_exception(e);
}
void render_worker_capture_sites(bool enabled){
    if constexpr(!RenderWorkerAvailable)return;
    auto& w=worker();w.capture_sites.store(false,std::memory_order_relaxed);
    std::lock_guard<std::mutex> lock(w.m);if(enabled){w.sites.clear();w.site_scopes.clear();}w.capture_sites.store(enabled,std::memory_order_relaxed);
}
void render_worker_report_sites(std::FILE* file){
    if constexpr(!RenderWorkerAvailable)return;
    auto& w=worker();std::lock_guard<std::mutex> lock(w.m);
    std::fprintf(file,"render fence callers: signed offsets from render_worker_fence_slow, completed waits in capture\n");
    for(const auto& [a,v]:w.sites)std::fprintf(file,"  offset=%ld waits=%u wall_ms=%.3f\n",long(a),v.first,v.second);
    std::fprintf(file,"render fence callers by game-thread scope\n");
    for(const auto& [k,v]:w.site_scopes){
        const auto tag=k.second;char name[96];
        if(!tag)std::snprintf(name,sizeof name,"(none)");
        else if(tag<(1ull<<32)){const auto* z=reinterpret_cast<const PcPerfZone*>(std::uintptr_t(tag));std::snprintf(name,sizeof name,"zone %s",z&&z->name?z->name:"?");}
        else std::snprintf(name,sizeof name,"kind %u event %u pc %06x",unsigned(tag>>56),unsigned((tag>>32)&0xffffffu),unsigned(tag&0xffffffffu));
        std::fprintf(file,"  offset=%ld scope=%s waits=%u wall_ms=%.3f\n",long(k.first),name,v.first,v.second);
    }
}
void render_worker_take_stats(std::uint32_t& waits,double& wait_ms,std::uint32_t& commands){
    if constexpr(!RenderWorkerAvailable){waits=0;wait_ms=0;commands=0;return;}
    auto& w=worker();std::lock_guard<std::mutex> lock(w.m);
    waits=w.waits;wait_ms=w.wait_ms;commands=w.commands;w.waits=0;w.wait_ms=0;w.commands=0;
}
}
