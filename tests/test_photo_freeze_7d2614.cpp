// 449040 (the [7D2614] setter) through the real race traffic service. The C2C photo request
// 507950 calls it when the shot is taken (449040(1) at 507D9C) and when the freeze ends
// (449040(0) at 5079FB); the original returns the argument in EAX (449040: mov eax,[esp+4];
// mov [7D2614],eax; ret). Before the fix the traffic service had no answer: the call threw
// TrafficUnported and latched the whole race traffic runtime.
#include "platform/native_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include <cstdio>
#include <memory>
using namespace outrun::platform;
namespace {
unsigned checks{},failures{};
void check(bool ok,const char* text){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",text);}}
std::uint32_t freeze(NativeRuntimeContext& c,std::uint32_t v,bool& ran){
    std::uint32_t eax=0xdeadbeefu;ran=false;
    const bool ok=native_race_traffic_context_run(c,[&](PcRaceContext& ctx){
        PcRaceCall k{};k.pc=0x449040u;k.argc=1;k.args[0]=v;eax=ctx.service(k);ran=true;});
    check(ok,"449040 runs inside the traffic service without a fault or latch");
    return eax;
}
}
int main(){
    auto c=std::make_unique<NativeRuntimeContext>();
    bool ran=false;
    check(c->event_function36.title_pause_flag_7d2614==0u,"7D2614 starts clear");
    check(freeze(*c,1u,ran)==1u&&ran,"449040(1) returns its argument");
    check(c->event_function36.title_pause_flag_7d2614==1u,"449040(1) sets the owner of 7D2614");
    check(!native_race_traffic(*c).latched,"the traffic runtime is not latched");
    check(freeze(*c,0u,ran)==0u&&ran,"449040(0) returns its argument");
    check(c->event_function36.title_pause_flag_7d2614==0u,"449040(0) clears 7D2614");
    check(native_race_traffic(*c).error.empty(),"no traffic error recorded");
    std::printf("photo freeze 7d2614: %u checks, %u failures\n",checks,failures);
    return failures?1:0;
}
