// 482820 (stage request rows): the row loop of the original (4828B0..482910) compares its index
// with the live manager count +84, re-read after each row (482904), not with the first 4F1BA0
// count. The retail callees 4FF130 / 5053A0 / 4820B0 never write +84, so this is a latent
// contract check: the external allocator 5802CF (a declared SDK/CRT boundary here) raises +84
// once, and the native port must then add the second row exactly like the original loop.
#include "platform/race_requests.hpp"
#include <array>
#include <cstdio>
#include <stdexcept>
using namespace outrun;
namespace {
unsigned checks{},failures{};
void check(bool ok,const char* text){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",text);}}
constexpr unsigned B=0x7f9460u,Heap=0x0c000000u,Rows=0x0c100000u;
}
int main(){try{
 for(int raise=0;raise<2;++raise){
  platform::PcRaceMemory memory;
  std::array<unsigned char,0x7800> manager{};memory.map(B,manager.data(),manager.size());
  std::array<unsigned char,0x1000> heap{};memory.map(Heap,heap.data(),heap.size());
  std::array<unsigned char,0x400> rows{};memory.map(Rows,rows.data(),rows.size());
  std::array<unsigned char,0x100> table{};memory.map(0x64f080u,table.data(),table.size());
  std::array<unsigned char,64*16> matrices{};driving::PcMatrixStack stack{driving::Bytes(matrices.data(),matrices.size()),0,0,16};
  memory.put32(B+0x7cu,Heap);                  // the row list +7C (empty: head +C = 0, owned +8 = 0)
  memory.put32(B+0x170u,0u);memory.put32(B+0x100u,0u);
  unsigned next=Heap+0x40u,allocations=0u,loads=0u;
  platform::PcRaceContext context{memory,stack,[&](const platform::PcRaceCall& call)->unsigned{
   if(call.pc==0x4f1a90u){++loads;return Rows;}
   if(call.pc==0x4f1ba0u)return 1u;
   if(call.pc==0x5802cfu){if(raise&&++allocations==1u)memory.put32(B+0x84u,2u);const unsigned at=next;next+=0x10u;return at;}
   throw std::runtime_error("unexpected stage-row service");
  },nullptr};
  platform::PcRaceCall call{};call.pc=0x482820u;call.ecx=B;unsigned result{};
  check(platform::race_requests_native(context,call,result),"482820 runs natively for the manager");
  const unsigned added=memory.u32(B+0x3a18u);
  check(loads==1u,"one script category lookup");
  if(raise)check(added==2u,"a count raised during the first row adds the second row (live +84 bound)");
  else check(added==1u,"an unchanged count of one adds exactly one row");
  check(memory.u32(B+0x3a1cu)==0xffffffffu,"the current record keeps -1 in +3A1C");
 }
 std::printf("C2C stage rows bound: %u checks, %u failures\n",checks,failures);return failures?1:0;
}catch(const std::exception& e){std::fprintf(stderr,"C2C stage rows exception: %s\n",e.what());return 2;}}
