#pragma once
#include "platform/bulk_native.hpp"
#include "platform/translated_crt.hpp"
#include <array>
#include <cstring>
#include <stdexcept>
#include <vector>
namespace VoiceStopFixture {
using namespace outrun::platform;
constexpr unsigned Arena=0x17000000,Owned=0x2000,Service=Arena+0xf000,HeapBase=0x0e000000,HeapSize=0x2000,State=Owned+HeapSize;
constexpr unsigned Status=Service,Stop=Service+16,Position=Service+32,Release=Service+48;
using Bytes=std::vector<unsigned char>;
using Trace=std::array<unsigned,6>;
struct Job{unsigned root,count,playing,secondary,errors,flag,pattern,voice;};
inline std::vector<Job> jobs(){
 std::vector<Job> out;
 for(unsigned root:{0x412430u,0x412d60u})for(unsigned count=0;count<=4;++count)for(unsigned playing=0;playing<16;++playing)for(unsigned secondary=0;secondary<4;++secondary)for(unsigned errors=0;errors<3;++errors)for(unsigned flag=0;flag<4;++flag)for(unsigned pattern=0;pattern<2;++pattern)out.push_back({root,count,playing,secondary,errors,flag,pattern,0xffffffffu});
 // Direct register-argument helper: all present indices plus three distinct negative selectors.
 for(unsigned count=0;count<=4;++count)for(unsigned playing=0;playing<16;++playing)for(unsigned errors=0;errors<3;++errors)for(unsigned selector=0;selector<count+3;++selector)out.push_back({0x412880u,count,playing,0,errors,0,0,selector<count?selector:selector==count?0xffffffffu:selector==count+1?0xfffffffeu:0x80000000u});
 return out;
}
struct Fixture{
 Job job;
 GuestHeap heap{HeapBase,HeapSize};
 PcRaceMemory memory;
 std::array<unsigned char,Owned> owned{};
 unsigned object{},table{};
 std::vector<Trace> calls;
 explicit Fixture(const Job& j):job(j){
  for(unsigned i=0;i<Owned;++i)owned[i]=static_cast<unsigned char>(j.pattern?0xa5:(i*17+29));
  heap.map(memory);memory.map(Arena,owned.data(),owned.size());
  object=heap.alloc(0x38);table=j.count?heap.alloc(j.count*0x48):0;
  memory.put32(object,j.root==0x412d60?0x625d3c:0x625d40);memory.put32(object+4,table);memory.put32(object+0xc,0);memory.put32(object+0x10,j.count);
  unsigned active=0;
  for(unsigned i=0;i<j.count;++i){
   const unsigned first=Arena+0x1000+i*0x80,second=first+0x40;
   memory.put32(table+i*0x48,first);memory.put32(table+i*0x48+4,(j.secondary>> (i&1))&1?second:0);
   for(unsigned obj:{first,second}){memory.put32(obj,Arena+0x100);memory.put32(obj+4,(j.playing>>i)&1);memory.put32(obj+8,1);memory.put32(obj+12,128+i);memory.put32(obj+16,i);}
   active+=(j.playing>>i)&1;
  }
  memory.put32(object+0x1c,active);
  for(unsigned off:{8u,0x24u,0x34u,0x48u})memory.put32(Arena+0x100+off,off==8?Release:off==0x24?Status:off==0x34?Position:Stop);
 }
 unsigned stop_result(unsigned index)const{
  if(!job.errors)return 0;
  if(job.errors==1)return index&1?0x80004005u:0u;
  return index&1?0u:0x88780078u;
 }
 unsigned service(const PcRaceCall& k){
  unsigned result=0;
  if(k.pc==0x5801a7||k.pc==0x580c38){
   if(k.argc!=1||!translated_crt_call(memory,heap,k,result))throw std::runtime_error("actual CRT free ABI");
   calls.push_back({k.pc,k.args[0],0,result,0,0});return result;
  }
  if(k.pc!=Status&&k.pc!=Stop&&k.pc!=Position&&k.pc!=Release)throw std::runtime_error("unserved native external PC "+std::to_string(k.pc));
  const unsigned obj=k.args[0];
  if(obj<Arena+0x1000||obj>=Arena+0x1400||!memory.mapped(obj,20))throw std::runtime_error("COM object extent");
  if(k.pc==Status){
   if(k.argc!=2||!memory.mapped(k.args[1],4))throw std::runtime_error("GetStatus output extent");
   const unsigned value=memory.u32(obj+4);memory.put32(k.args[1],value);calls.push_back({k.pc,obj,0,0,value,k.args[1]});return 0;
  }
  if(k.pc==Stop){
   if(k.argc!=1)throw std::runtime_error("Stop ABI");
   const unsigned old=memory.u32(obj+4),index=memory.u32(obj+16);result=stop_result(index);if(std::int32_t(result)>=0)memory.put32(obj+4,old&~1u);
   calls.push_back({k.pc,obj,0,result,old,0});return result;
  }
  if(k.pc==Position){
   if(k.argc!=2||k.args[1]!=0)throw std::runtime_error("SetCurrentPosition ABI");
   const unsigned old=memory.u32(obj+12);memory.put32(obj+12,0);calls.push_back({k.pc,obj,0,0,old,0});return 0;
  }
  if(k.pc==Release){
   if(k.argc!=1||memory.u32(obj+8)!=1)throw std::runtime_error("owned Release refcount");
   memory.put32(obj+8,0);calls.push_back({k.pc,obj,0,0,1,0});return 0;
  }
  throw std::runtime_error("unserved native external PC "+std::to_string(k.pc));
 }
 Bytes snapshot()const{
  const auto* o=memory.bytes(Arena,Owned).data();const auto* h=memory.bytes(HeapBase,HeapSize).data();Bytes b(o,o+Owned);b.insert(b.end(),h,h+HeapSize);return b;
 }
 unsigned invoke(){
  outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(nullptr,0)};
  PcRaceContext context{memory,matrices,[&](const PcRaceCall& k){return service(k);}};PcRaceCall k{};k.pc=job.root;
  if(k.pc==0x412880){k.eax=job.voice;k.esi=object;}else{k.ecx=object;k.argc=1;k.args[0]=job.flag;}
  unsigned result=0;if(!bulk_native_call(context,BulkEnv{},k,result))throw std::runtime_error("missing native root");return result;
 }
 unsigned expected_return()const{
  if(job.root!=0x412880)return object;
  if(!table)return 0x800401f0u;
  unsigned result=0;
  for(unsigned i=0;i<job.count;++i)if((std::int32_t(job.voice)<0||job.voice==i)&&((job.playing>>i)&1))result|=stop_result(i);
  return result;
 }
 void verify_ownership()const{
  if(job.root==0x412880){if(heap.used()!=0x40u+(job.count?((job.count*0x48u+15)&~15u):0u))throw std::runtime_error("non-owning helper changed allocation metadata");}
  else if(heap.size_of(object)!=(job.flag&1?0u:0x40u)||heap.size_of(table)!=0)throw std::runtime_error("owned scalar retirement");
 }
};
inline bool equivalent(const std::vector<Trace>& a,const std::vector<Trace>& b){
 if(a.size()!=b.size())return false;
 for(unsigned i=0;i<a.size();++i)for(unsigned w=0;w<5;++w)if(a[i][w]!=b[i][w])return false;
 return true;
}
}

