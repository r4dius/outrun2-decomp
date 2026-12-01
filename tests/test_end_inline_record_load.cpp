#include "system/runtime_attribution.hpp"
// Native owner-routing regression. Expected payloads are independent reads of
// actual retail files; no record bytes or internal return values are injected.
// The 49F510 body and every internal callback are the real product functions.
#include "support/record_reset_fixture.hpp"
#include "platform/bulk_fallback.hpp"
#include "platform/vehicle_creation_queue.hpp"
#include "system/exe_image.hpp"
#include "enhancements/tweaks.hpp"
#include <cstdlib>
#include <cstdio>
#include <iostream>
#include <iterator>
#include <sstream>
using namespace record_reset_fixture;
namespace {
unsigned checks;
void need(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
unsigned u32(const unsigned char*p){return unsigned(p[0])|(unsigned(p[1])<<8)|(unsigned(p[2])<<16)|(unsigned(p[3])<<24);}
using Record=std::array<unsigned char,PcRecordBytes>;
Record expected_file(Fixture&f,unsigned half){
 char name[96];std::snprintf(name,sizeof name,"\\Media\\gc_default_cvt_nml_00_%u.rec",half);
 std::string error;const auto*raw=retail_asset_guest_path(f.retail,name,false,&error);
 need(raw&&raw->size()<=PcRecordBytes,"independent physical retail input fits the zeroed FD4 record");
 Record b{};std::copy(raw->begin(),raw->end(),b.begin());
 need(u32(b.data())==0x544f4851u,"retail input is a QHOT record");
 const unsigned saved=unsigned(b[0x26])|(unsigned(b[0x27])<<8);unsigned crc=0xffffu;
 for(unsigned i=0;i<b.size();++i){const unsigned v=(i==0x26||i==0x27)?0xffu:b[i];crc^=v<<8;for(unsigned bit=0;bit<8;++bit)crc=((crc<<1)^((crc&0x8000u)?0x1021u:0u))&0xffffu;}
 need(crc==saved,"independent bitwise CRC over complete retail payload");return b;
}
void preserve_rest(const NativeGhostRuntime&g,const NativeGhostRuntime&before,unsigned loads){
 need(g.heap==before.heap&&g.save_object==before.save_object,"all real heap tables and save object preserved");
 need(g.state.block==before.state.block&&g.state.table==before.state.table&&g.state.words==before.state.words&&g.state.queue==before.state.queue&&g.state.bytes_64bfec==before.state.bytes_64bfec,"complete ghost/save owner memory preserved");
 need(g.next_block==before.next_block&&g.save_directory==before.save_directory&&g.files==before.files&&g.fault==before.fault&&g.error==before.error,"owner allocation, handle lifetime and fault state preserved");
 auto a=metadata(g),b=metadata(before);need(a.size()==b.size(),"metadata schema");for(unsigned i=0;i<a.size();++i)need(a[i]==b[i]+(i==7?loads:0u),"only file_loads counter may increase");
 need(g.alpha_842038==before.alpha_842038&&g.record_queue_841ff0==before.record_queue_841ff0,"whole draw/record queue bytes preserved");
 need(g.draw_list.empty()&&before.draw_list.empty()&&regions_equal(g.display_memory.regions(),before.display_memory.regions())&&g.display_words.variant==before.display_words.variant&&g.display_words.mode==before.display_words.mode&&g.display_words.player_ptr==before.display_words.player_ptr&&g.display_words.net==before.display_words.net&&g.display_words.flags==before.display_words.flags&&g.display_error==before.display_error,"display owner and views preserved");
}
void capture(Fixture&f,const char*tag){f.capture(tag);const auto&b=f.owner().records.inline_records;write(f.output/(std::string(tag)+"-inline.bin"),b.data(),b.size());std::ofstream o(f.output/(std::string(tag)+"-metadata.txt"));for(auto v:metadata(f.owner()))o<<v<<' ';o<<'\n';if(!o)throw std::runtime_error("metadata capture");}
void parent(const char*retail,const fs::path&out,bool before_expected,bool filter_only,bool bridge_only,unsigned repeat){
 Fixture f(retail,out,"49f510-"+std::to_string(repeat));auto&c=*f.context;auto&g=f.owner();const auto identity=c.race_ghosts;
 need(vehicle_creation_reset_49fa60(c.vehicle_creation),"real empty queue reset");
 for(unsigned i=0;i<9;++i)need(vehicle_creation_append_49fa80(c.vehicle_creation,8+i,i,0,1,0x4081),"real queue append produces declared stale requests");
 need(vehicle_creation_reset_49fa60(c.vehicle_creation)&&u32(c.vehicle_creation.object.data()+0x80)==16,"real reset preserves old request8 while count returns zero");
 auto&end=native_race_end(c);need(end.state.boot_83dae0[9]==0&&end.state.arcade_842820[0x30]==0&&c.start_mode.course_preset==0,"natural default owner state, no selection fields forced");
 const auto a=expected_file(f,0),b=expected_file(f,1);need(a!=b,"real independent complete records discriminate half selection");const Record&chosen=std::int32_t(u32(a.data()+4))>std::int32_t(u32(b.data()+4))?b:a;
 const auto pictures=end.picture_file;const std::array<unsigned,4>picture_meta{end.picture_target,end.picture_w,end.picture_h,end.pictures_loaded};
 for(unsigned n=0;n<1;++n){
  const NativeGhostRuntime prior=g;const auto tail=prior.records.tail;const auto queue=c.vehicle_creation.object;
  constexpr unsigned Output=0x0cf80200u;std::array<unsigned char,32>output{};output.fill(0xa7);std::vector<PcRaceCall>trace;unsigned result=~0u,returned_loads=0;bool completed=false;capture(f,("before-"+std::to_string(n)).c_str());
  const bool ok=native_race_end_context_run(c,[&](PcRaceContext&real){real.m.map(Output,output.data(),output.size());
   if(!before_expected&&!filter_only&&!bridge_only)need(real.m.at(0x841b40u,4,true)==c.vehicle_creation.object.data()+0x80u,"projection aliases exactly the existing queue storage");
   PcRaceService observe=[&](const PcRaceCall&k){trace.push_back(k);const auto value=real.service(k);if(k.pc==0x480bc0u)++returned_loads;return value;};
   PcRaceCall k{};k.pc=0x49f510u;k.argc=3;k.args[0]=8;k.args[1]=Output+8;k.args[2]=Output+9;k.ecx=Output+8;
   result=repeat?bulk_call(real.m,observe,k,&real.matrices,nullptr,&bulk_pure_callees()):real.service(k);completed=true;
  });
  capture(f,("after-"+std::to_string(n)).c_str());
  std::ofstream log(f.output/("calls-"+std::to_string(n)+".txt"));for(const auto&k:trace){log<<std::hex<<k.pc<<" argc "<<k.argc<<" ecx "<<k.ecx<<" eax "<<k.eax;for(unsigned i=0;i<k.argc;++i)log<<' '<<k.args[i];log<<'\n';}need(bool(log),"raw call arguments retained");
  need(c.race_ghosts==identity,"public context preserves the actual existing owner");
  need(end.picture_file==pictures&&std::array<unsigned,4>{end.picture_target,end.picture_w,end.picture_h,end.pictures_loaded}==picture_meta,"Records never routed to END picture services");
  for(unsigned i=0;i<output.size();++i)if(i!=8&&i!=9)need(output[i]==0xa7,"output sentinels preserved");
  std::vector<PcRaceCall>loads;for(const auto&k:trace)if(k.pc==0x480bc0u)loads.push_back(k);
  if(before_expected||filter_only){
   const auto at=end.routed.find(0x480bc0u);const unsigned dispatched=at==end.routed.end()?0:at->second;
   need(!ok&&!completed&&end.fault==(before_expected?0x80fb48u:0x480bc0u),"exact public boundary before reset routing / after reset-only routing");
   need(dispatched==(before_expected?0u:1u),"baseline reaches no480BC0; filter-only reaches first real dispatch");
   need(output[8]==0xa7&&output[9]==0xa7&&g.records.inline_records==prior.records.inline_records,"early boundary manufactures no payload or outputs");
   const auto block_model=before_expected?prior.records.block:expected_block(prior,0,c.start_mode.course_preset);
   need(g.records.block==block_model&&g.records.tail==tail,"actual baseline leaves whole Records owner unchanged; filter-only performs real owner reset");
   need(c.vehicle_creation.object==queue,"early boundaries precede either queue store");preserve_rest(g,prior,0);break;
  }
  if(bridge_only)need(!ok&&!completed&&end.fault==0x841b40u,"bridge-only variant reaches natural next unmapped owner field841B40");else need(ok&&completed&&!end.fault,"final candidate completes real49F510 through existing owners");need(end.routed.at(0x480bc0u)==8,"all eight real480BC0 public dispatches occur");if(repeat)need(loads.size()==8&&returned_loads==8,"transparent observer sees every480BC0 return");
  for(unsigned i=0;i<loads.size();++i){const auto&k=loads[i];need(k.argc==5&&k.args[0]==(i?0x83eb44u:0x83db70u)&&k.args[1]==0,"exact destination, argc and real default index");const unsigned pq=i<2?0x11u:(i<4?0x10u:(i<6?0x01u:0u));need(k.args[2]==(pq>>4)&&k.args[3]==(pq&1u),"all original level/kind words");need(k.args[4]==(i<2?i:((Output+8)&~0xffu)|(i&1u)),"raw half word retains caller ECX upper bits");}
  need(std::equal(chosen.begin(),chosen.end(),g.records.inline_records.begin())&&std::equal(b.begin(),b.end(),g.records.inline_records.begin()+PcRecordBytes),"entire A and final B payload match independent retail/strict-time selection model");
  need(std::equal(prior.records.inline_records.begin()+2*PcRecordBytes,prior.records.inline_records.end(),g.records.inline_records.begin()+2*PcRecordBytes),"unrequested inline slots2/3 preserved");
  if(bridge_only)need(output[8]==0xa7&&output[9]==0xa7&&result==~0u,"bridge-only gear/mt/return remain unpublished at next boundary");
  else need(output[8]==chosen[0x28]&&output[9]==chosen[0x31]&&result==(((Output+8)&~0xffu)|chosen[0x31]),"gear, transmission and public49F510 fullEAX exact");
  auto block=expected_block(prior,0,c.start_mode.course_preset);block[0x80fb44-PcRecordState::BlockBase]=1;block[0x80fb45-PcRecordState::BlockBase]=0;block[0x810450-PcRecordState::BlockBase]=0;
  need(g.records.block==block,"complete decoder block matches independent reset plus final request writes");
  auto expected_tail=tail;expected_tail[0]=1;for(unsigned i=4;i<8;++i)expected_tail[i]=0;expected_tail[8]=0;
  need(g.records.tail==expected_tail,"complete tail includes final request only; heap pointers preserved");
  auto queue_model=queue;for(unsigned i=0;i<4;++i){queue_model[0x4d0+i]=0;if(!bridge_only)queue_model[0x80+i]=0;}
  need(c.vehicle_creation.object==queue_model&&!c.vehicle_creation.fault,"whole1248byte real queue matches exact two-store model; intermediate variant only first store");
  preserve_rest(g,prior,8);
 }
}
void rejected(const char*retail,const fs::path&out,unsigned which){
 Fixture f(retail,out,"reject-"+std::to_string(which),which!=0);auto&c=*f.context;auto owner=c.race_ghosts;
 if(which==1){std::array<unsigned char,64>b{};outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(b.data(),b.size())};need(native_ghost_car_invoke(c,0x4ad080u,matrices)&&owner->fault==0x4ad080u,"real invalid-event callback provides latched fault");}
 const auto previous=owner?std::make_unique<NativeGhostRuntime>(*owner):nullptr;bool completed=false;
 const bool ok=native_race_end_context_run(c,[&](PcRaceContext&real){const Views views(real.m);PcRaceCall k{};k.pc=which==4?0x480bc1u:0x480bc0u;k.argc=which==3?4:5;k.args[0]=which==2?0x83fb18u:0x83db70u;try{(void)real.service(k);}catch(...){need(views.equal(real.m),"rejected bridge preserves all caller views");throw;}completed=true;});
 need(!ok&&!completed&&native_race_end(c).fault==(which==4?0x480bc1u:0x480bc0u),"absent/fault/slot/argc/otherPC rejected at entry");need(c.race_ghosts==owner,"rejection creates or replaces no owner");if(owner){need(owner->records.block==previous->records.block&&owner->records.tail==previous->records.tail&&owner->records.inline_records==previous->records.inline_records,"rejection preserves complete record owner memory");preserve_rest(*owner,*previous,0);}
}
}
int main(int argc,char**argv){try{
    outrun::platform::runtime_attribution_set(true);
 const char*exe=argc>1?argv[1]:std::getenv("OR2_EXE"),*retail=argc>2?argv[2]:std::getenv("OR2_GAME_DIR"),*host=argc>3?argv[3]:std::getenv("OR2_HOST_TEST_OUTPUT");need(exe&&*exe&&retail&&*retail&&host&&*host,"EXE, retail and isolated output arguments or environment required");
 const char*expect=std::getenv("OR2_END_RECORD_BRIDGE_EXPECT");const bool before=expect&&std::string(expect)=="before",filter_only=expect&&std::string(expect)=="filter-only",bridge_only=expect&&std::string(expect)=="bridge-only";
 std::ifstream f(exe,std::ios::binary);std::vector<unsigned char>pe(std::istreambuf_iterator<char>(f),{}),image;std::string error;need(exe_image_map_pe(pe,image,&error)&&exe_image_verify(image,&error),"owned executable image");exe_image_install(std::move(image));
 for(unsigned i=0;i<unsigned(outrun::enhancements::Tweak::Count);++i)outrun::enhancements::set_tweak(outrun::enhancements::Tweak(i),false);outrun::enhancements::set_tweak_anisotropy(0);
 const auto output=fs::absolute(host)/"end-inline-record-load";parent(retail,output,before,filter_only,bridge_only,0);if(!before)parent(retail,output,false,filter_only,bridge_only,1);for(unsigned i=0;i<5;++i)rejected(retail,output,i);
 std::cout<<"END inline record bridge: "<<checks<<" checks; expected="<<(before?"before":(filter_only?"filter-only":(bridge_only?"bridge-only":"after")))<<'\n';return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
