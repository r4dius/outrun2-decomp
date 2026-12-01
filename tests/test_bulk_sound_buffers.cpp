#include "platform/bulk_native.hpp"
#include <array>
#include <cstdio>
#include <stdexcept>
#include <vector>
using namespace outrun::platform;
namespace {
unsigned checks{};
void check(bool v,const char* m){++checks;if(!v)throw std::runtime_error(m);}
constexpr unsigned A=0x18000000,Owner=A+0x200,Holder=A+0x300,Table=A+0x400,Vtable=A+0x100,Service=0x70001000;
}
int main(){try{
 unsigned cases=0;
 for(unsigned live=0;live<2;++live)for(unsigned count:{0u,1u,2u,3u,4u,0xffffffffu,0x80000000u})for(unsigned mask=0;mask<16;++mask)for(unsigned keep=0;keep<4;++keep)for(unsigned remain:{0u,1u,7u}){
  std::array<std::uint8_t,0x2000> bytes{};std::array<std::uint8_t,0x1000> global{};for(unsigned i=0;i<bytes.size();++i)bytes[i]=std::uint8_t(i*17+cases*29);
  outrun::driving::Bytes m(bytes.data(),bytes.size()),g(global.data(),global.size());m.put32(0x108,Service);m.put32(0x224,live?Holder:0);m.put32(0x300,Table);
  const auto silent=keep==0?0:keep==1?A+0x1000:keep==2?A+0x1030:A+0x1080;g.put32(0x9f4,silent);
  for(unsigned i=0;i<4;++i){m.put32(0x400+4*i,mask&(1u<<i)?A+0x1000+16*i:0);m.put32(0x1000+16*i,Vtable);m.put32(0x1004+16*i,remain+1);}
  auto expected=bytes;outrun::driving::Bytes e(expected.data(),expected.size());unsigned expected_return=live?Holder:0;std::vector<unsigned> expected_calls;
  if(live)for(unsigned i=0;i<(count<0x80000000u?count:0);++i){const auto p=e.u32(0x400+4*i);expected_return=p;if(p&&p!=silent){expected_calls.push_back(p);e.put32(0x400+4*i,0);e.put32(p-A+4,remain);expected_return=remain;}}
  e.put32(0x224,0);PcRaceMemory memory;memory.map(A,bytes.data(),bytes.size());memory.map(0x8a8000,global.data(),global.size());outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(nullptr,0)};std::vector<unsigned> calls;
  PcRaceContext context{memory,matrices,[&](const PcRaceCall& k)->unsigned{
   check(k.pc==Service&&k.argc==1,"COM Release target and stack ABI");const auto p=k.args[0];check(p!=silent&&memory.u32(p)==Vtable&&memory.u32(p+4)==remain+1,"only live non-silent buffers released");calls.push_back(p);memory.put32(p+4,remain);return remain;
  }};
  PcRaceCall k{};k.pc=0x42eac0;k.argc=1;k.args[0]=Owner;k.ebx=count;unsigned result{};check(bulk_native_call(context,BulkEnv{},k,result),"native sound-buffer release binding");check(result==expected_return,"Release result replaces the buffer pointer in EAX");check(bytes==expected,"buffer table,object reference and all guard bytes");check(calls==expected_calls,"release order and shared silent buffer ownership");++cases;
 }
 check(cases==2688,"complete bounded release corpus");std::printf("bulk sound buffers: %u checks passed (%u cases)\n",checks,cases);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"bulk sound buffers: %s\n",e.what());return 1;}}
