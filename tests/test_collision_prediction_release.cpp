#include "platform/native_runtime.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/race_end_runtime.hpp"
#include "platform/bulk_fallback.hpp"
#include "system/exe_image.hpp"
#include "enhancements/tweaks.hpp"
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <iostream>
#include <memory>
using namespace outrun::platform;
namespace {
unsigned checks;
void require(bool v,const char*s){++checks;if(!v)throw std::runtime_error(s);}
bool equal(const outrun::driving::EasyLctPredictionState&a,const outrun::driving::EasyLctPredictionState&b){return a.recent==b.recent&&a.cursor==b.cursor&&a.easy==b.easy;}
void run(unsigned lane){
 auto c=std::make_unique<NativeRuntimeContext>();const unsigned producer=(lane+1)%4;native_race_area_teardown(*c,0x43de50,producer);
 const auto before=c->event_function36.car_select.race_prediction;for(unsigned i=0;i<15;++i)require(before.recent[i]==producer,"real AREA API prepares previous history");require(before.easy==producer&&before.cursor==0,"real producer cursor/easy");
 const auto generation=c->start_mode.scene_owner_course_world.generation();const auto area=c->race_area->area.block;const auto count=c->start_mode.scene_owner_collision_releases;
 const unsigned eax=native_scene_owner_service(*c,0x43db00,0xdeadbeef,{lane,0,0});const auto& value=c->event_function36.car_select.race_prediction;
 require(eax==lane&&!c->start_mode.scene_owner_fault,"actual owner binding returns full lane EAX");for(unsigned i=0;i<15;++i)require(value.recent[i]==lane,"43CC20 resets every defined recent word");require(value.recent[15]==before.recent[15],"16th host word outside original15 is preserved");require(value.cursor==0&&value.easy==lane,"actual cursor/easy reset");require(c->race_area->area.block==area,"whole AREA byte owner unchanged");require(c->start_mode.scene_owner_course_world.generation()==generation,"empty collision owner remains unchanged");for(unsigned k=0;k<4;++k)require(!c->start_mode.scene_owner_course_world.lane_loaded(k),"no loaded root fabricated");require(c->start_mode.scene_owner_collision_releases==count+1,"existing release diagnostic advances once");
 native_race_area_teardown(*c,0x43de50,producer);
 unsigned routed_return=~0u;bool raw_mapped=true;
 require(native_race_end_context_run(*c,[&](PcRaceContext& real){raw_mapped=real.m.mapped(0x780170,4);PcRaceCall k{};k.pc=0x43db00;k.argc=1;k.args[0]=lane;k.eax=0xdeadbeef;routed_return=real.service(k);}),"END reaches the actual collision owner");
 require(routed_return==lane&&!raw_mapped,"END returns full lane without raw root mapping");for(unsigned i=0;i<15;++i)require(value.recent[i]==lane,"END consumes the completed reset contract");require(value.cursor==0&&value.easy==lane&&value.recent[15]==before.recent[15],"END preserves exact prediction extent");
 const auto once=value;require(native_scene_owner_service(*c,0x43db00,0x80000000,{lane,0,0})==lane&&equal(once,value),"second valid empty release is idempotent");
}
void parent(){
 auto c=std::make_unique<NativeRuntimeContext>();native_race_area_teardown(*c,0x43de50,1);
 bool stopped=false,raw=false;unsigned result=~0u;std::vector<unsigned> calls;
 struct Boundary:std::exception{const char*what()const noexcept override{return "observer boundary after real collision owner";}};
 const bool ok=native_race_end_context_run(*c,[&](PcRaceContext& real){raw=real.m.mapped(0x780170,4);PcRaceService observer=[&](const PcRaceCall& k){calls.push_back(k.pc);unsigned value=real.service(k);if(k.pc==0x43db00){stopped=true;result=value;throw Boundary();}return value;};PcRaceCall k{};k.pc=0x4b7d20;(void)bulk_call(real.m,observer,k,&real.matrices,nullptr,&bulk_pure_callees());});
 require(stopped&&!ok&&result==0,"real parent finishes the real collision owner before observer stops");
 const std::vector<unsigned> expected{0x44c2c0,0x49eed0,0x453300,0x455b20,0x401000,0x427aa0,0x44fcc0,0x43db00};require(calls==expected,"only two intended owner callees are rerouted");require(!raw,"no raw root mapping added");const auto& p=c->event_function36.car_select.race_prediction;for(unsigned i=0;i<15;++i)require(p.recent[i]==0,"parent resets prior real nonzero history");require(p.easy==0&&p.cursor==0,"parent consumes full reset");
}
void outside(){auto c=std::make_unique<NativeRuntimeContext>();native_race_area_teardown(*c,0x43de50,1);const auto before=c->event_function36.car_select.race_prediction;unsigned observed=0;const bool ok=native_race_end_context_run(*c,[&](PcRaceContext& real){PcRaceService service=[&](const PcRaceCall& k){if(k.pc==0x43db00)++observed;return real.service(k);};PcRaceCall k{};k.pc=0x43db00;k.argc=1;k.args[0]=0;(void)bulk_call(real.m,service,k,&real.matrices,nullptr,&bulk_pure_callees());});require(!ok&&native_race_end(*c).fault==0x780170&&observed==0,"outside parent the raw bulk collision leaf remains unchanged");require(equal(before,c->event_function36.car_select.race_prediction),"outside rejection leaves actual history unchanged");}
void reject(bool badlane){auto c=std::make_unique<NativeRuntimeContext>();native_race_area_teardown(*c,0x43de50,1);const auto before=c->event_function36.car_select.race_prediction;const auto pc=badlane?0x43db00u:0x43db01u;const unsigned eax=native_scene_owner_service(*c,pc,0x12345678,{badlane?4u:0u,0,0});require(eax==0&&c->start_mode.scene_owner_fault==pc,"invalid lane or other PC remains rejected by existing owner");require(equal(before,c->event_function36.car_select.race_prediction),"rejection preserves entire player prediction");const bool ok=native_race_end_context_run(*c,[&](PcRaceContext& real){PcRaceCall k{};k.pc=pc;k.argc=1;k.args[0]=badlane?4u:0u;(void)real.service(k);});require(!ok&&native_race_end(*c).fault==pc,"END refuses invalid lane and other PC at the correct boundary");require(equal(before,c->event_function36.car_select.race_prediction),"END rejection preserves entire history");}
}
int main(int argc,char**argv){try{const char*path=argc>1?argv[1]:std::getenv("OR2_EXE");require(path&&*path,"owned EXE path required");std::ifstream f(path,std::ios::binary);std::vector<unsigned char> pe(std::istreambuf_iterator<char>(f),{}),image;std::string error;require(exe_image_map_pe(pe,image,&error)&&exe_image_verify(image,&error),"owned EXE image");exe_image_install(std::move(image));for(unsigned t=0;t<unsigned(outrun::enhancements::Tweak::Count);++t)outrun::enhancements::set_tweak(outrun::enhancements::Tweak(t),false);outrun::enhancements::set_tweak_anisotropy(0);unsigned failures=0;for(unsigned i=0;i<8;++i)try{if(i<4)run(i);else if(i<6)reject(i==4);else if(i==6)parent();else outside();}catch(const std::exception&e){++failures;std::cerr<<"case "<<i<<": "<<e.what()<<'\n';}std::cout<<"collision prediction release: "<<checks<<" checks; 8 cases; "<<failures<<" failures\n";return failures?1:0;}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
