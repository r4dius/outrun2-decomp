// game_selftest adapters: native modules that don't take a PcRaceContext (their own state structs
// and service interfaces) run over the selftest's PcRaceMemory. Each adapter copies the module state
// from the PC addresses it mirrors, gives the native code views into the same memory, answers its
// service interface through the selftest's recorded mock (the same PcRaceCall stream the translated
// original produces) and writes the state back, so memory, service calls and EAX compare as for the
// PcRaceContext modules (work/decomp/verify/game_extra.py lists the entries).
#pragma once
#include "platform/race_area.hpp"
#include "platform/race_sound.hpp"
#include "platform/race_hud_navi.hpp"
#include "platform/frontend_sprites.hpp"
#include <stdexcept>
#include <string>
#include <vector>
#include <array>
#include <cstdio>
#include <cstring>
#include <initializer_list>
namespace outrun::platform::selftest {
inline std::uint32_t service(PcRaceContext& c,std::uint32_t pc,std::initializer_list<std::uint32_t> args){
    PcRaceCall k{};k.pc=pc;k.argc=std::uint32_t(args.size());
    std::uint32_t i=0;for(auto a:args)k.args[i++]=a;
    return c.service(k);
}
inline float bits(std::uint32_t v){float f;std::memcpy(&f,&v,4);return f;}
// The bytes mapped from pc on (at most max): a view's size.
inline std::size_t extent(const PcRaceMemory& m,std::uint32_t pc,std::size_t max=0x2000u){
    std::size_t n=max;
    while(n&&!m.mapped(pc,n))n>>=1;
    return n;
}

// ---- race_sound (event 383 SOUND: state 955AE0..956467, RaceSoundServices) ----
struct SoundServices final : RaceSoundServices {
    PcRaceContext& c;
    explicit SoundServices(PcRaceContext& ctx):c(ctx){}
    std::uint32_t s(std::uint32_t pc,std::initializer_list<std::uint32_t> a={}){return service(c,pc,a);}
    std::int32_t pc_44dc50(std::uint32_t key)override{return std::int32_t(s(0x44dc50u,{key}));}
    std::uint32_t pc_44c940(std::uint32_t key)override{return s(0x44c940u,{key});}
    std::uint16_t pc_44dd60(std::uint32_t key,std::uint32_t side)override{return std::uint16_t(s(0x44dd60u,{key,side}));}
    std::uint16_t pc_44dd90(std::uint32_t key,std::uint32_t side)override{return std::uint16_t(s(0x44dd90u,{key,side}));}
    std::uint8_t pc_44b7b0(std::uint32_t arg)override{return std::uint8_t(s(0x44b7b0u,{arg}));}
    std::uint32_t pc_44b800()override{return s(0x44b800u);}
    std::uint32_t pc_450570()override{return s(0x450570u);}
    std::uint8_t pc_48b310()override{return std::uint8_t(s(0x48b310u));}
    std::uint8_t pc_48b350()override{return std::uint8_t(s(0x48b350u));}
    std::uint8_t pc_48b1c0()override{return std::uint8_t(s(0x48b1c0u));}
    std::uint8_t pc_43f9c0()override{return std::uint8_t(s(0x43f9c0u));}
    std::uint32_t pc_55a930()override{return s(0x55a930u);}
    void pc_42eff0(std::uint32_t channel,std::uint32_t value,std::uint32_t code)override{s(0x42eff0u,{channel,value,code});}
    void pc_42f0d0(std::uint32_t command)override{s(0x42f0d0u,{command});}
    void pc_427630()override{s(0x427630u);}
};
template<class F> std::uint32_t sound(PcRaceContext& c,F&& f){
    auto& m=c.m;
    RaceSoundState st;
    st.outside=[&m](std::uint32_t pc,std::size_t n,bool w){return m.at(pc,std::uint32_t(n),w);};   // the PC follows any pointer
    std::memcpy(st.block.data(),m.at(RaceSoundState::base,st.block.size()),st.block.size());
    st.cheer_95b208=m.u32(0x95b208u);st.cheer_95b20c=m.u32(0x95b20cu);
    st.counter_98abd0=m.u32(0x98abd0u);std::memcpy(&st.phase_98abd4,m.at(0x98abd4u,4),4);
    st.surface_780024=m.u32(0x780024u);st.surface_780028=m.u32(0x780028u);
    RaceSoundWorld w;
    w.enabled_95b248=m.u8(0x95b248u);w.mode_78026c=m.i32(0x78026cu);
    w.event_flags_79fb48=m.at(0x79fb48u,0x180u);
    auto view=[&](std::uint32_t pc)->RaceSoundView{const auto n=extent(m,pc);return {pc,n?m.at(pc,n,true):nullptr,n};};
    for(std::uint32_t id=0;id<32u;++id)w.event_work[id]=view(m.u32(0x799b38u+id*0x3cu));
    w.car_82e7f0=view(0x82e7f0u);
    if(w.event_work[8].size>=0x2b8u)w.params=view(m.u32(w.event_work[8].pc+0x2b4u));
    w.distance_802af0=reinterpret_cast<const float*>(m.at(0x802af0u,0x100u));w.distance_count=0x40u;
    SoundServices s{c};
    struct Back{PcRaceMemory& m;RaceSoundState& st;~Back(){
        std::memcpy(m.at(RaceSoundState::base,st.block.size(),true),st.block.data(),st.block.size());
        m.put32(0x95b208u,st.cheer_95b208);m.put32(0x95b20cu,st.cheer_95b20c);
        m.put32(0x98abd0u,st.counter_98abd0);std::memcpy(m.at(0x98abd4u,4,true),&st.phase_98abd4,4);
        m.put32(0x780024u,st.surface_780024);m.put32(0x780028u,st.surface_780028);}} back{m,st};
    return f(st,w,s);
}

// ---- sprite pool (428320 / 428460 / 4285A0 / 428800 / 428880 / 4287B0) ----
// Modules that keep their SPRANI instances in the native FrontendSprites pool (kind 3 entries): the
// native run uses pool[1]; the translated original's calls of those PCs run on pool[0] with the same
// semantics (not recorded as service calls); the two pools must end equal.
inline FrontendSprites g_pools[2];
inline void reset_pools(){
    std::vector<FrontendSpriteTiming> scenes(64);
    for(std::size_t i=0;i<scenes.size();++i){scenes[i].frames=float(8+i%5);scenes[i].rate=1.0f;}
    for(auto& p:g_pools){p=FrontendSprites{};for(std::uint32_t b=0x20u;b<0x4bu;++b)p.bind_timing(b,scenes);}
}
inline bool pool_service(FrontendSprites& p,const PcRaceMemory& m,const PcRaceCall& k,std::uint32_t& eax){
    const auto* a=k.args.data();eax=0u;
    switch(k.pc){
    case 0x428320u:eax=p.create(a[0],a[1],a[2],-1,-1,false,m.u32(0x95b214u));return true;
    case 0x428460u:eax=p.create(a[0],a[1],a[2],std::int32_t(a[3]),std::int32_t(a[4]),true,m.u32(0x95b214u));return true;
    case 0x4285a0u:if(a[0]<FrontendSprites::Count)p.release(a[0]);return true;
    case 0x428800u:if(std::int32_t(a[0])>=0)p.set_speed(a[0],bits(a[1]));return true;
    case 0x428880u:eax=std::int32_t(a[0])<0?0u:p.status(a[0]);return true;
    case 0x4287b0u:{
        if(a[0]>=FrontendSprites::Count)return true;
        std::array<float,16> mat{};for(std::uint32_t w=0;w<16;++w)mat[w]=m.f32(a[1]+w*4);
        p.set_matrix(a[0],mat);return true;}
    default:return false;
    }
}
inline std::string pool_diff(){
    const auto& a=g_pools[0].instances();const auto& b=g_pools[1].instances();
    for(std::size_t i=0;i<a.size();++i){
        const auto& x=a[i];const auto& y=b[i];
        if(x.allocated!=y.allocated||(x.allocated&&(x.token!=y.token||x.mode!=y.mode||x.status!=y.status||x.pause_domain!=y.pause_domain||
           std::memcmp(&x.frame,&y.frame,4)||std::memcmp(&x.first,&y.first,4)||std::memcmp(&x.last,&y.last,4)||
           std::memcmp(&x.speed,&y.speed,4)||std::memcmp(x.matrix.data(),y.matrix.data(),64)||x.id_2c!=y.id_2c)))
            return "sprite instance "+std::to_string(i)+" differs";
    }
    return {};
}
// A trial the adapter can't run (a boundary the native module takes as a callback the selftest
// doesn't provide): counted like "both threw".
struct Skip : std::runtime_error { using std::runtime_error::runtime_error; };

// ---- race_hud_navi (event function NAVI_PUB: NaviPubServices) ----
// Draws (RaceHudDraw) and sounds (424940) are replayed as service calls after the run; kind 3
// compares the calls per PC in order (their interleaving with the other services is not kept).
template<class F> std::uint32_t navi(PcRaceContext& c,F&& f){
    NaviPubServices s;
    std::vector<RaceHudDraw> draws;std::vector<std::uint32_t> sounds;
    s.m=&c.m;s.sprites=&g_pools[1];s.pause_95b214=c.m.u32(0x95b214u);s.matrices=&c.matrices;
    s.draws=&draws;s.sounds=&sounds;
    struct U{PcRaceContext& c;} u{c};
    s.user=&u;s.ground_43eb60=[](void*,std::uint32_t,driving::CourseProbe&,std::uint32_t&){return false;};
    s.heart_user=&u;s.heart=[](void* p,std::uint32_t pc){service(static_cast<U*>(p)->c,pc,{});return true;};
    // 45A2B0 runs as the original (the plain Steam code) in the reference; its LAN branch (mode 16,
    // variants 3 / 4) is the network module: not provided (45A2D6 skips the trial).
    s.lan_user=&u;s.lan_rank=[](void*,std::uint8_t,std::uint32_t&){return false;};
    const bool ok=f(s);
    for(const auto& d:draws){
        PcRaceCall k{};k.pc=d.pc;k.argc=std::uint32_t(d.args.size());
        for(std::size_t i=0;i<d.args.size();++i)k.args[i]=d.args[i];
        c.service(k);
    }
    for(const auto id:sounds)service(c,0x424940u,{id});
    if(!ok){
        char t[80];std::snprintf(t,sizeof t,"navi: missing %06X (unmapped %08X)",unsigned(s.missing),unsigned(s.fault));
        if(s.missing==0x43eb60u||s.missing==0x465eb0u||s.missing==0x45a2d6u)throw Skip(t);   // ground query / LAN text / LAN rank: not provided
        throw std::runtime_error(t);
    }
    return 0u;
}
}
