#pragma once
#include "platform/pc_native_scene_inverse.hpp"
#include "platform/pc_native_scene_boundary_profile.hpp"
#include <cstdint>
#include <cstdio>
#include <array>
#include <chrono>
#include <cstdlib>
namespace outrun::platform {
enum class PcSceneCpuPhase:unsigned {Select,SeedPolicy,SeedInputs,SeedPass,SeedHistory,Owner,Instance,Reserve,Commit,Journal,Boundary,Count};
enum class PcSceneRefusal:unsigned {OverrideBank,OverrideObject,NoSource,InstanceFlags,Palette,Morph,Selection,Capability,Seed,Publication,Program,
    FixedMode,MissingBaseLayer,ExtraLayers,Coordinates,BackendProgram,Capacity,Instance,OverrideCapability,Reservation,Allocation,Count};
inline bool pc_scene_cpu_profile_enabled()noexcept{
#if (defined(OR2_GAMEPLAY_DIAGNOSTICS)&&OR2_GAMEPLAY_DIAGNOSTICS)||defined(OR2_DEV_REPLAY)||defined(OR2_DEV_HOST_HOOKS)
    static const bool enabled=[]{const auto* value=std::getenv("OR2_NATIVE_SCENE_CPU_PROFILE");return value&&*value&&*value!='0';}();return enabled;
#else
    return false;
#endif
}
struct PcSceneCpuCounter {std::uint64_t calls{},nanoseconds{};};
struct PcSceneRefusalSite {std::uint32_t resource{},object{},mesh{},pass{},reason{};std::uint64_t count{};};
struct PcNativeSceneStats {
    std::uint64_t queue_requests{},queue_eligible{},context_refusals{},transport_unavailable{};
    std::uint64_t batches{},instances{},draws{},fallbacks{},refusals{},boundaries{},world_derivations{},colour_derivations{},override_refusals{},owner_cache_hits{};
    std::array<PcSceneCpuCounter,unsigned(PcSceneCpuPhase::Count)> cpu{};
    std::array<std::uint64_t,unsigned(PcSceneRefusal::Count)> refused{};
    std::array<PcSceneRefusalSite,512> refusal_sites{};
    std::uint64_t refusal_sites_overflow{},source_preflight_refusals{};
};
inline PcNativeSceneStats& pc_native_scene_stats(){static PcNativeSceneStats value;return value;}
class PcSceneCpuScope {
    using Clock=std::chrono::steady_clock;PcSceneCpuCounter* counter_{};Clock::time_point start_;
public:
    explicit PcSceneCpuScope(PcSceneCpuPhase phase){if(pc_scene_cpu_profile_enabled()){counter_=&pc_native_scene_stats().cpu[unsigned(phase)];start_=Clock::now();}}
    ~PcSceneCpuScope(){if(counter_){counter_->nanoseconds+=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start_).count());++counter_->calls;}}
};
inline void pc_scene_refusal(PcSceneRefusal reason,std::uint32_t resource,std::uint32_t object,std::uint32_t mesh,unsigned pass)noexcept{
    auto& stats=pc_native_scene_stats();++stats.refusals;
    if(!pc_scene_cpu_profile_enabled())return;
    ++stats.refused[unsigned(reason)];
    auto hash=(resource*40503u)^(object*2654435761u)^(mesh*257u)^(pass<<4u)^unsigned(reason);
    for(unsigned probe=0;probe<stats.refusal_sites.size();++probe){auto& site=stats.refusal_sites[(hash+probe)%stats.refusal_sites.size()];
        if(!site.count){site={resource,object,mesh,pass,unsigned(reason),1u};return;}
        if(site.resource==resource&&site.object==object&&site.mesh==mesh&&site.pass==pass&&site.reason==unsigned(reason)){++site.count;return;}
    }
    ++stats.refusal_sites_overflow;
}
inline void pc_native_scene_report(std::FILE* output,bool enabled){
    const auto& s=pc_native_scene_stats();
    pc_scene_inverse_report(output,"producer",pc_scene_producer_inverse_stats());
    pc_scene_boundary_report(output,pc_scene_cpu_profile_enabled());
    std::fprintf(output,"[native scene source preflight] refused_before_seed=%llu\n",(unsigned long long)s.source_preflight_refusals);
    std::fprintf(output,"[native scene] enabled=%u queue_requests=%llu eligible=%llu context_refusals=%llu transport_unavailable=%llu batches=%llu instances=%llu draws=%llu fallbacks=%llu refusals=%llu boundaries=%llu worlds=%llu colours=%llu overrides_refused=%llu owner_cache_hits=%llu\n",
        unsigned(enabled),(unsigned long long)s.queue_requests,(unsigned long long)s.queue_eligible,(unsigned long long)s.context_refusals,
        (unsigned long long)s.transport_unavailable,(unsigned long long)s.batches,(unsigned long long)s.instances,(unsigned long long)s.draws,
        (unsigned long long)s.fallbacks,(unsigned long long)s.refusals,(unsigned long long)s.boundaries,
        (unsigned long long)s.world_derivations,(unsigned long long)s.colour_derivations,(unsigned long long)s.override_refusals,(unsigned long long)s.owner_cache_hits);
    if(!pc_scene_cpu_profile_enabled())return;
    static constexpr const char* phases[]{"select","seed_policy","seed_inputs","seed_pass","seed_history","owner","instance","reserve","commit","journal","boundary"};
    static constexpr const char* refusals[]{"override_bank","override_object","no_source","instance_flags","palette","morph","selection","capability","seed","publication","program",
        "fixed_mode","missing_base_layer","extra_layers","coordinates","backend_program","capacity","instance","override_capability","reservation","allocation"};
    for(unsigned k=0;k<s.cpu.size();++k)if(s.cpu[k].calls)std::fprintf(output,"[native scene cpu] phase=%s calls=%llu total_ms=%.6f us_call=%.6f\n",phases[k],
        (unsigned long long)s.cpu[k].calls,double(s.cpu[k].nanoseconds)*1e-6,double(s.cpu[k].nanoseconds)*1e-3/double(s.cpu[k].calls));
    for(unsigned k=0;k<s.refused.size();++k)if(s.refused[k])std::fprintf(output,"[native scene refusal] reason=%s count=%llu\n",refusals[k],(unsigned long long)s.refused[k]);
    for(const auto& site:s.refusal_sites)if(site.count)std::fprintf(output,"[native scene refusal site] resource=%u object=%u mesh=%u pass=%u reason=%s count=%llu\n",
        site.resource,site.object,site.mesh,site.pass,refusals[site.reason],(unsigned long long)site.count);
    std::fprintf(output,"[native scene profile] intrusive=1 scope=producer_clock_samples site_overflow=%llu\n",(unsigned long long)s.refusal_sites_overflow);
}
}
