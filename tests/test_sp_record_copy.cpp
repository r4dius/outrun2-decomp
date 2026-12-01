// Regression for real SP record copy and ending reset through the existing owner.
// Expected rows use own constructor SP records and immutable EXE constants.
#include "platform/native_runtime.hpp"
#include "platform/race_end_runtime.hpp"
#include "system/exe_image.hpp"
#include "system/fault_log.hpp"
#include "enhancements/tweaks.hpp"
#include <algorithm>
#include <cstdlib>
#include <chrono>
#include <cstring>
#include "platform/bulk_fallback.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>
using namespace outrun; using namespace outrun::platform;
namespace fs=std::filesystem;
unsigned checks;
void need(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
template<class T> void save(const fs::path& p,const T& bytes){std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());need(bool(f),"raw capture written");}
unsigned word(const unsigned char* p){return unsigned(p[0])|unsigned(p[1])<<8|unsigned(p[2])<<16|unsigned(p[3])<<24;}
int main(int argc,char**argv){try{
 const char* expect=std::getenv("OR2_END_RESET_EXPECT");need(!expect||std::string(expect)=="before"||std::string(expect)=="after","known expected contrast");const bool after_expected=!expect||std::string(expect)=="after";
 const char* exe=argc>1?argv[1]:std::getenv("OR2_EXE");const char* host=argc>2?argv[2]:std::getenv("OR2_HOST_TEST_OUTPUT");
 need(exe&&*exe&&host&&*host,"explicit executable and isolated host test output required");
 const fs::path out=fs::absolute(host)/("sp-record-copy-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 need(fs::create_directories(out/"isolated-user"),"fresh isolated output");
 fault_log_set_path((out/"faults.log").string());
 std::ifstream f(exe,std::ios::binary);std::vector<unsigned char> pe(std::istreambuf_iterator<char>(f),{}),image;std::string error;
 need(exe_image_map_pe(pe,image,&error)&&exe_image_verify(image,&error),"owned image verified");exe_image_install(std::move(image));
 for(unsigned i=0;i<unsigned(enhancements::Tweak::Count);++i)enhancements::set_tweak(enhancements::Tweak(i),false);enhancements::set_tweak_anisotropy(0);
 auto context=std::make_unique<NativeRuntimeContext>();auto& c=*context;
 c.event_function36.frontend_save_directory=(out/"isolated-user").string();
 auto& end=native_race_end(c);const auto book=end.state.bookkeeping;const auto table=end.state.sp_tables;const auto name=end.state.name_842288;
 need(std::any_of(book.begin(),book.end(),[](auto v){return v!=0;}),"actual453440 constructor produced nonempty book");
 need(std::any_of(table.begin(),table.begin()+160,[](auto v){return v!=0;}),"ten real SP records available");
 need(!end.fault&&end.bulk_event_calls.empty()&&end.bulk_event_faults.empty(),"fresh unfaulted real owner");
 save(out/"before-book.bin",book);save(out/"before-table.bin",table);save(out/"before-name.bin",name);
 std::array<unsigned char,4096> matrix{};driving::PcMatrixStack matrices{driving::Bytes(matrix.data(),matrix.size()),0,0,64};
 const bool handled=native_bulk_event_invoke(c,0x4b3e30u,0u,matrices);
 save(out/"after-book.bin",end.state.bookkeeping);save(out/"after-table.bin",end.state.sp_tables);save(out/"after-name.bin",end.state.name_842288);
 const auto fault=end.bulk_event_faults.find(0x4b3e30u);const unsigned at=fault==end.bulk_event_faults.end()?0:fault->second;
 std::ofstream metadata(out/"observed.json");metadata<<"{\"handled\":"<<(handled?"true":"false")<<",\"soft_fault\":"<<at<<",\"owner_fault\":"<<end.fault<<",\"callback_calls\":"<<end.bulk_event_calls[0x4b3e30u]<<",\"native_EFLAGS\":null,\"native_raw_EAX\":null}\n";need(bool(metadata),"observed metadata");
 need(handled&&at==(after_expected?0u:0x4f3810u)&&!end.fault,"baseline handles callback but stops exactly at missing4F3810 without owner latch");
 need(end.bulk_event_calls.at(0x4b3e30u)==1,"one actual callback attempt");
 need(end.state.bookkeeping==book&&end.state.sp_tables==table,"entire real book and SP tables preserved");
 auto expected=name;auto put=[&](unsigned a,unsigned v){for(unsigned i=0;i<4;++i)expected[a-PcRaceEndState::NameBase+i]=static_cast<unsigned char>(v>>(8*i));};
 for(unsigned a:{0x8426ecu,0x8427e4u})put(a,1);
 for(unsigned a:{0x8426f0u,0x842708u,0x84270cu,0x842720u,0x8427e0u,0x8427f0u,0x8427e8u,0x8427ecu})put(a,0);
 for(unsigned a:{0x842710u,0x842714u,0x842718u,0x84271cu,0x8427f4u})put(a,0xffffffffu);
 if(after_expected){
  auto byte=[&](unsigned a,unsigned v){expected[a-PcRaceEndState::NameBase]=static_cast<unsigned char>(v);};
  for(unsigned i=0;i<10;++i){
   const auto*record=table.data()+i*16;const unsigned r0=word(record),r4=word(record+4),r8=word(record+8);const unsigned base=0x8423c0u+i*0x48u;
   for(const auto& entry:std::array<std::pair<unsigned,unsigned>,9>{{{0,1},{4,i},{8,r0&0xffffffu},{12,r4},{16,r8&0xfffu},{32,(r0>>24)&15u},{60,~0u},{64,~0u},{68,1}}})put(base+entry.first,entry.second);
   bool zero=false;for(unsigned j=0;j<4;++j){zero=zero||record[12+j]==0;byte(base+20+j,zero?0:record[12+j]);}
   byte(base+24,0);byte(base+26,(r0>>28)&15);byte(base+27,(r8>>17)&1);byte(base+28,(r8>>18)&1);
  }
  put(0x8426f4,~0u);put(0x8426fc,~0u);put(0x8426f8,0);
  const bool read=native_race_end_context_run(c,[&](PcRaceContext& ctx){for(unsigned i=0;i<5;++i){unsigned base=0x8423c0u+i*0x48u;for(unsigned off:{0x24u,0x2cu})put(base+off,0);for(unsigned off:{0x28u,0x30u})put(base+off,ctx.m.u32(0x5c68f4u-i*4u));put(base+0x34u,ctx.m.u32(0x5c5210u+i*8u));put(base+0x38u,ctx.m.u32(0x5c5214u+i*8u));put(base+0x40u,~0u);}});
  need(read,"immutable PE constants read from real context");
 }
 need(end.state.name_842288==expected,"whole name block matches own-state prefix or full ending reset");
 const auto stopped=end.state.name_842288;
 need(native_bulk_event_invoke(c,0x4b3e30u,0u,matrices),"faulted callback reports handled on a second visit");
 need(end.bulk_event_calls.at(0x4b3e30u)==(after_expected?2u:1u)&&end.state.name_842288==stopped,"second visit skips the baseline fault or really reexecutes the repaired target");
 if(after_expected){
  for(unsigned preset=0;preset<4;++preset)for(unsigned count:{0u,4u})for(unsigned index:{0u,9u}){
   std::array<unsigned char,32> target{};target.fill(0xa7);unsigned returned=0;bool completed=false;
   const unsigned address=(preset==2u||preset==3u)?0x84fe80u+((preset-2u)*10u+index)*16u:0x84df40u+((count+preset*5u)*10u+index)*16u;
   std::array<unsigned char,16> expected_record{};std::copy_n(table.data()+address-PcRaceEndState::SpTablesBase,16,expected_record.begin());
   const bool ok=native_race_end_context_run(c,[&](PcRaceContext&ctx){constexpr unsigned output=0x0cf80200u;ctx.m.map(output,target.data(),target.size());PcRaceCall k{};k.pc=0x4f3810u;k.argc=4;k.args[0]=output+8;k.args[1]=preset;k.args[2]=count;k.args[3]=index;returned=ctx.service(k);completed=true;});
   need(ok&&completed&&returned==0x0cf80208u&&!end.fault,"full4F3810 ABI returns destination");need(std::equal(expected_record.begin(),expected_record.end(),target.begin()+8),"complete16byte destination equals independent own-table selection");for(unsigned j=0;j<32;++j)if(j<8||j>=24)need(target[j]==0xa7,"destination guards untouched");
  }
  need(end.state.bookkeeping==book&&end.state.sp_tables==table,"direct accessors preserve complete real source storage");
 }
 std::cout<<"SP record copy and ending reset: "<<checks<<" checks; soft_fault="<<std::hex<<at<<"; native owner regression\n";
 return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
