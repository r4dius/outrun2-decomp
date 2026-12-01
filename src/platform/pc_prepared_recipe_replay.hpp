#pragma once
#include "platform/pc_scene_services.hpp"
#include "platform/pc_prepared_recipe.hpp"
#include "platform/pc_d3d9_state.hpp"
#include <cstring>
#include <exception>
#include <stdexcept>
#include <utility>

namespace outrun::platform {
struct PcPreparedRecipeReplayResult {std::uint32_t draws{},failed_draws{};};
template<class Failure>
PcPreparedRecipeReplayResult pc_replay_prepared_recipe_view(PcSceneServices& device,const PcPreparedRecipeOwner& owner,
        const PcPreparedRecipeFrameView& view,Failure&& failure){
    PcPreparedRecipeReplayResult result;const auto* state=device.state_mirror();
    if(!state)throw std::runtime_error("Prepared recipe lost its device mirror");
    auto constants=[&](unsigned at,const float* value,unsigned count){if(std::memcmp(state->vs_constants[at].data(),value,count*16u))device.set_vertex_shader_constant_f(at,value,count);};
    for(unsigned n=0;n<view.count;++n){const auto& node=owner.nodes[view.ids[n]];const auto& mesh=owner.meshes[node.mesh];
        const auto& blend=view.blends[pc_prepared_animation_group(node.animation)];const auto& uniform=view.uniforms[n];
        constants(7,blend.value.data(),1);constants(37,uniform.light.data(),1);constants(64,uniform.wvp.data(),4);
        for(unsigned slot=0;slot<2;++slot){const auto handle=mesh.buffers[slot?blend.second:blend.first];const auto& old=state->streams[slot];
            if(old.buffer!=handle||old.offset||old.stride!=mesh.stride)device.set_stream_source(slot,handle,0,mesh.stride);}
        if(state->indices!=mesh.index_buffer)device.set_indices(mesh.index_buffer);
        if(state->vertex_shader!=mesh.vertex_shader)device.set_vertex_shader(mesh.vertex_shader);
        if(state->declaration!=mesh.declaration)device.set_vertex_declaration(mesh.declaration);
        for(unsigned k=0;k<mesh.draw_count;++k){const auto& draw=mesh.draws[k];const auto& material=mesh.materials[draw.material];
            if(state->textures[0]!=material.texture)device.set_texture(0,material.texture);
            if(state->sampler[0][d3d9::SAMP_ADDRESSV]!=material.address_v)device.set_sampler_state(0,d3d9::SAMP_ADDRESSV,material.address_v);
            if(state->sampler[0][d3d9::SAMP_MIPMAPLODBIAS]!=material.lod_bias)device.set_sampler_state(0,d3d9::SAMP_MIPMAPLODBIAS,material.lod_bias);
            ++result.draws;
            try{device.draw_indexed_primitive(5,draw.base_vertex,0,draw.vertices,draw.start,draw.primitives);}
            catch(...){++result.failed_draws;failure(std::current_exception());}
        }
    }
    return result;
}
template<class Failure>
PcPreparedRecipeReplayResult pc_replay_prepared_recipe(PcSceneServices& device,const PcPreparedRecipeFrame& frame,Failure&& failure){
    if(!frame.owner)throw std::runtime_error("Prepared recipe lost its owner");
    return pc_replay_prepared_recipe_view(device,*frame.owner,{frame.ids.data(),frame.uniforms.data(),frame.blends.data(),frame.count},std::forward<Failure>(failure));
}
}
