#pragma once
// Software Direct3D 9 device (reference renderer): runs the PC renderer's
// device calls on the CPU with the generated shader code, so the ported
// pipeline can be checked visually on the host (the Switch uses deko3d with
// the same shader translation). Rasterisation follows D3D9 rules: pixel
// centres at integer coordinates, top-left fill, clipping to 0<=z<=w,
// clockwise front faces, perspective-correct attributes, alpha test, fog,
// depth test/write, blending and colour write mask. Texture sampling
// approximates the LOD from the texcoord gradients of the stage's own
// texture coordinate set.
#include "platform/pc_d3d9_state.hpp"
#include "platform/pc_file_texture.hpp"
#include "platform/pc_shader_programs.hpp"
#include "render/typed_renderer.hpp"
#include <atomic>
namespace outrun::render::typed {struct TextureDesc;struct ImportedTexture;class Resources;}
#include <cstdlib>
#include <memory>
#include <mutex>
#include <map>
#include <deque>
#include <string>
#include <vector>
namespace outrun::platform {
class PcSoftD3D9Device;
// ID3DXSprite on the software device. Host visualisation boundary, not an
// oracle-verified port of D3DX: every draw() is emitted immediately (no
// batching or sorting) as a pretransformed XYZRHW|DIFFUSE|TEX1 quad through
// the device's DrawPrimitiveUP path. Corners (0,0),(w,0),(0,h),(w,h) of the
// source rect (default: whole level 0) minus center, plus position, times the
// transform (row vectors, p' = p*M). The device's current render and sampler
// states are used, except what D3DX Begin sets unless
// D3DXSPRITE_DONOTMODIFY_RENDERSTATE (2): cull none, and with
// D3DXSPRITE_ALPHABLEND (0x10) alpha blending SRCALPHA/INVSRCALPHA. Stage 0
// is MODULATE texture*diffuse for colour and alpha, stage 1 disabled, no
// pixel shader. No -0.5 pixel offset is applied (D3DX9 does not add one).
class PcSoftD3DXSprite final:public PcD3DXSprite {
public:
    explicit PcSoftD3DXSprite(PcSoftD3D9Device& device):device_(device){}
    void set_transform(const float matrix[16])override;
    void begin(std::uint32_t flags)override;
    void draw(std::uint32_t texture,const std::int32_t* rect,const float* center,const float* position,std::uint32_t colour)override;
    void end()override;
    std::uint32_t flags()const{return flags_;}
private:
    PcSoftD3D9Device& device_;
    std::uint32_t flags_{};
    PcD3DXSpriteStates states_{};
    PcD3DXSpriteBatch batch_{};
    float transform_[16]{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    void draw_now(std::uint32_t texture,const std::int32_t* rect,const float* center,const float* position,std::uint32_t colour);
};
class PcSoftD3D9Device:public PcD3D9StateDevice {
public:
    // GPU adapters share D3D state and CPU vertex conversion, but own their
    // depth/stencil storage on the GPU. They do not need software raster scratch.
    enum class RasterStorage { Software, Gpu };
    PcSoftD3D9Device(std::uint32_t width,std::uint32_t height,RasterStorage storage=RasterStorage::Software);
    PcSoftD3D9Device(const PcSoftD3D9Device&)=delete;
    PcSoftD3D9Device& operator=(const PcSoftD3D9Device&)=delete;
    // Takes every D3D9 object and state of `other` (handles stay valid), leaving it empty:
    // a PC port changing its graphics API live moves the game's device contents into
    // the new API's device, whose GPU copies are rebuilt from the objects' bytes.
    void adopt(PcSoftD3D9Device& other);
    std::uint32_t create_vertex_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t create_index_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint8_t* lock(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    void unlock(std::uint32_t)override;
    PcBufferReadView buffer_read_view(std::uint32_t)override;
    std::uint32_t create_vertex_declaration(const PcVertexElement*)override;
    std::uint32_t create_vertex_shader(const std::uint32_t*)override;
    std::uint32_t create_pixel_shader(const std::uint32_t*)override;
    std::uint32_t create_texture_from_file(const PcTextureFileRequest&)override;
    std::size_t texture_file_bytes(std::uint32_t h)const override{   // (kind 5: a texture)
        const auto* o=object(h);std::size_t n=0;if(!o||o->kind!=5u)return 0;
        for(const auto& face:o->texture.faces)for(const auto& level:face)n+=level.data.size();
        return n;}
    std::uint32_t reserve_handle()override{return handles_.fetch_add(1u,std::memory_order_relaxed)+1u;}
    void create_next_as(std::uint32_t handle)override{if(handle>=QueryBase)query_as_=handle;else{create_as_=handle;if(!handle)query_as_=0;}}
    std::uint32_t reserve_query()override{return QueryBase+query_handles_.fetch_add(1u,std::memory_order_relaxed);}
    void add_ref(std::uint32_t)override;
    void release(std::uint32_t)override;
    void set_texture(std::uint32_t,std::uint32_t)override;
    bool retains_bound_texture_tokens()const noexcept override{return true;}
    void set_vertex_declaration(std::uint32_t)override;
    void set_vertex_shader(std::uint32_t)override;
    void set_pixel_shader(std::uint32_t)override;
    void set_stream_source(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    void set_indices(std::uint32_t)override;
    std::size_t live_objects()const;
#if OR2_GAMEPLAY_DIAGNOSTICS
    DiagnosticResources diagnostic_resources()override;
#endif
    std::size_t total_objects()const{return objects_.size();}
    // per kind: created / live (host diagnostics)
    std::string object_kinds()const{std::uint32_t n[16]{},l[16]{};for(const auto& o:objects_){n[o.kind&15u]++;if(o.refs)l[o.kind&15u]++;}
        std::string r;for(unsigned k=0;k<16;++k)if(n[k]||released_kinds[k])r+=" k"+std::to_string(k)+"="+std::to_string(n[k])+"/"+std::to_string(l[k])+"/r"+std::to_string(released_kinds[k]);return r;}
    std::uint32_t released_kinds[16]{};
    std::size_t texture_bytes{};
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t get_declaration(std::uint32_t,PcVertexElement*)override;
    // Frame control (IDirect3DDevice9::Clear / SetViewport equivalents).
    void clear(std::uint32_t argb,float depth);
    void set_viewport(std::uint32_t x,std::uint32_t y,std::uint32_t w,std::uint32_t h,float min_z,float max_z);
    // IDirect3DDevice9 forms used by the frame renderer (8-bit stencil buffer).
    void clear(std::uint32_t flags,std::uint32_t colour,float z,std::uint32_t stencil)override;
    void get_viewport(std::uint32_t out[6])override;
    void set_viewport(const std::uint32_t v[6])override;
    // Render targets: the back buffer, or a level surface of a texture created
    // with D3DUSAGE_RENDERTARGET (the car reflection cube faces); depth: the
    // back buffer's, or a depth-stencil surface. The bound target's pixels live
    // in colour_/depth_/stencil_ (swapped with their owner); SetRenderTarget
    // resets the viewport to the whole target as D3D9 does.
    std::uint32_t get_render_target(std::uint32_t index)override{if(index!=0u)return 0u;add_ref(colour_target_);return colour_target_;}
    std::uint32_t get_depth_stencil_surface()override{add_ref(depth_target_);return depth_target_;}
    void set_render_target(std::uint32_t index,std::uint32_t surface)override;
    void set_depth_stencil_surface(std::uint32_t surface)override;
    // The back buffer handle; StretchRect between it and texture level surfaces
    // (whole surfaces, point or bilinear filtering).
    std::uint32_t get_back_buffer()override{return BackBuffer;}
    void stretch_rect(std::uint32_t src,const std::int32_t* src_rect,std::uint32_t dst,const std::int32_t* dst_rect,std::uint32_t filter)override;
    std::uint32_t render_target_switches{};
    // 2D path: DrawPrimitiveUP with pretransformed FVF vertices (XYZRHW with
    // optional DIFFUSE/SPECULAR/TEXn; x,y in render-target pixels, z used as
    // depth directly, rhw for perspective-correct attributes; clipped only to
    // the viewport rectangle). Triangle list/strip/fan. Without a pixel shader
    // the fixed-function texture stage cascade is evaluated. XYZ vertices go
    // through the bound vertex shader when there is one (FVF inputs by usage),
    // else through the fixed-function transform.
    void draw_primitive_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride)override;
    std::uint32_t fvf()const{return fvf_;}
    std::size_t debug_shaded()const override{return std::size_t(pixels_shaded);}
    std::size_t debug_stencil_nonzero()const override{std::size_t n=0;for(auto v:stencil_)n+=v!=0;return n;}
    std::uint64_t debug_colour_sum()const override{std::uint64_t s=0;for(auto v:colour_)s+=v;return s;}
    std::array<int,4> debug_stencil_box()const override{std::array<int,4> b{int(width_),int(height_),-1,-1};
        for(std::size_t k=0;k<stencil_.size();++k)if(stencil_[k]){const int x=int(k%width_),y=int(k/width_);
            b[0]=std::min(b[0],x);b[1]=std::min(b[1],y);b[2]=std::max(b[2],x);b[3]=std::max(b[3],y);}return b;}
    std::uint32_t buffer_size(std::uint32_t h)override{
        const auto* o=object(h);
        return o?(o->immutable.storage?o->immutable.size:std::uint32_t(o->bytes.size())):0u;
    }
    bool texture_level_size(std::uint32_t texture,std::uint32_t level,std::uint32_t& width,std::uint32_t& height)override;
    PcD3DXSprite* sprite()override{return &sprite_;}
    // Renderer-init objects (404250): cube/2D textures created empty,
    // surfaces of their levels, depth-stencil surfaces (no stencil buffer is
    // rasterised; the surface only exists as an object).
    std::uint32_t create_cube_texture(std::uint32_t edge,std::uint32_t levels,std::uint32_t usage,std::uint32_t format,std::uint32_t pool)override;
    std::uint32_t create_texture(std::uint32_t width,std::uint32_t height,std::uint32_t levels,std::uint32_t usage,std::uint32_t format,std::uint32_t pool)override;
    std::uint32_t create_depth_stencil_surface(std::uint32_t width,std::uint32_t height,std::uint32_t format,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t get_cube_map_surface(std::uint32_t cube,std::uint32_t face,std::uint32_t level)override;
    std::uint32_t get_surface_level(std::uint32_t texture,std::uint32_t level)override;
    std::uint8_t* lock_rect(std::uint32_t surface,std::uint32_t& pitch)override;
    void unlock_rect(std::uint32_t surface)override;
    static constexpr std::uint32_t BackBuffer=0xb0000001u,DepthBuffer=0xb0000002u;
    // Occlusion queries (handles QueryBase + n): the samples that pass the
    // depth/stencil tests between BEGIN and END, available at END.
    static constexpr std::uint32_t QueryBase=0xb0001000u;
    std::uint32_t create_occlusion_query()override;
    void query_issue(std::uint32_t query,std::uint32_t flags)override;
    std::uint32_t query_get_data(std::uint32_t query,std::uint32_t& samples)override;
    bool write_png(const std::string& path)const;
    std::uint32_t width()const{return width_;}
    std::uint32_t height()const{return height_;}
    const std::vector<std::uint8_t>& rgba()const{return colour_;}
    std::vector<std::string> errors;
    std::uint64_t pixels_shaded{},triangles_drawn{},pixels_depth_rejected{};
    // Host CPU benchmark (host_nro OR2_HOST_BENCH): draws stop after the state
    // census and clears do nothing, so a frame costs what the console CPU
    // records minus the deko3d calls.
    bool count_only{false};
    // Host lockstep check (OR2_HOST_DRAWHASH): every draw folds the full
    // pipeline state (render/stage/sampler states, textures, streams,
    // shaders, constants, FVF) and its arguments into draw_hash, so two
    // builds can be compared frame by frame.
    bool hash_draws{false};
    std::uint64_t draw_hash{0xcbf29ce484222325ull};
    std::uint64_t draws_hashed{};
    std::uint32_t dump_frame{};
    void hash_draw(std::uint32_t kind,std::initializer_list<std::uint32_t> args);
    // Port: the shader/pipeline catalogue sweep (OR2_DRAW_CATALOGUE=<file>): each draw's
    // pipeline-relevant D3D9 state (programs as EXE blob ids, declaration, render and stage
    // states without their per-draw values, texture kinds, targets) appended once to the
    // file, one line of hex words. Blob ids and state values only, no EXE bytes. The GPU
    // devices call it at the top of their draws.
    static bool catalogue_on(){static const bool on=std::getenv("OR2_DRAW_CATALOGUE")!=nullptr;return on;}
    void catalogue_draw(std::uint32_t kind,std::uint32_t type,std::uint32_t stride);
    std::vector<std::uint32_t> catalogue_entry(std::uint32_t kind,std::uint32_t type,std::uint32_t stride)const;
    // The catalogue replayed (platform/pc_draw_catalogue.inc, or OR2_DRAW_CATALOGUE_REPLAY=<file>):
    // each entry's state set on dummy objects and drawn as one zero-area triangle, so every
    // backend builds its shaders and pipelines through its own draw path before the race
    // (shaders compiled at launch, never in race). Saves and restores the game's state.
    // The GPU devices call catalogue_hook at the top of their draws: the first draw of the
    // session (and the first after warm_key changes: anti-aliasing, upscaler) warms the whole
    // list at once, unless catalogue_budgeted is set: the platform then calls
    // catalogue_warm(budget_ms) itself between frames (menus, loading screen), which resumes
    // where it stopped and returns true once every entry is warm for the current warm_key.
    void catalogue_hook(std::uint32_t kind,std::uint32_t type,std::uint32_t stride){
        if(catalogue_on())catalogue_draw(kind,type,stride);
        if(!replaying_&&!catalogue_budgeted&&!count_only&&warmed_key_!=warm_key())catalogue_warm(-1.0);}   // count-only frames draw nothing: wait for a drawn one
    bool catalogue_warm(double budget_ms);
    bool catalogue_budgeted{false};
    // The backend's pipeline-relevant options (MSAA, temporal upscaler, ...): a change warms again.
    virtual std::uint64_t warm_key()const{return 1;}
    // The back-buffer variants a draw can land in (the multisampled / upscaled scene, the 2D
    // layer after the resolve): the warm replays back-buffer entries once per variant, setting
    // each with catalogue_back_mode(i) and the frame's own back with catalogue_back_mode(-1).
    virtual unsigned catalogue_back_modes(){return 1;}
    virtual void catalogue_back_mode(int mode){(void)mode;}
    unsigned catalogue_warmed{},catalogue_inconsistent{};double catalogue_warm_ms{};
    // Shaders the game creates (course loads) recorded too, as program entries (kind 3 vertex,
    // 4 pixel): the warm hands them to catalogue_prepare_program, where a backend that compiles
    // per program (D3D11 / D3D12 HLSL) queues every variant it may need, even for programs no
    // recorded draw used.
    void catalogue_program(std::uint32_t handle);
    virtual void catalogue_prepare_program(std::uint32_t handle){(void)handle;}
    // Port: a GPU device that uploads a file texture's BC blocks as they are (the D3D9 device's
    // behaviour) skips the RGBA8 copy; ensure_rgba makes it when a CPU path needs the texels.
    virtual bool keep_compressed(const PcDdsTexture&)const{return false;}
protected:
    struct Object {
        std::uint32_t refs{1};
        std::uint32_t kind{};
        // Nested locks remain conservatively uncacheable until all Unlocks.
        std::uint32_t buffer_locked{};
        std::vector<std::uint8_t> bytes;
        PcImmutableBufferSource immutable;
        std::vector<PcVertexElement> elements;
        PcShaderProgram program;
        PcDdsTexture texture;
        std::unique_ptr<PcTextureFileRequest> archive_texture;
        std::vector<std::vector<std::vector<std::uint8_t>>> rgba; // [face][level]
        // Textures created empty: D3DFORMAT. Surfaces: parent texture (0 for
        // a stand-alone depth-stencil surface), face, level, locked texels.
        std::uint32_t format{},parent{},face{},level{},width{},height{};
        std::vector<float> depth;std::vector<std::uint8_t> stencil;   // depth-stencil surface contents
    };
    std::uint32_t add_immutable_buffer(const PcImmutableBufferSource&);
    static void materialize_buffer(Object&);
    bool has_immutable_buffers_{};
    bool has_archive_textures_{};
    std::uint32_t add_archive_texture(const PcTextureFileRequest&,const PcAuthoredTextureInfo&);
    bool materialize_archive_texture(Object&);
    void ensure_rgba(Object* o);
    struct Query { bool active{}; std::uint32_t count{},result{}; };
    std::vector<Query> queries_;std::uint32_t active_queries_{};
    std::atomic<std::uint32_t> query_handles_{0};std::uint32_t query_as_{};   // as handles_ / create_as_, for the queries
    std::map<std::uint64_t,std::uint32_t> surfaces_;   // (texture, face, level) -> its surface (one object, as D3D)
    std::uint32_t colour_target_{BackBuffer},depth_target_{DepthBuffer};
    std::vector<std::uint8_t> back_colour_;std::vector<float> back_depth_;std::vector<std::uint8_t> back_stencil_;
    std::uint32_t back_width_{},back_height_{};
    RasterStorage raster_storage_{RasterStorage::Software};
    void null_depth_scratch();
    bool targets_consistent()const{
        if(raster_storage_==RasterStorage::Gpu){
            if(depth_target_==0u)return true;
            if(depth_target_==DepthBuffer)return width_==back_width_&&height_==back_height_;
            const auto* d=object(depth_target_);
            return d&&d->kind==6u&&!d->parent&&d->width==width_&&d->height==height_;
        }
        return depth_.size()==std::size_t(width_)*height_&&stencil_.size()==depth_.size();
    }
    std::uint32_t empty_texture(bool cube,std::uint32_t width,std::uint32_t height,std::uint32_t levels,std::uint32_t format);
    std::uint32_t surface_of(std::uint32_t texture,std::uint32_t face,std::uint32_t level);
    Object* object(std::uint32_t h){return h&&h<=objects_.size()&&objects_[h-1].refs?&objects_[h-1]:nullptr;}
    const Object* object(std::uint32_t h)const{return h&&h<=objects_.size()&&objects_[h-1].refs?&objects_[h-1]:nullptr;}
    void rebind(std::uint32_t& slot,std::uint32_t handle);
    struct Vertex { float pos[4]; pc_shader::V4 d[2],t[8];float fog; };
    bool shade_vertex(std::uint32_t index,std::int32_t base,Vertex&);
    void triangle(const Vertex&,const Vertex&,const Vertex&);
    void points(std::uint32_t count,const void* data,std::uint32_t stride);   // D3DPT_POINTLIST as quads
    virtual void raster(const Vertex*,unsigned n);
    pc_shader::V4 sample(int stage,const pc_shader::V4& c,float dudx,float dvdx,float dudy,float dvdy);
    pc_shader::V4 fixed_function(const pc_shader::V4& diffuse,const pc_shader::V4& specular,const std::array<pc_shader::V4,8>& tc,
                                 const std::array<pc_shader::V4,8>& tx,const std::array<pc_shader::V4,8>& ty);
    std::uint32_t width_,height_;
    std::vector<std::uint8_t> colour_;
    std::vector<float> depth_;
    std::vector<std::uint8_t> stencil_;
    struct Viewport { float x{},y{},w{},h{},min_z{},max_z{1}; } soft_viewport_{};
    // Monotonic handles with stable objects: creating reflection surfaces must
    // not move every live/tombstone record or invalidate cached shader pointers.
    std::deque<Object> objects_;
    // Handles: the last one given (reserve_handle takes the next on any thread, so objects_ can
    // have free slots, refs 0, for handles reserved and not created yet) and the reserved one the next
    // object takes (create_next_as). add_object places an object at its handle.
    std::atomic<std::uint32_t> handles_{0};
    // Adoption resets handle namespaces in BOTH devices. Zero, reached only
    // on wrap, permanently disables proofs rather than reusing an old epoch.
    std::uint64_t adopt_epoch_{1};
    std::uint32_t create_as_{},own_handles_{};   // own_handles_: the new handles add_object took (catalogue_warm)
    std::uint32_t add_object(Object&& o);
    const PcShaderProgram* ps_{};
    bool pretransformed_{};     // raster(): Vertex::pos is x,y,z,rhw in pixels
    std::vector<Vertex> up_vertices_; // DrawPrimitiveUP decode buffer (reused)
    PcSoftD3DXSprite sprite_{*this};
    // catalogue_warm: in progress (no recording, no nested warm), the warm_key it last ran for.
    bool replaying_{};std::uint64_t warmed_key_{0};std::size_t warm_next_{0};
};
}
