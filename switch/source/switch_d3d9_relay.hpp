#pragma once
// The game's Direct3D 9 calls recorded on core 0 and replayed on core 1.
//
// SwitchD3D9Relay is the PcD3D9Device the ported PC renderer draws with when
// options.ini render_thread=1 (the default). Every state setter and draw is
// written as a small packet into a ring; a worker thread on core 1 replays the
// packets in order on the real SwitchD3D9Device, which encodes the deko3d
// commands. The game's own display code (matrices, visibility, materials) keeps
// running on core 0 while core 1 encodes, so the encoding cost (~1.7 ms per
// race frame on the console) leaves the main thread.
//
// The relay keeps the D3D9 state of the calls already made (PcD3D9StateDevice),
// so every Get* answers at once without waiting for the worker. The calls that
// create or change device objects (textures, buffers, shaders, queries, locked
// surfaces) first wait until the worker has replayed everything, then run
// directly. Lookups of immutable object data (Lock of a buffer, level sizes,
// declarations) run directly without waiting: the worker never changes them.
// Vertex Lock needs no copy here (unlike the PC relay): SwitchD3D9Device buffers are
// GPU memory the game writes in place, and the replayed draws only record its
// address; the GPU reads it after the frame is submitted, as without the relay.
// Index writes drain prior CPU consumers and use matched backend Lock/Unlock,
// so an immutable original-index proof never survives a later source write.
// Two frequent mid-scene lookups skip the wait (the PC relay's way): a texture /
// cube face surface is kept by the relay after its first lookup (the device
// returns the same handle for good), and an occlusion query's GetData is
// answered from the worker's last poll of that issue (S_FALSE until then, as a
// GPU still drawing); the density of the issued draw comes from the worker too.
// User-memory data (DrawPrimitiveUP vertices, constants, rectangles) is copied
// into the packet, as the original returns from the call before the GPU reads.
// Redundant state sets (the value already set) make no packet, and packets are
// published in batches (draws, clears, copies, queries, calls, waits, 8 KB).
#if defined(OR2_SWITCH_RELAY_TEST_BACKEND)
#include OR2_SWITCH_RELAY_TEST_BACKEND
#else
#include "switch_d3d9.hpp"
#endif
#include "render/d3d9_command_batch.hpp"
#include "render/d3d9_state_coalescer.hpp"
#include "render/d3d9_uniform_batch.hpp"
#include "platform/pc_prepared_recipe.hpp"
#include "platform/pc_native_submission.hpp"
#include "render/native_scene_relay.hpp"
#include "platform/gameplay_diagnostics.hpp"
#include "render/native_scene_transport.hpp"
#include <atomic>
#include <cstdint>
#include <cstring>
#include <deque>
#include <exception>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#ifdef __SWITCH__
#include <switch.h>
#endif
namespace outrun::switch_runtime {
#ifdef __SWITCH__
class SwitchD3D9Relay final:public platform::PcD3D9StateDevice,public platform::PcPreparedRecipeTransport {
public:
    bool two_sided_stencil_supported()const override{return true;}
    float diagnostic_side()const override{return d_.diagnostic_side();}
    explicit SwitchD3D9Relay(SwitchD3D9Device& device);
    ~SwitchD3D9Relay()override;
    bool start(std::string& error);
    platform::PcPreparedRecipeSupport prepared_recipe_support()const noexcept override;
    bool register_owner(const std::shared_ptr<platform::PcPreparedRecipeOwner>&,
        const std::uint32_t*,std::size_t)override;
    bool reserve_prepared(const std::shared_ptr<const platform::PcPreparedRecipeOwner>&,
        std::uint32_t,platform::PcPreparedRecipeToken&)override;
    bool commit_prepared(platform::PcPreparedRecipeToken,const platform::PcPreparedRecipeFrameView&)override;
    void cancel_prepared(platform::PcPreparedRecipeToken token)noexcept override{prepared_pool_.cancel(token);}
    void retire_prepared_owners()override;
    // Waits until the worker has replayed every packet (and rethrows a failure of the replay).
    void drain();
    std::array<std::uint32_t,2> retain_reflection_images(const DkImage&,const DkImage&,std::uint32_t,std::shared_ptr<const void>);
    void diagnostic_drain()override{drain();
        // Drained (Diag builds): the device's native scene report. The gameplay report drains here after
        // it took its request flag, so this prints at every diagnostic drain (mode changes, reports).
        if constexpr(platform::gameplay_diag::Built)render::native_scene_report_devices(stdout);}
    platform::DiagnosticTextureAlpha diagnostic_texture_alpha(std::uint32_t handle)override{drain();return d_.diagnostic_texture_alpha(handle);}
#if OR2_GAMEPLAY_DIAGNOSTICS
    platform::DiagnosticResources diagnostic_resources()override{drain();return d_.diagnostic_resources();}
#endif
    // The renderer starts a frame on the real device (begin_frame): the frame's
    // defaults of the state the relay answers Get* with (viewport, targets).
    void frame_begun(std::uint32_t pc_w,std::uint32_t pc_h);
    void frame_ended(){frame_active_=false;}
    // Renderer work that must run in packet order on the worker (the 2D layer switch).
    void enqueue(std::function<void()> fn);
    void enqueue_raw(void (*fn)(void*),void* argument);   // as enqueue, without the std::function allocation
    // Port: native course submission (platform/pc_native_submission.hpp). Registration and
    // retirement drain the worker and touch the device directly (load-time boundaries);
    // reservation and commit stay on this thread and queue one ordered call per batch.
    class NativeCourseTransport final:public platform::native_course_api::Transport {
    public:
        explicit NativeCourseTransport(SwitchD3D9Relay& relay):r_(relay),scene_(relay){}
        platform::native_pass_api::PassTransport* native_pass_transport()noexcept override{return scene_.native_pass_transport();}
        void detach_scene()noexcept{scene_.detach();}
        // Direct native scene API (render/native_scene_relay.hpp -> the device's native_scene_transport()).
        std::uint32_t scene_capabilities()const noexcept override{return scene_.scene_capabilities();}
        platform::native_course_api::Refusal register_scene_owner(std::shared_ptr<const platform::PcNativeCourseBank> b,
            const std::vector<platform::native_course_api::SceneTexture>& t,const std::vector<platform::native_course_api::SceneMaterial>& m,
            platform::native_course_api::Registration& r)override{return scene_.register_scene_owner(std::move(b),t,m,r);}
        platform::native_course_api::Refusal reserve_scene(platform::native_course_api::Owner o,const platform::native_course_api::SceneInputs& i,
            const platform::native_course_api::ScenePass& p,std::uint32_t n,platform::native_course_api::Ticket& t)noexcept override{return scene_.reserve_scene(o,i,p,n,t);}
        bool commit_scene(platform::native_course_api::Ticket t,const platform::native_course_api::SceneInstance* i,std::uint32_t n)noexcept override{return scene_.commit_scene(t,i,n);}
        void cancel_scene(platform::native_course_api::Ticket t)noexcept override{scene_.cancel_scene(t);}
        void retire_scene(platform::native_course_api::Owner o)override{scene_.retire_scene(o);}
        platform::native_course_api::Refusal register_owner(std::shared_ptr<const platform::PcNativeCourseBank>,
            const std::vector<platform::native_course_api::MaterialProgram>&,platform::native_course_api::Registration&)override;
        platform::native_course_api::Refusal reserve(platform::native_course_api::Owner,const platform::native_course_api::Context&,
            std::uint32_t maximum_instances,platform::native_course_api::Ticket&)noexcept override;
        bool commit(platform::native_course_api::Ticket,const platform::native_course_api::Instance*,std::uint32_t count)noexcept override;
        void cancel(platform::native_course_api::Ticket)noexcept override{pending_=false;}
        void retire(platform::native_course_api::Owner)override;
        std::uint32_t capabilities()const noexcept override{
            namespace nca=platform::native_course_api;
            return nca::OpaquePass|nca::AlphaPass|nca::AnimatedStreams|nca::SamplerOverrides;}
    private:
        struct OwnerState {std::uint32_t generation{};bool live{};std::vector<std::vector<std::array<bool,2>>> admitted;
            std::vector<std::vector<std::array<std::vector<std::uint8_t>,2>>> active;};   // [object][mesh][pass][draw]: textured stages (bit per stage)
        SwitchD3D9Relay& r_;
        std::vector<OwnerState> owners_;
        std::uint32_t next_generation_{1};
        bool pending_{};platform::native_course_api::Ticket ticket_{};std::uint32_t pending_pass_{},pending_limit_{};
        std::array<std::uint32_t,256> pending_render_{};
        // Committed batches, reused once the render thread has replayed them (busy cleared there).
        struct PooledBatch {SwitchD3D9Device::NativeCourseBatch batch;std::atomic<bool> busy{false};};
        std::vector<std::unique_ptr<PooledBatch>> pool_;
        render::NativeSceneRelay<SwitchD3D9Relay> scene_;
    };
    platform::native_course_api::Transport* native_course_transport()override{return &native_transport_;}
    // Per-frame counters, read and reset by the renderer (live log).
    struct Stats { std::uint64_t waits{},wait_ticks{},packets{},bytes{},syncs{},publications{},wakeups{},clear_elided{},state_elided{},uniforms_elided{};
        // occlusion queries (the [render thread] report): issues, GetData calls, answers (status 0), still
        // pending (1), poll packets sent, queries created (each a sync)
        std::uint64_t q_issued{},q_get{},q_answered{},q_pending{},q_polls{},q_created{}; };
    Stats take_stats(){Stats s=stats_;stats_={};return s;}

