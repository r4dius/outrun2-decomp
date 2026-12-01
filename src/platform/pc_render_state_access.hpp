#pragma once
#include "platform/pc_scene_services.hpp"
#include "platform/pc_d3d9_state.hpp"
#include "platform/pc_render_raster.hpp"
#include "platform/pc_render_texture_state.hpp"
#include "platform/pc_effect_pipeline.hpp"
#include "platform/pc_render_state_image.hpp"
#include "render/typed_policy.hpp"

namespace outrun::platform {
// Borrow the device's authoritative game-thread state rather than invoking a
// virtual getter for each comparison. External setters remain immediately
// visible, including sprite state restoration and queued relay commands.
class PcRenderStateAccess {
    PcSceneServices& device_;
    const PcD3D9StateDevice* state_;
    PcRenderStateImage* native_{};
public:
    PcRenderStateAccess(PcSceneServices& device,bool enabled)
        :device_(device),state_(enabled&&!render::typed::native_renderer_required?device.state_mirror():nullptr){}
    void native_target(PcRenderStateImage* image)noexcept{native_=image;}
    PcRenderStateImage* native_target()const noexcept{return native_;}
    std::uint32_t render_state(std::uint32_t key){return native_?(key<native_->render.size()?native_->render[key]:0u):pc_get_render_state(device_,key);}
    void texture(std::uint32_t slot,std::uint32_t handle){
        if(!native_){pc_set_texture(device_,slot,handle);return;}
        handle=pc_texture_redirect(handle);
        if(slot<native_->textures.size()&&native_->textures[slot]!=handle){native_->textures[slot]=handle;native_->texture_changed[slot]=true;}
    }
    void render(std::uint32_t key,std::uint32_t value){
        if(native_){native_->render_word(key,value);return;}
        if constexpr(render::typed::native_renderer_required)(void)pc_set_native_raster_word(key,value);
        else{
            const auto current=state_?(key<state_->render.size()?state_->render[key]:0u):device_.get_render_state(key);
            if(current!=value)device_.set_render_state(key,value);
        }
    }
    void stage(std::uint32_t slot,std::uint32_t key,std::uint32_t value){
        if(native_){if(slot<native_->stage.size()&&key<native_->stage[slot].size()&&native_->stage[slot][key]!=value){native_->stage[slot][key]=value;native_->stage_changed[slot][key]=true;}return;}
        if constexpr(render::typed::native_renderer_required)(void)pc_set_native_texture_stage_state(slot,key,value);
        else{
            const auto current=state_?(slot<state_->stage.size()&&key<state_->stage[0].size()?state_->stage[slot][key]:0u):device_.get_texture_stage_state(slot,key);
            if(current!=value)device_.set_texture_stage_state(slot,key,value);
        }
    }
    void sampler(std::uint32_t slot,std::uint32_t key,std::uint32_t value){
        if(native_){if(slot<native_->sampler.size()&&key<native_->sampler[slot].size()&&native_->sampler[slot][key]!=value){native_->sampler[slot][key]=value;native_->sampler_changed[slot][key]=true;}return;}
        if constexpr(render::typed::native_renderer_required)(void)pc_set_native_sampler_state(slot,key,value);
        else{
            const auto current=state_?(slot<state_->sampler.size()&&key<state_->sampler[0].size()?state_->sampler[slot][key]:0u):device_.get_sampler_state(slot,key);
            if(current!=value)device_.set_sampler_state(slot,key,value);
        }
    }
    void vertex_constants(std::uint32_t start,const float* data,std::uint32_t count){
        if constexpr(render::typed::native_renderer_required)return;
        if(native_){native_->vertex(start,data,count);return;}
        if(state_&&!g_bench_legacy&&start<=state_->vs_constants.size()&&count<=state_->vs_constants.size()-start&&
           (!count||!std::memcmp(state_->vs_constants[start].data(),data,std::size_t(count)*16u)))return;
        device_.set_vertex_shader_constant_f(start,data,count);
    }
    void pixel_constants(std::uint32_t start,const float* data,std::uint32_t count){
        if constexpr(render::typed::native_renderer_required)return;
        if(native_){native_->pixel(start,data,count);return;}
        if(state_&&start<=state_->ps_constants.size()&&count<=state_->ps_constants.size()-start&&
           (!count||!std::memcmp(state_->ps_constants[start].data(),data,std::size_t(count)*16u)))return;
        device_.set_pixel_shader_constant_f(start,data,count);
    }
    void declaration(std::uint32_t value){
        if constexpr(render::typed::native_renderer_required)return;
        if(native_){if(native_->declaration!=value){native_->declaration=value;native_->declaration_changed=true;}return;}
        if(!state_||state_->declaration!=value)device_.set_vertex_declaration(value);
    }
    void vertex_shader(std::uint32_t value){
        if(native_){if(native_->vertex_shader!=value){native_->vertex_shader=value;native_->vertex_shader_changed=true;}return;}
        if constexpr(render::typed::native_renderer_required)pc_set_effect_vertex_shader(device_,value);
        else if(!state_||state_->vertex_shader!=value)device_.set_vertex_shader(value);
    }
    void pixel_shader(std::uint32_t value){
        if(native_){if(native_->pixel_shader!=value){native_->pixel_shader=value;native_->pixel_shader_changed=true;}return;}
        if constexpr(render::typed::native_renderer_required)pc_set_effect_pixel_shader(device_,value);
        else if(!state_||state_->pixel_shader!=value)device_.set_pixel_shader(value);
    }
    void indices(std::uint32_t value){
        if constexpr(render::typed::native_renderer_required)return;
        if(native_){if(native_->indices!=value){native_->indices=value;native_->indices_changed=true;}return;}
        if(!state_||state_->indices!=value)device_.set_indices(value);
    }
    void stream(std::uint32_t slot,std::uint32_t buffer,std::uint32_t offset,std::uint32_t stride){
        if constexpr(render::typed::native_renderer_required)return;
        if(native_){if(slot<native_->streams.size()){
            auto& stream=native_->streams[slot];if(stream.buffer!=buffer||stream.offset!=offset||stream.stride!=stride){stream={buffer,offset,stride};native_->stream_changed[slot]=true;}
        }return;}
        if(state_&&slot<state_->streams.size()){
            const auto& current=state_->streams[slot];
            if(current.buffer==buffer&&current.offset==offset&&current.stride==stride)return;
        }
        device_.set_stream_source(slot,buffer,offset,stride);
    }
};
}
