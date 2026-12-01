// 429580 (the scaled frame sprite: the photo request's aim cursor, 507620) through the real race
// traffic service. Before the fix only 429530 / 4289E0 / 428AC0 were routed: 429580 threw
// TrafficUnported and latched the module (the C2C request HUD stopped at the first photo gate).
#include "platform/native_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include <cstdio>
#include <memory>
using namespace outrun::platform;
namespace {
unsigned checks{},failures{};
void check(bool ok,const char* text){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",text);}}
}
int main(){
    auto c=std::make_unique<NativeRuntimeContext>();
    std::uint32_t eax=0xdeadbeefu;bool ran=false;
    const bool ok=native_race_traffic_context_run(*c,[&](PcRaceContext& ctx){
        PcRaceCall k{};k.pc=0x429580u;k.argc=6;
        const std::uint32_t args[6]{0x460065u,0x42480000u,0xc1a00000u,9u,7u,0x3f800000u};   // 507620: cursor, x 50, y -20, layer 9, frame 7, scale 1
        for(unsigned i=0;i<6;++i)k.args[i]=args[i];
        eax=ctx.service(k);ran=true;});
    auto& t=native_race_traffic(*c);
    check(ok&&ran,"429580 runs inside the traffic service");
    check(!t.latched,"the traffic module is not latched");
    check(eax==0u,"429580 returns 0 like the other recorded sprites");
    check(t.object_draws.size()==1u,"one recorded sprite");
    if(!t.object_draws.empty()){
        const auto& d=t.object_draws[0];
        check(d.pc==0x429580u,"recorded as 429580");
        check(d.args[0]==0x460065u&&d.args[3]==9u&&d.args[4]==7u&&d.args[5]==0x3f800000u,"its six arguments are kept (token, x, y, layer, frame, scale)");
    }
    if(!t.error.empty())std::fprintf(stderr,"traffic error: %s\n",t.error.c_str());
    std::printf("photo hud 429580: %u checks, %u failures\n",checks,failures);
    return failures?1:0;
}
