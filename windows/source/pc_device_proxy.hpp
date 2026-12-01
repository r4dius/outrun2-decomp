#pragma once
// The PC device the game holds (PcSceneRenderer and every module bound to it): a
// fixed address over the current API's device, so the GRAPHICS API row of
// Options > Settings can replace the device while the game runs (renderer.cpp
// windows_renderer_switch_api moves the D3D9 objects into the new one).
// Generated from the virtual methods of src/platform/pc_d3d9.hpp: every call
// goes to the current device; the sprite forwards to that device's sprite.
#include "platform/pc_d3d9.hpp"
namespace outrun::windows_runtime {
class PcDeviceProxy final:public platform::PcD3D9Device {
    using DiagnosticResources=platform::DiagnosticResources;
    using DiagnosticTextureAlpha=platform::DiagnosticTextureAlpha;
    using PcD3D9StateDevice=platform::PcD3D9StateDevice;
    using PcD3DXSprite=platform::PcD3DXSprite;using PcVertexElement=platform::PcVertexElement;
    using PcTextureFileRequest=platform::PcTextureFileRequest;using PcD3D9PipelineBindings=platform::PcD3D9PipelineBindings;
    using PcSurfaceBatch=platform::PcSurfaceBatch;
    using PcPreparedRecipeSupport=platform::PcPreparedRecipeSupport;
    using NativeCourseTransport=platform::native_course_api::Transport;
public:
    explicit PcDeviceProxy(platform::PcD3D9Device& inner):inner_(&inner){}
    platform::PcD3D9Device& inner()const{return *inner_;}
    bool retains_bound_texture_tokens()const noexcept override{return inner_->retains_bound_texture_tokens();}
    void release_bound_texture_token(std::uint32_t texture)override{inner_->release_bound_texture_token(texture);}
    void set_inner(platform::PcD3D9Device& inner){inner_=&inner;}
    DiagnosticResources diagnostic_resources() override{return inner_->diagnostic_resources();}
    void diagnostic_drain() override{inner_->diagnostic_drain();}
    const PcD3D9StateDevice* state_mirror() const override{return inner_->state_mirror();}
    PcD3D9PipelineBindings pipeline_bindings() const override{return inner_->pipeline_bindings();}
    float diagnostic_side() const override{return inner_->diagnostic_side();}
    std::uint32_t create_vertex_buffer(std::uint32_t length,std::uint32_t usage,std::uint32_t fvf,std::uint32_t pool) override{return inner_->create_vertex_buffer(length,usage,fvf,pool);}
    std::uint32_t create_index_buffer(std::uint32_t length,std::uint32_t usage,std::uint32_t format,std::uint32_t pool) override{return inner_->create_index_buffer(length,usage,format,pool);}
    std::uint32_t create_immutable_geometry(const platform::PcImmutableBufferSource& source,bool index)override{
        return inner_->create_immutable_geometry(source,index);
    }
    std::uint8_t* lock(std::uint32_t buffer,std::uint32_t offset,std::uint32_t size,std::uint32_t flags) override{return inner_->lock(buffer,offset,size,flags);}
    void unlock(std::uint32_t buffer) override{inner_->unlock(buffer);}
    std::uint32_t buffer_size(std::uint32_t buffer) override{return inner_->buffer_size(buffer);}
    std::size_t debug_stencil_nonzero() const override{return inner_->debug_stencil_nonzero();}
    bool two_sided_stencil_supported() const override{return inner_->two_sided_stencil_supported();}
    std::array<int,4> debug_stencil_box() const override{return inner_->debug_stencil_box();}
    std::uint64_t debug_colour_sum() const override{return inner_->debug_colour_sum();}
    std::size_t debug_shaded() const override{return inner_->debug_shaded();}
    std::uint32_t create_vertex_declaration(const PcVertexElement* elements) override{return inner_->create_vertex_declaration(elements);}
    std::uint32_t create_vertex_shader(const std::uint32_t* tokens) override{return inner_->create_vertex_shader(tokens);}
    void set_vertex_shader_constant_f(std::uint32_t start,const float* data,std::uint32_t vec4_count) override{inner_->set_vertex_shader_constant_f(start,data,vec4_count);}
    std::uint32_t create_texture_from_file(const PcTextureFileRequest& a0) override{return inner_->create_texture_from_file(a0);}
    std::uint32_t create_texture_from_owned_file(PcTextureFileRequest q,std::shared_ptr<const std::vector<std::uint8_t>> file) override{return inner_->create_texture_from_owned_file(q,file);}
    std::uint32_t reserve_handle() override{return inner_->reserve_handle();}
    bool make_texture_resident(std::uint32_t texture) override{return inner_->make_texture_resident(texture);}
    bool make_shader_resident(std::uint32_t shader) override{return inner_->make_shader_resident(shader);}
    bool texture_resident_ready(std::uint32_t texture) override{return inner_->texture_resident_ready(texture);}
    std::size_t texture_file_bytes(std::uint32_t texture) const override{return inner_->texture_file_bytes(texture);}
    void create_next_as(std::uint32_t handle) override{inner_->create_next_as(handle);}
    std::uint32_t reserve_query() override{return inner_->reserve_query();}
    void add_ref(std::uint32_t object) override{inner_->add_ref(object);}
    void release(std::uint32_t object) override{inner_->release(object);}
    std::uint32_t get_render_state(std::uint32_t state) override{return inner_->get_render_state(state);}
    void set_render_state(std::uint32_t state,std::uint32_t value) override{inner_->set_render_state(state,value);}
    std::uint32_t get_texture(std::uint32_t stage) override{return inner_->get_texture(stage);}
    void set_texture(std::uint32_t stage,std::uint32_t texture) override{inner_->set_texture(stage,texture);}
    std::uint32_t get_texture_stage_state(std::uint32_t stage,std::uint32_t type) override{return inner_->get_texture_stage_state(stage,type);}
    void set_texture_stage_state(std::uint32_t stage,std::uint32_t type,std::uint32_t value) override{inner_->set_texture_stage_state(stage,type,value);}
    std::uint32_t get_sampler_state(std::uint32_t sampler,std::uint32_t type) override{return inner_->get_sampler_state(sampler,type);}
    void set_sampler_state(std::uint32_t sampler,std::uint32_t type,std::uint32_t value) override{inner_->set_sampler_state(sampler,type,value);}
    bool try_draw_surface_batch(const PcSurfaceBatch& a0) override{return inner_->try_draw_surface_batch(a0);}
    PcPreparedRecipeSupport prepared_recipe_support() const noexcept override{return inner_->prepared_recipe_support();}
    std::uint32_t draw_indexed_primitive(std::uint32_t type,std::int32_t base_vertex,std::uint32_t min_index,std::uint32_t vertices,std::uint32_t start_index,std::uint32_t primitives) override{return inner_->draw_indexed_primitive(type,base_vertex,min_index,vertices,start_index,primitives);}
    void set_vertex_declaration(std::uint32_t declaration) override{inner_->set_vertex_declaration(declaration);}
    void set_vertex_shader(std::uint32_t shader) override{inner_->set_vertex_shader(shader);}
    void set_stream_source(std::uint32_t stream,std::uint32_t buffer,std::uint32_t offset,std::uint32_t stride) override{inner_->set_stream_source(stream,buffer,offset,stride);}
    void set_indices(std::uint32_t buffer) override{inner_->set_indices(buffer);}
    std::uint32_t create_pixel_shader(const std::uint32_t* tokens) override{return inner_->create_pixel_shader(tokens);}
    void set_pixel_shader(std::uint32_t shader) override{inner_->set_pixel_shader(shader);}
    void set_pixel_shader_constant_f(std::uint32_t start,const float* data,std::uint32_t vec4_count) override{inner_->set_pixel_shader_constant_f(start,data,vec4_count);}
    std::uint32_t get_declaration(std::uint32_t declaration,PcVertexElement* out) override{return inner_->get_declaration(declaration,out);}
    void set_light(std::uint32_t a0,const std::uint32_t* a1) override{inner_->set_light(a0,a1);}
    void light_enable(std::uint32_t a0,std::uint32_t a1) override{inner_->light_enable(a0,a1);}
    void set_material(const float material[17]) override{inner_->set_material(material);}
    void draw_indexed_primitive_up(std::uint32_t type,std::uint32_t min_vertex,std::uint32_t vertices,std::uint32_t count,const void* indices,std::uint32_t index_format,const void* data,std::uint32_t stride) override{inner_->draw_indexed_primitive_up(type,min_vertex,vertices,count,indices,index_format,data,stride);}
    std::uint32_t get_render_target(std::uint32_t a0) override{return inner_->get_render_target(a0);}
    void set_render_target(std::uint32_t a0,std::uint32_t a1) override{inner_->set_render_target(a0,a1);}
    std::uint32_t get_depth_stencil_surface() override{return inner_->get_depth_stencil_surface();}
    std::uint32_t get_back_buffer() override{return inner_->get_back_buffer();}
    void stretch_rect(std::uint32_t src,const std::int32_t* src_rect,std::uint32_t dst,const std::int32_t* dst_rect,std::uint32_t filter) override{inner_->stretch_rect(src,src_rect,dst,dst_rect,filter);}
    bool stretch_twice_supported() override{return inner_->stretch_twice_supported();}
    void stretch_rect_twice(std::uint32_t src,std::uint32_t mid_w,std::uint32_t mid_h,std::uint32_t dst) override{inner_->stretch_rect_twice(src,mid_w,mid_h,dst);}
    void set_depth_stencil_surface(std::uint32_t a0) override{inner_->set_depth_stencil_surface(a0);}
    void clear(std::uint32_t flags,std::uint32_t colour,float z,std::uint32_t stencil) override{inner_->clear(flags,colour,z,stencil);}
    void get_viewport(std::uint32_t out[6]) override{inner_->get_viewport(out);}
    void set_viewport(const std::uint32_t v[6]) override{inner_->set_viewport(v);}
    void draw_primitive_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride) override{inner_->draw_primitive_up(type,count,data,stride);}
    void set_fvf(std::uint32_t fvf) override{inner_->set_fvf(fvf);}
    void set_transform(std::uint32_t state,const float matrix[16]) override{inner_->set_transform(state,matrix);}
    bool texture_level_size(std::uint32_t texture,std::uint32_t level,std::uint32_t& width,std::uint32_t& height) override{return inner_->texture_level_size(texture,level,width,height);}
    PcD3DXSprite* sprite()override{return inner_->sprite()?&sprite_:nullptr;}
    std::uint32_t create_cube_texture(std::uint32_t edge,std::uint32_t levels,std::uint32_t usage,std::uint32_t format,std::uint32_t pool) override{return inner_->create_cube_texture(edge,levels,usage,format,pool);}
    std::uint32_t create_texture(std::uint32_t width,std::uint32_t height,std::uint32_t levels,std::uint32_t usage,std::uint32_t format,std::uint32_t pool) override{return inner_->create_texture(width,height,levels,usage,format,pool);}
    std::uint32_t create_depth_stencil_surface(std::uint32_t width,std::uint32_t height,std::uint32_t format,std::uint32_t multisample,std::uint32_t quality,std::uint32_t discard) override{return inner_->create_depth_stencil_surface(width,height,format,multisample,quality,discard);}
    std::uint32_t get_cube_map_surface(std::uint32_t cube,std::uint32_t face,std::uint32_t level) override{return inner_->get_cube_map_surface(cube,face,level);}
    std::uint32_t get_surface_level(std::uint32_t texture,std::uint32_t level) override{return inner_->get_surface_level(texture,level);}
    std::uint8_t* lock_rect(std::uint32_t surface,std::uint32_t& pitch) override{return inner_->lock_rect(surface,pitch);}
    void unlock_rect(std::uint32_t surface) override{inner_->unlock_rect(surface);}
    double occlusion_sample_density() override{return inner_->occlusion_sample_density();}
    std::uint32_t create_occlusion_query() override{return inner_->create_occlusion_query();}
    void query_issue(std::uint32_t query,std::uint32_t flags) override{inner_->query_issue(query,flags);}
    std::uint32_t query_get_data(std::uint32_t query,std::uint32_t& samples) override{return inner_->query_get_data(query,samples);}
    std::uint32_t query_answer_frames() override{return inner_->query_answer_frames();}
    bool defer_additive_composite(std::uint32_t texture,std::uint32_t src_blend,std::uint32_t dst_blend) override{return inner_->defer_additive_composite(texture,src_blend,dst_blend);}
    DiagnosticTextureAlpha diagnostic_texture_alpha(std::uint32_t a0) override{return inner_->diagnostic_texture_alpha(a0);}
    NativeCourseTransport* native_course_transport() override{return inner_->native_course_transport();}
private:
    struct Sprite final:PcD3DXSprite {
        PcDeviceProxy& d;explicit Sprite(PcDeviceProxy& p):d(p){}
        void set_transform(const float m[16])override{d.inner_->sprite()->set_transform(m);}
        void begin(std::uint32_t flags)override{d.inner_->sprite()->begin(flags);}
        void draw(std::uint32_t t,const std::int32_t* r,const float* c,const float* p,std::uint32_t colour)override{d.inner_->sprite()->draw(t,r,c,p,colour);}
        void end()override{d.inner_->sprite()->end();}
    };
    platform::PcD3D9Device* inner_;
    Sprite sprite_{*this};
};
}
