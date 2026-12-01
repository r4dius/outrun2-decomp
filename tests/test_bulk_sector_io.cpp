#include "platform/bulk_native.hpp"
#include <array>
#include <cstdio>
#include <stdexcept>
#include <vector>
namespace sector_io_fixture {
using namespace outrun::platform;
constexpr unsigned Arena=0x17000000,Service=Arena+0xf000,Global=0x955a00,Owner=Arena+0x100,Buffer=Arena+0x1000;
constexpr unsigned offsets[]={0,1,7,0xfffff,0x100000,0x1fffff,0x200000,0xffffffff};
constexpr unsigned origins[]={0,2048,0x7fffffff,0xffffffff};
using Trace=std::array<unsigned,6>;
unsigned checks{};
void check(bool v,const char* m){++checks;if(!v)throw std::runtime_error(m);}
struct Fixture {
 std::array<std::uint8_t,0x2800> owned{};std::array<std::uint8_t,256> globals{};std::array<std::uint8_t,4096> iat{};
 unsigned root,live,mode,count,offset,origin,id;
 Fixture(unsigned r,unsigned l,unsigned m,unsigned c,unsigned o,unsigned b,unsigned i):root(r),live(l),mode(m),count(c),offset(offsets[o]),origin(origins[b]),id(i){
  for(unsigned k=0;k<owned.size();++k)owned[k]=std::uint8_t(k*17+i*29+43);
  for(unsigned k=0;k<globals.size();++k)globals[k]=std::uint8_t(k*23+i*31+17);
  outrun::driving::Bytes p(owned.data(),owned.size()),g(iat.data(),iat.size());p.put32(0x100,0xabc01234);p.put32(0x108,origin);
  g.put32(0x12c,Service);g.put32(0xe0,Service+64);g.put32(0x10c,Service+128);
 }
 unsigned transferred()const{return mode==0?count*2048:mode==1?count*1024:0;}
 unsigned expected()const{return live?transferred():0;}
};
unsigned execute(Fixture& f,std::vector<Trace>& trace){
 PcRaceMemory memory;memory.map(Arena,f.owned.data(),f.owned.size());memory.map(Global,f.globals.data(),f.globals.size());memory.map_const(0x596000,f.iat.data(),f.iat.size());
 outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(nullptr,0)};
 PcRaceContext context{memory,matrices,[&](const PcRaceCall& k)->unsigned{
  Trace row{k.pc,0,0,0,0,0};for(unsigned i=0;i<k.argc&&i<5;++i)row[i+1]=k.args[i];
  if(k.pc==Service){check(k.argc==4,"SetFilePointer ABI");trace.push_back(row);return 0xffffffff;}
  if(k.pc==Service+64){check(k.argc==5,"ReadFile ABI");check(memory.mapped(k.args[3],4)&&memory.u32(k.args[3])==0,"bytesRead is writable and initialized");row[4]=0;trace.push_back(row);
   check(k.args[2]==f.count*2048&&k.args[1]==Buffer,"sector count and destination");memory.put32(k.args[3],f.transferred());for(unsigned i=0;i<f.transferred();++i)memory.put8(Buffer+i,std::uint8_t(i*31+f.id*7+53));return f.mode<3?1:0;
  }
  if(k.pc==Service+128){check(k.argc==0,"GetLastError ABI");trace.push_back(row);return f.mode==4?997:5;}
  throw std::runtime_error("unserved callee in sector read");
 }};
 PcRaceCall k{};k.pc=f.root?0x4242f0:0x423160;k.argc=4;k.args[0]=Buffer;k.args[1]=f.offset;k.args[2]=f.count;k.args[3]=f.live?Owner:0;unsigned r{};check(bulk_native_call(context,BulkEnv{},k,r),"sector caller native binding");return r;
}
void verify(const Fixture& before,const Fixture& after,const std::vector<Trace>& trace,unsigned result){
 check(result==before.expected(),"transferred byte count or null owner result");auto expected=before;
 std::vector<Trace> ledger;
 if(before.live){outrun::driving::Bytes g(expected.globals.data(),expected.globals.size());g.put32(0xcc,before.offset<<11);g.put32(0xd0,0);g.put32(0xd4,0);
  for(unsigned i=0;i<before.transferred();++i)expected.owned[0x1000+i]=std::uint8_t(i*31+before.id*7+53);
  ledger.push_back({Service,0xabc01234,before.origin,0,0,0});ledger.push_back({Service+64,0xabc01234,Buffer,before.count*2048,0,0x955ac4});if(before.mode>=3)ledger.push_back({Service+128,0,0,0,0,0});
 }
 check(after.owned==expected.owned,"only API-transferred output bytes changed, including guards");check(after.globals==expected.globals,"OVERLAPPED offset, high word and event fields");check(trace==ledger,"complete Win32 callback arguments and order");
}
}
int main(){try{using namespace sector_io_fixture;unsigned id=0;for(unsigned root=0;root<2;++root)for(unsigned live=0;live<2;++live)for(unsigned mode=0;mode<5;++mode)for(unsigned count=0;count<4;++count)for(unsigned off=0;off<8;++off)for(unsigned org=0;org<4;++org,++id){Fixture initial(root,live,mode,count,off,org,id),f=initial;std::vector<Trace> trace;auto r=execute(f,trace);verify(initial,f,trace,r);}check(id==2560,"complete sector corpus");std::printf("bulk sector I/O: %u checks passed (%u cases)\n",checks,id);return 0;}catch(const std::exception& e){std::fprintf(stderr,"bulk sector I/O: %s\n",e.what());return 1;}}
