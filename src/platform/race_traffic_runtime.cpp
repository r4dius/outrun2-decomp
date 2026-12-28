#include "platform/pc_scene_services.hpp"
#include "platform/pc_effect_pipeline.hpp"
#include "platform/pc_render_texture_state.hpp"
#include "platform/pc_render_raster.hpp"
#include "platform/pc_effect_transforms.hpp"
#include "platform/pc_render_viewport.hpp"
#include "system/runtime_attribution.hpp"
#include "system/dev_hooks.hpp"
#include "enhancements/frame_rate.hpp"
#include "system/port_fault.hpp"
#include "system/fault_log.hpp"
#include "platform/bulk_fallback.hpp"
#include "platform/race_traffic_runtime.hpp"
#include "platform/race_requests.hpp"
#include <memory>
#include <optional>
#include <utility>
#include <map>
#include <set>
#include "platform/translated_crt.hpp"   // the request manager's heap
#include "system/exe_image.hpp"           // the request manager's .data 64F000
#include "platform/title_owner.hpp"          // 465160 sprite resources (request objects)
#include "platform/frontend_ui_resources.hpp"
#include "platform/native_runtime.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/race_manager_runtime.hpp"
#include "platform/native_race_effects.hpp"
#include "platform/race_player_car.hpp"
#include "platform/vehicle_constructor.hpp"
#include "platform/vehicle_body_init.hpp"
#include "platform/frontend_profiles.hpp"
#include "driving/pc_transmission.hpp"
#include "driving/pc_car_services.hpp"
#include "driving/pc_camera.hpp"
#include "platform/race_ghosts.hpp"
#include "platform/race_ghosts_runtime.hpp"
#include "platform/race_hud_navi.hpp"
#include "platform/race_hud_runtime.hpp"
#include "platform/race_goal_camera.hpp"   // 43D920 (the requests' lateral_place)
#include "platform/sprite_2d_runtime.hpp"   // 42D0C0 (the photo HUD quads)
#include "platform/race_end_runtime.hpp"   // 84BCF8 miles word (4F2B20)
#include "platform/pc_address_view.hpp"
#include "platform/retail_asset_store.hpp"
#include "driving/pc_common_control.hpp"
#include "driving/pc_x87.hpp"
#include "driving/pc_crash.hpp"
#include "driving/pc_wrecker.hpp"
#include "driving/pc_course_query.hpp"
#include "driving/pc_course_world.hpp"
#include "driving/pc_wall_geometry.hpp"
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_render_flush.hpp"
#include "platform/pc_typed_2d.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <cstddef>
#include "system/perf.hpp"
#include "platform/gameplay_diagnostics.hpp"   // OR2_TRAFFIC_REUSE_FULL_KEY (diag reference)
#include "platform/glue_serial.hpp"   // the traffic memory kept between dispatches
#include "platform/structural_cpu_trials.hpp"
#include "platform/race_translated.hpp"
#include "platform/pc_network.hpp"
#include "platform/race_variant_owners.hpp"
#include <cstdlib>
#include <stdexcept>
#include "driving/service_hole.hpp"
namespace outrun::platform {
struct NativeRaceTraffic::PhotoObjects::NativeTarget {
    render::typed::Resources* owner{};
    render::typed::TargetHandle target;
    std::uint32_t sampled_token{};

