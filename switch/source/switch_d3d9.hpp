#pragma once
#include <atomic>
#include <deque>
#include <mutex>
#include <unordered_map>
// PcD3D9Device on deko3d: the Direct3D 9 subset the ported PC renderer calls
// (pc_render_flush / pc_pmt_loader), drawn with the generated shader
// ubershaders (pc_vs_uber, pc_ps14_uber, pc_ps11_uber; tools/generate_pc_shaders.py).
//  * buffers: persistently mapped GPU memory (Lock returns the CPU address);
//  * textures: DDS levels per D3DX rules (pc_dds), BC1/2/3 uploaded as is,
//    cube maps as 6-layer images; image/sampler descriptors in growing pools;
//  * vertex input: declaration elements mapped to the v registers declared
//    by the vertex shader (D3DCOLOR as BGRA unorm, UBYTE4 as uscaled);
//  * render states: cull, depth, blend, colour write, depth bias; alpha test
//    and fog in the pixel ubershader epilogue; D3D9 clip-space conventions
//    (y flip, half-pixel offset) in the vertex ubershader.
// Draws are recorded between begin_frame() and end_frame() into the caller's
// command buffer, which already has the render target bound.
#include "platform/pc_d3d9_state.hpp"
#include "platform/pc_dds.hpp"
#include "platform/glow_capture.hpp"
#include "platform/pc_shader_programs.hpp"
#include "platform/gpu_free_ranges.hpp"
#include "platform/pc_surface_index_validation_cache.hpp"
#include "render/typed_policy.hpp"
#include "switch_render_options.hpp"
#include "switch_sampler_key.hpp"
#include "switch_surface_batch.hpp"
#include "switch_up_viewport.hpp"
#include "switch_world_early.hpp"
#include "switch_native_course.hpp"
#include "render/native_scene_transport.hpp"
#include "switch_prepared_pass.hpp"
#include "switch_native_pass_write_guard.hpp"
#include "switch_ffp_observed_up.hpp"
#include "switch_pixel_uniform_usage.hpp"
#include "switch_texture_format.hpp"
#include "switch_typed_resources.hpp"
#include <array>
#include <string>
#include <vector>
#ifdef __SWITCH__
#include <deko3d.h>
#endif
namespace outrun::switch_runtime {
#ifdef __SWITCH__
class SwitchNativePassBackend;   // whole-pass native endpoint (work/switch-native-pass)
class SwitchNativePassHolder;
class SwitchD3D9Device final:public platform::PcD3D9StateDevice {

