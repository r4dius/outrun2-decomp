// Development sampling profiler, see sampler.hpp.
// While the game thread is suspended only its registers and the top of its stack are
// copied (no call that may take a lock the suspended thread holds: loader, heap, function
// tables); the stack is unwound afterwards on the copy, with the thread running again.
#include "sampler.hpp"
#include <windows.h>
#include <psapi.h>
#include <timeapi.h>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <mutex>
#include <thread>
#include <vector>
namespace outrun::windows_runtime {
namespace {
constexpr unsigned Depth=24;
constexpr std::size_t StackCopy=48*1024;
struct Sample { std::uint32_t frame; std::uint32_t depth; std::uint64_t pc[Depth]; };
std::vector<Sample> g_samples;
std::atomic<bool> g_run{false};
std::atomic<unsigned> g_frame{0};
HANDLE g_target{};
ULONG_PTR g_stack_low{},g_stack_high{};
std::thread g_thread;
std::string g_path;
// One unwind step on a context whose stack lives in the copy; false when it cannot go on
// (a module unloaded since the sample, a bad leaf guess: any fault ends the stack).
// leaf: no function table entry, the caller pops the return address itself.
bool step(CONTEXT& c,bool& leaf){
    __try{
        DWORD64 image=0;auto* f=RtlLookupFunctionEntry(c.Rip,&image,nullptr);
        leaf=f==nullptr;if(leaf)return true;
        void* data=nullptr;DWORD64 frame=0;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER,image,c.Rip,f,&c,&data,&frame,nullptr);
    }
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
    return true;
}
// Unwinds a context whose stack was copied to `copy` (original addresses [rsp, rsp+size)).
void unwind(CONTEXT c,const std::uint8_t* copy,std::uint64_t rsp,std::size_t size,Sample& s){
    const auto base_copy=reinterpret_cast<std::uint64_t>(copy);
    auto to_copy=[&](std::uint64_t a){return a>=rsp&&a<rsp+size?a-rsp+base_copy:a;};
    auto in_copy=[&](std::uint64_t a){return a>=base_copy&&a+8<=base_copy+size;};
    c.Rsp=to_copy(c.Rsp);c.Rbp=to_copy(c.Rbp);
    while(s.depth<Depth&&c.Rip&&in_copy(c.Rsp)){
        s.pc[s.depth++]=c.Rip;
        bool leaf=false;
        if(!step(c,leaf))break;
        if(leaf){c.Rip=*reinterpret_cast<const DWORD64*>(c.Rsp);c.Rsp+=8;continue;}
        c.Rbp=to_copy(c.Rbp);   // a frame register restored from the stack holds an original address
    }
}
std::mutex g_target_mutex;
void loop(){
    timeBeginPeriod(1);
    std::vector<std::uint8_t> copy(StackCopy);
    while(g_run.load(std::memory_order_relaxed)){
        Sleep(1);
        std::lock_guard<std::mutex> target(g_target_mutex);
        if(SuspendThread(g_target)==DWORD(-1))break;
        CONTEXT c{};c.ContextFlags=CONTEXT_CONTROL|CONTEXT_INTEGER;
        std::size_t size=0;std::uint64_t rsp=0;
        const bool ok=GetThreadContext(g_target,&c)!=0;
        if(ok&&c.Rsp>=g_stack_low&&c.Rsp<g_stack_high){
            rsp=c.Rsp;size=std::min<std::size_t>(StackCopy,std::size_t(g_stack_high-rsp));
            std::memcpy(copy.data(),reinterpret_cast<const void*>(rsp),size);
        }
        ResumeThread(g_target);
        if(!ok||!size)continue;
        Sample s{};s.frame=g_frame.load(std::memory_order_relaxed);
        unwind(c,copy.data(),rsp,size,s);
        if(g_samples.size()<g_samples.capacity())g_samples.push_back(s);
    }
    timeEndPeriod(1);
}
}
void sampler_start(){
    const char* p=std::getenv("OR2_WINDOWS_SAMPLE");if(!p||g_run)return;
    g_path=p;g_samples.reserve(600000);
    GetCurrentThreadStackLimits(&g_stack_low,&g_stack_high);
    DuplicateHandle(GetCurrentProcess(),GetCurrentThread(),GetCurrentProcess(),&g_target,
        THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT|THREAD_QUERY_INFORMATION,FALSE,0);
    g_run=true;g_thread=std::thread(loop);
}
void sampler_target_this_thread(){
    if(!g_run)return;
    std::lock_guard<std::mutex> target(g_target_mutex);
    CloseHandle(g_target);
    GetCurrentThreadStackLimits(&g_stack_low,&g_stack_high);
    DuplicateHandle(GetCurrentProcess(),GetCurrentThread(),GetCurrentProcess(),&g_target,
        THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT|THREAD_QUERY_INFORMATION,FALSE,0);
}
void sampler_frame(unsigned frame){g_frame.store(frame,std::memory_order_relaxed);}
void sampler_stop(){
    if(!g_run)return;
    g_run=false;g_thread.join();CloseHandle(g_target);
    std::FILE* f=std::fopen(g_path.c_str(),"w");if(!f)return;
    // Modules first (base, size, path), then one line per sample: frame then the stack.
    HMODULE mods[512];DWORD bytes=0;
    if(EnumProcessModules(GetCurrentProcess(),mods,sizeof mods,&bytes))
        for(unsigned i=0;i<bytes/sizeof(HMODULE)&&i<512u;++i){MODULEINFO mi{};char name[MAX_PATH]{};
            GetModuleInformation(GetCurrentProcess(),mods[i],&mi,sizeof mi);GetModuleFileNameA(mods[i],name,MAX_PATH);
            std::fprintf(f,"M %llx %lx %s\n",(unsigned long long)reinterpret_cast<std::uintptr_t>(mi.lpBaseOfDll),mi.SizeOfImage,name);}
    for(const auto& s:g_samples){std::fprintf(f,"S %u",s.frame);for(unsigned i=0;i<s.depth;++i)std::fprintf(f," %llx",(unsigned long long)s.pc[i]);std::fputc(10,f);}
    std::fclose(f);
}
}
