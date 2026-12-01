#include "platform/pc_scene_services.hpp"
#include "platform/pc_effect_pipeline.hpp"
#include "platform/pc_render_texture_state.hpp"
#include "platform/pc_render_raster.hpp"
#include "platform/pc_render_viewport.hpp"
#include "runtime/frame_profile.hpp"   // stutter log key ev3010 (development)
#include "platform/pc_render_light_native.hpp"
#include <cfenv>
#include "platform/pc_static_material_control.hpp"
#include "platform/pc_native_course.hpp"
#include "platform/pc_native_course_runtime.hpp"
#include "platform/pc_native_material_runtime.hpp"
#include "platform/pc_native_scene_producer.hpp"
#include "platform/pc_native_pass_producer.hpp"
#include "enhancements/fsr_motion.hpp"
#include <memory>
#include <unordered_map>
#include "system/port_fault.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/arcade_models.hpp"
#include "enhancements/sky_glow.hpp"
#include "platform/pc_shader_programs.hpp"
#include "platform/pc_pixel_program.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "render/typed_policy.hpp"
#include "platform/pc_ordered_material_program.hpp"
#include "platform/pc_surface_batch_runtime.hpp"
#include "platform/pc_surface_batch_family.hpp"
#include "platform/pc_prepared_recipe_factory.hpp"
#include "platform/pc_prepared_recipe_replay.hpp"
#include "platform/pc_prospective_shape.hpp"
#include "platform/draw_workload_census.hpp"
#include "platform/pc_scenery_occlusion.hpp"
#include "platform/render_worker.hpp"
#include "platform/pc_render_flush.hpp"
#include "render/typed_renderer.hpp"
#include "platform/pc_native_pass_block.hpp"
#include "platform/pc_compatibility_draw_trace.hpp"
#include "platform/pc_pmt_primitive_order.hpp"
#include "driving/pc_x87.hpp"
#include "driving/pc_d3dx.hpp"
#include "driving/pc_matrix_stack.hpp"
#include "platform/pc_d3d9_state.hpp"
#include "platform/pc_render_state_access.hpp"
#include "platform/pc_pmt_loader.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include "system/perf.hpp"
#if OR2_GAMEPLAY_DIAGNOSTICS
#include "system/cpu_attribution.hpp"
#include <optional>
#endif
#include "platform/pc_pmt_records.hpp"
#include "platform/performance_trials.hpp"
#include "platform/pmt_draw_filter.hpp"
#include "platform/pc_model_lighting_trace.hpp"
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <cstdlib>
#if defined(_MSC_VER)
#define OR2_PREPARED_NOINLINE __declspec(noinline)
#else
#define OR2_PREPARED_NOINLINE __attribute__((noinline))
#endif
namespace outrun::platform {
void PcFlushContext::PendingTargetClear::consume() noexcept{
    pass.clear_colour=pass.clear_depth=pass.clear_stencil=false;
}
namespace {
using driving::Bytes;
using M=std::array<float,16>;
using Vec4=std::array<float,4>;
using render_state::u32;
using render_state::f32;
using render_state::bits;
#if OR2_GAMEPLAY_DIAGNOSTICS
struct FlushCpuContext {
    std::optional<cpu_attribution::ContextScope> scope;
    FlushCpuContext(){
        if(!cpu_attribution::active())return;
        auto context=cpu_attribution::current_context();
        context.bank=context.object=context.node=context.mesh=context.material=context.pass=cpu_attribution::Unknown;
        scope.emplace(context);
    }
};
struct EntryCpuContext {
    std::optional<cpu_attribution::ContextScope> scope;
    EntryCpuContext(const pmt_records::DrawEntry& entry,const PcPmtResources& bank,u32 pass){
        if(!cpu_attribution::active())return;
        using namespace pmt_records;
        auto context=cpu_attribution::current_context();
        context.bank=entry.resource;context.pass=pass;
        context.object=context.node=context.mesh=context.material=cpu_attribution::Unknown;
        const auto& system=bank.system;
        const auto word=[&](u32 offset,u32& result){
            if(std::size_t(offset)>system.size()||system.size()-offset<sizeof result)return false;
            std::memcpy(&result,system.data()+offset,sizeof result);return true;
        };
        u32 table=0,count=0;
        if(word(bank.object_table_20,table)&&word(bank.object_count_0c,count)&&entry.object>=table&&
           (entry.object-table)%sizeof(PmtObject)==0u&&(entry.object-table)/sizeof(PmtObject)<count&&
           std::size_t(entry.object)<=system.size()&&system.size()-entry.object>=sizeof(PmtObject)){
            context.object=(entry.object-table)/sizeof(PmtObject);
            PmtObject object;std::memcpy(&object,system.data()+entry.object,sizeof object);
            if(entry.node>=object.nodes&&(entry.node-object.nodes)%sizeof(PmtNode)==0u&&
               (entry.node-object.nodes)/sizeof(PmtNode)<pmt_node_count(system.data(),system.size(),object))
                context.node=(entry.node-object.nodes)/sizeof(PmtNode);
            if(object.primitives>object.meshes&&object.primitives<=system.size()&&entry.mesh>=object.meshes&&
               (entry.mesh-object.meshes)%sizeof(PmtMesh)==0u&&
               std::uint64_t(entry.mesh)+sizeof(PmtMesh)<=object.primitives)
                context.mesh=(entry.mesh-object.meshes)/sizeof(PmtMesh);
        }
        scope.emplace(context);
    }
};
struct MaterialCpuContext {
    std::optional<cpu_attribution::ContextScope> scope;
    explicit MaterialCpuContext(u32 material){
        if(!cpu_attribution::active())return;
        auto context=cpu_attribution::current_context();context.material=material;
        scope.emplace(context);
    }
};
#endif
// x87 register value: every arithmetic step rounds to the precision control
// (24-bit after the Direct3D device is created without FPU_PRESERVE).
// The renderer's arithmetic: X87Render (driving/pc_x87.hpp; X87 unless OR2_X87_CHEAP_RENDER).
using X=driving::X87Render;
float st(X v){return driving::x87_float(v);}
float exe_f(u32 va){return f32(pc_shader_data_u32(va));}
u32 exe_u(u32 va){return pc_shader_data_u32(va);}
M exe_matrix(u32 va){M m{};for(unsigned k=0;k<16;++k)m[k]=exe_f(va+k*4);return m;}
const M Identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
// Port: 411060's inverse world matrix. The inverse is a pure function of the matrix and the
// cube faces and passes of a frame draw the same objects again: a direct-mapped cache keyed on
// the matrix bits gives the same result (and the same failure) without the arithmetic.
bool world_inverse(M& out,const M& in){
    struct Entry {M in,out;bool ok,used;};
    // 4096 entries: at DRAW DISTANCE Max a frame draws ~2000 objects, most of them with the same
    // world matrix as on the previous frame (64 entries missed almost every time).
    thread_local std::vector<Entry> cache(4096);
    u32 w[16];std::memcpy(w,in.data(),64);
    u32 h=0x811c9dc5u;for(u32 v:w)h=(h^v)*0x01000193u;
    auto& e=cache[(h^(h>>15))&4095u];
    if(!e.used||std::memcmp(e.in.data(),in.data(),64)!=0){
        e.in=in;e.used=true;e.out=out;e.ok=driving::render_math::matrix_inverse(e.out,in);
    }
    if(e.ok)out=e.out;
    return e.ok;
}
// MSVC _ftol2 (582194): truncation; out of range and NaN give 0x80000000.
std::int32_t ftol(X v){return driving::x87_ftol32(v);}
// fild of an unsigned value as the PC does it (signed load + 2^32 fix-up).
X fild_u(u32 v){X r=X(std::int32_t(v));if(std::int32_t(v)<0)r+=X(4294967296.0f);return r;}
constexpr u32 Unknown=0xfffffffeu,None=0xffffffffu;

using namespace pmt_records;
DrawEntry& entry(std::array<u32,15>& e){return *reinterpret_cast<DrawEntry*>(e.data());}

// Internal views are allowed only at audited entrypoints. Public/raw access
// and unknown providers keep their original eager combiner reconstruction.
bool pixel_view_reference(){
    if constexpr(DevSwitches){static const bool reference=OR2_ENV_ON("OR2_PIXEL_VIEW_REFERENCE");return reference;}
    return false;
}
render_state::PixelPipeline& pixel_for_flush(PcRenderGlobals& globals,bool allow_lazy){
    if(allow_lazy&&g_render_pixel_view_fast&&!pixel_view_reference())return globals.pixel_for_render();
    return globals.pixel();
}

// Development (OR2_CENSUS_PIXELS=<file>, with OR2_WORLD_CENSUS_AT): each census draw inside its
// own occlusion query; at the next flush after the census frame, "row,samples" per draw in the
// file (the samples passing the depth test when the draw ran: 0 = nothing of it reached the
// screen; a later nearer draw can still hide the others).
struct CensusPixels {std::vector<u32> pool;std::vector<std::pair<u32,u32>> pending;std::size_t used{};};
CensusPixels& census_pixels(){static CensusPixels p;return p;}
const char* census_pixels_path(){
    if constexpr(!DevSwitches)return nullptr;
    static const char* p=std::getenv("OR2_CENSUS_PIXELS");return p&&*p?p:nullptr;
}
void census_pixels_resolve(PcSceneServices& d){
    auto& p=census_pixels();if(p.pending.empty())return;
    if(std::FILE* f=std::fopen(census_pixels_path(),"ab")){
        for(const auto& [row,query]:p.pending){
            std::uint32_t samples=0;unsigned tries=0;
            while(d.query_get_data(query,samples)!=0u&&++tries<1000000u){}
            std::fprintf(f,"%u,%u\n",row,tries<1000000u?samples:0xffffffffu);
        }
        std::fclose(f);
    }
    p.pending.clear();p.used=0;
}
struct Flush {
    PcNativeSceneQueue* scene_work{};
    PcFlushContext& c;
    PcSceneServices& d;
    PcRenderStateAccess ds;
    PcRenderGlobals& g;
    render_state::MaterialCache& mc;
    render_state::PixelPipeline& px;
    render_state::TransformState& tf;
    render_state::AnimationState& anim;
    bool restore_light_range{enhancements::tweak_on(enhancements::Tweak::XboxLighting)};
    bool arcade_combiner{};
    bool cube_sky_fog_disabled{};
    bool trace_main_target{};
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
    unsigned lighting_frame{};
#endif
    const bool census_enabled{draw_census::active()};
    const bool census_all_states{census_enabled&&draw_census::surface_all_active()};
    u32 census_target{},census_depth{};
    u32 census_flush{};
    u32 census_pixel_query{},census_saved_z{};
    int occlusion_main{-1};   // scenery_occlusion::draw_begin: this flush draws to the back buffer (-1: not asked)   // census_pixels: the query around the current draw
    std::array<u32,4> census_blend{};
    bool census_blend_known{};
    u32 diffuse_alpha_override{};
    mutable float argb_scale{};mutable bool argb_scale_valid{};
    std::array<float,18> last_material_colours;
    bool last_material_colours_valid{};
    std::array<PmtLayer,3> last_material_layers;
    u32 last_layers_resource{},last_layers_id{},last_layers_list{},last_layers_colour{},last_layers_flags{},last_layers_dirty{},last_layers_authored{};
    bool last_layers_water{},last_material_layers_valid{};
    static constexpr unsigned ProgramWords=PcOrderedMaterialBatch::Words;
    using ProgramCpu=PcOrderedMaterialBatch::Cpu;
    std::shared_ptr<PcOrderedMaterialBatch> material_program;
    bool material_program_allocation_failed{};
    std::shared_ptr<PcSurfaceBatchRuntime> surface_batch;
    bool surface_collection{};
    bool surface_record_only{},surface_record_failed{};
    bool prepared_enabled{};
    PcStaticMaterialScratch* static_control{};
    PcNativeMaterialWork* native_work{};
    bool defer_object_constants{},native_light_observation{},native_light_math{};
    std::uint64_t native_light_attempts{},native_light_accepted{},native_light_fallbacks{};
    u32 pending_object_constants{},object_light_mask{},object_original_count{1},usage_shader{~0u},usage_mask{0xffu};
    std::array<unsigned,7> object_light_source{};
    std::array<bool,7> object_light_direction{};
    PcAnimationBlendCache animation_blends;
    PcAnimationBlendObservation animation_observation{gameplay_diag::Built&&gameplay_diag::work_counters.load(std::memory_order_relaxed)};
    static bool animation_reference(){
        if constexpr(DevSwitches){static const bool reference=OR2_ENV_ON("OR2_ANIMATION_BLEND_REFERENCE");return reference;}
        return false;
    }
    const bool animation_cache_enabled{g_render_animation_fast&&!animation_reference()};
    PcColourAltCache colour_alternatives;
    PcColourAltObservation colour_alt_observation{gameplay_diag::Built&&gameplay_diag::work_counters.load(std::memory_order_relaxed)};
    static bool colour_alt_reference(){
        if constexpr(DevSwitches){static const bool reference=OR2_ENV_ON("OR2_COLOUR_ALT_REFERENCE");return reference;}
        return false;
    }
    const bool colour_alt_fast{g_render_colour_alt_fast&&!colour_alt_reference()};
    u32 colour_alt_validated_key{None};
    static bool disabled_surface_dispatch_reference(){
        if constexpr(DevSwitches){static const bool reference=OR2_ENV_ON("OR2_DISABLED_SURFACE_DISPATCH_REFERENCE");return reference;}
        return false;
    }
    const bool surface_disabled_dispatch_fast{g_surface_disabled_dispatch_fast&&!disabled_surface_dispatch_reference()};
    explicit Flush(PcFlushContext& ctx,bool allow_lazy_pixel=false,bool prepare_queue=false):c(ctx),d(ctx.device),ds(d,g_render_cpu_state_fast),g(ctx.g),mc(g.material()),px(pixel_for_flush(g,allow_lazy_pixel)),tf(g.transform()),anim(g.animation()){
        // Off performs no optional helper, source/domain scan or counter work.
        if(g_render_light_native&&!render_worker_running()){native_light_observation=true;
            native_light_math=c.native_render_light_allowed&&pc_render_light_native_supported()&&prepare_queue&&c.material_programs_safe&&
                driving::pc_d3dx_cpu_profile()==driving::PcD3dxCpuProfile::ReferenceSse&&std::fegetround()==FE_TONEAREST&&
                !g_surface_batches&&!g_prepared_original_recipes&&!g_object_constants_lazy&&!g_render_cpu_light_fast&&
                !c.goal_trace&&!census_enabled&&!pc_perf_enabled()&&!cpu_attribution::active()&&!runtime_attribution_enabled();
        }
        if(census_enabled)census_flush=draw_census::begin_flush(!render_worker_running());
        else if(census_pixels_path())census_pixels_resolve(d);
        bool trace_target=c.goal_trace||census_enabled||g_surface_batches;
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
        lighting_frame=model_lighting_trace::selected_frame();
        trace_target|=lighting_frame!=0u;
#endif
        if(trace_target){const auto target=d.get_render_target(0),back=d.get_back_buffer();
            trace_main_target=target&&target==back;if(census_all_states)census_target=target;if(target)d.release(target);if(back)d.release(back);}
        if(census_all_states){census_depth=d.get_depth_stencil_surface();if(census_depth)d.release(census_depth);}
        surface_collection=g_surface_batches&&trace_main_target&&c.material_programs_safe&&c.surface_buffers_safe&&c.shader_cache&&d.state_mirror()&&
            !c.goal_trace&&!census_enabled&&!render_worker_running()&&!enhancements::fsr_capture_active()&&
            !texture_redirect_detail::any.load(std::memory_order_acquire)&&
            !gameplay_diag::disabled(gameplay_diag::Feature::GpuDraws)&&
            (!g_surface_batches_native.load(std::memory_order_relaxed)||gameplay_diag::surface_batch_diagnostics_allowed())&&
            !(DevSwitches&&std::getenv("OR2_PMT_SKIP"))&&
            !gameplay_diag::wireframe_applied.load(std::memory_order_relaxed)&&!gameplay_diag::track_resources.load(std::memory_order_relaxed);
        // Gate before any recipe helper/prologue, source lookup or pool work.
        bool prepared_observers=false;
#if OR2_GAMEPLAY_DIAGNOSTICS
        if(prepare_queue&&g_prepared_original_recipes)prepared_observers=cpu_attribution::active()||runtime_attribution_enabled();
#endif
        if(prepare_queue&&g_prepared_original_recipes){
            using Exclusion=PcPreparedRecipeExclusion;
            const auto exclusion=[&]{
                if(!g_render_cpu_shape_fast)return Exclusion::ShapeFastDisabled;
                if(g_render_cpu_layers_fast)return Exclusion::LayersFastEnabled;
                if(g_object_constants_lazy)return Exclusion::LazyConstantsEnabled;
                if(!c.prepared_recipes)return Exclusion::NoController;
                if(g_surface_batches)return Exclusion::SurfaceTrialEnabled;
                if(!c.material_programs_safe)return Exclusion::UnsafeMaterialProvider;
                if(!c.shader_cache)return Exclusion::ShaderCacheMissing;
                if(!d.state_mirror())return Exclusion::MirrorMissing;
                if(c.goal_trace)return Exclusion::GoalTrace;
                if(census_enabled)return Exclusion::Census;
                if(render_worker_running())return Exclusion::RenderWorker;
                if(enhancements::fsr_capture_active())return Exclusion::TemporalCapture;
                if(!gameplay_diag::surface_batch_diagnostics_allowed())return Exclusion::DiagnosticIsolation;
                if(pc_perf_enabled())return Exclusion::Profiling;
                if(prepared_observers)return Exclusion::Attribution;
                if(DevSwitches&&std::getenv("OR2_PMT_SKIP"))return Exclusion::PmtSkip;
                if(g_ordered_material_programs||g_ordered_material_validate)return Exclusion::OrderedMaterials;
                if(!enhancements::glow_exposure_on())return Exclusion::GlowDisabled;
                if(!c.prepared_recipes->matches(d.prepared_recipe_support()))return Exclusion::SupportMismatch;
                return Exclusion::Count;
            }();
            if(exclusion!=Exclusion::Count)pc_prepared_recipe_note_exclusion(exclusion);
            else{
                prepared_enabled=true;auto& work=*c.prepared_recipes->workspace;
                work.checked_count=work.rejected_count=work.blend_mask=work.refused_until=work.rejected_colour_count=0;work.blocked=false;
                work.preparation_start=c.prepared_recipes->preparation_resume;work.overflow_preparations=0;work.preparation_deferred=false;
                work.reasons={};work.reasons.flushes=1;
            }
        }
        if(prepare_queue&&g_static_material_control&&c.static_material_control)static_control=pc_static_material_begin(c);
    }
    ~Flush(){if(g.native_pass_scratch&&g.native_pass_scratch->active())try{
            apply_native_pass_terminal(*g.native_pass_scratch,PcPassMaterialTerminalUse::LegacyConsumer);
        }catch(...){std::fprintf(stderr,"[native pass] unwinding handover failed\n");}
        if(scene_work)try{
            scene_work->cancel_pending();scene_work->consume(c,ds,restore_light_range,arcade_combiner,diffuse_alpha_override);
        }catch(...){std::fprintf(stderr,"[native scene] unwinding boundary failed\n");}
        if(native_work&&native_work->active)try{native_flush();}catch(...){std::fprintf(stderr,"[native course] unwinding flush failed\n");}
        if(native_light_observation)pc_render_light_native_observe(native_light_math,native_light_attempts,native_light_accepted,native_light_fallbacks);
        if(static_control)pc_static_material_end(static_control);if(prepared_enabled){auto& controller=*c.prepared_recipes;auto& work=*controller.workspace;
        if(!work.preparation_deferred)controller.preparation_resume=0;
        pc_prepared_recipe_merge_reasons(work.reasons);}}

    // 4088F0 / 408920 / 408960 and the inline Get/compare/Set copies.
    void rs(u32 state,u32 value){ds.render(state,value);}
    void tss(u32 stage,u32 type,u32 value){ds.stage(stage,type,value);}
    void samp(u32 stage,u32 type,u32 value){ds.sampler(stage,type,value);}
    void vsc(u32 reg,const float* v,u32 n){
        if constexpr(render::typed::native_renderer_required)return;
        if(census_enabled&&reg<=7u&&n>7u-reg){std::memcpy(census_blend.data(),v+(7u-reg)*4u,16);census_blend_known=true;}
        ds.vertex_constants(reg,v,n);
    }
    void vsc(u32 reg,const u32 (&v)[4]){const auto f=render_state::load4(v);vsc(reg,f.data(),1);}
    void vsc_exe(u32 reg,u32 va){const Vec4 v{exe_f(va),exe_f(va+4),exe_f(va+8),exe_f(va+12)};vsc(reg,v.data(),1);}

    // ---- combiner entries (stage records 89B638) ----
    // The PC indexes these arrays without bounds: an index past the end runs
    // on into the following words of the pipeline (never seen in the game's
    // materials). Outside the pipeline the old address model threw; so does this.
    u32& pipeline_word(const u32* field,u32 index){
        auto* base=reinterpret_cast<u32*>(&px);
        const std::size_t at=std::size_t(field-base)+index;
        constexpr auto first=offsetof(render_state::PixelPipeline,block)/4u;
        constexpr auto last=first+sizeof(render_state::CombinerBlock)/4u;
        if(at>=sizeof(render_state::PixelPipeline)/4u){g.materialize_pixel_block();throw std::out_of_range("PC renderer global outside the modelled ranges");}
        if(at>=first&&at<last)g.materialize_pixel_block();
        return base[at];
    }
    render_state::CombinerEntry& combiner(u32 s,u32 n){
        if(s<std::size(px.stage)&&n<std::size(px.stage[0].entry))return px.stage[s].entry[n];
        auto& first=pipeline_word(&px.stage[s].entry[0].colour_op,n*8u);
        (void)pipeline_word(&first,7);   // the whole entry inside the pipeline
        return *reinterpret_cast<render_state::CombinerEntry*>(&first);
    }
    // Stage-dependent operand bytes: texture register t(s+8), temp (4 or 12).
    static u32 texreg(u32 s){return s+8u;}
    static u32 temp(u32 s){return s!=0u?12u:4u;}
    // 40B7B0: stage alpha entry 0.
    void stage_alpha_40b7b0(u32 s,u32 op,u32 arg){
        auto& st=px.stage[s];
        if(st.entry[0].alpha_op==op&&st.entry[0].alpha_arg==arg&&st.alpha_count==1u)return;
        st.alpha_count=1;px.dirty=1;px.alpha_mode[s]=0x1b;st.entry[0].alpha_op=op;st.entry[0].alpha_arg=arg;
    }
    // 40B710: stage colour entry 0.
    void stage_colour_40b710(u32 s,u32 op,u32 arg){
        auto& st=px.stage[s];
        if(st.entry[0].colour_op==op&&st.entry[0].colour_arg==arg&&st.colour_count==1u)return;
        st.colour_count=1;px.dirty=1;px.colour_mode[s]=0x1b;st.entry[0].colour_op=op;st.entry[0].colour_arg=arg;
    }
    // 40B760: append a colour entry.
    void stage_append_40b760(u32 s,u32 op,u32 arg){
        auto& e=combiner(s,px.stage[s].colour_count++);
        px.dirty=1;px.colour_mode[s]=0x1b;e.colour_op=op;e.colour_arg=arg;
    }
    // Inline alpha defaults of 408C80/409430 (mode 3 or 4).
    void stage_alpha_default(u32 s,u32 mode,u32 op){
        if(px.alpha_mode[s]==mode)return;
        auto& st=px.stage[s];
        px.alpha_mode[s]=mode;st.entry[0].alpha_arg=0xc0;px.dirty=1;st.entry[0].alpha_op=op;st.alpha_count=1;
    }
    void stage_alpha_mode3(u32 s){stage_alpha_default(s,3,(temp(s)<<24)|0x10301010u);}
    void stage_alpha_mode4(u32 s){stage_alpha_default(s,4,(temp(s)<<16)|(texreg(s)<<24)|0x10101010u);}
    // 40B800: stage colour mode.
    void stage_mode_40b800(u32 s,u32 mode){
        // The arcade combiner (also available for PC materials via Xbox Lighting) promotes stage
        // zero before the cache test, so a change of vertex shader cannot leave stale intensity.
        if(restore_light_range&&s==0u){
            const bool half_light=mode==4u&&anim.specular_request==1u;
            if(half_light)mode=5u;
            if(anim.specular_variant!=u32(half_light)){anim.specular_variant=half_light;px.dirty=1;}
        }
        if(px.colour_mode[s]==mode)return;
        auto& st=px.stage[s];
        px.colour_mode[s]=mode;px.dirty=1;
        if(s==0u&&!restore_light_range){anim.specular_variant=0;if(mode==4u&&anim.specular_request==1u){mode=5;anim.specular_variant=1;}}
        auto set=[&](u32 op,u32 arg){st.entry[0].colour_op=op;st.entry[0].colour_arg=arg;st.colour_count=1;};
        auto bridge=[&](u32 op){set(op,0xc00);}; // 40BC59: arg 0xC00
        const u32 t=texreg(s)<<24,q=temp(s),e=texreg(s);
        switch(mode){
        case 1:set(0,0xc0);break;
        case 2:set(t|0x200000u,0xc0);break;
        case 4:set((q<<16)|t,0xc0);break;
        case 5:set((q<<16)|t,0x100c0);break;
        case 6:set((q<<16)|t,0x200c0);break;
        case 7:bridge((q<<8)|t|0x200020u);break;
        case 8:set((q<<8)|t|0x200020u,0x8c00);break;
        case 9:set((q<<8)|t|0x200020u,0x18c00);break;
        case 10:bridge((q<<8)|t|0x20e020u);break;
        case 11:bridge((e<<24)|(q<<8)|e|0x200020u);break;
        case 12:bridge(t|(q<<8)|0x140034u);break;
        case 13:bridge((e<<24)|(q<<8)|(e<<16)|e|0x100030u);break;
        case 14:bridge(t|(q<<8)|0x110031u);break;
        case 15:bridge((e<<24)|(q<<8)|e|0x300030u);break;
        case 16:set((q<<16)|(q<<8)|t|q|0x100030u,0xc00);break;
        case 17:set(s>=3u?(t|((s+8u)<<16)):(t|((s+9u)<<16)),0xc0);break;
        case 18:bridge((e<<24)|(q<<8)|e|0x200010u);break;
        case 19:bridge((e<<24)|(q<<16)|e|0x2010u);break;
        case 20:bridge((q<<16)|(e<<24)|(e<<8)|0x30000020u);break;
        case 21:bridge((q<<16)|(e<<24)|(e<<8)|0x20001020u);break;
        case 24:set((q<<16)|t,0x20c0);break;
        case 25:bridge((e<<8)|q|0x1200000u);break;
        case 26:bridge((e<<16)|q|0x1002100u);break;
        default: // 40BC73 (modes 3, 22, 23 and out of range)
            if(std::int32_t(s)>0)st.colour_count=0;
            else set((q<<24)|0x200000u,0xc0);
            break;
        }
    }
    // PC 40B4B0 divides every byte by 255. Lindbergh psInitPixelShader
    // (080E4428) initializes btofTbl only through 254: slot 255 aliases
    // ptcMap. Its pointer bits become a subnormal shader constant, effectively
    // zero (including the HDR alpha test). Reproduce that visible result
    // without reading outside an array or depending on a host pointer.
    Vec4 argb(u32 v)const{
        if(!g_render_cpu_fast||!argb_scale_valid){argb_scale=exe_f(0x6280bc);argb_scale_valid=true;}
        const float k=argb_scale; // immutable EXE constant, read once per flush
        const bool arcade=g.arcade_combiner_constants&&!OR2_ENV_ON("OR2_ARCADE_LEGACY_COMBINER_BYTE255");
        // psInitPixelShader uses float division, which differs by one ULP
        // from the PC's multiplication for some entries (for example 254).
        static constexpr auto original=[]{
            std::array<float,256> table{};
            for(u32 b=0;b<255u;++b)table[b]=float(b)/255.f;
            return table;
        }();
        const auto* pc=g_render_cpu_fast&&!arcade?&g.colour_byte_cache.values(k):nullptr;
        const auto channel=[&](u32 b){return arcade?original[b]:pc?(*pc)[b]:st(fild_u(b)*k);};
        return {channel((v>>16)&255u),channel((v>>8)&255u),channel(v&255u),channel(v>>24)};
    }
    void select_combiner_constants(bool arcade){
        if(g.arcade_combiner_constants==arcade)return;
        g.arcade_combiner_constants=arcade;
        // The packed-word cache is shared by retained PC and arcade objects.
        // Reinterpret unchanged words when crossing between their semantics.
        for(u32 s=0;s<4u;++s){
            const auto& e=px.stage[s].entry[0];
            const auto a=argb(e.constant_a),b=argb(e.constant_b);
            ds.pixel_constants(2u*s,a.data(),1);
            ds.pixel_constants(2u*s+1u,b.data(),1);
        }
        mc.colour_index=Unknown;mc.object_key=0;
    }
    // 40B4B0: combiner constants (stage 4: pixel constant 7 from the second
    // colour, kept in stage 3's first entry as on the PC; other stages:
    // constants 2s / 2s+1).
    void combiner_constants_40b4b0(u32 a,u32 s,u32 b){
        if(s==4u){
            auto& slot=px.stage[3].entry[0].constant_b;
            if(slot==b)return;
            slot=b;px.dirty=1;
            const auto v=argb(b);ds.pixel_constants(7,v.data(),1);return;
        }
        auto& e=px.stage[s].entry[0];
        if(e.constant_a==a&&e.constant_b==b)return;
        e.constant_a=a;e.constant_b=b;px.dirty=1;
        const auto v1=argb(a);ds.pixel_constants(2*s,v1.data(),1);
        const auto v2=argb(b);ds.pixel_constants(2*s+1,v2.data(),1);
    }
    // 40AE80: alpha test and colour write state of a pass.
    void blend_40ae80(u32 colour_write,u32 alpha_test,u32 ref){
        px.alpha_scale=bits(st(X(f32(g.reflection().alpha))*0.25f*4.0f));
        px.colour_write=colour_write;px.alpha_test=alpha_test;px.colour_write_rgb=colour_write&~8u;px.alpha_ref=ref;
        px.unknown_89bc14=1;px.applied_mode=0xc;
        if(alpha_test){
            if(ref>=0x80u)stage_alpha_40b7b0(4,0x10101230,0x4c00);
            else stage_alpha_40b7b0(4,0x1c301010,0xc0);
            return;
        }
        if(px.alpha_mode[4]!=3u){
            auto& st4=px.stage[4];
            px.alpha_mode[4]=3;px.dirty=1;st4.entry[0].alpha_op=0x1c301010;st4.entry[0].alpha_arg=0xc0;st4.alpha_count=1;
        }
    }
    // 404600: pass states.
    bool pass_404600(u32 k){
        const auto& p=g.pass(k);
        if(!p.enabled)return false;
        using namespace d3d9;
        rs(RS_ALPHABLENDENABLE,p.alpha_blend);rs(RS_ZWRITEENABLE,p.z_write);rs(RS_COLORWRITEENABLE,p.colour_write);rs(RS_ALPHAREF,p.alpha_ref);
        blend_40ae80(p.colour_write,p.alpha_test,p.alpha_ref);
        return true;
    }
    // 408AF0: flush begin.
    void begin_408af0(){
        // Effect/UP draws set filters without going through the PMT layer cache.
        // Reapply each stage's policy on its first real texture in this flush.
        g.sampler_filters_dirty=7u;
        for(auto& f:mc.layer_flags)f|=0x3e00000u;
        for(auto& k:mc.texture_key)k=Unknown;
        mc.saved_texture3=pc_get_texture(d,3);
        mc.saved_address3=pc_get_sampler_state(d,3,d3d9::SAMP_ADDRESSU);
        mc.saved_fog_enable=pc_get_render_state(d,d3d9::RS_FOGENABLE);
        mc.colour_index=None;mc.unknown_89a550[0]=None;mc.object_key=0;mc.unknown_89a50c[0]=0;px.dirty=1;
    }
    // 408BB0: flush end.
    void end_408bb0(){
        for(u32 s=0;s<3;++s){
            if(std::int32_t(mc.texture_key[s])<0)continue;
            ds.texture(s,0);
            if(px.texture[s].bound){px.texture[s].bound=0;px.dirty=1;}
        }
        if(std::int32_t(mc.texture_key[3])>=0)ds.texture(3,mc.saved_texture3);
        if(mc.saved_texture3){pc_release_texture_reference(d,mc.saved_texture3);mc.saved_texture3=0;}
        rs(d3d9::RS_FOGENABLE,mc.saved_fog_enable);
        ds.pixel_shader(0);
    }

