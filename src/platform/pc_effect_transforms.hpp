#pragma once
#include "platform/pc_scene_services.hpp"
#include "render/fixed_transforms.hpp"
#include "render/typed_policy.hpp"
#include <algorithm>

namespace outrun::platform {
inline render::FixedTransforms& pc_scene_effect_transforms() {
    static thread_local render::FixedTransforms transforms;
    return transforms;
}

// The original game uses separate matrix stack calls for model transforms
// and for this state, which is consumed by world effects and point sprites.
inline void pc_set_effect_matrix(PcSceneServices& device,std::uint32_t slot,const float matrix[16]) {
    if constexpr(render::typed::native_renderer_required){
        auto& transforms=pc_scene_effect_transforms();
        if(slot==0u)std::copy_n(matrix,16,transforms.view.begin());
        else if(slot==1u)std::copy_n(matrix,16,transforms.projection.begin());
        else if(slot==6u)std::copy_n(matrix,16,transforms.world.begin());
    }else{
        static constexpr std::uint32_t State[10]{2,3,0x10,0x11,0x12,0x13,0x100,0x101,0x102,0x103};
        device.set_transform(State[slot],matrix);
    }
}

// Translate original numeric transform selectors at the game-service boundary.
inline void pc_set_effect_transform(PcSceneServices& device,std::uint32_t state,const float matrix[16]) {
    if constexpr(render::typed::native_renderer_required){
        switch(state){
        case 2u:pc_set_effect_matrix(device,0u,matrix);break;
        case 3u:pc_set_effect_matrix(device,1u,matrix);break;
        case 0x100u:pc_set_effect_matrix(device,6u,matrix);break;
        }
    }else device.set_transform(state,matrix);
}
}
