#include "platform/pc_scene_services.hpp"

#if OR2_NATIVE_SCENE_SERVICES
#include "platform/pc_effect_lighting.hpp"
#include "platform/pc_effect_pipeline.hpp"
#include "platform/pc_effect_transforms.hpp"
#include "platform/pc_render_raster.hpp"
#include "platform/pc_render_texture_state.hpp"
#include "platform/pc_render_viewport.hpp"
#include "platform/render_worker.hpp"

namespace outrun::platform {
static_assert(render::typed::native_renderer_required);

std::uint32_t PcNativeSceneServices::get_render_state(std::uint32_t key)const{
    return pc_native_raster_word(key).value_or(0u);
}
void PcNativeSceneServices::set_render_state(std::uint32_t key,std::uint32_t value){
    (void)pc_set_native_raster_word(key,value);
}
std::uint32_t PcNativeSceneServices::get_texture(std::uint32_t stage){return pc_get_texture(*this,stage);}
void PcNativeSceneServices::set_texture(std::uint32_t stage,std::uint32_t token){pc_set_texture(*this,stage,token);}
std::uint32_t PcNativeSceneServices::get_texture_stage_state(std::uint32_t stage,std::uint32_t key){
    return pc_get_texture_stage_state(*this,stage,key);
}
void PcNativeSceneServices::set_texture_stage_state(std::uint32_t stage,std::uint32_t key,std::uint32_t value){
    pc_set_texture_stage_state(*this,stage,key,value);
}
std::uint32_t PcNativeSceneServices::get_sampler_state(std::uint32_t stage,std::uint32_t key){
    return pc_get_sampler_state(*this,stage,key);
}
void PcNativeSceneServices::set_sampler_state(std::uint32_t stage,std::uint32_t key,std::uint32_t value){
    pc_set_sampler_state(*this,stage,key,value);
}
void PcNativeSceneServices::get_viewport(std::uint32_t words[6])const{
    pc_viewport_to_words(render::typed::scene_viewport(),words);
}
void PcNativeSceneServices::set_viewport(const std::uint32_t words[6]){
    render::typed::scene_viewport()=pc_viewport_from_words(words);
}
void PcNativeSceneServices::set_fvf(std::uint32_t format){pc_set_effect_fvf(*this,format);}
void PcNativeSceneServices::set_vertex_shader(std::uint32_t program){pc_set_effect_vertex_shader(*this,program);}
void PcNativeSceneServices::set_pixel_shader(std::uint32_t program){pc_set_effect_pixel_shader(*this,program);}
PcD3D9PipelineBindings PcNativeSceneServices::pipeline_bindings()const{
    const auto& inputs=pc_scene_effect_pipeline();
    return {inputs.vertex_selector,inputs.pixel_selector,0u,inputs.vertex_format};
}
void PcNativeSceneServices::set_transform(std::uint32_t selector,const float matrix[16]){
    pc_set_effect_transform(*this,selector,matrix);
}
void PcNativeSceneServices::set_light(std::uint32_t index,const std::uint32_t* words){
    auto& lights=pc_scene_effect_lighting().lights;
    if(index<lights.size())lights[index]=pc_effect_light(words,lights[index].enabled);
}
void PcNativeSceneServices::light_enable(std::uint32_t index,std::uint32_t enabled){
    auto& lights=pc_scene_effect_lighting().lights;
    if(index<lights.size())lights[index].enabled=enabled!=0u;
}
void PcNativeSceneServices::set_material(const float values[17]){
    pc_scene_effect_lighting().material=pc_effect_material(values);
}
void PcNativeSceneServices::diagnostic_drain(){render_worker_fence();}

}
#endif
