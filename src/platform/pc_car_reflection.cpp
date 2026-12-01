#include "platform/pc_render_viewport.hpp"
#include "platform/pc_car_reflection.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/camera_znear.hpp"
#include "driving/pc_camera.hpp"
#include "driving/pc_d3dx.hpp"
#include "driving/pc_x87.hpp"
#include "system/dev_hooks.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include "driving/service_hole.hpp"
#include "platform/render_worker.hpp"
#include "system/perf.hpp"
#include "system/port_fault.hpp"
#include "platform/performance_trials.hpp"
#include "platform/pc_scene_renderer.hpp"
#include "render/native_material_source.hpp"
#include "render/typed_backend.hpp"
#include "render/typed_policy.hpp"
namespace outrun::platform {
struct PcTypedReflectionCube {
    render::typed::Resources* resources{};
    render::typed::TargetHandle target;
    render::typed::TextureHandle sampled;
    std::uint32_t token{};
    std::uint32_t edge{};
    bool published{};
    ~PcTypedReflectionCube(){
        if(render::typed::backend().resources.load(std::memory_order_acquire)!=resources)return;
        try{
            if(token)render::typed::backend().texture_tokens.release(token);
            if(sampled.valid())resources->release(sampled);
            if(target.valid())resources->release(target);
        }catch(...){OR2_PORT_FAULT();}
    }
};
namespace {
using driving::Bytes;
using driving::CourseProbe;
using driving::PcMatrixStack;
using X=driving::X87;
using M=std::array<float,16>;
float fb(std::uint32_t u){float f;std::memcpy(&f,&u,4);return f;}
// EXE .rdata 6222F0..622344 (413B30 sources).
constexpr std::uint32_t Const6222f0[22]{0x3fe66666u,0u,0x3c23d70au,0x40c00000u,0x40c00000u,0u,0xbf800000u,0x40400000u,
    0x40800000u,0u,0xbeb33333u,0x40e00000u,0x3f4ccccdu,0u,0x3e99999au,0x3fc00000u,
    0x3dcccccdu,0x3dcccccdu,0x3f266666u,0x3e800000u,0x3f800000u,0x3f800000u};
M current(const PcMatrixStack& s){M m{};const auto b=s.current();for(unsigned k=0;k<16;++k)m[k]=b.f32(k*4);return m;}
void put_current(PcMatrixStack& s,const M& m){auto b=s.current();for(unsigned k=0;k<16;++k)b.putf(k*4,m[k]);}
// D3DXMatrixTranslation (bit moves into an identity) then current = T * current (439394).
void translate_left(PcMatrixStack& s,float x,float y,float z){
    std::array<float,16> t{1,0,0,0, 0,1,0,0, 0,0,1,0, x,y,z,1};
    driving::pc_matrix_multiply_current(s,Bytes(t.data(),64));
}
void scale_left(PcMatrixStack& s,float k){
    std::array<float,16> t{};driving::pc_d3dx_matrix_scaling(Bytes(t.data(),64),k,k,k);
    driving::pc_matrix_multiply_current(s,Bytes(t.data(),64));
}
// Inline pop (dec [89B568]; js; ptr -= 0x40): true when the pointer moved.
bool pop_moved(PcMatrixStack& s){const auto before=s.current_offset;driving::pc_matrix_pop(s);return s.current_offset!=before;}
// 404310 into the current matrix; the frustum globals 95BF40/95BF58 and the culling copy.
void perspective(PcFlushContext& c,PcMatrixStack& s,PcRenderView& view,float fov,float aspect,float zn,float zf,float sx,float sy){
    driving::PcCameraDevice d;
    driving::camera_perspective_404310(s,fov,aspect,zn,zf,sx,sy,d);
    for(unsigned k=0;k<6;++k)c.g.putf(0x95bf40u+k*4,d.frustum_95bf40[k]);
    for(unsigned p=0;p<4;++p)for(unsigned k=0;k<4;++k)c.g.putf(0x95bf58u+p*16+k*4,d.planes_95bf58[p][k]);
    view.frustum_95bf40=d.frustum_95bf40;view.planes_95bf58=d.planes_95bf58;
}
// 410FF0 on 95D860 (as 410F90 slot 0) and the culling copy of the view.
void set_view(PcFlushContext& c,PcRenderView& view,const M& m){
    render_set_matrix_410f90(c,m,0);
    std::memcpy(view.view_95d860.data(),m.data(),64);
}
}

// ---- The reflection while the render worker runs (no waits) ----
// Port: the cube faces the car body barely shows from the race cameras are redrawn every 4th cycle
// only: -Y (the road under the car) and -Z. Left black on purpose, they changed ~260 and ~820 pixels
// of a 1920x1080 frame on average against ~2 200..20 700 for the others (C2C, Windows, 2026-11-20);
// stale by a few frames they are not seen. The other faces keep their cadence; the cube is fully
// drawn first. Development A/B: OR2_REFLECTION_ALL_FACES=1.
unsigned g_reflection_cycles=0;
bool reflection_face_skipped(std::uint32_t face){
    if constexpr(DevSwitches){static const bool all=std::getenv("OR2_REFLECTION_ALL_FACES")!=nullptr;if(all)return false;}
    return (face==3u||face==5u)&&g_reflection_cycles>0u&&(g_reflection_cycles%4u)!=0u;
}
namespace worker_reflection {
constexpr std::uint32_t Base=0x8a89f0u,End=0x8a8c00u;
struct Shadow { bool valid=false; std::array<std::uint32_t,(End-Base)/4> w{}; M last_view{}; };
Shadow& shadow(){static Shadow s;return s;}
struct RG {
    PcFlushContext& c;Shadow& sh;
    explicit RG(PcFlushContext& cc):c(cc),sh(shadow()){
        if(!sh.valid){for(std::uint32_t a=Base;a<End;a+=4)sh.w[(a-Base)/4]=c.g.w(a);sh.valid=true;}   // one wait, after 413B30 / 413F50
    }
    std::uint32_t w(std::uint32_t a)const{return sh.w[(a-Base)/4];}
    float f(std::uint32_t a)const{float v;std::memcpy(&v,&sh.w[(a-Base)/4],4);return v;}
    void set(std::uint32_t a,std::uint32_t v){sh.w[(a-Base)/4]=v;PcRenderGlobals* g=&c.g;render_worker_submit([g,a,v]{g->w(a)=v;});}
    void setf(std::uint32_t a,float v){std::uint32_t u;std::memcpy(&u,&v,4);set(a,u);}
    M face(std::uint32_t k)const{M m;std::memcpy(m.data(),&sh.w[(0x8a8a50u+k*0x40u-Base)/4],64);return m;}
};
// Typed reflection (OR2_TYPED_REFLECTION=1, development): the cube [8A89F4] and its depth surface [8A8A00] imported
// once as a typed target (the device's own images, leased: stage 1 of the cube's migration), and every face's scene
// given that target's face as the native model route's destination (PcFlushContext::typed_destination). A queue the
// model route refuses replays into the same image, so a face is never partly missing; the car and the water keep
// sampling the one cube.
namespace typed_reflection {
namespace t=render::typed;
bool requested(){static const bool on=render::typed::family_requested("OR2_TYPED_REFLECTION");return on;}
bool owned_requested(){return requested()&&(t::native_renderer_required||OR2_ENV_ON("OR2_TYPED_REFLECTION_OWNED"));}
bool allocate_owned(PcFlushContext& c,std::uint32_t edge){
    if(!owned_requested()||render_worker_running())return false;
    auto& backend=t::backend();
    auto* resources=backend.resources.load(std::memory_order_acquire);
    if(!resources||!backend.frame.load(std::memory_order_acquire))return false;
    if constexpr(!t::native_renderer_required)
        if(!backend.reflection_export.retain)return false;
    try{
        auto candidate=std::make_shared<PcTypedReflectionCube>();
        candidate->resources=resources;
        candidate->edge=edge;
        t::TargetDesc desc;
        desc.width=desc.height=edge;
        desc.faces=6u;
        candidate->target=resources->create_target(desc);
        if(!candidate->target.valid())return false;
        candidate->sampled=resources->target_texture(candidate->target);
        if(!candidate->sampled.valid())return false;
        if constexpr(t::native_renderer_required){
            const auto view=resources->retain_sampled_texture(candidate->sampled);
            candidate->token=backend.texture_tokens.publish(*resources,{view,edge,edge,1u,6u});
            if(!candidate->token)return false;
            c.g.w(0x8a89f4)=candidate->token;
            c.g.w(0x8a8a00)=0;
        }else{
            const auto& export_target=backend.reflection_export;
            const auto aliases=export_target.retain(export_target.owner,candidate->target);
            if(!aliases){
                if(aliases.cube)c.device.release(aliases.cube);
                if(aliases.depth)c.device.release(aliases.depth);
                return false;
            }
            c.g.w(0x8a89f4)=aliases.cube;
            c.g.w(0x8a8a00)=aliases.depth;
        }
        c.owned_reflection=std::move(candidate);
        std::fprintf(stderr,"[typed reflection] native-owned cube %ux%u\n",edge,edge);
        return true;
    }catch(const std::exception& error){
        std::fprintf(stderr,"[typed reflection] native allocation refused: %s\n",error.what());
        return false;
    }
}
struct State { t::Resources* resources{};std::uint32_t cube{},depth{};t::TargetHandle target;std::uint32_t edge{}; };
State& state(){static State s;return s;}
// The import of this cube and depth for the published backend; null when unavailable (reported once per pair).
const State* target(std::uint32_t cube,std::uint32_t depth){
    if(!requested())return nullptr;
    // Each reason the faces keep the device route, reported once (a development switch asked for the typed route).
    auto unavailable=[](unsigned reason,const char* why)->const State*{
        static unsigned reported=0u;
        if(!(reported>>reason&1u)){reported|=1u<<reason;std::fprintf(stderr,"[typed reflection] unavailable: %s\n",why);}
        return nullptr;};
    if(!cube||!depth)return unavailable(0u,"no cube or depth surface");
    auto& b=t::backend();
    auto* resources=b.resources.load(std::memory_order_acquire);
    if(!resources||!b.frame.load(std::memory_order_acquire))return unavailable(1u,"no typed backend published");
    if(!b.target_import.retain)return unavailable(2u,"the backend has no target import");
    auto& s=state();
    if(s.resources!=resources||s.cube!=cube||s.depth!=depth){
        if(s.resources==resources&&s.target.valid())resources->release(s.target);
        s={};s.resources=resources;s.cube=cube;s.depth=depth;
        const auto imported=b.target_import.retain(b.target_import.owner,cube,depth);
        if(imported.handle.valid()&&imported.faces==6u&&imported.width){s.target=imported.handle;s.edge=imported.width;
            std::fprintf(stderr,"[typed reflection] cube %08x (%u x %u) / depth %08x imported\n",cube,s.edge,s.edge,depth);}
        else{
            if(imported.handle.valid())resources->release(imported.handle);
            std::fprintf(stderr,"[typed reflection] cube %08x / depth %08x not imported: faces keep the device route\n",cube,depth);
        }
    }
    return s.target.valid()?&s:nullptr;
}
// 413F50 (before the device releases them) and a withdrawn backend: the typed view goes first.
void release(){
    auto& s=state();
    if(s.target.valid())if(auto* r=t::backend().resources.load(std::memory_order_acquire);r&&r==s.resources)r->release(s.target);
    s={};
}
// 414050's clear of a typed face (colour 808080 with alpha [8A8BD8] * 255, z 1, stencil 0) as a typed pass that only
// clears; false: no typed face, or the pass was refused (reported once), and the device clears as before.
void set_clear(t::PassDesc& pass,std::uint32_t alpha){
    pass.clear_colour=pass.clear_depth=pass.clear_stencil=true;
    pass.colour_value={128.f/255.f,128.f/255.f,128.f/255.f,float(alpha&255u)/255.f};
    pass.depth_value=1.f;
    pass.stencil_value=0u;
}
bool submit_clear(const t::PassDesc& pass){
    auto* frame=t::backend().frame.load(std::memory_order_acquire);
    if(!frame)return false;
    auto result=frame->begin_pass(pass,{});
    if(result)result=frame->end_pass();
    if(result)return true;
    static bool reported=false;
    if(!reported){reported=true;std::fprintf(stderr,"[typed reflection] face clear refused (status %u)\n",unsigned(result.status));}
    return false;
}
bool clear(PcFlushContext& c,std::uint32_t alpha){
    if(!c.typed_destination)return false;
    auto pass=*c.typed_destination;
    set_clear(pass,alpha);
    return submit_clear(pass);
}
// Save the original device targets only if a face needs the compatibility device.
struct CompatibilityTargets {
    PcFlushContext& c;
    PcCarReflectionStats& stats;
    std::uint32_t cube;
    std::uint8_t flags;
    bool saved{};