    template<class> friend class SwitchUpViewport;
public:
    bool two_sided_stencil_supported()const override{return true;}
    platform::PcPreparedRecipeSupport prepared_recipe_support()const noexcept override{
        return {platform::PcPreparedRecipeStateSettersNoThrow,nullptr,0};
    }
    bool initialize(DkDevice device,DkQueue queue,std::string& error);
    void shutdown();
    // The PC screen (pc_w x pc_h, 640x480) is drawn into the framebuffer
    // rectangle (vx, vy, vw, vh); D3D9 viewports are scaled into it.
    // Descriptor sets and uniform-buffer bindings of begin_frame, again (after a
    // pass recorded by the renderer in the same command buffer, e.g. FXAA).
    void rebind_frame_resources();
    bool requires_native_renderer()const noexcept{
        if constexpr(render::typed::native_renderer_required)return true;
        return native_only_probe_;
    }
    // Typed renderer seam (switch_typed_frame.hpp, the replacement of this device): the frame being recorded on this
    // thread (false outside begin_frame/end_frame), and the rebinding of this device's state after a typed pass.
    bool typed_frame_context(DkCmdBuf& cmd,const DkImage*& colour,const DkImage*& depth,DkMsMode& ms,std::uint32_t rect[6],
                             unsigned& slot,std::uint64_t& serial)const{
        if(!cmd_)return false;cmd=cmd_;colour=fb_colour_;depth=fb_depth_;ms=fb_ms_;
        rect[0]=fb_x_;rect[1]=fb_y_;rect[2]=fb_w_;rect[3]=fb_h_;rect[4]=fb_pc_w_;rect[5]=fb_pc_h_;slot=slot_;serial=frame_serial_;return true;}
    bool typed_smoke_pending()const{return half_open_;}
    void typed_pass_restore(bool stencil_written,bool shader_bindings_changed);
    void begin_frame(DkCmdBuf cmd,std::uint32_t vx,std::uint32_t vy,std::uint32_t vw,std::uint32_t vh,
                     std::uint32_t pc_w=640,std::uint32_t pc_h=480);
    void clear(std::uint32_t argb,float depth,bool colour,bool zbuffer);
    void clear_frame_attachments(std::uint32_t flags,std::uint32_t colour,float z,std::uint32_t stencil);
    void end_frame();
    // IDirect3DDevice9 frame calls used by the frame renderer 449050. Only
    // the back buffer and its depth buffer exist; another render target is
    // recorded as an error (no offscreen targets yet).
    void clear(std::uint32_t flags,std::uint32_t colour,float z,std::uint32_t stencil)override;
    void set_viewport(const std::uint32_t v[6])override;
    std::uint32_t get_render_target(std::uint32_t index)override{const auto h=index==0u?colour_target_:0u;add_ref(h);return h;}
    std::uint32_t get_depth_stencil_surface()override{add_ref(depth_target_);return depth_target_;}
    // The framebuffer images of the frame begin_frame starts (rebound when the
    // game returns to the back buffer after an offscreen target).
    // ms: the back buffer's sample mode (options.ini antialiasing); offscreen
    // targets (the reflection cube) always render single-sampled.
    // The renderer calls this only after the GPU is idle, before replacing scene images.
    void invalidate_frame_images(){depth_desc_image_=nullptr;colour_desc_dirty_=true;}
    void set_back_buffer(const DkImage* colour,const DkImage* depth,DkMsMode ms=DkMsMode_1x){fb_colour_=colour;fb_depth_=depth;fb_ms_=ms;}
    // Render scale / antialiasing: when the 2D layer starts, the back buffer
    // becomes the full-resolution frame (rectangle x,y,w,h, 2D range ui_x/ui_w)
    // with a cleared depth buffer; the game's viewport state is kept.
    void retarget_back_buffer(const DkImage* colour,const DkImage* depth,std::uint32_t x,std::uint32_t y,std::uint32_t w,std::uint32_t h,
                              std::uint32_t ui_x,std::uint32_t ui_w);
    // Pretransformed draws on the back buffer use this x range instead of the frame rectangle.
    void set_output_size(std::uint32_t w,std::uint32_t h){output_w_=w;output_h_=h;}
    float diagnostic_side()const override{return output_h_?std::max(0.f,(float(output_w_)*float(pc_h_)/float(output_h_)-float(pc_w_))*.5f):0.f;}
    void set_ui_rect(bool on,std::uint32_t x,std::uint32_t w){ui_rect_on_=on;ui_x_=x;ui_w_=w;}
    // Port: the UI rectangle applies from the 2D layer (42D710, set_ui_layer):
    // pretransformed draws before it belong to the 3D scene. `side` > 0: the 2D
    // layer spans the whole width as the PC units [-side, 640 + side] (the 16:9
    // race HUD, enhancements/hud_widescreen.hpp); 0 keeps it clipped to 4:3.
    void set_ui_layer(bool on){if(on)half_close();const bool was=ui_layer_;ui_layer_=on;if(on&&!was)phase_mark(3u);}
    void set_ui_side(float side){ui_side_=side;}
    std::uint32_t target_switches{};
    // After a typed pass the device's attachments are rebound only when the device records its next command that
    // needs them (ensure_targets), not at the pass's end: consecutive typed offscreen passes (the glow) no longer
    // return to the full-size back buffer between them. Development A/B: OR2_TYPED_SWITCH_EAGER_RESTORE=1.
    bool targets_deferred_{};std::uint32_t deferred_restores_{},target_switches_reported_{};
    void ensure_targets(){if(targets_deferred_){targets_deferred_=false;if(!bind_targets(true))apply_viewport();}}
    // Live-log diagnostic (every 300 frames): draws into offscreen targets (glare / sky glow,
    // reflections), the pixels they cover and the StretchRect copies.
    struct Offscreen { std::uint64_t binds{},draws{},pixels{},stretches{},stretch_pixels{}; } offscreen_;
    // GPU time per frame phase (timestamps at each target switch, the 2D layer, copies), summed
    // when the slot comes back and printed with the 300-frame line: 0 3D scene on the back
    // buffer, 1 reflection cube faces, 2 other offscreen targets (glare / sky glow), 3 2D layer,
    // 4 StretchRect copies.
    static constexpr unsigned PhaseKinds=10,MaxPhases=1024;
    unsigned phase_marks_max_{};
    std::array<std::uint64_t,4> ffp_draws_{}; // profiled: specialised, generic, generic without discard, hot subset
    void scene_class_mark();
    double phase_ms_[PhaseKinds]{};std::uint32_t phase_frames_{},phase_dropped_frames_{};
    void phase_mark(unsigned kind);
    unsigned phase_kind()const;
    void trace_ffp_fallback(bool up,const std::uint32_t* key,unsigned count);
    void set_render_target(std::uint32_t index,std::uint32_t surface)override;
    void set_depth_stencil_surface(std::uint32_t surface)override;
    static constexpr std::uint32_t BackBuffer=0xb0000001u,DepthBuffer=0xb0000002u;
    // Occlusion queries (the sun flare 4114E0 / 40CBC0), handles QueryBase + n.
    // MaxQueries: the sun's queries and the extended scenery's occlusion feedback
    // (platform/pc_scenery_occlusion.hpp: one per draw of an added node, a few frames in flight).
    static constexpr std::uint32_t QueryBase=0xb1000000u,MaxQueries=4096u;
    double occlusion_sample_density()override;
    std::uint32_t create_occlusion_query()override;
    void query_issue(std::uint32_t query,std::uint32_t flags)override;
    std::uint32_t query_get_data(std::uint32_t query,std::uint32_t& samples)override;
    std::uint32_t query_answer_frames()override{return 3u;}   // the issuing frame completed (query_get_data)
    // The bloom composite folded into the renderer's FXAA pass (g_bloom_fusion_frame): kept for this
    // frame, taken by switch_renderer's fxaa_draw (source_alpha: blend SRCALPHA + ONE, else ONE + ONE).
    bool defer_additive_composite(std::uint32_t texture,std::uint32_t src_blend,std::uint32_t dst_blend)override;
    const DkImage* take_deferred_composite(unsigned& mode,float region[4]);   // mode: 0 ONE, 1 SRCALPHA, 2 INVDESTCOLOR (+ ONE)   // region: the image's normalized part (x y w h)
    // The typed renderer's composite_at_present (render thread, in order): its image instead of a D3D9 texture's,
    // retained by the typed frame through this frame. composite_deferred: one is pending for this frame's present.
    bool defer_typed_composite(const DkImage* image,unsigned mode,const float region[4]);
    void cancel_typed_composite(){deferred_typed_composite_=nullptr;}   // drawn as its own pass after all
    bool composite_deferred()const{return deferred_composite_||deferred_typed_composite_;}
    // The typed 2D layer's placement (PassDesc::ui_layer), as SwitchUpViewport places pretransformed 2D draws.
    struct TypedUi { bool rect{};std::uint32_t x{},w{},output_w{},output_h{};float side{},diagnostic_side{}; };
    // The image of a texture this device made (the typed renderer's texture import): false for other objects.
    bool typed_texture_image(std::uint32_t texture,const DkImage*& image,std::uint32_t& width,std::uint32_t& height,
                             std::uint32_t& levels,bool& cube);
    std::shared_ptr<const SwitchTypedResources::Texture> native_texture(std::uint32_t);
    const platform::PcTextureFileRequest* deferred_native_texture(std::uint32_t);
    bool attach_native_texture(std::uint32_t,std::shared_ptr<const SwitchTypedResources::Texture>);
    // A depth surface's image (CreateDepthStencilSurface), for a typed target import.
    bool typed_depth_image(std::uint32_t surface,const DkImage*& image,std::uint32_t& width,std::uint32_t& height);
    std::array<std::uint32_t,2> retain_reflection_images(const DkImage& cube,const DkImage& depth,
        std::uint32_t edge,std::shared_ptr<const void> lease);
    // The import's lease (any thread): a leased texture released by the game is not retired (its handle not reused,
    // its memory not given back) until the typed view of it is gone.
    void typed_lease(std::uint32_t texture,int delta){
        std::lock_guard<std::mutex> g(typed_lease_mutex_);auto& n=typed_leases_[texture];n+=delta;if(n<=0)typed_leases_.erase(texture);}
    bool typed_leased(std::uint32_t texture){std::lock_guard<std::mutex> g(typed_lease_mutex_);return typed_leases_.count(texture)!=0u;}
    // The lease as an object: taken by the constructor (nothing taken if it throws), ended by the destructor;
    // the import keeps it with its record, so no path between the two can leak or drop it.
    class TypedLease {
    public:
        TypedLease(SwitchD3D9Device& device,std::uint32_t texture):device_(device),texture_(texture){device.typed_lease(texture,+1);}
        ~TypedLease(){device_.typed_lease(texture_,-1);}
        TypedLease(const TypedLease&)=delete;TypedLease& operator=(const TypedLease&)=delete;
    private:
        SwitchD3D9Device& device_;std::uint32_t texture_;
    };
    TypedUi typed_ui()const{return {ui_rect_on_,ui_x_,ui_w_,output_w_,output_h_,ui_side_,diagnostic_side()};}
    // The typed renderer's reduced-resolution pass (PassDesc::reduced_resolution, soft particles): the half image and
    // its depth bound (cleared to (0,0,0,1); the scene depth copied, farthest of each 2x2, when `depth_test`), as the
    // compatibility smoke batch (draw_particles_half). half_w / half_h: the frame's extent in it. False: not available
    // on this frame (multisampled, no frame images, frame too large): the pass is drawn at full resolution.
    // typed_half_close: its composite over the scene (half_close), at the end of the pass.
    bool typed_half_open(bool depth_test,std::uint32_t& half_w,std::uint32_t& half_h);
    // The typed pass has its own descriptor sets bound: the half image and the scene depth are this device's
    // descriptors, so its sets are bound (and the descriptor cache invalidated) before they are sampled.
    void typed_half_close();
    void bind_own_descriptors();
    // The typed renderer's two-step reduction of the whole back buffer (ResolveDesc::intermediate) in one draw, as
    // stretch_rect_twice: into `image` (w x h), the intermediate mid_w x mid_h never written. False: not available.
    bool typed_capture_twice(const DkImage* image,std::uint32_t w,std::uint32_t h,std::uint32_t mid_w,std::uint32_t mid_h){
        return glow_capture(image,0u,w,h,mid_w,mid_h,nullptr);}
    // A normalized region of the back buffer sampled bilinearly into `image` (ResolveDesc::source_region), in one draw.
    bool typed_capture_region(const DkImage* image,std::uint32_t w,std::uint32_t h,const platform::GlowSampleRect& region){
        return glow_capture(image,0u,w,h,0u,0u,&region);}
    std::uint32_t create_vertex_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t create_index_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t create_immutable_geometry(const platform::PcImmutableBufferSource&,bool)override;
    std::uint8_t* lock(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    void unlock(std::uint32_t)override;
    std::uint32_t create_vertex_declaration(const platform::PcVertexElement*)override;
    std::uint32_t create_vertex_shader(const std::uint32_t*)override;
    std::uint32_t create_pixel_shader(const std::uint32_t*)override;
    std::uint32_t create_texture_from_file(const platform::PcTextureFileRequest&)override;
    // create_texture_from_file in two steps (the relay decodes on the game thread and creates on
    // the render thread): the decode, then the image and its upload.
    static bool prepare_texture_file(const platform::PcTextureFileRequest& q,platform::PcDdsTexture& t,std::string& error);
    std::uint32_t create_texture_prepared(platform::PcDdsTexture& t,bool placeholder);
    // The handle the next created object gets (objects are numbered in creation order).
    std::uint32_t next_handle()const{return std::uint32_t(objects_.size())+1u;}
    void add_ref(std::uint32_t)override;
    void release(std::uint32_t)override;
    // GetBackBuffer / StretchRect (the glare copies 414E50 / 4152E0): a blit
    // between the back buffer rectangle and texture surfaces.
    std::uint32_t get_back_buffer()override{return BackBuffer;}
    void stretch_rect(std::uint32_t src,const std::int32_t* src_rect,std::uint32_t dst,const std::int32_t* dst_rect,std::uint32_t filter)override;
    // The sky_glow capture in one pass (pc_glow_capture_fsh, platform/glow_capture.hpp): the back
    // buffer to a texture surface; the blits where the shader is missing.
    bool stretch_twice_supported()override{return glow_capture_fs_ready_&&g_glow_fused_capture;}
    void stretch_rect_twice(std::uint32_t src,std::uint32_t mid_w,std::uint32_t mid_h,std::uint32_t dst)override;
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    bool try_draw_surface_batch(const platform::PcSurfaceBatch& batch)override;
    // Port: native course submission (platform/pc_native_submission.hpp, switch_native_course.cpp).
    // A registered bank's opaque draws run here from prepared records: the game thread sends no
    // setters for them. The draws use this device's own draw path; the logical D3D9 state they
    // change is put back afterwards and the physical bindings are dropped (invalidate_bound), so the
    // next ordinary draw binds from the unchanged logical state and the relay's mirror stays exact.
    using NativeCourseProgram=switch_runtime::NativeCourseProgram;using NativeCourseDraw=switch_runtime::NativeCourseDraw;
    using NativeCourseOwner=switch_runtime::NativeCourseOwner;using NativeCourseConstants=switch_runtime::NativeCourseConstants;
    using NativeCourseInstance=switch_runtime::NativeCourseInstance;using NativeCourseBatch=switch_runtime::NativeCourseBatch;
    using NativeCourseRange=switch_runtime::NativeCourseRange;using NativeCourseDrawInputs=switch_runtime::NativeCourseDrawInputs;
    std::vector<NativeCourseOwner> native_course_owners_;
    std::uint64_t native_course_draws_{},native_course_batches_{};
    // Game thread, relay drained: owner slot filled, handles referenced. false: nothing kept.
    bool native_course_register(std::uint32_t slot,std::uint32_t generation,NativeCourseOwner owner);
    void native_course_execute(const NativeCourseBatch& batch);   // render thread
    void native_course_retire(std::uint32_t slot);                // game thread, relay drained
    // Direct native scene (render/native_scene_transport.hpp): the device transport the relay forwards
    // to (render thread), and its hooks. Detached, not destroyed, with the device.
    platform::native_course_api::Transport* native_scene_transport();
    friend class render::NativeSceneDeviceTransport<SwitchD3D9Device>;
    render::NativeSceneDeviceTransport<SwitchD3D9Device>* scene_transport_{};
    std::uint64_t native_scene_draws_{};
    bool native_vs96_enabled()const noexcept{return native_vs96_;}
    static bool native_scene_enabled();                       // OR2_NATIVE_SCENE: test switch
    static bool native_scene_skip();                          // OR2_NATIVE_SCENE_SKIP: negative control
    bool native_scene_live(std::uint32_t handle){auto* o=object(handle);return o&&o->kind;}
    void native_scene_swapped();
    void native_scene_draw(std::int32_t base,std::uint32_t vertices,std::uint32_t start,std::uint32_t count);
    // Registration: shader, declaration and buffers exist; a static draw does not read stream 1.
    bool native_scene_check(std::uint32_t vs,std::uint32_t declaration,std::uint32_t index_buffer,const std::array<std::uint32_t,4>& vertex_buffers,
        std::uint32_t frames,std::uint32_t stride,std::int32_t base,std::uint32_t vertices,std::uint32_t start,std::uint32_t count);
    bool native_scene_ready()const{return true;}
    // Optional nonvirtual NativeSceneDeviceTransport discovery. A late-created
    // holder stays frame-missing until the NEXT exclusively owned begin_frame.
    platform::native_pass_api::PassTransport* native_scene_pass_transport()noexcept;
    void native_scene_pass_report(std::FILE*)const noexcept;
    bool native_pass_frame_hooks_active()const noexcept{return native_pass_holder_&&!native_pass_shutdown_;}
    void native_pass_frame_begun();
    void native_pass_frame_ended()noexcept;
    // Cold constructor fact; query namespace must be empty when Relay takes ownership.
    bool native_query_namespace_empty()const noexcept{return queries_.empty()&&!queries_begun_;}
    // Installed/cleared only under cold ownership. A detached Relay does not
    // become an implicitly certified raw-device source namespace.
    using NativeSourceWriteGuard=SwitchNativePassWriteGuard::Predicate;
    void native_pass_set_source_write_guard(void* context,NativeSourceWriteGuard ready,NativeSourceWriteGuard known)noexcept;
    void native_pass_clear_source_write_guard(void* context)noexcept;
    bool native_pass_source_write_allowed()const noexcept;
    bool native_pass_source_write_known()const noexcept;
    bool native_pass_source_write_poisoned()const noexcept;   // report only
    void native_pass_source_writes_closed()noexcept;

    // Producer-safe metadata only: no Device object/arena access; returns true
    // when a tracked immutable buffer was revoked and pending native work joins.
    bool native_pass_buffer_will_change(std::uint32_t)noexcept;
    void native_pass_resources_changed()noexcept; // owning renderer, or drained cold owner


    // Prepared native draws (switch_prepared_pass.hpp): built before acceptance, emitted without the
    // D3D9 logical arrays or the generic draw path.
    bool prepare_vertex(std::uint32_t vs,std::uint32_t declaration,std::uint16_t reads,SwitchPreparedVertex& out);
    const DkShader* prepare_pixel(std::uint32_t ps,std::uint16_t& reads);
    bool prepare_texture_handles(const std::array<std::uint32_t,4>& textures,const std::array<std::array<std::uint32_t,14>,4>& samplers,
        std::array<DkResHandle,12>& out);
    bool prepare_buffer(std::uint32_t handle,DkGpuAddr& gpu,std::uint32_t& size);
    bool native_uniform(const void* data,std::uint32_t size,DkGpuAddr& gpu)noexcept;   // a copy in this frame's arena
    void native_pass_enter()noexcept;
    void native_pass_emit(const SwitchPreparedDraw&)noexcept;
    void native_pass_leave()noexcept;
    // Whole-pass native endpoint (SwitchNativePassBackend): the device facts it reads, with explicit draw
    // state instead of the logical arrays (spec_pixel_shader / pixel_state_key read render[] and textures[]).
    friend class SwitchNativePassBackend;
    bool native_frame_supported()const noexcept;     // back buffer + depth, no query, 1x or no per-sample alpha, no diagnostic mode
    void native_back_size(unsigned& w,unsigned& h)const noexcept{w=pc_w_;h=pc_h_;}
    void native_output_scale(float& sx,float& sy)const noexcept{sx=float(frame_w_)/float(pc_w_);sy=float(frame_h_)/float(pc_h_);}
    const DkShader* native_vertex_shader(std::int32_t spec,std::uint16_t reads)const noexcept;
    const DkShader* native_pixel_shader(std::int32_t spec,std::uint32_t key,std::uint16_t& reads)noexcept;   // key: pixel_state_key's layout
    std::uint32_t native_material_flags(std::int32_t spec)const noexcept;
    std::uint32_t native_sampled_stages(std::int32_t spec)const noexcept;
    void native_pass_viewport(const std::uint32_t viewport[6])noexcept;   // apply_viewport for these words (no VsFix push)
    // Intentionally stable metadata after detach: late publication deleters
    // may still call its transport, which must safely refuse without Device.
    SwitchNativePassHolder* native_pass_holder_{};
    bool native_pass_shutdown_{};
    SwitchNativePassWriteGuard native_source_write_guard_;

    SwitchUniformArena native_uniforms_;
    std::uint64_t native_pass_draws_{};
    // 2D path (pc_sprite_2d): DrawPrimitiveUP of pretransformed FVF vertices
    // (XYZRHW, optional DIFFUSE/SPECULAR, up to 4 two-float texture sets) with
    // the fixed-function stage cascade (pc_ffp_vsh / pc_ffp_fsh). The vertex
    // bytes are copied into a per-frame ring; the draw ignores the D3D
    // viewport transform (positions are PC-screen pixels) and is clipped to
    // the viewport rectangle.
    void draw_primitive_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride)override;
    bool texture_level_size(std::uint32_t texture,std::uint32_t level,std::uint32_t& width,std::uint32_t& height)override;
    // ID3DXSprite (42A0A0 image nodes): the software device's model
    // (PcSoftD3DXSprite): Draw queues, End draws each queued sprite as a pretransformed
    // XYZRHW|DIFFUSE|TEX1 quad through draw_primitive_up, stage 0 MODULATE,
    // cull none and, with D3DXSPRITE_ALPHABLEND, SRCALPHA/INVSRCALPHA unless
    // D3DXSPRITE_DONOTMODIFY_RENDERSTATE; the device states are restored.
    class Sprite final:public platform::PcD3DXSprite {
    public:
        explicit Sprite(SwitchD3D9Device& d):d_(d){}
        void set_transform(const float m[16])override{for(unsigned k=0;k<16;++k)m_[k]=m[k];}
        void begin(std::uint32_t flags)override{flags_=flags;states_.begin(d_,flags);}
        void draw(std::uint32_t texture,const std::int32_t* rect,const float* center,const float* position,std::uint32_t colour)override{
            batch_.add(m_,texture,rect,center,position,colour);}   // drawn at End (platform::PcD3DXSpriteBatch)
        void end()override{
            batch_.flush([&](const platform::PcD3DXSpriteBatch::Item& i){
                for(unsigned k=0;k<16;++k)m_[k]=i.transform[k];
                draw_now(i.texture,i.has_rect?i.rect:nullptr,i.has_center?i.center:nullptr,i.has_position?i.position:nullptr,i.colour);});
            states_.end(d_);}
    private:
        void draw_now(std::uint32_t texture,const std::int32_t* rect,const float* center,const float* position,std::uint32_t colour);
        SwitchD3D9Device& d_;std::uint32_t flags_{};
        platform::PcD3DXSpriteStates states_{};
        platform::PcD3DXSpriteBatch batch_{};
        float m_[16]{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    };
    platform::PcD3DXSprite* sprite()override{return &sprite_;}
    // Framebuffer slot of the frame begin_frame starts (selects the ring half).
    static constexpr unsigned FrameSlots=3u;           // the renderer's swapchain images (frames in flight)
    void set_frame_slot(unsigned slot){slot_=slot%FrameSlots;collect_probes();}
    std::uint32_t get_declaration(std::uint32_t,platform::PcVertexElement*)override;
    // Renderer-init objects (404250): textures created empty (the 420B80
    // normalisation cube map, the 4227C0 shadow target), their surfaces and
    // a depth-stencil surface. LockRect returns a CPU copy in the D3D layout;
    // UnlockRect converts it and uploads the level. Render targets other than
    // the back buffer are still recorded as errors by set_render_target.
    std::uint32_t create_cube_texture(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t create_texture(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t create_depth_stencil_surface(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t get_cube_map_surface(std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t get_surface_level(std::uint32_t,std::uint32_t)override;
    std::uint8_t* lock_rect(std::uint32_t,std::uint32_t&)override;
    void unlock_rect(std::uint32_t)override;
    std::vector<std::string> errors;
    std::uint32_t draws{};
    // Console diagnostics of DrawIndexedPrimitive: skip reasons, alpha test
    // without a texture image, and one vertex per draw run through the CPU
    // copy of the vertex shader (clip position on / off screen / invalid).
#if OR2_SWITCH_RELEASE
    // Release build: the counters compile to nothing (diagnostics() reports the errors only).
    struct NoCount { NoCount& operator++(){return *this;} NoCount& operator+=(std::uint32_t){return *this;}
        NoCount& operator=(std::uint32_t){return *this;} operator std::uint32_t()const{return 0u;} };
    using DipCount=NoCount;
#else
    using DipCount=std::uint32_t;
#endif
    struct DipStats { DipCount calls{},no_decl{},no_vs{},no_ib{},drawn{},alpha_no_image{},cpu_on{},cpu_off{},cpu_behind{},cpu_bad{},cpu_unread{},ffp_ps{},spec_vs{},spec_ps{},uber_vs{},uber_ps{},up_ps{},const_bytes{},push_bytes{},push_skipped{},alpha_ss{}; } dip;
    std::string diagnostics()const;
#if OR2_GAMEPLAY_DIAGNOSTICS
    platform::DiagnosticResources diagnostic_resources()override;
    std::string world_early_diagnostics()const;
#endif
    // Console diagnostic mode of the uber pixel shaders (0 normal, 1 no alpha
    // test, 2 output alpha, 3 vertex diffuse alpha), cycled with Minus; always 0 in a release build.
#if OR2_SWITCH_RELEASE
    static constexpr std::uint32_t diag_mode=0;
#else
    std::uint32_t diag_mode{};
#endif
private:
    struct Object {
        std::uint32_t kind{};
        std::uint32_t references{1};bool retirement_pending{};
        std::uint32_t buffer_locked{};
        DkGpuAddr gpu{};std::uint8_t* cpu{};std::uint32_t size{};
        platform::PcImmutableBufferSource immutable;
        std::vector<platform::PcVertexElement> elements;
        platform::PcShaderProgram program;
        std::int32_t spec{-1};                         // specialised shader (spec_), -1 = uber
        // Vertex shader: its input attributes for the last declaration drawn with it.
        std::uint32_t attr_decl{};std::uint32_t attr_streams{};std::array<DkVtxAttribState,16> attr{};
        std::uint32_t image{};bool cube{};
        std::unique_ptr<platform::PcTextureFileRequest> archive_texture;
        std::shared_ptr<const SwitchTypedResources::Texture> native_texture;
        // Empty textures / surfaces: D3DFORMAT, size, levels; surfaces keep
        // their parent texture, face, level and the locked texels.
        std::uint32_t format{},width{},height{},levels{},parent{},face{},level{};
        std::vector<std::uint8_t> texels;
        std::uint8_t min_alpha{0};                     // file textures: lowest alpha a sample can return
    };
    bool materialize_geometry(Object&);
    bool has_immutable_buffers_{};
    bool upload_file_texture(platform::PcDdsTexture&,Object&,std::uint32_t handle);
    bool make_archive_texture_resident(std::uint32_t handle);
    bool make_bound_archive_textures_resident();
    bool has_archive_textures_{};
    static std::uint8_t texture_min_alpha(const platform::PcDdsTexture& t);
    std::uint64_t alpha_opaque_tex_draws_{};
    std::uint64_t ui_draws_{},ui_blended_{},ui_pixels_{};   // [2d] measurement
    std::uint64_t ui_identity_draws_{},ui_identity_bytes_{};
    std::uint64_t dead_vertex_headers_{},dead_pixel_headers_{},dead_ffp_stages_{};
    SwitchSurfaceBatch surface_batch_;
    platform::PcSurfaceIndexValidationCache surface_index_cache_;
    bool surface_failed_{};
    std::array<std::vector<std::uint32_t>,FrameSlots> surface_refs_;
    std::uint64_t surface_batches_{},surface_draws_{},surface_indices_{};
    // New image (descriptor slot in index); false when memory/pool is full.
    bool create_image(DkImageType type,DkImageFormat format,std::uint32_t w,std::uint32_t h,std::uint32_t layers,
                      std::uint32_t levels,std::uint32_t flags,std::uint32_t& index);
    std::uint32_t empty_texture(bool cube,std::uint32_t w,std::uint32_t h,std::uint32_t levels,std::uint32_t format,std::uint32_t usage);
    std::uint32_t surface_of(std::uint32_t texture,std::uint32_t face,std::uint32_t level);
    Object* object(std::uint32_t h){return h&&h<=objects_.size()?&objects_[h-1]:nullptr;}
    const Object* native_object(std::uint32_t h)const{return h&&h<=objects_.size()?&objects_[h-1]:nullptr;}   // SwitchNativePassBackend
    bool allocate(std::uint32_t size,std::uint32_t align,DkGpuAddr& gpu,std::uint8_t*& cpu);
    bool load_shader(DkShader& shader,const char* path,std::string& error,int usage_slot=-1);
    std::uint32_t sampler_index(std::uint32_t stage);
    std::uint32_t sampler_lookup(std::uint32_t stage,const std::array<std::uint32_t,9>& key);
    std::uint32_t sampler_lookup(const SwitchSamplerKey& key);
    DkDevice device_{};DkQueue queue_{};DkCmdBuf cmd_{};
    DkCmdBuf upload_cmd_{};DkMemBlock upload_cmd_mem_{};
    // Texture uploads in flight: each staging block is freed once its fence has
    // passed, instead of waiting for the whole queue at every upload (a texture
    // created during a race stalled the CPU behind every frame in flight).
    struct PendingUpload { DkMemBlock stage{}; DkFence fence{}; std::uint64_t ring_end{}; };
    // Staging ring of the uploads (bytes handed out / taken back, as running totals).
    // 16 MB: a 1024x1024 mipped BC3 texture (5.6 MB) fits half of it; with 8 MB it took a block of
    // its own, 2.7 ms to create on the render thread in a race (2026-11-22).
    static constexpr std::uint32_t StagingSize=16u<<20;
    DkMemBlock staging_{};std::uint64_t staging_head_{},staging_tail_{};
    bool staging_alloc(std::uint32_t size,DkMemBlock& stage,DkGpuAddr& gpu,std::uint8_t*& cpu);
    std::deque<PendingUpload> uploads_;unsigned uploads_since_clear_{};
    static constexpr std::uint32_t UploadCmdSize=1u<<20;
    void submit_upload(DkMemBlock stage);              // submits upload_cmd_; stage freed later
    void reap_uploads(bool all);
    std::vector<DkMemBlock> data_blocks_;std::uint32_t data_used_{},data_block_size_{};
    std::vector<DkMemBlock> image_blocks_;std::uint32_t image_used_{},image_block_size_{};
    // Texture memory blocks made at initialisation, taken before a new one is created: creating a
    // 32 MB block costs ~9 ms on the render thread, a race stutter when a section's textures need
    // one (C2C, 2026-11-22: a race uses 4 blocks).
    static constexpr unsigned ReservedImageBlocks=4u;
    std::vector<DkMemBlock> image_spares_;
    platform::GpuFreeRanges data_free_,image_free_;
    std::vector<platform::GpuFreeRanges::Range> image_allocations_;
    std::vector<std::pair<std::uint32_t,std::shared_ptr<const void>>> external_images_;
    std::vector<std::uint32_t> free_images_,released_;
    struct RetiredResources {DkFence fence{};std::vector<std::uint32_t> handles;};
    std::deque<RetiredResources> retired_;
    bool resource_bound(std::uint32_t)const;
    void retire_resources();
    void reap_resources(bool all=false);
    DkMemBlock code_{};std::uint32_t code_used_{};
    DkShader vs_{},ps14_{},ps11_{},stencil_fs_{};
    // transparency_supersampling (enhancements/tweaks.hpp): the per-sample ubershaders and
    // the alpha-to-coverage state bound now; ss_ready_: the variants loaded.
    DkShader ps14_ss_{},ps11_ss_{},ffp_vsin_fs_ss_{},ffp_fs_ss_{};
    bool ss_ready_{};
    std::uint32_t ss_frames_{};std::uint64_t ss_tick_{};
    DkMsMode ss_scene_ms_{DkMsMode_1x};std::uint32_t ss_single_{};   // the log: scene samples of the counted draws, 1x alpha tests
    // An alpha-tested draw on the multisampled back buffer (the tweak's target).
    bool alpha_samples()const;
    unsigned transparency_mode()const;
    // Specialised shaders (tools/generate_pc_spec_shaders.py): one per known
    // program; created shaders of other programs use the uber shaders.
    // Draw-state variants (switch_d3d9_spec.cpp): a pixel program's by state key (pixel_state_key),
    // a vertex program's by the outputs they write. reads: interpolated inputs a pixel shader reads
    // (bit 0 d0, 1 d1, 2..9 t0..t7, 10 fog).
    static constexpr std::uint16_t AllReads=0x7ffu;
    struct Spec { std::uint32_t kind{};std::vector<std::uint32_t> blobs;DkShader shader{},shader_nd{};bool has_nd{};
        std::uint16_t reads{AllReads},reads_nd{AllReads};std::uint8_t sampled{};
        std::uint32_t material_flags{~0u}; // Vertex program's constant flags when c0.w is one; otherwise unknown.
        struct Variant { std::uint32_t key{};std::uint16_t reads{},usage_slot{PixelUniformUnknown};DkShader shader{};
            Variant()=default;Variant(std::uint32_t k,std::uint16_t r,DkShader s):key(k),reads(r),shader(s){} };
        std::vector<Variant> variants;
        const Variant* variant(std::uint32_t key)const; };
    const DkShader* spec_pixel_shader(const Spec& s,std::uint16_t* reads=nullptr,const PixelUniformSlot** usage=nullptr)const;
    std::uint32_t pixel_state_key(const Spec& s,bool tested);
    const DkShader* spec_vertex_shader(const Spec& s,std::uint16_t reads)const;
    struct FfpVariant { std::vector<std::uint32_t> key;std::uint16_t reads{};DkShader shader{}; };
    std::vector<FfpVariant> ffp_variants_;
    std::vector<FfpVariant> ffp_up_variants_;   // DrawPrimitiveUP without shaders (pc_ffp_up_variants.inc)
    std::vector<FfpVariant> ffp_hot_variants_,ffp_hot_up_variants_;
    SwitchFfpObservedUp ffp_observed_up_;
    const DkShader* ffp_hot_shader(bool up,const std::uint32_t* key,unsigned count,std::uint16_t* reads);
    unsigned ffp_key(std::uint32_t key[48]);     // the cascade's stage state key (switch_d3d9_spec.cpp)
    const DkShader* ffp_up_shader(bool* stages_live=nullptr); // pc_ffp_fsh or its cascade variant
    const DkShader* ffp_vsin_shader(std::uint16_t& reads,bool* stages_live=nullptr);
    void spec_variant_paths(std::vector<const char*>& paths)const;
    bool load_spec_variants(std::string& error);
    std::uint64_t early_z_draws_{};   // live log: pixel programs drawn without their discard
    std::vector<Spec> spec_;
    bool native_only_probe_{};
    bool native_vs96_{}; // immutable after cold initialize; exact diagnostic control, defaultOff
    struct NativeVs96Module {std::uint32_t spec{};std::uint16_t reads{};DkShader shader{};};
    std::vector<NativeVs96Module> native_vs96_modules_;
    void native_vs96_paths(std::vector<const char*>&)const;
    bool load_native_vs96(std::string& error);
    const DkShader* native_vs96_shader(std::int32_t spec,std::uint16_t reads)const noexcept;

    std::int32_t find_spec(std::uint32_t kind,const std::vector<std::uint32_t>& blobs);
    std::vector<std::uint8_t> ubo_shadow_;
    void push_ubo(std::uint32_t at,std::uint32_t range,std::uint32_t off,std::uint32_t size,const void* data);
    DkMemBlock descriptors_{};std::uint32_t image_count_{},sampler_count_{};
    bool descriptors_dirty_{};
    void flush_descriptors();
    std::vector<DkImage> images_;
    std::uint32_t deferred_composite_{};unsigned deferred_composite_mode_{};const DkImage* deferred_typed_composite_{};
    std::array<float,4> deferred_region_{0.f,0.f,1.f,1.f};
    std::mutex typed_lease_mutex_;std::unordered_map<std::uint32_t,int> typed_leases_;
    std::vector<SwitchSamplerKey> samplers_; // cached sampler state tuples, including anisotropy
    DkMemBlock uniforms_{};
    std::vector<Object> objects_;
    std::uint32_t dummy2d_{},dummycube_{};             // opaque black images bound to stages without a texture
    bool solid_image(bool cube,std::uint32_t& index);
    float clip_fix_[4]{};
    std::uint32_t frame_x_{},frame_y_{},frame_w_{1},frame_h_{1},pc_w_{640},pc_h_{480};
    void apply_viewport();
    // Render targets: the back buffer (framebuffer rectangle, PC 640x480
    // scaled into it) or a level surface of a D3DUSAGE_RENDERTARGET texture
    // (a cube face: layer = face), with the back buffer's depth or a
    // depth-stencil surface. Returning to the back buffer issues a fragment
    // barrier and an image cache invalidate so the target can be sampled.
    std::uint32_t colour_target_{BackBuffer},depth_target_{DepthBuffer};
    const DkImage* fb_colour_{};const DkImage* fb_depth_{};DkMsMode fb_ms_{DkMsMode_1x};
    std::uint32_t fb_x_{},fb_y_{},fb_w_{1},fb_h_{1},fb_pc_w_{640},fb_pc_h_{480};
    bool bind_targets(bool preserve_viewport=false);
    bool ui_rect_on_{};std::uint32_t ui_x_{},ui_w_{},output_w_{1},output_h_{1};
    bool ui_layer_{};float ui_side_{},ui_offset_{};   // ui_offset_: the side of the pretransformed draw being recorded
    void apply_render_states();                       // cull, depth, blend, colour write, depth bias
    void push_ps_fixed();                             // alpha test and fog (UboPsFixed)
    DkShader ffp_vs_{},ffp_fs_{},ffp_fs_nd_{};
public:
    std::uint32_t buffer_size(std::uint32_t h)override;
    platform::PcBufferReadView buffer_read_view(std::uint32_t h)override;
private:
#if OR2_GAMEPLAY_DIAGNOSTICS
    bool bind_programmable(Object* vs,Object* ps,bool sky_alpha_allowed=false);
#else
    void bind_programmable(Object* vs,Object* ps);
#endif
    void push_pixel_program(Object* ps,bool interpreter_header);
    void push_pixel_program_used(Object* ps,bool interpreter_header,const PixelUniformUsage& usage);
    void bind_pixel_textures();
    DkShader particle_fs_{};                          // pc_particle_lean (g_pc_particle_mode 1)
    DkShader particle_half_fs_{},particle_comp_vs_{},particle_comp_fs_{},particle_depth_fs_{};   // mode 2
    DkShader particle_straight_half_fs_{};
    DkShader particle_lean2d_fs_{},particle_half2d_fs_{};   // 2D texture, fog off (pc_particle_*2d)
    const DkShader* particle_shader(bool half)const;
    std::uint32_t half_image_=~0u,half_depth_=~0u,depth_desc_=~0u;const DkImage* depth_desc_image_{};
    // stretch_rect_twice: its shader, and one image descriptor per frame image it sampled (the
    // swapchain images, the scaled scene): written once each, never while a frame may read it.
    void stretch_glow(std::uint32_t src,std::uint32_t mid_w,std::uint32_t mid_h,std::uint32_t dst,bool arcade);
    bool glow_capture(const DkImage* image,unsigned level,std::uint32_t w,std::uint32_t h,std::uint32_t mid_w,std::uint32_t mid_h,
                      const platform::GlowSampleRect* region);
    DkShader glow_capture_fs_{};bool glow_capture_fs_ready_{};
#if OR2_GAMEPLAY_DIAGNOSTICS
    DkShader sky_alpha_fs_{};bool sky_alpha_ready_{};
    std::uint64_t sky_alpha_draws_{},sky_alpha_total_{};
    SwitchWorldEarly world_early_;
    bool world_early_selected_{};
    std::uint64_t world_early_draws_{},world_early_total_{},world_early_rejected_{};
#endif
    std::array<std::pair<const DkImage*,std::uint32_t>,6> colour_desc_{};
    bool colour_desc_dirty_{};
    bool draw_particles_half(DkPrimitive prim,std::uint32_t vertices,const DkScissor* box,bool rhw);
    bool particle_half_ok()const;
    bool particle_half_draw(bool xyz,bool rhw)const;
    void half_close();
    // One allocation supports handheld, docked, render scale and centred viewports.
    static constexpr std::uint32_t HalfW=960u,HalfH=540u;
    bool half_open_{},half_box_whole_{},half_depth_ready_{};DkScissor half_box_{};std::uint32_t half_smp_{};int half_probe_{-1};
    std::uint64_t particle_batches_{};
    // The framebuffer rectangle an XYZ DrawPrimitiveUP covers (its vertices through the
    // fixed-function transform and the D3D viewport); false when a vertex is at or behind
    // the eye (the whole viewport then).
    bool up_screen_box(const void* data,std::uint32_t stride,std::uint32_t vertices,DkScissor& box,bool rhw=false)const;
    // The car shadows' stencil (switch_d3d9_stencil.cpp): the screen rectangle the shadow volumes
    // drew in since the stencil of depth target `depth` was cleared to `cleared`; known false when
    // something else may have written it.
    struct StencilBox { bool known{},empty{true};std::uint32_t depth{};std::uint8_t cleared{};DkScissor box{}; } stencil_box_;
    bool stencil_writes()const;
    void stencil_box_cleared(std::uint32_t flags,std::uint32_t value);
    void stencil_box_join(const DkScissor* r);
    void stencil_box_up(const void* data,std::uint32_t stride,std::uint32_t vertices,bool xyz);
    bool volume_screen_box(const void* data,std::uint32_t stride,std::uint32_t vertices,DkScissor& box)const;
    void stencil_box_limit(DkScissor& sc)const;
    std::uint64_t particle_px_{},particle_draws_{};   // live log: pixels the half passes cover
    DkShader ffp_vsps_{};                             // pc_ffp_vsh transform for a bound pixel shader (DrawPrimitiveUP)
    void push_ffp_stages();                           // FfpStages (UboPsProgram) of the fixed-function cascade
    DkShader ffp_vsin_fs_{},ffp_vsin_fs_nd_{};          // fixed cascade behind pc_vs_uber
    static constexpr std::uint32_t UpRingSize=4u<<20;  // per frame slot
    DkMemBlock up_ring_{};std::uint32_t up_used_{};unsigned slot_{};
    // Each query rotates over QuerySlots report pairs: a query issued again every frame (the sun's,
    // 40CBC0) is answered from its newest pair the GPU has written, three frames old. With one pair its
    // answer was never ready before the next issue and the sun's glow kept a stale visibility, then
    // jumped (r4dius 2026-11-22: "the halo / no halo cut is sharper").
    static constexpr unsigned QuerySlots=4u;
    struct Query { bool begun{}; unsigned next{}; std::uint64_t issued[QuerySlots]{}; bool pending[QuerySlots]{}; std::uint32_t result{}; };
    std::vector<Query> queries_;DkMemBlock reports_{};std::uint64_t frame_serial_{};
    std::uint32_t queries_begun_{}; // Sample-observable draws cannot be omitted as color identities.
    static constexpr unsigned MaxProbes=512u;
    DkMemBlock probes_{};unsigned probe_n_[FrameSlots]{};std::uint8_t probe_kind_[FrameSlots][MaxProbes]{};
    DkMemBlock phases_{};unsigned phase_n_[FrameSlots]{};std::uint8_t phase_label_[FrameSlots][MaxPhases]{};
    void collect_phases();
    int probe_begin();void probe_end(int probe);void collect_probes();
    Sprite sprite_{*this};
    // What the command buffer already has bound: identical state is not bound
    // again (the deko3d state persists in command order). Invalidated when the
    // frame starts and whenever other code records into the command buffer
    // (FXAA pass, back-buffer retarget, the DrawPrimitiveUP bindings).
    struct Bound {
        bool raster{},depth{},colour{},write{},blend{},shaders{},textures{},vertex{},index{};
        bool ps_program_ubo{};   // fragment uniform buffer 1 (u + UboPsProgram, its only buffer) bound
        std::array<std::uint32_t,5> raster_key{};std::array<std::uint32_t,18> depth_key{};
        std::uint32_t colour_key{},write_key{};std::array<std::uint32_t,4> blend_key{};
        const DkShader* shader[2]{};
        std::array<DkResHandle,12> texture{};
        std::array<DkVtxAttribState,16> attribs{};std::array<DkVtxBufferState,4> bufs{};std::uint32_t buf_count{};
        std::array<DkGpuAddr,4> vb{};std::array<std::uint32_t,4> vb_size{};
        DkGpuAddr ib{};
    } bound_;
    void invalidate_bound(){bound_=Bound{};pixel_bound_={};}
    // The pixel stage of a programmable draw (program words, constants, alpha
    // test / fog, textures) is pushed again only when a setter it reads changed
    // since the last push for the same pixel shader (pixel_gen_). Any other
    // writer of those uniforms (the fixed-function cascade, DrawPrimitiveUP)
    // drops the memo.
    std::uint64_t pixel_gen_{1};
    mutable std::array<PixelUniformSlot,PixelUniformSlots> pixel_uniform_slots_{};
    struct PixelBound { std::uint32_t ps{};std::uint64_t gen{};unsigned diag{};bool interpreter_header{},usage_trial{}; } pixel_bound_;   // ps: the pixel shader handle (0: none)
public:
    void set_render_state(std::uint32_t s,std::uint32_t v)override{if(s<render.size()&&render[s]!=v){render[s]=v;++pixel_gen_;}}
    void set_texture(std::uint32_t s,std::uint32_t t)override{t=platform::pc_texture_redirect(t);if(s<textures.size()&&textures[s]!=t){textures[s]=t;++pixel_gen_;}}
    void set_texture_stage_state(std::uint32_t s,std::uint32_t t,std::uint32_t v)override{
        if(s<stage.size()&&t<stage[0].size()&&stage[s][t]!=v){stage[s][t]=v;++pixel_gen_;}}
    void set_sampler_state(std::uint32_t s,std::uint32_t t,std::uint32_t v)override{
        if(s<sampler.size()&&t<sampler[0].size()&&sampler[s][t]!=v){sampler[s][t]=v;++pixel_gen_;}}
    void set_pixel_shader_constant_f(std::uint32_t start,const float* d,std::uint32_t n)override{
        PcD3D9StateDevice::set_pixel_shader_constant_f(start,d,n);++pixel_gen_;}
private:
    // sampler_index per stage: the last state tuple and its descriptor index.
    std::array<std::array<std::uint32_t,11>,6> sampler_memo_{};
    std::array<bool,6> sampler_memo_valid_{};
public:
    DipCount binds_skipped{};                         // state binds the cache avoided (diagnostics)
private:
};
#endif
}
