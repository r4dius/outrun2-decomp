#include "platform/pc_scene_services.hpp"
#include "platform/pc_render_raster.hpp"
#include "platform/pc_render_texture_state.hpp"
#include "platform/pc_scenery_occlusion.hpp"
#include "system/runtime_attribution.hpp"
#include "platform/pc_async_slots.hpp"
#include "platform/render_worker_queue.hpp"
#include <algorithm>
#include <atomic>
#include <cstddef>
#include "system/port_fault.hpp"
#include "system/fault_log.hpp"
#include "enhancements/node_lists.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/arcade_models.hpp"
#include "system/dev_hooks.hpp"
#include "platform/race_events.hpp"
#include "system/perf.hpp"
#include <cstdlib>
#include "platform/bulk_fallback.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/race_robots_runtime.hpp"
#include "platform/race_hud_runtime.hpp"
#include "platform/sprite_2d_runtime.hpp"
#include <chrono>
#include "platform/race_end_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include "platform/translated_crt.hpp"   // the request manager's heap
#include "platform/native_race_effects.hpp"
#include "platform/native_runtime.hpp"
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_pmt_records.hpp"
#include "platform/pc_address_view.hpp"
#include "platform/retail_asset_store.hpp"
#include "system/exe_image.hpp"
#include "system/race_load_guard.hpp"
#include "platform/race_manager_runtime.hpp"   // event-359 owner (race_manager hook)
#include "driving/pc_crash.hpp"
#include "driving/pc_wall_rebound.hpp"
#include <cstdio>
#include <cstring>
#include <sstream>
#include <string_view>
#include <zlib.h>
#include "runtime/frame_profile.hpp"
namespace outrun::platform {
// START scene-owner world loaders (native_runtime.cpp): the same PC
// functions, owned by the runtime (lane state machines on START state).
std::uint32_t native_scene_owner_collision_43dba0(NativeRuntimeContext&,std::uint32_t,std::uint32_t);
std::uint32_t native_scene_owner_environment_44aa80(NativeRuntimeContext&,std::uint32_t,std::uint32_t,std::uint32_t);
std::uint32_t native_scene_owner_object_4f10d0(NativeRuntimeContext&,std::uint32_t);
std::uint32_t native_scene_owner_static_tables(NativeRuntimeContext&,std::uint32_t,std::uint32_t);
std::uint32_t native_scene_owner_environment_reset_44a080(NativeRuntimeContext&);   // course-prog: 44A1A0 tail
namespace {
using driving::Bytes;
constexpr std::uint32_t None=0xffffffffu;
std::string hex(std::uint32_t v){char t[16];std::snprintf(t,sizeof t,"%x",v);return t;}
std::uint32_t le32(const std::uint8_t* p){std::uint32_t v;std::memcpy(&v,p,4);return v;}
bool course_world_archive(std::string_view path){
    const auto starts_with=[path](std::string_view prefix){return path.compare(0,prefix.size(),prefix)==0;};
    // Connector and common connector-prop banks can be resident well before
    // their first layer-5 draw. Use the same stream budget as stage scenery.
    if(OR2_ENV_ON("OR2_TYPED_STREAM_CONNECTOR_BANKS")&&
       (starts_with("\\BK\\cs_BK_")||starts_with("\\BK\\cs_LRBK_")||
        starts_with("\\COMMON\\obj_course_obj_bk_")))
        return true;
    if(!starts_with("\\Stage\\"))return false;
    const auto name=path.substr(path.find_last_of('\\')+1u);
    return name.compare(0,6,"cs_CS_")==0||name.compare(0,18,"obj_course_obj_cs_")==0;
}
// Services whose EAX the AREA/SKY modules never use (every call site is a
// statement): when not ported they are counted and the callback continues.
bool void_service(std::uint32_t pc){
    switch(pc){
    case 0x407c30:case 0x407e40:case 0x4103a0:case 0x4103f0:case 0x4249f0:case 0x4278c0:case 0x429920:case 0x4299c0:
    case 0x42deb0:case 0x42dfb0:case 0x43de50:case 0x4401d0:case 0x440cd0:case 0x440d10:case 0x448990:case 0x448ad0:
    case 0x44a1a0:case 0x44fc60:case 0x4502d0:case 0x450310:case 0x451dd0:case 0x46c260:case 0x46c2c0:case 0x46c360:
    case 0x46c4c0:case 0x46fc30:case 0x4af550:case 0x4af560:case 0x4af570:case 0x4af580:case 0x4af590:case 0x4afb40:
    case 0x4afb50:case 0x4afb70:case 0x4afb80:case 0x4afd90:case 0x4ef850:case 0x4ef860:case 0x4efaf0:case 0x4efb50:
    case 0x4efd20:case 0x4f03a0:case 0x4f0600:case 0x4f0d10:case 0x4f11b0:case 0x4f21c0:
        return true;
    default:return false;
    }
}
// 450xxx / 44FF10: race-manager words 7D39xx (event 359 owner).
bool race_manager_service(std::uint32_t pc){
    switch(pc){
    case 0x4502c0:case 0x4502d0:case 0x450300:case 0x450310:case 0x450380:case 0x450130:case 0x44ff10:case 0x450630:
        return true;
    default:return false;
    }
}
// A free allocation window (none of the 0x1E holds an allocation), from the rotation's next one;
// the rotation alone once overwrote a list still in use after a MODELS switch kept windows alive.
std::uint32_t free_allocation_window(NativeRaceAreaRuntime& o){
    for(std::uint32_t k=0;k<0x1eu;++k){
        const auto base=RaceAreaAllocationBase+((o.next_allocation+k)%0x1eu)*RaceAreaAllocationWindow;
        if(!o.allocations.count(base)){o.next_allocation+=k+1u;return base;}
    }
    return RaceAreaAllocationBase+(o.next_allocation++%0x1eu)*RaceAreaAllocationWindow;   // all in use: the PC's rotation
}
// Geometry windows are reused at checkpoints and after the AREA owner is
// destroyed. Give every installed image a process-wide revision, including
// same-size replacements at the same address.
void install_geometry_image(NativeRaceAreaRuntime& area,std::uint32_t base,std::vector<std::uint8_t> image){
    static std::atomic<std::uint64_t> next_revision{1};
    area.allocations[base]=std::move(image);
    area.section_list_revision=next_revision.fetch_add(1,std::memory_order_relaxed);
}
// An allocation freed (440CD0 / 44FC60): with the window its list moved from, and its source.
void free_allocation(NativeRaceAreaRuntime& o,std::uint32_t base){
    if(static const bool trace=std::getenv("OR2_ARCADE_TIMING")!=nullptr;trace){   // Port diagnostic
        const auto src=o.allocation_sources.find(base);const auto m=o.allocation_moved.find(base);
        std::fprintf(stderr,"[area] free %x %s%s\n",base,src!=o.allocation_sources.end()?src->second.first.c_str():"(no source)",
            m!=o.allocation_moved.end()?" (moved: its first window too)":"");}
    o.allocations.erase(base);o.allocation_sources.erase(base);
    if(const auto m=o.allocation_moved.find(base);m!=o.allocation_moved.end()){
        o.allocations.erase(m->second);o.allocation_sources.erase(m->second);o.allocation_moved.erase(m);}
}
struct Service {
    NativeRuntimeContext& c;
    NativeRaceAreaRuntime& o;
    PcSceneRenderer* r;
    PcRaceContext* ctx{};
    void routed(std::uint32_t pc){if(runtime_attribution_enabled()&&o.routed[pc]++==0)o.routed_order.push_back({pc,o.frame});}
    [[noreturn]] void missing_value(std::uint32_t pc,const std::string& why){
        count_missing(pc,why);
        throw PcRaceMissingService(pc,"PC "+hex(pc)+": "+why);
    }
    void count_missing(std::uint32_t pc,const std::string& why){
        if(o.missing[pc]++==0)o.missing_order.push_back({pc,o.frame});
        if(!o.fault_pc){o.fault_pc=pc;o.fault="PC "+hex(pc)+": "+why;}
    }
    // 4249F0: a sound effect through the runtime's effect player (and recorded).
    void effect_4249f0(std::uint32_t id){
        o.sound_effects_4249f0.push_back(id);++o.recorded[0x4249f0];
        auto& f=c.event_function36;
        if(f.frontend_effect)(void)f.frontend_effect(f.frontend_effect_user,id);
    }
    // Void service without a port: counted, the module continues.
    std::uint32_t missing(std::uint32_t pc,const std::string& why){
        if(!void_service(pc))missing_value(pc,why);
        fault_log("race area: PC %X: %s",pc,why.c_str());
        count_missing(pc,why);return 0u;
    }
    std::string exe_string(std::uint32_t a){
        std::string s;for(std::uint32_t i=0;i<260u;++i){const auto ch=o.memory.u8(a+i);if(!ch)return s;s.push_back(char(ch));}
        throw std::runtime_error("PC string at "+hex(a)+" not terminated");
    }
    RetailAssetStore* retail(){return c.event_function36.retail_assets;}
    // Resources: START's requests (49B390 mode 8/9/10, 49B3F0 448AD0) and
    // this module's 448AD0 requests, read synchronously from the retail
    // tree (the runtime's resource model, as START's 448980 gate).
    bool start_resident(std::uint32_t id){
        const auto& s=c.start_mode;
        for(std::uint32_t k=0;k<s.scene_owner_resource_count&&k<s.scene_owner_resource_ids.size();++k)if(s.scene_owner_resource_ids[k]==id)return true;
        for(auto v:s.scene_owner_list_836850)if(v==id)return true;
        for(auto v:s.scene_owner_requests_448ad0)if(v==id)return true;
        return false;
    }
    bool resident(std::uint32_t id){
        if(o.released.count(id))return false;
        return start_resident(id)||o.requested.count(id)!=0u;
    }
    std::string resource_path(std::uint32_t id){
        if(id>=0x223u)return {};
        const auto p=o.memory.u32(0x633558u+id*4u);
        return p?exe_string(p):std::string();
    }
    // 4F0910 / 4F0CB0 / 43D470 helpers
    std::uint16_t course_end(unsigned type){
        const auto tables=c.start_mode.scene_owner_course_world.tables();
        driving::PcCourseEndView v{std::nullopt,tables.courses[type].runs.lengths};
        if(tables.courses[type].runs.present)v.header=tables.courses[type].runs.header;
        return driving::pc_course_end_position(v);
    }
    // 44FD80(path, mode): an async slot for the file. Port: the file is read
    // and inflated in the background; the slot stays in state 1 (44F880: in
    // flight) until finish_slot builds its image, state 4.
    std::uint32_t submit_44fd80(std::uint32_t path,std::uint32_t mode){
        const auto name=exe_string(path);
        const auto k=race_async_slot_index_44fd20(o,name);
        if(k==RaceAreaSlotCount)return 0u; // 44FD3B: exhaustion is an ordinary null result.
        if(o.slots[k].pc.word0)return RaceAreaSlotBase+k*0x30u;
        auto* store=retail();if(!store)missing_value(0x44fd80u,"no retail store for "+name);
        const bool sz=name.size()>3&&name.compare(name.size()-3,3,".sz")==0;
        auto& s=o.slots[k];s=NativeRaceAreaRuntime::Slot{};
        s.pc.word0=1;s.pc.state=1;s.path=path;s.mode=mode;s.pc.size_28=0;s.name=name;   // request {path,0,0,..,mode}
        s.read=retail_asset_guest_path_async(*store,name,sz);
        finish_slot(s,false);
        return RaceAreaSlotBase+k*0x30u;
    }
    // The slot's image once its read is done (wait: until it is).
    void finish_slot(NativeRaceAreaRuntime::Slot& s,bool wait){
        if(!s.read||(!wait&&!s.read->done))return;
        const auto read=std::move(s.read);s.read=nullptr;
        const bool sz=read->inflate;
        const auto* bytes=retail_asset_cache_read(*retail(),*read);
        if(!bytes)missing_value(0x44f990u,"file "+s.name+" unreadable: "+read->error);
        std::string error;
        const auto base=free_allocation_window(o);
        std::vector<std::uint8_t> image;
        if(!race_area_loader_image(*bytes,sz,base,s.mode,image,error))missing_value(0x44f990u,s.name+": "+error);
        o.allocation_sources[base]={s.name,s.mode};
        if(image.size()>RaceAreaAllocationWindow)missing_value(0x44f990u,s.name+": larger than the synthetic window");
        install_geometry_image(o,base,std::move(image));
        if(static const bool trace=std::getenv("OR2_ARCADE_TIMING")!=nullptr;trace)   // Port diagnostic
            std::fprintf(stderr,"[area] slot %s ready (%zu bytes, CRC32 %08x, MODELS generation %u)\n",
                s.name.c_str(),bytes->size(),unsigned(crc32(0u,bytes->data(),uInt(bytes->size()))),enhancements::arcade_models_generation());
        s.pc.state=4;s.pc.dest_24=base;
        s.pc.handle_14=base+std::uint32_t(o.allocations[base].size()-8u);
    }
    NativeRaceAreaRuntime::Slot* slot(std::uint32_t a){
        if(a<RaceAreaSlotBase||a>=RaceAreaSlotBase+RaceAreaSlotCount*0x30u||(a-RaceAreaSlotBase)%0x30u)return nullptr;
        auto& s=o.slots[(a-RaceAreaSlotBase)/0x30u];return s.pc.word0?&s:nullptr;
    }
    std::uint32_t operator()(const PcRaceCall& k){
        const auto pc=k.pc;const auto& a=k.args;
        auto& start=c.start_mode;
        switch(pc){
        // ---- SCN_EFC work setters (44BD50 weather flags): event 387's work 79F5EC
        case 0x4af550:case 0x4af560:case 0x4af570:case 0x4af580:case 0x4af590:case 0x4afb40:case 0x4afb50:
        case 0x4afb70:case 0x4afb80:case 0x4afba0:case 0x4afd90:case 0x4afb60:case 0x4af5a0:case 0x4afb90:{
            if(c.event_state.slots[387].work_token==0u)return missing(pc,"SCN_EFC (event 387) work not open");
            std::uint32_t eax=0;
            try{if(native_race_effects_setter(c,k,eax)){routed(pc);return eax;}}
            catch(const std::exception& e){OR2_PORT_FAULT();return missing(pc,std::string("SCN_EFC setter: ")+e.what());}
            return missing(pc,"SCN_EFC setter");}
        // ---- sky helpers (race_sky.cpp) ---------------------------------
        case 0x451dd0:routed(pc);race_sky_reset_451dd0(*ctx);return 0u;
        case 0x451e90:routed(pc);return race_sky_step_451e90(*ctx);
        // ---- globals / tiny leaves ----------------------------------------
        case 0x40ecb0:routed(pc);return c.frame_state.frame_counter_95af0c;          // EAX = [95AF0C]
        // 45AEE0: [7F1960] == 2, the async loader 7F1958 (45AE40) idle. Bootstrap 45AE10 sets
        // state 2; its starters (45AF80/45AF90 of 481947/4B0514, 45AE40 state 0) are not
        // reached natively in GAME, so the state is the race end owner's copy (2) or 2.
        case 0x45aee0:{routed(pc);std::uint32_t st=2u;
            if(c.race_end)std::memcpy(&st,c.race_end->state.adv_7f1958.data()+8,4);
            return st==2u?1u:0u;}
        case 0x49b2d0:routed(pc);return std::uint16_t(c.game_mode.start_countdown);    // word 8367BC
        case 0x4872e0:routed(pc);return driving::runtime_external_block_4872e0(std::uint32_t(c.race.camera_override.override_82e7d8));
        case 0x487320:{
            // Course section seen by the camera override (82E7E4): 0 the player
            // car (44B8D0), 1 the camera eye (79F574 +F8: 43EB60 polygon, else the
            // nearest polygon centre of type 0), 3 the scripted 82E7DC; else FFFF.
            routed(pc);
            const auto& co=c.race.camera_override;
            const auto& car=c.event_function36.car_select.car_799d18;
            switch(co.w82e7e4){
            case 0:{
                std::uint32_t kind;std::memcpy(&kind,car.data()+0x5c,4);
                if(kind)return o.memory.u32(0x7d3064u)?0u:course_end(0);
                std::uint16_t cs;std::memcpy(&cs,car.data()+0x64,2);return cs;}
            case 1:{
                if(!r)missing_value(pc,"camera course query needs the renderer matrices");
                const auto& cam=c.event_function36.car_select.camera_79fe10;
                float e[3];std::memcpy(e,cam.data()+0xf8,12);
                const auto tables=c.start_mode.scene_owner_course_world.tables();
                driving::CourseWorldQuery q{tables,r->matrices(),c.event_function36.car_select.race_prediction};
                driving::CourseProbe p{e[0],e[1],e[2]};
                std::uint32_t poly=0,kind=0;
                (void)driving::get_y_position_prog(q,0x100u,p,&poly,nullptr,&kind);
                const auto& t0=tables.courses[0];
                auto length=[&](std::uint32_t i)->std::uint32_t{return i==0xffffffffu?0u:std::uint16_t(t0.runs.lengths.i16(std::size_t(i)*2u));};   // 401810(0, i)
                if(kind!=1u)return length(poly);
                if(!t0.polygons_present||t0.polygons.size()==0||!t0.runs.present||t0.runs.header.size()==0)return 0xffffu;
                const std::int32_t n=t0.runs.header.i32(0xc);
                std::uint32_t best=0xffffu;float min=3.40282347e+38f;
                for(std::int32_t i=0;i<n;++i){
                    const std::size_t at=std::size_t(i)*0x40u+0x30u;
                    const float dx=t0.polygons.f32(at)-e[0],dy=t0.polygons.f32(at+4)-e[1],dz=t0.polygons.f32(at+8)-e[2];
                    const float d=(dz*dz+dy*dy)+dx*dx;
                    if(!(min<d)&&!(d!=d)){best=length(std::uint32_t(i));min=d;}
                }
                return best;}
            case 3:return std::uint32_t(std::uint16_t(co.w82e7dc));
            default:return 0xffffu;
            }}
        case 0x43d470:routed(pc);if(a[0]>3u)missing_value(pc,"course type outside 0..3");return course_end(a[0]);
        case 0x451350:{
            // ---- race manager binding: 451350 (any index, incl. <0 = 7D399C..) on the event-359 owner: begin ----
            std::uint32_t eax{};
            if(o.race_manager&&o.race_manager(k,eax)){routed(pc);return eax;}
            missing_value(pc,"451350 index "+std::to_string(std::int32_t(a[0]))+": race manager hook unset");}
            // ---- race manager binding: end ----
        case 0x48b310:routed(pc);return start.flag_830394;
        case 0x48b350:routed(pc);return driving::platform_counter_lt_60_48b350(std::int32_t(start.frontend_prepare.output_code_656234))?1u:0u; // [656234] (4EEC80 output)
        case 0x4957f0:routed(pc);return start.selection_active_836374?1u:0u;
        case 0x495490:routed(pc);return c.race.car_world.gate_8361b4;
        case 0x43f960:routed(pc);return race_preset_43f960(start.course_preset);
        case 0x46c360:routed(pc);driving::runtime_course_force_mode_46c360(c.game_mode.course_runtime,a[0]);return 0u;
        case 0x44c830:{routed(pc);   // [7D3188] (the selected course record 7D30A8 while active) +4, else 0xF
            const auto& rt=c.game_mode.course_runtime;
            if(!rt.selected_copy_active)return 0xfu;
            std::uint32_t v;std::memcpy(&v,rt.selected_7d30a8.data()+4u,4);return v;}
        case 0x4401d0:routed(pc);driving::event_close_4401d0(c.event_state,a[0]);return 0u;
        case 0x440d10:routed(pc);driving::push_alloc_state_a_440d10(o.alloc_stacks,a[0]);return 0u;
        case 0x440d30:routed(pc);return driving::pop_alloc_state_a_440d30(o.alloc_stacks);
        case 0x440d50:routed(pc);driving::push_alloc_state_b_440d50(o.alloc_stacks,a[0]);return 0u;
        case 0x440d70:routed(pc);return driving::pop_alloc_state_b_440d70(o.alloc_stacks);
        // 44BCB0 is the authored checkpoint sound callback (PUSH 8084;
        // CALL 4249F0; POP ECX; RET), also inlined by race_area.cpp.
        case 0x44bcb0:{
            routed(pc);PcRaceCall sound{};sound.pc=0x4249f0u;sound.argc=1;sound.args[0]=0x8084u;
            return (*this)(sound);}
        case 0x4249f0:routed(pc);effect_4249f0(a[0]);return 0u;
        case 0x44bc60:{   // 44BC60(n): below 0x154, the sound 0x88 every 100 and 0x87 every 160 (4249F0)
            routed(pc);const std::int32_t n=std::int32_t(a[0]);
            if(n<0x154){
                if(n%100==0)effect_4249f0(0x88u);
                if(n%160==0)effect_4249f0(0x87u);
            }
            return 0u;}
        case 0x45c470:case 0x45dfb0:case 0x45e000:case 0x47fbd0:{   // the navi module's values (race_hud_navi)
            std::uint32_t eax{};std::string why;
            if(!native_race_hud_service(c,pc,a.data(),k.argc,eax,why))missing_value(pc,why);
            routed(pc);return eax;}
        case 0x46c500:   // 46C500: the C2C request manager 7F9460 runs (55A930: [+60]) and [7F94C8] (its forced-stage cfg 1) == 1
            routed(pc);
            if(c.start_mode.manager_state_7f94c0==0u)return 0u;
            return c.start_mode.frontend_prepare.event_config_7f94c4[1]==1u?1u:0u;
        case 0x4278c0:routed(pc);c.race.sound_commands.push_back(a[0]);c.pc_sound.unload_4278c0(a[0]);return 0u;
        case 0x427700:routed(pc);return c.pc_sound.request_427700(a[0]);
        case 0x4103a0:{  // 89EDBC = a0, 89EDC0/89EDC4 from the flag bits
            routed(pc);o.shader_mode_89edbc=race_shader_mode_4103a0(a[0],a[1]);
            if(r)r->shader_globals.mode_89edbc=o.shader_mode_89edbc[0];
            return 0u;}
        case 0x4103f0:{  // material shader records of one bank object (4104D0 per material)
            if(!r)return missing(pc,"no renderer (bank objects)");
            if((a[0]>>16)<0x223u)(void)ensure_bank(a[0]>>16);   // not resident: 448810 +0C = 0, 4103F0 returns 0
            routed(pc);return r->object_shaders_4103f0(a[0],a[1]);}
        case 0x407c30:case 0x407e40:{  // sky init: light words of 899B98 / 89A138 / 899D78
            if(!r)return missing(pc,"no renderer (light tables 899B98)");
            routed(pc);
            auto& lights=r->environment().lights_899b98;
            Bytes l(lights.data(),lights.size());
            if(pc==0x407c30u)race_light_word_407c30(l,a[0],a[1],a[2],a[3]);
            else race_light_words_407e40(l,a[0],a[1],a[2],a[3],a[4],a[5]);
            return 0u;}
        case 0x406780:{  // mesh records of the object with (flags & mask)
            if(a[0]==None){routed(pc);return 0u;}
            if(!r)missing_value(pc,"no renderer (bank objects)");
            if(!ensure_bank(a[0]>>16)){routed(pc);return 0u;}                 // 448810 +0C = 0: loop skipped
            const auto* bank=r->queue_context().bank(a[0]>>16);
            const auto index=a[0]&0xffffu;
            if(!bank||index>=bank->object_count){routed(pc);return 0u;}
            routed(pc);
            return race_mesh_count_406780(bank->system,bank->object_count,a[0],a[1]);}
        // ---- resources (7C2800 model) ------------------------------------
        case 0x448ad0:{
            routed(pc);
            if(a[0]>=0x223u)return 0u;
            const auto path=resource_path(a[0]);
            std::string error;
            if(path.empty()||!retail())return missing(0x448ad0u,"resource "+hex(a[0])+" path "+path+" unreadable");
            // stutter log "ev3005:<part>" (fork stutters, 2026-11-21): 1 the bank checks, 2 the read's start, 3 queue_bank
            const bool timed448=outrun::runtime::frame_profile_hitches();std::uint64_t t448=timed448?OR2_PROFILE_TICK():0u;
            auto lap=[&](std::uint32_t part){if(!timed448)return;const auto now=OR2_PROFILE_TICK();
                outrun::runtime::hitch_frame().add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,3005u,part),now-t448);t448=now;};
            const bool unloaded=r&&!r->bank_loaded(a[0])&&!r->bank_queued(a[0]);lap(1u);
            if(unloaded){
                // read in the background, then queued onto the device (poll_reads)
                if(!o.reads.count(a[0]))o.reads.emplace(a[0],retail_asset_guest_path_async(*retail(),path));
                lap(2u);
            }else if(!r&&!retail_asset_guest_path(*retail(),path,true,&error))
                // Port: with its bank already loaded or queued the file is not read again (this
                // check read and inflated the whole file on the game thread when its bytes were not
                // cached, e.g. an arcade bank: 147 ms section-change spikes on the Switch, 11-02).
                return missing(0x448ad0u,"resource "+hex(a[0])+" path "+path+" unreadable");
            o.requested.insert(a[0]);o.released.erase(a[0]);
            if(!o.reads.count(a[0]))queue_bank(a[0]);lap(3u);
            return 0u;}
        case 0x4299c0:case 0x42dfb0:routed(pc);return 0u;   // 2D / model bank release (area end): the runtime keeps its banks resident
        case 0x4f21c0:routed(pc);if(!native_rob_motion_group_release_4f21c0(c,a[0]))missing_value(pc,c.race.robots.motion_tables.error);return 0u;
        case 0x448990:routed(pc);if(a[0]<0x223u){o.released.insert(a[0]);o.requested.erase(a[0]);}return 0u;
        case 0x448960:routed(pc);return resident(a[0])?1u:0u;
        case 0x448980:routed(pc);return 1u;                                 // requests complete synchronously
        case 0x448820:routed(pc);return resident(a[0])?1u:0u;               // +10 == 1 && +14 == 7
        case 0x448810:{
            if(!r)missing_value(pc,"no renderer (bank object count)");
            routed(pc);if(!ensure_bank(a[0]))return 0u;
            const auto* bank=r->queue_context().bank(a[0]);return bank?bank->object_count:0u;}
        // ---- async loader (44FD80 mode 7 / 44F880 / 44FC60) ------------------
        case 0x44fd80:routed(pc);return submit_44fd80(a[0],a[1]);
        case 0x44f880:{routed(pc);auto* s=slot(a[0]);
            if(s)finish_slot(*s,false);
            return driving::pc_async_slot_finished_44f880(s!=nullptr,s?s->pc.word0:0u,s?std::int32_t(s->pc.state):0);}
        case 0x44fc60:{
            routed(pc);auto* s=slot(a[0]);
            if(!s)return 0u;                                               // null / free slot: 44FBE0 returns
            finish_slot(*s,true);
            std::uint32_t x{},y{},h{};
            const auto freed=race_async_take_44fc60(s->pc,a[1]?&x:nullptr,a[2]?&y:nullptr,a[3]?&h:nullptr);
            if(freed){const auto p=o.memory.u32(freed);free_allocation(o,p);}   // 440CD0 of the untaken handle
            if(a[1])o.memory.put32(a[1],x);if(a[2])o.memory.put32(a[2],y);if(a[3])o.memory.put32(a[3],h);
            *s=NativeRaceAreaRuntime::Slot{};
            return 0u;}
        case 0x440cd0:{   // free *p (handle {payload, mode}), *p = 0
            routed(pc);
            const auto h=o.memory.u32(a[0]);
            if(h){
                const auto mode=o.memory.u32(h+4),payload=o.memory.u32(h);
                driving::push_alloc_state_a_440d10(o.alloc_stacks,(mode==2u||mode==3u)?1u:0u);
                free_allocation(o,payload);
                (void)driving::pop_alloc_state_a_440d30(o.alloc_stacks);
                o.memory.put32(a[0],0u);
            }
            return 0u;}
        // ---- START world lanes (same native owners as 49BA80) --------------
        case 0x43dba0:routed(pc);return native_scene_owner_collision_43dba0(c,a[0],a[1]);
        case 0x44aa80:routed(pc);return native_scene_owner_environment_44aa80(c,a[0],a[1],a[2]);
        // ---- course-prog: stage-object lanes (84CE70.. owner below; START's lane-0 results adopted): begin ----
        case 0x4f10d0:routed(pc);return object_load(false,a[0],a[1]);
        case 0x4f0430:routed(pc);return object_load(true,a[0],a[1]);
        case 0x4f11b0:routed(pc);object_release(false,a[0]);return 0u;
        case 0x4f0600:routed(pc);object_release(true,a[0]);return 0u;
        case 0x4f0d10:routed(pc);return object_open(a[0]);
        case 0x4f0910:routed(pc);return visibility_frame_4f0910(a[0]);
        case 0x4f0cb0:routed(pc);dynamic_open_4f0cb0(a[0],a[1],a[2]);return 0u;
        case 0x4efb50:case 0x4efaf0:return static_table(pc,a[0]);
        case 0x4efd20:return copy_4efd20(a[0],a[1]);
        case 0x4ef860:routed(pc);start.scene_owner_table68_ready=false;return 0u;   // [84CE68] = 0
        case 0x4ef850:routed(pc);start.scene_owner_table6c_ready=false;return 0u;   // [84CE6C] = 0
        // ---- course-prog: area switch services: ----
        case 0x4556f0:
            // [7F1930] == [7F1884] (CommRace focus / local player records).
            // Every writer (4552F0, 455730 via 447FA6 = [7DF34C], 458A60,
            // 45A310, 45A840) runs only with the network manager 7DF34C;
            // offline both words stay .bss 0.
            if(start.network_manager_7df34c_present)missing_value(pc,"7F1930/7F1884 with a network manager");
            routed(pc);return 1u;
        // 455B80 / 455BA0 / 455BD0(e): bits of the focused player's record [7F1930] (+5E + e,
        // +6C + e); 0 when [7DF34C] is clear, as it always is here (the manager is never made).
        case 0x455b80:case 0x455ba0:case 0x455bd0:
            if(start.network_manager_7df34c_present)missing_value(pc,"7F1930 with a network manager");
            routed(pc);return 0u;
        // 46C240 / 46C250 / 46C380 / 46C260 / 46C2C0 / 46C4C0: the C2C request manager 7F9460 of
        // variant 5 (its block and heap are mapped here): the translated originals below.
        case 0x43de50:routed(pc);release_collision_43de50(a[0]);return 0u;
        case 0x44a1a0:routed(pc);native_scene_owner_environment_reset_44a080(c);return 0u;   // 440CD0 x3 then 44A080
        case 0x46c4d0:routed(pc);return resources_481590();
        case 0x46c380:routed(pc);o.memory.put32(a[0],lane_copy_481650());return 0u;
        // 4F03A0(&table, lane) (variant 5, after 46C380): 440CD0 of the lane's handle, then the
        // handle = [table] (the request manager's copy of the lane 0 placements, in its heap).
        case 0x4f03a0:{
            routed(pc);auto& L=object_lane(false,a[1],pc);
            if(L.handle){retire(L.image);L.handle=0u;}
            if(const auto h=o.memory.u32(a[0]))L.handle=h;
            return 0u;}
        // ---- course-prog: end ----
        // 42DEB0 / 429920(resource): request a 2D / SPRANI bank (the final course's flower
        // effect 0x3C): the 2D XST banks below 0x20 load on first use, SPRANI 0x20..0x4A
        // bind their timing at once (synchronous: the next readiness test passes).
        case 0x42deb0:case 0x429920:{
            routed(pc);
            if(a[0]<0x20u&&native_sprite2d_xst_path(a[0])){o.resource_requested=true;return 0u;}
            if(a[0]<0x20u||a[0]>=0x4bu)missing_value(pc,"resource "+hex(a[0]));
            std::string err;
            if(pc==0x429920&&!native_sprani_bind_bank(c,a[0],err))missing_value(pc,err);
            o.resource_requested=true;return 0u;}
        case 0x42df90:case 0x4299a0:
            if(!o.resource_requested&&!native_start_owned_resource_ready(c,pc))missing_value(pc,"readiness not owned");
            routed(pc);return pc==0x42df90?native_resource_slots_42df90(false):1u;   // 42DF90: its port over the resident slots
        // ---- road tables (46FAC0 / 46FDE0, pc_car_services) ----------------
        case 0x46fc30:routed(pc);return native_race_road_tables_46fc30(c,a[0]);
        case 0x46fe50:routed(pc);return native_race_road_tables_46fe50(c,a[0],a[1]);
        default:break;
        }
        if(race_manager_service(pc)){
            std::uint32_t eax{};
            if(o.race_manager&&o.race_manager(k,eax)){routed(pc);return eax;}
            return missing(pc,"race manager (event 359, 7D39xx) not ported: hook unset");
        }
        {std::uint32_t eax{};auto& t=native_race_traffic(c);   // CRT new / delete of the request manager's code
         if(t.requests_heap&&translated_crt_call(o.memory,*t.requests_heap,k,eax)){routed(pc);return eax;}}
        // 46C240 / 46C250 / 46C260 / 46C2C0 / 46C4C0 (variant 5): the C2C request manager's ports
        // (race_requests.cpp, over its own memory and services: 4829D0's stage script loads through 4F12A0 there).
        if(pc==0x46c240u||pc==0x46c250u||pc==0x46c260u||pc==0x46c2c0u||pc==0x46c4c0u){
            std::uint32_t eax{};
            std::array<std::uint8_t,0x400> stack_bytes{};driving::PcMatrixStack own{driving::Bytes(stack_bytes.data(),stack_bytes.size()),0,0,16};   // the area close has no display stack
            driving::PcMatrixStack& ms=ctx?ctx->matrices:own;
            const bool done=pc==0x46c2c0u?native_race_requests_call(c,ms,pc,{a[0]},eax):native_race_requests_call(c,ms,pc,{},eax);
            if(done){routed(pc);return eax;}
        }
        // No native answer: the bulk translation of the function over the AREA memory
        // (counted and traced once per address by bulk_call).
        if(ctx&&bulk_translated(pc)){routed(pc);return bulk_call(o.memory,ctx->service,k,&ctx->matrices,&c.event_function36.pc_crt_random_state);}
        return missing(pc,"not ported");
    }
    // ---- course-prog: stage-object lanes / area switch: begin ----
    NativeRaceAreaRuntime::ObjectLane& object_lane(bool dynamic,std::uint32_t lane,std::uint32_t pc){
        if(lane>2u)missing_value(pc,"stage-object lane "+std::to_string(lane)+" outside 0..2");
        return dynamic?o.dynamics[lane]:o.placements[lane];
    }
    static std::uint32_t object_base(bool dynamic,std::uint32_t lane){return StageObjectBase+((dynamic?3u:0u)+lane)*StageObjectWindow;}
    // A replaced/released image stays alive until the next memory rebuild
    // (the current callback's mapping may still point at it).
    void retire(std::vector<std::uint8_t>& image){if(!image.empty()){o.retired_images.push_back(std::move(image));image.clear();}}
    // 4F10D0(token, lane) / 4F0430(token, lane) (4F0430 prologue measured:
    // EBX = &84CE7C[lane], EAX = [EBX], flags of EAX-0). State 0: token 0 ->
    // state 2; else 44FD80(token, lane ? 2 : 7) (4F10D0 lane 0 then 4F0BA0
    // closes the 0x134..0x15B events in state 2), state 1, return 1. State
    // 1: 44F880 (the runtime's transfer is synchronous: complete), 44FC60
    // -> handle (84D6CC / 84CE94) and, for 4F0430, payload 84D6C0
    // relocated in place; state 2, return 0. State 2: return 0.
    std::uint32_t object_load(bool dynamic,std::uint32_t token,std::uint32_t lane){
        const std::uint32_t pc=dynamic?0x4f0430u:0x4f10d0u;
        auto& L=object_lane(dynamic,lane,pc);
        if(L.state==0u){
            if(token==0u){L.state=2u;return 0u;}
            const auto name=exe_string(token);
            auto* store=retail();if(!store)missing_value(0x44fd80u,"no retail store for "+name);
            const bool sz=name.size()>3&&(name.compare(name.size()-3,3,".sz")==0||name.compare(name.size()-3,3,".SZ")==0);
            retire(L.image);L.token=token;L.path=name;L.mode=lane==0u?7u:2u;L.handle=0u;L.payload=0u;
            L.read=retail_asset_guest_path_async(*store,name,sz);   // port: read in the background (44F880 in state 1)
            finish_object(L,dynamic,lane);
            if(!dynamic&&lane==0u){        // 4F0BA0
                for(std::uint32_t id=0x134u;id<0x15cu;++id)if((c.event_state.slots[id].flags&3u)==2u)driving::event_close_4401d0(c.event_state,id);
            }
            L.state=1u;return 1u;
        }
        if(L.state!=1u)return 0u;
        if(!finish_object(L,dynamic,lane))return 1u;                  // 44F880: still in flight
        const std::uint32_t base=object_base(dynamic,lane);
        L.handle=base+std::uint32_t(L.image.size()-8u);
        if(dynamic){
            L.payload=base;
            race_objects_relocate_4f0430(o.memory,L.payload);
        }
        L.state=2u;++L.loads;return 0u;
    }
    // The lane's image once its read is done; false while it is in flight.
    bool finish_object(NativeRaceAreaRuntime::ObjectLane& L,bool dynamic,std::uint32_t lane){
        if(!L.read)return true;
        if(!L.read->done)return false;
        const auto read=std::move(L.read);L.read=nullptr;
        const auto* bytes=retail_asset_cache_read(*retail(),*read);
        if(!bytes)missing_value(0x44f990u,"file "+L.path+" unreadable: "+read->error);
        std::string error;
        const std::uint32_t base=object_base(dynamic,lane);
        std::vector<std::uint8_t> image;
        if(!race_area_loader_image(*bytes,read->inflate,base,L.mode,image,error))missing_value(0x44f990u,L.path+": "+error);
        if(image.size()>StageObjectWindow)missing_value(0x44f990u,L.path+": larger than the synthetic window");
        L.image=std::move(image);
        o.memory.map(base,L.image.data(),L.image.size());
        return true;
    }
    // 4F11B0(lane) (prologue measured: EAX = [84D6CC+lane*4]) / 4F0600(lane):
    // 440CD0 of the handle when set, then handle/state/slot (and 84D6C0) = 0;
    // 4F11B0 then closes events [5DA050+lane*8] .. +[5DA054+lane*8] (440330).
    void object_release(bool dynamic,std::uint32_t lane){
        auto& L=object_lane(dynamic,lane,dynamic?0x4f0600u:0x4f11b0u);
        retire(L.image);L.handle=0u;L.payload=0u;L.state=0u;L.read=nullptr;
        if(!dynamic){
            driving::event_close_serial_440330(c.event_state,o.memory.u32(0x5da050u+lane*8u),o.memory.u32(0x5da054u+lane*8u));
            ++o.object_event_ranges_closed;
        }
    }
    static void open_event(void* u,std::uint32_t event,std::uint32_t function){
        auto& sv=*static_cast<Service*>(u);
        if(event>=driving::PcEventSlotCount||function>=driving::PcEventFunctionTableCount)
            sv.missing_value(0x440110u,"event "+std::to_string(event)+" function "+std::to_string(function)+" outside the tables");
        driving::event_setup_440110(sv.c.event_state,event,function,sv.c.event_descriptors,sv.c.event_functions);
        ++sv.o.object_events_opened;
    }
    // 4F0910 / 4F0CB0 over the race manager's 4F0DD0 block (84D6D8..84D8F3: records 84D6D8 +
    // (id-15C)*34, 84D8E0, frame 84D8F0), mapped for the call.
    template<class F> auto with_visibility(F&& f){
        auto& v=c.race.manager.visibility_84cec8;
        const auto mark=o.memory.mark();
        o.memory.map(0x84d6d8u,v.data()+(0x84d6d8u-0x84cec8u),v.size()-(0x84d6d8u-0x84cec8u));
        try{auto r=f();o.memory.release(mark);return r;}catch(...){o.memory.release(mark);throw;}
    }
    std::uint32_t visibility_frame_4f0910(std::uint32_t v){
        return with_visibility([&]{return race_objects_frame_4f0910(o.memory,v);});
    }
    void dynamic_open_4f0cb0(std::uint32_t id,std::uint32_t function,std::uint32_t data){
        if(id<0x15cu||id>=0x15cu+10u)missing_value(0x4f0cb0u,"dynamic object event "+hex(id)+" outside 15C..165");
        (void)with_visibility([&]{race_objects_dynamic_open_4f0cb0(o.memory,id,function,data,&Service::open_event,this);return 0;});
    }
    std::uint32_t object_open(std::uint32_t lane){
        auto& L=object_lane(false,lane,0x4f0d10u);
        race_objects_open_4f0d10(o.memory,lane,L.handle,&Service::open_event,this);
        return 0u;
    }
    // 4EFB50(token) / 4EFAF0(token) (4EFB50 prologue measured: EAX =
    // [84CE68]): once per area, 449A60 copies 0x60 / 0x15E bytes from token
    // to 84BD08 / 84BF60 (START's table68/6c: the same immutable EXE rows,
    // found by token in the stage17 pack) and sets 84CE68 / 84CE6C.
    std::uint32_t static_table(std::uint32_t pc,std::uint32_t token){
        auto& start=c.start_mode;
        const bool t68=pc==0x4efb50u;
        if(t68?start.scene_owner_table68_ready:start.scene_owner_table6c_ready){routed(pc);return 0u;}
        if(token==0u){
            auto p8=[](std::uint8_t* t,std::size_t at,std::uint8_t v){t[at]=v;};
            auto p16=[](std::uint8_t* t,std::size_t at,std::uint16_t v){t[at]=std::uint8_t(v);t[at+1]=std::uint8_t(v>>8);};
            if(t68){native_table68_defaults_4ef800(start);routed(pc);return 0u;}   // 4EFB61: 4EF800 writes the default row into 84BD08
            // 4EFB01: 4EF730 (EAX = 84BF60) writes the fixed appear record, then [84BFA6] = -1
            // ends the list after it; the rest of 84BF60 keeps its previous rows.
            auto* t=start.scene_owner_table6c.data();
            p8(t,2,2);p8(t,3,2);
            for(std::size_t k=0xe;k<=0x18;k+=2)p16(t,k,0xfa);
            p16(t,0x22,0x1ae);p16(t,0x24,0x1ae);p16(t,0x26,0x1ae);
            p16(t,0x34,0x5f);p16(t,0x36,0x5f);p16(t,0x40,0x5f);
            p16(t,0,0);p16(t,4,0xa);p16(t,6,1);p16(t,8,0x32);p16(t,0xa,6);p16(t,0xc,0x64);
            p16(t,0x1a,0x12c);p16(t,0x1c,0x140);p16(t,0x1e,0x15e);p16(t,0x20,0x17c);
            p16(t,0x28,0x208);p16(t,0x2a,0x46);p16(t,0x2c,0x4b);p16(t,0x2e,0x50);p16(t,0x30,0x55);p16(t,0x32,0x5a);
            p16(t,0x38,0x4b);p16(t,0x3a,0x50);p16(t,0x3c,0x55);p16(t,0x3e,0x5a);p16(t,0x42,0x62);p16(t,0x44,0x62);
            p16(t,0x46,0xffff);
            start.scene_owner_table6c_token=0;start.scene_owner_table6c_ready=true;routed(pc);return 0u;}
        const auto* pack=c.stage17_assets;
        if(pack)for(const auto& rec:pack->records){
            if(t68&&rec.token68==token){start.scene_owner_table68=rec.table68;start.scene_owner_table68_token=token;start.scene_owner_table68_ready=true;routed(pc);return 0u;}
            if(!t68&&rec.token6c==token){start.scene_owner_table6c=rec.table6c;start.scene_owner_table6c_token=token;start.scene_owner_table6c_ready=true;routed(pc);return 0u;}
        }
        return missing(pc,"table "+hex(token)+" not in the stage17 pack");
    }
    // 4EFD20(e, lane): source rows are EXE .data tables (found by token in
    // the stage17 pack); lane 0 targets 84BD08 (START's table68), other
    // lanes 6A5DC4 (owned words; readers 4EFB90/4EFED0 not ported).
    std::uint32_t copy_4efd20(std::uint32_t e,std::uint32_t lane){
        const auto* pack=c.stage17_assets;
        const std::uint8_t* src=nullptr;std::size_t n=0;
        if(pack)for(const auto& rec:pack->records){
            if(rec.token68==e){src=rec.table68.data();n=rec.table68.size();break;}
            if(rec.token6c==e){src=rec.table6c.data();n=rec.table6c.size();break;}
        }
        if(!src)return missing(0x4efd20u,"row table "+hex(e)+" not in the stage17 pack");
        const auto mark=o.memory.mark();
        o.memory.map_const(e,src,n);
        o.memory.map(0x84bd08u,c.start_mode.scene_owner_table68.data(),c.start_mode.scene_owner_table68.size());
        o.memory.map(0x6a5dc4u,reinterpret_cast<std::uint8_t*>(o.light_words_6a5dc4.data()),24u);
        try{race_objects_copy_4efd20(o.memory,e,lane);}catch(...){o.memory.release(mark);throw;}
        o.memory.release(mark);
        if(lane!=0u)o.light_words_written=true;
        routed(0x4efd20u);return 0u;
    }
    // 43DE50(lane): 440CD0(&780180[lane]) when loaded, then 43DB00(lane)
    // (prologue measured: EAX = [780218+lane*4], ZF): every root word of the
    // lane = 0 (state 780194[lane] included), lane 0 frees 780218 and clears
    // 780190, then 43CC20(lane) resets the query ring 7801A8.. (the car's).
    void release_collision_43de50(std::uint32_t lane){
        if(lane>3u)missing_value(0x43de50u,"collision lane outside 0..3");
        c.start_mode.scene_owner_collision_lane_state[lane]=0u;
        c.start_mode.scene_owner_course_world.release_lane(lane);
        auto& lct=c.event_function36.car_select.race_prediction;       // 7801A8..7801E0 / 780240 / 78023C
        for(unsigned k=0;k<15u;++k)lct.recent[k]=lane;
        lct.cursor=0u;lct.easy=lane;
        ++o.collision_releases;
    }
    // 46C4D0 -> 481590 (ECX = 7F9460, the C2C request manager): +E8 > 1 -> 1; state 0 requests
    // (448AD0 mode 7) the 64F090 resources whose +B0 flag is 1 (set by 482AF0 in variant 5),
    // state 1, return 0; state 1 -> state 2 and 1 once they are all resident (448960).
    std::uint32_t resources_481590(){
        auto& m=o.memory;constexpr std::uint32_t B=0x7f9460u;
        const std::int32_t st=m.i32(B+0xe8u);
        if(st>1)return 1u;
        auto service=[&](std::uint32_t pc,std::uint32_t a0,std::uint32_t a1,std::uint32_t argc){
            PcRaceCall q{};q.pc=pc;q.argc=argc;q.args[0]=a0;q.args[1]=a1;return (*this)(q);};
        if(st==0){
            for(std::uint32_t k=0;k<14u;++k)if(m.u32(B+0xb0u+k*4u)==1u)service(0x448ad0u,m.u32(0x64f090u+k*4u),7u,2u);
            m.put32(B+0xe8u,1u);return 0u;
        }
        if(st==1){
            bool ready=true;
            for(std::uint32_t k=0;k<14u;++k)if(m.u32(B+0xb0u+k*4u)==1u&&!service(0x448960u,m.u32(0x64f090u+k*4u),0u,1u))ready=false;
            if(ready){m.put32(B+0xe8u,2u);return 1u;}
        }
        return 0u;
    }
    // 46C380(&table) -> 481650 (ECX = 7F9460): the manager's copy of the lane 0 placements
    // (4F03E0(0) = [[84D6CC]]): +174 = the records whose +4 is >= [628180] (at most +178 = 0xFA),
    // a 0xFA*0x28+0x30 block from its heap (440D10 / 440D50 around operator new 580253) with a
    // {records, 0} header after record 0xFA, every +4 = [5B4A24], the counted records copied,
    // then record +174's +4 = [5B0060]; the header address is stored, the call returns 0.
    std::uint32_t lane_copy_481650(){
        auto& m=o.memory;constexpr std::uint32_t B=0x7f9460u;
        auto service=[&](std::uint32_t pc,std::uint32_t a0,std::uint32_t argc){
            PcRaceCall q{};q.pc=pc;q.argc=argc;q.args[0]=a0;return (*this)(q);};
        m.put32(B+0x174u,0u);
        const auto lane=o.placements[0].handle,src=lane?m.u32(lane):0u;
        m.put32(B+0x178u,0xfau);
        if(src){
            const float low=m.f32(0x628180u);
            for(std::uint32_t i=0;i<m.u32(B+0x178u)&&!(low>m.f32(src+4u+i*0x28u));++i)m.put32(B+0x174u,m.u32(B+0x174u)+1u);
        }
        service(0x440d10u,0u,1u);service(0x440d50u,0u,1u);
        const auto n=m.u32(B+0x178u),records=service(0x580253u,n*0x28u+0x30u,1u);
        const auto header=records+(n+1u)*0x28u;
        m.put32(header,records);m.put32(header+4u,0u);
        service(0x440d30u,0u,0u);service(0x440d70u,0u,0u);
        for(std::uint32_t i=0;i<m.u32(B+0x178u);++i)m.put32(records+4u+i*0x28u,m.u32(0x5b4a24u));
        const auto count=m.u32(B+0x174u);
        for(std::uint32_t i=0;i<count;++i)for(std::uint32_t w=0;w<0x28u;w+=4u)m.put32(records+i*0x28u+w,m.u32(src+i*0x28u+w));
        m.put32(records+count*0x28u+4u,m.u32(0x5b0060u));
        return header;
    }
    // ---- course-prog: end ----
    // Bank of a resource on the renderer: only resident resources (the
    // PC 448810 count of a resource that is not loaded is 0).
    bool bank_bytes(std::uint32_t id,std::vector<std::uint8_t>& pmt,std::string& error){
        if(r->bank_source&&r->bank_source(id,pmt))return true;
        const auto path=resource_path(id);
        const auto* bytes=path.empty()||!retail()?nullptr:retail_asset_guest_path(*retail(),path,true,&error);
        if(bytes){pmt=*bytes;return true;}
        return false;
    }
    // A 448AD0 request starts loading its bank onto the device a little each
    // frame (PcSceneRenderer::step_banks), as the PC loads it in the background.
    // A finished background read: cached in the store, then its bank queued.
    // wait: block until it is done (a draw needs the bank now).
    bool finish_read(std::uint32_t id,bool wait){
        const auto it=o.reads.find(id);
        if(it==o.reads.end())return true;
        if(!wait&&!it->second->done)return false;
        auto read=it->second;o.reads.erase(it);
        if(!retail_asset_cache_read(*retail(),*read)){
            if(o.requested.erase(id))   // a START bank prefetch that fails is drawn (and reported) as before
                count_missing(0x448ad0u,"resource "+hex(id)+" path "+read->guest_path+" unreadable: "+read->error);
            return true;
        }
        if(!wait)queue_bank(id);
        return true;
    }
    // Port: the banks of the resources START made resident (the traffic and
    // racer cars...) read and queued after 44CB00, instead of loading each one
    // whole at its first draw (the first traffic car: 250 ms on the console).
    void prefetch_start_banks(){
        if(!r||!retail()||o.start_banks_prefetched)return;
        o.start_banks_prefetched=true;
        std::vector<std::uint32_t> ids;
        const auto& s=c.start_mode;
        for(std::uint32_t k=0;k<s.scene_owner_resource_count&&k<s.scene_owner_resource_ids.size();++k)ids.push_back(s.scene_owner_resource_ids[k]);
        for(auto v:s.scene_owner_list_836850)ids.push_back(v);
        for(auto v:s.scene_owner_requests_448ad0)ids.push_back(v);
        for(const auto id:ids){
            if(id>=0x223u||r->bank_loaded(id)||r->bank_queued(id)||o.reads.count(id))continue;
            const auto path=resource_path(id);
            if(!path.empty())o.reads.emplace(id,retail_asset_guest_path_async(*retail(),path));
        }
    }
    void poll_reads(){
        std::vector<std::uint32_t> ids;for(const auto& [id,read]:o.reads)if(read->done)ids.push_back(id);
        for(const auto id:ids)(void)finish_read(id,false);
    }
    void queue_bank(std::uint32_t id,bool requested_ahead=true){
        if(!r||r->bank_loaded(id)||r->bank_queued(id))return;
        std::vector<std::uint8_t> pmt;std::string error;
        if(!bank_bytes(id,pmt,error))return;
        const auto preparation=requested_ahead&&PcSceneRenderer::stage_bank_preparation_enabled()&&course_world_archive(resource_path(id))
            ?PcSceneRenderer::BankPreparation::StreamedWorld:PcSceneRenderer::BankPreparation::Default;
        (void)r->queue_bank(id,std::move(pmt),error,preparation);
    }
    // draw: the area display's draw list (44F120 / 4521C0). Port (section-change spikes): with a
    // per-frame bank budget (the consoles' background loading) a bank still being read or
    // installed is not waited for: the object is drawn from the frame its bank is ready (a frame
    // or two at a section change), where the wait stalled 44F120 for ~100 ms on the console.
    // The game logic's 448810 / 4103F0 / 406780 answers keep waiting (their counts must be right).
    bool ensure_bank(std::uint32_t id,bool draw=false){
        if(!r)return false;
        if(r->bank_loaded(id))return true;
        if(!resident(id)){++o.skipped_objects;++o.skipped_ids[id];return false;}
        if(draw&&r->draw_bank_budget_ms_>=0.0){
            if(!finish_read(id,false)){++o.deferred_draws;return false;}   // still reading
            if(!r->bank_queued(id))queue_bank(id,false);
            if(!r->advance_bank(id)){++o.deferred_draws;return false;}
            o.banks_loaded.insert(id);return true;
        }
        (void)finish_read(id,true);
        if(!resident(id)){++o.skipped_objects;++o.skipped_ids[id];return false;}
        std::vector<std::uint8_t> pmt;std::string error;
        const bool ok=r->bank_queued(id)||bank_bytes(id,pmt,error);
        if(!ok||!r->load_bank(id,std::move(pmt),error)){
            ++o.bank_failures;o.last_error="bank "+hex(id)+": "+error;
            if(o.missing[0x448810u]++==0)o.missing_order.push_back({0x448810u,o.frame});
            return false;
        }
        o.banks_loaded.insert(id);return true;
    }
};
// ---- memory -------------------------------------------------------------
void map_word(PcRaceMemory& m,std::uint32_t a,void* p,std::size_t n){m.map(a,static_cast<std::uint8_t*>(p),n);}
// [7D33BC]'s base as 44D720 stores it: the record table (mapped at RaceAreaTableBase) or the single-stage record 7D33D8.
std::uint32_t course_records_address(const driving::PcCourseRuntimeState44d720& rt){return rt.records_fallback?0x7d33d8u:RaceAreaTableBase;}
bool find_table(NativeRuntimeContext& c,NativeRaceAreaRuntime& o){
    OR2_PERF_ZONE("area find_table");
    auto& rt=c.game_mode.course_runtime;
    o.table=nullptr;o.table_bytes=0;o.table_source.clear();
    if(!rt.selected_copy_active||rt.active_count_7d33c4<=0)return false;
    // A single-stage course (635F34 != 0x42: Time Attack STAGE): 44D720 builds its one record in
    // 7D33D8 and stores 7D33BC = 7D33D8 (game_b.cpp 44D720 `d = g_7d33d8_n`). That record is
    // mapped at 7D33D8 itself (map_course_runtime); no table at RaceAreaTableBase.
    if(rt.records_fallback){o.table=rt.fallback_record_7d33d8.data();o.table_bytes=rt.fallback_record_7d33d8.size();o.table_source="7D33D8 single-stage record";return true;}
    auto try_source=[&](std::uint8_t* data,std::size_t size,const char* name){
        if(o.table||!data)return;
        const auto off=std::size_t(rt.selected_index)*0x78u;
        if(off+0x78u>size)return;
        // 7D30A8 is a copy of [7D33BC] taken by 44D720; the records it points
        // to are those whose selected entry still carries the same id/links.
        if(std::memcmp(data+off+4,rt.selected_7d30a8.data()+4,4)!=0||std::memcmp(data+off+0x14,rt.selected_7d30a8.data()+0x14,8)!=0)return;
        o.table=data;o.table_bytes=size;o.table_source=name;
    };
    if(rt.records_7d33bc)try_source(rt.records_7d33bc,rt.records_bytes,"44D720 record table (7D33BC)");
    auto& sel=c.mission.manager.selection.course_records;
    try_source(sel.data(),sel.size(),"mission selection (44D720 direct records)");
    if(!o.table){
        // 44DA00 file records: search the course work for the selected record.
        auto& work=c.game_mode.course_work;
        for(std::size_t off=0;!o.table&&off+0x78u<=work.size();off+=4){
            if(std::memcmp(work.data()+off,rt.selected_7d30a8.data(),0x78u)==0){
                const auto start=off-std::size_t(rt.selected_index)*0x78u;
                if(off>=std::size_t(rt.selected_index)*0x78u){o.table=work.data()+start;o.table_bytes=work.size()-start;o.table_source="44DA00 course file";}
            }
        }
    }
    return o.table!=nullptr;
}
void mirror_events(NativeRuntimeContext& c,NativeRaceAreaRuntime& o){
    OR2_PERF_ZONE("area mirror_events");
    Bytes rec(o.event_records_799b30.data(),o.event_records_799b30.size());
    rec.check(0,410u*0x3cu);
    for(std::uint32_t id=0;id<410u;++id){
        const auto& s=c.event_state.slots[id];const auto b=id*0x3cu;
        // descriptor_token..aux38: fifteen consecutive words in record order (+00..+38)
        static_assert(offsetof(driving::PcEventSlot,aux38)-offsetof(driving::PcEventSlot,descriptor_token)==0x38,"PcEventSlot record words");
        std::memcpy(rec.data()+b,&s.descriptor_token,0x3c);
        o.event_flags_79fb48[id]=s.flags;
    }
}
// START's 49BA80 ran 44C2E0/44C310 on the shared block: mirror its lanes
// into 7D306C/7D3070 (handle), 7D2E64/7D2E68 (slot, 0 once done) and
// 7D2E70/7D2E74 (state) whenever START's lane state changes.
void sync_start_lanes(NativeRuntimeContext& c,NativeRaceAreaRuntime& o){
    auto& s=c.start_mode;
    bool changed=o.start_lane_reset_count!=s.scene_owner_course_objects_reset_count;
    for(unsigned l=0;l<2;++l)
        if(o.start_lane_state[l]!=s.scene_owner_course_object_states[l]||o.start_lane_crc[l]!=s.scene_owner_course_object_identities[l].payload_crc32)changed=true;
    if(!changed)return;
    Bytes b(o.area.block.data(),o.area.block.size());
    auto put=[&](std::uint32_t a,std::uint32_t v){b.put32(a-PcRaceAreaState::BlockBase,v);};
    // The original frees its lane geometry (44C3D0 at the race end, 440CD0 in the AREA steps) before
    // 44C2E0 / a new 44C310 overwrite the handle; the native mirror is an AREA allocation of its own:
    // dropped here while 7D306C/7D3070 still hold it (an earlier 440CD0 already erased it otherwise).
    auto drop=[&](unsigned l){
        const std::uint32_t h=o.start_lane_handle[l];o.start_lane_handle[l]=0u;
        if(!h||b.u32(0x7d306cu+l*4u-PcRaceAreaState::BlockBase)!=h)return;
        for(auto it=o.allocations.begin();it!=o.allocations.end();++it)
            if(h==it->first+std::uint32_t(it->second.size()-8u)){o.allocations.erase(it);break;}
    };
    if(o.start_lane_reset_count!=s.scene_owner_course_objects_reset_count){    // 44C2E0
        drop(0);drop(1);
        for(std::uint32_t a:{0x7d306cu,0x7d2e64u,0x7d2e70u,0x7d3070u,0x7d2e68u,0x7d2e74u})put(a,0u);
    }
    for(unsigned l=0;l<2;++l){
        const auto st=s.scene_owner_course_object_states[l];
        put(0x7d2e70u+l*4u,st);
        if(st==2u&&!s.scene_owner_course_objects[l].empty()){
            drop(l);
            const auto& raw=s.scene_owner_course_objects[l];
            const auto base=free_allocation_window(o);
            std::vector<std::uint8_t> image;std::string error;
            if(static const bool trace=std::getenv("OR2_ARCADE_TIMING")!=nullptr;trace)   // Port diagnostic
                std::fprintf(stderr,"[area] lane %u image (path %x, MODELS generation %u)\n",l,s.scene_owner_course_object_identities[l].path_token,enhancements::arcade_models_generation());
            if(race_area_loader_image(raw,true,base,7u,image,error)){
                const auto handle=base+std::uint32_t(image.size()-8u);
                install_geometry_image(o,base,std::move(image));
                put(0x7d306cu+l*4u,handle);put(0x7d2e64u+l*4u,0u);o.start_lane_handle[l]=handle;
            }else{o.last_error="START lane "+std::to_string(l)+": "+error;}
        }else if(st==2u){drop(l);put(0x7d306cu+l*4u,0u);put(0x7d2e64u+l*4u,0u);}      // token 0: state 2, no file
        o.start_lane_state[l]=st;o.start_lane_crc[l]=s.scene_owner_course_object_identities[l].payload_crc32;
    }
    o.start_lane_reset_count=s.scene_owner_course_objects_reset_count;
}
// Lockstep / test only (OR2_LOCKSTEP_PMT=1, off in normal runs): the guest image of the loaded PMT
// banks, laid out as the EXE's loader leaves them, so the translated original (44CD30, 44F120...)
// reads the same model data as the native code. Per bank (7C2800 + id * 0x48, ids 0..0x222 as
// the 633558 names): the system section copied at a synthetic base S (window 48000000) followed
// by the 8-byte handle {S, kind}; 42E490: +0 = S, [S+14] = S+18, +20 = S+14, +0C = [S+4], +24 = 0;
// 42E4F0: each 0x3C object record's +04..+38 += S; 42E850: +24 = S + table, [S+table] = S+table+4,
// +04 = S + records; loaded (42E0D0 state 6): +10 = 1, +14 = 7, +08 = 0; +28 = the handle, +3C =
// the section size. Device objects stay PcSceneServices handles; +30 (kind) and +40 (texture block
// size) are not kept natively: 0.
bool pmt_guest_images(){static const bool on=std::getenv("OR2_LOCKSTEP_PMT")!=nullptr;return on;}
// The 42E490 / 42E4F0 / 42E850 / 42E0D0 layout above, built from the native banks.
void map_pmt_guest_images(NativeRaceAreaRuntime& o,PcSceneRenderer& r){
    constexpr std::uint32_t Banks=0x223u,Base=0x48000000u,Window=0x08000000u;
    auto& m=o.memory;
    o.pmt_banks_7c2800.assign(Banks*0x48u,0u);
    auto put=[](std::uint8_t* p,std::uint32_t v){std::memcpy(p,&v,4);};
    auto get=[](const std::uint8_t* p){std::uint32_t v;std::memcpy(&v,p,4);return v;};
    std::uint32_t next=Base;
    for(const auto& [id,img]:o.pmt_images)next=std::max(next,(img.base+std::uint32_t(img.bytes.size())+0xfffu)&~0xfffu);
    for(std::uint32_t id=0;id<Banks;++id){
        const PcModelBank* bank=r.queue_context().bank?r.queue_context().bank(id):nullptr;
        if(!bank||!bank->system.size()){o.pmt_images.erase(id);continue;}
        auto& img=o.pmt_images[id];
        const std::size_t n=bank->system.size();
        if(img.source!=bank->system.data()||img.size!=n||img.bytes.size()!=n+8u){
            if(img.bytes.size()<n+8u||!img.base){
                if(next+n+8u>Base+Window)throw std::length_error("OR2_LOCKSTEP_PMT: the PMT images exceed their window");
                img.base=next;next=(next+std::uint32_t(n)+8u+0xfffu)&~0xfffu;}
            img.source=bank->system.data();img.size=n;
            img.bytes.assign(bank->system.data(),bank->system.data()+n);img.bytes.resize(n+8u,0u);
            std::uint8_t* b=img.bytes.data();const std::uint32_t S=img.base;
            const std::uint32_t count=n>=8u?get(b+4):0u;
            if(n>=0x18u)put(b+0x14,S+0x18u);
            for(std::uint32_t i=0;i<count&&0x18u+(i+1u)*0x3cu<=n;++i)
                for(std::uint32_t f=4;f<=0x38u;f+=4)put(b+0x18u+i*0x3cu+f,get(b+0x18u+i*0x3cu+f)+S);
            const std::uint32_t table=0x18u+count*0x3cu;
            if(table+4u<=n)put(b+table,S+table+4u);
            put(b+n,S);   // the handle {S, kind}
        }
        const std::uint32_t S=img.base,count=n>=8u?get(img.bytes.data()+4):0u,table=0x18u+count*0x3cu;
        std::uint8_t* rec=o.pmt_banks_7c2800.data()+id*0x48u;
        put(rec+0x00,S);
        put(rec+0x04,table+0xcu<=n&&n>=0xcu?S+table+get(img.bytes.data()+8)*4u+4u+0xcu:0u);
        put(rec+0x0c,count);put(rec+0x10,1u);put(rec+0x14,7u);
        put(rec+0x20,S+0x14u);put(rec+0x24,S+table);put(rec+0x28,S+std::uint32_t(n));put(rec+0x3c,std::uint32_t(n));
        m.map(S,img.bytes.data(),img.bytes.size());
    }
    m.map(0x7c2800u,o.pmt_banks_7c2800.data(),o.pmt_banks_7c2800.size());
}
void rebuild(NativeRuntimeContext& c,NativeRaceAreaRuntime& o,PcSceneRenderer* r){
    OR2_PERF_ZONE("area rebuild");
    auto& m=o.memory;m.clear();
    o.memory_frame=c.completed_frames+1u;   // race manager binding: rebuilt this frame
    m.map_const_list(EmbeddedExeRanges,EmbeddedExeRangeCount);   // one block
    native_race_requests_map(c,m);   // the C2C request manager 7F9460 (variant 5) and its heap; the words below shadow it
    o.area.map(m);o.sky.map(m);
    auto& rt=c.game_mode.course_runtime;
    map_word(m,0x635f2cu,&rt.stage_key_635f2c,4);map_word(m,0x635f30u,&rt.stage_value_635f30,4);
    m.map(0x7d2da0u,rt.matrix_7d2da0.data(),64);m.map(0x7d3130u,rt.matrix_7d3130.data(),64);m.map(0x7d3190u,rt.matrix_7d3190.data(),64);
    m.map(0x7d2de0u,rt.selected_7d2de0.data(),0x78);m.map(0x7d30a8u,rt.selected_7d30a8.data(),0x78);m.map(0x7d33d8u,rt.fallback_record_7d33d8.data(),0x78);
    map_word(m,0x7d3124u,rt.zero_7d3124.data(),12);map_word(m,0x7d3178u,rt.zero_7d3178.data(),12);
    map_word(m,0x7d33b0u,&rt.fallback_gate_7d33b0,4);map_word(m,0x7d33c0u,&rt.max_depth_7d33c0,4);map_word(m,0x7d33c4u,&rt.active_count_7d33c4,4);
    map_word(m,0x7f95a8u,&rt.force_mode_7f95a8,4);
    map_word(m,0x7d2e80u,&c.race.area_state_7d2e80,4);map_word(m,0x7d2e88u,&c.race.area_state_7d2e88,4);
    map_word(m,0x7f94c0u,&c.start_mode.manager_state_7f94c0,4);
    m.map(RaceManagerState::base,reinterpret_cast<std::uint8_t*>(&c.race.manager.state),sizeof(RaceManagerState)); // race manager block 7D3650..7D39FF (event-359 owner)
    o.globals_78024c_780258_78026c={c.start_mode.course_preset,c.game_mode.game_variant,c.mode_state.current};
    m.map_const(0x78024cu,reinterpret_cast<const std::uint8_t*>(&o.globals_78024c_780258_78026c[0]),4);
    m.map_const(0x780258u,reinterpret_cast<const std::uint8_t*>(&o.globals_78024c_780258_78026c[1]),4);
    m.map_const(0x78026cu,reinterpret_cast<const std::uint8_t*>(&o.globals_78024c_780258_78026c[2]),4);
    mirror_events(c,o);
    m.map_const(0x799b30u,o.event_records_799b30.data(),o.event_records_799b30.size());
    m.map_const(0x79fb48u,o.event_flags_79fb48.data(),o.event_flags_79fb48.size());
    if(const auto car=c.event_state.slots[8].work_token)m.map(car,c.event_function36.car_select.car_799d18.data(),c.event_function36.car_select.car_799d18.size());
    // Car works of events 9..31 (7815A0 + k*0x10F0): the race manager's
    // storage (Time Attack ghost cars 9..12 drive theirs, race_ghosts_runtime).
    {auto& works=c.race.manager.car_works_7815a0;m.map(NativeRaceManager::CarWorkBase,works.data(),works.size());}
    // Object works of events 0..409 (the traffic module's storage): 44F190 places the dynamic
    // stage objects of events 15C.. (4F0CB0) through their works.
    {auto& t=native_race_traffic(c);m.map(NativeRaceTraffic::ObjectWorkBase,t.object_works.data(),t.object_works.size());}
    if(const auto w=c.event_state.slots[391].work_token)m.map(w,o.sky_work.data(),o.sky_work.size());
    if(find_table(c,o)&&!c.game_mode.course_runtime.records_fallback)m.map(RaceAreaTableBase,o.table,o.table_bytes);
    for(auto& [base,bytes]:o.allocations)m.map(base,bytes.data(),bytes.size());
    // 8A8C18..8A8C5C: the 4160F0 glow record (renderer globals, written by
    // PART_EFC 41BC60), read by the sky display 4521C0 (4162B0).
    if(r)m.map(0x8a8c18u,reinterpret_cast<std::uint8_t*>(r->globals().word_storage(0x8a8c18u)),0x44);   // no render worker fence
    else if(c.race_effects.glow_8a8c18)m.map(0x8a8c18u,c.race_effects.glow_8a8c18,0x44);
    // START reads the first stage before AREA begins. Adopt both retained files
    // once per completed load; otherwise 4F0D10 sees a null root and the first
    // stage loses every placed object (including the windmill sails).
    const auto& start=c.start_mode;
    for(unsigned kind=0;kind<2u;++kind){
        auto& last_state=kind?o.start_dynamics_state:o.start_objects_state;
        auto& last_crc=kind?o.start_dynamics_crc:o.start_objects_crc;
        const auto state=start.scene_owner_object_states[kind];
        const auto crc=start.scene_owner_object_identities[kind].payload_crc32;
        if(state==2u&&(last_state!=state||last_crc!=crc)){
            auto& lane=kind?o.dynamics[0]:o.placements[0];
            const auto& raw=start.scene_owner_object_files[kind];
            const auto base=Service::object_base(kind!=0u,0u);
            std::vector<std::uint8_t> image;std::string error;
            if(!raw.empty()&&!race_area_loader_image(raw,true,base,7u,image,error))
                throw std::runtime_error("START course objects: "+error);
            lane={};lane.state=2u;lane.mode=7u;
            lane.token=start.scene_owner_object_identities[kind].path_token;
            lane.image=std::move(image);
            if(!lane.image.empty()){
                lane.handle=base+std::uint32_t(lane.image.size()-8u);
                lane.payload=kind?base:0u;++lane.loads;
                m.map(base,lane.image.data(),lane.image.size());
                if(kind)race_objects_relocate_4f0430(m,base);
            }
            last_crc=crc;
        }
        last_state=state;
    }
    // ---- course-prog: stage-object lane images: begin ----
    o.retired_images.clear();
    for(unsigned l=0;l<3u;++l){
        for(const auto* L:{&o.placements[l],&o.dynamics[l]})
            if(!L->image.empty())m.map(StageObjectBase+((L==&o.dynamics[l]?3u:0u)+l)*StageObjectWindow,const_cast<std::uint8_t*>(L->image.data()),L->image.size());
    }
    // ---- course-prog: end ----
    if(r){
        const auto v=render_inverse_view_95dba0(r->flush_context());   // no fence with the render worker
        std::memcpy(o.view_inverse_95dba0.data(),v.data(),64);o.view_inverse_valid=true;
        m.map(0x95dba0u,o.view_inverse_95dba0.data(),64);       // copy (409F90 push-load takes a writable view)
        if(pmt_guest_images()){
            map_pmt_guest_images(o,*r);
            // the camera override 82E7C0 (44F120 reads [82E7D8]; the natives ask 4872E0 / 487320)
            race_camera_override_bytes(c.race.camera_override,o.camera_override_82e7c0.data());
            m.map_const(0x82e7c0u,o.camera_override_82e7c0.data(),o.camera_override_82e7c0.size());
        }
    }
}
std::string what_of(const std::exception& e){return e.what();}
// 408C80 colour lists held in the race memory (area .data 63687C/6368B0,
// descriptor +70 lists): NULL-terminated pointer lists of {key, alt...}.
bool race_colour_alt(const PcRaceMemory& m,std::uint32_t list,std::uint32_t key,std::uint32_t index,std::uint32_t& alt){
    for(std::uint32_t p=list;;p+=4){
        const auto entry=m.u32(p);
        if(!entry)return false;
        if(m.u32(entry)==key){alt=m.u32(entry+index*4u);return true;}
    }
}
void hook_colours(NativeRuntimeContext& c,NativeRaceAreaRuntime& o,PcSceneRenderer& r){
    // Installed once per renderer: the hooks reach the AREA owner through
    // the context at call time (the owner is dropped at a race teardown and
    // rebuilt by the next race; a captured owner would dangle).
    o.colour_hooked=true;
    if(c.race_area_hooked_renderer==&r)return;
    {   // 40ED70's morph table into the renderer's 89BDB8 (read by 40ECC0)
        auto& g=r.flush_context().g;auto& anim=g.animation();const auto& st=c.event_function36;
        for(std::size_t i=0;i<0x400u;++i){const auto& e=st.morph_table_89bdb8[i];anim.table[i].base=e[0];anim.table[i].count=e[1];anim.table[i].unknown=e[2];}
        g.animation_values=st.morph_values;
    }
    auto& f=r.flush_context();
    auto previous=f.colour_alt;
    NativeRuntimeContext* ctx=&c;PcSceneRenderer* renderer=&r;
#if OR2_GAMEPLAY_DIAGNOSTICS || defined(__SWITCH__)
    auto previous_capture=f.capture_colour_list;
    f.capture_colour_list=[ctx,previous_capture](std::uint32_t list,std::uint32_t id_high,std::uint32_t index,
            std::vector<PcColourListValue>& answers){
        if(const auto* a=ctx->race_area.get();a&&a->memory.mapped(list,4))
            pc_capture_colour_list(list,id_high,index,[&](std::uint32_t address){return a->memory.u32(address);},answers);
        else if(previous_capture)previous_capture(list,id_high,index,answers);
        else throw std::logic_error("Course colour provider cannot capture the requested list");
    };
#endif
#if OR2_GAMEPLAY_DIAGNOSTICS
    auto previous_alias_mask=f.colour_list_key_mask;
    f.colour_list_key_mask=[ctx,previous_alias_mask](std::uint32_t list){
        if(const auto* a=ctx->race_area.get();a&&a->memory.mapped(list,4))
            return pc_colour_list_key_mask(list,[&](std::uint32_t address){return a->memory.u32(address);});
        return previous_alias_mask?previous_alias_mask(list):~std::uint64_t(0u);
    };
#endif
    f.colour_alt=[ctx,previous,renderer](std::uint32_t list,std::uint32_t key,std::uint32_t index,std::uint32_t& alt){
        bool found=false;
        if(auto* a=ctx->race_area.get();a&&a->memory.mapped(list,4))found=race_colour_alt(a->memory,list,key,index,alt);
        else found=previous?previous(list,key,index,alt):false;
        // Port (render_worker.hpp): with the worker, these answers are asked on the main thread
        // (405890 async snapshot) and the flush runs later on the worker, which may not load a
        // bank (the loader and the bank maps are the main thread's). Load the alternative
        // texture bank here, as the flush's own 448810 of alt>>16 does on the main thread.
        if(found&&alt!=0xffffffffu&&ctx->race_area&&render_worker_running()&&!render_worker_thread()){
            Service sv{*ctx,*ctx->race_area,renderer};(void)sv.ensure_bank(alt>>16);}
        return found;
    };
    // 408C80 alternative textures of a colour list come from another bank
    // (448810 of alt>>16): load it on the renderer when it is resident.
    auto previous_bank=f.bank;
    f.bank=[ctx,renderer,previous_bank](std::uint32_t id)->PcPmtResources*{
        if(auto* b=previous_bank?previous_bank(id):nullptr)return b;
        if(render_worker_thread())return nullptr;   // Port: never load on the worker (see colour_alt above)
        if(!ctx->race_area)return nullptr;
        Service sv{*ctx,*ctx->race_area,renderer};
        if(!sv.ensure_bank(id))return nullptr;
        return previous_bank?previous_bank(id):nullptr;
    };
    c.race_area_hooked_renderer=&r;
}
// Draw list of 44F120 / 4521C0 on the renderer (as vehicle_draw_calls_execute).
struct ScenerySample {
    struct Group {std::uint32_t requests{},unavailable{},roots{},queued{},at_capacity{};};
    std::uint32_t bank{};
    std::array<Group,32> groups{};
};

