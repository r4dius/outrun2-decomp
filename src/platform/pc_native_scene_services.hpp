#pragma once
#include "platform/pc_d3d9.hpp"
#include "render/compatibility_census.hpp"

namespace outrun::platform {

// CPU-side scene access. The typed renderer owns every actual allocation
// and submission, and the scene's render records own the active state.
class PcNativeSceneServices final {
public:
    float diagnostic_side()const {return display_side_;}
    void set_display_side(float side){display_side_=side;}
    bool two_sided_stencil_supported()const {return true;}

    std::uint32_t get_render_state(std::uint32_t key)const;
    void set_render_state(std::uint32_t key,std::uint32_t value);
    std::uint32_t get_texture(std::uint32_t stage);
    void set_texture(std::uint32_t stage,std::uint32_t token);
    std::uint32_t get_texture_stage_state(std::uint32_t stage,std::uint32_t key);
    void set_texture_stage_state(std::uint32_t stage,std::uint32_t key,std::uint32_t value);
    std::uint32_t get_sampler_state(std::uint32_t stage,std::uint32_t key);
    void set_sampler_state(std::uint32_t stage,std::uint32_t key,std::uint32_t value);
    void get_viewport(std::uint32_t words[6])const;
    void set_viewport(const std::uint32_t words[6]);
    void set_fvf(std::uint32_t format);
    void set_vertex_shader(std::uint32_t program);
    void set_pixel_shader(std::uint32_t program);
    PcD3D9PipelineBindings pipeline_bindings()const;
    void set_transform(std::uint32_t selector,const float matrix[16]);
    void set_light(std::uint32_t index,const std::uint32_t* words);
    void light_enable(std::uint32_t index,std::uint32_t enabled);
    void set_material(const float values[17]);
    void diagnostic_drain();
    DiagnosticResources diagnostic_resources(){return {};}
    std::size_t debug_stencil_nonzero()const{return 0;}
    std::array<int,4> debug_stencil_box()const{return {0,0,-1,-1};}
    std::uint64_t debug_colour_sum()const{return 0;}
    std::size_t debug_shaded()const{return 0;}
    const PcD3D9StateDevice* state_mirror()const{return nullptr;}
    native_course_api::Transport* native_course_transport(){return nullptr;}
    PcPreparedRecipeSupport prepared_recipe_support()const{return {};}
    bool try_draw_surface_batch(const PcSurfaceBatch&){return false;}
    bool retains_bound_texture_tokens()const{return false;}
    void release_bound_texture_token(std::uint32_t token){release(token);}

    // Compatibility calls in the shared source have no native allocation
    // or draw behind them. The required producers own the live resources.
    std::uint32_t buffer_size(std::uint32_t){return 0;}
    PcBufferReadView buffer_read_view(std::uint32_t){return {};}
    std::uint32_t create_immutable_geometry(const PcImmutableBufferSource&,bool){return 0;}
    std::uint32_t create_occlusion_query(){return 0;}
    void query_issue(std::uint32_t,std::uint32_t){}
    std::uint32_t query_get_data(std::uint32_t,std::uint32_t& samples){samples=0;return 1;}
    std::uint32_t query_answer_frames(){return 0;}
    double occlusion_sample_density(){return 1.0;}
    std::uint32_t get_back_buffer(){return 0;}
    std::uint32_t get_render_target(std::uint32_t){return 0;}
    std::uint32_t get_depth_stencil_surface(){return 0;}
    void set_render_target(std::uint32_t,std::uint32_t){}
    void set_depth_stencil_surface(std::uint32_t){}
    std::uint32_t get_surface_level(std::uint32_t,std::uint32_t){return 0;}
    std::uint32_t get_cube_map_surface(std::uint32_t,std::uint32_t,std::uint32_t){return 0;}
    bool texture_level_size(std::uint32_t,std::uint32_t,std::uint32_t& width,std::uint32_t& height){
        width=height=0;
        return false;
    }
    std::uint8_t* lock_rect(std::uint32_t,std::uint32_t& pitch){pitch=0;return nullptr;}
    void unlock_rect(std::uint32_t){}
    bool stretch_twice_supported(){return false;}
    bool defer_additive_composite(std::uint32_t,std::uint32_t,std::uint32_t){return false;}
    DiagnosticTextureAlpha diagnostic_texture_alpha(std::uint32_t){return {};}

    // Geometry and shader constants are owned by the native producer.
    void set_vertex_declaration(std::uint32_t){}
    void set_stream_source(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t){}
    void set_indices(std::uint32_t){}
    void set_vertex_shader_constant_f(std::uint32_t,const float*,std::uint32_t){}
    void set_pixel_shader_constant_f(std::uint32_t,const float*,std::uint32_t){}

    void add_ref(std::uint32_t token){
        if(render::typed::NativeTextureTokens::contains(token))render::typed::backend().texture_tokens.add_ref(token);
    }
    void release(std::uint32_t token){
        if(render::typed::NativeTextureTokens::contains(token))render::typed::backend().texture_tokens.release(token);
    }

    std::uint32_t create_vertex_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t){return refuse(Census::Buffer);}
    std::uint32_t create_index_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t){return refuse(Census::Buffer);}
    std::uint8_t* lock(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t){
        refuse(Census::BufferLock);return nullptr;
    }
    void unlock(std::uint32_t){}
    std::uint32_t create_vertex_declaration(const PcVertexElement*){return refuse(Census::Declaration);}
    std::uint32_t get_declaration(std::uint32_t,PcVertexElement*){return 0;}
    std::uint32_t create_vertex_shader(const std::uint32_t*){return refuse(Census::Shader);}
    std::uint32_t create_pixel_shader(const std::uint32_t*){return refuse(Census::Shader);}
    std::uint32_t create_texture_from_file(const PcTextureFileRequest&){return refuse(Census::TextureFile);}
    std::uint32_t create_cube_texture(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t){
        return refuse(Census::EmptyTexture);
    }
    std::uint32_t create_texture(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t){
        return refuse(Census::EmptyTexture);
    }
    std::uint32_t create_depth_stencil_surface(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t){
        return refuse(Census::DepthSurface);
    }

    void clear(std::uint32_t,std::uint32_t,float,std::uint32_t){
        refuse(Census::Clear);
    }
    void stretch_rect(std::uint32_t,const std::int32_t*,std::uint32_t,const std::int32_t*,std::uint32_t){
        refuse(Census::StretchRect);
    }
    void stretch_rect_twice(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t){
        refuse(Census::StretchRect);
    }
    void draw_primitive_up(std::uint32_t,std::uint32_t,const void*,std::uint32_t){
        refuse(Census::DrawUp);
    }
    void draw_indexed_primitive_up(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,const void*,std::uint32_t,const void*,std::uint32_t){
        refuse(Census::DrawUp);
    }
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t){
        refuse(Census::DrawIndexed);
        return 1u;
    }
private:
    using Census=render::compatibility_census::Kind;
    static std::uint32_t refuse(Census kind){
        render::compatibility_census::note(kind);
        return 0;
    }
    float display_side_{};
};

}
