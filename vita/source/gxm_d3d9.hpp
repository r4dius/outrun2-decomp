#pragma once
// PcD3D9Device on sceGxm directly (the Vita's second backend, beside VitaGLD3D9Device): the
// same draw paths (the D3D9 vertex shaders on the GPU as Cg, the CPU vertex path for the rest,
// the generated pixel programs of gl_shaders.hpp), with the GXM work vitaGL did per draw done
// here once: programs patched per vertex layout and blend state and cached, the pipeline
// state set only when it changes, vertex streams pointing into the game's buffers at any
// offset (no range copies), uniforms written straight into the GXM ring.
#include "vita_backend.hpp"
#include "gl_shaders.hpp"
#include "gxm_context.hpp"
#include "gxm_texture.hpp"
#include "gl_display.hpp"
#include "gxm_psp.hpp"
#include <array>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
namespace outrun::vita_runtime {
class GxmD3D9Device final: public VitaD3D9Device {
public:
    GxmD3D9Device(unsigned width,unsigned height);
    ~GxmD3D9Device()override;
    std::uint32_t create_texture_from_file(const platform::PcTextureFileRequest&)override;
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    void draw_primitive_up(std::uint32_t,std::uint32_t,const void*,std::uint32_t)override;
    void clear(std::uint32_t,std::uint32_t,float,std::uint32_t)override;
    void unlock_rect(std::uint32_t)override;
    void release(std::uint32_t)override;
    void set_render_target(std::uint32_t,std::uint32_t)override;
    void set_depth_stencil_surface(std::uint32_t)override;
    void stretch_rect(std::uint32_t,const std::int32_t*,std::uint32_t,const std::int32_t*,std::uint32_t)override;
    std::uint8_t* lock(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    void unlock(std::uint32_t)override;
    void query_issue(std::uint32_t,std::uint32_t)override;
    std::uint32_t query_get_data(std::uint32_t,std::uint32_t&)override;
    // State setters: a change (not a redundant set) moves state_serial_, so a draw whose state, shaders and
    // vertex format did not change reuses the last draw's program and pipeline state as they are.
    void set_render_state(std::uint32_t s,std::uint32_t v)override{if(s<render.size()&&render[s]!=v){render[s]=v;++state_serial_;}}
    void set_texture_stage_state(std::uint32_t s,std::uint32_t t,std::uint32_t v)override{
        if(s<stage.size()&&t<stage[0].size()&&stage[s][t]!=v){stage[s][t]=v;++state_serial_;}}
    void set_texture(std::uint32_t s,std::uint32_t t)override{if(s<textures.size()&&textures[s]!=t){textures[s]=t;++state_serial_;}}
    void set_pixel_shader(std::uint32_t s)override{if(pixel_shader!=s){pixel_shader=s;++state_serial_;}}
    void set_vertex_shader(std::uint32_t s)override{if(vertex_shader!=s){vertex_shader=s;++state_serial_;}}
    void set_vertex_declaration(std::uint32_t d)override{if(declaration!=d){declaration=d;++state_serial_;}}
    void set_fvf(std::uint32_t v)override{if(fvf_!=v){fvf_=v;++state_serial_;}}
    void begin_frame()override;
    void end_frame()override;
    void resize_back_buffer(unsigned width,unsigned height)override;
    unsigned back_texture()const override{return back_handle_;}
    unsigned presentation_width()const override{return back_.width;}
    unsigned presentation_height()const override{return back_.height;}
#if OR2_VITA_OPT
    void draw_psp_stage(const std::vector<platform::psp::Submission>&);
#endif
private:
#if OR2_VITA_OPT
    std::unique_ptr<GxmPspRenderer> psp_;
#endif
    // The texture with the sampler state of its last use (address modes, filters): rebuilt only when
    // that state or the image changes, instead of five sceGxmTextureSet* calls per stage and draw.
    struct Configured {SceGxmTexture texture{};std::uint32_t key{~0u};const void* data{};};
    struct Texture {gxm::Image image;bool cube{};unsigned width{},height{};bool split{};gxm::Image faces[6];Configured configured;};
    Texture* texture(std::uint32_t handle);
    const SceGxmTexture* sampled(const Texture& t,unsigned face)const{return t.split?&t.faces[face].texture:&t.image.texture;}
    gxm::Surface* surface_of_target(std::uint32_t colour_target);
    void raster(const Vertex*,unsigned)override;
    void flush();
    void bind_target(bool draw=false);   // draw: the viewport of the batch (its 2D placement)
    bool ui_draw()const;
    float ui_side()const;
    std::map<std::uint32_t,Texture> textures_;
    Texture* stage_textures_[6]{};   // the stages' textures of the draw being prepared (prepare / submit)
    std::map<std::uint64_t,gxm::Surface> targets_;   // (texture handle, face, level)
    gxm::Image back_image_{};gxm::Surface back_{};unsigned back_handle_{};
    bool blend_factor_pass_{};
    unsigned frame_index_{};
    // A pixel/vertex program pair: the compiled programs, their parameters, and the patched
    // programs per vertex layout and per blend state.
    struct Program {
        gxm::Program vertex,fragment;
        const SceGxmProgramParameter *fog_colour{},*fog_params{},*alpha_ref{},*tfactor{},*konst[4]{},*pc{},*bump{},*lum{},*constants{},*clip_fix{};
        int samplers[6]{-1,-1,-1,-1,-1,-1};int face_samplers[6]{-1,-1,-1,-1,-1,-1};int split_stage{-1};
        int attributes[12]{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};int inputs[16]{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
        std::uint32_t varyings{};bool vertex_uniforms{},fragment_uniforms{},rhw{};
        unsigned constants_count{};std::vector<std::pair<std::uint8_t,std::uint8_t>> constant_runs;   // the C[] runs (first, count) the vertex blobs read
        // Byte offsets of the uniforms in the default uniform buffers (-1: not read), written directly.
        int at_constants{-1},at_clip_fix{-1},at_wvp{-1},at_fog_colour{-1},at_fog_params{-1},at_alpha_ref{-1},at_tfactor{-1},at_konst[4]{-1,-1,-1,-1},at_pc{-1},at_bump{-1},at_lum{-1};
        mutable std::unordered_map<std::uint64_t,SceGxmVertexProgram*> layouts;
        mutable std::unordered_map<std::uint32_t,SceGxmFragmentProgram*> blends;
    };
    const Program& program(const FragmentKey&,const VertexKey* native);
    const Program& prepare(const VertexKey* native,std::uint64_t vertex_id=0);
    // The last full prepare: its state serial, vertex program identity (0: none to reuse) and result.
    std::uint32_t state_serial_{1},prepared_serial_{};std::uint64_t prepared_vertex_{};const Program* prepared_{};bool bump_serial_{};
    // The last vertex layout set (program, attributes, streams): an identical one skips the patcher lookup.
    const Program* layout_program_{};SceGxmVertexAttribute layout_attributes_[16]{};SceGxmVertexStream layout_streams_[4]{};
    unsigned layout_counts_{~0u};SceGxmVertexProgram* layout_vp_{};
    // The vertex layout and blend state of the draw, its programs, uniforms and textures.
    void submit(const Program&,const SceGxmVertexAttribute*,unsigned attributes,const SceGxmVertexStream*,unsigned streams);
    void apply_state();
    // Diagnostic modes 22-25: draws with a depth bias / the stencil test / blending left out.
    // 25: draws sampling a cube texture loaded from a file.
    bool skipped(){using namespace platform::d3d9;
        if(g_vita_debug==25u)for(unsigned s=0;s<6;++s)if(auto* t=texture(textures[s]);t&&t->cube&&!t->split)return true;
        return (g_vita_debug==22u&&render[RS_DEPTHBIAS]!=0u)||(g_vita_debug==23u&&render[RS_STENCILENABLE])||(g_vita_debug==24u&&render[RS_ALPHABLENDENABLE]);}
    // D3DRS_DEPTHBIAS as a clip-space z offset (times w): D3D9 adds it to the depth after the
    // viewport's MinZ..MaxZ mapping, so it is divided by that range. sceGxm's depth bias units differ.
    float clip_bias()const{using namespace platform::d3d9;const float b=f(render[RS_DEPTHBIAS]),r=soft_viewport_.max_z-soft_viewport_.min_z;return b!=0.f&&r>0.f?b/r:0.f;}
    std::uint32_t blend_key()const;
    bool draw_native(std::uint32_t type,std::int32_t base,std::uint32_t start,std::uint32_t count);
    bool draw_native_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride);
    // Fixed-function untransformed user-pointer draws on the GPU (vertex_ffp_cg) instead of the CPU path.
    bool draw_ffp_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride);
    bool up_offscreen(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride);
    const void* gpu_buffer(std::uint32_t handle);
    void draw_sequential(SceGxmPrimitiveType type,std::size_t vertices);
    std::unordered_map<std::string,Program> programs_;
    struct FastProgram {std::vector<std::uint32_t> words;const Program* program;};
    std::unordered_map<std::uint64_t,std::vector<FastProgram>> fast_programs_;
    std::vector<std::uint32_t> key_words_;
    // R18k: the program key list (program_keys.bin) and the programs still to build before a race.
    std::vector<std::vector<std::uint32_t>> prewarm_queue_;bool prewarm_loaded_{};
    std::unordered_map<std::uint64_t,bool> listed_keys_;
    void record_program_key(std::uint64_t hash,const std::vector<std::uint32_t>& words);
public:
    // Builds listed programs not built yet for up to budget_us; returns how many remain.
    std::size_t prewarm_programs(unsigned budget_us);
private:
    FragmentKey fragment_key_;VertexKey vertex_key_;
    std::unordered_map<std::string,gxm::Program> vertex_shaders_;   // by Cg text (vertex_cg / vertex_native_cg)
    std::unordered_map<std::string,gxm::Program> fragment_shaders_;
    // The GXM state last set: a draw with the same values sets nothing. A new scene clears it.
    std::array<std::uint32_t,26> applied_state_{};bool applied_state_valid_{};
    std::array<std::int32_t,6> applied_viewport_{};bool applied_viewport_valid_{};
    const SceGxmVertexProgram* applied_vertex_{};const SceGxmFragmentProgram* applied_fragment_{};
    // The fragment textures last set, by sampler index (configured texture, its key): unchanged ones are not set again.
    const Configured* applied_textures_[16]{};std::uint32_t applied_texture_keys_[16]{};
    void invalidate_state(){applied_state_valid_=false;applied_viewport_valid_=false;applied_vertex_=nullptr;applied_fragment_=nullptr;
        for(auto& t:applied_textures_)t=nullptr;}
    // A game buffer's GPU copy: the byte range written since the last upload, the lock flags seen,
    // the scene fence of its last draw (the GPU may still read it before that fence passes).
    struct GpuBuffer {void* data{};std::size_t size{};bool dirty{true};std::size_t from{},to{};std::uint32_t lock_flags{};std::uint32_t fence{};};
    std::uint64_t upload_bytes_{},uploads_{},uploads_new_{};   // per traced period
    std::map<std::uint32_t,GpuBuffer> buffers_;
    std::uint16_t* sequence_{};   // indices 0..65535 for the draws without an index buffer
    std::vector<Vertex> batch_;bool batch_rhw_{};
    // Occlusion queries: the visibility counter of each game query and the fence of its scene.
    std::map<std::uint32_t,std::uint32_t> query_fence_;std::uint32_t active_query_{};
    std::vector<Vertex> indexed_vertices_;std::vector<std::uint32_t> vertex_epochs_;std::uint32_t vertex_epoch_{};
    void clipped_triangle(const Vertex&,const Vertex&,const Vertex&);
    // Clears and StretchRect: small programs of their own.
    struct Utility {gxm::Program vertex,fragment;SceGxmVertexProgram* vp{};SceGxmFragmentProgram* fp[2]{};const SceGxmProgramParameter *depth{},*colour{};int sampler{-1};};
    Utility clear_{},copy_{};
    void patch_utility(Utility&,const char*,const char*,bool);
    std::uint16_t* quad_indices_{};
    void make_utilities();
};
}
