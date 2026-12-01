// The services the C2C photo shot needs from the race traffic module (native-n5): 440A10 / 440A30
// (507950: the eight request effects suspended with the shutter, resumed after the freeze) and 42A030
// (507620: the flash sprite 0x3000A's texture for the 507450 quad). Before the fix 440A10 threw
// "traffic service not ported" (the shot latched the traffic module before 449040 / the 449220 pass)
// and 42A030 fell to a translated read of the unmapped 956D88 bank table.
#include "platform/native_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include "platform/sprite_2d_runtime.hpp"
#include <cstdio>
#include <memory>
using namespace outrun::platform;
namespace {
unsigned checks{},failures{};
void check(bool ok,const char* text){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",text);}}
std::uint32_t call(NativeRuntimeContext& c,std::uint32_t pc,std::uint32_t a0,std::uint32_t a1,bool& ok){
    std::uint32_t eax=0xdeadbeefu;
    ok=native_race_traffic_context_run(c,[&](PcRaceContext& ctx){PcRaceCall k{};k.pc=pc;k.argc=2;k.args[0]=a0;k.args[1]=a1;eax=ctx.service(k);});
    return eax;
}
}
int main(){
    {   // 440A10 / 440A30 on the shared event state (the 507950 effect ids, e.g. 0x18D x1, 0x20 x 0xFA)
        auto c=std::make_unique<NativeRuntimeContext>();bool ok=false;
        auto& s=c->event_state.slots;
        for(std::uint32_t id:{0x18du,0x20u,0x21u,0x119u})s[id].flags=0x03u;
        (void)call(*c,0x440a10u,0x20u,0xfau,ok);check(ok,"440A10 runs in the traffic service");
        std::uint8_t expect[4];
        {auto ref=std::make_unique<NativeRuntimeContext>();for(std::uint32_t id:{0x18du,0x20u,0x21u,0x119u})ref->event_state.slots[id].flags=0x03u;
         outrun::driving::event_suspend_440a10(ref->event_state,0x20u,0xfau);
         unsigned i=0;for(std::uint32_t id:{0x18du,0x20u,0x21u,0x119u})expect[i++]=ref->event_state.slots[id].flags;}
        unsigned i=0;bool same=true;for(std::uint32_t id:{0x18du,0x20u,0x21u,0x119u})same&=s[id].flags==expect[i++];
        check(same,"440A10 leaves the event flags as event_suspend_440a10 does");
        check(s[0x20].flags!=0x03u&&s[0x18d].flags==0x03u,"only the slots 0x20 .. 0x119 change");
        (void)call(*c,0x440a30u,0x20u,0xfau,ok);check(ok,"440A30 runs in the traffic service");
        check(s[0x20].flags==0x03u&&s[0x119].flags==0x03u,"440A30 resumes them");
        check(!native_race_traffic(*c).latched,"no latch");
        if(!native_race_traffic(*c).error.empty())std::fprintf(stderr,"traffic error: %s\n",native_race_traffic(*c).error.c_str());
    }
    {   // 42A030(token): [956D88 + bank * 0x2C] loaded (2): its texture [+8][index], else 0
        auto c=std::make_unique<NativeRuntimeContext>();bool ok=false;
        auto& b=native_sprite2d(*c).state.banks[3];b.state=2u;b.textures={0x1111u,0x2222u,0x3333u};
        check(call(*c,0x42a030u,0x30001u,0u,ok)==0x2222u&&ok,"42A030(0x30001) = the bank 3 texture 1");
        b.state=1u;
        check(call(*c,0x42a030u,0x30001u,0u,ok)==0u&&ok,"a bank not loaded gives 0");
        check(call(*c,0x42a030u,0x4b0000u,0u,ok)==0u&&ok,"a bank past 0x4A gives 0");
        check(!native_race_traffic(*c).latched,"no latch");
        if(!native_race_traffic(*c).error.empty())std::fprintf(stderr,"traffic error: %s\n",native_race_traffic(*c).error.c_str());
    }
    std::printf("photo shot services: %u checks, %u failures\n",checks,failures);
    return failures?1:0;
}