    // ---- transforms (95D860) ----
    // 411230: texture matrix constants 68+4s.
    void texture_matrix_411230(u32 mode,u32 s){
        tf.texture_matrix_mode[s]=mode;tf.texture_matrix_eye[s]=0;
        M m=Identity;
        if(mode){
            const auto type=tf.texture_matrix_type[s];
            const auto slot=render_state::load(tf.slot[2+s]);
            if(type==0x10000u||type==0x30000u){
                auto wv=render_state::load(tf.world_view);wv[12]=0;wv[13]=0;wv[14]=0;
                m=driving::render_math::matrix_multiply(wv,slot);tf.texture_matrix_eye[s]=1;
            }else if(type==0x20000u){
                m=driving::render_math::matrix_multiply(render_state::load(tf.world_view),slot);tf.texture_matrix_eye[s]=1;
            }else m=slot;
            m=driving::pc_d3dx_matrix_transpose(m);
        }
        vsc(s*4+0x44,m.data(),4);
    }
    // 4111C0: palette matrix constants 4*slot+0x38.
    void palette_4111c0(const M& m,u32 slot){
        const auto t=driving::pc_d3dx_matrix_transpose(driving::render_math::matrix_multiply(m,render_state::load(tf.inverse_world)));
        vsc(slot*4+0x38,t.data(),4);
    }
    void object_constants_plan(){
        object_light_mask=0;object_original_count=1;
        for(unsigned k=0;k<5;++k){
            if(!tf.light_enabled[k])continue;
            const auto type=tf.light[k].type;
            object_original_count+=(type!=1u)+(type!=3u);
            if(type!=1u){object_light_mask|=2u<<k;object_light_source[k]=k;object_light_direction[k]=true;}
            if(type!=3u){object_light_mask|=2u<<(k+2);object_light_source[k+2]=k;object_light_direction[k+2]=false;}
        }
    }
    void object_constants_ensure(u32 requested){
        const auto needed=pending_object_constants&requested;
        if(!needed)return;
        const auto inverse=render_state::load(tf.inverse_world);
        if(needed&1u){
            const auto eye=driving::render_math::vec3_transform_coord({f32(tf.eye[0]),f32(tf.eye[1]),f32(tf.eye[2])},inverse);
            const Vec4 value{eye[0],eye[1],eye[2],0.f};vsc(0x11,value.data(),1);++g_object_constants_computed;
        }
        for(unsigned slot=0;slot<7;++slot){
            if(!(needed&(2u<<slot)))continue;
            const auto& light=tf.light[object_light_source[slot]];
            std::array<float,3> value;
            if(object_light_direction[slot]){
                value=driving::render_math::vec3_transform_normal({f32(light.direction[0]),f32(light.direction[1]),f32(light.direction[2])},inverse);
                value=driving::render_math::vec3_normalize(value);
            }else value=driving::render_math::vec3_transform_coord({f32(light.position[0]),f32(light.position[1]),f32(light.position[2])},inverse);
            const Vec4 constant{value[0],value[1],value[2],0.f};vsc(0x25+slot,constant.data(),1);++g_object_constants_computed;
        }
        pending_object_constants&=~needed;
    }
    void object_constants_for_shader(u32 shader){
        if(!defer_object_constants||!pending_object_constants)return;
        if(usage_shader!=shader){
            usage_shader=shader;
            const auto found=c.shader_cache->object_constant_usage.find(shader);
            usage_mask=found==c.shader_cache->object_constant_usage.end()?0xffu:found->second;
        }
        object_constants_ensure(usage_mask);
    }
    // 411060: world matrix, eye and lights in object space.
    void world_411060(const M& world){
        OR2_PERF_ZONE("411060 world matrix");
        g.typed_world_pending=false;
        render_state::store(tf.world_view,driving::render_math::matrix_multiply(world,render_state::load(tf.slot[0])));
        const auto wvp=driving::render_math::matrix_multiply(world,render_state::load(tf.view_projection));
        render_state::store(tf.world_view_projection,wvp);
        const auto wvp_t=driving::pc_d3dx_matrix_transpose(wvp);
        vsc(0x40,wvp_t.data(),4);
        {M inv=render_state::load(tf.inverse_world);
         const bool ok=g_render_cpu_fast?g.world_inverse_cache.inverse(inv,world):world_inverse(inv,world);
         if(ok)render_state::store(tf.inverse_world,inv);}
        if(defer_object_constants){
            // A newer world replaces values never read by any intervening VS.
            // Keep CPU inverse/world state eager for palettes and texture maps;
            // only the derived device constants are delayed. Flush end restores
            // the complete original register state for external consumers.
            pending_object_constants=object_light_mask|1u;
            g_object_constants_requested+=object_original_count;
        }else{
        const auto inv_world=render_state::load(tf.inverse_world);
        const auto eye=driving::render_math::vec3_transform_coord({f32(tf.eye[0]),f32(tf.eye[1]),f32(tf.eye[2])},inv_world);
        const Vec4 e4{eye[0],eye[1],eye[2],0.f};vsc(0x11,e4.data(),1);
        const auto* cached=g_render_cpu_light_fast?&g.world_light_cache.get(inv_world,tf.light,tf.light_enabled):nullptr;
        for(u32 k=0;k<5;++k){
            if(!tf.light_enabled[k])continue;
            const auto& l=tf.light[k];
            if(l.type!=1u){
                if(cached)vsc(0x25+k,cached->direction[k].data(),1);
                else{
                std::array<float,3> dir;bool native=false;
                if(native_light_math){++native_light_attempts;
                    native=pc_render_light_native({f32(l.direction[0]),f32(l.direction[1]),f32(l.direction[2])},inv_world,dir);
                    if(native)++native_light_accepted;else ++native_light_fallbacks;
                }
                if(!native){dir=driving::render_math::vec3_transform_normal({f32(l.direction[0]),f32(l.direction[1]),f32(l.direction[2])},inv_world);
                    dir=driving::render_math::vec3_normalize(dir);}
                const Vec4 v{dir[0],dir[1],dir[2],0.f};vsc(0x25+k,v.data(),1);
                }
            }
            if(l.type!=3u){
                if(cached)vsc(0x27+k,cached->position[k].data(),1);
                else{
                const auto pos=driving::render_math::vec3_transform_coord({f32(l.position[0]),f32(l.position[1]),f32(l.position[2])},inv_world);
                const Vec4 v{pos[0],pos[1],pos[2],0.f};vsc(0x27+k,v.data(),1);
                }
            }
        }
        }
        for(u32 s=0;s<4;++s)if(tf.texture_matrix_eye[s])texture_matrix_411230(tf.texture_matrix_mode[s],s);
    }
    // 408A80: environment matrix = inverse view * environment base, column 2 negated.
    void environment_408a80(){
        auto& v=g.view();
        auto m=driving::render_math::matrix_multiply(render_state::load(v.inverse_view),render_state::load(v.environment_base));
        const X minus_one=X(-1.0f); // fmul (not fchs): a NaN keeps its sign
        m[2]=st(X(m[2])*minus_one);m[12]=0;m[13]=0;m[14]=0;m[6]=st(X(m[6])*minus_one);m[10]=st(X(m[10])*minus_one);
        render_state::store(v.environment,m);
    }
    // 410FF0: view matrix.
    void view_410ff0(const M& view){
        render_state::store(tf.view_projection,driving::render_math::matrix_multiply(view,render_state::load(tf.slot[1])));
        {M inv=render_state::load(tf.inverse_view);if(driving::render_math::matrix_inverse(inv,view))render_state::store(tf.inverse_view,inv);}
        tf.eye[1]=tf.inverse_view[13];tf.eye[0]=tf.inverse_view[12];tf.eye[2]=tf.inverse_view[14];
        std::memcpy(g.view().inverse_view,tf.inverse_view,64);
        environment_408a80();
    }
    // 410F90: slot matrix and its derived constants.
    void set_matrix_410f90(const M& m,u32 slot){
        render_state::store(tf.slot[slot],m);
        if(slot==0)view_410ff0(m);
        else if(slot==6)world_411060(m);
        else if(slot>=7&&slot<=9)palette_4111c0(m,slot);
    }

    // ---- lights ----
    // 410D00: light colour constants for the specular variant.
    void light_colours_410d00(bool on){
        if(on&&anim.specular_variant){
            // Port: xbox_lighting: the halved diffuse and c16 uploaded for every material (410D16's latch
            // kept them from the first one only; the unhalved values overwrote them in between).
            if(anim.specular_colours&&!restore_light_range)return;
            anim.specular_colours=1;vsc_exe(0x10,0x6222dc);
            for(u32 i=0;i<5;++i)if(tf.light_enabled[i])vsc(0x15+i,tf.light_specular[i]);
            return;
        }
        if(!anim.specular_colours)return;
        anim.specular_colours=0;vsc_exe(0x10,0x6222cc);
        for(u32 i=0;i<5;++i)if(tf.light_enabled[i])vsc(0x15+i,tf.light[i].diffuse);
    }
    // 410DD0: material colours of one 0x48-byte colour record (D3DMATERIAL9
    // diffuse +00, ambient +10, specular +20, emissive +30, power +40, alpha +44).
    void material_colours_410dd0(const std::vector<std::uint8_t>& system,u32 record,bool ambient_pass,u32 alpha_offset){
        float m[18];
        if(std::size_t(record)+0x48>system.size())Bytes::out_of_view(record,0x48,system.size());
        std::memcpy(m,system.data()+record,0x48);
        if(alpha_offset)m[3]=pmt<float>(system,alpha_offset);
        const bool reuse=g_render_cpu_colour_fast&&last_material_colours_valid&&
            std::memcmp(last_material_colours.data(),m,sizeof m)==0;
        // Stack vector [esp+0xC..0x18]: w = power bits; xyz from the last lit light.
        Vec4 v=g.stack_410dd0;
        if(!reuse){
        vsc(0x12,m+0,1);vsc(0x13,m+4,1);vsc(0x14,m+12,1);
        v[3]=m[16];
        for(std::int32_t k=4;k>=0;--k){
            if(!tf.light_enabled[k])continue;
            const auto& l=tf.light[k];
            v[0]=st(X(f32(l.specular[0]))*m[8]);v[1]=st(X(m[9])*f32(l.specular[1]));v[2]=st(X(f32(l.specular[2]))*m[10]);
            vsc(0x20+u32(k),v.data(),1);
        }
        g.stack_410dd0=v;
        if(g_render_cpu_colour_fast){std::memcpy(last_material_colours.data(),m,sizeof m);last_material_colours_valid=true;}
        }
        // Lights stay fixed during a flush. Its other constant writers use
        // disjoint registers, so equal colours retain the same material VS
        // constants. Ambient PS constants and exposure still apply every time.
        if(ambient_pass){
            const auto& l0=tf.light[0];
            const Vec4 v1{st(X(f32(l0.diffuse[0]))*m[0]),st(X(f32(l0.diffuse[1]))*m[1]),st(X(f32(l0.diffuse[2]))*m[2]),m[3]};
            const Vec4 v2{st(X(f32(tf.ambient_lit[0]))*m[4]+m[12]),st(X(f32(tf.ambient_lit[1]))*m[5]+m[13]),
                          st(X(f32(tf.ambient_lit[2]))*m[6]+m[14]),0.f};
            ds.pixel_constants(0,v1.data(),1);
            ds.pixel_constants(1,v2.data(),1);
            ds.pixel_constants(2,v.data(),1);
        }
        const X alpha=((X(m[17])+1.0f)*0.25f)*f32(px.alpha_scale)*255.0f;
        u32 a8=u32(ftol(alpha));
        if(a8<1u)a8=1;else if(a8>0xffu)a8=0xff;
        g.sky_exposure=a8;   // Port: sky_glow's alpha reference (410F4F)
        combiner_constants_40b4b0(0,4,a8<<24);
    }
    // Light API 410740 / 410710 / 4107A0 (410810 directional, 4109C0 spot,
    // 410B90 point); desc is the 0x94-byte light record: +00 enabled,
    // +04 D3DLIGHT9, +90 specular power.
    void lights_reset_410740(){
        tf.directional_count=0;tf.spot_count=0;tf.point_count=0;
        for(auto& on:tf.light_enabled)on=0;
        anim.specular_variant=0;anim.specular_colours=0;anim.specular_request=0;
        vsc_exe(0x10,0x6222cc);
    }
    static X clamp_power(Bytes desc){
        const float v=desc.f32(0x90);
        X f;
        if(!(std::isnan(v)||v>=1.f))f=X(1.f);        // fcomp 1.0 (test 5/jp): below -> 1.0
        else if(v>2.f)f=X(2.f);                        // fcomp 2.0 (test 41): above -> 2.0
        else f=X(v);                                   // NaN passes through
        return f*X(0.5f);
    }
    void light_specular(u32 slot,Bytes desc){
        const X f=clamp_power(desc);auto& sp=tf.light_specular[slot];
        sp[0]=bits(st(f*desc.f32(8)));sp[1]=bits(st(f*desc.f32(0xc)));sp[2]=bits(st(f*desc.f32(0x10)));sp[3]=desc.u32(0x14);
    }
    void light_record(u32 slot,Bytes desc){
        tf.light_enabled[slot]=1;
        desc.check(4,sizeof(render_state::Light));
        std::memcpy(&tf.light[slot],desc.data()+4,sizeof(render_state::Light));
    }
    static Vec4 desc_vec(Bytes desc,u32 o){return {desc.f32(o),desc.f32(o+4),desc.f32(o+8),desc.f32(o+12)};}
    void light_directional_410810(Bytes desc,u32 index){
        if(desc.u32(4)!=3u||index>=1u)return;
        light_record(index,desc);
        {auto v=desc_vec(desc,8);vsc(0x15+index,v.data(),1);}
        light_specular(index,desc);
        auto c=[&](const u32* a,u32 k){return f32(a[k]);};
        const Vec4 v{st((X(c(tf.light_colour,0))-c(tf.ambient,0))*0.5f),st((X(c(tf.light_colour,1))-c(tf.ambient,1))*0.5f),
                     st((X(c(tf.light_colour,2))-c(tf.ambient,2))*0.5f),0.f};
        vsc(0x1a,v.data(),1);
        for(u32 k=0;k<3;++k)tf.ambient_lit[k]=bits(st(X(c(tf.ambient,k))+desc.f32(0x28+k*4)));
        tf.ambient_lit[3]=0;
        const Vec4 v2{st(X(c(tf.ambient_lit,0))+v[0]),st(X(c(tf.ambient_lit,1))+v[1]),st(X(c(tf.ambient_lit,2))+v[2]),0.f};
        vsc(0x1b,v2.data(),1);
    }
    static X fcos(X v){return driving::x87_cos(v);} // FCOS: precision control not applied
    void light_spot_4109c0(Bytes desc,u32 index){
        if(desc.u32(4)!=2u||index>=2u)return;
        const auto slot=index+1u;
        if(!desc.u32(0)){tf.light_enabled[slot]=0;const Vec4 v{1.f,0.f,0.f,0.f};vsc(0x2c+index,v.data(),1);return;}
        light_record(slot,desc);
        {auto v=desc_vec(desc,8);vsc(0x16+index,v.data(),1);}
        {auto v=desc_vec(desc,0x28);vsc(0x1c+index,v.data(),1);}
        light_specular(slot,desc);
        {const Vec4 v{desc.f32(0x58),desc.f32(0x5c),desc.f32(0x60),desc.f32(0x50)};vsc(0x2c+index,v.data(),1);}
        const float c1=st(fcos(X(st(X(desc.f32(0x68))*0.5f))));
        const X c2=fcos(X(st(X(desc.f32(0x64))*0.5f)));
        const X inv=X(1.0f)/(c2-X(c1));
        // w of this vector is an uninitialised stack slot on the PC (0 here).
        const Vec4 v{st(inv),st(-(inv*X(c1))),desc.f32(0x54),0.f};
        vsc(0x30+index,v.data(),1);
    }
    void light_point_410b90(Bytes desc,u32 index){
        if(desc.u32(4)!=1u||index>=2u)return;
        const auto slot=index+3u;
        if(!desc.u32(0)){tf.light_enabled[slot]=0;const Vec4 v{1.f,0.f,0.f,0.f};vsc(0x2eu+index,v.data(),1);return;}
        light_record(slot,desc);
        {auto v=desc_vec(desc,8);vsc(0x18+index,v.data(),1);}
        {auto v=desc_vec(desc,0x28);vsc(0x1eu+index,v.data(),1);}
        light_specular(slot,desc);
        const Vec4 v{desc.f32(0x58),desc.f32(0x5c),desc.f32(0x60),desc.f32(0x50)};vsc(0x2eu+index,v.data(),1);
    }
    void light_add_4107a0(Bytes desc){
        switch(desc.u32(4)){
        case 3:light_directional_410810(desc,tf.directional_count++);break;
        case 2:if(desc.u32(0))light_spot_4109c0(desc,tf.spot_count++);break;
        case 1:if(desc.u32(0))light_point_410b90(desc,tf.point_count++);break;
        default:break;
        }
    }
    // 40D840 environment state: 40D870 fog, 40DD70 light colours, 40DB80
    // the five lights of the environment.
    void env_fog_40d870(Bytes fog,bool pixel_fog){
        using namespace d3d9;
        if(OR2_ENV_ON("OR2_HOST_FOG_TRACE")){
            static unsigned samples=0;
            if(++samples%120u==1u)std::fprintf(stdout,"[fog] enabled=%u mode=%u start=%.6g end=%.6g density=%.9g colour=%08x pixel=%d arcade=%d\n",
                fog.u32(0),fog.u32(4),double(fog.f32(8)),double(fog.f32(12)),double(fog.f32(16)),fog.u32(20),int(pixel_fog),int(enhancements::rendering_arcade_models()));
        }
        if constexpr(render::typed::native_renderer_required){
            namespace np=render::native_pass;
            const np::FogRecord input{fog.u32(0)!=0u,fog.u32(4),fog.f32(8),fog.f32(12),fog.f32(16),fog.u32(20)};
            const np::FogOptions options{pixel_fog,enhancements::rendering_arcade_models(),OR2_ENV_ON("OR2_FOG_LEGACY_PIXEL")};
            static const auto constants=pc_native_pass_fog_constants();
            const auto fog_state=np::fog(input,options,constants);
            // Disabled environments retain the previous table state. Scoped
            // fog-enable changes still take effect for the current draw.
            if(fog_state.enabled)g.native_fog=fog_state;
            else g.native_fog.vertex_terms=fog_state.vertex_terms;
            rs(RS_FOGENABLE,fog_state.enabled);
            return;
        }
        u32 enable=0;
        if(fog.u32(0)&&fog.u32(4)&&fog.f32(0x10)>exe_f(0x619a34))enable=1;
        rs(RS_FOGENABLE,enable);
        const bool arcade=enhancements::rendering_arcade_models()&&
            !OR2_ENV_ON("OR2_FOG_LEGACY_PIXEL");
        const Vec4 vertex_fog{fog.f32(0x10),-fog.f32(8),-fog.f32(12),
            arcade&&enable?float(fog.u32(4)):0.f};
        vsc(12,vertex_fog.data(),1);
        if(!enable)return;
        rs(RS_FOGCOLOR,fog.u32(0x14));
        if(arcade){rs(RS_FOGTABLEMODE,0);return;}
        const u32 mode=fog.u32(4);
        if(mode==3u){
            rs(RS_FOGSTART,fog.u32(8)^0x80000000u);rs(RS_FOGEND,fog.u32(0xc)^0x80000000u);rs(RS_FOGTABLEMODE,3);return;
        }
        if(mode!=1u&&mode!=2u){rs(RS_FOGTABLEMODE,0);return;}
        // Port: arcade_models: the arcade's fog curve on the same scn_env_fog data (Jennifer
        // SetFogState 80EA364 + its vertex programs: 2^-(d z) / 2^-(d z)^2), i.e. the density
        // x ln 2 (EXP) or x sqrt(ln 2) (EXP2) in the PC's e-based fog.
        u32 density=fog.u32(0x10);
        if(enhancements::rendering_arcade_models())
            density=bits(fog.f32(0x10)*(mode==1u?0.69314718f:0.83255461f));
        // Arcade vertex programs evaluate the exponential curve directly, even
        // when the PC configuration requests its legacy linear approximation.
        if(pixel_fog||enhancements::rendering_arcade_models()){
            rs(RS_FOGDENSITY,density);rs(RS_FOGTABLEMODE,mode);return;
        }
        // Exponential fog approximated by a linear ramp between two densities.
        const bool exp2=mode==2u;
        float density_f;std::memcpy(&density_f,&density,4);
        const X r=X(1.0f)/X(density_f);
        const X a=X(exe_f(exp2?0x61f644:0x61f63c))*r;
        const X b=r*X(exe_f(exp2?0x61f648:0x61f640));
        const X q=X(exe_f(exp2?0x62815c:0x628158))/(b-a);
        const float qf=st(q);
        float l8=st(X(exe_f(0x6280f0))-q*a);
        if(l8>1.0f)l8=1.0f;
        const float inv=st(X(1.0f)/X(qf));
        rs(RS_FOGSTART,bits(st((X(1.0f)-X(l8))*X(inv))));
        rs(RS_FOGEND,bits(st(X(inv)*X(l8))));
        rs(RS_FOGTABLEMODE,3);
    }
    void env_colours_40dd70(Bytes light){
        for(u32 k=0;k<3;++k){tf.light_colour[k]=light.u32(0x6c+k*4);tf.ambient[k]=light.u32(0x78+k*4);}
        tf.light_colour[3]=bits(1.f);tf.ambient[3]=bits(1.f);
    }
    void env_light(u32 index,Bytes light){
        const auto enabled=light.u32(0);
        if constexpr(render::typed::native_renderer_required){
            auto& slot=pc_scene_effect_lighting().lights[index];
            if(enabled){
                u32 words[26];
                for(unsigned k=0;k<26;++k)words[k]=light.u32(4+k*4);
                slot=pc_effect_light(words,true);
            }else slot.enabled=false;
        }else{
            d.light_enable(index,enabled);
            if(enabled){
                u32 words[26];
                for(unsigned k=0;k<26;++k)words[k]=light.u32(4+k*4);
                d.set_light(index,words);
            }
        }
        light_add_4107a0(light);
    }

