#pragma once
// Port timing zones (development profile, not original code): named zones of
// the ported renderer sum their time and calls while pc_perf_enabled() is set
// (main sets it on race frames, like the frame profile). The report gives
// ms per race frame; zones nest, so a zone includes the zones it calls.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <new>
#include <type_traits>
#include <vector>
#include "system/cpu_attribution.hpp"
namespace outrun::platform {
struct PcPerfZone {
    const char* name;std::atomic<std::uint64_t> ticks{0},calls{0};
    explicit PcPerfZone(const char* n);
};
inline std::atomic<bool>& pc_perf_enabled(){static std::atomic<bool> on{false};return on;}
inline std::vector<PcPerfZone*>& pc_perf_zones(){static std::vector<PcPerfZone*> z;return z;}
inline std::mutex& pc_perf_registry_mutex(){static std::mutex m;return m;}
inline PcPerfZone::PcPerfZone(const char* n):name(n){
    std::lock_guard<std::mutex> lock(pc_perf_registry_mutex());pc_perf_zones().push_back(this);
}
inline void pc_perf_reset(){
    std::lock_guard<std::mutex> lock(pc_perf_registry_mutex());
    for(auto* z:pc_perf_zones()){z->ticks.store(0,std::memory_order_relaxed);z->calls.store(0,std::memory_order_relaxed);}
    cpu_attribution::reset();
}
#if defined(__aarch64__)
#if defined(__linux__)   // Linux traps the physical counter in user space (SIGILL); the virtual one is allowed.
inline std::uint64_t pc_perf_now(){std::uint64_t t;__asm__ volatile("mrs %0, cntvct_el0":"=r"(t));return t;}
#else
inline std::uint64_t pc_perf_now(){std::uint64_t t;__asm__ volatile("mrs %0, cntpct_el0":"=r"(t));return t;}
#endif
inline std::uint64_t pc_perf_freq(){std::uint64_t f;__asm__ volatile("mrs %0, cntfrq_el0":"=r"(f));return f;}
#else
inline std::uint64_t pc_perf_now(){return std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());}
inline std::uint64_t pc_perf_freq(){return 1000000000u;}
#endif
#if defined(__vita__)
// The PS Vita sampling profiler (vita/source/vita_sampler.cpp): each registered thread keeps the
// zones and profile scopes it is inside (tags, no clock read); a thread on another core reads
// them thousands of times a second. A thread is told apart by its TPIDRURO register (one load).
struct PcSampleStack {std::uint32_t owner{};volatile std::uint32_t depth{};volatile std::uint64_t tags[32]{};};
inline PcSampleStack& pc_sample_stack(unsigned i){static PcSampleStack s[2];return s[i];}
inline bool& pc_sampling(){static bool on=false;return on;}
inline PcSampleStack* pc_sample_mine(){
    if(!pc_sampling())return nullptr;
    std::uint32_t t;__asm__ volatile("mrc p15, 0, %0, c13, c0, 3":"=r"(t));
    for(unsigned i=0;i<2;++i)if(pc_sample_stack(i).owner==t)return &pc_sample_stack(i);
    return nullptr;
}
// Tags: a zone pointer (below 2^32) or a frame-profile key (its kind in bits 56..63).
inline PcSampleStack* pc_sample_push(std::uint64_t tag){
    auto* s=pc_sample_mine();if(!s)return nullptr;
    const std::uint32_t d=s->depth;if(d<32u)s->tags[d]=tag;s->depth=d+1u;return s;
}
inline void pc_sample_pop(PcSampleStack* s){if(s)s->depth=s->depth-1u;}
struct PcPerfScope {
    PcPerfZone* z;std::uint64_t t0;PcSampleStack* sampled;
#if OR2_GAMEPLAY_DIAGNOSTICS
    cpu_attribution::ScopeToken attributed{};
#endif
    explicit PcPerfScope(PcPerfZone* zone,cpu_attribution::Kind kind=cpu_attribution::Kind::Work):z(zone&&pc_perf_enabled().load(std::memory_order_relaxed)?zone:nullptr),t0(z?pc_perf_now():0u),
        sampled(zone?pc_sample_push(std::uint64_t(reinterpret_cast<std::uintptr_t>(zone))):nullptr){
#if OR2_GAMEPLAY_DIAGNOSTICS
        if(z)attributed=cpu_attribution::begin(z,z->name,t0,kind);
#else
        (void)kind;
#endif
    }
    explicit PcPerfScope(PcPerfZone& zone,cpu_attribution::Kind kind=cpu_attribution::Kind::Work):PcPerfScope(&zone,kind){}
    ~PcPerfScope(){pc_sample_pop(sampled);if(z){const auto end=pc_perf_now();
#if OR2_GAMEPLAY_DIAGNOSTICS
        cpu_attribution::end(attributed,end);
#endif
        z->ticks.fetch_add(end-t0,std::memory_order_relaxed);z->calls.fetch_add(1,std::memory_order_relaxed);}}
    PcPerfScope(const PcPerfScope&)=delete;PcPerfScope& operator=(const PcPerfScope&)=delete;
};
#else
struct PcPerfScope {
    PcPerfZone* z;std::uint64_t t0;
#if OR2_GAMEPLAY_DIAGNOSTICS
    static_assert(std::is_trivially_destructible_v<cpu_attribution::ScopeToken>);
    union {cpu_attribution::ScopeToken attributed;};
#endif
    explicit PcPerfScope(PcPerfZone* zone,cpu_attribution::Kind kind=cpu_attribution::Kind::Work):z(zone&&pc_perf_enabled().load(std::memory_order_relaxed)?zone:nullptr){
        if(z){
            t0=pc_perf_now();
#if OR2_GAMEPLAY_DIAGNOSTICS
            ::new(static_cast<void*>(&attributed)) cpu_attribution::ScopeToken(cpu_attribution::begin(z,z->name,t0,kind));
#else
            (void)kind;
#endif
        }
    }
    explicit PcPerfScope(PcPerfZone& zone,cpu_attribution::Kind kind=cpu_attribution::Kind::Work):PcPerfScope(&zone,kind){}
    ~PcPerfScope(){if(z){const auto end=pc_perf_now();
#if OR2_GAMEPLAY_DIAGNOSTICS
        cpu_attribution::end(attributed,end);
#endif
        z->ticks.fetch_add(end-t0,std::memory_order_relaxed);z->calls.fetch_add(1,std::memory_order_relaxed);}}
    PcPerfScope(const PcPerfScope&)=delete;PcPerfScope& operator=(const PcPerfScope&)=delete;
};
#endif
inline bool pc_perf_zone_needed(){
#if defined(__vita__)
    if(pc_sampling())return true;
#endif
    return pc_perf_enabled().load(std::memory_order_relaxed);
}
inline void pc_perf_report(std::FILE* f,std::uint64_t frames,bool reset=false){
    if(!f)return;
    if(!frames){cpu_attribution::report(f,pc_perf_freq(),frames);if(reset)cpu_attribution::reset();return;}
    struct Snapshot{const char* name;std::uint64_t ticks,calls;};
    std::vector<Snapshot> zones;
    {std::lock_guard<std::mutex> lock(pc_perf_registry_mutex());
     for(auto* z:pc_perf_zones())zones.push_back({z->name,
        reset?z->ticks.exchange(0,std::memory_order_relaxed):z->ticks.load(std::memory_order_relaxed),
        reset?z->calls.exchange(0,std::memory_order_relaxed):z->calls.load(std::memory_order_relaxed)});}
    std::sort(zones.begin(),zones.end(),[](const Snapshot& a,const Snapshot& b){return a.ticks>b.ticks;});
    const double ms=1000.0/double(pc_perf_freq());
    for(const auto& z:zones){
        if(z.calls)std::fprintf(f,"  zone %-30s %7.3f ms/frame  calls/frame %8.1f\n",z.name,
            double(z.ticks)*ms/double(frames),double(z.calls)/double(frames));
    }
    cpu_attribution::report(f,pc_perf_freq(),frames);
    if(reset)cpu_attribution::reset();
}
}
#define OR2_PERF_CAT2(a,b) a##b
#define OR2_PERF_CAT(a,b) OR2_PERF_CAT2(a,b)
#define OR2_PERF_ZONE(name) const ::outrun::platform::PcPerfScope OR2_PERF_CAT(or2_scope_,__LINE__)([]()->::outrun::platform::PcPerfZone* { \
    if(!::outrun::platform::pc_perf_zone_needed())return nullptr; \
    static ::outrun::platform::PcPerfZone zone(name);return &zone;}())
#define OR2_PERF_WAIT(name) const ::outrun::platform::PcPerfScope OR2_PERF_CAT(or2_wait_,__LINE__)([]()->::outrun::platform::PcPerfZone* { \
    if(!::outrun::platform::pc_perf_zone_needed())return nullptr; \
    static ::outrun::platform::PcPerfZone zone(name);return &zone;}(),::outrun::platform::cpu_attribution::Kind::Wait)
