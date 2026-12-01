#pragma once
#include "bulk_stream_refill_fixture.hpp"
#include "driving/pc_x87.hpp"
namespace VoiceControlFixture {
using namespace StreamRefillFixture;
using StreamRefillFixture::Arena;
using StreamRefillFixture::Owned;
using StreamRefillFixture::Service;
using StreamRefillFixture::Owner;
using StreamRefillFixture::Buffer;
using StreamRefillFixture::Table;
using StreamRefillFixture::Reader;
using StreamRefillFixture::Format;
using StreamRefillFixture::LostOut;
using StreamRefillFixture::Pcm;
using StreamRefillFixture::Payload;
using StreamRefillFixture::Status;
using StreamRefillFixture::Restore;
using StreamRefillFixture::Lock;
using StreamRefillFixture::Unlock;
using StreamRefillFixture::Read;
using StreamRefillFixture::Seek;
using StreamRefillFixture::Length;
using StreamRefillFixture::Position;
using StreamRefillFixture::Stop;
using StreamRefillFixture::Sleep;
using StreamRefillFixture::Bytes;
using StreamRefillFixture::Trace;
using StreamRefillFixture::equivalent;
constexpr unsigned Device=Arena+0xe00,PrevSlots=Arena+0x1200,State=Owned+4;
constexpr unsigned Volume=Service+160,Frequency=Service+176,Pan=Service+192,Play=Service+208,Counter=Service+224;
constexpr std::uint64_t Ticks[]={1,1024,16777217,4294967297ull,281474976710655ull};
struct Job{unsigned root,count,presence,playing,flags,fade,frequency,error,restore,queued,tick,pattern,nulltable,lost;};
inline std::vector<Job>jobs(){
 std::vector<Job>v;
 for(unsigned count=0;count<4;++count)for(unsigned presence=0;presence<8;++presence)for(unsigned playing=0;playing<8;++playing)for(unsigned error:{0u,1u})for(unsigned pattern=0;pattern<2;++pattern)v.push_back({0x412700,count,presence,playing,0,0,0,error,0,0,0,pattern,0,0});
 for(unsigned queued:{0u,31u,32u})for(unsigned tick=0;tick<5;++tick)for(unsigned pattern=0;pattern<2;++pattern)v.push_back({0x4122e0,1,1,0,0xe0,1,1,0,0,queued,tick,pattern,0,0});
 constexpr unsigned masks[][2]={{0,0},{1,0},{1,1},{5,1},{7,1},{7,3},{7,7},{4,0}};
 for(auto pair:masks)for(unsigned flags:{0u,0x20u,0x40u,0x80u,0xe0u})for(unsigned fade=0;fade<2;++fade)for(unsigned frequency=0;frequency<2;++frequency)for(unsigned error:{0u,1u,5u,6u,7u,8u})for(unsigned pattern=0;pattern<2;++pattern)v.push_back({0x412770,3,pair[0],pair[1],flags,fade,frequency,error,0,0,2,pattern,0,0});
 for(unsigned restore=0;restore<4;++restore)for(unsigned error:{0u,1u,2u,3u,4u,9u})for(unsigned phase=0;phase<3;++phase)for(unsigned frequency=0;frequency<2;++frequency)for(unsigned pattern=0;pattern<2;++pattern)v.push_back({0x412770,1,1,0,0xe0,phase?1u:0u,frequency,error,restore,phase==2?32u:0u,2,pattern,0,1});
 for(unsigned count=0;count<3;++count)for(unsigned presence:{0u,1u,7u})for(unsigned playing:{0u,7u})for(unsigned fade=0;fade<2;++fade)for(unsigned pattern=0;pattern<2;++pattern)v.push_back({0x412770,count,presence,playing,0xe0,fade,1,0,0,0,2,pattern,0,0});
 for(unsigned count=0;count<4;++count)for(unsigned pattern=0;pattern<2;++pattern)v.push_back({0x412700,count,7,0,0,0,0,0,0,0,0,pattern,1,0});
 for(unsigned count=0;count<4;++count)for(unsigned flags:{0u,0x20u,0x40u,0x80u,0xe0u})for(unsigned pattern=0;pattern<2;++pattern)v.push_back({0x412770,count,7,0,flags,0,1,0,0,0,2,pattern,1,0});
 return v;
}
inline unsigned base_error(unsigned e){return e<=4?e:e==9?6:0;}
inline StreamRefillFixture::Job base_job(Job j){return{0x4124e0,17,0,0,0,64,0,j.restore,base_error(j.error),16,j.pattern,0};}
struct Fixture:StreamRefillFixture::Fixture {
 Job scenario;unsigned deviceAlias=Device,counterIat=Counter;std::array<unsigned,2> thousand{{0,0x408f4000}};
 explicit Fixture(Job j):StreamRefillFixture::Fixture(base_job(j)),scenario(j){
  memory.map(0x74358c,reinterpret_cast<unsigned char*>(&deviceAlias),4);memory.map_const(0x5960fc,reinterpret_cast<const unsigned char*>(&counterIat),4);memory.map_const(0x628098,reinterpret_cast<const unsigned char*>(thousand.data()),8);
  memory.put32(Owner+4,j.nulltable?0:Table);memory.put32(Owner+0x10,j.count);memory.put32(Owner+0x14,j.flags);memory.put32(Owner+0x18,j.pattern?0xffffffffu:0);
  unsigned active=0;
  for(unsigned i=0;i<3;++i){
   unsigned b=Buffer+i*0x50,stat=(j.playing>>i)&1u;if(j.root==0x412700&&j.pattern)stat|=2;if(j.lost&&i==0)stat|=2;
   memory.put32(Table+i*0x48,(j.presence&(1u<<i))?b:0);memory.put32(b,Arena+0x100);memory.put32(b+4,stat);
   for(unsigned off=8;off<=0x3c;off+=4)memory.put32(b+off,0);
   if(i<j.count&&(j.presence&(1u<<i))&&(stat&1))++active;
  }
  memory.put32(Owner+0x1c,active);memory.put32(Arena+0x100+0x3c,Volume);memory.put32(Arena+0x100+0x44,Frequency);memory.put32(Arena+0x100+0x40,Pan);memory.put32(Arena+0x100+0x30,Play);
  memory.put32(Device,Arena+0x1c00);memory.put32(Device+0x104,j.queued);memory.put32(Device+0x108,0);memory.put32(Device+0x110,0);memory.put32(Device+0x114,0x3f500000);
  for(unsigned i=0;i<32;++i){unsigned p=PrevSlots+i*0x48;memory.put32(Device+4+i*4,p);memory.put32(p+0x38,0x3f000000);memory.put32(p+0x3c,0x3f800000);memory.put32(p+0x40,unsigned(-8000));memory.put32(p+0x44,0);}
  if(j.root==0x4122e0){memory.put32(Table+0x38,0x3e800000);memory.put32(Table+0x3c,0x3f000000);memory.put32(Table+0x40,unsigned(-8000));}
 }
 unsigned volume()const{return scenario.pattern?unsigned(-10000):unsigned(-8000);}
 unsigned pan()const{return scenario.pattern?unsigned(-500):500;}
 unsigned argc(unsigned pc)const{if(pc==Volume||pc==Frequency||pc==Pan)return 2;if(pc==Play)return 4;if(pc==Counter)return 1;return StreamRefillFixture::Fixture::argc(pc);}
 unsigned service(const PcRaceCall&k){
  if(k.pc!=Status&&k.pc!=Volume&&k.pc!=Frequency&&k.pc!=Pan&&k.pc!=Play&&k.pc!=Counter)return StreamRefillFixture::Fixture::service(k);
  if(k.argc!=argc(k.pc))throw std::runtime_error("voice control external argc");Trace t{};t[0]=k.pc;t[2]=k.argc;for(unsigned i=0;i<k.argc;++i)t[3+i]=k.args[i];unsigned result=0;
  if(k.pc==Counter){
   if(!memory.mapped(k.args[0],8))throw std::runtime_error("QPC output extent");t[3]=0xf0000008;t[16]=k.args[0];auto tick=Ticks[scenario.tick];memory.put32(k.args[0],unsigned(tick));memory.put32(k.args[0]+4,unsigned(tick>>32));t[12]=unsigned(tick);t[13]=unsigned(tick>>32);result=1;
  }else{
   unsigned b=k.args[0];if(b<Buffer||b>Buffer+2*0x50||(b-Buffer)%0x50)throw std::runtime_error("voice buffer identity");
   if(k.pc==Status){if(!memory.mapped(k.args[1],4))throw std::runtime_error("GetStatus output");t[4]=0xf0000001;t[16]=k.args[1];t[12]=memory.u32(b+4);memory.put32(k.args[1],t[12]);result=scenario.error==1?0x80004005u:0;}
   else if(k.pc==Play){
    if(k.args[1]||k.args[2]||k.args[3]!=(scenario.pattern&1))throw std::runtime_error("Play ABI");memory.put32(b+0x2c,memory.u32(b+0x2c)+1);result=scenario.error==8?0x80004005u:0;
    if(!result){memory.put32(b+4,memory.u32(b+4)|1);memory.put32(b+0x30,k.args[3]);}
   }else{
    unsigned offset=k.pc==Volume?0x20:k.pc==Frequency?0x24:0x28;unsigned code=k.pc==Volume?5:k.pc==Frequency?6:7;
    memory.put32(b+offset+0x14,memory.u32(b+offset+0x14)+1);result=scenario.error==code?0x80004005u:0;if(!result)memory.put32(b+offset,k.args[1]);t[12]=memory.u32(b+offset);
   }
  }
  t[11]=result;calls.push_back(t);return result;
 }
 Bytes snapshot()const{auto b=StreamRefillFixture::Fixture::snapshot();unsigned v=memory.u32(0x74358c);for(unsigned i=0;i<4;++i)b.push_back(static_cast<unsigned char>(v>>(8*i)));return b;}
 unsigned invoke(){
  auto old=outrun::driving::x87_precision();outrun::driving::x87_precision()=outrun::driving::X87Precision::Single24;struct Guard{outrun::driving::X87Precision old;~Guard(){outrun::driving::x87_precision()=old;}}guard{old};
  outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(nullptr,0)};PcRaceContext c{memory,matrices,[&](const PcRaceCall&k){return service(k);}};PcRaceCall k{};k.pc=scenario.root;
  if(k.pc==0x412700)k.esi=Owner;
  else if(k.pc==0x4122e0){k.esi=Device;k.ecx=Table;}
  else{k.edi=Owner;k.argc=6;k.args[0]=scenario.pattern&1;k.args[1]=volume();k.args[2]=scenario.frequency?44100:0xffffffffu;k.args[3]=pan();k.args[4]=scenario.fade?0x3e800000:0;k.args[5]=scenario.pattern?0xbf800000:0x3f000000;}
  unsigned r=0;if(!bulk_native_call(c,BulkEnv{},k,r))throw std::runtime_error("missing native root "+std::to_string(k.pc));return r;
 }
};
}
