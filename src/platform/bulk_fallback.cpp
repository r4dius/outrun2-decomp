#include "platform/bulk_fallback.hpp"
#include "system/fault_log.hpp"
#include "platform/bulk_native.hpp"
#include <cstring>
#include <map>
#include <string>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>
namespace outrun::platform {
#if defined(OR2_NO_BULK)||defined(OR2_NO_TRANSLATIONS)
// Built without bulk_tr.cpp (NOBULK=1, or no translations at all): no function is translated in bulk.
const TranslatedFunction bulk_functions[]={{0,nullptr}};
const TranslatedCodeData bulk_code_data[]={{0,0,nullptr}};
#else
extern const TranslatedFunction bulk_functions[];
extern const TranslatedCodeData bulk_code_data[];
#endif
namespace {
// RET n of the functions a translated call can reach as a native service (stdcall / thiscall
// callees pop their arguments): tools/x86tr/pops_table.py.
const TranslatedPops bulk_pops[]={
#include "platform/bulk_pops.inc"
{0,0}};
const TranslatedModule& module_without_state(){
    static const TranslatedModule m{bulk_functions,bulk_pops,{},nullptr,nullptr,nullptr,bulk_code_data};
    return m;
}
}
extern const TranslatedFunction requests_functions[];
extern const TranslatedCodeData requests_code_data[];
// The ported callees of the C2C request manager's code that touch no .data / .bss (matrix
// leaves, vector math, the 449xxx geometry helpers: work/requests/pure.py) and the manager's
// functions the bulk set lacks (4FBBB0), translated (requests_tr.cpp): the `next` of its callers.
const TranslatedModule& bulk_pure_callees(){
    static const TranslatedModule m{requests_functions,nullptr,{},nullptr,nullptr,nullptr,requests_code_data};
    return m;
}
const TranslatedPops* bulk_pops_table(){return bulk_pops;}
std::uint32_t bulk_callee_pops(std::uint32_t pc){
    for(const auto* p=bulk_pops;p->pc;++p)if(p->pc==pc)return p->bytes;
    return 0u;
}
BulkStats& bulk_stats(){static BulkStats s;return s;}
bool bulk_in_module(std::uint32_t pc){return translated_has(module_without_state(),pc);}
bool bulk_translated(std::uint32_t pc){return bulk_in_module(pc)||bulk_native_has(pc);}
namespace {
// OR2_BULK_DIFF=1 or PC[,PC..] (hex): the native port checked against the translation.
bool bulk_diff_selected(std::uint32_t pc){
    static const char* env=std::getenv("OR2_BULK_DIFF");
    if(!env)return false;
    static const unsigned every=std::getenv("OR2_BULK_DIFF_EVERY")?unsigned(std::strtoul(std::getenv("OR2_BULK_DIFF_EVERY"),nullptr,10)):0u;
    static std::map<std::uint32_t,unsigned> calls;
    char hex[16];std::snprintf(hex,sizeof hex,"%x",pc);
    if(!(std::string(env)=="1"||(","+std::string(env)+",").find(","+std::string(hex)+",")!=std::string::npos))return false;
    return every?(calls[pc]++%every)==0u:calls[pc]++<300u;
}
}
namespace {BulkNetworkHook network_hook{};}
void bulk_set_network_hook(BulkNetworkHook hook){network_hook=hook;}
std::uint32_t bulk_call(PcRaceMemory& m,const PcRaceService& service,const PcRaceCall& k,
                        driving::PcMatrixStack* matrices,std::uint32_t* crt_random,const TranslatedModule* next){
    if(bulk_native_has(k.pc)){   // the native port (bulk_native.cpp)
        static std::array<std::uint8_t,64u*64u> arena{};
        static driving::PcMatrixStack none{driving::Bytes(arena.data(),arena.size()),0,0,64};
        PcRaceContext ctx{m,matrices?*matrices:none,service,nullptr};
        // Result sequence: 44FCC0, 43DB00 and 47F1E0 use their existing owners.
        // The standalone 49F510 entry also needs the owner-backed record reset.
        const auto service_first=k.pc==0x4b7d20u?
            +[](std::uint32_t pc){return pc==0x44fcc0u||pc==0x43db00u||pc==0x47f1e0u;}:
            k.pc==0x49f510u?+[](std::uint32_t pc){return pc==0x47f1e0u;}:nullptr;
        const BulkEnv env{matrices,crt_random,next,service_first};
        // OR2_BULK_NATIVE_LOG: each native fallback's first call (work/audit/shadow_writes.py).
        {static const bool log=std::getenv("OR2_BULK_NATIVE_LOG")!=nullptr;
         if(log){static std::map<std::uint32_t,bool> said;if(!said[k.pc]){said[k.pc]=true;std::fprintf(stderr,"[bulk-native] first call %06X\n",k.pc);}}}
        if(!bulk_in_module(k.pc)||!bulk_diff_selected(k.pc)){std::uint32_t r{};
            if(bulk_native_call(ctx,env,k,r)){if(bulk_native_st0(k.pc))translated_note_st0(r);return r;}}
        else{
            std::uint32_t native{},translated{};
            char name[32];std::snprintf(name,sizeof name,"[bulkdiff] %06X",k.pc);
            RaceDiffOptions o;o.replay=true;
            const bool same=race_diff_run(ctx,name,
                [&](PcRaceContext& c){translated=bulk_call_translated(c.m,c.service,k,matrices,crt_random,next);if(bulk_native_st0(k.pc))translated=translated_last_st0();},
                [&](PcRaceContext& c){(void)bulk_native_call(c,env,k,native);},o);
            if(native!=translated){std::fprintf(stderr,"%s EAX native %08X translated %08X\n",name,native,translated);}
            else if(same){static std::map<std::uint32_t,bool> said;if(!said[k.pc]){said[k.pc]=true;std::fprintf(stderr,"%s native = translated\n",name);}}
            return native;
        }
    }
    {std::uint32_t r=k.eax;if(network_hook&&network_hook(m,service,k,r))return r;}   // a network function's port
    return bulk_call_translated(m,service,k,matrices,crt_random,next);
}
std::uint32_t bulk_call_translated(PcRaceMemory& m,const PcRaceService& service,const PcRaceCall& k,
                        driving::PcMatrixStack* matrices,std::uint32_t* crt_random,const TranslatedModule* next){
    TranslatedModule module=module_without_state();
    module.matrices=matrices;module.crt_random=crt_random;module.next=next;
    // A thread block for FS: (the SEH frames of the C++ code: mov eax,fs:[0] ... mov fs:[0],esp).
    static std::array<std::uint32_t,16> tib{0xffffffffu};
    constexpr std::uint32_t BulkTibBase=0x0efb8000u;
    module.fs_base=BulkTibBase;
    const auto tib_mark=m.mark();
    if(!m.mapped(BulkTibBase,4))m.map(BulkTibBase,reinterpret_cast<std::uint8_t*>(tib.data()),tib.size()*4u);
    struct Unmap{PcRaceMemory& m;std::size_t mark;~Unmap(){m.release(mark);}} unmap{m,tib_mark};
    auto& st=bulk_stats();
    if(st.calls[k.pc]==0u){   // once per address
        std::fprintf(stderr,"[bulk] first call %06X (translated fallback: to port)\n",k.pc);
        fault_log("translated fallback reached: %06X",k.pc);}
    ++st.calls[k.pc];
    const std::vector<std::uint32_t> args(k.args.begin(),k.args.begin()+std::min<std::size_t>(k.argc,k.args.size()));
    // Callees ported natively and not translated (bulk.txt keeps only the unported functions):
    // answered by their ports (x87 results as float bits, pushed as ST0 through
    // translated_returns_st0), not by the services.
    PcRaceService routed=[&](const PcRaceCall& c)->std::uint32_t{
        if(bulk_native_has(c.pc)&&!bulk_in_module(c.pc)){
            static std::array<std::uint8_t,64u*64u> arena{};
            static driving::PcMatrixStack none{driving::Bytes(arena.data(),arena.size()),0,0,64};
            PcRaceContext ctx{m,matrices?*matrices:none,service,nullptr};
            const BulkEnv env{matrices,crt_random,next};
            std::uint32_t r{};if(bulk_native_call(ctx,env,c,r))return r;}
        return service(c);};
    const std::uint32_t seh_head=tib[0];   // a fault unwinds past the frames the translation linked: the chain head is put back
    try{return translated_call_list(m,routed,module,k.pc,TranslatedRegisters{k.eax,k.ecx,k.edx,k.ebx,k.esi,k.edi},args);}
    catch(...){
        tib[0]=seh_head;
        if(std::getenv("OR2_BULK_DEBUG")&&st.faults[k.pc]==0u)std::fprintf(stderr,"[bulk] %06X faulted\n",k.pc);
        ++st.faults[k.pc];throw;}
}
}