struct RaceDisplayHitch {
    enum Stage : std::uint32_t { Rebuild=1, Prefetch, PollReads, StepBanks, Plan, Execute,
                                EnsureBank, ResolveNodes, Traverse, OpaqueFlush };
    std::uint64_t start;
    std::uint64_t key;

    static bool enabled(){
        return OR2_ENV_ON("OR2_RACE_AREA_HITCH_DETAIL")&&runtime::frame_profile_hitches();
    }
    RaceDisplayHitch(bool measure,Stage stage,std::uint32_t resource=0)
        :start(measure?OR2_PROFILE_TICK():0u),
         key(runtime::profile_key(runtime::ProfileEvent,3050u+std::uint32_t(stage),resource)){}
    ~RaceDisplayHitch(){
        if(start)runtime::hitch_frame().add(key,OR2_PROFILE_TICK()-start);
    }
};

std::uint32_t execute(NativeRaceAreaRuntime& o,Service& sv,PcSceneRenderer& r,
                      const std::vector<PcVehicleDrawCall>& calls,bool sky=false,ScenerySample* sample=nullptr,bool course_scenery=false){
    auto& q=r.queue_context();auto& f=r.flush_context();
    std::uint32_t objects=0;
    // Port: a fault in a leaf (thrown below) leaves the matrix stack as it found it; unbalanced, the
    // next frames' pops ran below its start (r4dius 2026-10-21, PS5: "matrix pointer precedes...").
    // (the 404D10 flag stack too: unbalanced, every later walk failed on "899560 node stack")
    struct Restore {driving::PcMatrixStack& s;std::int32_t depth;std::ptrdiff_t offset;PcRenderContext& q;std::int32_t flags,lod;bool armed{true};
        ~Restore(){if(armed){s.depth=depth;s.current_offset=offset;q.flag_depth_8999a0=flags;q.lod_threshold_8999b8=lod;}}}
        restore{q.matrices,q.matrices.depth,q.matrices.current_offset,q,q.flag_depth_8999a0,q.lod_threshold_8999b8};
    driving::pc_matrix_push(q.matrices);
    auto load=[&](const PcVehicleDrawCall& call){vehicle_draw_matrix_apply(call,q.matrices);};
    const bool timed=course_scenery&&RaceDisplayHitch::enabled();
    for(const auto& call:calls){
        const auto& a=call.args;
        runtime_attribution_count(o.draws_by_pc,call.pc);
        switch(call.pc){
        case PcRaceTrafficShadow:
            load(call);
            r.draw_traffic_shadow(a[0],call.argc>1u?a[1]:0x5fu,call.argc>2u?a[2]:0u);
            break;
        case 0x405360u:{
            if(a[0]==None)break;
            const auto resource=a[0]>>16;
            const auto group_id=a[0]&0xffffu;
            auto* group=sample&&resource==sample->bank&&group_id<sample->groups.size()?&sample->groups[group_id]:nullptr;
            if(group)++group->requests;
            {
                const RaceDisplayHitch timing(timed,RaceDisplayHitch::EnsureBank,resource);
                if(!sv.ensure_bank(resource,true)){
                    if(group)++group->unavailable;
                    break;
                }
            }
            load(call);
            Bytes nodes(nullptr,0);
            if constexpr(DevSwitches)if(std::getenv("OR2_GOAL_DRAW_TRACE")&&(sv.c.mode_state.current==19u||sv.c.mode_state.current==33u)&&sv.c.completed_frames%30u==0u){
                float mt[16];std::memcpy(mt,call.matrix.data(),64);
                std::fprintf(stderr,"[goal-draw] frame=%u mode=%u layer=%u object=%08x nodes=%08x matrix=%.6g,%.6g,%.6g %.6g,%.6g,%.6g %.6g,%.6g,%.6g %.6g,%.6g,%.6g\n",
                    unsigned(sv.c.completed_frames),unsigned(sv.c.mode_state.current),unsigned(r.frame().layer_7d25f0),unsigned(a[0]),unsigned(a[2]),
                    mt[0],mt[1],mt[2],mt[4],mt[5],mt[6],mt[8],mt[9],mt[10],mt[12],mt[13],mt[14]);
            }
            {
                const RaceDisplayHitch timing(timed,RaceDisplayHitch::ResolveNodes,resource);
                if(enhancements::is_node_list_address(a[2])){                 // Port: an enhancement's list (node_lists.hpp)
                    const auto* l=enhancements::node_list_find(a[2]);
                    if(!l){driving::pc_matrix_pop(q.matrices);throw std::runtime_error("405360: enhancement node list "+hex(a[2])+" replaced before its draw");}
                    nodes=Bytes(const_cast<std::uint16_t*>(l->data()),l->size()*2u);
                }else if(a[2]){
                    std::size_t n=0;while(o.memory.u16(a[2]+std::uint32_t(n))!=0xffffu)n+=2;
                    nodes=Bytes(o.memory.at(a[2],n+2,true),n+2);
                }
            }
            auto& queue=a[1]?q.opaque:q.alpha;
            const auto queued_before=queue.count;
            // Port: an extended list's hidden scenery (pc_scenery_occlusion.hpp).
            scenery_occlusion::object_begin(f.device,q.view,a[2],std::uint32_t(sv.c.completed_frames),
                                            f.typed_destination!=nullptr);
            // (course scenery only: the record and ghost cars' lists come here too, their parts small nodes)
            {const RaceDisplayHitch timing(timed,RaceDisplayHitch::Traverse,resource);
             const scenery_occlusion::TinyKindScope kind(course_scenery?scenery_occlusion::TinySceneryOpaque:scenery_occlusion::TinyOther);
#if OR2_GAMEPLAY_DIAGNOSTICS
            PcNodeSelectionTrace selection;
            const bool connector=course_scenery&&r.frame().layer_7d25f0==5u&&!f.typed_destination&&
                (resource==35u||resource==71u);
            const bool trace_selection=connector&&OR2_ENV_ON("OR2_COURSE_CONNECTOR_TRACE");
            struct RestoreSelection {
                PcRenderContext& context;
                PcNodeSelectionTrace* previous;
                bool previous_bounds;
                ~RestoreSelection(){context.node_selection_trace=previous;context.connector_geometry_bounds=previous_bounds;}
            } restore_selection{q,q.node_selection_trace,q.connector_geometry_bounds};
            if(trace_selection)q.node_selection_trace=&selection;
            q.connector_geometry_bounds=connector&&OR2_ENV_ON("OR2_COURSE_CONNECTOR_GEOMETRY_BOUNDS");
#endif
             render_object_405360(q,a[0],std::int32_t(a[1]),nodes,a[3],std::int32_t(a[4]),std::int32_t(a[5]));
#if OR2_GAMEPLAY_DIAGNOSTICS
             if(trace_selection){
                const auto* bank=r.bank_resources(resource);
                std::array<unsigned,4> passes{};
                if(bank)for(auto slot=queued_before;slot<queue.count;++slot)
                    ++passes[pmt_records::pmt_u32(bank->system,queue.entries[slot][6])&3u];
                const auto view=crc32(0u,q.view.view_95d860.data(),uInt(q.view.view_95d860.size()));
                const auto matrix=crc32(0u,reinterpret_cast<const Bytef*>(call.matrix.data()),64u);
                std::fprintf(stderr,
                    "[connector selection] frame=%u bank=%u object=%u view=%08x matrix=%08x roots=%u "
                    "drawable=%u frustum=%u far=%u size=%u empty-lod=%u occluded=%u coarse=%u "
                    "queued=%u lods=%u,%u,%u,%u pass-flags=%u,%u,%u,%u\n",
                    unsigned(o.frame),resource,group_id,unsigned(view),unsigned(matrix),nodes.size()?unsigned(nodes.size()/2u-1u):1u,
                    selection.drawable,selection.frustum,selection.far_plane,selection.size,selection.empty_lod,selection.occluded,
                    selection.coarse,queue.count-queued_before,selection.queued[0],selection.queued[1],selection.queued[2],
                    selection.queued[3],passes[0],passes[1],passes[2],passes[3]);
             }
#endif
            }
            scenery_occlusion::object_end();
            if(group){
                group->roots+=nodes.size()?std::uint32_t(nodes.size()/2u-1u):1u;
                if(queue.count>=queued_before)group->queued+=queue.count-queued_before;
                if(queue.count==queue.capacity)++group->at_capacity;
            }
            ++objects;
            break;}
        case 0x4056d0u:
            if(a[0]==None)break;
            if(!sv.ensure_bank(a[0]>>16,true))break;
            load(call);
            render_object_override_4056d0(q,a[0],a[1],a[2],std::int32_t(a[3]),call.argc>4u?std::int32_t(a[4]):0);
            ++objects;break;
        case 0x4044e0u:q.lod_threshold_8999b8=std::int32_t(a[0]);break;                 // mov [8999B8],arg
        case 0x4044a0u:o.lod_stack_899560.push_back(q.lod_threshold_8999b8);break;           // [899560+[8999A0]++*4] = [8999B8]
        case 0x4044c0u:
            if(o.lod_stack_899560.empty()){driving::pc_matrix_pop(q.matrices);throw std::runtime_error("4044C0 without a 4044A0");}
            q.lod_threshold_8999b8=o.lod_stack_899560.back();o.lod_stack_899560.pop_back();break;
        case 0x405350u:render_worker_raw_flush(f,q);break;   // on the render worker when it runs
        case 0x4044f0u:render_pass_record_4044f0(f.g,a[0],a[1],a[2],a[3],a[4]);break;
        case 0x404540u:render_pass_defaults_404540(f.g,r.frame().layer_7d25f0);break;
        case 0x4052b0u:render_queue_mode_4052b0(q);break;
        case 0x4052c0u:{
            const RaceDisplayHitch timing(timed,RaceDisplayHitch::OpaqueFlush);
            render_queue_flush_4052c0(f,q);
            break;}
        case 0x409df0u:{                                                               // 409DF0(slot): 410F90(current, slot)
            std::array<float,16> mt{};for(unsigned k=0;k<16;++k)std::memcpy(&mt[k],call.matrix.data()+k*4,4);
            render_set_matrix_410f90(f,mt,a[0]);break;}
        case PcRaceSetRenderState:{
            pc_set_render_state(f.device,a[0],a[1]);   // device 89BD60 vtable +E4
            if(!sky||a[0]!=7u||a[1]!=0u||!enhancements::tweak_on(enhancements::Tweak::WaterBackdropFix))break;
            constexpr std::uint32_t DeepLakeSky=114u, TruncatedDome=2u;
            const auto dome=std::find_if(calls.begin(),calls.end(),[DeepLakeSky,TruncatedDome](const auto& draw){
                return draw.pc==0x4056d0u&&draw.args[0]==(DeepLakeSky<<16|TruncatedDome);
            });
            if(dome==calls.end())break;
            const auto* bank=q.bank(DeepLakeSky);
            if(!bank||bank->object_count<=TruncatedDome||
               bank->system.u32(0x18u+TruncatedDome*sizeof(pmt_records::PmtObject))==enhancements::ArcadeObjectLightingTag)break;
            // The PC's slot 2 ends at the horizon. The lower half of slot 0 has
            // outward winding. Reverse culling to draw that half behind the sky.
            load(*dome);
            render_pass_record_4044f0(f.g,0,0,0,0,0xf);
            render_pass_record_4044f0(f.g,1,0,0,0,0xf);
            render_object_405360(q,DeepLakeSky<<16,1,Bytes(nullptr,0),0,-1,1);
            render_pass_defaults_404540(f.g,r.frame().layer_7d25f0);
            ++objects;
            break;}
        default:driving::pc_matrix_pop(q.matrices);throw std::runtime_error("race draw list leaf "+hex(call.pc)+" not handled");
        }
    }
    driving::pc_matrix_pop(q.matrices);restore.armed=false;
    o.total_draws+=std::uint32_t(calls.size());
    return objects;
}
}
NativeRaceAreaRuntime& native_race_area(NativeRuntimeContext& c){
    if(!c.race_area){
        c.race_area=std::make_shared<NativeRaceAreaRuntime>();
        // ---- race manager binding: the event-359 owner answers 450xxx / 451350: begin ----
        NativeRuntimeContext* ctx=&c;
        c.race_area->race_manager=[ctx](const PcRaceCall& k,std::uint32_t& eax){
            return native_race_manager_call(*ctx,k.pc,k.args.data(),k.args.size(),eax,true);};
        // ---- race manager binding: end ----
    }
    return *c.race_area;
}
driving::PcRoadTableArena native_race_road_tables(NativeRuntimeContext& c){return native_race_area(c).road_arena();}
namespace {
struct RoadIo {
    NativeRuntimeContext* c;NativeRaceAreaRuntime* o;std::string error;
    static std::uint32_t submit(void* u,const driving::PcRoadTableRequest& rq){
        auto& io=*static_cast<RoadIo*>(u);auto& o=*io.o;
        auto* store=io.c->event_function36.retail_assets;
        if(!store)throw std::runtime_error("road table "+rq.path+": no retail store");
        const bool sz=rq.path.size()>3&&rq.path.compare(rq.path.size()-3,3,".sz")==0;
        const std::uint32_t handle=1u+(++o.road_submits);
        o.road_reads[handle]={retail_asset_guest_path_async(*store,rq.path,sz),rq};   // port: read in the background
        (void)finished(u,handle);
        return handle;
    }
    // 44F880: 1 once the transfer is done (its read finished and copied in place).
    static std::uint32_t finished(void* u,std::uint32_t handle){
        auto& io=*static_cast<RoadIo*>(u);auto& o=*io.o;
        const auto it=o.road_reads.find(handle);
        if(it==o.road_reads.end())return 1u;
        if(!it->second.read->done)return 0u;
        const auto read=it->second.read;const auto rq=it->second.request;o.road_reads.erase(it);
        const bool sz=read->inflate;std::string error;
        const auto* bytes=retail_asset_cache_read(*io.c->event_function36.retail_assets,*read);
        if(!bytes)throw std::runtime_error("road table "+rq.path+": "+read->error);
        // The payload race_area_loader_image would build (the .sz size word checked), copied once
        // into the table: the image and its trailer were two more copies of a multi-MB file on the
        // game thread at a section change (Switch, 11-02).
        std::size_t start=0,n=bytes->size();
        if(sz){
            if(n<4u)throw std::runtime_error("road table "+rq.path+": inflated .sz shorter than its size word");
            n=le32(bytes->data());start=4u;
            if(n!=bytes->size()-4u)throw std::runtime_error("road table "+rq.path+": inflated .sz size word "+hex(std::uint32_t(n))+" != payload "+hex(std::uint32_t(bytes->size()-4u)));
        }
        auto& region=rq.region==driving::PcRoadTableRegion::Primary?o.road_primary:rq.region==driving::PcRoadTableRegion::Preload?o.road_preload:o.road_secondary;
        // 44F990 with a destination reads the file's size (not the request
        // size) there; a larger file would overrun the PC table.
        if(std::size_t(rq.offset)+n>region.size())throw std::runtime_error("road table "+rq.path+" ("+std::to_string(n)+" bytes) overruns its region");
        std::memcpy(region.data()+rq.offset,bytes->data()+start,n);
        ++o.road_requests;o.road_bytes+=std::uint32_t(n);
        return 1u;
    }
    static void release(void*,std::uint32_t){}
};
}
std::uint32_t native_race_road_tables_46fc30(NativeRuntimeContext& c,std::uint32_t which){
    auto& o=native_race_area(c);
    driving::pc_road_table_reset_46fac0(o.road_loader,o.road_arena(),which);
    return 0u;
}
std::uint32_t native_race_road_tables_46fe50(NativeRuntimeContext& c,std::uint32_t which,std::uint32_t kind){
    auto& o=native_race_area(c);
    RoadIo io{&c,&o,{}};
    const driving::PcRoadTableFileService svc{&io,RoadIo::submit,RoadIo::finished,RoadIo::release};
    const std::uint32_t selected=le32(o.area.block.data()+(0x7d33c8u-PcRaceAreaState::BlockBase));
    return driving::pc_road_table_step_46fde0(o.road_loader,o.road_arena(),which,kind,selected,svc);
}
// Course teardown (race end 49A4F0 / mode 28 49AF90): 43DE50(lane),
// 44A1A0, 4F11B0(lane), 4F0600(lane) on the same owners as course-prog.
void native_race_area_teardown(NativeRuntimeContext& c,std::uint32_t pc,std::uint32_t arg){
    auto& o=native_race_area(c);
    rebuild(c,o,nullptr);
    Service sv{c,o,nullptr};
    std::array<std::uint8_t,0x40> mb{};driving::PcMatrixStack st{Bytes(mb.data(),mb.size())};
    PcRaceContext ctx{o.memory,st,[&sv](const PcRaceCall& k){return sv(k);},nullptr};
    sv.ctx=&ctx;
    PcRaceCall k;k.pc=pc;k.argc=1;k.args[0]=arg;
    (void)sv(k);
}
// One AREA owner service for another module (the arcade ending's 448AD0 requests): the
// call runs on the AREA owner's own model; a missing service throws.
std::uint32_t native_race_area_call(NativeRuntimeContext& c,PcSceneRenderer* r,const PcRaceCall& k){
    auto& o=native_race_area(c);
    rebuild(c,o,r);
    Service sv{c,o,r};
    std::array<std::uint8_t,0x40> mb{};driving::PcMatrixStack st{Bytes(mb.data(),mb.size())};
    PcRaceContext ctx{o.memory,st,[&sv](const PcRaceCall& q){return sv(q);},nullptr};
    sv.ctx=&ctx;
    return sv(k);
}
// START 49DF6B (variant 5): 46C380(&local) then 4F03A0(&local, 0) on the AREA's lane 0.
std::uint32_t native_race_area_requests_lane(NativeRuntimeContext& c){
    auto& o=native_race_area(c);
    rebuild(c,o,nullptr);
    Service sv{c,o,nullptr};
    std::array<std::uint8_t,0x40> mb{};driving::PcMatrixStack st{Bytes(mb.data(),mb.size())};
    PcRaceContext ctx{o.memory,st,[&sv](const PcRaceCall& q){return sv(q);},nullptr};
    sv.ctx=&ctx;
    const auto header=sv.lane_copy_481650();
    auto& L=o.placements[0];
    if(L.handle){sv.retire(L.image);L.handle=0u;}
    L.handle=header;
    return 0u;
}
// ---- race manager binding: AREA memory for the event-359 owner: begin ----
void native_race_start_banks_ahead(NativeRuntimeContext& c,PcSceneRenderer& r){
    auto& o=native_race_area(c);
    auto* store=c.event_function36.retail_assets;
    if(o.initialized&&!o.ahead_zone_traced&&OR2_ENV_ON("OR2_BANKS_AHEAD_TRACE")){   // R98: the margin in frames
        o.ahead_zone_traced=true;std::fprintf(stderr,"[banks_ahead] frame %u zone start\n",race_load_guard().frame.load(std::memory_order_relaxed));}
    if(!o.initialized)o.ahead_zone_traced=false;
    if(o.initialized||!store)return;   // the area's own prefetch from its first frame on
    const auto& s=c.start_mode;
    std::vector<std::uint32_t> ids;
    for(std::uint32_t k=0;k<s.scene_owner_resource_count&&k<s.scene_owner_resource_ids.size();++k)ids.push_back(s.scene_owner_resource_ids[k]);
    for(auto v:s.scene_owner_list_836850)ids.push_back(v);
    for(auto v:s.scene_owner_requests_448ad0)ids.push_back(v);
    if(ids.empty())return;
    // Development: OR2_SPREAD_BANKS=N, at most N banks queued per frame and each installed whole (the
    // lockstep runs then spread the install over frames by count, as the budget does by time)
    const unsigned spread=OR2_ENV_COUNT("OR2_SPREAD_BANKS");unsigned queued=0;
    for(const auto id:ids){
        if(id>=0x223u||r.bank_loaded(id)||r.bank_queued(id))continue;
        if(const auto it=o.reads.find(id);it!=o.reads.end()){
            if(!it->second->done||(spread&&queued>=spread))continue;
            const auto read=it->second;o.reads.erase(it);++queued;
            if(const auto* bytes=retail_asset_cache_read(*store,*read)){std::string error;
                const bool ok=r.queue_bank(id,*bytes,error,PcSceneRenderer::BankPreparation::StartupSource);
                // Development: OR2_BANKS_AHEAD_TRACE, the banks queued here (frame: race_load_guard's)
                if(OR2_ENV_ON("OR2_BANKS_AHEAD_TRACE"))std::fprintf(stderr,"[banks_ahead] frame %u bank %x queued%s\n",
                    race_load_guard().frame.load(std::memory_order_relaxed),unsigned(id),ok?"":" (failed)");}
            continue;
        }
        // 633558[id]: the resource's path (the area's resource_path, read from the EXE image here: the
        // area's memory is not built yet)
        const auto* p=exe_image_bytes(0x633558u+id*4u,4);if(!p)continue;
        std::uint32_t va;std::memcpy(&va,p,4);if(!va)continue;
        std::string path;
        for(std::uint32_t k=0;k<260u;++k){const auto* ch=exe_image_bytes(va+k,1);if(!ch||!*ch)break;path+=char(*ch);}
        if(!path.empty())o.reads.emplace(id,retail_asset_guest_path_async(*store,path));
    }
    if(spread||retail_asset_background_synchronous()){r.step_banks(0.0,true);return;}   // whole (the lockstep runs)
    // The budget: with pipelined presents, what is left of the frame's path before its present's deadline
    // (render_frame_presented_ns + RenderPresentDeadlineNs) once this frame's own work so far and 1 ms (the
    // drain, the scene) are counted, at most 1.5 ms; none after a frame where the render thread had no margin
    // left (render_frame_spare_ns: the textures these banks create are made there). Without a measure: 1.5 ms.
    // What is left at the area's start is installed there, as before.
    const auto spare=render_frame_spare_ns().load(std::memory_order_relaxed);
    const auto presented=render_frame_presented_ns().load(std::memory_order_relaxed);
    double budget=1.5;
    if(spare!=RenderSpareUnknown&&presented){
        const auto now=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
        const double left=(double(RenderPresentDeadlineNs)-double(now>presented?now-presented:0u))*1e-6-1.0;
        budget=spare>0?std::clamp(left,0.0,1.5):0.0;
    }
    if(budget>=0.1)r.step_banks(budget,true);
}
bool native_race_bank_ensure(NativeRuntimeContext& c,PcSceneRenderer& r,std::uint32_t resource){
    if(resource>=0x223u)return false;
    Service sv{c,native_race_area(c),&r};
    return sv.ensure_bank(resource);
}
PcRaceMemory& native_race_area_memory(NativeRuntimeContext& c,PcSceneRenderer* renderer,bool rebuild_now){
    auto& o=native_race_area(c);
    if(!rebuild_now)return o.memory;
    // Once per frame: the mapping table only changes with the AREA's own
    // allocations/lanes (every AREA callback rebuilds it first) and START's
    // course selection; the mapped storage itself is live (no copies are
    // read by the manager: 7D2D80 block, course_runtime words, records,
    // EXE data, the car work, the manager block).
    if(o.memory_frame!=c.completed_frames+1u){
        o.frame=c.completed_frames;
        sync_start_lanes(c,o);
        rebuild(c,o,renderer);
    }
    // START's 44D720 (44D9A4/44D9C5) stores 7D33BC = records + selected*0x78
    // and 7D3188 = 7D30A8 in this block; the native 44D720 port keeps them as
    // course_runtime.selected_index / selected_copy_active. Until 44CB00
    // (which stores the same values) has run, mirror them here so the race
    // manager (event 359, initialized before event 390) reads START's words.
    const auto& rt=c.game_mode.course_runtime;
    if(!o.initialized&&rt.selected_copy_active&&o.table){
        Bytes b(o.area.block.data(),o.area.block.size());
        b.put32(0x7d33bcu-PcRaceAreaState::BlockBase,course_records_address(rt)+std::uint32_t(rt.selected_index)*0x78u);
        b.put32(0x7d3188u-PcRaceAreaState::BlockBase,0x7d30a8u);
    }
    return o.memory;
}
bool native_race_area_transition_44c610(NativeRuntimeContext& c,std::array<std::uint8_t,4>& record){
    const auto& m=native_race_area(c).memory;
    if(!m.mapped(0x7d3188u,4))return false;
    const std::uint32_t a=m.u32(0x7d3188u);if(!m.mapped(a+0x14u,4))return false;
    const std::uint32_t b=m.u32(a+0x14u);if(!m.mapped(b+0x58u,4))return false;
    const std::uint32_t p=m.u32(b+0x58u);if(!p||!m.mapped(p,3))return false;
    for(std::uint32_t i=0;i<3u;++i)record[i]=m.u8(p+i);
    return true;
}
// START-time readers of the course records (44C8D0 through the NAVI memory):
// identify the 44D720 table and mirror START's 7D33BC / 7D3188 words until
// 44CB00 has run, exactly like the race manager binding above.
bool native_race_area_bind_records(NativeRuntimeContext& c){
    auto& o=native_race_area(c);
    if(!find_table(c,o))return false;
    const auto& rt=c.game_mode.course_runtime;
    if(!o.initialized&&rt.selected_copy_active){
        Bytes b(o.area.block.data(),o.area.block.size());
        b.put32(0x7d33bcu-PcRaceAreaState::BlockBase,course_records_address(rt)+std::uint32_t(rt.selected_index)*0x78u);
        b.put32(0x7d3188u-PcRaceAreaState::BlockBase,0x7d30a8u);
    }
    return true;
}
// ---- race manager binding: end ----
bool native_race_area_event_invoke(NativeRuntimeContext& c,std::uint32_t callback,std::uint32_t work,std::uint32_t,
    driving::PcMatrixStack& matrices,PcSceneRenderer* renderer){
    switch(callback){case 0x44cb00u:case 0x44f7c0u:case 0x44b7f0u:case 0x451a30u:case 0x451b40u:break;default:return false;}
    auto& o=native_race_area(c);
    o.frame=c.completed_frames;
    // Port: the stutter log times the setup ("ev2001:<callback>") and each service the area
    // code calls ("ev2000:<service pc>", nested ones counted in their caller too).
    namespace rt=outrun::runtime;
    const bool timed=rt::frame_profile_hitches();
    const std::uint64_t setup0=timed?OR2_PROFILE_TICK():0u;
    if(renderer)hook_colours(c,o,*renderer);
    sync_start_lanes(c,o);
    rebuild(c,o,renderer);
    if(timed)rt::hitch_frame().add(rt::profile_key(rt::ProfileEvent,2001u,callback),OR2_PROFILE_TICK()-setup0);
    Service sv{c,o,renderer};
    PcRaceContext ctx{o.memory,matrices,[&sv,timed](const PcRaceCall& k){
        if(!timed)return sv(k);
        const std::uint64_t t=OR2_PROFILE_TICK();const std::uint32_t v=sv(k);
        rt::hitch_frame().add(rt::profile_key(rt::ProfileEvent,2000u,k.pc),OR2_PROFILE_TICK()-t);
        return v;},nullptr};
    sv.ctx=&ctx;
    const auto depth=matrices.depth;
    try{
        switch(callback){
        case 0x44cb00u:
            // 7D33BC: the selected record of the table (44D720 stores
            // records + selected*0x78); 7D3188 as 44D720 left it.
            if(!o.table)throw std::runtime_error("course record table not identified (7D33BC)");
            Bytes(o.area.block.data(),o.area.block.size()).put32(0x7d33bcu-PcRaceAreaState::BlockBase,
                course_records_address(c.game_mode.course_runtime)+std::uint32_t(c.game_mode.course_runtime.selected_index)*0x78u);
            race_area_init_44cb00(ctx);o.initialized=true;o.init_failed=false;++o.inits;o.start_banks_prefetched=false;break;
        case 0x44f7c0u:
            if(o.init_failed||!o.initialized){++o.aborts["44F7C0 without a completed 44CB00"];++o.control_aborts;break;}
            // 44E590 state 0 uses the callback's ECX (never an entry state).
            if(o.memory.u32(0x7d2e80u)==0u)throw std::runtime_error("44E590 entered in state 0: needs the PC ECX");
            ++o.controls;race_area_control_44f7c0(ctx,0u);break;
        case 0x44b7f0u:race_area_destroy_44b7f0(ctx);o.initialized=false;++o.destroys;break;
        case 0x451a30u:
            if(work!=c.event_state.slots[391].work_token||!work)throw std::runtime_error("sky work token mismatch");
            race_sky_init_451a30(ctx,work);o.sky_initialized=true;o.sky_init_failed=false;++o.sky_inits;break;
        case 0x451b40u:
            if(o.sky_init_failed||!o.sky_initialized){++o.aborts["451B40 without a completed 451A30"];++o.sky_control_aborts;break;}
            ++o.sky_controls;race_sky_control_451b40(ctx,work);break;
        }
    }catch(const std::exception& e){OR2_PORT_FAULT();
        const std::string why=(callback==0x44cb00u?"44CB00: ":callback==0x44f7c0u?"44F7C0: ":callback==0x451a30u?"451A30: ":callback==0x451b40u?"451B40: ":"44B7F0: ")+what_of(e);
        ++o.aborts[why];o.last_error=why;
        if(!o.fault_pc&&o.fault.empty())o.fault=why;
        if(callback==0x44cb00u){o.init_failed=true;o.initialized=false;}
        if(callback==0x451a30u){o.sky_init_failed=true;o.sky_initialized=false;}
        if(callback==0x44f7c0u)++o.control_aborts;
        if(callback==0x451b40u)++o.sky_control_aborts;
        while(matrices.depth>depth)driving::pc_matrix_pop(matrices);   // an aborted callback leaves the stack as it was entered
    }
    // Host diagnostic (OR2_HOST_AREA_TRACE): one line per change of the area / stage states.
    if(static const bool trace=std::getenv("OR2_HOST_AREA_TRACE")!=nullptr;trace&&callback==0x44f7c0u){
        static std::string last;
        auto w=[&](std::uint32_t a){std::uint32_t v=0;try{v=o.memory.u32(a);}catch(...){OR2_PORT_FAULT();}return v;};
        std::ostringstream t;t<<std::hex<<"2E80="<<w(0x7d2e80u)<<" 2E88="<<w(0x7d2e88u)<<" 2D80="<<w(0x7d2d80u)<<" 2E5C="<<w(0x7d2e5cu)
            <<" 33B4="<<w(0x7d33b4u)<<" 3188="<<w(0x7d3188u)<<" 2E7C="<<w(0x7d2e7cu)<<" 306C="<<w(0x7d306cu)<<" 3070="<<w(0x7d3070u)
            <<" lanes="<<c.start_mode.scene_owner_collision_lane_state[0]<<c.start_mode.scene_owner_collision_lane_state[1]
            <<c.start_mode.scene_owner_collision_lane_state[2]<<c.start_mode.scene_owner_collision_lane_state[3];
        if(!o.last_error.empty())t<<" err="<<o.last_error;
        if(t.str()!=last){last=t.str();std::fprintf(stderr,"AREA f%u %s\n",unsigned(c.completed_frames),last.c_str());}
    }
    return true;
}
bool native_race_area_display(NativeRuntimeContext& c,PcSceneRenderer& r,std::uint32_t callback,std::uint32_t work,std::uint32_t){
    if(callback==0x44f830u){   // event 399 display: "LOADING" (debug font 42CA60..42CCE0) while [7D34C4] != 0
        // Every 44FCC0 caller of the build passes 0: the text is never drawn.
        auto& o=native_race_area(c);
        if(!o.memory.mapped(0x7d34c4u,4)||o.memory.u32(0x7d34c4u)==0u)return true;
        ++o.aborts["44F830 LOADING text (debug font not ported)"];return true;}
    if(callback!=0x44f120u&&callback!=0x4521c0u)return false;
    auto& o=native_race_area(c);
    const bool area=callback==0x44f120u;
    if(area?!o.initialized:!o.sky_initialized){++o.aborts[area?"44F120 without a completed 44CB00":"4521C0 without a completed 451A30"];
        ++(area?o.display_aborts:o.sky_display_aborts);return true;}
    const bool timed=area&&RaceDisplayHitch::enabled();
    o.frame=c.completed_frames;
    {
        const RaceDisplayHitch timing(timed,RaceDisplayHitch::Rebuild);
        hook_colours(c,o,r);
        sync_start_lanes(c,o);
        rebuild(c,o,&r);
    }
    Service sv{c,o,&r};
    if(area){
        {
            const RaceDisplayHitch timing(timed,RaceDisplayHitch::Prefetch);
            sv.prefetch_start_banks();
        }
        {
            const RaceDisplayHitch timing(timed,RaceDisplayHitch::PollReads);
            sv.poll_reads();
        }
        // A pause still presents the race. Do not spend its frame budget
        // creating unused alternate GPU textures; required bank work remains.
        const bool gameplay=c.mode_state.current==16u||c.mode_state.current==18u;
        const RaceDisplayHitch timing(timed,RaceDisplayHitch::StepBanks);
        r.step_banks(retail_asset_background_synchronous()?0.0:1.5,!gameplay);
    }   // the 448AD0 requests loading in the background (port)
    auto& draws=o.draw_list;draws.clear();                  // reused: no per-frame allocation
    auto& matrices=r.matrices();
    PcRaceContext ctx{o.memory,matrices,[&sv](const PcRaceCall& k){return sv(k);},&draws};
    ctx.section_list_revision=o.section_list_revision;
    if(area){
        auto* bank=r.bank_resources(o.memory.u32(0x7d2e90u));
        ctx.arcade_course_model=bank&&bank->object_count_0c!=0u&&
            bank->view().u32(0x18u)==enhancements::ArcadeObjectLightingTag;
    }
    sv.ctx=&ctx;
    const auto depth=matrices.depth;
    try{
        const RaceDisplayHitch timing(timed,RaceDisplayHitch::Plan);
        if(area){race_area_display_44f120(ctx);++o.displays;}
        else{race_sky_display_4521c0(ctx,work);++o.sky_displays;}
    }catch(const std::exception& e){OR2_PORT_FAULT();
        // A display stopped by a missing service is dropped whole: executing
        // the recorded prefix would leave device state the PC restores later
        // in the same callback (4521C0 turns ZENABLE off before the sky
        // objects and back on after them), which then leaked into every
        // later draw of the frame (car and wheels without depth test).
        const std::string why=std::string(area?"44F120: ":"4521C0: ")+e.what();
        ++o.aborts[why];o.last_error=why;++(area?o.display_aborts:o.sky_display_aborts);
        while(matrices.depth>depth)driving::pc_matrix_pop(matrices);
        draws.clear();
    }
    try{
        static const bool trace=std::getenv("OR2_ARCADE_TIMING")!=nullptr;
        ScenerySample sample;
        bool sampled=false;
        if(area&&trace&&c.mode_state.current>=16u&&c.mode_state.current<=18u){
            const auto stage=o.memory.u32(0x7d2e8cu);
            const auto generation=enhancements::arcade_models_generation();
            const std::array<std::uint32_t,4> key{stage,generation,c.mode_state.current,o.frame/300u};
            if(key!=o.last_scenery_sample){
                o.last_scenery_sample=key;
                sample.bank=o.memory.u32(0x7d2e90u);
                sampled=true;
            }
        }
        {
            const RaceDisplayHitch timing(timed,RaceDisplayHitch::Execute);
            execute(o,sv,r,draws,!area,sampled?&sample:nullptr,area);
        }
        if(sampled){
            const auto car=o.memory.u32(0x799d18u);
            const auto section=car?o.memory.u16(car+0x64u):0xffffu;
            const auto junction=car?o.memory.u32(car+0x5cu):0u;
            std::ostringstream line;
            line<<"[scenery] frame="<<o.frame<<" mode="<<c.mode_state.current<<" variant="<<c.game_mode.game_variant
                <<" stage="<<o.last_scenery_sample[0]<<" bank="<<std::hex<<sample.bank<<std::dec
                <<" section="<<section<<" junction="<<junction<<" model_generation="<<o.last_scenery_sample[1]
                <<" distance="<<enhancements::tweak_draw_distance()<<" groups(requests/unavailable/roots/queued/full)=";
            for(std::size_t i=0;i<sample.groups.size();++i){
                const auto& group=sample.groups[i];
                if(group.requests)line<<' '<<i<<':'<<group.requests<<'/'<<group.unavailable<<'/'<<group.roots<<'/'<<group.queued<<'/'<<group.at_capacity;
            }
            std::fprintf(stderr,"%s\n",line.str().c_str());
        }
        (area?o.last_area_draws:o.last_sky_draws)=std::uint32_t(draws.size());
    }catch(const std::exception& e){OR2_PORT_FAULT();
        const std::string why=std::string(area?"44F120 draw list: ":"4521C0 draw list: ")+e.what();
        ++o.aborts[why];o.last_error=why;++(area?o.display_aborts:o.sky_display_aborts);
    }
    return true;
}
std::uint32_t native_race_draw_list_execute(NativeRuntimeContext& c,PcSceneRenderer& r,const std::vector<PcVehicleDrawCall>& calls){
    auto& o=native_race_area(c);
    Service sv{c,o,&r};
    return execute(o,sv,r,calls);
}
// ---- car reflection cube (414340): begin ----
namespace {
std::uint64_t g_cube_draw_entries=0;   // the cube scenes' draw-list entries (OR2_REFLECTION_TIMING)
// 44CD30 (which 0) / 451C20 (which 1) of one cube face on the renderer's
// matrix stack, then their draw list. The AREA memory is rebuilt once per
// 414340 (rebuild_memory); later faces only refresh the 95DBA0 copy (the
// face's inverse view, set by 410FF0).
bool cube_scene(NativeRuntimeContext& c,PcSceneRenderer& r,std::uint32_t which,bool rebuild_memory){
    auto& o=native_race_area(c);
    if(which==0u&&!o.initialized&&o.destroys==0u){
        // No course loaded yet (the frontend car select: 7D2E80 < 0xE, 7D3070 = 0): 44CD30 draws
        // nothing, its exit leaves the LOD threshold 4044E0(7) (the 409EF0 / 40A010 pair cancels).
        r.queue_context().lod_threshold_8999b8=7;++o.cube_without_course;return true;
    }
    if(which==0u?!o.initialized:!o.sky_initialized){++o.aborts[which==0u?"44CD30 without a completed 44CB00":"451C20 without a completed 451A30"];++o.cube_aborts;return false;}
    if(rebuild_memory){hook_colours(c,o,r);sync_start_lanes(c,o);rebuild(c,o,&r);}
    else{const auto v=render_inverse_view_95dba0(r.flush_context());std::memcpy(o.view_inverse_95dba0.data(),v.data(),64);}
    Service sv{c,o,&r};
    auto& draws=o.draw_list;draws.clear();
    auto& matrices=r.matrices();
    PcRaceContext ctx{o.memory,matrices,[&sv](const PcRaceCall& k){return sv(k);},&draws};
    sv.ctx=&ctx;
    const auto depth=matrices.depth;const auto offset=matrices.current_offset;
    try{
        if(which==0u){race_env_model_44cd30(ctx);++o.cube_model_runs;}
        else{race_env_sky_451c20(ctx,c.event_state.slots[391].work_token);++o.cube_sky_runs;}
    }catch(const std::exception& e){OR2_PORT_FAULT();
        const std::string why=std::string(which==0u?"44CD30: ":"451C20: ")+e.what();
        ++o.aborts[why];o.cube_error=why;++o.cube_aborts;
        matrices.depth=depth;matrices.current_offset=offset;draws.clear();return false;
    }
    g_cube_draw_entries+=draws.size();   // OR2_REFLECTION_TIMING
    try{execute(o,sv,r,draws);}
    catch(const std::exception& e){OR2_PORT_FAULT();const std::string why=std::string("cube draw list: ")+e.what();++o.aborts[why];o.cube_error=why;++o.cube_aborts;return false;}
    return true;
}
}
void native_car_reflection_init(PcSceneRenderer& r){
    auto& f=r.flush_context();
    if(f.g.w(0x8a89f0)&1u)return;
    // 413B30 (bootstrap 41781A): the face matrices are built in a scratch stack, not
    // in the renderer's current matrix (the PC leaves RotationY(pi) there at boot).
    std::array<std::uint8_t,0x80> scratch{};driving::PcMatrixStack st{driving::Bytes(scratch.data(),scratch.size()),0,0,2};
    car_reflection_init_413b30(f,st);
}
bool native_car_reflection_leaf(NativeRuntimeContext& c,PcSceneRenderer& r){
    auto& f=r.flush_context();
    // Enhancements REFLECTION SIZE changed: 413F50 releases the cube, 413B30 below makes it at the new edge.
    if((car_reflection_flags_8a89f0(f)&1u)&&enhancements::tweak_reflection_size_take_change()){   // no wait
        const auto previous=f.g.w(0x8a89f4);
        // The bank slots own references too. Keep them on the live producer,
        // including traffic cars and swaps requested before a bank is resident.
        pc_add_texture_reference(r.device(),previous);
        car_reflection_withdraw_owned(r);
        car_reflection_release_413f50(f);native_car_reflection_init(r);
        r.replace_texture_bindings(previous,f.g.w(0x8a89f4));
        pc_release_texture_reference(r.device(),previous);++native_race_area(c).cube.inits;
    }
    if(!(car_reflection_flags_8a89f0(f)&1u)){native_car_reflection_init(r);++native_race_area(c).cube.inits;}   // no wait (bit 0: 413B30 / 413F50 on this thread)
    auto& o=native_race_area(c);
    auto& car=c.event_function36.car_select;
    PcCarReflectionInputs in;
    in.player_flags_79fb50=std::uint8_t(c.event_state.slots[8].flags);
    in.final_stage_7d33d0=o.area.block[0x7d33d0u-PcRaceAreaState::BlockBase];
    in.car=driving::Bytes(car.car_799d18.data(),car.car_799d18.size());
    in.camera=driving::Bytes(car.camera_79fe10.data(),car.camera_79fe10.size());
    in.light_899c38=driving::Bytes(r.environment().lights_899b98.data()+0xa0,0xa0);
    if(c.event_state.slots[387].work_token)in.scn_efc=driving::Bytes(c.race_effects.scene.work.data(),c.race_effects.scene.work.size());
    in.layer_7d25f0=r.frame().layer_7d25f0;
    // frame_render_449050 installs a special viewport for mode 0x18 before layer 0.
    in.restore_frame_viewport=c.mode_state.current==0x18u;
    if(in.restore_frame_viewport)in.frame_viewport=r.frame().viewport_7d25f8;
    bool first=true;
    PcCarReflectionServices sv;
    sv.env_model_44cd30=[&]{cube_scene(c,r,0u,first);first=false;};
    sv.env_sky_451c20=[&]{cube_scene(c,r,1u,first);first=false;};
    sv.flush_alpha_405830=[&]{r.flush_alpha_405830();};
    sv.draw_4056d0=[&](std::uint32_t object,std::uint32_t value,std::uint32_t colour,std::uint32_t colour_byte){
        PcVehicleDrawCall call{};call.pc=0x4056d0u;call.argc=4;call.args[0]=object;call.args[1]=value;call.args[2]=colour;call.args[3]=colour_byte;
        vehicle_draw_matrix_capture(call,r.matrices());
        Service s{c,o,&r};
        try{execute(o,s,r,{call});}catch(const std::exception& e){OR2_PORT_FAULT();o.cube_error=std::string("4056D0: ")+e.what();++o.cube_aborts;}
    };
    static const auto t0=std::chrono::steady_clock::now();
    sv.elapsed_449df0=[]{
        // Host lockstep runs (fixed clock): a fixed 1 ms per call keeps the
        // reflection face budget, hence the draws, deterministic.
        static float tick=0.f;
        if(dev_hooks().fixed_clock)return tick+=1.f;
        return float(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count());};
    // Port diagnostic: OR2_REFLECTION_TIMING: the game-thread time of the cube faces (their scene
    // walk, culling and draw submission), per face, every 600 faces.
    static const bool timing=std::getenv("OR2_REFLECTION_TIMING")!=nullptr;
    const auto faces_before=o.cube.faces;const auto start=timing?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
    car_reflection_frame_414340(f,r.matrices(),r.render_view(),in,sv,o.cube);
    car_reflection_publish_owned(r);
    if(timing&&o.cube.faces!=faces_before){
        static double total=0;static std::uint64_t faces=0;
        total+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();faces+=o.cube.faces-faces_before;
        if(faces>=600){
            std::fprintf(stderr,"[reflection_timing] %.3f ms per face, %.1f draw entries per face (%llu faces), %u/%u total compatibility target binds, %u model pass clears\n",
                         total/double(faces),double(g_cube_draw_entries)/double(faces),
                         (unsigned long long)faces,o.cube.compatibility_target_binds,o.cube.faces,o.cube.model_pass_clears);
            total=0;faces=0;g_cube_draw_entries=0;
        }
    }
    return true;
}
// ---- car reflection cube: end ----
std::string native_race_area_status(const NativeRuntimeContext& c){
    if(!c.race_area)return "area: no owner";
    const auto& o=*c.race_area;
    auto w=[&](std::uint32_t a){return le32(o.area.block.data()+(a-PcRaceAreaState::BlockBase));};
    std::ostringstream s;
    s<<std::hex<<"area 7D2E80="<<c.race.area_state_7d2e80<<" 7D2E88="<<c.race.area_state_7d2e88<<" 7D2D80="<<w(0x7d2d80u)
     <<" 7D306C="<<w(0x7d306cu)<<" 7D3070="<<w(0x7d3070u)<<std::dec<<" init="<<o.inits<<(o.init_failed?"(failed)":"")<<" object_events_opened="<<o.object_events_opened<<" object_ranges_closed="<<o.object_event_ranges_closed
     <<" ctl="<<o.controls<<"/abort "<<o.control_aborts<<" disp="<<o.displays<<"/abort "<<o.display_aborts
     <<" draws="<<o.last_area_draws<<" | sky init="<<o.sky_inits<<(o.sky_init_failed?"(failed)":"")<<" ctl="<<o.sky_controls
     <<"/abort "<<o.sky_control_aborts<<" disp="<<o.sky_displays<<"/abort "<<o.sky_display_aborts<<" draws="<<o.last_sky_draws
     <<" banks="<<o.banks_loaded.size()<<" skipped="<<o.skipped_objects;
    if(!o.skipped_ids.empty()){s<<" (not resident:"<<std::hex;for(const auto& [id,n]:o.skipped_ids)s<<" "<<id<<"x"<<std::dec<<n<<std::hex;s<<std::dec<<")";}
    if(!o.last_error.empty())s<<" last="<<o.last_error;
    return s.str();
}
std::string native_race_area_report(const NativeRuntimeContext& c){
    if(!c.race_area)return "area: no owner\n";
    const auto& o=*c.race_area;
    std::ostringstream s;
    s<<native_race_area_status(c)<<"\n  table: "<<o.table_source;
    // Read owned storage, never cached per-call mappings: this report can also
    // be requested after event destruction or without a scene renderer.
    const auto& rt=c.game_mode.course_runtime;
    const auto word=[&](std::uint32_t a){return le32(o.area.block.data()+(a-PcRaceAreaState::BlockBase));};
    PcAddressView view;view.add_exe();
    if(o.table&&!rt.records_fallback)view.add(RaceAreaTableBase,o.table,o.table_bytes);
    view.add(0x7d30a8u,rt.selected_7d30a8.data(),rt.selected_7d30a8.size());
    view.add(0x7d33d8u,rt.fallback_record_7d33d8.data(),rt.fallback_record_7d33d8.size());
    const auto record=word(0x7d3188u);
    const auto& car=c.event_function36.car_select.car_799d18;
    std::uint16_t section{};std::memcpy(&section,car.data()+0x64,2);
    s<<"\n  route: preset="<<c.start_mode.course_preset<<" variant="<<c.game_mode.game_variant
     <<" car-key="<<le32(car.data()+0x68)<<" car-kind="<<le32(car.data()+0x5c)<<" section="<<section
     <<" record="<<std::hex<<record<<" table-base="<<word(0x7d33bcu)
     <<" branch="<<word(0x7d2e7cu)<<" loaded-level="<<word(0x7d2e5cu)<<std::dec;
    const Bytes car_view(const_cast<std::uint8_t*>(car.data()),car.size());
    const auto scalar=[&](std::uint32_t at){float v;std::memcpy(&v,o.area.block.data()+at-PcRaceAreaState::BlockBase,4);return v;};
    s<<"\n  player: selector="<<car_view.i32(0x60)<<" polygon="<<car_view.i32(0x230)
     <<" special="<<car_view.i32(0x1c0)<<" kind-mask="<<std::hex<<car_view.u32(0x248)
     <<" flags="<<std::uint16_t(car_view.i16(0x25c))<<std::dec<<" position="<<car_view.f32(0x14)<<","<<car_view.f32(0x18)<<","<<car_view.f32(0x1c)
     <<" speed="<<car_view.f32(0x1c4)<<" progress="<<car_view.f32(0x2b0)
     <<" fade="<<scalar(0x7d3184u)<<" fade-origin="<<scalar(0x7d2e6cu);
    const auto hex_bytes=[&](const char* name,const auto& bytes){
        static constexpr char digits[]="0123456789abcdef";s<<"\n  replay "<<name<<"=";
        for(const auto b:bytes)s<<digits[b>>4]<<digits[b&15];
    };
    // A one-shot exit snapshot permits local collision/road replay with the
    // user's own assets. No polling, file I/O or copying in the frame loop.
    hex_bytes("car",car);hex_bytes("body",c.event_function36.car_select.body_82e7f0);
    hex_bytes("primary-matrix",rt.matrix_7d2da0);hex_bytes("secondary-matrix",rt.matrix_7d3190);
    for(unsigned lane=0;lane<2u;++lane){
        std::uint32_t desc{},kind{},bank{},path{};
        view.u32(record+(lane?0x18u:0x14u),desc);view.u32(desc,kind);view.u32(desc+4u,bank);view.u32(desc+0xcu,path);
        s<<"\n  area lane "<<lane<<": descriptor="<<std::hex<<desc<<" kind="<<kind<<" bank="<<bank<<" collision-path="<<path<<std::dec;
    }
    const auto& world=c.start_mode.scene_owner_course_world;
    s<<"\n  collision: ready="<<world.query_ready()<<" error="<<c.start_mode.scene_owner_collision_error;
    for(unsigned lane=0;lane<4u;++lane){
        s<<"\n    lane "<<lane<<" state="<<c.start_mode.scene_owner_collision_lane_state[lane]<<" loaded="<<world.lane_loaded(lane);
        if(world.lane_loaded(lane)){
            const auto& id=world.source_identity(lane);const auto& layout=world.lane(lane).pc_layout;
            s<<" path="<<std::hex<<id.path_token<<" crc="<<id.payload_crc32<<std::dec
             <<" polygons="<<layout.polygon_count<<" primary="<<layout.primary_polygon_count<<" offset="<<world.length_offset(lane)
             <<" end="<<driving::pc_course_end_position({course_collision_tables(world.lane(lane),lane).runs.header,course_collision_tables(world.lane(lane),lane).runs.lengths});
        }
    }
    s<<"\n  call-attribution="<<(runtime_attribution_enabled()?"on":"off")<<" (enabled periods only)\n  routed (first frame):";
    for(const auto& [pc,f]:o.routed_order)s<<" "<<std::hex<<pc<<std::dec<<"@"<<f<<"x"<<o.routed.at(pc);
    s<<"\n  missing (first frame):";
    for(const auto& [pc,f]:o.missing_order)s<<" "<<std::hex<<pc<<std::dec<<"@"<<f<<"x"<<o.missing.at(pc);
    s<<"\n  draw leaves:";for(const auto& [pc,n]:o.draws_by_pc)s<<" "<<std::hex<<pc<<std::dec<<"x"<<n;
    s<<"\n  banks:";for(auto b:o.banks_loaded)s<<" "<<std::hex<<b<<std::dec;
    s<<"\n  road tables: requests="<<o.road_requests<<" bytes="<<o.road_bytes<<" sound 4249F0="<<o.sound_effects_4249f0.size();
    s<<"\n  aborts:";for(const auto& [k,n]:o.aborts)s<<"\n    x"<<n<<" "<<k;
    s<<"\n  first fault: "<<o.fault<<"\n";
    return s.str();
}
namespace {
std::string model_list_name(std::string p){
    for(auto& ch:p){if(ch=='\\')ch='/';if(ch>='A'&&ch<='Z')ch=char(ch-'A'+'a');}
    if(const auto s=p.find_last_of('/');s!=std::string::npos)p.erase(0,s+1);
    return p;
}
bool section_list_file(const std::string& name){
    return name.size()>7&&name.compare(0,3,"cs_")==0&&name.compare(name.size()-7,7,"_bin.sz")==0;
}
}
std::vector<std::string> native_race_area_model_lists_refresh(NativeRuntimeContext& c){
    std::vector<std::string> lists;
    if(!c.race_area)return lists;
    auto* retail=c.event_function36.retail_assets;if(!retail)return lists;
    auto& o=*c.race_area;
    static const bool trace=std::getenv("OR2_ARCADE_TIMING")!=nullptr;   // Port diagnostic: the lists refreshed
    auto path_of=[](std::uint32_t token){std::string p;
        for(std::uint32_t k=0;k<260u;++k){const auto* ch=exe_image_bytes(token+k,1);if(!ch||!*ch)break;p+=char(*ch);}return p;};
    auto sz_of=[](const std::string& p){return p.size()>3u&&(p.compare(p.size()-3u,3u,".sz")==0||p.compare(p.size()-3u,3u,".SZ")==0);};
    // The 44C310 geometry lanes: a new identity, sync_start_lanes makes their images again. Only while
    // 7D306C/7D3070 still hold the lane's handle: once the next stage's lists took them (44CF00), a
    // new image would put the first stage's lists back beside the next stage's banks.
    auto& s=c.start_mode;
    const Bytes block(o.area.block.data(),o.area.block.size());
    if(trace)for(unsigned l=0;l<2;++l){   // Port diagnostic: what each geometry lane holds
        const std::uint32_t h=block.u32(0x7d306cu+l*4u-PcRaceAreaState::BlockBase);
        std::uint32_t payload=0;bool mapped=false;
        for(const auto& [base,image]:o.allocations)if(h>=base&&h+8u<=base+image.size()){mapped=true;std::memcpy(&payload,image.data()+(h-base),4);break;}
        const auto src=o.allocation_sources.find(payload);
        std::fprintf(stderr,"[arcade_models] lane %u holds %x -> %x%s %s%s\n",l,h,payload,mapped?"":" (handle unmapped)",
            src!=o.allocation_sources.end()?src->second.first.c_str():"(no source)",o.allocations.count(payload)?"":" (payload unmapped)");
    }
    for(unsigned l=0;l<2;++l){
        const std::uint32_t token=s.scene_owner_course_object_identities[l].path_token;
        if(s.scene_owner_course_object_states[l]!=2u||!token)continue;
        const std::uint32_t held=block.u32(0x7d306cu+l*4u-PcRaceAreaState::BlockBase);
        if(!o.start_lane_handle[l]||held!=o.start_lane_handle[l]){
            if(trace)std::fprintf(stderr,"[arcade_models] lane %u: no longer held\n",l);
            continue;}
        const auto path=path_of(token);if(path.empty())continue;
        lists.push_back(model_list_name(path));
        const auto* bytes=retail_asset_cached(*retail,path,sz_of(path));
        if(trace)std::fprintf(stderr,"[arcade_models] lane %u %s: %s\n",l,path.c_str(),!bytes?"not cached":*bytes==s.scene_owner_course_objects[l]?"same":"new list");
        if(!bytes||bytes->size()<=4u||*bytes==s.scene_owner_course_objects[l])continue;
        s.scene_owner_course_objects[l]=*bytes;
        s.scene_owner_course_object_identities[l].payload_crc32=std::uint32_t(crc32(0u,bytes->data(),uInt(bytes->size())));
        o.start_lane_crc[l]=~s.scene_owner_course_object_identities[l].payload_crc32;   // new bytes: always a new image
    }
    sync_start_lanes(c,o);
    // The 44FD80 allocations of section lists (the game holds their handle once 44FC60 took the slot):
    // the new image in place when its size is the same, else in a free window the handle the game
    // holds (the old image's last 8 bytes {payload, mode}) now points to; the old window keeps it.
    std::vector<std::uint32_t> bases;for(const auto& [b,src]:o.allocation_sources)bases.push_back(b);
    for(const auto b:bases){
        const auto src=o.allocation_sources.find(b);
        if(src==o.allocation_sources.end())continue;
        const auto name=model_list_name(src->second.first);
        if(!section_list_file(name))continue;
        bool moved_from=false;for(const auto& [n,old]:o.allocation_moved)if(old==b)moved_from=true;
        if(moved_from)continue;   // only the handle lives here now
        lists.push_back(name);
        const auto path=src->second.first;const auto mode=src->second.second;
        const auto* bytes=retail_asset_cached(*retail,path,sz_of(path));
        auto cur=o.allocations.find(b);
        if(trace&&(!bytes||cur==o.allocations.end()))std::fprintf(stderr,"[arcade_models] list %s at %x: %s\n",path.c_str(),b,!bytes?"not cached":"no image");
        if(!bytes||cur==o.allocations.end()||cur->second.size()<8u)continue;
        std::vector<std::uint8_t> image;std::string error;
        if(!race_area_loader_image(*bytes,sz_of(path),b,mode,image,error)||image.size()<8u)continue;
        if(image==cur->second){if(trace)std::fprintf(stderr,"[arcade_models] list %s: same\n",path.c_str());continue;}
        if(image.size()==cur->second.size()){
            install_geometry_image(o,b,std::move(image));
            if(trace)std::fprintf(stderr,"[arcade_models] list %s: in place\n",path.c_str());
            continue;
        }
        // the handle the game holds: the end of the first image of this list (its window, or the one it moved from)
        std::uint32_t handle_window=b;
        for(const auto& [n,old]:o.allocation_moved)if(n==b)handle_window=old;
        const auto base=free_allocation_window(o);
        image.clear();
        if(!race_area_loader_image(*bytes,sz_of(path),base,mode,image,error)||image.size()>RaceAreaAllocationWindow||image.size()<8u)continue;
        auto& holder=o.allocations[handle_window];
        std::memcpy(holder.data()+holder.size()-8u,&base,4);
        install_geometry_image(o,base,std::move(image));o.allocation_sources[base]=src->second;
        if(b!=handle_window){o.allocations.erase(b);o.allocation_sources.erase(b);o.allocation_moved.erase(b);}   // an earlier move's window, free again
        o.allocation_moved[base]=handle_window;
        if(trace)std::fprintf(stderr,"[arcade_models] list %s: moved to %x\n",path.c_str(),base);
    }
    return lists;
}
}
