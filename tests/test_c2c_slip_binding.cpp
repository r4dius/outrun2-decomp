// Actual request-manager initialization must feed the player's SlipAngleCtrl.
// The arithmetic oracle supplies its own 800AAC; this tests the real owner.
#include "platform/native_runtime.hpp"
#include "platform/race_requests.hpp"
#include "platform/race_traffic_runtime.hpp"
#include <cstdio>
#include <memory>
#include <stdexcept>
using namespace outrun;
int main(){try{
 unsigned checks=0;auto owner=std::make_unique<platform::NativeRuntimeContext>();auto& c=*owner;
 auto check=[&](bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);};
 check(platform::race_player_car_slip_inputs(c).assist_gate==0,"offline assist gate");
 c.mode_state.current=16;c.game_mode.game_variant=5;c.start_mode.manager_state_7f94c0=1;
 bool rejected=false;try{(void)platform::race_player_car_slip_inputs(c);}catch(const std::logic_error&){rejected=true;}
 check(rejected,"active C2C without its owner must not silently invent low grip");
 std::array<std::uint8_t,4> retail_one{{0,0,0x80,0x3f}}; // original read-only 62806C
 auto reset=[&]{check(platform::native_race_traffic_context_run(c,[&](platform::PcRaceContext& ctx){
   ctx.m.map(0x62806c,retail_one.data(),retail_one.size());
   platform::PcRaceCall call;call.pc=0x481250;call.ecx=0x7f9460;call.argc=1;call.args[0]=1;
   std::uint32_t result{};check(platform::race_requests_native(ctx,call,result),"481250 must be handled");
  }),"real request-manager context failed");};
 reset();auto& traffic=platform::native_race_traffic(c);
 driving::Bytes manager(traffic.requests_7f9460.data(),traffic.requests_7f9460.size());
 check(manager.f32(0x764c)==1.0f,"481250 must initialize 800AAC to 1.0");
 auto input=platform::race_player_car_slip_inputs(c);
 check(input.assist_gate==1,"C2C gate must be active");
 std::printf("Owner 800AAC=%g; player assist=%g\n",manager.f32(0x764c),input.assist_state);
 check(input.assist_state==manager.f32(0x764c),"player reads a stale 800AAC copy instead of the request owner");
 for(float grip:{0.25f,0.5f,0.949f,0.95f,1.0f}){
  manager.putf(0x764c,grip);check(platform::race_player_car_slip_inputs(c).assist_state==grip,"live sliding request grip did not reach the player");
 }
 reset();check(platform::race_player_car_slip_inputs(c).assist_state==1.0f,"request reset did not restore player grip");
 c.start_mode.manager_state_7f94c0=0;
 check(platform::race_player_car_slip_inputs(c).assist_gate==0,"leaving C2C must disable its assist gate");
 std::printf("C2C live slip binding: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"C2C live slip binding: %s\n",e.what());return 1;}}