    void save(){
        if(saved)return;
        c.g.w(0x8a89f8)=c.device.get_render_target(0);
        c.g.w(0x8a89fc)=c.device.get_depth_stencil_surface();
        c.g.w(0x8a89f0)|=2u;
        saved=true;
    }
    void bind(std::uint32_t face){
        save();
        const auto surface=c.device.get_cube_map_surface(cube,face,0);
        c.device.set_depth_stencil_surface(c.g.w(0x8a8a00));
        c.device.set_render_target(0,surface);
        if(surface)c.device.release(surface);
        ++stats.compatibility_target_binds;
    }
    void restore(){
        if(!saved)return;
        car_reflection_restore_413fc0(c,flags);
        saved=false;
    }
    ~CompatibilityTargets(){restore();}
};
// Scene construction uses the native destination even before any compatibility draw binds it.
struct FaceScope {
    PcFlushContext& c;
    const t::PassDesc* saved;
    PcFlushContext::PendingTargetClear* saved_clear;
    PcFlushContext::CompatibilityDestination saved_compatibility;
    bool* saved_failure;
    CompatibilityTargets& compatibility;
    t::PassDesc pass;
    PcFlushContext::PendingTargetClear pending_clear{pass};
    std::uint32_t face;
    bool bound;
    bool failed{};

