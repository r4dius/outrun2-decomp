#include "platform/native_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include "platform/race_manager_runtime.hpp"
#include "platform/race_variant_owners.hpp"
#include <new>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <cstring>
#include <limits>
#include <cmath>
using namespace outrun;
namespace {
unsigned checks;
void check(bool ok,const char* text){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",text);std::exit(1);}}
}
int main(){
    auto owner=std::make_unique<platform::NativeRuntimeContext>();auto& c=*owner;
    std::array<std::uint8_t,128> stack{};
    driving::PcMatrixStack matrices{driving::Bytes(stack.data(),stack.size()),0,0,2};
    auto& r=c.mission.racers;
    for(bool failed:{false,true}){
        c.game_mode.game_variant=5;
        c.race.car_world.gate_80fb14=1;r.config_80fb0c=0x1234;r.special_80fb28=7;
        c.start_mode.scene_owner_special_driver_80fb28=7;
        r.count_80fb04=2;r.racers_80fb00.assign(2*platform::RacerRecordBytes,0);
        r.table_80fb1c.assign(16,1);r.table_80fb20.assign(32,2);r.table_80fb30.assign(24,3);
        auto& traffic=platform::native_race_traffic(c);traffic.latched=failed;
        check(platform::native_race_traffic_hook(c,0x47dc00,matrices),"Destroy event handled even after a traffic failure");
        c.game_mode.game_variant=1;
        check(c.race.car_world.gate_80fb14==0,"C2C ranking flag must not survive into solo OutRun");
        check(r.config_80fb0c==0&&r.special_80fb28==0&&c.start_mode.scene_owner_special_driver_80fb28==0,"Racer configuration and special driver cleared");
        check(r.count_80fb04==0&&r.racers_80fb00.empty()&&r.table_80fb1c.empty()&&r.table_80fb20.empty()&&r.table_80fb30.empty(),"All old racer tables released");
        check(matrices.depth==0&&matrices.current_offset==0,"Teardown preserves matrix stack");
    }
    // Full 47D970: restore only active rivals, preserve unrelated globals,
    // save bounded mission presets before their backing storage is freed.
    for(bool selection:{false,true}){
        c.start_mode.selection_active_836374=selection;
        r.count_80fb04=3;r.racers_80fb00.assign(3*platform::RacerRecordBytes,0);
        r.rival_8514a4.fill(.25f);r.seed_6a4e2c=0xbeef;r.v680ad4=8;r.v680ad8=16;
        c.mission.manager.v83639c=1;c.mission.manager.racers_8361c0[0]={9,8,7,6};
        const std::array<float,3> speeds{.5f,-.5f,std::numeric_limits<float>::quiet_NaN()};
        for(unsigned i=0;i<3;++i){
            auto* rec=r.racers_80fb00.data()+i*platform::RacerRecordBytes;
            std::memcpy(rec+0x20,&speeds[i],4);rec[0x72]=std::uint8_t(10+i);rec[0x73]=std::uint8_t(20+i);rec[0x76]=std::uint8_t(i);
            if(i!=1){const unsigned used=1;std::memcpy(rec+0x60,&used,4);}
        }
        check(platform::native_race_traffic_hook(c,0x47dc00,matrices),"Racer teardown handles mission snapshot");
        check(r.rival_8514a4[0]==.5f&&r.rival_8514a4[1]==.25f&&std::isnan(r.rival_8514a4[2]),"505370 restores active rivals only, preserving float bits");
        check(r.seed_6a4e2c==0xbeef&&r.v680ad4==8&&r.v680ad8==16,"Cleanup does not reset unrelated race/global values");
        if(selection){
            check(c.mission.manager.v83639c==3,"496320 retains mission preset count");
            check(c.mission.manager.racers_8361c0[0]==std::array<std::uint8_t,4>{10,20,0xff,0x7f},"Mission preset model/colour and positive speed quantisation");
            check(c.mission.manager.racers_8361c0[1]==std::array<std::uint8_t,4>{11,21,1,0x80},"Mission preset negative speed follows signed truncation");
            check(c.mission.manager.racers_8361c0[2]==std::array<std::uint8_t,4>{12,22,0,0},"Mission preset indefinite conversion low word is zero");
        }else check(c.mission.manager.v83639c==1&&c.mission.manager.racers_8361c0[0]==std::array<std::uint8_t,4>{9,8,7,6},"Non-mission cleanup leaves mission presets unchanged");
        check(r.racers_80fb00.capacity()==0&&r.table_80fb1c.capacity()==0&&r.table_80fb20.capacity()==0&&r.table_80fb30.capacity()==0,"Released tables do not retain their allocations");
    }
    r.count_80fb04=101;r.racers_80fb00.assign(101*platform::RacerRecordBytes,0);
    platform::native_race_racers_destroy_47d970(c);
    check(c.mission.manager.v83639c==100,"Mission snapshots cap at the original 100 entries");
    platform::native_race_racers_destroy_47d970(c);
    check(c.race.car_world.gate_80fb14==0&&r.count_80fb04==0,"Repeated empty teardown keeps ranking disabled");
    // The real event-359 destroy entry is called after other race works may
    // have closed. It must not need a live event 8, course table or renderer.
    for(bool failed:{false,true}){
        auto next=std::make_unique<platform::NativeRuntimeContext>();
        next->race.manager.latched=failed;next->race.manager.initialized=true;
        next->race.manager.state.flags_7d39f0=0x77;
        next->race.car_world.gate_80fb14=1;next->mission.racers.config_80fb0c=0x1234;
        check(platform::native_race_manager_invoke(*next,0x44fe10,matrices,nullptr),"Full race-manager destroy callback handled");
        check(next->race.car_world.gate_80fb14==0&&next->mission.racers.config_80fb0c==0,
            "Race-manager destruction clears rival gates after world/car closure");
        check(!next->race.manager.initialized&&next->race.manager.state.flags_7d39f0==0,
            "Race-manager destruction completes after a normal or failed course");
    }
    // A new runtime is a new set of original globals even when the allocator
    // reuses its predecessor's address. Other live owners must stay isolated.
    auto other=std::make_unique<platform::NativeRuntimeContext>();
    {
        platform::PcRaceMemory m;
        platform::native_race_variant8_map(*other,m);platform::native_race_attack_map(*other,m);
        m.put32(0x836154u,0x11223344u);m.put32(0x686258u,0x55667788u);
    }
    void* storage=::operator new(sizeof(platform::NativeRuntimeContext));
    for(unsigned cycle=0;cycle<16;++cycle){
        auto* fresh=new(storage)platform::NativeRuntimeContext;
        {
            platform::PcRaceMemory m;
            platform::native_race_variant8_map(*fresh,m);platform::native_race_attack_map(*fresh,m);
            check(m.u32(0x836154u)==0u,"New owner must not inherit drift points at a reused host address");
            check(m.u32(0x686258u)==0xffffffffu,"New owner must receive the original Race Attack target sentinel");
            m.put32(0x836154u,0x12345678u+cycle);m.put32(0x686258u,0x23456789u+cycle);
        }
        fresh->~NativeRuntimeContext();
        platform::PcRaceMemory m;
        platform::native_race_variant8_map(*other,m);platform::native_race_attack_map(*other,m);
        check(m.u32(0x836154u)==0x11223344u&&m.u32(0x686258u)==0x55667788u,
              "Releasing one runtime preserves the other runtime's variant state");
    }
    ::operator delete(storage);
    std::printf("race_cleanup: %u checks passed\n",checks);
}
