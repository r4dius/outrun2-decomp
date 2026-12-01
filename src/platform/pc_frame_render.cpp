#include "platform/pc_render_viewport.hpp"
#include "runtime/frame_profile.hpp"   // stutter log key ev3011 (development)
#include "platform/gameplay_diagnostics.hpp"
#include "platform/pc_typed_clear.hpp"
#include "platform/render_worker.hpp"
#include "enhancements/frame_rate.hpp"
#include "enhancements/sky_glow.hpp"
#include "platform/pc_frame_render.hpp"
#include "system/perf.hpp"
#include "system/dev_hooks.hpp"
#include <cstdlib>
#include "driving/pc_x87.hpp"
#include <cmath>
#include <cstring>
#include <stdexcept>
namespace outrun::platform {
namespace {
// Development A/B: OR2_COURSE_SHADOW_CASTERS=1 draws the unseen course shadow casters again.
bool course_shadow_casters_drawn(){
    if constexpr(!DevSwitches||render::typed::native_renderer_required)return false;
    static const bool on=std::getenv("OR2_COURSE_SHADOW_CASTERS")!=nullptr;
    return on;
}
// x87 register value: every arithmetic step rounds to the precision control
// (24-bit after the Direct3D device is created without FPU_PRESERVE).
using X=driving::X87;
// MSVC _ftol2 (582194): truncation; out of range and NaN give 0x80000000.
std::uint32_t ftol(X v){return std::uint32_t(driving::x87_ftol32(v));}
constexpr std::int32_t kLayerEnvironment5a27b4[9]{1,1,-1,0,1,1,2,2,2};
constexpr std::uint32_t kOne=0x3f800000u;
}
void frame_clear_40ec70(PcFlushContext& c,const PcFrameState& s,std::uint32_t target){
    std::uint32_t colour=s.clear_colour_89bd5c;
    // Port: sky_glow (enhancements/sky_glow.hpp): with the glow record set (8A8C40), the sky
    // exposure (8A8C18) in the alpha.
    if(enhancements::glow_exposure_on()&&c.g.w(0x8a8c40)){float p;const std::uint32_t u=c.g.w(0x8a8c18);std::memcpy(&p,&u,4);colour=enhancements::sky_glow_clear_colour(colour,p);}
    const std::uint32_t flags=6u+(target!=0u?1u:0u);
    if(c.typed_destination){
        const auto& pass=*c.typed_destination;
        if(!typed_clear::submit(c.device,pass.colour,pass.depth,flags,colour,1.f,0)){
            if(!c.typed_destination_failed)throw std::runtime_error("Native offscreen clear failed");
            *c.typed_destination_failed=true;
        }
        return;
    }
    // OR2_TYPED_CLEARS: the frame's back buffer is cleared by a typed pass (pc_typed_clear.hpp).
    if(typed_clear::requested()&&!render_worker_running()&&typed_clear::back_buffer(c.device,flags,colour,1.f,0))return;
    if constexpr(render::typed::native_renderer_required)throw std::runtime_error("Native frame clear failed");
    c.device.clear(flags,colour,1.f,0);
}
void frame_begin_448db0(PcFlushContext& c,PcFrameState& s,const PcFrameInputs&){
    pc_get_viewport_words(c.device,s.viewport_7d25f8.data());
    if constexpr(!render::typed::native_renderer_required){
        s.backbuffer_7d25ec=c.device.get_render_target(0);
        s.depth_7d25f4=c.device.get_depth_stencil_surface();
        s.current_colour_7d25e8=s.backbuffer_7d25ec;s.current_depth_7d2610=s.depth_7d25f4;
    }
    // (The 79FCCF scan of the layer targets that follows ends at the clear
    // on every path.)
    frame_clear_40ec70(c,s,1);
}
void frame_targets_448ed0(PcFlushContext& c,PcFrameState& s,std::uint8_t flags_79fccf,std::uint32_t layer){
    const auto& l=s.layers.at(layer);
    if constexpr(render::typed::native_renderer_required){
        // Layer drawing uses the native frame target. Offscreen producers supply scoped native views.
        if(l.colour||l.depth)throw std::logic_error("Native frame layer has an unconverted surface");
        return;
    }
    std::uint32_t edi=s.current_colour_7d25e8;bool changed=false;
    const bool same_colour=l.colour==0u||l.colour==edi;
    const bool same_depth=l.depth==0u||l.depth==s.current_depth_7d2610;
    if(!same_colour||!same_depth){
        c.device.set_depth_stencil_surface(l.depth);
        c.device.set_render_target(0,l.colour);
        edi=s.current_colour_7d25e8;changed=true;
    }
    if(l.colour){edi=l.colour;s.current_colour_7d25e8=edi;}
    if(l.depth)s.current_depth_7d2610=l.depth;
    if(!changed)return;
    std::uint32_t flags=s.backbuffer_7d25ec==edi?6u:7u;
    if(s.depth_7d25f4==edi)flags&=~6u;
    for(std::uint32_t j=0;j<layer;++j){
        if(s.layers[j].colour==edi)flags&=~1u;
        if(s.layers[j].depth==edi)flags&=~6u;
    }
    if(layer==3u&&(flags_79fccf&3u)==2u)flags&=~1u;
    if(!flags)return;
    // OR2_TYPED_CLEARS: a layer back on the frame's back buffer is cleared by a typed pass; another target is reported
    // (pc_typed_clear.hpp) until layer targets are typed resources.
    if(typed_clear::requested()&&!render_worker_running()){
        if(edi==s.backbuffer_7d25ec&&s.current_depth_7d2610==s.depth_7d25f4&&typed_clear::back_buffer(c.device,flags,0,1.f,0))return;
        if(edi!=s.backbuffer_7d25ec)typed_clear::unavailable(5u,"frame layer target other than the back buffer (448ED0)");
    }
    c.device.clear(flags,0,1.f,0);
}
void frame_end_448e40(PcFlushContext& c,PcFrameState& s){
    if constexpr(!render::typed::native_renderer_required){
        if(s.backbuffer_7d25ec!=s.current_colour_7d25e8||s.depth_7d25f4!=s.current_depth_7d2610){
            c.device.set_depth_stencil_surface(s.depth_7d25f4);
            c.device.set_render_target(0,s.backbuffer_7d25ec);
        }
        c.device.release(s.backbuffer_7d25ec);
        c.device.release(s.depth_7d25f4);
        s.backbuffer_7d25ec=0;s.depth_7d25f4=0;
    }
    pc_set_viewport_words(c.device,s.viewport_7d25f8.data());
}
namespace {
// 40BD80: course passes before the layer's displays.
void course_pre_40bd80(PcFlushContext& c,PcFrameState& s,const PcFrameInputs& in,std::uint8_t course_79fccb,const PcFrameLeaf& leaf,std::uint32_t layer){
    if(gameplay_diag::skip(gameplay_diag::Feature::CourseEffects))return;
    if(!(course_79fccb&3u))return;
    const auto work=in.course_work_79f5ec;const auto f=gameplay_diag::course_flags(in.course_flags,in.game_mode_78026c);
    s.course_73e2a4=0xffffffffu;s.course_73e2a8=0xffffffffu;
    if(layer==2u){if(f&4u)leaf(0x422820,work+0xb0);return;}
    if(layer<=4u||layer>8u)return;
    auto& g=c.g;
    render_worker_submit([&g,f]{   // Port (render_worker.hpp): renderer words as a worker command
    g.w(0x89edd4)=1;g.w(0x89edd8)=0;g.w(0x89eddc)=0;
    if(f&4u)g.w(0x89eddc)=1;
    if(f&8u){g.w(0x89eddc)=2;g.w(0x89edd8)=1;}});
    if(f&1u)leaf(0x40bf10,work+0x10);
    if((f&4u)&&!(layer==7u&&in.game_mode_78026c==0x18u))leaf(0x40c1b0,work+0xb0);
    if((f&8u)&&layer!=8u&&layer!=7u)leaf(0x40c550,work+0x130);
}
// 40BE70: course passes after the layer's displays.
void course_post_40be70(PcFlushContext& c,const PcFrameInputs& in,std::uint8_t course_79fccb,const PcFrameLeaf& leaf,std::uint32_t layer){
    if(gameplay_diag::skip(gameplay_diag::Feature::CourseEffects))return;
    if(!(course_79fccb&3u))return;
    const auto work=in.course_work_79f5ec;const auto f=gameplay_diag::course_flags(in.course_flags,in.game_mode_78026c);
    if(layer==2u){if(f&4u)leaf(0x422f20,0);return;}
    if(layer>8u)return;
    if(layer>4u){
        if(f&1u)leaf(0x40c150,0);
        if((f&8u)&&layer!=8u)leaf(0x40c8d0,0);
        if(f&4u)leaf(0x40c4a0,0);
        auto& g=c.g;render_worker_submit([&g]{g.w(0x89edd4)=0;g.w(0x89edd8)=0;g.w(0x89eddc)=0;});
    }
    if(layer==8u&&(f&2u))leaf(0x40cbc0,work+0x90);
}
}
void frame_pass_reset_410670(PcRenderGlobals& g){
    g.w(0x89ede0)=0;g.w(0x89ede8)=0;
}
void frame_photo_449220(PcFlushContext& c,PcFrameState& s,const PcFrameInputs& in,PcFrameServices& sv){
    auto& g=c.g;
    std::uint32_t saved_viewport[6]{};pc_get_viewport_words(c.device,saved_viewport);
    if(!s.device_ready_7d2614&&enhancements::display_ticks())++g.w(0x89edb8);   // 40ED60 (449235: [7D2614] only, no 43F9C0 test)
    frame_clear_40ec70(c,s,1);
    if(c.typed_destination_failed&&*c.typed_destination_failed)return;
    s.layer_7d25f0=3;
    {
#if OR2_GAMEPLAY_DIAGNOSTICS
    auto attribution=cpu_attribution::current_context();attribution.layer=3;
    const cpu_attribution::ContextScope attribution_layer(attribution);
#endif
    render_worker_submit([&g]{frame_pass_reset_410670(g);});   // 410670
    render_environment_40d840(c,0,sv.events.slots[386].flags,sv.environment);
    course_pre_40bd80(c,s,in,sv.events.slots[387].flags,sv.leaf,3);
    event_display_43fb40(sv.events,8,0x187,0x187,sv.sun_light,sv.scene,sv.display);
    course_post_40be70(c,in,sv.events.slots[387].flags,sv.leaf,3);
    }
    s.layer_7d25f0=5;
    {
#if OR2_GAMEPLAY_DIAGNOSTICS
    auto attribution=cpu_attribution::current_context();attribution.layer=5;
    const cpu_attribution::ContextScope attribution_layer(attribution);
#endif
    render_worker_submit([&g]{frame_pass_reset_410670(g);});   // 410670
    render_environment_40d840(c,1,sv.events.slots[386].flags,sv.environment);
    course_pre_40bd80(c,s,in,sv.events.slots[387].flags,sv.leaf,5);
    for(const auto& r:{std::pair{0x183u,0x183u},std::pair{0x186u,0x186u},std::pair{0x20u,0x119u},std::pair{0x190u,0x190u},std::pair{0x18cu,0x18cu}})
        event_display_43fb40(sv.events,0x20,r.first,r.second,sv.sun_light,sv.scene,sv.display);
    course_post_40be70(c,in,sv.events.slots[387].flags,sv.leaf,5);
    }
    pc_set_viewport_words(c.device,saved_viewport);
}
void frame_render_449050(PcFlushContext& c,PcFrameState& s,const PcFrameInputs& in,PcFrameServices& sv){
    auto& g=c.g;
    if(!s.device_ready_7d2614&&enhancements::display_ticks())++g.w(0x89edb8);   // 40ED60 (449050: [7D2614] only; port: not on display-only frames)
    frame_begin_448db0(c,s,in);
    std::uint32_t saved_viewport[6]{};
    if(in.game_mode_78026c==0x18u){
        pc_get_viewport_words(c.device,saved_viewport);
        const std::uint32_t v[6]{0,ftol(X(in.screen_740c98)*X(120.0f)),ftol(X(in.screen_740c94)*X(320.0f)),
                                 ftol(X(in.screen_740c98)*X(240.0f)),0,kOne};
        pc_set_viewport_words(c.device,v);
    }
    std::int32_t environment=-1;
    for(std::uint32_t layer=0;layer<9u;++layer){
        s.layer_7d25f0=layer;
        // stutter log "ev3011:<layer>": each layer's whole time on this thread (development)
        struct Lap{bool on;std::uint64_t t0;std::uint32_t layer;~Lap(){if(on)outrun::runtime::hitch_frame().add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,3011u,layer),OR2_PROFILE_TICK()-t0);}}
            layer_lap{outrun::runtime::frame_profile_hitches(),outrun::runtime::frame_profile_hitches()?OR2_PROFILE_TICK():0u,layer};
        // "ev3012:<layer*16+part>": parts of layers 5 and 6 (1 targets, 2 environment, 3 course pre, 4 displays,
        // 5 course post, 6 glare, 7 layer callback; development)
        std::uint64_t part_t0=layer_lap.on?OR2_PROFILE_TICK():0u;
        auto part=[&](std::uint32_t k){if(!layer_lap.on||(layer!=5u&&layer!=6u))return;const auto now=OR2_PROFILE_TICK();
            outrun::runtime::hitch_frame().add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,3012u,layer*16u+k),now-part_t0);part_t0=now;};