    // ---- pixel pipeline ----
    // 40B0C0: combiner block from the stage entries (at most nine slots;
    // missing colour/alpha entries pass the previous result through).
    void combiner_block_40b0c0(bool skip_final){
        pc_pixel_program_build_block(px,skip_final);
    }
    // 40B200: pixel shader of the combiner block (linker + cache by Adler-32).
    // Port: sky_glow (enhancements/sky_glow.hpp): the combiner block 89BC28 (alpha ops 89BC28,
    // their second words 89BC9C, the slot count 89BD14) holds the exposure op 0x10101230 / 0x4C00,
    // so the shader 40B200 links writes the exposure (40AF80 then sets its alpha reference).
    bool writes_exposure()const{
        if(g.pixel_program_exposure_known)return g.pixel_program_exposure;
        g.materialize_pixel_block();
        const auto& b=px.block;const u32 n=b.slots&0xfu;
        for(u32 i=0;i<n&&i<9u;++i)if(enhancements::sky_glow_exposure_op(b.alpha_op[i],b.alpha_arg[i]))return true;
        return false;
    }
    u32 pixel_program_variant()const{
        return (g.pixel_shader_14()?1u:0u)|(enhancements::glow_exposure_on()?2u:0u)|
            (restore_light_range?4u:0u)|(arcade_combiner?8u:0u);
    }
    void pixel_shader_40b200(){
        g.materialize_pixel_block();
        std::array<std::uint8_t,0x108> block;
        const bool code_key=g_render_cpu_program_fast&&(px.block.slots&15u)<=9u;
        if(code_key)block=PcPixelBlockCache::program_key(px.block);
        else std::memcpy(block.data(),&px.block,0x108);
        const u32 variant=pixel_program_variant();
        auto& shader=g.shader();
        bool inserted=false;
        auto* cached=&g.ps_blocks.acquire(block,g_pixel_block_index,inserted);
        if(inserted)cached->hash=pc_adler32_43a6f0(block.data(),0x108);
        if(cached->shader_valid&(1u<<variant)){shader.pixel_shader=cached->shaders[variant];return;}
        const u32 hash=cached->hash;
        const std::uint64_t key=(std::uint64_t(hash)<<4)|variant|(code_key?(std::uint64_t(1)<<63):0u);
        const auto found=g.pixel_shader_lookup.find(key);
        if(found!=g.pixel_shader_lookup.end()){
            shader.pixel_shader=cached->shaders[variant]=found->second;cached->shader_valid|=1u<<variant;return;
        }
        const auto t=pc_pixel_program_tokens(px,variant);
        // D3DXDisassembleShader on failure only feeds the debug output.
        shader.pixel_shader=d.create_pixel_shader(t.data());
        if(shader.pixel_shader)try{PcShaderProgram program;if(pc_shader_split(t.data(),program))g.pixel_programs.emplace(shader.pixel_shader,std::move(program));}
            catch(const std::bad_alloc&){/* Optional batching metadata: retain the created shader and use the original draw path. */}
        g.pixel_shaders_95aeec.push_back({hash,shader.pixel_shader,variant});
        g.pixel_shader_lookup.emplace(key,shader.pixel_shader);
        cached->shaders[variant]=shader.pixel_shader;cached->shader_valid|=1u<<variant;
    }
    // 40AF80: apply the pixel pipeline (combiner shader, or a fixed shader
    // for mode 89BC20 != 0).
    void apply_pixel_40af80(){
        using namespace d3d9;
        const bool skip_final=g.shader().skip_final();
        const u32 variant=pixel_program_variant();
        if(g.pixel_variant!=variant){g.pixel_variant=variant;px.dirty=1;}
        if(!px.mode){
            if(px.dirty){
                PcPixelShapeCache::Key shape;unsigned slot=0;
                const bool eligible=g_render_cpu_shape_fast&&PcPixelShapeCache::key(px,variant,skip_final,shape);
                if(eligible&&g.pixel_shapes.find(shape,slot)){
                    if constexpr(DevSwitches)if(g.pixel_shapes.stats.hits==1)std::fprintf(stderr,"[render CPU] pixel-shape reuse active\n");
                    const auto& cached=g.pixel_shapes.entry(slot);
                    g.shader().pixel_shader=cached.shader;g.pixel_program_exposure=cached.exposure;g.pixel_program_exposure_known=true;
                    g.defer_pixel_block(slot,px,skip_final);
                }else{
                    if(g_render_cpu_shape_fast&&!eligible)++g.pixel_shapes.stats.fallbacks;
                    // Materialize before replacing a cache slot: external/raw
                    // readers retain the exact original block, including history.
                    g.materialize_pixel_block();
                    combiner_block_40b0c0(skip_final);
                    pixel_shader_40b200();
                    g.pixel_program_exposure_known=false;
                    if(eligible)g.pixel_shapes.remember(slot,shape,px.block,g.shader().pixel_shader,writes_exposure());
                }
                ds.pixel_shader(g.shader().pixel_shader);
                light_colours_410d00(true);
                px.applied_mode=px.mode;px.dirty=0;
            }
            if(!px.alpha_test)return;
            rs(RS_COLORWRITEENABLE,skip_final?px.colour_write_rgb:px.colour_write);
            // Port: sky_glow (40B027 / 40B039: 0x80).
            rs(RS_ALPHAREF,enhancements::glow_exposure_on()?enhancements::sky_glow_alpha_ref(writes_exposure(),g.sky_exposure):0x80u);
            return;
        }
        if(px.applied_mode==px.mode)return;
        ds.pixel_shader(pipeline_word(px.fixed_shader,px.mode));
        light_colours_410d00(false);
        const auto previous=px.applied_mode;
        if((previous==0u||previous==0xcu)&&px.alpha_test){rs(RS_COLORWRITEENABLE,px.colour_write_rgb);rs(RS_ALPHAREF,px.alpha_ref);}
        px.applied_mode=px.mode;px.dirty=1;
    }
    static u32 texture_of(const PcPmtResources& bank,u32 index){
        return pmt_u32(bank.system,pmt_u32(bank.system,bank.texture_table_24)+index*4u);
    }
    bool colour_alternative(u32 list,u32 key,u32 index,u32& value){
        colour_alt_observation.query();
        const bool reuse=colour_alt_fast&&(c.material_programs_safe||c.colour_provider_snapshot_safe);
        bool found=false;
        if(reuse&&colour_alternatives.find(list,key,index,found,value)){colour_alt_observation.hit();return found;}
        colour_alt_observation.callback();found=c.colour_alt(list,key,index,value);
        if(reuse)colour_alternatives.remember(list,key,index,found,value);
        return found;
    }
    // 408F90: render states of the changed material flags (bit 0 specular,
    // 1 two-sided, 3 depth bias in bits 23..26, 4 no fog, 8..15 blend
    // factors, 16..18 blend op, 19..22 fixed shader mode, 27..28 vertex
    // constant 9).
    void material_states_408f90(u32 changed,u32 flags,const PcPmtResources& bank,const PmtMaterial* mat,u32 mirrored){
        using namespace d3d9;
        const auto low=changed&0xffu,now=flags&0xffu;
        if(low){
            if(low&1u)rs(RS_SPECULARENABLE,now&1u);
            if(low&2u)rs(RS_CULLMODE,(now&2u)?CULL_NONE:(mirrored?CULL_CCW:CULL_CW));
            if(low&8u){
                float bias=0.f;
                if(now&8u)bias=st(-(X(std::int32_t((flags>>23)&0xfu))*exe_f(0x628160)));
                rs(RS_DEPTHBIAS,bits(bias));
            }
            if(low&0x10u)rs(RS_FOGENABLE,(now&0x10u)?0u:mc.saved_fog_enable);
        }
        const auto high=changed&0xffffff00u;
        if(!high)return;
        if(high&0xf00u)rs(RS_SRCBLEND,exe_u(0x61e784+((flags>>8)&0xfu)*4));
        if(high&0xf000u)rs(RS_DESTBLEND,exe_u(0x61e784+((flags>>12)&0xfu)*4));
        if(high&0x70000u)rs(RS_BLENDOP,exe_u(0x61e7b0+((flags>>16)&7u)*4));
        if(high&0x780000u){
            last_material_layers_valid=false;
            const auto old=(mc.material_flags>>19)&0xfu;
            if(old==4u||old==5u){   // undo the cube / reflection textures of stages 2..3
                if(old==5u)texture_matrix_411230(0,1);
                ds.texture(3,mc.saved_texture3);
                samp(3,SAMP_ADDRESSU,mc.saved_address3);samp(3,SAMP_ADDRESSV,mc.saved_address3);
                if(old==5u)samp(3,SAMP_MAGFILTER,2);
                else mc.texture_key[2]=Unknown;
                mc.texture_key[0]=Unknown;mc.texture_key[1]=Unknown;mc.texture_key[3]=Unknown;
            }
            const auto f=(flags>>19)&0xfu;
            if(f==4u){              // normal cube in stages 2 and 3
                px.mode=4;
                ds.texture(2,mc.normal_cube);ds.texture(3,mc.normal_cube);
                samp(2,SAMP_ADDRESSU,3);samp(2,SAMP_ADDRESSV,3);samp(3,SAMP_ADDRESSU,3);samp(3,SAMP_ADDRESSV,3);
                mc.texture_key[2]=None;mc.colour_index=Unknown;mc.texture_key[3]=0x7fffffff;
            }else if(f==5u){        // environment reflection in stage 3
                std::memcpy(tf.slot[3],g.view().environment,64);
                px.mode=5;tf.texture_matrix_type[1]=0x30000;
                texture_matrix_411230(3,1);
                ds.texture(3,texture_of(bank,mat->environment_texture));
                samp(3,SAMP_ADDRESSU,3);samp(3,SAMP_ADDRESSV,3);samp(3,SAMP_MINFILTER,2);samp(3,SAMP_MAGFILTER,2);
                mc.texture_key[1]=None;mc.texture_key[3]=0x7fffffff;
            }else px.mode=f;
        }
        if(high&0x18000000u)vsc(9,g.reflection().colour_constant[(flags>>27)&3u]);
    }
    // 409430: texture stage of the changed layer flags (bits 0..9 texture
    // coordinate sources, 10..21 sampler address/filter, 21..25 colour mode).
    void texture_stage_409430(u32 changed,u32 s,u32 flags,const PmtLayer* layer,bool authored_filter=false){
        using namespace d3d9;
        u32 sampler_flags=flags,high;
        const auto mode_index=exe_u(0x61e750+((flags>>21)&0x1fu)*4);
        auto load_texture_matrix=[&](const M& m,u32 type,u32 mode){
            set_matrix_410f90(m,s+2);tf.texture_matrix_type[s]=type;texture_matrix_411230(mode,s);
        };
        if(!(changed&0x3ffu)){high=changed;}
        else{
            const auto now=flags&0x3ffu,off=~now&(changed&0x3ffu);
            high=changed&0xfffffc00u;
            if(off&0x20u){stage_mode_40b800(s,mode_index);stage_alpha_mode4(s);}
            if(off&1u)stage_mode_40b800(s,mode_index);
            if(off&0x8eu){stage_mode_40b800(s,mode_index);stage_alpha_mode4(s);tf.texture_matrix_type[s]=0;texture_matrix_411230(0,s);}
            if(now&4u){
                load_texture_matrix(exe_matrix(0x61e710),0x10000,2);
                stage_mode_40b800(s,0xd);stage_alpha_mode3(s);
            }
            if(now&8u){
                load_texture_matrix(render_state::load(g.view().environment),0x30000,3);
                stage_mode_40b800(s,0xd);stage_alpha_mode3(s);
            }
            if(now&0x80u){
                load_texture_matrix(render_state::load(g.view().environment),0x30000,3);
                stage_colour_40b710(s,texreg(s)|0x15203510u,0xd00);
                auto& e=combiner(s,px.stage[s].colour_count++);
                px.dirty=1;px.colour_mode[s]=0x1b;e.colour_arg=0xc00;
                e.colour_op=(temp(s)<<8)|(texreg(s)<<24)|0xd0020u;
                if(s!=0u){
                    stage_append_40b760(s,0x5080000,0x50);stage_append_40b760(s,0x5380000,0x20050);
                    stage_alpha_40b7b0(s,0x14301010,0xc0);
                }else{
                    stage_append_40b760(s,0,0x50);
                    stage_alpha_mode3(s);
                }
            }
            if(now&2u){
                load_texture_matrix(render_state::load(g.view().environment),0x30000,3);
                const auto q=temp(s);
                stage_colour_40b710(s,((((q<<16)|q|0x2010u))<<8)|texreg(s),0xc00);
                stage_alpha_default(s,2,(texreg(s)<<24)|0x10301010u);
            }
            if(now&1u){
                const auto t=texreg(s)<<24;
                stage_colour_40b710(s,t|0x50000u,0x50);
                stage_alpha_default(s,4,(temp(s)<<16)|t|0x10101010u);
            }
            if((now&0x20u)&&layer){
                const auto m=layer->bump_matrix;
                tss(s,TSS_BUMPENVMAT00,m);tss(s,TSS_BUMPENVMAT01,0);tss(s,TSS_BUMPENVMAT10,0);tss(s,TSS_BUMPENVMAT11,m);
            }
        }
        if(!high)return;
        if(high&0x3e00000u){
            if(!(flags&0xafu)){stage_mode_40b800(s,mode_index);stage_alpha_mode4(s);}
        }
        if(high&0x1c00u){       // ADDRESSU (mirror-once becomes mirror)
            if((sampler_flags&0x1c00u)==0x1400u)sampler_flags=(sampler_flags&0xffffebffu)|0x800u;
            samp(s,SAMP_ADDRESSU,(sampler_flags>>10)&7u);
        }
        if(high&0xe000u){       // ADDRESSV
            if((sampler_flags&0xe000u)==0xa000u)sampler_flags=(sampler_flags&0xffff5fffu)|0x4000u;
            samp(s,SAMP_ADDRESSV,(sampler_flags>>13)&7u);
        }
        const u32 aniso=authored_filter?0u:enhancements::tweak_anisotropy();   // Port: anisotropic_filtering
        if(high&0x70000u){      // MAG/MINFILTER (3+: anisotropic when enabled)
            const auto f=(sampler_flags>>16)&7u;
            const auto& sh=g.shader();
            if(aniso>1u&&f>=2u){samp(s,SAMP_MAXANISOTROPY,aniso);samp(s,SAMP_MAGFILTER,3);samp(s,SAMP_MINFILTER,3);}
            else if(f<3u){samp(s,SAMP_MAGFILTER,f);samp(s,SAMP_MINFILTER,f);}
            else{samp(s,SAMP_MAGFILTER,sh.anisotropic_mag()?3u:2u);samp(s,SAMP_MINFILTER,sh.anisotropic_min()?3u:2u);}
        }
        if(high&0x180000u){     // MIPFILTER
            if((sampler_flags&0x180000u)>0x100000u)sampler_flags=(sampler_flags&0xffefffffu)|0x80000u;
            const u32 mip=(sampler_flags>>19)&3u;
            samp(s,SAMP_MIPFILTER,aniso>1u&&mip==1u?2u:mip);
        }
        if((high&0xf0000000u)&&!(sampler_flags&0x8eu))tf.texture_matrix_type[s]=0;
    }
    // 408C80: material of one draw (render states, three texture layers,
    // colours, then the pixel pipeline).
    void material_408c80(const DrawEntry& e,const PcPmtResources& bank,u32 material_offset,const PmtMaterial* prepared_material=nullptr){
        OR2_PERF_ZONE("408C80 material");
        const auto mat=prepared_material?*prepared_material:pmt<PmtMaterial>(bank.system,material_offset);
        const bool arcade_water=((mat.flags>>19)&15u)==5u&&
            pmt_u32(bank.system,e.object)==enhancements::ArcadeObjectLightingTag;
        static constexpr std::array<u32,6> CubeStates{d3d9::SAMP_MINFILTER,d3d9::SAMP_MAGFILTER,d3d9::SAMP_MIPFILTER,
            d3d9::SAMP_MAXANISOTROPY,d3d9::SAMP_MIPMAPLODBIAS,d3d9::SAMP_MAXMIPLEVEL};
        if(g.arcade_cube_sampler_active&&!arcade_water){
            for(unsigned k=0;k<CubeStates.size();++k)samp(3,CubeStates[k],g.arcade_cube_sampler_saved[k]);
            g.arcade_cube_sampler_active=false;
        }

        if(!bank.texture_table_24)throw std::runtime_error("408C80 bank without texture table (uninitialised on the PC)");
        if(const auto changed=mc.material_flags^mat.flags){
            OR2_PERF_ZONE("408C80: 408F90 states");
            material_states_408f90(changed,mat.flags,bank,&mat,e.flags&1u);
            mc.material_flags=mat.flags;
        }
        {OR2_PERF_ZONE("408C80: texture layers");
        // This cache lives only for this flush. Shader/fixed-mode changes
        // invalidate it; sampler policy and per-material exceptions are keys.
        const bool reuse_layers=g_render_cpu_layers_fast&&last_material_layers_valid&&
            last_layers_resource==e.resource&&last_layers_id==e.id_high&&last_layers_list==e.colour_list&&last_layers_colour==e.colour&&
            last_layers_flags==mat.flags&&
            last_layers_water==arcade_water&&last_layers_dirty==g.sampler_filters_dirty&&last_layers_authored==g.authored_sampler_mask&&
            std::memcmp(last_material_layers.data(),mat.layer,sizeof mat.layer)==0;
        if(!reuse_layers){
        for(u32 s=0;s<3;++s){
            auto layer=mat.layer[s];
            // Deep Lake's cutout mountain uses the whole texture once vertically. Wrapping
            // samples the opaque bottom row at its top edge, producing dots above the ridge.
            // Resource 0x10 is the pinned retail Lake course bank, in either model layout.
            if(s==0u&&e.resource==0x10u&&layer.texture==61u&&mat.flags==0x5400u)
                layer.flags=(layer.flags&~0xe000u)|0x6000u;   // clamp V; keep U and other sampler flags

            if(layer.texture==None){
                if(mc.texture_key[s]==None)continue;
                mc.texture_key[s]=None;
                ds.texture(s,0);
                if(px.texture[s].bound){px.texture[s].bound=0;px.dirty=1;}
                stage_mode_40b800(s,3);
                stage_alpha_mode3(s);
                texture_matrix_411230(0,s);
                mc.layer_flags[s]=(mc.layer_flags[s]&0xfffffc00u)|0x3e00000u;
                continue;
            }
            u32 key=layer.texture|e.id_high;
            u32 texture=g_render_cpu_fast?0u:texture_of(bank,layer.texture);
            bool alternate_texture=false;
            u32 alt=0;
            if(e.colour_list&&c.colour_alt&&colour_alternative(e.colour_list,key,e.colour,alt)&&alt!=None){
                key=alt;
                alternate_texture=true;
                // The original alternate key is already enough to decide
                // whether this handle can be consumed. Unknown providers keep
                // their bank calls and errors even when the key is unchanged.
                if(!colour_alt_fast||!(c.material_programs_safe||c.colour_provider_snapshot_safe)||mc.texture_key[s]!=key||colour_alt_validated_key!=key){
                colour_alt_observation.bank();
                auto* other=c.bank(alt>>16);
                if(!other)throw std::runtime_error("408C80 colour texture bank not loaded");
                if((alt&0xffffu)>=pmt_u32(other->system,8))texture=0;
                else texture=texture_of(*other,alt&0xffffu);
                colour_alt_validated_key=key;
                }else colour_alt_observation.omit();
            }
            if(mc.texture_key[s]!=key){
                if(g_render_cpu_fast&&!alternate_texture)texture=texture_of(bank,layer.texture);
                if(px.texture[s].bound!=1u){px.texture[s].bound=1;px.dirty=1;}
                mc.texture_key[s]=key;
                ds.texture(s,texture);
            }
            samp(s,d3d9::SAMP_MIPMAPLODBIAS,layer.lod_bias);
            // Filtering the normal map anisotropically changes the reflected
            // wave shapes. Lindbergh uses the authored linear sampler here.
            const bool authored=s==0u&&arcade_water;
            u32 changed=mc.layer_flags[s]^layer.flags;
            const u32 bit=1u<<s;
            if(g.sampler_filters_dirty&bit){changed|=0x1f0000u;g.sampler_filters_dirty&=~bit;}
            if(bool(g.authored_sampler_mask&bit)!=authored){
                g.authored_sampler_mask=(g.authored_sampler_mask&~bit)|(authored?bit:0u);
                changed|=0x70000u;   // restore filters even when layer flags match
            }
            if(changed){
                mc.layer_flags[s]=layer.flags;
                texture_stage_409430(changed,s,layer.flags,&layer,authored);
            }
        }
        if(g_render_cpu_layers_fast){
            std::memcpy(last_material_layers.data(),mat.layer,sizeof mat.layer);
            last_layers_resource=e.resource;last_layers_id=e.id_high;last_layers_list=e.colour_list;last_layers_colour=e.colour;
            last_layers_flags=mat.flags;
            last_layers_water=arcade_water;last_layers_dirty=g.sampler_filters_dirty;last_layers_authored=g.authored_sampler_mask;
            last_material_layers_valid=true;
        }
        }
        }

        if(arcade_water){
            if(!g.arcade_cube_sampler_active){
                for(unsigned k=0;k<CubeStates.size();++k)g.arcade_cube_sampler_saved[k]=pc_get_sampler_state(d,3,CubeStates[k]);
                g.arcade_cube_sampler_active=true;
            }
            // Lindbergh sets NEAREST_MIPMAP_LINEAR but clamps the cube to level 0.
            // D3D MAXMIPLEVEL is a lower bound, so disable mip selection to retain
            // the original effective point-min/linear-mag sampling of the base face.
            constexpr std::array<u32,6> Values{1u,2u,0u,1u,0u,0u};
            for(unsigned k=0;k<CubeStates.size();++k)samp(3,CubeStates[k],Values[k]);
        }
        const auto object_key=g.object_key(e.resource,e.object); // symbolic object pointer
        const bool cube_sky=arcade_combiner&&(e.flags&(DrawFlagCubeSky|DrawFlagCubeSkyFade));
        if(cube_sky||cube_sky_fog_disabled){
            // Lindbergh VP273 writes a constant fog factor of 1 into the cube.
            rs(d3d9::RS_FOGENABLE,cube_sky||(mat.flags&0x10u)?0u:mc.saved_fog_enable);
            cube_sky_fog_disabled=cube_sky;
        }
        u32 alpha_offset=0;
        if(cube_sky&&(e.flags&DrawFlagCubeSky)){
            const auto info=pmt_u32(bank.system,e.object+0x18u);
            if(std::size_t(info)+0x3cu<=bank.system.size()&&
               pmt_u32(bank.system,info+0x34u)==enhancements::ArcadeDiffuseAlphaInfoTag){
                const auto alphas=pmt_u32(bank.system,info+0x38u);
                const auto offset=std::size_t(alphas)+std::size_t(mat.colour_index)*4u;
                if(alphas&&offset+4u<=bank.system.size())alpha_offset=u32(offset);
            }
        }
        if(mc.colour_index!=mat.colour_index||mc.object_key!=object_key||diffuse_alpha_override!=alpha_offset){
            const bool ambient_pass=mc.colour_index==Unknown;
            OR2_PERF_ZONE("408C80: 410DD0 colours");
            const auto colours=pmt_u32(bank.system,e.object+0x38);
            material_colours_410dd0(bank.system,colours+mat.colour_index*0x48u,ambient_pass,alpha_offset);
            diffuse_alpha_override=alpha_offset;
            mc.colour_index=mat.colour_index;mc.object_key=object_key;
        }
        // Port: sky_glow ignores 408F56's bit: the exposure stage is always linked.
        const std::uint8_t skip_final=enhancements::glow_exposure_on()?0u:std::uint8_t((mat.layer[0].flags>>8)&1u);
        auto& sh=g.shader();
        if(std::uint8_t(sh.skip_final_word)!=skip_final){sh.set_skip_final(skip_final);px.dirty=1;}
        OR2_PERF_ZONE("408C80: 40AF80 pixel");
        apply_pixel_40af80();
    }
    void material_static_states(u32 changed,const PcStaticMaterialProgram& recipe,const PcPmtResources& bank,u32 mirrored){
        const auto flags=recipe.material.flags;
        // Fixed reflection/cube cleanup remains the original implementation.
        if((changed&0x780000u)&&((mc.material_flags>>19)&15u)){
            material_states_408f90(changed,flags,bank,&recipe.material,mirrored);return;
        }
        using namespace d3d9;
        if(changed&1u)rs(RS_SPECULARENABLE,flags&1u);
        if(changed&2u)rs(RS_CULLMODE,(flags&2u)?CULL_NONE:(mirrored?CULL_CCW:CULL_CW));
        if(changed&8u){
            float bias=0.f;
            if(flags&8u)bias=st(-(X(std::int32_t((flags>>23)&15u))*exe_f(0x628160)));
            rs(RS_DEPTHBIAS,bits(bias));
        }
        if(changed&0x10u)rs(RS_FOGENABLE,(flags&0x10u)?0u:mc.saved_fog_enable);
        if(changed&0xf00u)rs(RS_SRCBLEND,recipe.source_blend);
        if(changed&0xf000u)rs(RS_DESTBLEND,recipe.destination_blend);
        if(changed&0x70000u)rs(RS_BLENDOP,recipe.blend_operation);
        if(changed&0x18000000u)vsc(9,g.reflection().colour_constant[(flags>>27)&3u]);
    }

    void material_static_stage(u32 changed,u32 s,const PcStaticMaterialProgram& recipe,bool authored_filter){
        using namespace d3d9;
        const auto flags=recipe.material.layer[0].flags;
        u32 high=changed;
        if(changed&0x3ffu){
            const auto off=~flags&(changed&0x3ffu);high=changed&0xfffffc00u;
            if(off&0x20u){stage_mode_40b800(s,recipe.stage_mode);stage_alpha_mode4(s);}
            if(off&1u)stage_mode_40b800(s,recipe.stage_mode);
            if(off&0x8eu){stage_mode_40b800(s,recipe.stage_mode);stage_alpha_mode4(s);tf.texture_matrix_type[s]=0;texture_matrix_411230(0,s);}
            // The prepared source excludes every now&0xAF special coordinate,
            // reflection and bump branch. Off transitions above remain live.
        }
        if(!high)return;
        if(high&0x3e00000u){stage_mode_40b800(s,recipe.stage_mode);stage_alpha_mode4(s);}
        if(high&0x1c00u)samp(s,SAMP_ADDRESSU,recipe.address_u);
        if(high&0xe000u)samp(s,SAMP_ADDRESSV,recipe.address_v);
        const u32 aniso=authored_filter?0u:enhancements::tweak_anisotropy();
        if(high&0x70000u){
            const auto f=recipe.filter;const auto& sh=g.shader();
            if(aniso>1u&&f>=2u){samp(s,SAMP_MAXANISOTROPY,aniso);samp(s,SAMP_MAGFILTER,3);samp(s,SAMP_MINFILTER,3);}
            else if(f<3u){samp(s,SAMP_MAGFILTER,f);samp(s,SAMP_MINFILTER,f);}
            else{samp(s,SAMP_MAGFILTER,sh.anisotropic_mag()?3u:2u);samp(s,SAMP_MINFILTER,sh.anisotropic_min()?3u:2u);}
        }
        if(high&0x180000u)samp(s,SAMP_MIPFILTER,aniso>1u&&recipe.mip_filter==1u?2u:recipe.mip_filter);
        if(high&0xf0000000u)tf.texture_matrix_type[s]=0;
    }

