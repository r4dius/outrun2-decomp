#pragma once
// game_selftest --services PC...: the runtime service cases (the race-end runtime's dispatcher:
// 4165F0, 447750, 495820 ...) against their translated originals, in the runtime's own context.
// Each trial builds a fresh NativeRuntimeContext; inside native_race_end_context_run the
// context's memory maps the native state at its PC addresses. Every writable region gets random
// contents (pointers into the writable regions, small numbers, floats), then the translated
// original runs (its services: the runtime's own), the memory is put back, the native service
// case runs; their EAX and every writable byte must agree.
//
// How to add service cases
// - Reference: the translations in tests/game_ref_tr.cpp (the same module as the other entries).
//   work/decomp/verify/gameref_all.sh regenerates it: every PC listed in
//   work/decomp/verify/service_entries_*.txt (one hex PC per line, `#` comments) becomes an entry
//   whose reference is its call-graph closure stopping at every service PC of the modules
//   (game_ref_list.py). Add a file service_entries_<runtime>.txt, run gameref_all.sh, rebuild
//   game_selftest, run work/decomp/verify/gssvc.sh PC... (SVC_SHOW=1 prints the both-threw errors,
//   SVC_WHERE=<addr> the region holding an address).
// - Context: the cases run through native_race_end_context_run (race_end_runtime.cpp), so
//   ctx.service is the race-end runtime's dispatcher. Cases of another dispatcher (native_car_select,
//   native_runtime's START services ...) need the same kind of hook in their runtime: a function
//   that runs a body with a PcRaceContext whose service answers their cases and whose memory maps
//   their state; then a branch here choosing the hook by PC list (service_entries_<runtime>.txt).
// - Native state that is not mapped at its PC address: map a view below (views), or a Mirror
//   (to_native / to_guest) when the native keeps it in another layout (7D2620, 7D6810).
// - Results unused by every caller: work/decomp/verify/eax_unused.py writes service_void.txt
//   (plus service_void_manual.txt, checked by hand); their EAX is not compared (SVC_VOID).
// - Argument and state domains the game keeps (453780 channel 1 / 2, 841BC9 < 16) are set after
//   the random fill, each with the call sites that prove it.
#include "platform/race_end_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include "platform/race_hud_runtime.hpp"
#include "platform/race_ghosts_runtime.hpp"
#include "platform/pc_network.hpp"
#include "platform/pc_scene_renderer.hpp"
#include <functional>
#include <memory>
#include <set>

