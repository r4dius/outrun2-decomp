#pragma once
#include "platform/pc_scene_services.hpp"
#include "render/typed_policy.hpp"
#include "render/typed_viewport.hpp"
#include <cstring>

namespace outrun::platform {
inline render::typed::Viewport pc_viewport_from_words(const std::uint32_t words[6]) noexcept {
    render::typed::Viewport viewport{{words[0],words[1],words[2],words[3]}};
    std::memcpy(&viewport.depth_min,words+4,sizeof(float));
    std::memcpy(&viewport.depth_max,words+5,sizeof(float));
    return viewport;
}

inline void pc_viewport_to_words(render::typed::Viewport viewport,std::uint32_t words[6]) noexcept {
    words[0]=viewport.rect.x;
    words[1]=viewport.rect.y;
    words[2]=viewport.rect.width;
    words[3]=viewport.rect.height;
    std::memcpy(words+4,&viewport.depth_min,sizeof(float));
    std::memcpy(words+5,&viewport.depth_max,sizeof(float));
}

inline render::typed::Viewport pc_render_viewport(PcSceneServices& device) {
    if constexpr(render::typed::native_renderer_required)return render::typed::scene_viewport();
    std::uint32_t words[6];
    device.get_viewport(words);
    return pc_viewport_from_words(words);
}

inline void pc_get_viewport_words(PcSceneServices& device,std::uint32_t words[6]) {
    if constexpr(render::typed::native_renderer_required)pc_viewport_to_words(render::typed::scene_viewport(),words);
    else device.get_viewport(words);
}

inline void pc_set_viewport_words(PcSceneServices& device,const std::uint32_t words[6]) {
    if constexpr(render::typed::native_renderer_required)render::typed::scene_viewport()=pc_viewport_from_words(words);
    else device.set_viewport(words);
}
}
