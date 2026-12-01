#include "support/record_reset_fixture.hpp"
#include "system/exe_image.hpp"
#include <cstdlib>
#include <iostream>
#include <iterator>
using namespace record_reset_fixture;
namespace {
unsigned checks;
void require(bool b,const char*why){++checks;if(!b)throw std::runtime_error(why);}
void run(const char*retail,const fs::path&out,unsigned operation){
 Fixture f(retail,out,"views-"+std::to_string(operation));auto&c=*f.context;auto&g=f.owner();const NativeGhostRuntime before=g;auto expected=operation<2?expected_block(g,operation==0?1:0,c.start_mode.course_preset):before.records.block;bool restored=false,caught=false;unsigned result=~0u;f.capture("before");
 const bool ok=native_race_end_context_run(c,[&](PcRaceContext&real){
  PcRaceMemory partial;
  for(const auto&r:real.m.regions()){
   if(operation==1&&r.base<=0x78024c&&std::uint64_t(r.base)+r.size>0x78024c)continue;
   if(r.writable)partial.map(r.base,r.data,r.size);else partial.map_const(r.base,r.data,r.size);
  }
  g.records.map(partial);const Views views(partial);views.save(f.output/"views-before.txt");
  PcRaceContext local{partial,real.matrices,real.service,nullptr};PcRaceCall k{};k.pc=operation==2?0x47f260u:0x47f1e0u;k.argc=operation==3?0u:operation==2?4u:1u;k.args[0]=operation==0?1u:operation==2?8u:0u;k.args[1]=4u;k.eax=0xdeadbeef;
  if(operation==1)require(!partial.mapped(0x78024c,1),"real required preset view deliberately absent in invalid-context control");
  try{result=records_owner_reset_47f1e0(g,local,k);}catch(const PcRaceUnmapped&e){require(operation==1&&e.address==0x78024c,"actual leaf throws at missing preset");caught=true;}catch(const std::invalid_argument&){require(operation==2||operation==3,"only other PC or missing argument rejected here");caught=true;}
  restored=views.equal(partial);Views(partial).save(f.output/"views-after.txt");std::cout<<"operation="<<operation<<" regions="<<views.regions.size()<<" visible_edges="<<views.points.size()<<" restored="<<restored<<" caught="<<caught<<'\n';
 });
 require(ok&&restored,"all caller view orders/pointers/permissions restored on success and exception");require(rest_equal(g,before),"entire remaining owner including tail/heap/save/pointers unchanged");
 if(operation==0){require(!caught&&result==0,"single real helper body returns full EAX0");require(g.records.block==expected,"success entire block model");}
 else if(operation==1){require(caught&&c.start_mode.course_preset==0,"actual exception after partial reset; no fields forced");require(g.records.block==expected,"view cleanup does not roll back original partial byte writes");}
 else{require(caught&&g.records.block==before.records.block,"PC/argument rejection precedes mapping and writes");}
 f.capture("after");write(f.output/"expected-block.bin",expected.data(),expected.size());
}
}
int main(int argc,char**argv){try{if(argc>4)throw std::runtime_error("EXE retail output");const char*executable=argc>1?argv[1]:std::getenv("OR2_EXE");const char*retail=argc>2?argv[2]:std::getenv("OR2_GAME_DIR");const char*host_output=argc>3?argv[3]:std::getenv("OR2_HOST_TEST_OUTPUT");if(!executable||!*executable||!retail||!*retail||!host_output||!*host_output)throw std::runtime_error("provide EXE/game/output arguments or OR2_EXE/OR2_GAME_DIR/OR2_HOST_TEST_OUTPUT");const fs::path output=fs::absolute(host_output)/"record-reset-views";std::ifstream f(executable,std::ios::binary);std::vector<unsigned char>pe(std::istreambuf_iterator<char>(f),{}),image;std::string error;require(exe_image_map_pe(pe,image,&error)&&exe_image_verify(image,&error),"owned EXE");exe_image_install(std::move(image));unsigned failures=0;for(unsigned i=0;i<4;++i)try{run(retail,output,i);}catch(const std::exception&e){++failures;std::cerr<<"case "<<i<<": "<<e.what()<<'\n';}std::cout<<"record reset views: "<<checks<<" checks; 4 cases; "<<failures<<" failures\n";return failures?1:0;}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
