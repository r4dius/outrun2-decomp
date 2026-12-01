// A real parent prefix and real owner call. The observer stops only AFTER
// 44FCC0 has executed; uninterrupted advancement is a separate audit proof.
#include "platform/native_runtime.hpp"
#include "platform/race_end_runtime.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/bulk_fallback.hpp"
#include "system/exe_image.hpp"
#include "enhancements/tweaks.hpp"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
using namespace outrun::platform;
namespace {
unsigned checks;
void require(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
struct AfterRealOwner:std::exception{const char*what()const noexcept override{return "trace boundary after completed real AREA owner service";}};
void run(unsigned operation){
 auto c=std::make_unique<NativeRuntimeContext>();auto& area=native_race_area(*c);native_race_area_memory(*c,nullptr,true);const auto block=area.area.block;const auto slots=area.slots;
 unsigned gate=0,result=~0u;bool raw=false,records=false,inline_records=false;std::vector<unsigned> services;
 const bool ok=native_race_end_context_run(*c,[&](PcRaceContext& real){
  raw=real.m.mapped(0x7d34d0,0x180);records=real.m.mapped(0x80fb48,4);inline_records=real.m.mapped(0x83db70,4);
  PcRaceService observer=[&](const PcRaceCall& k){services.push_back(k.pc);const unsigned value=real.service(k);if(k.pc==0x44fcc0){++gate;result=value;if(operation==0)throw AfterRealOwner();}return value;};
  PcRaceCall k{};
  if(operation==2){k.pc=0x44fcc0;k.argc=1;k.args[0]=0;result=observer(k);}
  else{k.pc=operation==0?0x4b7d20:0x44fcc0;k.argc=operation==0?0:1;k.args[0]=0;(void)bulk_call(real.m,observer,k,&real.matrices,nullptr,&bulk_pure_callees());}
 });
 const auto& end=native_race_end(*c);
 if(operation==0){
  require(gate==1&&result==0,"real parent must reach and finish the actual AREA owner gate");
  require(!ok,"observer ends this prefix after the real owner body");
  const std::vector<unsigned> expected{0x44c2c0,0x49eed0,0x453300,0x455b20,0x401000,0x427aa0,0x44fcc0};
  require(services==expected,"only the explicitly justified parent/callee is rerouted");
 }else if(operation==1){require(!ok&&end.fault==0x7d34d4&&gate==0,"outside parent the direct bulk leaf remains unchanged");}
 else{require(ok&&gate==1&&result==0,"existing direct owner service remains valid");}
 require(!raw&&!records&&!inline_records,"no raw slots, records or inline storage mapped");
 require(area.area.block==block,"complete existing AREA byte owner preserved");
 for(unsigned i=0;i<slots.size();++i){const auto&a=slots[i];const auto&b=area.slots[i];require(a.pc.word0==b.pc.word0&&a.pc.state==b.pc.state&&a.pc.handle_14==b.pc.handle_14&&a.pc.dest_24==b.pc.dest_24&&a.pc.size_28==b.pc.size_28&&a.path==b.path&&a.mode==b.mode&&a.name==b.name&&a.read==b.read,"complete typed slot fields preserved");}
}
}
int main(int argc,char**argv){try{
 const char*path=argc>1?argv[1]:std::getenv("OR2_EXE");require(path&&*path,"owned executable required");std::ifstream f(path,std::ios::binary);std::vector<unsigned char> pe(std::istreambuf_iterator<char>(f),{}),image;std::string error;require(exe_image_map_pe(pe,image,&error)&&exe_image_verify(image,&error),"owned executable image");exe_image_install(std::move(image));
 for(unsigned t=0;t<unsigned(outrun::enhancements::Tweak::Count);++t)outrun::enhancements::set_tweak(outrun::enhancements::Tweak(t),false);outrun::enhancements::set_tweak_anisotropy(0);
 unsigned failures=0;for(unsigned i=0;i<3;++i)try{run(i);}catch(const std::exception&e){++failures;std::cerr<<"case "<<i<<": "<<e.what()<<'\n';}
 std::cout<<"END AREA owner route: "<<checks<<" checks; 3 cases; "<<failures<<" failures\n";return failures?1:0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
