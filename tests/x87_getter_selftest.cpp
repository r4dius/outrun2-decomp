// x87_getter_selftest [PC...]: the native x87 getters of race_translated_x87.inc against their
// translations (tests/x87_getters_tr.cpp, x86tr) on random memory, as bulk_selftest does for
// bulk_native.cpp: the EXE image as a writable copy plus a random scratch, random arguments
// and registers, the nested calls answered by a deterministic mock. Compared: ST0 (as a
// double), memory, the service calls, whether it threw; EAX differences are listed apart
// (callers of an x87 getter do not read EAX). Needs OR2_EXE.
#include "platform/race_translated.hpp"
#include "platform/bulk_fallback.hpp"
#include "system/exe_image.hpp"
#include "recomp/x86rt.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>
namespace outrun::platform {
extern const TranslatedFunction x87g_functions[];
}
using namespace outrun::platform;
namespace {
constexpr std::uint32_t ScratchBase=0x0d000000u,ScratchSize=0x40000u;
struct Rng { std::uint64_t s; std::uint32_t next(){s=s*6364136223846793005ull+1442695040888963407ull;return std::uint32_t(s>>33);} };
std::map<std::uint32_t,std::size_t> g_callee_args;   // pc -> stack arguments (BULK_POPS / BULK_ARGC, as bulk_selftest)
std::uint32_t local(std::uint32_t v){return v>=TranslatedStackBase&&v<TranslatedStackBase+TranslatedStackSize?0x5acc0000u:v;}
struct Call { std::uint32_t pc; std::vector<std::uint32_t> args;
    bool operator==(const Call& o)const{
        if(pc!=o.pc)return false;
        const std::size_t n=g_callee_args.count(pc)?g_callee_args.at(pc):5u;
        for(std::size_t i=0;i<args.size()&&i<o.args.size()&&i<n;++i)if(local(args[i])!=local(o.args[i]))return false;
        return true;} };
struct World {
    std::vector<std::uint8_t> image,scratch,stack;
    PcRaceMemory m;
    void build(const std::vector<std::uint8_t>& pristine,std::uint64_t seed){
        image=pristine;scratch.assign(ScratchSize,0);Rng r{seed};
        for(std::uint32_t k=0;k<ScratchSize;k+=4u){
            std::uint32_t v;const std::uint32_t kind=r.next()%8u;
            if(kind<3u)v=ScratchBase+(r.next()%(ScratchSize/4u))*4u;
            else if(kind<5u)v=r.next()%16u;
            else if(kind<7u){float f=float(std::int32_t(r.next()%2000u)-1000)/16.f;std::memcpy(&v,&f,4);}
            else v=r.next();
            std::memcpy(scratch.data()+k,&v,4);
        }
        stack.assign(TranslatedStackSize,0);
        m.clear();m.map(ExeImageBase,image.data(),image.size());m.map(ScratchBase,scratch.data(),scratch.size());m.map(TranslatedStackBase,stack.data(),stack.size());
    }
};
struct Outcome { std::uint32_t eax{};double st0{};bool threw{};std::string error;std::vector<Call> calls;std::vector<std::uint8_t> image,scratch; };
std::uint32_t mock_answer(std::uint32_t pc,std::size_t index){
    const std::uint32_t h=(pc*2654435761u^std::uint32_t(index)*40503u)*16777619u;
    switch(h%5u){case 0:return 0u;case 1:return 1u;case 2:return ScratchBase+(h%(ScratchSize/4u))*4u;
        case 3:{float f=float(std::int32_t(h%4000u)-2000)/64.f;std::uint32_t u;std::memcpy(&u,&f,4);return u;}
        default:return h;}
}
Outcome run(World& w,std::uint32_t pc,const TranslatedRegisters& regs,const std::vector<std::uint32_t>& args,bool native){
    Outcome o;
    PcRaceService service=[&](const PcRaceCall& c)->std::uint32_t{
        Call r{c.pc,{}};for(unsigned i=0;i<c.argc&&i<c.args.size();++i)r.args.push_back(c.args[i]);
        o.calls.push_back(r);if(o.calls.size()>4000u)throw std::runtime_error("more than 4000 service calls");return mock_answer(c.pc,o.calls.size());};
    static const TranslatedFunction none[]={{0,nullptr}};
    TranslatedModule mod{native?none:x87g_functions,bulk_pops_table()};
    // The original wrapper passes its float in ST0 to _CIacos. An integer
    // mock cannot implement that contract. The helper itself is independently
    // checked against raw original machine code by the crt_acos oracle.
    mod.special=[](or2x86::Cpu& c,std::uint32_t target){
        if(target!=0x582300u)return false;
        c.fpu.st(0)=outrun::driving::x87_crt_acos_582300(float(c.fpu.st(0))).v;
        c.esp+=4u;return true;
    };
    try{o.eax=translated_call_list(w.m,service,mod,pc,regs,args);o.st0=translated_last_st0_f64();}
    catch(const std::exception& e){o.threw=true;o.error=e.what();}
    o.image=w.image;o.scratch=w.scratch;
    return o;
}
std::string first_diff(const std::vector<std::uint8_t>& a,const std::vector<std::uint8_t>& b,std::uint32_t base){
    for(std::size_t i=0;i<a.size();++i)if(a[i]!=b[i]){char t[96];std::snprintf(t,sizeof t,"%08X translated %02X native %02X",unsigned(base+i),a[i],b[i]);return t;}
    return {};
}
bool same_value(double a,double b){std::uint64_t x,y;std::memcpy(&x,&a,8);std::memcpy(&y,&b,8);return x==y||(std::isnan(a)&&std::isnan(b));}
}
int main(int argc,char** argv){
    if(argc==2&&std::strcmp(argv[1],"--list")==0){for(const auto* f=x87g_functions;f->fn;++f)std::printf("%06X\n",f->pc);return 0;}

    if(!exe_image_loaded()&&!exe_image_autoload()){std::fprintf(stderr,"x87_getter_selftest: set OR2_EXE to the decompressed Steam OR2006C2C.EXE\n");return 2;}
    std::vector<std::uint8_t> pristine(exe_image_bytes(ExeImageBase,ExeImageSize),exe_image_bytes(ExeImageBase,ExeImageSize)+ExeImageSize);
    std::vector<std::uint32_t> pcs;
    for(int i=1;i<argc;++i)pcs.push_back(std::uint32_t(std::strtoul(argv[i],nullptr,16)));
    if(pcs.empty())for(const auto* f=x87g_functions;f->fn;++f)pcs.push_back(f->pc);
    const unsigned trials=std::getenv("X87_TRIALS")?unsigned(std::atoi(std::getenv("X87_TRIALS"))):200u;
    int bad=0,unverified=0;World w;
    if(const char* f=std::getenv("BULK_POPS"))if(std::FILE* fp=std::fopen(f,"r")){
        unsigned a=0,b=0;while(std::fscanf(fp,"%x %u",&a,&b)==2)if(b)g_callee_args[a]=b/4u;std::fclose(fp);}
    if(const char* f=std::getenv("BULK_ARGC"))if(std::FILE* fp=std::fopen(f,"r")){
        unsigned a=0;int b=0;while(std::fscanf(fp,"%x %d",&a,&b)==2)if(b>=0&&!g_callee_args.count(a))g_callee_args[a]=std::size_t(b);std::fclose(fp);}
    for(const auto pc:pcs){
        if(pc==0x5813bbu){
            ++unverified;std::printf("%06X UNVERIFIED (mocked CRT services cannot validate atof; audit_selftests uses the independent raw crt_atof oracle)\n",pc);continue;
        }
        unsigned same=0,both_threw=0,eax_diff=0;std::string report;
        for(unsigned t=0;t<trials&&report.empty();++t){
            Rng r{pc*0x9e3779b97f4a7c15ull+t};
            auto value=[&]{const std::uint32_t kind=r.next()%5u;
                if(kind<2u)return ScratchBase+(r.next()%(ScratchSize/4u))*4u;
                if(kind<3u)return r.next()%8u;
                if(kind<4u){float f=float(std::int32_t(r.next()%4000u)-2000)/64.f;std::uint32_t u;std::memcpy(&u,&f,4);return u;}
                return r.next()%256u;};
            const TranslatedRegisters regs{value(),value(),value(),value(),value(),value()};
            std::vector<std::uint32_t> args;for(unsigned i=0;i<6;++i)args.push_back(value());
            auto prepare=[&]{
                w.build(pristine,pc+t*7919u);
                if(pc==0x449340u){
                    const float x=float(int(t%17u)-8)/8.0f;std::memcpy(&args[0],&x,4);
                }
                if(pc==0x522c20u){
                    // An authored two-key decoded Hermite span. Its packed
                    // reader is separately checked by animation_track_chain_probe.
                    const auto track=ScratchBase+0x1000u;args[0]=track;
                    w.m.putf(track,0.0f);w.m.putf(track+4,0.25f);w.m.putf(track+8,-0.5f);w.m.putf(track+12,1.25f);
                    w.m.putf(track+16,10.0f);w.m.putf(track+20,-0.75f);w.m.putf(track+24,0.125f);w.m.putf(track+28,2.5f);
                    w.m.put16(track+0x24,2u);w.m.put16(track+0x26,0u);
                    const float x=float(int(t%8u)*2-2);std::memcpy(&args[1],&x,4);
                }
            };
            prepare();const Outcome a=run(w,pc,regs,args,false);
            prepare();const Outcome b=run(w,pc,regs,args,true);
            if(a.threw&&b.threw){++both_threw;continue;}
            char t2[200];
            if(a.threw!=b.threw){std::snprintf(t2,sizeof t2,"trial %u: translated %s / native %s",t,a.threw?a.error.c_str():"returned",b.threw?b.error.c_str():"returned");report=t2;break;}
            if(!(a.calls==b.calls)){std::snprintf(t2,sizeof t2,"trial %u: service calls differ (%zu / %zu)",t,a.calls.size(),b.calls.size());report=t2;
                for(std::size_t i=0;i<a.calls.size()||i<b.calls.size();++i){const Call* x=i<a.calls.size()?&a.calls[i]:nullptr;const Call* y=i<b.calls.size()?&b.calls[i]:nullptr;
                    if(!x||!y||!(*x==*y)){char t3[64];std::snprintf(t3,sizeof t3,"; #%zu translated %06X native %06X",i,x?x->pc:0u,y?y->pc:0u);report+=t3;
                        for(const Call* z:{x,y})if(z){report+=" |";for(auto v:z->args){std::snprintf(t3,sizeof t3," %X",v);report+=t3;}}
                        break;}}
                break;}
            if(!same_value(a.st0,b.st0)){std::snprintf(t2,sizeof t2,"trial %u: ST0 translated %.17g native %.17g",t,a.st0,b.st0);report=t2;break;}
            auto d=first_diff(a.image,b.image,ExeImageBase);if(d.empty())d=first_diff(a.scratch,b.scratch,ScratchBase);
            if(!d.empty()){report="trial "+std::to_string(t)+": memory "+d;break;}
            if(a.eax!=b.eax)++eax_diff;
            ++same;
        }
        if(!report.empty()){++bad;std::printf("%06X DIFF %s\n",pc,report.c_str());}
        else if(!same){++unverified;std::printf("%06X UNVERIFIED (zero equal cases; %u both threw)\n",pc,both_threw);}
        else std::printf("%06X ok (%u equal, %u both threw, %u EAX differ)\n",pc,same,both_threw,eax_diff);
    }
    return bad?1:unverified?2:0;
}
