// Actual emitted x86 fake method + extracted native/decoder methods, not a game.
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <sys/mman.h>
#include <sys/personality.h>
extern "C" {
struct Call {std::uint32_t entry,sp,eax,ecx,edx,ebx,esi,edi,ebp,xmm0,out_eax,out_xmm0,out_st0,out_sp,st0,mxcsr,x87_cw,out_ecx;std::uint8_t out_st0_raw[12];};
Call guest_call{};void run_original32();
}
static_assert(sizeof(Call)==84);
static void* map_at(std::uint32_t at,std::size_t n,int prot){
 auto* p=mmap(reinterpret_cast<void*>(std::uintptr_t(at)),n,prot,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
 if(p==MAP_FAILED)throw std::runtime_error("fixture mmap failed "+std::to_string(errno));return p;
}
static void r060_raw_write(std::uint32_t at,const void* data,std::size_t n){std::memcpy(reinterpret_cast<void*>(std::uintptr_t(at)),data,n);}
#include "fake_d3d9.inc"
struct DrawInterface {virtual void draw_primitive_up(std::uint32_t,std::uint32_t,const void*,std::uint32_t)=0;};
struct NativeRecorder:DrawInterface {
 std::vector<std::vector<std::uint32_t>> calls;
 void log(std::vector<std::uint32_t> c){calls.push_back(std::move(c));}
#include "native_method.inc"
};
static std::vector<std::vector<std::uint32_t>> decoded(){
 std::vector<std::vector<std::uint32_t>> out;const auto* df=fake_d3d9::data_log();unsigned data=0;
 auto datum=[&](unsigned n,std::vector<std::uint32_t>& c){for(unsigned k=0;k<n;++k){unsigned x;std::memcpy(&x,df+data+k,4);c.push_back(x);}data+=n;};
 for(unsigned i=0;i<fake_d3d9::log_count();++i){const auto* r=fake_d3d9::log_record(i);const auto* a=r+2;switch(r[0]){
#include "guest_case.inc"
 default:throw std::runtime_error("unexpected fixture call");}}
 return out;
}
static void require(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
static constexpr unsigned Stack=0x3101f000u,Input=0x38000000u;
static unsigned& w(unsigned at){return *reinterpret_cast<unsigned*>(std::uintptr_t(at));}
static void invoke(unsigned type,unsigned count,unsigned stride,unsigned ptr=Input){
 const unsigned args[]{fake_d3d9::Device,type,count,ptr,stride};std::memcpy(reinterpret_cast<void*>(Stack),args,20);
 guest_call={};guest_call.entry=w(fake_d3d9::DeviceVt+83*4);guest_call.sp=Stack;guest_call.mxcsr=0x1f80;guest_call.x87_cw=0x007f;
 run_original32();require(guest_call.out_sp==Stack+20,"stdcall stack imbalance");
}
static bool rejected(){if(guest_call.out_eax)return true;try{(void)fake_d3d9::log_count();return false;}catch(const std::exception&){return true;}}
int main(int argc,char** argv){try{
 require(argc==2,"case required");const std::string mode=argv[1];
 const auto layout=::personality(0xffffffffu);
 require(layout!=-1&&(layout&ADDR_NO_RANDOMIZE),"fixed-address fixture requires per-process non-randomized layout");
 std::printf("fixed-address layout verified\n");
 map_at(0x596000,4096,PROT_READ|PROT_WRITE);map_at(0x89b000,4096,PROT_READ|PROT_WRITE);
 map_at(0x31001000,0x20000,PROT_READ|PROT_WRITE);map_at(Input,8192,PROT_READ|PROT_WRITE);
 require(mprotect(reinterpret_cast<void*>(Input+4096),4096,PROT_NONE)==0,"guard page");fake_d3d9::install();
 for(unsigned i=0;i<4096;++i)*reinterpret_cast<unsigned char*>(Input+i)=static_cast<unsigned char>(i*17+3);
 if(mode=="tail"){
  fake_d3d9::reset_log();invoke(4,4,12);NativeRecorder good;good.draw_primitive_up(4,4,reinterpret_cast<void*>(Input),12);
  auto raw=decoded();require(raw==good.calls,"positive complete draw mismatch");
  *reinterpret_cast<unsigned char*>(Input+143)^=1;NativeRecorder bad;bad.draw_primitive_up(4,4,reinterpret_cast<void*>(Input),12);
  const auto bytes=w(fake_d3d9::DataPtr)-fake_d3d9::Data;const bool detected=raw!=bad.calls;
  std::printf("actual_bytes=%u required_bytes=144 last_triangle_mutation_detected=%u\n",bytes,unsigned(detected));
  require(detected,"last-triangle mutation falsely passed");require(bytes==144,"not every triangle vertex captured");
 }else if(mode=="types"){
  const unsigned expected[]{0,48,96,60,144,72,72};
  for(unsigned type=1;type<=6;++type){fake_d3d9::reset_log();invoke(type,4,12);const auto bytes=w(fake_d3d9::DataPtr)-fake_d3d9::Data;
   std::printf("type=%u actual=%u required=%u\n",type,bytes,expected[type]);require(!rejected()&&bytes==expected[type],"wrong topology payload");
   NativeRecorder native;native.draw_primitive_up(type,4,reinterpret_cast<void*>(Input),12);require(decoded()==native.calls,"independent x86/native/decoder mismatch");}
 }else if(mode=="guard"){
  fake_d3d9::reset_log();invoke(1,1,12,Input+4096-12);require(!rejected()&&w(fake_d3d9::DataPtr)-fake_d3d9::Data==12,"point-list guard read");
 }else if(mode=="zero"){
  for(unsigned type=1;type<=6;++type){fake_d3d9::reset_log();invoke(type,0,12,0);require(!rejected()&&w(fake_d3d9::DataPtr)==fake_d3d9::Data,"empty primitive read vertex data");}
 }else if(mode=="invalid"){
  for(unsigned type:{0u,7u,0xffffffffu}){fake_d3d9::reset_log();invoke(type,4,12);require(rejected(),"invalid topology accepted");}
 }else if(mode=="overflow"){
  fake_d3d9::reset_log();invoke(5,0xfffffffeu,4);require(rejected(),"wrapped primitive count accepted");
 }else if(mode=="stride"){
  fake_d3d9::reset_log();invoke(4,4,0);require(rejected(),"zero vertex stride accepted");
 }else if(mode=="product"){
  fake_d3d9::reset_log();invoke(1,2,0x80000000u);require(rejected(),"wrapped payload product accepted");
 }else if(mode=="capacity"){
  fake_d3d9::reset_log();w(fake_d3d9::DataPtr)=fake_d3d9::DataEnd-4;invoke(4,4,12);require(rejected(),"truncated-capacity draw accepted");
 }else if(mode=="logcap"){
  fake_d3d9::reset_log();w(fake_d3d9::Log)=fake_d3d9::LogCapacity;invoke(4,4,12);require(rejected(),"full call log silently omitted a draw");
 }else if(mode=="pointer"){
  fake_d3d9::reset_log();w(fake_d3d9::DataPtr)=fake_d3d9::Data-16;invoke(4,4,12);require(rejected(),"invalid data-log pointer accepted");
 }else if(mode=="odd"){
  fake_d3d9::reset_log();invoke(4,1,13);require(!rejected()&&w(fake_d3d9::DataPtr)-fake_d3d9::Data==39,"byte-exact odd stride trace");
  bool refused=false;try{(void)fake_d3d9::data_log_words();}catch(const std::exception&){refused=true;}
  require(refused,"partial word silently omitted by decoder");
 }else throw std::runtime_error("unknown fixture case");
 std::printf("PASS %s\n",mode.c_str());return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
