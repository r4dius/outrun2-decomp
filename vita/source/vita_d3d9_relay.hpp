#pragma once
// The game's Direct3D 9 calls recorded on the main thread's core and replayed on
// another (the Switch port's relay, switch_d3d9_relay.hpp, with Vita threads).
//
// VitaD3D9Relay is the PcD3D9Device the ported PC renderer draws with when
// options.ini render_thread=1 (the default). Every state setter and draw is
// written as a small packet into a ring; a worker thread on core 2 replays the
// packets in order on the real device (sceGxm or vitaGL), which prepares and
// submits the GPU work. The game's own display code (matrices, visibility,
// materials) keeps running on core 0 while core 2 prepares the draws.
//
// The relay keeps the D3D9 state of the calls already made (PcD3D9StateDevice),
// so every Get* answers at once without waiting for the worker. The calls that
// create or change device objects (textures, buffers, shaders, queries, locked
// surfaces) first wait until the worker has replayed everything, then run
// directly. Lookups of immutable object data (level sizes, declarations) run
// directly without waiting: the worker never changes them. Four frequent calls
// skip the wait (as the PC relay, src/render/d3d9_relay.cpp): a buffer locked a
// second time (a dynamic buffer) is written into the relay's copy and the locked
// range follows the draws as a packet; a cube / texture surface is kept by the
// relay after its first lookup, so the next GetSurface answers the same handle;
// an occlusion query's GetData is answered from the worker's last poll of that
// issue (S_FALSE until then, as a GPU still drawing), and the issued draw's sample
// density comes from the worker.
// User-memory data (DrawPrimitiveUP vertices, constants, rectangles) is copied
// into the packet, as the original returns from the call before the GPU reads.
#include "vita_backend.hpp"
#include <atomic>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <psp2/types.h>
namespace outrun::vita_runtime {
class VitaD3D9Relay final:public platform::PcD3D9StateDevice {
public:
    explicit VitaD3D9Relay(VitaD3D9Device& device);
    ~VitaD3D9Relay()override;
    bool start(std::string& error);
    // Waits until the worker has replayed every packet (and rethrows a failure of the replay).
    void drain();
    void diagnostic_drain()override{drain();}
    platform::DiagnosticTextureAlpha diagnostic_texture_alpha(std::uint32_t handle)override{drain();return d_.diagnostic_texture_alpha(handle);}
    platform::DiagnosticResources diagnostic_resources()override{drain();return d_.diagnostic_resources();}
    float diagnostic_side()const override{return d_.diagnostic_side();}
    bool two_sided_stencil_supported()const override{return d_.two_sided_stencil_supported();}
    // The renderer starts a frame on the real device (begin_frame): the frame's
    // defaults of the state the relay answers Get* with (viewport, targets).
    void frame_begun(std::uint32_t pc_w,std::uint32_t pc_h);
    void frame_ended(){frame_active_=false;}
    // Renderer work that must run in packet order on the worker (the 2D layer switch).
    void enqueue(std::function<void()> fn);
    // Per-frame counters, read and reset by the renderer (live log).
    struct Stats { std::uint64_t waits{},wait_ticks{},packets{},bytes{},syncs{}; };
    Stats take_stats(){Stats s=stats_;stats_={};return s;}

