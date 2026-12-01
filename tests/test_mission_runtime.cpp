// Exercise the actual runtime service binding, including the projection which
// isolated mission-manager tests supply themselves.
#include "platform/native_runtime.hpp"
#include "platform/race_hud_runtime.hpp"
#include "platform/frontend_sprites.hpp"
#include "platform/pc_screen.hpp"
#include "enhancements/hud_widescreen.hpp"
#include <cmath>
#include <cstdio>
#include <memory>
#include <type_traits>
static_assert(!std::is_default_constructible_v<outrun::platform::MissionRaceServices>,"Projection must be bound by every caller");
using namespace outrun;
namespace {
unsigned checks{}, failures{};
void check(bool b,const char* s){++checks;if(!b){++failures;std::fprintf(stderr,"FAIL: %s\n",s);}}
void identity(driving::Bytes b){for(unsigned i=0;i<16;++i)b.putf(i*4,i%5==0?1.f:0.f);}
}
int main(){try{
 enhancements::set_hud_full_width(false);platform::g_pc_view_half_width=320.f;
 for(unsigned type:{2u,3u,6u})for(unsigned view:{0u,1u,2u,3u}){
  auto ctx=std::make_unique<platform::NativeRuntimeContext>();auto& c=*ctx;
  c.mode_state.current=16;c.game_mode.game_variant=5;c.start_mode.course_choice_655b59=0;
  auto& m=c.mission.manager;m.stage_836384=4;m.record_83637c=0;
  m.timer_836388=1000;m.v8363a0=type==6?0:1000;
  auto& racers=c.mission.racers;racers.v64e194=-1;racers.v64e190=0;racers.v80fb2c=2;
  racers.count_80fb04=1;racers.racers_80fb00.resize(0xa0);
  driving::Bytes(racers.racers_80fb00.data(),0xa0).put32(0x98,1000);
  platform::RaceAssetPack pack;pack.race_count=1;pack.bytes.resize(0x44);
  driving::Bytes record(pack.bytes.data(),pack.bytes.size());record.put32(0x20,type);
  record.putf(0x38,20.f);record.putf(0x3c,40.f);
  platform::MissionManagerServices services;services.races=&pack;services.variant_780258=5;
  auto& cs=c.event_function36.car_select;
  driving::Bytes car(cs.car_799d18.data(),cs.car_799d18.size()),camera(cs.camera_79fe10.data(),cs.camera_79fe10.size());
  identity(car.sub(0xb0,64));identity(camera.sub(0x140,64));camera.putf(0x178,-8.f);
  camera.putf(0xb0,320.f);camera.putf(0xb4,240.f);camera.put8(0x34a,view);
  auto& pool=c.event_function36.frontend_sprites;
  pool.bind_timing(0x2b,std::vector<platform::FrontendSpriteTiming>(128,{240,60}));
  check(platform::native_race_hud_mission_control(c,services),"runtime completes mission control with its own projection service");
  check(platform::native_race_hud(c).missing.empty(),"runtime records no missing mission service");
  auto& element=type==6?m.ui_8364f0:m.ui_8363b0;
  driving::Bytes resource(element.data(),element.size());const auto* sprite=pool.get(resource.u32(8));
  check(sprite&&sprite->allocated,"mission marker is actually created by the UI service");
  if(sprite){
   const float x=view<2?234.f:(0.345f-(type==6?0.f:0.7f))*320.f/(8.f-.07f);
   const float y=view<2?108.f:-1.29f*240.f/(8.f-.07f);
   if(std::fabs(sprite->matrix[12]-x)>=.002f||std::fabs(sprite->matrix[13]-y)>=.002f)std::fprintf(stderr,"projection type=%u view=%u actual=%.6f/%.6f expected=%.6f/%.6f\n",type,view,sprite->matrix[12],sprite->matrix[13],x,y);
   check(std::fabs(sprite->matrix[12]-x)<.002f&&std::fabs(sprite->matrix[13]-y)<.002f,"marker uses the current car and camera projection");
  }
  check(enhancements::hud_sides()==enhancements::HudSides::Off,"mission update leaves no HUD placement scope");
 }
 std::printf("Mission runtime binding: %u checks, %u failures\n",checks,failures);return failures?1:0;
}catch(const std::exception& e){std::fprintf(stderr,"mission runtime: %s\n",e.what());return 2;}}
