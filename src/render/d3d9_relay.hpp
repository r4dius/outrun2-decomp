#pragma once
// The game's Direct3D 9 calls recorded on the game thread and replayed on a render
// thread, for the PC devices (Direct3D 11 / 12, Vulkan): the Switch and Vita relay
// (switch/source/switch_d3d9_relay.hpp) with standard threads.
//
// D3D9Relay is the PcD3D9Device the ported PC renderer draws with while a scene is
// recorded. Every state setter and draw becomes a small packet in a ring; the render
// thread replays the packets in order on the real device, which prepares and records
// the GPU work. The game's display code (matrices, visibility, materials) keeps running
// on the game thread meanwhile.
//
// The relay keeps the D3D9 state of the calls already made (PcD3D9StateDevice), so a
// Get* answers at once. Textures (file, empty, cube), depth surfaces, buffers, declarations,
// shaders and occlusion queries are created without a wait when the device reserves handles (reserve_handle): the game
// gets the handle at once and the render thread creates the object in packet order, from a copy of
// the call's data (the file's bytes, the shader tokens); a lookup of such an object waits only for its
// creation, and a new buffer's first lock writes a zeroed staging copy whose range Unlock sends.
// The other calls that create or change device objects (surfaces, locked surfaces) first
// wait until everything is replayed, then run directly; lookups of immutable object data run
// directly. Two frequent ones skip the wait:
// a buffer locked again (a dynamic buffer) is written into the relay's copy of it and the
// written range goes to the device as a packet, and a cube / texture surface is kept by the
// relay after its first lookup, so the next GetSurface answers with the same handle.
// Occlusion query results are read by the render thread when it reaches the game's
// GetData (a poll packet); the game gets S_FALSE until that answer is in, as from a GPU
// still drawing, and the density of the issued draw comes from the render thread too. User-memory data
// (DrawPrimitiveUP vertices, constants, rectangles) is copied into the packet, as the
// original returns before the GPU reads it.
#include "platform/pc_d3d9_state.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "render/d3d9_command_batch.hpp"
#include "render/d3d9_state_coalescer.hpp"
#include "render/d3d9_uniform_batch.hpp"
#include "render/native_scene_relay.hpp"
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <deque>
#include <functional>
#include <exception>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>
namespace outrun::render {
class D3D9Relay final:public platform::PcD3D9StateDevice,public platform::PcPreparedRecipeTransport {
public:
    float diagnostic_side()const override{return d_->diagnostic_side();}
    explicit D3D9Relay(platform::PcD3D9Device& device);
    ~D3D9Relay()override;
    // Waits until the render thread has replayed every packet (and rethrows a failure of the replay).
    void drain();
    // Native scheduling uses the unchanged ordinary wait/error policy.
    void native_pass_drain(){drain();}
    void diagnostic_drain()override{drain();scene_report();}   // drained: the device's native scene report (diag report)
    void scene_report();
    platform::DiagnosticTextureAlpha diagnostic_texture_alpha(std::uint32_t handle)override{
        drain();return d_->diagnostic_texture_alpha(handle);
    }
#if OR2_GAMEPLAY_DIAGNOSTICS
    platform::DiagnosticResources diagnostic_resources()override{drain();return d_->diagnostic_resources();}
#endif
    // The real device the packets go to (a live graphics API switch replaces it; drained first).
    void set_device(platform::PcD3D9Device& device);
    platform::PcD3D9Device& device()const{return *d_;}
    bool two_sided_stencil_supported()const override{return d_->two_sided_stencil_supported();}
    // The D3D9 state the relay answers Get* with, from another relay (a live API switch).
    void adopt_state(const D3D9Relay& other);
    // The real device started a frame (begin_frame): its viewport and targets are the relay's.
    void frame_begun();
    // Renderer work that must run in packet order on the render thread (the 2D layer switch...).
    void enqueue(std::function<void()> fn);
    void enqueue_raw(void (*fn)(void*),void* argument);   // as enqueue, without the std::function allocation
    // Port (race intro, 2026-11-07): the frame's present run on the render thread (the pipelined present,
    // renderer_present.inc): as enqueue, and timed (its return starts the margin where file textures are
    // made ahead, make_resident).
    void enqueue_present(std::function<void()> fn);
    struct Stats { std::uint64_t waits{},wait_ns{},packets{},bytes{},syncs{},publications{},wakeups{},clear_elided{},state_elided{},uniforms_elided{}; };
    // Development: called first on each new render thread (a profiler samples that thread).
    static inline void (*on_thread_start)()=nullptr;
    Stats take_stats(){Stats s=stats_;stats_={};return s;}
    platform::PcPreparedRecipeSupport prepared_recipe_support()const noexcept override;
    // Direct native scene submission to the device's transport on the render thread (native_scene_relay.hpp).
    platform::native_course_api::Transport* native_course_transport()override;
    bool register_owner(const std::shared_ptr<platform::PcPreparedRecipeOwner>&,const std::uint32_t*,std::size_t)override;
    bool reserve_prepared(const std::shared_ptr<const platform::PcPreparedRecipeOwner>&,std::uint32_t,platform::PcPreparedRecipeToken&)override;
    bool commit_prepared(platform::PcPreparedRecipeToken,const platform::PcPreparedRecipeFrameView&)override;
    void cancel_prepared(platform::PcPreparedRecipeToken)noexcept override;
    void retire_prepared_owners()override;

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
    std::uint32_t create_texture_from_owned_file(platform::PcTextureFileRequest q,std::shared_ptr<const std::vector<std::uint8_t>> file)override;
    void add_ref(std::uint32_t)override;
    void release(std::uint32_t)override;
    void set_render_state(std::uint32_t,std::uint32_t)override;
    void set_texture(std::uint32_t,std::uint32_t)override;
    bool retains_bound_texture_tokens()const noexcept override{return d_->retains_bound_texture_tokens();}
    void release_bound_texture_token(std::uint32_t texture)override{if(texture)words(OpRelease,texture);}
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
    std::uint32_t get_render_target(std::uint32_t index)override{if(index!=0u)return 0u;add_ref(colour_target_);return colour_target_;}
    void set_render_target(std::uint32_t,std::uint32_t)override;
    std::uint32_t get_depth_stencil_surface()override{add_ref(depth_target_);return depth_target_;}
    std::uint32_t get_back_buffer()override{return platform::PcSoftD3D9Device::BackBuffer;}
    void stretch_rect(std::uint32_t,const std::int32_t*,std::uint32_t,const std::int32_t*,std::uint32_t)override;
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