    ~NativeTarget(){
        auto& backend=render::typed::backend();
        if(sampled_token){
            if(!backend.texture_tokens.find(sampled_token))return;
            backend.texture_tokens.release(sampled_token);
        }
        if(target.valid()&&owner==backend.resources.load(std::memory_order_acquire))owner->release(target);
    }
};
// Common runtime repair of 479580's uninitialized 43E6C0 query record.
// Resolve real corners with 43E570; the raw original primitives remain unchanged.
bool traffic_course_width_query(const driving::CourseCollisionTables& tables,driving::Bytes request,
                                driving::Bytes output,std::int32_t hint){
    request.check(0,10);output.check(0,0x58);
    for(unsigned offset=0;offset<0x58;offset+=4)output.put32(offset,0);
    return driving::course_run_geometry_43e570(tables,request,output,hint);
}

bool native_mission_type4_4962a0(const NativeRuntimeContext&);
extern const TranslatedFunction network_cars_functions[];
extern const TranslatedCodeData network_cars_code_data[];
namespace {
template<std::size_t Block,std::size_t... Indices>
std::array<driving::Bytes,sizeof...(Indices)> road_sample_blocks(driving::Bytes data,std::index_sequence<Indices...>){
    return {data.sub(Indices*Block,Block)...};
}
// Synthetic PC addresses of the racer setup tables ([80FB00] / [80FB1C] / [80FB20] / [80FB30]).
constexpr std::uint32_t RacersBase=NativeTrafficRacersBase,Table1cBase=0x5d100000u,Table20Base=0x5d200000u,Table30Base=0x5d300000u;
std::string hex(std::uint32_t v){char t[16];std::snprintf(t,sizeof t,"%X",v);return t;}
struct TrafficUnported : std::runtime_error {
    std::uint32_t pc;
    TrafficUnported(std::uint32_t p,const std::string& why):std::runtime_error("PC "+hex(p)+": "+why),pc(p){}
};
void put32(std::uint8_t* p,std::uint32_t v){std::memcpy(p,&v,4);}
std::uint32_t get32(const std::uint8_t* p){std::uint32_t v;std::memcpy(&v,p,4);return v;}
// Event records 799B30 (+0x3C each) and flags 79FB48 as the PC lays them out.
void mirror_events(NativeRuntimeContext& c,NativeRaceTraffic& t){
    OR2_PERF_ZONE("traffic mirror_events");
    for(std::uint32_t id=0;id<410u;++id){
        const auto& s=c.event_state.slots[id];auto* b=t.events_799b30.data()+id*0x3cu;
        // descriptor_token..aux38: fifteen consecutive words in record order (+00..+38)
        static_assert(offsetof(driving::PcEventSlot,aux38)-offsetof(driving::PcEventSlot,descriptor_token)==0x38,"PcEventSlot record words");
        std::memcpy(b,&s.descriptor_token,0x3c);
        if(id<t.flags_79fb48.size())t.flags_79fb48[id]=s.flags;
    }
}
// The racer setup words 80FB00..80FB4F <-> RacerSetupState.
void racers_in(NativeRuntimeContext& c,NativeRaceTraffic& t){
    auto& r=c.mission.racers;auto* b=t.racers_80fb00.data();
    put32(b,r.racers_80fb00.empty()?0u:RacersBase);put32(b+4,r.count_80fb04);b[8]=r.flag_80fb08;b[9]=r.flag_80fb09;
    put32(b+0xc,r.config_80fb0c);put32(b+0x14,c.race.car_world.gate_80fb14);b[0x18]=r.v80fb18;
    put32(b+0x1c,r.table_80fb1c.empty()?0u:Table1cBase);put32(b+0x20,r.table_80fb20.empty()?0u:Table20Base);
    b[0x24]=r.v80fb24;put32(b+0x28,r.special_80fb28);put32(b+0x2c,r.v80fb2c);put32(b+0x30,r.table_80fb30.empty()?0u:Table30Base);
}
void racers_out(NativeRuntimeContext& c,NativeRaceTraffic& t){
    auto& r=c.mission.racers;const auto* b=t.racers_80fb00.data();
    auto same=[&](std::uint32_t off,std::uint32_t expect){if(get32(b+off)!=expect)throw TrafficUnported(0x80fb00u+off,"racer table pointer replaced");};
    same(0,r.racers_80fb00.empty()?0u:RacersBase);same(0x1c,r.table_80fb1c.empty()?0u:Table1cBase);
    same(0x20,r.table_80fb20.empty()?0u:Table20Base);same(0x30,r.table_80fb30.empty()?0u:Table30Base);
    r.count_80fb04=get32(b+4);r.flag_80fb08=b[8];r.flag_80fb09=b[9];r.config_80fb0c=get32(b+0xc);
    c.race.car_world.gate_80fb14=get32(b+0x14);r.v80fb18=b[0x18];r.v80fb24=b[0x24];
    r.special_80fb28=get32(b+0x28);r.v80fb2c=get32(b+0x2c);
    c.start_mode.scene_owner_special_driver_80fb28=std::int32_t(r.special_80fb28);
}
// The course collision roots 780100.. in PC layout for translated course queries
// (43ED20 / 43E7E0 / 43D4D0...): the selected course world's tables (views of the
// loaded COLI data) at synthetic bases 0x60000000 + table * 0x1000000 + type * 0x400000.
void map_course_world_pc(PcRaceMemory& m,const CourseWorldRuntime& world,const driving::CourseWorldTables& w,
                         std::array<std::uint8_t,0x140>& roots){
    roots.fill(0);
    auto cell=[&](std::uint32_t root,std::uint32_t type,std::uint32_t table,const driving::Bytes& b){
        if(!b.size())return;
        const std::uint32_t at=0x60000000u+table*0x1000000u+type*0x400000u;
        if(b.size()>0x400000u)throw std::length_error("course table larger than its synthetic window");
        m.map(at,b.data(),b.size());put32(roots.data()+(root-0x780100u)+type*4u,at);};
    for(std::uint32_t k=0;k<4;++k){
        const auto& c=w.courses[k];
        cell(0x780100u,k,0,c.kinds);cell(0x780110u,k,1,c.polygons);cell(0x780120u,k,2,c.normals);
        cell(0x780140u,k,3,c.runs.header);cell(0x780218u,k,4,c.runs.ranges);cell(0x7801f8u,k,5,c.area_lists);
        if(w.grids_present[k])cell(0x7801e8u,k,6,w.grids[k]);
    }
    roots[0x780190u-0x780100u]=w.courses[0].runs.force_ranges?1u:0u;
    put32(roots.data()+(0x780238u-0x780100u),std::uint32_t(w.courses[0].runs.total_length));
    for(std::uint32_t k=0;k<4;++k)put32(roots.data()+(0x780208u-0x780100u)+k*4u,std::uint32_t(world.length_offset(k)));
    for(const std::uint32_t a:{0x780100u,0x780110u,0x780120u,0x780140u,0x7801e8u,0x7801f8u,0x780208u,0x780218u})
        m.map(a,roots.data()+(a-0x780100u),16);
    m.map(0x780190u,roots.data()+(0x780190u-0x780100u),1);m.map(0x780238u,roots.data()+(0x780238u-0x780100u),4);
}
} // namespace

// PC 43DBA0 publishes these collision roots; 43DB00 releases them. Traffic
// queries and GOAL's 43D920 must see the same loaded owner and root layout.
void native_race_map_course_world(PcRaceMemory& m,const CourseWorldRuntime& world,
                                 std::array<std::uint8_t,0x140>& roots,
                                 std::array<std::uint8_t,0x10>& lengths){
    // 780228[type]: the loaded world's per-polygon length tables (u16).
    // 43DB00 clears the roots once all four collision lanes are released.
    bool released=true;for(std::uint32_t k=0;k<4;++k)if(world.lane_loaded(k))released=false;
    // Both root layouts consume the same snapshot; constructing the complete
    // collision views again cannot add information between these two loops.
    const auto tables=released?world.tables_or_empty():world.tables();
    if(released)lengths.fill(0);
    else{
        for(std::uint32_t k=0;k<4;++k){
            const auto& L=tables.courses[k].runs.lengths;std::uint32_t at=0;
            if(tables.courses[k].runs.present&&L.size()){at=0x5d400000u+k*0x100000u;m.map_const(at,L.data(),L.size());}
            put32(lengths.data()+k*4u,at);
        }
    }
    m.map(0x780228u,lengths.data(),lengths.size());
    map_course_world_pc(m,world,tables,roots);
}

namespace {
void arm_events(NativeRuntimeContext& c,NativeRaceTraffic& t,PcRaceMemory& m);
void map_memory_into(NativeRuntimeContext& c,NativeRaceTraffic& t,PcRaceMemory& m){
    OR2_PERF_ZONE("traffic map_memory");
    m.clear();
    // Clear stale views BEFORE releasing or replacing their retained owner.
    t.inline_record_owner=c.race_ghosts;
    if(t.inline_record_owner&&t.inline_record_owner->fault)t.inline_record_owner.reset();
    m.map(0x8361c0u,reinterpret_cast<std::uint8_t*>(c.mission.manager.racers_8361c0.data()),sizeof(c.mission.manager.racers_8361c0));
    m.map(0x83639cu,reinterpret_cast<std::uint8_t*>(&c.mission.manager.v83639c),4);
    {OR2_PERF_ZONE("traffic map: requests");native_race_requests_map(c,m);}   // first: the area regions and the cells below shadow its words
    // The AREA owner's PC memory as its last callback built it: EXE ranges, the
    // area block 7D2D80.., the race manager block, the player car, the car works.
    {OR2_PERF_ZONE("traffic map: area regions");
     m.map_regions_of(native_race_area_memory(c,nullptr,false));}   // one block
    // This mutable vector belongs to the manager, not the retained AREA view.
    // Bind its current allocation even when the AREA map predates a resize.
    {auto& works=c.race.manager.car_works_7815a0;m.map(NativeRaceManager::CarWorkBase,works.data(),works.size());}
    {OR2_PERF_ZONE("traffic map: ghost car tables");ghost_map_car_tables(m);}                                   // model table 650500 and the car data tables
    if(!t.data_64de00.empty())m.map(0x64de00u,t.data_64de00.data(),t.data_64de00.size());
    if(!t.data_6a5df8.empty())m.map(0x6a5df8u,t.data_6a5df8.data(),t.data_6a5df8.size());
    {auto& r=c.mission.racers;   // racer setup words inside 64DE00..
        m.map(0x64deecu,reinterpret_cast<std::uint8_t*>(&r.names_64deec),4);m.map(0x64def0u,reinterpret_cast<std::uint8_t*>(&r.names_64def0),4);
        m.map(0x64df64u,reinterpret_cast<std::uint8_t*>(&r.profile_64df64),4);}
    t.state.map(m);
    auto& r=c.mission.racers;
    m.map(0x80fb00u,t.racers_80fb00.data(),t.racers_80fb00.size());
    if(!r.racers_80fb00.empty())m.map(RacersBase,r.racers_80fb00.data(),r.racers_80fb00.size());
    if(!r.table_80fb1c.empty())m.map(Table1cBase,r.table_80fb1c.data(),r.table_80fb1c.size());
    if(!r.table_80fb20.empty())m.map(Table20Base,r.table_80fb20.data(),r.table_80fb20.size());
    if(!r.table_80fb30.empty())m.map(Table30Base,r.table_80fb30.data(),r.table_80fb30.size());
    // [80FB0C]: the racer config of the selected Races record (Races.bin relocated at 30000000)
    if(!c.mission.races_relocated.empty())m.map_const(NativeRacesBlobBase,c.mission.races_relocated.data(),c.mission.races_relocated.size());
    native_race_attack_map(c,m);   // variant 9: 686254.. and RaceAttack.bin
    // words of other owners inside the module block 800A00..80FB00
    m.map(0x8037b8u,reinterpret_cast<std::uint8_t*>(&r.v8037b8),4);
    m.map(0x803710u,reinterpret_cast<std::uint8_t*>(&r.length_803710),4);
    m.map(0x804388u,reinterpret_cast<std::uint8_t*>(&r.per_lap_804388),2);
    m.map(0x8037bcu,reinterpret_cast<std::uint8_t*>(&c.race.manager.word_8037bc),2);
    put32(t.cell_680ad4.data(),r.v680ad4);put32(t.cell_680ad8.data(),r.v680ad8);
    if(OR2_ENV_ON("OR2_680AD4_TRACE")){static std::uint32_t last=~0u;if(last!=r.v680ad4){last=r.v680ad4;std::fprintf(stderr,"[680ad4] traffic %u/%u\n",r.v680ad4,r.v680ad8);}}
    m.map(0x680ad4u,t.cell_680ad4.data(),4);m.map(0x680ad8u,t.cell_680ad8.data(),4);
    put32(t.seeds_6a4e2c.data(),r.seed_6a4e2c);m.map(0x6a4e2cu,t.seeds_6a4e2c.data(),t.seeds_6a4e2c.size());
    put32(t.cell_64e190.data(),std::uint32_t(r.v64e190));put32(t.cell_64e194.data(),std::uint32_t(r.v64e194));
    m.map(0x64e190u,t.cell_64e190.data(),4);m.map(0x64e194u,t.cell_64e194.data(),4);
    m.map(0x799b30u,t.events_799b30.data(),t.events_799b30.size());
    m.map(0x79fb48u,t.flags_79fb48.data(),t.flags_79fb48.size());
    arm_events(c,t,m);   // the event records 799B30 and flags 79FB48: copied at their first access (events_filled)
    put32(t.cell_799d18.data(),c.event_state.slots[8].work_token);m.map(0x799d18u,t.cell_799d18.data(),4);
    if(const auto car=c.event_state.slots[8].work_token)m.map(car,c.event_function36.car_select.car_799d18.data(),c.event_function36.car_select.car_799d18.size());
    m.map(0x82e7f0u,c.event_function36.car_select.body_82e7f0.data(),c.event_function36.car_select.body_82e7f0.size());
    put32(t.cell_79f574.data(),c.event_state.slots[385].work_token);m.map(0x79f574u,t.cell_79f574.data(),4);
    if(const auto cam=c.event_state.slots[385].work_token)m.map(cam,c.event_function36.car_select.camera_79fe10.data(),0x3d0u);
    m.map(0x8367c0u,c.start_mode.scene_owner_models_8367c0.data(),c.start_mode.scene_owner_models_8367c0.size());
    {static const std::uint32_t zero=0;   // [8A8CE0] for the 417F70 port (only 417740 writes it: 0)
     if(!m.mapped(0x8a8ce0u,4))m.map_const(0x8a8ce0u,reinterpret_cast<const std::uint8_t*>(&zero),4);}
    // owners of words inside the module block 84BD00..84CE80: START's 4EFB50/4EFAF0 tables
    // (84BD08 appear table, 84BF60) and the AREA's 4EFD20 lane words 6A5DC4
    m.map(0x84bd08u,c.start_mode.scene_owner_table68.data(),c.start_mode.scene_owner_table68.size());
    m.map(0x84bf60u,c.start_mode.scene_owner_table6c.data(),c.start_mode.scene_owner_table6c.size());
    m.map(0x6a5dc4u,reinterpret_cast<std::uint8_t*>(native_race_area(c).light_words_6a5dc4.data()),24u);
    // Requests (including championship traffic missions), Heart Attack and LAN cars
    // all query the same collision owner, as does the GOAL camera.
    native_race_map_course_world(m,c.start_mode.scene_owner_course_world,
                                 t.course_roots_780100,t.cells_780228);
    // 5E3140: the driving parameter arena (5051D0 stores 5E3140 + 4 * column in car +2B4)
    // (a copy: the native leaves take mutable views; nothing writes it)
    if(c.game_mode.driving_data&&c.game_mode.driving_data->parameter_arena.size()==DrivingParameterArenaBytes){
        if(t.parameters_5e3140.empty())t.parameters_5e3140=c.game_mode.driving_data->parameter_arena;
        m.map(0x5e3140u,t.parameters_5e3140.data(),t.parameters_5e3140.size());}
    // SCN_EFC (event 387): [79F5EC] and its work 780280 (4A25F0 night / tunnel bits), as native_race_effects maps them
    {auto& fx=c.race_effects;fx.scene.work_pointer_79f5ec=c.event_state.slots[387].work_token;fx.scene.map(m);}
    m.map(0x850ba0u,t.wall_850ba0.data(),t.wall_850ba0.size());   // 504E70 wall work (module .bss 850BA0..8514A0)
    // course objects: their works (440A60), the writable .data block 681200.. (ball shapes),
    // the renderer matrix slots 95D860.. as the last display left them (4AC440 / 411210(3))
    m.map(NativeRaceTraffic::ObjectWorkBase,t.object_works.data(),t.object_works.size());
    {auto& area=native_race_area(c);
        for(std::uint32_t l=0;l<3;++l){put32(t.cells_84d6c0.data()+l*4u,area.dynamics[l].payload);put32(t.cells_84d6c0.data()+0xcu+l*4u,area.placements[l].handle);}
        m.map(0x84d6c0u,t.cells_84d6c0.data(),t.cells_84d6c0.size());
        // the race manager's 4F0DD0 block 84CEC8..84D8F4 around the lane cells: object records
        // (4F0BD0 / 4F0E40), the 84D8E0 frame and 84D8F0; the first record's head 84CEA0 here
        auto& vis=c.race.manager.visibility_84cec8;
        m.map(0x84cea0u,t.record_head_84cea0.data(),t.record_head_84cea0.size());
        m.map(0x84cec8u,vis.data(),0x84d6c0u-0x84cec8u);
        m.map(0x84d6d8u,vis.data()+(0x84d6d8u-0x84cec8u),vis.size()-(0x84d6d8u-0x84cec8u));}
    if(!t.data_681200.empty())m.map(0x681200u,t.data_681200.data(),t.data_681200.size());
    m.map_const(0x95d860u,c.race_effects.render_95d860.data(),c.race_effects.render_95d860.size());
    // Heart Attack / the C2C request manager: NAVI words, voice, robots (45C450, 46D250.., 521420)
    if(c.game_mode.game_variant==2u||c.game_mode.game_variant==5u){OR2_PERF_ZONE("traffic map: heart HUD");native_race_hud_map_heart(c,m);}
    // the AREA's course road tables (46FC40 streamer): 804480 (6 x 1030), 800DA8 (2 x 1030), 80A670 (12 x 70C)
    {auto& o=native_race_area(c);
        m.map(0x804480u,o.road_primary.data(),o.road_primary.size());
        m.map(0x800da8u,o.road_preload.data(),o.road_preload.size());
        m.map(0x80a670u,o.road_secondary.data(),o.road_secondary.size());}
    if(c.game_mode.game_variant==4u){   // LAN race (479130 traffic, the CommRace saves): the network blocks, CommRace, 7DD138, clock
        native_network_map_shared(c,m);
        auto& w=c.race.car_world;
        if(!m.mapped(0x7de418u,4))m.map(0x7de418u,w.commrace_7de418.data(),w.commrace_7de418.size());
        if(!m.mapped(0x7dd138u,1))m.map(0x7dd138u,&w.slot_7dd138,1);
        m.map(0x7f1938u,reinterpret_cast<std::uint8_t*>(&w.clock_7f1938),4);
    }
    // again last: the traffic block's synthetic start 800A00 lies inside the request manager
    // (..800AF8) and the EXE ranges cover its .bss cells (85B32C..)
    {OR2_PERF_ZONE("traffic map: requests");native_race_requests_map(c,m);}
    // The existing 841AC0..841F9F owner holds the four replay cursors at +4D0.
    m.map(0x841f90u,c.vehicle_creation.object.data()+0x4d0u,0x10u);
    // the miles 84BCF8 (5000E0 adds the championship points to it, 4EF4F0): the race end's copy
    m.map(0x84bcf8u,native_race_end(c).state.miles.data()+(0x84bcf8u-PcRaceEndState::MilesBase),4);
    if(t.inline_record_owner)t.inline_record_owner->records.map_inline(m);
}
void arm_events(NativeRuntimeContext& c,NativeRaceTraffic& t,PcRaceMemory& m){
    // Page by page (PcRaceMemory::set_lazy_pages): the records / flags of the page accessed, from this
    // owner's runtime (the fill's user is the owner: nested owners each fill their own copy). The
    // services below arm again instead of copying everything; events_filled: a page was copied since.
    t.events_filled=false;t.events_context=&c;t.events_memory=&m;
    m.set_lazy_pages(0x799b30u,0x79fb48u,[](void* user,std::uint32_t lo,std::uint32_t hi){
        auto& t=*static_cast<NativeRaceTraffic*>(user);
        if(!t.events_context)return;
        auto& c=*t.events_context;t.events_filled=true;
        if(lo>=0x79fb48u){   // flags 79FB48 + id
            for(std::uint32_t a=lo;a<hi;++a){const std::uint32_t id=a-0x79fb48u;
                if(id<t.flags_79fb48.size())t.flags_79fb48[id]=id<410u?c.event_state.slots[id].flags:t.flags_79fb48[id];}
            return;}
        static_assert(offsetof(driving::PcEventSlot,aux38)-offsetof(driving::PcEventSlot,descriptor_token)==0x38,"PcEventSlot record words");
        const std::uint32_t first=(lo-0x799b30u)/0x3cu,last=(hi-1u-0x799b30u)/0x3cu;
        for(std::uint32_t id=first;id<=last&&id<410u;++id)
            std::memcpy(t.events_799b30.data()+id*0x3cu,&c.event_state.slots[id].descriptor_token,0x3c);
    },&t);
}
void map_memory(NativeRuntimeContext& c,NativeRaceTraffic& t){map_memory_into(c,t,t.memory);}
// ---- the mapping kept between back-to-back traffic car / course object dispatches ----
struct TrafficMapReuse {
    bool valid{},disabled{},request{},tracking{};   // request: this run may reuse (a car / object dispatch); tracking: its mapping can serve the next
    bool display{};   // the request is an object display's (a display pass: outside the event dispatches)
    // Display passes: displays of one pass (same serial, no dispatch between) reuse the key of the previous
    // display instead of rebuilding it before and after each (OR2_TRAFFIC_REUSE_FULL_KEY=1: rebuild, diag).
    bool last_display{},fast{},current_display{};
    std::uint32_t serial{};unsigned uses{};std::size_t count{};
    std::vector<std::uintptr_t> key,pending,scratch;   // scratch: the key being compared (the three swap their buffers)
    std::vector<PcRaceMemory::Region> area;   // the AREA memory's list the mapping copied
    std::uint64_t area_revision{};const PcRaceMemory* area_owner{};
    PcRaceMemory check;
};
TrafficMapReuse& map_reuse(){static TrafficMapReuse r;return r;}
// Everything map_memory_into's layout depends on besides the AREA list (compared on its own), into k
// (its buffer kept: no allocation per dispatch).
void layout_key(NativeRuntimeContext& c,NativeRaceTraffic& t,std::vector<std::uintptr_t>& k){
    k.clear();
    auto P=[&](const void* p,std::size_t n){k.push_back(reinterpret_cast<std::uintptr_t>(p));k.push_back(n);};
    // Array-backed views belong to these exact owners. Vector-backed views
    // additionally need their current allocation AND extent; a healthy ghost
    // or HUD owner can be replaced between otherwise adjacent dispatches.
    P(&c,0);P(&t,0);
    auto& r=c.mission.racers;
    k.push_back(c.game_mode.game_variant);k.push_back(c.event_state.slots[8].work_token);k.push_back(c.event_state.slots[385].work_token);
    k.push_back(c.game_mode.driving_data!=nullptr);
    P(c.event_function36.car_select.car_799d18.data(),c.event_function36.car_select.car_799d18.size());
    P(c.event_function36.car_select.camera_79fe10.data(),0);
    P(r.racers_80fb00.data(),r.racers_80fb00.size());P(r.table_80fb1c.data(),r.table_80fb1c.size());
    P(r.table_80fb20.data(),r.table_80fb20.size());P(r.table_80fb30.data(),r.table_80fb30.size());
    P(c.mission.races_relocated.data(),c.mission.races_relocated.size());
    P(t.state.block.data(),t.state.block.size());P(t.state.appear.data(),t.state.appear.size());P(t.state.stack.data(),t.state.stack.size());
    P(t.events_799b30.data(),t.events_799b30.size());P(t.wall_850ba0.data(),t.wall_850ba0.size());
    P(t.data_64de00.data(),t.data_64de00.size());P(t.data_6a5df8.data(),t.data_6a5df8.size());P(t.data_681200.data(),t.data_681200.size());
    P(t.object_works.data(),t.object_works.size());P(t.parameters_5e3140.data(),t.parameters_5e3140.size());
    P(t.requests_7f9460.data(),t.requests_7f9460.size());P(t.photo.block.data(),t.photo.block.size());P(t.requests_heap.get(),t.requests_cells.size());
    if(t.requests_heap)P(t.requests_heap->bytes().data(),t.requests_heap->bytes().size());
    for(const auto& [base,bytes]:t.requests_cells){k.push_back(base);P(bytes.data(),bytes.size());}
    const auto* inline_owner=c.race_ghosts&&!c.race_ghosts->fault?c.race_ghosts.get():nullptr;
    P(inline_owner,inline_owner?inline_owner->records.inline_records.size():0);
    P(c.start_mode.scene_owner_models_8367c0.data(),c.start_mode.scene_owner_models_8367c0.size());
    P(c.start_mode.scene_owner_table68.data(),c.start_mode.scene_owner_table68.size());P(c.start_mode.scene_owner_table6c.data(),c.start_mode.scene_owner_table6c.size());
    P(c.race.manager.visibility_84cec8.data(),c.race.manager.visibility_84cec8.size());
    P(c.race.manager.car_works_7815a0.data(),c.race.manager.car_works_7815a0.size());
    if(c.game_mode.game_variant==2u||c.game_mode.game_variant==5u){
        P(c.race_hud.get(),0);
        const auto& robots=c.race.robots.state;
        P(robots.block.data(),robots.block.size());P(robots.works.data(),robots.works.size());P(robots.data.data(),robots.data.size());
    }
    P(c.race_effects.render_95d860.data(),c.race_effects.render_95d860.size());
    {auto& o=native_race_area(c);P(o.road_primary.data(),o.road_primary.size());P(o.road_preload.data(),o.road_preload.size());
     P(o.road_secondary.data(),o.road_secondary.size());P(o.light_words_6a5dc4.data(),0);}
    P(native_race_end(c).state.miles.data(),0);
    // (every lane released after the last goal: the ending's objects run on an empty world, as in the EXE)
    {auto& world=c.start_mode.scene_owner_course_world;const bool ready=world.query_ready();
     k.push_back(std::uintptr_t(world.generation()));k.push_back(std::uintptr_t(world.generation()>>32u));
     for(std::uint32_t l=0;l<4;++l){const bool present=ready&&world.lane_loaded(l);
        const auto lengths=present?course_collision_lengths(world.lane(l)):driving::Bytes(nullptr,0);
        k.push_back(world.lane_loaded(l));k.push_back(present);P(lengths.data(),lengths.size());
        if(present){const auto& ranges=world.lane(l).primary_ranges;P(ranges.data(),ranges.size());}else P(nullptr,0);}}
}
// The values map_memory_into copies (its mapping kept): the request words, the cells, the event records (lazy).
void refresh_values(NativeRuntimeContext& c,NativeRaceTraffic& t){
    auto& r=c.mission.racers;
    put32(t.requests_7f9460.data()+0x60u,c.start_mode.manager_state_7f94c0);
    put32(t.requests_7f9460.data()+0x148u,c.game_mode.course_runtime.force_mode_7f95a8);
    put32(t.requests_7f9460.data()+0x14cu,c.game_mode.course_runtime.goal_word_7f95ac);
    put32(t.requests_7f9460.data()+0x150u,c.game_mode.course_runtime.goal_word_7f95b0);
    for(std::uint32_t k=0;k<5u;++k)put32(t.requests_7f9460.data()+0x64u+k*4u,c.start_mode.frontend_prepare.event_config_7f94c4[k]);
    put32(t.cell_680ad4.data(),r.v680ad4);put32(t.cell_680ad8.data(),r.v680ad8);
    put32(t.seeds_6a4e2c.data(),r.seed_6a4e2c);
    put32(t.cell_64e190.data(),std::uint32_t(r.v64e190));put32(t.cell_64e194.data(),std::uint32_t(r.v64e194));
    arm_events(c,t,t.memory);
    put32(t.cell_799d18.data(),c.event_state.slots[8].work_token);
    put32(t.cell_79f574.data(),c.event_state.slots[385].work_token);
    {auto& world=c.start_mode.scene_owner_course_world;
     bool released=true;for(std::uint32_t k=0;k<4;++k)if(world.lane_loaded(k))released=false;
     if(released)t.cells_780228.fill(0);
     else{
        if(!world.query_ready())throw std::logic_error("collision world transform not initialized");
        for(std::uint32_t k=0;k<4;++k){
            const auto lengths=world.lane_loaded(k)?course_collision_lengths(world.lane(k)):driving::Bytes(nullptr,0);
            put32(t.cells_780228.data()+k*4u,lengths.size()?0x5d400000u+k*0x100000u:0u);}}}
    c.race_effects.scene.work_pointer_79f5ec=c.event_state.slots[387].work_token;
    {auto& area=native_race_area(c);
     for(std::uint32_t l=0;l<3;++l){put32(t.cells_84d6c0.data()+l*4u,area.dynamics[l].payload);put32(t.cells_84d6c0.data()+0xcu+l*4u,area.placements[l].handle);}}
}
bool same_list(const std::vector<PcRaceMemory::Region>& a,const std::vector<PcRaceMemory::Region>& b,std::size_t& at){
    for(at=0;at<a.size()&&at<b.size();++at)
        if(a[at].base!=b[at].base||a[at].size!=b[at].size||a[at].data!=b[at].data||a[at].writable!=b[at].writable)return false;
    return a.size()==b.size();
}
void traffic_map(NativeRuntimeContext& c,NativeRaceTraffic& t){
    auto& u=map_reuse();
    const bool entry=u.request,display=u.display;u.request=false;u.display=false;u.tracking=false;
    u.current_display=display;
    const auto serial=glue_serial();
    // Back to back: the next dispatch (serial + 1) or, for the object displays of one display pass (no
    // dispatch of their own), the same serial.
    // LAN and Race Attack add external/dynamic owner tables not represented by
    // this key. Keep their complete map path rather than borrowing stale views.
#if OR2_GAMEPLAY_DIAGNOSTICS
    // Diagnostic (OR2_TRAFFIC_REUSE_TRACE=1): why a dispatch maps in full, every 2000 calls.
    if(static const bool trace=std::getenv("OR2_TRAFFIC_REUSE_TRACE")!=nullptr;trace){
        static unsigned long long n[9]{};++n[0];
        if(!entry)++n[1];else if(!u.valid)++n[2];else if(u.disabled)++n[3];else if(serial-u.serial>1u)++n[4];
        else if(!(event_dispatch_depth()>0u||display))++n[5];else if(t.memory.mark()!=u.count)++n[6];
        if(display)++n[7];
        if(n[0]%2000u==0u)std::fprintf(stderr,"[traffic reuse] calls=%llu no-request=%llu not-valid=%llu disabled=%llu serial-gap=%llu outside-dispatch=%llu mark=%llu displays=%llu\n",
            n[0],n[1],n[2],n[3],n[4],n[5],n[6],n[7]);
    }
#endif
    if(entry&&u.valid&&!u.disabled&&serial-u.serial<=1u&&(event_dispatch_depth()>0u||display)&&c.game_mode.game_variant!=4u&&c.game_mode.game_variant!=9u&&t.memory.mark()==u.count){
        // A display right after a display of the same pass: the owners keyed by layout_key are not
        // reallocated by display callbacks; the 1-in-8 full map below still verifies the regions.
        static const bool full_key=gameplay_diag::Built&&std::getenv("OR2_TRAFFIC_REUSE_FULL_KEY")!=nullptr;
        u.fast=display&&u.last_display&&serial==u.serial&&!full_key;
        if(u.fast)u.scratch=u.key;else layout_key(c,t,u.scratch);
        std::size_t at=0;
        const auto area_same=[&]{
            const auto& memory=native_race_area_memory(c,nullptr,false);
            return g_race_mapping_revision_fast?(&memory==u.area_owner&&memory.layout_version()==u.area_revision):same_list(memory.regions(),u.area,at);
        };
        if(u.scratch==u.key&&area_same()){
            if(g_race_mapping_revision_fast)++g_race_mapping_revision_hits;
            OR2_PERF_ZONE("traffic map kept");
            if(++u.uses%8u==1u){   // checked against a full map
                map_memory_into(c,t,u.check);
                if(!same_list(t.memory.regions(),u.check.regions(),at)){
                    const auto& a=t.memory.regions();const auto& b=u.check.regions();
                    fault_log("traffic map reuse off: region %u of %u/%u differs (%X / %X)",unsigned(at),unsigned(a.size()),unsigned(b.size()),
                        unsigned(at<a.size()?a[at].base:0u),unsigned(at<b.size()?b[at].base:0u));
                    u.disabled=true;u.valid=false;map_memory(c,t);return;
                }
            }
            refresh_values(c,t);u.pending.swap(u.scratch);u.tracking=true;u.valid=false;return;
        }
    }
    u.valid=false;u.fast=false;
    map_memory(c,t);
    if(entry){layout_key(c,t,u.pending);const auto& area_memory=native_race_area_memory(c,nullptr,false);
        u.area=area_memory.regions();u.area_revision=area_memory.layout_version();u.area_owner=&area_memory;u.count=t.memory.mark();u.tracking=true;}
}
// After a run's body: the mapping can serve the next dispatch if its inputs did not change during the body.
void traffic_map_done(NativeRuntimeContext& c,NativeRaceTraffic& t){
    auto& u=map_reuse();
    if(!u.tracking)return;
    u.tracking=false;
    if(!u.fast){layout_key(c,t,u.scratch);if(u.scratch!=u.pending){u.last_display=false;return;}}
    u.fast=false;
    u.key.swap(u.pending);u.serial=glue_serial();u.valid=true;u.last_display=u.current_display;
}
struct TrafficReuseEntry { TrafficReuseEntry(){map_reuse().request=true;} ~TrafficReuseEntry(){map_reuse().request=false;map_reuse().display=false;} };
void ints_out(NativeRuntimeContext& c,NativeRaceTraffic& t){
    auto& r=c.mission.racers;
    r.v680ad4=get32(t.cell_680ad4.data());r.v680ad8=get32(t.cell_680ad8.data());
    r.seed_6a4e2c=get32(t.seeds_6a4e2c.data());
    r.v64e190=std::int32_t(get32(t.cell_64e190.data()));r.v64e194=std::int32_t(get32(t.cell_64e194.data()));
    c.start_mode.manager_state_7f94c0=get32(t.requests_7f9460.data()+0x60u);   // 7F94C0 (481640)
    c.game_mode.course_runtime.force_mode_7f95a8=get32(t.requests_7f9460.data()+0x148u);   // 7F95A8 (481325 / 482BD7 clear it)
    c.game_mode.course_runtime.goal_word_7f95ac=get32(t.requests_7f9460.data()+0x14cu);    // 7F95AC (46C400 / 46C3F0)
    c.game_mode.course_runtime.goal_word_7f95b0=get32(t.requests_7f9460.data()+0x150u);    // 7F95B0 (46C410; 4FC490 clears it)
}
}  // namespace
// 4A4010 GetRoadOfs on the native port (traffic cars and the player car): the service
// results it consumes are computed here (4A3F8A selector = +10D0 (measured), 43E3B0 road
// info when the cache is stale, 44DC50, 44DDC0's rolling word [[6A55C8]+7E], 479D90 /
// 46F7A0 for the lane classifier). `mem` maps the AREA block (7D2DA0, 7D33BC, 6A55C8).
// False when 47B890's route width failed on the lane path (the event is still updated).
bool native_get_road_ofs_4a4010(NativeRuntimeContext& c,PcRaceMemory& mem,driving::Bytes e,
                                driving::PcMatrixStack& matrices,bool gate_80fb14,std::string& error){
    driving::PcGetRoadOfsInputs in{};
    in.cache.selector_result=driving::pc_road_cache_selector_4a3f8a(e);
    const std::int32_t hint=e.i32(0x1c0);
    const bool same=in.cache.selector_result>=0&&e.u32(0x5c)==e.u32(0x10c0)&&e.i16(0x64)==e.i16(0x10c8)&&
        e.u32(0x68)==e.u32(0x10cc)&&hint==in.cache.selector_result;
    if(!same){
        const auto tables=c.start_mode.scene_owner_course_world.tables_or_empty();
        driving::PcRoadInfoContext road{tables,matrices,{c.game_mode.course_runtime.zero_7d3124[1],c.game_mode.course_runtime.zero_7d3178[1]}};
        in.cache.query_success=driving::pc_get_cs_road_info_by_cs_len(e.sub(0x105c,0x64),e.sub(0x5c,0x10),hint,road);
        for(std::size_t k=0;k<in.cache.query_output.size();++k)in.cache.query_output[k]=e.u8(0x105c+k);
    }
    in.use_lane_classifier=gate_80fb14;
    in.lane.protected_gate_value=driving::PcRoadStageGateValue44f0f0;
    // These inputs were previously built before 4A4010's own cache-failure /
    // outside-road branches, even when no consumer used them. Own the optional
    // views on this call's stack; there is no cross-car/frame cache or allocation.
    struct Samples {
        std::array<driving::Bytes,6> primary;
        std::array<driving::Bytes,12> secondary;
        explicit Samples(const driving::PcRoadTableArena& arena):
            primary(road_sample_blocks<driving::PcRoadPrimaryBlock>(arena.primary,std::make_index_sequence<6>{})),
            secondary(road_sample_blocks<driving::PcRoadSecondaryBlock>(arena.secondary,std::make_index_sequence<12>{})){}
    };
    struct Inputs {
        NativeRuntimeContext& c;PcRaceMemory& memory;driving::Bytes event;driving::PcMatrixStack& matrices;std::string& error;
        bool width_failed{};std::optional<Samples> samples;
    } prepared{c,mem,e,matrices,error};
    driving::PcGetRoadOfsServices services{&prepared,
        [](void* user,driving::PcRoadLaneInputs& lane){
            auto& p=*static_cast<Inputs*>(user);auto& m=p.memory;
            // 44DC50: 44C8D0(key) ? [[rec+14]] : [[7D2DF4]]. Only
            // stage 0x3a consumes 44DDC0's rolling reference.
            std::uint32_t rec=0;const auto count=m.i32(0x7d33c4u);const auto key=p.event.u32(0x68),base=m.u32(0x7d33bcu);
            for(std::int32_t k=0;k<count;++k)if(m.u32(base+std::uint32_t(k)*0x78u+4u)==key){rec=base+std::uint32_t(k)*0x78u;break;}
            lane.stage_unique=m.i32(m.u32(rec?rec+0x14u:0x7d2df4u));
            if(lane.stage_unique==0x3a)lane.rolling_reference=m.u16(m.u32(0x6a55c8u)+0x7eu);
        },
        [](void* user,driving::PcRoadLaneInputs& lane){
            auto& p=*static_cast<Inputs*>(user);auto& e=p.event;auto& mem=p.memory;
            const auto arena=native_race_area(p.c).road_arena();
            try{
            std::array<std::uint8_t,0x10> place{};for(unsigned k=0;k<0x10;++k)place[k]=e.u8(0x5c+k);place[0xa]=2;
            const auto r=driving::pc_route_width_479d90(driving::Bytes(place.data(),place.size()),0,3,arena,mem.bytes(0x7d2da0u,64),mem.bytes(0x7d3190u,64),p.matrices);
            lane.route_width=float(r.value);lane.route_flags=driving::pc_route_flags_46f7a0(e,arena);
            }catch(const std::exception& x){OR2_PORT_FAULT();p.width_failed=true;p.error=x.what();}
        },
        [](void* user){
            auto& p=*static_cast<Inputs*>(user);p.samples.emplace(native_race_area(p.c).road_arena());
            return driving::PcRoadSampleTables{p.samples->primary.data(),p.samples->primary.size(),p.samples->secondary.data(),p.samples->secondary.size()};
        }};
    driving::get_road_ofs_4a4010(e,in,mem.bytes(0x7d2da0u,64),{},services);
    return !(prepared.width_failed&&e.i32(0x27c)==0);
}

namespace {
struct Run {
    NativeRuntimeContext& c;
    NativeRaceTraffic& t;
    driving::PcMatrixStack& matrices;
    PcRaceContext* ctx{};
    NativeHeartBinding* heart{};
    PcSceneRenderer* renderer{};   // course object displays (4082B0 / 410740 / 4107A0)
    struct PhotoViewport {
        std::shared_ptr<NativeRaceTraffic::PhotoObjects::NativeTarget> target;
        const render::typed::Viewport saved;
        PhotoViewport(std::shared_ptr<NativeRaceTraffic::PhotoObjects::NativeTarget> t,
                      std::uint32_t width,std::uint32_t height)
            :target(std::move(t)),saved(render::typed::scene_viewport()){
            render::typed::scene_viewport()={{0u,0u,width,height}};
        }
        ~PhotoViewport(){render::typed::scene_viewport()=saved;}
        PhotoViewport(const PhotoViewport&)=delete;
        PhotoViewport& operator=(const PhotoViewport&)=delete;
    };
    std::optional<PhotoViewport> photo_viewport;
    void routed(std::uint32_t pc){runtime_attribution_count(t.routed,pc);t.last_routed_pc=pc;}
    [[noreturn]] void missing(std::uint32_t pc,const std::string& why){++t.missing[pc];throw TrafficUnported(pc,why);}
    PcRaceMemory& m(){return t.memory;}
    driving::Bytes ev(std::uint32_t w){return m().bytes(w,0x10f0u);}
    driving::Bytes params(std::uint32_t w){return m().bytes(m().u32(w+0x2b4u),DrivingParameterViewBytes);}
    // The two feedback tables are read only (their default pointees are .rdata 5B3A30 / 5B3A3C):
    // copied into the views the crash leaves take.
    std::array<std::uint8_t,12> feedback_thresholds{};std::array<std::uint8_t,80> feedback_increments{};
    driving::PcImpactFeedback feedback(){
        const std::uint32_t a=m().u32(0x64deecu),b=m().u32(0x64def0u);
        for(std::uint32_t k=0;k<12;++k)feedback_thresholds[k]=m().u8(a+k);
        for(std::uint32_t k=0;k<80;++k)feedback_increments[k]=m().u8(b+k);
        return {driving::Bytes(feedback_thresholds.data(),12u),driving::Bytes(feedback_increments.data(),80u),m().u32(0x80fb14u)!=0u};}
    // 4A4010 GetRoadOfs: native_get_road_ofs_4a4010 (shared with the player car).
    void get_road_ofs(std::uint32_t w){
        std::string error;
        if(!native_get_road_ofs_4a4010(c,m(),ev(w),matrices,m().u32(0x80fb14u)!=0u,error))missing(0x479d90u,"47B890 route width: "+error);
    }
    // the selected Races record [83637C] (mission manager), -1 when none
    std::int32_t record(){
        const auto* races=c.start_mode.scene_owner_race_assets;const auto i=c.mission.manager.record_83637c;
        return (races&&i>=0&&std::uint32_t(i)<races->race_count)?i:-1;}
    std::uint32_t record_u32(std::uint32_t off){
        const auto* races=c.start_mode.scene_owner_race_assets;
        const std::size_t at=races->races_offset+std::size_t(record())*0x44u+off;
        if(at+4u>races->bytes.size())missing(0x4f1a90u,"Races record outside Races.bin");
        std::uint32_t v;std::memcpy(&v,races->bytes.data()+at,4);return v;}
    // events: the native event state, then the image refreshed for the module
    driving::PcEventServices car_services(){
        return driving::PcEventServices{this,[](void* u,std::uint32_t cb,std::uint32_t work,std::uint32_t){
            auto& self=*static_cast<Run*>(u);
            if(cb==0x4ad280u||cb==0x4704a0u||cb==0x4ad310u){traffic_car_init(*self.ctx,cb,work);++self.t.car_inits;return;}
            if(cb==0x470560u){self.m().put32(work+0x10d0u,0xffffffffu);++self.t.car_destroys;return;}
            throw TrafficUnported(cb,"traffic event callback outside the car function 0x55");},nullptr};
    }
    // ---- the photo request's Direct3D objects (NativeRaceTraffic::PhotoObjects) ----
    using Photo=NativeRaceTraffic::PhotoObjects;
    // 4393F4 / 507180: a COM object (texture or surface) for the photo request
    std::uint32_t photo_object(Photo::Obj o){
        auto& p=t.photo;
        std::uint32_t i=0;while(i<p.objects.size()&&p.objects[i].live)++i;
        if(i>=Photo::MaxObjects)missing(0x4393f4u,"photo COM objects exhausted");
        o.live=true;if(i==p.objects.size())p.objects.push_back(o);else p.objects[i]=o;
        const std::uint32_t at=Photo::Base+Photo::Objects+i*8u;
        const std::uint32_t vt=Photo::Base+(o.kind==Photo::Texture?Photo::TextureVtable:Photo::SurfaceVtable);
        m().put32(at,vt);m().put32(at+4u,i);return at;}
    // 507180 / 507DE0: the live COM object behind a guest pointer
    Photo::Obj& photo_get(std::uint32_t at){
        auto& p=t.photo;const std::uint32_t i=(at-Photo::Base-Photo::Objects)/8u;
        if(at<Photo::Base+Photo::Objects||i>=p.objects.size()||!p.objects[i].live)missing(0x7e000000u,"photo COM object not live");
        return p.objects[i];}
    // [89BD60]: the renderer's device for the 507DE0 shot
    PcSceneServices& photo_device(std::uint32_t pc){if(!renderer)missing(pc,"photo device call outside the renderer");return renderer->flush_context().device;}
    // 507DE0 / 5E5858 destructor: IUnknown::Release of a photo object
    void photo_release(std::uint32_t handle){if(!handle)return;if(renderer)renderer->flush_context().device.release(handle);else t.photo.releases.push_back(handle);}
    // 4393F4: the D3DXCreateTexture result on the renderer's device
    std::uint32_t photo_texture_handle(Photo::Obj& tex,std::uint32_t pc){   // created on the renderer's device on first use
        namespace typed=render::typed;
        if(tex.handle)return tex.handle;
        if constexpr(typed::native_renderer_required){
            auto target=std::make_shared<Photo::NativeTarget>();
            target->owner=typed::backend().resources.load(std::memory_order_acquire);
            if(!target->owner||tex.levels!=1u||tex.format!=0x15u)missing(pc,"unsupported native photo target");
            typed::TargetDesc desc;
            desc.width=tex.width;
            desc.height=tex.height;
            target->target=target->owner->create_target(desc);
            if(!target->target.valid())missing(pc,"native photo target could not be created");
            auto& tokens=typed::backend().texture_tokens;
            target->sampled_token=tokens.publish(*target->owner,
                {target->owner->target_texture(target->target),tex.width,tex.height,1u});
            tex.handle=target->sampled_token;
            if(!tex.handle)missing(pc,"native photo target could not be sampled");
            tex.native_target=std::move(target);
        }else tex.handle=photo_device(pc).create_texture(tex.width,tex.height,tex.levels,tex.usage,tex.format,tex.pool);
        return tex.handle;
    }
    // 507180: GetSurfaceLevel on the renderer's device
    std::uint32_t photo_surface_handle(Photo::Obj& s,std::uint32_t pc){
        if(!s.handle&&s.texture!=0xffffffffu)s.handle=photo_device(pc).get_surface_level(photo_texture_handle(t.photo.objects.at(s.texture),pc),s.level);
        return s.handle;}
    // 507180 / 507DE0: the device, texture and surface vtable calls
    std::uint32_t photo_com(const PcRaceCall& k){
        const auto kind=(k.pc>>20)&0xfu,slot=k.pc&0xfffu;const auto& a=k.args;
        routed(k.pc);
        if(kind==Photo::Device){
            switch(slot){
            case 0x98:{   // GetRenderTarget(index, &surface)
                Photo::Obj s{};s.kind=Photo::Surface;
                if constexpr(render::typed::native_renderer_required){
                    if(a[1]||photo_viewport)missing(k.pc,"expected the back buffer before the photo shot");
                }else s.handle=photo_device(k.pc).get_render_target(a[1]);
                m().put32(a[2],photo_object(s));return 0u;}
            case 0x94:{   // SetRenderTarget
                if constexpr(render::typed::native_renderer_required){
                    if(a[1]||!a[2])missing(k.pc,"invalid native photo surface");
                    const auto& surface=photo_get(a[2]);
                    if(surface.texture==0xffffffffu)photo_viewport.reset();
                    else{
                        if(surface.level||photo_viewport)missing(k.pc,"invalid native photo target switch");
                        auto& texture=t.photo.objects.at(surface.texture);
                        photo_texture_handle(texture,k.pc);
                        photo_viewport.emplace(texture.native_target,texture.width,texture.height);
                    }
                }else photo_device(k.pc).set_render_target(a[1],a[2]?photo_surface_handle(photo_get(a[2]),k.pc):0u);
                return 0u;
            }
            case 0xc0:{std::uint32_t v[6];pc_get_viewport_words(photo_device(k.pc),v);for(unsigned i=0;i<6u;++i)m().put32(a[1]+i*4u,v[i]);return 0u;}   // GetViewport
            case 0xbc:{std::uint32_t v[6];for(unsigned i=0;i<6u;++i)v[i]=m().u32(a[1]+i*4u);pc_set_viewport_words(photo_device(k.pc),v);return 0u;}   // SetViewport
            // The request row panel (505E90 / 5064E0, drawn at once by 481810 as in the PC):
            case 0xe4:pc_set_render_state(photo_device(k.pc),a[1],a[2]);return 0u;                                   // SetRenderState
            case 0xe8:m().put32(a[2],pc_get_render_state(photo_device(k.pc),a[1]));return 0u;                       // GetRenderState(state, &value)
            case 0x10c:pc_set_texture_stage_state(photo_device(k.pc),a[1],a[2],a[3]);return 0u;                     // SetTextureStageState
            case 0x164:pc_set_effect_fvf(photo_device(k.pc),a[1]);return 0u;                                                 // SetFVF
            case 0x170:if(a[1])break;pc_set_effect_vertex_shader(photo_device(k.pc),0u);return 0u;                           // SetVertexShader(NULL): fixed function
            case 0x104:{   // SetTexture(stage, texture): NULL, or a photo texture object
                const std::uint32_t h=a[2]?photo_texture_handle(photo_get(a[2]),k.pc):0u;pc_set_texture(photo_device(k.pc),a[1],h);return 0u;}
            case 0x14c:{   // DrawPrimitiveUP(type, count, vertices, stride): the guest vertex array copied as it stands
                const std::uint32_t type=a[1],n=a[2],stride=a[4];
                const std::uint32_t verts=type==1u?n:type==2u?n*2u:type==3u?n+1u:type==4u?n*3u:(type==5u||type==6u)?n+2u:0u;
                if(!verts||!stride||verts>0x10000u)break;
                std::vector<std::uint8_t> data(std::size_t(verts)*stride);for(std::size_t i=0;i<data.size();++i)data[i]=m().u8(a[3]+std::uint32_t(i));
                auto& device=photo_device(k.pc);
                if constexpr(render::typed::native_renderer_required){
                    static typed_particles::Recorder request_strips;
                    auto& flush=renderer->flush_context();
                    request_strips.draw(device,typed_2d::lookup(),0u,false,type,n,data.data(),stride);
                    request_strips.finish(flush,device);
                }else device.draw_primitive_up(type,n,data.data(),stride);
                return 0u;}
            default:break;}
        }else if(kind==Photo::Texture){
            if(slot==0x48){   // GetSurfaceLevel(level, &surface)
                photo_get(a[0]);Photo::Obj s{};s.kind=Photo::Surface;s.texture=(a[0]-Photo::Base-Photo::Objects)/8u;s.level=a[1];
                m().put32(a[2],photo_object(s));return 0u;}
            if(slot==4u)return 1u;                                                 // AddRef
            if(slot==8u){   // Release
                auto& o=photo_get(a[0]);
                if(!o.native_target)photo_release(o.handle);
                o=Photo::Obj{};return 0u;
            }
        }else if(kind==Photo::Surface){
            if(slot==4u)return 1u;
            if(slot==8u){auto& o=photo_get(a[0]);photo_release(o.handle);o=Photo::Obj{};return 0u;}
        }
        missing(k.pc,"photo COM method not answered");
    }
    std::uint32_t operator()(const PcRaceCall& k){
        const auto pc=k.pc;const auto& a=k.args;
        if((pc>>24)==0x7eu)return photo_com(k);
        // A display's render leaves (translated callers: the C2C request objects, 481810): recorded
        // with the current matrix, executed on the renderer after the callback (as the AREA list).
        if(ctx&&ctx->draws)switch(pc){
        case 0x405360u:case 0x4056d0u:case 0x4044a0u:case 0x4044c0u:case 0x4044e0u:case 0x409df0u:
        case 0x4052b0u:case 0x4052c0u:case 0x405350u:case 0x4044f0u:case 0x404540u:{
            routed(pc);PcVehicleDrawCall d{};d.pc=pc;d.argc=std::uint32_t(d.args.size());
            for(std::size_t i=0;i<d.args.size();++i)d.args[i]=a[i];
            vehicle_draw_matrix_capture(d,matrices);
            ctx->draws->push_back(d);return 0u;}
        default:break;
        }
        switch(pc){
        // ---- event control ----
        case 0x440180u:routed(pc);driving::event_open_static_440180(c.event_state,a[0],a[1],c.event_descriptors,c.event_functions,car_services());if(auto* em=t.events_memory)em->lazy_pages_again();return 0u;
        case 0x440200u:routed(pc);driving::event_close_immediate_440200(c.event_state,a[0],car_services());if(auto* em=t.events_memory)em->lazy_pages_again();return 0u;
        case 0x440110u:routed(pc);driving::event_setup_440110(c.event_state,a[0],a[1],c.event_descriptors,c.event_functions);if(auto* em=t.events_memory)em->lazy_pages_again();return 0u;
        case 0x4401d0u:routed(pc);driving::event_close_4401d0(c.event_state,a[0]);if(auto* em=t.events_memory)em->lazy_pages_again();return 0u;
        case 0x440bb0u:routed(pc);driving::change_ctrl_func_440bb0(c.event_state,a[0],a[1]);if(auto* em=t.events_memory)em->lazy_pages_again();return 0u;
        case 0x440bd0u:routed(pc);driving::change_disp_scene_440bd0(c.event_state,a[0],a[1]);if(auto* em=t.events_memory)em->lazy_pages_again();return 0u;
        // 440A10 / 440A30(first, count): the photo request 507950 suspends its eight effects with the shot and resumes them after the freeze
        case 0x440a10u:routed(pc);driving::event_suspend_440a10(c.event_state,a[0],a[1]);if(auto* em=t.events_memory)em->lazy_pages_again();return 0u;
        case 0x440a30u:routed(pc);driving::event_resume_440a30(c.event_state,a[0],a[1]);if(auto* em=t.events_memory)em->lazy_pages_again();return 0u;
        // ---- AREA block words (mapped) ----
        case 0x44be00u:routed(pc);return m().u32(0x7d33acu);
        case 0x44be10u:{routed(pc);const std::uint32_t p=m().u32(0x7d31dcu);return p?m().u32(p+4u):0xfu;}
        case 0x44be50u:routed(pc);return a[0]?(m().i32(0x7d2e88u)==0x14?1u:0u):(m().i32(0x7d2e80u)>9?1u:0u);
        case 0x44bed0u:routed(pc);return a[0]?0x7d3190u:0x7d2da0u;
        case 0x44bea0u:routed(pc);return 0x7d2da0u;   // mov eax,7D2DA0
        case 0x44bec0u:routed(pc);return 0x7d3190u;   // mov eax,7D3190
        case 0x44c520u:routed(pc);return m().u32(0x7d31d4u);
        case 0x44c990u:routed(pc);return (a[0]&0xffff0000u)|m().u16(m().u32(0x6a54e0u+a[0]*4u)+0x7eu);   // mov ax: EAX keeps the argument's upper bits

        case 0x44c940u:{routed(pc);   // 44C940: cache 635F2C/635F30, else the stage record +8 (as the race end binding)
            auto& rt=c.game_mode.course_runtime;
            if(std::int32_t(a[0])==rt.stage_key_635f2c)return std::uint32_t(rt.stage_value_635f30);
            const std::int32_t n=m().i32(0x7d33c4u);std::uint32_t v=0;
            if(n>0){const std::uint32_t base=m().u32(0x7d33bcu);
                for(std::int32_t i=0;i<n;++i)if(m().u32(base+std::uint32_t(i)*0x78u+4u)==a[0]){v=m().u32(base+std::uint32_t(i)*0x78u+8u);break;}}
            rt.stage_key_635f2c=std::int32_t(a[0]);rt.stage_value_635f30=std::int32_t(v);return v;}
        // ---- START / scene owner words ----
        case 0x456d60u:routed(pc);return c.race.car_world.commrace_7de418[0];
        case 0x499ba0u:routed(pc);return m().u8(0x8367c0u+std::uint32_t(std::int32_t(std::int8_t(a[0]))));
        case 0x4b00e0u:case 0x4b00d0u:   // [8421C0] == 5 / != 0 (as the race manager binding)
            if(!c.start_mode.scene_state_8421c0_known)missing(pc,"8421C0 unknown");
            routed(pc);return pc==0x4b00e0u?(c.start_mode.scene_state_8421c0==5u?1u:0u):(c.start_mode.scene_state_8421c0!=0u?1u:0u);
        case 0x4b01a0u:case 0x4b00f0u:   // variant 9 rival speed / last rank (race_variant_owners)
            routed(pc);return native_race_attack_value(c,pc,a.data(),k.argc);
        // ---- mission manager / START selection (as the race end binding) ----
        case 0x4962a0u:routed(pc);return native_mission_type4_4962a0(c)?1u:0u;
        case 0x4957f0u:routed(pc);return c.start_mode.selection_active_836374?1u:0u;   // mov al,[836374]
        case 0x495b00u:routed(pc);return c.game_mode.game_variant==4u?1u:0u;
        case 0x495800u:routed(pc);return c.mission.manager.timer_836388;
        case 0x495b20u:routed(pc);return record()>=0?record_u32(0x20u):0u;
        case 0x495880u:routed(pc);return record()>=0?record_u32(0x34u):0u;
        case 0x496390u:routed(pc);return (c.game_mode.game_variant!=4u&&record()>=0)?record_u32(8u):0u;
        case 0x4963b0u:routed(pc);return (c.game_mode.game_variant==4u&&record()>=0)?(record_u32(0xcu)?1u:0u):1u;
        case 0x49b2d0u:routed(pc);return std::uint16_t(c.game_mode.start_countdown);   // word 8367BC
        case 0x43f960u:routed(pc);return race_preset_43f960(c.start_mode.course_preset);
        case 0x55a930u:routed(pc);return c.start_mode.manager_state_7f94c0;            // [7F9460+60]
        case 0x43d470u:{routed(pc);if(a[0]>3u)missing(pc,"course type outside 0..3");
            const auto tables=c.start_mode.scene_owner_course_world.tables_or_empty();
            driving::PcCourseEndView v{std::nullopt,tables.courses[a[0]].runs.lengths};
            if(tables.courses[a[0]].runs.present)v.header=tables.courses[a[0]].runs.header;
            return driving::pc_course_end_position(v);}
        // ---- Heart Attack request words: 45B510 = [7F8A50], 45D820 = [7F250C], 45AFF0 = [7F24D0],
        // 45B810 = AL [7F8A64] (45B520 / 4611D0 / 463950 write them; mapped with the 7F1900 /
        // 7F8980 blocks for variants 2 / 5; elsewhere their .bss stays 0) ----
        case 0x45b510u:case 0x45d820u:case 0x45aff0u:case 0x45b810u:{routed(pc);
            const std::uint32_t at=pc==0x45b510u?0x7f8a50u:pc==0x45d820u?0x7f250cu:pc==0x45aff0u?0x7f24d0u:0x7f8a64u;
            if(!m().mapped(at,4))return 0u;
            return pc==0x45b810u?m().u8(at):m().u32(at);}
        // ---- renderer: 414040 = mov eax,[8A89F4] (measured: the 128x128 texture of the loop
        // setup); 406630(token, texture) swaps that texture into a bank's texture slot
        // (PcSceneRenderer::texture_swap_406630; a swap it cannot apply is counted).
        case 0x414040u:{routed(pc);auto* r=c.race.robots.renderer;   // mov eax,[8A89F4]: the renderer's reflection cube
            if(r)native_car_reflection_init(*r);return r?r->globals().w(0x8a89f4):c.loop_setup_state.handle_8a89f4;}
        case 0x406630u:{routed(pc);auto* r=c.race.robots.renderer;
            if(!r||!r->bind_car_reflection(a[0],a[1]))++t.skipped_texture_swaps;return 0u;}
        // ---- course queries ----
        case 0x43eb60u:{   // GetYPositionProg(mode, point, &polygon, special, &kind): returns the last type
            routed(pc);
            const auto tables=c.start_mode.scene_owner_course_world.tables_or_empty();
            driving::CourseProbe p{m().f32(a[1]),m().f32(a[1]+4),m().f32(a[1]+8)};
            std::uint32_t polygon=a[2]?m().u32(a[2]):0xffffffffu,kind=a[4]?m().u32(a[4]):1u,special=a[3]?m().u32(a[3]):0u;
            driving::CourseWorldQuery q{tables,matrices,c.event_function36.car_select.race_prediction};
            const std::uint32_t r=driving::get_y_position_prog(q,a[0],p,a[2]?&polygon:nullptr,a[3]?&special:nullptr,a[4]?&kind:nullptr);
            m().putf(a[1],p.x);m().putf(a[1]+4,p.y);m().putf(a[1]+8,p.z);
            if(a[2])m().put32(a[2],polygon);if(a[3])m().put32(a[3],special);if(a[4])m().put32(a[4],kind);
            return r;}
        case 0x43f370u:{   // 43F370(p) (43EB60(0x100, &copy, &arg slot, 0, 0)): course length word (C2C special requests 50EE60 / 508590 / 521AE0)
            routed(pc);
            const auto tables=c.start_mode.scene_owner_course_world.tables_or_empty();
            driving::CourseProbe point{m().f32(a[0]),m().f32(a[0]+4),m().f32(a[0]+8)};
            std::uint32_t polygon=a[0];
            driving::CourseWorldQuery q{tables,matrices,c.event_function36.car_select.race_prediction};
            const std::uint32_t type=driving::get_y_position_prog(q,0x100u,point,&polygon,nullptr,nullptr);
            if(polygon==0xffffffffu||type>3u||!tables.courses[type].runs.present)return 0u;
            const auto& lengths=tables.courses[type].runs.lengths;
            if(std::size_t(polygon)*2u+2u>lengths.size())return 0u;
            return std::uint32_t(std::uint16_t(lengths.i16(std::size_t(polygon)*2u)));}
        case 0x43f110u:{   // 43F110(-, mode, point, &polygon, special, &kind): the racer-branch course query
            routed(pc);
            auto svc=[&](std::uint32_t f,std::uint32_t arg){PcRaceCall q{};q.pc=f;q.argc=1;q.args[0]=arg;return (*this)(q);};
            const std::uint32_t branch=svc(0x451350u,svc(0x44c940u,svc(0x450380u,8u)));
            const auto tables=c.start_mode.scene_owner_course_world.tables_or_empty();
            driving::CourseProbe p{m().f32(a[2]),m().f32(a[2]+4),m().f32(a[2]+8)};
            std::uint32_t polygon=a[3]?m().u32(a[3]):0xffffffffu,kind=a[5]?m().u32(a[5]):1u,special=a[4]?m().u32(a[4]):0u;
            driving::CourseWorldQuery q{tables,matrices,c.event_function36.car_select.race_prediction};
            const std::uint32_t r=driving::get_y_position_branch_43f110(q,branch,a[1],p,a[3]?&polygon:nullptr,a[4]?&special:nullptr,a[5]?&kind:nullptr);
            m().putf(a[2],p.x);m().putf(a[2]+4,p.y);m().putf(a[2]+8,p.z);
            if(a[3])m().put32(a[3],polygon);if(a[4])m().put32(a[4],special);if(a[5])m().put32(a[5],kind);
            return r;}
        case 0x43ed20u:{   // 43ED20(type, mode, point, &polygon, &special, &kind): the place query of 43F730
            routed(pc);
            const auto tables=c.start_mode.scene_owner_course_world.tables_or_empty();
            driving::CourseProbe p{m().f32(a[2]),m().f32(a[2]+4),m().f32(a[2]+8)};
            std::uint32_t polygon=a[3]?m().u32(a[3]):0xffffffffu,kind=a[5]?m().u32(a[5]):1u,special=a[4]?m().u32(a[4]):0u;
            driving::CourseWorldQuery q{tables,matrices,c.event_function36.car_select.race_prediction};
            const std::uint32_t r=driving::get_y_position_43ed20(q,a[0],a[1],p,a[3]?&polygon:nullptr,a[4]?&special:nullptr,a[5]?&kind:nullptr,m().f32(0x599440u));
            m().putf(a[2]+4,p.y);
            if(a[3])m().put32(a[3],polygon);if(a[4])m().put32(a[4],special);if(a[5])m().put32(a[5],kind);
            return r;}
        case 0x43e3b0u:{   // GetCsRoadInfoByCsLen(out 0x64, place, polygon hint)
            routed(pc);
            const auto tables=c.start_mode.scene_owner_course_world.tables_or_empty();
            driving::PcRoadInfoContext road{tables,matrices,{c.game_mode.course_runtime.zero_7d3124[1],c.game_mode.course_runtime.zero_7d3178[1]}};
            return driving::pc_get_cs_road_info_by_cs_len(m().bytes(a[0],0x64u),m().bytes(a[1],0x10u),std::int32_t(a[2]),road)?1u:0u;}
        case 0x4a5830u:{   // the car constructor (queue 841AC0) over the car work a0
            routed(pc);
            if(!c.game_mode.driving_data)missing(pc,"driving data pack not loaded");
            VehicleParameterSelection sel{};
            sel.variant_83036d=c.start_mode.vehicle_variant_83036d;sel.loading_scene_7de418=c.race.car_world.commrace_7de418[0];
            sel.game_mode_780258=c.game_mode.game_variant;sel.flag_65a7ac=0;sel.flag_8514a0=c.event_function36.car_select.flag_8514a0;
            auto& g=c.race.car_world.ghost_83db30;
            if(!vehicle_construct_4a5830(ev(a[0]),c.vehicle_creation,*c.game_mode.driving_data,sel,driving::Bytes(g.data(),g.size())))
                missing(pc,"4A5830 rejected its queue / data");
            return 0u;}
        case 0x43e570u:{   // 43E570(out, place, polygon hint): run geometry of the place (out 0x58 bytes)
            routed(pc);const std::uint32_t kind=m().u32(a[1]);if(kind>3u)missing(pc,"course type outside 0..3");
            const auto tables=c.start_mode.scene_owner_course_world.tables_or_empty();
            return driving::course_run_geometry_43e570(tables.courses[kind],m().bytes(a[1],0xc),m().bytes(a[0],0x58),std::int32_t(a[2]))?1u:0u;}
        case 0x43e6c0u:{   // 479580's width query has no initialized cached corners.
            routed(pc);const std::uint32_t kind=m().u32(a[1]);if(kind>3u)missing(pc,"course type outside 0..3");
            const auto tables=c.start_mode.scene_owner_course_world.tables_or_empty();
            return traffic_course_width_query(tables.courses[kind],m().bytes(a[1],0xc),m().bytes(a[0],0x58),std::int32_t(a[2]))?1u:0u;}
        case 0x43d390u:{   // GetPolNormal(polygon, type, out)
            routed(pc);if(a[1]>3u)missing(pc,"course type outside 0..3");
            const auto tables=c.start_mode.scene_owner_course_world.tables_or_empty();
            const auto n=driving::course_collision_world_normal(tables.courses[a[1]],std::int32_t(a[0]),matrices,tables.transforms[a[1]!=0u?1:0]);
            m().putf(a[2],n.x);m().putf(a[2]+4,n.y);m().putf(a[2]+8,n.z);return 0u;}
        case 0x4a6cf0u:routed(pc);return traffic_progress_4a6cf0(*ctx,a[0]);
        case 0x4efb90u:routed(pc);return traffic_appear_rec_4efb90(*ctx,a[0]);
        case 0x4f0030u:routed(pc);return traffic_speed_rec_4f0030(*ctx,a[0],a[1]);
        case 0x44be30u:routed(pc);return m().i32(0x7d2e80u)>0x11?1u:0u;
        case 0x44b7b0u:{routed(pc);   // 44B7B0 (al = [7D33D0]), as the race manager binding
            if(m().u8(0x7d33d0u)&&a[0]==0u)return 1u;
            const std::uint32_t sel=m().u32(0x7d3188u);
            if(m().i32(sel+0x2cu)==-1&&m().i32(sel+0x30u)==-1&&a[0]==0u){m().put8(0x7d33d0u,1u);return 1u;}
            return 0u;}
        case 0x45c440u:routed(pc);return c.race.car_world.heart_mode_7f2428;
        case 0x45c450u:case 0x45c460u:{routed(pc);   // mov eax,[7F2430]; mov ax,[eax(+2)]: the request record's words
            const std::uint32_t p=m().u32(0x7f2430u);return (p&0xffff0000u)|m().u16(p+(pc==0x45c460u?2u:0u));}
        case 0x44c8d0u:routed(pc);return race_area_record_44c8d0(m(),a[0]);
        case 0x4a3f80u:{
            // 4A3F80(car, polygon): the cached road quad of the car (+105C road info, +10C0 place,
            // +10D0 polygon). 4A3F8A: EAX = [car+10D0]: the routine
            // stores the polygon there on success and the car inits / 470560 write -1 (inferred,
            // the at-mode harness reads 0 for every input).
            routed(pc);const std::uint32_t w=a[0];const std::int32_t hint=std::int32_t(a[1]);
            const std::int32_t cached=m().i32(w+0x10d0u);
            if(cached>=0){
                if(m().u32(w+0x5c)==m().u32(w+0x10c0)&&m().i16(w+0x64)==m().i16(w+0x10c8)&&m().u32(w+0x68)==m().u32(w+0x10cc)&&hint==cached)return 1u;
                m().put32(w+0x10d0u,0xffffffffu);
            }
            const auto tables=c.start_mode.scene_owner_course_world.tables_or_empty();
            driving::PcRoadInfoContext road{tables,matrices,{c.game_mode.course_runtime.zero_7d3124[1],c.game_mode.course_runtime.zero_7d3178[1]}};
            if(!driving::pc_get_cs_road_info_by_cs_len(m().bytes(w+0x105cu,0x64u),m().bytes(w+0x5cu,0x10u),hint,road))return 0u;
            m().put32(w+0x10d0u,std::uint32_t(hint));
            for(std::uint32_t q=0;q<0x10;q+=4)m().put32(w+0x10c0u+q,m().u32(w+0x5cu+q));
            return 1u;}
        // ---- traffic car set-up (SetOthcarWork 46E830 / racer cars) ----
        case 0x4874f0u:routed(pc);if(!vehicle_clear_4874f0(ev(a[0]),a[1]!=0u))missing(pc,"4874F0 car work view");return 0u;
        case 0x455c10u:routed(pc);   // movsx [7DF10B] + 1 (CommRace block 7DE418)
            return std::uint32_t(std::int32_t(std::int8_t(c.race.car_world.commrace_7de418[0x7df10bu-0x7de418u]))+1);
        case 0x5051d0u:{routed(pc);  // 2B4 = 5E3140 + 4 * column of the model's selection map
            if(!c.game_mode.driving_data)missing(pc,"driving data pack not loaded");
            VehicleParameterSelection sel{};
            sel.variant_83036d=c.start_mode.vehicle_variant_83036d;sel.loading_scene_7de418=c.race.car_world.commrace_7de418[0];
            sel.game_mode_780258=c.game_mode.game_variant;sel.flag_65a7ac=0;sel.flag_8514a0=c.event_function36.car_select.flag_8514a0;
            VehicleParameterChoice choice{};
            if(!vehicle_parameter_choice_5051d0(*c.game_mode.driving_data,a[1]&0xffu,sel,choice))missing(pc,"model outside the parameter maps");
            m().put32(a[0]+0x2b4u,choice.pc_address);return 0u;}
        case 0x487570u:routed(pc);if(!vehicle_gear_thresholds_487570(ev(a[0]),params(a[0])))missing(pc,"487570 gear count above 6");return 0u;
        case 0x4f6e40u:{routed(pc);   // 520950(model) = 5E8A88 + movsx(model)*0x3C (the traffic models' descriptors are EXE data)
            const std::uint32_t d=0x5e8a88u+std::uint32_t(std::int32_t(std::int8_t(m().u8(a[0]+0x11u))))*0x3cu;
            const auto* p=m().at(d,0x3c);std::array<std::uint8_t,0x3c> desc{};std::memcpy(desc.data(),p,desc.size());
            vehicle_collision_init_4f6e40(ev(a[0]),driving::Bytes(desc.data(),desc.size()));return 0u;}
        case 0x43d440u:{routed(pc);   // polygon +3C flags of type a0 (AX; EAX keeps the loaded upper bits)
            if(a[0]>3u)missing(pc,"course type outside 0..3");
            const auto tables=c.start_mode.scene_owner_course_world.tables_or_empty();
            const auto& t0=tables.courses[a[0]];
            if(!t0.polygons_present)return a[0]&0xffff0000u;
            if(a[1]==0xffffffffu)return 0xffff0000u;
            return ((a[1]<<6)&0xffff0000u)|std::uint16_t(t0.polygons.i16(std::size_t(a[1])*0x40u+0x3cu));}
        case 0x4960a0u:{routed(pc);   // 4960A0(car): speed above the record's limit (EAX = Races record or 0)
            const std::uint32_t w=a[0];
            const float speed=m().f32(w+0x1c4)*m().f32(0x5a460cu);
            float limit=(m().f32(m().u32(w+0x2b4)+0x134cu)-m().f32(0x5b4454u))*m().f32(0x5b4450u)+m().f32(0x5b444cu);
            const bool type3=record()>=0&&record_u32(0x20u)==3u;
            if(!type3)limit=limit*m().f32(0x5b43c8u);
            return speed>limit?1u:0u;}
        // ---- per-car control children (47E780) on the native CommonCar ports ----
        case 0x502420u:routed(pc);driving::auto_transmission(ev(a[0]),params(a[0]));return 0u;
        case 0x4a2ee0u:routed(pc);driving::set_old_param_buffer_4a2ee0(ev(a[0]));return 0u;
        case 0x4a45f0u:{routed(pc);   // CalcOfsLeftLane of a crashed car (as race_player_car binds it)
            const driving::Bytes e=ev(a[0]);
            driving::PcOfsLeftLaneInputs in{};
            in.selector=driving::pc_ofs_left_lane_selector_4a45f9(e);
            if(in.selector!=-1){
                const std::uint32_t type=e.u32(0x5c);
                auto& world=c.start_mode.scene_owner_course_world;
                const auto tables=world.tables_or_empty();
                if(type>=tables.courses.size())missing(pc,"course type outside the tables");
                // 43D130: header +30, excluding the file's size prefix.
                const driving::Bytes rates=world.lane_loaded(type)?course_collision_light_rates(world.lane(type)):driving::Bytes(nullptr,0);
                in.rates=driving::pc_lane_rates_43d130(in.selector,rates.size()?&rates:nullptr);
                const auto& poly=tables.courses[type].polygons;
                const driving::Bytes transform=tables.transforms[type?1u:0u];
                const std::size_t at=std::size_t(std::uint32_t(in.selector))*0x40u;
                if(poly.size()<at+0x30u||transform.size()<64u)missing(0x43d1d0u,"polygon corners outside the course");
                driving::pc_matrix_push_load(matrices,transform);
                for(unsigned k=0;k<4;++k)in.points[k]=driving::pc_matrix_point(matrices,{poly.f32(at+k*12u),poly.f32(at+k*12u+4u),poly.f32(at+k*12u+8u)});
                driving::pc_matrix_pop(matrices);
            }
            driving::calc_ofs_left_lane_4a45f0(e,in);return 0u;}
        case 0x4a2400u:routed(pc);driving::pc_advance_crash_state(ev(a[0]),race_crash_tables());return 0u;
        case 0x4a25f0u:{routed(pc);   // night 4AFB60 / tunnel 4AFB90 bits of *[79F5EC], course flags 44BDB0
            const std::uint8_t fx=m().u8(m().u32(0x79f5ecu));
            const std::uint32_t sel=m().u32(0x7d3188u);
            const std::uint32_t flags=sel?m().u32(m().u32(sel+0x14u)+0x3cu):0u;
            driving::check_night_and_tunnel_4a25f0(ev(a[0]),{((fx>>3)&1u)!=0u,((fx>>4)&1u)!=0u,std::uint8_t(flags)});return 0u;}
        case 0x4a2130u:{routed(pc);
            const auto tables=c.start_mode.scene_owner_course_world.tables_or_empty();
            auto end=[&](unsigned k){driving::PcCourseEndView v{std::nullopt,tables.courses[k].runs.lengths};
                if(tables.courses[k].runs.present)v.header=tables.courses[k].runs.header;return driving::pc_course_end_position(v);};
            driving::PcStageProgressInputs in{end(0),end(1),m().u32(0x80fb14u)!=0u,c.start_mode.selection_active_836374!=0u};
            driving::car_calc_current_stage_progress_4a2130(ev(a[0]),in,c.race.car_world.progress_680bd0);return 0u;}
        // 4A20F0(word position): the offset word of the history entry before the first entry whose
        // position is above it, -1 when none is; 4A2120: the offset word before entry [680BD0]
        // (841B4E + i*4 = offset of entry i-1; entry 0 never matches: its position is 0).
        case 0x4a20f0u:case 0x4a2120u:{routed(pc);
            const auto& h=c.race.car_world.progress_680bd0;
            if(h.count>h.position.size())missing(pc,"stage progress history count past 30");
            std::uint32_t i=h.count;
            if(pc==0x4a20f0u){
                const std::uint16_t at=std::uint16_t(a[0]);
                for(i=0;i<h.count&&!(at<h.position[i]);++i){}
                if(i==h.count)return 0xffffffffu;
            }
            if(i==0u)missing(pc,"stage progress word 841B4E (before the history)");
            return h.offset[i-1u];}
        case 0x4a2650u:{routed(pc);   // CalcDispMatrix as the ghost cars / player car bind it
            const std::uint8_t autoscene=std::uint8_t(c.event_state.slots[6].flags);
            if((autoscene&3u)==2u)missing(0x4b5fd0u,"4B5FD0 needs the active AUTOSCENE work 799CA0");
            driving::PcCameraBlend blend{c.race.camera_override.override_82e7d8,autoscene,0,enhancements::display_blend()};
            driving::PcDispMatrixContext display{matrices,driving::camera_blend_4493e0(blend),c.race.camera_override.scene_82e7d4};
            driving::pc_calc_disp_matrix(ev(a[0]),display);
            enhancements::display_note_car(ev(a[0]),[&c=c]{const std::uint8_t autoscene=std::uint8_t(c.event_state.slots[6].flags);   // port: replay between ticks
            if((autoscene&3u)==2u)return 1.f;
            return driving::camera_blend_4493e0({c.race.camera_override.override_82e7d8,autoscene,0,enhancements::display_blend()});},c.race.camera_override.scene_82e7d4);
            return 0u;}
        case 0x4a2910u:{routed(pc);   // CheckReverseCar: 4866C0(model) words +20..+2C, 580F40 when +1F4 > 100
            const std::uint32_t w=a[0];const std::uint32_t md=0x650500u+std::uint32_t(std::int32_t(std::int8_t(m().u8(w+0x11))))*0x44u;
            driving::PcReverseCarInputs in{m().f32(md+0x20u),m().f32(md+0x24u),m().f32(md+0x28u),m().f32(md+0x2cu),0,std::int32_t(c.mode_state.current)};
            if(m().u32(w+0x1f4u)>100u)in.random_value=frontend_crt_random_580f40(c.event_function36.pc_crt_random_state);
            driving::check_reverse_car_4a2910(ev(w),in,matrices);return 0u;}
        case 0x4a4010u:{routed(pc);get_road_ofs(a[0]);return 0u;}
        case 0x424940u:{routed(pc);   // race SE queue 9563E8 gated by event 383 (as the race end binding)
            auto& w=c.race.car_world;
            driving::PcSoundQueue q{driving::Bytes(w.sound_entries_9563e8.data(),w.sound_entries_9563e8.size()),
                driving::Bytes(w.sound_state.data(),w.sound_state.size()),std::uint8_t(c.event_state.slots[383].flags)};
            driving::pc_enqueue_sound(q,a[0]);return 0u;}
        case 0x46c780u:{routed(pc);   // impact feedback on +BD0 from the 64DEEC / 64DEF0 tables
            float scale;std::memcpy(&scale,&a[2],4);
            driving::pc_add_impact_feedback(ev(a[0]),a[1],scale,feedback());return 0u;}
        case 0x4a6ea0u:case 0x4a2270u:{routed(pc);
            float rate=1.0f;if(pc==0x4a2270u)std::memcpy(&rate,&a[4],4);
            std::string err;
            if(!race_car_crash_entry(c,matrices,ev(a[0]),pc,a[1],a[2],a[3]!=0u,rate,feedback(),err))missing(pc,err);
            return 0u;}
        case 0x5041b0u:{routed(pc);   // CbwColiWall(car, wall work 850BA0, four contact records)
            // An OthCar has no parameter record (+2B4 = 0, only 5051D0 sets one): 5041B0 itself
            // never reads +2B4, so its view is empty and any use of it faults (a PC null read).
            std::string err;
            const driving::Bytes P=m().u32(a[0]+0x2b4u)?params(a[0]):driving::Bytes(nullptr,0);
            if(!race_car_cbw_coli_wall_5041b0(c,matrices,ev(a[0]),m().bytes(a[1],0x900u),P,m().bytes(a[2],0x40u),err))missing(pc,"5041B0: "+err);
            return 0u;}
        case 0x44f0f0u:{routed(pc);   // 1 when 44DDC0(stage, cs) != -1 (measured tail, pc_car_services)
            const std::uint16_t rolling=m().u16(m().u32(0x6a55c8u)+0x7eu);
            return driving::pc_road_stage_gate_44f0f0(std::int32_t(a[0]),std::uint16_t(a[1]),rolling);}
        // ---- course objects (OSO): the current event, its work, its control ----
        case 0x440b80u:routed(pc);return c.event_state.current_slot;
        case 0x440a60u:{   // MallocNowEventWork(size, heap): the current event's slot of the object works
            const std::uint32_t ev=c.event_state.current_slot;
            if(ev>=410u||a[0]+8u>NativeRaceTraffic::ObjectWorkSlot)missing(pc,"440A60 work of event "+std::to_string(ev)+" size "+std::to_string(a[0]));
            routed(pc);
            const std::uint32_t base=NativeRaceTraffic::ObjectWorkBase+ev*NativeRaceTraffic::ObjectWorkSlot;
            t.object_motion.forget(base); // a reused event owns a new render history
            auto& sl=c.event_state.slots[ev];sl.work_token=base;sl.aux24=base+a[0];
            if(auto* em=t.events_memory)em->lazy_pages_again();return base;}
        case 0x440b20u:{routed(pc);   // free the current event's work (handle [7A01D0]+24)
            const std::uint32_t ev=c.event_state.current_slot;if(ev<410u){
                t.object_motion.forget(c.event_state.slots[ev].work_token);c.event_state.slots[ev].aux24=0;}
            if(auto* em=t.events_memory)em->lazy_pages_again();return 0u;}
        case 0x440b90u:routed(pc);driving::change_ctrl_func_440bb0(c.event_state,c.event_state.current_slot,a[0]);if(auto* em=t.events_memory)em->lazy_pages_again();return 0u;
        case 0x43d1d0u:{routed(pc);if(a[1]>3u)missing(pc,"course type outside 0..3");
            const auto tables=c.start_mode.scene_owner_course_world.tables_or_empty();
            driving::cop_coli_point(tables,a[0],a[1],matrices,{m().bytes(a[2],12),m().bytes(a[3],12),m().bytes(a[4],12),m().bytes(a[5],12)});
            return 0u;}
        case 0x502e20u:{routed(pc);float x,z;std::memcpy(&x,&a[0],4);std::memcpy(&z,&a[1],4);
            driving::calc_coli_wall_face(x,z,{m().bytes(a[2],12),m().bytes(a[3],12),m().bytes(a[4],12),m().bytes(a[5],12)});return 0u;}
        case 0x4493e0u:{routed(pc);   // camera blend rate (as 4A2650 binds it)
            const std::uint8_t autoscene=std::uint8_t(c.event_state.slots[6].flags);
            if((autoscene&3u)==2u)missing(0x4b5fd0u,"4B5FD0 needs the active AUTOSCENE work 799CA0");
            // Controls use the completed tick. Course-object displays use
            // the same subframe fraction as the car and camera.
            const float fraction=ctx&&ctx->draws&&!c.start_mode.game_flag_780248?enhancements::display_blend():1.f;
            driving::PcCameraBlend blend{c.race.camera_override.override_82e7d8,autoscene,0,fraction};
            const float f=driving::camera_blend_4493e0(blend);std::uint32_t u;std::memcpy(&u,&f,4);return u;}
        case 0x44bdd0u:{routed(pc);   // [7D3188] (as the race manager binds it)
            const std::uint32_t sel=m().u32(0x7d3188u);
            if(sel){if(m().i32(0x7d2e80u)>8)return m().u32(sel+4u);if(const std::uint32_t alt=m().u32(0x7d31dcu))return m().u32(alt+4u);}
            return m().u32(0x7d30acu);}
        case 0x4082b0u:{   // GetLightWorkAddress(a, b, c) (as the robots bind it)
            if(!renderer)missing(pc,"4082B0 outside a display");
            routed(pc);
            if(a[1]==0u)return 0x899b98u+(a[0]+a[2])*0xa0u;
            if(a[1]==1u)return 0x89a138u+(a[2]+a[0]*2u)*0xa0u;
            return 0x899d78u+(a[2]+a[0]*2u)*0xa0u;}
        case 0x410740u:if(!renderer)missing(pc,"410740 outside a display");routed(pc);render_lights_reset_410740(renderer->flush_context());return 0u;
        case 0x4107a0u:if(!renderer)missing(pc,"4107A0 outside a display");routed(pc);render_light_add_4107a0(renderer->flush_context(),m().bytes(a[0],0x94));return 0u;
        case 0x580f33u:routed(pc);c.event_function36.pc_crt_random_state=a[0];return 0u;   // srand
        // 417F70 = [8A8CE0]. Its only writer is the game init 417740
        // (0): no other store.
        case 0x417f70u:routed(pc);if(ctx)return bulk_call(m(),ctx->service,k,&matrices,&c.event_function36.pc_crt_random_state,&bulk_pure_callees());return 0u;   // the port
        // ---- Heart Attack display (462CD0) ----
        case 0x4294c0u:{routed(pc);   // 4294C0(token, &w, &h): half the root component size; -1 without a scene
            FrontendSpriteTiming s{};
            if(!c.event_function36.frontend_sprites.bank_scene(a[0],s))return 0xffffffffu;
            m().putf(a[1],float(std::int16_t(s.width))*0.5f);m().putf(a[2],float(std::int16_t(s.height))*0.5f);return 0u;}
        case 0x42ca60u:case 0x42cc00u:case 0x42cc60u:case 0x42ccb0u:case 0x42cce0u:{   // C2C section negative-total sign (4FDF90): replayed by the NAVI display
            if(!heart||!heart->display||!heart->draws)missing(pc,"Heart Attack 2D text outside its display");
            routed(pc);RaceHudDraw d;d.pc=pc;
            if(pc==0x42cce0u){
                char text[24]{};for(unsigned q=0;q<23u;++q){text[q]=char(m().u8(a[0]+q));if(!text[q])break;}
                std::memcpy(&d.args[1],text,24);
            }else{d.args[0]=a[0];d.args[1]=a[1];}
            heart->draws->push_back(d);return 0u;}
        case 0x4295d0u:case 0x4bc990u:case 0x4bb9e0u:{   // 3D sprite / NAVI digits / request row: replayed by the NAVI display in order
            if(!heart||!heart->display||!heart->draws)missing(pc,"Heart Attack 2D submission outside its display");
            routed(pc);RaceHudDraw d;d.pc=pc;
            if(pc==0x4bb9e0u){d.args[0]=a[0];d.args[1]=a[1];}
            else if(pc==0x4295d0u){
                d.args={a[0],a[2],a[3],a[4],a[5],a[6],a[7]};
                for(unsigned q=0;q<3;++q)d.matrix[q]=m().f32(a[1]+q*4u);
                std::memcpy(&d.matrix[3],&a[8],4);
            }else{
                d.args[0]=a[0];d.args[1]=a[1];d.args[2]=a[2];
                char text[16]{};for(unsigned q=0;q<15;++q){text[q]=char(m().u8(a[3]+q));if(!text[q])break;}
                if(m().u8(a[3]+15u)&&text[14])missing(pc,"4BC990 text longer than 15 characters");
                std::memcpy(&d.args[3],text,16);
            }
            heart->draws->push_back(d);return 0u;}
        case 0x43fa00u:routed(pc);return c.frame_state.updates_95af48;      // [780278]
        case 0x450250u:{routed(pc);   // 450250(stage, result): the stage key a result leads to
            const std::uint16_t preset=std::uint16_t(m().u32(0x78024cu));
            if(preset==2u||preset==3u)return a[0]+1u;
            PcRaceCall q{};q.pc=0x44c940u;q.argc=1;q.args[0]=a[0];
            const std::uint32_t lvl=(*this)(q);
            if(lvl>3u)return 0xffffffffu;
            std::uint32_t r=lvl==0u?1u:a[0]+1u+lvl;
            if(lvl!=0u&&r==0xffffffffu)return r;
            return a[1]==1u?r+1u:r;}
        case 0x429530u:case 0x429580u:case 0x4289e0u:case 0x428ac0u:{   // object sprites submitted by a control: drawn by the HUD display (429580: the scaled frame sprite, e.g. the 507620 photo aim cursor)
            routed(pc);RaceHudDraw d;d.pc=pc;for(unsigned q=0;q<6;++q)d.args[q]=a[q];
            const std::uint32_t mp=pc==0x428ac0u?a[1]:pc==0x4289e0u?a[2]:0u;
            if(mp)for(unsigned q=0;q<16;++q)d.matrix[q]=m().f32(mp+q*4u);
            if(heart&&heart->draws&&(pc==0x4289e0u||(heart->display&&(pc==0x429530u||pc==0x429580u))))heart->draws->push_back(d);   // a Heart Attack display (45CA70, 462CD0, 46C220)
            else if(t.object_draws.size()<4096u)t.object_draws.push_back(d);
            return 0u;}
        // ---- Heart Attack (464D20 and its display callbacks) ----
        case 0x440370u:routed(pc);return m().u8(0x79fb48u+a[0])&4u;            // CheckEventDestructing
        case 0x44ddc0u:routed(pc);
            return std::uint32_t(driving::road_stage_window_44ddc0(std::int32_t(a[0]),std::uint16_t(a[1]),m().u16(m().u32(0x6a55c8u)+0x7eu)));
        case 0x580f40u:routed(pc);return frontend_crt_random_580f40(c.event_function36.pc_crt_random_state);
        // SPRANI pool (95E028 + handle * 0x7C), the race end binding's semantics
        // The bank is taken (429920) by the native loader on first use, as in the race end and the
        // effects owners: a bank 429A10 / 4299C0 freed at the last race's end is bound again here.
        case 0x428320u:case 0x428460u:{routed(pc);
            FrontendSpriteTiming t{};std::string err;
            if(!c.event_function36.frontend_sprites.bank_scene(a[0],t)&&!native_sprani_bind_bank(c,a[0]>>16,err))missing(pc,"SPRANI bank: "+err);
            return pc==0x428320u?c.event_function36.frontend_sprites.create(a[0],a[1],a[2],-1,-1,false,c.event_function36.title_pause_flag_95b214)
                :c.event_function36.frontend_sprites.create(a[0],a[1],a[2],std::int32_t(a[3]),std::int32_t(a[4]),true,c.event_function36.title_pause_flag_95b214);}
        case 0x4285a0u:routed(pc);if(a[0]<FrontendSprites::Count)c.event_function36.frontend_sprites.release(a[0]);return 0u;
        case 0x428770u:routed(pc);if(auto* s=c.event_function36.frontend_sprites.get_mutable(a[0]))s->mode=a[1];return 0u;
        case 0x428800u:{routed(pc);float f;std::memcpy(&f,&a[1],4);if(a[0]<FrontendSprites::Count)c.event_function36.frontend_sprites.set_speed(a[0],f);return 0u;}
        case 0x428880u:routed(pc);return std::int32_t(a[0])<0?0u:c.event_function36.frontend_sprites.status(a[0]);
        case 0x4287b0u:{routed(pc);if(a[0]>=FrontendSprites::Count)return 0u;
            std::array<float,16> mat{};for(std::uint32_t w=0;w<16;++w)mat[w]=m().f32(a[1]+w*4);
            c.event_function36.frontend_sprites.set_matrix(a[0],mat);return 0u;}
        case 0x428940u:routed(pc);   // instance +2C (the 7551B4 id 428170 copies) = a1 when the handle is >= 0
            if(std::int32_t(a[0])>=0)if(auto* s=c.event_function36.frontend_sprites.get_mutable(a[0]))s->id_2c=std::int32_t(a[1]);
            return 0u;
        case 0x429780u:{routed(pc);   // 429780(token, &a, &b): the scene's root component (48BD20): a = ftol(+4), b = ftol(+8) - 1
            FrontendSpriteTiming t{};
            if(!c.event_function36.frontend_sprites.bank_scene(a[0],t))return 0u;
            auto ftol=[](float v){return (v>-2147483649.0f&&v<2147483648.0f)?std::uint32_t(std::int32_t(v)):0x80000000u;};
            if(a[1])m().put32(a[1],ftol(t.root4));
            if(a[2])m().put32(a[2],ftol(t.frames)-1u);
            return 0u;}
        // 440D10 / 440D30 / 440D50 / 440D70: the heap selection stacks 7B11A8 / 7B1194 of the
        // CRT allocations around them (the request manager's heap is a single block here).
        case 0x440d10u:case 0x440d50u:case 0x440d30u:case 0x440d70u:routed(pc);return 0u;
        case 0x43f940u:routed(pc);c.game_mode.game_variant=a[0];return 0u;   // 43F940: [780258] = variant (46C2D0: 5)
        case 0x49a650u:routed(pc);return 0u;   // ret (the empty callback / virtual)
        case 0x41bd40u:routed(pc);if(ctx)return bulk_call(m(),ctx->service,k,&matrices,&c.event_function36.pc_crt_random_state,&bulk_pure_callees());return 0u;   // the port: jmp 49A650
        // 4493C0: [7D2698], the LANGUAGE= setting 740CA0 (0..5) stored by 4493D0 at platform init
        case 0x4493c0u:routed(pc);return native_race_end(c).language_7d2698;
        // 505CA0(segment, object, lift, sx, sy) (ECX = 7F9460): a road marker (481810's request markers)
        case 0x505ca0u:{if(!renderer)missing(pc,"505CA0 outside a display");routed(pc);
            float v[3];std::memcpy(v,&a[2],12);
            native_race_road_marker_505ca0(c,*renderer,std::int32_t(a[0]),a[1],v[0],v[1],v[2]);return 0u;}
        // 4F12A0(path, loader, async, required) / 4F1A90(category, loader) / 4F1BA0(category, loader)
        // on the request manager's guest loaders (+A0: the stage's Req_*.bin; loader +0 category
        // index, +4 relocated blob, +8 phase 1 -> 3, +C handle): the file read at once from the
        // retail tree into its heap, relocated (4F13F0); the category lookup of 4F1AB1.
        case 0x4f12a0u:{routed(pc);
            const std::uint32_t loader=a[1];
            if(!loader||m().u32(loader+8u)!=1u)return 0u;   // phase 2 does not exist here; 3: done (0)
            std::string relative=guest_string(m(),a[0]);
            while(!relative.empty()&&(relative[0]=='\\'||relative[0]=='/'))relative.erase(0,1);
            for(auto& ch:relative)if(ch=='\\')ch='/';
            if(const auto old=m().u32(loader+4u)){t.requests_heap->free(old);m().put32(loader+4u,0u);}
            std::vector<std::uint8_t> bytes;
            auto* store=c.event_function36.retail_assets;
            if(!store||!retail_asset_read_relative(*store,relative,bytes,8u<<20)||bytes.size()<8u){
                if(a[2])return 0u;                               // 4F12F8: the async open failed
                m().put32(loader,0u);m().put32(loader+4u,0u);m().put32(loader+8u,3u);return 1u;}
            const std::uint32_t base=t.requests_heap->alloc(std::uint32_t(bytes.size()));
            if(!base)missing(pc,"request manager heap full ("+relative+")");
            for(std::size_t k=0;k<bytes.size();++k)m().put8(base+std::uint32_t(k),bytes[k]);
            const std::uint32_t relocs=m().u32(base+4u);
            for(std::uint32_t k=0;k<relocs;++k){
                const std::uint32_t patch=m().u32(base+8u+k*8u),target=m().u32(base+12u+k*8u);
                if(patch+4u>bytes.size()||target>bytes.size())missing(pc,relative+": relocation outside the file");
                m().put32(base+patch,base+target);}
            m().put32(loader+4u,base);m().put32(loader,base+8u+relocs*8u);m().put32(loader+8u,3u);
            return 1u;}
        case 0x4f1a90u:case 0x4f1ba0u:{
            const std::uint32_t loader=a[1];
            if(!loader||!m().u32(loader)||!m().u32(loader+4u))break;   // the global tables 84D91C..: not here
            routed(pc);
            const std::uint32_t hash=driving::runtime_category_hash_4f1260(guest_string(m(),a[0]).c_str());
            const std::uint32_t index=m().u32(loader),base=m().u32(loader+4u);
            std::int32_t hi=std::int32_t(m().u32(base)),lo=-1;
            while(hi-lo>1){const std::int32_t mid=(hi+lo)>>1;if(hash<=m().u32(index+std::uint32_t(mid)*12u))hi=mid;else lo=mid;}
            const std::uint32_t entry=index+std::uint32_t(hi)*12u;
            if(m().u32(entry)!=hash)return 0u;
            return pc==0x4f1a90u?m().u32(entry+8u)+base:m().u32(entry+4u);}
        // 42EF70 / 42EFC0: the C2C photo request (507950) halves the effects' master while its
        // shot runs, then gives it back (PcSound's 42EE10).
        case 0x42ef70u:routed(pc);c.pc_sound.duck_42ef70();return 0u;
        case 0x42efc0u:routed(pc);c.pc_sound.unduck_42efc0();return 0u;
        case 0x427700u:routed(pc);return c.pc_sound.request_427700(a[0]);   // a sound request (4829D0 / 481BC0 as the area runs them)
        case 0x44c830u:{routed(pc);   // [7D3188] (the selected course record 7D30A8 while active) +4, else 0xF
            const auto& rt=c.game_mode.course_runtime;
            if(!rt.selected_copy_active)return 0xfu;
            std::uint32_t v;std::memcpy(&v,rt.selected_7d30a8.data()+4u,4);return v;}
        // CRT `eh vector constructor / destructor iterator`(array, size, count, ctor[, dtor]): the
        // request manager's sprite resource arrays (465160 / 465250)
        case 0x5816bdu:case 0x58165du:{routed(pc);
            const std::uint32_t array=a[0],size=a[1],count=a[2],fn=a[3];
            for(std::uint32_t i=0;i<count;++i){
                const std::uint32_t at=pc==0x5816bdu?array+i*size:array+(count-1u-i)*size;   // destruction from the last
                PcRaceCall q{};q.pc=fn;q.ecx=at;(*this)(q);}
            return 0u;}
        // ---- 44B750: the LCG seeds 6A4E2C ----
        case 0x46c500u:if(c.start_mode.manager_state_7f94c0==0u){routed(pc);return 0u;}break;   // 55A930() == 0: no 7F94C8 read
        case 0x455670u:{routed(pc);std::uint32_t v;   // mov eax,[7DF1A4] (CommRace block)
            std::memcpy(&v,c.race.car_world.commrace_7de418.data()+(0x7df1a4u-0x7de418u),4);return v;}
        case 0x44b750u:{routed(pc);const std::uint32_t at=0x6a4e2cu+a[0]*4u;
            const std::uint32_t v=std::uint16_t(std::uint16_t(m().u16(at)*0x5e5u)+0x29u);m().put32(at,v);return v;}
        // 45BCD0 / 45BD30(id, duration, priority): the navi voice queue (HUD runtime).
        case 0x45bcc0u:routed(pc);native_race_hud_voice_flush_45bcc0(c);return 0u;
        case 0x470240u:routed(pc);return traffic_place_pose_470240(*ctx,a[0],std::int32_t(a[1]),a[2],a[3],a[4]);
        case 0x46e830u:{   // stack: work id model colour pos{3} angles{3} speed place row cs a14
            if(!k.esp)missing(pc,"46E830 without its caller's stack");
            routed(pc);auto s=[&](std::uint32_t i){return m().u32(k.esp+4u+i*4u);};
            traffic_set_work_46e830(*ctx,s(0),s(1),std::int8_t(s(2)),std::uint8_t(s(3)),k.esp+4u+16u,k.esp+4u+28u,m().f32(k.esp+4u+40u),s(11),s(12),s(13),s(14));
            return 0u;}
        // 487D60(n, v) / 487D90(n, v) / 487DD0(n): robot n's work [79F010 + n*3C] (event 362 + n):
        // +68 = v, +78 = 2 / +70 = v, +78 = 0, +7C = 1 / +7C = 0; the first two skip robot 1 while
        // 46C530 ([7F95C4] with the request manager active) holds it.
        case 0x487d60u:case 0x487d90u:case 0x487dd0u:{
            routed(pc);if(a[0]>2u)missing(pc,"robot index outside 0..2");
            if(pc!=0x487dd0u&&a[0]==1u&&c.start_mode.manager_state_7f94c0&&m().u32(0x7f95c4u))return 0u;
            const std::uint32_t w=c.event_state.slots[362u+a[0]].work_token;
            if(pc==0x487d60u){m().put32(w+0x68u,a[1]);m().put32(w+0x78u,2u);}
            else if(pc==0x487d90u){m().put32(w+0x70u,a[1]);m().put32(w+0x78u,0u);m().put32(w+0x7cu,1u);}
            else m().put32(w+0x7cu,0u);
            return 0u;}
        // 44BF10: [7D33BC] = [7D33C4] = [7D3188] = 0, the selected course released (the request
        // manager's destroy 482CF0): the AREA block words and their native replacements.
        case 0x44bf10u:{routed(pc);for(std::uint32_t w:{0x7d33bcu,0x7d33c4u,0x7d3188u})if(m().mapped(w,4))m().put32(w,0u);
            auto& rt=c.game_mode.course_runtime;rt.active_count_7d33c4=0;rt.selected_index=0;rt.selected_copy_active=false;return 0u;}
        // 448990(id): a model resource released (the AREA's resident set, as its own service)
        case 0x448990u:{routed(pc);auto& area=native_race_area(c);if(a[0]<0x223u){area.released.insert(a[0]);area.requested.erase(a[0]);}return 0u;}
        // 4278C0(id): a sound bank unloaded (as the AREA's service)
        case 0x4278c0u:routed(pc);c.race.sound_commands.push_back(a[0]);c.pc_sound.unload_4278c0(a[0]);return 0u;
        // 43F8C0(mode): the next game mode (the request manager's goal sequence 4FEA00: 0x22 / 0x18)
        case 0x43f8c0u:if(!native_runtime_request_mode(c,a[0]))missing(pc,"mode outside the mode table");routed(pc);return 0u;
        // 4AF500 / 4AF510: fld [842110] / [842114] (the race clock; the float bits for native callers)
        case 0x4af500u:routed(pc);return m().u32(0x842110u);
        case 0x4af510u:routed(pc);return m().u32(0x842114u);
        case 0x4ef870u:routed(pc);m().put32(0x84cc18u,a[0]);return 0u;   // [84CC18] = arg: the forced traffic appearance (47xxxx reads it)
        // 4EFD20(rows, lane) from the request objects (521980: their own row table in the manager's heap):
        // lane 0 into START's table68 84BD08, other lanes the AREA's 6A5DC4 words (as the AREA's copy).
        case 0x4efd20u:{routed(pc);auto& area=native_race_area(c);auto& mm=m();const auto mark=mm.mark();
            mm.map(0x84bd08u,c.start_mode.scene_owner_table68.data(),c.start_mode.scene_owner_table68.size());
            mm.map(0x6a5dc4u,reinterpret_cast<std::uint8_t*>(area.light_words_6a5dc4.data()),24u);
            try{race_objects_copy_4efd20(mm,a[0],a[1]);}catch(...){mm.release(mark);throw;}
            mm.release(mark);if(a[1]!=0u)area.light_words_written=true;return 0u;}
        case 0x45bcd0u:routed(pc);native_race_hud_voice_pump_45bcd0(c);return 0u;
        case 0x45bd30u:routed(pc);return native_race_hud_voice_45bd30(c,std::int32_t(a[0]),std::int16_t(a[1]),std::int16_t(a[2]));
        // ---- 483E90: the camera eye (camera +F8) ----
        case 0x483e90u:{routed(pc);const std::uint32_t cam=m().u32(0x79f574u)+0xf8u;
            for(std::uint32_t q=0;q<0xc;q+=4)m().put32(a[0]+q,m().u32(cam+q));return m().u32(cam+8u);}   // EAX: the last word copied (483EA8)
        case 0x4536f0u:routed(pc);return c.race.car_world.switch_7d6770.pressed&a[0];   // 47F110 = 0: [7D6770+8] & mask (the photo shutter)
        case 0x4536c0u:routed(pc);return c.race.car_world.switch_7d6770.held&a[0];      // 47F110 = 0: [7D6770+0] & mask (held: the horn request)
        // ---- 43D920: the course segment run of a path id (the requests' lateral_place) ----
        case 0x43d920u:if(!ctx)break;routed(pc);return goal_segments_43d920(*ctx,a[0],a[1],a[2],a[3]);
        // ---- the C2C photo request (5E5858) ----
        case 0x4393f4u:{   // D3DXCreateTexture(device, width, height, levels, usage, format, pool, &texture)
            routed(pc);Photo::Obj o{};o.kind=Photo::Texture;o.width=a[1];o.height=a[2];o.levels=a[3];o.usage=a[4];o.format=a[5];o.pool=a[6];
            m().put32(a[7],photo_object(o));++t.photo.creates;return 0u;}
        case 0x449040u:   // 449040(v): [7D2614] = v, EAX = v (the photo request 507950: 449040(1) at 507D9C, 449040(0) at 5079FB)
            routed(pc);c.event_function36.title_pause_flag_7d2614=a[0];return a[0];
        case 0x449220u:   // the photo scene pass (pc_frame_render.cpp frame_photo_449220)
            if(!renderer)missing(pc,"449220 outside the renderer");
            if(render::typed::native_renderer_required&&!photo_viewport)missing(pc,"photo pass has no native target");
            routed(pc);
            if(!renderer->render_photo_pass(c.event_state,c.mode_state.current,
                                           photo_viewport?photo_viewport->target->target:render::typed::TargetHandle{}))return 1u;
            ++t.photo.passes;return 0u;
        case 0x409df0u:if(!renderer||(ctx&&ctx->draws))break;   // 409DF0(slot) at once in the photo run: 410F90(current, slot)
            {routed(pc);std::array<float,16> mt{};const auto cur=matrices.current();for(unsigned i=0;i<16u;++i)mt[i]=cur.f32(i*4u);
             render_set_matrix_410f90(renderer->flush_context(),mt,a[0]);return 0u;}
        case 0x409e00u:if(!renderer)break;   // 409E00(slot) at once (the photo run, the 481810 row panel): SetTransform(view / projection / world.., the current matrix)
            {routed(pc);
             std::array<float,16> mt{};const auto cur=matrices.current();for(unsigned i=0;i<16u;++i)mt[i]=cur.f32(i*4u);
             pc_set_effect_matrix(renderer->flush_context().device,a[0]<10u?a[0]:0u,mt.data());return 0u;}
        case 0x404310u:{if(!renderer)break;   // 404310(matrix, fov, aspect, near, far, shift x, shift y) via 40A980 (484C90 in the 507DE0 shot): the perspective
            routed(pc);                          // into the matrix at arg 0, the frustum globals 95BF40.. / planes 95BF58.. and the renderer's culling copy
            std::array<std::uint8_t,64> mt{};for(std::uint32_t i=0;i<64u;++i)mt[i]=m().u8(a[0]+i);
            driving::PcMatrixStack one{driving::Bytes(mt.data(),mt.size()),0,0,1};driving::PcCameraDevice d;
            auto fl=[](std::uint32_t x){float v;std::memcpy(&v,&x,4);return v;};
            driving::camera_perspective_404310(one,fl(a[1]),fl(a[2]),fl(a[3]),fl(a[4]),fl(a[5]),fl(a[6]),d);
            for(std::uint32_t i=0;i<64u;++i)m().put8(a[0]+i,mt[i]);
            auto& fc=renderer->flush_context();
            for(unsigned q=0;q<6u;++q)fc.g.putf(0x95bf40u+q*4u,d.frustum_95bf40[q]);
            for(unsigned p=0;p<4u;++p)for(unsigned q=0;q<4u;++q)fc.g.putf(0x95bf58u+p*16u+q*4u,d.planes_95bf58[p][q]);
            renderer->render_view().frustum_95bf40=d.frustum_95bf40;renderer->render_view().planes_95bf58=d.planes_95bf58;return 0u;}
        case 0x410670u:if(!renderer)break;   // 410670 on the renderer's globals (the 481810 row panel): [89EDE0] = [89EDE8] = 0
            routed(pc);renderer->flush_context().g.w(0x89ede0u)=0u;renderer->flush_context().g.w(0x89ede8u)=0u;return 0u;
        case 0x483c10u:routed(pc);driving::camera_fov_483c10(m().bytes(a[0],0x200),driving::PcCameraScreen{});return 0u;   // the camera's projection from its FOV
        case 0x484df0u:routed(pc);driving::race_camera_angles_484df0(m().bytes(a[0],0x200));return 0u;                     // the camera's angles
        case 0x42a030u:{   // 42A030(token): the texture of a loaded sprite bank ([956D88 + bank * 0x2C] state 2, [+8][index]), else 0 (507620: the flash 0x3000A)
            routed(pc);const std::uint32_t bank=(a[0]>>16)&0xffffu;if(bank>=PcSpriteBankCount)return 0u;
            const auto& b=native_sprite2d(c).state.banks[bank];if(b.state!=2u)return 0u;
            const std::uint32_t i=a[0]&0xffffu;if(i>=b.textures.size())missing(0x42a052u,"42A030 texture index past its bank");return b.textures[i];}
        case 0x42d0c0u:{   // 42D0C0(record, layer): a sprite record into the 2D layer list (the photo HUD quads 507450)
            routed(pc);std::array<std::uint8_t,0xb8> rec{};for(std::uint32_t i=0;i<0xb8u;++i)rec[i]=m().u8(a[0]+i);
            std::uint32_t tex;std::memcpy(&tex,rec.data()+0xc,4);
            if(tex>=Photo::Base+Photo::Objects&&tex<Photo::Base+Photo::Size){   // the photo texture: its device handle
                const std::uint32_t h=photo_texture_handle(photo_get(tex),pc);std::memcpy(rec.data()+0xc,&h,4);}
            float layer;std::memcpy(&layer,&a[1],4);
            pc_sprite_record_42d0c0(native_sprite2d(c).state,rec,layer);++t.photo.quads;return 0u;}
        case 0x4aa370u:if(!ctx)break;routed(pc);return traffic_hit_4aa370(*ctx,a[0]);
        default:break;
        }
        std::uint32_t eax=0;
        if(native_race_manager_call(c,pc,k.args.data(),k.argc,eax,true,&matrices)){routed(pc);return eax;}
        if(c.game_mode.game_variant==4u&&ctx){   // LAN race: the native traffic parts (46F990...), then the translated LAN set (matrix leaves 409EF0.., 4F53B0...)
            try{const std::uint32_t r=traffic_control_part(*ctx,pc,a[0],a[1],a[2]);routed(pc);return r;}
            catch(const std::logic_error& e){if(std::string(e.what())!="race traffic: unknown control part")throw;}
            {std::uint32_t r=0;if(traffic_network_call(*ctx,pc,k.ecx,k.args.data(),std::min<std::size_t>(k.argc,k.args.size()),r)){routed(pc);return r;}}
            const TranslatedModule nm{network_cars_functions,nullptr,{},nullptr,&matrices,&c.event_function36.pc_crt_random_state,network_cars_code_data};
            if(translated_has(nm,pc)){routed(pc);
                const std::vector<std::uint32_t> args(k.args.begin(),k.args.begin()+std::min<std::size_t>(k.argc,k.args.size()));
                return translated_call_list(m(),ctx->service,nm,pc,TranslatedRegisters{k.eax,k.ecx,0,0,0,0},args);}
        }
        if(t.requests_heap&&translated_crt_call(m(),*t.requests_heap,k,eax)){routed(pc);return eax;}   // the request manager's new / delete
        // 48B130..48B1A0: the frontend choice bytes 655B59 / 655B5A / 83036D (START's native set;
        // translated callers pass every argument slot, the setters take one).
        if(pc>=0x48b130u&&pc<=0x48b1a0u&&native_start_owned_call(c,pc,k.args.data(),pc==0x48b130u||pc==0x48b150u||pc==0x48b190u?1u:0u,eax)){routed(pc);return eax;}
        // 465160..4659F0: sprite resources (0xA0) inside the request manager's objects, on the
        // frontend sprite pool (as the network screens' resources)
        {std::uint32_t missing_pc=0;
         if(native_race_requests_sprite_resource(c,m(),k,eax,missing_pc)){routed(pc);return eax;}
         if(missing_pc)missing(missing_pc,"sprite resource service");}
        // the translated original (bulk set, or the request manager's set: requests_tr.cpp); a result
        // in ST0 as its float bits
        if(ctx&&(bulk_translated(pc)||translated_has(bulk_pure_callees(),pc))){routed(pc);
            const std::uint32_t r=bulk_call(m(),ctx->service,k,&matrices,&c.event_function36.pc_crt_random_state,&bulk_pure_callees());
            return translated_returns_st0(pc)?translated_last_st0():r;}
        missing(pc,"traffic service not ported");
    }
};
template<class F> bool run_traffic(NativeRuntimeContext& c,driving::PcMatrixStack& matrices,F&& body){
    auto& t=native_race_traffic(c);
    if(t.latched){++t.skipped;return true;}
    const auto depth=matrices.depth;
    Run run{c,t,matrices};
    try{
        traffic_map(c,t);racers_in(c,t);
        PcRaceContext ctx{t.memory,matrices,[&](const PcRaceCall& k){return run(k);},nullptr};
        ctx.object_motion=&t.object_motion;
        run.ctx=&ctx;
        body(ctx);
        racers_out(c,t);ints_out(c,t);
        traffic_map_done(c,t);
        return true;
    }catch(const TrafficUnported& e){fault_log("%s: %s","race traffic",e.what());t.fault=e.pc;t.error=e.what();}
    catch(const PcRaceUnmapped& e){OR2_PORT_FAULT();t.fault=e.address;t.error=std::string("unmapped PC address: ")+e.what();fault_log("race traffic unmapped: 0x%x %s",unsigned(e.address),t.error.c_str());}
    catch(const std::exception& e){OR2_PORT_FAULT();t.fault=0x47ec00u;t.error=e.what();fault_log("race traffic exception: %s",t.error.c_str());}
    while(matrices.depth>depth)driving::pc_matrix_pop(matrices);
    t.latched=true;
    std::fprintf(stderr,"race traffic latched: %s\n",t.error.c_str());
    return false;
}
}
NativeRaceTraffic::NativeRaceTraffic(){
    for(std::uint32_t k=0;k<3;++k)put32(seeds_6a4e2c.data()+k*4u,0xa5deu);   // .data 6A4E2C..6A4E37 (44B750 LCG seeds)
    // The EXE .data initial values (zero without an installed image: tests without OR2_EXE).
    auto copy=[](std::vector<std::uint8_t>& v,const PcExeRange& r){if(r.data)v.assign(r.data,r.data+r.size);else v.assign(r.size,0);};
    for(std::size_t i=0;i<EmbeddedExeRangeCount;++i)
        if(EmbeddedExeRanges[i].base==0x64de00u)copy(data_64de00,EmbeddedExeRanges[i]);
        else if(EmbeddedExeRanges[i].base==0x6a5df8u)copy(data_6a5df8,EmbeddedExeRanges[i]);
        else if(EmbeddedExeRanges[i].base==0x681200u)copy(data_681200,EmbeddedExeRanges[i]);
}
NativeRaceTraffic::~NativeRaceTraffic()=default;
NativeRaceTraffic& native_race_traffic(NativeRuntimeContext& c){
    if(!c.race_traffic)c.race_traffic=std::make_shared<NativeRaceTraffic>();
    return *c.race_traffic;
}
void native_race_racers_destroy_47d970(NativeRuntimeContext& c){
    auto& r=c.mission.racers;
    if(std::size_t(r.count_80fb04)>r.racers_80fb00.size()/RacerRecordBytes)
        throw std::out_of_range("47D970: racer count outside owned table");
    for(std::uint32_t i=0;i<r.count_80fb04;++i){
        const auto* p=r.racers_80fb00.data()+std::size_t(i)*RacerRecordBytes;
        if(get32(p+0x60u)&&p[0x76u]>=r.rival_8514a4.size())
            throw std::out_of_range("505370: rival index outside 8514A4");
    }
    // 4957F0 -> 496320: the next mission/retry keeps model, colour and
    // quantised speed. This storage survives the racer table's release.
    if(c.start_mode.selection_active_836374){
        auto& m=c.mission.manager;m.v83639c=std::min<std::uint32_t>(r.count_80fb04,m.racers_8361c0.size());
        for(std::uint32_t i=0;i<m.v83639c;++i){
            const auto* p=r.racers_80fb00.data()+std::size_t(i)*RacerRecordBytes;
            auto& out=m.racers_8361c0[i];out[0]=p[0x72u];out[1]=p[0x73u];
            float speed;std::memcpy(&speed,p+0x20u,4);
            const auto value=(driving::X87(speed)*driving::X87(65535.f)).v;
            const auto bits=std::isfinite(value)&&value>=-9223372036854775808.0L&&value<9223372036854775808.0L?
                std::uint16_t(std::int64_t(value)):std::uint16_t(0); // _ftol2 indefinite has low word zero
            out[2]=std::uint8_t(bits);out[3]=std::uint8_t(bits>>8u);
        }
    }
    r.special_80fb28=0;c.start_mode.scene_owner_special_driver_80fb28=0;
    for(std::uint32_t i=0;i<r.count_80fb04;++i){
        const auto* p=r.racers_80fb00.data()+std::size_t(i)*RacerRecordBytes;
        if(get32(p+0x60u))std::memcpy(&r.rival_8514a4[p[0x76u]],p+0x20u,4);
    }
    for(auto* table:{&r.table_80fb20,&r.table_80fb1c,&r.table_80fb30,&r.racers_80fb00})
        std::vector<std::uint8_t>().swap(*table);
    r.count_80fb04=0;c.race.car_world.gate_80fb14=0;r.config_80fb0c=0;
    if(c.race_traffic)c.race_traffic->memory.clear(); // no borrowed pointer into released tables
}
std::uint32_t native_race_requests_word(NativeRuntimeContext& c,std::uint32_t offset){
    const auto& b=native_race_traffic(c).requests_7f9460;
    if(offset+4u>b.size())throw std::out_of_range("request manager word outside its block");
    return get32(b.data()+offset);
}
void native_race_requests_map(NativeRuntimeContext& c,PcRaceMemory& m){
    auto& t=native_race_traffic(c);
    put32(t.requests_7f9460.data()+0x60u,c.start_mode.manager_state_7f94c0);   // +60 = 7F94C0 (55A930)
    put32(t.requests_7f9460.data()+0x148u,c.game_mode.course_runtime.force_mode_7f95a8);   // +148 = 7F95A8 (46C360, the AREA's)
    put32(t.requests_7f9460.data()+0x14cu,c.game_mode.course_runtime.goal_word_7f95ac);    // +14C = 7F95AC (46C400, the goal side)
    put32(t.requests_7f9460.data()+0x150u,c.game_mode.course_runtime.goal_word_7f95b0);    // +150 = 7F95B0 (46C410: 1 = the next stage follows; read by 4FC490 / the end test)
    for(std::uint32_t k=0;k<5u;++k)   // +64..+74 = 7F94C4..7F94D4: the championship config (46C280, written by the frontend only)
        put32(t.requests_7f9460.data()+0x64u+k*4u,c.start_mode.frontend_prepare.event_config_7f94c4[k]);
    m.map(NativeRaceTraffic::RequestsBase,t.requests_7f9460.data(),t.requests_7f9460.size());
    // the active profile 7C23E0.. (4537B0 reads its option byte 7C24CA for the C2C request HUD panel 481A40)
    if(!m.mapped(0x7c23e0u,1)){auto& pr=c.event_function36.frontend_profiles.active;m.map(0x7c23e0u,pr.data(),pr.size());}
    {   // the photo request's guest device [89BD60] and COM vtables (NativeRaceTraffic::PhotoObjects)
        using P=NativeRaceTraffic::PhotoObjects;auto& p=t.photo;
        if(p.block.empty()){
            p.block.assign(P::Size,0u);
            put32(p.block.data(),P::Base+P::DeviceVtable);
            for(std::uint32_t s=0;s<0x200u;s+=4u){
                put32(p.block.data()+P::DeviceVtable+s,0x7e000000u|s);
                put32(p.block.data()+P::TextureVtable+s,0x7e100000u|s);
                put32(p.block.data()+P::SurfaceVtable+s,0x7e200000u|s);}
        }
        m.map(P::Base,p.block.data(),p.block.size());
        static std::uint32_t device_89bd60=P::Base;
        if(!m.mapped(0x89bd60u,4))m.map_const(0x89bd60u,reinterpret_cast<const std::uint8_t*>(&device_89bd60),4);
    }
    if(!t.requests_heap)t.requests_heap=std::make_unique<GuestHeap>(NativeRaceTraffic::RequestsHeapBase,NativeRaceTraffic::RequestsHeapSize);
    t.requests_heap->map(m);
    if(t.requests_cells.empty()){
        // Full .bss extents: 854D20 (300 x 0x18 horn zones), 856948 (299 x 8 line samples),
        // 85B358 (250 x 0x2C special cars / gates, ending at rob_osage 85DE50).
        static constexpr std::pair<std::uint32_t,std::uint32_t> Cells[]{{0x84d900u,0x80u},{0x850b80u,0x20u},{0x854d00u,0x1c40u},
            {0x856940u,0x960u},{0x8572a0u,0x28u},{0x85b320u,0x2b30u}};
        std::vector<std::uint8_t> data(0x100u);
        if(exe_image_loaded())std::memcpy(data.data(),exe_image_bytes(0x64f000u,0x100u),0x100u);   // .data (zero without an image: tests without OR2_EXE)
        t.requests_cells.emplace_back(0x64f000u,std::move(data));
        for(const auto& [base,size]:Cells)t.requests_cells.emplace_back(base,std::vector<std::uint8_t>(size));
    }
    for(auto& [base,bytes]:t.requests_cells)m.map(base,bytes.data(),bytes.size());
    // 842110..84211B: the race clock (4AF500 / 4AF510 getters of 481250 and the request classes).
    static_assert(offsetof(RaceGameClock,next_step_842118)==offsetof(RaceGameClock,time_842110)+8u);
    if(!m.mapped(0x842110u,12u))m.map(0x842110u,reinterpret_cast<std::uint8_t*>(&c.race.clock.time_842110),12u);
}
// 465160..4659F0 (ECX = a 0xA0 resource inside a request object): the frontend sprite pool's UI
// resources (as the network screens'); translated callers pass every argument slot, so the
// thiscall method's own count is its RET n. False outside the range; missing_pc on a refusal.
bool native_race_requests_sprite_resource(NativeRuntimeContext& c,PcRaceMemory& m,const PcRaceCall& k,std::uint32_t& eax,std::uint32_t& missing_pc){
    missing_pc=0;
    if(k.pc<0x465160u||k.pc>0x4659f0u)return false;
    auto& st=c.event_function36;
    auto bytes=m.bytes(k.ecx,0xa0u);
    if(k.pc==0x465160u){if(!title_ui_resource_construct_465160(bytes.data(),0xa0u)){missing_pc=k.pc;return false;}eax=k.ecx;return true;}
    FrontendUiResources ui{st.frontend_sprites};ui.motion_step=st.frontend_ui_motion_step;
    ui.effect_user=st.frontend_effect_user;ui.effect_4249f0=st.frontend_effect;
    ui.follow_user=&m;ui.follow=[](void* u,std::uint32_t a,float out[3]){
        auto& mm=*static_cast<PcRaceMemory*>(u);if(!mm.mapped(a,12))return false;
        out[0]=mm.f32(a);out[1]=mm.f32(a+4u);out[2]=mm.f32(a+8u);return true;};
    const std::size_t n=k.esp?std::min<std::size_t>(bulk_callee_pops(k.pc)/4u,k.args.size()):std::min<std::size_t>(k.argc,k.args.size());
    // 4656B0: with a follow pointer (+9C), +40..+48 = the 3 floats at [+98]; unless +24, the sprite
    // +8 gets scaling(+64, +68, +6C) * translation(+40..+48) (4287B0, which ignores a handle outside
    // the pool and stores the floats as they are).
    if(k.pc==0x4656b0u){
        if(bytes.u32(0x9cu)){const auto src=bytes.u32(0x98u);for(std::uint32_t q=0;q<12u;q+=4u)bytes.put32(0x40u+q,m.u32(src+q));}
        eax=0u;
        if(bytes.u32(0x24u))return true;
        std::array<float,16> matrix{};
        matrix[0]=bytes.f32(0x64u);matrix[5]=bytes.f32(0x68u);matrix[10]=bytes.f32(0x6cu);matrix[15]=1.0f;
        matrix[12]=bytes.f32(0x40u);matrix[13]=bytes.f32(0x44u);matrix[14]=bytes.f32(0x48u);
        (void)st.frontend_sprites.set_matrix(bytes.u32(8u),matrix);
        return true;
    }
    // The small accessors: 465200(src) copies a whole resource; 465220(a, b, f) arms +2C with
    // (+30, +34, +38); 465290(paused) sets +20 and, unless +24, the sprite's speed (0 when paused,
    // else +3C, 428800); 465750(out) reads the position +40..+48; 465770(id) sets the sprite's +2C id
    // (428940, ignored for a negative handle).
    eax=0u;
    if(k.pc==0x465200u){if(!m.mapped(k.args[0],0xa0u)){missing_pc=k.pc;return false;}
        for(std::uint32_t q=0;q<0xa0u;q+=4u)bytes.put32(q,m.u32(k.args[0]+q));return true;}
    if(k.pc==0x465220u){bytes.put32(0x2cu,1u);bytes.put32(0x30u,k.args[0]);bytes.put32(0x34u,k.args[1]);bytes.put32(0x38u,k.args[2]);return true;}
    if(k.pc==0x465290u){
        const std::uint32_t h=bytes.u32(8u);
        if(h==0xffffffffu)return true;
        if(!bytes.u32(0x24u)){
            const std::uint32_t bits=k.args[0]?0u:bytes.u32(0x3cu);float speed;std::memcpy(&speed,&bits,4);
            (void)st.frontend_sprites.set_speed(h,speed);
        }
        bytes.put32(0x20u,k.args[0]);return true;
    }
    if(k.pc==0x465750u){if(!m.mapped(k.args[0],12u)){missing_pc=k.pc;return false;}
        for(std::uint32_t q=0;q<12u;q+=4u)m.put32(k.args[0]+q,bytes.u32(0x40u+q));return true;}
    if(k.pc==0x465770u){
        const std::int32_t h=std::int32_t(bytes.u32(8u));
        if(h>=0)if(auto* s=st.frontend_sprites.get_mutable(std::uint32_t(h)))s->id_2c=std::int32_t(k.args[0]);
        return true;
    }
    if(!ui.call(k.pc,bytes,k.args.data(),n,eax)||ui.missing_pc){missing_pc=ui.missing_pc?ui.missing_pc:k.pc;return false;}
    return true;
}
// 4FC390(road, surface): the road argument is unused. Surfaces 2 / 100 / 400 / 100000 / 200000 /
// 400000 / 800000: the manager's Mu +764C; 4 / 8 / 10 / 8000: [5C403C] when +764C > [5B43C8], else
// [5B005C]; 1: 0; any other: [62806C] (1.0).
float native_race_requests_road_mu_4fc390(NativeRuntimeContext& c,std::uint32_t surface){
    const auto& b=native_race_traffic(c).requests_7f9460;
    auto f=[](std::uint32_t bits){float v;std::memcpy(&v,&bits,4);return v;};
    std::uint32_t bits{};std::memcpy(&bits,b.data()+0x764cu,4);const float mu=f(bits);
    switch(surface){
    case 2u:case 0x100u:case 0x400u:case 0x100000u:case 0x200000u:case 0x400000u:case 0x800000u:return mu;
    case 4u:case 8u:case 0x10u:case 0x8000u:return mu>f(exe_image_u32(0x5b43c8u))?f(exe_image_u32(0x5c403cu)):f(exe_image_u32(0x5b005cu));
    case 1u:return 0.0f;
    default:return f(exe_image_u32(0x62806cu));
    }
}
namespace {
// LAN race cars (440380: events 9.., function 0x67 in variant 4, 0x54 in variant 3):
// init 4A5F10 / 4A5B90, control 4A60D0 / 4A5C70, display 4AE5F0 / 4ADAC0, destroy RET.
bool network_car_callback(std::uint32_t cb){return cb==0x4a5f10u||cb==0x4a60d0u||cb==0x4a5b90u||cb==0x4a5c70u;}
bool network_car_slot(const driving::PcEventSlot& s){
    return ((s.init_callback==0x4a5f10u&&s.ctrl_callback==0x4a60d0u)||(s.init_callback==0x4a5b90u&&s.ctrl_callback==0x4a5c70u))&&s.dest_callback==0x49a650u;
}
}
bool native_traffic_car_slot(const driving::PcEventSlot& s){
    if(network_car_slot(s))return true;
    // a LAN car whose control the race switched to the traffic driver (47E780, after a leave)
    if((s.init_callback==0x4a5f10u||s.init_callback==0x4a5b90u)&&s.ctrl_callback==0x47e780u&&s.dest_callback==0x49a650u)return true;
    return (s.init_callback==0x4ad280u||s.init_callback==0x4ad310u||s.init_callback==0x4704a0u)&&s.ctrl_callback==0x47e780u&&s.dest_callback==0x470560u;
}
bool native_race_traffic_hook(NativeRuntimeContext& c,std::uint32_t pc,driving::PcMatrixStack& matrices){
    auto& t=native_race_traffic(c);
    switch(pc){
    case 0x47dac0u:++t.inits;t.latched=false;t.fault=0;t.error.clear();
        t.heart_latched=false;t.heart_fault=0;t.heart_error.clear();
        t.score_latched=false;t.score_fault=0;t.score_error.clear();
        t.objects_latched=false;t.object_fault=0;t.object_error.clear();t.object_draws.clear();
        t.state=PcTrafficState{};
        return run_traffic(c,matrices,[](PcRaceContext& ctx){traffic_init_47dac0(ctx);}),true;
    case 0x47ec00u:++t.controls;return run_traffic(c,matrices,[](PcRaceContext& ctx){traffic_control_47ec00(ctx);}),true;
    case 0x47dc00u:++t.destroys;native_race_racers_destroy_47d970(c);return true; // the full 47D970 cleanup, even after a latched control
    // variant 9 (race_variant_owners): 47D8B0 the racers set up by 47CF40 put on the course, 4B0330
    case 0x47d8b0u:return run_traffic(c,matrices,[](PcRaceContext& ctx){traffic_spawn_47d8b0(ctx);});
    case 0x4b0330u:return run_traffic(c,matrices,[](PcRaceContext& ctx){traffic_mark_4b0330(ctx);});
    default:return false;
    }
}
bool native_race_score(NativeRuntimeContext& c,driving::PcMatrixStack& matrices,std::uint32_t pc,std::uint32_t arg){
    auto& t=native_race_traffic(c);
    if(t.score_latched){++t.score_skipped;return false;}
    ++t.score_runs;
    const auto depth=matrices.depth;
    Run run{c,t,matrices};
    try{
        map_memory(c,t);racers_in(c,t);
        native_race_hud_map_heart(c,t.memory);
        t.memory.map(0x84bcf8u,native_race_end(c).state.miles.data()+(0x84bcf8u-PcRaceEndState::MilesBase),4);   // 4EF460 / 4EF440 miles score
        PcRaceContext ctx{t.memory,matrices,[&](const PcRaceCall& k){return run(k);},nullptr};
        run.ctx=&ctx;
        traffic_control_part(ctx,pc,arg,0);
        racers_out(c,t);ints_out(c,t);
        return true;
    }catch(const TrafficUnported& e){fault_log("%s: %s","race traffic",e.what());t.score_fault=e.pc;t.score_error=e.what();}
    catch(const PcRaceUnmapped& e){OR2_PORT_FAULT();t.score_fault=e.address;t.score_error=std::string("unmapped PC address: ")+e.what();fault_log("race score unmapped: 0x%x %s",unsigned(e.address),t.score_error.c_str());}
    catch(const std::exception& e){OR2_PORT_FAULT();t.score_fault=pc;t.score_error=e.what();fault_log("race score exception (pc=0x%x): %s",unsigned(pc),t.score_error.c_str());}
    while(matrices.depth>depth)driving::pc_matrix_pop(matrices);
    t.score_latched=true;
    std::fprintf(stderr,"race score latched: %s (pc %x arg %x, mode %u variant %u, last service %x)\n",t.score_error.c_str(),
        unsigned(pc),unsigned(arg),unsigned(c.mode_state.current),unsigned(c.game_mode.game_variant),unsigned(t.last_routed_pc));
    return false;
}
bool native_race_traffic_heart(NativeRuntimeContext& c,driving::PcMatrixStack& matrices,std::uint32_t pc,NativeHeartBinding& heart){
    auto& t=native_race_traffic(c);
    if(t.heart_latched){++t.heart_skipped;return false;}
    ++t.heart_runs;
    const auto depth=matrices.depth;
    Run run{c,t,matrices};run.heart=&heart;run.renderer=heart.renderer;
    try{
        map_memory(c,t);racers_in(c,t);
        if(heart.map)heart.map(heart.user,t.memory);else outrun::driving::service_hole("native_race_traffic_heart","heart.map");
        if(heart.renderer)t.memory.map(0x899b98u,heart.renderer->environment().lights_899b98.data(),heart.renderer->environment().lights_899b98.size());
        PcRaceContext ctx{t.memory,matrices,[&](const PcRaceCall& k){return run(k);},heart.display?heart.models:nullptr};
        run.ctx=&ctx;
        if(pc==0x46c220u){   // the C2C request manager's HUD panel (4BEC9B): 481A40 (race_requests.cpp)
            PcRaceCall k{};k.pc=0x481a40u;k.ecx=NativeRaceTraffic::RequestsBase;
            std::uint32_t r{};
            if(!race_requests_native(ctx,k,r))
                (void)bulk_call(ctx.m,ctx.service,k,&matrices,&c.event_function36.pc_crt_random_state,&bulk_pure_callees());
        }else traffic_control_part(ctx,pc,0,0);
        racers_out(c,t);ints_out(c,t);
        return true;
    }catch(const TrafficUnported& e){fault_log("%s: %s","race traffic",e.what());t.heart_fault=e.pc;t.heart_error=e.what();}
    catch(const PcRaceUnmapped& e){OR2_PORT_FAULT();t.heart_fault=e.address;t.heart_error=std::string("unmapped PC address: ")+e.what();fault_log("heart unmapped: 0x%x %s",unsigned(e.address),t.heart_error.c_str());}
    catch(const std::exception& e){OR2_PORT_FAULT();t.heart_fault=pc;t.heart_error=e.what();fault_log("heart exception (pc=0x%x): %s",unsigned(pc),t.heart_error.c_str());}
    while(matrices.depth>depth)driving::pc_matrix_pop(matrices);
    t.heart_latched=true;
    std::fprintf(stderr,"heart attack latched: %s\n",t.heart_error.c_str());
    if(OR2_ENV_ON("OR2_HEART_DEBUG"))for(std::uint32_t id=0x10;id<410u;++id){const auto& q=c.event_state.slots[id];
        if(q.flags&3u)std::fprintf(stderr,"  event %x flags %x work %x init %x ctrl %x fn %x\n",unsigned(id),unsigned(q.flags),unsigned(q.work_token),unsigned(q.init_callback),unsigned(q.ctrl_callback),unsigned(q.function_id));}
    return false;
}
// ---- course objects (OSO) ----
namespace {
bool object_control_callback(std::uint32_t cb){
    switch(cb){
    case 0x4a8a60u:case 0x4a8a70u:case 0x4aada0u:case 0x4a9010u:case 0x4a9c50u:case 0x4ab2b0u:case 0x4abcd0u:case 0x4ab160u:
    case 0x4ab760u:case 0x4aadc0u:case 0x4ab9b0u:case 0x4aa560u:case 0x4aa7d0u:case 0x4a8c20u:case 0x4a9c70u:case 0x4a9f40u:
    case 0x4a9f80u:case 0x4a8b50u:case 0x4a8ba0u:case 0x4a8c60u:case 0x4a9c80u:case 0x4aa070u:case 0x4abe40u:case 0x4acd50u:
    case 0x4acbc0u:case 0x4ac790u:case 0x4ab1f0u:case 0x4acb00u:case 0x4ab960u:case 0x4acde0u:case 0x4abf20u:case 0x4aa620u:
    case 0x4aafc0u:case 0x4ac200u:case 0x4ac8c0u:case 0x4aa920u:case 0x4ab2e0u:case 0x4ac440u:case 0x4aef50u:return true;   // membership list, not an answer
    default:return false;
    }
}
bool object_display_callback(std::uint32_t cb){return cb==0x4a8a90u||cb==0x4a9030u||cb==0x4a9df0u||cb==0x4a8d80u;}
template<class F> bool run_objects(NativeRuntimeContext& c,driving::PcMatrixStack& matrices,PcSceneRenderer* renderer,std::vector<PcVehicleDrawCall>* draws,F&& body){
    auto& t=native_race_traffic(c);
    if(t.objects_latched){++t.object_skipped;return false;}
    const auto depth=matrices.depth;
    Run run{c,t,matrices};run.renderer=renderer;
    try{
        traffic_map(c,t);racers_in(c,t);
        // A display adds the lights; they (and anything its body maps) are dropped after it, so the
        // mapping can serve the next dispatch as a control dispatch's does (traffic_map_done).
        const auto display_mark=t.memory.mark();
        if(renderer)t.memory.map(0x899b98u,renderer->environment().lights_899b98.data(),renderer->environment().lights_899b98.size());
        PcRaceContext ctx{t.memory,matrices,[&](const PcRaceCall& k){return run(k);},draws};
        ctx.object_motion=&t.object_motion;
        run.ctx=&ctx;
        body(ctx);
        racers_out(c,t);ints_out(c,t);
        if(renderer)t.memory.release(display_mark);
        traffic_map_done(c,t);
        return true;
    }catch(const TrafficUnported& e){fault_log("%s: %s","race traffic",e.what());t.object_fault=e.pc;t.object_error=e.what();}
    catch(const PcRaceUnmapped& e){OR2_PORT_FAULT();t.object_fault=e.address;t.object_error=std::string("unmapped PC address: ")+e.what();fault_log("objects unmapped: 0x%x %s",unsigned(e.address),t.object_error.c_str());}
    catch(const std::exception& e){OR2_PORT_FAULT();t.object_fault=0x4a8a90u;t.object_error=e.what();fault_log("objects exception: %s",t.object_error.c_str());}
    while(matrices.depth>depth)driving::pc_matrix_pop(matrices);
    t.objects_latched=true;
    std::fprintf(stderr,"course objects latched: %s (mode %u variant %u, last service %x)\n",t.object_error.c_str(),
        unsigned(c.mode_state.current),unsigned(c.game_mode.game_variant),unsigned(t.last_routed_pc));
    return false;
}
}
bool native_race_traffic_object_invoke(NativeRuntimeContext& c,std::uint32_t callback,driving::PcMatrixStack& matrices){
    if(!object_control_callback(callback)||OR2_ENV_ON("OR2_NO_OBJECTS"))return false;
    OR2_PERF_ZONE("course object control");
    auto& t=native_race_traffic(c);
    const std::uint32_t ev=c.event_state.current_slot;
    const std::uint32_t work=ev<410u?c.event_state.slots[ev].work_token:0u;
    if(OR2_ENV_ON("OR2_OBJECTS_TRACE"))std::fprintf(stderr,"[objects] frame %u event %x callback %x work %x flags %x\n",c.completed_frames,ev,callback,work,ev<410u?unsigned(c.event_state.slots[ev].flags):0u);
    if(callback==0x4aef50u)++t.object_dests;
    else if(ev<410u&&callback==c.event_state.slots[ev].init_callback)++t.object_inits;
    else ++t.object_controls;
    TrafficReuseEntry reuse;
    run_objects(c,matrices,nullptr,nullptr,[&](PcRaceContext& ctx){
        if(!traffic_object_callback(ctx,callback,work))throw TrafficUnported(callback,"course object callback");});
    return true;
}
bool native_race_objects_display(NativeRuntimeContext& c,PcSceneRenderer& r,std::uint32_t callback,std::uint32_t work){
    if(!object_display_callback(callback))return false;
    OR2_PERF_ZONE("course object display");
    auto& t=native_race_traffic(c);
    if(OR2_ENV_ON("OR2_OBJECTS_TRACE"))std::fprintf(stderr,"[objects] frame %u display %x work %x\n",c.completed_frames,callback,work);
    TrafficReuseEntry reuse;map_reuse().display=true;   // back-to-back object displays keep the traffic mapping (traffic_map)
    std::vector<PcVehicleDrawCall> draws;
    if(!run_objects(c,r.matrices(),&r,&draws,[&](PcRaceContext& ctx){
        if(!traffic_object_callback(ctx,callback,work))throw TrafficUnported(callback,"course object display");}))return true;
    ++t.object_displays;
    try{OR2_PERF_ZONE("course object draw list");(void)native_race_draw_list_execute(c,r,draws);}
    catch(const std::exception& e){OR2_PORT_FAULT();++t.object_draw_faults;if(t.object_error.empty())t.object_error=std::string("object draw list: ")+e.what();}
    return true;
}
bool native_race_traffic_cs_diff(NativeRuntimeContext& c,driving::PcMatrixStack& matrices,std::uint32_t a,std::uint32_t b,std::int32_t& out){
    auto& t=native_race_traffic(c);
    const auto depth=matrices.depth;
    Run run{c,t,matrices};
    try{
        map_memory(c,t);racers_in(c,t);
        PcRaceContext ctx{t.memory,matrices,[&](const PcRaceCall& k){return run(k);},nullptr};
        run.ctx=&ctx;
        out=std::int32_t(traffic_control_part(ctx,0x46f990u,a,b));
        racers_out(c,t);ints_out(c,t);
        return true;
    }catch(const std::exception&){OR2_PORT_FAULT();}
    while(matrices.depth>depth)driving::pc_matrix_pop(matrices);
    return false;
}
// Car services the player car's CommonPlCar (4A8100) shares with the traffic module:
// 479670 othcarGetR. The player car work is mapped at its event-8 token.
bool native_race_traffic_car_service(NativeRuntimeContext& c,std::uint32_t pc,std::uint32_t car,driving::PcMatrixStack& matrices){
    if(pc!=0x479670u||car==0u)return false;
    auto& t=native_race_traffic(c);
    if(t.latched)return false;
    return run_traffic(c,matrices,[&](PcRaceContext& ctx){traffic_control_part(ctx,pc,car,0,0);});
}
// One traffic-module routine on a car outside the race (504E70 / 46E4B0 / 46E740 for the
// OUTRUN2SP car-select car, 475670): a failure is reported, the module is not latched.
bool native_race_traffic_car_call(NativeRuntimeContext& c,std::uint32_t pc,std::uint32_t car,driving::PcMatrixStack& matrices,std::uint32_t& result,std::string& error){
    if(pc!=0x504e70u&&pc!=0x46e4b0u&&pc!=0x46e740u)return false;
    auto& t=native_race_traffic(c);
    const auto depth=matrices.depth;
    Run run{c,t,matrices};
    try{
        map_memory(c,t);racers_in(c,t);
        PcRaceContext ctx{t.memory,matrices,[&](const PcRaceCall& k){return run(k);},nullptr};
        run.ctx=&ctx;
        result=traffic_control_part(ctx,pc,car,0,0);
        racers_out(c,t);ints_out(c,t);
        return true;
    }catch(const std::exception& e){OR2_PORT_FAULT();error=e.what();}
    while(matrices.depth>depth)driving::pc_matrix_pop(matrices);
    return false;
}
bool native_race_traffic_ranking(NativeRuntimeContext& c,std::uint32_t car,driving::PcMatrixStack& matrices){
    auto& t=native_race_traffic(c);
    if(t.latched)return false;
    ++t.rankings;
    return run_traffic(c,matrices,[&](PcRaceContext& ctx){traffic_control_part(ctx,0x476760u,car,0,0);});
}
namespace {
// The translated LAN car code (race_network_cars_tr.cpp) over the traffic module's memory,
// with the network module's blocks (remote players' states) and the course roots mapped.
template<class F> void network_cars_call(NativeRuntimeContext& c,driving::PcMatrixStack& matrices,PcRaceContext& ctx,F&& body){
    native_network_map_shared(c,ctx.m);
    auto& w=c.race.car_world;   // CommRace 7DE418.. (7DF334 history indices) and the car request list 841AC0 (4A5830)
    if(!ctx.m.mapped(0x7de418u,4))ctx.m.map(0x7de418u,w.commrace_7de418.data(),w.commrace_7de418.size());
    if(!ctx.m.mapped(0x7dd138u,1))ctx.m.map(0x7dd138u,&w.slot_7dd138,1);
    ctx.m.map(0x7f1938u,reinterpret_cast<std::uint8_t*>(&w.clock_7f1938),4);   // over the NAVI block copy
    if(!ctx.m.mapped(0x83db30u,4))ctx.m.map(0x83db30u,w.ghost_83db30.data(),w.ghost_83db30.size());
    if(!ctx.m.mapped(0x83036du,1))ctx.m.map(0x83036du,&c.start_mode.vehicle_variant_83036d,1);
    if(!ctx.m.mapped(0x841bc8u,4))ctx.m.map(0x841ac0u,c.vehicle_creation.object.data(),0x110u);   // records + 841BC8 count (841BD0.. is car_world.vibrate)
    const PcRaceService service=[&](const PcRaceCall& k)->std::uint32_t{
        switch(k.pc){
        case 0x504e70u:case 0x46e4b0u:return traffic_control_part(ctx,k.pc,k.args[0],k.args[1],k.args[2]);
        case 0x580f92u:return 0u;                     // printf (debug output)
        case 0x44c2c0u:return ctx.m.u32(0x7d30acu);   // mov eax,[7D30AC]
        default:return ctx.service(k);
        }};
    const TranslatedModule module{network_cars_functions,nullptr,{},nullptr,&matrices,
        &c.event_function36.pc_crt_random_state,network_cars_code_data};
    body(service,module);
}
}
bool native_race_network_call(NativeRuntimeContext& c,driving::PcMatrixStack& matrices,std::uint32_t pc,
                              std::initializer_list<std::uint32_t> args,std::uint32_t& eax,
                              std::uint32_t ecx,std::uint32_t* scratch){
    auto& t=native_race_traffic(c);
    if(t.latched)return false;
    return run_traffic(c,matrices,[&](PcRaceContext& ctx){
        network_cars_call(c,matrices,ctx,[&](const PcRaceService& service,const TranslatedModule& module){
            if(scratch)ctx.m.map(NetworkCallScratch,reinterpret_cast<std::uint8_t*>(scratch),4);
            const std::vector<std::uint32_t> a(args);
            if(traffic_network_call(ctx,pc,ecx,a.data(),a.size(),eax))return;
            eax=translated_call(ctx.m,service,module,pc,ecx,args);});});
}
namespace {
// 4829D0 (46C240, ECX = 7F9460): the request script of the current stage. +A8 >= 3: already
// loaded. +168 == -1: the stage key +13C = 44C830 (the selected record 7D30A8 +4; 0xF without a
// selection: the record 7D2DE0) and its course id +140 = [descriptor +14] +0; else +13C = +168
// and +16C = 44C940(+168) - 1. Then 4F12A0("\Scripts\bin\" 64EF38[+140] ".bin", +A0, 1, 1); once
// read: +170 += 1, +168 = -1, +100[+170] = +140, +5810 = +70 when +68, 482820, +170 -= 1 when +148.
// The records' descriptor words are the native course tables' tokens (course_descriptor_tables_r078).
// A model resource (448AD0 id, 7): the AREA module's resident set, the file 633558[id] read from
// the retail tree; 448960: resident.
bool requests_model_request(NativeRuntimeContext& c,std::uint32_t id){
    if(id>=0x223u)return false;
    std::string path;const std::uint32_t token=exe_image_u32(0x633558u+id*4u);
    for(std::uint32_t i=0;token&&i<200u;++i){const char ch=char(*exe_image_bytes(token+i,1));if(!ch)break;path.push_back(ch);}
    auto* retail=c.event_function36.retail_assets;std::string error;
    // Port (fork stutters, 2026-11-21): with background reads the file is only looked for and read ahead;
    // reading and inflating it here took 16 to 21 ms of the game thread at C2C section changes on the Switch.
    if(!retail||path.empty())return false;
    if(retail_asset_background_synchronous()){if(!retail_asset_guest_path(*retail,path,true,&error))return false;}
    else{if(!retail_asset_exists(*retail,path))return false;retail_asset_read_ahead(*retail,path,true);}
    auto& area=native_race_area(c);area.requested.insert(id);area.released.erase(id);return true;
}
// 481590 (46C4D0, ECX = 7F9460): +E8 > 1 -> 1; state 0 requests (448AD0 mode 7) the 64F090
// resources whose +B0 flag is 1, state 1, 0; state 1 -> 2 and 1 once they are all resident.
std::uint32_t requests_resources_481590(NativeRuntimeContext& c,PcRaceMemory& m){
    constexpr std::uint32_t B=NativeRaceTraffic::RequestsBase;
    const std::int32_t st=m.i32(B+0xe8u);
    if(st>1)return 1u;
    if(st==0){
        for(std::uint32_t k=0;k<14u;++k)if(m.u32(B+0xb0u+k*4u)==1u&&!requests_model_request(c,m.u32(0x64f090u+k*4u)))
            throw TrafficUnported(0x448ad0u,"request object model unavailable");
        m.put32(B+0xe8u,1u);return 0u;
    }
    if(st==1){
        auto& area=native_race_area(c);bool ready=true;
        for(std::uint32_t k=0;k<14u;++k)if(m.u32(B+0xb0u+k*4u)==1u&&!area.requested.count(m.u32(0x64f090u+k*4u)))ready=false;
        if(ready){m.put32(B+0xe8u,2u);return 1u;}
    }
    return 0u;
}
std::uint32_t requests_stage_script_4829d0(NativeRuntimeContext& c,PcRaceContext& ctx,driving::PcMatrixStack& matrices){
    auto& m=ctx.m;constexpr std::uint32_t B=NativeRaceTraffic::RequestsBase;
    auto service=[&](std::uint32_t pc,std::initializer_list<std::uint32_t> args){
        PcRaceCall k{};k.pc=pc;for(auto v:args)k.args[k.argc++]=v;return ctx.service(k);};
    if(m.i32(B+0xa8u)>=3)return 1u;
    const auto& rt=c.game_mode.course_runtime;
    auto course_id=[&](const std::array<std::uint8_t,driving::PcCourseRecord44d720Size>& record)->std::uint32_t{
        std::uint32_t token;std::memcpy(&token,record.data()+0x14u,4);
        if(!c.game_mode.course_assets)throw TrafficUnported(0x4829d0u,"no course descriptors");
        const auto tables=driving::course_descriptor_tables_r078(c.game_mode.course_assets->descriptors);
        for(std::size_t i=0;i<tables.primary_count;++i)if(tables.primary[i].token==token&&tables.primary[i].size>=4u){
            std::uint32_t id;std::memcpy(&id,tables.primary[i].data,4);return id;}
        throw TrafficUnported(0x4829d0u,"stage descriptor token not in the course tables");};
    if(m.u32(B+0x168u)==0xffffffffu){
        const std::uint32_t sel=(m.mapped(0x7d3188u,4u)?m.u32(0x7d3188u):0u);
        std::uint32_t key=0xfu;
        if(sel&&m.mapped(sel+4u,4u))key=m.u32(sel+4u);
        else if(rt.selected_copy_active)std::memcpy(&key,rt.selected_7d30a8.data()+4u,4);   // 44C830
        m.put32(B+0x13cu,key);
        if(key==0xfu){std::uint32_t k2;std::memcpy(&k2,rt.selected_7d2de0.data()+4u,4);m.put32(B+0x13cu,k2);m.put32(B+0x140u,course_id(rt.selected_7d2de0));}
        else{
            const std::uint32_t desc=(sel&&m.mapped(sel+0x14u,4u))?m.u32(sel+0x14u):0u;
            m.put32(B+0x140u,(desc&&m.mapped(desc,4u))?m.u32(desc):course_id(rt.selected_7d30a8));
        }
    }else{
        const std::uint32_t v=m.u32(B+0x168u);
        m.put32(B+0x13cu,v);m.put32(B+0x16cu,service(0x44c940u,{v})-1u);
    }
    const std::uint32_t id=m.u32(B+0x140u);
    if(id>=0x42u)throw TrafficUnported(0x4829d0u,"course id outside the 64EF38 script names");
    const std::uint32_t name=m.u32(0x64ef38u+id*4u);
    std::string path="\\Scripts\\bin\\"+guest_string(m,name)+".bin";                  // 5802DD(buf, 5A4310, name)
    constexpr std::uint32_t Scratch=NativeRaceTraffic::RequestsHeapBase+NativeRaceTraffic::RequestsHeapSize-0x100u;
    guest_put_string(m,Scratch,path);
    if(!service(0x4f12a0u,{Scratch,B+0xa0u,1u,1u}))return 0u;
    const std::uint32_t n=m.u32(B+0x170u)+1u;
    m.put32(B+0x168u,0xffffffffu);m.put32(B+0x170u,n);m.put32(B+0x100u+n*4u,m.u32(B+0x140u));
    if(m.u32(B+0x68u))m.put32(B+0x5810u,m.u32(B+0x70u));
    {PcRaceCall k{};k.pc=0x482820u;k.ecx=B;(void)bulk_call(m,ctx.service,k,&matrices,&c.event_function36.pc_crt_random_state,&bulk_pure_callees());}
    if(m.u32(B+0x148u))m.put32(B+0x170u,m.u32(B+0x170u)-1u);
    return 1u;
}
}
// The C2C request manager 7F9460 (variant 5): one of its entries (46C2xx..46C5xx, the manager
// methods 481xxx / 482xxx / 4Fxxxx / 50xxxx with ECX = 7F9460) over the traffic module's memory
// (its block and heap mapped there). The translated originals until the native port.
namespace {
// OR2_REQ_DIFF=1: a native request manager method against its translated original. Both run from
// the same block / heap / cells; the translated result is kept, the first differing bytes of
// the native run are reported (once per method). Services they call run twice.
struct RequestsSnapshot {
    std::vector<std::uint8_t> block;std::vector<std::uint8_t> heap_bytes;std::vector<std::vector<std::uint8_t>> cells;
    std::unique_ptr<GuestHeap> heap;
    std::uint32_t crt_random{};std::array<std::uint8_t,12> seeds{};   // rand() 580F40 and the 46C570 LCGs 6A4E2C
    FrontendSprites sprites;   // the sprite pool: both runs allocate the same handles
    RequestsSnapshot(NativeRuntimeContext& c,NativeRaceTraffic& t):block(t.requests_7f9460),crt_random(c.event_function36.pc_crt_random_state),seeds(t.seeds_6a4e2c),sprites(c.event_function36.frontend_sprites){
        if(t.requests_heap)heap=std::make_unique<GuestHeap>(*t.requests_heap);
        for(const auto& [base,bytes]:t.requests_cells)cells.push_back(bytes);
    }
    void restore(NativeRuntimeContext& c,NativeRaceTraffic& t)const{
        c.event_function36.pc_crt_random_state=crt_random;t.seeds_6a4e2c=seeds;
        c.event_function36.frontend_sprites=sprites;
        t.requests_7f9460=block;if(heap&&t.requests_heap)*t.requests_heap=*heap;
        for(std::size_t i=0;i<cells.size()&&i<t.requests_cells.size();++i)t.requests_cells[i].second=cells[i];
    }
};
void requests_diff_report(std::uint32_t pc,NativeRaceTraffic& t,const RequestsSnapshot& want){
    static std::set<std::uint32_t> reported;
    std::string out;unsigned shown=0;
    auto cmp=[&](const char* what,std::uint32_t base,const std::vector<std::uint8_t>& a,const std::vector<std::uint8_t>& b,std::size_t skip_tail=0){
        for(std::size_t i=0;i+skip_tail<a.size()&&i<b.size();++i)if(a[i]!=b[i]&&shown<16){
            char line[64];std::snprintf(line,sizeof line," %s %08X:%02X/%02X",what,unsigned(base+i),unsigned(a[i]),unsigned(b[i]));out+=line;++shown;}};
    cmp("block",NativeRaceTraffic::RequestsBase,want.block,t.requests_7f9460);
    if(want.heap&&t.requests_heap)cmp("heap",NativeRaceTraffic::RequestsHeapBase,want.heap->bytes(),t.requests_heap->bytes(),0x1000u);   // the top 0x1000: native locals (race_requests.cpp Scratch / frames)
    for(std::size_t i=0;i<want.cells.size()&&i<t.requests_cells.size();++i)cmp("cell",t.requests_cells[i].first,want.cells[i],t.requests_cells[i].second);
    if(!shown){if(reported.insert(pc|0x80000000u).second)std::fprintf(stderr,"[reqdiff] %06X native = translated\n",pc);return;}
    static unsigned shown_lines=0;
    if(shown_lines++<40u)std::fprintf(stderr,"[reqdiff] %06X translated/native:%s\n",pc,out.c_str());
}
}
bool native_race_requests_call(NativeRuntimeContext& c,driving::PcMatrixStack& matrices,std::uint32_t pc,
                               std::initializer_list<std::uint32_t> args,std::uint32_t& eax,std::uint32_t ecx){
    auto& t=native_race_traffic(c);
    if(t.latched)return false;
    bool done=false;
    const bool ok=run_traffic(c,matrices,[&](PcRaceContext& ctx){
        if(pc==0x46c240u){eax=requests_stage_script_4829d0(c,ctx,matrices);done=true;return;}
        if(pc==0x46c4d0u){eax=requests_resources_481590(c,ctx.m);done=true;return;}
        PcRaceCall k{};k.pc=pc;k.ecx=ecx;k.argc=std::uint32_t(args.size());
        unsigned i=0;for(auto a:args)k.args.at(i++)=a;
        // the native ports (race_requests.cpp); OR2_REQ_DIFF: against the translated original
        // OR2_REQ_DIFF=1 (every port) or =PC[,PC..]: the first 300 calls of each, or with
        // OR2_REQ_DIFF_EVERY=N every Nth call (both runs' side effects outside the manager's
        // memory happen twice)
        {static const char* diff_env=std::getenv("OR2_REQ_DIFF");
         static const unsigned every=std::getenv("OR2_REQ_DIFF_EVERY")?unsigned(std::strtoul(std::getenv("OR2_REQ_DIFF_EVERY"),nullptr,10)):0u;
         static std::map<std::uint32_t,unsigned> diff_calls;
         const bool diff=diff_env&&(std::string(diff_env)=="1"||std::string(","+std::string(diff_env)+",").find(","+hex(pc)+",")!=std::string::npos)
                         &&(every?(diff_calls[pc]++%every)==0u:diff_calls[pc]++<300u);
         std::uint32_t r{};
         if(!diff&&race_requests_native(ctx,k,r)){eax=r;done=true;return;}
         if(diff&&bulk_translated(pc)){
             const RequestsSnapshot before(c,t);
             PcRaceCall n=k;std::uint32_t nr{};
             if(race_requests_native(ctx,n,nr)){
                 const RequestsSnapshot native(c,t);before.restore(c,t);
                 eax=bulk_call(ctx.m,ctx.service,k,&matrices,&c.event_function36.pc_crt_random_state,&bulk_pure_callees());
                 const RequestsSnapshot translated(c,t);native.restore(c,t);
                 requests_diff_report(pc,t,translated);translated.restore(c,t);
                 done=true;return;}
         }}
        // 46C2xx..46C4xx wrappers outside the bulk translation: their method (ECX = 7F9460)
        static constexpr std::pair<std::uint32_t,std::uint32_t> Methods[]{
            {0x46c200u,0x482140u},{0x46c210u,0x481810u},{0x46c220u,0x481a40u},{0x46c230u,0x482cf0u},
            {0x46c240u,0x4829d0u},{0x46c250u,0x481bc0u},{0x46c260u,0x481490u},{0x46c270u,0x481500u},
            {0x46c2b0u,0x481640u},{0x46c2c0u,0x482af0u},{0x46c380u,0x481650u},{0x46c4c0u,0x481540u},
            {0x46c4d0u,0x481590u},{0x46c440u,0x481760u}};
        if(!bulk_translated(k.pc))for(const auto& [w,method]:Methods)if(w==k.pc){k.pc=method;k.ecx=NativeRaceTraffic::RequestsBase;break;}
        if(k.pc==0x46c1f0u&&!bulk_translated(k.pc)){k.pc=0x481250u;k.ecx=NativeRaceTraffic::RequestsBase;k.argc=1;k.args[0]=0u;}
        // 465160..4659F0 (the race end's 4FE290 place picture on +5D28): the sprite resources'
        // native owner, as the request objects' own calls reach it
        if(k.pc>=0x465160u&&k.pc<=0x4659f0u){std::uint32_t missing_pc=0;
            if(native_race_requests_sprite_resource(c,ctx.m,k,eax,missing_pc)){done=true;return;}
            throw TrafficUnported(missing_pc?missing_pc:pc,"sprite resource service");}
        if(!bulk_translated(k.pc))throw TrafficUnported(pc,"request manager entry neither native nor translated");
        eax=bulk_call(ctx.m,ctx.service,k,&matrices,&c.event_function36.pc_crt_random_state,&bulk_pure_callees());done=true;});
    return ok&&done;
}
// Host test hook (game_selftest --services): the traffic service cases in their own context.
bool native_race_traffic_context_run(NativeRuntimeContext& c,const std::function<void(PcRaceContext&)>& body){
    std::array<std::uint8_t,0x400> matrix_bytes{};
    driving::PcMatrixStack matrices{driving::Bytes(matrix_bytes.data(),matrix_bytes.size()),0,0,16};
    auto& t=native_race_traffic(c);
    return run_traffic(c,matrices,[&](PcRaceContext& ctx){body(ctx);})&&t.error.empty();
}
// 417D49 -> 4819C0: the C2C photo request's shot (5E5858 +18 = 507DE0) on the renderer.
bool native_race_requests_photo(NativeRuntimeContext& c,PcSceneRenderer& r){
    auto& t=native_race_traffic(c);
    if(t.latched||!c.start_mode.manager_state_7f94c0)return false;
    {auto& d=r.flush_context().device;for(const auto h:t.photo.releases)d.release(h);t.photo.releases.clear();}
    auto& matrices=r.matrices();
    const auto depth=matrices.depth;
    Run run{c,t,matrices};run.renderer=&r;
    try{
        map_memory(c,t);racers_in(c,t);
        t.memory.map(0x899b98u,r.environment().lights_899b98.data(),r.environment().lights_899b98.size());
        PcRaceContext ctx{t.memory,matrices,[&](const PcRaceCall& k){return run(k);},nullptr};   // no draw list: the shot runs at once
        run.ctx=&ctx;
        PcRaceCall k{};k.pc=0x4819c0u;k.ecx=NativeRaceTraffic::RequestsBase;
        std::uint32_t r{};   // the request port (race_requests.cpp: its 507DE0 natively), as the 481810 display
        if(!race_requests_native(ctx,k,r))(void)bulk_call(ctx.m,ctx.service,k,&matrices,&c.event_function36.pc_crt_random_state,&bulk_pure_callees());
        racers_out(c,t);ints_out(c,t);
        ++t.photo.shots;
    }catch(const TrafficUnported& e){fault_log("%s: %s","race traffic",e.what());t.fault=e.pc;t.error=e.what();}
    catch(const PcRaceUnmapped& e){OR2_PORT_FAULT();t.fault=e.address;t.error=std::string("unmapped PC address: ")+e.what();fault_log("photo unmapped: 0x%x %s",unsigned(e.address),t.error.c_str());}
    catch(const std::exception& e){OR2_PORT_FAULT();t.fault=0x4819c0u;t.error=e.what();fault_log("photo exception: %s",t.error.c_str());}
    if(!t.error.empty()){
        while(matrices.depth>depth)driving::pc_matrix_pop(matrices);
        t.latched=true;std::fprintf(stderr,"race traffic latched: %s\n",t.error.c_str());return false;}
    return true;
}
// 46C210 (event 0x190 display) -> 481810: the request objects' displays (vtable +10), their render
// leaves recorded then executed on the renderer (a fault latches the traffic module).
bool native_race_requests_display(NativeRuntimeContext& c,PcSceneRenderer& r){
    auto& t=native_race_traffic(c);
    if(t.latched){++t.skipped;return true;}
    auto& matrices=r.matrices();
    const auto depth=matrices.depth;
    std::vector<PcVehicleDrawCall> draws;
    Run run{c,t,matrices};run.renderer=&r;
    try{
        map_memory(c,t);racers_in(c,t);
        t.memory.map(0x899b98u,r.environment().lights_899b98.data(),r.environment().lights_899b98.size());
        PcRaceContext ctx{t.memory,matrices,[&](const PcRaceCall& k){return run(k);},&draws};
        run.ctx=&ctx;
        PcRaceCall k{};k.pc=0x481810u;k.ecx=NativeRaceTraffic::RequestsBase;
        std::uint32_t r{};   // the native port (race_requests.cpp), the translated original with OR2_REQ_DIFF
        if(OR2_ENV_ON("OR2_REQ_DIFF")||!race_requests_native(ctx,k,r))
            (void)bulk_call(ctx.m,ctx.service,k,&matrices,&c.event_function36.pc_crt_random_state,&bulk_pure_callees());
        racers_out(c,t);ints_out(c,t);
    }catch(const TrafficUnported& e){fault_log("%s: %s","race traffic",e.what());t.fault=e.pc;t.error=e.what();}
    catch(const PcRaceUnmapped& e){OR2_PORT_FAULT();t.fault=e.address;t.error=std::string("unmapped PC address: ")+e.what();fault_log("requests display unmapped: 0x%x %s",unsigned(e.address),t.error.c_str());}
    catch(const std::exception& e){OR2_PORT_FAULT();t.fault=0x481810u;t.error=e.what();fault_log("requests display exception: %s",t.error.c_str());}
    while(matrices.depth>depth)driving::pc_matrix_pop(matrices);
    if(!t.error.empty()){
        t.latched=true;std::fprintf(stderr,"race traffic latched: %s\n",t.error.c_str());return true;}
    try{(void)native_race_draw_list_execute(c,r,draws);}
    catch(const std::exception& e){OR2_PORT_FAULT();++t.request_draw_faults;if(t.request_draw_error.empty())t.request_draw_error=std::string("481810 draw list: ")+e.what();}
    return true;
}
bool native_race_requests_event(NativeRuntimeContext& c,std::uint32_t callback,std::uint32_t work,driving::PcMatrixStack& matrices){
    if(callback!=0x46c1f0u&&callback!=0x46c200u&&callback!=0x46c210u&&callback!=0x46c230u)return false;
    std::uint32_t eax{};
    (void)native_race_requests_call(c,matrices,callback,{work},eax,0u);   // a fault latches the traffic module (reported)
    return true;
}
bool native_race_network_grid_4a6ed0(NativeRuntimeContext& c,driving::PcMatrixStack& matrices,std::uint32_t car){
    // 4A6F50..4A6FCB (GamePlCar init, variant 4): the grid slot 5C2500[456E00(+1054)] when
    // 4963B0, else slot 0; X mirrored on presets 0 / 2; then 43F730(+14, +5C, [+5C]).
    return run_traffic(c,matrices,[&](PcRaceContext& ctx){
        network_cars_call(c,matrices,ctx,[&](const PcRaceService& service,const TranslatedModule& module){
            auto& m=ctx.m;
            std::uint32_t slot=0;
            if(service(PcRaceCall{0x4963b0u}))slot=m.u32(0x7de478u+m.u32(car+0x1054u)*0x6cu);   // 456E00
            for(std::uint32_t k=0;k<12u;k+=4)m.put32(car+0x14u+k,m.u32(0x5c2500u+slot*12u+k));
            const auto preset=c.start_mode.course_preset;
            if(preset==0u||preset==2u)m.putf(car+0x14u,0.0f-m.f32(car+0x14u));
            const std::uint32_t arg[3]{car+0x14u,car+0x5cu,m.u32(car+0x5cu)};std::uint32_t r=0;
            (void)traffic_network_call(ctx,0x43f730u,0,arg,3,r);});});
}
bool native_race_traffic_car_invoke(NativeRuntimeContext& c,std::uint32_t callback,driving::PcMatrixStack& matrices){
    if(network_car_callback(callback)){
        // The LAN cars through the translated original (race_network_cars_tr.cpp) over the
        // traffic module's memory; the remote players' states are the network module's.
        const std::uint32_t event=c.event_state.current_slot;
        if(event>=c.event_state.slots.size()||!network_car_slot(c.event_state.slots[event]))return false;
        const std::uint32_t work=c.event_state.slots[event].work_token;
        auto& t=native_race_traffic(c);
        if(callback==0x4a5f10u||callback==0x4a5b90u)++t.car_inits;else ++t.car_controls;
        run_traffic(c,matrices,[&](PcRaceContext& ctx){
            network_cars_call(c,matrices,ctx,[&](const PcRaceService& service,const TranslatedModule& module){
                const std::uint32_t arg[1]{work};std::uint32_t r=0;
                if(OR2_ENV_ON("OR2_NET_DIFF")){   // debug: the translated original against the native port
                    const std::pair<std::uint32_t,std::uint32_t> spans[]{{work,0x10f0u},{0x7dd140u,0x7de418u-0x7dd140u},{0x7df334u,0x20u},{0x7de480u,0x6cu*8u},{0x841ac0u,0x110u}};
                    auto snap=[&]{std::vector<std::uint8_t> v;for(auto [a,n]:spans){const auto* p=ctx.m.at(a,n);v.insert(v.end(),p,p+n);}return v;};
                    auto load=[&](const std::vector<std::uint8_t>& v){std::size_t o=0;for(auto [a,n]:spans){std::memcpy(ctx.m.at(a,n,true),v.data()+o,n);o+=n;}};
                    const auto s0=snap();
                    (void)translated_call(ctx.m,service,module,callback,0,{work});
                    const auto s1=snap();load(s0);
                    (void)traffic_network_call(ctx,callback,0,arg,1,r);
                    const auto s2=snap();
                    std::size_t o=0;unsigned shown=0;
                    for(auto [a,n]:spans){for(std::uint32_t k=0;k<n;++k)if(s1[o+k]!=s2[o+k]&&shown<12){
                        if(!shown)std::fprintf(stderr,"[netdiff] %06X frame %u:",callback,ctx.m.u32(0x7f1938u));
                        std::fprintf(stderr," %08X:%02X/%02X",a+k,s1[o+k],s2[o+k]);++shown;}o+=n;}
                    if(shown)std::fprintf(stderr,"\n");
                }else if(!traffic_network_call(ctx,callback,0,arg,1,r))(void)translated_call(ctx.m,service,module,callback,0,{work});
                if(OR2_ENV_ON("OR2_NET_DEBUG")&&(t.car_controls%60u)==1u){
                    const std::uint32_t sl=ctx.m.u32(work+0x1054u);
                    std::fprintf(stderr,"[netcar] clock %u index %u hist",ctx.m.u32(0x7f1938u),ctx.m.u32(0x7df334u+sl*4u));
                    for(std::uint32_t k=0;k<6;++k)std::fprintf(stderr," %d",ctx.m.i32(0x7ee2acu+sl*0x900u+k*0x90u));
                    std::fprintf(stderr," | 7DD140 %08X\n",ctx.m.u32(0x7dd140u+sl*0x30cu));}
                if(OR2_ENV_ON("OR2_NET_DEBUG")&&(t.car_controls%60u)==1u)
                    std::fprintf(stderr,"[netcar] %06X work %08X slot %u pos %.2f %.2f %.2f speed %.3f\n",callback,work,ctx.m.u32(work+0x1054u),
                        double(ctx.m.f32(work+0x14u)),double(ctx.m.f32(work+0x18u)),double(ctx.m.f32(work+0x1cu)),double(ctx.m.f32(work+0x1c4u)));});});
        return true;
    }
    if(callback!=0x4ad280u&&callback!=0x4ad310u&&callback!=0x4704a0u&&callback!=0x47e780u)return false;
    const std::uint32_t event=c.event_state.current_slot;
    if(event>=c.event_state.slots.size()||!native_traffic_car_slot(c.event_state.slots[event]))return false;
    const std::uint32_t work=c.event_state.slots[event].work_token;
    auto& t=native_race_traffic(c);
    TrafficReuseEntry reuse;
    if(callback!=0x47e780u){++t.car_inits;run_traffic(c,matrices,[&](PcRaceContext& ctx){traffic_car_init(ctx,callback,work);});}
    else{++t.car_controls;run_traffic(c,matrices,[&](PcRaceContext& ctx){traffic_car_control_47e780(ctx,work);});}
    return true;
}
std::string native_race_traffic_status(const NativeRuntimeContext& c){
    std::ostringstream o;
    if(!c.race_traffic){o<<"race traffic: not started";return o.str();}
    const auto& t=*c.race_traffic;
    o<<"race traffic inits="<<t.inits<<" controls="<<t.controls<<" destroys="<<t.destroys<<" cars: init="<<t.car_inits
     <<" ctrl="<<t.car_controls<<" dest="<<t.car_destroys<<" rankings="<<t.rankings<<" skipped="<<t.skipped<<" texture_swaps_not_applied="<<t.skipped_texture_swaps<<" latched="<<t.latched;
    if(t.latched)o<<" fault="<<hex(t.fault)<<" ("<<t.error<<")";
    if(t.object_inits||t.object_controls||t.object_displays||t.objects_latched){
        o<<" objects init="<<t.object_inits<<" ctrl="<<t.object_controls<<" disp="<<t.object_displays<<" dest="<<t.object_dests<<" skipped="<<t.object_skipped
         <<" draw_faults="<<t.object_draw_faults<<" sprites_pending="<<t.object_draws.size();
        if(t.objects_latched)o<<" OBJECTS LATCHED fault="<<hex(t.object_fault)<<" ("<<t.object_error<<")";}
    if(t.heart_runs||t.heart_latched){o<<" heart runs="<<t.heart_runs<<" skipped="<<t.heart_skipped<<" mode7f2428="<<c.race.car_world.heart_mode_7f2428;
        if(t.heart_latched)o<<" HEART LATCHED fault="<<hex(t.heart_fault)<<" ("<<t.heart_error<<")";}
    if(t.score_runs||t.score_latched){o<<" score runs="<<t.score_runs<<" skipped="<<t.score_skipped;
        if(t.score_latched)o<<" SCORE LATCHED fault="<<hex(t.score_fault)<<" ("<<t.score_error<<")";}
    o<<" call-attribution="<<(runtime_attribution_enabled()?"on":"off")<<" (enabled periods only) routed:";for(const auto& [pc,n]:t.routed)o<<' '<<hex(pc)<<'x'<<n;
    o<<" missing:";for(const auto& [pc,n]:t.missing)o<<' '<<hex(pc)<<'x'<<n;
    return o.str();
}
}
