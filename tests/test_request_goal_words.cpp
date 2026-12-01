// 7F95AC / 7F95B0 are words of the C2C request manager block 7F9460 (+14C / +150). The race manager
// writes them (46C400 / 46C410: 4514E0 sets +150 = 1 when the next stage follows), 4FC490 reads +150
// at the stage change (1: the next stage resets the stage slot +170; else 4FDF20 keeps it) and clears
// it, 49xxxx ends on +7600 && +150 != 1. The native kept them only in course_runtime: the request
// block saw +150 = 0, took the 4FDF20 path with the slot -1 and wrote the stage record through the
// garbage index [+FC] (native-n8/n9: "unmapped 0xBDB11C", traffic latched at the stage change).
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
    auto& rt=c->game_mode.course_runtime;rt.goal_word_7f95b0=1u;rt.goal_word_7f95ac=0x2au;
    std::uint32_t b0=0,ac=0;
    bool ok=native_race_traffic_context_run(*c,[&](PcRaceContext& ctx){
        b0=ctx.m.u32(0x7f95b0u);ac=ctx.m.u32(0x7f95acu);
        ctx.m.put32(0x7f95b0u,0u);});                                  // 4FC490: +150 = 0 after the stage change
    check(ok,"the traffic run completes");
    check(b0==1u,"the request block reads 46C410's +150 = 1 (7F95B0)");
    check(ac==0x2au,"the request block reads 46C400's +14C (7F95AC)");
    check(rt.goal_word_7f95b0==0u,"the request code's write of +150 reaches the owner (7F95B0 = 0)");
    check(rt.goal_word_7f95ac==0x2au,"+14C kept");
    rt.goal_word_7f95b0=1u;
    ok=native_race_traffic_context_run(*c,[&](PcRaceContext& ctx){b0=ctx.m.u32(0x7f95b0u);});
    check(ok&&b0==1u,"a later setter value is seen by the next run");
    std::printf("request goal words: %u checks, %u failures\n",checks,failures);
    return failures?1:0;
}