    enum Op : std::uint32_t {
        OpPad,OpRenderState,OpTexture,OpStageState,OpSamplerState,OpDeclaration,OpVertexShader,OpPixelShader,
        OpStream,OpIndices,OpFvf,OpTransform,OpLight,OpLightEnable,OpMaterial,OpVsConst,OpPsConst,OpViewport,
        OpRenderTarget,OpDepthSurface,OpClear,OpDip,OpDpUp,OpDipUp,OpStretch,OpQueryIssue,
        OpSpriteTransform,OpSpriteBegin,OpSpriteDraw,OpSpriteEnd,OpCall,OpAddRef,OpRelease,OpBufferWrite,OpQueryPoll,
        OpBatch,  // packets in the packet format, replayed in order (the state changes before a draw and the draw)
        OpCompactBatch,OpSurfaceBatch,OpPreparedRecipe,
        OpRawCall  /* a function and its argument, called in order (no allocation; native scene batches) */
    };
private:
    friend class NativeSceneRelay<D3D9Relay>;
    NativeSceneRelayTransport<D3D9Relay>* scene_relay_{};   // detached, not destroyed, with the relay
    platform::native_course_api::Transport* scene_device_transport(){return d_->native_course_transport();}
    void scene_flush(){flush_uniforms();flush_batch();}
    platform::PcPreparedRecipePool prepared_pool_;
    std::exception_ptr prepared_reference_error_;
    std::exception_ptr prepared_draw_error_;
    void rethrow_replay_failure();
    static void prepared_add_ref(void*,std::uint32_t);
    static void prepared_release(void*,std::uint32_t)noexcept;
    using PcD3DXSprite=platform::PcD3DXSprite;
    // The ID3DXSprite of the relay: the calls go to the real device's sprite in packet
    // order; Begin/End also apply the sprite states to the relay's state (only there), so
    // Get* between them answers like the real device.
    class Sprite final:public PcD3DXSprite {
    public:
        explicit Sprite(D3D9Relay& r):r_(r){}
        void set_transform(const float m[16])override;
        void begin(std::uint32_t flags)override;
        void draw(std::uint32_t texture,const std::int32_t* rect,const float* center,const float* position,std::uint32_t colour)override;
        void end()override;
    private:
        D3D9Relay& r_;
        platform::PcD3DXSpriteStates states_{};
    };
    friend class Sprite;
    std::uint8_t* reserve(Op op,std::size_t payload);    // a packet in the ring (the batch goes first)
    std::uint8_t* reserve_ring(Op op,std::size_t payload);
    // The state setters add their packets to a batch; the next draw sends the batch and itself as one
    // ring packet (one reservation, one wake-up check, one replayed position) instead of a packet each.
    // Any other packet and any wait send the batch first: the device sees the same calls in the same order.
    D3D9CommandBatch batch_;
    bool batch_compact_{};
    D3D9StateCoalescer state_coalescer_;
    void finish_state_record();
    void flush_uniforms();
    D3D9UniformBatch<256> pending_vs_;
    D3D9UniformBatch<8> pending_ps_;
    std::uint32_t last_recorded_op_{~0u};
    std::array<std::uint32_t,4> last_clear_{};
    std::uint8_t* batched(Op op,std::size_t payload);
    void flush_batch();
    template<class... W> void batch_words(Op op,W... w){
        const std::uint32_t v[]{std::uint32_t(w)...};std::memcpy(batched(op,sizeof v),v,sizeof v);}
    // Packets are published in batches: at draws, clears, copies, queries and calls, before
    // any wait, and every 8 KB (one release store, then the render thread's wake-up check).
    void publish(bool force=false);
    std::uint64_t last_published_{};
    template<class... W> void words(Op op,W... w){
        const std::uint32_t v[]{std::uint32_t(w)...};
        auto* p=reserve(op,sizeof v);std::memcpy(p,v,sizeof v);publish();}
    void sync(const char* why);                           // drain before a direct call (why: the call, for OR2_RELAY_SYNC_LOG)
    // Creation on the render thread: the handle the device reserved now, make(device) in packet order
    // creating the object with it. Without reservations: sync and make in place.
    std::uint32_t create_later(const char* why,std::function<std::uint32_t(platform::PcD3D9Device&)> make);
    std::unordered_map<std::uint32_t,std::uint64_t> pending_;   // handle -> the ring position after its creation
    void created(std::uint32_t h,const char* why);        // waits for h's creation if still in the ring
    std::unordered_map<std::uint32_t,std::uint32_t> fresh_buffers_;   // created here, never locked: size
    // Fresh buffers the game may read back (created without D3DUSAGE_WRITEONLY): their first lock's copy is
    // kept as the copy of a second lock, which then needs no wait for the render thread (the car shadow,
    // 4211F0, reads the car model's buffers as the race area starts: ~10 ms waiting there, 2026-11-06).
    std::unordered_set<std::uint32_t> keep_copy_;
    // Port (race intro, 2026-11-07): file textures made on the GPU on the render thread after their
    // creation (PcD3D9Device::make_texture_resident) instead of at their first bind, in the margin the
    // frame leaves, measured. With pipelined presents a frame's critical path starts at the previous
    // present's return (the game then drains the relay, records the scene, the render thread presents it);
    // its present must start before a deadline after that return (ResidentDeadlineNs, measured on Windows
    // at 120 Hz / interval 2: 4 to 5 ms; later, the frame misses its refresh, 2026-11-07 R92). Learning it from
    // the misses failed (a miss of another cause, a boot or a menu frame, lowered it for good). Textures are
    // made after the present's return while the time used, the
    // texture's estimated cost, the rest of the path (measured: the game's work, the scene) and a reserve
    // stay before the deadline; none during the scene's packets. A texture that does not fit waits for a later
    // frame (or is made at its first bind, as before). Without pipelined presents (menus): ResidentBudgetNs
    // per frame. The banks installed ahead on a race's loading screen follow the margin (render_frame_spare_ns).
    static constexpr std::uint64_t ResidentBudgetNs=2000000u,ResidentReserveNs=750000u,ResidentDeadlineNs=platform::RenderPresentDeadlineNs;
    std::deque<std::uint32_t> resident_later_;            // render thread
    std::uint64_t resident_ns_{},resident_frame_{};       // render thread: spent in the frame it saw last
    unsigned resident_made_{};                            // render thread: textures made in that frame
    std::uint64_t presented_ns_{},scene_begun_ns_{},period_ns_{},scene_ns_{};   // render thread (now_ns)
    std::uint64_t deadline_ns_{ResidentDeadlineNs},rest_ns_{},early_ns_{};unsigned missed_{};   // render thread: the path measured
    bool scene_open_{};                                   // render thread: frame_begun's scene, its present to come
    double ns_per_byte_{2.0},ns_fixed_{50000.0};          // render thread: the measured cost of making a texture
    std::uint64_t frame_made_ns_{},frame_made_max_ns_{};unsigned frame_made_{},frame_skipped_{};   // OR2_RELAY_FRAME_TRACE
    std::atomic<std::uint64_t> frame_seen_{0};            // frames_ for the render thread
    std::uint64_t resident_budget_ns();                   // render thread: the margin left now
    void make_resident();                                 // render thread
    // Port (R98): created shaders whose backend work (make_shader_resident) waits for the frame's margin
    std::deque<std::uint32_t> shaders_later_;double ns_shader_{300000.0};   // render thread
    void flush_shaders();                                 // all of it now (the render thread idle)
    // Port (R98): file textures parsed / decoded ahead (platform::PcDecodedTextureFile), the game's creations
    // queued to a worker of the relay's (started at the first one)
    std::mutex decode_mutex_;std::condition_variable decode_wake_;bool decode_quit_{};std::thread decode_thread_;
    std::deque<std::shared_ptr<platform::PcDecodedTextureFile>> decode_jobs_;
    void decode_loop();
    void scene_begun();                                   // render thread (frame_begun's packet)
    static bool sync_log();void sync_logged(const char* why,std::uint64_t ns);
    std::vector<std::pair<const char*,std::uint32_t>> sync_whys_;std::uint64_t sync_ns_{},frames_{};
    // Buffers locked more than once: the game writes the relay's copy (every byte it wrote
    // through the relay, so a read in the lock sees them); Unlock sends the locked range.
    struct Mirror { std::vector<std::uint8_t> bytes; std::uint32_t off{},size{}; };
    std::unordered_map<std::uint32_t,Mirror> mirrors_;
    std::unordered_map<std::uint32_t,Mirror> staged_;     // a fresh buffer's first lock (zeros, as the device's)
    std::unordered_map<std::uint32_t,std::uint32_t> lock_counts_;
    std::unordered_set<std::uint32_t> direct_locks_;      // locked on the device itself (first lock, large range)
    void forget_buffer(std::uint32_t h){mirrors_.erase(h);lock_counts_.erase(h);direct_locks_.erase(h);keep_copy_.erase(h);}
    // Surfaces of a texture the relay holds one reference to: (texture, face, level) -> surface.
    std::unordered_map<std::uint64_t,std::uint32_t> surfaces_;
    std::unordered_map<std::uint32_t,std::vector<std::uint32_t>> held_by_texture_;
    std::uint32_t surface(std::uint32_t texture,std::uint32_t face,std::uint32_t level,bool cube);
    // Occlusion queries: the game's issue count per query (game thread) and the render
    // thread's last GetData answer for an issue (under query_mutex_).
    struct QueryAnswer { std::uint32_t issue{},status{1u},samples{}; };
    // Producer-only logical scope, independent of pass discovery or worker
    // progress. Unknown state declines native preparation; ordinary queries run.
    std::unordered_map<std::uint32_t,bool> native_pass_query_scopes_;
    std::size_t native_pass_active_queries_{};
    bool native_pass_query_scope_known_{true};
    void scene_query_created(std::uint32_t)noexcept;
    void scene_query_issued(std::uint32_t,std::uint32_t)noexcept;
    void scene_query_namespace_changed()noexcept;
    bool scene_can_prepare()const noexcept{return native_pass_query_scope_known_&&!native_pass_active_queries_;}
    std::unordered_map<std::uint32_t,std::uint32_t> query_issues_;
    struct QueryPoll { std::uint32_t issue{}; std::uint64_t at{}; };   // the last poll packet: its issue, the ring position after it
    std::unordered_map<std::uint32_t,QueryPoll> query_polled_;
    std::mutex query_mutex_;std::unordered_map<std::uint32_t,QueryAnswer> query_answers_;
    double density_{};bool density_known_{};             // occlusion_sample_density at the last BEGIN replayed
    void worker_loop();
    void execute(const std::uint8_t* packet);
    void wait_space(std::uint64_t needed);
    platform::PcD3D9Device* d_;
    Sprite sprite_{*this};
    bool shadow_only_{};                                  // the sprite states: relay state only
    std::uint32_t colour_target_{platform::PcSoftD3D9Device::BackBuffer},depth_target_{platform::PcSoftD3D9Device::DepthBuffer};
    static constexpr std::size_t RingSize=8u<<20;
    std::vector<std::uint8_t> ring_;
    std::uint64_t write_{};                               // game thread: bytes written
    std::atomic<std::uint64_t> published_{0},done_{0};   // bytes published / replayed
    std::atomic<bool> sleeping_{false},quit_{false},failed_{false};std::string failure_;
    std::mutex wake_mutex_;std::condition_variable wake_;
    std::atomic<bool> draining_{false};std::condition_variable drained_;   // drain() asleep until caught up
    Stats stats_{};
    std::thread thread_;
    std::uint64_t replayed_{};                            // render thread: packets replayed
};
}
