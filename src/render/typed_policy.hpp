#pragma once
// One switch for the whole typed renderer (step towards removing the D3D9 emulation): OR2_TYPED=1 turns on every typed
// family at once - models of every layer and scene, the reflection cube, shadows, glow, particles, headlights, flags,
// sun, the 2D layer, the overlay, clears - instead of one development variable per family, and it is read in release
// builds too (a plain getenv). A family's own variable still turns it on alone. A backend can opt in to requiring
// the native route at build time with OR2_NATIVE_RENDERER=1. Such a build requires a native backend at startup.
#include <cstdlib>

namespace outrun::render::typed {
inline constexpr bool native_renderer_required =
#if defined(OR2_NATIVE_RENDERER) && OR2_NATIVE_RENDERER
    true;
#else
    false;
#endif
inline bool all_requested(){
    if constexpr(native_renderer_required)return true;
    static const bool on=[]{const char* v=std::getenv("OR2_TYPED");return v&&v[0]=='1';}();
    return on;
}
// A family: on with OR2_TYPED=1 or its own variable (name) set to 1.
inline bool family_requested(const char* name){
    if(all_requested())return true;
    const char* value=std::getenv(name);
    return value&&value[0]=='1';
}
}
