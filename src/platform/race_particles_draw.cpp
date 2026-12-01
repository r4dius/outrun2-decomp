#include "platform/soft_particle_context.hpp"
// PART_EFC display 41BD10: render state save/restore (41B5C0/41B7A0), the
// tire marks (486450) and nlParticleDraw (418490) with the draw functions of
// the source types used by the event: 2 = 418CF0 (screen quads), 3 = 419210
// -> 419DC0 (camera-facing quads; [74F7C4] is 3 in .data and no code writes it,
// so its 4197D0 depth-sorted screen quads (1) and its own flat quads (0) never
// run; both are ported below as the original code is),
// 5 = 41A6F0 and 6 = 41AE40 (point sprites). Types 0, 1 and 4 (418590,
// 418910 screen quads, 41A520 lines) are set by no source of the event.
// Device calls go to PcParticleDevice in PC order; the renderer leaves
// 408880, 411060 (after the 95D9E0 copy) and 410F90 (via 409DF0) go through
// the service in the same order.
#include "platform/race_particles_port.hpp"
#include "platform/gameplay_diagnostics.hpp"
#include "platform/render_worker.hpp"
#include "platform/pc_scene_services.hpp"
#include "system/dev_hooks.hpp"
#include "platform/pc_screen.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/frame_rate.hpp"
#include "enhancements/video.hpp"
#include <algorithm>
#include <cstdlib>
#include <type_traits>
namespace outrun::platform {
using namespace particles_detail;
namespace {
struct D {
    P& p;PcParticleDevice& d;
    D(P& pp,PcParticleDevice& dd):p(pp),d(dd){}
    // Port (render_worker.hpp): while the render worker runs, a main-thread state read would wait for
    // the scene the worker still draws. The device setters are then queued behind it: "get; if
    // different set" becomes a plain set (the same state results), and 41B5C0 / 41B7A0 save and
    // restore on the worker (save_41b5c0).
    bool queued()const{return p.pc.d3d&&render_worker_running()&&!render_worker_thread();}
    // "get; if different set" (render / texture stage / sampler states).
    void rs(std::uint32_t s,std::uint32_t v){if(queued()||d.get_render_state(s)!=v)d.set_render_state(s,v);}
    void tss(std::uint32_t st_,std::uint32_t t,std::uint32_t v){if(queued()||d.get_texture_stage_state(st_,t)!=v)d.set_texture_stage_state(st_,t,v);}
    void ss(std::uint32_t st_,std::uint32_t t,std::uint32_t v){if(queued()||d.get_sampler_state(st_,t)!=v)d.set_sampler_state(st_,t,v);}
    // Development (Diag builds, OR2_PARTICLE_TINT): each draw function's quads in one flat colour (texture
    // alpha kept), to tell which one draws a given pixel in a capture. 0 tire marks red, 1 418CF0 green,
    // 2 screen quads magenta, 3 lines black, 4 419DC0 blue, 5 4197D0 cyan, 6 flat quads orange,
    // 7 41A6F0 white, 8 41AE40 purple.
    void tint(unsigned kind){
        if constexpr(gameplay_diag::Built){
            static const bool on=std::getenv("OR2_PARTICLE_TINT")!=nullptr;if(!on)return;
            static constexpr std::uint32_t colours[]{0xffff0000u,0xff00ff00u,0xffff00ffu,0xff000000u,0xff0000ffu,0xff00ffffu,0xffff8000u,0xffffffffu,0xff8000ffu};
            d.set_pixel_shader(0);d.set_texture_stage_state(0,1,2);d.set_texture_stage_state(0,2,3);   // COLOROP SELECTARG1, COLORARG1 TFACTOR
            d.set_render_state(60,colours[kind%9u]);                                              // TEXTUREFACTOR
        }
    }
    void draw(std::uint32_t type,std::uint32_t count,std::uint32_t data,std::uint32_t stride,std::uint32_t vertices){
        d.draw_primitive_up(type,count,p.m.at(data,std::size_t(vertices)*stride),stride);
    }
    void matrix(std::array<float,16>& out)const{const auto b=p.current();for(unsigned k=0;k<16;++k)out[k]=b.f32(k*4);}
    void set_transform(std::uint32_t state){std::array<float,16> m{};matrix(m);d.set_transform(state,m.data());}
};
// D3DXVec4Transform (generic 44067A) of (x, y, z, w) by the current matrix.
template<class MatrixElement>
std::array<float,4> vec4_transform(const MatrixElement& f,float x,float y,float z,float w){
    const X vx=x,vy=y,vz=z,vw=w;
    return {st(((f(3,0)*vw+f(1,0)*vy)+f(2,0)*vz)+vx*f(0,0)),
            st(((f(3,1)*vw+f(1,1)*vy)+f(0,1)*vx)+f(2,1)*vz),
            st(((f(3,2)*vw+f(1,2)*vy)+f(0,2)*vx)+f(2,2)*vz),
            st(((f(3,3)*vw+f(1,3)*vy)+f(0,3)*vx)+f(2,3)*vz)};
}
std::array<float,4> vec4(const P& p,float x,float y,float z,float w){
    const auto m=p.current();
    auto f=[&](unsigned r,unsigned c){return X(m.f32(r*16+c*4));};
    return vec4_transform(f,x,y,z,w);
}
// The inline push of the renderer matrix 95D8A0 and the two products with
// 95D860 and the previous stack entry (418CF0/419DC0).
std::array<float,4> push_view(P& p,bool products){
    p.push_load(0x95d8a0u);
    const auto v=vec4(p,1.f,1.f,0.f,1.f);
    if(products){
        driving::pc_matrix_multiply_current(p.c.matrices,p.m.bytes(0x95d860u,64));
        const auto cur=p.c.matrices.current();
        std::array<std::uint8_t,64> prev{};
        const auto pb=p.c.matrices.storage.sub(std::size_t(p.c.matrices.current_offset-64),64);
        for(unsigned k=0;k<64;++k)prev[k]=pb.u8(k);
        (void)cur;
        driving::pc_matrix_multiply_current(p.c.matrices,driving::Bytes(prev.data(),64));
    }
    return v;
}
// 41B550: EAX = [89BD60], then render states 13/14 and
// the pixel shader [95AF9C].
void pixel_state_41b550(D& d){d.rs(0x13,2);d.rs(0x14,6);d.d.set_particle_texture_program(d.p.u(0x95af9cu));}
constexpr auto& SavedStates=ParticleSavedStates41b5c0;
// 41B5C0: saves the render states above and the stage 0..3 textures.
// With the render worker, the save and the restore are worker commands in order with the draws
// (the saved words are only read back by 41B7A0), as rob_flag_draw_401b80 does.
constexpr std::size_t SavedCount=sizeof(SavedStates)/sizeof(SavedStates[0]);
std::uint32_t g_worker_saved_rs[SavedCount],g_worker_saved_tex[4];
void save_41b5c0(D& d){
    if(d.queued()){PcSceneServices* dev=d.p.pc.d3d;
        render_worker_submit([dev]{std::size_t i=0;for(const auto& s:SavedStates)g_worker_saved_rs[i++]=dev->get_render_state(s[0]);
            for(std::uint32_t k=0;k<4;++k)g_worker_saved_tex[k]=dev->get_texture(k);});
        return;}
    for(const auto& s:SavedStates)d.p.put(s[1],d.d.get_render_state(s[0]));
    for(std::uint32_t k=0;k<4;++k)d.p.put(0x8a92d0u+k*4,d.d.get_texture(k));
}
// 41B7A0: restores them (texture references released).
void restore_41b7a0(D& d){
    if(d.queued()){PcSceneServices* dev=d.p.pc.d3d;
        render_worker_submit([dev]{std::size_t i=0;for(const auto& s:SavedStates){const auto v=g_worker_saved_rs[i++];if(dev->get_render_state(s[0])!=v)dev->set_render_state(s[0],v);}
            for(std::uint32_t k=0;k<4;++k){const std::uint32_t t=g_worker_saved_tex[k];dev->set_texture(k,t);if(t)dev->release(t);g_worker_saved_tex[k]=0;}});
        d.p.call(PcParticleRenderGlobal,{0x89ede0u,0});d.p.call(PcParticleRenderGlobal,{0x89ede8u,0});
        return;}
    for(const auto& s:SavedStates)d.rs(s[0],d.p.u(s[1]));
    for(std::uint32_t k=0;k<4;++k){
        const std::uint32_t t=d.p.u(0x8a92d0u+k*4);
        d.d.set_texture(k,t);
        if(t){d.d.release(t);d.p.put(0x8a92d0u+k*4,0);}
    }
    d.p.call(PcParticleRenderGlobal,{0x89ede0u,0});d.p.call(PcParticleRenderGlobal,{0x89ede8u,0});
}
// 486450 tire_mark_disp.
void tire_mark_disp_486450(D& d){
    P& p=d.p;
    (void)p.u(0x95af0cu);                                 // 40ECB0 (result unused)
    for(std::uint32_t k=0;k<4;++k){
        d.d.set_texture_stage_state(k,1,1);d.d.set_texture_stage_state(k,2,0);d.d.set_texture_stage_state(k,3,2);
        d.d.set_texture_stage_state(k,4,1);d.d.set_texture_stage_state(k,5,0);d.d.set_texture_stage_state(k,6,2);
        d.d.set_sampler_state(k,5,2);d.d.set_sampler_state(k,6,2);d.d.set_sampler_state(k,7,0);d.d.set_sampler_state(k,1,3);d.d.set_sampler_state(k,2,3);
        d.d.set_texture_stage_state(k,0xb,k);d.d.set_texture_stage_state(k,0x18,0);
    }
    d.d.set_texture_stage_state(0,1,4);d.d.set_texture_stage_state(0,4,4);
    d.d.set_pixel_shader(0);d.d.set_fvf(0x142);d.d.set_vertex_shader(0);
    for(const auto& s:{std::array<std::uint32_t,2>{0x16,1},{0x1d,0},{0x18,0},{0x1b,1},{0x13,5},{0x14,6},{0x89,0},{0x07,1},{0x0e,0}})
        d.d.set_render_state(s[0],s[1]);
    driving::pc_matrix_push_unit(p.c.matrices);
    p.call(0x409df0u,{6});                                 // 409DF0(6) -> 410F90(current, 6)
    d.set_transform(0x100);                                // 409E00(6): D3DTS_WORLD
    // Port (enhancements/frame_rate.hpp): above 60 frames per second the car is drawn between its
    // last two ticks (display_blend < 1) while the last tick's quads end at its tires: their new
    // edge (vertices 0, 1, 3) is drawn at the same blend between the old edge (5, 2, 5) and it, so
    // the marks stay under the tires. At 60 frames per second (blend 1) nothing changes.
    const float blend=enhancements::display_blend();
    std::vector<std::pair<std::uint32_t,std::array<float,9>>> moved;
    // Only the quads of the last tick (a paused race keeps ticking without 41FB50: none then).
    if(blend<1.0f&&tire_mark_serial_41fb50()==enhancements::display_tick_serial())for(const auto at:tire_mark_latest()){
        std::array<float,9> keep{};
        for(unsigned k=0;k<3;++k){keep[k]=p.f(at+k*4);keep[3+k]=p.f(at+0x18+k*4);keep[6+k]=p.f(at+0x48+k*4);}
        for(unsigned k=0;k<3;++k){
            const float l0=p.f(at+0x78+k*4),r0=p.f(at+0x30+k*4);   // old left (5), old right (2)
            const float l=st(X(l0)+(X(keep[k])-X(l0))*X(blend)),r=st(X(r0)+(X(keep[3+k])-X(r0))*X(blend));
            p.putf(at+k*4,l);p.putf(at+0x48+k*4,l);p.putf(at+0x18+k*4,r);
        }
        moved.push_back({at,keep});
    }
    for(std::uint32_t esi=0x64fe28u,n=0;n<3;++n,esi+=0x14){
        d.d.set_texture(0,p.u(esi+4));
        const std::uint32_t count=p.u(esi-4)*2u;
        d.tint(0);d.draw(4,count,p.u(esi),0x18,count*3u);
    }
    for(const auto& [at,keep]:moved)for(unsigned k=0;k<3;++k){p.putf(at+k*4,keep[k]);p.putf(at+0x18+k*4,keep[3+k]);p.putf(at+0x48+k*4,keep[6+k]);}
    p.pop();
}
// ---- draw functions --------------------------------------------------------
std::uint32_t draw_418cf0(D& d,std::uint32_t buffer,std::uint32_t src){
    P& p=d.p;
    const std::uint32_t tex=p.u(src+0x50);
    std::uint32_t count=0;
    const float scale=push_view(p,true)[0];
    d.d.set_vertex_shader(0);d.d.set_fvf(0x144);d.d.set_texture(0,tex);
    d.rs(0x16,1);d.rs(0x18,0x80);d.rs(0x1b,1);d.rs(0x13,p.u(src+0x70));d.rs(0x14,p.u(src+0x74));d.rs(0x07,1);d.rs(0x0e,1);d.rs(0xa8,7);
    std::uint32_t esi=0x8bc378u;
    for(std::uint32_t k=0,edi=buffer;k<p.u(src+4);++k,edi+=0x50){
        if(p.i(edi)>=0)continue;
        const auto v=vec4(p,p.f(edi+4),p.f(edi+8),p.f(edi+0xc),1.f);
        {const X w=X(v[3]);if(!(w>X(0.0f))&&!(c2(w,X(0.0f))))continue;}   // jnp: w <= 0 skips, NaN draws
        const float inv=st(X(1.0f)/X(v[3]));
        float sx=st((p.x(0x740c8cu)*X(v[0]))*X(inv)+p.x(0x740c8cu));
        float sy=st((-(p.x(0x740c90u)*X(v[1])))*X(inv)+p.x(0x740c90u));
        X s=(((p.x(edi+0x3c)*p.x(src+0x44))*p.x(0x740c8cu))*X(inv))*X(scale);
        // Port: particle_rendering_fix (enhancements/tweaks.hpp): 740C8C / 740C90 are the full
        // screen on PC where this code expects half; position and size halved at 419009.
        if(enhancements::tweak_on(enhancements::Tweak::ParticleRenderingFix)){sx=st(X(sx)*X(0.5f));sy=st(X(sy)*X(0.5f));s=s*X(0.5f);}
        if(!c0c3(s,p.x(0x74f7bcu)))s=(s-p.x(0x74f7bcu))*p.x(0x74f7c0u)+p.x(0x74f7bcu);
        const std::uint32_t colour=p.u(edi+0x38);
        const float z=st(X(inv)*X(v[2]));
        const std::uint32_t base=esi-0x80u;                // six vertices of 0x1C
        for(unsigned k2=0;k2<6;++k2){const std::uint32_t a=base+k2*0x1cu;p.put(a+0x10,colour);p.putf(a+8,z);p.put(a+0xc,0x3f800000u);}
        const float x0=st(X(sx)-s),y0=st(X(sy)-s),x1=st(s+X(sx)),y1=st(X(sy)+s);
        auto uv=[&](unsigned k2,float x,float y,std::uint32_t u,std::uint32_t vv){const std::uint32_t a=base+k2*0x1cu;p.putf(a,x);p.putf(a+4,y);p.put(a+0x14,u);p.put(a+0x18,vv);};
        const std::uint32_t u0=p.u(edi+0x40),v0=p.u(edi+0x44),u1=p.u(edi+0x48),v1=p.u(edi+0x4c);
        uv(0,x0,y0,u0,v0);uv(1,x0,y1,u1,v0);uv(2,x1,y0,u0,v1);uv(3,x1,y0,u0,v1);uv(4,x0,y1,u1,v0);uv(5,x1,y1,u1,v1);
        ++count;
        esi+=0xa8u;
        if(esi==0x8d1378u)break;
    }
    d.tint(1);if(count)d.draw(4,count*2u,0x8bc2f8u,0x1c,count*6u);
    p.pop();
    d.rs(0xa8,0xf);d.rs(0x0f,1);d.d.set_texture(0,0);
    return count;
}
// 418590 / 418910: one screen quad per live particle, drawn alone from the
// four 0x1C vertices 74F708 (strip, z and colour per particle; the UV and
// RHW words are the EXE's). 418590: records of 0x20, size [src+44] and colour
// [src+4C]; 418910: records of 0x50 with their own size (+3C) and colour
// (+38), depth test on and depth writes off.
std::uint32_t draw_screen_quads(D& d,std::uint32_t buffer,std::uint32_t src,bool own){
    P& p=d.p;
    const std::uint32_t tex=p.u(src+0x50);
    std::uint32_t count=0;
    const float scale=push_view(p,true)[0];
    d.d.set_vertex_shader(0);d.d.set_fvf(0x144);d.d.set_texture(0,tex);
    d.rs(0x16,1);d.rs(0x18,0);d.rs(0x1b,1);d.rs(0x13,p.u(src+0x70));d.rs(0x14,p.u(src+0x74));
    if(own){d.rs(0x07,1);d.rs(0x0e,0);}
    static const bool batch=!OR2_ENV_ON("OR2_PARTICLES_PER_DRAW");
    thread_local std::vector<std::uint8_t> quads;quads.clear();
    for(std::uint32_t k=0,edi=buffer;k<p.u(src+4);++k,edi+=own?0x50u:0x20u){
        if(p.i(edi)>=0)continue;
        const auto v=vec4(p,p.f(edi+4),p.f(edi+8),p.f(edi+0xc),1.f);
        {const X w=X(v[3]);if(!(w>X(0.0f))&&!(c2(w,X(0.0f))))continue;}   // jnp: w <= 0 skips, NaN draws
        const float inv=st(X(1.0f)/X(v[3]));
        const float sx=st((p.x(0x740c8cu)*X(v[0]))*X(inv)+p.x(0x740c8cu));
        const float sy=st((-(p.x(0x740c90u)*X(v[1])))*X(inv)+p.x(0x740c90u));
        X s=own?(((p.x(edi+0x3c)*p.x(src+0x44))*p.x(0x740c8cu))*X(inv))*X(scale)
               :((p.x(0x740c8cu)*p.x(src+0x44))*X(inv))*X(scale);
        if(!c0c3(s,p.x(0x74f7bcu)))s=(s-p.x(0x74f7bcu))*p.x(0x74f7c0u)+p.x(0x74f7bcu);
        const std::uint32_t colour=own?p.u(edi+0x38):p.u(src+0x4c);
        const float z=st(X(inv)*X(v[2]));
        for(std::uint32_t a=0x74f708u;a<0x74f778u;a+=0x1cu){p.putf(a+8,z);p.put(a+0x10,colour);}
        p.putf(0x74f708u,st(X(sx)-s));p.putf(0x74f70cu,st(X(sy)-s));
        p.putf(0x74f724u,st(s+X(sx)));p.putf(0x74f728u,st(X(sy)-s));
        p.putf(0x74f740u,st(s+X(sx)));p.putf(0x74f744u,st(s+X(sy)));
        p.putf(0x74f75cu,st(X(sx)-s));p.putf(0x74f760u,st(s+X(sy)));
        // Port: the strip's two triangles gathered, one submission for the source (see 419DC0's).
        if(batch){const auto* q=p.m.at(0x74f708u,0x70u);constexpr unsigned strip[]{0,1,2,2,1,3};
            for(unsigned k2=0;k2<6;++k2)quads.insert(quads.end(),q+strip[k2]*0x1cu,q+strip[k2]*0x1cu+0x1cu);}
        else{d.tint(2);d.draw(5,2,0x74f708u,0x1c,4);}
        ++count;
    }
    if(batch&&count){d.tint(2);d.d.draw_primitive_up(4,count*2u,quads.data(),0x1cu);}
    p.pop();
    d.d.set_texture(0,0);
    return count;
}
// 41A520: one line per live particle (records of 0x50) from its position
// (+4) to position + 74F7C8 * velocity (+10), XYZ|DIFFUSE, in the colour of
// the first record; the current transform, no matrix push.
std::uint32_t draw_lines_41a520(D& d,std::uint32_t buffer,std::uint32_t src){
    P& p=d.p;
    const std::uint32_t colour=p.u(buffer+0x38),tex=p.u(src+0x50);
    d.d.set_vertex_shader(0);d.d.set_fvf(0x42);d.d.set_texture(0,tex);
    d.rs(0x16,1);d.rs(0x18,0);d.rs(0x1b,1);d.rs(0x13,5);d.rs(0x14,6);
    std::uint32_t count=0;
    std::array<std::uint8_t,0x20> v{};
    const std::uint32_t V=0x7fff0300u;
    const std::size_t mark=p.m.mark();p.m.map(V,v.data(),v.size());
    static const bool batch=!OR2_ENV_ON("OR2_PARTICLES_PER_DRAW");
    thread_local std::vector<std::uint8_t> lines;lines.clear();
    try{
        for(std::uint32_t k=0,esi=buffer;k<p.u(src+4);++k,esi+=0x50){
            if(p.i(esi)>=0)continue;
            const X t=p.x(0x74f7c8u);
            p.put(V,p.u(esi+4));p.put(V+4,p.u(esi+8));p.put(V+8,p.u(esi+0xc));p.put(V+0xc,colour);
            p.putf(V+0x10,st(t*p.x(esi+0x10)+p.x(esi+4)));
            p.putf(V+0x14,st(t*p.x(esi+0x14)+p.x(esi+8)));
            p.putf(V+0x18,st(t*p.x(esi+0x18)+p.x(esi+0xc)));
            p.put(V+0x1c,colour);
            if(batch){const auto* q=p.m.at(V,0x20u);lines.insert(lines.end(),q,q+0x20u);}   // Port: one line list for the source
            else{d.tint(3);d.draw(2,1,V,0x10,2);}
            ++count;
        }
        if(batch&&count){d.tint(3);d.d.draw_primitive_up(2,count,lines.data(),0x10u);}
    }catch(...){p.m.release(mark);throw;}
    p.m.release(mark);
    return count;
}
std::uint32_t draw_419dc0(D& d,std::uint32_t buffer,std::uint32_t src){
    P& p=d.p;
    const bool shader=p.u(src+0x78)&&p.u(0x74f7b8u);
    if(shader)pixel_state_41b550(d);
    else{d.rs(0x13,p.u(src+0x70));d.rs(0x14,p.u(src+0x74));}
    const std::uint32_t tex=p.u(src+0x50);
    push_view(p,true);
    d.ss(0,5,2);d.ss(0,6,2);d.ss(0,7,0);d.ss(0,1,3);d.ss(0,2,3);
    d.tss(0,0xb,0);d.tss(0,0x18,0);d.rs(0x89,0);d.rs(0x1c,0);
    d.d.set_vertex_shader(0);d.d.set_fvf(0x142);d.d.set_texture(0,tex);
    d.rs(0x16,1);d.rs(0x18,0);d.rs(0x1b,1);d.rs(0xab,1);
    d.rs(0x07,p.u(src+0x7c)?1u:0u);d.rs(0x0e,0);
    std::uint32_t count=0;
    for(std::uint32_t k=0,list=0x8d1318u,a=buffer;k<p.u(src+4);++k,a+=0x5c)
        if(p.i(a)<0){++count;p.put(list,a);list+=0x14;}
    const std::uint32_t M=p.u(0x79f574u)+0x140u;               // 483EC0
    std::uint32_t n=count;
    if(std::int32_t(n)>=0x200){n=0x200;}
    // Port: the matrix and source words read once (the loop writes neither).
    const X m0=p.x(M),m10=p.x(M+0x10),m20=p.x(M+0x20),m4=p.x(M+4),m14=p.x(M+0x14),m24=p.x(M+0x24),size=p.x(src+0x44);
    for(std::uint32_t k=0,list=0x8d1318u,ecx=0x8a92f4u;k<n;++k,list+=0x14,ecx+=0x90){
        const std::uint32_t q=p.u(list);
        const X s=p.x(q+0x20)*size;
        const float a=st(m0*s),b=st(m10*s);
        const float c=st(m20*s),dd=st(m4*s),e=st(m14*s);
        const X f=s*m24;
        auto vert=[&](std::uint32_t at,float x,float y,float z,std::uint32_t col,std::uint32_t u,std::uint32_t v){
            p.putf(at,x);p.putf(at+4,y);p.putf(at+8,z);p.put(at+0xc,col);p.put(at+0x10,u);p.put(at+0x14,v);};
        // vertex 0 (ecx-4)
        {const float xa=st(p.x(q+4)-X(a)),ya=st(p.x(q+8)-X(b));
         const X zc=p.x(q+0xc)-X(c);const X x1=X(xa)-X(dd),y1=X(ya)-X(e);
         const float z1=st(zc-f);
         vert(ecx-4,st(x1),st(y1),z1,p.u(q+0x24),p.u(q+0x34),p.u(q+0x38));}
        // vertices 1 and 4 (ecx+14, ecx+5C)
        {const float xa=st(p.x(q+4)-X(a)),ya=st(p.x(q+8)-X(b));
         const X zc=p.x(q+0xc)-X(c);const X x2=X(dd)+X(xa),y2=X(e)+X(ya);
         const float z2=st(f+zc);
         vert(ecx+0x14,st(x2),st(y2),z2,p.u(q+0x28),p.u(q+0x34),p.u(q+0x40));
         vert(ecx+0x5c,st(x2),st(y2),z2,p.u(q+0x28),p.u(q+0x34),p.u(q+0x40));}
        // vertices 2 and 3 (ecx+2C, ecx+44)
        {const float xa=st(X(a)+p.x(q+4)),ya=st(X(b)+p.x(q+8));
         const X zc=X(c)+p.x(q+0xc);const X x3=X(xa)-X(dd),y3=X(ya)-X(e);
         const float z3=st(zc-f);
         vert(ecx+0x2c,st(x3),st(y3),z3,p.u(q+0x2c),p.u(q+0x3c),p.u(q+0x38));
         vert(ecx+0x44,st(x3),st(y3),z3,p.u(q+0x2c),p.u(q+0x3c),p.u(q+0x38));}
        // vertex 5 (ecx+74)
        {const float xa=st(X(a)+p.x(q+4)),ya=st(X(b)+p.x(q+8));
         const float zc=st(X(c)+p.x(q+0xc));const X x5=X(dd)+X(xa),y5=X(e)+X(ya);
         const float z5=st(f+X(zc));
         vert(ecx+0x74,st(x5),st(y5),z5,p.u(q+0x30),p.u(q+0x3c),p.u(q+0x40));}
    }
    p.pop();
    if(n){d.tint(4);d.draw(4,n*2u,0x8a92f0u,0x18,n*6u);}
    d.d.set_texture(0,0);
    if(shader)d.d.set_pixel_shader(0);
    return n;
}
// The VS2005 CRT qsort 580CB0 (CUTOFF 8: shortsort below, median-of-three
// partition above) over 4-byte elements in guest memory: the order of equal
// keys follows it.
template<class Compare>
void crt_qsort_580cb0(P& p,std::uint32_t base,std::uint32_t num,Compare comp){
    constexpr std::uint32_t width=4;
    if(num<2)return;
    auto swap=[&](std::uint32_t a,std::uint32_t b){if(a!=b){const auto t=p.u(a);p.put(a,p.u(b));p.put(b,t);}};
    auto shortsort=[&](std::uint32_t lo,std::uint32_t hi){
        while(hi>lo){
            std::uint32_t max=lo;
            for(std::uint32_t q=lo+width;q<=hi;q+=width)if(comp(q,max)>0)max=q;
            swap(max,hi);hi-=width;
        }};
    std::uint32_t lostk[30],histk[30];int stkptr=0;
    std::uint32_t lo=base,hi=base+width*(num-1);
    for(;;){
        const std::uint32_t size=(hi-lo)/width+1;
        if(size<=8)shortsort(lo,hi);
        else{
            std::uint32_t mid=lo+(size/2)*width;
            if(comp(lo,mid)>0)swap(lo,mid);
            if(comp(lo,hi)>0)swap(lo,hi);
            if(comp(mid,hi)>0)swap(mid,hi);
            std::uint32_t loguy=lo,higuy=hi;
            for(;;){
                if(mid>loguy){do loguy+=width;while(loguy<mid&&comp(loguy,mid)<=0);}
                if(mid<=loguy){do loguy+=width;while(loguy<=hi&&comp(loguy,mid)<=0);}
                do higuy-=width;while(higuy>mid&&comp(higuy,mid)>0);
                if(higuy<loguy)break;
                swap(loguy,higuy);
                if(mid==higuy)mid=loguy;
            }
            higuy+=width;
            if(mid<higuy){do higuy-=width;while(higuy>mid&&comp(higuy,mid)==0);}
            if(mid>=higuy){do higuy-=width;while(higuy>lo&&comp(higuy,mid)==0);}
            if(higuy-lo>=hi-loguy){
                if(lo<higuy){lostk[stkptr]=lo;histk[stkptr]=higuy;++stkptr;}
                if(loguy<hi){lo=loguy;continue;}
            }else{
                if(loguy<hi){lostk[stkptr]=loguy;histk[stkptr]=hi;++stkptr;}
                if(lo<higuy){hi=higuy;continue;}
            }
        }
        if(--stkptr<0)return;
        lo=lostk[stkptr];hi=histk[stkptr];
    }
}
// 580CB0 above over a host copy: the same algorithm on the same keys, so the same comparisons, swaps
// and final order, without two guest memory lookups per compare and four per swap (Palm Beach smoke,
// 2026-11-22). `keys[i]` belongs to `items[i]` and moves with it.
template<class Compare>
void crt_qsort_580cb0_host(std::vector<std::uint32_t>& items,std::vector<float>& keys,Compare comp){
    const std::uint32_t num=std::uint32_t(items.size());
    if(num<2)return;
    auto swap=[&](std::uint32_t a,std::uint32_t b){if(a!=b){std::swap(items[a],items[b]);std::swap(keys[a],keys[b]);}};
    auto cmp=[&](std::uint32_t a,std::uint32_t b){return comp(keys[a],keys[b]);};
    auto shortsort=[&](std::uint32_t lo,std::uint32_t hi){
        while(hi>lo){
            std::uint32_t max=lo;
            for(std::uint32_t q=lo+1u;q<=hi;++q)if(cmp(q,max)>0)max=q;
            swap(max,hi);--hi;
        }};
    std::uint32_t lostk[30],histk[30];int stkptr=0;
    std::uint32_t lo=0,hi=num-1u;
    for(;;){
        const std::uint32_t size=hi-lo+1u;
        if(size<=8)shortsort(lo,hi);
        else{
            std::uint32_t mid=lo+size/2u;
            if(cmp(lo,mid)>0)swap(lo,mid);
            if(cmp(lo,hi)>0)swap(lo,hi);
            if(cmp(mid,hi)>0)swap(mid,hi);
            std::uint32_t loguy=lo,higuy=hi;
            for(;;){
                if(mid>loguy){do ++loguy;while(loguy<mid&&cmp(loguy,mid)<=0);}
                if(mid<=loguy){do ++loguy;while(loguy<=hi&&cmp(loguy,mid)<=0);}
                do --higuy;while(higuy>mid&&cmp(higuy,mid)>0);
                if(higuy<loguy)break;
                swap(loguy,higuy);
                if(mid==higuy)mid=loguy;
            }
            ++higuy;
            if(mid<higuy){do --higuy;while(higuy>mid&&cmp(higuy,mid)==0);}
            if(mid>=higuy){do --higuy;while(higuy>lo&&cmp(higuy,mid)==0);}
            if(higuy-lo>=hi-loguy){
                if(lo<higuy){lostk[stkptr]=lo;histk[stkptr]=higuy;++stkptr;}
                if(loguy<hi){lo=loguy;continue;}
            }else{
                if(loguy<hi){lostk[stkptr]=loguy;histk[stkptr]=hi;++stkptr;}
                if(lo<higuy){hi=higuy;continue;}
            }
        }
        if(--stkptr<0)return;
        lo=lostk[stkptr];hi=histk[stkptr];
    }
}
// 4197D0 (EAX = the particles, 0x5C each; [74F7C4] = 1): pre-transformed screen
// quads sorted far to near. Each live particle is projected (D3DXVec4Transform
// by the view pushed as in 419DC0); when in front ([619A34] < w) its centre is
// mapped to the screen (scale/offset [740C8C] / [740C90]) and its half sizes
// ([740C8C] x source +44 / +48 x 1/w x the projected unit x the particle +20)
// are softened above [74F7BC] by [74F7C0]. The 4 vertices (0x1C: xyzrhw,
// colour, uv) go to 8DE320 + n * 0x70, their addresses to 8BB2F0, sorted by
// rhw (qsort 580CB0 with 4197A0); then one 2-triangle strip each (FVF 0x144),
// the stage 0..3 textures cleared. Returns the quad count.
std::uint32_t draw_4197d0(D& d,std::uint32_t buffer,std::uint32_t src,bool arcade=false){
    P& p=d.p;
    const bool shader=!arcade&&p.u(src+0x78)&&p.u(0x74f7b8u);
    if(shader)pixel_state_41b550(d);
    else{d.rs(0xab,1);d.rs(0x13,p.u(src+0x70));d.rs(0x14,p.u(src+0x74));}
    const X vx=X(push_view(p,true)[0]);
    const X sx=p.x(0x740c8cu)*(arcade?X(.5f):X(1.f));
    const X sy=p.x(0x740c90u)*(arcade?X(.5f):X(1.f));
    float output_width=st(sx*X(2.f)),output_height=st(sy*X(2.f));
    if(arcade)if(const auto* backend=enhancements::video_backend()){
        const auto settings=backend->current();const auto size=enhancements::render_size(settings.resolution,settings);
        if(size.width&&size.height){output_width=float(size.width);output_height=float(size.height);}
    }
    // The cabinet expands square quads in output pixels. Our particle device
    // uses logical PC pixels, which may be stretched to a widescreen target.
    const X height_scale=arcade?X(output_width)*sy/(X(output_height)*sx):X(1.f);
    const X knee=arcade?X(2048.f)*sx*X(2.f)/X(output_width):p.x(0x74f7bcu),soft=arcade?X(.3333f):p.x(0x74f7c0u);
    std::uint32_t count=0;
    const auto slots=arcade&&!OR2_ENV_ON("OR2_PARTICLE_ARCADE_PROJECTION_REFERENCE")?p.u(src+4):0u;
    const auto project=[&](auto cached){
        constexpr bool cache_inputs=decltype(cached)::value;
        std::array<float,16> matrix;
        X near_limit,reciprocal_numerator,scaled_width,z_bias;
        if constexpr(cache_inputs){
            d.matrix(matrix);
            near_limit=p.x(0x619a34u);
            reciprocal_numerator=p.x(0x62806cu);
            scaled_width=sx*p.x(src+0x44);
            z_bias=p.x(src+0x80);
        }
        for(std::uint32_t k=0,a=buffer,quad=0x8de320u;k<(cache_inputs?slots:p.u(src+4));++k,a+=0x5cu){
            driving::Bytes record(nullptr,0u);
            if constexpr(cache_inputs)record=driving::Bytes(p.m.at(a,0x44u),0x44u);
            const auto particle_word=[&](unsigned offset){
                if constexpr(cache_inputs)return record.u32(offset);
                else return p.u(a+offset);
            };
            if(!(particle_word(0u)&0x80000000u))continue;
            const auto t=[&]{
                const float x=fb(particle_word(4u)),y=fb(particle_word(8u)),z=fb(particle_word(0xcu));
                if constexpr(cache_inputs){
                    const auto read_matrix=[&](unsigned r,unsigned c){return X(matrix[r*4u+c]);};
                    return vec4_transform(read_matrix,x,y,z,1.f);
                }else return vec4(p,x,y,z,1.f);
            }();
            if(X(t[3])<=(cache_inputs?near_limit:p.x(0x619a34u)))continue;
            const float inv=st((cache_inputs?reciprocal_numerator:p.x(0x62806cu))/X(t[3]));
            const float cx=st(sx*X(t[0])*X(inv)+sx);
            const float cy=st(-(sy*X(t[1]))*X(inv)+sy);
            const X size=fb(particle_word(0x20u));
            const X wx=(cache_inputs?scaled_width:sx*p.x(src+0x44))*X(inv)*vx*size;
            float hw=st(wx);
            if(wx>knee)hw=st((X(hw)-knee)*soft+knee);
            X hh=arcade?wx:sx*p.x(src+0x48)*X(inv)*vx*size;
            if(hh>knee)hh=(hh-knee)*soft+knee;
            if(arcade)hh=hh*height_scale;
            const float z=st(X(inv)*(X(t[2])+(cache_inputs?z_bias:arcade?p.x(src+0x80):X(0.f))));
            driving::Bytes vertices(nullptr,0u);
            if constexpr(cache_inputs)vertices=p.m.bytes(quad,0x70u);
            const auto vert=[&](unsigned i,float x,float y,std::uint32_t colour,std::uint32_t u,std::uint32_t v){
                const auto offset=i*0x1cu;
                if constexpr(cache_inputs){
                    vertices.putf(offset,x);vertices.putf(offset+4,y);vertices.putf(offset+8,z);vertices.putf(offset+0xc,inv);
                    vertices.put32(offset+0x10,colour);vertices.put32(offset+0x14,u);vertices.put32(offset+0x18,v);
                }else{
                    const auto at=quad+offset;
                    p.putf(at,x);p.putf(at+4,y);p.putf(at+8,z);p.putf(at+0xc,inv);
                    p.put(at+0x10,colour);p.put(at+0x14,u);p.put(at+0x18,v);
                }
            };
            const X x0=X(cx)-X(hw),y0=X(cy)-hh,x1=X(hw)+X(cx);
            const float y2=st(hh+X(cy));
            vert(0,st(x0),st(y0),particle_word(0x24),particle_word(0x34),particle_word(0x38));
            vert(1,st(x1),st(y0),particle_word(0x28),particle_word(0x3c),particle_word(0x38));
            vert(2,st(x1),y2,particle_word(0x2c),particle_word(0x3c),particle_word(0x40));
            vert(3,st(x0),y2,particle_word(0x30),particle_word(0x34),particle_word(0x40));
            p.put(0x8bb2f0u+count*4u,quad);
            ++count;
            quad+=0x70u;
        }
    };
    // Borrow bounded records only after proving the full source and scratch layout.
    if(slots&&!p.m.current_prefix_view().reads_may_fill&&
       p.m.mapped(buffer,std::size_t(slots)*0x5cu)&&p.m.mapped(0x8de320u,std::size_t(slots)*0x70u))
        project(std::true_type{});
    else project(std::false_type{});
    p.pop();
    if(!OR2_ENV_ON("OR2_PARTICLES_GUEST_SORT")){   // the host copy (crt_qsort_580cb0_host)
        thread_local std::vector<std::uint32_t> items;thread_local std::vector<float> keys;
        items.resize(count);keys.resize(count);
        for(std::uint32_t k=0;k<count;++k){items[k]=p.u(0x8bb2f0u+k*4u);keys[k]=p.f(items[k]+0xc);}
        crt_qsort_580cb0_host(items,keys,[](float x,float y)->int{return X(x)>X(y)?1:-1;});   // 4197A0
        for(std::uint32_t k=0;k<count;++k)p.put(0x8bb2f0u+k*4u,items[k]);
    }else crt_qsort_580cb0(p,0x8bb2f0u,count,[&](std::uint32_t x,std::uint32_t y)->int{   // 4197A0
        return X(p.f(p.u(x)+0xc))>X(p.f(p.u(y)+0xc))?1:-1;});
    const std::uint32_t tex=p.u(src+0x50);
    d.d.set_vertex_shader(0);d.d.set_fvf(0x144);d.d.set_texture(0,tex);
    d.rs(0x16,1);d.rs(0x18,0);d.rs(0x1b,1);d.rs(0x07,1);d.rs(0x0e,0);
    if(arcade){
        d.d.set_pixel_shader(0);d.rs(0x0f,0);d.rs(0x1c,0);d.rs(0x07,p.u(src+0x7c)?1u:0u);
        d.tss(0,1,4);d.tss(0,2,2);d.tss(0,3,0);d.tss(0,4,4);d.tss(0,5,2);d.tss(0,6,0);
        for(unsigned stage=1;stage<4;++stage){d.tss(stage,1,1);d.tss(stage,4,1);}
    }
    d.ss(0,5,2);d.ss(0,6,2);d.ss(0,7,2);
    // The cabinet's quad corners follow the perimeter (TL, TR, BR, BL).
    // A triangle strip crosses that quad, leaving a hole and blending the
    // opposite half twice. A fan preserves its original GL_QUADS coverage.
    const auto topology=arcade&&!OR2_ENV_ON("OR2_ARCADE_LEGACY_QUAD_TOPOLOGY")?6u:5u;
    if(count>1u&&!OR2_ENV_ON("OR2_PARTICLES_PER_DRAW")){
        // Port: the same sorted triangles in one submission per source instead of one per puff
        // (Palm Beach, 2026-11-22: up to ~1.9 ms of particle CPU per frame on the Switch). The
        // strip / fan of each quad becomes its two triangles in the order the GPU forms them;
        // culling is off here, so coverage, attributes and blend order are unchanged.
        // OR2_PARTICLES_PER_DRAW (development builds): one draw per puff, as the EXE.
        thread_local std::vector<std::uint8_t> triangles;
        triangles.resize(std::size_t(count)*6u*0x1cu);
        constexpr unsigned fan[]{0,1,2,0,2,3},strip[]{0,1,2,2,1,3};
        const unsigned* order=topology==6u?fan:strip;
        for(std::uint32_t k=0;k<count;++k){
            const auto* quad=p.m.at(p.u(0x8bb2f0u+k*4u),0x70u);
            for(unsigned v=0;v<6;++v)std::memcpy(triangles.data()+(std::size_t(k)*6u+v)*0x1cu,quad+order[v]*0x1cu,0x1cu);
        }
        d.tint(5);d.d.draw_primitive_up(4,count*2u,triangles.data(),0x1cu);
    }else for(std::uint32_t k=0;k<count;++k){d.tint(5);d.draw(topology,2,p.u(0x8bb2f0u+k*4u),0x1c,4);}
    if(p.u(src+0x78)&&p.u(0x74f7b8u))d.d.set_pixel_shader(0);
    for(std::uint32_t stage=0;stage<4;++stage)d.d.set_texture(stage,0);
    return count;
}
// 419210 with [74F7C4] = 0: flat quads at the particles' own positions (no
// view push, but the matrix stack is popped once as the original does). Up to
// 0x200 particles get a 0x60-byte slot from 8A92F0 each, live or not; each live
// one writes 6 vertices (0x18: xyz, colour, uv; half size source +44 x +20) so
// its last two spill into the next slot, and its z goes to its first vertex and
// to vertices 1..3 of the first slot only (8A9310 / 8A9328 / 8A9340). One
// triangle list of 2 per slot (FVF 0x142). Returns the live count.
std::uint32_t draw_419210_flat(D& d,std::uint32_t buffer,std::uint32_t src){
    P& p=d.p;
    const bool shader=p.u(src+0x78)&&p.u(0x74f7b8u);
    if(shader)pixel_state_41b550(d);
    else{d.rs(0x13,p.u(src+0x70));d.rs(0x14,p.u(src+0x74));}
    const std::uint32_t tex=p.u(src+0x50);
    d.ss(0,5,2);d.ss(0,6,2);d.ss(0,7,0);d.ss(0,1,3);d.ss(0,2,3);
    d.tss(0,0xb,0);d.tss(0,0x18,0);d.rs(0x89,0);d.rs(0x1c,0);d.rs(0x1b,0);d.rs(0xab,1);
    d.d.set_vertex_shader(0);d.d.set_fvf(0x142);d.d.set_texture(0,tex);
    d.rs(0x16,1);d.rs(0x18,0);d.rs(0x1b,1);d.rs(0x07,1);d.rs(0x0e,0);
    const std::uint32_t n=std::min(p.u(src+4),0x200u);
    std::uint32_t live=0;
    for(std::uint32_t k=0,a=buffer,out=0x8a92f0u;k<n;++k,a+=0x5c,out+=0x60){
        if(p.i(a)>=0)continue;
        ++live;
        const float h=st(p.x(src+0x44)*p.x(a+0x20));
        const std::uint32_t z=p.u(a+0xc);
        p.put(0x8a9340u,z);p.put(0x8a9328u,z);p.put(0x8a9310u,z);p.put(out+8,z);
        const float x0=st(p.x(a+4)-X(h)),y0=st(p.x(a+8)-X(h));
        const float x1=st(X(h)+p.x(a+4)),y1=st(X(h)+p.x(a+8));
        auto vert=[&](unsigned i,float x,float y,std::uint32_t colour,std::uint32_t u,std::uint32_t v){
            const std::uint32_t at=out+i*0x18u;
            p.putf(at,x);p.putf(at+4,y);p.put(at+0xc,colour);p.put(at+0x10,u);p.put(at+0x14,v);};
        vert(0,x0,y0,p.u(a+0x24),p.u(a+0x34),p.u(a+0x38));
        vert(1,x1,y0,p.u(a+0x28),p.u(a+0x3c),p.u(a+0x38));
        vert(2,x1,y1,p.u(a+0x2c),p.u(a+0x3c),p.u(a+0x40));
        vert(3,x1,y0,p.u(a+0x28),p.u(a+0x3c),p.u(a+0x38));
        vert(4,x1,y1,p.u(a+0x2c),p.u(a+0x3c),p.u(a+0x40));
        vert(5,x0,y1,p.u(a+0x30),p.u(a+0x34),p.u(a+0x40));
    }
    if(n){d.tint(6);d.draw(4,n*2u,0x8a92f0u,0x18,n*6u);}
    p.pop();
    d.d.set_texture(0,0);
    if(p.u(src+0x78)&&p.u(0x74f7b8u))d.d.set_pixel_shader(0);
    return live;
}
// Point sprites: 41A6F0 (type 5, 0x50-byte particles) and 41AE40 (type 6,
// 0x28-byte particles, one draw per texture frame).
std::uint32_t draw_41a6f0(D& d,std::uint32_t buffer,std::uint32_t src){
    P& p=d.p;
    const std::uint32_t colour=p.u(src+0x4c);
    std::uint32_t count=0;
    p.push_load(0x95d8a0u);
    const auto v=vec4(p,1.f,1.f,0.f,1.f);
    // Both original point-sprite paths size and clamp in framebuffer pixels.
    // The port draws in logical pixels, then scales to the selected back buffer.
    const float logical_height=p.f(0x740c90u);
    float pixel_scale=1.f;
    if(const auto* video=enhancements::video_backend()){
        const auto settings=video->current();
        const auto target=enhancements::render_size(settings.resolution,settings);
        if(target.height)pixel_scale=float(target.height)/logical_height;
    }
    const float size=st(((p.x(src+0x48)/X(logical_height))*p.x(0x74f7ccu))*X(v[0]));
    const float min_size=p.f(0x74f7d0u);
    const float max_size=p.f(0x74f7d4u);
    p.pop();
    d.d.set_vertex_shader(0);d.d.set_fvf(0x42);d.d.set_texture(0,p.u(src+0x50));
    d.tss(0,1,4);d.tss(0,2,0);d.tss(0,3,2);d.tss(0,4,4);d.tss(0,5,2);d.tss(0,6,3);d.ss(0,1,3);d.ss(0,2,3);
    d.rs(0x9c,1);d.rs(0x9d,1);
    d.rs(0x9a,bf(size/pixel_scale));d.rs(0x9b,bf(min_size/pixel_scale));d.rs(0xa6,bf(max_size/pixel_scale));
    d.rs(0x9e,0);d.rs(0x9f,0);d.rs(0xa0,0x3f800000u);d.rs(0x1d,0);d.rs(0x18,0);d.rs(0x1b,1);
    d.rs(0x13,p.u(src+0x70));d.rs(0x14,p.u(src+0x74));d.rs(0x07,1);d.rs(0x0e,0);d.rs(0xa8,7);
    std::uint32_t out=0x8d630cu;
    for(std::uint32_t k=0,a=buffer;k<p.u(src+4);++k,a+=0x50){
        if(p.i(a)>=0)continue;
        p.put(out-4,p.u(a+4));p.put(out,p.u(a+8));p.put(out+4,p.u(a+0xc));p.put(out+8,colour);
        ++count;out+=0x10;
        if(out>=0x8de30cu)break;
    }
    if(count){d.tint(7);d.draw(1,count,0x8d6308u,0x10,count);}
    d.d.set_texture(3,0);d.tss(3,1,1);
    d.rs(0x9c,0);d.rs(0x9d,0);d.rs(0x1b,0);d.rs(0x1d,1);d.rs(0xa8,0xf);
    return count;
}
std::uint32_t draw_41ae40(D& d,std::uint32_t buffer,std::uint32_t src){
    P& p=d.p;
    const std::uint32_t colour=p.u(src+0x4c);
    const float size=st(p.x(src+0x48)*X(fb(0x3b088889u)));
    std::uint32_t count=0;
    d.d.set_vertex_shader(0);d.d.set_fvf(0x42);
    d.tss(0,1,4);d.tss(0,2,0);d.tss(0,3,2);d.tss(0,4,4);d.tss(0,5,2);d.tss(0,6,3);d.ss(0,1,3);d.ss(0,2,3);
    d.rs(0x9c,1);d.rs(0x9d,1);d.rs(0x9a,bf(size));d.rs(0x9b,0x40000000u);d.rs(0xa6,0x42800000u);
    d.rs(0x9e,0);d.rs(0x9f,0);d.rs(0xa0,0x3f800000u);d.rs(0x1d,0);d.rs(0x18,0);d.rs(0x1b,1);
    d.rs(0x13,p.u(src+0x70));d.rs(0x14,p.u(src+0x74));d.rs(0x07,1);d.rs(0x0e,0);d.rs(0xa8,7);
    for(std::int32_t frame=0;frame<p.i(src+0x58);++frame){
        d.d.set_texture(0,p.u(p.u(src+0x54)+std::uint32_t(frame)*4u));
        count=0;
        std::uint32_t out=0x8d630cu;
        for(std::uint32_t k=0,a=buffer;k<p.u(src+4);++k,a+=0x28){
            if(std::int32_t(p.i16(a+0x26))!=frame||p.i(a)>=0)continue;
            p.put(out-4,p.u(a+4));p.put(out,p.u(a+8));p.put(out+4,p.u(a+0xc));p.put(out+8,colour);
            ++count;out+=0x10;
            if(out>=0x8de30cu)break;
        }
        if(count){d.tint(8);d.draw(1,count,0x8d6308u,0x10,count);}
    }
    d.d.set_texture(3,0);d.tss(3,1,1);
    d.rs(0x9c,0);d.rs(0x9d,0);d.rs(0x1b,0);d.rs(0x1d,1);d.rs(0xa8,0xf);
    return count;
}
// 418490 nlParticleDraw.
void particle_draw_418490(D& d){
    P& p=d.p;
    p.call(0x408880u,{});
    driving::pc_matrix_push_unit(p.c.matrices);
    p.call(0x411060u,{});                                        // 95D9E0 = current, then 411060(95D9E0)
    d.set_transform(0x100);
    for(std::uint32_t k=0,s=0x8a8d18u;k<11;++k,s+=0x84u){
        const std::uint32_t f=p.u(s);
        if(std::int32_t(f)>=0)continue;
        const std::uint32_t fn=p.u(0x74e99cu+(f&7u)*4u);
        p.put(0x95af4cu,fn);
        if(!fn)continue;
        const SoftParticleScope soft(k==SourceTireSmoke||k==SourceMisc);
        std::uint32_t r;
        g_pc_gpu_zone=fn==0x418cf0u?2u:fn==0x419210u?3u:fn==0x41a6f0u?4u:fn==0x41ae40u?5u:6u;
        struct ZoneEnd{~ZoneEnd(){g_pc_gpu_zone=0;}} zone_end;
        switch(fn){
        case 0x418cf0u:r=draw_418cf0(d,p.u(s+8),s);break;
        case 0x419210u:{                                         // by [74F7C4] (3 in retail)
            // Lindbergh particle_draw_quad projects and sorts screen quads,
            // with straight alpha. The PC path expands world-space billboards
            // and its optional shader changes alpha to 1 - (1 - alpha)^2.
            if(enhancements::rendering_arcade_models()&&!OR2_ENV_ON("OR2_PARTICLE_LEGACY_PC_QUADS")){
                r=draw_4197d0(d,p.u(s+8),s,true);break;
            }
            // OR2_PARTICLE_MODE=n: a check of the dead modes 0 and 1 in place of [74F7C4].
            static const char* forced=std::getenv("OR2_PARTICLE_MODE");
            const std::uint32_t mode=forced?std::uint32_t(std::atoi(forced)):p.u(0x74f7c4u);
            r=mode==1u?draw_4197d0(d,p.u(s+8),s):std::int32_t(mode)>=2?draw_419dc0(d,p.u(s+8),s)
              :draw_419210_flat(d,p.u(s+8),s);
            break;}
        case 0x41a6f0u:r=draw_41a6f0(d,p.u(s+8),s);break;
        case 0x41ae40u:r=draw_41ae40(d,p.u(s+8),s);break;
        case 0x418590u:r=draw_screen_quads(d,p.u(s+8),s,false);break;
        case 0x418910u:r=draw_screen_quads(d,p.u(s+8),s,true);break;
        case 0x41a520u:r=draw_lines_41a520(d,p.u(s+8),s);break;
        default:
            p.call(fn,{p.u(s+8),s});
            throw std::logic_error("particles: draw function outside the 74E99C table");
        }
        p.put(0x8a8cecu+k*4u,r);
    }
    p.pop();
    p.call(0x408880u,{});
}
}
namespace particles_detail {
namespace {
struct Seen { std::uint32_t at,function;std::array<float,3> pos; };
std::vector<Seen>& history_41bc60(){static std::vector<Seen> h;return h;}
bool& history_valid_41bc60(){static bool v=false;return v;}
std::uint64_t& history_serial_41bc60(){static std::uint64_t s{};return s;}
}
void particles_history_take_41bc60(P& p){
    auto& h=history_41bc60();h.clear();history_valid_41bc60()=enhancements::display_frames();
    history_serial_41bc60()=enhancements::display_tick_serial();
    if(!history_valid_41bc60())return;
    for(std::uint32_t id=0;id<ParticleSourceCount;++id){
        const auto& src=p.at<ParticleSource>(source_address(id));
        if(src.state>=0||!src.buffer||!src.stride)continue;
        for(std::uint32_t k=0,a=src.buffer;k<src.slots;++k,a+=src.stride){
            const auto& q=p.at<Particle>(a);
            if(q.function&&q.state<0)h.push_back({a,q.function,{q.position[0],q.position[1],q.position[2]}});
        }
    }
}
void particles_history_blend_41bd10(P& p,float blend,ParticleBlend& out){
    out.moved.clear();
    // Only after a tick that ran 41BC60: in pause (ticks without it) the particles stay still.
    if(!(blend<1.0f)||!history_valid_41bc60()||history_serial_41bc60()!=enhancements::display_tick_serial())return;
    for(const auto& s:history_41bc60()){
        auto& q=p.at<Particle>(s.at);
        if(q.function!=s.function||q.state>=0)continue;
        std::array<float,3> now{q.position[0],q.position[1],q.position[2]};
        for(unsigned k=0;k<3;++k)q.position[k]=st(X(s.pos[k])+(X(now[k])-X(s.pos[k]))*X(blend));
        out.moved.push_back({s.at,now});
    }
}
void particles_history_restore_41bd10(P& p,const ParticleBlend& b){
    for(const auto& [at,pos]:b.moved){auto& q=p.at<Particle>(at);for(unsigned k=0;k<3;++k)q.position[k]=pos[k];}
}
}
// 41BD10 ParticleEfc_Disp.
void particles_display_41bd10(PcParticleContext& pc){
    if(OR2_ENV_ON("OR2_PARTICLES_DISABLE"))return;
    P p(pc);
    if(OR2_ENV_ON("OR2_PARTICLE_TRACE")){
        static unsigned frame=0;
        if(++frame%120u==1u)for(unsigned k=0;k<11;++k){
            const unsigned src=0x8a8d18u+k*0x84u,flags=p.u(src),type=flags&7u;
            if(std::int32_t(flags)>=0)continue;
            const unsigned stride=type==2?0x50u:type==3?0x5cu:0u;
            unsigned live=0;float largest=0;
            if(stride)for(unsigned i=0;i<p.u(src+4);++i){const unsigned q=p.u(src+8)+i*stride;
                if(p.i(q)<0){++live;largest=std::max(largest,p.f(q+(type==2?0x3cu:0x20u)));}}
            std::fprintf(stdout,"[particle-source] sample=%u slot=%u type=%u live=%u size=%.7g,%.7g largest=%.7g blend=%u,%u\n",
                frame,k,type,live,double(p.f(src+0x44)),double(p.f(src+0x48)),double(largest),p.u(src+0x70),p.u(src+0x74));
        }
    }
    if(!p.u(0x74fe7cu))return;
    if(!pc.device)throw std::logic_error("particles: display without device");
    D d(p,*pc.device);
    save_41b5c0(d);
    g_pc_gpu_zone=1;
    tire_mark_disp_486450(d);
    g_pc_gpu_zone=0;
    restore_41b7a0(d);
    save_41b5c0(d);
    ParticleBlend blended;particles_history_blend_41bd10(p,enhancements::display_blend(),blended);   // port: frame_rate
    try{particle_draw_418490(d);}catch(...){particles_history_restore_41bd10(p,blended);throw;}
    particles_history_restore_41bd10(p,blended);
    restore_41b7a0(d);
}
}
