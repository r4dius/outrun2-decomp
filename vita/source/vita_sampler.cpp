// PS Vita sampling profiler. The registered game, render and audio threads
// keep the zones and profile scopes they are inside on a tag stack (system/perf.hpp: one store
// per scope, no clock read); this thread, on core 1, reads the stacks every 2000 us and counts,
// per tag, the samples where it is the innermost one (self) and where it is anywhere on the
// stack (total). Counts are written once, after the bounded capture has stopped.
// "sample-only" in vita-profile.txt captures the first 30 seconds of a race
// without enabling per-event timers or periodic timing/IO reports.
#include "vita_sampler.hpp"
#include "gl_display.hpp"
#include "system/perf.hpp"
#include "runtime/frame_profile.hpp"
#if OR2_VITA_OPT
#include "platform/render_worker.hpp"
#endif
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include <unordered_map>
#include <vector>
namespace outrun::vita_runtime {
namespace {
using platform::pc_sample_stack;
struct Count {std::uint64_t self{},total{};};
struct Counts {std::uint64_t samples{},idle{};std::unordered_map<std::uint64_t,Count> tags;};
#if OR2_VITA_OPT
constexpr unsigned SampleThreads=4;
#else
constexpr unsigned SampleThreads=2;
#endif
Counts g_counts[SampleThreads];
SceKernelThreadInfo g_thread_before[SampleThreads]{},g_thread_after[SampleThreads]{};
bool g_thread_valid[SampleThreads]{};
std::string g_path;
std::uint64_t g_start_steady{},g_end_steady{};
std::uint64_t steady_us(){return std::uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());}
unsigned g_interval=2000,g_duration=30000000;
std::uint32_t thread_register(){std::uint32_t t;__asm__ volatile("mrc p15, 0, %0, c13, c0, 3":"=r"(t));return t;}
std::string tag_name(std::uint64_t tag){
    char t[96];
    if(tag<(1ull<<32)){const auto* z=reinterpret_cast<const platform::PcPerfZone*>(std::uintptr_t(tag));return z&&z->name?z->name:"?";}
    const unsigned kind=unsigned(tag>>56),ev=unsigned((tag>>32)&0xffffffu),pc=unsigned(tag&0xffffffffu);
    static const char* renderer[]{"?","acquire image","PC fence wait","PC scene record","present","audio mix","renderer draw total",
        "PC scene render_frame","PC scene GPU time","PC device draws","audio state lock"};
    if(kind==runtime::ProfileRenderer)return std::string("renderer: ")+(pc<11u?renderer[pc]:"?");
    if(kind==4u){std::snprintf(t,sizeof t,"fn %08x",pc);return t;}
    if(kind==5u)return "(stack deeper than 128)";   // -finstrument-functions (OR2_VITA_INSTRUMENT)
    if(kind==runtime::ProfileDisplay&&ev>=0xfffeu)std::snprintf(t,sizeof t,"%s pc %06x",ev==0xffffu?"leaf":"display",pc);
    else std::snprintf(t,sizeof t,"%s event %u pc %06x",kind==runtime::ProfileEvent?"ctrl":"disp",ev,pc);
    return t;
}
void report(){
    std::FILE* f=std::fopen(g_path.c_str(),"ab");if(!f)return;
    static unsigned n=0;std::fprintf(f,"=== sampler report %u (every %u us; self = innermost scope, total = anywhere on the stack)\n",++n,g_interval);
    std::fprintf(f,"sample_window first_steady_us=%llu last_steady_us=%llu\n",(unsigned long long)g_start_steady,(unsigned long long)g_end_steady);
    static const char* names[4]{"main thread","GXM relay thread","CPU render worker","audio mixer"};
    for(unsigned i=0;i<SampleThreads;++i){
        auto& c=g_counts[i];if(!c.samples)continue;
        if(g_thread_valid[i])std::fprintf(f,"thread %s id=%d kernel_run_clocks_delta=%llu preempt_delta=%u affinity=%x; raw kernel clock units, not inferred CPU utilization\n",names[i],pc_sample_stack(i).kernel_id,
            (unsigned long long)(g_thread_after[i].runClocks-g_thread_before[i].runClocks),
            unsigned(g_thread_after[i].threadPreemptCount-g_thread_before[i].threadPreemptCount),unsigned(g_thread_after[i].currentCpuAffinityMask));
        std::fprintf(f,"--- %s: %llu samples, outside any scope %.1f%%\n",names[i],(unsigned long long)c.samples,100.0*double(c.idle)/double(c.samples));
        std::vector<std::pair<std::uint64_t,Count>> v(c.tags.begin(),c.tags.end());
        std::sort(v.begin(),v.end(),[](const auto& a,const auto& b){return a.second.self>b.second.self;});
        unsigned shown=0;
        for(const auto& [tag,k]:v){if(++shown>600)break;
            std::fprintf(f,"  self %5.1f%%  total %5.1f%%  %s\n",100.0*double(k.self)/double(c.samples),100.0*double(k.total)/double(c.samples),tag_name(tag).c_str());}
        c=Counts{};
    }
#if OR2_VITA_OPT
    platform::render_worker_report_sites(f);
#endif
    std::fclose(f);
}
int sampler_thread(SceSize,void*){
    for(unsigned i=0;i<SampleThreads;++i){auto& before=g_thread_before[i];before.size=sizeof before;
        g_thread_valid[i]=pc_sample_stack(i).kernel_id>=0&&sceKernelGetThreadInfo(pc_sample_stack(i).kernel_id,&before)>=0;}
    const std::uint64_t start=sceKernelGetProcessTimeWide();g_start_steady=steady_us();
    std::uint64_t seen[128];
    for(;;){
        sceKernelDelayThread(g_interval);
        for(unsigned i=0;i<SampleThreads;++i){
            auto& s=pc_sample_stack(i);if(!s.owner)continue;
            auto& c=g_counts[i];++c.samples;
            std::uint32_t d=s.depth;
            if(!d){++c.idle;continue;}
            if(d>128u){++c.tags[(5ull<<56)].self;continue;}   // deeper than the stack keeps: not attributed
            unsigned n=0;
            for(std::uint32_t k=0;k<d;++k){const std::uint64_t tag=s.tags[k];
                bool again=false;for(unsigned j=0;j<n;++j)if(seen[j]==tag){again=true;break;}
                if(again)continue;seen[n++]=tag;++c.tags[tag].total;}
            ++c.tags[std::uint64_t(s.tags[d-1])].self;
        }
        const auto now=sceKernelGetProcessTimeWide();
        if(now-start>=g_duration){
            g_end_steady=steady_us();
            // Stop sampling before doing any file IO. No recurring diagnostic
            // write interrupts the race and no sampler remains after capture.
            platform::pc_sampling()=false;
#if OR2_VITA_OPT
            platform::render_worker_capture_sites(false);
#endif
            for(unsigned i=0;i<SampleThreads;++i){auto& after=g_thread_after[i];after.size=sizeof after;
                g_thread_valid[i]=g_thread_valid[i]&&sceKernelGetThreadInfo(pc_sample_stack(i).kernel_id,&after)>=0;}
            report();
            return sceKernelExitDeleteThread(0);
        }
    }
    return 0;
}
}
void sampler_start(const std::string& path,unsigned interval_us,unsigned duration_us){
    if(platform::pc_sampling())return;
    g_path=path;
    g_interval=std::max(2000u,interval_us);g_duration=duration_us;
    pc_sample_stack(0).owner=thread_register();pc_sample_stack(0).kernel_id=sceKernelGetThreadId();
    // Above the main thread's priority (a lower number), so the samples keep their pace.
    const SceUID id=sceKernelCreateThread("or2 sampler",&sampler_thread,0x100000F0,0x10000,0,SCE_KERNEL_CPU_MASK_USER_1,nullptr);
    const int started=id<0?id:sceKernelStartThread(id,0,nullptr);
    if(started<0){if(id>=0)sceKernelDeleteThread(id);char t[80];std::snprintf(t,sizeof t,"sampler: thread not started (%08x)",unsigned(started));vita_trace(t);return;}
#if OR2_VITA_OPT
    platform::render_worker_capture_sites(true); // only arm after the bounded sampler starts
#endif
    if(std::FILE* f=std::fopen(path.c_str(),"wb"))std::fclose(f);
    platform::pc_sampling()=true;
    vita_trace("sampler started");
}
void sampler_register_render_thread(){pc_sample_stack(1).owner=thread_register();pc_sample_stack(1).kernel_id=sceKernelGetThreadId();}
void sampler_register_audio_thread(){
#if OR2_VITA_OPT
    pc_sample_stack(3).owner=thread_register();pc_sample_stack(3).kernel_id=sceKernelGetThreadId();
#endif
}
}
// -finstrument-functions hooks (OR2_VITA_INSTRUMENT): each instrumented function is a tag
// (kind 4, its address) while the sampler runs.
extern "C" {
__attribute__((no_instrument_function)) void __cyg_profile_func_enter(void* fn,void*){
    using namespace outrun::platform;
    if(auto* s=pc_sample_mine()){const std::uint32_t d=s->depth;if(d<128u)s->tags[d]=(4ull<<56)|std::uint32_t(reinterpret_cast<std::uintptr_t>(fn));s->depth=d+1u;}
}
__attribute__((no_instrument_function)) void __cyg_profile_func_exit(void*,void*){
    using namespace outrun::platform;
    if(auto* s=pc_sample_mine())s->depth=s->depth-1u;
}
}
namespace outrun::vita_runtime {
}
