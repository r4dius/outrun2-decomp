// Process-global LCG state must exist before optional rival-racer setup.
#include "platform/native_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include "platform/race_manager_runtime.hpp"
#include <cstdio>
#include <memory>
#include <stdexcept>
using namespace outrun;
int main(){try{
 unsigned checks=0;auto check=[&](bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);};
 // The three original .data words at6A4E2C are A5DE. C2C requests can
 // create traffic without ever calling47CF40, which normally reseeds word0.
 for(unsigned variant:{0u,1u,2u,3u,4u,5u,6u}){
  auto owner=std::make_unique<platform::NativeRuntimeContext>();auto& c=*owner;c.game_mode.game_variant=variant;
  check(c.mission.racers.seed_6a4e2c==0xa5deu,"fresh canonical LCG seed differs from original .data");
  check(platform::native_race_traffic_context_run(c,[&](platform::PcRaceContext& context){
   for(unsigned k=0;k<3;k++)check(context.m.u32(0x6a4e2cu+4*k)==0xa5deu,"first traffic binding overwrites an original global LCG seed");
   context.m.put32(0x6a4e2cu,0u);context.m.put32(0x6a4e30u,0x1234u);context.m.put32(0x6a4e34u,0xabcdu);
  }),"initial traffic binding failed");
  check(c.mission.racers.seed_6a4e2c==0u,"an explicit zero seed is valid mutable state");
  check(platform::native_race_traffic_context_run(c,[&](platform::PcRaceContext& context){
   check(context.m.u32(0x6a4e2cu)==0u,"binding silently reseeded a valid zero");
   check(context.m.u32(0x6a4e30u)==0x1234u&&context.m.u32(0x6a4e34u)==0xabcdu,"independent LCG words did not persist");
   context.m.put32(0x6a4e2cu,0xbeefu);
  }),"second traffic binding failed");
  check(c.mission.racers.seed_6a4e2c==0xbeefu,"first mapped seed did not return to its canonical owner");
  platform::native_race_racers_destroy_47d970(c);c.game_mode.game_variant=1;
  check(platform::native_race_traffic_context_run(c,[&](platform::PcRaceContext& context){
   check(context.m.u32(0x6a4e2cu)==0xbeefu&&context.m.u32(0x6a4e30u)==0x1234u&&context.m.u32(0x6a4e34u)==0xabcdu,"cleanup or mode change reset unrelated process-global seeds");
  }),"post-cleanup traffic binding failed");
 }
 std::printf("Shared race random globals: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Shared race random globals: %s\n",e.what());return 1;}}
