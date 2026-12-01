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
struct DrawInterface {
 virtual void draw_indexed_primitive_up(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,const void*,std::uint32_t,const void*,std::uint32_t)=0;
};
struct NativeRecorder:DrawInterface {
 std::vector<std::vector<std::uint32_t>> calls;
#include "native_method.inc"
};
static void require(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
static constexpr unsigned Stack=0x3101f000u,Input=0x38000000u,Vtx=Input+1024;
static unsigned& w(unsigned at){return *reinterpret_cast<unsigned*>(std::uintptr_t(at));}
static void invoke(unsigned type=5,unsigned count=3,unsigned minimum=0,unsigned vertices=5,
 unsigned stride=12,unsigned format=0x65,unsigned ip=Input,unsigned vp=Vtx){
 const unsigned args[]{fake_d3d9::Device,type,minimum,vertices,count,ip,format,vp,stride};
 std::memcpy(reinterpret_cast<void*>(Stack),args,36);guest_call={};
 guest_call.entry=w(fake_d3d9::DeviceVt+84*4);guest_call.sp=Stack;guest_call.mxcsr=0x1f80;guest_call.x87_cw=0x007f;
 run_original32();require(guest_call.out_sp==Stack+36,"indexed stdcall stack imbalance");
}
static bool rejected(){if(guest_call.out_eax)return true;try{(void)fake_d3d9::log_count();return false;}catch(const std::exception&){return true;}}
static std::vector<std::vector<unsigned>> decoded(){
 std::vector<std::vector<unsigned>> g;unsigned data=0;const auto* df=fake_d3d9::data_log();
 for(unsigned i=0;i<fake_d3d9::log_count();++i){const auto* rec=fake_d3d9::log_record(i);const auto* a=rec+2;switch(rec[0]){
#include "guest_case.inc"
 default:throw std::runtime_error("unexpected indexed fixture call");}}
 return g;
}
static void record(NativeRecorder& n,unsigned type=5,unsigned count=3,unsigned minimum=0,unsigned vertices=5,
 unsigned stride=12,unsigned format=0x65,unsigned ip=Input,unsigned vp=Vtx){
 n.draw_indexed_primitive_up(type,minimum,vertices,count,reinterpret_cast<void*>(ip),format,reinterpret_cast<void*>(vp),stride);
}
int main(int argc,char** argv){try{
 require(argc==2,"case required");const std::string mode=argv[1];
 const auto layout=::personality(0xffffffffu);
 require(layout!=-1&&(layout&ADDR_NO_RANDOMIZE),"fixed-address fixture requires per-process non-randomized layout");
 std::printf("fixed-address layout verified\n");
 map_at(0x596000,4096,PROT_READ|PROT_WRITE);map_at(0x89b000,4096,PROT_READ|PROT_WRITE);
 map_at(0x31001000,0x20000,PROT_READ|PROT_WRITE);map_at(Input,8192,PROT_READ|PROT_WRITE);
 require(mprotect(reinterpret_cast<void*>(Input+4096),4096,PROT_NONE)==0,"indexed guard page");fake_d3d9::install();
 for(unsigned i=0;i<4096;++i)*reinterpret_cast<unsigned char*>(Input+i)=static_cast<unsigned char>(i*17+3);
 fake_d3d9::reset_log();
 if(mode=="index-tail"||mode=="vertex-tail"){
  invoke();NativeRecorder good;record(good);const auto raw=decoded();require(raw==good.calls,"positive indexed call mismatch");
  const auto address=mode=="index-tail"?Input+9:Vtx+59;*reinterpret_cast<unsigned char*>(address)^=1;
  NativeRecorder changed;record(changed);const bool detected=raw!=changed.calls;
  std::printf("%s mutation_detected=%u trace_bytes=%u required=80\n",mode.c_str(),unsigned(detected),fake_d3d9::data_log_bytes());
  require(detected,"indexed payload mutation falsely passed");require(fake_d3d9::data_log_bytes()==80,"incomplete indexed trace");
 }else if(mode=="layout"){
  // Triangle list:6 indices,5 vertices; literal expected sizes independent of helper.
  for(unsigned fmt:{0x65u,0x66u}){
   fake_d3d9::reset_log();invoke(4,2,0,5,12,fmt);NativeRecorder good;record(good,4,2,0,5,12,fmt);
   const unsigned expected=fmt==0x65u?80u:92u;
   require(!rejected()&&fake_d3d9::data_log_bytes()==expected,"wrong indexed format byte count");
   require(decoded()==good.calls,"indexed original/native recorder disagreement");
  }
 }else if(mode=="offset"){
  invoke(4,1,2,3);NativeRecorder good;record(good,4,1,2,3);const auto raw=decoded();require(raw==good.calls,"positive vertex subrange mismatch");
  *reinterpret_cast<unsigned char*>(Vtx)^=1;NativeRecorder unused;record(unused,4,1,2,3);
  require(raw==unused.calls,"unused vertex prefix was treated as input");
  *reinterpret_cast<unsigned char*>(Vtx+59)^=1;NativeRecorder changed;record(changed,4,1,2,3);
  require(raw!=changed.calls,"active vertex subrange mutation was missed");
 }else if(mode=="guard"){
  invoke(4,1,0,3,12,0x65,Input+4096-6,Input+4096-36);
  require(!rejected()&&fake_d3d9::data_log_bytes()==52,"guarded indexed input overread or incomplete trace");
 }else if(mode=="zero"){
  invoke(5,0,0xffffffffu,0xffffffffu,12,0x65,0,0);NativeRecorder good;record(good,5,0,0xffffffffu,0xffffffffu,12,0x65,0,0);
  require(!rejected()&&fake_d3d9::data_log_bytes()==8,"empty indexed draw reads payload");require(decoded()==good.calls,"empty indexed decoder mismatch");
 }else if(mode=="format"){
  invoke(5,3,0,5,12,0);require(rejected(),"unsupported index format silently accepted");
 }else if(mode=="product"){
  invoke(4,1,0,2,0x80000000u);require(rejected(),"indexed vertex-byte product wrapped");
 }else if(mode=="index-overflow"){
  invoke(4,0x80000000u);require(rejected(),"indexed primitive index count wrapped");
 }else if(mode=="offset-overflow"){
  invoke(4,1,0xffffffffu,3);require(rejected(),"indexed minimum-stride offset wrapped");
 }else if(mode=="capacity"){
  w(fake_d3d9::DataPtr)=fake_d3d9::DataEnd-4;invoke();require(rejected(),"indexed trace overruns capacity");
 }else if(mode=="truncated"){
  invoke();require(fake_d3d9::data_log_bytes()>=4,"empty producer cannot qualify truncation detection");
  w(fake_d3d9::DataPtr)-=4;bool refused=false;try{(void)decoded();}catch(const std::exception&){refused=true;}
  require(refused,"indexed decoder accepts truncated payload");
 }else if(mode=="stride"){
  invoke(5,3,0,5,0);require(rejected(),"zero indexed vertex stride accepted");
 }else if(mode=="null-index"){
  invoke(5,3,0,5,12,0x65,0);require(rejected(),"null nonempty index pointer accepted");
 }else if(mode=="null-vertex"){
  invoke(5,3,0,5,12,0x65,Input,0);require(rejected(),"null nonempty vertex pointer accepted");
 }else if(mode=="padding"){
  invoke();*reinterpret_cast<unsigned char*>(fake_d3d9::Data+79)=1;bool refused=false;
  try{(void)decoded();}catch(const std::exception&){refused=true;}require(refused,"indexed decoder accepts corrupt padding");
 }else throw std::runtime_error("unknown indexed case");
 std::printf("PASS %s\n",mode.c_str());return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