    FaceScope(CompatibilityTargets& targets,std::uint32_t index,bool deferred,bool fold)
        :c(targets.c),saved(c.typed_destination),saved_clear(c.typed_pending_clear),
         saved_compatibility(c.compatibility_destination),saved_failure(c.typed_destination_failed),
         compatibility(targets),face(index),bound(!deferred){
        if(render_worker_running())return;
        const auto* owned=c.owned_reflection.get();
        const auto* imported=owned?nullptr:target(c.g.w(0x8a89f4),c.g.w(0x8a8a00));
        if(!owned&&!imported)return;
        const auto dest=owned?owned->target:imported->target;
        const auto edge=owned?owned->edge:imported->edge;
        pass.colour={dest,0u,face};pass.depth={dest,0u,0u};
        pass.viewport={0u,0u,edge,edge};pass.depth_min=0.f;pass.depth_max=1.f;
        c.typed_destination=&pass;
        if constexpr(t::native_renderer_required)c.typed_destination_failed=&failed;
        const bool fold_clear=owned&&fold;
        c.typed_pending_clear=fold_clear?&pending_clear:nullptr;
        if constexpr(!t::native_renderer_required){
            if(deferred||fold_clear)c.compatibility_destination={this,[](void* owner){
                auto& scope=*static_cast<FaceScope*>(owner);
                scope.flush_pending_clear();
                scope.bind_compatibility();
            }};
        }
    }
    void bind_compatibility(){
        if(bound)return;
        compatibility.bind(face);
        bound=true;
    }
    bool flush_pending_clear(){
        if(!pass.clear_colour)return true;
        if(!submit_clear(pass)){
            if constexpr(t::native_renderer_required)return false;
            bind_compatibility();
            const auto alpha=std::uint32_t(pass.colour_value[3]*255.f+.5f);
            c.device.clear(7,(alpha<<24)|0x808080u,1.f,0);
        }
        pending_clear.consume();
        return true;
    }
    bool finish(){
        if(pending_clear.merged_with_draw)++compatibility.stats.model_pass_clears;
        return flush_pending_clear()&&!failed;
    }
    ~FaceScope(){
        c.compatibility_destination=saved_compatibility;
        c.typed_pending_clear=saved_clear;
        c.typed_destination=saved;
        c.typed_destination_failed=saved_failure;
    }
    FaceScope(const FaceScope&)=delete;FaceScope& operator=(const FaceScope&)=delete;
};
}
// The worker's view slots 95D860 + slot*0x40 as the main thread last set them (render_worker.hpp).
M view_slot(PcFlushContext& c,std::uint32_t slot){
    auto& mirror=render_worker_view_mirror();
    if(!mirror.valid){std::memcpy(mirror.words.data(),c.g.transform().slot[0],0x240);mirror.valid=true;}
    M m;std::memcpy(m.data(),&mirror.words[slot*16u],64);return m;
}
void put_view_slot(PcFlushContext& c,std::uint32_t a,const M& m){   // put_matrix of a slot: the mirror, then the worker
    auto& mirror=render_worker_view_mirror();std::memcpy(&mirror.words[(a-0x95d860u)/4u],m.data(),64);
    PcRenderGlobals* g=&c.g;render_worker_submit([g,a,m]{g->put_matrix(a,m);});
}
void push_slot_409ea0(PcMatrixStack& s,PcFlushContext& c,std::uint32_t slot){
    const auto before=s.current_offset;
    driving::pc_matrix_push(s);
    if(s.current_offset==before)return;
    const auto m=view_slot(c,slot);
    auto below=s.storage.sub(std::size_t(before),64);
    for(unsigned k=0;k<16;++k)below.putf(k*4,m[k]);
}
void perspective(PcFlushContext& c,PcMatrixStack& s,PcRenderView& view,float fov,float aspect,float zn,float zf,float sx,float sy){
    driving::PcCameraDevice d;
    driving::camera_perspective_404310(s,fov,aspect,zn,zf,sx,sy,d);
    struct F { std::array<float,6> frustum; std::array<float,16> planes; } f;
    for(unsigned k=0;k<6;++k)f.frustum[k]=d.frustum_95bf40[k];
    for(unsigned p=0;p<4;++p)for(unsigned k=0;k<4;++k)f.planes[p*4+k]=d.planes_95bf58[p][k];
    PcRenderGlobals* g=&c.g;
    render_worker_submit([g,f]{for(unsigned k=0;k<6;++k)g->putf(0x95bf40u+k*4,f.frustum[k]);
        for(unsigned k=0;k<16;++k)g->putf(0x95bf58u+k*4,f.planes[k]);});
    view.frustum_95bf40=d.frustum_95bf40;view.planes_95bf58=d.planes_95bf58;
}
void set_view(PcFlushContext& c,PcRenderView& view,const M& m){
    render_set_matrix_410f90(c,m,0);   // the mirror and a worker command
    std::memcpy(view.view_95d860.data(),m.data(),64);
    shadow().last_view=m;
}
void scene_414050(PcFlushContext& c,RG& rg,PcMatrixStack& s,const PcCarReflectionInputs& in,
                  const PcCarReflectionServices& sv,PcCarReflectionStats& st){
    auto& d=c.device;
    driving::pc_matrix_push(s);
    const std::uint32_t alpha=std::uint32_t(driving::x87_ftol32(X(rg.f(0x8a8bd8))*X(255.f)));   // 582194
    d.clear(7,(alpha<<24)|0x808080u,1.f,0);
    std::array<std::uint8_t,0xa0> light{};
    in.light_899c38.check(0,0xa0);for(unsigned k=0;k<0xa0;++k)light[k]=in.light_899c38.u8(k);
    Bytes l(light.data(),light.size());
    for(unsigned o:{0x08u,0x0cu,0x10u,0x6cu,0x70u,0x74u,0x78u,0x7cu,0x80u})l.putf(o,float(X(rg.f(0x8a8bd4))*l.f32(o)));
    render_lights_reset_410740(c);
    render_light_add_4107a0(c,Bytes(light.data(),0x94));
    {PcRenderGlobals* g=&c.g;render_worker_submit([g]{
        g->w(0x897d30)=1;g->w(0x897d40)=1;g->w(0x897d44)=7;g->w(0x897d34)=0;g->w(0x897d38)=0;g->w(0x897d3c)=0x80;
        g->w(0x897d48)=1;g->w(0x897d58)=0;g->w(0x897d5c)=7;g->w(0x897d4c)=1;g->w(0x897d50)=0;g->w(0x897d54)=8;});}
    if(!sv.env_model_44cd30)throw std::runtime_error("414050: no 44CD30 service");
    sv.env_model_44cd30();
    if(sv.flush_alpha_405830)sv.flush_alpha_405830();else outrun::driving::service_hole("car_reflection_scene_414050","sv.flush_alpha_405830");
    render_light_add_4107a0(c,in.light_899c38.sub(0,0x94));
    render_pass_defaults_404540(c.g,in.layer_7d25f0);
    {const std::array<float,4> c10{rg.f(0x8a8bdc),rg.f(0x8a8bdc),rg.f(0x8a8bdc),rg.f(0x8a8be0)};d.set_vertex_shader_constant_f(10,c10.data(),1);}
    if(!sv.env_sky_451c20)throw std::runtime_error("414050: no 451C20 service");
    sv.env_sky_451c20();
    if(in.scn_efc.size()==0){++st.skipped_closed_scn_efc;}
    else if(in.scn_efc.u8(0)&2u){
        const auto before=s.current_offset;driving::pc_matrix_push(s);
        if(s.current_offset!=before){
            // 95DBA0: 410FF0's inverse of the face view (set_view above); the globals' value when it has none.
            M inv{};if(!driving::render_math::matrix_inverse(inv,shadow().last_view))inv=render_inverse_view_95dba0(c);
            put_current(s,inv);
        }
        driving::pc_matrix_unit_rotation(s);
        car_reflection_align_40a6d0(s,{l.f32(0x44),l.f32(0x48),l.f32(0x4c)},{0.f,0.f,1.f});
        translate_left(s,0.f,0.f,-rg.f(0x8a8bec));
        scale_left(s,rg.f(0x8a8bf0));
        if(!sv.draw_4056d0)throw std::runtime_error("414050: no 4056D0 service");
        sv.draw_4056d0(0x57000fu,in.scn_efc.u32(0x9c),0u,0xffffffffu);
        driving::pc_matrix_pop(s);
    }
    driving::pc_matrix_pop(s);
}
void frame_414340(PcFlushContext& c,PcMatrixStack& s,PcRenderView& view,
                  const PcCarReflectionInputs& in,const PcCarReflectionServices& sv,PcCarReflectionStats& st){
    RG rg(c);auto* dev=&c.device;PcRenderGlobals* g=&c.g;
    ++st.frames;
    const std::uint32_t cube=rg.w(0x8a89f4);
    push_slot_409ea0(s,c,1);
    push_slot_409ea0(s,c,0);
    driving::pc_matrix_push(s);
    driving::pc_matrix_load(s,in.car.sub(0xb0,64));
    const auto eye=driving::pc_d3dx_vec3_transform_coord({rg.f(0x8a8a44),rg.f(0x8a8a48),rg.f(0x8a8a4c)},current(s));
    perspective(c,s,view,fb(0x3fc90fdbu),1.f,fb(0x3dcccccdu),2000.f,0.f,0.f);
    put_view_slot(c,0x95d8a0u,current(s));
    if((in.player_flags_79fb50&3u)==2u){   // the back buffer targets saved (8A89F8 / 8A89FC: worker words)
        render_worker_submit([g,dev]{g->w(0x8a89f8)=dev->get_render_target(0);g->w(0x8a89fc)=dev->get_depth_stencil_surface();g->w(0x8a89f0)|=2u;});
        rg.sh.w[(0x8a89f0u-worker_reflection::Base)/4]|=2u;
    }
    std::uint32_t count;
    if((in.car.u32(4)&0xc000u)==0x8000u)count=3;
    else count=rg.f(0x8a8bf8)<fb(0x3fb33333u)?3u:2u;
    count=enhancements::tweak_reflection_faces(count);
    count=c.g.reflection_schedule.count(cube,count,g_reflection_face_budget);
    std::uint32_t face=rg.w(0x8a8bd0);
    for(std::uint32_t n=count;n;--n){
        if(reflection_face_skipped(face)){   // Port: a face the body barely shows, on a cycle it is not redrawn
            if(++face==6u){face=0;++g_reflection_cycles;rg.set(0x8a8bf8,rg.w(0x8a8bf4));rg.set(0x8a8bf4,0);}
            continue;
        }
        put_current(s,rg.face(face));
        translate_left(s,-eye[0],-eye[1],-eye[2]);
        set_view(c,view,current(s));
        driving::pc_matrix_identity(s);
        render_set_matrix_410f90(c,current(s),6);
        if((in.player_flags_79fb50&3u)==2u){
            const std::uint32_t f=face;
            render_worker_submit([g,dev,cube,f]{
                const std::uint32_t surface=dev->get_cube_map_surface(cube,f,0);
                dev->set_depth_stencil_surface(g->w(0x8a8a00));
                dev->set_render_target(0,surface);
                if(surface)dev->release(surface);});
            ++st.compatibility_target_binds;
        }
        const float t0=sv.elapsed_449df0?sv.elapsed_449df0():(outrun::driving::service_hole("car_reflection_frame_414340","sv.elapsed_449df0"),0.f);
        scene_414050(c,rg,s,in,sv,st);
        const float t1=sv.elapsed_449df0?sv.elapsed_449df0():(outrun::driving::service_hole("car_reflection_frame_414340","sv.elapsed_449df0"),0.f);
        ++face;++st.faces;
        c.g.reflection_schedule.rendered(face-1u);
        rg.setf(0x8a8bf4,float((X(t1)-X(t0))+X(rg.f(0x8a8bf4))));
        if(face==6u){face=0;++g_reflection_cycles;rg.set(0x8a8bf8,rg.w(0x8a8bf4));rg.set(0x8a8bf4,0);}
    }
    rg.set(0x8a8bd0,face);
    if((in.player_flags_79fb50&3u)==2u){   // 413FC0 on the worker
        render_worker_submit([g,dev]{
            dev->set_depth_stencil_surface(g->w(0x8a89fc));
            dev->set_render_target(0,g->w(0x8a89f8));
            if(g->w(0x8a89f8)){dev->release(g->w(0x8a89f8));g->w(0x8a89f8)=0;}
            if(g->w(0x8a89fc)){dev->release(g->w(0x8a89fc));g->w(0x8a89fc)=0;}
            g->w(0x8a89f0)&=~2u;});
        rg.sh.w[(0x8a89f0u-worker_reflection::Base)/4]&=~2u;
    }
    const auto cam=in.camera;
    perspective(c,s,view,cam.f32(0xa0),cam.f32(0xb8),cam.f32(0xbc),cam.f32(0xc0),cam.f32(0xc4),cam.f32(0xc8));
    put_view_slot(c,0x95d8a0u,current(s));
    driving::pc_matrix_pop(s);
    if(pop_moved(s)){
        set_view(c,view,current(s));
        const auto above=s.storage.sub(std::size_t(s.current_offset+64),64);
        for(unsigned k=0;k<64;k+=4)s.current().put32(k,above.u32(k));
    }
    if(pop_moved(s)){
        put_view_slot(c,0x95d8a0u,current(s));
        const auto above=s.storage.sub(std::size_t(s.current_offset+64),64);
        for(unsigned k=0;k<64;k+=4)s.current().put32(k,above.u32(k));
    }
    if(enhancements::g_camera_znear.enabled)set_view(c,view,view_slot(c,0));   // Port: z_precision_fix (below)
}
}
void matrix_push_slot_409ea0(PcMatrixStack& s,PcRenderGlobals& g,std::uint32_t slot){
    const auto before=s.current_offset;
    driving::pc_matrix_push(s);
    if(s.current_offset==before)return;                 // depth >= capacity: no copy, no move
    const auto m=g.matrix(0x95d860u+slot*0x40u);
    auto below=s.storage.sub(std::size_t(before),64);
    for(unsigned k=0;k<16;++k)below.putf(k*4,m[k]);
}
void car_reflection_init_413b30(PcFlushContext& c,PcMatrixStack& s){
    render_worker_fence();
    c.g.reflection_schedule.reset();
    auto& g=c.g;auto& d=c.device;
    for(std::uint32_t a:{0x8a89f0u,0x8a89f4u,0x8a89f8u,0x8a89fcu,0x8a8a00u})g.w(a)=0;
    g.w(0x8a8bd0)=1;g.w(0x8a8bf8)=0;g.w(0x8a8bf4)=0;
    const std::uint32_t edge=enhancements::tweak_reflection_size();    // Port: reflection_resolution (0x80)
    if(!worker_reflection::typed_reflection::allocate_owned(c,edge)){
        if constexpr(render::typed::native_renderer_required){
            std::fprintf(stderr,"[native reflection] could not allocate the cube and depth target\n");
        }else{
            g.w(0x8a89f4)=d.create_cube_texture(edge,1,1,0x15,0);          // D3DUSAGE_RENDERTARGET, A8R8G8B8, D3DPOOL_DEFAULT
            g.w(0x8a8a00)=d.create_depth_stencil_surface(edge,edge,0x4b,0,0,0); // D24S8
        }
    }
    for(unsigned k=0;k<16;++k)g.w(0x8a8a04u+k*4)=Const6222f0[k];
    if constexpr(!render::typed::native_renderer_required){
        std::array<float,4> c9{};for(unsigned k=0;k<4;++k)c9[k]=g.f(0x8a8a04u+k*4);d.set_vertex_shader_constant_f(9,c9.data(),1);
    }
    for(unsigned k=0;k<6;++k)g.w(0x8a8bd4u+k*4)=Const6222f0[16+k];
    g.w(0x8a8bec)=0x43c80000u;g.w(0x8a8bf0)=0x42b40000u;             // 400, 90
    g.w(0x8a8a44)=0;g.w(0x8a8a48)=0x40000000u;g.w(0x8a8a4c)=0x3fc00000u; // eye offset (0, 2, 1.5)
    auto face=[&](std::uint32_t at,int axis,std::uint32_t angle){
        driving::pc_matrix_identity(s);
        if(axis=='Y')driving::pc_matrix_rotate_y(s,fb(angle));else if(axis=='X')driving::pc_matrix_rotate_x(s,fb(angle));
        g.put_matrix(at,current(s));
    };
    face(0x8a8a50,'Y',0x3fc90fdbu);face(0x8a8a90,'Y',0xbfc90fdbu);
    face(0x8a8ad0,'X',0xbfc90fdbu);face(0x8a8b10,'X',0x3fc90fdbu);
    face(0x8a8b50,0,0);face(0x8a8b90,'Y',0x40490fdbu);
    g.w(0x8a89f0)|=1u;
    worker_reflection::shadow().valid=false;
}
void car_reflection_release_413f50(PcFlushContext& c){
    render_worker_fence();
    worker_reflection::typed_reflection::release();
    c.owned_reflection.reset();
    c.g.reflection_schedule.reset();
    auto& g=c.g;
    if constexpr(!render::typed::native_renderer_required){
        if(g.w(0x8a8a00))c.device.release(g.w(0x8a8a00));
        if(g.w(0x8a89f4))c.device.release(g.w(0x8a89f4));
    }
    for(std::uint32_t a:{0x8a89f0u,0x8a89f4u,0x8a89f8u,0x8a89fcu,0x8a8a00u})g.w(a)=0;
    g.w(0x8a8bd0)=1;g.w(0x8a8bf8)=0;g.w(0x8a8bf4)=0;
    worker_reflection::shadow().valid=false;
}
void car_reflection_publish_owned(PcSceneRenderer& scene){
    auto& c=scene.flush_context();
    const auto& owned=c.owned_reflection;
    if(!owned||!c.g.reflection_schedule.ready())return;
    if(scene.set_typed_reflection_texture(*owned->resources,{owned->sampled,owned->edge,owned->edge,6u},owned)&&!owned->published){
        owned->published=true;
        std::fprintf(stderr,"[typed reflection] published the native cube after six initialized faces\n");
    }
}
void car_reflection_withdraw_owned(PcSceneRenderer& scene){
    if(const auto& owned=scene.flush_context().owned_reflection)
        (void)scene.set_typed_reflection_texture(*owned->resources,{},{});
}
// [8A89F0] for the leaf's tests without a wait (the main-thread copy while the worker runs).
std::uint32_t car_reflection_flags_8a89f0(PcFlushContext& c){
    if(render_worker_running()&&!render_worker_thread()){worker_reflection::RG rg(c);return rg.w(0x8a89f0u);}
    return c.g.w(0x8a89f0u);
}
void car_reflection_restore_413fc0(PcFlushContext& c,std::uint8_t flags){
    if((flags&3u)!=2u)return;
    auto& g=c.g;auto& d=c.device;
    d.set_depth_stencil_surface(g.w(0x8a89fc));
    d.set_render_target(0,g.w(0x8a89f8));
    if(g.w(0x8a89f8)){d.release(g.w(0x8a89f8));g.w(0x8a89f8)=0;}
    if(g.w(0x8a89fc)){d.release(g.w(0x8a89fc));g.w(0x8a89fc)=0;}
    g.w(0x8a89f0)&=~2u;
}
void car_reflection_align_40a6d0(PcMatrixStack& s,const CourseProbe& a,const CourseProbe& b){
    CourseProbe axis{float(X(a.z)*b.y-X(b.z)*a.y),float(X(b.z)*a.x-X(a.z)*b.x),float(X(b.x)*a.y-X(a.x)*b.y)};
    const float dot=float((X(b.x)*a.x+X(b.z)*a.z)+X(b.y)*a.y);
    const X sq=(X(axis.z)*axis.z+X(axis.y)*axis.y)+X(axis.x)*axis.x;
    const X mag=sq.v<0?-sq:sq;                                       // fabs
    const bool below=std::isnan(mag.v)||mag<X(fb(0x34000000u));      // fcomp [6281F0]: C0 (or unordered)
    if(!below){
        const float sn=float(driving::pc_unit_vector_40eeb0(axis));  // 40EEB0: length, axis normalised in place
        render_rotate_axis_40a580(s,axis,sn,dot);
        return;
    }
    if(dot<0.f)render_rotate_axis_40a580(s,{b.y,b.z,b.x},0.f,-1.f); // fcomp [619A34] = 0.0: C0 alone
}
void car_reflection_scene_414050(PcFlushContext& c,PcMatrixStack& s,const PcCarReflectionInputs& in,
                                 const PcCarReflectionServices& sv,PcCarReflectionStats& st){
    auto& g=c.g;auto& d=c.device;
    driving::pc_matrix_push(s);
    const std::uint32_t alpha=std::uint32_t(driving::x87_ftol32(X(g.f(0x8a8bd8))*X(255.f)));   // 582194
    if(c.typed_pending_clear){
        worker_reflection::typed_reflection::set_clear(c.typed_pending_clear->pass,alpha);
    }else if(!worker_reflection::typed_reflection::clear(c,alpha)){
        if constexpr(render::typed::native_renderer_required){driving::pc_matrix_pop(s);return;}
        c.compatibility_destination.ensure();
        d.clear(7,(alpha<<24)|0x808080u,1.f,0);
    }
    std::array<std::uint8_t,0xa0> light{};
    in.light_899c38.check(0,0xa0);for(unsigned k=0;k<0xa0;++k)light[k]=in.light_899c38.u8(k);
    Bytes l(light.data(),light.size());
    for(unsigned o:{0x08u,0x0cu,0x10u,0x6cu,0x70u,0x74u,0x78u,0x7cu,0x80u})l.putf(o,float(X(g.f(0x8a8bd4))*l.f32(o)));
    render_lights_reset_410740(c);
    render_light_add_4107a0(c,Bytes(light.data(),0x94));
    g.w(0x897d30)=1;g.w(0x897d40)=1;g.w(0x897d44)=7;g.w(0x897d34)=0;g.w(0x897d38)=0;g.w(0x897d3c)=0x80;
    g.w(0x897d48)=1;g.w(0x897d58)=0;g.w(0x897d5c)=7;g.w(0x897d4c)=1;g.w(0x897d50)=0;g.w(0x897d54)=8;
    if(!sv.env_model_44cd30)throw std::runtime_error("414050: no 44CD30 service");
    sv.env_model_44cd30();
    if(sv.flush_alpha_405830)sv.flush_alpha_405830();else outrun::driving::service_hole("car_reflection_scene_414050","sv.flush_alpha_405830");
    render_light_add_4107a0(c,in.light_899c38.sub(0,0x94));
    render_pass_defaults_404540(g,in.layer_7d25f0);
    if constexpr(!render::typed::native_renderer_required){
        const std::array<float,4> c10{g.f(0x8a8bdc),g.f(0x8a8bdc),g.f(0x8a8bdc),g.f(0x8a8be0)};d.set_vertex_shader_constant_f(10,c10.data(),1);
    }
    if(!sv.env_sky_451c20)throw std::runtime_error("414050: no 451C20 service");
    sv.env_sky_451c20();
    if(in.scn_efc.size()==0){++st.skipped_closed_scn_efc;}           // PC: [79F5EC] = 0 faults here
    else if(in.scn_efc.u8(0)&2u){
        // Inline push of 95DBA0 (the face's inverse view), its rotation reset to identity.
        const auto before=s.current_offset;driving::pc_matrix_push(s);
        if(s.current_offset!=before)put_current(s,g.matrix(0x95dba0u));
        driving::pc_matrix_unit_rotation(s);
        car_reflection_align_40a6d0(s,{l.f32(0x44),l.f32(0x48),l.f32(0x4c)},{0.f,0.f,1.f});   // 624BEC
        translate_left(s,0.f,0.f,-g.f(0x8a8bec));
        scale_left(s,g.f(0x8a8bf0));
        if(!sv.draw_4056d0)throw std::runtime_error("414050: no 4056D0 service");
        sv.draw_4056d0(0x57000fu,in.scn_efc.u32(0x9c),0u,0xffffffffu);
        driving::pc_matrix_pop(s);
    }
    driving::pc_matrix_pop(s);
}
void car_reflection_frame_414340(PcFlushContext& c,PcMatrixStack& s,PcRenderView& view,
                                 const PcCarReflectionInputs& in,const PcCarReflectionServices& sv,PcCarReflectionStats& st){
    OR2_PERF_ZONE("car reflection frame");
    if((in.player_flags_79fb50&3u)!=2u)return;
    // 414340 skips the cube while the car is in a Coast 2 Coast connector ([7D33D0] and car +5C): the cars kept
    // the last area's reflection, frozen, for the whole corridor. Port (reflection_freeze_fix, FIXES >
    // REFLECTION FREEZE, on by default): the faces keep their cadence there (the environment model stays resident).
    if(in.final_stage_7d33d0!=0u&&in.car.u32(0x5c)!=0u&&!enhancements::tweak_on(enhancements::Tweak::ReflectionFreezeFix))return;
    if constexpr(render::typed::native_renderer_required){
        if(!c.owned_reflection||render_worker_running())return;
    }
    if(render_worker_running()&&!render_worker_thread()){worker_reflection::frame_414340(c,s,view,in,sv,st);return;}
    auto& g=c.g;
    ++st.frames;
    const std::uint32_t cube=g.w(0x8a89f4);
    constexpr bool native_required=render::typed::native_renderer_required;
    const bool deferred=native_required||(c.owned_reflection&&!in.restore_frame_viewport&&!render_worker_running()&&
                        !OR2_ENV_ON("OR2_TYPED_REFLECTION_EAGER_TARGETS"));
    const bool fold_clear=native_required||(c.owned_reflection&&!in.restore_frame_viewport&&
                          !OR2_ENV_ON("OR2_TYPED_REFLECTION_SPLIT_CLEAR"));
    worker_reflection::typed_reflection::CompatibilityTargets compatibility{c,st,cube,in.player_flags_79fb50};
    matrix_push_slot_409ea0(s,g,1);
    matrix_push_slot_409ea0(s,g,0);
    driving::pc_matrix_push(s);
    driving::pc_matrix_load(s,in.car.sub(0xb0,64));
    const auto eye=driving::pc_d3dx_vec3_transform_coord({g.f(0x8a8a44),g.f(0x8a8a48),g.f(0x8a8a4c)},current(s));
    perspective(c,s,view,fb(0x3fc90fdbu),1.f,fb(0x3dcccccdu),2000.f,0.f,0.f);
    g.put_matrix(0x95d8a0u,current(s));
    if(!deferred)compatibility.save();
    std::uint32_t count;
    if((in.car.u32(4)&0xc000u)==0x8000u)count=3;
    else count=g.f(0x8a8bf8)<fb(0x3fb33333u)?3u:2u;                   // [6282DC] = 1.4 ms
    count=enhancements::tweak_reflection_faces(count);                   // Port: reflection_update_rate
    count=g.reflection_schedule.count(cube,count,g_reflection_face_budget);
    std::uint32_t face=g.w(0x8a8bd0);
    for(std::uint32_t n=count;n;--n){
        if((!c.owned_reflection||g.reflection_schedule.ready())&&reflection_face_skipped(face)){
            if(++face==6u){face=0;++g_reflection_cycles;g.w(0x8a8bf8)=g.w(0x8a8bf4);g.w(0x8a8bf4)=0;}
            continue;
        }
        put_current(s,g.matrix(0x8a8a50u+face*0x40u));
        translate_left(s,-eye[0],-eye[1],-eye[2]);
        set_view(c,view,current(s));                                   // 95D860, 410FF0
        driving::pc_matrix_identity(s);
        render_set_matrix_410f90(c,current(s),6);                      // 95D9E0, 411060
        if(!deferred)compatibility.bind(face);
        const float t0=sv.elapsed_449df0?sv.elapsed_449df0():(outrun::driving::service_hole("car_reflection_frame_414340","sv.elapsed_449df0"),0.f);
        // Typed reflection: the serial renderer only (the native model route's requirement); the worker path is unchanged.
        bool completed;
        {
            worker_reflection::typed_reflection::FaceScope typed_face(compatibility,face,deferred,fold_clear);
            car_reflection_scene_414050(c,s,in,sv,st);
            completed=typed_face.finish();
        }
        const float t1=sv.elapsed_449df0?sv.elapsed_449df0():(outrun::driving::service_hole("car_reflection_frame_414340","sv.elapsed_449df0"),0.f);
        if(completed){++st.faces;g.reflection_schedule.rendered(face);}
        ++face;
        g.putf(0x8a8bf4,float((X(t1)-X(t0))+X(g.f(0x8a8bf4))));
        if(face==6u){face=0;++g_reflection_cycles;g.w(0x8a8bf8)=g.w(0x8a8bf4);g.w(0x8a8bf4)=0;}
    }
    g.w(0x8a8bd0)=face;
    compatibility.restore();
    if constexpr(native_required){
        if(in.restore_frame_viewport)pc_set_viewport_words(c.device,in.frame_viewport.data());
    }
    const auto cam=in.camera;
    perspective(c,s,view,cam.f32(0xa0),cam.f32(0xb8),cam.f32(0xbc),cam.f32(0xc0),cam.f32(0xc4),cam.f32(0xc8));
    g.put_matrix(0x95d8a0u,current(s));
    driving::pc_matrix_pop(s);
    // The saved view (409EA0(0)) back into 95D860, the matrix above copied down.
    if(pop_moved(s)){
        set_view(c,view,current(s));
        const auto above=s.storage.sub(std::size_t(s.current_offset+64),64);
        for(unsigned k=0;k<64;k+=4)s.current().put32(k,above.u32(k));
    }
    // The saved projection (409EA0(1)) back into 95D8A0, the same copy.
    if(pop_moved(s)){
        g.put_matrix(0x95d8a0u,current(s));
        const auto above=s.storage.sub(std::size_t(s.current_offset+64),64);
        for(unsigned k=0;k<64;k+=4)s.current().put32(k,above.u32(k));
    }
    // Port: z_precision_fix (enhancements/camera_znear.hpp). The view above was set while 95D8A0 held
    // the projection 404310 rebuilt from the camera's own near plane (+BC, 0.1), and the race
    // projection (near 1.0) only comes back after it: the shaders' view-projection (410FF0) kept the
    // 0.1 one while 95D8A0 and the fixed-function transforms had 1.0, so the car and the scenery
    // were drawn with other depths than the tire marks and the smoke, which showed through the car
    // (user 2026-11-06, Metropolis). The PC projects everything with 0.1: one projection there.
    if(enhancements::g_camera_znear.enabled)set_view(c,view,g.matrix(0x95d860u));
}
}
