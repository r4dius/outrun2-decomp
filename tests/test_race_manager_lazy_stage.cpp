// Route/cache access must not resolve an unrelated, not-yet-loaded stage table.
#include "platform/native_runtime.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/race_manager_runtime.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
using namespace outrun::platform;
int main(){try{
    unsigned checks=0;
    auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
    auto owner=std::make_unique<NativeRuntimeContext>();auto& c=*owner;
    c.game_mode.game_variant=7;c.mode_state.current=16;
    c.event_state.slots[8].work_token=0x7804b0u;
    c.race.manager.state.route_7d39a0[0]=1;
    c.start_mode.selection_active_836374=0;c.start_mode.flag_830394=0;c.race.car_world.gate_8361b4=0;
    auto& area=native_race_area_memory(c,nullptr,true);
    area.put32(0x7d3188u,0);area.put32(0x7d33bcu,0);area.put32(0x7d33c4u,0);
    check(native_race_route_451350(c,0)==1,"zero-count route control failed");
    area.put32(0x7d33c4u,15);
    check(native_race_route_451350(c,0)==1,"route accessor resolved an unused stage table");
    c.game_mode.course_runtime.stage_key_635f2c=23;
    c.game_mode.course_runtime.stage_value_635f30=2;
    const std::uint32_t cached[]{23,0};std::uint32_t result{};
    check(native_race_manager_call(c,0x450250u,cached,2,result,true),"cached next-stage accessor not routed");
    check(result==26,"cached stage lookup resolved an unused stage table");
    const std::uint32_t missing[]{24,0};bool rejected=false;
    try{native_race_manager_call(c,0x450250u,missing,2,result,true);}
    catch(const PcRaceUnmapped&){rejected=true;}
    check(rejected,"uncached lookup accepted an unavailable stage table");
    // The resolver must still use at(): mapped() alone would skip real lazy regions.
    struct Lazy {std::array<std::uint8_t,0x78> record{},source{};unsigned calls{};};
    Lazy lazy{};const std::uint32_t key=24,level=3;
    std::memcpy(lazy.source.data()+4,&key,4);std::memcpy(lazy.source.data()+8,&level,4);
    constexpr std::uint32_t address=0x5dff0000u;
    area.put32(0x7d33bcu,address);area.put32(0x7d33c4u,1);
    area.map(address,lazy.record.data(),lazy.record.size());
    area.set_lazy(address,address,[](void* p){
        auto& l=*static_cast<Lazy*>(p);++l.calls;l.record=l.source;
    },&lazy);
    check(area.mapped(address,0x78)&&lazy.calls==0,"availability query filled a lazy record");
    check(native_race_manager_call(c,0x450250u,missing,2,result,true),"lazy next-stage accessor not routed");
    check(result==28&&lazy.calls==1,"actual stage lookup did not resolve its lazy record");
    check(native_race_route_451350(c,0)==1&&lazy.calls==1,"route accessor performed an extra record resolution");
    std::printf("Lazy race-manager stage context: %u checks passed\n",checks);return 0;
}catch(const std::exception& ex){std::fprintf(stderr,"Lazy race-manager stage context: %s\n",ex.what());return 1;}}
