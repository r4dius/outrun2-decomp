#pragma once
#include "platform/bulk_native.hpp"
#include <array>
#include <cstring>
#include <stdexcept>
#include <vector>
namespace StreamRefillFixture {
using namespace outrun::platform;
constexpr unsigned Arena=0x17000000,Owned=0x2000,Service=Arena+0xf000;
constexpr unsigned Owner=Arena+0x200,Buffer=Arena+0x400,Table=Arena+0x600,Reader=Arena+0x800,Format=Arena+0xa00,LostOut=Arena+0xd00,Pcm=Arena+0x1000,Payload=Arena+0x1100;
constexpr unsigned Status=Service,Restore=Service+16,Lock=Service+32,Unlock=Service+48,Read=Service+64,Seek=Service+80,Length=Service+96,Position=Service+112,Stop=Service+128,Sleep=Service+144;
using Bytes=std::vector<unsigned char>;using Trace=std::array<unsigned,20>;
struct Job {unsigned root,length,loop,ended,offset,chunk,status,restore,error,bits,pattern,flags;};
inline std::vector<Job> jobs(){
 std::vector<Job> v;
 for(unsigned flags=0;flags<4;++flags)for(unsigned status:{0u,1u,2u,3u})for(unsigned restore=0;restore<4;++restore)for(unsigned error:{0u,1u})for(unsigned pattern=0;pattern<2;++pattern)v.push_back({0x412690,17,0,0,0,8,status,restore,error,16,pattern,flags});
 for(unsigned length:{0u,3u,17u,32u})for(unsigned loop=0;loop<2;++loop)for(unsigned status:{0u,2u})for(unsigned restore=0;restore<4;++restore)for(unsigned error=0;error<7;++error)for(unsigned bits:{8u,16u})v.push_back({0x4124e0,length,loop,0,0,64,status,restore,error,bits,length&1,0});
 for(unsigned length:{0u,3u,17u,32u})for(unsigned loop=0;loop<2;++loop)for(unsigned ended=0;ended<2;++ended)for(unsigned offset:{0u,24u,60u})for(unsigned chunk:{0u,8u,16u})for(unsigned bits:{8u,16u})for(unsigned pattern=0;pattern<2;++pattern)
  if(length||!loop||ended)v.push_back({0x412d90,length,loop,ended,offset,chunk,0,0,0,bits,pattern,0});
 for(unsigned length:{3u,17u})for(unsigned loop=0;loop<2;++loop)for(unsigned ended=0;ended<2;++ended)for(unsigned status:{0u,2u})for(unsigned restore=0;restore<4;++restore)for(unsigned error=0;error<9;++error)for(unsigned bits:{8u,16u})v.push_back({0x412d90,length,loop,ended,0,8,status,restore,error,bits,error&1,0});
 for(unsigned root:{0x4124e0u,0x412d90u})for(unsigned flags:{1u,2u,3u})for(unsigned bits:{8u,16u})v.push_back({root,17,0,0,0,8,0,0,0,bits,0,flags});
 return v;
}
struct Fixture {
 Job job;std::array<unsigned char,Owned> owned{};PcRaceMemory memory;unsigned sleepIat=Sleep;std::vector<Trace> calls;
 explicit Fixture(const Job& j):job(j){
  for(unsigned i=0;i<Owned;++i)owned[i]=static_cast<unsigned char>(j.pattern?0xa5:i*17+29);
  memory.map(Arena,owned.data(),owned.size());memory.map(0x596100,reinterpret_cast<unsigned char*>(&sleepIat),4);
  auto p=[&](unsigned a,unsigned v){memory.put32(a,v);};
  for(unsigned off=0;off<0x38;off+=4)p(Owner+off,0);
  p(Owner,0x625d3c);p(Owner+4,j.root==0x412d90&&(j.flags&1)?0:Table);p(Owner+8,64);p(Owner+0xc,j.root==0x412d90&&(j.flags&2)?0:Reader);p(Owner+0x10,1);
  p(Owner+0x20,62);p(Owner+0x24,7);p(Owner+0x28,j.chunk);p(Owner+0x2c,j.offset);p(Owner+0x30,j.ended);
  p(Table,Buffer);p(Buffer,Arena+0x100);p(Buffer+4,j.status);
  for(unsigned o:{8u,12u,20u,24u,28u})p(Buffer+o,0);
  p(Buffer+16,j.offset%7);p(Reader,Arena+0x180);p(Reader+4,Format);p(Reader+8,j.length<2?j.length:2);p(Reader+12,j.length);p(Reader+16,0);p(Reader+20,0);
  memory.put16(Format+14,j.bits);p(LostOut,0xbadc0ffe);
  for(auto pair:std::array<std::array<unsigned,2>,7>{{{0x24,Status},{0x50,Restore},{0x2c,Lock},{0x4c,Unlock},{0x10,Position},{0x48,Stop},{8,Stop}}})p(Arena+0x100+pair[0],pair[1]);
  for(auto pair:std::array<std::array<unsigned,2>,3>{{{0x10,Read},{0x18,Length},{0x1c,Seek}}})p(Arena+0x180+pair[0],pair[1]);
  for(unsigned i=0;i<32;++i)memory.put8(Payload+i,static_cast<unsigned char>(i*31+7));
 }
 unsigned argc(unsigned pc)const{
  if(pc==Status)return 2;if(pc==Restore||pc==Stop||pc==Sleep)return 1;
  if(pc==Lock)return 8;if(pc==Unlock)return 5;if(pc==Read||pc==Position)return 3;
  if(pc==Seek||pc==Length)return 0;throw std::runtime_error("unserved native external PC "+std::to_string(pc));
 }
 unsigned service(const PcRaceCall& k){
  if(k.argc!=argc(k.pc))throw std::runtime_error("callback argc");
  Trace t{};t[0]=k.pc;t[1]=k.ecx;t[2]=k.argc;for(unsigned i=0;i<k.argc;++i)t[3+i]=k.args[i];
  // ECX is meaningful only for the reader's thiscall interface.
  if(k.pc!=Read&&k.pc!=Seek&&k.pc!=Length)t[1]=0;
  auto local=[&](unsigned arg,unsigned token,unsigned slot,unsigned extent){
   unsigned address=k.args[arg];if(!memory.mapped(address,extent))throw std::runtime_error("callback writable extent");
   t[3+arg]=0xf0000000u+token;t[16+slot]=address;
  };
  auto put=[&](unsigned at,unsigned value){memory.put32(at,value);};
  auto inc=[&](unsigned at){unsigned v=memory.u32(at);put(at,v+1);return v;};
  unsigned r=0;
  if(k.pc==Status){if(k.args[0]!=Buffer)throw std::runtime_error("status object");local(1,1,0,4);t[12]=memory.u32(Buffer+4);put(k.args[1],t[12]);r=job.error==1?0x80004005u:0;}
  else if(k.pc==Restore){if(k.args[0]!=Buffer)throw std::runtime_error("restore object");unsigned i=inc(Buffer+8);constexpr unsigned replies[4][4]={{0,0,0,0},{0x88780096u,0,0,0},{0x88780096u,0x88780096u,0,0},{0x80004005u,0x80004005u,0,0}};r=replies[job.restore][i<4?i:3];if(std::int32_t(r)>=0)put(Buffer+4,memory.u32(Buffer+4)&~2u);}
  else if(k.pc==Sleep){if(k.args[0]!=10)throw std::runtime_error("Sleep argument");inc(Buffer+24);}
  else if(k.pc==Lock){
   if(k.args[0]!=Buffer||k.args[1]>64||k.args[2]>64||k.args[7]!=0)throw std::runtime_error("Lock ABI");
   local(3,2,0,4);local(4,3,1,4);if(k.args[5])local(5,4,2,4);if(k.args[6])local(6,5,3,4);
   r=job.error==2?0x88780032u:0;
   if(!r){unsigned length=k.args[2]<(64-k.args[1])?k.args[2]:64-k.args[1];t[12]=Pcm+k.args[1];t[13]=length;t[14]=length<k.args[2]?Pcm:0;t[15]=k.args[2]-length;put(k.args[3],t[12]);put(k.args[4],t[13]);if(k.args[5])put(k.args[5],t[14]);if(k.args[6])put(k.args[6],t[15]);put(Buffer+12,1);}
  }
  else if(k.pc==Read){
   if(k.ecx!=Reader||k.args[0]<Pcm||std::uint64_t(k.args[0])+k.args[1]>Pcm+64)throw std::runtime_error("Read ABI");local(2,6,0,4);inc(Reader+20);
   unsigned cursor=memory.u32(Reader+8),left=job.length-cursor;unsigned got=k.args[1]<left?k.args[1]:left;r=job.error==3?0x80004005u:0;if(r)got=0;
   for(unsigned i=0;i<got;++i)memory.put8(k.args[0]+i,memory.u8(Payload+cursor+i));
   put(Reader+8,cursor+got);put(k.args[2],got);t[12]=got;
  }
  else if(k.pc==Seek){if(k.ecx!=Reader)throw std::runtime_error("Seek this");unsigned i=inc(Reader+16);r=(job.error==4&&i==0)||(job.error==5&&i>=1)?0x80004005u:0;if(!r)put(Reader+8,0);}
  else if(k.pc==Length){if(k.ecx!=Reader)throw std::runtime_error("Length this");r=job.length;}
  else if(k.pc==Unlock){if(k.args[0]!=Buffer||k.args[1]<Pcm||k.args[1]+k.args[2]>Pcm+64||k.args[3]||k.args[4])throw std::runtime_error("Unlock ABI");put(Buffer+12,0);inc(Buffer+28);r=job.error==6?0x80004005u:0;}
  else if(k.pc==Position){if(k.args[0]!=Buffer||k.args[2])throw std::runtime_error("GetCurrentPosition ABI");local(1,7,0,4);t[12]=memory.u32(Buffer+16);put(k.args[1],t[12]);r=job.error==7?0x80004005u:0;}
  else if(k.pc==Stop){if(k.args[0]!=Buffer)throw std::runtime_error("Stop object");inc(Buffer+20);r=job.error==8?0x80004005u:0;if(!r)put(Buffer+4,memory.u32(Buffer+4)&~1u);}
  t[11]=r;calls.push_back(t);return r;
 }
 Bytes snapshot()const{auto b=memory.bytes(Arena,Owned);return Bytes(b.data(),b.data()+b.size());}
 unsigned invoke(){
  outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(nullptr,0)};PcRaceContext c{memory,matrices,[&](const PcRaceCall& k){return service(k);}};PcRaceCall k{};k.pc=job.root;
  if(k.pc==0x412690){k.esi=job.flags&1?0:Buffer;k.ebx=job.flags&2?LostOut:0;k.ecx=0x12345678;}
  else if(k.pc==0x4124e0){k.eax=Owner;k.argc=2;k.args[0]=job.flags&1?0:Buffer;k.args[1]=job.loop;}
  else{k.argc=2;k.args[0]=Owner;k.args[1]=job.loop;}
  unsigned r=0;if(!bulk_native_call(c,BulkEnv{},k,r))throw std::runtime_error("missing native root "+std::to_string(k.pc));return r;
 }
};
inline bool equivalent(const std::vector<Trace>& a,const std::vector<Trace>& b){if(a.size()!=b.size())return false;for(unsigned i=0;i<a.size();++i)for(unsigned j=0;j<16;++j)if(a[i][j]!=b[i][j])return false;return true;}
}

