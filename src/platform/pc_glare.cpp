#include "platform/pc_scene_services.hpp"
#include "platform/pc_effect_pipeline.hpp"
#include "platform/pc_render_texture_state.hpp"
#include "platform/pc_render_raster.hpp"
#include "platform/pc_render_viewport.hpp"
#include "platform/pc_glare.hpp"
#include "render/typed_policy.hpp"
#include "platform/glow_capture.hpp"
#include "platform/performance_trials.hpp"
#include "enhancements/sky_glow.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/port_bench.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include "platform/render_worker.hpp"
#include "render/native_pass_block.hpp"
#include "render/typed_backend.hpp"
#include "driving/pc_x87.hpp"
#include "driving/pc_d3dx.hpp"
#include "system/exe_image.hpp"
#include "system/dev_hooks.hpp"
#include "system/perf.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <vector>
namespace outrun::platform {
namespace {
using X=driving::X87;
constexpr std::uint32_t Shadow=0x8606f0u;            // [893D20]: the render-state shadow
float fl(std::uint32_t u){float f;std::memcpy(&f,&u,4);return f;}
std::uint32_t ub(float f){std::uint32_t u;std::memcpy(&u,&f,4);return u;}
// BLOOM STRENGTH (enhancements::glow_strength, 25..75%): the finished blur image is scaled in place
// (blend ZERO, BLENDFACTOR) before the composite, whatever blend the stage's composite uses (Palm
// Beach's is INVDESTCOLOR / ONE); 100% and Off (no glare passes) draw nothing more.
float glow_strength_scale(){
    const unsigned percent=enhancements::glow_strength();
    return percent>0u&&percent<100u?float(percent)*0.01f:1.f;
}
bool cabinet_glow(){
    return enhancements::sky_glow_on()&&enhancements::rendering_arcade_models();
}
// Convert the cabinet's top-down normalized sample region to an XYZRHW quad.
// The -0.5 endpoints preserve GL pixel centers through D3D9's pixel convention.
void arcade_glow_quad(std::uint8_t* quad,unsigned stride,unsigned sets,const GlowSampleRect& uv){
    for(unsigned v=0;v<4;++v){
        auto* vert=quad+v*stride;
        for(unsigned axis=0;axis<2;++axis){
            float pos;std::memcpy(&pos,vert+axis*4,4);pos-=0.5f;std::memcpy(vert+axis*4,&pos,4);
        }
        for(unsigned t=0;t<sets;++t){
            const float pair[2]{uv.x+((v&1u)?uv.width:0.f),uv.y+((v&2u)?uv.height:0.f)};
            std::memcpy(vert+0x14+t*8,pair,sizeof pair);
        }
    }
}
float gf(PcRenderGlobals& g,std::uint32_t a){return fl(g.w(a));}
float exe_f(std::uint32_t va){return fl(pc_shader_data_u32(va));}
// 406810-style saves: Get; Set when different; the old value to the shadow
// word (state * 4) and its dirty byte (638 + state) = 1. 406870 restores.
void rs_save(PcFlushContext& c,std::uint32_t state,std::uint32_t want){
    const std::uint32_t old=pc_get_render_state(c.device,state);
    if(old!=want)pc_set_render_state(c.device,state,want);
    c.g.w(Shadow+state*4u)=old;c.g.put_byte(Shadow+0x638u+state,1);
}
void rs_restore_406870(PcFlushContext& c,std::uint32_t state){
    const std::uint32_t v=c.g.w(Shadow+state*4u);
    if(pc_get_render_state(c.device,state)!=v)pc_set_render_state(c.device,state,v);
    c.g.put_byte(Shadow+0x638u+state,0);
}
// 4068D0 / 406990: texture stage states (words 348 + (stage * 21 + type) * 4, dirty 70A + ...).
void tss_save_4068d0(PcFlushContext& c,std::uint32_t stage,std::uint32_t type,std::uint32_t want){
    const std::uint32_t old=pc_get_texture_stage_state(c.device,stage,type);
    if(old!=want)pc_set_texture_stage_state(c.device,stage,type,want);
    const std::uint32_t k=stage*0x21u+type;
    c.g.w(Shadow+0x348u+k*4u)=old;c.g.put_byte(Shadow+0x70au+k,1);
}
void tss_restore_406990(PcFlushContext& c,std::uint32_t stage,std::uint32_t type){
    const std::uint32_t k=stage*0x21u+type,v=c.g.w(Shadow+0x348u+k*4u);
    if(pc_get_texture_stage_state(c.device,stage,type)!=v)pc_set_texture_stage_state(c.device,stage,type,v);
    c.g.put_byte(Shadow+0x70au+k,0);
}
// 406930 / 406A00: sampler states (words 558 + (stage * E + type) * 4, dirty 78E + ...).
void ss_save_406930(PcFlushContext& c,std::uint32_t stage,std::uint32_t type,std::uint32_t want){
    const std::uint32_t old=pc_get_sampler_state(c.device,stage,type);
    if(old!=want)pc_set_sampler_state(c.device,stage,type,want);
    const std::uint32_t k=stage*0xeu+type;
    c.g.w(Shadow+0x558u+k*4u)=old;c.g.put_byte(Shadow+0x78eu+k,1);
}
void ss_restore_406a00(PcFlushContext& c,std::uint32_t stage,std::uint32_t type){
    const std::uint32_t k=stage*0xeu+type,v=c.g.w(Shadow+0x558u+k*4u);
    if(pc_get_sampler_state(c.device,stage,type)!=v)pc_set_sampler_state(c.device,stage,type,v);
    c.g.put_byte(Shadow+0x78eu+k,0);
}
void rs_set(PcFlushContext& c,std::uint32_t state,std::uint32_t want){if(pc_get_render_state(c.device,state)!=want)pc_set_render_state(c.device,state,want);}
// 406A70(surface, depth): with no target pushed (8999AC / 8999A8 = 0), the current
// target, depth and viewport (860EBC) saved, then depth and target set.
std::int32_t target_push_406a70(PcFlushContext& c,std::uint32_t surface,std::uint32_t depth){
    auto& g=c.g;auto& d=c.device;
    if(g.w(0x8999ac)||g.w(0x8999a8))return -1;
    g.w(0x8999ac)=d.get_render_target(0);
    g.w(0x8999a8)=d.get_depth_stencil_surface();
    std::uint32_t v[6];d.get_viewport(v);for(unsigned k=0;k<6;++k)g.w(0x860ebcu+k*4u)=v[k];
    d.set_depth_stencil_surface(depth);
    d.set_render_target(0,surface);
    return 0;
}
// 406AF0: back to the saved target, depth and viewport; their references released.
std::int32_t target_pop_406af0(PcFlushContext& c){
    auto& g=c.g;auto& d=c.device;
    if(!g.w(0x8999ac)&&!g.w(0x8999a8))return -1;
    d.set_depth_stencil_surface(g.w(0x8999a8));
    d.set_render_target(0,g.w(0x8999ac));
    std::uint32_t v[6];for(unsigned k=0;k<6;++k)v[k]=g.w(0x860ebcu+k*4u);d.set_viewport(v);
    d.release(g.w(0x8999ac));d.release(g.w(0x8999a8));
    g.w(0x8999ac)=0;g.w(0x8999a8)=0;
    return 0;
}
// 41B5C0 / 41B7A0: the particle module's render-state set and the stage 0..3 textures.
struct SavedStates41b5c0 {
    std::array<std::uint32_t,19> rs{};std::array<std::uint32_t,4> tex{};
};
constexpr std::uint32_t States41b5c0[19]{0x16,0x18,0x1b,0x0f,0xab,0x13,0x14,0x07,0x0e,0x89,0x1c,0xa8,0x1d,0x9c,0x9d,0x9a,0x9e,0x9f,0xa0};
void save_41b5c0(PcFlushContext& c,SavedStates41b5c0& s){
    for(unsigned k=0;k<19;++k)s.rs[k]=pc_get_render_state(c.device,States41b5c0[k]);
    for(std::uint32_t k=0;k<4;++k)s.tex[k]=pc_get_texture(c.device,k);
}
void restore_41b7a0(PcFlushContext& c,SavedStates41b5c0& s){
    for(unsigned k=0;k<19;++k)rs_set(c,States41b5c0[k],s.rs[k]);
    for(std::uint32_t k=0;k<4;++k){pc_set_texture(c.device,k,s.tex[k]);if(s.tex[k]){pc_release_texture_reference(c.device,s.tex[k]);s.tex[k]=0;}}
    c.g.w(0x89ede0)=0;c.g.w(0x89ede8)=0;
}
void release_word(PcFlushContext& c,std::uint32_t a){if(const auto h=c.g.w(a)){c.device.release(h);c.g.w(a)=0;}}
std::vector<std::uint8_t> exe_bytes(std::uint32_t va,std::uint32_t size){
    std::vector<std::uint8_t> b(size);for(std::uint32_t k=0;k<size;k+=4u){const auto u=pc_shader_data_u32(va+k);std::memcpy(b.data()+k,&u,4);}return b;}

// Typed glare (development switch OR2_TYPED_GLOW=1 while it is qualified): the capture, bright, blur and composite as
// typed passes over typed targets (render/typed_renderer.hpp), the EXE's ps.1.1 programs 622348 / 622428 / 6224B4 and
// the cabinet's bright program as native programs (tools/generate_switch_typed_shaders.py effects 3..6). The state
// calls of 414F00 stay (the code after it reads them); the D3D9 targets, textures, shaders and draws do not run. The
// geometry is the compatibility path's own (the same quads and blur offsets, then converted). The composite goes to
// Frame::composite_at_present where the backend fuses it (Switch FXAA), else a blended back-buffer pass. The cabinet glow
// (arcade models with sky_glow) takes its sub-texel reduction region (ResolveDesc::source_region) and its quads' sample
// regions (arcade_glow_quad), and composites as its own pass (as the compatibility path, never fused).
namespace typed_glow {
namespace t=render::typed;
bool requested(){static const bool on=render::typed::family_requested("OR2_TYPED_GLOW");return on;}
constexpr std::uint8_t EffectBright=3,EffectBlur=4,EffectComposite=5,EffectArcadeBright=6;
struct State {
    t::Resources* owner{};bool failed{},captured{};
    std::uint32_t width{},height{},reduce_width{},reduce_height{};
    t::TargetHandle capture,reduce,ping[2];          // 8A8C14, sky_reduce_half, 8A8C68 / 8A8C6C
    t::TextureHandle capture_texture,ping_texture[2];
    t::MaterialHandle bright,arcade_bright,blur;
    std::map<std::uint32_t,t::MaterialHandle> composite;   // by the D3DBLEND pair
    int glow{-1};                                      // 8A8C08: -1 the capture, 0 / 1 a ping target
};
State& state(){static State s;return s;}
void refused(const char* what,t::SubmitResult r){
    static unsigned told=0;
    if(++told<=8u)std::fprintf(stderr,"[typed glow] %s refused (status %u, element %u)\n",what,unsigned(r.status),unsigned(r.element));
}
void release_all(State& s){
    if(s.owner&&s.owner==render::typed::backend().resources.load(std::memory_order_acquire)){
        for(auto h:{s.capture_texture,s.ping_texture[0],s.ping_texture[1]})if(h.valid())s.owner->release(h);
        for(auto h:{s.capture,s.reduce,s.ping[0],s.ping[1]})if(h.valid())s.owner->release(h);
        for(auto h:{s.bright,s.arcade_bright,s.blur})if(h.valid())s.owner->release(h);
        for(auto& [k,h]:s.composite)if(h.valid())s.owner->release(h);
    }
    s=State{};
}
t::BlendFactor factor(std::uint32_t d3d){
    using B=t::BlendFactor;
    switch(d3d){
    case 1:return B::Zero;case 2:return B::One;case 3:return B::SourceColour;case 4:return B::InverseSourceColour;
    case 5:return B::SourceAlpha;case 6:return B::InverseSourceAlpha;case 7:return B::DestinationAlpha;case 8:return B::InverseDestinationAlpha;
    case 9:return B::DestinationColour;case 10:return B::InverseDestinationColour;case 11:return B::SourceAlphaSaturate;
    case 14:return B::Constant;case 15:return B::InverseConstant;default:return B::One;
    }
}
// XYZRHW | DIFFUSE | TEX4 (FVF 0x444, the blur and composite quads), the layout of NativeSpriteVertex.
t::MaterialDesc quad_material(t::ProgramKind kind,std::uint8_t effect){
    t::MaterialDesc d;d.program=kind;d.model_function.vertex.family=t::AuthoredVertexFamily::Fixed;d.model_function.vertex.function=effect;
    auto& l=d.layout;l.count=6;
    l.elements[0]={t::VertexSemantic::ScreenPosition,t::VertexComponent::Float,0,0,4,0};
    l.elements[1]={t::VertexSemantic::Colour,t::VertexComponent::ColourBgra8,0,0,4,16};
    for(std::uint8_t k=0;k<4u;++k)l.elements[2u+k]={t::VertexSemantic::TexCoord,t::VertexComponent::Float,0,k,2,std::uint16_t(20u+8u*k)};
    l.strides[0]=std::uint32_t(sizeof(render::NativeSpriteVertex));
    // 414F00: cull none, depth off, fog / lighting / alpha test off; stage samplers linear, clamped, no mip (stage 0's,
    // also taken for the blur's stages 1..3, which sample the same image).
    auto& q=d.raster;q.cull=t::Cull::None;q.depth_test=false;q.depth_write=false;q.alpha_test=false;
    for(auto& sm:d.samplers){sm.u=sm.v=sm.w=t::Address::ClampEdge;sm.minimum=sm.magnification=t::Filter::Linear;sm.mip=t::MipFilter::None;}
    return d;
}
bool targets(State& s,t::Resources& r,std::uint32_t w,std::uint32_t h,std::uint32_t rw,std::uint32_t rh){
    if(s.owner==&r&&s.width==w&&s.height==h&&s.reduce_width==rw&&s.reduce_height==rh)return !s.failed;
    release_all(s);s.owner=&r;s.width=w;s.height=h;s.reduce_width=rw;s.reduce_height=rh;
    auto target=[&](std::uint32_t tw,std::uint32_t th){t::TargetDesc d;d.colour=t::TextureFormat::Bgra8;d.width=tw;d.height=th;d.has_depth=false;return r.create_target(d);};
    s.capture=target(w,h);s.ping[0]=target(w,h);s.ping[1]=target(w,h);
    if(rw&&rh)s.reduce=target(rw,rh);
    if(s.capture.valid())s.capture_texture=r.target_texture(s.capture);
    for(unsigned k=0;k<2u;++k)if(s.ping[k].valid())s.ping_texture[k]=r.target_texture(s.ping[k]);
    // 4152E0: no blend; 415630: ONE + BLENDFACTOR (the pass's blend constant: 0 for the first pass, then the grey).
    s.bright=r.create_material(quad_material(t::ProgramKind::GlowBright,EffectBright));
    s.arcade_bright=r.create_material(quad_material(t::ProgramKind::GlowBright,EffectArcadeBright));
    {auto d=quad_material(t::ProgramKind::GlowBlur,EffectBlur);auto& q=d.raster;
     q.blend=true;q.blend_operation=t::BlendOperation::Add;q.source_blend=t::BlendFactor::One;q.destination_blend=t::BlendFactor::Constant;
     s.blur=r.create_material(d);}
    s.failed=!s.capture_texture.valid()||!s.ping_texture[0].valid()||!s.ping_texture[1].valid()||(rw&&rh&&!s.reduce.valid())||
             !s.bright.valid()||!s.arcade_bright.valid()||!s.blur.valid();
    if(s.failed)std::fprintf(stderr,"[typed glow] targets or materials refused: the glow is not drawn\n");
    return !s.failed;
}
// 415ED0's blend (6237F0[8A8C54] / [8A8C58]), colour channels only.
t::MaterialHandle composite_material(State& s,t::Resources& r,std::uint32_t src,std::uint32_t dst){
    auto& h=s.composite[src<<8|dst];
    if(h.valid())return h;
    auto d=quad_material(t::ProgramKind::GlowBlur,EffectComposite);auto& q=d.raster;
    q.blend=true;q.blend_operation=t::BlendOperation::Add;q.source_blend=factor(src);q.destination_blend=factor(dst);q.colour_write=7u;
    h=r.create_material(d);
    if(!h.valid())std::fprintf(stderr,"[typed glow] composite material refused (blend %u / %u)\n",unsigned(src),unsigned(dst));
    return h;
}
struct Session { t::Resources* resources{};t::Frame* frame{};State* state{};bool active{}; };
// Typed glow requested, the backend published and this glare mode covered (else the compatibility glare runs).
Session session(){
    Session s;if(!requested())return s;
    auto& b=render::typed::backend();s.resources=b.resources.load(std::memory_order_acquire);s.frame=b.frame.load(std::memory_order_acquire);
    if(!s.resources||!s.frame)return s;
    s.active=true;s.state=&state();return s;
}
Session captured_session(){
    auto s=session();
    if(s.active&&(s.state->owner!=s.resources||!s.state->captured))s.active=false;
    return s;
}
bool compatibility_reference(){
    if constexpr(render::typed::native_renderer_required)return false;
    return OR2_ENV_ON("OR2_TYPED_GLOW_COMPAT_REFERENCE");
}
bool defer_compatibility_resources(){
    if constexpr(render::typed::native_renderer_required)return true;
    return !render_worker_running()&&!compatibility_reference()&&session().active;
}
// A quad of FVF 0x144 (stride 0x1C) or 0x444 (stride 0x34) as typed sprite vertices. The glow's quads repeat from one
// frame to the next (the same geometry, materials and targets): the last submissions made are kept with their inputs and
// one is returned again when the inputs are the same (a submission is immutable once made).
std::shared_ptr<const t::SpriteSubmission> quad(const std::uint8_t* v,std::uint32_t stride,unsigned sets,t::MaterialHandle material,
                                                std::array<t::TextureHandle,4> textures,std::uint8_t uv_count){
    OR2_PERF_ZONE("typed glow: quad");
    struct Made { std::array<std::uint8_t,4u*0x34u> bytes{};std::uint32_t stride{};unsigned sets{};t::MaterialHandle material{};
                  std::array<t::TextureHandle,4> textures{};std::uint8_t uv_count{};std::shared_ptr<const t::SpriteSubmission> submission; };
    static std::array<Made,16> made;static unsigned next=0;
    const std::size_t size=std::size_t(stride)*4u;
    const bool keep=size<=made[0].bytes.size();
    auto same=[&](const t::TextureHandle& a,const t::TextureHandle& b){return a.slot==b.slot&&a.generation==b.generation;};
    if(keep)for(const auto& m:made){
        if(!m.submission||m.stride!=stride||m.sets!=sets||m.uv_count!=uv_count||m.material.slot!=material.slot||
           m.material.generation!=material.generation)continue;
        if(!same(m.textures[0],textures[0])||!same(m.textures[1],textures[1])||!same(m.textures[2],textures[2])||!same(m.textures[3],textures[3]))continue;
        if(std::memcmp(m.bytes.data(),v,size)==0)return m.submission;
    }
    auto q=std::make_shared<t::SpriteSubmission>();q->family=t::Family::Glow;q->vertices.resize(4);
    for(unsigned k=0;k<4u;++k){
        auto& o=q->vertices[k];const auto* at=v+std::size_t(k)*stride;
        std::memcpy(o.position.data(),at,16);std::memcpy(&o.colour,at+16,4);
        for(unsigned t=0;t<sets;++t)std::memcpy(o.uv[t].data(),at+20+t*8,8);
    }
    t::SpriteDraw d;d.material=material;d.bindings.textures=textures;d.topology=t::Topology::TriangleStrip;d.first_vertex=0;d.vertex_count=4;d.uv_count=uv_count;
    q->draws.push_back(d);
    if(keep){
        auto& m=made[next++%made.size()];std::memcpy(m.bytes.data(),v,size);m.stride=stride;m.sets=sets;m.material=material;
        m.textures=textures;m.uv_count=uv_count;m.submission=q;
    }
    return q;
}
// One pass of one quad into `target` (an invalid target: the back buffer under the device's viewport).
bool quad_pass(const Session& ts,PcSceneServices& d,const char* what,t::TargetHandle target,const t::PassBlock& block,
               const t::Vector& blend_constant,std::shared_ptr<const t::SpriteSubmission> q,bool present_fallback=false){
    t::PassDesc p;p.present_fallback=present_fallback;
    if(target.valid())p.colour.target=target;
    else{
        p.colour.target=ts.resources->back_buffer();
        t::set_pass_viewport(p,pc_render_viewport(d));
    }
    p.blend_constant=blend_constant;
    if(const auto r=ts.frame->begin_pass(p,block);!r){refused(what,r);return false;}
    const auto recorded=ts.frame->submit_sprites(std::move(q));
    const auto ended=ts.frame->end_pass();
    if(!recorded)refused(what,recorded);
    else if(!ended)refused(what,ended);
    return recorded&&ended;
}
}
// 4152E0: the bright pass. Constants c0 = glow colour x ([8A8C20] x 0.125) + 0.5 (w 1),
// c1 = the normalised glow direction mapped to 0..1 (w 1), c2 = [8A8C34..3C] x [8A8C30] / 4,
// c6 = 0, c7 = (1, 1, 1, 0.5); 8A8C14 through the shader 8A8C70 into 8A8C10 (alpha blend
// and alpha test off), then 8A8C10 copied to 8A8C68.
bool ensure_bright_target(PcFlushContext& c,bool direct){
    auto& g=c.g;auto& d=c.device;auto& scratch=g.w(0x8a8c10);const auto shared=g.w(0x8a8c68);
    if(!shared)return true; // Counter-only devices may omit target allocations.
    if(g_glare_target_reuse&&direct){
        if(scratch==shared)return shared!=0;
        if(!shared)return false;
        d.add_ref(shared);const auto old=scratch;scratch=shared;if(old)d.release(old);
    }else if(!scratch||scratch==shared){
        std::uint32_t width=0,height=0;
        if(!d.texture_level_size(shared,0,width,height))return false;
        const auto made=d.create_texture(width,height,1,1,0x15,0);
        if(!made)return false;
        const auto old=scratch;scratch=made;if(old)d.release(old);
    }
    return true;
}
void bright_pass_4152e0(PcFlushContext& c){
    OR2_PERF_ZONE("bloom bright pass");
    auto& g=c.g;auto& d=c.device;
    if(const auto ts=typed_glow::captured_session();ts.active){
        // Straight into 8A8C68 (sky_glow's direct path: the copy of the other path gives the same pixels).
        render::typed::PassBlock block;
        render::native_pass::glow(block,{gf(g,0x8a8c20),{gf(g,0x8a8c24),gf(g,0x8a8c28),gf(g,0x8a8c2c)},gf(g,0x8a8c30),
                                          {gf(g,0x8a8c34),gf(g,0x8a8c38),gf(g,0x8a8c3c)}},exe_f(0x6280e0));
        auto quad=exe_bytes(0x6236b0u,0x70u);
        if(enhancements::sky_glow_on())enhancements::sky_glow_quad(quad,0x1c,0x3c,0x54,0x58);
        if(cabinet_glow())arcade_glow_quad(quad.data(),0x1c,1,ArcadeGlowIntermediate);
        auto& s=*ts.state;
        const auto material=enhancements::rendering_arcade_models()?s.arcade_bright:s.bright;
        const bool recorded=typed_glow::quad_pass(ts,d,"bright pass",s.ping[0],block,{1.f,1.f,1.f,1.f},
                                                 typed_glow::quad(quad.data(),0x1c,1,material,{s.capture_texture,{},{},{}},1));
        if constexpr(render::typed::native_renderer_required){
            if(!recorded){s.captured=false;return;}
        }
        s.glow=0;
        return;
    }
    const X k=X(gf(g,0x8a8c20))*X(exe_f(0x6280e0));
    float c0[4]{driving::x87_float(X(gf(g,0x8a8c24))*k+X(0.5f)),driving::x87_float(X(gf(g,0x8a8c28))*k+X(0.5f)),
                driving::x87_float(X(gf(g,0x8a8c2c))*k+X(0.5f)),1.0f};
    const auto n=driving::pc_d3dx_vec3_normalize({gf(g,0x8a8c24),gf(g,0x8a8c28),gf(g,0x8a8c2c)});
    float c1[4]{driving::x87_float((X(n[0])+X(1.0f))*X(0.5f)),driving::x87_float((X(n[1])+X(1.0f))*X(0.5f)),
                driving::x87_float((X(n[2])+X(1.0f))*X(0.5f)),1.0f};
    const X s=X(gf(g,0x8a8c30));
    float c2[4]{driving::x87_float(X(gf(g,0x8a8c34))*s*X(0.25f)),driving::x87_float(X(gf(g,0x8a8c38))*s*X(0.25f)),
                driving::x87_float(X(gf(g,0x8a8c3c))*s*X(0.25f)),0.0f};
    const float c6[4]{0.0f,0.0f,0.0f,0.0f},c7[4]{1.0f,1.0f,1.0f,0.5f};
    // Port: sky_glow renders straight into 8A8C68 (the copy below gives the same pixels; 8A8C08 is the
    // blur's result afterwards, 8A8C10 is not read again).
    const bool direct=enhancements::sky_glow_on()&&!g_bench_legacy;
    if(!ensure_bright_target(c,direct))return;
    const std::uint32_t surface=d.get_surface_level(g.w(direct?0x8a8c68u:0x8a8c10u),0);
    target_push_406a70(c,surface,0);
    {const std::uint32_t old=pc_get_render_state(d,0x1b);if(old)pc_set_render_state(d,0x1b,0);g.w(Shadow+0x6c)=old;g.put_byte(Shadow+0x653,1);}
    {const std::uint32_t old=pc_get_render_state(d,0x0f);if(old)pc_set_render_state(d,0x0f,0);g.w(Shadow+0x3c)=old;g.put_byte(Shadow+0x647,1);}
    pc_set_texture(d,0,g.w(0x8a8c14));
    pc_set_effect_fvf(d,0x144);
    std::uint32_t bright_shader=g.w(0x8a8c70);
    if(enhancements::rendering_arcade_models()){
        if(!g.arcade_glow_shader){
            const auto tokens=pc_shader_tokens(0x7f000120u);
            g.arcade_glow_shader=d.create_pixel_shader(tokens.data());
        }
        bright_shader=g.arcade_glow_shader;
    }
    pc_set_effect_pixel_shader(d,bright_shader);
    d.set_pixel_shader_constant_f(0,c0,1);d.set_pixel_shader_constant_f(1,c1,1);d.set_pixel_shader_constant_f(2,c2,1);
    d.set_pixel_shader_constant_f(6,c6,1);d.set_pixel_shader_constant_f(7,c7,1);
    auto quad=exe_bytes(0x6236b0u,0x70u);   // 4 FVF 0x144 vertices (stride 0x1C)
    if(enhancements::sky_glow_on())enhancements::sky_glow_quad(quad,0x1c,0x3c,0x54,0x58);   // Port: sky_glow
    if(cabinet_glow())arcade_glow_quad(quad.data(),0x1c,1,ArcadeGlowIntermediate);
    d.draw_primitive_up(5,2,quad.data(),0x1c);
    pc_set_effect_pixel_shader(d,0);
    pc_set_texture(d,0,0);
    rs_restore_406870(c,0x0f);rs_restore_406870(c,0x1b);
    target_pop_406af0(c);
    if(!direct){
    const std::uint32_t copy=d.get_surface_level(g.w(0x8a8c68),0);
    d.stretch_rect(surface,nullptr,copy,nullptr,0);
    d.release(copy);
    }
    d.release(surface);
    g.w(0x8a8c08)=g.w(0x8a8c10);
}
// 415630: the blur. Additive (ONE, BLENDFACTOR) passes between 8A8C68 / 8A8C6C through the
// shader 8A8C64 (c7 = 0.25): the quad 623720 samples its source four times at texture
// offsets (-d,-d) (+d,-d) (+d,+d) (-d,+d), d starting at [8A8C44] / width and growing by
// [8A8C48] / width per pass; the blend factor is the grey [8A8C4C] x 255.
void blur_415630(PcFlushContext& c,float width){
    OR2_PERF_ZONE("bloom blur");
    auto& g=c.g;auto& d=c.device;
    const auto ts=typed_glow::captured_session();
    if constexpr(render::typed::native_renderer_required){
        if(!ts.active)return;
    }
    const bool bind_compatibility=!ts.active||typed_glow::compatibility_reference();
    std::uint32_t saved_target{},saved_depth{},saved_viewport[6]{},surface[2]{};
    if(bind_compatibility){
        saved_target=d.get_render_target(0);
        saved_depth=d.get_depth_stencil_surface();
        d.get_viewport(saved_viewport);
        surface[0]=d.get_surface_level(g.w(0x8a8c68),0);
        surface[1]=d.get_surface_level(g.w(0x8a8c6c),0);
    }
    auto verts=exe_bytes(0x623720u,0xd0u);         // 4 FVF 0x444 vertices (stride 0x34)
    if(enhancements::sky_glow_on()){enhancements::sky_glow_quad(verts,0x34,0x6c,0x9c,0xa0);width=enhancements::SkyGlowBlurWidth;}   // Port: sky_glow
    rs_save(c,0x1b,1);rs_save(c,0xab,1);rs_save(c,0x13,2);rs_save(c,0x14,0xe);rs_save(c,0xc1,0);
    for(std::uint32_t s=0;s<4;++s){
        if(pc_get_sampler_state(d,s,1)!=3u)pc_set_sampler_state(d,s,1,3);
        if(pc_get_sampler_state(d,s,2)!=3u)pc_set_sampler_state(d,s,2,3);
        if(pc_get_texture_stage_state(d,s,0xb)!=s)pc_set_texture_stage_state(d,s,0xb,s);
        if(pc_get_texture_stage_state(d,s,0x18))pc_set_texture_stage_state(d,s,0x18,0);
    }
    pc_set_effect_fvf(d,0x444);
    if(bind_compatibility)pc_set_effect_pixel_shader(d,g.w(0x8a8c64));
    // Cabinet BlurGlowImage 080F447A divides pixel offsets separately by
    // 200 and 120 (DIVSS at 080F4607/080F460F), then advances the pixel
    // distance with ADDSS. PC/Xbox retains its width-based x87 sequence.
    const bool arcade=cabinet_glow();
    if(arcade)arcade_glow_quad(verts.data(),0x34,4,ArcadeGlowIntermediate);
    float delta=arcade?gf(g,0x8a8c44):driving::x87_float(X(gf(g,0x8a8c44))/X(width));
    std::uint32_t dst=0;
    const std::int32_t passes=std::int32_t(g.w(0x8a8c40));
    auto advance=[&](std::uint8_t* quad,float& offset){
        static constexpr float sign[4][2]{{-1,-1},{1,-1},{1,1},{-1,1}};
        for(std::uint32_t v=0;v<4;++v)for(std::uint32_t t=0;t<4;++t)for(std::uint32_t e=0;e<2;++e){
            auto* at=quad+v*0x34u+0x14u+t*8u+e*4u;float f;std::memcpy(&f,at,4);
            const float shift=arcade?offset/(e?120.f:200.f):offset;
            f=arcade?(sign[t][e]<0?f-shift:f+shift):driving::x87_float(sign[t][e]<0?X(f)-X(offset):X(f)+X(offset));std::memcpy(at,&f,4);
        }
        offset=arcade?float(offset+gf(g,0x8a8c48)):driving::x87_float(X(gf(g,0x8a8c48))/X(width)+X(offset));
    };
    auto& geometry=g.glare_blur_geometry;
    // Keep untrusted/corrupt pass counts on the original bounded-memory path.
    const bool cached=passes>1&&passes<=64;
    if(cached){
        const std::array<std::uint32_t,6> key{std::uint32_t(passes),g.w(0x8a8c44),g.w(0x8a8c48),ub(width),unsigned(driving::x87_precision()),unsigned(arcade)};
        if(!geometry.valid||geometry.key!=key||std::memcmp(geometry.base.data(),verts.data(),verts.size())!=0){
            geometry.valid=false;geometry.key=key;std::memcpy(geometry.base.data(),verts.data(),verts.size());
            auto quad=geometry.base;float offset=delta;geometry.quads.resize(unsigned(passes-1));
            for(auto& next:geometry.quads){advance(quad.data(),offset);next=quad;}
            geometry.valid=true;
        }
    }
    if(ts.active){
        // The same passes between 8A8C68 / 8A8C6C: the first with the blend constant 0 (rs_save above), then the grey.
        auto& s=*ts.state;
        if(passes>1){
            const std::uint32_t a=std::uint32_t(driving::x87_ftol32(X(gf(g,0x8a8c4c))*X(exe_f(0x5a91b8))))&0xffu;
            const float grey=float(a)/255.f;render::typed::Vector constant{0.f,0.f,0.f,0.f};
            for(std::int32_t i=1;i<passes;++i){
                const auto src=dst;dst^=1u;
                if(!cached)advance(verts.data(),delta);
                const auto* q=cached?geometry.quads[unsigned(i-1)].data():verts.data();
                const auto texture=s.ping_texture[src];
                const bool recorded=typed_glow::quad_pass(ts,d,"blur pass",s.ping[dst],render::typed::PassBlock{},constant,
                                                         typed_glow::quad(q,0x34,4,s.blur,{texture,texture,texture,texture},4));
                if constexpr(render::typed::native_renderer_required){
                    if(!recorded){s.captured=false;break;}
                }
                constant={grey,grey,grey,0.f};   // the D3DCOLOR grey's alpha is 0 (the blend's alpha factor reads it too)
            }
            if(const float k=glow_strength_scale();k<1.f){   // Port: BLOOM STRENGTH
                const auto scale=typed_glow::composite_material(s,*ts.resources,1u,14u);   // ZERO, BLENDFACTOR: the image times k
                const auto* q=cached?geometry.quads[unsigned(passes-2)].data():verts.data();
                if(scale.valid())typed_glow::quad_pass(ts,d,"bloom strength",s.ping[dst],render::typed::PassBlock{},{k,k,k,k},
                                                      typed_glow::quad(q,0x34,4,scale,{s.ping_texture[dst^1u],{},{},{}},1));
            }
        }
        s.glow=int(dst);
        pc_set_effect_pixel_shader(d,0);
        rs_restore_406870(c,0x1b);rs_restore_406870(c,0xab);rs_restore_406870(c,0x13);rs_restore_406870(c,0x14);rs_restore_406870(c,0xc1);
        if(bind_compatibility){
            d.release(surface[0]);d.release(surface[1]);d.release(saved_target);d.release(saved_depth);
        }
        return;
    }
    if(passes>1){
        const std::uint32_t a=std::uint32_t(driving::x87_ftol32(X(gf(g,0x8a8c4c))*X(exe_f(0x5a91b8))))&0xffu;
        const std::uint32_t grey=(((a<<8)|a)<<8)|a;
        for(std::int32_t i=1;i<passes;++i){
            const std::uint32_t src=g.w(0x8a8c68u+dst*4u);
            for(std::uint32_t s=0;s<4;++s)pc_set_texture(d,s,src);
            dst^=1u;
            d.set_render_target(0,surface[dst]);
            d.set_depth_stencil_surface(0);
            const float c7[4]{0.25f,0.25f,0.25f,0.25f};
            d.set_pixel_shader_constant_f(7,c7,1);
            if(!cached)advance(verts.data(),delta);
            d.draw_primitive_up(5,2,cached?geometry.quads[unsigned(i-1)].data():verts.data(),0x34);
            if(pc_get_render_state(d,0xc1)!=grey)pc_set_render_state(d,0xc1,grey);
        }
        if(const float k=glow_strength_scale();k<1.f){   // Port: BLOOM STRENGTH, ZERO / BLENDFACTOR over the last target
            const std::uint32_t v=std::uint32_t(k*255.f+0.5f)&0xffu;
            for(std::uint32_t s=0;s<4;++s)pc_set_texture(d,s,g.w(0x8a8c68u+(dst^1u)*4u));
            pc_set_render_state(d,0x13,1);pc_set_render_state(d,0xc1,(v<<24)|(v<<16)|(v<<8)|v);
            d.draw_primitive_up(5,2,cached?geometry.quads[unsigned(passes-2)].data():verts.data(),0x34);
        }
    }
    pc_set_effect_pixel_shader(d,0);
    for(std::uint32_t s=0;s<4;++s)pc_set_texture(d,s,0);
    rs_restore_406870(c,0x1b);rs_restore_406870(c,0xab);rs_restore_406870(c,0x13);rs_restore_406870(c,0x14);rs_restore_406870(c,0xc1);
    d.set_render_target(0,saved_target);
    d.set_depth_stencil_surface(saved_depth);
    d.set_viewport(saved_viewport);
    d.release(saved_target);d.release(saved_depth);d.release(surface[0]);d.release(surface[1]);
    g.w(0x8a8c08)=g.w(0x8a8c68u+dst*4u);
}
// 415ED0: the composite: [8A8C08] over the frame through the shader 8A8C0C (colour channels
// only, blend 6237F0[8A8C54] / 6237F0[8A8C58]) with the quad 744990.
void composite_415ed0(PcFlushContext& c){
    OR2_PERF_ZONE("bloom composite");
    auto& g=c.g;auto& d=c.device;
    if(const auto ts=typed_glow::captured_session();ts.active){
        auto& s=*ts.state;namespace t=render::typed;
        const auto src=pc_shader_data_u32(0x6237f0u+g.w(0x8a8c54)*4u),dst=pc_shader_data_u32(0x6237f0u+g.w(0x8a8c58)*4u);
        const auto texture=s.glow<0?s.capture_texture:s.ping_texture[s.glow];
        // Fused into the backend's present pass when it can (the Switch FXAA), as defer_additive_composite; the
        // cabinet's composite samples its ArcadeGlowComposite part of the glow over the whole frame.
        {
            const auto uv=ArcadeGlowComposite;
            const std::array<float,4> region=cabinet_glow()?std::array<float,4>{uv.x,uv.y,uv.width,uv.height}:std::array<float,4>{0.f,0.f,1.f,1.f};
            if(const auto r=ts.frame->composite_at_present(texture,typed_glow::factor(src),typed_glow::factor(dst),region);r){
                // The ordinary pass as its fallback: drawn only if a later pass into the back buffer (the player car)
                // needs the composite under it.
                const auto material=typed_glow::composite_material(s,*ts.resources,src,dst);
                if(!material.valid())return;
                std::uint8_t quad[0xd0];for(std::uint32_t k=0;k<0xd0u;k+=4u){const auto u=g.w(0x744990u+k);std::memcpy(quad+k,&u,4);}
                if(cabinet_glow())arcade_glow_quad(quad,0x34,1,ArcadeGlowComposite);
                typed_glow::quad_pass(ts,d,"composite fallback",{},t::PassBlock{},{1.f,1.f,1.f,1.f},
                                      typed_glow::quad(quad,0x34,4,material,{texture,{},{},{}},1),true);
                return;
            }
            else if(r.status!=t::SubmitStatus::Capacity){typed_glow::refused("composite at present",r);return;}
            if(OR2_ENV_ON("OR2_TYPED_GLOW_CAPTURE_LOG")){static bool told=false;
                if(!told){told=true;std::fprintf(stderr,"[typed glow] composite not fused: blend %u / %u%s\n",unsigned(src),unsigned(dst),cabinet_glow()?" (cabinet)":"");}}
        }
        const auto material=typed_glow::composite_material(s,*ts.resources,src,dst);
        if(!material.valid())return;
        std::uint8_t quad[0xd0];for(std::uint32_t k=0;k<0xd0u;k+=4u){const auto u=g.w(0x744990u+k);std::memcpy(quad+k,&u,4);}
        if(cabinet_glow())arcade_glow_quad(quad,0x34,1,ArcadeGlowComposite);
        typed_glow::quad_pass(ts,d,"composite",{},t::PassBlock{},{1.f,1.f,1.f,1.f},typed_glow::quad(quad,0x34,4,material,{texture,{},{},{}},1));
        return;
    }
    if constexpr(render::typed::native_renderer_required)return;
    // Port: a backend that composites the scene in its own full-frame pass (the Switch's FXAA) adds the
    // bloom there instead of a second full-frame blended pass (pc_d3d9.hpp defer_additive_composite).
    if(!cabinet_glow()&&d.defer_additive_composite(g.w(0x8a8c08),pc_shader_data_u32(0x6237f0u+g.w(0x8a8c54)*4u),
                                                   pc_shader_data_u32(0x6237f0u+g.w(0x8a8c58)*4u)))return;
    rs_save(c,0xa8,7);rs_save(c,0x1b,1);rs_save(c,0xab,1);
    rs_save(c,0x13,pc_shader_data_u32(0x6237f0u+g.w(0x8a8c54)*4u));
    rs_save(c,0x14,pc_shader_data_u32(0x6237f0u+g.w(0x8a8c58)*4u));
    pc_set_texture(d,0,g.w(0x8a8c08));
    pc_set_effect_fvf(d,0x444);
    pc_set_effect_pixel_shader(d,g.w(0x8a8c0c));
    std::uint8_t quad[0xd0];for(std::uint32_t k=0;k<0xd0u;k+=4u){const auto u=g.w(0x744990u+k);std::memcpy(quad+k,&u,4);}
    if(cabinet_glow())arcade_glow_quad(quad,0x34,1,ArcadeGlowComposite);
    d.draw_primitive_up(5,2,quad,0x34);
    pc_set_effect_pixel_shader(d,0);
    pc_set_texture(d,0,0);
    for(std::uint32_t s:{0xa8u,0x1bu,0xabu,0x13u,0x14u})rs_restore_406870(c,s);
}
bool glare_active(PcFlushContext& c,const PcGlareInputs& in){
#if defined(OR2_DEV_HOST_HOOKS)
    // Isolate the final glow from material lighting in host image comparisons.
    static const bool bypass=std::getenv("OR2_HOST_NO_GLOW_OUTPUT")!=nullptr;
    if(bypass)return false;
#endif
    return (in.event_flags_79fcd5&3u)==2u&&c.g.w(0x8a8c40)!=0u;
}
}
// ---- outrun2006.ini (40E4D0) ----
PcConfigIni pc_config_parse_40e4d0(const std::string& text){
    PcConfigIni o;o.read=true;
    std::vector<std::string> tokens;
    {std::string t;for(char ch:text){if(ch==' '||ch=='\t'||ch=='\n'||ch=='\r'){if(!t.empty()){tokens.push_back(t);t.clear();}}else t+=ch;}
     if(!t.empty())tokens.push_back(t);}
    std::size_t i=0;
    const auto value=[&](std::string& v)->bool{   // "=" then the value token
        if(i>=tokens.size()||tokens[i][0]!='=')return false;++i;
        if(i>=tokens.size())return false;v=tokens[i++];return true;};
    while(i<tokens.size()){
        const std::string key=tokens[i++];std::string v;
        if(key=="DX/ADAPTER"){if(!value(v))return o;o.adapter_95af00=std::atoi(v.c_str());}
        else if(key=="DX/RES/WIDTH"){if(!value(v))return o;o.width_740c8c=float(std::atof(v.c_str()));o.width_set=true;}
        else if(key=="DX/RES/HEIGHT"){if(!value(v))return o;o.height_740c90=float(std::atof(v.c_str()));o.height_set=true;}
        else if(key=="DX/FOG"){if(!value(v))return o;o.fog_740c88=std::atoi(v.c_str());o.fog_set=true;}
        else if(key=="DX/ANTIALIASING"){if(!value(v))return o;o.antialiasing_95af04=std::atoi(v.c_str());}
        else if(key=="LANGUAGE"){if(!value(v))return o;o.language_set=true;o.language_740ca0=std::atoi(v.c_str());if(o.language_740ca0<0||o.language_740ca0>=6)o.language_740ca0=0;}
        else if(key=="DX/WINDOWED"){if(!value(v))return o;o.windowed_95af08=std::uint32_t(std::atoi(v.c_str()));}
    }
    o.complete=true;
    return o;
}
namespace {PcConfigIni& config_storage(){static PcConfigIni c;return c;}}
// 40E4D0's result: the outrun2006.ini values (740C88 fog, 740CA0 language, 95AF00.. device).
const PcConfigIni& pc_config_ini(){return config_storage();}
// Port setting: [740CA0] (LANGUAGE, read by 4493D0) changed from the platform's settings.
void pc_config_set_language(std::int32_t language){config_storage().language_740ca0=language>=0&&language<6?language:0;}
// 418080: 40E4D0(".\outrun2006.ini") from the data folder.
const PcConfigIni& pc_config_ini_load(const std::string& folder){
    std::FILE* f=std::fopen((folder.empty()?std::string("outrun2006.ini"):folder+"/outrun2006.ini").c_str(),"r");
    if(!f){config_storage()=PcConfigIni{};return config_storage();}
    std::string text;char buf[512];std::size_t n;
    while((n=std::fread(buf,1,sizeof buf,f))>0)text.append(buf,n);
    std::fclose(f);
    config_storage()=pc_config_parse_40e4d0(text);
    return config_storage();
}
// ---- glare ----
namespace {
// Port: sky_glow, the size each sky_reduce_half texture was made with (the capture's one pass needs
// it without asking the device; the glow keeps one set per mode, pc_scene_renderer).
std::vector<std::pair<std::uint32_t,enhancements::SkyGlowTarget>>& reduce_sizes(){static std::vector<std::pair<std::uint32_t,enhancements::SkyGlowTarget>> s;return s;}
const enhancements::SkyGlowTarget* reduce_size(std::uint32_t texture){
    for(const auto& [t,size]:reduce_sizes())if(t==texture)return &size;
    return nullptr;
}
void ensure_compatibility_targets(PcFlushContext& c){
    auto& g=c.g;auto& d=c.device;   // D3DXCreateTexture(640, 480, 1, RENDERTARGET, A8R8G8B8, DEFAULT)
    const bool glow=enhancements::sky_glow_on();   // Port: sky_glow, the console's targets
    const auto target=glow?enhancements::sky_glow_target():enhancements::SkyGlowTarget{0x280u,0x1e0u};
    const std::uint32_t w=target.width,h=target.height;
    const bool shared=g_glare_target_reuse&&glow&&!g_bench_legacy;
    if(!g.w(0x8a8c14))g.w(0x8a8c14)=d.create_texture(w,h,1,1,0x15,0);
    if(!shared&&!g.w(0x8a8c10))g.w(0x8a8c10)=d.create_texture(w,h,1,1,0x15,0);
    for(std::uint32_t a=0x8a8c68;a<0x8a8c70;a+=4u)if(!g.w(a))g.w(a)=d.create_texture(w,h,1,1,0x15,0);
    if(shared)(void)ensure_bright_target(c,true);
    if(glow&&!g.sky_reduce_half){const auto r=enhancements::sky_glow_reduce(target);g.sky_reduce_half=d.create_texture(r.width,r.height,1,1,0x15,0);
        if(g.sky_reduce_half){auto& s=reduce_sizes();   // a handle of a device made again replaces its old entry
            s.erase(std::remove_if(s.begin(),s.end(),[&](const auto& e){return e.first==g.sky_reduce_half;}),s.end());
            s.push_back({g.sky_reduce_half,r});}}
}
void ensure_compatibility_shaders(PcFlushContext& c){
    constexpr std::pair<std::uint32_t,std::uint32_t> shaders[]{{0x622348u,0x8a8c70u},{0x622428u,0x8a8c64u},
        {0x6224b4u,0x8a8c0cu},{0x6224d0u,0x8a8c60u}};
    for(const auto& [va,slot]:shaders)if(!c.g.w(slot)){
        const auto tokens=pc_shader_tokens(va);
        c.g.w(slot)=c.device.create_pixel_shader(tokens.data());
    }
}
}
void glare_create_targets_414c00(PcFlushContext& c,const PcGlareInputs& in){
    if(in.glare_95af09&&!typed_glow::defer_compatibility_resources())ensure_compatibility_targets(c);
}
void glare_release_targets_414c80(PcFlushContext& c,const PcGlareInputs& in){
    if(!in.glare_95af09)return;
    typed_glow::release_all(typed_glow::state());
    release_word(c,0x8a8c14);release_word(c,0x8a8c10);
    for(std::uint32_t a=0x8a8c68;a<0x8a8c70;a+=4u)release_word(c,a);
    if(c.g.sky_reduce_half){   // Port: sky_glow
        auto& s=reduce_sizes();s.erase(std::remove_if(s.begin(),s.end(),[&](const auto& e){return e.first==c.g.sky_reduce_half;}),s.end());
        c.device.release(c.g.sky_reduce_half);c.g.sky_reduce_half=0;}
}
void glare_init_414ce0(PcFlushContext& c,const PcGlareInputs& in){
    if(!in.glare_95af09)return;
    auto& g=c.g;
    if(!typed_glow::defer_compatibility_resources()){
        ensure_compatibility_targets(c);
        ensure_compatibility_shaders(c);
    }
    g.w(0x8a8c5c)=1;
    {const auto* q=exe_image_bytes(0x744990u,0xd0u);   // the .data quad as the EXE starts
     for(std::uint32_t k=0;k<0xd0u;k+=4u){std::uint32_t u;std::memcpy(&u,q+k,4);g.w(0x744990u+k)=u;}}
    for(std::uint32_t v=0;v<4;++v){   // x *= [740C94], y *= [740C98]
        const std::uint32_t a=0x744990u+v*0x34u;
        g.w(a)=ub(driving::x87_float(X(fl(g.w(a)))*X(in.screen_740c94)));
        g.w(a+4u)=ub(driving::x87_float(X(fl(g.w(a+4u)))*X(in.screen_740c98)));
    }
}
void glare_release_414df0(PcFlushContext& c,const PcGlareInputs& in){
    glare_release_targets_414c80(c,in);
    if(c.g.arcade_glow_shader){c.device.release(c.g.arcade_glow_shader);c.g.arcade_glow_shader=0;}
    for(std::uint32_t a:{0x8a8c70u,0x8a8c64u,0x8a8c0cu,0x8a8c60u})release_word(c,a);
}
void glare_capture_414e50(PcFlushContext& c,const PcGlareInputs& in){
    OR2_PERF_ZONE("bloom capture");
    static const bool debug=std::getenv("OR2_GLARE_DEBUG")!=nullptr;
    if(debug){static std::uint32_t n=0;if(n++<100u)std::fprintf(stderr,"[glare] switch=%u event=%u passes=%u targets=%x/%x shaders=%x/%x/%x\n",
        in.glare_95af09,in.event_flags_79fcd5,c.g.w(0x8a8c40),c.g.w(0x8a8c14),c.g.w(0x8a8c68),c.g.w(0x8a8c70),c.g.w(0x8a8c64),c.g.w(0x8a8c0c));}
    if constexpr(render::typed::native_renderer_required)typed_glow::state().captured=false;
    if(!glare_active(c,in))return;
    auto& g=c.g;auto& d=c.device;
    if(const auto ts=typed_glow::session();ts.active){
        // The targets glare_create_targets_414c00 makes (sky_glow: the console's, with sky_reduce_half), resolved from the
        // back buffer in one linear step or two (the compatibility path's choice; ResolveDesc::intermediate for two).
        const bool glow=enhancements::sky_glow_on();
        const auto target=glow?enhancements::sky_glow_target():enhancements::SkyGlowTarget{0x280u,0x1e0u};
        const auto quality=enhancements::glow_quality();
        const bool single=!glow||quality==enhancements::GlowQuality::Low||quality==enhancements::GlowQuality::Medium;
        const auto reduce=glow&&!single?enhancements::sky_glow_reduce(target):enhancements::SkyGlowTarget{0u,0u};
        auto& s=*ts.state;
        s.captured=false;
        if(typed_glow::targets(s,*ts.resources,target.width,target.height,reduce.width,reduce.height)){
            namespace t=render::typed;
            t::ResolveDesc r;
            r.source.target=ts.resources->back_buffer();
            r.destination.target=s.capture;
            r.filter=t::Filter::Linear;
            const bool cabinet=cabinet_glow();
            if(cabinet){
                const auto uv=ArcadeGlowReduce;
                r.source_region={uv.x,uv.y,uv.width,uv.height};
                if(!single)r.destination.target=s.reduce;
            }else if(!single)r.intermediate.target=s.reduce;
            auto result=ts.frame->resolve(r);
            if(result&&cabinet&&!single){
                r={};
                r.source.target=s.reduce;
                r.destination.target=s.capture;
                r.filter=t::Filter::Linear;
                result=ts.frame->resolve(r);
            }
            if(result){
                s.captured=true;
                s.glow=-1;
                if(OR2_ENV_ON("OR2_TYPED_GLOW_CAPTURE_LOG")){
                    static bool reported=false;
                    if(!reported){
                        reported=true;
                        std::fprintf(stderr,"[typed glow capture] edition=%s quality=%u target=%ux%u legacy=%u shaders=%u\n",
                            cabinet?"arcade":"pc",unsigned(quality),target.width,target.height,
                            unsigned(c.g.w(0x8a8c14)!=0u),unsigned(c.g.w(0x8a8c70)!=0u));
                    }
                }
                return;
            }
            typed_glow::refused("capture",result);
        }
    }
    if constexpr(render::typed::native_renderer_required)return;
    if(in.glare_95af09&&typed_glow::requested()&&(!g.w(0x8a8c14)||!g.w(0x8a8c70))){
        ensure_compatibility_targets(c);
        ensure_compatibility_shaders(c);
    }
    const std::uint32_t surface=d.get_surface_level(g.w(0x8a8c14),0);
    const std::uint32_t back=d.get_back_buffer();
    const auto* reduce=g.sky_reduce_half?reduce_size(g.sky_reduce_half):nullptr;
    const auto quality=enhancements::glow_quality();
    const bool single_reduce=quality==enhancements::GlowQuality::Low||quality==enhancements::GlowQuality::Medium;
    if(cabinet_glow()&&!single_reduce&&g.sky_reduce_half){
        // Supersample the cabinet's same source region in two steps, retaining
        // its material profile and normalized blur footprint at every quality.
        const auto half=d.get_surface_level(g.sky_reduce_half,0);
        d.stretch_rect(back,nullptr,half,nullptr,ArcadeGlowFilter);
        d.stretch_rect(half,nullptr,surface,nullptr,2);
        if(half)d.release(half);
    }else if(cabinet_glow())d.stretch_rect(back,nullptr,surface,nullptr,ArcadeGlowFilter);
    else if(enhancements::sky_glow_on()&&single_reduce)d.stretch_rect(back,nullptr,surface,nullptr,2);
    else if(reduce&&!g_bench_legacy&&g_glow_one_pass_allowed&&d.stretch_twice_supported()){   // Port: sky_glow, both steps in one pass (glow_capture.hpp)
        d.stretch_rect_twice(back,reduce->width,reduce->height,surface);
    }else if(g.sky_reduce_half){   // Port: sky_glow, two steps (sky_glow_reduce)
        const std::uint32_t half=d.get_surface_level(g.sky_reduce_half,0);
        d.stretch_rect(back,nullptr,half,nullptr,2);d.stretch_rect(half,nullptr,surface,nullptr,2);
        if(half)d.release(half);
    }else
    d.stretch_rect(back,nullptr,surface,nullptr,2);
    if(back)d.release(back);
    if(surface)d.release(surface);
    g.w(0x8a8c08)=g.w(0x8a8c14);
}
void glare_render_414f00(PcFlushContext& c,const PcGlareInputs& in,std::uint32_t layer_7d25f0){
    if(!glare_active(c,in))return;
    if constexpr(render::typed::native_renderer_required){
        if(!typed_glow::captured_session().active)return;
    }
    auto& d=c.device;
    SavedStates41b5c0 saved;save_41b5c0(c,saved);
    ss_save_406930(c,0,5,2);ss_save_406930(c,0,6,2);ss_save_406930(c,0,7,0);ss_save_406930(c,0,1,3);ss_save_406930(c,0,2,3);
    tss_save_4068d0(c,0,0xb,0);tss_save_4068d0(c,0,0x18,0);tss_save_4068d0(c,0,1,4);tss_save_4068d0(c,0,2,0);
    tss_save_4068d0(c,0,3,2);tss_save_4068d0(c,0,4,1);
    rs_set(c,0x1b,1);
    if(pc_get_render_state(d,0x0f))pc_set_render_state(d,0x0f,0);
    rs_set(c,0xab,1);rs_set(c,0x13,2);rs_set(c,0x14,2);
    if(pc_get_render_state(d,0x07))pc_set_render_state(d,0x07,0);
    if(pc_get_render_state(d,0x0e))pc_set_render_state(d,0x0e,0);
    rs_set(c,0x16,1);rs_set(c,0xa8,0xf);
    if(pc_get_render_state(d,0x89))pc_set_render_state(d,0x89,0);
    if(pc_get_render_state(d,0x1c))pc_set_render_state(d,0x1c,0);
    static const bool debug=std::getenv("OR2_GLARE_DEBUG")!=nullptr;
    const std::uint64_t before=debug?d.debug_colour_sum():0;
    const std::size_t s0=d.debug_shaded();
    bright_pass_4152e0(c);
    const std::size_t s1=d.debug_shaded();
    blur_415630(c,in.width_740c8c);
    const std::size_t s2=d.debug_shaded();
    composite_415ed0(c);
    if(debug)std::fprintf(stderr,"[glare] render sum %llu -> %llu shaded %zu/%zu/%zu blend %u/%u\n",(unsigned long long)before,(unsigned long long)d.debug_colour_sum(),
        s1-s0,s2-s1,d.debug_shaded()-s2,c.g.w(0x8a8c54),c.g.w(0x8a8c58));
    for(std::uint32_t s=0;s<4;++s)pc_set_texture(d,s,0);
    pc_set_effect_pixel_shader(d,0);
    rs_set(c,0x1b,1);rs_set(c,0x89,1);
    for(std::uint32_t t:{0xbu,0x18u,1u,2u,3u,4u})tss_restore_406990(c,0,t);
    for(std::uint32_t t:{5u,6u,7u,1u,2u})ss_restore_406a00(c,0,t);
    restore_41b7a0(c,saved);
    render_reset_states_408880(c,layer_7d25f0);
}
}
