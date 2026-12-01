#pragma once
#include "platform/bulk_native.hpp"
#include "platform/pc_network.hpp"
#include <array>
#include <cstring>
#include <vector>
#include <stdexcept>
namespace LookupFixture {
using namespace outrun::platform;
constexpr unsigned A=0x17000000,Owned=0x8000,Owner=0x98ab00,Name=A+0x2000,Host=A+0x2100,Manager=A+0x5000,Counted=A+0x6000,Handle=A+0x6200,HandleObject=A+0x6300,Listener=A+0x7000;
constexpr unsigned Bases[]={A,0x98a000,0x7d6000,0x830000,0x836000,0x627c30};
constexpr unsigned Sizes[]={Owned,0x2000,0x1000,0x1000,0x1000,0x20};
constexpr unsigned State=Owned+0x5000+0x20;
constexpr unsigned Vtable[]={0x430590,0x48f900,0x5802bb,0x435fd0,0x48f900,0x49a650,0x491900,0x435fd0};
struct Job{unsigned root,name,manager,equal,refs,fill,service,current;};
inline std::vector<Job>jobs(){std::vector<Job>q;for(unsigned root:{0x438af0u,0x4540a0u})for(unsigned name=0;name<4;++name)for(unsigned manager=0;manager<3;++manager)for(unsigned equal=0;equal<2;++equal)for(unsigned refs=0;refs<2;++refs)for(unsigned fill=0;fill<2;++fill)for(unsigned service=0;service<2;++service)for(unsigned current=0;current<2;++current)q.push_back({root,name,manager,equal,refs,fill,service,current});return q;}
inline const char* names[]={"","A","Niagara","123456789abcdef"};
inline const char* hosts[]={"","B","10.20.30.40","ABCDEFGHIJKLMNO"};
struct Fixture {
 Job j;std::array<unsigned char,State>data{};PcRaceMemory memory;
 Fixture(Job job):j(job){for(unsigned i=0;i<State;++i)data[i]=j.fill?0xa5:static_cast<unsigned char>(i*17+29);unsigned off=0;for(unsigned i=0;i<6;++i){memory.map(Bases[i],data.data()+off,Sizes[i]);off+=Sizes[i];}
  for(unsigned i=0;i<8;++i)memory.put32(0x627c30+i*4,Vtable[i]);auto text=[&](unsigned p,const char*s){do{memory.put8(p++,static_cast<unsigned char>(*s));}while(*s++);};text(Name,names[j.name]);text(Host,hosts[j.name]);text(Owner+0x34,j.equal?names[j.name]:"different");
  memory.put32(0x98a6fc,j.manager?Manager:0);memory.put32(Manager+8,j.manager==2?A+0x5100:0);memory.put32(Manager+0x90,31);memory.put32(Manager+0x94,0);memory.put32(Owner+0x2c,j.refs?Counted:0);memory.put32(Owner+0x30,j.refs?Handle:0);memory.put32(Counted+4,3);memory.put32(Handle,0xfedc1234);memory.put32(Handle+4,HandleObject);memory.put32(HandleObject+4,3);
  memory.put32(0x836130,j.service?2:7);memory.put32(0x836134,j.service?3:4);memory.put32(0x7d68b0,j.current?A+0x7200:0);memory.put32(0x98a65c,Listener);
  for(unsigned i=0;i<2;++i){auto p=Listener+i*0x40;memory.put32(p,0x627c30);memory.put32(p+4,0);memory.put32(p+8,0);memory.put32(p+0xc,0xffffffff);memory.put32(p+0x10,i?0:p+0x40);}
 }
 std::vector<unsigned char>snapshot()const{std::vector<unsigned char>b;for(unsigned i=0;i<6;++i){auto q=memory.bytes(Bases[i],Sizes[i]);b.insert(b.end(),q.data(),q.data()+q.size());}return b;}
 unsigned invoke(NativeRuntimeContext&runtime,unsigned&calls){outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(nullptr,0)};PcRaceContext c{memory,matrices,{}};c.service=[&](const PcRaceCall&k)->unsigned{if(k.pc!=0x435d60&&k.pc!=0x48f8e0&&k.pc!=0x4164f0&&k.pc!=0x525f80)throw std::runtime_error("unexpected outside call "+std::to_string(k.pc));unsigned r=k.eax;if(!native_network_call_on(runtime,memory,c.service,k,r))throw std::runtime_error("actual network helper missing");++calls;return r;};BulkEnv env;env.service_first=[](unsigned p){return p==0x435d60||p==0x48f8e0||p==0x4164f0||p==0x525f80;};PcRaceCall k{};k.pc=j.root;k.ecx=Owner;k.argc=2;k.args[0]=Name;k.args[1]=Host;unsigned r=0;if(!bulk_native_call(c,env,k,r))throw std::runtime_error("lookup root missing");return r;}
};
}