    // PcD3D9Device
    std::uint32_t create_vertex_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t create_index_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint8_t* lock(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    void unlock(std::uint32_t)override;
    std::uint32_t buffer_size(std::uint32_t)override;
    platform::PcBufferReadView buffer_read_view(std::uint32_t)override;
    std::uint32_t create_vertex_declaration(const platform::PcVertexElement*)override;
    std::uint32_t create_vertex_shader(const std::uint32_t*)override;
    void set_vertex_shader_constant_f(std::uint32_t,const float*,std::uint32_t)override;
    std::uint32_t create_texture_from_file(const platform::PcTextureFileRequest&)override;
    // The BackBuffer / DepthBuffer sentinels are immortal (the device ignores their references): no packet.
    static bool counted(std::uint32_t h){return h&&h!=SwitchD3D9Device::BackBuffer&&h!=SwitchD3D9Device::DepthBuffer;}
    void add_ref(std::uint32_t h)override{if(counted(h))words(OpAddRef,h);}
    void release(std::uint32_t h)override{if(counted(h))words(OpRelease,h);}
    void set_render_state(std::uint32_t,std::uint32_t)override;
    void set_texture(std::uint32_t,std::uint32_t)override;
    void set_texture_stage_state(std::uint32_t,std::uint32_t,std::uint32_t)override;
    void set_sampler_state(std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    bool try_draw_surface_batch(const platform::PcSurfaceBatch&)override;
    void set_vertex_declaration(std::uint32_t)override;
    void set_vertex_shader(std::uint32_t)override;
    void set_stream_source(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    void set_indices(std::uint32_t)override;
    std::uint32_t create_pixel_shader(const std::uint32_t*)override;
    void set_pixel_shader(std::uint32_t)override;
    void set_pixel_shader_constant_f(std::uint32_t,const float*,std::uint32_t)override;
    std::uint32_t get_declaration(std::uint32_t,platform::PcVertexElement*)override;
    void set_light(std::uint32_t,const std::uint32_t*)override;
    void light_enable(std::uint32_t,std::uint32_t)override;
    void set_material(const float[17])override;
    void draw_indexed_primitive_up(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,const void*,std::uint32_t,const void*,std::uint32_t)override;
    std::uint32_t get_render_target(std::uint32_t index)override{const auto h=index==0u?colour_target_:0u;add_ref(h);return h;}
    void set_render_target(std::uint32_t,std::uint32_t)override;
    std::uint32_t get_depth_stencil_surface()override{add_ref(depth_target_);return depth_target_;}
    std::uint32_t get_back_buffer()override{return SwitchD3D9Device::BackBuffer;}
    bool stretch_twice_supported()override{return d_.stretch_twice_supported();}   // set at device creation
    void stretch_rect(std::uint32_t,const std::int32_t*,std::uint32_t,const std::int32_t*,std::uint32_t)override;
    void stretch_rect_twice(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    void set_depth_stencil_surface(std::uint32_t)override;
    void clear(std::uint32_t,std::uint32_t,float,std::uint32_t)override;
    void set_viewport(const std::uint32_t v[6])override;
    void draw_primitive_up(std::uint32_t,std::uint32_t,const void*,std::uint32_t)override;
    void set_fvf(std::uint32_t)override;
    void set_transform(std::uint32_t,const float[16])override;
    bool texture_level_size(std::uint32_t,std::uint32_t,std::uint32_t&,std::uint32_t&)override;
    platform::PcD3DXSprite* sprite()override{return &sprite_;}
    std::uint32_t create_cube_texture(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t create_texture(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t create_depth_stencil_surface(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t get_cube_map_surface(std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t get_surface_level(std::uint32_t,std::uint32_t)override;
    std::uint8_t* lock_rect(std::uint32_t,std::uint32_t&)override;
    void unlock_rect(std::uint32_t)override;
    double occlusion_sample_density()override;
    std::uint32_t create_occlusion_query()override;
    void query_issue(std::uint32_t,std::uint32_t)override;
    std::uint32_t query_get_data(std::uint32_t,std::uint32_t&)override;
    // The device reads a query's report once the frame that issued it completed: two begin_frame calls
    // later (SwitchD3D9Device::query_get_data).
    std::uint32_t query_answer_frames()override{return 3u;}   // half the GetData of 2 frames found the answer still pending (C2C hill)
    // Decided here (g_bloom_fusion_frame and the blend), applied by the device in packet order.
    bool defer_additive_composite(std::uint32_t texture,std::uint32_t src_blend,std::uint32_t dst_blend)override{
        if(!g_bloom_fusion_frame.load(std::memory_order_relaxed)||dst_blend!=2u||(src_blend!=2u&&src_blend!=5u))return false;
        words(OpDeferComposite,texture,src_blend);publish(false);return true;}

    enum Op : std::uint32_t {
        OpPad,OpRenderState,OpTexture,OpStageState,OpSamplerState,OpDeclaration,OpVertexShader,OpPixelShader,
        OpStream,OpIndices,OpFvf,OpTransform,OpLight,OpLightEnable,OpMaterial,OpVsConst,OpPsConst,OpViewport,
        OpRenderTarget,OpDepthSurface,OpClear,OpDip,OpDpUp,OpDipUp,OpStretch,OpQueryIssue,
        OpSpriteTransform,OpSpriteBegin,OpSpriteDraw,OpSpriteEnd,OpCall,OpQueryPoll,
        OpBatch,  // packets in the packet format, replayed in order (the state changes before a draw and the draw)
        OpAddRef,OpRelease,OpCompactBatch,OpSurfaceBatch,OpPreparedRecipe,OpDeferComposite,OpCreateQuery,
        OpRawCall  // a function and its argument, called in order (no allocation; native scene batches)
    };
private:
    // The ID3DXSprite of the relay: the calls go to the real device's sprite in
    // packet order; Begin/End also apply the sprite states to the relay's state
    // (only there) so Get* between them answers like the real device.
    class Sprite final:public platform::PcD3DXSprite {
    public:
        explicit Sprite(SwitchD3D9Relay& r):r_(r){}
        void set_transform(const float m[16])override;
        void begin(std::uint32_t flags)override;
        void draw(std::uint32_t texture,const std::int32_t* rect,const float* center,const float* position,std::uint32_t colour)override;
        void end()override;
    private:
        SwitchD3D9Relay& r_;
        platform::PcD3DXSpriteStates states_{};
    };
    friend class Sprite;
    // Packet writing (core 0): reserve, fill, publish.
    std::uint8_t* reserve(Op op,std::size_t payload);    // a packet in the ring (the batch goes first)
    std::uint8_t* reserve_ring(Op op,std::size_t payload);
    // The state setters add their packets to a batch; the next draw sends the batch and itself as one
    // ring packet (one reservation, one wake-up check, one replayed position) instead of a packet each.
    // Any other packet and any wait send the batch first: the device sees the same calls in the same order
    // (src/render/d3d9_relay.cpp, the PC relay).
    render::D3D9CommandBatch batch_;
    bool batch_compact_{};
    render::D3D9StateCoalescer state_coalescer_;
    void finish_state_record();
    void flush_uniforms();
    render::D3D9UniformBatch<256> pending_vs_;
    render::D3D9UniformBatch<8> pending_ps_;
    std::uint32_t last_recorded_op_{~0u};
    std::array<std::uint32_t,4> last_clear_{};
    std::uint8_t* batched(Op op,std::size_t payload);
    void flush_batch();
    template<class... W> void batch_words(Op op,W... w){
        const std::uint32_t v[]{std::uint32_t(w)...};std::memcpy(batched(op,sizeof v),v,sizeof v);}
    // Batched: forced at draws, clears, copies, queries, calls and before any wait,
    // otherwise every 8 KB (one release store and the worker's wake-up check).
    void publish(bool force=false);
    std::uint64_t last_published_{};
    void wait_space(std::uint64_t needed);
    template<class... W> void words(Op op,W... w){
        const std::uint32_t v[]{std::uint32_t(w)...};
        auto* p=reserve(op,sizeof v);std::memcpy(p,v,sizeof v);publish();}
    void sync();                                          // drain before a direct call
    // Occlusion queries created through the relay: the device numbers them QueryBase + n in
    // creation order, so the handle is known here without waiting for the render thread.
    std::uint32_t queries_created_{};
    // (texture, face, level) -> surface handle, from the first lookup on.
    std::unordered_map<std::uint64_t,std::uint32_t> surfaces_;
    // Objects as the game thread knows them: the handle the device gives its next object (0
    // unknown), and per handle what the direct lookups (Lock, buffer size, declaration, level
    // sizes) answer, so the game thread never reads the device's objects while the worker
    // creates textures. known: filled (texture files: from the decoded file).
    std::uint32_t next_handle_{};
    // A buffer the worker has not made yet (pending: until the worker passes `at`, its last packet) is
    // locked into `staging` (lock_off / lock_size: the range Unlock sends); `cpu` is written by the
    // worker when it makes the buffer (read here only once done_ reaches `at`).
    struct Known { bool known{},buffer{},texture{},pending{},locked{},index_buffer{};std::uint8_t* cpu{};std::uint32_t size{},width{},height{},levels{},direct_index_locks{},native_open_locks{};
        std::vector<platform::PcVertexElement> elements;
        std::uint64_t at{};std::vector<std::uint8_t> staging;std::uint32_t lock_off{},lock_size{}; };
    std::deque<Known> known_;                             // a deque: a record never moves (the worker writes cpu)
    std::uint32_t next_created();                         // the handle of the next object the device makes
    std::uint32_t create_buffer_later(std::uint32_t size,bool index_buffer=false);
    const Known* known(std::uint32_t h)const{return h&&h<=known_.size()&&known_[h-1].known?&known_[h-1]:nullptr;}
    std::uint32_t created(std::uint32_t h);
    std::uint32_t surface(std::uint32_t texture,std::uint32_t face,std::uint32_t level,bool cube);
    // Occlusion queries: the game's issue count per query (core 0) and the worker's
    // last GetData answer for an issue (under query_mutex_).
    struct QueryAnswer { std::uint32_t issue{},status{1u},samples{}; };
    // Producer-only scope ledger, populated for ALL queries before discovery.
    std::unordered_map<std::uint32_t,bool> native_pass_query_scopes_;
    std::size_t native_pass_active_queries_{},native_pass_open_buffer_locks_{};
    bool native_pass_query_scope_known_{true},native_pass_buffer_scope_known_{true};
    void scene_query_created(std::uint32_t)noexcept;
    void scene_query_issued(std::uint32_t,std::uint32_t)noexcept;
    void native_buffer_opened(Known&)noexcept;
    void native_buffer_closed(Known&)noexcept;
    static bool source_write_known(void* context)noexcept{
        const auto& relay=*static_cast<const SwitchD3D9Relay*>(context);
        return relay.native_pass_buffer_scope_known_&&!relay.native_pass_worker_failure_.load(std::memory_order_acquire);
    }
    static bool source_write_ready(void* context)noexcept{
        return source_write_known(context)&&!static_cast<const SwitchD3D9Relay*>(context)->native_pass_open_buffer_locks_;
    }
    bool scene_can_prepare()const noexcept{
        return started_&&native_pass_query_scope_known_&&!native_pass_active_queries_&&native_pass_buffer_scope_known_&&
            !native_pass_open_buffer_locks_&&!native_pass_worker_failure_.load(std::memory_order_acquire);
    }

    std::unordered_map<std::uint32_t,std::uint32_t> query_issues_;
    struct QueryPoll { std::uint32_t issue{}; std::uint64_t at{}; };   // the last poll packet: its issue, the ring position after it
    std::unordered_map<std::uint32_t,QueryPoll> query_polled_;
    Mutex query_mutex_{};std::unordered_map<std::uint32_t,QueryAnswer> query_answers_;
    // Worker only: each query's latest issue as replayed, and the ended issues not yet answered.
    std::unordered_map<std::uint32_t,std::uint32_t> worker_issue_;
    std::deque<std::pair<std::uint32_t,std::uint32_t>> worker_ended_;
    void resolve_ended_queries(SwitchD3D9Device& d);
    double density_{};bool density_known_{};             // occlusion_sample_density at the last BEGIN replayed
    // Worker (core 1).
    static void worker_entry(void* self);
    void worker_loop();
    void execute(const std::uint8_t* packet);
    platform::PcPreparedRecipePool prepared_pool_;
    std::exception_ptr prepared_release_failure_;
    std::exception_ptr prepared_draw_error_;
    SwitchD3D9Device& d_;
    NativeCourseTransport native_transport_{*this};
    friend class render::NativeSceneRelay<SwitchD3D9Relay>;
    platform::native_course_api::Transport* scene_device_transport(){return d_.native_scene_transport();}
    void scene_flush(){flush_uniforms();flush_batch();}
    Sprite sprite_{*this};
    bool shadow_only_{};                                  // the sprite states: relay state only
    bool frame_active_{};
    std::uint32_t colour_target_{SwitchD3D9Device::BackBuffer},depth_target_{SwitchD3D9Device::DepthBuffer};
    static constexpr std::size_t RingSize=8u<<20;
    std::vector<std::uint8_t> ring_;
    std::uint64_t write_{};                               // core 0: bytes written
    std::atomic<std::uint64_t> published_{0},done_{0};   // bytes published / replayed
    std::atomic<bool> sleeping_{false},quit_{false};
    std::atomic<bool> failed_{false};std::string failure_;
    // Ordinary drain consumes failed_. Native certification cannot recover
    // merely because the caller observed that renderer error once.
    std::atomic<bool> native_pass_worker_failure_{false};
    Stats stats_{};
    Thread thread_{};bool started_{};
    Mutex mutex_{};CondVar wake_{};
    std::atomic<bool> draining_{false};CondVar drained_{};   // drain() asleep until caught up
};
#endif
}
