// bulk_selftest [PC...]: each native port of bulk_native.cpp (or the PCs named) against its
// translated original (bulk_tr.cpp) on random module memory: the EXE image as a writable
// copy plus a random scratch whose words are mostly pointers into itself, random arguments
// (pointers into the scratch or small values), the services answered by a deterministic
// mock (the same answers for both runs, every call recorded). Compared: the result (ST0 as
// float bits for x87 returns), every byte of memory, the service calls, whether it threw.
// Needs OR2_EXE (the decompressed Steam EXE). Exit status 1 when a port differs.
// BULK_EQCOV=dir (coverage builds, -DOR2_TR_COVERAGE): the translated blocks of the equal trials
// only, then a coverage-guided search per entry (mutate the arguments, registers or the random
// memory of an input that reached new blocks, equal or both threw; keep the mutants that reach
// more; only equal runs count in the output; stop after
// BULK_EQCOV_STALL mutants with nothing new, default 512): dir/<PC>.eqcov, one hex block per line.
// A mutant whose effects differ is reported like a random trial.
#include "platform/bulk_native.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/bulk_fallback.hpp"
#include "system/exe_image.hpp"
#include "recomp/x86rt.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace outrun::platform {extern const TranslatedFunction bulkx_functions[],bulkref_functions[],bulkaudit_functions[];extern const TranslatedCodeData bulkref_code_data[],bulkaudit_code_data[];}   // tests/bulk_extra_tr.cpp, tests/bulk_ref_tr.cpp
using namespace outrun::platform;
namespace {
std::map<std::uint32_t,std::size_t> g_required_words; // proven RET n contract, not a guessed cdecl scan
std::map<std::uint32_t,std::size_t> g_callee_args;   // pc -> stack arguments of stdcall functions (BULK_POPS)
std::set<std::uint32_t> g_reg_args;   // ports reading EDX / EBX / ESI / EDI (bulk_native_regs)
// BULK_FILL=pc:arg:bytes,...: the mocked pc also writes `bytes` of small deterministic floats
// through its stack argument `arg` (an output a deep path needs). BULK_POKE=addr=word,...: 32-bit
// words stored into the world before each run (e.g. a tag the code checks).
struct Fill { unsigned arg,bytes; };
std::map<std::uint32_t,Fill> g_fills;
std::vector<std::pair<std::uint32_t,std::uint32_t>> g_pokes;
constexpr std::uint32_t ScratchBase=0x0d000000u,ScratchSize=0x40000u;
struct Rng { std::uint64_t s; std::uint32_t next(){s=s*6364136223846793005ull+1442695040888963407ull;return std::uint32_t(s>>33);} };
// Service calls compare on pc, ECX, EAX and the arguments both sides passed (a tail jump
// forwards the caller's whole stack; the translated side passes what its pops table says).
struct Call { std::uint32_t pc,ecx,eax; std::vector<std::uint32_t> args;
    // Addresses of stack locals differ (the translation's guest stack, the ports' frame stack):
    // compared as "a local".
    static std::uint32_t local(std::uint32_t v){
        const bool tr=v>=0x0ff00000u&&v<0x0ff10000u,nat=v>=0x0ef90000u&&v<0x0efa0000u;
        return tr||nat?0x5acc0000u:v;}
    bool operator==(const Call& o)const{
        // operator delete 5801A7 (and its jump 580C38): cdecl, reads no ECX (proof: work/decomp/port-only-review.md)
        const bool ecx_unread=pc==0x5801a7u||pc==0x580c38u;
        if(pc!=o.pc||(o.ecx&&!ecx_unread&&local(ecx)!=local(o.ecx)))return false;   // EAX, and ECX when the native call (o) passes none: registers cdecl callees ignore
        if(const auto it=g_required_words.find(pc);it!=g_required_words.end())
            if(args.size()<it->second||o.args.size()<it->second)return false;
        const std::size_t n=g_callee_args.count(pc)?g_callee_args.at(pc):~std::size_t(0);   // its argument count (stdcall, or read by a 0-pop callee)
        for(std::size_t i=0;i<args.size()&&i<o.args.size()&&i<n;++i)if(local(args[i])!=local(o.args[i]))return false;
        return true;} };
struct World {
    std::vector<std::uint8_t> image,scratch,stack;   // stack: the translated guest stack, zeroed per run (its stale words are callees' extra "arguments")
    std::array<std::uint8_t,64u*64u> arena{};
    outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(arena.data(),arena.size()),0,0,64};
    std::uint32_t crt{12345u};
    PcRaceMemory m;
    void build(const std::vector<std::uint8_t>& pristine,std::uint64_t seed){
        image=pristine;scratch.assign(ScratchSize,0);Rng r{seed};
        for(std::uint32_t k=0;k<ScratchSize;k+=4u){
            std::uint32_t v;const std::uint32_t kind=r.next()%8u;
            if(kind<4u)v=ScratchBase+(r.next()%(ScratchSize/4u))*4u;   // a pointer into the scratch
            else if(kind<6u)v=r.next()%16u;                             // a small value
            else if(kind<7u){float f=float(std::int32_t(r.next()%2000u)-1000)/16.f;std::memcpy(&v,&f,4);}
            else v=r.next();
            std::memcpy(scratch.data()+k,&v,4);
        }
        arena.fill(0);matrices.current_offset=0;matrices.depth=0;
        stack.assign(TranslatedStackSize,0);
        m.clear();m.map(ExeImageBase,image.data(),image.size());m.map(ScratchBase,scratch.data(),scratch.size());m.map(TranslatedStackBase,stack.data(),stack.size());
        for(const auto& [a,v]:g_pokes)if(m.mapped(a,4))m.put32(a,v);
    }
};
struct Outcome {
    std::uint32_t eax{};bool threw{};std::string error;std::vector<Call> calls;
    std::vector<std::uint8_t> image,scratch;
    std::array<std::uint8_t,64u*64u> matrix_arena{};
    std::uint32_t matrix_offset{},matrix_depth{};
};
std::map<std::uint32_t,std::uint32_t> g_unknown_pops;   // see the trial loop
bool g_stdcall_unknown=false;   // BULK_STDCALL=1: the port's indirect calls are stdcall (COM vtable slots); cdecl ones (423F40) leave it off
std::set<std::uint32_t> g_run,g_ignore;   // BULK_RUN=pc,...: callees run as their translated original on the native side
std::map<std::uint32_t,std::uint32_t> g_answers;   // BULK_ANSWER=pc=value,...: fixed mock answers (to reach deep paths)
// Originals of ports that bulk_tr.cpp does not translate (tests/bulk_extra_tr.cpp), chained.
// The bulk translation as it was before the ported functions left bulk.txt (tests/bulk_ref_tr.cpp):
// the reference the ports are compared with.
const TranslatedModule& ref_module(){static const TranslatedModule m{bulkref_functions,bulk_pops_table(),{},nullptr,nullptr,nullptr,bulkref_code_data};return m;}
const TranslatedModule& audit_module(){static const TranslatedModule m=[]{TranslatedModule t{bulkaudit_functions,bulk_pops_table(),{},nullptr,nullptr,nullptr,bulkaudit_code_data};t.next=&ref_module();return t;}();return m;}
const TranslatedModule& extra_module(){static const TranslatedModule m=[]{TranslatedModule t{bulkx_functions,bulk_pops_table()};t.next=&audit_module();return t;}();return m;}
std::uint32_t mock_answer(const PcRaceCall& k,std::size_t index){
    if(const auto it=g_answers.find(k.pc);it!=g_answers.end())return it->second;
    const std::uint32_t h=(k.pc*2654435761u^std::uint32_t(index)*40503u)*16777619u;
    switch(h%4u){case 0:return 0u;case 1:return 1u;case 2:return ScratchBase+(h%(ScratchSize/4u))*4u;default:return h;}
}
std::vector<std::uint32_t>* g_blocks{};   // BULK_EQCOV: the translated run's blocks
// BULK_VARIADIC=pc:i,... (default 48EE80:1, the text box print over 580265 _vsnprintf): a printf-like
// service whose format is stack argument i; its call compares only the arguments up to the format
// and the words the format's conversions read (%f / %e / %g / %ll.. two, '*' one more), not the
// stale stack words after them.
std::map<std::uint32_t,std::size_t> g_variadic{{0x48ee80u,1u}};
std::size_t format_words(const PcRaceMemory& m,std::uint32_t fmt){
    std::size_t n=0;
    for(std::uint32_t i=0;i<0x400u&&m.mapped(fmt+i,1);++i){
        if(m.u8(fmt+i)==0)break;
        if(m.u8(fmt+i)!='%')continue;
        ++i;bool wide=false;
        for(;i<0x400u&&m.mapped(fmt+i,1);++i){
            const char ch=char(m.u8(fmt+i));
            if(ch=='%')break;                      // %% prints a percent sign
            if(ch=='*'){++n;continue;}
            if(ch=='l'&&m.mapped(fmt+i+1,1)&&m.u8(fmt+i+1)=='l'){wide=true;++i;continue;}
            if(ch=='I'&&m.mapped(fmt+i+2,1)&&m.u8(fmt+i+1)=='6'&&m.u8(fmt+i+2)=='4'){wide=true;i+=2;continue;}
            if(std::strchr("-+ #0123456789.hlLwI",ch)&&ch)continue;
            if(ch==0){--i;break;}
            n+=(wide||std::strchr("eEfgGaA",ch))?2u:1u;break;
        }
    }
    return n;
}
Outcome run(World& w,const PcRaceCall& k,bool native){
    Outcome o;
    PcRaceService service=[&](const PcRaceCall& c)->std::uint32_t{
        // BULK_RUN: a callee the native port reaches as a service (a forwarded jump target, a
        // register-argument callee) that the reference translates inline: run its translated
        // original here too, so both sides execute the same code for it (not a logged call).
        if(native&&g_run.count(c.pc))return bulk_call_translated(w.m,service,c,&w.matrices,&w.crt,&extra_module());
        if(g_ignore.count(c.pc))return 0u;   // BULK_IGNORE: a side effect outside the compared state (the CRT math error handler 58CC6C: errno)
        Call r{c.pc,c.ecx,c.eax,{}};for(unsigned i=0;i<c.argc&&i<c.args.size();++i)r.args.push_back(c.args[i]);
        if(const auto v=g_variadic.find(c.pc);v!=g_variadic.end()&&v->second<r.args.size())   // printf-like: the words its format reads
            r.args.resize(std::min<std::size_t>(r.args.size(),v->second+1u+format_words(w.m,r.args[v->second])));
        o.calls.push_back(r);if(o.calls.size()>4000u)throw std::runtime_error("bulk_selftest: more than 4000 service calls");
        if(const auto it=g_fills.find(c.pc);it!=g_fills.end()&&it->second.arg<c.args.size()){
            const std::uint32_t at=c.args[it->second.arg];
            if(w.m.mapped(at,it->second.bytes))for(std::uint32_t j=0;j+4u<=it->second.bytes;j+=4u){
                const std::uint32_t h=(c.pc*2654435761u^std::uint32_t(o.calls.size()*131u+j))*16777619u;
                w.m.putf(at+j,float(std::int32_t(h%4000u)-2000)/32.f);}}
        return mock_answer(c,o.calls.size());};
    // These renderer roots implement/reset the original global matrix stack.
    // Give both sides that same PC-owned stack, instead of one native arena
    // versus one guest-global stack with different pointer arguments/stores.
    const bool global_stack=k.pc==0x409bb0u||k.pc==0x405f00u;
    try{
        if(native){PcRaceContext ctx{w.m,w.matrices,service,nullptr};const BulkEnv env{global_stack?nullptr:&w.matrices,&w.crt,nullptr,[](std::uint32_t pc){return g_run.count(pc)!=0;}};
            if(!bulk_native_call(ctx,env,k,o.eax)){o.threw=true;o.error="no native port";}}
        else{if(g_blocks){g_blocks->clear();or2x86::tr_coverage_trial(g_blocks);}
            o.eax=bulk_call_translated(w.m,service,k,global_stack?nullptr:&w.matrices,&w.crt,&extra_module());
            or2x86::tr_coverage_trial(nullptr);
            if(translated_returns_xmm0(k.pc))o.eax=translated_last_xmm0();
            else if(bulk_native_st0(k.pc)||translated_returns_st0(k.pc))o.eax=translated_last_st0();}
    }catch(const std::exception& e){o.threw=true;o.error=e.what();}
    or2x86::tr_coverage_trial(nullptr);
    o.image=w.image;o.scratch=w.scratch;o.matrix_arena=w.arena;o.matrix_offset=w.matrices.current_offset;o.matrix_depth=w.matrices.depth;
    return o;
}
std::string first_diff(const std::vector<std::uint8_t>& a,const std::vector<std::uint8_t>& b,std::uint32_t base){
    for(std::size_t i=0;i<a.size();++i)if(a[i]!=b[i]){char t[96];std::snprintf(t,sizeof t,"%08X translated %02X native %02X",unsigned(base+i),a[i],b[i]);return t;}
    return {};
}
}
int main(int argc,char** argv){
    if(argc==2&&std::strcmp(argv[1],"--check-service-contract")==0){
        constexpr auto pc=0x700000u;g_callee_args[pc]=2;g_required_words[pc]=2;
        const Call full{pc,0,0,{11,22}},short_call{pc,0,0,{11}},wrong{pc,0,0,{11,23}},extra{pc,0,0,{11,22,99}};
        const bool ok=full==full&&!(full==short_call)&&!(short_call==full)&&!(full==wrong)&&full==extra;
        std::printf("bulk consumed stdcall arguments: %s (5 controls)\n",ok?"passed":"FAILED");return ok?0:1;
    }
    if(argc==2&&std::strcmp(argv[1],"--list")==0){for(const auto pc:bulk_native_list())std::printf("%06X\n",pc);return 0;}

    outrun::enhancements::tweaks_all_off();   // the natives against the EXE's translations
    bulk_native_clear_frames(true);   // the ports' frames zeroed like the translated guest stack (uninitialised locals equal)
    if(!exe_image_loaded()&&!exe_image_autoload()){std::fprintf(stderr,"bulk_selftest: set OR2_EXE to the decompressed Steam OR2006C2C.EXE\n");return 2;}
    std::vector<std::uint8_t> pristine(exe_image_bytes(ExeImageBase,ExeImageSize),exe_image_bytes(ExeImageBase,ExeImageSize)+ExeImageSize);
    std::vector<std::uint32_t> pcs;
    for(int i=1;i<argc;++i)pcs.push_back(std::uint32_t(std::strtoul(argv[i],nullptr,16)));
    if(pcs.empty())pcs=bulk_native_list();
    const unsigned trials=std::getenv("BULK_TRIALS")?unsigned(std::atoi(std::getenv("BULK_TRIALS"))):64u;
    int bad=0,unverified=0;
    World w;
    const char* eqcov_dir=std::getenv("BULK_EQCOV");
    const unsigned eqcov_stall=std::getenv("BULK_EQCOV_STALL")?unsigned(std::atoi(std::getenv("BULK_EQCOV_STALL"))):512u;
    for(auto pc:bulk_native_reg_list())g_reg_args.insert(pc);
    bulk_boxes_4f9000=[](PcRaceContext& c,std::uint32_t out,std::uint32_t,std::uint32_t,std::uint32_t ia,std::uint32_t ib)->std::uint32_t{
        PcRaceCall k{};k.pc=0x4f9000u;k.argc=3;k.args[0]=out;k.args[1]=ia;k.args[2]=ib;return c.service(k);};
    g_stdcall_unknown=std::getenv("BULK_STDCALL")!=nullptr;
    translated_unknown_pops=[](std::uint32_t pc)->std::uint32_t{const auto it=g_unknown_pops.find(pc);return it==g_unknown_pops.end()?0u:it->second;};
    if(const char* a=std::getenv("BULK_VARIADIC"))for(const char* p=a;*p;){
        char* q;const auto pc=std::uint32_t(std::strtoul(p,&q,16));if(*q!=':')break;
        g_variadic[pc]=std::size_t(std::strtoul(q+1,&q,10));p=*q==','?q+1:q;}
    if(const char* a=std::getenv("BULK_IGNORE"))for(const char* p=a;*p;){
        char* q;g_ignore.insert(std::uint32_t(std::strtoul(p,&q,16)));if(q==p)break;p=*q==','?q+1:q;}
    if(const char* a=std::getenv("BULK_RUN"))for(const char* p=a;*p;){
        char* q;g_run.insert(std::uint32_t(std::strtoul(p,&q,16)));if(q==p)break;p=*q==','?q+1:q;}
    if(const char* a=std::getenv("BULK_ANSWER"))for(const char* p=a;*p;){
        char* q;const auto pc=std::uint32_t(std::strtoul(p,&q,16));if(*q!='=')break;
        const auto v=std::uint32_t(std::strtoul(q+1,&q,16));g_answers[pc]=v;p=*q==','?q+1:q;}
    if(const char* a=std::getenv("BULK_FILL"))for(const char* p=a;*p;){
        char* q;const auto pc=std::uint32_t(std::strtoul(p,&q,16));if(*q!=':')break;
        const auto arg=unsigned(std::strtoul(q+1,&q,10));if(*q!=':')break;
        const auto bytes=unsigned(std::strtoul(q+1,&q,10));g_fills[pc]={arg,bytes};p=*q==','?q+1:q;}
    // BULK_REGS=ecx=value,...: registers fixed (eax / ecx / edx / ebx / esi / edi, hex).
    std::map<std::string,std::uint32_t> fixed_regs;
    if(const char* a=std::getenv("BULK_REGS"))for(const char* p=a;*p;){
        const char* q=p;while(*q&&*q!='=')++q;if(!*q)break;
        char* e;const auto v=std::uint32_t(std::strtoul(q+1,&e,16));fixed_regs[std::string(p,q)]=v;p=*e==','?e+1:e;}
    // BULK_ARGS=i=value,...: stack arguments fixed (a structured object at a known address).
    std::map<unsigned,std::uint32_t> fixed_args;
    if(const char* a=std::getenv("BULK_ARGS"))for(const char* p=a;*p;){
        char* q;const auto i=unsigned(std::strtoul(p,&q,10));if(*q!='='||i>=8u)break;
        const auto v=std::uint32_t(std::strtoul(q+1,&q,16));fixed_args[i]=v;p=*q==','?q+1:q;}
    if(const char* a=std::getenv("BULK_POKE"))for(const char* p=a;*p;){
        char* q;const auto at=std::uint32_t(std::strtoul(p,&q,16));if(*q!='=')break;
        const auto v=std::uint32_t(std::strtoul(q+1,&q,16));g_pokes.push_back({at,v});p=*q==','?q+1:q;}
    // The argument count: stdcall callees must pop exactly what was pushed (8, else 0..7).
    // BULK_POPS: a file of "pc pops" lines (RET n per function, from the listing).
    std::map<std::uint32_t,std::uint32_t> pops;
    if(const char* f=std::getenv("BULK_POPS")){
        std::FILE* fp=std::fopen(f,"r");
        if(!fp){std::fprintf(stderr,"bulk_selftest: cannot read BULK_POPS file %s\n",f);return 2;}
        unsigned a=0,b=0,rows=0;int fields;
        while((fields=std::fscanf(fp,"%x %u",&a,&b))==2){
            if(b>0xffffu||b%4u){std::fclose(fp);std::fprintf(stderr,"bulk_selftest: unsupported BULK_POPS byte count\n");return 2;}
            ++rows;pops[a]=b;if(b){g_callee_args[a]=b/4u;g_required_words[a]=b/4u;}}
        const bool malformed=fields!=EOF||std::ferror(fp);std::fclose(fp);
        if(malformed){std::fprintf(stderr,"bulk_selftest: malformed BULK_POPS file %s\n",f);return 2;}
        if(!rows){std::fprintf(stderr,"bulk_selftest: empty BULK_POPS file %s\n",f);return 2;}}
    // BULK_ARGC: "pc n" lines, the stack arguments a 0-pop (cdecl / thiscall) callee reads
    // (-1 unknown): words past them are stale stack, not compared.
    if(const char* f=std::getenv("BULK_ARGC")){
        std::FILE* fp=std::fopen(f,"r");
        if(!fp){std::fprintf(stderr,"bulk_selftest: cannot read BULK_ARGC file %s\n",f);return 2;}
        unsigned a=0,rows=0;int b=0,fields;
        while((fields=std::fscanf(fp,"%x %d",&a,&b))==2){
            if(b < -1){std::fclose(fp);std::fprintf(stderr,"bulk_selftest: unsupported BULK_ARGC word count\n");return 2;}
            ++rows;if(b>=0&&!g_callee_args.count(a)){g_callee_args[a]=std::size_t(b);g_required_words[a]=std::size_t(b);}}
        const bool malformed=fields!=EOF||std::ferror(fp);std::fclose(fp);
        if(malformed){std::fprintf(stderr,"bulk_selftest: malformed BULK_ARGC file %s\n",f);return 2;}
        if(!rows){std::fprintf(stderr,"bulk_selftest: empty BULK_ARGC file %s\n",f);return 2;}}
    auto find_argc=[&](std::uint32_t pc)->std::uint32_t{
        if(const auto it=pops.find(pc);it!=pops.end())return it->second?it->second/4u:8u;
        for(std::uint32_t n:{8u,0u,1u,2u,3u,4u,5u,6u,7u}){
            PcRaceCall k{};k.pc=pc;k.argc=n;k.ecx=ScratchBase+0x100u;k.eax=ScratchBase+0x200u;
            for(unsigned i=0;i<8;++i)k.args[i]=ScratchBase+0x300u+i*0x40u;
            w.build(pristine,pc);const Outcome a=run(w,k,false);
            if(a.error.find("stack not balanced")==std::string::npos)return n;
        }
        return 8u;};
    const auto explicit_run=g_run;
    for(const auto pc:pcs){
        g_run=explicit_run; // closure choices belong to this root, not later tests
        // Tail-jump bodies are part of the original root's translated closure.
        // Execute that SAME original body at the native boundary, rather than
        // comparing an opaque mock with the reference's real nested calls.
        // Only the wrapper is certified by these trials, not its callee.
        if(pc==0x423150u)g_run.insert(0x4240e0u);
        if(pc==0x423160u)g_run.insert(0x4242f0u);
        if(pc==0x44fbe0u)g_run.insert(0x44f950u);
        if(pc==0x47d950u)g_run.insert(0x47d8b0u);
        if(pc==0x49e370u)g_run.insert(0x49dd40u);
        if(pc==0x49f780u)g_run.insert(0x46bd30u);
        if(pc==0x49f840u){g_run.insert(0x4ae5f0u);g_run.insert(0x46bd30u);}
        const bool explicit_stdcall=std::getenv("BULK_STDCALL")!=nullptr;
        g_stdcall_unknown=explicit_stdcall||pc==0x40aaf0u||pc==0x409bb0u||pc==0x449220u;
        const std::uint32_t argc=find_argc(pc);
        unsigned same=0,both_threw=0;std::string report,translated_fault;
        // One input: 0 equal, 1 both threw, 2 differs (report), 3 translated fault.
        std::vector<std::uint32_t> blocks;
        auto trial=[&](const PcRaceCall& k,std::uint64_t seed,const std::string& tag)->int{
            // the native side first: the stdcall targets it calls that no pops table names (vtable
            // slots read from random memory) pop its argument count on the translated side too
            auto prepare=[&]{
                w.build(pristine,seed);
                if(pc==0x40aaf0u||pc==0x409bb0u||pc==0x405f00u||pc==0x449220u){
                    // An authored renderer owner: COM is the compared service
                    // boundary, never a random/null device pointer.
                    const auto object=ScratchBase+0x1000u,device=ScratchBase+0x2000u,table=ScratchBase+0x3000u;
                    std::memset(w.m.at(object,0x800u,true),0,0x800u);
                    w.m.put32(0x89bd60u,device);w.m.put32(device,table);
                    for(unsigned off=0;off<0x300u;off+=4u)w.m.put32(table+off,0x0e100000u+off*16u);
                    if(pc==0x405f00u){
                        const auto model=object+0x100u,header=object+0x180u,parts=object+0x200u;
                        const auto subs=object+0x240u,groups=object+0x280u,desc=object+0x300u,data=object+0x500u;
                        w.m.put32(object+0x14u,model);w.m.put32(object+0x1cu,header);
                        w.m.put32(model+0x14u,data);w.m.put32(model+0x24u,parts);w.m.put32(model+0x28u,subs);
                        w.m.put32(model+0x2cu,groups);w.m.put32(model+0x30u,desc);
                        w.m.put32(header+4u,1u);w.m.put32(parts+0xcu,1u);w.m.put32(subs+0xcu,1u);
                        constexpr unsigned kinds[]{4u,5u,6u,8u,9u};
                        w.m.put32(groups,kinds[seed%5u]);w.m.put32(groups+8u,1u);
                        w.m.put32(desc+8u,0x20u);w.m.put32(desc+0x24u,12u);
                        w.m.put32(data,0x00010000u);w.m.put32(data+4u,0x00030002u);
                        for(unsigned i=0;i<12u;++i)w.m.putf(data+0x20u+i*4u,float(int(i)-4)*0.75f+float(seed%7u));
                        w.m.put32(0x8999b4u,17u); // actual queue work must replace this sentinel
                        w.m.put32(0x89b560u,0x89a560u);w.m.put32(0x89b564u,0x89a560u);
                        w.m.put32(0x89b568u,0u);w.m.put32(0x89b56cu,64u);
                        for(unsigned i=0;i<16u;++i)w.m.put32(0x89a560u+i*4u,i%5u==0u?0x3f800000u:0u);
                    }
                }
            };
            prepare();const Outcome b=run(w,k,true);
            g_unknown_pops.clear();
            // An explicit external ABI is independent of the port being tested.
            // Infer opaque vtable contracts only when no declaration exists.
            for(const auto& entry:pops)if(entry.first<0x401000u||entry.first>=0x596000u)g_unknown_pops[entry.first]=entry.second;
            if(g_stdcall_unknown)for(const auto& x:b.calls)if((x.pc<0x401000u||x.pc>=0x596000u)&&!g_unknown_pops.count(x.pc))g_unknown_pops[x.pc]=std::uint32_t(x.args.size())*4u;   // outside the code: not an EXE function
            g_blocks=eqcov_dir?&blocks:nullptr;
            prepare();const Outcome a=run(w,k,false);
            g_blocks=nullptr;
            if(a.threw&&a.error.find("is not translated")!=std::string::npos){translated_fault=a.error;return 3;}
            if(a.threw&&b.threw){
                if(std::getenv("BULK_SHOW")){std::fprintf(stderr,"%s both threw: %s / %s; calls",tag.c_str(),a.error.c_str(),b.error.c_str());
                    for(const auto& x:b.calls)std::fprintf(stderr," %06X",x.pc);std::fputc(10,stderr);}
                return 1;}
            if(std::getenv("BULK_SHOW")){std::fprintf(stderr,"%s: %zu calls:",tag.c_str(),b.calls.size());for(const auto& x:b.calls)std::fprintf(stderr," %06X",x.pc);std::fputc(10,stderr);}
            char t2[160];
            if(a.threw&&!b.threw&&a.error.find("ret to an unknown address")!=std::string::npos){translated_fault=a.error;return 3;}
            if(a.threw!=b.threw){std::snprintf(t2,sizeof t2,"%s: translated %s / native %s",tag.c_str(),a.threw?a.error.c_str():"returned",b.threw?b.error.c_str():"returned");report=t2;return 2;}
            if(!(a.calls==b.calls)){std::snprintf(t2,sizeof t2,"%s: service calls differ (%zu / %zu)",tag.c_str(),a.calls.size(),b.calls.size());report=t2;
                for(std::size_t i=0;i<a.calls.size()||i<b.calls.size();++i){const Call* x=i<a.calls.size()?&a.calls[i]:nullptr;const Call* y=i<b.calls.size()?&b.calls[i]:nullptr;
                    if(!x||!y||!(*x==*y)){char t3[96];std::snprintf(t3,sizeof t3,"; #%zu translated %06X native %06X",i,x?x->pc:0u,y?y->pc:0u);report+=t3;
                        for(const Call* z:{x,y})if(z){std::snprintf(t3,sizeof t3," | ecx %08X eax %08X args",z->ecx,z->eax);report+=t3;
                            for(auto v:z->args){std::snprintf(t3,sizeof t3," %X",v);report+=t3;}}
                        break;}}
                return 2;}
            if(pc==0x405f00u){
                std::uint32_t na{},nb{};std::memcpy(&na,a.image.data()+0x8999b4u-ExeImageBase,4);
                std::memcpy(&nb,b.image.data()+0x8999b4u-ExeImageBase,4);
                if(na!=1u||nb!=1u){translated_fault="authored nonempty mesh did not queue one entry";return 3;}
            }
            // 4E5790 / 4DE750 only: EAX is 48C520's, the address of their own SEH record on the stack
            // (no consumer: their two callers overwrite EAX; proof: work/decomp/port-only-review.md);
            // natively there is no SEH record (-1).
            const bool seh_head=(pc==0x4e5790u||pc==0x4de750u)&&b.eax==0xffffffffu&&a.eax>=0x0ff00000u&&a.eax<0x0ff10000u;
            // These original contracts return bool in AL, not a 32-bit int:
            // 4303B8 MOV AL,1; 4C6EE0 MOV AL,1; 4DB262 returns 493E50,
            // whose two returns define AL only (493E84 / 493FAF).
            const std::uint32_t result_mask=(pc==0x430310u||pc==0x4c6dc0u||pc==0x4db1e0u)?0xffu:0xffffffffu;
            // These APIs are void in the matching sources (accessors.cpp,
            // game_b.cpp, getters.cpp, m2/m5_a.cpp and m3/hh.cpp). Compare their effects,
            // including the active matrix stack, not the scratch return EAX.
            const bool void_contract=pc==0x409f30u||pc==0x409f90u||pc==0x43d2d0u||pc==0x483cb0u||pc==0x487910u||pc==0x503dd0u||pc==0x49f840u;
            if(((a.eax^b.eax)&result_mask)!=0u&&!seh_head&&!void_contract&&!bulk_native_void(pc)){std::snprintf(t2,sizeof t2,"%s: EAX translated %08X native %08X",tag.c_str(),a.eax,b.eax);report=t2;return 2;}
            if(a.matrix_offset!=b.matrix_offset||a.matrix_depth!=b.matrix_depth){report=tag+": active matrix-stack shape differs";return 2;}
            if(a.matrix_offset+64u>a.matrix_arena.size()){translated_fault="matrix stack outside declared arena";return 3;}
            if(!std::equal(a.matrix_arena.begin(),a.matrix_arena.begin()+a.matrix_offset+64u,b.matrix_arena.begin())){report=tag+": active matrix-stack contents differ";return 2;}
            auto d=first_diff(a.image,b.image,ExeImageBase);if(d.empty())d=first_diff(a.scratch,b.scratch,ScratchBase);
            if(!d.empty()){report=tag+": memory "+d;return 2;}
            return 0;
        };
        // BULK_EQCOV: the blocks of the equal inputs, and the inputs that brought new ones
        std::set<std::uint32_t> equal_blocks,seen_blocks;   // seen: also the inputs both sides threw on (stepping stones, not counted)
        struct Input { PcRaceCall k;std::uint64_t seed; };
        std::vector<Input> corpus;
        auto keep=[&](const PcRaceCall& k,std::uint64_t seed,bool equal){
            const std::size_t before=equal_blocks.size(),seen=seen_blocks.size();
            seen_blocks.insert(blocks.begin(),blocks.end());if(equal)equal_blocks.insert(blocks.begin(),blocks.end());
            const bool more=equal_blocks.size()>before||seen_blocks.size()>seen;
            if(more)corpus.push_back({k,seed});return more;};
        for(unsigned t=0;t<trials&&report.empty()&&translated_fault.empty();++t){
            Rng r{pc*0x9e3779b97f4a7c15ull+t};
            PcRaceCall k{};k.pc=pc;k.argc=argc;
            auto value=[&]{const std::uint32_t kind=r.next()%4u;return kind<2u?ScratchBase+(r.next()%(ScratchSize/4u))*4u:kind<3u?r.next()%8u:r.next()%256u;};
            k.ecx=value();k.eax=value();for(unsigned i=0;i<8;++i)k.args[i]=value();
            if(g_reg_args.count(pc)){k.edx=value();k.ebx=value();k.esi=value();k.edi=value();}   // register-argument functions
            if(pc==0x405f00u)k.eax=ScratchBase+0x1000u;
            if(pc==0x40aaf0u)k.args[0]=ScratchBase+0x1000u;
            for(const auto& [i,v]:fixed_args)k.args[i]=v;
            for(const auto& [r,v]:fixed_regs){if(r=="eax")k.eax=v;else if(r=="ecx")k.ecx=v;else if(r=="edx")k.edx=v;else if(r=="ebx")k.ebx=v;else if(r=="esi")k.esi=v;else if(r=="edi")k.edi=v;}
            const int st=trial(k,pc+t*7919u,"trial "+std::to_string(t));
            if(st==1){++both_threw;if(eqcov_dir)keep(k,pc+t*7919u,false);continue;}
            if(st!=0)break;
            ++same;if(eqcov_dir)keep(k,pc+t*7919u,true);
        }
        unsigned mutants=0,mutant_diffs=0;
        if(eqcov_dir&&report.empty()&&translated_fault.empty()&&!corpus.empty()){
            Rng r{pc*0x2545f4914f6cdd1dull};
            auto value=[&]()->std::uint32_t{const std::uint32_t kind=r.next()%6u;
                return kind<2u?ScratchBase+(r.next()%(ScratchSize/4u))*4u:kind<3u?r.next()%8u:kind<4u?r.next()%256u:kind<5u?r.next():(r.next()%2u?0xffffffffu:0x80000000u);};
            for(unsigned stall=0;stall<eqcov_stall&&report.empty()&&translated_fault.empty();){
                Input in=corpus[r.next()%corpus.size()];
                switch(r.next()%4u){   // one change: an argument, a register, the memory, or two arguments
                case 0:in.k.args[r.next()%8u]=value();break;
                case 1:{const std::uint32_t v=value();switch(r.next()%6u){case 0:in.k.eax=v;break;case 1:in.k.ecx=v;break;case 2:in.k.edx=v;break;case 3:in.k.ebx=v;break;case 4:in.k.esi=v;break;default:in.k.edi=v;}break;}
                case 2:in.seed=in.seed*6364136223846793005ull+r.next();break;
                default:in.k.args[r.next()%8u]=value();in.k.args[r.next()%8u]=value();break;}
                for(const auto& [i,v]:fixed_args)in.k.args[i]=v;
                ++mutants;
                const int st=trial(in.k,in.seed,"mutant "+std::to_string(mutants));
                if(st==2||st==3){++mutant_diffs;break;}
                if(st<=1&&keep(in.k,in.seed,st==0))stall=0;else ++stall;
            }
        }
        if(eqcov_dir){char name[512];std::snprintf(name,sizeof name,"%s/%06X.eqcov",eqcov_dir,pc);   // also for a differing entry: its equal inputs only
            if(std::FILE* f=std::fopen(name,"w")){for(const auto b:equal_blocks)std::fprintf(f,"%06x\n",b);std::fclose(f);}}
        if(!translated_fault.empty()){++unverified;std::printf("%06X TRANSLATED-FAULT (check by reading) %s\n",pc,translated_fault.c_str());}
        else if(!report.empty()){++bad;std::printf("%06X DIFF %s\n",pc,report.c_str());}
        else if(!same){++unverified;std::printf("%06X UNVERIFIED (zero equal cases; %u both threw)\n",pc,both_threw);}
        else if(eqcov_dir)std::printf("%06X ok (%u equal, %u both threw; %zu equal blocks, %u mutants, %zu kept)\n",pc,same,both_threw,equal_blocks.size(),mutants,corpus.size());
        else std::printf("%06X ok (%u equal, %u both threw)\n",pc,same,both_threw);
    }
    return bad?1:unverified?2:0;
}
