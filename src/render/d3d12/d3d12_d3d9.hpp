#pragma once
#include "d3d12_context.hpp"
#include "d3d12_upscaler.hpp"
#include "enhancements/hud_widescreen.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include <array>
#include <map>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>
namespace outrun::render {
// Direct3D 12 back end of the D3D9 device, the D3D11 one (d3d11_d3d9.cpp)
// moved to explicit pipelines: the recovered vertex programs and the D3D9
// resource/state ownership stay in PcSoftD3D9Device; raster, pixel shaders,
// depth/stencil, blend, render targets and reflections use Direct3D 12 with
// the same generated HLSL (shader model 5.0), the GPU vertex path (vs_native)
// and the port enhancements (back buffer size, 2D layer, MSAA / FXAA,
// transparency supersampling, temporal upscaling). Pipelines are cached by
// their whole state.
class D3D12D3D9Device final:public platform::PcSoftD3D9Device {
public:
    float diagnostic_side()const override;
    using Image=d3d12::Image;
    D3D12D3D9Device(unsigned width,unsigned height);
    ~D3D12D3D9Device()override;
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    void draw_primitive_up(std::uint32_t,std::uint32_t,const void*,std::uint32_t)override;
    void clear(std::uint32_t,std::uint32_t,float,std::uint32_t)override;
    void unlock_rect(std::uint32_t)override;
    void release(std::uint32_t)override;
    // The GPU resources of new textures and buffers are made ahead (Graphics::prepare).
    std::uint32_t create_texture_from_file(const platform::PcTextureFileRequest&)override;
    bool make_texture_resident(std::uint32_t)override;
    bool texture_resident_ready(std::uint32_t)override;
    std::uint32_t create_texture(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t create_cube_texture(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t create_vertex_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t create_index_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    std::uint32_t create_vertex_shader(const std::uint32_t*)override;
    std::uint32_t create_pixel_shader(const std::uint32_t*)override;
    bool make_shader_resident(std::uint32_t)override;   // the HLSL prefetch (render/d3d9_relay.hpp)
    void catalogue_prepare_program(std::uint32_t handle)override;   // Port: shader catalogue
    void begin_frame();void end_frame();
    // The frame the game drew (RGBA8), for the presenter.
    Image* back_texture()const{return back_colour_.get();}
    std::uint64_t gpu_nanoseconds()const{return d3d12::Graphics::get().gpu_nanoseconds();}
    void resize_back_buffer(unsigned width,unsigned height);
    void set_ui_rect(bool on,bool full=false){ui_rect_=on;ui_full_=on&&full;}
    void set_fxaa(bool on){fxaa_=on;}
    void set_msaa(unsigned samples){msaa_=samples==2||samples==4?samples:1;}
    void finish_scene();
    void stretch_rect(std::uint32_t src,const std::int32_t* src_rect,std::uint32_t dst,const std::int32_t* dst_rect,std::uint32_t filter)override;
    // The game's occlusion queries (the sun's visibility, 40CBC0) on the GPU, as the D3D11 device:
    // the inherited ones count the CPU rasteriser's pixels, which never runs here.
    void query_issue(std::uint32_t query,std::uint32_t flags)override;
    std::uint32_t query_get_data(std::uint32_t query,std::uint32_t& samples)override;
    double occlusion_sample_density()override;
    // Temporal upscaling (d3d12_temporal.inc): the versions an upscaler provides
    // (d3d12_upscaler.hpp), the selection (applied at the next frame) and the camera.
    bool fsr_available()const;bool fsr4_available()const;bool dlss_available()const;
    bool version_available(enhancements::FsrVersion)const;
    bool set_fsr(const enhancements::FsrSettings&);
    void set_fsr_camera(float near_z,float far_z,float fov,bool cut);
    bool frame_generation_available()const{return false;}
    bool frame_generation_enabled()const{return false;}
    Image* generated_texture()const{return nullptr;}
    std::uint32_t fxaa_passes{},msaa_resolves{},native_draws{},temporal_frames{};
private:
    // A compiled shader with its id (d3d12::bytecode_id, taken once as it is made): the pipeline keys
    // name it by the id, never by the blob's address.
    struct Blob {
        d3d12::ComPtr<ID3DBlob> code;std::uint64_t id{};
        Blob()=default;
        Blob(d3d12::ComPtr<ID3DBlob> c):code(std::move(c)),id(d3d12::bytecode_id(code.Get())){}
        ID3DBlob* Get()const{return code.Get();}
        ID3DBlob* operator->()const{return code.Get();}
        explicit operator bool()const{return code!=nullptr;}
    };
    struct Texture {std::unique_ptr<Image> image;bool compressed{};};
    // A compressed texture a CPU path wrote or renders into (its RGBA8 texels made): made again as
    // RGBA8 (render target capable) and its RGBA8 copy kept from then on.
    Texture* uncompressed(std::uint32_t handle);
    std::unordered_set<std::uint32_t> written_textures_;
public:
    // File textures in BC1..BC3 as their blocks (no RGBA8 copy kept); OR2_D3D12_RGBA_TEXTURES=1: as before.
    bool keep_compressed(const platform::PcDdsTexture&)const override;
private:
    struct Temporal;
    // The bound targets: the colour view, image subresource, depth and samples;
    // the temporal scene adds motion, depth and reactivity (count 4).
    struct Target {D3D12_CPU_DESCRIPTOR_HANDLE rtv[4]{};Image* colour[4]{};unsigned colour_sub{};unsigned count{1};
        D3D12_CPU_DESCRIPTOR_HANDLE dsv{};Image* depth{};bool has_depth{};unsigned samples{1};
        unsigned width{},height{};};   // the back buffer's pixel size for the logical PC screen
    void raster(const Vertex*,unsigned)override;
    void flush();
    struct GameQuery {d3d12::Graphics::GameQuery q;bool active{},issued{};std::uint32_t result{};bool ready{};};
    std::map<std::uint32_t,GameQuery> game_queries_;   // by D3D9 query handle
    Target target();
    void bind_target(const Target&);
    void apply_state(D3D12_GRAPHICS_PIPELINE_STATE_DESC&,std::string& key,const Target&);
    // The texture / sampler tables (allocated before any state is recorded: an
    // allocation may submit the open list).
    void bind_textures(D3D12_GPU_DESCRIPTOR_HANDLE& views,D3D12_GPU_DESCRIPTOR_HANDLE& samplers);
    const Blob& bind_pixel(bool temporal,bool prior);
    // Records the pipeline, root parameters and tables of a draw (vs: VS b0..b3).
    void bind_draw(D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc,const std::string& key,const D3D12_GPU_VIRTUAL_ADDRESS* vs,
                   D3D12_GPU_DESCRIPTOR_HANDLE views,D3D12_GPU_DESCRIPTOR_HANDLE samplers);
    void fullscreen(const Blob& vs,const Blob& ps,const char* name,Image& source,D3D12_CPU_DESCRIPTOR_HANDLE rtv,Image& dst,unsigned dst_sub,unsigned w,unsigned h,bool linear,bool arcade_glow=false);
    bool draw_native(std::uint32_t type,std::int32_t base,std::uint32_t start,std::uint32_t count);
    const Blob& vertex_program(const platform::PcShaderProgram&,bool temporal);
    Image* geometry(std::uint32_t handle);
    void unlock(std::uint32_t handle)override{geometry_.erase(handle);}
    void prepare_points(std::uint32_t count,const void* data,std::uint32_t stride);
    Texture* texture(std::uint32_t);
    D3D12_RESOURCE_DESC texture_resource_desc(const Object&)const;   // a game texture's GPU image (BC when its blocks are kept)
    const Blob& pixel_program(unsigned kind,const platform::PcShaderProgram*,bool sample,bool temporal);
    unsigned transparency_mode()const;
    void allocate_back(unsigned width,unsigned height);
    void ensure_msaa();
    void begin_temporal();bool finish_temporal();
    bool temporal_live()const;   // the scene goes to the temporal targets
    // The temporal draw constants: pixel b3 (render size, previous position
    // valid, blended) and vertex b1 (the jitter in clip units, then the same).
    std::array<float,4> temporal_meta(bool prior)const;
    std::array<float,8> temporal_vertex(bool prior)const;
    // The draw history: the same draw (enhancements::fsr_draw_identity) in the previous frame.
    struct TemporalRecord;
    const TemporalRecord* temporal_previous(const Image* index,const std::string& signature,std::uint32_t start,std::uint32_t count,std::int32_t base);
    void temporal_record(const Image* index,const std::string& signature,std::uint32_t start,std::uint32_t count,std::int32_t base,
                         const std::array<std::shared_ptr<Image>,4>& streams,const std::array<std::uint32_t,4>& offsets,const std::array<std::uint32_t,4>& strides);
    std::map<std::uint32_t,std::shared_ptr<Image>> geometry_;   // shared with the temporal history
    std::map<std::string,Blob> vertex_programs_;
    std::map<std::string,std::vector<D3D12_INPUT_ELEMENT_DESC>> native_layouts_;
    std::vector<Vertex> batch_;
    std::map<std::uint32_t,Texture> textures_;
    std::map<std::uint64_t,std::unique_ptr<d3d12::View>> colour_views_;   // texture<<32 | face<<16 | level
    struct Depth {std::unique_ptr<Image> image;std::unique_ptr<d3d12::View> dsv;};
    std::map<std::uint32_t,Depth> depth_views_;
    std::unique_ptr<Image> back_colour_,back_depth_,msaa_colour_,msaa_depth_,fxaa_copy_;
    std::unique_ptr<d3d12::View> back_rtv_,back_dsv_,msaa_rtv_,msaa_dsv_;
    Blob vertex_,vertex_temporal_,ffp_,ffp_ss_,ffp_temporal_,fxaa_vertex_,fxaa_pixel_,blit_vertex_,blit_pixel_;bool ss_ready_{};
    ID3D12PipelineState* fullscreen_pipeline(const Blob& vs,const Blob& ps,const char* name);
    std::map<std::uint32_t,Blob> shader_programs_,shader_programs_ss_,shader_programs_temporal_;
    std::unique_ptr<Image> default_input_;
    unsigned frame_draws_{},frame_vertices_{};bool gpu_frame_{};
    unsigned back_w_{},back_h_{},msaa_{1},msaa_samples_{};
    bool msaa_live_{},ui_rect_{},fxaa_{},scene_finished_{},batch_rhw_{};
    bool ui_full_{},layer_2d_{};
    // Port: shader catalogue (pc_soft_d3d9.hpp): the pipeline-relevant options and the
    // back-buffer variants (scene: multisampled / upscaled; the 2D layer after it).
    std::uint64_t warm_key()const override;
    unsigned catalogue_back_modes()override;
    void catalogue_back_mode(int mode)override;
    bool back_saved_{},saved_msaa_live_{},saved_layer_2d_{},saved_scene_finished_{};
    // The scene variants the warm replays (every MSAA count, each transparency mode), its own small
    // multisampled targets per count, and the frame's ones put back after it.
    struct WarmScene {unsigned samples;std::uint8_t transparency;};
    struct WarmTarget {std::unique_ptr<Image> colour,depth;std::unique_ptr<d3d12::View> rtv,dsv;};
    std::vector<WarmScene> warm_scenes_;std::map<unsigned,WarmTarget> warm_targets_;
    WarmTarget saved_msaa_target_;unsigned saved_msaa_{},saved_msaa_samples_{};std::uint8_t saved_transparency_{};bool warm_swapped_{};
    bool msaa_available(unsigned samples);
    void swap_msaa(WarmTarget& t);
    bool ui_draw()const{return (enhancements::ui_layer_full_frame()||(ui_rect_&&(layer_2d_||enhancements::ui_layer_flush())))&&colour_target_==BackBuffer;}
    float ui_side()const;
    // The pixel constants of the draw being recorded (bind_pixel).
    D3D12_GPU_VIRTUAL_ADDRESS ps_constants_[4]{};
    // What the command list holds (draw-time memo, valid for one list generation): a call that
    // would set the same value is skipped, tables and constants are reused while their inputs do
    // not change. The other recorders (fullscreen, the upscalers, the display) forget it.
    struct Bound {
        unsigned generation{~0u};
        ID3D12PipelineState* pso{};std::string pso_key;
        D3D12_GPU_VIRTUAL_ADDRESS cbv[8]{};bool cbv_valid[8]{};
        D3D12_GPU_DESCRIPTOR_HANDLE views{},samplers{};bool tables{};
        D3D12_CPU_DESCRIPTOR_HANDLE srvs[12]{};std::array<D3D12_SAMPLER_DESC,6> descs{};bool table_inputs{};
        D3D12_GPU_DESCRIPTOR_HANDLE table_views{},table_samplers{};
        // The inputs of the bound tables (bind_textures): the same handles, target and sampler states
        // give the same views and samplers, so the tables are reused without rebuilding them.
        std::uint32_t in_textures[6]{},in_target{};std::array<std::array<std::uint32_t,14>,6> in_sampler{};Image* in_images[6]{};bool inputs{};
        D3D12_VIEWPORT vp{};D3D12_RECT scissor{};bool viewport{};
        UINT stencil_ref{};bool stencil{};float factor[4]{};bool blend_factor{};
        D3D12_CPU_DESCRIPTOR_HANDLE rtv[4]{};D3D12_CPU_DESCRIPTOR_HANDLE dsv{};unsigned rtv_count{};bool dsv_bound{},targets{};
        int topology{-1};D3D12_VERTEX_BUFFER_VIEW vb[9]{};unsigned vb_count{};D3D12_INDEX_BUFFER_VIEW ib{};bool ib_valid{};
    } bound_{};
    void invalidate_bound(){bound_=Bound{};}
    void check_generation();   // a new list generation starts with nothing bound
    // Constant buffers re-sent only when their bytes change (same generation).
    struct ConstantMemo {std::vector<std::uint8_t> bytes;D3D12_GPU_VIRTUAL_ADDRESS va{};unsigned generation{~0u};};
    ConstantMemo vs_memo_,fix_memo_,input_fix_memo_,ps_memo_[3];
    D3D12_GPU_VIRTUAL_ADDRESS constants(ConstantMemo&,const void* data,std::size_t bytes,std::size_t reserve=0);
    std::map<std::uint64_t,const Blob*> vs_by_handle_;
    std::string layout_key_,signature_,pso_key_;   // per-draw scratch, reused   // vertex_programs_ by D3D9 handle << 1 | temporal (dropped at Release)
    std::unique_ptr<Temporal> temporal_;
    // One previous upscaler, bounded: repeated menu toggles reuse its SDK context.
    std::unique_ptr<Temporal> temporal_spare_;
    enhancements::FsrSettings fsr_requested_{};
    std::array<float,3> fsr_camera_{0.1f,1000.f,1.f};
    bool fsr_cut_{},fsr_failed_{},fsr4_failed_{},dlss_failed_{};
};
}