    void material_static_execute(const DrawEntry& e,const PcPmtResources& bank,const PcStaticMaterialProgram& recipe,bool observe=true){
        if(observe)pc_static_material_note_direct();
        const auto& mat=recipe.material;
        if(!bank.texture_table_24)throw std::runtime_error("408C80 bank without texture table (uninitialised on the PC)");
        if(const auto changed=mc.material_flags^mat.flags){
            OR2_PERF_ZONE("408C80: 408F90 states");
            material_static_states(changed,recipe,bank,e.flags&1u);
            mc.material_flags=mat.flags;
        }

        {
            constexpr u32 s=0;const auto& layer=mat.layer[0];
            u32 key=layer.texture|e.id_high;
            u32 texture=g_render_cpu_fast?0u:texture_of(bank,layer.texture);
            bool alternate_texture=false;
            u32 alt=0;
            if(e.colour_list&&c.colour_alt&&colour_alternative(e.colour_list,key,e.colour,alt)&&alt!=None){
                key=alt;
                alternate_texture=true;
                // The original alternate key is already enough to decide
                // whether this handle can be consumed. Unknown providers keep
                // their bank calls and errors even when the key is unchanged.
                if(!colour_alt_fast||!(c.material_programs_safe||c.colour_provider_snapshot_safe)||mc.texture_key[s]!=key||colour_alt_validated_key!=key){
                colour_alt_observation.bank();
                auto* other=c.bank(alt>>16);
                if(!other)throw std::runtime_error("408C80 colour texture bank not loaded");
                if((alt&0xffffu)>=pmt_u32(other->system,8))texture=0;
                else texture=texture_of(*other,alt&0xffffu);
                colour_alt_validated_key=key;
                }else colour_alt_observation.omit();
            }
            if(mc.texture_key[s]!=key){
                if(g_render_cpu_fast&&!alternate_texture)texture=texture_of(bank,layer.texture);
                if(px.texture[s].bound!=1u){px.texture[s].bound=1;px.dirty=1;}
                mc.texture_key[s]=key;
                ds.texture(s,texture);
            }
            samp(s,d3d9::SAMP_MIPMAPLODBIAS,layer.lod_bias);
            // Filtering the normal map anisotropically changes the reflected
            // wave shapes. Lindbergh uses the authored linear sampler here.
            constexpr bool authored=false;
            u32 changed=mc.layer_flags[s]^layer.flags;
            const u32 bit=1u<<s;
            if(g.sampler_filters_dirty&bit){changed|=0x1f0000u;g.sampler_filters_dirty&=~bit;}
            if(bool(g.authored_sampler_mask&bit)!=authored){
                g.authored_sampler_mask=(g.authored_sampler_mask&~bit)|(authored?bit:0u);
                changed|=0x70000u;   // restore filters even when layer flags match
            }
            if(changed){
                mc.layer_flags[s]=layer.flags;
                material_static_stage(changed,s,recipe,authored);
            }
        
        }
        if(observe)pc_static_material_note_empty();
        if((mc.texture_key[1]&mc.texture_key[2])!=None){

            if(mc.texture_key[1]!=None){constexpr u32 s=1;if(observe)pc_static_material_note_empty(true);
                mc.texture_key[s]=None;
                ds.texture(s,0);
                if(px.texture[s].bound){px.texture[s].bound=0;px.dirty=1;}
                stage_mode_40b800(s,3);
                stage_alpha_mode3(s);
                texture_matrix_411230(0,s);
                mc.layer_flags[s]=(mc.layer_flags[s]&0xfffffc00u)|0x3e00000u;
            
            }

            if(mc.texture_key[2]!=None){constexpr u32 s=2;if(observe)pc_static_material_note_empty(true);
                mc.texture_key[s]=None;
                ds.texture(s,0);
                if(px.texture[s].bound){px.texture[s].bound=0;px.dirty=1;}
                stage_mode_40b800(s,3);
                stage_alpha_mode3(s);
                texture_matrix_411230(0,s);
                mc.layer_flags[s]=(mc.layer_flags[s]&0xfffffc00u)|0x3e00000u;
            
            }
        }
        const auto object_key=g.object_key(e.resource,e.object);
        constexpr u32 alpha_offset=0;
        if(mc.colour_index!=mat.colour_index||mc.object_key!=object_key||diffuse_alpha_override!=alpha_offset){
            const bool ambient_pass=mc.colour_index==Unknown;
            OR2_PERF_ZONE("408C80: 410DD0 colours");
            const auto colours=pmt_u32(bank.system,e.object+0x38);
            material_colours_410dd0(bank.system,colours+mat.colour_index*0x48u,ambient_pass,alpha_offset);
            diffuse_alpha_override=alpha_offset;
            mc.colour_index=mat.colour_index;mc.object_key=object_key;
        }
        // Port: sky_glow ignores 408F56's bit: the exposure stage is always linked.
        const std::uint8_t skip_final=enhancements::glow_exposure_on()?0u:std::uint8_t((mat.layer[0].flags>>8)&1u);
        auto& sh=g.shader();
        if(std::uint8_t(sh.skip_final_word)!=skip_final){sh.set_skip_final(skip_final);px.dirty=1;}
        OR2_PERF_ZONE("408C80: 40AF80 pixel");
        apply_pixel_40af80();

    }

#if defined(_MSC_VER)
    __declspec(noinline)
#else
    __attribute__((noinline))
#endif
    bool material_static_control(const DrawEntry& e,const PcPmtResources& bank,u32 material,u32 program){
        const auto* source=pc_static_material_program(*static_control,c,bank,program,e.object,material);
        if(!source)return false;
        const PcStaticMaterialContext state{g_render_cpu_layers_fast,arcade_combiner,g.arcade_cube_sampler_active,cube_sky_fog_disabled,
            (mc.material_flags>>19)&15u,px.mode,px.applied_mode,px.dirty,(g.sampler_filters_dirty|g.authored_sampler_mask)&~7u,
            px.texture[0].bound>1u||px.texture[1].bound>1u||px.texture[2].bound>1u,c.goal_trace!=nullptr,runtime_attribution_enabled()};
        const auto refusal=pc_static_material_context_refusal(state);
        if(refusal!=PcStaticMaterialRefusal::Ready){pc_static_material_note_refusal(refusal);return false;}
        material_static_execute(e,bank,*source);return true;
    }
    ProgramCpu material_program_cpu(){
        g.materialize_pixel_block();ProgramCpu out{};unsigned at=0;
        auto copy=[&](const auto& value){std::memcpy(out.data()+at,&value,sizeof value);at+=sizeof value/4;};
        copy(mc);copy(px);copy(g.shader());
        const u32 aux[]{g.sky_exposure,g.sampler_filters_dirty,g.authored_sampler_mask,anim.specular_variant,anim.specular_colours,
            anim.specular_request,anim.unknown_89ede0[0],anim.unknown_89ede0[1],anim.unknown_89ede8,g.pixel_variant,
            u32(g.pixel_program_exposure),u32(g.pixel_program_exposure_known)};
        std::memcpy(out.data()+at,aux,sizeof aux);at+=12;
        copy(tf.texture_matrix_type);copy(tf.texture_matrix_mode);copy(tf.texture_matrix_eye);
        return out;
    }
    void material_program_aux(unsigned k,u32 value){
        if(k>=12){const auto n=k-12;if(n<4)tf.texture_matrix_type[n]=value;else if(n<8)tf.texture_matrix_mode[n-4]=value;else tf.texture_matrix_eye[n-8]=value;return;}
        switch(k){
        case 0:g.sky_exposure=value;break;case 1:g.sampler_filters_dirty=value;break;case 2:g.authored_sampler_mask=value;break;
        case 3:anim.specular_variant=value;break;case 4:anim.specular_colours=value;break;case 5:anim.specular_request=value;break;
        case 6:anim.unknown_89ede0[0]=value;break;case 7:anim.unknown_89ede0[1]=value;break;case 8:anim.unknown_89ede8=value;break;
        case 9:g.pixel_variant=value;break;case 10:g.pixel_program_exposure=value!=0;break;case 11:g.pixel_program_exposure_known=value!=0;break;
        }
    }
    void material_program_word(unsigned k,u32 value){
        if(k<sizeof mc/4){reinterpret_cast<u32*>(&mc)[k]=value;return;}k-=sizeof mc/4;
        if(k<sizeof px/4){reinterpret_cast<u32*>(&px)[k]=value;return;}k-=sizeof px/4;
        auto& shader=g.shader();if(k<sizeof shader/4){reinterpret_cast<u32*>(&shader)[k]=value;return;}k-=sizeof shader/4;
        material_program_aux(k,value);
    }
    void material_program_apply(unsigned slot){
        auto& batch=*material_program;const auto& target=batch.variants[slot];
        // The anchor establishes the combiner, colours, filters and inherited
        // depth bias. These guarded transitions change only the source texture,
        // address V, LOD bias and logical material/layer keys. In particular the
        // original 408F90 changes depth bias only when its enable bit changes.
        mc.material_flags=target.flags;
        if(mc.texture_key[0]!=target.texture_key){
            mc.texture_key[0]=target.texture_key;ds.texture(0,target.texture);
        }
        samp(0,d3d9::SAMP_MIPMAPLODBIAS,target.lod_bias);
        if((mc.layer_flags[0]^target.layer_flags)&0xe000u)
            samp(0,d3d9::SAMP_ADDRESSV,(target.layer_flags>>13)&7u);
        mc.layer_flags[0]=target.layer_flags;batch.current=slot;
        last_material_colours_valid=false;last_material_layers_valid=false;
    }
    void material_ordered(const DrawEntry& e,const PcPmtResources& bank,u32 offset,const PmtGroup& group,const PmtShaderRecord& shader){
        auto reset=[&]{if(material_program)material_program->active=false;};
        if(!c.material_programs_safe||arcade_combiner||gameplay_diag::wireframe_applied.load(std::memory_order_relaxed)||e.flags||e.pass!=1u||e.palette_count!=1u||e.morph_target||
           group.unknown20!=0x152u||group.unknown28!=2u||group.frames!=4||pmt_u32(bank.system,e.node)!=0x2au||!d.state_mirror()){
            reset();material_408c80(e,bank,offset);return;
        }
        if(!material_program&&!material_program_allocation_failed&&!g.ordered_material_allocation_failed){
            try{
                if(g.ordered_material_scratch&&g.ordered_material_scratch.use_count()==1)material_program=g.ordered_material_scratch;
                else{material_program=std::make_shared<PcOrderedMaterialBatch>();if(!g.ordered_material_scratch)g.ordered_material_scratch=material_program;}
                material_program->active=false;
            }catch(const std::bad_alloc&){material_program_allocation_failed=true;g.ordered_material_allocation_failed=true;}
        }
        if(!material_program){material_408c80(e,bank,offset);return;}
        auto& batch=*material_program;
        const std::array<u32,8> key{e.object,e.resource,e.colour_list,e.colour,shader.vertex_shader,shader.declaration,e.id_high,shader.keeps_light_state};
        if(!batch.active||batch.bank!=&bank||batch.key!=key){
            batch.active=false;batch.bank=&bank;batch.key=key;batch.count=0;
        }
        unsigned slot=0;while(slot<batch.count&&batch.variants[slot].offset!=offset)++slot;
        if(slot==batch.count){
            const auto mat=pmt<PmtMaterial>(bank.system,offset);const auto& layer=mat.layer[0];
            // The two coastal states differ only in the original bias magnitude
            // and address-V / skip-final bits. Restrict address V to wrap/clamp;
            // mirror-once would require the original sampler normalization.
            const auto address_v=(layer.flags>>13)&7u;
            const auto skip=enhancements::glow_exposure_on()?0u:((layer.flags>>8)&1u);
            const auto& anchor=batch.variants[0];
            u32 alternate=0;
            const bool eligible=slot<batch.variants.size()&&(mat.flags&~0x07800000u)==0x5408u&&
                !(layer.flags&0xafu)&&layer.texture!=None&&mat.layer[1].texture==None&&mat.layer[2].texture==None&&
                (address_v==1u||address_v==3u)&&
                (!slot||(anchor.colour==mat.colour_index&&((anchor.layer_flags^layer.flags)&~0x4100u)==0u&&skip==g.shader().skip_final()))&&
                !(e.colour_list&&c.colour_alt&&c.colour_alt(e.colour_list,layer.texture|e.id_high,e.colour,alternate)&&alternate!=None);
            if(!eligible){reset();++g_ordered_material_rejections;material_408c80(e,bank,offset);return;}
            // Source data and callback answers are immutable under the provider
            // contract, so each variant is decoded once in this consecutive run.
            batch.variants[slot]={offset,mat.flags,mat.colour_index,layer.flags,layer.lod_bias,layer.texture|e.id_high,texture_of(bank,layer.texture)};
            ++batch.count;
            if(!batch.active){
                material_408c80(e,bank,offset);batch.active=true;batch.current=slot;++g_ordered_material_runs;return;
            }
        }
        if(px.dirty||g.pixel_variant!=pixel_program_variant()||(g.sampler_filters_dirty&1u)||(g.authored_sampler_mask&1u)){
            reset();++g_ordered_material_rejections;material_408c80(e,bank,offset);return;
        }
        if(g_ordered_material_validate){
            if(!batch.verification)batch.verification=std::make_unique<PcOrderedMaterialBatch::Verification>();auto& v=*batch.verification;
            v.before=material_program_cpu();v.gpu_before.capture(*d.state_mirror());
            material_program_apply(slot);v.fast=material_program_cpu();v.gpu_fast.capture(*d.state_mirror());v.vs_fast=d.state_mirror()->vs_constants;
            for(unsigned i=0;i<ProgramWords;++i)material_program_word(i,v.before[i]);
            v.restore.compile(v.gpu_fast,v.gpu_before);v.restore.apply(d);
            material_408c80(e,bank,offset);v.reference=material_program_cpu();v.gpu_reference.capture(*d.state_mirror());
            const bool vertices_same=!std::memcmp(v.vs_fast.data(),d.state_mirror()->vs_constants.data(),sizeof v.vs_fast);
            if(v.fast!=v.reference||!(v.gpu_fast==v.gpu_reference)||!vertices_same){
                unsigned word=0;while(word<ProgramWords&&v.fast[word]==v.reference[word])++word;
                std::fprintf(stderr,"[ordered materials] mismatch cpu-word=%u fast=%08x reference=%08x gpu=%u vertex-constants=%u\n",word,word<ProgramWords?v.fast[word]:0,word<ProgramWords?v.reference[word]:0,unsigned(v.gpu_fast==v.gpu_reference),unsigned(vertices_same));
                throw std::logic_error("Ordered material program differs from the original state machine");
            }
            ++g_ordered_material_checks;
            if(g_ordered_material_checks==1)std::printf("[ordered materials] original-state validation active\n");
        }else material_program_apply(slot);
        ++g_ordered_material_replays;
    }
    // Shader record of (group, material): object +0C, stride = material count.
    static PmtShaderRecord shader_record(const std::vector<std::uint8_t>& sys,const PmtObject& obj,u32 material,u32 group){
        const auto materials=pmt_u32(sys,obj.info+0x2c);
        return pmt<PmtShaderRecord>(sys,obj.shader_records+(materials*group+material)*0x18u);
    }
    static bool arcade_lighting(const std::vector<std::uint8_t>& sys,const PmtObject& obj,u32 material){
        return obj.unknown00==enhancements::ArcadeObjectLightingTag||
            pmt_u32(sys,material+0x50u)==enhancements::ArcadeMaterialLightingTag;
    }
    // Palm's arcade window backing sheets are recessed behind the cutout
    // facades, often by only 0.14..0.43 world units. Keep them behind the
    // facade at distance. Pulling them towards the camera exposes whole
    // reflection panels over the wall artwork instead of just the windows.
    bool facade_reflection_offset(const DrawEntry& e,const PmtObject& obj,u32 material){
        if(!enhancements::tweak_on(enhancements::Tweak::CourseGeometryFixes)||e.resource!=0xfu||
           e.object!=0x18u+2u*sizeof(PmtObject)||material!=obj.materials+55u*sizeof(PmtMaterial)||
           obj.unknown00!=enhancements::ArcadeObjectLightingTag)return false;
        if constexpr(DevSwitches)if(std::getenv("OR2_PALM_REFLECTION_REFERENCE"))return false;
        return true;
    }
    static float facade_reflection_bias(){
        if constexpr(DevSwitches)if(const char* value=std::getenv("OR2_PALM_FACADE_DEPTH_STEPS"))return std::strtof(value,nullptr)/16777215.f;
        return 8.f/16777215.f;
    }
    // 410680: declaration and vertex shader of a material.
    void shader_410680(const PmtShaderRecord& r,bool arcade_material=false){
        object_constants_for_shader(r.vertex_shader);
        ds.declaration(r.declaration);
        ds.vertex_shader(r.vertex_shader);
        arcade_combiner=arcade_material;
        select_combiner_constants(arcade_material);
        // Lindbergh 80EE1E1 / 80EE884: shader 1 can request halved
        // vertex lighting and a matching MODULATE2X on texture stage zero.
        // A shader change re-evaluates the combiner even if its texture stays bound.
        // LIGHTING PC (xbox_lighting=0): arcade materials keep the light clipped at 1, as the PC draws its own models.
        const bool restore=(arcade_material&&enhancements::arcade_light_range())||enhancements::tweak_on(enhancements::Tweak::XboxLighting);
        const u32 request=restore?r.keeps_light_state:0u;
        if(restore_light_range!=restore||anim.specular_request!=request){
            last_material_layers_valid=false;
            restore_light_range=restore;
            anim.specular_request=request;
            anim.specular_variant=0;
            px.colour_mode[0]=Unknown;
            mc.layer_flags[0]|=0x3e00000u;
            px.dirty=1;
        }
        if(r.keeps_light_state)return;
        anim.unknown_89ede8=0;anim.unknown_89ede0[0]=0;
        if(anim.specular_request!=0u)anim.specular_request=0;
    }
    // 40ECC0: texture animation constant 7 (blend of two frames).
    void animation_40ecc0(u32 index){
        if(index>=0x400u)return;
        float sample;
        if(const auto& e=anim.table[index];std::int32_t(e.count)>0){   // the morph_var.dat block (40ED70): [(base + clock) % count]
            const std::size_t at=std::size_t(e.unknown)+std::size_t((e.base+anim.clock)%e.count);
            if(at>=g.animation_values.size())throw std::runtime_error("40ECC0: animation value outside morph_var.dat");
            sample=g.animation_values[at];
        }else sample=exe_f(0x619a34);
        animation_observation.sample();
        const auto sample_bits=bits(sample);
        const bool reuse=animation_cache_enabled&&PcAnimationBlendCache::finite(sample_bits);
        const unsigned environment=reuse?(unsigned(driving::pc_d3dx_cpu_profile())<<8)|render_cpu_math_key():0u;
        PcAnimationBlendValue result;
        if(reuse&&animation_blends.find(sample_bits,environment,result))animation_observation.hit();
        else{
            const X value=X(sample);const auto whole=ftol(value);
            const X fraction=value-fild_u(u32(whole));
            result={u32(whole),{st(X(1.0f)-fraction),st(fraction),0.f,0.f}};
            animation_observation.computed();
            if(reuse)animation_blends.remember(sample_bits,environment,result);
        }
        // Morph entries can overwrite C7 between two equal animation samples.
        // Retain the original setter and frame write even when arithmetic reuses.
        vsc(7,result.constant.data(),1);
        anim.frame=result.frame;
    }
    // 404700: vertex size of a declaration (offset + size of its last element).
    // Port diagnostic: the entry 404700 draws, named in its errors.
    u32 drawing_resource{},drawing_object{},drawing_mesh{};
    u32 declaration_size(u32 decl){
        if(const auto it=g.declaration_sizes.find(decl);it!=g.declaration_sizes.end())return it->second;
        std::array<PcVertexElement,PcMaxFvfDeclSize> el{};
        const auto count=d.get_declaration(decl,el.data());
        if(count<2u||count>PcMaxFvfDeclSize)throw std::runtime_error("404700 declaration without elements (declaration "+std::to_string(decl)+
            ", bank "+std::to_string(drawing_resource)+" object "+std::to_string(drawing_object)+" mesh "+std::to_string(drawing_mesh)+")");
        const auto& last=el[count-2u];
        u32 size=last.offset;
        switch(last.type){case 0:size+=4;break;case 1:size+=8;break;case 2:case 4:size+=12;break;default:break;}
        g.declaration_sizes.emplace(decl,size);
        return size;
    }
    void surface_flush(bool trusted=false){
        if(!surface_batch||!surface_batch->plan.size())return;
        if(surface_record_only){surface_record_failed=true;surface_batch->plan.clear();return;}
        OR2_PERF_ZONE("surface execute");
        const auto count=surface_batch->plan.size();
        const auto saved_indices=surface_batch->plan.encoded_words_saved();
        if(trusted)surface_batch->execute_trusted(d,g_surface_batches_native.load(std::memory_order_relaxed));
        else surface_batch->execute(d,g_surface_batches_native.load(std::memory_order_relaxed));
        if(saved_indices)g_surface_indices_saved.fetch_add(saved_indices,std::memory_order_relaxed);
        if(count>1u){++g_surface_batches_runs;g_surface_batches_records+=count;}
    }
    bool surface_program(u32 vertex,u32 pixel,u32 declaration){
        auto& batch=*surface_batch;
        if(batch.family_known&&batch.vertex_shader==vertex&&batch.pixel_shader==pixel&&batch.declaration==declaration)
            return batch.family_supported;
        batch.family_known=true;batch.family_supported=false;
        batch.vertex_shader=vertex;batch.pixel_shader=pixel;batch.declaration=declaration;
        const auto vs=c.shader_cache->programs.find(vertex);const auto ps=g.pixel_programs.find(pixel);
        if(vs==c.shader_cache->programs.end()||ps==g.pixel_programs.end())return false;
        for(unsigned k=0;k<c.shader_cache->count;++k){const auto& cache=c.shader_cache->entries[k];
            if(cache.shader!=vertex||cache.declaration!=declaration)continue;
            const auto& elements=c.shader_cache->declarations[k];
            if(!pc_surface_batch_family_supported(vs->second,ps->second,elements))return false;
            // This exact allowlist has one immutable token/input sequence.
            // Recheck the current created programs after every flush boundary,
            // but retain their canonical vectors across frames and bank swaps.
            if(batch.vertex_tokens.empty())batch.vertex_tokens=pc_shader_program_tokens(vs->second);
            if(batch.pixel_tokens.empty())batch.pixel_tokens=pc_shader_program_tokens(ps->second);
            if(batch.vertex_tokens.empty()||batch.pixel_tokens.empty())return false;
            batch.declaration_words.resize(elements.size()*2u);
            if(!elements.empty())std::memcpy(batch.declaration_words.data(),elements.data(),elements.size()*sizeof(PcVertexElement));
            batch.vertex_signature=pc_adler32_43a6f0(reinterpret_cast<const std::uint8_t*>(batch.vertex_tokens.data()),batch.vertex_tokens.size()*4u);
            batch.pixel_signature=pc_adler32_43a6f0(reinterpret_cast<const std::uint8_t*>(batch.pixel_tokens.data()),batch.pixel_tokens.size()*4u);
            return batch.family_supported=true;
        }
        return false;
    }
    bool surface_vertex_program(u32 vertex,u32 declaration)const{
        const auto program=c.shader_cache->programs.find(vertex);if(program==c.shader_cache->programs.end())return false;
        for(unsigned k=0;k<c.shader_cache->count;++k){const auto& entry=c.shader_cache->entries[k];
            if(entry.shader==vertex&&entry.declaration==declaration)
                return pc_surface_batch_vertex_family_supported(program->second,c.shader_cache->declarations[k]);
        }
        return false;
    }
    static const PcPmtResources::IndexSource* surface_indices(const PcPmtResources& bank,u32 object,u32 group,u32 handle){
        if(object<0x18u||(object-0x18u)%sizeof(PmtObject))return nullptr;const auto index=(object-0x18u)/sizeof(PmtObject);
        if(index>=bank.index_sources.size()||group>=bank.index_sources[index].size())return nullptr;
        const auto& source=bank.index_sources[index][group];
        if(!handle||source.handle!=handle||!source.data||!bank.source||
            std::uint64_t(16u)+source.offset+source.bytes>bank.source_bytes||source.data!=bank.source+16u+source.offset)return nullptr;
        return &source;
    }
    bool surface_draw(const DrawEntry& e,const PcPmtResources& bank,const PmtObject& obj,u32 group_id,const PmtGroup& group,
                      const PmtDraw& draw,const PmtRange& range,const PmtShaderRecord& shader,u32 vertices,
                      const PcSurfaceIndexSource* proved_source=nullptr,const PcSurfaceIndexProof* proof=nullptr,
                      u32 primitive_index=~0u,u32 draw_index=~0u,const PcSurfaceCompactStrip* compact=nullptr){
        if(!surface_collection||e.flags||e.pass!=1u||e.palette_count!=1u||e.morph_target||group.stride!=36u||
           group.frames!=4||group.unknown20!=0x152u||group.unknown28!=2u||pmt_u32(bank.system,e.node)!=0x2au||
           enhancements::fsr_draw_identity()||arcade_combiner){if(!surface_disabled_dispatch_fast||surface_batch)surface_flush();return false;}
        // The CPU path amortizes only preflighted runs. Rebuilding a rejected
        // short run with the general per-draw collector pays both preparation
        // costs, including complete device snapshots, before emitting a packet.
        // The intrusive oracle still collects the independent original path.
        if(g_surface_batches_cpu_fast&&!surface_record_only&&!(proved_source&&proof)){
            if(!surface_disabled_dispatch_fast||surface_batch)surface_flush();return false;
        }
        try{
            if(!surface_batch&&!g.surface_batch_allocation_failed){
                if(g.surface_batch_scratch&&g.surface_batch_scratch.use_count()==1)surface_batch=g.surface_batch_scratch;
                else{surface_batch=std::make_shared<PcSurfaceBatchRuntime>();if(!g.surface_batch_scratch)g.surface_batch_scratch=surface_batch;}
                surface_batch->clear();
            }
            if(!surface_batch||!surface_program(shader.vertex_shader,d.state_mirror()->pixel_shader,shader.declaration)){
                if(!surface_disabled_dispatch_fast||surface_batch)surface_flush();return false;
            }
            const auto* mirror=d.state_mirror();auto& scratch=*surface_batch;
            PcSurfaceDrawView candidate{};
            candidate.state={&mirror->render,&mirror->sampler,&mirror->stage,&mirror->textures,mirror->ps_constants.data(),mirror->vs_constants.data()};
            candidate.vertex_tokens={scratch.vertex_tokens.data(),scratch.vertex_tokens.size()};
            candidate.pixel_tokens={scratch.pixel_tokens.data(),scratch.pixel_tokens.size()};
            candidate.declaration_words={scratch.declaration_words.data(),scratch.declaration_words.size()};
            candidate.vertex_shader=shader.vertex_shader;candidate.pixel_shader=mirror->pixel_shader;candidate.declaration=shader.declaration;
            candidate.vertex_signature=scratch.vertex_signature;candidate.pixel_signature=scratch.pixel_signature;
            for(unsigned k=0;k<4;++k)candidate.vertex_buffers[k]=pmt_u32(bank.system,obj.vertex_buffers+group_id*16u+k*4u);
            candidate.vertex_bytes=group.vertex_bytes;candidate.index_buffer=mirror->indices;
            const auto* index_source=surface_indices(bank,e.object,group_id,candidate.index_buffer);
            if(!index_source){if(!surface_disabled_dispatch_fast||surface_batch)surface_flush();return false;}
            candidate.original_indices=index_source->data;candidate.original_index_bytes=index_source->bytes;
            if(g_surface_index_compact){
                candidate.compact=compact;
                const auto object_index=(e.object-0x18u)/sizeof(PmtObject);
                if(!candidate.compact&&object_index<bank.prepared_objects.size()){
                    const auto& plans=bank.prepared_objects[object_index].primitives;
                    if(primitive_index<plans.size()&&draw_index<plans[primitive_index].draws[1].size()){
                        const auto id=plans[primitive_index].draws[1][draw_index].compact_range;
                        if(id<index_source->compact.size())candidate.compact=&index_source->compact[id];
                    }
                }
            }
            candidate.range={std::int32_t(draw.base_vertex),vertices,range.start,range.count};
            candidate.frame0=anim.frame%4u;candidate.frame1=(candidate.frame0+1u)%4u;
            candidate.transport_supported=true;pc_get_viewport_words(d,candidate.viewport.data());
            const bool first=!scratch.plan.size();
            auto append=[&]{return proved_source&&proof?scratch.plan.append(candidate,*proved_source,*proof):scratch.plan.append(candidate);};
            const bool snapshot=!proved_source||!proof||surface_record_only;
            if(append()){if(first&&snapshot)scratch.anchor.capture(*mirror);return true;}
            if(scratch.plan.size()){
                ++g_surface_batches_splits;if(!surface_disabled_dispatch_fast||surface_batch)surface_flush();
                if(append()){if(snapshot)scratch.anchor.capture(*mirror);return true;}
            }
        }catch(const std::bad_alloc&){if(!surface_disabled_dispatch_fast||surface_batch)surface_flush();g.surface_batch_allocation_failed=true;surface_collection=false;}
        return false;
    }
    void native_flush(){
        if(!native_work||!native_work->active)return;
        auto& work=*native_work;work.active=false;ds.native_target(nullptr);
        auto& stats=pc_native_course_execution_stats();const auto owner=work.publication;
        bool views_ready=true,replay_ready=false;
        try{
            work.views.resize(work.ranges.size());work.inputs.resize(work.draws.size());work.instances.resize(work.entries.size());
            for(std::size_t i=0;i<work.ranges.size();++i){const auto& range=work.ranges[i];work.views[i]={range.stage,range.first,range.count,work.values.data()+range.offset};}
            for(std::size_t i=0;i<work.draws.size();++i){const auto& draw=work.draws[i];auto& input=work.inputs[i];input={};input.draw=draw.draw;
                input.constants=draw.ranges?work.views.data()+draw.first_range:nullptr;input.constant_ranges=draw.ranges;
                input.render=draw.renders?work.render.data()+draw.first_render:nullptr;input.render_overrides=draw.renders;
                input.samplers=draw.samplers?work.samplers.data()+draw.first_sampler:nullptr;input.sampler_overrides=draw.samplers;
            }
            for(std::size_t i=0;i<work.entries.size();++i){const auto& entry=work.entries[i];auto& instance=work.instances[i];instance={};
                instance.object=entry.object;instance.mesh=entry.mesh;instance.draws=entry.count?work.inputs.data()+entry.first:nullptr;instance.draw_inputs=entry.count;instance.animation_frame=entry.animation_frame;
            }
        }catch(const std::bad_alloc&){views_ready=false;}
        for(std::size_t first=0;first<work.entries.size();){
            auto last=first+1u;
            const auto complete=[&](const PcNativeMaterialWork::Entry& entry){return entry.native&&entry.count==owner->source->objects[entry.object].meshes[entry.mesh].draws[work.context.pass].size();};
            const bool admissible=views_ready&&complete(work.entries[first]);
            if(admissible)while(last<work.entries.size()&&complete(work.entries[last]))++last;
            bool committed=false;
            if(admissible){native_course_api::Ticket ticket;
                if(owner->transport->reserve(owner->registration.owner,work.context,u32(last-first),ticket)==native_course_api::Refusal::None){
                    committed=owner->transport->commit(ticket,work.instances.data()+first,u32(last-first));
                    if(!committed)owner->transport->cancel(ticket);
                }
            }
            if(committed){++stats.batches;stats.instances+=last-first;}else ++stats.fallbacks;
            if(committed&&last==work.entries.size()){
                // No reference draw follows this accepted run. The complete
                // final image below already contains its state and restores;
                // rebuilding an intermediate replay image has no consumer.
                for(auto i=first;i<last;++i)stats.draws+=work.entries[i].count;
                break;
            }
            // The mirror is still the run's incoming logical state: an
            // accepted backend restores it and a refusal emits nothing.
            // Allocate/copy no reference image for a completely accepted run.
            if(!replay_ready){work.replay.copy(*d.state_mirror());replay_ready=true;}
            for(auto i=first;i<last;++i){const auto& entry=work.entries[i];
                for(u32 k=0;k<entry.count;++k){const auto& draw=work.draws[entry.first+k];work.advance(draw);
                    if(committed){++stats.draws;continue;}
                    work.replay.apply(d);
                    const auto& geometry=owner->source->objects[draw.object].meshes[draw.mesh].draws[work.context.pass][draw.draw].geometry;
                    (void)d.draw_indexed_primitive(5,std::int32_t(geometry.draw.base_vertex),0,geometry.vertices,geometry.range.start,geometry.range.count);
                }
            }
            if(committed){work.replay.apply(d);++stats.handoff_calls;}
            first=last;
        }
        // This also includes post-DIP restores and any final zero-draw state.
        // The renderer's CPU caches and the ordinary device now agree exactly.
        work.state.apply(d);++stats.handoff_calls;work.publication.reset();work.entries.clear();
    }
    bool native_begin(const DrawEntry& e,PcPmtResources& bank,u32 flags){
        if(!g_native_course_submission){native_flush();return false;}
        using Reason=PcNativeCourseRefusal;
        auto& stats=pc_native_course_execution_stats();const auto decline=[&](Reason reason){native_flush();++stats.refusals;++stats.rejected[unsigned(reason)];return false;};
        if(!c.persistent_course_allowed)return decline(Reason::Scene);
        if(!c.material_programs_safe)return decline(Reason::Materials);
        if(!c.surface_buffers_safe)return decline(Reason::Buffers);
        if(e.pass>1u)return decline(Reason::Pass);
        if(c.goal_trace)return decline(Reason::GoalTrace);
        if(census_enabled)return decline(Reason::Census);
        if(render_worker_running())return decline(Reason::Worker);
        if(enhancements::fsr_capture_active())return decline(Reason::Fsr);
        if(g_surface_batches)return decline(Reason::Surface);
        if(g_ordered_material_programs)return decline(Reason::Ordered);
        if(g_ordered_material_validate)return decline(Reason::OrderedValidation);
        if(g_static_material_control)return decline(Reason::StaticMaterials);
        if(g_prepared_original_recipes)return decline(Reason::Recipes);
        if(g_object_constants_lazy)return decline(Reason::LazyConstants);
        if(g_render_cpu_layers_fast)return decline(Reason::Layers);
        if(pc_perf_enabled())return decline(Reason::Perf);
        if(runtime_attribution_enabled())return decline(Reason::Runtime);
        if(cpu_attribution::active())return decline(Reason::Cpu);
        if(scenery_occlusion::allowed.load(std::memory_order_relaxed))return decline(Reason::Occlusion);
        if(!gameplay_diag::surface_batch_diagnostics_allowed())return decline(Reason::Diagnostics);
        if(!enhancements::glow_exposure_on())return decline(Reason::SkyGlow);
        if((DevSwitches&&std::getenv("OR2_PMT_SKIP")))return decline(Reason::PmtSkip);
        const auto selected=pc_native_course_select(bank,e,flags);if(!selected.mesh)return decline(Reason::Selection);
        const auto object=u32(selected.object-bank.native_course->objects.data()),mesh=u32(selected.mesh-selected.object->meshes.data());
        if(native_work&&native_work->active){const auto& owner=*native_work->publication;
            if(owner.source==bank.native_course&&owner.pixel_program_count==g.pixel_programs.size()&&
               (!selected.mesh->animated[e.pass]||(owner.transport->capabilities()&native_course_api::AnimatedStreams))&&
               owner.registration.mesh_status[object][mesh][e.pass]==native_course_api::Refusal::None){
                try{if(native_work->prepare(object,mesh))return true;}catch(const std::bad_alloc&){}
            }
            native_flush();
        }
        auto* transport=d.native_course_transport();const auto* mirror=d.state_mirror();
        if(!transport)return decline(Reason::Transport);
        const auto capabilities=transport?transport->capabilities():0u;
        const auto needed=(e.pass?native_course_api::AlphaPass:native_course_api::OpaquePass)|native_course_api::SamplerOverrides|
            (selected.mesh->animated[e.pass]?native_course_api::AnimatedStreams:0u);
        if(!mirror)return decline(Reason::Mirror);
        if((capabilities&needed)!=needed)return decline(Reason::Capabilities);
        if(!mirror->render[d3d9::RS_ZENABLE])return decline(Reason::Depth);
        if(mirror->render[52])return decline(Reason::Stencil);
        if(mirror->render[d3d9::RS_FILLMODE]!=3u)return decline(Reason::Fill);
        if(px.mode)return decline(Reason::PixelMode);
        if(((mc.material_flags>>19)&15u))return decline(Reason::FixedMode);
        if(px.dirty>1u)return decline(Reason::Dirty);
        if(px.texture[0].bound>1u)return decline(Reason::Bound0);
        if(px.texture[1].bound>1u)return decline(Reason::Bound1);
        if(px.texture[2].bound>1u)return decline(Reason::Bound2);
        if(px.texture[3].bound)return decline(Reason::Bound3);
        if(px.stage[3].colour_count)return decline(Reason::Stage3Colour);
        // The real course post-pass keeps an inactive pass-through alpha
        // entry. It samples nothing; the published pixel compiler retains it.
        const auto& tail=px.stage[3];
        if(tail.alpha_count&&(tail.alpha_count!=1u||tail.entry[0].alpha_op!=0x1c301010u||tail.entry[0].alpha_arg!=0xc0u))
            return decline(Reason::Stage3Alpha);
        if(g.arcade_cube_sampler_active)return decline(Reason::CubeSampler);
        if(cube_sky_fog_disabled)return decline(Reason::CubeFog);
        if(((g.sampler_filters_dirty|g.authored_sampler_mask)&~7u))return decline(Reason::SamplerDirty);
        native_course_api::Context pass;pass.pass=e.pass;pass.render_target=d.get_render_target(0);pass.depth_target=d.get_depth_stencil_surface();
        d.release(pass.render_target);d.release(pass.depth_target);
        if(pass.render_target!=0xb0000001u||pass.depth_target!=0xb0000002u)return decline(Reason::Target);
        pass.render=mirror->render;pc_get_viewport_words(d,pass.viewport.data());
        try{
            auto publication=pc_native_material_publish(c,bank,px,*mirror,e.pass);
            if(!publication)return decline(Reason::PublishNull);
            if(publication->registration.mesh_status[object][mesh][e.pass]!=native_course_api::Refusal::None)return decline(Reason::Admission);
            if(!g.native_material_scratch)g.native_material_scratch=std::make_shared<PcNativeMaterialWork>();
            if(g.native_material_scratch->active)return decline(Reason::ActiveScratch);
            native_work=g.native_material_scratch.get();native_work->begin(std::move(publication),*mirror,pass);
            if(!native_work->prepare(object,mesh))return decline(Reason::Capacity);
            ds.native_target(&native_work->state);
        }catch(const std::bad_alloc&){return decline(Reason::Allocation);}
        return true;
    }
    void native_record(const DrawEntry& e,u32 ordinal){
#if OR2_GAMEPLAY_DIAGNOSTICS
        if(c.native_course_observe)c.native_course_observe(e,ordinal);
#endif
        native_work->capture(ordinal,anim.frame);
    }
    bool draw_persistent_course(const DrawEntry& e,const PcPmtResources& bank,u32 live_flags){
        const bool collecting=native_work&&native_work->active;
        if((!g_native_course_preparation&&!collecting)||!c.persistent_course_allowed||!c.material_programs_safe||!c.surface_buffers_safe||c.goal_trace||census_enabled||
           render_worker_running()||enhancements::fsr_capture_active()||g_surface_batches||g_ordered_material_programs||
           g_ordered_material_validate||(DevSwitches&&std::getenv("OR2_PMT_SKIP")))return false;
        const auto selected=pc_native_course_select(bank,e,live_flags);
        auto& stats=pc_native_course_stats();
        if(!selected.mesh){++stats.refusals;return false;}
        // Preserve exact shader/material arithmetic and state handoff while
        // replacing source-record dispatch with the loaded owner's table.
        // This stage issues ordinary draws; native backend acceptance is separate.
        ++stats.entries;if(e.pass)++stats.alpha_entries;
        bool animated=false;
        for(const auto& primitive:selected.mesh->primitives){
            if(primitive.frames<=1u)ds.stream(0,primitive.vertex_buffers[0],0,primitive.stride);
            else{
                const auto frame=anim.frame%primitive.frames;
                ds.stream(0,primitive.vertex_buffers[frame],0,primitive.stride);
                ds.stream(1,primitive.vertex_buffers[(frame+1u)%primitive.frames],0,primitive.stride);animated=true;
            }
        const auto end=primitive.first_draw[e.pass]+primitive.draw_count[e.pass];
        for(auto di=primitive.first_draw[e.pass];di<end;++di){
            const auto& item=selected.mesh->draws[e.pass][di];
            const auto& prepared=item.geometry;const auto& dr=prepared.draw;
            const auto& binding=selected.object->materials[item.material];
            const auto& range=prepared.range;
#if OR2_GAMEPLAY_DIAGNOSTICS
            const MaterialCpuContext material_cpu_context(dr.material);
#endif
            const auto size=binding.declaration_known?binding.declaration_bytes:declaration_size(binding.shader.declaration);
            binding.declaration_bytes=size;binding.declaration_known=true;
            shader_410680(binding.shader,binding.arcade_lighting);
            ds.indices(item.index_buffer);
            // Mode-zero programs retain live lighting, colour, exposure and
            // pixel-shader selection. Their static prefix also works with the
            // arcade constants selected by shader_410680 above; cube/special
            // contexts still decline before any specialized work.
            bool direct_material=false;
            if((g_native_course_materials||collecting)&&binding.material_compiled){
                const PcStaticMaterialContext state{g_render_cpu_layers_fast,false,g.arcade_cube_sampler_active,cube_sky_fog_disabled,
                    (mc.material_flags>>19)&15u,px.mode,px.applied_mode,px.dirty,(g.sampler_filters_dirty|g.authored_sampler_mask)&~7u,
                    px.texture[0].bound>1u||px.texture[1].bound>1u||px.texture[2].bound>1u,false,runtime_attribution_enabled()};
                if(pc_static_material_context_refusal(state)==PcStaticMaterialRefusal::Ready){
                    material_static_execute(e,bank,binding.material_program,false);++stats.material_draws;direct_material=true;
                }
            }
            if(!direct_material)material_408c80(e,bank,prepared.material_offset,&binding.material_program.material);
            ++stats.draw_records;
            if(item.stride!=size)continue;
            if(item.stride==36u&&binding.material_program.material.unknown44[3]==enhancements::PcHiddenFoliageTag)continue;
            const bool facade_offset=facade_reflection_offset(e,selected.object->header,prepared.material_offset);
            const auto saved_bias=facade_offset?ds.render_state(d3d9::RS_DEPTHBIAS):0u;
            if(facade_offset)rs(d3d9::RS_DEPTHBIAS,bits(f32(saved_bias)+facade_reflection_bias()));
            const auto occlusion=scenery_occlusion::draw_begin(d,e.resource,e.node,occlusion_main);
            if(collecting)native_record(e,di);
            else (void)d.draw_indexed_primitive(5,std::int32_t(dr.base_vertex),0,prepared.vertices,range.start,range.count);
            scenery_occlusion::draw_end(d,occlusion);
            if(facade_offset)rs(d3d9::RS_DEPTHBIAS,saved_bias);
        }
        }
        if(animated)++stats.animated_entries;
        return true;
    }
    // 404700: draw one queue entry (each primitive of its mesh, each draw
    // record of the entry's pass).
    void draw_404700(const DrawEntry& e,const PcPmtResources& bank,u32 live_flags=~0u){
        OR2_PERF_ZONE("404700 draw entry");
        trace_goal_entry(e,bank);
        drawing_resource=e.resource;drawing_object=e.object;drawing_mesh=e.mesh;
        if(draw_persistent_course(e,bank,live_flags))return;
        using namespace d3d9;
        const auto& sys=bank.system;
        const auto obj=pmt<PmtObject>(sys,e.object);
        const auto mesh=pmt<PmtMesh>(sys,e.mesh);
        const auto object_index=e.object>=0x18u?(e.object-0x18u)/sizeof(PmtObject):bank.prepared_objects.size();
        const auto* plans=object_index<bank.prepared_objects.size()?&bank.prepared_objects[object_index].primitives:nullptr;
        if(e.flags&1u)rs(RS_CULLMODE,CULL_CCW);
        // Port: ObjectFlagNearGlass, the player's car seen from the cockpit with the head turned (camera_views.hpp).
        // Its blended pass (the glass around the driver's eye): clip z set to a constant near depth (z = w/2^20,
        // inside 0..w for any point ahead of the eye), no near-plane cut, drawn over what is behind it, the depth
        // left unwritten; its opaque pass, and the other parts', are blended (ONE / INVSRCALPHA). All fade
        // per pixel near the eye with the same curve: fog mode 5 / 6 (the shaders' near fade, black fog colour)
        // clear at NearFadeStart of view depth, solid NearFadeLength further; the glass's mode 6 also scales the
        // alpha (premultiplied colour and reflection with it) by FOGEND = its head-turn opacity.
        const bool near_glass=(e.flags&DrawFlagNearGlass)&&e.pass==1u;
#if defined(OR2_VITA)
        const bool near_body=false;   // the Vita's shaders have no fog modes 5 / 6
#else
        const bool near_body=(e.flags&(DrawFlagNearGlass|DrawFlagNearPart))&&e.pass==0u;
#endif
        const bool near=near_glass||near_body;
        constexpr std::array<u32,8> NearStates{RS_ZWRITEENABLE,RS_FOGENABLE,RS_FOGTABLEMODE,RS_FOGCOLOR,RS_FOGSTART,RS_FOGEND,RS_FOGDENSITY,RS_ALPHABLENDENABLE};
        // Each near draw's states are set after 408C80 (its material's) and put back after the draw, so 408C80's
        // state cache (it sets only what changes) still matches the device.
        std::array<u32,10> saved{};
        if(near_glass){
            auto m=render_state::load(tf.world_view_projection);
            for(unsigned r=0;r<4;++r)m[r*4+2]=m[r*4+3]*(1.f/1048576.f);
            const auto t=driving::pc_d3dx_matrix_transpose(m);vsc(0x40,t.data(),4);
        }
        auto near_states=[&]{   // after 408C80 (its material states)
            for(std::size_t k=0;k<NearStates.size();++k)saved[k]=pc_get_render_state(d,NearStates[k]);
            saved[8]=pc_get_render_state(d,RS_SRCBLEND);saved[9]=pc_get_render_state(d,RS_DESTBLEND);
            auto bits=[](float v){u32 b;std::memcpy(&b,&v,4);return b;};
            // A blended material of the opaque pass (cut-outs, tinted parts) keeps its alpha and blend, scaled
            // by the fade (mode 6, FOGEND 1); the solid ones take the fade as their alpha (mode 5).
            const bool own_blend=!near_glass&&pc_get_render_state(d,RS_ALPHABLENDENABLE)!=0u;
            rs(RS_FOGENABLE,1);rs(RS_FOGTABLEMODE,near_glass||own_blend?6u:5u);rs(RS_FOGCOLOR,0);
            rs(RS_FOGSTART,bits(NearFadeStart));rs(RS_FOGDENSITY,bits(1.f/NearFadeLength));
            if(near_glass){rs(RS_ZWRITEENABLE,0);rs(RS_FOGEND,bits(g_near_glass_opacity));}
            else if(own_blend)rs(RS_FOGEND,bits(1.f));
            else{rs(RS_ALPHABLENDENABLE,1);rs(RS_SRCBLEND,2);rs(RS_DESTBLEND,6);}
        };
        for(std::int32_t i=0;i<mesh.primitives;++i){
            const auto primitive_index=mesh.first_primitive+u32(i);
            const auto* plan=plans&&primitive_index<plans->size()?&(*plans)[primitive_index]:nullptr;
            const auto prim=plan?plan->primitive:pmt<PmtPrimitive>(sys,obj.primitives+primitive_index*0x14u);
            const auto group=plan?plan->group:pmt<PmtGroup>(sys,obj.groups+prim.group*0x2cu);
            const auto index_buffer=pmt_u32(sys,obj.index_buffers+prim.group*4u);
            const auto stride=group.stride;
            const auto vbs=obj.vertex_buffers+prim.group*16u;
            if(e.morph_target){   // 405450 morph: stream 1 = the target object's buffer of the group
                const auto target=pmt<PmtObject>(sys,e.morph_target);
                ds.stream(0,pmt_u32(sys,vbs),0,stride);
                ds.stream(1,pmt_u32(sys,target.vertex_buffers+prim.group*16u),0,stride);
            }else if(group.frames<=1)ds.stream(0,pmt_u32(sys,vbs),0,stride);
            else{                 // animated vertices: frames k and k+1 of 40ECC0
                u32 k=anim.frame;
                if(k>=u32(group.frames))k%=u32(group.frames);
                u32 k1=k+1u;if(k1>=u32(group.frames))k1=0;
                ds.stream(0,pmt_u32(sys,vbs+k*4u),0,stride);
                ds.stream(1,pmt_u32(sys,vbs+k1*4u),0,stride);
            }
            for(std::int32_t k=0;k<prim.draws[e.pass];++k){
                const auto* prepared=plan?&plan->draws[e.pass][u32(k)]:nullptr;
                const auto dr=prepared?prepared->draw:pmt<PmtDraw>(sys,obj.draws+(prim.first_draw[e.pass]+u32(k))*0x20u);
                if constexpr(DevSwitches)if(pmt_draw_filtered(e.resource,(e.object-pmt_u32(sys,bank.object_table_20))/sizeof(PmtObject),
                    (e.node-obj.nodes)/sizeof(PmtNode),dr.material,e.pass))continue;
#if OR2_GAMEPLAY_DIAGNOSTICS
                const MaterialCpuContext material_cpu_context(dr.material);
                OR2_PERF_ZONE("404700 draw record");
#endif
                const auto shader=prepared?pmt<PmtShaderRecord>(sys,prepared->shader_offset):shader_record(sys,obj,dr.material,prim.group);
                u32 size,material;
                {
                OR2_PERF_ZONE("404700 shader + indices");
                if(g_render_prepared_fast&&prepared){
                    if(!prepared->declaration_known||prepared->declaration_handle!=shader.declaration){
                        prepared->declaration_bytes=declaration_size(shader.declaration);
                        prepared->declaration_handle=shader.declaration;prepared->declaration_known=true;
                    }
                    else ++g_render_prepared_declaration_hits;
                    size=prepared->declaration_bytes;
                }else size=declaration_size(shader.declaration);
                material=prepared?prepared->material_offset:obj.materials+dr.material*0x58u;
                shader_410680(shader,arcade_lighting(sys,obj,material));
                ds.indices(index_buffer);
                }
                {
#if OR2_GAMEPLAY_DIAGNOSTICS
                OR2_PERF_ZONE("408C80 material dispatch");
#endif
                if(g_ordered_material_programs)material_ordered(e,bank,material,group,shader);
                else if(static_control&&prepared&&prepared->static_material_program!=None&&bank.static_material_control&&bank.static_material_control->source_valid&&
                    !e.flags&&e.palette_count==1u&&!e.morph_target&&
                    material_static_control(e,bank,material,prepared->static_material_program)){}
                else material_408c80(e,bank,material);
                }
                if(stride!=size)continue;   // vertex layout the stream cannot feed: skipped as on the PC
                if(stride==36u&&pmt_u32(sys,material+0x50u)==enhancements::PcHiddenFoliageTag)continue;
                const auto range=prepared?prepared->range:pmt<PmtRange>(sys,obj.ranges+dr.range*16u);
                const auto vertices=prepared?prepared->vertices:group.vertex_bytes/stride-dr.base_vertex;
                const enhancements::FsrDrawScope temporal(&e,e.pass,unsigned(i),unsigned(k));
                OR2_PERF_ZONE("404700 submission");
                if(near)near_states();
                const bool facade_offset=facade_reflection_offset(e,obj,material);
                const auto saved_bias=facade_offset?pc_get_render_state(d,RS_DEPTHBIAS):0u;
                if(facade_offset)rs(RS_DEPTHBIAS,bits(f32(saved_bias)+facade_reflection_bias()));
                trace_goal_entry(e,bank,dr.material);
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
                trace_model_lighting(e,prim.group,dr.material);
#endif
                if(census_enabled)census_entry(e,bank,primitive_index,prim.first_draw[e.pass]+u32(k),prim.group,dr,group,range,shader,5);
                const bool deferred=(!surface_disabled_dispatch_fast||surface_collection||surface_batch)&&
                    surface_draw(e,bank,obj,prim.group,group,dr,range,shader,vertices,nullptr,nullptr,primitive_index,u32(k));
                if(surface_record_only&&!deferred)surface_record_failed=true;
                if(!deferred&&!surface_record_only){
#if OR2_GAMEPLAY_DIAGNOSTICS
                    OR2_PERF_ZONE("404700 DIP call");
#endif
                    const auto occlusion=scenery_occlusion::draw_begin(d,e.resource,e.node,occlusion_main);   // Port: pc_scenery_occlusion.hpp
                    (void)d.draw_indexed_primitive(5,std::int32_t(dr.base_vertex),0,vertices,range.start,range.count);
                    scenery_occlusion::draw_end(d,occlusion);
                }
                census_pixels_end();
                if(facade_offset)rs(RS_DEPTHBIAS,saved_bias);
                if(near){for(std::size_t n=0;n<NearStates.size();++n)rs(NearStates[n],saved[n]);rs(RS_SRCBLEND,saved[8]);rs(RS_DESTBLEND,saved[9]);}
            }
        }
        if(near_glass){const auto t=driving::pc_d3dx_matrix_transpose(render_state::load(tf.world_view_projection));vsc(0x40,t.data(),4);}
        if(e.flags&1u)rs(RS_CULLMODE,CULL_CW);
    }
    // 405F00 + 406490 + 405CF0: the per-primitive draw of an entry whose node has flag 0x200
    // (no retail PMT sets it). 405F00 lists each draw record of the entry's pass that references
    // vertices (its range groups: kind 4 / 5 triangles, 6 fans, 8 / 9 quads; 7 none), at most
    // 0x81, with the view z (current matrix x 95D860, D3DXVec3TransformCoord) of its vertices'
    // centroid; 406490 sorts the list by that z (4499E0); 405CF0 (after the node's texture
    // animation) draws each: the group's streams when the group changes (morph target: stream 1;
    // several frames: frames k and k+1), 410680, SetIndices, 408C80, then
    // DrawIndexedPrimitive(range type, base vertex, 0, 0, start, count).
    void draw_405cf0(const DrawEntry& e,const PcPmtResources& bank,u32 flags){
        if(!surface_disabled_dispatch_fast||surface_batch)surface_flush();
        if(material_program)material_program->active=false;
        trace_goal_entry(e,bank);
        using namespace d3d9;
        const auto& sys=bank.system;
        if(flags&0x20u)animation_40ecc0(pmt_u32(sys,e.node+0x18));
        const auto obj=pmt<PmtObject>(sys,e.object);
        const auto mesh=pmt<PmtMesh>(sys,e.mesh);
        M current=Identity;
        if(c.matrices){const auto b=c.matrices->current();for(unsigned k=0;k<16u;++k)current[k]=b.f32(k*4u);}
        const M mv=driving::render_math::matrix_multiply(current,render_state::load(tf.slot[0]));
        struct Item{float z;u32 prim,draw;};
        std::array<Item,SortedPrimitiveCapacity> items;
        std::size_t count=0u;
        const PmtSortBytes system{sys.data(),sys.size()},video{bank.video,bank.video_size};
        for(std::int32_t i=0;i<mesh.primitives&&count<items.size();++i){
            const u32 po=obj.primitives+(mesh.first_primitive+u32(i))*sizeof(PmtPrimitive);
            const auto prim=pmt<PmtPrimitive>(sys,po);
            const auto group=pmt<PmtGroup>(sys,obj.groups+prim.group*sizeof(PmtGroup));
            for(std::int32_t k=0;k<prim.draws[e.pass]&&count<items.size();++k){
                const u32 dro=obj.draws+(prim.first_draw[e.pass]+u32(k))*sizeof(PmtDraw);
                const auto dr=pmt<PmtDraw>(sys,dro);
                if(const auto centre=pmt_sorted_draw_centre(system,video,obj,group,dr))
                    items[count++]={driving::render_math::vec3_transform_coord(*centre,mv)[2],po,dro};
            }
        }
        pmt_sort_draw_depth(items.data(),count);
        u32 previous=~0u;
        for(std::size_t i=0;i<count;++i){
            const auto& it=items[i];
            const auto prim=pmt<PmtPrimitive>(sys,it.prim);
            const auto dr=pmt<PmtDraw>(sys,it.draw);
            if constexpr(DevSwitches)if(pmt_draw_filtered(e.resource,(e.object-pmt_u32(sys,bank.object_table_20))/sizeof(PmtObject),
                (e.node-obj.nodes)/sizeof(PmtNode),dr.material,e.pass))continue;
#if OR2_GAMEPLAY_DIAGNOSTICS
            const MaterialCpuContext material_cpu_context(dr.material);
            OR2_PERF_ZONE("405CF0 draw record");
#endif
            const auto group=pmt<PmtGroup>(sys,obj.groups+prim.group*0x2cu);
            const u32 stride=group.stride,vbs=obj.vertex_buffers+prim.group*16u;
            if(prim.group!=previous){
                if(e.morph_target){
                    const auto target=pmt<PmtObject>(sys,e.morph_target);
                    ds.stream(0,pmt_u32(sys,vbs),0,stride);
                    ds.stream(1,pmt_u32(sys,target.vertex_buffers+prim.group*16u),0,stride);
                }else if(group.frames<=1)ds.stream(0,pmt_u32(sys,vbs),0,stride);
                else{
                    u32 k=anim.frame;if(k>=u32(group.frames))k%=u32(group.frames);
                    u32 k1=k+1u;if(k1>=u32(group.frames))k1=0;
                    ds.stream(0,pmt_u32(sys,vbs+k*4u),0,stride);
                    ds.stream(1,pmt_u32(sys,vbs+k1*4u),0,stride);
                }
                previous=prim.group;
            }
            const auto material=obj.materials+dr.material*0x58u;
            const auto shader=shader_record(sys,obj,dr.material,prim.group);
            {
#if OR2_GAMEPLAY_DIAGNOSTICS
            OR2_PERF_ZONE("405CF0 shader + indices");
#endif
            shader_410680(shader,arcade_lighting(sys,obj,material));
            ds.indices(pmt_u32(sys,obj.index_buffers+prim.group*4u));
            }
            {
#if OR2_GAMEPLAY_DIAGNOSTICS
            OR2_PERF_ZONE("408C80 material dispatch");
#endif
            material_408c80(e,bank,material);
            }
#if OR2_GAMEPLAY_DIAGNOSTICS
            OR2_PERF_ZONE("405CF0 submission");
#endif
            const bool facade_offset=facade_reflection_offset(e,obj,material);
            const auto saved_bias=facade_offset?pc_get_render_state(d,RS_DEPTHBIAS):0u;
            if(facade_offset)rs(RS_DEPTHBIAS,bits(f32(saved_bias)+facade_reflection_bias()));
            trace_goal_entry(e,bank,dr.material);
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
            trace_model_lighting(e,prim.group,dr.material);
#endif
            const auto range=pmt<PmtRange>(sys,obj.ranges+dr.range*16u);
            if(census_enabled)census_entry(e,bank,(it.prim-obj.primitives)/sizeof(PmtPrimitive),(it.draw-obj.draws)/sizeof(PmtDraw),prim.group,
                dr,group,range,shader,range.type);
            {
#if OR2_GAMEPLAY_DIAGNOSTICS
             OR2_PERF_ZONE("405CF0 DIP call");
#endif
             const auto occlusion=scenery_occlusion::draw_begin(d,e.resource,e.node,occlusion_main);   // Port: pc_scenery_occlusion.hpp
             (void)d.draw_indexed_primitive(range.type,std::int32_t(dr.base_vertex),0,0,range.start,range.count);
             scenery_occlusion::draw_end(d,occlusion);}
            census_pixels_end();
            if(facade_offset)rs(RS_DEPTHBIAS,saved_bias);
        }
    }
    void census_pixels_end(){if(census_pixel_query){d.query_issue(census_pixel_query,1u);census_pixel_query=0;}
        if(census_saved_z){pc_set_render_state(d,d3d9::RS_ZENABLE,census_saved_z&0x7fffffffu);census_saved_z=0;}}
    void census_entry(const DrawEntry& e,const PcPmtResources& bank,u32 primitive,u32 draw,u32 group_id,
        const PmtDraw& dr,const PmtGroup& group,const PmtRange& range,const PmtShaderRecord& shader,u32 topology){
        if(!trace_main_target)return;
        using namespace d3d9;
        draw_census::Row row{};
        row.flush=census_flush;row.queue_tag=c.queue_tag;row.animation_frame=anim.frame;
        row.animation_blend=census_blend;row.animation_blend_known=census_blend_known;
        static_assert(sizeof e==sizeof row.entry);std::memcpy(row.entry.data(),&e,sizeof e);
        row.bank=e.resource;row.object=e.object;row.node=e.node;row.mesh=e.mesh;row.primitive=primitive;row.draw=draw;row.pass=e.pass;row.group=group_id;
        const auto obj=pmt<PmtObject>(bank.system,e.object);
        row.material=dr.material;row.material_flags=pmt_u32(bank.system,obj.materials+dr.material*sizeof(PmtMaterial)+4u);
        row.node_flags=pmt_u32(bank.system,e.node);row.entry_flags=e.flags;row.palette=e.palette_count;row.morph=e.morph_target;row.morph_weight=e.morph_weight;
        row.topology=topology;row.base=dr.base_vertex;row.start=range.start;row.count=range.count;row.stride=group.stride;row.fvf=group.unknown20;
        row.vertex_kind=group.unknown28;row.vertex_frames=unsigned(group.frames);row.vertex_shader=shader.vertex_shader;row.declaration=shader.declaration;
        constexpr std::array<u32,11> states{RS_ZENABLE,RS_ZWRITEENABLE,RS_ZFUNC,RS_ALPHABLENDENABLE,RS_ALPHATESTENABLE,RS_ALPHAFUNC,RS_ALPHAREF,RS_CULLMODE,RS_COLORWRITEENABLE,RS_DEPTHBIAS,RS_SLOPESCALEDEPTHBIAS};
        for(std::size_t i=0;i<states.size();++i)row.states[i]=pc_get_render_state(d,states[i]);
        pc_get_viewport_words(d,row.viewport.data());
        std::memcpy(row.world.data(),tf.slot[6],64);std::memcpy(row.view.data(),tf.slot[0],64);std::memcpy(row.projection.data(),tf.slot[1],64);
        const auto row_index=draw_census::record(row,bank.video,bank.video_size,!render_worker_running(),bank.source,bank.source_bytes);
        if(census_pixels_path()&&row_index<draw_census::Capture::MaxRows){
            auto& p=census_pixels();
            if(p.used==p.pool.size())p.pool.push_back(d.create_occlusion_query());
            census_pixel_query=p.pool[p.used++];
            if(census_pixel_query){d.query_issue(census_pixel_query,2u);p.pending.push_back({row_index,census_pixel_query});
                // OR2_CENSUS_PIXELS_NOZ: screen coverage instead (no depth test or write for these draws).
                static const bool noz=std::getenv("OR2_CENSUS_PIXELS_NOZ")!=nullptr;
                if(noz){census_saved_z=pc_get_render_state(d,RS_ZENABLE)|0x80000000u;pc_set_render_state(d,RS_ZENABLE,0);}}
        }
        if constexpr(DevSwitches){
            const bool coastal=group.unknown20==0x152u&&group.unknown28==2u&&group.frames==4&&group.stride==36u&&e.palette_count==1u&&!e.morph_target;
            if(row_index<draw_census::Capture::MaxRows&&(coastal||census_all_states)&&draw_census::surface_active()){
                try{
                    const auto* mirror=d.state_mirror();if(!mirror){draw_census::surface_failure();return;}
                    draw_census::SurfaceState sample{};sample.row=row_index;
                    sample.pixel_shader=mirror->pixel_shader;sample.index_buffer=mirror->indices;
                    sample.pixel_variant=pixel_program_variant();sample.pixel_mode=px.mode;
                    sample.sky_exposure=g.sky_exposure;sample.sampler_dirty=g.sampler_filters_dirty;sample.authored_samplers=g.authored_sampler_mask;
                    sample.render=mirror->render;sample.sampler=mirror->sampler;sample.stage=mirror->stage;sample.textures=mirror->textures;
                    std::memcpy(sample.pixel_constants.data(),mirror->ps_constants.data(),sizeof mirror->ps_constants);
                    std::memcpy(sample.vertex_constants.data(),mirror->vs_constants.data(),sizeof mirror->vs_constants);
                    for(unsigned frame=0;frame<unsigned(std::clamp(group.frames,0,4));++frame)sample.vertex_buffers[frame]=pmt_u32(bank.system,obj.vertex_buffers+group_id*16u+frame*4u);
                    if(census_all_states){
                        sample.target=census_target;sample.depth_surface=census_depth;
                        sample.context_safe=c.material_programs_safe&&c.surface_buffers_safe&&!render_worker_running();
                        sample.transparency_aa=u32(enhancements::transparency_aa());sample.temporal_active=enhancements::fsr_capture_active();
                        sample.redirects_active=texture_redirect_detail::any.load(std::memory_order_acquire);
                        for(unsigned slot=0;slot<sample.texture_alpha.size();++slot)if(mirror->textures[slot])sample.texture_alpha[slot]=d.diagnostic_texture_alpha(mirror->textures[slot]);
                        for(unsigned slot=0;slot<4;++slot){const auto& stream=mirror->streams[slot];
                            sample.stream_buffers[slot]=stream.buffer;sample.stream_offsets[slot]=stream.offset;sample.stream_strides[slot]=stream.stride;
                            sample.texture_keys[slot]=mc.texture_key[slot];const auto key=mc.texture_key[slot];
                            if(sample.redirects_active||key>=0x7fffffffu||!mirror->textures[slot])continue;
                            const auto* owner=c.bank(key>>16);const auto index=key&0xffffu;
                            if(owner&&index<owner->made_textures.size()&&index<owner->made_sources.size()&&
                                owner->made_sources[index].empty()&&owner->made_textures[index]==mirror->textures[slot])sample.texture_owned_pmt[slot]=1;
                        }
                        if(const auto* source=surface_indices(bank,e.object,group_id,mirror->indices)){
                            sample.index_source_known=1;sample.index_source_offset=source->offset;sample.index_source_bytes=source->bytes;
                        }
                    }
                    std::memcpy(sample.texture_eye.data(),tf.texture_matrix_eye,sizeof tf.texture_matrix_eye);
                    std::memcpy(sample.texture_mode.data(),tf.texture_matrix_mode,sizeof tf.texture_matrix_mode);
                    std::memcpy(sample.texture_type.data(),tf.texture_matrix_type,sizeof tf.texture_matrix_type);
                    if(c.shader_cache)for(unsigned k=0;k<c.shader_cache->count;++k){
                        const auto& cached=c.shader_cache->entries[k];if(cached.shader!=shader.vertex_shader||cached.declaration!=shader.declaration)continue;
                        sample.vertex_config=cached.key3;
                        const auto found=c.shader_cache->programs.find(shader.vertex_shader);
                        if(found!=c.shader_cache->programs.end()){
                            const auto& exact=found->second;sample.vertex_blobs=exact.blobs;
                            sample.vertex_tokens=pc_shader_program_tokens(exact);
                            if(sample.vertex_tokens.empty()&&!census_all_states)throw std::logic_error("Surface proof contains an unknown vertex program");
                            if(!sample.vertex_tokens.empty()&&pc_adler32_43a6f0(reinterpret_cast<const std::uint8_t*>(sample.vertex_tokens.data()),(sample.vertex_tokens.size()-1u)*4u)!=cached.hash)
                                throw std::logic_error("Surface proof program does not match created bytecode");
                            for(const auto& input:exact.inputs){sample.vertex_inputs.push_back(input.usage);sample.vertex_inputs.push_back(input.usage_index);sample.vertex_inputs.push_back(input.reg);}
                        }
                        const auto& declaration=c.shader_cache->declarations[k];
                        static_assert(sizeof(PcVertexElement)==8);
                        sample.declaration.resize(declaration.size()*2u);
                        if(!declaration.empty())std::memcpy(sample.declaration.data(),declaration.data(),declaration.size()*sizeof(PcVertexElement));
                        break;
                    }
                    const auto pixel=g.pixel_programs.find(sample.pixel_shader);
                    if(pixel!=g.pixel_programs.end()){
                        sample.pixel_tokens=pc_shader_program_tokens(pixel->second);sample.pixel_blobs=pixel->second.blobs;
                    }
                    draw_census::surface_record(std::move(sample));
                }catch(...){draw_census::surface_failure();}
            }
        }
    }
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
    void trace_model_lighting(const DrawEntry& entry,unsigned group,unsigned material){
        if(!lighting_frame||!trace_main_target||entry.resource!=model_lighting_trace::selected_bank())return;
        if(const auto* state=d.state_mirror())
            model_lighting_trace::reference(model_lighting_trace::draw_id(lighting_frame,entry,group,material,entry.pass),*state);
    }
#endif
    void trace_goal_entry(const DrawEntry& e,const PcPmtResources& bank,u32 material=~0u){
        if(!c.goal_trace||!trace_main_target)return;
        const bool trace_materials=g_goal_render_trace&&g_goal_render_trace->trace_materials;
        const auto obj=pmt<PmtObject>(bank.system,e.object);
        const auto object_index=(e.object-pmt_u32(bank.system,bank.object_table_20))/sizeof(PmtObject);
        const auto node_index=(e.node-obj.nodes)/sizeof(PmtNode);
        if(trace_materials){
            if(material==~0u||!pmt_draw_trace_matches(e.resource,unsigned(object_index),unsigned(node_index),material,e.pass))return;
        }else if(material!=~0u)return;
        else if(c.goal_trace->stage==0u){
            // Both city LOD lists and the PC city group; retain their actual
            // transforms across pause/resume rather than guessing from images.
            if(e.resource==0xfu){if(e.object!=0x18u+1u*0x3cu&&e.object!=0x18u+2u*0x3cu&&e.object!=0x18u+3u*0x3cu&&e.object!=0x18u+8u*0x3cu)return;}
            else if(e.resource!=0x23u&&e.resource!=0x67u&&e.resource!=0x8au&&e.resource!=0x99u&&e.resource!=0x10fu)return;
        }else{
            // Temple/crowd course objects, retained PC goal pieces and goal banks.
            if(e.resource==0x1cu){if(e.object!=0x18u+7u*0x3cu&&e.object!=0x18u+10u*0x3cu)return;}
            else if(e.resource!=0x30u&&e.resource!=0x65u&&e.resource!=0x67u&&e.resource!=0x135u&&e.resource<0x1e0u)return;
        }
        GoalRenderTrace::Entry sample;
        sample.resource=e.resource;sample.object=e.object;sample.node=e.node;sample.mesh=e.mesh;sample.pass=e.pass;
        sample.flags=pmt_u32(bank.system,e.node);sample.bank_tag=pmt_u32(bank.system,0x18u);
        sample.object_index=unsigned(object_index);sample.node_index=unsigned(node_index);sample.material=material;
        if(material!=~0u){sample.material_flags=pmt_u32(bank.system,obj.materials+material*sizeof(PmtMaterial)+4u);
            sample.depth_write=pc_get_render_state(d,d3d9::RS_ZWRITEENABLE);sample.depth_compare=pc_get_render_state(d,d3d9::RS_ZFUNC);
            sample.depth_bias=ds.render_state(d3d9::RS_DEPTHBIAS);sample.slope_bias=pc_get_render_state(d,d3d9::RS_SLOPESCALEDEPTHBIAS);}
        std::memcpy(sample.world.data(),tf.slot[6],64);
        std::memcpy(sample.view.data(),tf.slot[0],64);
        std::memcpy(sample.projection.data(),tf.slot[1],64);
        c.goal_trace->record(sample);
    }
    // 405890: flush of a queue in `order` (opaque pass back to front over
    // node flag 1, then blended pass front to back over node flag 2). The
    // world and palette matrices are reloaded only when their contents change.
    struct MatrixKey { u32 tag{},index{}; bool operator==(const MatrixKey& o)const{return tag==o.tag&&index==o.index;} };
    M matrix_of(PcRenderQueue& q,const MatrixKey& k){
        if(k.tag==0)return render_state::load(tf.slot[6]);
        if(k.index>=q.matrices.size())throw std::out_of_range("405890 matrix pool");
        M m{};std::memcpy(m.data(),q.matrices[k.index].data(),64);return m;
    }
    bool surface_source_entry(PcSurfaceBatchRuntime& run,const DrawEntry& e,const PcPmtResources& bank,u32 position){
        if(e.flags||e.palette_count!=1u||e.morph_target||pmt_u32(bank.system,e.node)!=0x2au)return false;
        const bool first=run.source_entries.empty();const auto& key=run.source_key;
        if(!first&&(&bank!=run.source_bank||e.object!=key.object||e.resource!=key.resource||e.id_high!=key.id_high||
            e.colour_list!=key.colour_list||e.colour!=key.colour))return false;
        const auto object=pmt<PmtObject>(bank.system,e.object);const auto mesh=pmt<PmtMesh>(bank.system,e.mesh);
        const auto object_index=e.object>=0x18u?(e.object-0x18u)/sizeof(PmtObject):bank.prepared_objects.size();
        const auto* prepared=object_index<bank.prepared_objects.size()?&bank.prepared_objects[object_index].primitives:nullptr;
        if(object.unknown00==enhancements::ArcadeObjectLightingTag||mesh.primitives<=0)return false;
        const auto saved_draws=run.source_draws.size();const auto saved_materials=run.source_material_count;
        auto reject=[&]{run.source_draws.resize(saved_draws);run.source_material_count=saved_materials;return false;};
        for(std::int32_t primitive=0;primitive<mesh.primitives;++primitive){
            const auto primitive_id=mesh.first_primitive+u32(primitive);
            const auto p=pmt<PmtPrimitive>(bank.system,object.primitives+primitive_id*sizeof(PmtPrimitive));
            if(p.draws[1]<=0)return reject();
            const auto group=pmt<PmtGroup>(bank.system,object.groups+p.group*sizeof(PmtGroup));
            if(group.frames!=4||group.stride!=36u||group.unknown20!=0x152u||group.unknown28!=2u||!group.vertex_bytes||
                group.vertex_bytes%36u||group.vertex_bytes/36u>PcSurfaceBatch::MaxVertices)return reject();
            if(saved_draws||!run.source_draws.empty()){
                if(run.source_group_id!=p.group||std::memcmp(&run.source_group,&group,sizeof group))return reject();
            }else{run.source_group_id=p.group;run.source_group=group;}
            const auto* index_source=surface_indices(bank,e.object,p.group,pmt_u32(bank.system,object.index_buffers+p.group*4u));
            if(!index_source)return reject();
            const PcSurfaceIndexSource source{&bank,index_source->data,index_source->bytes,index_source->handle,group.vertex_bytes/group.stride,0};
            if(run.source_draws.empty()){run.source_index=source;run.source_index_proofs.begin(source,c.surface_buffers_safe);}
            else if(!(run.source_index==source))return reject();
            for(unsigned frame=0;frame<4;++frame)if(!pmt_u32(bank.system,object.vertex_buffers+p.group*16u+frame*4u))return reject();
            for(std::int32_t draw=0;draw<p.draws[1];++draw){
                if(run.source_draws.size()==PcSurfaceBatch::MaxRecords)return reject();
                const auto dr=pmt<PmtDraw>(bank.system,object.draws+(p.first_draw[1]+u32(draw))*sizeof(PmtDraw));
                const auto shader=shader_record(bank.system,object,dr.material,p.group);
                if(run.source_draws.empty()){
                    if(!shader.vertex_shader||!shader.declaration||declaration_size(shader.declaration)!=36u||
                        !surface_vertex_program(shader.vertex_shader,shader.declaration))return reject();run.source_shader=shader;
                }
                else if(std::memcmp(&run.source_shader,&shader,sizeof shader))return reject();
                const u32 material=object.materials+dr.material*u32(sizeof(PmtMaterial));unsigned slot=0;
                for(;slot<run.source_material_count&&run.source_materials[slot].offset!=material;++slot){}
                if(slot==run.source_material_count){
                    if(slot==2u)return reject();const auto mat=pmt<PmtMaterial>(bank.system,material);const auto& layer=mat.layer[0];
                    const auto address_v=(layer.flags>>13)&7u;u32 alternate=0;
                    if((mat.flags&~0x07800000u)!=0x5408u||(layer.flags&0xafu)||layer.texture==None||
                        mat.layer[1].texture!=None||mat.layer[2].texture!=None||(address_v!=1u&&address_v!=3u)||
                        arcade_lighting(bank.system,object,material)||mat.unknown44[3]==enhancements::PcHiddenFoliageTag||
                        (e.colour_list&&c.colour_alt&&c.colour_alt(e.colour_list,layer.texture|e.id_high,e.colour,alternate)&&alternate!=None))return reject();
                    if(slot){auto a=run.source_materials[0].source,b=mat;
                        a.flags&=~0x07800000u;b.flags&=~0x07800000u;
                        a.layer[0].flags&=~0x4100u;b.layer[0].flags&=~0x4100u;
                        a.layer[0].texture=b.layer[0].texture=0;a.layer[0].lod_bias=b.layer[0].lod_bias=0;
                        if(std::memcmp(&a,&b,sizeof a)||(!enhancements::glow_exposure_on()&&
                            ((run.source_materials[0].source.layer[0].flags^layer.flags)&0x100u)))return reject();
                    }
                    const auto texture=texture_of(bank,layer.texture);if(!texture)return reject();
                    run.source_materials[slot]={material,mat,texture};++run.source_material_count;
                }
                const auto range=pmt<PmtRange>(bank.system,object.ranges+dr.range*sizeof(PmtRange));
                if(dr.base_vertex>=group.vertex_bytes/36u||!range.count)return reject();
                const auto vertices=group.vertex_bytes/36u-dr.base_vertex;
                const PcSurfaceRange original_range{std::int32_t(dr.base_vertex),vertices,range.start,range.count};
                const auto proof=run.source_index_proofs.prove(source,original_range);
                if(!proof.valid_for(source,original_range))return reject();
                const PcSurfaceCompactStrip* compact=nullptr;
                if(g_surface_index_compact&&prepared&&primitive_id<prepared->size()&&
                   u32(draw)<(*prepared)[primitive_id].draws[1].size()){
                    const auto compact_id=(*prepared)[primitive_id].draws[1][u32(draw)].compact_range;
                    if(compact_id<index_source->compact.size())compact=&index_source->compact[compact_id];
                }
                run.source_draws.push_back({dr,range,shader,slot,proof,compact});
            }
        }
        if(run.source_draws.size()==saved_draws)return reject();
        const auto animation=pmt_u32(bank.system,e.node+0x18u);if(animation>=0x400u)return reject();
        if(first){run.source_bank=&bank;run.source_key=e;run.source_object=object;}
        run.source_entries.push_back({position,u32(saved_draws),u32(run.source_draws.size()),animation});return true;
    }
    void surface_anchor(const DrawEntry& e,const PcPmtResources& bank,const PcSurfaceBatchRuntime::SourceDraw& draw){
        const auto& run=*surface_batch;const auto& group=run.source_group;const auto& object=run.source_object;
        const auto frame=anim.frame%4u;
        ds.stream(0,pmt_u32(bank.system,object.vertex_buffers+run.source_group_id*16u+frame*4u),0,group.stride);
        ds.stream(1,pmt_u32(bank.system,object.vertex_buffers+run.source_group_id*16u+((frame+1u)%4u)*4u),0,group.stride);
        shader_410680(draw.shader,false);ds.indices(pmt_u32(bank.system,object.index_buffers+run.source_group_id*4u));
        if(material_program)material_program->active=false;
        material_408c80(e,bank,run.source_materials[draw.material].offset);
    }
    PcSurfaceBatchRuntime::AnimationSample surface_animation(u32 index){
        X value=X(exe_f(0x619a34));const auto& item=anim.table[index];
        if(std::int32_t(item.count)>0){const auto at=std::size_t(item.unknown)+std::size_t((item.base+anim.clock)%item.count);
            if(at>=g.animation_values.size())throw std::runtime_error("40ECC0: animation value outside morph_var.dat");
            value=X(g.animation_values[at]);
        }
        const auto whole=ftol(value);const X fraction=value-fild_u(u32(whole));
        return {index,u32(whole),{st(X(1.f)-fraction),st(fraction),0.f,0.f}};
    }
    void surface_restore_local(const Flush& before){
        restore_light_range=before.restore_light_range;arcade_combiner=before.arcade_combiner;cube_sky_fog_disabled=before.cube_sky_fog_disabled;
        diffuse_alpha_override=before.diffuse_alpha_override;argb_scale=before.argb_scale;argb_scale_valid=before.argb_scale_valid;
        last_material_colours=before.last_material_colours;last_material_colours_valid=before.last_material_colours_valid;
        last_material_layers=before.last_material_layers;last_material_layers_valid=before.last_material_layers_valid;
        last_layers_resource=before.last_layers_resource;last_layers_id=before.last_layers_id;last_layers_list=before.last_layers_list;
        last_layers_colour=before.last_layers_colour;last_layers_flags=before.last_layers_flags;last_layers_dirty=before.last_layers_dirty;
        last_layers_authored=before.last_layers_authored;last_layers_water=before.last_layers_water;
        defer_object_constants=before.defer_object_constants;pending_object_constants=before.pending_object_constants;
        object_light_mask=before.object_light_mask;object_original_count=before.object_original_count;usage_shader=before.usage_shader;usage_mask=before.usage_mask;
        object_light_source=before.object_light_source;object_light_direction=before.object_light_direction;
        if(material_program)material_program->active=false;
    }
    void surface_proof_capture(PcSurfaceBatchRuntime::Verification& proof,bool after){
        const auto aux=material_program_cpu();auto& raw=after?proof.after:proof.before;raw.resize(g.ranges.size());
        for(unsigned i=0;i<raw.size();++i)raw[i]=g.ranges[i].words;
        (after?proof.aux_after:proof.aux_before)=aux;(after?proof.device_after:proof.device_before).capture(*d.state_mirror());
        (after?proof.stack_after:proof.stack_before)=g.stack_410dd0;
        (after?proof.cube_after:proof.cube_before)=g.arcade_cube_sampler_active;
        (after?proof.combiner_after:proof.combiner_before)=g.arcade_combiner_constants;
        (after?proof.cube_saved_after:proof.cube_saved_before)=g.arcade_cube_sampler_saved;
    }
    void surface_proof_restore(const PcSurfaceBatchRuntime::Verification& proof){
        g.materialize_pixel_block();
        for(unsigned i=0;i<proof.before.size();++i)std::memcpy(g.ranges[i].words.data(),proof.before[i].data(),proof.before[i].size()*4u);
        for(unsigned i=0;i<ProgramWords;++i)material_program_word(i,proof.aux_before[i]);
        g.stack_410dd0=proof.stack_before;g.arcade_cube_sampler_active=proof.cube_before;
        g.arcade_combiner_constants=proof.combiner_before;g.arcade_cube_sampler_saved=proof.cube_saved_before;
        proof.device_before.apply(d);
    }
    void surface_proof_check(PcSurfaceBatchRuntime::Verification& proof){
        const auto packet=surface_batch->plan.packet();bool raw_same=proof.after.size()==g.ranges.size();unsigned range=0,word=0;
        const auto aux=material_program_cpu();
        for(;range<g.ranges.size();++range){const auto& expected=proof.after[range];const auto& actual=g.ranges[range].words;
            if(expected!=actual){raw_same=false;while(word<std::min(expected.size(),actual.size())&&expected[word]==actual[word])++word;break;}}
        PcSurfaceDeviceSnapshot actual;actual.capture(*d.state_mirror());const auto& expected=proof.device_after;
        const bool device_same=actual.material==expected.material&&actual.vertex_shader==expected.vertex_shader&&
            actual.declaration==expected.declaration&&actual.indices==expected.indices&&
            !std::memcmp(actual.constants.data(),expected.constants.data(),sizeof actual.constants)&&
            !std::memcmp(actual.streams.data(),expected.streams.data(),sizeof actual.streams);
        const bool packet_same=packet.record_count==proof.packet.record_count&&packet.index_count==proof.packet.index_count&&
            packet.textures==proof.packet.textures&&packet.samplers==proof.packet.samplers&&
            !std::memcmp(packet.records,proof.records.data(),proof.records.size()*sizeof(PcSurfaceRecord))&&
            !std::memcmp(packet.ranges,proof.ranges.data(),proof.ranges.size()*sizeof(PcSurfaceRange))&&
            !std::memcmp(packet.encoded_indices,proof.indices.data(),proof.indices.size()*4u);
        if(!raw_same||aux!=proof.aux_after||!device_same||!packet_same||
            std::memcmp(g.stack_410dd0.data(),proof.stack_after.data(),16)||g.arcade_cube_sampler_active!=proof.cube_after||
            g.arcade_combiner_constants!=proof.combiner_after||g.arcade_cube_sampler_saved!=proof.cube_saved_after){
            std::fprintf(stderr,"[surface batches] state mismatch range=%u word=%u raw=%u aux=%u device=%u packet=%u\n",
                range,word,unsigned(raw_same),unsigned(aux==proof.aux_after),unsigned(device_same),unsigned(packet_same));
            throw std::logic_error("Surface CPU run differs from the original state machine");
        }
        ++g_surface_batches_checks;
    }
    template<class Load,class Extras>
    void surface_continue_original(PcRenderQueue& q,const std::vector<u32>& order,Load& load,Extras& extras){
        auto& run=*surface_batch;run.plan.clear();const auto& bank=*run.source_bank;
        for(std::size_t n=0;n<run.source_entries.size();++n){const auto& item=run.source_entries[n];
            auto& e=entry(q.entries.at(order[item.position]));e.pass=1;
            if(n){load(e);extras(e,bank,0x2au);}
            for(u32 draw=item.first;draw<item.end;++draw){const auto& source=run.source_draws[draw];
                if(draw)surface_anchor(e,bank,source);
                const auto vertices=run.source_group.vertex_bytes/run.source_group.stride-source.draw.base_vertex;
                d.draw_indexed_primitive(5,std::int32_t(source.draw.base_vertex),0,vertices,source.range.start,source.range.count);
            }
        }
    }
    template<class Load,class Extras,class Dispatch>
    bool surface_run(PcRenderQueue& q,const std::vector<u32>& order,std::int32_t& position,u32 tag,
                     std::array<MatrixKey,64>& last,std::int32_t& valid,Load& load,Extras& extras,Dispatch& dispatch){
        if(!surface_collection||!g_surface_batches_cpu_fast||census_enabled||
            !tf.light_enabled[0]||tf.light[0].type==1u)return false;
        bool original_execution_started=false;
        try{
            if(!surface_batch&&!g.surface_batch_allocation_failed){
                if(g.surface_batch_scratch&&g.surface_batch_scratch.use_count()==1)surface_batch=g.surface_batch_scratch;
                else{surface_batch=std::make_shared<PcSurfaceBatchRuntime>();if(!g.surface_batch_scratch)g.surface_batch_scratch=surface_batch;}
                surface_batch->clear();
            }
            if(!surface_batch)return false;
            if(!surface_disabled_dispatch_fast||surface_batch)surface_flush();auto& run=*surface_batch;
            // Every stored proof is revoked before this serial scope returns,
            // including short runs, unsupported anchors and exceptions.
            struct ProofScope {PcSurfaceIndexProofSet& set;~ProofScope(){set.end();}} proof_scope{run.source_index_proofs};
            run.source_index_proofs.end();
            run.source_draws.clear();run.source_entries.clear();run.source_animations.clear();run.source_material_count=0;
            {
                OR2_PERF_ZONE("surface preflight");
                for(auto next=position;next<std::int32_t(q.count);++next){
                    auto& candidate=entry(q.entries.at(order[std::size_t(next)]));const auto state=dispatch(u32(next),candidate);
                    if(state.flags!=0x2au||!surface_source_entry(run,candidate,*state.bank,u32(next)))break;
                }
            }
            // Tiny runs do not amortize the two original state anchors.
            if(run.source_draws.size()<g_surface_min_records){
                if(run.source_entries.empty())return false;
                // Consume this complete prefix once. Returning false here
                // would preflight its suffix again on the next queue entry.
                original_execution_started=true;
                for(const auto& item:run.source_entries){
                    auto& e=entry(q.entries.at(order[item.position]));load(e);e.pass=1;
                    extras(e,*run.source_bank,0x2au);draw_404700(e,*run.source_bank);
                }
                position=std::int32_t(run.source_entries.back().position);return true;
            }
            OR2_PERF_ZONE("surface CPU build"); // Inclusive of the separately measured submit.
            std::uint64_t index_count=run.source_draws.size()-1u;
            for(const auto& draw:run.source_draws)index_count+=std::uint64_t(draw.range.count)+2u;
            if(index_count>PcSurfaceMaxEncodedIndices||!run.plan.prepare_capacity(run.source_draws.size(),std::size_t(index_count)))return false;
            const auto& bank=*run.source_bank;const auto& object=run.source_object;const auto& group=run.source_group;
            auto expected_last=last[0];auto expected_world=matrix_of(q,expected_last);unsigned reference_world_updates=0;
            const auto initial_world=expected_world;
            for(std::size_t n=0;n<run.source_entries.size();++n){auto& item=run.source_entries[n];
                const auto& e=entry(q.entries.at(order[item.position]));item.world=matrix_of(q,{tag,e.matrix});
                if(!std::all_of(item.world.begin(),item.world.end(),[](float value){return std::isfinite(value);}))return false;
                item.same_world=n&&!std::memcmp(item.world.data(),run.source_entries[n-1u].world.data(),64);
                if(item.same_world)item.inverse=run.source_entries[n-1u].inverse;
                else if(!(g_render_cpu_fast?g.world_inverse_cache.inverse(item.inverse,item.world):world_inverse(item.inverse,item.world)))return false;
                const MatrixKey key{tag,e.matrix};
                if(!(expected_last==key)&&std::memcmp(expected_world.data(),item.world.data(),64)){
                    expected_last=key;expected_world=item.world;++reference_world_updates;
                }
                unsigned animation=0;for(;animation<run.source_animations.size()&&run.source_animations[animation].index!=item.animation;++animation){}
                if(animation==run.source_animations.size())run.source_animations.push_back(surface_animation(item.animation));
                const auto& sample=run.source_animations[animation];item.record.blend=sample.blend;
                item.record.frame0=sample.frame%4u;item.record.frame1=(item.record.frame0+1u)%4u;
            }
            if(g_surface_batches_validate){
                const Flush locals_before(*this);const auto matrices_before=last;const auto valid_before=valid;
                if(!run.verification)run.verification=std::make_unique<PcSurfaceBatchRuntime::Verification>();auto& proof=*run.verification;
                surface_proof_capture(proof,false);surface_record_only=true;surface_record_failed=false;
                try{
                    for(const auto& item:run.source_entries){auto& e=entry(q.entries.at(order[item.position]));e.pass=1;
                        load(e);extras(e,bank,0x2au);draw_404700(e,bank);
                    }
                    object_constants_ensure(0xffu);
                    if(!surface_record_failed&&run.plan.size()==run.source_draws.size()){
                        proof.packet=run.plan.packet();proof.records.assign(proof.packet.records,proof.packet.records+proof.packet.record_count);
                        proof.ranges.assign(proof.packet.ranges,proof.packet.ranges+proof.packet.record_count);
                        proof.indices.assign(proof.packet.encoded_indices,proof.packet.encoded_indices+proof.packet.index_count);
                        surface_proof_capture(proof,true);
                    }else surface_record_failed=true;
                }catch(...){surface_record_only=false;surface_proof_restore(proof);surface_restore_local(locals_before);last=matrices_before;valid=valid_before;run.plan.clear();throw;}
                surface_record_only=false;const bool failed=surface_record_failed;
                surface_proof_restore(proof);surface_restore_local(locals_before);last=matrices_before;valid=valid_before;run.plan.clear();
                if(failed)return false;
            }
            auto& first_entry=entry(q.entries.at(order[run.source_entries.front().position]));first_entry.pass=1;
            load(first_entry);extras(first_entry,bank,0x2au);surface_anchor(first_entry,bank,run.source_draws.front());
            // Texture matrices and unsupported pixel variants retain the full
            // original state machine, including any history from a prior bank.
            auto original_after_first=[&]{original_execution_started=true;surface_continue_original(q,order,load,extras);position=std::int32_t(run.source_entries.back().position);return true;};
            try{
                if(std::any_of(std::begin(tf.texture_matrix_eye),std::end(tf.texture_matrix_eye),[](u32 value){return value!=0;})||
                    !surface_program(run.source_shader.vertex_shader,d.state_mirror()->pixel_shader,run.source_shader.declaration))return original_after_first();
            }catch(const std::bad_alloc&){g.surface_batch_allocation_failed=true;surface_collection=false;return original_after_first();}
            const auto& first_draw=run.source_draws.front();
            if(!surface_draw(first_entry,bank,object,run.source_group_id,group,first_draw.draw,first_draw.range,first_draw.shader,
                             group.vertex_bytes/group.stride-first_draw.draw.base_vertex,&run.source_index,&first_draw.indices,~0u,~0u,first_draw.compact))return original_after_first();
            const auto first_packet=run.plan.packet();
            for(unsigned material=0;material<run.source_material_count;++material){
                const auto& source=run.source_materials[material].source;auto sampler=first_packet.samplers[0];
                sampler[d3d9::SAMP_ADDRESSV]=(source.layer[0].flags>>13)&7u;
                sampler[d3d9::SAMP_MIPMAPLODBIAS]=source.layer[0].lod_bias;
                if(!run.plan.define_material(material,run.source_materials[material].texture,sampler))return original_after_first();
            }
            // The first/final original anchors own all emulated CPU globals.
            // Intermediate worlds produce only the constants this exact VS
            // consumes. Inverse failures were rejected before either anchor.
            for(std::size_t n=0;n<run.source_entries.size();++n){auto& item=run.source_entries[n];
                auto& e=entry(q.entries.at(order[item.position]));e.pass=1;
                if(!n){item.record.wvp=first_packet.records[0].wvp;item.record.light_direction=first_packet.records[0].light_direction;}
                else if(n+1u!=run.source_entries.size()){
                    if(item.same_world){item.record.wvp=run.source_entries[n-1u].record.wvp;item.record.light_direction=run.source_entries[n-1u].record.light_direction;}
                    else{
                        item.record.wvp=driving::pc_d3dx_matrix_transpose(driving::render_math::matrix_multiply(item.world,render_state::load(tf.view_projection)));
                        auto light=driving::render_math::vec3_transform_normal({f32(tf.light[0].direction[0]),f32(tf.light[0].direction[1]),f32(tf.light[0].direction[2])},item.inverse);
                        light=driving::render_math::vec3_normalize(light);item.record.light_direction={light[0],light[1],light[2],0.f};
                    }
                }
                if(n+1u==run.source_entries.size()){
                    // Intermediate changes refresh derived state even when
                    // the final world equals the first. A preceding long
                    // palette may have overwritten that inherited state.
                    const auto first_update=unsigned(std::memcmp(initial_world.data(),run.source_entries.front().world.data(),64)!=0);
                    if(reference_world_updates>first_update&&!std::memcmp(item.world.data(),run.source_entries.front().world.data(),64)){
                        render_state::store(tf.slot[6],item.world);world_411060(item.world);last[0]={tag,e.matrix};valid=0;
                    }else load(e);
                    extras(e,bank,0x2au);surface_anchor(e,bank,run.source_draws.back());
                    const auto* mirror=d.state_mirror();std::memcpy(item.record.wvp.data(),mirror->vs_constants[64].data(),64);
                    std::memcpy(item.record.light_direction.data(),mirror->vs_constants[37].data(),16);
                }
                for(u32 draw=item.first;draw<item.end;++draw){if(!draw)continue;const auto& source=run.source_draws[draw];auto record=item.record;record.material=source.material;
                    const PcSurfaceRange range{std::int32_t(source.draw.base_vertex),group.vertex_bytes/group.stride-source.draw.base_vertex,source.range.start,source.range.count};
                    if(!run.plan.append_proven(range,run.source_index,source.indices,record,source.compact))
                        throw std::logic_error("Preflighted surface source changed during a serial flush");
                }
            }
            last[0]=expected_last;if(reference_world_updates)valid=0;
            if(g_surface_batches_validate){object_constants_ensure(0xffu);surface_proof_check(*run.verification);}
            g_surface_batches_cpu_draws_saved+=run.source_draws.size()-2u;
            const unsigned first_update=unsigned(std::memcmp(initial_world.data(),run.source_entries.front().world.data(),64)!=0);
            const unsigned anchor_updates=first_update+unsigned(reference_world_updates>first_update);
            if(reference_world_updates>anchor_updates)g_surface_batches_cpu_worlds_saved+=reference_world_updates-anchor_updates;
            position=std::int32_t(run.source_entries.back().position);original_execution_started=true;if(!surface_disabled_dispatch_fast||surface_batch)surface_flush(true);return true;
        }catch(const std::bad_alloc&){
            // Ordinary draw exceptions must retain ordinary propagation. An
            // already emitted prefix cannot be retried from its first draw.
            if(original_execution_started){if(surface_batch)surface_batch->plan.clear();throw;}
            if(surface_batch)surface_batch->plan.clear();g.surface_batch_allocation_failed=true;surface_collection=false;return false;
        }
    }
    struct PreparedAnimation {u32 frame{};Vec4 blend{};};
    PreparedAnimation prepared_animation(u32 index){
        const auto& e=anim.table[index];float sample;
        if(std::int32_t(e.count)>0){const auto at=std::size_t(e.unknown)+std::size_t((e.base+anim.clock)%e.count);
            if(at>=g.animation_values.size())throw std::runtime_error("40ECC0: animation value outside morph_var.dat");sample=g.animation_values[at];}
        else sample=exe_f(0x619a34);
        PcAnimationBlendValue result;const auto key=bits(sample);const bool reuse=animation_cache_enabled&&PcAnimationBlendCache::finite(key);
        const auto environment=reuse?(unsigned(driving::pc_d3dx_cpu_profile())<<8)|render_cpu_math_key():0u;
        if(!(reuse&&animation_blends.find(key,environment,result))){const X value=X(sample);const auto whole=ftol(value);const auto fraction=value-fild_u(u32(whole));
            result={u32(whole),{st(X(1.f)-fraction),st(fraction),0.f,0.f}};if(reuse)animation_blends.remember(key,environment,result);}
        return {result.frame,result.constant};
    }
    template<class Load,class Extras>
    OR2_PREPARED_NOINLINE bool prepared_run(PcRenderQueue& q,const std::vector<u32>& order,std::int32_t& position,u32 tag,
            std::array<MatrixKey,64>& last,std::int32_t& valid,Load& load,Extras& extras,const PcRenderQueue::Dispatch& first_state){
        auto& controller=*c.prepared_recipes;auto& work=*controller.workspace;auto& reasons=work.reasons;
        using Reason=PcPreparedRecipeReason;using Scan=PcPreparedScanStop;
        ++reasons.attempts;
        struct Attempt {PcPreparedRecipeReasonBatch& reasons;bool recorded{};
            ~Attempt(){if(!recorded)++reasons.decisions[std::size_t(Reason::ExceptionalExit)];}} attempt{reasons};
        const auto decision=[&](Reason reason){++reasons.decisions[std::size_t(reason)];attempt.recorded=true;return false;};
        const auto fallback=[&](Reason reason,bool block){pc_prepared_recipe_note_fallback();work.blocked=work.blocked||block;return decision(reason);};
        if(u32(position)<work.refused_until)return decision(Reason::PreviouslyRefusedPrefix);
        if(work.blocked)return decision(Reason::AlreadyBlocked);
        if(controller.allocation_failed)return decision(Reason::AllocationLatched);
        if(controller.retire_requested)return decision(Reason::RetirementRequested);
        if(!tf.light_enabled[0])return decision(Reason::LightDisabled);
        if(tf.light[0].type!=3u)return decision(Reason::NonDirectionalLight);
        auto& first=entry(q.entries.at(order.at(std::size_t(position))));
        if(first.flags)return decision(Reason::EntryFlags);
        if(first.palette_count!=1)return decision(Reason::PaletteUnsupported);
        if(first.morph_target)return decision(Reason::MorphUnsupported);
        auto* bank=first_state.bank;if(!bank)return decision(Reason::MissingBank);
        if(first_state.flags!=0x2au)return decision(Reason::NodeFlagsUnsupported);
        const std::array<u32,5> colour_key{first.resource,first.object,first.colour_list,first.id_high,first.colour};
        for(unsigned n=0;n<work.rejected_colour_count;++n)if(work.rejected_colours[n]==colour_key)return decision(Reason::PreviouslyRejectedColourContext);
        const auto rejected_key=(std::uint64_t(first.resource)<<32)|first.object;
        for(unsigned i=0;i<work.rejected_count;++i)if(work.rejected_keys[i]==rejected_key)return decision(Reason::PreviouslyRejectedOwner);
        auto owner=std::shared_ptr<PcPreparedRecipeOwner>{};unsigned cache_slot=0;
        for(;cache_slot<controller.owners.size();++cache_slot){const auto& candidate=controller.owners[cache_slot];
            if(candidate&&candidate->resource==first.resource&&candidate->object==first.object){owner=candidate;break;}}
        if(!owner){
            if(c.bank(first.resource)!=bank)return fallback(Reason::BankIdentityChangedBeforePreparation,true);
            // Inspect this entry's actual first group, not all object nodes.
            // Repeated clearly unsupported sources cannot allocate a recipe.
            try{
                const auto object=pmt<PmtObject>(bank->system,first.object);
                if(object.unknown00==enhancements::ArcadeObjectLightingTag)return decision(Reason::StructuralUnsupported);
                const auto mesh=pmt<PmtMesh>(bank->system,first.mesh);
                if(mesh.primitives<=0||mesh.primitives>16)return decision(Reason::StructuralUnsupported);
                const auto primitive=pmt<PmtPrimitive>(bank->system,object.primitives+mesh.first_primitive*sizeof(PmtPrimitive));
                const auto group=pmt<PmtGroup>(bank->system,object.groups+primitive.group*sizeof(PmtGroup));
                if(group.frames!=4||group.stride!=36||group.unknown20!=0x152||group.unknown28!=2||!group.vertex_bytes||group.vertex_bytes%36||group.vertex_bytes/36>512||primitive.draws[1]<=0)
                    return decision(Reason::StructuralUnsupported);
            }catch(...){return fallback(Reason::PreparationException,true);}
            const auto negative_end=controller.rejected_owners.begin()+controller.rejected_owner_count;
            const auto negative=std::lower_bound(controller.rejected_owners.begin(),negative_end,rejected_key);
            if(negative!=negative_end&&*negative==rejected_key)return decision(Reason::PreviouslyRejectedOwner);
            unsigned free=0;for(;free<controller.owners.size()&&controller.owners[free];++free){}
            // A full owner cache declines new owners, not already cached ones.
            if(free==controller.owners.size())return fallback(Reason::ControllerOwnerCapacity,false);
            if(controller.rejected_owner_count==controller.rejected_owners.size()){
                if(u32(position)<work.preparation_start)return decision(Reason::PreparationDeferred);
                if(work.overflow_preparations==16){
                    if(!work.preparation_deferred){controller.preparation_resume=u32(position);work.preparation_deferred=true;}
                    return decision(Reason::PreparationMemoCapacity);
                }
                ++work.overflow_preparations;
            }
            try{owner=pc_prepare_original_recipe(controller.support,first.resource,first.object,*bank,c.shader_cache);}
            catch(const std::bad_alloc&){controller.allocation_failed=true;pc_prepared_recipe_note_preparation(false);return fallback(Reason::PreparationOutOfMemory,true);}
            catch(...){pc_prepared_recipe_note_preparation(false);return fallback(Reason::PreparationException,true);}
            if(!owner){pc_prepared_recipe_note_preparation(false);
                if(controller.rejected_owner_count<controller.rejected_owners.size()){
                    std::move_backward(negative,negative_end,negative_end+1);*negative=rejected_key;++controller.rejected_owner_count;
                }else if(work.rejected_count<work.rejected_keys.size())work.rejected_keys[work.rejected_count++]=rejected_key;
                return decision(Reason::PreparationUnsupported);}
            controller.owners[free]=owner;pc_prepared_recipe_note_preparation(true);
        }
        controller.owner=owner;
        if(!owner->registered()){controller.retire_requested=true;return fallback(Reason::UnregisteredOwner,true);}
        if(!owner->cpu){controller.retire_requested=true;return fallback(Reason::MissingCpuMetadata,true);}
        bool checked=false;for(unsigned i=0;i<work.checked_count;++i)checked|=work.checked_owners[i]==owner.get();
        if(!checked){const auto& cpu=*owner->cpu;pc_prepared_recipe_note_source_check(cpu.source.bytes());
            if(cpu.source.reacquire_and_match(c.bank)!=bank){controller.retire_requested=true;return fallback(Reason::SourceIdentityOrBytesChanged,true);}
            if(cpu.math_environment!=((unsigned(driving::pc_d3dx_cpu_profile())<<8)|render_cpu_math_key())){controller.retire_requested=true;return fallback(Reason::MathEnvironmentChanged,true);}
            if(!pc_prepared_recipe_redirects_match(*owner)){controller.retire_requested=true;return fallback(Reason::TextureRedirectChanged,true);}
            if(work.checked_count==work.checked_owners.size())return fallback(Reason::SourceProofCapacity,true);work.checked_owners[work.checked_count++]=owner.get();}
        const auto& cpu=*owner->cpu;
        try{for(const auto& mesh:cpu.meshes)for(unsigned k=0;k<owner->meshes[&mesh-cpu.meshes.data()].material_count;++k){u32 alternate=0;
            if(first.colour_list&&c.colour_alt&&colour_alternative(first.colour_list,mesh.materials[k].layer[0].texture|first.id_high,first.colour,alternate)&&alternate!=None){
                if(work.rejected_colour_count<work.rejected_colours.size())work.rejected_colours[work.rejected_colour_count++]=colour_key;
                return fallback(Reason::PositiveColourAlternative,false);}}}
        catch(...){return fallback(Reason::ColourProviderException,true);}
        // Ordinary rendering may clear inherited eye/fixed-mode state on this
        // entry. Decline before a long scan, and let the next entry try again.
        if(std::any_of(std::begin(tf.texture_matrix_eye),std::end(tf.texture_matrix_eye),[](u32 value){return value!=0;}))return fallback(Reason::TextureMatrixEye,false);
        if(first.node<owner->nodes_at||(first.node-owner->nodes_at)%sizeof(PmtNode))return decision(Reason::InvalidFirstNodeOffset);
        const auto first_node=(first.node-owner->nodes_at)/sizeof(PmtNode);
        if(first_node>=owner->nodes.size()||!owner->nodes[first_node].valid)return decision(Reason::InvalidFirstNodeId);
        if(cpu.meshes[owner->nodes[first_node].mesh].at!=first.mesh)return decision(Reason::FirstMeshMismatch);
        auto input=prospective_shape::capture(px,mc,anim,g.pixel_variant,g.shader().pixel_shader,d.state_mirror()->pixel_shader,restore_light_range);
        const auto predict_anchor=[&](u32 id,bool last_anchor){const auto& node=owner->nodes[id];
            const auto& mesh=owner->meshes[node.mesh];const auto& source=cpu.meshes[node.mesh];const auto& draw=mesh.draws[last_anchor?mesh.draw_count-1:0];
            const auto& material=source.materials[draw.material];const auto& shader=source.shader;
            prospective_shape::Preconditions pre;pre.source=true;pre.object_key=g.object_keys.find((std::uint64_t(first.resource)<<32)|first.object)!=g.object_keys.end();
            const auto size=g.declaration_sizes.find(shader.declaration);pre.vertex_warm=size!=g.declaration_sizes.end()&&size->second==36u;
            pre.shape_fast=g_render_cpu_shape_fast;pre.layers_fast=g_render_cpu_layers_fast;pre.ordered=g_ordered_material_programs||g_ordered_material_validate;
            pre.glow=enhancements::glow_exposure_on();pre.xbox=enhancements::tweak_on(enhancements::Tweak::XboxLighting);pre.ps14=g.pixel_shader_14();
            pre.namespace_cookie=controller.support.namespace_cookie;pre.observed_namespace=owner->namespace_cookie;
            const auto mode=exe_u(0x61e750+((material.layer[0].flags>>21)&31u)*4u);++reasons.predictions;
            const auto prediction=prospective_shape::predict(input,shader,material,first.id_high,mode,pre,g.pixel_shapes,
                [&](u32 pixel)noexcept{return pc_prepared_recipe_cached_family(c.shader_cache,&g,shader.vertex_shader,pixel,shader.declaration);});
            auto& counts=last_anchor?reasons.final_prediction:reasons.first_prediction;++counts[std::size_t(prediction.reason)];return prediction;
        };
        const auto first_prediction=predict_anchor(first_node,false);
        if(first_prediction.certificate!=prospective_shape::Certificate::Complete)return fallback(Reason::FirstPredictionUnknown,false);
        input=first_prediction.after;
        work.count=0;unsigned draws=0;Scan scan_stop=Scan::QueueEnd;
        for(auto next=position;next<std::int32_t(q.count)&&work.count<work.ids.size();++next){
            ++reasons.scanned_nodes;
            if(std::size_t(next)>=order.size()||order[std::size_t(next)]>=q.entries.size()){scan_stop=Scan::OrderBounds;break;}
            auto& e=entry(q.entries[order[std::size_t(next)]]);
            if(e.resource!=first.resource||e.object!=first.object){scan_stop=Scan::ForeignResourceOrObject;break;}
            if(e.flags){scan_stop=Scan::EntryFlags;break;}
            if(e.palette_count!=1||e.morph_target){scan_stop=Scan::PaletteOrMorph;break;}
            if(e.colour_list!=first.colour_list||e.id_high!=first.id_high||e.colour!=first.colour){scan_stop=Scan::DifferentColourContext;break;}
            if(e.node<owner->nodes_at||(e.node-owner->nodes_at)%sizeof(PmtNode)){scan_stop=Scan::NodeOffset;break;}const auto id=(e.node-owner->nodes_at)/sizeof(PmtNode);
            if(id>=owner->nodes.size()||!owner->nodes[id].valid){scan_stop=Scan::NodeId;break;}
            if(cpu.meshes[owner->nodes[id].mesh].at!=e.mesh){scan_stop=Scan::MeshMismatch;break;}
            if(e.matrix>=q.matrices.size()){scan_stop=Scan::MatrixIndex;break;}
            const auto world=matrix_of(q,{tag,e.matrix});if(std::memcmp(world.data(),cpu.nodes[id].world.data(),64)){scan_stop=Scan::WorldMismatch;break;}
            work.ids[work.count]=id;work.positions[work.count++]=u32(next);draws+=owner->meshes[owner->nodes[id].mesh].draw_count;
        }
        if(work.count==work.ids.size()&&u32(position)+work.count<q.count)scan_stop=Scan::MaximumNodes;
        ++reasons.scan_stops[std::size_t(scan_stop)];
        if(!work.count||draws<4)return decision(Reason::RunTooShort);
        const auto final_prediction=predict_anchor(work.ids[work.count-1],true);
        if(final_prediction.certificate!=prospective_shape::Certificate::Complete){
            // Do not rescan the same refused prefix at each following entry.
            work.refused_until=work.positions[work.count-1]+1;return fallback(Reason::FinalPredictionUnknown,false);}
        unsigned phases=0;for(unsigned n=0;n<work.count;++n)phases|=1u<<pc_prepared_animation_group(owner->nodes[work.ids[n]].animation);
        try{for(unsigned phase=0;phase<4;++phase)if((phases&(1u<<phase))&&!(work.blend_mask&(1u<<phase))){
            ++reasons.phase_samples;const auto sample=prepared_animation(16+phase*2);work.blends[phase]={sample.blend,sample.frame%4,(sample.frame+1)%4};work.blend_mask|=1u<<phase;}}
        catch(...){return fallback(Reason::AnimationSampleException,true);}
        auto* transport=controller.support.transport;PcPreparedRecipeToken reservation;
        if(!transport->reserve_prepared(owner,work.count,reservation))return fallback(Reason::TransportReservationRefused,true);
        struct Cancel {PcPreparedRecipeTransport* transport;PcPreparedRecipeToken token;~Cancel(){transport->cancel_prepared(token);}} cancel{transport,reservation};
        auto expected_last=last[0];auto expected_world=matrix_of(q,expected_last);const auto initial_world=expected_world;unsigned updates=0;
        for(unsigned n=0;n<work.count;++n){const auto& e=entry(q.entries[order[work.positions[n]]]);const auto& world=cpu.nodes[work.ids[n]].world;const MatrixKey key{tag,e.matrix};
            if(!(expected_last==key)&&std::memcmp(expected_world.data(),world.data(),64)){expected_last=key;expected_world=world;++updates;}}
        auto anchor=[&](DrawEntry& e,unsigned id,unsigned draw_index){const auto& node=owner->nodes[id];const auto& mesh=owner->meshes[node.mesh];const auto& source=cpu.meshes[node.mesh];const auto& draw=mesh.draws[draw_index];
            const auto frame=anim.frame%4;ds.stream(0,mesh.buffers[frame],0,mesh.stride);ds.stream(1,mesh.buffers[(frame+1)%4],0,mesh.stride);
            shader_410680(source.shader,false);ds.indices(mesh.index_buffer);if(material_program)material_program->active=false;
            material_408c80(e,*bank,source.material_offsets[draw.material]);};
        auto& first_entry=entry(q.entries[order[work.positions[0]]]);const auto first_id=work.ids[0];
        first_entry.pass=1;load(first_entry);extras(first_entry,*bank,0x2au);anchor(first_entry,first_id,0);
        for(unsigned n=0;n<work.count;++n){const auto id=work.ids[n];const auto& matrices=cpu.nodes[id];auto& uniform=work.uniforms[n];
            entry(q.entries[order[work.positions[n]]]).pass=1;
            if(!n){std::memcpy(uniform.wvp.data(),d.state_mirror()->vs_constants[64].data(),64);std::memcpy(uniform.light.data(),d.state_mirror()->vs_constants[37].data(),16);}
            else if(n+1!=work.count&&!std::memcmp(matrices.world.data(),cpu.nodes[work.ids[n-1]].world.data(),64))uniform=work.uniforms[n-1];
            else if(n+1!=work.count){uniform.wvp=driving::pc_d3dx_matrix_transpose(driving::render_math::matrix_multiply(matrices.world,render_state::load(tf.view_projection)));
                auto light=driving::render_math::vec3_transform_normal({f32(tf.light[0].direction[0]),f32(tf.light[0].direction[1]),f32(tf.light[0].direction[2])},matrices.inverse);
                light=driving::render_math::vec3_normalize(light);uniform.light={light[0],light[1],light[2],0.f};}
            if(n+1==work.count){auto& e=entry(q.entries[order[work.positions[n]]]);const auto first_update=unsigned(std::memcmp(initial_world.data(),cpu.nodes[first_id].world.data(),64)!=0);
                if(updates>first_update&&!std::memcmp(matrices.world.data(),cpu.nodes[first_id].world.data(),64)){render_state::store(tf.slot[6],matrices.world);world_411060(matrices.world);last[0]={tag,e.matrix};valid=0;}else load(e);
                extras(e,*bank,0x2au);anchor(e,id,owner->meshes[owner->nodes[id].mesh].draw_count-1);
                std::memcpy(uniform.wvp.data(),d.state_mirror()->vs_constants[64].data(),64);std::memcpy(uniform.light.data(),d.state_mirror()->vs_constants[37].data(),16);}
        }
        last[0]=expected_last;if(updates)valid=0;
        const PcPreparedRecipeFrameView view{work.ids.data(),work.uniforms.data(),work.blends.data(),work.count};
        if(!transport->commit_prepared(reservation,view)){
            transport->cancel_prepared(reservation);pc_prepared_recipe_note_fallback();++reasons.decisions[std::size_t(Reason::CommitRefused)];attempt.recorded=true;
            (void)pc_replay_prepared_recipe_view(d,*owner,view,[](std::exception_ptr error){std::rethrow_exception(error);});
        }
        if(!attempt.recorded){++reasons.decisions[std::size_t(Reason::Accepted)];attempt.recorded=true;}
        position=std::int32_t(work.positions[work.count-1]);return true;
    }
    bool direct_scene_context()const{
        if(!c.persistent_course_allowed||!c.material_programs_safe||!c.surface_buffers_safe||c.goal_trace||census_enabled||
           render_worker_running()||enhancements::fsr_capture_active()||g_surface_batches||g_ordered_material_programs||
           g_ordered_material_validate||g_static_material_control||g_prepared_original_recipes||g_object_constants_lazy||
           g_render_cpu_layers_fast||g_native_course_submission||pc_perf_enabled()||runtime_attribution_enabled()||cpu_attribution::active()||
           scenery_occlusion::allowed.load(std::memory_order_relaxed)||!gameplay_diag::surface_batch_diagnostics_allowed()||
           (DevSwitches&&std::getenv("OR2_PMT_SKIP")))return false;
        return d.state_mirror()!=nullptr;
    }
    bool direct_pass_context()const{
        using Reason=native_pass_diagnostics::Event;
        const auto blocked=[](Reason reason){native_pass_diagnostics::note(reason);return false;};
        const bool traversal=render_worker_thread()&&c.native_pass_traversal_active&&
            c.native_pass_traversal_frame.authorizes(&g);
        if(!c.persistent_course_allowed&&!traversal)return blocked(Reason::ContextSerial);
        if(!c.material_programs_safe&&!traversal)return blocked(Reason::ContextProvider);
        if(!c.surface_buffers_safe&&!traversal)return blocked(Reason::ContextGeometry);
        if(c.goal_trace)return blocked(Reason::ContextGoalTrace);
        if(census_enabled)return blocked(Reason::ContextCensus);
        if(render_worker_running()&&!traversal)return blocked(Reason::ContextWorker);
        if(enhancements::fsr_capture_active())return blocked(Reason::ContextFsr);
        if(g_surface_batches)return blocked(Reason::ContextSurfaceBatch);
        if(g_ordered_material_programs)return blocked(Reason::ContextOrdered);
        if(g_ordered_material_validate)return blocked(Reason::ContextOrderedValidation);
        if(g_static_material_control)return blocked(Reason::ContextStaticMaterial);
        if(g_prepared_original_recipes)return blocked(Reason::ContextRecipes);
        if(g_object_constants_lazy)return blocked(Reason::ContextLazyConstants);
        if(g_native_course_submission)return blocked(Reason::ContextNativeCourse);
        if(pc_perf_enabled())return blocked(Reason::ContextPerf);
        if(runtime_attribution_enabled())return blocked(Reason::ContextRuntimeAttribution);
        if(cpu_attribution::active())return blocked(Reason::ContextCpuAttribution);
        if(scenery_occlusion::allowed.load(std::memory_order_relaxed))return blocked(Reason::ContextOcclusion);
        if(!gameplay_diag::surface_batch_diagnostics_allowed())return blocked(Reason::ContextIsolation);
        if(DevSwitches&&std::getenv("OR2_PMT_SKIP"))return blocked(Reason::ContextPmtSkip);
        if(!d.state_mirror())return blocked(Reason::ContextMirror);
        return true;
    }
    bool direct_scene_seed_allowed()const{
        if(px.mode||((mc.material_flags>>19)&15u)||px.dirty>1u||px.texture[0].bound>1u||px.texture[1].bound>1u||px.texture[2].bound>1u||
           px.texture[3].bound||px.stage[3].colour_count||g.arcade_cube_sampler_active||cube_sky_fog_disabled||
           ((g.sampler_filters_dirty|g.authored_sampler_mask)&~7u))return false;
        const auto& tail=px.stage[3];
        return !tail.alpha_count||(tail.alpha_count==1u&&tail.entry[0].alpha_op==0x1c301010u&&tail.entry[0].alpha_arg==0xc0u);
    }
    void apply_native_pass_terminal(PcNativePassProducer& work,PcPassMaterialTerminalUse use){
        native_pass_api::Terminal terminal;
        if(!work.finish(terminal))throw std::runtime_error("Accepted native pass could not finish");
        if(!pc_pass_restore_tail_program(g.pixel_for_render(),terminal.pixel_context,terminal.pass_alpha_mode4))
            throw std::logic_error("Accepted native pass tail precondition failed");
        const auto& history=terminal.history;
        if(work.world_changed()){
            render_state::store(tf.slot[6],history.world);render_state::store(tf.inverse_world,history.inverse_world);
            render_state::store(tf.world_view,history.world_view);
            render_state::store(tf.world_view_projection,driving::pc_d3dx_matrix_transpose(history.clip_transform));
            vsc(64u,history.clip_transform.data(),4u);vsc(17u,history.eye_object.data(),1u);
            unsigned mask=0u;
            for(unsigned k=0;k<5u;++k)if(work.inputs().lights[k].enabled){
                if(work.inputs().lights[k].type!=1u)mask|=1u<<k;
                if(work.inputs().lights[k].type!=3u)mask|=1u<<(k+2u);
            }
            for(unsigned k=0;k<7u;++k)if(mask&(1u<<k))vsc(37u+k,history.light_vectors[k].data(),1u);
        }
        for(unsigned k=0;k<3u;++k){
            if(terminal.palette.source_write_mask&(1u<<k))render_state::store(tf.slot[7u+k],terminal.palette.source[k]);
            if(terminal.palette.object_relative_write_mask&(1u<<k))vsc(84u+4u*k,terminal.palette.object_relative[k].data(),4u);
        }
        if(work.geometry.animation_written){anim.frame=history.animation.frame;vsc(7u,history.animation.blend.data(),1u);}
        if(!pc_pass_apply_material_terminal(g,ds,history,terminal.material,terminal.colours,terminal.handover,
                work.inputs(),restore_light_range,arcade_combiner,diffuse_alpha_override,use))
            throw std::logic_error("Accepted native pass terminal precondition failed");
        if(work.geometry.program_written){ds.vertex_shader(terminal.geometry.vertex_shader);ds.declaration(terminal.geometry.declaration);}
        if(use==PcPassMaterialTerminalUse::LegacyConsumer){
            if(work.geometry.stream0_written)ds.stream(0u,terminal.geometry.streams[0],0u,terminal.geometry.strides[0]);
            if(work.geometry.stream1_written)ds.stream(1u,terminal.geometry.streams[1],0u,terminal.geometry.strides[1]);
            if(work.geometry.program_written)ds.indices(terminal.geometry.indices);
        }
        // These are local implementation caches, not source history. A future
        // original consumer must not reuse a row/layer interpretation omitted
        // by the complete native pass.
        last_material_colours_valid=false;last_material_layers_valid=false;
    }
    void flush(PcRenderQueue& q,const std::vector<u32>& order){
        const std::int32_t count=std::int32_t(q.count);
        if(count<=0)return;
#if OR2_GAMEPLAY_DIAGNOSTICS
        const FlushCpuContext flush_cpu_context;
#endif
        OR2_PERF_ZONE("405890 flush");
        if(order.size()<std::size_t(count))throw std::out_of_range("405890 pointer array");
        const u32 tag=c.queue_tag?c.queue_tag:1u;
        if(g_render_prepared_fast){
            q.dispatch.resize(count);
            if(!++q.dispatch_revision){for(auto& item:q.dispatch)item.revision=0;q.dispatch_revision=1;}
        }
        std::array<MatrixKey,64> last{};
        std::int32_t valid=0;
        begin_408af0();
        defer_object_constants=g_object_constants_lazy&&c.material_programs_safe&&c.shader_cache&&!c.goal_trace&&!render_worker_running();
        if(defer_object_constants)object_constants_plan();
        auto load_matrices=[&](const DrawEntry& e){
            OR2_PERF_ZONE("405890 matrices");
            // Long retail palettes can overwrite derived TransformState words.
            // Preserve the eager order before taking that compatibility path.
            if(e.palette_count>4u){object_constants_ensure(0xffu);defer_object_constants=false;}
            const MatrixKey world{tag,e.matrix};
            if(!(last[0]==world)){
                const auto a=matrix_of(q,last[0]),b=matrix_of(q,world);
                // The native queue may have left an identical world slot with the preceding view's constants.
                if(g.typed_world_pending||std::memcmp(a.data(),b.data(),64)!=0){
                    render_state::store(tf.slot[6],b);world_411060(b);last[0]=world;valid=0;
                }
            }
            const std::int32_t n=std::int32_t(e.palette_count);
            // Unbounded retail palette writes can reach derived state. Keep
            // the original path whenever a long palette may have changed it.
            if(n>4){last_material_colours_valid=false;last_material_layers_valid=false;}
            for(std::int32_t k=1;k<n;++k){
                const MatrixKey key{tag,e.matrix+u32(k)};
                if(k>=64)throw std::out_of_range("405890 palette");
                if(valid>=k){
                    if(last[std::size_t(k)]==key)continue;
                    const auto a=matrix_of(q,last[std::size_t(k)]),b=matrix_of(q,key);
                    if(std::memcmp(a.data(),b.data(),64)==0)continue;
                }else valid=k;
                const auto b=matrix_of(q,key);
                // Slots 7.. without a bound: a long palette runs on over the
                // derived matrices 95DAE0.. as on the PC.
                const std::size_t word=std::size_t(7+k-1)*16u;
                if(word+16u>sizeof(render_state::TransformState)/4u)throw std::out_of_range("PC renderer global outside the modelled ranges");
                std::memcpy(reinterpret_cast<u32*>(&tf)+word,b.data(),64);
                if(k+6<=9)palette_4111c0(b,u32(k+6));
                last[std::size_t(k)]=key;
            }
        };
        // Node flags (+00) and texture animation (+18) of the entry's node.
        auto extras=[&](const DrawEntry& e,const PcPmtResources& bank,u32 flags){
            if(e.morph_target){
                const float a=f32(e.morph_weight);
                const Vec4 v{a,st(X(1.0f)-a),0.f,0.f};vsc(7,v.data(),1);
            }else if(flags&0x20u)animation_40ecc0(pmt_u32(bank.system,e.node+0x18));
        };
        u32 last_bank_id=~0u;PcPmtResources* last_bank=nullptr;
        auto bank_of=[&](const DrawEntry& e)->PcPmtResources&{
            if(g_render_prepared_fast&&last_bank&&last_bank_id==e.resource)return *last_bank;
            auto* bank=c.bank(e.resource);if(!bank)throw std::runtime_error("405890 entry bank not loaded");
            last_bank_id=e.resource;last_bank=bank;
            return *bank;
        };
        auto dispatch=[&](u32 position,DrawEntry& e)->PcRenderQueue::Dispatch{
            if(g_render_prepared_fast){
                auto& cached=q.dispatch[position];
                if(cached.revision!=q.dispatch_revision){
                    auto& bank=bank_of(e);cached={&bank,pmt_u32(bank.system,e.node),q.dispatch_revision};
                }else ++g_render_prepared_dispatch_hits;
                return cached;
            }
            auto& bank=bank_of(e);return {&bank,pmt_u32(bank.system,e.node),0};
        };
        PcNativePassProducer* pass_work=nullptr;native_pass_api::PassTransport* pass_transport=nullptr;
        native_pass_diagnostics::note(native_pass_diagnostics::Event::RouteSeen);
        if(g_native_scene_submission){
            native_pass_diagnostics::note(native_pass_diagnostics::Event::RouteAttempt);
            if(auto* transport=d.native_course_transport())pass_transport=transport->native_pass_transport();
            if(!pass_transport)native_pass_diagnostics::note(native_pass_diagnostics::Event::RouteMissingTransport);
            if(pass_transport&&direct_pass_context())try{
                if(!g.native_pass_scratch)g.native_pass_scratch=std::make_shared<PcNativePassProducer>();
                pass_work=g.native_pass_scratch.get();
                native_pass_diagnostics::note(native_pass_diagnostics::Event::RouteReady);
            }catch(const std::bad_alloc&){native_pass_diagnostics::note(native_pass_diagnostics::Event::RouteAllocation);}
        }else native_pass_diagnostics::note(native_pass_diagnostics::Event::RouteDisabled);
        // A pass endpoint refusal means complete original replay;
        // it cannot silently fall into old per-object native islands.
        if(g_native_scene_submission&&!pass_transport){
            auto& stats=pc_native_scene_stats();++stats.queue_requests;
            auto* transport=d.native_course_transport();
            if(!transport||!transport->scene_capabilities())++stats.transport_unavailable;
            else if(!direct_scene_context())++stats.context_refusals;
            else try{
                if(!g.native_scene_scratch)g.native_scene_scratch=std::make_shared<PcNativeSceneQueue>();
                g.native_scene_scratch->begin_queue(*transport,u32(count));g.native_scene_scratch->set_overrides(c,q.undo);scene_work=g.native_scene_scratch.get();++stats.queue_eligible;
            }catch(const std::bad_alloc&){++stats.context_refusals;}
        }
        const auto replay_scene=[&](const DrawEntry& e,u32 flags){
            auto& bank=bank_of(e);load_matrices(e);extras(e,bank,flags);draw_404700(e,bank,flags);
        };
        const auto consume_scene=[&]{
            if(!scene_work)return;
            const bool advanced=scene_work->continuation.active&&!scene_work->continuation.entries.empty();
            scene_work->consume(c,ds,restore_light_range,arcade_combiner,diffuse_alpha_override);
            if(advanced){last[0]={scene_work->last_matrix_tag,scene_work->last_matrix_index};valid=0;}
        };
        const auto scene_boundary=[&]{if(scene_work){scene_work->flush_batch(replay_scene,consume_scene);consume_scene();}};
        const auto scene_entry=[&](const DrawEntry& e,PcPmtResources& bank,u32 flags){
            if(!scene_work)return false;
            if((scene_work->inputs_ready||direct_scene_seed_allowed())&&e.matrix<q.matrices.size()){
                M world;std::memcpy(world.data(),q.matrices[e.matrix].data(),64);
                if(scene_work->submit(c,bank,e,flags,world,tag,replay_scene,consume_scene))return true;
            }
            scene_boundary();return false;
        };
        // Diagnostic material ordering within static, same-object/matrix runs.
        // Alpha, animation, palette/morph, near-body and mirrored exceptions
        // retain their order. Coplanar opaque surfaces still require image A/B.
        auto& opaque_order=q.opaque_trial_order;opaque_order.clear();
        if(g_render_opaque_sort&&!gameplay_diag::wireframe_all()&&g.pass(0).z_write&&!g.pass(0).alpha_blend){
            auto& keys=q.opaque_trial_keys;keys.resize(count);opaque_order.resize(count);
            auto& eligible=q.opaque_trial_eligible;eligible.assign(count,0);
            for(u32 p=0;p<u32(count);++p){
                const auto position=u32(count)-1u-p;opaque_order[p]=position;
                auto& e=entry(q.entries.at(order[position]));auto state=dispatch(position,e);
                if(!(state.flags&1u)||(state.flags&0xa20u)||e.flags||e.palette_count!=1u||e.morph_target||e.colour_list)continue;
                const auto& sys=state.bank->system;const auto obj=pmt<PmtObject>(sys,e.object);
                const auto mesh=pmt<PmtMesh>(sys,e.mesh);if(mesh.primitives<=0)continue;
                const auto prim=pmt<PmtPrimitive>(sys,obj.primitives+mesh.first_primitive*sizeof(PmtPrimitive));if(prim.draws[0]<=0)continue;
                const auto dr=pmt<PmtDraw>(sys,obj.draws+prim.first_draw[0]*sizeof(PmtDraw));
                const auto material=pmt<PmtMaterial>(sys,obj.materials+dr.material*sizeof(PmtMaterial));
                if((material.flags&8u)||((material.flags>>19)&15u))continue;
                keys[position]=(std::uint64_t(dr.material)<<32)|prim.group;eligible[position]=1;
            }
            auto same_group=[&](u32 a,u32 b){
                const auto& x=entry(q.entries[order[a]]);const auto& y=entry(q.entries[order[b]]);
                return eligible[b]&&x.resource==y.resource&&x.object==y.object&&
                    std::memcmp(q.matrices.at(x.matrix).data(),q.matrices.at(y.matrix).data(),64)==0;
            };
            for(std::size_t first=0;first<opaque_order.size();){
                if(!eligible[opaque_order[first]]){++first;continue;}
                auto end=first+1;while(end<opaque_order.size()&&same_group(opaque_order[first],opaque_order[end]))++end;
                std::stable_sort(opaque_order.begin()+first,opaque_order.begin()+end,[&](u32 a,u32 b){return keys[a]<keys[b];});first=end;
            }
            for(u32 i=0;i<u32(count);++i)if(opaque_order[i]!=u32(count)-1u-i){
                if constexpr(DevSwitches)if(!g_render_opaque_reordered)std::fprintf(stderr,"[render CPU] opaque order active\n");
                ++g_render_opaque_reordered;
            }
        }
        std::array<bool,2> pass_dirty_delta{};
        const auto pass_begin=[&](unsigned index){
            if(!pass_work)return pass_404600(index);
            const auto& before=px.stage[4];
            const std::array<u32,4> old{before.entry[0].alpha_op,before.entry[0].alpha_arg,before.alpha_count,px.alpha_mode[4]};
            const bool enabled=pass_404600(index);const auto& after=px.stage[4];
            const std::array<u32,4> now{after.entry[0].alpha_op,after.entry[0].alpha_arg,after.alpha_count,px.alpha_mode[4]};
            pass_dirty_delta[index]=old!=now;return enabled;
        };
        const auto complete_pass=[&](unsigned index){
            return pass_work&&pass_work->prepare(c,q,order,opaque_order,index,restore_light_range,diffuse_alpha_override,
                *pass_transport,unsigned(std::max(valid,0)),pass_dirty_delta[index],dispatch)&&pass_work->commit(q);
        };
        const auto handback=[&](PcPassMaterialTerminalUse use){
            if(!pass_work||!pass_work->active())return;
            apply_native_pass_terminal(*pass_work,use);
            if(pass_work->world_changed()&&pass_work->last_world_matrix_valid())last[0]={tag,pass_work->last_world_matrix()};
            valid=0;
        };
        if(pass_begin(0)){
            if(!complete_pass(0))for(std::int32_t i=count-1;i>=0;--i){
                const auto position=opaque_order.empty()?u32(i):opaque_order[u32(count-1-i)];
                auto& e=entry(q.entries.at(order[position]));
                const auto state=dispatch(position,e);auto& bank=*state.bank;const auto flags=state.flags;
#if OR2_GAMEPLAY_DIAGNOSTICS
                const EntryCpuContext entry_cpu_context(e,bank,0);
                OR2_PERF_ZONE("405890 opaque entry");
#endif
                if(!(flags&1u))continue;
                e.pass=0;
                if(scene_work&&scene_entry(e,bank,flags))continue;
                (void)native_begin(e,bank,flags);
                load_matrices(e);
                extras(e,bank,flags);
                draw_404700(e,bank,flags);
            }
        }
        scene_boundary();
        native_flush();
        if(pass_begin(1)){
            static const bool force_405cf0=std::getenv("OR2_FORCE_405CF0")!=nullptr;
            const bool accepted=!force_405cf0&&complete_pass(1);
            if(!accepted){
                if(pass_work&&pass_work->active()){
                    handback(PcPassMaterialTerminalUse::LegacyConsumer);
                    // The terminal can restore old alpha write/reference state.
                    // Reapply the already-selected alpha raster/source prologue
                    // before replaying its complete original sequence.
                    (void)pass_begin(1);
                }
            for(std::int32_t i=0;i<count;++i){
                if(!force_405cf0&&(!surface_disabled_dispatch_fast||(surface_collection&&g_surface_batches_cpu_fast))&&
                   surface_run(q,order,i,tag,last,valid,load_matrices,extras,dispatch))continue;
                auto& e=entry(q.entries.at(order[std::size_t(i)]));
                const auto state=dispatch(u32(i),e);auto& bank=*state.bank;const auto flags=state.flags;
                if(prepared_enabled&&!force_405cf0&&flags==0x2au){
                    auto& work=*c.prepared_recipes->workspace;
                    if(work.blocked){++work.reasons.attempts;++work.reasons.decisions[std::size_t(PcPreparedRecipeReason::AlreadyBlocked)];}
                    else if(prepared_run(q,order,i,tag,last,valid,load_matrices,extras,state))continue;
                }
#if OR2_GAMEPLAY_DIAGNOSTICS
                const EntryCpuContext entry_cpu_context(e,bank,1);
                OR2_PERF_ZONE("405890 alpha entry");
#endif
                if(!(flags&2u))continue;
                e.pass=1;
                if((flags&0x200u)||force_405cf0){scene_boundary();native_flush();load_matrices(e);draw_405cf0(e,bank,flags);continue;}
                if(scene_work&&scene_entry(e,bank,flags))continue;
                (void)native_begin(e,bank,flags);
                load_matrices(e);   // the per-primitive path
                extras(e,bank,flags);
                draw_404700(e,bank,flags);
            }
        }
        } // complete original alpha replay
        handback(PcPassMaterialTerminalUse::QueueCleanup);
        scene_boundary();
        native_flush();
        if(!surface_disabled_dispatch_fast||surface_batch)surface_flush();
        object_constants_ensure(0xffu);defer_object_constants=false;
        end_408bb0();
        ds.indices(0);
        ds.stream(0,0,0,0);
        ds.stream(1,0,0,0);
    }
};
}
PcRenderGlobals::PcRenderGlobals(){
    const std::pair<std::uint32_t,std::uint32_t> spans[]={
        {0x897d30,0x30},{0x89a4f8,0x60},{0x8a89f0,0x10},{0x89b5b4,0x794},{0x89bdb4,0x3038},{0x8a8a00,0x25c},
        {0x95aee8,0x28},{0x95bf40,0x118},{0x95d860,0x6a4},{0x740c98,0x8},
        // 404250 words (the 8999A0 depth lives in PcRenderContext): 8999A4..8999AC,
        // 860D28..860EBC (zeroed; 860EB8 current list), 893D20, shadow targets 95AFC4..95AFCC.
        {0x8999a4,0xc},{0x860d28,0x198},{0x893d20,0x4},{0x95afc4,0xc},
        // glare (pc_glare.cpp): 8A8C5C..8A8C70, the 8606F0 shadow words, the
        // 406A70 viewport 860EBC..860ED3, the composite quad 744990.
        {0x8a8c5c,0x18},{0x8606f0,0x638},{0x860ec0,0x14},{0x744990,0xd0}};
    for(const auto& [base,size]:spans)ranges.push_back({base,size,std::vector<std::uint32_t>(size/4,0)});
    build_table();
    w(0x740c98)=pc_shader_data_u32(0x740c98); // static .data screen y scale (40CBC0's sun projection divides by it)
    w(0x740c9c)=pc_shader_data_u32(0x740c9c); // static .data flag (never written by code)
}
void PcRenderGlobals::build_table(){
    table_.clear();if(ranges.empty()||ranges.size()>=0xffu)return;
    std::uint32_t lo=0xffffffffu,hi=0;
    for(const auto& r:ranges){lo=std::min(lo,r.base&~3u);hi=std::max(hi,r.base+r.size);}
    table_base_=lo;table_.assign((hi-lo+3u)/4u,0xffu);
    // Later ranges do not overlap earlier ones; the first match wins like the search.
    for(std::size_t k=ranges.size();k-->0;){const auto& r=ranges[k];
        for(std::uint32_t a=r.base;a<r.base+r.size;a+=4u)if(!(a&3u))table_[(a-lo)>>2]=std::uint8_t(k);}
}
void PcRenderGlobals::defer_pixel_block(unsigned index,const render_state::PixelPipeline& pipeline,bool skip_final){
    pixel_block_constants_=PcPixelShapeCache::constants(pipeline,skip_final);pixel_block_slot_=index;pixel_block_deferred_=true;
}
void PcRenderGlobals::materialize_pixel_block(){
    render_worker_fence(); // Join the writer before reading its deferred flag.
    if(!pixel_block_deferred_)return;
    pixel_block_deferred_=false;
    auto& pipeline=*reinterpret_cast<render_state::PixelPipeline*>(ranges[RangePixel].words.data());
    PcPixelShapeCache::materialize(pipeline.block,pixel_shapes.entry(pixel_block_slot_),pixel_block_constants_);
#if OR2_GAMEPLAY_DIAGNOSTICS
    if(gameplay_diag::work_counters.load(std::memory_order_relaxed))
        g_pixel_view_materializations.fetch_add(1,std::memory_order_relaxed);
#endif
}
std::uint32_t& PcRenderGlobals::w_search(std::uint32_t a){
    if(a&3u)throw std::invalid_argument("unaligned PC renderer global");
    for(std::size_t k=0;k<ranges.size();++k){auto& r=ranges[k];if(a>=r.base&&a-r.base<r.size){last_range=k;return r.words[(a-r.base)/4];}}
    throw std::out_of_range("PC renderer global outside the modelled ranges");
}
float PcRenderGlobals::f(std::uint32_t a){float v;const auto u=w(a);std::memcpy(&v,&u,4);return v;}
void PcRenderGlobals::putf(std::uint32_t a,float v){std::uint32_t u;std::memcpy(&u,&v,4);w(a)=u;}
std::uint8_t PcRenderGlobals::byte(std::uint32_t a){return std::uint8_t(w(a&~3u)>>((a&3u)*8));}
void PcRenderGlobals::put_byte(std::uint32_t a,std::uint8_t v){
    auto& x=w(a&~3u);const auto sh=(a&3u)*8;x=(x&~(0xffu<<sh))|(std::uint32_t(v)<<sh);}
std::uint32_t PcRenderGlobals::object_key(std::uint32_t resource,std::uint32_t offset){
    const auto k=(std::uint64_t(resource)<<32)|offset;
    if(k==object_key_last)return object_key_last_id;
    const auto it=object_keys.find(k);
    const auto id=it!=object_keys.end()?it->second:std::uint32_t(object_keys.size()+1u)|0x80000000u;
    if(it==object_keys.end()){
        object_keys.emplace(k,id);
        if(object_key_sources_active){
            // The reverse index is optional: allocation failure must not make
            // an otherwise successful original object-key insertion fail.
            try{
                if(object_key_sources.size()+1u!=object_keys.size())throw std::logic_error("Object-key index is not append-only");
                object_key_sources.push_back(k);
            }catch(...){object_key_sources.clear();object_key_sources_active=false;object_key_sources_failed=true;}
        }
    }
    object_key_last=k;object_key_last_id=id;return id;
}
std::uint64_t PcRenderGlobals::object_key_source(std::uint32_t id){
    if(id==object_key_last_id)return object_key_last;
    if(!(id&0x80000000u)||id==0x80000000u)return ~std::uint64_t{0};
    if(!object_key_sources_active&&!object_key_sources_failed){
        try{
            object_key_sources.assign(object_keys.size(),~std::uint64_t{0});
            for(const auto& entry:object_keys){
                const auto index=(entry.second&0x7fffffffu)-1u;
                if(!(entry.second&0x80000000u)||index>=object_key_sources.size())throw std::logic_error("Invalid object-key ordinal");
                object_key_sources[index]=entry.first;
            }
            object_key_sources_active=true;
        }catch(...){object_key_sources.clear();object_key_sources_failed=true;}
    }
    if(object_key_sources_active&&object_key_sources.size()==object_keys.size()){
        const auto index=(id&0x7fffffffu)-1u;
        return index<object_key_sources.size()?object_key_sources[index]:~std::uint64_t{0};
    }
    // Unknown/custom symbolic maps retain the complete original lookup.
    for(const auto& entry:object_keys)if(entry.second==id)return entry.first;
    return ~std::uint64_t{0};
}
std::array<float,16> PcRenderGlobals::matrix(std::uint32_t a){
    std::array<float,16> m{};
    if(const auto* p=span(a,64)){std::memcpy(m.data(),p,64);return m;}
    for(unsigned k=0;k<16;++k)m[k]=f(a+k*4);return m;}
void PcRenderGlobals::put_matrix(std::uint32_t a,const std::array<float,16>& m){
    if(a>=0x95d860u&&a+64u<=0x95daa0u&&!((a-0x95d860u)&3u)&&render_worker_running()&&!render_worker_thread()){
        auto& mirror=render_worker_view_mirror();std::memcpy(&mirror.words[(a-0x95d860u)/4u],m.data(),64);}   // Port: render_worker.hpp
    if(auto* p=span(a,64)){std::memcpy(p,m.data(),64);return;}
    for(unsigned k=0;k<16;++k)putf(a+k*4,m[k]);}
bool pc_colour_list_alt_408c80(std::uint32_t list,std::uint32_t key,std::uint32_t index,std::uint32_t& alt){
    for(std::uint32_t p=list;;p+=4){
        const auto entry=pc_shader_data_u32(p);
        if(!entry)return false;
        if(pc_shader_data_u32(entry)==key){alt=pc_shader_data_u32(entry+index*4u);return true;}
    }
}
void render_queue_sort_4499e0(const PcRenderQueue& q,std::vector<std::uint32_t>& a,std::int32_t lo,std::int32_t hi){
    auto key=[&](std::int32_t i){float f;std::memcpy(&f,&q.entries.at(a.at(std::size_t(i)))[0],4);return f;};
    while(lo<hi){
        const float pivot=key((lo+hi)/2);
        std::int32_t i=lo,j=hi;
        for(;;){
            while(pivot>key(i))++i;
            while(key(j)>pivot)--j;
            if(i>=j)break;
            std::swap(a[std::size_t(i)],a[std::size_t(j)]);++i;--j;
        }
        render_queue_sort_4499e0(q,a,lo,i-1);
        lo=j+1;
    }
}
void render_queue_flush_405890(PcFlushContext& c,PcRenderQueue& q,const std::vector<std::uint32_t>& order){
#if OR2_GAMEPLAY_DIAGNOSTICS
    const pc_compatibility_draw_trace::Scope trace(pc_compatibility_draw_trace::enabled(),
        c.typed_model_flush?"typed-hook":"serial-no-hook",c.compatibility_trace_layer);
#endif
    if(c.typed_model_flush){
        if(c.typed_model_flush(c,q,order))return;
#if OR2_GAMEPLAY_DIAGNOSTICS
        trace.declined();
#endif
    }
    if constexpr(render::typed::native_renderer_required){
        if(q.count&&c.typed_destination_failed)*c.typed_destination_failed=true;
        if(q.count&&!c.typed_model_flush){
            static bool reported=false;
            if(!reported){reported=true;std::fprintf(stderr,"[native models] queue has no native submission hook\n");}
        }
        return;
    }
    if(c.compatibility_destination.bind&&q.count)c.compatibility_destination.ensure();
    Flush f(c,c.material_programs_safe&&!render_worker_running(),true);f.flush(q,order);
}
#if OR2_GAMEPLAY_DIAGNOSTICS
void render_queue_state_image_qualification(PcFlushContext& c,PcRenderQueue& q,const std::vector<std::uint32_t>& order,PcRenderStateImage& image){
    const pc_compatibility_draw_trace::Scope trace(pc_compatibility_draw_trace::enabled(),"state-image",c.compatibility_trace_layer);
    const auto* mirror=c.device.state_mirror();
    if(!mirror)throw std::logic_error("Native image qualification requires a mirror");
    image.copy(*mirror);
    Flush f(c,c.material_programs_safe&&!render_worker_running(),true);f.ds.native_target(&image);
    f.flush(q,order);f.ds.native_target(nullptr);image.apply(c.device);
}
#endif
namespace {
// Port (render_worker.hpp): a renderer operation as a worker command; `op` holds copies of its
// arguments. At once when the worker is off.
template<class Op> void rw_op(PcFlushContext& c,Op&& op){
    if(!render_worker_running()){op(c);return;}
    PcFlushContext* p=&c;
    render_worker_submit([p,op=std::forward<Op>(op)]()mutable{op(*p);});
}
}
void render_queue_flush_405890_async(PcFlushContext& c,const PcRenderQueue& q,std::vector<std::uint32_t> order,
    const driving::PcMatrixStack* game_stack,std::vector<PcRenderQueue::Undo> undo){
    // Port (render_worker.hpp): the queue, the 408C80 colour-list answers and the game stack's
    // top matrix are copied here (main-thread state); the flush itself runs on the worker.
    if(!render_worker_running())throw std::logic_error("405890 async without the render worker");
    if(c.typed_model_flush)throw std::logic_error("Typed model queue requires an owned serial render boundary");
    auto traversal_frame=c.native_pass_traversal_frame;
    if(!traversal_frame.authorizes(&c.g))traversal_frame={};
    auto snapshot=std::make_shared<PcRenderQueue>();
    snapshot->count=q.count;snapshot->capacity=q.count;snapshot->matrix_count=q.matrix_count;snapshot->matrix_capacity=q.matrix_count;
    snapshot->entries.assign(q.entries.begin(),q.entries.begin()+std::ptrdiff_t(std::min<std::size_t>(q.count,q.entries.size())));
    snapshot->matrices.assign(q.matrices.begin(),q.matrices.begin()+std::ptrdiff_t(std::min<std::size_t>(q.matrix_count,q.matrices.size())));
    std::function<PcPmtResources*(std::uint32_t)> traversal_bank;
    const auto traversal_queue_tag=c.queue_tag;
    const bool traversal_has_colour_alt=bool(c.colour_alt);
    const bool colour_provider_snapshot_safe=c.material_programs_safe;
    if(traversal_frame.serial)try{snapshot->undo=q.undo;traversal_bank=c.bank;}
    catch(const std::bad_alloc&){traversal_frame={};traversal_bank=nullptr;} // Optional capture failed: original Flush.
    struct AltKey {
        u32 list,key,index;
        bool operator==(const AltKey& b)const{return list==b.list&&key==b.key&&index==b.index;}
    };
    struct AltHash {
        std::size_t operator()(const AltKey& k)const{
            std::size_t h=k.list;
            h^=std::size_t(k.key)+0x9e3779b9u+(h<<6)+(h>>2);
            h^=std::size_t(k.index)+0x9e3779b9u+(h<<6)+(h>>2);
            return h;
        }
    };
    struct Alt {u32 value{};bool found{};};
    // A queue can contain thousands of material layers. Linear duplicate checks
    // here and linear searches on the worker made colour preparation quadratic.
    // Snapshot the same answers once, then find them in constant average time.
    auto alts=std::make_shared<std::unordered_map<AltKey,Alt,AltHash>>();
    alts->reserve(snapshot->entries.size());
    if(c.colour_alt)for(auto& words:snapshot->entries){
        const auto& e=entry(words);
        if(!e.colour_list)continue;
        auto* bank=c.bank(e.resource);if(!bank)continue;
        const auto& sys=bank->system;
        const auto obj=pmt<PmtObject>(sys,e.object);const auto mesh=pmt<PmtMesh>(sys,e.mesh);
        for(std::int32_t i=0;i<mesh.primitives;++i){
            const auto prim=pmt<PmtPrimitive>(sys,obj.primitives+(mesh.first_primitive+u32(i))*0x14u);
            for(u32 pass=0;pass<2u;++pass)for(std::int32_t k=0;k<prim.draws[pass];++k){
                const auto dr=pmt<PmtDraw>(sys,obj.draws+(prim.first_draw[pass]+u32(k))*0x20u);
                const auto mat=pmt<PmtMaterial>(sys,obj.materials+dr.material*0x58u);
                for(const auto& layer:mat.layer){
                    if(layer.texture==None)continue;
                    const u32 key=layer.texture|e.id_high;
                    const auto inserted=alts->try_emplace(AltKey{e.colour_list,key,e.colour});
                    if(!inserted.second)continue;
                    auto& alt=inserted.first->second;
                    alt.found=c.colour_alt(e.colour_list,key,e.colour,alt.value);
                }
            }
        }
    }
    std::shared_ptr<std::vector<std::uint8_t>> stack_bytes;driving::PcMatrixStack stack{driving::Bytes(nullptr,0),0,0,0};
    if(!game_stack)game_stack=c.matrices;
    if(game_stack){   // 405F00 reads only the current matrix: a one-slot copy
        stack_bytes=std::make_shared<std::vector<std::uint8_t>>(64);
        const auto top=game_stack->current();std::memcpy(stack_bytes->data(),top.data(),64);
        stack=driving::PcMatrixStack{driving::Bytes(stack_bytes->data(),64),0,0,1};
    }
    PcFlushContext* ctx=&c;
#if OR2_GAMEPLAY_DIAGNOSTICS
    const auto trace_layer=c.compatibility_trace_layer?*c.compatibility_trace_layer:~0u;
#endif
    render_worker_submit([ctx,snapshot,alts,stack_bytes,stack,traversal_frame,traversal_bank=std::move(traversal_bank),traversal_queue_tag,traversal_has_colour_alt,colour_provider_snapshot_safe,order=std::move(order),undo=std::move(undo)
#if OR2_GAMEPLAY_DIAGNOSTICS
        ,trace_layer
#endif
        ]()mutable{
#if OR2_GAMEPLAY_DIAGNOSTICS
        const pc_compatibility_draw_trace::Scope trace(pc_compatibility_draw_trace::enabled(),"async-queue",&trace_layer);
#endif
        const bool native_traversal=render_worker_thread()&&traversal_frame.authorizes(&ctx->g);
        PcNativePassTraversalOptionsScope options(native_traversal?&traversal_frame.options:nullptr);
        PcFlushContext local{ctx->device,ctx->g,native_traversal?traversal_bank:ctx->bank,
            [alts](u32 list,u32 key,u32 index,u32& alt){
                const auto it=alts->find(AltKey{list,key,index});
                if(it==alts->end())return false;
                alt=it->second.value;return it->second.found;},
            native_traversal?traversal_queue_tag:ctx->queue_tag,stack_bytes?&stack:nullptr,native_traversal?nullptr:ctx->goal_trace};
        if(native_traversal?!traversal_has_colour_alt:!ctx->colour_alt)local.colour_alt=nullptr;
        local.colour_provider_snapshot_safe=colour_provider_snapshot_safe;
        if(native_traversal){
            local.native_pass_traversal_frame=traversal_frame;
            local.native_pass_traversal_active=true;
            // Do not enable serial CPU caches on original/refused replay.
            // Only the two native admission checks consume the certificate.
        }
        for(auto& u:undo)if(u.resource&PcRenderQueue::DeferredOverride){   // 4056D0 overrides recorded on the main thread
            u.resource&=~PcRenderQueue::DeferredOverride;
            auto* bank=(native_traversal?local.bank:ctx->bank)(u.resource);
            if(!bank)throw std::runtime_error("4056D0 override bank not loaded");
            const std::uint32_t old=bank->view().u32(u.offset);bank->view().put32(u.offset,u.value);u.value=old;
        }
        if(native_traversal){
            // These descriptors identify effective rows only. The separate
            // `undo` vector retains original reverse-cleanup ownership. Raw
            // 405350 has an empty cleanup vector and must retain applied rows.
            for(auto& change:snapshot->undo)change.resource&=~PcRenderQueue::DeferredOverride;
        }
        {Flush f(local);f.flush(*snapshot,order);}
        for(auto it=undo.rbegin();it!=undo.rend();++it){   // 4052C0: the 4056D0 overrides undone after the flush
            auto* bank=(native_traversal?local.bank:ctx->bank)(it->resource);
            if(!bank)throw std::runtime_error("4052C0 undo bank not loaded");
            bank->view().put32(it->offset,it->value);
        }
    });
}
void render_environment_matrix_4089a0(PcFlushContext& cc,std::int32_t env,const std::array<float,16>& mm){
    rw_op(cc,[env,m=mm](PcFlushContext& c){
    auto& base=c.g.view().environment_base;
    if(env==1){
        M inv{};
        if(!driving::render_math::matrix_inverse(inv,m))inv=Identity;
        render_state::store(base,inv);
    }else render_state::store(base,Identity);
    Flush f(c,true);f.environment_408a80();});
}
void render_queue_flush_4052c0(PcFlushContext& fc,PcRenderContext& rc){
    OR2_PERF_ZONE("4052C0 opaque flush");
    // stutter log "ev3010:<opaque entries / 256>": the opaque queue flush (development)
    struct Lap{bool on;std::uint64_t t0;std::uint32_t n;~Lap(){if(on)outrun::runtime::hitch_frame().add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,3010u,0u),OR2_PROFILE_TICK()-t0);}}
        lap{outrun::runtime::frame_profile_hitches(),outrun::runtime::frame_profile_hitches()?OR2_PROFILE_TICK():0u,rc.opaque.count};
    auto& order=rc.opaque.sort_order;
    {
#if OR2_GAMEPLAY_DIAGNOSTICS
        OR2_PERF_ZONE("4052C0 order");
#endif
        order.resize(rc.opaque.count);
        for(std::uint32_t k=0;k<rc.opaque.count;++k)order[k]=k;
    }
    if(render_worker_running()&&!render_worker_thread()){   // Port (render_worker.hpp): flush and undo on the worker
        render_queue_flush_405890_async(fc,rc.opaque,std::move(order),fc.matrices?fc.matrices:&rc.matrices,rc.opaque.undo);
        rc.opaque.undo.clear();rc.opaque.count=0;rc.opaque.matrix_count=0;rc.immediate_8999b0=1;
        return;
    }
    {auto* saved=fc.matrices;if(!fc.matrices)fc.matrices=&rc.matrices;   // the game stack for 405F00
     struct Back{PcFlushContext& c;driving::PcMatrixStack* m;~Back(){c.matrices=m;}} back{fc,saved};
     render_queue_flush_405890(fc,rc.opaque,order);}
    {
#if OR2_GAMEPLAY_DIAGNOSTICS
        OR2_PERF_ZONE("4052C0 restore colours");
#endif
        for(auto it=rc.opaque.undo.rbegin();it!=rc.opaque.undo.rend();++it){
            auto* bank=fc.bank(it->resource);
            if(!bank)throw std::runtime_error("4052C0 undo bank not loaded");
            bank->view().put32(it->offset,it->value);
        }
    }
    rc.opaque.undo.clear();rc.opaque.count=0;rc.opaque.matrix_count=0;rc.immediate_8999b0=1;
}
void render_set_matrix_410f90(PcFlushContext& c,const std::array<float,16>& m,std::uint32_t slot){
    if(slot<9u&&render_worker_running()&&!render_worker_thread()){   // Port: the main thread's view of the slots
        auto& mirror=render_worker_view_mirror();std::memcpy(&mirror.words[slot*16u],m.data(),64);
        if(slot==0u){   // 410FF0's inverse, as the worker will compute it (it keeps the old one when singular)
            if(!mirror.inverse_valid){std::memcpy(mirror.inverse_view.data(),c.g.transform().inverse_view,64);mirror.inverse_valid=true;}
            M inv;std::memcpy(inv.data(),mirror.inverse_view.data(),64);
            if(driving::render_math::matrix_inverse(inv,m))std::memcpy(mirror.inverse_view.data(),inv.data(),64);
        }
    }
    rw_op(c,[m,slot](PcFlushContext& c){Flush f(c,slot<10u);f.set_matrix_410f90(m,slot);});
}
std::array<float,16> render_inverse_view_95dba0(PcFlushContext& c){
    if(!render_worker_running()||render_worker_thread())return c.g.matrix(0x95dba0u);
    auto& mirror=render_worker_view_mirror();
    if(!mirror.inverse_valid){std::memcpy(mirror.inverse_view.data(),c.g.transform().inverse_view,64);mirror.inverse_valid=true;}
    M m;std::memcpy(m.data(),mirror.inverse_view.data(),64);return m;
}
void PcRenderStageOps::mode_40b800(std::uint32_t s,std::uint32_t mode){rw_op(c,[=](PcFlushContext& c){Flush f(c);f.stage_mode_40b800(s,mode);});}
void PcRenderStageOps::colour_40b710(std::uint32_t s,std::uint32_t op,std::uint32_t arg){rw_op(c,[=](PcFlushContext& c){Flush f(c);f.stage_colour_40b710(s,op,arg);});}
void PcRenderStageOps::alpha_40b7b0(std::uint32_t s,std::uint32_t op,std::uint32_t arg){rw_op(c,[=](PcFlushContext& c){Flush f(c);f.stage_alpha_40b7b0(s,op,arg);});}
void PcRenderStageOps::alpha_default3(std::uint32_t s){rw_op(c,[=](PcFlushContext& c){Flush f(c);f.stage_alpha_mode3(s);});}
void PcRenderStageOps::constants_40b4b0(std::uint32_t a,std::uint32_t s,std::uint32_t b){rw_op(c,[=](PcFlushContext& c){Flush f(c);f.combiner_constants_40b4b0(a,s,b);});}
void PcRenderStageOps::bound(std::uint32_t s,std::uint32_t value){
    rw_op(c,[=](PcFlushContext& c){auto& px=c.g.pixel();
    if(px.texture[s].bound!=value){px.texture[s].bound=value;px.dirty=1;}});
}
void PcRenderStageOps::texture_matrix_411230(std::uint32_t mode,std::uint32_t s,std::uint32_t type){
    rw_op(c,[=](PcFlushContext& c){c.g.transform().texture_matrix_type[s]=type;
    Flush f(c);f.texture_matrix_411230(mode,s);});
}
void PcRenderStageOps::sampler(std::uint32_t s,std::uint32_t type,std::uint32_t value){rw_op(c,[=](PcFlushContext& c){Flush f(c);f.samp(s,type,value);});}
// 4116F0 / 4117D0: an object's node tree drawn at once with the current device
// states (the node matrices pushed on the stack and loaded by 411060).
std::uint64_t g_pmt_draws=0;
std::uint64_t pmt_draw_count(){return g_pmt_draws;}   // diagnostic (race_course_passes sun trace)
namespace {
void pmt_mesh_draw_4117d0(Flush& f,const std::vector<std::uint8_t>& sys,const PmtObject& obj,u32 mesh_offset,bool sun_query){
    auto& d=f.d;
    const auto mesh=pmt<PmtMesh>(sys,mesh_offset);
    for(std::int32_t i=0;i<mesh.primitives;++i){
        const auto prim=pmt<PmtPrimitive>(sys,obj.primitives+(mesh.first_primitive+u32(i))*0x14u);
        const auto group=pmt<PmtGroup>(sys,obj.groups+prim.group*0x2cu);
        const auto index_buffer=pmt_u32(sys,obj.index_buffers+prim.group*4u);
        d.set_stream_source(0,pmt_u32(sys,obj.vertex_buffers+prim.group*16u),0,group.stride);
        for(u32 pass=0;pass<2u;++pass){
            for(std::int32_t k=0;k<prim.draws[pass];++k){
                const auto dr=pmt<PmtDraw>(sys,obj.draws+(prim.first_draw[pass]+u32(k))*0x20u);
                f.shader_410680(Flush::shader_record(sys,obj,dr.material,prim.group));
                d.set_indices(index_buffer);
                const auto range=pmt<PmtRange>(sys,obj.ranges+dr.range*16u);
                const auto vertices=group.vertex_bytes/group.stride-dr.base_vertex;
                ++g_pmt_draws;   // diagnostic count (pmt_draw_count)
                // The sun fan repeats its centre and joins each wedge with
                // degenerates. Its indices also form the same triangle strip.
                const auto type=sun_query&&range.type==6u?5u:range.type;
                (void)d.draw_indexed_primitive(type,0,0,vertices,range.start,range.count);
            }
        }
    }
    d.set_indices(0);
    d.set_stream_source(0,0,0,0);
}
void pmt_node_draw_4116f0(Flush& f,driving::PcMatrixStack& st,const std::vector<std::uint8_t>& sys,const PmtObject& obj,u32 node,bool sun_query){
    auto load_world=[&]{M m{};std::memcpy(m.data(),st.current().data(),64);render_state::store(f.tf.slot[6],m);f.world_411060(m);};
    for(;;){
        const std::int32_t matrix=std::int32_t(pmt_u32(sys,node+0x1c));
        if(matrix>=0){
            if(st.depth+1<st.capacity){
                const auto local=pmt<M>(sys,obj.matrices+u32(matrix)*0x40u);
                M parent{};std::memcpy(parent.data(),st.current().data(),64);
                const auto r=driving::render_math::matrix_multiply(local,parent);
                st.current_offset+=0x40;
                std::memcpy(st.current().data(),r.data(),64);
            }
            ++st.depth;
            load_world();
        }
        pmt_mesh_draw_4117d0(f,sys,obj,obj.meshes+pmt_u32(sys,node+0x28)*8u,sun_query);
        if(const std::int32_t child=std::int32_t(pmt_u32(sys,node+0x20));child>=0)pmt_node_draw_4116f0(f,st,sys,obj,obj.nodes+u32(child)*0x38u,sun_query);
        if(matrix>=0){
            if(--st.depth>=0)st.current_offset-=0x40;
            load_world();
        }
        const std::int32_t next=std::int32_t(pmt_u32(sys,node+0x24));
        if(next<0)return;
        node=obj.nodes+u32(next)*0x38u;
    }
}
}
bool pmt_object_bounds(PcPmtResources& bank,std::uint32_t index,float centre[3],float& radius){
    const auto& sys=bank.system;
    if(index>=pmt_u32(sys,bank.object_count_0c))return false;
    const auto obj=pmt<PmtObject>(sys,pmt_u32(sys,bank.object_table_20)+index*0x3cu);
    const auto node=pmt<PmtNode>(sys,obj.nodes);
    for(unsigned k=0;k<3;++k)centre[k]=node.centre[k];
    radius=node.radius;
    return true;
}
bool pmt_object_draw_4116f0(PcFlushContext& c,PcPmtResources& bank,std::uint32_t index,driving::PcMatrixStack& st,bool sun_query){
    const auto& sys=bank.system;
    if(index>=pmt_u32(sys,bank.object_count_0c))return false;
    if(render_worker_running()&&!render_worker_thread()){   // Port (render_worker.hpp): drawn by the worker on a copy of the game stack
        auto bytes=std::make_shared<std::vector<std::uint8_t>>(st.storage.data(),st.storage.data()+st.storage.size());
        PcPmtResources* b=&bank;
        rw_op(c,[bytes,b,index,sun_query,offset=st.current_offset,depth=st.depth,cap=st.capacity](PcFlushContext& c){
            driving::PcMatrixStack s{driving::Bytes(bytes->data(),bytes->size()),offset,depth,cap};
            const auto& sys=b->system;Flush f(c);
            const auto obj=pmt<PmtObject>(sys,pmt_u32(sys,b->object_table_20)+index*0x3cu);
            pmt_node_draw_4116f0(f,s,sys,obj,obj.nodes,sun_query);});
        return true;
    }
    Flush f(c);
    const auto obj=pmt<PmtObject>(sys,pmt_u32(sys,bank.object_table_20)+index*0x3cu);
    pmt_node_draw_4116f0(f,st,sys,obj,obj.nodes,sun_query);
    return true;
}
void render_environment_40d840(PcFlushContext& c,std::int32_t env,std::uint8_t flags_79fcca,const PcEnvironmentRenderTables& t){
    if((flags_79fcca&3u)!=2u||env==-1)return;
    if(env<0||env>2)throw std::runtime_error("40D840 environment index");
    if(render_worker_running()&&!render_worker_thread()){   // Port (render_worker.hpp): the tables copied for the worker
        auto fog=std::make_shared<std::vector<std::uint8_t>>(t.fog_7d3a10.data(),t.fog_7d3a10.data()+t.fog_7d3a10.size());
        auto lights=std::make_shared<std::vector<std::uint8_t>>(t.lights_899b98.data(),t.lights_899b98.data()+t.lights_899b98.size());
        const auto pixel_fog=t.pixel_fog_740c88;
        rw_op(c,[env,flags_79fcca,fog,lights,pixel_fog](PcFlushContext& c){
            PcEnvironmentRenderTables copy{driving::Bytes(lights->data(),lights->size()),driving::Bytes(fog->data(),fog->size()),pixel_fog};
            render_environment_40d840(c,env,flags_79fcca,copy);});
        return;
    }
    Flush f(c);
    const auto e=std::uint32_t(env);
    f.env_fog_40d870(t.fog_7d3a10.sub(e*0x1c,0x1c),t.pixel_fog_740c88!=0);
    auto light=[&](std::uint32_t address){return t.lights_899b98.sub(address-0x899b98u,0xa0);};
    f.env_colours_40dd70(light(0x899b98+e*0xa0));
    f.lights_reset_410740();
    f.env_light(0,light(0x899b98+e*0xa0));
    f.env_light(1,light(0x89a138+e*0x140));f.env_light(2,light(0x89a1d8+e*0x140));
    f.env_light(3,light(0x899d78+e*0x140));f.env_light(4,light(0x899e18+e*0x140));
}
void render_lights_reset_410740(PcFlushContext& c){rw_op(c,[](PcFlushContext& c){Flush f(c,true);f.lights_reset_410740();});}
void render_light_ambient_410710(PcFlushContext& c,const std::array<float,4>& v){
    rw_op(c,[v](PcFlushContext& c){auto& ambient=c.g.transform().ambient;for(unsigned k=0;k<4;++k)ambient[k]=bits(v[k]);});
}
void render_light_add_4107a0(PcFlushContext& c,driving::Bytes desc){desc.check(0,0x94);
    std::array<std::uint8_t,0x94> copy;std::memcpy(copy.data(),desc.data(),0x94);
    rw_op(c,[copy](PcFlushContext& c)mutable{Flush f(c,true);f.light_add_4107a0(driving::Bytes(copy.data(),copy.size()));});}
