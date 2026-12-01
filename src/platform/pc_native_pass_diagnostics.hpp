#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>

namespace outrun::platform::native_pass_diagnostics {
#define OR2_NATIVE_PASS_EVENTS(X) \
 X(RouteSeen,route_seen) X(RouteDisabled,route_disabled) X(RouteAttempt,route_attempt) X(RouteMissingTransport,route_missing_transport) X(RouteAllocation,route_allocation) X(RouteReady,route_ready) \
 X(ContextSerial,context_serial) X(ContextProvider,context_provider) X(ContextGeometry,context_geometry) X(ContextGoalTrace,context_goal_trace) \
 X(ContextCensus,context_census) X(ContextWorker,context_worker) X(ContextFsr,context_fsr_capture) X(ContextSurfaceBatch,context_surface_batch) \
 X(ContextOrdered,context_ordered) X(ContextOrderedValidation,context_ordered_validation) X(ContextStaticMaterial,context_static_material) \
 X(ContextRecipes,context_recipes) X(ContextLazyConstants,context_lazy_constants) X(ContextNativeCourse,context_native_course) \
 X(ContextPerf,context_perf) X(ContextRuntimeAttribution,context_runtime_attribution) X(ContextCpuAttribution,context_cpu_attribution) \
 X(ContextOcclusion,context_occlusion) X(ContextIsolation,context_isolation) X(ContextPmtSkip,context_pmt_skip) X(ContextMirror,context_mirror) \
 X(PassAttempt,pass_attempt) X(PassPrepared,pass_prepared) X(PassCommitted,pass_committed) X(CommitRejected,commit_rejected) \
 X(Capabilities,capabilities) X(Provider,provider) X(Geometry,geometry) X(QueueCarry,queue_carry) \
 X(CatalogMissing,catalog_missing) X(CatalogPrograms,catalog_programs) X(CatalogEpoch,catalog_epoch) \
 X(Collect,collect) X(Empty,empty) X(Colours,colours) X(Seed,seed) X(Capacity,capacity) X(BuilderReset,builder_reset) X(BuilderReserve,builder_reserve) \
 X(Payload,payload) X(Palette,palette) X(Owner,owner) X(WorldMatrix,world_matrix) X(Animation,animation) X(PaletteMatrix,palette_matrix) \
 X(ColourCapability,colour_capability) X(Material,material) X(TextureBinding,texture_binding) X(AlternateMesh,alternate_mesh) \
 X(AlternateBank,alternate_bank) X(AlternateOwner,alternate_owner) X(OverrideCapacity,override_capacity) \
 X(BuilderBindings,builder_bindings) X(BuilderAppend,builder_append) X(CatalogOwner,catalog_owner) X(RuntimeRoleOwner,runtime_role_owner) \
 X(BuilderSeal,builder_seal) X(BackendPrepare,backend_prepare) X(Exception,exception)
enum class Event:unsigned {
#define OR2_NATIVE_PASS_ENUM(name,label) name,
    OR2_NATIVE_PASS_EVENTS(OR2_NATIVE_PASS_ENUM)
#undef OR2_NATIVE_PASS_ENUM
    Count
};
inline constexpr const char* names[]={
#define OR2_NATIVE_PASS_NAME(name,label) #label,
    OR2_NATIVE_PASS_EVENTS(OR2_NATIVE_PASS_NAME)
#undef OR2_NATIVE_PASS_NAME
};
#undef OR2_NATIVE_PASS_EVENTS
static_assert(sizeof(names)/sizeof(names[0])==unsigned(Event::Count));
#if defined(OR2_GAMEPLAY_DIAGNOSTICS) && OR2_GAMEPLAY_DIAGNOSTICS
inline constexpr bool Enabled=true;
#else
inline constexpr bool Enabled=false;
#endif
inline std::array<std::atomic<std::uint64_t>,unsigned(Event::Count)> counts{};
inline std::array<std::atomic<std::uint32_t>,unsigned(Event::Count)> details{};
inline void note(Event event,std::uint32_t detail=0)noexcept{
    if constexpr(Enabled){const auto index=unsigned(event);if(index>=unsigned(Event::Count))return;
        counts[index].fetch_add(1u,std::memory_order_relaxed);details[index].store(detail,std::memory_order_relaxed);}
}
inline std::uint64_t count(Event event)noexcept{
    if constexpr(Enabled)return counts[unsigned(event)].load(std::memory_order_relaxed);return 0u;
}
// Report independent cumulative atomic counters; no producer ledger or mutable
// Scene is read on a renderer/report thread. No new rendering fence is needed.
inline void report(std::FILE* output)noexcept{
    if constexpr(Enabled){if(!output)return;std::fputs("[native pass producer] cumulative=1",output);
        for(unsigned i=0;i<unsigned(Event::Count);++i){const auto value=counts[i].load(std::memory_order_relaxed);if(!value)continue;
            std::fprintf(output," %s=%llu",names[i],static_cast<unsigned long long>(value));
            const auto detail=details[i].load(std::memory_order_relaxed);if(detail)std::fprintf(output," %s_last_detail=%u",names[i],detail);}
        std::fputc('\n',output);}
}
}