    // PcD3D9Device
    std::uint32_t create_vertex_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t create_index_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint8_t* lock(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    void unlock(std::uint32_t)override;
    std::uint32_t buffer_size(std::uint32_t)override;
    std::uint32_t create_vertex_declaration(const platform::PcVertexElement*)override;
    std::uint32_t create_vertex_shader(const std::uint32_t*)override;
    void set_vertex_shader_constant_f(std::uint32_t,const float*,std::uint32_t)override;
    std::uint32_t create_texture_from_file(const platform::PcTextureFileRequest&)override;
    std::uint32_t create_texture_from_owned_file(platform::PcTextureFileRequest q,std::shared_ptr<const std::vector<std::uint8_t>> file)override;
    // Reference counts are the device's (it frees textures and surfaces): AddRef / Release are packets in
    // order with the draws, and GetRenderTarget / GetDepthStencilSurface add one as the device does.
    void add_ref(std::uint32_t)override;
    void release(std::uint32_t)override;
    void set_render_state(std::uint32_t,std::uint32_t)override;
    void set_texture(std::uint32_t,std::uint32_t)override;
    void set_texture_stage_state(std::uint32_t,std::uint32_t,std::uint32_t)override;
    void set_sampler_state(std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    // No native batched-surface backend on Vita; the caller retains ordered
    // reference draws through this relay's existing copied commands.
    bool try_draw_surface_batch(const platform::PcSurfaceBatch&)override{return false;}
    platform::PcPreparedRecipeSupport prepared_recipe_support()const noexcept override{return {};}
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
        OpSpriteTransform,OpSpriteBegin,OpSpriteDraw,OpSpriteEnd,OpCall,OpAddRef,OpRelease,OpBufferWrite,OpQueryPoll
    };
private:
    // The ID3DXSprite of the relay: the calls go to the real device's sprite in
    // packet order; Begin/End also apply the sprite states to the relay's state
    // (only there) so Get* between them answers like the real device.
    class Sprite final:public platform::PcD3DXSprite {
    public:
        explicit Sprite(VitaD3D9Relay& r):r_(r){}
        void set_transform(const float m[16])override;
        void begin(std::uint32_t flags)override;
        void draw(std::uint32_t texture,const std::int32_t* rect,const float* center,const float* position,std::uint32_t colour)override;
        void end()override;
    private:
        VitaD3D9Relay& r_;
        platform::PcD3DXSpriteStates states_{};
    };
    friend class Sprite;
    // Packet writing (core 0): reserve, fill, publish.
    std::uint8_t* reserve(Op op,std::size_t payload);
    // Packets are published in batches (one store with barriers each, then the worker's wake-up
    // check): at draws, clears, copies, queries and calls, before any wait, and every 8 KB.
    void publish(bool force=false);
    std::uint64_t last_published_{};
    template<class... W> void words(Op op,W... w){
        const std::uint32_t v[]{std::uint32_t(w)...};
        auto* p=reserve(op,sizeof v);std::memcpy(p,v,sizeof v);publish();}
    void sync();                                          // drain before a direct call
    // Buffers locked more than once: the game writes the relay's copy; Unlock sends the locked range.
    struct Mirror { std::vector<std::uint8_t> bytes; std::uint32_t off{},size{},flags{}; };
    std::unordered_map<std::uint32_t,Mirror> mirrors_;
    std::unordered_map<std::uint32_t,std::uint32_t> lock_counts_;
    std::unordered_set<std::uint32_t> direct_locks_;      // locked on the device itself (first lock, large range)
    void forget_buffer(std::uint32_t h){mirrors_.erase(h);lock_counts_.erase(h);direct_locks_.erase(h);}
    // R18x: objects created on the worker in packet order (create_later): handle -> the ring position
    // after its creation packet; created(h) waits for that position only. A buffer created here and
    // never locked: its size (its first lock writes a zeroed staging copy, sent by Unlock).
    std::unordered_map<std::uint32_t,std::uint64_t> pending_;
    std::unordered_map<std::uint32_t,std::uint32_t> fresh_buffers_;
    std::unordered_map<std::uint32_t,Mirror> staged_;
    // R18x (R11d of the common relay): fresh buffers the game may read back (created without
    // D3DUSAGE_WRITEONLY) keep their first lock's copy as the copy of a second lock: no wait for the
    // worker (the car shadow, 4211F0, reads the car model's buffers as the race area starts).
    std::unordered_set<std::uint32_t> keep_copy_;
    std::uint32_t create_later(std::function<std::uint32_t(platform::PcD3D9Device&)> make);
    void created(std::uint32_t h);
    // Surfaces of a texture the relay holds one reference to: (texture, face, level) -> surface.
    std::unordered_map<std::uint64_t,std::uint32_t> surfaces_;
    std::unordered_map<std::uint32_t,std::vector<std::uint32_t>> held_by_texture_;
    std::uint32_t surface(std::uint32_t texture,std::uint32_t face,std::uint32_t level,bool cube);
    // Occlusion queries: the game's issue count per query (main thread) and the worker's last
    // GetData answer for an issue (under query_lock_: a spin lock, the worker is a SceKernel thread).
    struct QueryAnswer { std::uint32_t issue{},status{1u},samples{}; };
    std::unordered_map<std::uint32_t,std::uint32_t> query_issues_;
    struct QueryPoll { std::uint32_t issue{}; std::uint64_t at{}; };   // the last poll packet: its issue, the ring position after it
    std::unordered_map<std::uint32_t,QueryPoll> query_polled_;
    std::atomic_flag query_lock_=ATOMIC_FLAG_INIT;std::unordered_map<std::uint32_t,QueryAnswer> query_answers_;
    double density_{};bool density_known_{};             // occlusion_sample_density at the last BEGIN replayed
    struct QueryGuard { std::atomic_flag& f; explicit QueryGuard(std::atomic_flag& x):f(x){while(f.test_and_set(std::memory_order_acquire)){}} ~QueryGuard(){f.clear(std::memory_order_release);} };
    // Worker (core 1).
    static int worker_entry(SceSize args,void* argp);
    void worker_loop();
    void execute(const std::uint8_t* packet);
    VitaD3D9Device& d_;
    Sprite sprite_{*this};
    bool shadow_only_{};                                  // the sprite states: relay state only
    bool frame_active_{};
    std::uint32_t colour_target_{platform::PcSoftD3D9Device::BackBuffer},depth_target_{platform::PcSoftD3D9Device::DepthBuffer};
    static constexpr std::size_t RingSize=8u<<20;
    std::vector<std::uint8_t> ring_;
    std::uint64_t write_{};                               // core 0: bytes written
    std::atomic<std::uint64_t> published_{0},done_{0};   // bytes published / replayed
    std::atomic<bool> sleeping_{false},quit_{false};
    // R18w: the game thread asleep until done_ reaches need_ (wait_done): the worker signals caught_.
    std::atomic<std::uint64_t> need_{0};std::atomic<bool> waiting_{false};
    void wait_done(std::uint64_t need);
    std::atomic<bool> failed_{false};std::string failure_;
    Stats stats_{};
    SceUID thread_{-1},wake_{-1},caught_{-1};bool started_{};
};
}
