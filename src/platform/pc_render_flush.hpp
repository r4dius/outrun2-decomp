#pragma once
#include "platform/pc_native_pass_traversal.hpp"
// PC render-queue flush 405890 and its state machine, ported down to the
// Direct3D 9 call boundary (PcSceneServices):
//   405890 flush (two passes, world/palette matrices, 404700 draws)
//   404600 pass states, 40AE80 blend state, 404700 draw of one entry,
//   408AF0/408BB0 flush begin/end, 408C80 material (textures, colour lists,
//   408F90 render states, 409430 texture stages, 410DD0 material colours),
//   410680 declaration/vertex shader, 40AF80/40B0C0/40B200 pixel pipeline
//   (combiner block and the pixel shader linker/cache), 40B4B0/40B710/40B760/
//   40B7B0/40B800 combiner entries, 410D00 light colours, 410F90/410FF0/
//   411060/4111C0/411230 transform constants, 40ECC0 texture animation,
//   4499E0 alpha sort.
// The PC globals of this tree live in word arrays at their PC addresses
// (PcRenderGlobals::w, also mapped by the translated modules); the flush
// reads and writes them through the named layouts of pc_render_state.hpp.
// Device object pointers stored there are PcSceneServices handles.
#include "platform/pc_scene_services.hpp"
#include "platform/pc_pmt_loader.hpp"
#include "platform/pc_render_queue.hpp"
#include "platform/pc_render_state.hpp"
#include "platform/pc_render_cpu_cache.hpp"
#include "platform/pc_render_light_cache.hpp"
#include "platform/pc_reflection_schedule.hpp"
#include "platform/pc_pixel_block_cache.hpp"
#include "platform/pc_pixel_shape_cache.hpp"
#include "platform/pc_ordered_material_program.hpp"
#include "render/typed_renderer.hpp"
#include <array>
#include <functional>
#include <map>
#include <stdexcept>
#include <unordered_map>
#include "platform/render_worker.hpp"
#include <vector>
#include "platform/goal_render_trace.hpp"
namespace outrun::driving { struct PcMatrixStack; }
namespace outrun::render::typed { struct PassDesc; }
namespace outrun::platform {
struct PcSurfaceBatchRuntime;
struct PcNativeMaterialWork;
struct PcNativeSceneQueue;
class PcNativePassProducer;
struct PcNativeCourseMesh;
struct PcRenderStateImage;
class PcRenderGlobals {
public:
    struct Range { std::uint32_t base,size; std::vector<std::uint32_t> words; };
    PcRenderGlobals();
    // Word at a PC address inside one of the ranges below (throws outside).
    std::uint32_t& w(std::uint32_t address){
        render_worker_fence();   // Port: the render worker owns these words while it runs (render_worker.hpp)
        if((pixel_block_deferred_||pixel_program_exposure_known)&&address>=0x89bc28u&&address<0x89bd30u){materialize_pixel_block();pixel_program_exposure_known=false;}
        // Hot path (~50 000 calls per frame, the material code alternates
        // between ranges): one table read gives the range of the word.
        const std::uint32_t off=address-table_base_;
        if(!(address&3u)&&off<table_.size()*4u){
            const auto k=table_[off>>2];
            if(k!=0xffu){auto& r=ranges[k];return r.words[(address-r.base)>>2];}
        }
        return w_search(address);
    }
    std::uint32_t& w_search(std::uint32_t address);
    // The word's storage (the ranges never move) without a render worker fence, for a caller that
    // maps it into game memory and orders its own accesses (race_area_runtime: the 8A8C18 glow
    // record, written by 41BC60 before the scene and read by the glare at its end).
    std::uint32_t* word_storage(std::uint32_t address){
        const std::uint32_t off=address-table_base_;
        if(!(address&3u)&&off<table_.size()*4u){const auto k=table_[off>>2];if(k!=0xffu){auto& r=ranges[k];return &r.words[(address-r.base)>>2];}}
        for(auto& r:ranges)if(!(address&3u)&&address>=r.base&&address-r.base<r.size)return &r.words[(address-r.base)>>2];
        throw std::out_of_range("PC renderer global outside the modelled ranges");
    }
    // Words [address, address+bytes) when they lie in one range (else nullptr).
    std::uint32_t* span(std::uint32_t address,std::uint32_t bytes){
        render_worker_fence();
        if((pixel_block_deferred_||pixel_program_exposure_known)&&std::uint64_t(address)+bytes>0x89bc28u&&address<0x89bd30u){materialize_pixel_block();pixel_program_exposure_known=false;}
        const std::uint32_t off=address-table_base_;
        if((address&3u)||off>=table_.size()*4u)return nullptr;
        const auto k=table_[off>>2];if(k==0xffu)return nullptr;
        auto& r=ranges[k];if(address-r.base+bytes>r.size)return nullptr;
        return &r.words[(address-r.base)>>2];
    }
    float f(std::uint32_t address);
    void putf(std::uint32_t address,float value);
    std::int32_t i(std::uint32_t address){return std::int32_t(w(address));}
    std::uint8_t byte(std::uint32_t address);
    void put_byte(std::uint32_t address,std::uint8_t value);
    std::array<float,16> matrix(std::uint32_t address);
    void put_matrix(std::uint32_t address,const std::array<float,16>& m);
    // Named views of the modelled ranges (pc_render_state.hpp; same words).
    render_state::PassRecord& pass(std::uint32_t k){return overlay<render_state::PassRecord>(RangePass)[k];}
    render_state::MaterialCache& material(){return *overlay<render_state::MaterialCache>(RangeMaterial);}
    render_state::PixelPipeline& pixel(){
        auto& pipeline=*overlay<render_state::PixelPipeline>(RangePixel);
        if(pixel_block_deferred_)materialize_pixel_block();
        pixel_program_exposure_known=false;return pipeline;
    }
    // Render-internal stage/texture view. True block readers must explicitly
    // materialize; public pixel()/word/span access retains eager semantics.
    render_state::PixelPipeline& pixel_for_render(){
        auto& pipeline=*overlay<render_state::PixelPipeline>(RangePixel);
        pixel_program_exposure_known=false;return pipeline;
    }
    // Audited read-only native import: stage metadata never reads the deferred
    // block or invalidates the compatibility exposure cache on a refusal.
    const render_state::PixelPipeline& pixel_for_native_inputs(){return *overlay<render_state::PixelPipeline>(RangePixel);}
    render_state::AnimationState& animation(){return *overlay<render_state::AnimationState>(RangeAnimation);}
    render_state::ReflectionState& reflection(){return *overlay<render_state::ReflectionState>(RangeReflection);}
    render_state::ShaderState& shader(){return *overlay<render_state::ShaderState>(RangeShader);}
    render_state::ViewState& view(){return *overlay<render_state::ViewState>(RangeView);}
    render_state::TransformState& transform(){return *overlay<render_state::TransformState>(RangeTransform);}
    bool pixel_shader_14(){return (ranges[RangeShaderVersion].words[1]&0xffu)!=0;}   // 740C9C byte
    std::vector<Range> ranges;
    // 40ED70: the float blocks of \media\morph_var.dat; animation() table +8 indexes this vector.
    std::vector<float> animation_values;
    std::size_t last_range{};     // w_search(): range of the previous access
    // Word -> range index (0xFF: none) over [table_base_, table_base_ + 4*size), built with the ranges.
    std::vector<std::uint8_t> table_;std::uint32_t table_base_{};
    void build_table();    // Symbolic value of an object record pointer (89A4F8 comparisons).
    std::uint32_t object_key(std::uint32_t resource,std::uint32_t offset);
    std::uint64_t object_key_source(std::uint32_t id);
    std::unordered_map<std::uint64_t,std::uint32_t> object_keys;
    // Optional native-history lookup. IDs are append-only ordinals with bit 31
    // set. Allocate only when a reverse lookup actually needs this index.
    std::vector<std::uint64_t> object_key_sources;
    bool object_key_sources_active{},object_key_sources_failed{};
    // 404700: vertex size of a declaration (offset + size of its last element);
    // declarations do not change once created (host cache, no PC state).
    std::unordered_map<std::uint32_t,std::uint32_t> declaration_sizes;
    std::uint64_t object_key_last{~0ull};std::uint32_t object_key_last_id{};   // most draws repeat the previous object
    PcWorldInverseCache world_inverse_cache;
    PcColourByteCache colour_byte_cache;
    PcWorldLightCache world_light_cache;
    PcReflectionSchedule reflection_schedule;
    render::typed::Fog native_fog;
    // 410DD0 stack vector reused as pixel constant 2 (xyz of the last lit
    // light; uninitialised on the PC when no light is enabled).
    std::array<float,4> stack_410dd0{};
    // Pixel shader cache 95AEEC (list of {Adler-32 of 89BC28[0x108], shader}).
    struct PixelShader { std::uint32_t hash{},shader{},variant{}; };
    std::vector<PixelShader> pixel_shaders_95aeec;
    // Host lookup: the same combiner has different code in PS 1.1/1.4
    // with Sky Glow exposure enabled, or with restored material light range.
    std::unordered_map<std::uint64_t,std::uint32_t> pixel_shader_lookup;
    std::unordered_map<std::uint32_t,PcShaderProgram> pixel_programs;
    std::uint32_t pixel_variant{~0u};
    // Exact FIFO combiner lookup; indexed and reference modes share entries.
    using PsBlock=PcPixelBlockCache::Entry;
    PcPixelBlockCache ps_blocks;
    PcPixelShapeCache pixel_shapes;
    std::shared_ptr<PcOrderedMaterialBatch> ordered_material_scratch;
    bool ordered_material_allocation_failed{};
    std::shared_ptr<PcSurfaceBatchRuntime> surface_batch_scratch;
    std::shared_ptr<PcNativeMaterialWork> native_material_scratch;
    std::shared_ptr<PcNativeSceneQueue> native_scene_scratch;
    std::shared_ptr<PcNativePassProducer> native_pass_scratch; // Renderer-owned whole-pass state/publications.
    bool surface_batch_allocation_failed{};
    bool pixel_program_exposure{},pixel_program_exposure_known{};
    void defer_pixel_block(unsigned index,const render_state::PixelPipeline& pipeline,bool skip_final);
    void materialize_pixel_block();
    // Port: sky_glow (enhancements/tweaks.hpp): the last material exposure (410F4F, 1..255) and
    // the 320x240 step of the glare capture (0: none).
    std::uint32_t sky_exposure{1},sky_reduce_half{};
    std::uint32_t arcade_glow_shader{};
    // Port-owned sampler policy cache, outside the original material words.
    // Arcade bump maps retain authored filtering while scenery may use anisotropy.
    std::uint32_t authored_sampler_mask{};
    std::uint32_t sampler_filters_dirty{7u};
    // Typed model queues compute their own object transforms without updating the legacy slots.
    bool typed_world_pending{};
    bool arcade_cube_sampler_active{};
    // Packed constants follow the current material's ownership, including
    // retained PC objects inside a bank using arcade geometry.
    bool arcade_combiner_constants{};
    std::array<std::uint32_t,6> arcade_cube_sampler_saved{};
    // Immutable blur coordinates, local to this renderer. The original x87
    // accumulation is rebuilt when parameters, precision or base quad change.
    // Render targets, pixels and per-frame blend/exposure stay live.
    struct GlareBlurGeometry {
        std::array<std::uint32_t,6> key{};
        std::array<std::uint8_t,0xd0> base{};
        std::vector<std::array<std::uint8_t,0xd0>> quads;
        bool valid{};
    } glare_blur_geometry;
private:
    friend struct PcSceneContinuation;
    render_state::PixelPipeline& pixel_for_direct_scene(){return *overlay<render_state::PixelPipeline>(RangePixel);}
    bool pixel_block_deferred_{};unsigned pixel_block_slot_{};
    PcPixelShapeCache::Constants pixel_block_constants_{};
    // Index in `ranges` of each named range (constructor order).
    enum : std::size_t { RangePass=0,RangeMaterial=1,RangePixel=3,RangeAnimation=4,RangeReflection=5,RangeShader=6,
                         RangeView=7,RangeTransform=8,RangeShaderVersion=9 };
    template<class T> T* overlay(std::size_t k){render_worker_fence();return reinterpret_cast<T*>(ranges[k].words.data());}
};
// Loaded model data the flush reads through entry fields.
struct PcFlushBank {
    PcPmtResources* resources{};  // system section (+ device handles), texture table
};
struct PcStaticMaterialScratch;
struct PcTypedReflectionCube;
#if OR2_GAMEPLAY_DIAGNOSTICS || defined(__SWITCH__)
struct PcColourListValue {std::uint32_t key{},alternate{};};
#endif
struct PcFlushContext {
    PcSceneServices& device;
    PcRenderGlobals& g;
    // 448810: loaded bank of a resource ID (nullptr when not loaded).
    std::function<PcPmtResources*(std::uint32_t resource)> bank;
    // 408C80 colour lists: alternative texture ID for (list, key, index);
    // false when the list has no entry for key.
    std::function<bool(std::uint32_t list,std::uint32_t key,std::uint32_t index,std::uint32_t& alt)> colour_alt;
    std::uint32_t queue_tag{};    // identifies the flushed queue's matrix pool
    // The game matrix stack (89B564) for 405F00's view z (per-primitive draws); none: identity.
    driving::PcMatrixStack* matrices{};
    GoalRenderTrace::Frame* goal_trace{};
    // Provider contract: material/colour data and device texture handles remain
    // immutable during a serial flush. Bank/colour callbacks are pure, have no
    // observable side effects and return immutable answers; their invocation
    // count may be reduced. Unknown/mutating providers leave this disabled.
    bool material_programs_safe{};
    // Loader-owned VB/IB bytes, original index_sources and prepared geometry
    // metadata (including owned compact strips) stay immutable
    // throughout this serial flush. A live handle alone does not prove that a
    // custom provider has not rewritten the buffer after its original upload.
    bool surface_buffers_safe{};
    const PcShaderCache* shader_cache{};
    PcPreparedRecipeController* prepared_recipes{};
    PcStaticMaterialScratch* static_material_control{}; // Scene-owned serial CPU scratch
    // Scene authorizes only its ordinary gameplay16/18 frame with an RAII
    // lifetime; defaults and explicit photo passes retain original constants.
    bool native_render_light_allowed{};
    // Set by the owning scene only for ordinary serial gameplay frames.
    bool persistent_course_allowed{};
    // Main issues a value; async405890 captures it before this frame scope ends.
    PcNativePassTraversalFrame native_pass_traversal_frame;
    // Set ONLY on the scoped, copied context executing on traversal itself.
    bool native_pass_traversal_active{};
    // An async Flush owns immutable colour answers captured from a provider
    // with the serial contract above. This grants only colour lookup reuse;
    // it does not authorize serial material programs or native admission.
    bool colour_provider_snapshot_safe{};
#if OR2_GAMEPLAY_DIAGNOSTICS
    // Synchronous logical-instance observer for native producer qualification.
    // Empty during ordinary gameplay and console timing windows.
    std::function<void(const pmt_records::DrawEntry&,std::uint32_t draw)> native_course_observe;
    const std::uint32_t* compatibility_trace_layer{};
#endif
    // The scene owner can supply a prepared typed queue route for this exact
    // render boundary. The route owns its refusal reporting.
    std::function<bool(PcFlushContext&,const PcRenderQueue&,const std::vector<std::uint32_t>&)> typed_model_flush;
    // The car reflection producer owns this face destination for the serial flush scope.
    const render::typed::PassDesc* typed_destination{};
    struct PendingTargetClear {
        render::typed::PassDesc& pass;
        bool merged_with_draw{};
        void consume() noexcept;
    };
    PendingTargetClear* typed_pending_clear{};
    struct CompatibilityDestination {
        void* owner{};
        void (*bind)(void*){};
        void ensure() const {if(bind)bind(owner);}
    } compatibility_destination;
    std::shared_ptr<PcTypedReflectionCube> owned_reflection;
    bool* typed_destination_failed{};
#if OR2_GAMEPLAY_DIAGNOSTICS || defined(__SWITCH__)
    // A known colour provider can capture every possible answer for one
    // list, bank and colour index while the live source is still available.
    std::function<void(std::uint32_t list,std::uint32_t id_high,std::uint32_t index,
        std::vector<PcColourListValue>&)> capture_colour_list;
#endif
#if OR2_GAMEPLAY_DIAGNOSTICS
    // A clear bit proves that no key in the list maps to that bit.
    std::function<std::uint64_t(std::uint32_t list)> colour_list_key_mask;
#endif
};
#if OR2_GAMEPLAY_DIAGNOSTICS
inline std::uint64_t pc_colour_list_key_bit(std::uint32_t key){
    return 1ull<<((key*0x9e3779b9u)>>26u);
}
template<class ReadWord>
std::uint64_t pc_colour_list_key_mask(std::uint32_t list,ReadWord read){
    std::uint64_t mask=0u;
    for(std::uint32_t address=list;;address+=4u){
        const auto entry=read(address);
        if(!entry)return mask;
        mask|=pc_colour_list_key_bit(read(entry));
    }
}
#endif
#if OR2_GAMEPLAY_DIAGNOSTICS || defined(__SWITCH__)
template<class ReadWord>
void pc_capture_colour_list(std::uint32_t list,std::uint32_t id_high,std::uint32_t index,ReadWord read,
        std::vector<PcColourListValue>& answers){
    for(std::uint32_t address=list;;address+=4u){
        const auto entry=read(address);
        if(!entry)return;
        // A key of the form slot | id_high must contain all id_high bits.
        const auto key=read(entry);
        if((key&id_high)!=id_high)continue;
        bool duplicate=false;
        for(const auto& answer:answers)if(answer.key==key){duplicate=true;break;}
        if(!duplicate)answers.push_back({key,read(entry+index*4u)});
    }
}
#endif
// 408C80 colour lists of the EXE (64D120 per car model: NULL-terminated
// pointer lists of {texture ID, alternatives...}): entry[index] for key.
bool pc_colour_list_alt_408c80(std::uint32_t list,std::uint32_t key,std::uint32_t index,std::uint32_t& alt);
// 4499E0: quick sort of entry indices by the depth float (entry +00).
void render_queue_sort_4499e0(const PcRenderQueue&,std::vector<std::uint32_t>& order,std::int32_t lo,std::int32_t hi);
// 405890 over `order` (queue entry indices in the PC pointer-array order).
void render_queue_flush_405890(PcFlushContext&,PcRenderQueue&,const std::vector<std::uint32_t>& order);
#if OR2_GAMEPLAY_DIAGNOSTICS
// Host qualification: the fixture draws from the image at each DIP, then this
// boundary performs the single final handoff. Never used by a normal game.
void render_queue_state_image_qualification(PcFlushContext&,PcRenderQueue&,const std::vector<std::uint32_t>&,PcRenderStateImage&);
#endif
// Port (render_worker.hpp): 405890 as a render worker command over copies of the queue, the
// colour-list answers and the game stack's top matrix (the worker must run: render_worker_running()).
void render_queue_flush_405890_async(PcFlushContext&,const PcRenderQueue&,std::vector<std::uint32_t> order,
    const driving::PcMatrixStack* game_stack=nullptr,std::vector<PcRenderQueue::Undo> undo={});
// 4052C0: flush the opaque queue (insertion order), undo the 4056D0
// overrides in reverse order, empty the queue and set 8999B0 = 1.
void render_queue_flush_4052c0(PcFlushContext&,PcRenderContext&);
// 410F90: matrix into device slot 95D860+slot*40 and its constant updates.
void render_set_matrix_410f90(PcFlushContext&,const std::array<float,16>& m,std::uint32_t slot);
// 95DBA0, 410FF0's inverse view: the main thread's mirror while the render worker runs (no fence), else the globals.
std::array<float,16> render_inverse_view_95dba0(PcFlushContext&);
// The texture-stage pieces of the material code the course passes
// (40BF10 .. 40C8D0) apply directly to the renderer state.
struct PcRenderStageOps {
    PcFlushContext& c;
    void mode_40b800(std::uint32_t stage,std::uint32_t mode);
    void colour_40b710(std::uint32_t stage,std::uint32_t op,std::uint32_t arg);
    void alpha_40b7b0(std::uint32_t stage,std::uint32_t op,std::uint32_t arg);
    void alpha_default3(std::uint32_t stage);                 // inline alpha mode 3 (temp, 0x10301010)
    void constants_40b4b0(std::uint32_t a,std::uint32_t stage,std::uint32_t b);
    void bound(std::uint32_t stage,std::uint32_t value);      // 89B5FC + stage*0x10 (dirty when it changes)
    // 95DED4[stage] = type, then 411230(mode, stage).
    void texture_matrix_411230(std::uint32_t mode,std::uint32_t stage,std::uint32_t type);
    void sampler(std::uint32_t stage,std::uint32_t type,std::uint32_t value);   // get, compare, set
};
// 4116F0 (from 4114E0): object `index` of a loaded bank drawn at once (its node
// matrices multiplied onto the stack and loaded by 411060, 410680 shaders,
// DrawIndexedPrimitive per draw record); false when index >= the object count.
bool pmt_object_draw_4116f0(PcFlushContext&,PcPmtResources& bank,std::uint32_t index,driving::PcMatrixStack&,bool sun_query=false);
// Port: an object's root node bounding sphere (PmtNode +04 / +10); false for an index past the bank.
bool pmt_object_bounds(PcPmtResources& bank,std::uint32_t index,float centre[3],float& radius);
// 4044F0 / 404540: pass records 897D30.
void render_pass_record_4044f0(PcRenderGlobals&,std::uint32_t pass,std::uint32_t a1,std::uint32_t a2,std::uint32_t a3,std::uint32_t a4);
// 404540: pass defaults of the current layer (448DA0 = 7D25F0).
void render_pass_defaults_404540(PcRenderGlobals&,std::uint32_t layer_7d25f0);
// Light API: 410740 reset, 410710 ambient 95DC30, 4107A0 add a light
// (0x94-byte record: +00 enabled, +04 kind 1/2/3, +08 diffuse, +28 ..., +50..+68
// attenuation/cone, +90 specular power).
void render_lights_reset_410740(PcFlushContext&);
void render_light_ambient_410710(PcFlushContext&,const std::array<float,4>&);
void render_light_add_4107a0(PcFlushContext&,driving::Bytes desc);
// 40D840 (via 40EB59: byte 79FCCA): when (flags & 3) == 2 and env != -1,
// 40D870 fog render states from 7D3A10+env*0x1C, 40DD70 light colours
// 95DC20/95DC30 and 40DB80 lights 0..4 (899B98+env*0xA0, 89A138/89A1D8 and
// 899D78/899E18 + env*0x140): LightEnable/SetLight and 4107A0 each.
struct PcEnvironmentRenderTables {
    driving::Bytes lights_899b98{nullptr,0}; // 0x960 bytes, 899B98..89A4F8
    driving::Bytes fog_7d3a10{nullptr,0};    // 0x54 bytes, three 0x1C fog records
    std::uint8_t pixel_fog_740c88{};// non-zero: table fog density modes
};
void render_environment_40d840(PcFlushContext&,std::int32_t env,std::uint8_t flags_79fcca,const PcEnvironmentRenderTables&);
// 4089A0: environment matrix 95C018 (inverse of 7D2DA0 for environment 1,
// identity otherwise; D3DX leaves it unchanged for a singular matrix), then
// 408A80 (95BF98).
void render_environment_matrix_4089a0(PcFlushContext&,std::int32_t env,const std::array<float,16>& matrix_7d2da0);
// 40F6B0: renderer globals and constants at device setup.
void render_state_init_40f6b0(PcFlushContext&);
// 408880: render states back to the layer defaults (404540, 404600(0),
// FOGENABLE saved in 89A54C, 408F90 and 409430 of stages 0..2 with 0x22400).
void render_reset_states_408880(PcFlushContext&,std::uint32_t layer_7d25f0);
// 40AC60: pixel pipeline state 89B5B4..89BD48 at device setup (40AF40 fixed
// pixel shaders: 420B00 five into 89B5B8.., the table 73DBE4 six into 89B5CC..).
void render_pixel_state_init_40ac60(PcFlushContext&);
// 420B80: 64x64 normalisation cube map (X8R8G8B8, managed) into out;
// returns the PC HRESULT (0, or 0x80004005 when the cube cannot be created).
std::uint32_t render_normal_cube_420b80(PcFlushContext&,std::uint32_t edge,std::uint32_t& out);
void pc_normal_cube_face(std::uint32_t edge,std::uint32_t face,std::uint32_t* texels);
// 404250: renderer initialisation after the device is created (40E4B0).
// Render/texture-stage defaults (incl. 4041E0 alpha test >= 0), 404540,
// 404600(0), 40F6B0, 405160 (the queues), 4083F0 (stage defaults, 40AC60,
// 420B80 cube 89A548, 408880, the matrices 95BF98/95BFD8/95C018), 4227C0
// (shadow depth surface 95AFCC, texture 95AFC8 and its surface 95AFC4) and
// the 8999A0..8999AC / 860D28..860EB8 / 893D20 words.
// Returns the device gaps met (0 on a complete device): bit 0 the cube map
// could not be created (89A548 unchanged, as on the PC), bit 1 the shadow
// texture could not be created (the PC would dereference null in 4227C0; the
// port skips GetSurfaceLevel and reports it instead).
enum : std::uint32_t { RendererInitNoCube=1u, RendererInitNoShadowTexture=2u };
// Host census (tools/host/pc_shader_census): every material of every object
// of a loaded bank through 408C80 after 408AF0 / 404600(0) (textures, stages,
// the 40B0C0 combiner and the 40B200 pixel shader linker), as 404700 sets a
// material before drawing it.
void render_material_census(PcFlushContext&,std::uint32_t resource);
std::uint32_t renderer_init_404250(PcFlushContext&,PcRenderContext& queue,std::uint32_t layer_7d25f0);
}
