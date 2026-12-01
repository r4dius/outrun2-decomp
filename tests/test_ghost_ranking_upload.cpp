// Mode 33 ranking upload (49D4A0): END's 467A50 / 466DD0 answers. Their ghost .bss
// (7F92B8, 7F9224, 7F9228, 7F92C4) belongs to the ghost module; asked in END memory the
// bulk ports fault on their first read. The ghost module also answers their callees
// 465EC0, 4675F0, 449A60 and 449A80. The record checks use an independent bitwise
// CRC-16/CCITT, not the EXE table the port reads.
#include "platform/native_runtime.hpp"
#include "platform/race_end_runtime.hpp"
#include "platform/race_ghosts_runtime.hpp"
#include "system/exe_image.hpp"
#include "enhancements/tweaks.hpp"
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
using namespace outrun::platform;
namespace {
unsigned checks=0;
void require(bool v,const std::string& why){++checks;if(!v)throw std::runtime_error(why);}
std::string hex(std::uint32_t v){char b[16];std::snprintf(b,sizeof b,"%X",v);return b;}
void put32(std::vector<std::uint8_t>& b,std::size_t o,std::uint32_t v){for(unsigned i=0;i<4;++i)b[o+i]=std::uint8_t(v>>(8*i));}
std::uint32_t get32(const std::vector<std::uint8_t>& b,std::size_t o){return std::uint32_t(b[o])|std::uint32_t(b[o+1])<<8|std::uint32_t(b[o+2])<<16|std::uint32_t(b[o+3])<<24;}
void set_bss(NativeGhostRuntime& g,std::uint32_t a,std::uint32_t v){put32(g.state.block,a-PcGhostState::BlockBase,v);}
std::uint32_t bss(const NativeGhostRuntime& g,std::uint32_t a){return get32(g.state.block,a-PcGhostState::BlockBase);}
std::uint16_t crc16(const std::uint8_t* p,std::size_t n){   // poly 1021, init FFFF, MSB first
    std::uint32_t c=0xffffu;
    for(std::size_t i=0;i<n;++i){c^=std::uint32_t(p[i])<<8;for(unsigned b=0;b<8;++b)c=(c&0x8000u)?((c<<1)^0x1021u):(c<<1);c&=0xffffu;}
    return std::uint16_t(c);
}
constexpr std::uint32_t Tag=0x544f484eu,Code=0x41u;   // "NHOT"; 48B320 = [656234] >= 0x3C (48B350 false)
std::uint32_t end_call(NativeRuntimeContext& c,std::uint32_t pc){
    std::uint32_t r=~0u;
    const bool ok=native_race_end_context_run(c,[&](PcRaceContext& ctx){PcRaceCall k{};k.pc=pc;r=ctx.service(k);});
    const auto& e=native_race_end(c);
    require(ok&&!e.fault,"END must answer "+hex(pc)+" (END fault "+hex(e.fault)+": "+e.error+"; ghost fault "+
        hex(c.race_ghosts?c.race_ghosts->fault:0)+": "+(c.race_ghosts?c.race_ghosts->error:std::string())+")");
    return r;
}
// 466DD0: a downloaded ghost (7F92B8) whose block 7F9224 carries the tag at +13958 is copied to
// the work record 7F9228, then 4665E0 (AX = 48B320) writes name / tag / colour / size / CRC.
void downloaded_ghost(){
    auto c=std::make_unique<NativeRuntimeContext>();auto& g=native_race_ghosts(*c);
    c->start_mode.frontend_prepare.output_code_656234=Code;
    const std::uint32_t work_at=GhostHeapBase,block_at=GhostHeapBase+GhostHeapWindow;
    g.heap[work_at].assign(PcGhostRecordBytes,0xcdu);
    auto& block=g.heap[block_at];block.assign(0x13958u+PcGhostRecordBytes,0);
    std::vector<std::uint8_t> rec(PcGhostRecordBytes);
    for(std::size_t i=0;i<rec.size();++i)rec[i]=std::uint8_t(i*29u+7u);
    put32(rec,0,Tag);put32(rec,0xf8,2);rec[0x120]=1;rec[0x13c]=0;   // samples 0x1C + 8: length 0x144
    std::copy(rec.begin(),rec.end(),block.begin()+0x13958);
    g.next_block=GhostHeapBase+2u*GhostHeapWindow;
    set_bss(g,0x7f92b8u,1);set_bss(g,0x7f9224u,block_at);set_bss(g,0x7f9228u,work_at);set_bss(g,0x7f92c4u,1);
    const std::uint32_t r=end_call(*c,0x466dd0u);
    require((r&0xffu)==1u,"466DD0 returns AL = 1");
    require(!g.fault,"ghost module latched no fault: "+g.error);
    auto expect=rec;
    expect[0x104]=0;                       // 830C10 without a session: the empty name (its NUL)
    expect[0x11d]=std::uint8_t(Code);      // colour = AX from 48B320
    put32(expect,0x100,0x144u);
    auto sum=expect;put32(sum,0xfc,0xffffu);
    put32(expect,0xfc,crc16(sum.data(),0x144u));
    require(g.heap.count(work_at)&&g.heap[work_at]==expect,"work record: copied block, name, tag, colour, size 0x144, CRC");
    require(bss(g,0x7f92c4u)==0u,"7F92C4 cleared");
    require(g.heap.size()==2u,"the 0x9E00 checksum buffer is freed");
}
// 467A50 with no recorded packets (7F8EF4 = 0): 4675F0 returns at once, 4664B0 returns on +F8 = 0;
// 7F92C4 is cleared and AL = 1.
void no_packets(){
    auto c=std::make_unique<NativeRuntimeContext>();auto& g=native_race_ghosts(*c);
    c->start_mode.frontend_prepare.output_code_656234=Code;
    const std::uint32_t work_at=GhostHeapBase;
    auto& work=g.heap[work_at];work.assign(PcGhostRecordBytes,0);
    for(std::size_t i=0;i<work.size();++i)work[i]=std::uint8_t(i*13u+3u);
    put32(work,0xf8,0);
    const auto before=work;
    g.next_block=GhostHeapBase+GhostHeapWindow;
    set_bss(g,0x7f92b8u,0);set_bss(g,0x7f8ef4u,0);set_bss(g,0x7f8ef8u,0);set_bss(g,0x7f9228u,work_at);set_bss(g,0x7f92c4u,1);
    const std::uint32_t r=end_call(*c,0x467a50u);
    require((r&0xffu)==1u,"467A50 returns AL = 1");
    require(!g.fault,"ghost module latched no fault: "+g.error);
    require(g.heap[work_at]==before,"no packets: the work record is left as it was");
    require(bss(g,0x7f92c4u)==0u,"7F92C4 cleared");
}
}
int main(){try{
    if(!exe_image_autoload())throw std::runtime_error("owned reference image required");
    for(unsigned t=0;t<unsigned(outrun::enhancements::Tweak::Count);++t)outrun::enhancements::set_tweak(outrun::enhancements::Tweak(t),false);
    unsigned failures=0;
    for(auto* f:{&downloaded_ghost,&no_packets})try{f();}catch(const std::exception& e){++failures;std::fprintf(stderr,"ghost ranking upload: %s\n",e.what());}
    std::printf("Ghost ranking upload route: %u checks, 2 cases, %u failures\n",checks,failures);return failures?1:0;
}catch(const std::exception& e){std::fprintf(stderr,"ghost ranking upload: %s\n",e.what());return 1;}}
