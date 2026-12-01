#pragma once
#include "enhancements/hud_widescreen.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/pc_surface_index_validation_cache.hpp"
#include <d3d11.h>
#include <wrl/client.h>
#include <array>
#include <map>
#include <cstring>
#include <unordered_map>
#include <unordered_set>
#include <string>
namespace outrun::render {
using Microsoft::WRL::ComPtr;
// Direct3D 11 back end of the D3D9 device, the same split as the PS5 GL
// device (ps5/source/gl_d3d9.cpp): the recovered vertex programs and the D3D9
// resource/state ownership stay in PcSoftD3D9Device; raster, pixel shaders,
// depth/stencil, blend, render targets and reflections use D3D11 (feature
// level 10.1, the Xbox One UWP limit). Shared by the Xbox and Windows ports.
// The pixel shaders are the GLSL ones in switch/shaders, translated by
// tools/generate_hlsl_shaders.py at build time.
class D3D11D3D9Device final:public platform::PcSoftD3D9Device {
public:
    float diagnostic_side()const override;
    platform::PcPreparedRecipeSupport prepared_recipe_support()const noexcept override{
        return {platform::PcPreparedRecipeStateSettersNoThrow,nullptr,0};
    }
    D3D11D3D9Device(ID3D11Device* device,ID3D11DeviceContext* context,unsigned width,unsigned height);
    ~D3D11D3D9Device()override;
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    bool try_draw_surface_batch(const platform::PcSurfaceBatch&)override;
    std::uint64_t surface_batch_draws{},surface_batch_originals{},surface_batch_rejections{};
    void draw_primitive_up(std::uint32_t,std::uint32_t,const void*,std::uint32_t)override;
    void clear(std::uint32_t,std::uint32_t,float,std::uint32_t)override;
    void unlock_rect(std::uint32_t)override;
    void release(std::uint32_t)override;
    std::uint8_t* lock(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    void create_next_as(std::uint32_t handle)override{surface_index_cache_.invalidate(handle);PcSoftD3D9Device::create_next_as(handle);}
    std::uint32_t create_texture_from_file(const platform::PcTextureFileRequest&)override;
    platform::DiagnosticTextureAlpha diagnostic_texture_alpha(std::uint32_t)override;
    bool make_texture_resident(std::uint32_t)override;   // render/d3d9_relay.hpp
    // File textures in BC1..BC3 as their blocks (no RGBA8 copy kept); OR2_D3D11_RGBA_TEXTURES=1: as before.
    bool keep_compressed(const platform::PcDdsTexture&)const override;
    std::uint32_t create_vertex_shader(const std::uint32_t*)override;
    std::uint32_t create_pixel_shader(const std::uint32_t*)override;
    bool make_shader_resident(std::uint32_t)override;   // the HLSL prefetch (render/d3d9_relay.hpp)
    void catalogue_prepare_program(std::uint32_t handle)override;   // Port: shader catalogue
    void begin_frame();void end_frame();
    // The frame the game drew (RGBA8), for the presenter.
    ID3D11ShaderResourceView* back_texture()const{return back_srv_.Get();}
    // The GPU time of a recent frame (timestamp queries, read a few frames late without waiting).
    std::uint64_t gpu_nanoseconds()const{return gpu_ns_;}
    // Port enhancements (Options > Settings), as the macOS Metal and PS5 GL
    // devices: the back buffer at any pixel size (the logical PC screen is
    // stretched to it), the 2D layer kept in the centred 4:3 rectangle of a
    // wider back buffer (pretransformed draws), and the 3D scene's
    // antialiasing: MSAA (drawn multisampled, resolved when the 2D layer
    // starts) or FXAA over it then (finish_scene, PC 42D710; end_frame when no
    // 2D layer came). The setters apply between frames.
    void resize_back_buffer(unsigned width,unsigned height);
    // `full`: the 2D layer spans the whole width as the PC units [-side, 640 + side]
    // (the 16:9 race HUD, enhancements/hud_widescreen.hpp); otherwise it is clipped to 4:3.
    void set_ui_rect(bool on,bool full=false){ui_rect_=on;ui_full_=on&&full;}
    void set_fxaa(bool on){fxaa_=on;}
    void set_msaa(unsigned samples){msaa_=samples==2||samples==4?samples:1;}
    bool transparency_sample_available()const{return ss_ready_;}
    bool msaa_available(unsigned samples)const{
        UINT colour{},depth{};
        return SUCCEEDED(device_->CheckMultisampleQualityLevels(DXGI_FORMAT_R8G8B8A8_UNORM,samples,&colour))&&colour&&
               SUCCEEDED(device_->CheckMultisampleQualityLevels(DXGI_FORMAT_D24_UNORM_S8_UINT,samples,&depth))&&depth;
    }
    void finish_scene();
    // The glare copies (414E50 / 4152E0): GetBackBuffer + StretchRect on the
    // GPU images (the inherited versions copy the CPU device's pixels).
    void stretch_rect(std::uint32_t src,const std::int32_t* src_rect,std::uint32_t dst,const std::int32_t* dst_rect,std::uint32_t filter)override;
    // The game's occlusion queries (the sun's visibility, 40CBC0) on the GPU: the inherited ones
    // count the CPU rasteriser's pixels, which never runs here, so the sun and its flare stayed hidden.
    double occlusion_sample_density()override;
    void query_issue(std::uint32_t query,std::uint32_t flags)override;
    std::uint32_t query_get_data(std::uint32_t query,std::uint32_t& samples)override;
    std::uint32_t fxaa_passes{},msaa_resolves{},native_draws{};   // native_draws: indexed draws on the GPU vertex path
private:
    struct Texture { ComPtr<ID3D11Texture2D> texture;ComPtr<ID3D11ShaderResourceView> srv;bool cube{};unsigned levels{};bool compressed{}; };
    // A compressed texture a CPU path wrote or renders into (its RGBA8 texels made): made again as
    // RGBA8 (render target capable) and its RGBA8 copy kept from then on.
    Texture* uncompressed(std::uint32_t handle);
    std::unordered_set<std::uint32_t> written_textures_;
    // Intrusive all-state capture only. Ordinary builds/frames do no DDS scans
    // or provenance-map updates. Imported objects intentionally have no proof.
    struct DiagnosticAlpha {const Object* owner{};bool tainted{},computed{};platform::DiagnosticTextureAlpha result;};
    bool diagnostic_alpha_capture_{};
    std::unordered_map<std::uint32_t,DiagnosticAlpha> diagnostic_alpha_;
    void raster(const Vertex*,unsigned)override;
    void flush();void bind_target();void apply_state();void bind_textures();void bind_pixel();
    template<bool Record> void apply_state_impl();
    // GPU vertex path (as the PS5 Vulkan device's native draws): an indexed
    // draw with a recovered vertex program runs vs_native on the game's own
    // vertex and index buffers instead of PcSoftD3D9Device::shade_vertex.
    // OR2_D3D11_CPU_VERTEX=1 keeps the CPU path (reference / diagnostics).
    bool draw_native(std::uint32_t type,std::int32_t base,std::uint32_t start,std::uint32_t count);
    bool draw_up_native(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride);
    bool submit_native(std::uint32_t type,std::int32_t base,std::uint32_t start,std::size_t total,D3D11_INPUT_ELEMENT_DESC* elements,
        const bool* fed,const std::int32_t* input_fix,ID3D11Buffer** buffers,UINT* strides,UINT* offsets,ID3D11Buffer* index,const platform::PcShaderProgram& program);
    ComPtr<ID3D11Buffer> up_vbo_;std::size_t up_vbo_bytes_{};   // DrawPrimitiveUP vertices on the GPU vertex path
    ID3D11VertexShader* vertex_program(const platform::PcShaderProgram&,ComPtr<ID3DBlob>* code=nullptr);
    ID3D11Buffer* geometry(std::uint32_t handle,UINT bind);
    void unlock(std::uint32_t handle)override{surface_index_cache_.invalidate(handle);PcSoftD3D9Device::unlock(handle);geometry_.erase(handle);surface_geometry_.erase(handle);}
    std::map<std::uint32_t,ComPtr<ID3D11Buffer>> geometry_;            // vertex / index buffers by D3D9 handle (dropped at Unlock)
    // Optional native surface batch: default game path allocates none of these.
    struct SurfaceGeometry {ComPtr<ID3D11Buffer> buffer;std::map<std::uint64_t,ComPtr<ID3D11ShaderResourceView>> views;};
    std::map<std::uint32_t,SurfaceGeometry> surface_geometry_;
    platform::PcSurfaceIndexValidationCache surface_index_cache_;
    ComPtr<ID3D11VertexShader> surface_vs_;
    ComPtr<ID3D11PixelShader> surface_ps_,surface_nd_;
    ComPtr<ID3D11Buffer> surface_indices_,surface_records_,surface_shared_;
    std::array<std::array<float,4>,7> surface_shared_words_{};bool surface_shared_valid_{};
    ComPtr<ID3D11ShaderResourceView> surface_record_view_;
    struct SurfaceFrame {ComPtr<ID3D11Query> complete;std::vector<ComPtr<ID3D11ShaderResourceView>> refs;bool pending{};};
    std::array<SurfaceFrame,8> surface_frames_;
    unsigned surface_frame_{};bool surface_ready_{},surface_failed_{},surface_open_{};
    bool surface_prepare();bool surface_frame_begin();void surface_frame_end();
    ID3D11ShaderResourceView* surface_source(std::uint32_t handle,std::uint32_t offset,std::uint32_t bytes);
    std::map<std::string,ComPtr<ID3D11VertexShader>> vertex_programs_; // by blob list
    std::map<std::string,ComPtr<ID3D11InputLayout>> native_layouts_;   // by element list
    ComPtr<ID3DBlob> native_signature_;                                // any vs_native bytecode: the 16 ATTR inputs
    ComPtr<ID3D11Buffer> vs_constants_,vs_fix_,vs_input_fix_,default_input_;
    // D3DPT_POINTLIST (retail 41A6F0 / 41AE40 particles): point sprites as quads.
    void prepare_points(std::uint32_t count,const void* data,std::uint32_t stride);
    Texture* texture(std::uint32_t);
    ID3D11RenderTargetView* colour_view();
    ID3D11DepthStencilView* depth_view(std::uint32_t);
    void uniform(unsigned slot,const void*,std::size_t);
    ID3D11PixelShader* pixel_program(unsigned kind,const platform::PcShaderProgram*,bool sample=false,unsigned alpha=15u);
    ID3D11Device* device_;ID3D11DeviceContext* context_;
    std::vector<Vertex> batch_;
    std::map<std::uint32_t,Texture> textures_;
    std::map<std::uint64_t,ComPtr<ID3D11RenderTargetView>> colour_views_;   // texture<<32 | face<<16 | level
    std::map<std::uint32_t,ComPtr<ID3D11DepthStencilView>> depth_views_;
    ComPtr<ID3D11Texture2D> back_colour_tex_,back_depth_tex_,dummy2d_,dummycube_;
    ComPtr<ID3D11ShaderResourceView> back_srv_,dummy2d_srv_,dummycube_srv_;
    ComPtr<ID3D11RenderTargetView> back_rtv_;ComPtr<ID3D11DepthStencilView> back_dsv_;
    ComPtr<ID3D11VertexShader> vertex_;ComPtr<ID3D11InputLayout> layout_;ComPtr<ID3D11PixelShader> ffp_;
    ComPtr<ID3D11Buffer> vbo_,ubo_[3];std::size_t vbo_bytes_{};
    // Per-frame queries in a ring, read back FrameQueries frames later without
    // waiting (D3D11_ASYNC_GETDATA_DONOTFLUSH): the pixel count statistic and the GPU time.
    static constexpr unsigned FrameQueries=4;
    struct FrameQuery {ComPtr<ID3D11Query> occlusion,disjoint,begin,end;bool pending{};};
    std::array<FrameQuery,FrameQueries> frame_queries_{};unsigned frame_query_{};
    ID3D11Query* query_{};bool query_live_{};std::uint64_t gpu_ns_{};
    void collect_frame_query(FrameQuery&);
    struct GameQuery {ComPtr<ID3D11Query> query;bool active{};};
    std::map<std::uint32_t,GameQuery> game_queries_;   // by D3D9 query handle
    unsigned frame_draws_{},frame_vertices_{};
    // Pixel programs by (D3D9 handle << 16 | state variant, render/hlsl_alpha.hpp); the cascade's variants.
    std::map<std::uint64_t,ComPtr<ID3D11PixelShader>> shader_programs_;
    std::unordered_map<std::uint32_t,unsigned> sampled_;   // pixel program handle -> the stages it samples (hlsl_alpha.hpp)
    unsigned sampled_mask(unsigned kind,const platform::PcShaderProgram& program);
    std::map<unsigned,ComPtr<ID3D11PixelShader>> ffp_variants_;
    ID3D11PixelShader* ffp_program(unsigned alpha);
    // The per-sample programs (hlsl ffp_ss / ps11_ss / ps14_ss); ss_ready_: ffp_ss compiled.
    std::map<std::uint32_t,ComPtr<ID3D11PixelShader>> shader_programs_ss_;
    ComPtr<ID3D11PixelShader> ffp_ss_;bool ss_ready_{};
    // transparency_supersampling (enhancements/tweaks.hpp) for the draw being recorded: 0 off,
    // 1 per-sample alpha test, 2 alpha-to-coverage; only a real alpha test (not ALWAYS / >= 0)
    // on the multisampled scene.
    unsigned transparency_mode()const;
    // State objects by their description (byte equality, a hash over its 32-bit words): no key
    // string made and compared per state change.
    template<class T> struct StateKey {
        T d;
        bool operator==(const StateKey& o)const{return std::memcmp(&d,&o.d,sizeof d)==0;}
    };
    template<class T> struct StateKeyHash {
        std::size_t operator()(const StateKey<T>& k)const noexcept{
            static_assert(sizeof(T)%4==0,"state descriptions are 32-bit words");
            std::uint64_t h=0xcbf29ce484222325ull;std::uint32_t w;
            for(std::size_t i=0;i<sizeof(T);i+=4){std::memcpy(&w,reinterpret_cast<const char*>(&k.d)+i,4);h=(h^w)*0x100000001b3ull;}
            return std::size_t(h^(h>>29));
        }
    };
    template<class T,class S> using StateMap=std::unordered_map<StateKey<T>,ComPtr<S>,StateKeyHash<T>>;
    StateMap<D3D11_RASTERIZER_DESC,ID3D11RasterizerState> rasterizer_states_;
    StateMap<D3D11_DEPTH_STENCIL_DESC,ID3D11DepthStencilState> depth_states_;
    StateMap<D3D11_BLEND_DESC,ID3D11BlendState> blend_states_;
    StateMap<D3D11_SAMPLER_DESC,ID3D11SamplerState> sampler_states_;
    void allocate_back(unsigned width,unsigned height);
    void ensure_msaa();
    unsigned back_w_{},back_h_{},msaa_{1},msaa_samples_{};
    ComPtr<ID3D11Texture2D> msaa_colour_tex_,msaa_depth_tex_,fxaa_copy_tex_;
    ComPtr<ID3D11RenderTargetView> msaa_rtv_;ComPtr<ID3D11DepthStencilView> msaa_dsv_;ComPtr<ID3D11ShaderResourceView> fxaa_copy_srv_;
    ComPtr<ID3D11VertexShader> fxaa_vertex_;ComPtr<ID3D11PixelShader> fxaa_pixel_,fxaa_pixel_early_;ComPtr<ID3D11SamplerState> fxaa_sampler_;
    ComPtr<ID3D11VertexShader> blit_vertex_;ComPtr<ID3D11PixelShader> blit_pixel_;ComPtr<ID3D11SamplerState> blit_point_;
    ComPtr<ID3D11RasterizerState> fxaa_rasterizer_;ComPtr<ID3D11DepthStencilState> fxaa_depth_;ComPtr<ID3D11BlendState> fxaa_blend_;
    bool msaa_live_{},ui_rect_{},fxaa_{},scene_finished_{},batch_rhw_{};
    // What is bound on the context (draw-time memo): a call that would set the same value is
    // skipped, and the state objects / constants are looked up or uploaded only when they change.
    // Everything else that sets context state (finish_scene, stretch_rect, the display's
    // composition between frames) forgets it (invalidate_bound).
    struct Bound {
        ID3D11RenderTargetView* rtv{};ID3D11DepthStencilView* dsv{};bool targets{};
        ID3D11ShaderResourceView* srv[12]{};ID3D11SamplerState* smp[6]{};bool textures{};
        D3D11_SAMPLER_DESC smp_desc[6]{};bool smp_desc_valid[6]{};
        D3D11_VIEWPORT vp{};D3D11_RECT scissor{};bool viewport{};
        D3D11_RASTERIZER_DESC rs_desc{};ID3D11RasterizerState* rs{};
        D3D11_DEPTH_STENCIL_DESC ds_desc{};ID3D11DepthStencilState* ds{};UINT stencil_ref{};
        D3D11_BLEND_DESC bs_desc{};ID3D11BlendState* bs{};float factor[4]{};
        ID3D11PixelShader* ps{};ID3D11VertexShader* vs{};ID3D11InputLayout* layout{};int topology{-1};
        bool ps_buffers{},vs_buffers{};
        ID3D11Buffer* vb[5]{};UINT strides[5]{},offsets[5]{};ID3D11Buffer* ib{};bool streams{};
    } bound_{};
    void invalidate_bound(){bound_=Bound{};}
    std::vector<std::uint8_t> uploaded_[3];                            // the pixel constant buffers' contents
    bool vs_uploaded_valid_{};   // vs_constants_ holds vs_constants up to the state's dirty range
    std::array<std::uint8_t,16> fix_uploaded_{},input_fix_uploaded_{};bool fix_valid_{},input_fix_valid_{};
    std::unordered_map<std::uint32_t,ID3D11VertexShader*> vs_by_handle_;   // vertex_programs_ by D3D9 handle (dropped at Release)
    std::string layout_key_,last_layout_key_;ID3D11InputLayout* last_layout_{};
    bool ui_full_{},layer_2d_{};   // layer_2d_: the 2D layer started (finish_scene); pretransformed draws before it belong to the 3D scene
    bool ui_draw()const{return (enhancements::ui_layer_full_frame()||(ui_rect_&&(layer_2d_||enhancements::ui_layer_flush())))&&colour_target_==BackBuffer;}
    float ui_side()const;          // PC units added on each side of a full-screen pretransformed draw on the full-width 2D layer
};
}
