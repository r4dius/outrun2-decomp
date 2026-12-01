#include "platform/bulk_native.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>
namespace file_close_fixture {
using namespace outrun::platform;
constexpr unsigned Arena=0x17000000,Service=Arena+0xf000,Event=0xabc09999,LookupSem=0xabc00001,FreeSem=0xabc00002;
using Trace=std::array<std::uint32_t,5>;
unsigned checks{};
void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
struct Fixture {
    std::array<std::uint8_t,0x4000> owned{};
    std::array<std::uint8_t,0x1000> globals{},iat{};
    unsigned length,target,mask,handle,file,buffer;
    Fixture(unsigned n,unsigned t,unsigned flags):length(n),target(t),mask(flags),handle(Arena+0x100+16*t),file(Arena+0x1000+0x80*t),buffer((flags+n+t)%32){
        outrun::driving::Bytes m(owned.data(),owned.size()),g(globals.data(),globals.size()),i(iat.data(),iat.size());
        if(t==n)handle=Arena+0x900;
        g.put32(0xa60,n?Arena+0x100:0);g.put32(0xa64,flags&1?LookupSem:0);g.put32(0xa7c,Arena+0x3000);g.put32(0xa80,flags&4?FreeSem:0);g.put32(0xab8,Arena+0x2800);g.put32(0xabc,~0u);
        for(unsigned k=0;k<n;++k){const auto node=0x100+16*k,f=0x1000+0x80*k;
            m.put32(node,Arena+f);m.put32(node+4,k+1<n?Arena+node+16:0);m.put32(f+0x1c,flags&16?1:0);m.put32(f+0x2c,Arena+0x2000);m.put32(f+0x28,flags&64?Arena+0x2800+((flags+n+k)%32)*0x38:0);}
        m.put32(0x2010,flags&32?Service+256:0);
        i.put32(0x114,Service);i.put32(0x11c,Service+64);i.put32(0x118,Service+128);i.put32(0xec,Service+192);
    }
    bool removed()const{return target<length&&!((mask&1)&&(mask&2));}
    unsigned expected_return()const{return removed()?0:0xffffffffu;}
};
std::uint32_t execute(Fixture& f,std::vector<Trace>& trace){
    PcRaceMemory memory;memory.map(Arena,f.owned.data(),f.owned.size());memory.map(0x955000,f.globals.data(),f.globals.size());memory.map_const(0x596000,f.iat.data(),f.iat.size());
    outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(nullptr,0)};
    PcRaceContext context{memory,matrices,[&](const PcRaceCall& k)->std::uint32_t{
        Trace row{k.pc,0,0,0,0};for(unsigned i=0;i<k.argc&&i<4;++i)row[i+1]=k.args[i];trace.push_back(row);
        if(k.pc==Service){
            check(k.argc==2&&k.args[1]==0xffffffffu,"wait uses the original infinite timeout");
            if(k.args[0]==Event){check(memory.u32(f.file+0x20)==Event,"pending close publishes its event before waiting");memory.put32(f.file+0x1c,0);return 0;}
            if(k.args[0]==LookupSem)return f.mask&2?0xffffffffu:0u;
            if(k.args[0]==FreeSem)return f.mask&8?0xffffffffu:0u;
            throw std::runtime_error("unknown semaphore");
        }
        if(k.pc==Service+64){check(k.argc==3&&k.args[1]==1&&k.args[2]==0,"release semaphore arguments");return k.args[0]?1:0;}
        if(k.pc==Service+128){check(k.argc==4&&k.args[0]==0&&k.args[1]==0&&k.args[2]==1&&k.args[3]==0,"pending close creates the original auto-reset signaled event");return Event;}
        if(k.pc==Service+192){check(k.argc==1&&k.args[0]==Event,"only the created event is closed");return 1;}
        if(k.pc==Service+256){check(k.argc==1&&k.args[0]==f.file,"close callback receives the selected node payload");return 0;}
        throw std::runtime_error("unserved callee in native file close");
    }};
    PcRaceCall call{};call.pc=0x423bd0;call.argc=1;call.args[0]=f.handle;unsigned result{};check(bulk_native_call(context,BulkEnv{},call,result),"native close caller exists");return result;
}
void verify(Fixture& f,const std::vector<Trace>& trace,unsigned result){
    check(result==f.expected_return(),"close result follows lookup success");outrun::driving::Bytes m(f.owned.data(),f.owned.size()),g(f.globals.data(),f.globals.size());
    std::vector<unsigned> active;unsigned node=g.u32(0xa60);
    while(node){check(active.size()<f.length,"active list remains acyclic");active.push_back(node);node=m.u32(node-Arena+4);}
    std::vector<unsigned> expected;for(unsigned i=0;i<f.length;++i)if(!f.removed()||i!=f.target)expected.push_back(Arena+0x100+16*i);check(active==expected,"exactly the selected live node is unlinked");
    const bool returned=f.removed()&&!((f.mask&4)&&(f.mask&8));
    check(g.u32(0xa7c)==(returned?f.handle:Arena+0x3000),"free-pool lock failure does not invent successful insertion");
    if(f.removed())check(m.u32(f.handle-Arena+4)==(returned?Arena+0x3000:0),"unlinked next pointer and free-list link are correct");
    check(g.u32(0xabc)==(f.removed()&&(f.mask&64)?~(1u<<f.buffer):~0u),"only the selected buffer bit is cleared");
    unsigned closes=0,events=0;for(const auto& row:trace){closes+=row[0]==Service+256;events+=row[0]==Service+128;}
    check(closes==unsigned(f.removed()&&(f.mask&32)),"backend close runs exactly once for a found file with a callback");
    check(events==unsigned(f.removed()&&(f.mask&16)),"only a pending read requires an event");
    if(f.removed())check(m.u32(f.file-Arena+0x20)==0,"temporary wait event is cleared after close");
}
}
int main(){try{
    using namespace file_close_fixture;
    const auto regs=outrun::platform::bulk_native_reg_list();check(std::find(regs.begin(),regs.end(),0x4243c0)!=regs.end(),"file lookup declares its EDI node argument");
    unsigned cases=0;
    for(unsigned n=0;n<=4;++n)for(unsigned target=0;target<=n;++target)for(unsigned mask=0;mask<128;++mask){Fixture f(n,target,mask);std::vector<Trace> trace;auto result=execute(f,trace);verify(f,trace,result);++cases;}
    check(cases==1920,"complete bounded close corpus executed");
    std::printf("bulk file close: %u checks passed (%u cases)\n",checks,cases);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"bulk file close: %s\n",e.what());return 1;}}