void render_pass_record_4044f0(PcRenderGlobals& gg,std::uint32_t pass,std::uint32_t a1,std::uint32_t a2,std::uint32_t a3,std::uint32_t a4){
    render_worker_submit([&gg,pass,a1,a2,a3,a4]{auto& g=gg;   // Port (render_worker.hpp): a worker command
    auto& p=g.pass(pass);
    p.enabled=a4!=0u;p.colour_write=a4&0xfu;p.z_write=(a4>>28)&1u;p.alpha_blend=a1;p.alpha_test=a2;p.alpha_ref=a3;});
}
void render_pass_defaults_404540(PcRenderGlobals& gg,std::uint32_t layer){
    render_worker_submit([&gg,layer]{auto& g=gg;   // Port (render_worker.hpp): a worker command
    auto& opaque=g.pass(0);auto& blended=g.pass(1);
    opaque.alpha_blend=0;opaque.alpha_ref=0x80;blended.z_write=0;blended.alpha_test=0;blended.alpha_ref=8;
    opaque.enabled=1;opaque.z_write=1;blended.alpha_blend=1;
    if(layer==0u){opaque.colour_write=0xf;opaque.alpha_test=0;blended.colour_write=0xf;blended.enabled=1;}
    else if(layer==2u){opaque.colour_write=0;opaque.alpha_test=0;blended.enabled=0;blended.colour_write=0;}
    else{opaque.colour_write=0xf;opaque.alpha_test=1;blended.colour_write=7;blended.enabled=1;}});
}
void render_state_init_40f6b0(PcFlushContext& c){
    auto& anim=c.g.animation();auto& tf=c.g.transform();
    anim.unknown_89ede8=0;anim.unknown_89edbc[0]=anim.unknown_89edbc[1]=anim.unknown_89edbc[2]=0;
    anim.unknown_89edd4[0]=anim.unknown_89edd4[1]=anim.unknown_89edd4[2]=0;anim.unknown_89ede0[0]=0;anim.clock=0;
    auto constant=[&](u32 reg,u32 va){
        if constexpr(!render::typed::native_renderer_required){
            const Vec4 v{exe_f(va),exe_f(va+4),exe_f(va+8),exe_f(va+12)};
            c.device.set_vertex_shader_constant_f(reg,v.data(),1);
        }
    };
    constant(0,0x625668);constant(1,0x625658);
    // The ten slots and the three derived matrices 95DAE0..95DB60.
    for(u32 k=0;k<10;++k)render_state::store(tf.slot[k],Identity);
    render_state::store(tf.view_projection,Identity);render_state::store(tf.world_view,Identity);
    render_state::store(tf.world_view_projection,Identity);
    for(u32 k=0;k<4;++k){tf.texture_matrix_type[k]=0;tf.texture_matrix_mode[k]=0;tf.texture_matrix_eye[k]=0;}
    tf.directional_count=0;tf.spot_count=0;tf.point_count=0;
    for(auto& on:tf.light_enabled)on=0;
    anim.specular_variant=0;anim.specular_colours=0;anim.specular_request=0;
    constant(0x10,0x6222cc);
}
// ---- renderer initialisation 404250 ----
void render_reset_states_408880(PcFlushContext& cc,std::uint32_t layer_7d25f0){
    rw_op(cc,[layer_7d25f0](PcFlushContext& c){   // Port (render_worker.hpp): a worker command
    render_pass_defaults_404540(c.g,layer_7d25f0);                 // 404540 (448DA0 = 7D25F0)
    Flush f(c);
    (void)f.pass_404600(0);                                        // 404600(eax = 0)
    // 447EFE: eax = [89BD60]; 408892 GetRenderState(FOGENABLE, &89A54C).
    auto& mc=c.g.material();
    mc.saved_fog_enable=pc_get_render_state(c.device,d3d9::RS_FOGENABLE);
    mc.material_flags=0;
    c.g.authored_sampler_mask=0;
    PcPmtResources none{};                                         // 408F90(eax=-1; 0, 0, 0, 0)
    f.material_states_408f90(0xffffffffu,0,none,nullptr,0);
    for(u32 s=0;s<3;++s){mc.layer_flags[s]=0x22400;f.texture_stage_409430(0xffffffffu,s,0x22400,nullptr);}});
}
void render_pixel_state_init_40ac60(PcFlushContext& c){
    c.g.pixel_program_exposure_known=false;
    auto& d=c.device;auto& px=c.g.pixel();
    // 40AF40 -> 420B00(eax = 89B5B4): the fixed pixel shaders 1..5, then 6..11 from the table 73DBE4.
    if constexpr(!render::typed::native_renderer_required){
        const u32 fixed[5]{0x623cf0,0x623d40,0x623da8,0x623bb0,0x623c88};
        for(unsigned k=0;k<5;++k){const auto t=pc_shader_tokens(fixed[k]);if(const auto h=d.create_pixel_shader(t.data()))px.fixed_shader[1+k]=h;}
        for(unsigned k=0;k<6;++k){const auto t=pc_shader_tokens(exe_u(0x73dbe4+k*4));if(const auto h=d.create_pixel_shader(t.data()))px.fixed_shader[6+k]=h;}
    }
    for(auto& st:px.stage){
        st.colour_count=0;st.alpha_count=0;
        for(auto& e:st.entry)e=render_state::CombinerEntry{0,0,0,0,0,0,0xf,0xf};
    }
    for(u32 s=0;s<4;++s)px.texture[s]=render_state::StageTexture{0,0,0,s>1u?s-1u:0u};
    std::memset(&px.block,0,sizeof px.block);
    pc_set_effect_pixel_shader(d,0);
    auto& b=px.block;
    b.unknown_89bd1c[2]=None;b.unknown_89bd1c[3]=None;            // 89BD24 / 89BD28
    const bool reset_ce8=b.unknown_89bce4[1]!=0;                  // cmp [89BCE8],0 (flags kept to 40ADED)
    px.dirty=0;px.mode=0;
    for(u32 k=0;k<4;++k){px.colour_mode[k]=1;px.alpha_mode[k]=1;}
    for(u32 k=0;k<9;++k){b.constant_a[k]=0;b.constant_b[k]=0;}
    b.unknown_89bce4[0]=0;b.bound_mask=0;b.unknown_89bd1c[0]=0;b.unknown_89bd1c[1]=0x210000;
    if(reset_ce8||b.unknown_89bce4[2]!=0){b.unknown_89bce4[1]=0;b.unknown_89bce4[2]=0;px.dirty=1;}
    if(b.unknown_89bd1c[4]!=0x1ffu){b.unknown_89bd1c[4]=0x1ff;px.dirty=1;}
    if(b.unknown_89bc4c[0]!=0x130c0305u){b.unknown_89bc4c[0]=0x130c0305;px.dirty=1;}
    if(b.unknown_89bc4c[1]!=0x1c80u){b.unknown_89bc4c[1]=0x1c80;px.dirty=1;}
    px.alpha_test=0;px.colour_write_rgb=0;px.colour_write=0;px.alpha_ref=0;px.unknown_89bc14=0;px.alpha_scale=0;
}
void pc_normal_cube_face(std::uint32_t edge,std::uint32_t face,std::uint32_t* texels){
    if(!edge)return;
    const X one=X(1.0f),half_range=X(127.5f);
    const float last=st(fild_u(edge-1u));
    const auto coord=[&](std::uint32_t k){X t=fild_u(k)/X(last);return t+t-one;};
    const auto channel=[&](float x){return std::uint32_t(ftol((X(x)+one)*half_range));};
    for(std::uint32_t row=0;row<edge;++row){
        const float v=st(coord(row));
        for(std::uint32_t column=0;column<edge;++column){
            const X u=coord(column);
            driving::PcVec3 direction{};
            switch(face){
            case 0:direction={1.f,st(-X(v)),st(-u)};break;
            case 1:direction={-1.f,st(-X(v)),st(u)};break;
            case 2:direction={st(u),1.f,v};break;
            case 3:direction={st(u),-1.f,st(-X(v))};break;
            case 4:direction={st(u),st(-X(v)),1.f};break;
            default:direction={st(-u),st(-X(v)),-1.f};break;
            }
            direction=driving::render_math::vec3_normalize(direction);
            std::uint32_t pixel=(channel(direction[0])|0xffffff00u)<<8u;
            pixel|=channel(direction[1]);pixel<<=8u;pixel|=channel(direction[2]);
            *texels++=pixel;
        }
    }
}
std::uint32_t render_normal_cube_420b80(PcFlushContext& c,std::uint32_t edge,std::uint32_t& out){
    auto& d=c.device;
    const auto cube=d.create_cube_texture(edge,1,0,0x16,1);  // X8R8G8B8, D3DPOOL_MANAGED
    if(!cube)return 0x80004005u;
    out=cube;
    std::vector<std::uint32_t> texels(std::size_t(edge)*edge);
    for(std::uint32_t face=0;face<6u;++face){
        const auto surface=d.get_cube_map_surface(cube,face,0);
        pc_normal_cube_face(edge,face,texels.data());
        std::uint32_t pitch=0;
        auto* bits=d.lock_rect(surface,pitch);
        if(!bits)throw std::runtime_error("420B80: cube map surface lock failed");
        std::memcpy(bits,texels.data(),texels.size()*sizeof(std::uint32_t));
        d.unlock_rect(surface);
        d.release(surface);
    }
    return 0;
}
void render_material_census(PcFlushContext& c,std::uint32_t resource){
    auto* bank=c.bank(resource);
    if(!bank)throw std::runtime_error("census bank not loaded");
    Flush f(c);f.begin_408af0();(void)f.pass_404600(0);
    const auto& sys=bank->system;
    for(u32 i=0;i<bank->object_count_0c;++i){
        const auto o=pmt_u32(sys,bank->object_table_20)+i*0x3cu;
        const auto obj=pmt<PmtObject>(sys,o);
        const std::int32_t count=std::int32_t(pmt_u32(sys,obj.info+0x2c));
        for(std::int32_t k=0;k<count;++k){
            std::array<u32,15> words{};auto& e=entry(words);e.resource=resource;e.object=o;
            try{f.material_408c80(e,*bank,obj.materials+u32(k)*0x58u);}catch(const std::exception&){OR2_PORT_FAULT();}
        }
    }
    f.end_408bb0();
}
std::uint32_t renderer_init_404250(PcFlushContext& c,PcRenderContext& queue,std::uint32_t layer_7d25f0){
    auto& d=c.device;auto& g=c.g;std::uint32_t gaps=0;
    pc_set_render_state(d,0x07,1);pc_set_render_state(d,0x8e,1);pc_set_render_state(d,0x8d,1);
    // 4041E0: alpha test on, ALPHAFUNC >=, pixel constant 3 = 0.
    pc_set_render_state(d,0x0f,1);pc_set_render_state(d,0x19,7);
    if constexpr(!render::typed::native_renderer_required){const float zero[4]{};d.set_pixel_shader_constant_f(3,zero,1);}
    render_pass_defaults_404540(g,layer_7d25f0);
    {Flush f(c);(void)f.pass_404600(0);}
    render_state_init_40f6b0(c);
    render_queues_reset_405160(queue.opaque,queue.alpha);
    queue.immediate_8999b0=1;   // 405160 ends with [8999B0] = 1
    queue.lod_threshold_8999b8=7;   // 40E470 after 404250: [8999B8] = 7
    // 4083F0
    pc_set_render_state(d,0x92,0);pc_set_render_state(d,0x91,1);pc_set_render_state(d,0x93,1);pc_set_render_state(d,0x94,0);
    {   Flush f(c);
        for(std::uint32_t s=0;s<4;++s){
            f.tss(s,0x1c,1);f.tss(s,1,4);f.tss(s,2,2);f.tss(s,3,1);f.tss(s,4,4);f.tss(s,5,2);f.tss(s,6,1);
            pc_set_texture(d,s,0);
        }
        for(std::uint32_t s=0;s<4;++s)f.tss(s,0x16,0x3f800000u);   // BUMPENVLSCALE 1.0
    }
    render_pixel_state_init_40ac60(c);
    if constexpr(!render::typed::native_renderer_required)
        if(render_normal_cube_420b80(c,0x40,g.material().normal_cube)!=0u)gaps|=RendererInitNoCube;
    render_reset_states_408880(c,layer_7d25f0);
    {auto& v=g.view();render_state::store(v.inverse_view,Identity);render_state::store(v.environment_base,Identity);
     render_state::store(v.environment,Identity);}
    // back in 404250
    queue.flag_depth_8999a0=0;g.w(0x8999a4)=0;
    // 4227C0: shadow targets (D3DXCreateTexture resolves to CreateTexture
    // with these parameters; GetSurfaceLevel dereferences 95AFC8).
    if constexpr(!render::typed::native_renderer_required){
        if(const auto ds=d.create_depth_stencil_surface(0x200,0x200,0x4b,0,0,0))g.w(0x95afcc)=ds;
        if(const auto t=d.create_texture(0x200,0x200,1,1,0x17,0))g.w(0x95afc8)=t;
        if(!g.w(0x95afc8))gaps|=RendererInitNoShadowTexture;
        else if(const auto s=d.get_surface_level(g.w(0x95afc8),0))g.w(0x95afc4)=s;
    }
    g.w(0x860eb8)=0x8606f0u;g.w(0x893d20)=0x8606f0u;
    for(std::uint32_t a=0x860d28;a<0x860eb6;++a)g.put_byte(a,0);
    g.w(0x8999ac)=0;g.w(0x8999a8)=0;
    return gaps;
}
}
