#pragma once
// One authoritative local image while a native run collects prepared draws.
// It contains no GPU objects or compatibility commands. Changed words become
// program/instance inputs; the final image is handed back once per run.
#include "platform/pc_scene_services.hpp"
#include "platform/pc_d3d9_state.hpp"

namespace outrun::platform {
struct PcRenderStateImage {
    decltype(PcD3D9StateDevice::render) render{};
    decltype(PcD3D9StateDevice::stage) stage{};
    decltype(PcD3D9StateDevice::sampler) sampler{};
    decltype(PcD3D9StateDevice::textures) textures{};
    decltype(PcD3D9StateDevice::streams) streams{};
    decltype(PcD3D9StateDevice::vs_constants) vs_constants{};
    decltype(PcD3D9StateDevice::ps_constants) ps_constants{};
    std::uint32_t indices{},declaration{},vertex_shader{},pixel_shader{};
    std::array<bool,256> render_changed{},vertex_changed{},vertex_pending{};
    std::array<bool,8> pixel_changed{},pixel_pending{};
    std::array<std::uint8_t,256> render_slots{};
    std::uint16_t render_slot_count{};
    std::uint32_t vertex_pending_first{256u},vertex_pending_end{};
    std::array<std::array<bool,33>,8> stage_changed{};
    std::array<std::array<bool,14>,16> sampler_changed{};
    std::array<bool,16> texture_changed{};
    std::array<bool,4> stream_changed{};
    bool indices_changed{},declaration_changed{},vertex_shader_changed{},pixel_shader_changed{};
    void copy(const PcD3D9StateDevice& source){
        render=source.render;stage=source.stage;sampler=source.sampler;textures=source.textures;streams=source.streams;
        vs_constants=source.vs_constants;ps_constants=source.ps_constants;
        indices=source.indices;declaration=source.declaration;vertex_shader=source.vertex_shader;pixel_shader=source.pixel_shader;
        render_slot_count=0;
        vertex_pending_first=256u;vertex_pending_end=0u;
        render_changed.fill(false);vertex_changed.fill(false);vertex_pending.fill(false);pixel_changed.fill(false);pixel_pending.fill(false);
        for(auto& row:stage_changed)row.fill(false);for(auto& row:sampler_changed)row.fill(false);
        texture_changed.fill(false);stream_changed.fill(false);
        indices_changed=declaration_changed=vertex_shader_changed=pixel_shader_changed=false;
    }
    void render_word(std::uint32_t key,std::uint32_t value)noexcept{
        if(key>=render.size()||render[key]==value)return;
        render[key]=value;
        if(!render_changed[key]){render_changed[key]=true;render_slots[render_slot_count++]=std::uint8_t(key);}
    }
    void vertex(std::uint32_t first,const float* data,std::uint32_t count){
        if(first>256u||count>256u-first)throw std::out_of_range("Native vertex constant range");
        for(std::uint32_t k=0;k<count;++k)if(std::memcmp(vs_constants[first+k].data(),data+k*4u,16u)){
            std::memcpy(vs_constants[first+k].data(),data+k*4u,16u);vertex_changed[first+k]=vertex_pending[first+k]=true;
            vertex_pending_first=std::min(vertex_pending_first,first+k);vertex_pending_end=std::max(vertex_pending_end,first+k+1u);
        }
    }
    void pixel(std::uint32_t first,const float* data,std::uint32_t count){
        if(first>8u||count>8u-first)throw std::out_of_range("Native pixel constant range");
        for(std::uint32_t k=0;k<count;++k)if(std::memcmp(ps_constants[first+k].data(),data+k*4u,16u)){
            std::memcpy(ps_constants[first+k].data(),data+k*4u,16u);pixel_changed[first+k]=pixel_pending[first+k]=true;
        }
    }
    void apply(PcSceneServices& device)const{
        const auto* current=device.state_mirror();
        if(!current)throw std::logic_error("Native state handoff requires its authoritative mirror");
        for(unsigned k=0;k<render_slot_count;++k){const auto s=render_slots[k];
            if(current->render[s]!=render[s])device.set_render_state(s,render[s]);}
        for(unsigned s=0;s<stage.size();++s)for(unsigned k=0;k<stage[s].size();++k)
            if(stage_changed[s][k]&&current->stage[s][k]!=stage[s][k])device.set_texture_stage_state(s,k,stage[s][k]);
        for(unsigned s=0;s<sampler.size();++s)for(unsigned k=0;k<sampler[s].size();++k)
            if(sampler_changed[s][k]&&current->sampler[s][k]!=sampler[s][k])device.set_sampler_state(s,k,sampler[s][k]);
        for(unsigned s=0;s<textures.size();++s)if(texture_changed[s]&&current->textures[s]!=textures[s])device.set_texture(s,textures[s]);
        const auto constants=[&](const auto& flags,const auto& values,bool vertex_stage){
            for(unsigned first=0;first<flags.size();){
                if(!flags[first]){++first;continue;}
                auto end=first+1;while(end<flags.size()&&flags[end])++end;
                const auto* old=vertex_stage?current->vs_constants[first].data():current->ps_constants[first].data();
                if(std::memcmp(old,values[first].data(),std::size_t(end-first)*16u)){
                    if(vertex_stage)device.set_vertex_shader_constant_f(first,values[first].data(),end-first);
                    else device.set_pixel_shader_constant_f(first,values[first].data(),end-first);
                }
                first=end;
            }
        };
        constants(vertex_changed,vs_constants,true);constants(pixel_changed,ps_constants,false);
        if(declaration_changed&&current->declaration!=declaration)device.set_vertex_declaration(declaration);
        if(vertex_shader_changed&&current->vertex_shader!=vertex_shader)device.set_vertex_shader(vertex_shader);
        if(pixel_shader_changed&&current->pixel_shader!=pixel_shader)device.set_pixel_shader(pixel_shader);
        if(indices_changed&&current->indices!=indices)device.set_indices(indices);
        for(unsigned s=0;s<streams.size();++s)if(stream_changed[s]&&std::memcmp(&current->streams[s],&streams[s],sizeof streams[s]))
            device.set_stream_source(s,streams[s].buffer,streams[s].offset,streams[s].stride);
    }
};
}
