#pragma once
// Typed clears (development switch OR2_TYPED_CLEARS=1 while it is qualified): the D3D9 Clear calls of the frame and
// its render targets become typed passes that only clear (render/typed_renderer.hpp PassDesc clear_*), in their place
// in the frame's stream, so the compatibility device no longer clears anything. The back buffer is the backend's own
// target; a device render target (a texture and its depth surface, e.g. the car shadow map 95AFC8 / 95AFCC) is imported
// once through the backend's target import (Backend::target_import, the same images) and kept until the pair or the
// backend changes. D3D9 clears the viewport rectangle: the pass carries the device's viewport.
// A clear that cannot be expressed (no backend, no import) is reported once by name: it is a missing typed path to add,
// not a silent fallback.
#include "platform/pc_render_viewport.hpp"
#include "platform/pc_scene_services.hpp"
#include "render/typed_policy.hpp"
#include "render/typed_backend.hpp"
#include "render/typed_renderer.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

namespace outrun::platform::typed_clear {
namespace t=render::typed;
inline bool requested(){static const bool on=render::typed::family_requested("OR2_TYPED_CLEARS");return on;}
enum : std::uint32_t { ClearTarget=1u,ClearZ=2u,ClearStencil=4u };

inline void unavailable(unsigned reason,const char* what){
    static unsigned reported=0u;
    if(!(reported>>reason&1u)){reported|=1u<<reason;std::fprintf(stderr,"[typed clear] not typed: %s\n",what);}
}
// One pass that only clears `flags` (D3DCLEAR bits) of the views, inside the device's current viewport.
inline bool submit(PcSceneServices& d,const t::TargetView& colour,const t::TargetView& depth,std::uint32_t flags,
                   std::uint32_t argb,float z,std::uint32_t stencil){
    auto* frame=t::backend().frame.load(std::memory_order_acquire);
    if(!frame){unavailable(0u,"no typed frame");return false;}
    t::PassDesc p;p.colour=colour;p.depth=depth;
    t::set_pass_viewport(p,pc_render_viewport(d));
    p.clear_colour=(flags&ClearTarget)!=0u&&colour.target.valid();
    p.clear_depth=(flags&ClearZ)!=0u&&depth.target.valid();
    p.clear_stencil=(flags&ClearStencil)!=0u&&depth.target.valid();
    p.colour_value={float((argb>>16)&255u)/255.f,float((argb>>8)&255u)/255.f,float(argb&255u)/255.f,float(argb>>24)/255.f};
    p.depth_value=z;p.stencil_value=stencil&255u;
    if(!p.clear_colour&&!p.clear_depth&&!p.clear_stencil)return true;
    if(const auto r=frame->begin_pass(p,{});!r){unavailable(1u,"clear pass refused by the backend");return false;}
    frame->end_pass();
    return true;
}
// The frame's back buffer (colour and its depth / stencil).
inline bool back_buffer(PcSceneServices& d,std::uint32_t flags,std::uint32_t argb,float z,std::uint32_t stencil){
    auto* resources=t::backend().resources.load(std::memory_order_acquire);
    if(!resources){unavailable(2u,"no typed resources");return false;}
    const auto bb=resources->back_buffer();
    return submit(d,{bb,0u,0u},{bb,0u,0u},flags,argb,z,stencil);
}
// Desktop presenters clear before scene callbacks can draw into the frame.
inline void frame_start(PcSceneServices& device,bool rasterize){
    constexpr auto flags=ClearTarget|ClearZ;
    constexpr auto colour=0xff000000u;
    if(rasterize&&requested()&&t::backend().frame.load(std::memory_order_acquire)&&
       back_buffer(device,flags,colour,1.f,0u))return;
    if constexpr(t::native_renderer_required){
        if(rasterize)throw std::runtime_error("Native frame start clear failed");
    }else device.clear(flags,colour,1.f,0u);
}
// A device render target: the texture `colour_texture` (level 0) and the depth surface `depth_surface`.
struct Imported { t::Resources* resources{};std::uint32_t colour{},depth{};t::TargetHandle target; };
inline Imported& imported(){static Imported s;return s;}
inline bool device_target(PcSceneServices& d,std::uint32_t colour_texture,std::uint32_t depth_surface,std::uint32_t flags,
                          std::uint32_t argb,float z,std::uint32_t stencil){
    auto& b=t::backend();
    auto* resources=b.resources.load(std::memory_order_acquire);
    if(!resources){unavailable(2u,"no typed resources");return false;}
    if(!b.target_import.retain){unavailable(3u,"the backend has no target import");return false;}
    auto& s=imported();
    if(s.resources!=resources||s.colour!=colour_texture||s.depth!=depth_surface){
        if(s.resources==resources&&s.target.valid())resources->release(s.target);
        s={};s.resources=resources;s.colour=colour_texture;s.depth=depth_surface;
        const auto r=b.target_import.retain(b.target_import.owner,colour_texture,depth_surface);
        if(r.handle.valid()&&r.faces==1u)s.target=r.handle;
        else{if(r.handle.valid())resources->release(r.handle);unavailable(4u,"device render target not imported");}
    }
    if(!s.target.valid())return false;
    return submit(d,{s.target,0u,0u},{s.target,0u,0u},flags,argb,z,stencil);
}
// Before the device releases an imported texture / surface, and when the backend is withdrawn.
inline void release_imported(){
    auto& s=imported();
    if(s.target.valid())if(auto* r=t::backend().resources.load(std::memory_order_acquire);r&&r==s.resources)r->release(s.target);
    s={};
}
}
