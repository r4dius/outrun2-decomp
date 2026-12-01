#pragma once

#include "switch_typed_resources.hpp"
#include <cstring>

namespace outrun::switch_runtime {

template<class State>
bool same_material_state(const State& left,const State& right){
    // Comparing padding as well can only keep an extra bind.
    return std::memcmp(&left,&right,sizeof(State))==0;
}

inline unsigned bind_material_state(DkCmdBuf cmd,const SwitchTypedResources::Material& material,
                                    const SwitchTypedResources::Material* previous,bool previous_mirrored,bool half){
    unsigned reused=0;
    if(previous&&!previous_mirrored&&same_material_state(material.raster,previous->raster))++reused;
    else dkCmdBufBindRasterizerState(cmd,&material.raster);
    if(previous&&same_material_state(material.colour,previous->colour))++reused;
    else dkCmdBufBindColorState(cmd,&material.colour);
    if(previous&&material.write.masks==previous->write.masks)++reused;
    else dkCmdBufBindColorWriteState(cmd,&material.write);
    if(half){
        // Store transmittance in alpha while accumulating smoke colour.
        DkBlendState blend{};
        dkBlendStateDefaults(&blend);
        dkBlendStateSetFactors(&blend,
            material.desc.raster.source_blend==render::typed::BlendFactor::One?DkBlendFactor_One:DkBlendFactor_SrcAlpha,
            DkBlendFactor_InvSrcAlpha,DkBlendFactor_Zero,DkBlendFactor_InvSrcAlpha);
        dkBlendStateSetOps(&blend,DkBlendOp_Add,DkBlendOp_Add);
        dkCmdBufBindBlendState(cmd,0,&blend);
    }else if(previous&&same_material_state(material.blend,previous->blend))++reused;
    else dkCmdBufBindBlendState(cmd,0,&material.blend);
    if(previous&&same_material_state(material.depth,previous->depth))++reused;
    else dkCmdBufBindDepthStencilState(cmd,&material.depth);
    return reused;
}

}
