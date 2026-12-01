#pragma once
// PcD3D9Device on vitaGL (PS Vita). The game-facing objects, state and the
// vertex stage stay with the common software device (the D3D9 vertex shaders
// run on the CPU, as on the Vulkan ports' fallback path, then are clipped);
// the transformed triangles are drawn by the GPU with a Cg pixel program
// generated for each pipeline state (gl_shaders.hpp). Textures go to the GPU
// as they are loaded (BC1/2/3 stay compressed) and keep no CPU copy.
#include "vita_backend.hpp"
#include "gl_shaders.hpp"
#include <array>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
namespace outrun::vita_runtime {
class VitaGLD3D9Device final: public VitaD3D9Device {
public:
    VitaGLD3D9Device(unsigned width,unsigned height);
    ~VitaGLD3D9Device()override;
    std::uint32_t create_texture_from_file(const platform::PcTextureFileRequest&)override;
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override;
    void draw_primitive_up(std::uint32_t,std::uint32_t,const void*,std::uint32_t)override;
    void clear(std::uint32_t,std::uint32_t,float,std::uint32_t)override;
    void unlock_rect(std::uint32_t)override;
    void release(std::uint32_t)override;
    void set_render_target(std::uint32_t,std::uint32_t)override;
    void set_depth_stencil_surface(std::uint32_t)override;
    void stretch_rect(std::uint32_t,const std::int32_t*,std::uint32_t,const std::int32_t*,std::uint32_t)override;
    void unlock(std::uint32_t)override;
    void query_issue(std::uint32_t,std::uint32_t)override;
    std::uint32_t query_get_data(std::uint32_t,std::uint32_t&)override;
    bool texture_level_size(std::uint32_t,std::uint32_t,std::uint32_t&,std::uint32_t&)override;
    void begin_frame()override;
    void end_frame()override;
    void resize_back_buffer(unsigned width,unsigned height)override;
    unsigned back_texture()const override{return back_.colour;}
    unsigned presentation_width()const override{return back_.width;}
    unsigned presentation_height()const override{return back_.height;}
private:
    struct GlTexture {unsigned id{};bool cube{};unsigned width{},height{},levels{};std::array<std::uint32_t,14> sampler{};bool sampler_set{};
        unsigned faces[6]{};bool split{};};   // split: a cube the game renders, six 2D textures (vitaGL has no cube render target)
    struct Target {unsigned fbo{},colour{},depth{},width{},height{};};
    GlTexture* texture(std::uint32_t handle);
    void raster(const Vertex*,unsigned)override;
    void flush();
    void bind_target(bool draw=false);   // draw: the viewport of the batch (its 2D placement)
    bool ui_draw()const;                 // a 2D layer draw into the back buffer's 4:3 rectangle
    float ui_side()const;                // PC units beyond 0..640 on each side for the full-width HUD
    std::map<std::uint32_t,GlTexture> textures_;
    std::map<std::uint64_t,Target> surface_targets_;   // (texture handle, face, level)
    Target back_{};
    unsigned bound_fbo_{~0u};
    unsigned copy_buffers_[18]{};   // draw_native's vertex ranges (one per D3D stream), indices [16], draw_native_up's vertices [17]
    unsigned batch_buffer_{};   // the CPU path's vertices, a new GPU copy per draw
    bool blend_factor_pass_{};
    unsigned frame_index_{};   // begin_frame count (diagnostic traces)
    struct Program {unsigned id{};int fog_colour{-1},fog_params{-1},alpha_ref{-1},tfactor{-1},konst[4]{-1,-1,-1,-1},pc{-1},bump{-1},lum{-1};
        int constants{-1},clip_fix{-1};int samplers[6]{-1,-1,-1,-1,-1,-1};int face_samplers[6]{-1,-1,-1,-1,-1,-1};int split_stage{-1};int attributes[12]{};int inputs[16]{};std::uint32_t varyings{};};
    const Program& program(const FragmentKey&,const VertexKey* native);
    const Program& prepare(const VertexKey* native);
    void apply_state();
    bool draw_native(std::uint32_t type,std::int32_t base,std::uint32_t start,std::uint32_t count);
    // DrawPrimitiveUP with a vertex shader on the GPU (the car's shadow volumes), as draw_native.
    bool draw_native_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride);
    // A fixed-function DrawPrimitiveUP whose vertices are all outside one clip plane: nothing to draw.
    bool up_offscreen(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride);
    unsigned gl_buffer(std::uint32_t handle);
    std::unordered_map<std::string,Program> programs_;
    // The per-draw program lookup: the keys as words (no string building), hashed; the full words
    // are compared, so a hash collision only costs a slower lookup.
    struct FastProgram {std::vector<std::uint32_t> words;const Program* program;};
    std::unordered_map<std::uint64_t,std::vector<FastProgram>> fast_programs_;
    std::vector<std::uint32_t> key_words_;
    FragmentKey fragment_key_;VertexKey vertex_key_;   // reused each draw (their blob vectors keep their capacity)
    std::uint32_t enabled_attributes_{};                 // vertex attribute arrays left enabled by the last draw
    // The GL state last set by apply_state / bind_target: the next draw with the same values sets
    // nothing (vitaGL validates each call). Cleared by anything else that changes GL state.
    std::array<std::uint32_t,24> applied_state_{};bool applied_state_valid_{};std::uint32_t applied_bias_{},applied_slope_{};
    std::array<std::int32_t,6> applied_viewport_{};bool applied_viewport_valid_{};
    void invalidate_gl_state(){applied_state_valid_=false;applied_viewport_valid_=false;}
    std::map<std::uint32_t,unsigned> vertex_shaders_;
    std::unordered_map<std::string,unsigned> native_vertex_shaders_;
    struct GlBuffer {unsigned id{};bool uploaded{};};
    std::map<std::uint32_t,GlBuffer> buffers_;
    std::map<std::uint32_t,std::map<std::uint64_t,std::pair<unsigned,unsigned>>> index_ranges_;
    std::vector<Vertex> batch_;bool batch_rhw_{};
    std::uint32_t active_query_{};std::map<std::uint32_t,unsigned> gl_queries_;std::map<std::uint32_t,bool> query_pending_;
    std::vector<Vertex> indexed_vertices_;std::vector<std::uint32_t> vertex_epochs_;std::uint32_t vertex_epoch_{};
    void clipped_triangle(const Vertex&,const Vertex&,const Vertex&);
};
}
