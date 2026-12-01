#pragma once
#include "platform/bulk_native.hpp"
#include "driving/pc_x87.hpp"
#include <array>
#include <cstring>
#include <stdexcept>
#include <vector>
namespace SoundDeviceFixture {
using namespace outrun::platform;
constexpr unsigned Arena=0x17000000,Owned=0x4000,Module=0x957b00,ModuleSize=0x4000,State=Owned+ModuleSize+8;
constexpr unsigned Owner=Arena+0x200,OldDevice=Arena+0x500,Device=Arena+0x700,Primary=Arena+0x900,Service=Arena+0xf000;
constexpr unsigned Release=Service,Qpf=Service+16,Cooperative=Service+32,CreateBuffer=Service+48,SetFormat=Service+64,Caps=Service+80,Create=0x439418;
constexpr unsigned QueryIat=0x596104;
using Bytes=std::vector<unsigned char>;using Trace=std::array<unsigned,20>;
inline constexpr std::uint64_t frequencies[]={1,3,10,1024,32768,10000000,33333333,48000000,16777217,4294967295ull,1099511627777ull,281474976710655ull};
struct Job{unsigned root,old,frequency,error,pattern,null_global;};
inline std::vector<Job> jobs(){
 std::vector<Job> v;for(unsigned root:{0x411b60u,0x42ed00u})for(unsigned old=0;old<2;++old)for(unsigned frequency=0;frequency<12;++frequency)for(unsigned error=0;error<5;++error)for(unsigned pattern=0;pattern<2;++pattern)v.push_back({root,old,frequency,error,pattern,0});
 for(unsigned frequency=0;frequency<12;++frequency)for(unsigned pattern=0;pattern<2;++pattern)v.push_back({0x42ed00,0,frequency,0,pattern,1});return v;
}
struct Fixture {
 Job job;std::array<unsigned char,Owned> owned{};std::array<unsigned char,ModuleSize> module{};PcRaceMemory memory;std::array<unsigned,2> globals{};
 unsigned createIat=Create;unsigned qpfIat=Qpf;std::array<unsigned,2> one{{0,0x3ff00000}};std::vector<Trace> calls;
 explicit Fixture(Job j):job(j){
  for(unsigned i=0;i<Owned;++i)owned[i]=static_cast<unsigned char>(j.pattern?0xa5:i*17+29);
  for(unsigned i=0;i<ModuleSize;++i)module[i]=static_cast<unsigned char>(j.pattern?0x5a:i*31+7);
  globals={j.null_global?0:Owner,j.pattern?0xabcdef01u:0x13572468u};memory.map(Arena,owned.data(),owned.size());memory.map(Module,module.data(),module.size());
  memory.map(0x74358c,reinterpret_cast<unsigned char*>(&globals[0]),4);memory.map(0x8a8c88,reinterpret_cast<unsigned char*>(&globals[1]),4);memory.map_const(0x596018,reinterpret_cast<const unsigned char*>(&createIat),4);memory.map_const(QueryIat,reinterpret_cast<const unsigned char*>(&qpfIat),4);memory.map_const(0x6280a8,reinterpret_cast<const unsigned char*>(one.data()),8);
  memory.put32(Owner,j.old?OldDevice:0);memory.put32(Owner+0x104,0x12345678);memory.put32(Owner+0x108,0x87654321);
  for(unsigned b:{OldDevice,Device,Primary}){memory.put32(b,b==Primary?Arena+0x180:Arena+0x100);memory.put32(b+4,b==OldDevice?j.old:0);for(unsigned off=8;off<0x20;off+=4)memory.put32(b+off,0);}
  memory.put32(Arena+0x100+8,Release);memory.put32(Arena+0x100+0x18,Cooperative);memory.put32(Arena+0x100+0xc,CreateBuffer);memory.put32(Arena+0x100+0x10,Caps);memory.put32(Arena+0x180+8,Release);memory.put32(Arena+0x180+0x38,SetFormat);
 }
 unsigned error_code()const{return job.pattern?0x88780032u:0x80004005u;}
 unsigned argc(unsigned pc)const{
  if(pc==Release||pc==Qpf)return 1;if(pc==Create||pc==Cooperative)return 3;if(pc==CreateBuffer)return 4;if(pc==SetFormat||pc==Caps)return 2;
  throw std::runtime_error("unserved native external PC "+std::to_string(pc));
 }
 unsigned service(const PcRaceCall& k){
  if(k.argc!=argc(k.pc))throw std::runtime_error("sound device callback argc");Trace t{};t[0]=k.pc;t[2]=k.argc;for(unsigned i=0;i<k.argc;++i)t[3+i]=k.args[i];unsigned result=0;
  auto local=[&](unsigned arg,unsigned token,unsigned slot,unsigned n){if(!memory.mapped(k.args[arg],n))throw std::runtime_error("sound device callback extent");t[3+arg]=0xf0000000u+token;t[16+slot]=k.args[arg];};
  if(k.pc==Release){unsigned o=k.args[0];if((o!=OldDevice&&o!=Primary)||memory.u32(o+4)!=1)throw std::runtime_error("owned device Release");memory.put32(o+4,0);result=0;}
  else if(k.pc==Create){
   if(k.args[0]||k.args[1]!=Owner||k.args[2]||memory.u32(Owner))throw std::runtime_error("DirectSoundCreate ABI");
   result=job.error==1?error_code():0;if(!result){memory.put32(Owner,Device);memory.put32(Device+4,1);}
  }
  else if(k.pc==Cooperative){
   if(k.args[0]!=Device||k.args[1]!=globals[1]||k.args[2]!=2||memory.u32(Device+4)!=1)throw std::runtime_error("SetCooperativeLevel ABI");
   memory.put32(Device+8,memory.u32(Device+8)+1);result=job.error==2?error_code():0;
   if(!result){memory.put32(Device+12,k.args[1]);memory.put32(Device+16,k.args[2]);}
  }
  else if(k.pc==Qpf){
   local(0,1,0,8);const auto f=frequencies[job.frequency];memory.put32(k.args[0],unsigned(f));memory.put32(k.args[0]+4,unsigned(f>>32));t[12]=unsigned(f);t[13]=unsigned(f>>32);result=1;
  }
  else if(k.pc==CreateBuffer){
   if(k.args[0]!=Device||k.args[3]||memory.u32(k.args[1])!=0x24||memory.u32(k.args[1]+4)!=1||memory.u32(k.args[1]+8)||memory.u32(k.args[1]+12)||memory.u32(k.args[1]+16))throw std::runtime_error("primary buffer descriptor");
   local(1,2,0,0x24);local(2,3,1,4);result=job.error==3?error_code():0;t[12]=0x24;t[13]=1;
   memory.put32(Device+20,memory.u32(Device+20)+1);
   if(!result){memory.put32(k.args[2],Primary);memory.put32(Primary+4,1);t[14]=Primary;}
  }
  else if(k.pc==SetFormat){
   if(k.args[0]!=Primary||memory.u32(Primary+4)!=1)throw std::runtime_error("primary format owner");local(1,4,0,18);result=job.error==4?error_code():0;
   for(unsigned i=0;i<18;++i)memory.put8(Primary+0x20+i,memory.u8(k.args[1]+i));memory.put32(Primary+8,memory.u32(Primary+8)+1);
  }
  else if(k.pc==Caps){
   if(k.args[0]!=Device||memory.u32(k.args[1])!=0x60)throw std::runtime_error("device caps descriptor");local(1,5,0,0x60);
   for(unsigned i=0;i<0x60;i+=4)memory.put32(k.args[1]+i,i==0?0x60:i==0x14?0x2468ace0u:0x12340000u+i);memory.put32(Device+24,memory.u32(Device+24)+1);t[12]=0x2468ace0;
  }
  t[11]=result;calls.push_back(t);return result;
 }
 Bytes snapshot()const{
  auto a=memory.bytes(Arena,Owned),b=memory.bytes(Module,ModuleSize);Bytes out(a.data(),a.data()+a.size());out.insert(out.end(),b.data(),b.data()+b.size());for(unsigned v:{memory.u32(0x74358c),memory.u32(0x8a8c88)})for(unsigned i=0;i<4;++i)out.push_back(static_cast<unsigned char>(v>>(i*8)));return out;
 }
 unsigned invoke(){
  auto old=outrun::driving::x87_precision();outrun::driving::x87_precision()=outrun::driving::X87Precision::Single24;
  struct RestorePrecision{outrun::driving::X87Precision old;~RestorePrecision(){outrun::driving::x87_precision()=old;}} restore{old};
  outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(nullptr,0)};PcRaceContext c{memory,matrices,[&](const PcRaceCall& k){return service(k);}};PcRaceCall k{};k.pc=job.root;k.esi=Owner;
  if(job.root==0x411b60){k.argc=2;k.args[0]=globals[1];k.args[1]=2;}
  unsigned result=0;if(!bulk_native_call(c,BulkEnv{},k,result))throw std::runtime_error("missing native root "+std::to_string(k.pc));return result;
 }
};
inline bool equivalent(const std::vector<Trace>& a,const std::vector<Trace>& b){if(a.size()!=b.size())return false;for(unsigned i=0;i<a.size();++i)for(unsigned j=0;j<16;++j)if(a[i][j]!=b[i][j])return false;return true;}
}

