#pragma once
// Optimized, build-gated experiments. No settings are persisted and menus stay live.
#include "platform/pc_scenery_occlusion.hpp"   // diag scenery-occlusion
#include "enhancements/draw_distance.hpp"   // diag draw-span
#include "platform/performance_trials.hpp"   // diag vehicle-lod
#include <array>
#include <atomic>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <chrono>
#include <vector>
#include <unordered_map>
#include "system/runtime_attribution.hpp"
#include "system/cpu_input_liveness.hpp"
#include "platform/structural_cpu_trials.hpp"

#ifndef OR2_GAMEPLAY_DIAGNOSTICS
#define OR2_GAMEPLAY_DIAGNOSTICS 0
#endif
namespace outrun::platform::gameplay_diag {
inline constexpr bool Built=OR2_GAMEPLAY_DIAGNOSTICS!=0;
enum class Feature : unsigned {
    Render, World, Sky, Player, Traffic, Objects, Particles, Shadows, Reflections,
    Bloom, Hud, CourseEffects, GpuDraws, Composite, Simulation, PlayerUpdate,
    TrafficUpdate, CourseUpdate, EffectsUpdate, OtherUpdate, Preparation, Audio, Count
};
inline constexpr unsigned Count=unsigned(Feature::Count);
inline constexpr std::array<const char*,Count> Keys{{"render","world","sky","player","traffic","objects","particles","shadows","reflections",
    "bloom","hud","course-effects","gpu-draws","composite","simulation","player-update","traffic-update","course-update","effects-update","other-update","preparation","audio"}};
inline constexpr std::array<const char*,Count> Labels{{"SCENE CONSTRUCTION","WORLD DISPLAY","SKY DISPLAY","PLAYER DISPLAY","TRAFFIC DISPLAY","OTHER 3D DISPLAYS","PARTICLE DISPLAY","SHADOWS","REFLECTIONS",
    "BLOOM","RACE HUD","COURSE EFFECTS","GPU DRAW EMISSION","SCENE COMPOSITE","SIMULATION","PLAYER UPDATE","TRAFFIC UPDATE","COURSE UPDATE","EFFECT UPDATE","OTHER UPDATES","BANK PREPARATION","AUDIO MIX/DECODE"}};
constexpr std::uint64_t bit(Feature f){return std::uint64_t(1)<<unsigned(f);}
constexpr bool race_mode(unsigned mode){return mode==16u||mode==18u;}
inline std::atomic<std::uint64_t> requested{0},applied{0}; // bits disable work
// Independent coherent course-pass controls: rain, sun/query, course shadow,
// headlight. Traffic stencil shadows remain under their existing controls.
inline std::atomic<unsigned> course_requested{15},course_applied{15};
inline unsigned course_flags(unsigned flags,unsigned current_mode){
    if constexpr(Built)if(race_mode(current_mode))flags&=course_applied.load(std::memory_order_relaxed)|~15u;
    return flags;
}
inline bool course_wanted(unsigned flag){return (course_requested.load(std::memory_order_relaxed)&flag)!=0;}
inline bool course_allowed(unsigned flag,unsigned current_mode){return (course_flags(flag,current_mode)&flag)!=0;}
inline std::atomic<unsigned> mode{0};
inline std::atomic<bool> paused{false};
inline std::atomic<bool> control_ui{true};
inline std::atomic<bool> panel_visible{false};
inline std::atomic<bool> wireframe_supported{true};
inline std::atomic<unsigned> wireframe{0},wireframe_applied{0}; // Off, visible edges, all resident edges
inline std::atomic<bool> report_requested{false};
// Isolation remains live without per-object timers or work bookkeeping.
inline std::atomic<bool> timing{false},work_counters{false};
inline std::atomic<void(*)(unsigned)> profile_control{nullptr};
inline std::atomic<unsigned> profile_capabilities{0};
inline std::atomic<unsigned> configuration_revision{0};
inline unsigned applied_revision{};
inline std::atomic<unsigned> profile_selection{0};
// Applied at frame_begin, after the owner's pending-work fence/drain.
inline std::atomic<int> object_constants_request{-1},cull_groups_request{-1},cpu_inputs_request{-1};
inline std::atomic<int> surface_batches_request{-1},surface_cpu_request{-1},surface_validate_request{-1},surface_native_request{-1};
inline std::atomic<int> surface_index_compact_request{-1},surface_index_cache_request{-1};
inline std::atomic<int> surface_min_request{-1};
inline std::atomic<int> prepared_recipes_request{-1};
inline std::atomic<int> native_course_request{-1};
inline std::atomic<int> native_course_materials_request{-1};
inline std::atomic<int> native_course_submit_request{-1};
inline std::atomic<int> native_scene_submit_request{-1};
inline std::atomic<int> flat_nodes_request{-1};
inline std::atomic<int> material_control_request{-1};
inline std::atomic<int> identity_centres_request{-1};
inline std::atomic<int> native_light_request{-1};
inline std::atomic<int> pixel_uniforms_request{-1};
// A backend applies this optional shader trial only after its consumer fence.
inline std::atomic<int> world_depth_request{-1};
inline std::atomic<bool> world_depth_supported{false},world_depth_applied{false};
inline bool request_profile(unsigned selection){
    if constexpr(!Built)return false;
    const auto apply=profile_control.load(std::memory_order_acquire);
    if(!apply||(selection&~profile_capabilities.load()))return false;
    apply(selection);return true;
}

inline std::atomic<bool> track_resources{false};
inline auto& resource_bindings(){static std::unordered_map<std::uint32_t,std::uint64_t> values;return values;}
inline unsigned generation{},warmup{};
inline std::array<std::uint64_t,600> frame_ns{};
inline unsigned samples{},next_sample{};
inline std::uint64_t last_tick{};
inline auto& resource_values(){static std::array<std::string,9> values{{"Request a report","Unknown","Unknown","Unknown","Unknown","Unknown","Unknown","Unknown","Unknown"}};return values;}
inline thread_local unsigned draw_depth{},replay_depth{},preserve_ui{},control_ui_depth{};
// Freezing simulation changes update scheduling, not the submitted draw state.
// Every other isolation bit, including unknown future bits, keeps native
// surface batches on their complete original replay path.
constexpr bool surface_batch_mask_supported(std::uint64_t disabled_mask){
    return (disabled_mask&~bit(Feature::Simulation))==0;
}
inline bool surface_batch_diagnostics_allowed(){
    if constexpr(!Built)return true;
    return surface_batch_mask_supported(applied.load(std::memory_order_relaxed))&&
        course_applied.load(std::memory_order_relaxed)==15u&&
        wireframe_applied.load(std::memory_order_relaxed)==0u&&
        !track_resources.load(std::memory_order_relaxed)&&
        !(control_ui_depth&&!control_ui.load(std::memory_order_relaxed)&&!preserve_ui);
}
struct ReplayScope {ReplayScope(){if constexpr(Built)++replay_depth;}~ReplayScope(){if constexpr(Built)--replay_depth;}};
struct UiScope {explicit UiScope(bool keep){if constexpr(Built){menu=keep;on=keep&&control_ui.load();if(menu)++control_ui_depth;if(on)++preserve_ui;}}~UiScope(){if constexpr(Built){if(on)--preserve_ui;if(menu)--control_ui_depth;}}bool on{},menu{};};
// The inspector remains recoverable when scene and pause-UI draws are suppressed.
struct DebugUiScope {
    unsigned saved{};
    DebugUiScope(){if constexpr(Built){saved=control_ui_depth;control_ui_depth=0;++preserve_ui;}}
    ~DebugUiScope(){if constexpr(Built){--preserve_ui;control_ui_depth=saved;}}
};
struct Counters {
    std::atomic<std::uint64_t> nodes{0},outside{0},queued{0},queue_full{0},draws{0},primitives{0},draws_skipped{0};
    std::array<std::atomic<std::uint64_t>,Count> skipped{};
    std::array<std::atomic<std::uint64_t>,Count> cpu_ns{},calls{};
    std::atomic<std::uint64_t> observed_frames{0};
    std::atomic<std::uint64_t> control_plane_ns{0},control_plane_calls{0};
};
inline Counters counters;
inline bool work_enabled(){
    if constexpr(!Built)return false;
    return work_counters.load(std::memory_order_relaxed)&&race_mode(mode.load(std::memory_order_relaxed));
}
template<class Counter> inline void work_add(Counter& counter,std::uint64_t amount=1){
    if constexpr(Built)if(work_enabled())counter.fetch_add(amount,std::memory_order_relaxed);
}
inline void reset_counters(){
    counters.nodes=0;counters.outside=0;counters.queued=0;counters.queue_full=0;counters.draws=0;counters.primitives=0;counters.draws_skipped=0;counters.observed_frames=0;
    for(unsigned i=0;i<Count;++i){counters.skipped[i]=0;counters.cpu_ns[i]=0;counters.calls[i]=0;}
    resource_bindings().clear();
    counters.control_plane_ns=0;counters.control_plane_calls=0;
}
inline bool disabled(Feature f){
    if constexpr(!Built)return false;
    return race_mode(mode.load(std::memory_order_relaxed))&&(applied.load(std::memory_order_relaxed)&bit(f))!=0;
}
inline bool wireframe_all(){return Built&&race_mode(mode.load(std::memory_order_relaxed))&&wireframe_applied.load(std::memory_order_relaxed)==2u;}
inline bool wanted(Feature f){return (requested.load(std::memory_order_relaxed)&bit(f))==0;}
inline void enable(Feature f,bool on){if constexpr(Built){if(on)requested.fetch_and(~bit(f));else requested.fetch_or(bit(f));}}
inline void preset(unsigned p){
    if constexpr(Built){
        if(p==0&&wireframe.exchange(0)!=0)++configuration_revision;
        if(p==0&&course_requested.exchange(15)!=15u)++configuration_revision;
        std::uint64_t mask=0;
        if(p==1)mask=bit(Feature::GpuDraws);
        if(p==2)mask=bit(Feature::Render);
        if(p==3)mask=(std::uint64_t(1)<<Count)-1;
        if(p==4)mask=(std::uint64_t(1)<<Count)-1;
        if(control_ui.exchange(p!=4)!=(p!=4))++configuration_revision;
        requested.store(mask);
    }
}
inline bool skip(Feature f){
    if constexpr(!Built)return false;
    if(!disabled(f))return false;
    work_add(counters.skipped[unsigned(f)]);return true;
}
// Call after draining the render queues if pending() is true. The audio reader
// uses atomic flags; its own state is changed only under the existing audio lock.
inline bool pending(){return Built&&(requested.load()!=applied.load()||course_requested.load()!=course_applied.load()||configuration_revision.load()!=applied_revision);}
inline void frame_begin(unsigned current_mode,std::uint64_t now,bool pause=false){
    if constexpr(Built){
        if(const auto value=object_constants_request.load();value>=0)g_object_constants_lazy=value!=0;
        if(const auto value=cull_groups_request.load();value>=0)g_node_cull_groups=value!=0;
        if(const auto value=cpu_inputs_request.load();value>=0)cpu_inputs_set_lazy(value!=0);
        if(const auto value=surface_batches_request.load();value>=0)g_surface_batches=value!=0;
        if(const auto value=surface_cpu_request.load();value>=0)g_surface_batches_cpu_fast=value!=0;
        if(const auto value=surface_validate_request.load();value>=0)g_surface_batches_validate=value!=0;
        if(const auto value=surface_native_request.load();value>=0)g_surface_batches_native.store(value!=0,std::memory_order_relaxed);
        if(const auto value=surface_index_compact_request.load();value>=0)g_surface_index_compact=value!=0;
        if(const auto value=surface_index_cache_request.load();value>=0)g_surface_index_cache.store(value!=0,std::memory_order_relaxed);
        if(const auto value=surface_min_request.load();value==4||value==8||value==16)g_surface_min_records=unsigned(value);
        if(const auto value=prepared_recipes_request.load();value>=0)g_prepared_original_recipes=value!=0;
        if(const auto value=native_course_submit_request.load();value>=0)g_native_course_submission=value!=0;
        if(const auto value=native_scene_submit_request.load();value>=0)g_native_scene_submission=value!=0;
        if(const auto value=native_course_request.load();value>=0)g_native_course_preparation=value!=0;
        if(const auto value=native_course_materials_request.load();value>=0)g_native_course_materials=value!=0;
        if(const auto value=flat_nodes_request.load();value>=0)g_flat_node_preparation=value!=0;
        if(const auto value=material_control_request.load();value>=0)g_static_material_control=value!=0;
        if(const auto value=identity_centres_request.load();value>=0)g_identity_world_centres=value!=0;
        if(const auto value=native_light_request.load();value>=0)g_render_light_native=value!=0;
        if(const auto value=pixel_uniforms_request.load();value>=0)g_pixel_uniform_usage=value!=0;
        const unsigned previous=mode.exchange(current_mode);
        const bool previous_pause=paused.exchange(pause||current_mode==18u);
        const unsigned previous_course=course_applied.exchange(course_requested.load());
        const auto mask=requested.load();
        if(mask!=applied.load()||previous_course!=course_applied.load()||previous!=current_mode||previous_pause!=paused.load()||configuration_revision.load()!=applied_revision){
            applied_revision=configuration_revision.load();
            wireframe_applied=wireframe.load();
            applied.store(mask);++generation;warmup=60;samples=next_sample=0;last_tick=0;
            reset_counters();
            std::printf("[gameplay diagnostic] generation=%u mode=%u disabled=%llx warmup=60 paused=%u\n",generation,current_mode,(unsigned long long)mask,unsigned(paused.load()));
        }
        if(race_mode(current_mode)){
            ++counters.observed_frames;
            if(warmup)--warmup;
            else if(last_tick&&now>=last_tick){frame_ns[next_sample]=now-last_tick;next_sample=(next_sample+1)%frame_ns.size();samples=std::min<unsigned>(samples+1,frame_ns.size());}
            last_tick=now;
        }else last_tick=0;
    }
}
inline Feature display_feature(std::uint32_t callback,std::uint32_t event){
    if(event==390u)return Feature::World;
    if(event==391u)return Feature::Sky;
    if(callback==0x49f3e0u||callback==0x49f400u)return Feature::Player;
    if(callback==0x4879b0u||callback==0x4879d0u)return Feature::Traffic;
    if(callback==0x41bd10u)return Feature::Particles;
    if(callback==0x428170u||event==388u||event==389u)return Feature::Hud;
    return Feature::Objects;
}
// Lifecycle callbacks must never be skipped. Camera, race manager and HUD
// control are preserved so pause, Retry, Quit and the diagnostic UI remain live.
inline bool protected_control(unsigned event){return event==359u||event==385u||event==388u||event==389u||event>=398u;}
inline Feature control_feature(unsigned event){
    if(event==8u)return Feature::PlayerUpdate;
    if(event>=9u&&event<=31u)return Feature::TrafficUpdate;
    if(event==390u||event==391u)return Feature::CourseUpdate;
    if(event==386u||event==387u)return Feature::EffectsUpdate;
    return Feature::OtherUpdate;
}
inline bool skip_control(unsigned event,bool is_control){
    if constexpr(!Built)return false;
    if(!is_control||protected_control(event))return false;
    return skip(Feature::Simulation)||skip(control_feature(event));
}
inline bool gpu_draw(unsigned primitives){
    if constexpr(!Built)return true;
    if(!race_mode(mode.load(std::memory_order_relaxed)))return true;
    if(control_ui_depth&&!control_ui.load()){work_add(counters.draws_skipped);return false;}
    if(preserve_ui)return true;
    if(disabled(Feature::GpuDraws)||disabled(Feature::Render)){work_add(counters.draws_skipped);return false;}
    work_add(counters.draws);work_add(counters.primitives,primitives);return true;
}
// Evaluate at the producer. Replay never re-evaluates a different UI scope or
// counts the same packet twice; direct devices use the identical guard.
struct DrawScope {
    bool allowed{true};
    explicit DrawScope(unsigned primitives){if constexpr(Built){if(!draw_depth&&!replay_depth)allowed=gpu_draw(primitives);++draw_depth;}}
    ~DrawScope(){if constexpr(Built)--draw_depth;}
    explicit operator bool()const{return allowed;}
};
template<class ElapsedCounter,class CallCounter>
inline void elapsed_add(ElapsedCounter& elapsed,CallCounter& calls,std::uint64_t ns){
    elapsed.fetch_add(ns,std::memory_order_relaxed);calls.fetch_add(1,std::memory_order_relaxed);
}
struct CpuCounterSink {
    static void add(Feature feature,bool control_plane,std::uint64_t ns){
        if(control_plane)elapsed_add(counters.control_plane_ns,counters.control_plane_calls,ns);
        else elapsed_add(counters.cpu_ns[unsigned(feature)],counters.calls[unsigned(feature)],ns);
    }
};
// Clock and sink policies let the focused test count actual calls. The runtime
// alias uses direct steady_clock reads and atomic additions, with no callbacks.
template<class Clock=std::chrono::steady_clock,class Sink=CpuCounterSink>
struct BasicCpuScope {
    Feature feature;bool on{},control_plane{};typename Clock::time_point start{};
    explicit BasicCpuScope(Feature f,bool keep=false):feature(f),control_plane(keep){if constexpr(Built){on=race_mode(mode.load(std::memory_order_relaxed))&&timing.load(std::memory_order_relaxed);if(on)start=Clock::now();}}
    ~BasicCpuScope(){if constexpr(Built)if(on){const auto ns=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count());
        Sink::add(feature,control_plane,ns);}}
};
using CpuScope=BasicCpuScope<>;
inline void print_report(std::FILE* out=stdout){
    if constexpr(Built){
        std::fprintf(out,"[gameplay diagnostic] generation=%u mode=%u samples=%u warmup=%u; frame elapsed includes waits, not CPU cycles\n",generation,mode.load(),samples,warmup);
        if(samples){auto sorted=frame_ns;std::sort(sorted.begin(),sorted.begin()+samples);
            const auto percentile=[&](unsigned p){return double(sorted[(samples-1)*p/100])*1e-6;};
            std::fprintf(out,"[gameplay diagnostic] frame p50=%.3f p95=%.3f p99=%.3f max=%.3f ms\n",percentile(50),percentile(95),percentile(99),double(sorted[samples-1])*1e-6);}
        std::fprintf(out,"[gameplay diagnostic] wireframe=%u; 0 solid, 1 visible edges, 2 all resident draw sources\n",wireframe_applied.load());
        std::fprintf(out,"[gameplay diagnostic] control-ui=%u; controls remain live, display suppression is separate\n",unsigned(control_ui.load()));
        std::fprintf(out,"[gameplay course passes] enabled-mask=%u requested-mask=%u; race only, rain=1 sun-query=2 course-shadow=4 headlights=8\n",
            course_applied.load(),course_requested.load());
        const bool timed=timing.load(),counted=work_counters.load();
        std::fprintf(out,"[gameplay diagnostic] timing=%u counters=%u observed-frames=%llu; CPU scopes are inclusive elapsed, include warmup, and overlap when enabled\n",unsigned(timed),unsigned(counted),(unsigned long long)counters.observed_frames.load());
        std::fprintf(out,"[gameplay diagnostic] call-attribution=%u; per-service report counts include enabled periods only, dispatch and fault capture remain active\n",unsigned(runtime_attribution_enabled()));
        std::fprintf(out,"[gameplay world depth] supported=%u enabled=%u pending=%d; requested shader trial is distinct from accepted backend draws\n",
            unsigned(world_depth_supported.load()),unsigned(world_depth_applied.load()),world_depth_request.load());
        std::fprintf(out,"[gameplay flat nodes] enabled=%u pending=%d; construction coverage is reported separately\n",
            unsigned(g_flat_node_preparation),flat_nodes_request.load());
        std::fprintf(out,"[gameplay material control] enabled=%u pending=%d; direct kernel coverage is reported separately\n",
            unsigned(g_static_material_control),material_control_request.load());
        std::fprintf(out,"[gameplay identity centres] enabled=%u pending=%d; exact coordinate specialization coverage is separate\n",
            unsigned(g_identity_world_centres),identity_centres_request.load());
        std::fprintf(out,"[gameplay native light] requested=%u pending=%d; Switch kernel support and accepted work are reported separately\n",
            unsigned(g_render_light_native),native_light_request.load());
        std::fprintf(out,"[gameplay pixel uniforms] requested=%u pending=%d; final-module support and actual refreshes are separate\n",
            unsigned(g_pixel_uniform_usage),pixel_uniforms_request.load());
        std::fprintf(out,"[gameplay manager inputs] lazy=%u reference-worlds=%llu; reference only restores eager input construction\n",unsigned(cpu_inputs_lazy()),(unsigned long long)g_cpu_input_reference_worlds);
        std::fprintf(out,"[gameplay surface batches] enabled=%u cpu-fast=%u validate=%u native=%u; independent paths, no performance inference\n",
            unsigned(g_surface_batches),unsigned(g_surface_batches_cpu_fast),unsigned(g_surface_batches_validate),unsigned(g_surface_batches_native.load(std::memory_order_relaxed)));
        std::fprintf(out,"[gameplay surface selection] min-records=%u; shorter ordered runs retain original draws\n",g_surface_min_records);
        std::fprintf(out,"[gameplay surface work] runs=%llu records=%llu native=%llu reference=%llu splits=%llu cpu-draws-skipped=%llu cpu-worlds-skipped=%llu checks=%llu; cumulative totals\n",
            (unsigned long long)g_surface_batches_runs,(unsigned long long)g_surface_batches_records,
            (unsigned long long)g_surface_batches_native_runs.load(std::memory_order_relaxed),(unsigned long long)g_surface_batches_reference_runs.load(std::memory_order_relaxed),
            (unsigned long long)g_surface_batches_splits,(unsigned long long)g_surface_batches_cpu_draws_saved,
            (unsigned long long)g_surface_batches_cpu_worlds_saved,(unsigned long long)g_surface_batches_checks);
        std::fprintf(out,"[gameplay surface indices] compact=%u cache=%u hits=%llu checks=%llu encoded-words-skipped=%llu; cumulative totals\n",
            unsigned(g_surface_index_compact),unsigned(g_surface_index_cache.load(std::memory_order_relaxed)),
            (unsigned long long)g_surface_index_cache_hits.load(std::memory_order_relaxed),
            (unsigned long long)g_surface_index_cache_checks.load(std::memory_order_relaxed),
            (unsigned long long)g_surface_indices_saved.load(std::memory_order_relaxed));
        std::fprintf(out,"[gameplay CPU trials] object-constants=%u requested=%llu computed=%llu cull-groups=%u tested=%llu rejected=%llu nodes-skipped=%llu nodes-read=%llu\n",
            unsigned(g_object_constants_lazy),(unsigned long long)g_object_constants_requested,(unsigned long long)g_object_constants_computed,
            unsigned(g_node_cull_groups),(unsigned long long)g_node_cull_groups_tested,(unsigned long long)g_node_cull_groups_rejected,
            (unsigned long long)g_node_cull_groups_nodes_saved,(unsigned long long)g_node_cull_groups_nodes_read);
        if(timed)std::fprintf(out,"[gameplay control plane] cpu-ms=%.3f calls=%llu; lifecycle, camera, race/pause manager and UI remain active\n",double(counters.control_plane_ns.load())*1e-6,(unsigned long long)counters.control_plane_calls.load());
        else std::fprintf(out,"[gameplay control plane] cpu-ms=Disabled calls=Disabled; lifecycle, camera, race/pause manager and UI remain active\n");
        for(unsigned i=0;i<Count;++i){
            std::fprintf(out,"[gameplay feature] %s=%s skipped=",Keys[i],(applied.load()&(std::uint64_t(1)<<i))?"disabled":"enabled");
            if(counted)std::fprintf(out,"%llu",(unsigned long long)counters.skipped[i].load());else std::fprintf(out,"Disabled");
            if(timed)std::fprintf(out," cpu-ms=%.3f calls=%llu\n",double(counters.cpu_ns[i].load())*1e-6,(unsigned long long)counters.calls[i].load());
            else std::fprintf(out," cpu-ms=Disabled calls=Disabled\n");
        }
        if(counted)std::fprintf(out,"[gameplay work] nodes=%llu outside=%llu queued=%llu queue-full=%llu draws=%llu primitives=%llu suppressed-draws=%llu\n",
            (unsigned long long)counters.nodes.load(),(unsigned long long)counters.outside.load(),(unsigned long long)counters.queued.load(),(unsigned long long)counters.queue_full.load(),
            (unsigned long long)counters.draws.load(),(unsigned long long)counters.primitives.load(),(unsigned long long)counters.draws_skipped.load());
        else std::fprintf(out,"[gameplay work] Disabled; enable diag counters on to collect work counts\n");
        std::fflush(out);
    }
}
// One grammar shared by the in-game UI, host automation and native remote
// control. It is absent from ordinary builds, and never saves options.ini.
inline bool command(const char* text){
    if constexpr(!Built)return false;
    if(std::strcmp(text,"diag profile off")==0)return request_profile(0);
    if(std::strcmp(text,"diag profile cpu")==0)return request_profile(1);
    if(std::strcmp(text,"diag profile gpu")==0)return request_profile(2);
    if(std::strcmp(text,"diag profile both")==0)return request_profile(3);
    for(unsigned i=0;i<3;++i){const char* names[]{"diag wireframe off","diag wireframe visible","diag wireframe all"};
        if(std::strcmp(text,names[i])==0){if(i&&!wireframe_supported.load())return false;if(wireframe.exchange(i)!=i)++configuration_revision;return true;}}
    if(std::strcmp(text,"diag panel on")==0){if(!panel_visible.exchange(true))++configuration_revision;return true;}
    if(std::strcmp(text,"diag panel off")==0){if(panel_visible.exchange(false))++configuration_revision;return true;}
    if(std::strcmp(text,"diag bare")==0){preset(4);return true;}
    if(std::strcmp(text,"diag control-ui on")==0){if(!control_ui.exchange(true))++configuration_revision;return true;}
    if(std::strcmp(text,"diag control-ui off")==0){if(control_ui.exchange(false))++configuration_revision;return true;}
    if(std::strcmp(text,"diag world-depth on")==0||std::strcmp(text,"diag world-depth off")==0){
        if(!world_depth_supported.load())return false;
        world_depth_request=std::strcmp(text,"diag world-depth on")==0?1:0;++configuration_revision;return true;
    }
    if(std::strcmp(text,"diag report")==0){report_requested=true;return true;}
    if(std::strcmp(text,"diag reset")==0){++configuration_revision;return true;}
    if(std::strcmp(text,"diag timing on")==0){if(!timing.exchange(true))++configuration_revision;return true;}
    if(std::strcmp(text,"diag persistent-materials on")==0){native_course_materials_request=1;++configuration_revision;return true;}
    if(std::strcmp(text,"diag persistent-materials off")==0){native_course_materials_request=0;++configuration_revision;return true;}
    if(std::strcmp(text,"diag native-scene on")==0){native_course_submit_request=0;native_scene_submit_request=1;++configuration_revision;return true;}
    if(std::strcmp(text,"diag native-scene off")==0){native_scene_submit_request=0;++configuration_revision;return true;}
    if(std::strcmp(text,"diag native-course on")==0){native_course_submit_request=1;++configuration_revision;return true;}
    if(std::strcmp(text,"diag native-course off")==0){native_course_submit_request=0;++configuration_revision;return true;}
    if(std::strcmp(text,"diag persistent-course on")==0){native_course_request=1;++configuration_revision;return true;}
    if(std::strcmp(text,"diag persistent-course off")==0){native_course_request=0;++configuration_revision;return true;}
    if(std::strcmp(text,"diag timing off")==0){if(timing.exchange(false))++configuration_revision;return true;}
    if(std::strcmp(text,"diag counters on")==0){if(!work_counters.exchange(true))++configuration_revision;return true;}
    if(std::strcmp(text,"diag counters off")==0){if(work_counters.exchange(false))++configuration_revision;return true;}
    if(std::strcmp(text,"diag tracking on")==0){if(!track_resources.exchange(true))++configuration_revision;return true;}
    if(std::strcmp(text,"diag tracking off")==0){if(track_resources.exchange(false))++configuration_revision;return true;}
    if(std::strcmp(text,"diag attribution on")==0){const bool changed=!runtime_attribution_enabled();if(!runtime_attribution_set(true))return false;if(changed)++configuration_revision;return true;}
    if(std::strcmp(text,"diag attribution off")==0){const bool changed=runtime_attribution_enabled();if(!runtime_attribution_set(false))return false;if(changed)++configuration_revision;return true;}
    for(unsigned i=0;i<2;++i){
        const char* course_commands[4][2]{{"diag course-rain off","diag course-rain on"},
            {"diag course-sun off","diag course-sun on"},{"diag course-shadow off","diag course-shadow on"},
            {"diag course-headlights off","diag course-headlights on"}};
        for(unsigned pass=0;pass<4;++pass)if(std::strcmp(text,course_commands[pass][i])==0){
            const auto flag=1u<<pass;
            const auto old=i?course_requested.fetch_or(flag):course_requested.fetch_and(~flag);
            if(bool(old&flag)!=bool(i))++configuration_revision;
            return true;
        }
        const char* input_commands[]{"diag cpu-inputs off","diag cpu-inputs on"};
        if(std::strcmp(text,input_commands[i])==0){cpu_inputs_request=int(i);++configuration_revision;return true;}
        const char* object_commands[]{"diag object-constants off","diag object-constants on"};
        const char* group_commands[]{"diag cull-groups off","diag cull-groups on"};
        if(std::strcmp(text,object_commands[i])==0){object_constants_request=int(i);++configuration_revision;return true;}
        if(std::strcmp(text,group_commands[i])==0){cull_groups_request=int(i);++configuration_revision;return true;}
        const char* surface_commands[]{"diag surface-batches off","diag surface-batches on"};
        const char* surface_cpu_commands[]{"diag surface-cpu off","diag surface-cpu on"};
        const char* surface_validate_commands[]{"diag surface-validate off","diag surface-validate on"};
        const char* surface_native_commands[]{"diag surface-native off","diag surface-native on"};
        const char* compact_commands[]{"diag surface-index-compact off","diag surface-index-compact on"};
        const char* cache_commands[]{"diag surface-index-cache off","diag surface-index-cache on"};
        const char* recipe_commands[]{"diag prepared-recipes off","diag prepared-recipes on"};
        const char* flat_commands[]{"diag flat-nodes off","diag flat-nodes on"};
        const char* material_commands[]{"diag material-control off","diag material-control on"};
        const char* identity_commands[]{"diag identity-centres off","diag identity-centres on"};
        const char* native_light_commands[]{"diag native-light off","diag native-light on"};
        const char* pixel_uniforms_commands[]{"diag pixel-uniforms off","diag pixel-uniforms on"};
        if(std::strcmp(text,surface_commands[i])==0){surface_batches_request=int(i);++configuration_revision;return true;}
        if(std::strcmp(text,surface_cpu_commands[i])==0){surface_cpu_request=int(i);++configuration_revision;return true;}
        if(std::strcmp(text,surface_validate_commands[i])==0){surface_validate_request=int(i);++configuration_revision;return true;}
        if(std::strcmp(text,surface_native_commands[i])==0){surface_native_request=int(i);++configuration_revision;return true;}
        if(std::strcmp(text,compact_commands[i])==0){surface_index_compact_request=int(i);++configuration_revision;return true;}
        if(std::strcmp(text,cache_commands[i])==0){surface_index_cache_request=int(i);++configuration_revision;return true;}
        if(std::strcmp(text,recipe_commands[i])==0){prepared_recipes_request=int(i);++configuration_revision;return true;}
        if(std::strcmp(text,flat_commands[i])==0){flat_nodes_request=int(i);++configuration_revision;return true;}
        if(std::strcmp(text,material_commands[i])==0){material_control_request=int(i);++configuration_revision;return true;}
        if(std::strcmp(text,identity_commands[i])==0){identity_centres_request=int(i);++configuration_revision;return true;}
        if(std::strcmp(text,native_light_commands[i])==0){native_light_request=int(i);++configuration_revision;return true;}
        if(std::strcmp(text,pixel_uniforms_commands[i])==0){pixel_uniforms_request=int(i);++configuration_revision;return true;}
    }
    const char* minimum_commands[]{"diag surface-min 4","diag surface-min 8","diag surface-min 16"};
    constexpr int minimum_records[]{4,8,16};
    for(unsigned i=0;i<3;++i)if(std::strcmp(text,minimum_commands[i])==0){
        surface_min_request=minimum_records[i];++configuration_revision;return true;
    }
    if(std::strcmp(text,"diag scenery-occlusion off")==0){scenery_occlusion::allowed=false;return true;}   // pc_scenery_occlusion.hpp
    if(std::strcmp(text,"diag scenery-occlusion on")==0){scenery_occlusion::allowed=true;return true;}
    if(std::strncmp(text,"diag tiny-cull-mask ",20)==0){scenery_occlusion::tiny_cull_mask=unsigned(std::strtoul(text+20,nullptr,0));return true;}   // pc_scenery_occlusion.hpp
    if(std::strncmp(text,"diag tiny-cull-vehicles ",24)==0){scenery_occlusion::tiny_cull_vehicle_px=float(std::strtod(text+24,nullptr));return true;}
    if(std::strncmp(text,"diag tiny-cull ",15)==0){scenery_occlusion::tiny_cull_px=float(std::strtod(text+15,nullptr));return true;}   // pc_scenery_occlusion.hpp
    if(std::strncmp(text,"diag draw-span ",15)==0){enhancements::g_draw_distance_span=float(std::strtod(text+15,nullptr));return true;}   // draw_distance.hpp
    if(std::strncmp(text,"diag occlusion-interval ",24)==0){scenery_occlusion::tuned_interval=unsigned(std::strtoul(text+24,nullptr,10));return true;}
    if(std::strncmp(text,"diag occlusion-visible ",23)==0){scenery_occlusion::tuned_visible=unsigned(std::strtoul(text+23,nullptr,10));return true;}
    if(std::strcmp(text,"diag bloom-fusion off")==0){g_bloom_fusion_allowed=false;return true;}   // performance_trials.hpp
    if(std::strcmp(text,"diag bloom-fusion on")==0){g_bloom_fusion_allowed=true;return true;}
    if(std::strcmp(text,"diag bloom-one-pass off")==0){g_glow_one_pass_allowed=false;return true;}   // performance_trials.hpp
    if(std::strcmp(text,"diag query-newest off")==0){g_query_newest_answer=false;return true;}   // performance_trials.hpp
    if(std::strcmp(text,"diag query-newest on")==0){g_query_newest_answer=true;return true;}
    if(std::strcmp(text,"diag bloom-one-pass on")==0){g_glow_one_pass_allowed=true;return true;}
    if(std::strncmp(text,"diag vehicle-lod ",17)==0){   // other cars' distance models past N units (0: off), performance_trials.hpp
        char* end=nullptr;const auto n=std::strtoul(text+17,&end,10);
        if(end==text+17||*end||n>10000u)return false;
        g_vehicle_detail_distance=float(n);return true;}
    if(std::strcmp(text,"diag all on")==0){preset(0);return true;}
    if(std::strcmp(text,"diag gpu off")==0){preset(1);return true;}
    if(std::strcmp(text,"diag render off")==0){preset(2);return true;}
    if(std::strcmp(text,"diag minimal")==0){preset(3);return true;}
    if(std::strncmp(text,"diag solo ",10)==0){
        for(unsigned i=0;i<Count;++i)if(std::strcmp(text+10,Keys[i])==0){
            const auto f=Feature(i);std::uint64_t mask=(std::uint64_t(1)<<Count)-1;
            mask&=~bit(f);
            if(i>=unsigned(Feature::World)&&i<=unsigned(Feature::CourseEffects))mask&=~(bit(Feature::Render)|bit(Feature::GpuDraws)|bit(Feature::Composite));
            else if(i>=unsigned(Feature::PlayerUpdate)&&i<=unsigned(Feature::OtherUpdate))mask&=~bit(Feature::Simulation);
            else if(f!=Feature::Audio&&f!=Feature::Preparation)return false;
            requested=mask;return true;
        }
        return false;
    }
    for(unsigned i=0;i<Count;++i)for(const char* state:{"on","off"}){
        char expected[80];std::snprintf(expected,sizeof expected,"diag %s %s",Keys[i],state);
        if(std::strcmp(text,expected)==0){enable(Feature(i),state[1]=='n');return true;}}
    return false;
}
inline void host_environment(){
    if constexpr(Built){
        if(const char* text=std::getenv("OR2_GAMEPLAY_DIAG")){
            if(!command(text))std::fprintf(stderr,"[gameplay diagnostic] unknown OR2_GAMEPLAY_DIAG command\n");}
    }
}
// Deterministic desktop checks only. Frame commands share the live grammar;
// this does not install a second runtime or require a new executable name.
inline void host_frame(){
#if OR2_GAMEPLAY_DIAGNOSTICS && (defined(OR2_HOST_NRO)||defined(OR2_MAC_HOST)||defined(OR2_DEV_HOST_HOOKS))
    struct Script {
        std::vector<std::pair<unsigned,std::string>> entries;unsigned frame{},next{};
        Script(){if(const char* text=std::getenv("OR2_GAMEPLAY_DIAG_SCRIPT")){
            std::string source=text;std::size_t at=0;
            while(at<source.size()&&entries.size()<128){const auto end=source.find(';',at);const auto row=source.substr(at,end==std::string::npos?end:end-at);
                char* tail=nullptr;const auto number=std::strtoul(row.c_str(),&tail,10);
                if(tail!=row.c_str()&&*tail==':'&&number<=1000000u&&(entries.empty()||number>=entries.back().first))entries.emplace_back(unsigned(number),tail+1);
                else std::fprintf(stderr,"[gameplay diagnostic] invalid script entry: %s\n",row.c_str());
                if(end==std::string::npos)break;at=end+1;
            }
        }}
    };
    static Script script;
    while(script.next<script.entries.size()&&script.entries[script.next].first<=script.frame){const auto& item=script.entries[script.next++];
        std::printf("[gameplay command] frame=%u %s accepted=%u\n",script.frame,item.second.c_str(),unsigned(command(item.second.c_str())));}
    ++script.frame;
#endif
}
}