namespace services_selftest {
using namespace outrun::platform;
namespace driving=outrun::driving;

// The native side of a case, by its dispatcher (the memory is the race-end context's in every
// case: run_end maps the START, mission and frontend state the cases read):
//   - the mission event callbacks 48B8F0 / 48B920 / 48B950 / 4970E0 (native_mission_event_invoke),
//   - the START scene owner's services (native_scene_owner_service: EAX + three arguments),
//   - the frontend welcome owner's services (native_welcome_service),
//   - the frontend loader 4E86E0 (native_frontend_loader_call),
//   - else the race-end runtime's own dispatcher (ctx.service).
// The camera path of 4857C0 (485590 / 484BD0): the services it calls get one answer on both sides
// (the native's PcRaceCameraInputs take the same values), the device calls (409E00 SetTransform)
// none; the ground probe 43EB60 is a fixed function of the point.
inline bool camera_answer(PcRaceMemory& m,driving::PcMatrixStack& ms,const PcRaceCall& q,std::uint32_t& eax){
    switch(q.pc){
    case 0x49b2d0u:eax=m.u16(0x8367bcu);return true;           // the race clock word
    case 0x55a930u:eax=0u;return true;                           // offline: no LAN session object
    case 0x46c480u:{float f=0.0f;std::memcpy(&eax,&f,4);outrun::platform::translated_note_st0(eax);return true;}   // the LAN shake (0)
    case 0x49eed0u:eax=m.u32(0x83daf4u);return true;
    case 0x487310u:eax=m.u32(0x82e7ecu);return true;
    case 0x4536f0u:eax=m.u32(0x7d6778u)&q.args[0];return true;
    case 0x43f9f0u:eax=m.u8(0x780270u);return true;
    case 0x44bea0u:eax=0x7d2da0u;return true;
    case 0x44bec0u:eax=0x7d3190u;return true;
    case 0x4493e0u:{                                             // the frame blend (x87): 4493E0 on 82E7D8 / 79FB4E / [799CA0]+1C / 634B34
        driving::PcCameraBlend b{m.i32(0x82e7d8u),m.u8(0x79fb4eu),0,m.f32(0x634b34u)};
        if((b.owner_flags_79fb4e&3u)==2u)b.owner_mode_799ca0_1c=m.i32(m.u32(0x799ca0u)+0x1cu);
        const float f=driving::camera_blend_4493e0(b);std::memcpy(&eax,&f,4);outrun::platform::translated_note_st0(eax);return true;}
    case 0x409e00u:eax=0u;return true;                           // SetTransform(slot): the device only
    case 0x409df0u:{                                             // 409DF0(slot): 410F90 copies the stack top to 95D860 + slot * 0x40
        const auto cur=ms.current();std::uint8_t* dst=m.at(0x95d860u+q.args[0]*0x40u,64,true);
        for(unsigned b=0;b<64;++b)dst[b]=cur.u8(b);eax=0u;return true;}
    case 0x43eb60u:{const std::uint32_t pt=q.args[1];if(m.mapped(pt,12))m.putf(pt+4u,m.f32(pt)*0.25f-m.f32(pt+8u)*0.125f);eax=1u;return true;}
    default:return false;
    }
}
inline std::uint32_t camera_4857c0_native(PcRaceContext& ctx){
    auto& m=ctx.m;
    const std::uint32_t cam=m.u32(0x79f574u),car=m.u32(0x799d18u);
    driving::Bytes camera=m.bytes(cam,0x3b4),vehicle=m.bytes(car,0x10f0);
    driving::PcRaceCameraInputs race{};
    race.car=vehicle;
    race.live_818fe8=m.bytes(0x818fe8u,0x818fe8u-0x818bb0u>0?0x5d0u:0x5d0u);
    race.live_818bb0=m.bytes(0x818bb0u,0x438u);race.live_813750=m.bytes(0x813750u,0x40u);
    race.timer_8367bc=m.u16(0x8367bcu);race.byte_7c24b8=m.u8(0x7c24b8u);race.network_7f9460_60=0u;
    static std::uint32_t crt;crt=12345u;race.crt_random_580f40=&crt;
    race.demo_round_83daf4=m.i32(0x83daf4u);race.steering_82e7ec=m.u32(0x82e7ecu);
    race.feature_mask_7d6778=m.u32(0x7d6778u);race.byte_780270=m.u8(0x780270u);
    race.area_matrix_7d2da0=m.bytes(0x7d2da0u,64);race.area_matrix_7d3190=m.bytes(0x7d3190u,64);
    race.ground_43eb60=[](driving::CourseProbe& p){p.y=p.x*0.25f-p.z*0.125f;};
    driving::PcCameraBlend blend{m.i32(0x82e7d8u),m.u8(0x79fb4eu),0,m.f32(0x634b34u)};
    if((blend.owner_flags_79fb4e&3u)==2u)blend.owner_mode_799ca0_1c=m.i32(m.u32(0x799ca0u)+0x1cu);
    const driving::PcCameraScreen screen{m.f32(0x740c8cu),m.f32(0x740c90u)};
    if(std::getenv("SVC_CAMDUMP")){std::fprintf(stderr,"cam %08X car %08X view %d:",cam,car,int(camera.i8(0x34a)));
        for(unsigned a:{0xf8u,0xfcu,0x100u,0x104u,0x108u,0x10cu,0x128u,0x12cu,0x130u,0x384u,0x388u,0x38cu,0x390u,0x394u,0x398u,0x39cu,0x3a0u,0x3a4u})std::fprintf(stderr," %X=%08X",a,camera.u32(a));
        std::fprintf(stderr,"\n");}
    driving::PcCameraDevice d;
    if(!camera_reset_4857c0_port(vehicle,camera,race,blend,ctx.matrices,screen,d))return 0u;
    // the stores in the PC memory as 409DF0 writes them: 95D860 + slot * 0x40, then 484BD0's
    // frustum 95BF40 and planes 95BF58
    for(const auto& st:d.stores)std::memcpy(m.at(0x95d860u+st.slot*0x40u,64,true),st.matrix.data(),64);
    std::memcpy(m.at(0x95bf40u,sizeof d.frustum_95bf40,true),d.frustum_95bf40.data(),sizeof d.frustum_95bf40);
    std::memcpy(m.at(0x95bf58u,sizeof d.planes_95bf58,true),d.planes_95bf58.data(),sizeof d.planes_95bf58);
    return 0u;
}
inline std::uint32_t native_case(NativeRuntimeContext& c,PcRaceContext& ctx,const PcRaceCall& k){
    switch(k.pc){
    case 0x4857c0u:return camera_4857c0_native(ctx);   // native_runtime forwards it to PcSceneRenderer::camera_reset_4857c0 = this port
    case 0x48b8f0u:case 0x48b920u:case 0x48b950u:case 0x4970e0u:
        if(!native_mission_event_invoke(c,k.pc))throw std::logic_error("not a mission callback");return 0u;
    case 0x452db0u:case 0x452e30u:case 0x477210u:case 0x49b390u:case 0x49b3c0u:case 0x49b420u:
    case 0x49b870u:case 0x4babe0u:case 0x4efaf0u:
        return native_scene_owner_service(c,k.pc,k.eax,{k.args[0],k.args[1],k.args[2]});
    case 0x4040f0u:case 0x4964b0u:
        return native_welcome_service(c,k.pc,k.args.data(),k.argc);
    case 0x4e86e0u:{std::uint32_t r=0;if(!native_frontend_loader_call(c,k.pc,r))throw std::logic_error("not a loader case");return r;}
    default:return ctx.service(k);
    }
}

// The dispatcher whose context runs a case: the traffic service cases
// (work/decomp/verify/service_entries_traffic.txt) in native_race_traffic_context_run (the traffic
// memory as in a race frame, ctx.service = the traffic Run), every other one in the race end's.
using ContextRun=bool(*)(NativeRuntimeContext&,const std::function<void(PcRaceContext&)>&);
inline ContextRun context_run(std::uint32_t pc){
    switch(pc){
    case 0x44b750u:case 0x45c450u:case 0x45c460u:case 0x483e90u:case 0x495880u:case 0x496390u:case 0x4a20f0u:case 0x4a2120u:
        return native_race_traffic_context_run;
    default:return native_race_end_context_run;
    }
}

struct Side { std::uint32_t eax{};bool threw{};std::string error;std::vector<std::vector<std::uint8_t>> after; };

inline std::string region_diff(const std::vector<PcRaceMemory::Region>& rs,const std::vector<std::size_t>& w,
                               const std::vector<std::vector<std::uint8_t>>& a,const std::vector<std::vector<std::uint8_t>>& b){
    for(std::size_t i=0;i<w.size();++i){
        const auto& r=rs[w[i]];
        for(std::size_t k=0;k<a[i].size()&&k<b[i].size();++k)if(a[i][k]!=b[i][k]){
            char t[200];const std::size_t w4=k&~std::size_t(3);std::uint32_t x=0,y=0;
            if(w4+4<=a[i].size()){std::memcpy(&x,a[i].data()+w4,4);std::memcpy(&y,b[i].data()+w4,4);}
            float fx,fy;std::memcpy(&fx,&x,4);std::memcpy(&fy,&y,4);
            std::snprintf(t,sizeof t,"%08X translated %02X native %02X (word %08X: %08X %g / %08X %g)",unsigned(r.base+k),a[i][k],b[i][k],unsigned(r.base+w4),x,double(fx),y,double(fy));return t;}
    }
    return {};
}

template<class EntryFns,class RefModule>
int run(const std::vector<std::uint32_t>& pcs,unsigned trials,const std::map<std::uint32_t,std::uint32_t>& pops,
        EntryFns&& entry_functions,RefModule&& ref_module){
    int bad=0;
    std::set<std::uint32_t> unused_eax;   // SVC_VOID: the PCs no caller reads the result of (eax_unused.py)
    if(const char* f=std::getenv("SVC_VOID"))if(std::FILE* fp=std::fopen(f,"r")){unsigned a;while(std::fscanf(fp,"%x",&a)==1)unused_eax.insert(a);std::fclose(fp);}
    for(const auto pc:pcs){
        if(!translated_has(ref_module(),pc)){std::printf("%06X NOT TRANSLATED (no reference)\n",pc);continue;}
        unsigned same=0,both=0,skipped=0;std::string report;
        for(unsigned t=0;t<trials&&report.empty();++t){
            Rng r{pc*0x9e3779b97f4a7c15ull+t*7919u};
            auto c=std::make_unique<NativeRuntimeContext>();
            Side tr,nv;
            const bool ran=context_run(pc)(*c,[&](PcRaceContext& ctx){
                auto& m=ctx.m;
                std::vector<std::size_t> w;
                // Native state run_end does not map at its PC address but the service cases read
                // (byte mirrors of the PC blocks): mapped for the comparison, both sides then see
                // the same bytes.
                const auto views_mark=m.mark();(void)views_mark;
                {auto& hud=native_race_hud(*c);
                 m.map(0x7f1900u,hud.navi.g7f1900.data(),hud.navi.g7f1900.size());
                 m.map(0x842800u,hud.navi.g842800.data(),hud.navi.g842800.size());
                 m.map(0x688b00u,hud.navi.g688b00.data(),hud.navi.g688b00.size());
                 m.map(RaceSoundState::base,c->race.sound.state.block.data(),c->race.sound.state.block.size());
                 m.map(0x80fb04u,reinterpret_cast<std::uint8_t*>(&c->mission.racers.count_80fb04),4);
                 native_network_map_shared(*c,m);                 // 7D68AC session, 7F1888 manager... (LAN race end)
                 native_race_ghosts(*c).map(m);                // 7F9224 records (465F70 / 466190)
                 m.map(0x841ac0u,c->vehicle_creation.object.data(),c->vehicle_creation.object.size());   // 841AC0 queue (49FA60 / 49FA80)
                 m.map(0x836718u,reinterpret_cast<std::uint8_t*>(&c->start_mode.scene_owner_stage),4);}
                // Byte mirrors of state the native keeps in another layout: to_native before each run
                // (the mirror bytes are the state both sides start from), to_guest after the native run.
                struct Mirror { std::uint32_t base;std::vector<std::uint8_t> bytes;
                    std::function<void(const std::vector<std::uint8_t>&)> to_native;std::function<void(std::vector<std::uint8_t>&)> to_guest; };
                std::vector<Mirror> mirrors;
                auto& end=native_race_end(*c);
                mirrors.push_back({0x7d2620u,std::vector<std::uint8_t>(9u*0xcu),   // 448FD0 handlers: 7D2620 + layer * 0xC
                    [&](const std::vector<std::uint8_t>& b){for(unsigned l=0;l<9u;++l)std::memcpy(&end.callbacks_7d2620[l],b.data()+l*0xcu,4);},
                    [&](std::vector<std::uint8_t>& b){for(unsigned l=0;l<9u;++l)std::memcpy(b.data()+l*0xcu,&end.callbacks_7d2620[l],4);}});
                auto& an=c->race.car_world.analog_7d6810;                         // 7D6810: 7 channels of 0x10 (+4 current, +8 previous, +C edge)
                mirrors.push_back({0x7d6810u,std::vector<std::uint8_t>(0x70u),
                    [&](const std::vector<std::uint8_t>& b){for(unsigned k=0;k<7u;++k){std::memcpy(&an.current[k],b.data()+k*0x10u+4u,4);std::memcpy(&an.previous[k],b.data()+k*0x10u+8u,4);}
                        std::memcpy(&an.accel_edge_1c,b.data()+0x1cu,4);std::memcpy(&an.brake_edge_2c,b.data()+0x2cu,4);},
                    [&](std::vector<std::uint8_t>& b){for(unsigned k=0;k<7u;++k){std::memcpy(b.data()+k*0x10u+4u,&an.current[k],4);std::memcpy(b.data()+k*0x10u+8u,&an.previous[k],4);}
                        std::memcpy(b.data()+0x1cu,&an.accel_edge_1c,4);std::memcpy(b.data()+0x2cu,&an.brake_edge_2c,4);}});
                // the traffic context's state kept in another layout (Mass decomp, 2026-10-10): the variant
                // [780258], the selected race record [83637C] (a PC pointer, the native an index: 0 / -1 =
                // none on both sides) and the stage progress history 680BD0 (count) / 841B50.. (position,
                // offset u16 pairs, 30 entries)
                mirrors.push_back({0x780258u,std::vector<std::uint8_t>(4u),
                    [&](const std::vector<std::uint8_t>& b){std::memcpy(&c->game_mode.game_variant,b.data(),4);},
                    [&](std::vector<std::uint8_t>& b){std::memcpy(b.data(),&c->game_mode.game_variant,4);}});
                mirrors.push_back({0x83637cu,std::vector<std::uint8_t>(4u),
                    [&](const std::vector<std::uint8_t>&){c->mission.manager.record_83637c=-1;},
                    [&](std::vector<std::uint8_t>& b){const std::uint32_t z=0;std::memcpy(b.data(),&z,4);}});
                auto& hist=c->race.car_world.progress_680bd0;
                mirrors.push_back({0x680bd0u,std::vector<std::uint8_t>(4u),
                    [&](const std::vector<std::uint8_t>& b){std::memcpy(&hist.count,b.data(),4);},
                    [&](std::vector<std::uint8_t>& b){std::memcpy(b.data(),&hist.count,4);}});
                mirrors.push_back({0x841b50u,std::vector<std::uint8_t>(30u*4u),
                    [&](const std::vector<std::uint8_t>& b){for(unsigned i=0;i<30u;++i){std::memcpy(&hist.position[i],b.data()+i*4u,2);std::memcpy(&hist.offset[i],b.data()+i*4u+2u,2);}},
                    [&](std::vector<std::uint8_t>& b){for(unsigned i=0;i<30u;++i){std::memcpy(b.data()+i*4u,&hist.position[i],2);std::memcpy(b.data()+i*4u+2u,&hist.offset[i],2);}}});
                // a mirror whose address the context already maps (the traffic memory's own copy) syncs
                // through those guest bytes instead of its own block
                std::vector<bool> shared(mirrors.size());
                for(std::size_t i=0;i<mirrors.size();++i){auto& mi=mirrors[i];
                    if(!m.mapped(mi.base,1))m.map(mi.base,mi.bytes.data(),mi.bytes.size());
                    else shared[i]=m.mapped(mi.base,mi.bytes.size());}
                // 4857C0 runs on the camera work [79F574] and the car [799D18]: the race-end context maps
                // both; the live view tables 818BB0..819xxx / 813750, the device matrices 95D860 and the
                // frustum 95BF40 / planes 95BF58, the screen 740C8C, 82E7D8 / 82E7EC / 7D6778 / 83DAF4
                // get scratch blocks here when nothing maps them.
                std::vector<std::vector<std::uint8_t>> scratch;
                const bool camera_path=pc==0x4857c0u;
                if(camera_path)for(auto [a,n]:{std::pair<std::uint32_t,std::uint32_t>{0x818bb0u,0x1000u},{0x819530u,0x200u},{0x813750u,0x40u},{0x95d860u,0x280u},{0x95bf40u,0x58u},
                        {0x740c8cu,8u},{0x82e7d8u,4u},{0x82e7ecu,4u},{0x7d6778u,4u},{0x83daf4u,4u},{0x8367bcu,4u},{0x780270u,4u},{0x79fb4eu,1u},{0x7d2da0u,64u},{0x7d3190u,64u}})
                    if(!m.mapped(a,1)){scratch.emplace_back(n);m.map(a,scratch.back().data(),n);}
                auto mirrors_to_native=[&]{for(std::size_t i=0;i<mirrors.size();++i){auto& mi=mirrors[i];
                    if(shared[i])std::memcpy(mi.bytes.data(),m.at(mi.base,mi.bytes.size()),mi.bytes.size());
                    mi.to_native(mi.bytes);}};
                auto mirrors_to_guest=[&]{for(std::size_t i=0;i<mirrors.size();++i){auto& mi=mirrors[i];mi.to_guest(mi.bytes);
                    if(shared[i])std::memcpy(m.at(mi.base,mi.bytes.size(),true),mi.bytes.data(),mi.bytes.size());}};
                // run_end's own stack copies of read-only words (variant 780258, preset, 78026C...)
                // keep the context's values: only the views of the native state are randomised
                const char probe=0;const auto here=reinterpret_cast<std::uintptr_t>(&probe);
                auto on_stack=[&](const std::uint8_t* d){const auto a=reinterpret_cast<std::uintptr_t>(d);return a>here&&a<here+0x100000u;};
                for(std::size_t i=0;i<m.regions().size();++i){const auto& rg=m.regions()[i];if(rg.writable&&rg.size&&rg.data&&!on_stack(rg.data))w.push_back(i);}
                auto pointer=[&]{const auto& rg=m.regions()[w[r.next()%w.size()]];return rg.base+std::uint32_t((r.next()%std::max<std::size_t>(rg.size/4u,1u))*4u);};
                auto value=[&]()->std::uint32_t{const std::uint32_t k=r.next()%8u;
                    if(k<3u&&!w.empty())return pointer();
                    if(k<6u)return r.next()%16u;
                    if(k<7u){float f=float(std::int32_t(r.next()%2000u)-1000)/16.f;std::uint32_t u;std::memcpy(&u,&f,4);return u;}
                    return r.next();};
                // the traffic context's racer table pointers (80FB00 / +1C / +20 / +30: the synthetic
                // tables racers_out checks) keep their values: random words there latch the context
                std::vector<std::pair<std::uint32_t,std::uint32_t>> kept;
                for(std::uint32_t a:{0x80fb00u,0x80fb1cu,0x80fb20u,0x80fb30u})if(m.mapped(a,4))kept.push_back({a,m.u32(a)});
                for(auto i:w){const auto& rg=m.regions()[i];
                    for(std::size_t k=0;k+4u<=rg.size;k+=4u){const std::uint32_t v=value();std::memcpy(rg.data+k,&v,4);}}
                for(const auto& [a,v]:kept)m.put32(a,v);
                // state domains the game keeps (documented in gscap-results.md): the creation queue's
                // count 841BC9 stays inside its sixteen records (49FA60 resets it at each START, at
                // most eight cars are appended)
                if(m.mapped(0x841bc9u,1))m.put8(0x841bc9u,std::uint8_t(r.next()%16u));
                // the traffic mirrors' domains: a game variant 0..9, no selected record, at most 30
                // history entries
                for(const auto& mi:mirrors){
                    if(mi.base==0x780258u)m.put32(0x780258u,std::uint32_t(r.next()%10u));
                    if(mi.base==0x83637cu)m.put32(0x83637cu,0u);
                    if(mi.base==0x680bd0u)m.put32(0x680bd0u,std::uint32_t(r.next()%30u));}
                mirrors_to_native();
                if(const char* q=std::getenv("SVC_WHERE")){const auto a=std::uint32_t(std::strtoul(q,nullptr,16));
                    for(const auto& rg:m.regions())if(a>=rg.base&&a<rg.base+rg.size)std::fprintf(stderr,"SVC_WHERE %08X: region %08X+%zX %s%s\n",a,rg.base,rg.size,rg.writable?"rw":"ro",on_stack(rg.data)?" (stack copy)":"");}
                PcRaceCall k{};k.pc=pc;k.argc=pops.count(pc)&&pops.at(pc)?pops.at(pc)/4u:8u;
                k.ecx=value();k.eax=value();for(unsigned i=0;i<8;++i)k.args[i]=value();
                // thiscall objects the cases expect (the record tables 7B17F8, the C2C manager 7F9460)
                switch(pc){case 0x447750u:case 0x4478f0u:case 0x447a60u:case 0x447c10u:k.ecx=0x7b17f8u;break;
                    case 0x46c420u:case 0x46c440u:k.ecx=0x7f9460u;break;default:break;}
                // argument domains the EXE's call sites use (every caller pushes these constants)
                if(pc==0x453780u)k.args[0]=1u+(r.next()&1u);   // 453780(1 / 2): the four call sites push 1 or 2
                if(camera_path){
                    // the screen 740C8C / 740C90: the EXE ranges map the .data 640 x 480
                    m.put32(0x79f574u,0x79fe10u);}                                    // the CAMERA event work
                // the matrix stack: both runs start from the same one
                const std::vector<std::uint8_t> mstack(ctx.matrices.storage.data(),ctx.matrices.storage.data()+ctx.matrices.storage.size());
                const auto moff=ctx.matrices.current_offset;const auto mdepth=ctx.matrices.depth;
                auto mrestore=[&]{std::memcpy(ctx.matrices.storage.data(),mstack.data(),mstack.size());ctx.matrices.current_offset=moff;ctx.matrices.depth=mdepth;};
                std::vector<std::vector<std::uint8_t>> snap;for(auto i:w){const auto& rg=m.regions()[i];snap.emplace_back(rg.data,rg.data+rg.size);}
                auto take=[&](Side& s){for(auto i:w){const auto& rg=m.regions()[i];s.after.emplace_back(rg.data,rg.data+rg.size);}};
                auto restore=[&]{for(std::size_t j=0;j<w.size();++j){const auto& rg=m.regions()[w[j]];std::memcpy(rg.data,snap[j].data(),rg.size);}};
                // the translated original (its stack and thread block mapped for its run only)
                {std::vector<std::uint8_t> stack(TranslatedStackSize,0),locals(0x100000u,0);
                 const auto mark=m.mark();m.map(TranslatedStackBase,stack.data(),stack.size());m.map(0x7ff00000u,locals.data(),locals.size());
                 std::uint32_t crt=12345u;
                 try{const auto functions=entry_functions(pc);
                     TranslatedModule mod=ref_module();mod.functions=functions.data();mod.matrices=&ctx.matrices;mod.crt_random=&crt;mod.fs_base=0x7fff0000u;
                     const std::vector<std::uint32_t> args(k.args.begin(),k.args.begin()+k.argc);
                     PcRaceService svc=[&](const PcRaceCall& q)->std::uint32_t{
                         // the save files (406C50 write, 406DB0 exists, 406E50 read): no file system here,
                         // both sides skip the file itself (the native case writes it only with a save directory)
                         if(q.pc==0x406c50u||q.pc==0x406db0u||q.pc==0x406e50u)return 0u;
                         if(camera_path){std::uint32_t a=0;if(camera_answer(m,ctx.matrices,q,a))return a;}
                         return ctx.service(q);};
                     tr.eax=translated_call_list(m,svc,mod,pc,TranslatedRegisters{k.eax,k.ecx,0,0,0,0},args);}
                 catch(const std::exception& x){tr.threw=true;tr.error=x.what();}
                 catch(...){tr.threw=true;tr.error="non-standard exception";}
                 m.release(mark);}
                take(tr);restore();mirrors_to_native();mrestore();
                try{nv.eax=native_case(*c,ctx,k);}
                catch(const std::exception& x){nv.threw=true;nv.error=x.what();}
                catch(...){nv.threw=true;nv.error="non-standard exception";}
                mirrors_to_guest();take(nv);
                if(camera_path&&std::getenv("SVC_CAMDUMP")){   // the view matrix +140 and the angles / eye after both runs
                    for(const Side* sd:{&tr,&nv})for(std::size_t j=0;j<w.size();++j){const auto& rg=m.regions()[w[j]];
                        if(0x79fe10u>=rg.base&&0x79fe10u+0x3b4u<=rg.base+rg.size){const std::uint8_t* b=sd->after[j].data()+(0x79fe10u-rg.base);
                            std::fprintf(stderr,"%s:",sd==&tr?"tr":"nv");for(unsigned a=0x128;a<0x180;a+=4){std::uint32_t v;std::memcpy(&v,b+a,4);std::fprintf(stderr," %X=%08X",a,v);}
                            std::fprintf(stderr,"\n");}}}
                if(tr.threw&&nv.threw){++both;if(std::getenv("SVC_SHOW"))std::fprintf(stderr,"%06X trial %u both threw: %s / %s\n",unsigned(pc),t,tr.error.c_str(),nv.error.c_str());return;}
                char t2[400];
                if(tr.threw!=nv.threw){std::snprintf(t2,sizeof t2,"trial %u: translated %s / native %s",t,tr.threw?tr.error.c_str():"returned",nv.threw?nv.error.c_str():"returned");report=t2;return;}
                if(!unused_eax.count(pc)&&tr.eax!=nv.eax){std::snprintf(t2,sizeof t2,"trial %u: EAX translated %08X native %08X",t,tr.eax,nv.eax);report=t2;return;}
                const auto d=region_diff(m.regions(),w,tr.after,nv.after);
                if(!d.empty()){report="trial "+std::to_string(t)+": memory "+d;return;}
                ++same;});
            if(!ran&&report.empty()&&!same&&!both)++skipped;
        }
        if(!report.empty()){++bad;std::printf("%06X DIFF %s\n",pc,report.c_str());}
        else std::printf("%06X %s (%u equal, %u both threw%s)\n",pc,same?"ok":"GAP",same,both,skipped?", context faulted":"");
    }
    return bad?1:0;
}
}
