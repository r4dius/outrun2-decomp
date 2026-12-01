// Synthetic byte patterns test storage/view identity;
// no QHOT validity, original record producer, playback or trajectory is claimed.
#include "platform/native_runtime.hpp"
#include "platform/race_end_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include "platform/race_ghosts_runtime.hpp"
#include "platform/bulk_fallback.hpp"
#include "system/exe_image.hpp"
#include "enhancements/tweaks.hpp"
#include <array>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>

#ifndef OR2_INLINE_OWNER_AFTER
#define OR2_INLINE_OWNER_AFTER 1
#endif
using namespace outrun;
using namespace outrun::platform;
namespace {
constexpr unsigned Base=0x83db70,End=0x841ac0,Bytes=0xfd4;
unsigned checks;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
using Body=std::function<void(PcRaceContext&)>;
bool context(NativeRuntimeContext& c,bool traffic,const Body& body){
    return traffic?native_race_traffic_context_run(c,body):native_race_end_context_run(c,body);
}
unsigned source_address(PcRaceContext& ctx,unsigned slot){
    PcRaceCall k{};k.pc=0x49f830;k.argc=1;k.args[0]=slot;
    return bulk_call(ctx.m,ctx.service,k,&ctx.matrices,nullptr,&bulk_pure_callees());
}
void source_copy(PcRaceContext& ctx,unsigned dst,unsigned src,unsigned n){
    PcRaceCall k{};k.pc=0x449a60;k.argc=3;k.args[0]=dst;k.args[1]=src;k.args[2]=n;
    (void)bulk_call(ctx.m,ctx.service,k,&ctx.matrices,nullptr,&bulk_pure_callees());
}
void healthy_context_initial(bool traffic){
    auto c=std::make_unique<NativeRuntimeContext>();auto owner=std::make_shared<NativeGhostRuntime>();c->race_ghosts=owner;
    bool completed=false;const auto before_block=owner->records.block;const auto before_tail=owner->records.tail;
    const bool ok=context(*c,traffic,[&](PcRaceContext& ctx){
        for(unsigned slot=0;slot<4;++slot){
            const auto at=source_address(ctx,slot);check(at==Base+slot*Bytes,"real49F830 arithmetic");
            check(ctx.m.u8(at+0x28)==0&&ctx.m.u8(at+0x31)==0,"actual context reads initial inline fields");
        }
        completed=true;
    });
#if OR2_INLINE_OWNER_AFTER
    check(ok&&completed,"after: real context initial reads complete");
#else
    check(!ok&&!completed,"before: actual inline field read is unmapped");
#endif
    check(owner->records.block==before_block&&owner->records.tail==before_tail,"reading inline does not alter decoder or tail");
    check(c->race_ghosts==owner,"context does not replace actual existing owner");
}
void independent_no_owner_or_fault(bool traffic,bool fault){
    auto c=std::make_unique<NativeRuntimeContext>();
    if(fault){c->race_ghosts=std::make_shared<NativeGhostRuntime>();c->race_ghosts->fault=0x12345678;}
    const auto prior=c->race_ghosts;bool completed=false;
    const bool ok=context(*c,traffic,[&](PcRaceContext& ctx){
        check(!ctx.m.mapped(Base,4),"absent/faulted owner never mapped inline");
        if(traffic)check(source_address(ctx,3)==Base+3*Bytes,"unrelated source arithmetic needs no inline owner");
        else {PcRaceCall call{};call.pc=0x49eed0;(void)ctx.service(call);}
        completed=true; // Real getter/arithmetic, no fabricated body.
    });
    check(ok&&completed,"unrelated source query remains usable");
    check(c->race_ghosts==prior,"unrelated query creates/replaces no records owner");
    if(fault)check(prior->fault==0x12345678,"latched owner fault not reset");
}
#if OR2_INLINE_OWNER_AFTER
void overlap_guards(){
    PcRecordState owner;PcRaceMemory memory;
    owner.map_inline(memory);const auto mark=memory.mark();owner.map_inline(memory);
    check(memory.mark()==mark,"identical full view reused without duplicate region");
    PcRaceMemory second;owner.map_inline(second);
    memory.put8(Base+0x28,0x6b);check(second.u8(Base+0x28)==0x6b,"two views alias one backing");
    std::array<unsigned char,8> foreign{};PcRaceMemory incompatible;incompatible.map(Base+8,foreign.data(),foreign.size());
    const auto bad_mark=incompatible.mark();bool rejected=false;
    try{owner.map_inline(incompatible);}catch(const std::invalid_argument&){rejected=true;}
    check(rejected&&incompatible.mark()==bad_mark,"foreign overlap rejected before any added view");
    PcRaceMemory ro;ro.map_const(Base,owner.inline_records.data(),owner.inline_records.size());
    const auto ro_mark=ro.mark();rejected=false;
    try{owner.map_inline(ro);}catch(const std::invalid_argument&){rejected=true;}
    check(rejected&&ro.mark()==ro_mark,"same backing readonly rejected before added view");
    PcRaceMemory partial;partial.map(Base+Bytes,owner.inline_records.data()+Bytes,Bytes);
    owner.map_inline(partial);check(partial.at(Base,End-Base)==owner.inline_records.data(),"compatible partial overlap accepts complete authoritative view");
}
void cross_context_source_copy(){
    auto c=std::make_unique<NativeRuntimeContext>();auto owner=std::make_shared<NativeGhostRuntime>();c->race_ghosts=owner;
    std::array<unsigned char,Bytes> synthetic{};
    for(unsigned i=0;i<Bytes;++i)synthetic[i]=static_cast<unsigned char>(0x29+i*17);
    constexpr unsigned Source=0x0cff0000; // Declared synthetic test buffer, never original state.
    bool copied=false;
    check(context(*c,false,[&](PcRaceContext& ctx){
        ctx.m.map(Source,synthetic.data(),synthetic.size());source_copy(ctx,source_address(ctx,0),Source,Bytes);copied=true;
    })&&copied,"END actual449A60 writes owner inline destination");
    check(context(*c,true,[&](PcRaceContext& ctx){
        for(unsigned i=0;i<Bytes;++i)check(ctx.m.u8(Base+i)==synthetic[i],"TRAFFIC observes END previous-call writes");
        source_copy(ctx,source_address(ctx,1),source_address(ctx,0),Bytes);
    }),"TRAFFIC real449A60 uses same owner");
    check(context(*c,false,[&](PcRaceContext& ctx){
        for(unsigned i=0;i<Bytes;++i)check(ctx.m.u8(Base+Bytes+i)==synthetic[i],"successive END observes TRAFFIC writes");
    }),"successive END context completes");
    const auto before=owner->records.inline_records;
    check(context(*c,false,[&](PcRaceContext& ctx){PcRaceCall k{};k.pc=0x47f1e0;k.argc=1;k.args[0]=0;(void)ctx.service(k);}),"real47F1E0 decoder reset");
    check(owner->records.inline_records==before,"47F1E0 does not clear inline payload");
    native_records_release_47ed40(*c);
    check(owner->records.inline_records==before,"47ED40 heap-table release preserves inline payload");
}
void retained_lifetimes(){
    {
        auto c=std::make_unique<NativeRuntimeContext>();c->race_ghosts=std::make_shared<NativeGhostRuntime>();std::weak_ptr<NativeGhostRuntime> weak=c->race_ghosts;
        check(context(*c,false,[&](PcRaceContext& ctx){
            c->race_ghosts.reset();check(!weak.expired(),"END local pin retains owner after context slot reset");
            check(ctx.m.u8(Base)==0,"END mapping usable while retained");
            std::array<unsigned char,4> extra{};ctx.m.map(0x0cfe0000,extra.data(),extra.size());
            // No END-final release(mark) clears other body mappings. Extra is local to this body.
        }),"END owner-retention context completes");
        check(weak.expired(),"END pin ends only after local memory view lifetime");
    }
    {
        auto c=std::make_unique<NativeRuntimeContext>();c->race_ghosts=std::make_shared<NativeGhostRuntime>();std::weak_ptr<NativeGhostRuntime> weak=c->race_ghosts;
        check(context(*c,true,[&](PcRaceContext& ctx){check(ctx.m.u8(Base)==0,"TRAFFIC initial owner map");}),"TRAFFIC retention context completes");
        c->race_ghosts.reset();check(!weak.expired(),"persistent TRAFFIC memory retains actual owner");
        check(context(*c,true,[&](PcRaceContext& ctx){check(!ctx.m.mapped(Base,4),"next rebuild without owner removes inline view");}),"TRAFFIC clears old views before replacing pin");
        check(weak.expired(),"cleared TRAFFIC memory releases prior owner");
    }
}
#endif
}
int main(int argc,char** argv){try{
    const char* path=argc>1?argv[1]:std::getenv("OR2_EXE");check(path&&*path,"owned analysis image required");
    std::ifstream input(path,std::ios::binary);std::vector<unsigned char> pe(std::istreambuf_iterator<char>(input),{}),image;std::string error;
    check(exe_image_map_pe(pe,image,&error)&&exe_image_verify(image,&error),"owned image bytes verified");exe_image_install(std::move(image));
    for(unsigned i=0;i<unsigned(enhancements::Tweak::Count);++i)enhancements::set_tweak(enhancements::Tweak(i),false);enhancements::set_tweak_anisotropy(0);
    healthy_context_initial(false);healthy_context_initial(true);
    for(bool traffic:{false,true})for(bool fault:{false,true})independent_no_owner_or_fault(traffic,fault);
#if OR2_INLINE_OWNER_AFTER
    overlap_guards();cross_context_source_copy();retained_lifetimes();
#endif
    std::cout<<"inline storage/view proposal: "<<checks<<" checks; after="<<OR2_INLINE_OWNER_AFTER<<"; synthetic storage tests only\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