#if OR2_GAMEPLAY_DIAGNOSTICS
        auto attribution=cpu_attribution::current_context();attribution.layer=layer;
        if(attribution.phase==0u&&layer==2u)attribution.phase=2;
        const cpu_attribution::ContextScope attribution_layer(attribution);
#endif
        {OR2_PERF_ZONE("449050 layer targets");frame_targets_448ed0(c,s,sv.events.slots[391].flags,layer);}
        part(1);
        if(in.game_mode_78026c==0x20u&&layer==8u)sv.leaf(0x4c50a0,0);
        render_worker_submit([&g]{frame_pass_reset_410670(g);});   // 410670
        {OR2_PERF_ZONE("404540 pass defaults");render_pass_defaults_404540(g,layer);}
        const std::int32_t e=kLayerEnvironment5a27b4[layer];
        if(e!=environment&&e!=-1){
            OR2_PERF_ZONE("40D840 environment");
            environment=e;
            render_environment_40d840(c,e,sv.events.slots[386].flags,sv.environment);
            render_environment_matrix_4089a0(c,e,in.matrix_7d2da0);
        }
        part(2);
        course_pre_40bd80(c,s,in,sv.events.slots[387].flags,sv.leaf,layer);
        part(3);
        switch(layer){
        case 0:sv.leaf(0x414340,0);break;
        case 1:case 4:break;
        case 2:
            // The course shadow callbacks use the target and camera installed
            // by course_pre. Suppressing that setup must suppress its draws too.
            // Port: the shadow casters drawn into the 512x512 course shadow map (95AFC4) are never
            // seen: 40C1B0 sets the shadow stage's texture to 0 (race_course_passes shadow_40c1b0,
            // as the PC executable) and nothing else binds that map (95AFC8). The layer's target,
            // clear and shadow camera (422820 / 422F20) stay; only the caster draws go, which cost
            // ~10% of the CPU and GPU on the C2C first hill (Windows, 2026-11-20).
            if(!gameplay_diag::skip(gameplay_diag::Feature::CourseEffects)&&!gameplay_diag::skip(gameplay_diag::Feature::Shadows)&&
               gameplay_diag::course_allowed(4u,in.game_mode_78026c)&&course_shadow_casters_drawn()){
                const gameplay_diag::CpuScope timing(gameplay_diag::Feature::Shadows);
                event_shadow_display_4400c0(sv.events,sv.scene,sv.display);
            }
            break;
        default:event_display_43fb40(sv.events,1u<<layer,0,0x199,sv.sun_light,sv.scene,sv.display);break;
        }
        part(4);
        course_post_40be70(c,in,sv.events.slots[387].flags,sv.leaf,layer);
        part(5);
        if(layer==6u&&in.glare_95af09){sv.leaf(0x414e50,0);sv.leaf(0x414f00,0);}
        part(6);
        if(s.layers[layer].callback)sv.leaf(s.layers[layer].callback,0);
        part(7);
    }
    if(in.game_mode_78026c==0x18u)pc_set_viewport_words(c.device,saved_viewport);
    frame_end_448e40(c,s);
    sv.leaf(0x42d710,0x15);
    const auto& player=sv.events.slots[8];
    const std::uint32_t mode_84a318=sv.mode_84a318?sv.mode_84a318():in.mode_84a318;
    if(mode_84a318==2u&&(player.flags&3u)==2u)sv.leaf(0x49f4d0,player.work_token);
}
}
