// Production ghost/record-car bridge: the staging buffer capacity is not the
// event count. Both display callbacks must export exactly the real slot table.
#include "platform/native_runtime.hpp"
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/race_ghosts_runtime.hpp"
#include "platform/race_ghosts.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/pc_shadow_coverage.hpp"
#include "system/exe_image.hpp"
#include <cstdio>
#include <memory>
#include <stdexcept>
using namespace outrun;
static unsigned shadow_distance_bindings(){
    using namespace platform;unsigned checks=0;
    std::vector<std::uint8_t> arena(0x900000u);PcRaceMemory memory;memory.map(0,arena.data(),arena.size());
    constexpr unsigned car=0x10000u,list=0x20000u,entry=0x20100u,body=0x21000u,trailer=0x22000u;
    memory.put32(0x650500u,list);memory.put32(list,entry);memory.put32(list+8,entry);
    memory.put32(entry,body);memory.put32(entry+4,trailer);
    memory.put32(body,0x260000u);memory.put32(trailer,0x260001u);
    memory.put32(body+0x98u,0x250000u);memory.put32(trailer+0x64u,0x250001u);
    memory.put8(car+0x328u,2);
    std::array<std::uint8_t,64*16> matrices{};
    driving::PcMatrixStack stack{{matrices.data(),matrices.size()},0,0,16};driving::pc_matrix_identity(stack);
    for(unsigned offset:{0xb0u,0xf0u,0xc90u})for(unsigned i=0;i<16;++i)memory.putf(car+offset+i*4,i%5==0?1.f:0.f);
    std::vector<PcVehicleDrawCall> draws;
    PcRaceContext context{memory,stack,[](const PcRaceCall&){return 0u;},&draws};
    const bool saved_shadows=enhancements::tweak_on(enhancements::Tweak::TrafficShadows);
    const bool saved_lods=enhancements::tweak_on(enhancements::Tweak::DisableVehicleLods);
    const auto saved_range=enhancements::tweak_traffic_shadow_distance();
    for(const auto range:{60u,90u,120u})for(bool enabled:{false,true})for(bool forced_lod:{false,true})
    for(float depth:{-10.f,-45.f,-60.f,-75.f,-90.f,-105.f,-119.f,-120.f,-150.f}){
        enhancements::set_tweak(enhancements::Tweak::TrafficShadows,enabled);
        enhancements::set_tweak_traffic_shadow_distance(range);
        enhancements::set_tweak(enhancements::Tweak::DisableVehicleLods,forced_lod);
        memory.putf(car+0x300u,depth);draws.clear();other_car_draw_4ae0f0(context,car);
        unsigned shadows=0,models=0;const auto expected=enabled?traffic_shadow_alpha(depth,float(range)):0u;
        for(const auto& call:draws){
            if(call.pc==PcRaceTrafficShadow){++shadows;
                if(call.argc!=2||call.args[1]!=expected)throw std::runtime_error("Traffic shadow distance alpha not forwarded to renderer");
                if(call.args[0]!=0x250000u&&call.args[0]!=0x250001u)throw std::runtime_error("Wrong body/trailer shadow model");
            }
            if(call.pc==0x405360u&&(call.args[0]==0x260000u||call.args[0]==0x260001u))++models;
        }
        if(shadows!=(expected?2u:0u))throw std::runtime_error("Far traffic still enqueues directional shadow work");
        if(models<2)throw std::runtime_error("Shadow cutoff hides a vehicle or trailer");
        if(stack.depth!=0||stack.current_offset!=0)throw std::runtime_error("Shadow range changes the vehicle matrix stack");
        checks+=4;
    }
    enhancements::set_tweak(enhancements::Tweak::TrafficShadows,saved_shadows);
    enhancements::set_tweak(enhancements::Tweak::DisableVehicleLods,saved_lods);
    enhancements::set_tweak_traffic_shadow_distance(saved_range);
    return checks;
}
int main(){try{
    if(!platform::exe_image_autoload())throw std::runtime_error("owned reference image required");
    auto context=std::make_unique<platform::NativeRuntimeContext>();auto& c=*context;
    platform::PcSoftD3D9Device device(64,48);device.count_only=true;platform::PcSceneRenderer scene(device);
    auto& ghosts=platform::native_race_ghosts(c);unsigned checks=shadow_distance_bindings();
    for(unsigned variant=1;variant<=9;++variant)for(unsigned mode:{13u,16u,18u,32u}){
        c.game_mode.game_variant=variant;c.mode_state.current=mode;
        for(unsigned i=0;i<c.event_state.slots.size();++i)c.event_state.slots[i].flags=(i*17+mode+variant)&255;
        for(unsigned slot=9;slot<=31;++slot){
            const unsigned work=platform::NativeGhostRuntime::CarBase+(slot-9)*0x10f0;
            driving::Bytes car(c.race.manager.car_works_7815a0.data()+(slot-9)*0x10f0,0x10f0);
            car.put32(0,slot);car.put32(8,1); // hidden during START; no mesh fixture needed
            for(unsigned callback:{0x4ae5f0u,0x4adac0u}){
                ghosts.display_words.flags.fill(0xed);
                if(!platform::native_ghost_car_display(c,scene,callback,work)||ghosts.display_faults)
                    throw std::runtime_error("production ghost callback failed: "+ghosts.display_error);
                for(unsigned i=0;i<c.event_state.slots.size();++i){
                    if(ghosts.display_memory.u8(0x79fb48+i)!=std::uint8_t(c.event_state.slots[i].flags))throw std::runtime_error("event flag binding differs");++checks;
                }
                if(ghosts.display_memory.mapped(0x79fb48+driving::PcEventSlotCount,1))throw std::runtime_error("ghost bridge exports bytes beyond the original event table");
                for(unsigned i=driving::PcEventSlotCount;i<ghosts.display_words.flags.size();++i)
                    if(ghosts.display_words.flags[i]!=0xed)throw std::runtime_error("ghost bridge copies unrelated state into spare capacity");
                ++checks;
            }
        }
    }
    std::printf("Ghost display production bindings: %u checks, 9 variants, 4 modes, 23 cars, both callbacks\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"ghost display bindings: %s\n",e.what());return 1;}}
