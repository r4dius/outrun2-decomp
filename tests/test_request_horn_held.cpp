// 4536C0(mask) (the switch record's held word [7D6770 + 47F110() * 0x10] & mask, player 0) through
// the real race traffic service: the "Honk the horn!" request (race_requests 509xxx: 4536C0(0x10))
// that follows the photo row on Cape_Way_r. Before the fix 4536C0 fell to the unmapped 7D6770 read
// and latched the race traffic module (native-n2, frame 4802).
#include "platform/native_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include <cstdio>
#include <memory>
using namespace outrun::platform;
namespace {
unsigned checks{},failures{};
void check(bool ok,const char* text){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",text);}}
std::uint32_t held(NativeRuntimeContext& c,std::uint32_t mask,bool& ok){
    std::uint32_t eax=0xdeadbeefu;
    ok=native_race_traffic_context_run(c,[&](PcRaceContext& ctx){PcRaceCall k{};k.pc=0x4536c0u;k.argc=1;k.args[0]=mask;eax=ctx.service(k);});
    return eax;
}
}
int main(){
    auto c=std::make_unique<NativeRuntimeContext>();
    auto& sw=c->race.car_world.switch_7d6770;
    sw.held=0x10u|0x2000u;sw.pressed=0u;sw.previous=0x10u;
    bool ok=false;
    check(held(*c,0x10u,ok)==0x10u&&ok,"4536C0(0x10) = held & 0x10 while the horn is held (not the pressed edge)");
    check(held(*c,0x20u,ok)==0u&&ok,"4536C0(0x20) = 0");
    sw.held=0u;sw.pressed=0x10u;
    check(held(*c,0x10u,ok)==0u&&ok,"a pressed edge without held is not held");
    check(!native_race_traffic(*c).latched,"the traffic module is not latched");
    if(!native_race_traffic(*c).error.empty())std::fprintf(stderr,"traffic error: %s\n",native_race_traffic(*c).error.c_str());
    std::printf("request horn held: %u checks, %u failures\n",checks,failures);
    return failures?1:0;
}
