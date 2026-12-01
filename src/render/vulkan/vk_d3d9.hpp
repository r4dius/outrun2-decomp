#pragma once
#include "platform/goal_render_trace.hpp"
#include "vk_cpu_profile.hpp"
#include "vk_context.hpp"
#include "enhancements/fsr.hpp"
#include "enhancements/hud_widescreen.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "render/native_scene_transport.hpp"
#include <map>
#include <unordered_set>

namespace outrun::render::typed {struct ReflectionAliases;}
namespace outrun::render {
// Recovered vertex/pixel programs run on Vulkan. The CPU interpreter remains
// a fallback/reference; game-facing handles/state stay with the common device.
class VulkanD3D9Device final: public platform::PcSoftD3D9Device {
public:
    float diagnostic_side()const override;
    // Per-frame shaded-pixel counts (the exit report's pixels=): every draw in an occlusion
    // query and a wait for the GPU at the end of each frame, so only on request
    // (OR2_VK_FRAME_QUERIES=1; never on PS5).
    static bool default_frame_queries();
    bool two_sided_stencil_supported()const override;
    VulkanD3D9Device(vulkan::Context&,unsigned width,unsigned height,bool frame_queries=default_frame_queries());
    ~VulkanD3D9Device()override;
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    void draw_primitive_up(std::uint32_t,std::uint32_t,const void*,std::uint32_t)override;
    void clear(std::uint32_t,std::uint32_t,float,std::uint32_t)override;
    void unlock_rect(std::uint32_t)override;
    void release(std::uint32_t)override;
    // The GPU resources of created textures / buffers made ahead (vulkan::Context::prepare_*).
    std::uint32_t create_texture_from_file(const platform::PcTextureFileRequest&)override;
    bool make_texture_resident(std::uint32_t)override;   // render/d3d9_relay.hpp
    bool texture_resident_ready(std::uint32_t)override;
    bool keep_compressed(const platform::PcDdsTexture&)const override;
    bool keep_cpu_texels_{vulkan::env("VK_RGBA_TEXTURES")!=nullptr};   // OR2_VK_RGBA_TEXTURES: the copies kept, as before
    std::uint32_t create_vertex_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t create_index_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t create_immutable_geometry(const platform::PcImmutableBufferSource&,bool)override;
    bool msaa_available(unsigned samples)const{return context_.samples_available(samples);}
    bool transparency_sample_available()const{return context_.sample_shading();}
    // Large buffers (the course sections' geometry) are copied into their GPU buffer ahead, after the
    // unlock, on the context's preparing thread; a new lock waits for or cancels that copy.
    std::uint8_t* lock(std::uint32_t handle,std::uint32_t offset,std::uint32_t size,std::uint32_t flags)override;
    void unlock(std::uint32_t handle)override;
    void query_issue(std::uint32_t,std::uint32_t)override;
    std::uint32_t query_get_data(std::uint32_t,std::uint32_t&)override;
    double occlusion_sample_density()override;
    void begin_frame(); void end_frame(); void finish_scene();
    // Typed renderer seam (vk_typed.hpp, the replacement of this device's draw path): the scene's back-buffer target
    // (multisampled or FSR images when those are live) and the PC-screen size it maps; false outside a frame.
    bool typed_back_buffer(vulkan::Target& target,vulkan::Texture& resolve_target,
                           unsigned& pc_width,unsigned& pc_height)const;
    // The typed 2D layer's placement (PassDesc::ui_layer): set_ui_rect's widescreen 4:3 rectangle and full-width HUD.
    bool typed_ui_rect()const{return ui_rect_;}
    bool typed_ui_full()const{return ui_full_;}
    vulkan::Texture typed_sampled_image(std::uint32_t handle);
    const platform::PcTextureFileRequest* deferred_native_texture(std::uint32_t);
    bool attach_native_texture(std::uint32_t,const vulkan::Texture&);
    vulkan::Texture typed_depth_image(std::uint32_t surface){return depth(surface);}   // a depth surface (target import)
    typed::ReflectionAliases retain_reflection_images(vulkan::Texture cube,vulkan::Texture depth);
    bool fsr_available()const;
    bool fsr4_available()const;
    bool dlss_available()const;   // NVIDIA DLSS (OR2_DLSS_VULKAN)
    bool set_fsr(const enhancements::FsrSettings&);
    void log_fsr_timing()const;
    void set_fsr_camera(float near_z,float far_z,float fov,bool cut=false);
    void resize_back_buffer(unsigned width,unsigned height);
    // The glare copies (414E50 / 4152E0): GetBackBuffer + StretchRect on the
    // GPU images (the inherited versions copy the CPU device's pixels).
    void stretch_rect(std::uint32_t src,const std::int32_t* src_rect,std::uint32_t dst,const std::int32_t* dst_rect,std::uint32_t filter)override;
    // `full`: the 2D layer spans the whole width as the PC units [-side, 640 + side]
    // (the 16:9 race HUD, enhancements/hud_widescreen.hpp); otherwise it is clipped to 4:3.
    void set_ui_rect(bool on,bool full=false){ui_rect_=on;ui_full_=on&&full;}
    void set_fxaa(bool on){fxaa_=on;}
    void set_msaa(unsigned samples){msaa_=samples==2||samples==4?samples:1;}
    vulkan::Texture back_texture()const{return back_;}
    bool frame_generation_available()const;
    bool frame_generation_enabled()const;
    // DLSS Frame Generation's largest factor on this device (0: none; 2, 3 or 4).
    unsigned dlss_generation_max()const;
    // The frames generated this frame (shown before the rendered one, in order): 0 .. 3.
    unsigned generated_count()const;
    void prepare_upscaler();   // vk_fsr.inc: the selected upscaler built before any race frame
    unsigned late_pipelines()const{return context_.late_pipelines();}   // vk_context: built outside the warm-ups
    // Development: the D3D9 draws issued while a race scene is up (indexed, DrawPrimitiveUP), for the typed route's
    // coverage (what still goes through this device).
    std::array<std::uint64_t,2> compat_race_draws()const{return compat_race_draws_;}
    std::array<std::uint64_t,2> compat_race_draws_{};
    // Development (OR2_VK_COMPAT_CENSUS): the race UP draws left, by type/FVF/stride/shaders/target/texture size.
    std::map<std::string,std::uint64_t> compat_census_;bool compat_census_on_{std::getenv("OR2_VK_COMPAT_CENSUS")!=nullptr};
    const std::map<std::string,std::uint64_t>& compat_census()const{return compat_census_;}
    // Frames shown per rendered frame while frame generation runs: 2 (FSR), 2 .. 4 (DLSS).
    unsigned frame_generation_factor()const{
        return fsr_requested_.version==enhancements::FsrVersion::Dlss?std::clamp(unsigned(fsr_requested_.frame_generation_factor),2u,4u):2u;}
    vulkan::Texture generated_texture(unsigned index=0)const;
#ifdef OR2_VK_TEST_HOOKS
    void fsr_test_previous_frame_now();
    void fsr_test_previous_frame_time(float delta_ms);
    void fsr_test_capture(const char* directory,unsigned frame);
    void fsr_test_fail_initialization(){fsr_test_fail_=true;}
    vulkan::Texture fsr_test_motion()const;
    vulkan::Texture fsr_test_depth()const;
    vulkan::Texture fsr_test_reactive()const;
#endif
    vulkan::Context::RecordingStats recording_stats()const{return context_.recording_stats();}
    std::uint64_t gpu_nanoseconds()const{return context_.gpu_nanoseconds();}
    unsigned presentation_width()const{return back_->width;}
    unsigned presentation_height()const{return back_->height;}
    std::uint32_t fxaa_passes{},msaa_resolves{};
    std::uint64_t submitted_draws{};
    std::uint64_t fsr_history_allocations{},fsr_history_reuses{};
    std::uint64_t native_vertex_draws{};
    std::uint64_t vertex_prepare_ns{},command_record_ns{};
    std::uint64_t timed_frames{};
    vulkan::CpuPreparationProfile cpu_preparation_profile;
    std::uint64_t index_range_hits{},index_scan_count{};
    void trace_menu_vertices(unsigned draws){menu_trace_draws_=draws;}
    void set_draw_profiling(bool enabled){draw_profiling_=enabled;}
    // Direct native scene submission (vk_native_scene.hpp); refuses every scene until enabled.
    platform::native_course_api::Transport* native_course_transport()override;
private:
    platform::GoalRenderTrace::Frame* goal_trace_frame_{};
    // Direct native scene (render/native_scene_transport.hpp): the transport and its device hooks.
    friend class NativeSceneDeviceTransport<VulkanD3D9Device>;
    NativeSceneDeviceTransport<VulkanD3D9Device>* scene_transport_{};   // detached, not destroyed, with the device
    void native_scene_draw(std::int32_t base,std::uint32_t vertices,std::uint32_t start,std::uint32_t count);
    static bool native_scene_enabled(){static const bool on=vulkan::env("NATIVE_SCENE")!=nullptr;return on;}   // OR2_VK_NATIVE_SCENE: test switch
    static bool native_scene_skip(){static const bool on=vulkan::env("NATIVE_SCENE_SKIP")!=nullptr;return on;}   // negative control
    bool native_scene_live(std::uint32_t handle){return object(handle)!=nullptr;}
    void native_scene_swapped(){}   // flush() reads the logical arrays for every draw
    // Registration: the draw takes the GPU vertex path (prepare_native) for every animation frame.
    bool native_scene_check(std::uint32_t vs,std::uint32_t declaration,std::uint32_t index_buffer,const std::array<std::uint32_t,4>& vertex_buffers,
        std::uint32_t frames,std::uint32_t stride,std::int32_t base,std::uint32_t vertices,std::uint32_t start,std::uint32_t count);
    bool native_scene_ready()const;   // commit: targets and switches allow the GPU vertex path
    bool native_check_only_{};        // prepare_native for native_scene_check: no target condition
#ifdef OR2_VK_TEST_HOOKS
    friend struct VulkanVertexTestAccess;
#endif
    // CPU vertex translation is local to this backend. Reuse an index cache
    // across draws, but invalidate its entries on every draw/state change.
    std::uint32_t prepare_indexed(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t);
    bool prepare_vertex(std::uint16_t,std::int32_t,const platform::PcShaderProgram&,const platform::pc_shader::V4*,Vertex&);
    void clipped_triangle(const Vertex&,const Vertex&,const Vertex&);
    bool prepare_native(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t);
    bool prepare_rhw(std::uint32_t,std::uint32_t,const void*,std::uint32_t);
    // DrawPrimitiveUP with an XYZ FVF and a recovered vertex program (the car's stencil shadow
    // volumes 421A90) on the GPU vertex path: the vertices in an upload slice, drawn without indices.
    bool prepare_up_native(std::uint32_t,std::uint32_t,const void*,std::uint32_t);
    void prepare_points(std::uint32_t,const void*,std::uint32_t);
    const std::shared_ptr<vulkan::Buffer>& geometry(std::uint32_t,unsigned slot);
    void invalidate_geometry(std::uint32_t);
    std::unordered_map<std::uint32_t,std::shared_ptr<vulkan::Buffer>> geometry_;
    struct GeometryRef {std::uint32_t handle{};const std::shared_ptr<vulkan::Buffer>* owner{};};
    std::array<GeometryRef,5> geometry_refs_{};
    bool preparation_cache_{!vulkan::env("VK_PREP_CACHE_OFF")}; // same-executable diagnostic A/B
    std::unordered_set<std::uint32_t> filling_;   // buffers whose copy ahead may be queued (prepare_fill)
    struct IndexRange {unsigned low{},high{};};
    std::unordered_map<std::uint32_t,std::unordered_map<std::uint64_t,IndexRange>> index_ranges_;
    std::uint32_t last_index_handle_{};
    std::unordered_map<std::uint64_t,IndexRange>* last_index_ranges_{};
    // Shader/declaration mapping is immutable. Buffer addresses, offsets,
    // strides and bounds remain dynamic and are checked on every draw.
    struct NativeLayout {
        std::array<std::int32_t,33> blobs{};
        std::array<std::array<std::uint32_t,3>,16> attributes{};
        std::array<unsigned,4> ends{};unsigned stream_mask{};
    };
    std::unordered_map<std::uint64_t,NativeLayout> native_layouts_;
    std::uint64_t last_native_layout_key_{};const NativeLayout* last_native_layout_{};
    vulkan::PipelineState native_state_{};
    std::uint64_t native_state_layout_key_{};
    std::int32_t native_base_{};
    std::uint32_t native_start_{},native_count_{};
    bool native_vertices_{};unsigned native_stream_mask_{};
    bool native_up_{};vulkan::Slice native_up_vertices_{};   // prepare_up_native: the draw's vertices
#ifdef OR2_PS5_PAYLOAD
    bool sample_draw_times_{},draw_profiling_{};unsigned diagnostic_frames_{};
#else
    bool sample_draw_times_{true},draw_profiling_{true};
#endif
    unsigned menu_trace_draws_{};
    struct InputBinding {const std::vector<std::uint8_t>* bytes{};std::size_t offset{};std::uint32_t stride{};unsigned type{},registers{};};
    std::vector<InputBinding> inputs_;
    std::vector<Vertex> indexed_vertices_;
    std::vector<std::uint32_t> vertex_epochs_;
    std::uint32_t vertex_epoch_{};
    void raster(const Vertex*,unsigned)override;
    // A small adapter key identifies an immutable shader/declaration plus
    // every Vulkan pipeline field. Context owns all returned pipelines, so
    // this cache holds no D3D resources and survives ordinary frame fences.
    using DrawPipelineKey=std::array<std::uint32_t,48>;   // a multiple of 4 (DrawPipelineHash)
    struct DrawPipelineHash {
        std::size_t operator()(const DrawPipelineKey& key)const noexcept {
            std::uint64_t a=0xcbf29ce484222325ull,b=0x9e3779b185ebca87ull;
            std::uint64_t c=0xc2b2ae3d27d4eb4full,d=0x165667b19e3779f9ull;
            constexpr std::uint64_t prime=1099511628211ull;
            for(unsigned i=0;i<key.size();i+=4){
                a=(a^key[i])*prime;b=(b^key[i+1])*prime;
                c=(c^key[i+2])*prime;d=(d^key[i+3])*prime;
            }
            auto h=a^(b<<13|b>>51)^(c<<29|c>>35)^(d<<47|d>>17);
            h^=h>>33;h*=0xff51afd7ed558ccdull;return std::size_t(h^(h>>33));
        }
    };
    std::unordered_map<DrawPipelineKey,VkPipeline,DrawPipelineHash> draw_pipelines_;
    DrawPipelineKey last_draw_pipeline_key_{};VkPipeline last_draw_pipeline_{};
    std::uint64_t draw_pipeline_hits_{},draw_pipeline_misses_{};
    VkPipeline draw_pipeline(const platform::PcShaderProgram*,unsigned temporal,unsigned transparency,const vulkan::Target&);
    void flush(vulkan::CpuPreparationProfile::Sample* sample=nullptr); const vulkan::Texture& texture(std::uint32_t);vulkan::Texture depth(std::uint32_t);
    vulkan::Target target();
    vulkan::Context& context_;
    vulkan::Texture back_,back_depth_,msaa_colour_,msaa_depth_,fxaa_copy_,dummy2d_,dummycube_;
    std::unordered_map<std::uint32_t,vulkan::Texture> images_,depths_;
    // Sampler handles belong to Context for its whole lifetime. Most stages
    // keep the same state across draws: skip six tree lookups per draw while
    // still detecting direct recovered-state writes and mip-count changes.
    struct SamplerCache {std::array<std::uint32_t,14> state{};unsigned levels{};VkSampler handle{};};
    std::array<SamplerCache,6> sampler_cache_{};
    std::vector<Vertex> batch_; bool batch_rhw_{},ui_rect_{},fxaa_{},scene_finished_{},msaa_live_{},frame_open_{};
    bool ui_full_{},layer_2d_{};   // layer_2d_: the 2D layer started (finish_scene); pretransformed draws before it belong to the 3D scene
    // Port: shader catalogue (pc_soft_d3d9.hpp): the pipeline-relevant options and the
    // back-buffer variants (scene: multisampled / upscaled; the 2D layer after it).
    std::uint64_t warm_key()const override;
    unsigned catalogue_back_modes()override;
    void catalogue_back_mode(int mode)override;
    bool back_saved_{},saved_msaa_live_{},saved_layer_2d_{},saved_scene_finished_{};
    // The scene variants the warm replays (every MSAA count the device has, each transparency mode),
    // its own small multisampled targets per count, and the frame's ones put back after it.
    struct WarmScene {unsigned samples;std::uint8_t transparency;};
    std::vector<WarmScene> warm_scenes_;
    std::map<unsigned,std::pair<vulkan::Texture,vulkan::Texture>> warm_targets_;
    vulkan::Texture saved_msaa_colour_,saved_msaa_depth_;unsigned saved_msaa_{};std::uint8_t saved_transparency_{};
    bool ui_draw()const{return (enhancements::ui_layer_full_frame()||(ui_rect_&&(layer_2d_||enhancements::ui_layer_flush())))&&colour_target_==BackBuffer;}
    // transparency_supersampling (enhancements/tweaks.hpp) for the draw being recorded: 0 off,
    // 1 per-sample alpha test, 2 alpha-to-coverage; only a real alpha test (not ALWAYS / >= 0)
    // on the multisampled scene.
    unsigned transparency_mode()const;
    float ui_side()const;          // PC units added on each side of a full-screen pretransformed draw on the full-width 2D layer
    unsigned msaa_{1},gpu_active_queries_{};std::uint64_t frame_samples_{};bool frame_queries_{};
    // D3D9 occlusion queries over per-draw Vulkan queries. Results arrive when
    // the recordings holding their draws retire; GetData reports S_FALSE until
    // then, as on the PC, so the scene never waits for the GPU mid-frame.
    struct Query {bool active{},ended{};std::uint32_t generation{},outstanding{};std::uint64_t total{};std::uint32_t result{};bool ready{};};
    std::map<std::uint32_t,Query> gpu_queries_;
    struct QueryDraw {std::uint64_t epoch{};unsigned index{};std::uint32_t handle{},generation{};};
    std::vector<QueryDraw> query_draws_;
    struct FsrState;std::unique_ptr<FsrState> fsr_;
#ifdef _WIN32
    std::unique_ptr<FsrState> fsr_spare_; // One prior PC upscaler for quick menu toggles.
#endif
    enhancements::FsrSettings fsr_requested_;bool fsr_failed_{},fsr4_failed_{},dlss_failed_{},generation_failed_{},dlss_generation_failed_{};
#ifdef OR2_VK_TEST_HOOKS
    bool fsr_test_fail_{};
#endif
    std::array<float,3> fsr_camera_{0.1f,1000.f,1.f};bool fsr_cut_{};
    void begin_fsr();bool finish_fsr();
    unsigned retire_listener_{};
    void retire_queries(std::uint64_t epoch,const std::vector<std::uint64_t>& samples);
};
}
