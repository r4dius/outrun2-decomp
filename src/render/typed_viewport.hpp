#pragma once
#include "render/typed_renderer.hpp"

namespace outrun::render::typed {
// Frame producers and temporary camera scopes run on the scene thread. The
// backend receives a copy in each pass, including when encoding is queued.
inline Viewport& scene_viewport() noexcept {
    static thread_local Viewport viewport{{0u,0u,640u,480u}};
    return viewport;
}
}
