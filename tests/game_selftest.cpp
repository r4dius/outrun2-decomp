// game_selftest [PC...]: the native game modules written over PcRaceMemory (race_end_modes...)
// against the translated originals (tests/game_ref_tr.cpp: each entry and the callees the module
// implements inside), on random memory, the services answered by a deterministic mock (the same
// answers for both runs, every call recorded). The bulk_selftest method (tests/bulk_selftest.cpp)
// for the functions that are not bulk ports. Compared: EAX (non-void entries), every byte of memory,
// the service calls, whether it threw. Needs OR2_EXE; BULK_POPS / BULK_ARGC as for bulk_selftest.
// GAME_STATE=1 also compares the memory at every service call (a hash of .rdata/.data/.bss and the
// scratch heap when the call is made): a write moved across a call, which the end state hides but a
// real service could read, is then a difference too (the first differing byte is reported).
// --capture DIR: the trials are the captures of real runs in DIR (the lockstep build's dumps,
// work/decomp/verify/captures/<pc>/<n>.bin): the entry's memory, registers and arguments as the
// game had them, the services answered from the recorded log (a call the log does not have next
// is a difference) instead of the deterministic mock.
// Exit status 1 when a function differs.
#include "game_selftest_headers.inc"   // the module headers of the registry (work/decomp/verify/game_registry.py)
#include "enhancements/tweaks.hpp"
#include "game_selftest_adapters.hpp"  // the modules with their own state / service interfaces
#include "platform/race_translated.hpp"
#include "platform/bulk_fallback.hpp"
#include "platform/translated_crt.hpp"
#include "system/exe_image.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <stdexcept>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace outrun::platform {extern const TranslatedFunction gameref_functions[];extern const TranslatedCodeData gameref_code_data[];}   // tests/game_ref_tr.cpp
using namespace outrun::platform;
namespace {
struct Entry { std::uint32_t pc; int is_void; std::uint32_t (*fn)(PcRaceContext&,const PcRaceCall&); };
const Entry Registry[]={
#include "game_selftest_registry.inc"
};
std::map<std::uint32_t,std::size_t> g_callee_args;   // pc -> stack arguments read (BULK_POPS / BULK_ARGC)
std::map<std::uint32_t,std::uint32_t> g_pops;        // pc -> RET n (BULK_POPS): an stdcall entry gets exactly its arguments
constexpr std::uint32_t ScratchBase=0x0d000000u,ScratchSize=0x40000u;
struct Rng { std::uint64_t s; std::uint32_t next(){s=s*6364136223846793005ull+1442695040888963407ull;return std::uint32_t(s>>33);} };
struct Call { std::uint32_t pc,ecx,eax; std::vector<std::uint32_t> args;
    std::vector<std::vector<std::uint8_t>> locals;   // per argument: the 64 bytes behind a local pointer (else empty)
    std::uint64_t state{};                           // GAME_STATE: the memory hash when the call is made
    // Stack locals: the translation's guest stack and the native frames (PcRaceEndLocals...) differ;
    // compared as "a local" plus the 64 bytes they point at.
    static bool is_local(std::uint32_t v){return (v>=0x0ff00000u&&v<0x0ff10000u)||(v>=0x7ff00000u&&v<0x80000000u);}
    static std::uint32_t local(std::uint32_t v){return is_local(v)?0x5acc0000u:v;}
    // The windows can run past the object into the caller's frame: words that are frame data on both
    // sides (zero, a return address into the code, a stack pointer) are not compared. a is the
    // translation's, b the native's: a native zero is not compared either (an output the callee fills:
    // the translation's stack still holds its earlier frames' bytes, the native locals start zeroed).
    static bool frame_word(std::uint32_t v){return !v||(v>=0x401000u&&v<0x596000u)||is_local(v);}
    static bool same_local(const std::vector<std::uint8_t>& a,const std::vector<std::uint8_t>& b){
        if(a.empty()!=b.empty())return false;
        for(std::size_t k=0;k+4<=a.size()&&k+4<=b.size();k+=4){std::uint32_t x,y;std::memcpy(&x,a.data()+k,4);std::memcpy(&y,b.data()+k,4);
            if(x!=y&&y&&!(frame_word(x)&&frame_word(y)))return false;}
        return true;}
    bool operator==(const Call& o)const{
        if(pc!=o.pc||(o.ecx&&local(ecx)!=local(o.ecx)))return false;
        const std::size_t n=g_callee_args.count(pc)?g_callee_args.at(pc):~std::size_t(0);
        // RET n proves that every stdcall caller supplies n stack bytes.
        // Comparing only the intersection would silently ignore a missing word.
        if(const auto it=g_pops.find(pc);it!=g_pops.end()&&it->second)
            if(args.size()*4u<it->second||o.args.size()*4u<it->second)return false;
        // Proven cdecl signatures: missing consumed arguments must fail, too.
        if((pc==0x429530u||pc==0x429580u)&&(args.size()<n||o.args.size()<n))return false;
        for(std::size_t i=0;i<args.size()&&i<o.args.size()&&i<n;++i)
            if(local(args[i])!=local(o.args[i])||(i<locals.size()&&i<o.locals.size()&&!same_local(locals[i],o.locals[i])))return false;
        return state==o.state;} };
bool g_state=false;                      // GAME_STATE=1
std::map<std::uint32_t,std::vector<std::uint32_t>> g_blocks;   // GAME_BLOCKS: each function's original blocks (fn_blocks.py)
std::size_t g_capture=~std::size_t(0);   // the call index whose memory is captured (the state diff pass)
constexpr std::uint32_t StateBase=0x596000u;   // .rdata onwards: the code is not written
std::uint64_t fnv(const std::uint8_t* p,std::size_t n,std::uint64_t h){
    std::size_t i=0;
    for(;i+8<=n;i+=8){std::uint64_t v;std::memcpy(&v,p+i,8);h=(h^v)*1099511628211ull;}
    for(;i<n;++i)h=(h^p[i])*1099511628211ull;
    return h;}
// A capture (format 'OR2C' version 1 or 2, little-endian): entry pc, eax, ecx, argc, args; regions
// (base, size, writable byte, bytes); the service calls of the recorded run (pc, ecx, eax, argc,
// args, result, st0 bits).
struct CaptureRegion { std::uint32_t base{};bool writable{};std::vector<std::uint8_t> bytes; };
struct CaptureCall { std::uint32_t pc{},ecx{},eax{},result{},st0{};std::vector<std::uint32_t> args; };
struct Capture { std::string path;std::uint32_t pc{},eax{},ecx{};std::vector<std::uint32_t> args;
    std::vector<CaptureRegion> regions;std::vector<CaptureCall> calls; };
bool load_capture(const std::string& path,Capture& c){
    std::ifstream in(path,std::ios::binary);if(!in)return false;
    auto u32=[&](std::uint32_t& v){unsigned char b[4];if(!in.read(reinterpret_cast<char*>(b),4))return false;
        v=std::uint32_t(b[0])|(std::uint32_t(b[1])<<8)|(std::uint32_t(b[2])<<16)|(std::uint32_t(b[3])<<24);return true;};
    std::uint32_t magic{},version{},n{};
    if(!u32(magic)||magic!=0x4332524fu||!u32(version)||(version!=1u&&version!=2u))return false;   // 'OR2C'
    c.path=path;
    if(!u32(c.pc)||!u32(c.eax)||!u32(c.ecx)||!u32(n)||n>12u)return false;
    c.args.resize(n);for(auto& a:c.args)if(!u32(a))return false;
    if(!u32(n)||n>4096u)return false;
    c.regions.resize(n);
    for(auto& r:c.regions){std::uint32_t size{};char w{};if(!u32(r.base)||!u32(size)||!in.read(&w,1)||size>0x10000000u)return false;
        r.writable=w!=0;r.bytes.resize(size);if(size&&!in.read(reinterpret_cast<char*>(r.bytes.data()),size))return false;}
    if(!u32(n)||n>100000u)return false;
    c.calls.resize(n);
    for(auto& k:c.calls){std::uint32_t argc{};if(!u32(k.pc)||!u32(k.ecx)||!u32(k.eax)||!u32(argc)||argc>12u)return false;
        k.args.resize(argc);for(auto& a:k.args)if(!u32(a))return false;
        if(!u32(k.result)||!u32(k.st0))return false;}
    if(version>=2u){   // v2: the regions the services left alive (base, size, bytes), as the first call that
                       // left each one saw it; mapped writable where no captured region covers them
        if(!u32(n)||n>4096u)return false;
        for(std::uint32_t i=0;i<n;++i){CaptureRegion r;std::uint32_t size{};
            if(!u32(r.base)||!u32(size)||size>0x10000000u)return false;
            r.writable=true;r.bytes.resize(size);if(size&&!in.read(reinterpret_cast<char*>(r.bytes.data()),size))return false;
            bool overlaps=false;
            for(const auto& q:c.regions)overlaps|=r.base<q.base+q.bytes.size()&&q.base<r.base+size;
            if(!overlaps)c.regions.push_back(std::move(r));}
    }
    return true;
}
const std::vector<CaptureCall>* g_log{};   // the capture being replayed (null: the mock answers)
struct World {
    std::vector<std::uint8_t> image,scratch,stack,locals;   // locals: the native modules' PC-stack areas 7FF00000.. (PcRaceEndLocals...)
    std::vector<CaptureRegion> captured;                    // --capture: the regions of the capture (compared as the image)
    void load(const Capture& c,const std::vector<std::uint8_t>& pristine){
        captured=c.regions;image=pristine;scratch.clear();   // the image: the EXE constants the capture did not map
        // The recorded stack areas hold the recording's dead frames: the translation's frames start from
        // zeroes, so do the native ones (unless an entry argument points into them: the caller's data).
        bool arg_local=false;for(auto a:c.args)arg_local|=Call::is_local(a);
        if(!arg_local)for(auto& r:captured)if(Call::is_local(r.base))std::fill(r.bytes.begin(),r.bytes.end(),0);
        arena.fill(0);matrices.current_offset=0;matrices.depth=0;
        stack.assign(TranslatedStackSize,0);locals.assign(0x100000u,0);
        m.clear();
        m.map(ExeImageBase,image.data(),image.size());
        m.map(TranslatedStackBase,stack.data(),stack.size());m.map(0x7ff00000u,locals.data(),locals.size());
        // the captured regions after: they shadow the empty locals (the capture holds them)
        for(auto& r:captured){if(r.writable)m.map(r.base,r.bytes.data(),r.bytes.size());else m.map_const(r.base,r.bytes.data(),r.bytes.size());}
    }
    // The compared memory: the image and scratch heap, or the capture's writable regions.
    std::vector<std::uint8_t> state_bytes() const {
        std::vector<std::uint8_t> v;
        for(const auto& r:captured)if(r.writable&&!Call::is_local(r.base))v.insert(v.end(),r.bytes.begin(),r.bytes.end());   // the stack areas: each side its own frames
        // A stored pointer to a stack local (each side has its own stack) compares as "a local".
        for(std::size_t i=0;i+4<=v.size();i+=4){std::uint32_t w;std::memcpy(&w,v.data()+i,4);
            if(Call::is_local(w)){w=0x5acc0000u;std::memcpy(v.data()+i,&w,4);}}
        return v;}
    std::array<std::uint8_t,64u*64u> arena{};
    outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(arena.data(),arena.size()),0,0,64};
    std::uint32_t crt{12345u};
    PcRaceMemory m;
    void build(const std::vector<std::uint8_t>& pristine,std::uint64_t seed,bool random_globals=false){
        image=pristine;scratch.assign(ScratchSize,0);Rng r{seed};
        for(std::uint32_t k=0;k<ScratchSize;k+=4u){
            std::uint32_t v;const std::uint32_t kind=r.next()%8u;
            if(kind<4u)v=ScratchBase+(r.next()%(ScratchSize/4u))*4u;
            else if(kind<6u)v=r.next()%16u;
            else if(kind<7u){float f=float(std::int32_t(r.next()%2000u)-1000)/16.f;std::memcpy(&v,&f,4);}
            else v=r.next();
            std::memcpy(scratch.data()+k,&v,4);
        }
        // Adapter entries (kind 3) start from game state: every zero word of .data / .bss
        // 62F000..98D000 gets a random scratch-style value (pointers, small numbers, floats).
        if(random_globals)for(std::uint32_t a=0x62f000u;a<0x98d000u;a+=4u){
            std::uint8_t* q=image.data()+(a-ExeImageBase);std::uint32_t v;std::memcpy(&v,q,4);if(v)continue;
            const std::uint32_t kind=r.next()%8u;
            if(kind<3u)v=ScratchBase+(r.next()%(ScratchSize/4u))*4u;
            else if(kind<6u)v=r.next()%16u;
            else if(kind<7u){float f=float(std::int32_t(r.next()%2000u)-1000)/16.f;std::memcpy(&v,&f,4);}
            else v=0u;
            std::memcpy(q,&v,4);
        }
        arena.fill(0);matrices.current_offset=0;matrices.depth=0;
        stack.assign(TranslatedStackSize,0);locals.assign(0x100000u,0);captured.clear();
        m.clear();m.map(ExeImageBase,image.data(),image.size());m.map(ScratchBase,scratch.data(),scratch.size());m.map(TranslatedStackBase,stack.data(),stack.size());m.map(0x7ff00000u,locals.data(),locals.size());
    }
};
// A render leaf (4044A0 / 4044C0 LOD stack push / pop, 4044E0 / 4044F0 / 404540 / 4052B0 / 4052C0 / 405350 / 405360 / 4056D0 / 422550 /
// 422740): the natives queue it on the draw list (PcVehicleDrawCall) or call it; compared as one
// list of {pc, arguments, current matrix} in both runs.
struct Draw { std::uint32_t pc; std::vector<std::uint32_t> args; std::array<std::uint8_t,64> matrix;
    bool operator==(const Draw& o)const{
        if(pc!=o.pc||matrix!=o.matrix)return false;
        for(std::size_t i=0;i<args.size()&&i<o.args.size();++i)if(args[i]!=o.args[i])return false;
        return true;} };
bool render_leaf(std::uint32_t pc){
    for(std::uint32_t l:{0x4044a0u,0x4044c0u,0x4044e0u,0x4044f0u,0x404540u,0x4052b0u,0x4052c0u,0x405350u,0x405360u,0x4056d0u,0x422550u,0x422740u})if(pc==l)return true;
    return false;}
struct Outcome { std::uint32_t eax{},st0{};bool threw{},skip{};std::string error;std::vector<Call> calls;std::vector<Draw> draws;std::vector<std::uint8_t> image,scratch,cap_image,cap_scratch;
    std::map<std::uint32_t,std::size_t> log_cursor;std::size_t log_misses{};
    std::vector<std::uint32_t> blocks;   // the translated run's TRCOV blocks (tr_coverage_trial), in order
};
const TranslatedModule& ref_module(){
    static const TranslatedModule m=[]{TranslatedModule t{gameref_functions,bulk_pops_table()};t.code_data=gameref_code_data;return t;}();
    return m;}
// Per entry, the translations of its reference (tests/game_selftest_entries.inc: {entry, n, pcs...}):
// the original call graph from the entry up to the services its native code calls (directly or
// through the module functions it calls by name). Everything else is a (mocked) service there.
const std::uint32_t EntryRefs[]={
#include "game_selftest_entries.inc"
};
// Debug prints the native code drops (580F92 printf, 4021B0): their calls are not compared.
bool ignored(std::uint32_t pc){return pc==0x580f92u||pc==0x4021b0u;}
std::vector<TranslatedFunction> entry_functions(std::uint32_t entry){
    std::vector<TranslatedFunction> v;
    for(const std::uint32_t* p=EntryRefs;*p;p+=2+p[1]){
        if(*p!=entry)continue;
        for(std::uint32_t i=0;i<p[1];++i)for(const auto* f=gameref_functions;f->pc;++f)if(f->pc==p[2+i])v.push_back(*f);}
    v.push_back({0,nullptr});return v;}
// GAME_ANSWERS=pc=v|v|...,pc=...: the mock answers those services with one of the listed values,
// picked by the trial's memory seed (GAME_FUZZ mutates it), to reach the gates that test a
// service's answer (44A890: 49B2D0 == 12C / 168, 49EED0 == 1).
std::map<std::uint32_t,std::vector<std::uint32_t>> g_answers;
// GAME_POKES=addr=v|v|...,... ('/' also separates values): after the random fill, the 32-bit word at addr takes one of the
// listed values, picked by the trial's memory seed (the mode words a gate tests: 78026C, 780258).
std::map<std::uint32_t,std::vector<std::uint32_t>> g_pokes;
std::uint32_t g_answer_seed{};
std::uint32_t mock_answer(const PcRaceCall& k,std::size_t index){
    const std::uint32_t h=(k.pc*2654435761u^std::uint32_t(index)*40503u)*16777619u;
    if(const auto it=g_answers.find(k.pc);it!=g_answers.end()&&!it->second.empty())
        return it->second[((h^(g_answer_seed*2246822519u))>>7)%it->second.size()];
    switch(h%4u){case 0:return 0u;case 1:return 1u;case 2:return ScratchBase+(h%(ScratchSize/4u))*4u;default:return h;}
}
Outcome run(World& w,const Entry& e,const PcRaceCall& k,bool native){
    Outcome o;
    const bool pool=e.is_void==3;   // an adapter entry with the sprite pool (tests/game_selftest_adapters.hpp)
    auto answer=[&](const PcRaceCall& c)->std::uint32_t{
        if(ignored(c.pc))return 0u;
        // 42CC00 is inlined by the typed NAVI code. Its original external
        // boundary must perform the same four stores (matching game/callees_nogl.cpp).
        // Keep the call in the trace and compare every byte after the stores.
        if(c.pc==0x42cc00u){
            w.m.put16(0x956bb8u,std::uint16_t(c.args[0]));w.m.put16(0x956bbau,std::uint16_t(c.args[1]));
            w.m.put16(0x956bb4u,std::uint16_t(c.args[0]));w.m.put16(0x956bb6u,std::uint16_t(c.args[1]));
        }

        std::uint32_t pooled;
        if(pool&&!native&&selftest::pool_service(selftest::g_pools[0],w.m,c,pooled))return pooled;
        if(c.pc==0x5802ddu){   // sprintf: formatted natively (the natives format their text themselves), not compared as a call
            std::uint32_t next=2;const auto out=guest_format(w.m,c.args[1],[&]{return next<c.args.size()?c.args[next++]:0u;});
            guest_put_string(w.m,c.args[0],out);return std::uint32_t(out.size());}
        if(render_leaf(c.pc)){Draw d{c.pc,{},{}};for(unsigned i=0;i<c.argc&&i<c.args.size();++i)d.args.push_back(c.args[i]);
            const auto cur=w.matrices.current();for(unsigned b=0;b<64;++b)d.matrix[b]=cur.u8(b);
            o.draws.push_back(d);return 0u;}
        Call r{c.pc,c.ecx,c.eax,{},{}};for(unsigned i=0;i<c.argc&&i<c.args.size();++i)r.args.push_back(c.args[i]);
        {   // per local pointer argument: the bytes up to the next local argument above it (the object
            // ends there; past it is each side's own frame layout), 64 at most; the highest one: 4 (its
            // first word only: the caller's other locals follow it, laid out differently by each side)
            const std::size_t na=std::min(r.args.size(),g_callee_args.count(c.pc)?g_callee_args.at(c.pc):r.args.size());
            for(std::size_t i=0;i<r.args.size();++i){const auto v=r.args[i];r.locals.emplace_back();
                if(!Call::is_local(v))continue;
                std::uint32_t len=~0u;
                for(std::size_t j=0;j<na;++j)if(Call::is_local(r.args[j])&&r.args[j]>v&&r.args[j]-v<len)len=r.args[j]-v;
                len=len==~0u?4u:std::min(len,64u);
                if(w.m.mapped(v,len)){const auto* p=w.m.at(v,len);r.locals.back().assign(p,p+len);}}}
        if(g_state&&e.is_void!=3){   // adapter entries compare their calls sorted by PC: no order
            if(!w.captured.empty()){const auto st=w.state_bytes();r.state=fnv(st.data(),st.size(),1469598103934665603ull);
                if(o.calls.size()==g_capture){o.cap_image=st;o.cap_scratch.clear();}}
            else{const std::size_t at=StateBase-ExeImageBase;
                r.state=fnv(w.scratch.data(),w.scratch.size(),fnv(w.image.data()+at,w.image.size()-at,1469598103934665603ull));
                if(o.calls.size()==g_capture){o.cap_image=w.image;o.cap_scratch=w.scratch;}}
        }
        if(g_log){   // --capture: the recorded answer of the next logged call with this PC (a native
                     // that inlines a callee has no entry for it: the mock answers; the call lists of
                     // both runs are compared as usual)
            std::size_t& cursor=o.log_cursor[c.pc];
            while(cursor<g_log->size()&&(*g_log)[cursor].pc!=c.pc)++cursor;
            o.calls.push_back(r);
            if(cursor<g_log->size()){const auto& l=(*g_log)[cursor++];if(l.st0)translated_note_st0(l.st0);return l.result;}
            ++o.log_misses;return mock_answer(c,o.calls.size());
        }
        o.calls.push_back(r);if(o.calls.size()>4000u)throw std::runtime_error("game_selftest: more than 4000 service calls");
        return mock_answer(c,o.calls.size());};
    // Fused services: the native code calls a getter and its field read as one service (race_area:
    // call(0x448810) = 448810(id) +0C, the bank's object count). The translation's call gets the
    // original contract: a record (in the locals area) holding the answer at that field.
    std::uint32_t fused_next=0x7ffe0000u;
    PcRaceService service=[&](const PcRaceCall& c)->std::uint32_t{
        const std::uint32_t v=answer(c);
        if(native||c.pc!=0x448810u)return v;
        const std::uint32_t rec=fused_next;fused_next=fused_next+0x48u<0x7fff0000u?fused_next+0x48u:0x7ffe0000u;
        if(!w.m.mapped(rec,0x48))return v;
        std::uint8_t* q=w.m.at(rec,0x48,true);std::memset(q,0,0x48);std::memcpy(q+0xc,&v,4);
        return rec;};
    try{
        if(native){std::vector<PcVehicleDrawCall> draws;PcRaceContext ctx{w.m,w.matrices,service,&draws};
            struct Merge{Outcome& o;std::vector<PcVehicleDrawCall>& d;~Merge(){
                for(const auto& x:d){Draw y{x.pc,std::vector<std::uint32_t>(x.args.begin(),x.args.begin()+std::min<std::size_t>(x.argc,x.args.size())),x.matrix};o.draws.push_back(y);}}} merge{o,draws};
            o.eax=e.fn(ctx,k);}
        else{const auto functions=entry_functions(k.pc);
            TranslatedModule mod=ref_module();mod.functions=functions.data();mod.matrices=&w.matrices;mod.crt_random=&w.crt;mod.fs_base=0x7fff0000u;   // the thread block (SEH chain head) in the locals area
            const std::vector<std::uint32_t> args(k.args.begin(),k.args.begin()+k.argc);
            struct Blocks{explicit Blocks(std::vector<std::uint32_t>* v){or2x86::tr_coverage_trial(v);}~Blocks(){or2x86::tr_coverage_trial(nullptr);}} blocks{&o.blocks};
            o.eax=translated_call_list(w.m,service,mod,k.pc,TranslatedRegisters{k.eax,k.ecx,0,0,0,0},args);
            o.st0=translated_last_st0();}   // an x87 result: the natives return its float bits
    }catch(const selftest::Skip& x){o.threw=o.skip=true;o.error=x.what();}
    catch(const std::exception& x){o.threw=true;o.error=x.what();
        if(!native){char t[48];std::snprintf(t,sizeof t," (last block %06X)",unsigned(or2x86::tr_last_block()));o.error+=t;}}
    catch(...){o.threw=true;o.error="non-standard exception";}
    if(!w.captured.empty()){o.image=w.state_bytes();o.scratch.clear();}else{o.image=w.image;o.scratch=w.scratch;}
    return o;
}
// The first differing bytes (up to 4); with captured regions the offsets are in their writable
// regions laid end to end (World::state_bytes) and are given as guest addresses.
std::string first_diff(const std::vector<std::uint8_t>& a,const std::vector<std::uint8_t>& b,std::uint32_t base,
                       const std::vector<CaptureRegion>* regions=nullptr){
    std::string out;unsigned shown=0;
    for(std::size_t i=0;i<a.size()&&i<b.size()&&shown<4u;++i){
        if(a[i]==b[i])continue;
        std::uint32_t at=std::uint32_t(base+i);
        if(regions&&!regions->empty()){std::size_t off=i;
            for(const auto& r:*regions){if(!r.writable||Call::is_local(r.base))continue;if(off<r.bytes.size()){at=r.base+std::uint32_t(off);break;}off-=r.bytes.size();}}
        char t[96];std::snprintf(t,sizeof t,"%s%08X translated %02X native %02X",shown?", ":"",unsigned(at),a[i],b[i]);out+=t;++shown;}
    return out;
}
}
#include "game_selftest_services.hpp"
int main(int argc,char** argv){
    if(argc==2&&std::strcmp(argv[1],"--list")==0){for(const auto& e:Registry)std::printf("%06X\n",e.pc);return 0;}

    outrun::enhancements::tweaks_all_off();   // the natives against the EXE's translations
    if(!exe_image_loaded()&&!exe_image_autoload()){std::fprintf(stderr,"game_selftest: set OR2_EXE to the decompressed Steam OR2006C2C.EXE\n");return 2;}
    std::vector<std::uint8_t> pristine(exe_image_bytes(ExeImageBase,ExeImageSize),exe_image_bytes(ExeImageBase,ExeImageSize)+ExeImageSize);
    std::vector<std::uint32_t> pcs;
    std::map<std::uint32_t,std::vector<Capture>> caps;   // --capture DIR
    bool services=false;   // --services: the runtime service cases (game_selftest_services.hpp)
    for(int i=1;i<argc;++i){
        if(std::string(argv[i])=="--services"){services=true;continue;}
        if(std::string(argv[i])=="--capture"&&i+1<argc){
            const std::string dir=argv[++i];std::error_code ec;
            for(const auto& f:std::filesystem::recursive_directory_iterator(dir,ec)){
                if(!f.is_regular_file()||f.path().extension()!=".bin")continue;
                Capture c;if(!load_capture(f.path().string(),c)){std::printf("%s: not a capture (OR2C v1/v2)\n",f.path().string().c_str());continue;}
                caps[c.pc].push_back(std::move(c));}
            continue;}
        pcs.push_back(std::uint32_t(std::strtoul(argv[i],nullptr,16)));
    }
    const bool capture_mode=!caps.empty();
    if(capture_mode&&pcs.empty())for(const auto& [pc,v]:caps)pcs.push_back(pc);
    if(pcs.empty())for(const auto& e:Registry)pcs.push_back(e.pc);
    const unsigned random_trials=std::getenv("GAME_TRIALS")?unsigned(std::atoi(std::getenv("GAME_TRIALS"))):32u;
    g_state=std::getenv("GAME_STATE")!=nullptr;
    if(const char* a=std::getenv("GAME_POKES"))for(const char* p=a;*p;){
        char* q;const auto at=std::uint32_t(std::strtoul(p,&q,16));if(*q!='=')break;p=q+1;
        auto& v=g_pokes[at];
        for(;;){v.push_back(std::uint32_t(std::strtoul(p,&q,16)));p=q;if(*p=='|'||*p=='/'){++p;continue;}break;}
        if(*p==',')++p;else break;}
    if(const char* a=std::getenv("GAME_ANSWERS"))for(const char* p=a;*p;){
        char* q;const auto pc=std::uint32_t(std::strtoul(p,&q,16));if(*q!='=')break;p=q+1;
        auto& v=g_answers[pc];
        for(;;){v.push_back(std::uint32_t(std::strtoul(p,&q,16)));p=q;if(*p=='|'||*p=='/'){++p;continue;}break;}
        if(*p==',')++p;else break;}
    if(const char* f=std::getenv("GAME_BLOCKS")){std::ifstream in(f);std::string line;
        while(std::getline(in,line)){std::istringstream s(line);std::string h;if(!(s>>h))continue;auto& v=g_blocks[std::uint32_t(std::stoul(h,nullptr,16))];
            while(s>>h)v.push_back(std::uint32_t(std::stoul(h,nullptr,16)));}}
    if(const char* f=std::getenv("BULK_POPS"))if(std::FILE* fp=std::fopen(f,"r")){
        unsigned a=0,b=0;while(std::fscanf(fp,"%x %u",&a,&b)==2){g_pops[a]=b;if(b)g_callee_args[a]=b/4u;}std::fclose(fp);}
    if(const char* f=std::getenv("BULK_ARGC"))if(std::FILE* fp=std::fopen(f,"r")){
        unsigned a=0;int b=0;while(std::fscanf(fp,"%x %d",&a,&b)==2)if(b>=0&&!g_callee_args.count(a))g_callee_args[a]=std::size_t(b);std::fclose(fp);}
    // matching/src/m4/sprite_draw_x87.cpp: these wrappers consume 5 / 6
    // stack arguments. The legacy stack-offset scan overcounts one caller word.
    g_callee_args[0x429530u]=5u;g_callee_args[0x429580u]=6u;
    if(services)return services_selftest::run(pcs,random_trials,g_pops,entry_functions,ref_module);
    int bad=0,unverified=0;World w;
    for(const auto pc:pcs){
        const Entry* e=nullptr;for(const auto& x:Registry)if(x.pc==pc)e=&x;
        if(!e){std::printf("%06X not in the registry\n",pc);continue;}
        if(e->is_void==2){++unverified;std::printf("%06X REGISTER-ARGS (the original takes register arguments: compared through its callers)\n",pc);continue;}
        if(!translated_has(ref_module(),pc)){std::printf("%06X NOT TRANSLATED (no reference)\n",pc);continue;}
        unsigned same=0,both_threw=0;std::string report;
        const auto* pc_caps=capture_mode&&caps.count(pc)?&caps.at(pc):nullptr;
        if(capture_mode&&!pc_caps){std::printf("%06X no capture\n",pc);continue;}
        const unsigned trials=pc_caps?unsigned(pc_caps->size()):random_trials;
        // One comparison: 0 equal (its translated blocks join `eq`), 1 both threw, 2 differs (`report`).
        std::set<std::uint32_t> eq;
        auto trial=[&](unsigned t,PcRaceCall k,std::uint32_t seed,bool globals,const Capture* cap)->int{
            g_answer_seed=seed;
        g_log=cap?&cap->calls:nullptr;
        // These original tables have five request rows and four sectors.
        // Random pointer-sized indices read outside the original stack table;
        // that is not an authored HUD state or a meaningful game comparison.
        if(!cap&&pc==0x4bb9e0u)k.args[0]=t%5u;

        selftest::reset_pools();
        auto prep=[&]{if(cap)w.load(*cap,pristine);else w.build(pristine,seed,globals);
            if(!cap&&pc==0x4bea50u){w.m.put32(0x7d3874u,t%4u);w.m.put32(0x7d3934u,(t%4u)*60u);}
            if(!cap&&(pc==0x4bc9e0u||pc==0x4bcc40u)){
                // A single-player race owner with one authored course and one
                // car, not random pointer words in place of runtime objects.
                const auto car=ScratchBase+0x10000u,manager=ScratchBase+0x12000u;
                const auto course=ScratchBase+0x14000u,unique=ScratchBase+0x15000u;
                std::memset(w.m.at(car,0x1100u,true),0,0x1100u);
                std::memset(w.m.at(manager,0x400u,true),0,0x400u);
                std::memset(w.m.at(course,0x78u,true),0,0x78u);
                std::memset(w.m.at(0x79fb48u,0x180u,true),0,0x180u);
                const auto stage=t%15u;
                w.m.put32(car,8u);w.m.put32(car+0x68u,stage);
                w.m.put32(0x799d18u,car);w.m.put32(0x7d3188u,manager);
                w.m.put32(0x7d33bcu,course);w.m.put32(0x7d33c4u,1u);
                w.m.put32(course+4u,stage);w.m.put32(course+8u,t%5u);
                w.m.put32(course+0x14u,unique);w.m.put32(unique,15u+stage);
                w.m.put32(0x7d2df4u,unique);w.m.put32(0x635f2cu,0xffffffffu);
                w.m.put32(0x680ad4u,15u);w.m.put32(0x78024cu,t%2u);
                constexpr unsigned variants[]{1u,2u,5u,6u,7u};
                w.m.put32(0x780258u,variants[t%5u]);w.m.put32(0x78026cu,t%3u==0u?13u:16u);
                w.m.put32(0x836374u,0u);w.m.put32(0x80fb2cu,1u);
                // A fresh profile has no QHOT record tables yet. Existing raw
                // record/ghost probes cover the populated-record contracts.
                w.m.put32(0x813740u,0u);w.m.put32(0x81373cu,0u);w.m.put8(0x7f8ef0u,0u);
                w.m.put32(0x7d3934u,(t%8u)*60u);w.m.put32(0x7d394cu,(t%15u)*60u);
                w.m.put32(0x7d3874u,t%4u);w.m.put32(0x7d3944u,t%5u);
                w.m.put32(0x7d38f0u,t%2u);w.m.put32(0x844844u,0xffffffffu);
                w.m.put16(0x8446e8u,0u);w.m.put32(0x7d39f0u,t%16u);
            }

            for(const auto& [at,v]:g_pokes)if(!v.empty()&&w.m.mapped(at,4))w.m.put32(at,v[((seed^at)*2654435761u>>9)%v.size()]);};
        prep();Outcome a=run(w,*e,k,false);
        prep();Outcome b=run(w,*e,k,true);
        if(e->is_void==3){   // adapter entries: the calls per PC in order (draws / sounds replayed after the run)
            auto by_pc=[](const Call& x,const Call& y){return x.pc<y.pc;};
            std::stable_sort(a.calls.begin(),a.calls.end(),by_pc);std::stable_sort(b.calls.begin(),b.calls.end(),by_pc);}
        if((a.threw&&b.threw)||b.skip){
            if(std::getenv("GAME_SHOW"))std::fprintf(stderr,"trial %u both threw: %s / %s\n",t,a.error.c_str(),b.error.c_str());
            return 1;}
        char t2[200];
        if(std::getenv("GAME_TRACE")){std::fprintf(stderr,"trial %u entry eax %08X ecx %08X args",t,k.eax,k.ecx);for(unsigned i=0;i<k.argc&&i<k.args.size();++i)std::fprintf(stderr," %X",k.args[i]);std::fprintf(stderr,"\n");
            for(const Outcome* o:{&a,&b}){std::fprintf(stderr,"trial %u %s calls:",t,o==&a?"translated":"native");for(const auto& x:o->calls)std::fprintf(stderr," %06X",x.pc);std::fprintf(stderr,"%s%s\n",o->threw?" THREW ":"",o->error.c_str());}}
        if(a.threw!=b.threw){std::snprintf(t2,sizeof t2,"trial %u: translated %s / native %s",t,a.threw?a.error.c_str():"returned",b.threw?b.error.c_str():"returned");report=t2;return 2;}
        if(!(a.calls==b.calls)){std::snprintf(t2,sizeof t2,"trial %u: service calls differ (%zu / %zu)",t,a.calls.size(),b.calls.size());report=t2;
            for(std::size_t i=0;i<a.calls.size()||i<b.calls.size();++i){const Call* x=i<a.calls.size()?&a.calls[i]:nullptr;const Call* y=i<b.calls.size()?&b.calls[i]:nullptr;
                if(!x||!y||!(*x==*y)){char t3[96];std::snprintf(t3,sizeof t3,"; #%zu translated %06X native %06X",i,x?x->pc:0u,y?y->pc:0u);report+=t3;
                    if(g_state&&x&&y&&x->state!=y->state){   // again with the memory captured at that call
                        g_capture=i;
                        prep();Outcome a2=run(w,*e,k,false);
                        prep();Outcome b2=run(w,*e,k,true);
                        g_capture=~std::size_t(0);
                        auto d=w.captured.empty()?first_diff(a2.cap_image,b2.cap_image,ExeImageBase):first_diff(a2.cap_image,b2.cap_image,0,&w.captured);if(d.empty())d=first_diff(a2.cap_scratch,b2.cap_scratch,ScratchBase);
                        report+=" | memory at the call: "+(d.empty()?std::string("(no byte differs: the capture missed)"):d);}
                    for(const Call* z:{x,y})if(z){std::snprintf(t3,sizeof t3," | ecx %08X args",z->ecx);report+=t3;
                        for(auto v:z->args){std::snprintf(t3,sizeof t3," %X",v);report+=t3;}}
                    if(x&&y)for(std::size_t j=0;j<x->locals.size()&&j<y->locals.size()&&j<x->args.size()&&j<y->args.size();++j)
                        if(!Call::same_local(x->locals[j],y->locals[j])){report+=" | local arg "+std::to_string(j)+":";for(std::size_t q=0;q+4<=x->locals[j].size()&&q+4<=y->locals[j].size();q+=4){std::uint32_t u,v;std::memcpy(&u,x->locals[j].data()+q,4);std::memcpy(&v,y->locals[j].data()+q,4);if(u!=v&&v&&!(Call::frame_word(u)&&Call::frame_word(v))){std::snprintf(t3,sizeof t3," +%zX translated %08X native %08X",q,u,v);report+=t3;}}break;}
                    break;}}
            return 2;}
        if(!(a.draws==b.draws)){std::snprintf(t2,sizeof t2,"trial %u: draws differ (%zu / %zu)",t,a.draws.size(),b.draws.size());report=t2;return 2;}
        if(e->is_void==3){const auto pd=selftest::pool_diff();if(!pd.empty()){report="trial "+std::to_string(t)+": "+pd;return 2;}}
        if(e->is_void==0&&a.eax!=b.eax&&a.st0!=b.eax){std::snprintf(t2,sizeof t2,"trial %u: EAX translated %08X native %08X",t,a.eax,b.eax);report=t2;return 2;}
        auto d=first_diff(a.image,b.image,ExeImageBase);if(d.empty())d=first_diff(a.scratch,b.scratch,ScratchBase);
        if(!d.empty()){report="trial "+std::to_string(t)+": memory "+d;return 2;}
            eq.insert(a.blocks.begin(),a.blocks.end());
            return 0;};
        auto random_call=[&](Rng& r){
            PcRaceCall k{};k.pc=pc;k.argc=g_pops.count(pc)&&g_pops[pc]?g_pops[pc]/4u:8u;   // cdecl: eight stack arguments (517A40 reads five)
            auto value=[&]{const std::uint32_t kind=r.next()%4u;return kind<2u?ScratchBase+(r.next()%(ScratchSize/4u))*4u:kind<3u?r.next()%8u:r.next()%256u;};
            k.ecx=value();k.eax=value();for(unsigned i=0;i<8;++i)k.args[i]=value();
            return k;};
        for(unsigned t=0;t<trials&&report.empty();++t){
            Rng r{pc*0x9e3779b97f4a7c15ull+t};
            PcRaceCall k=random_call(r);
            const Capture* cap=pc_caps?&(*pc_caps)[t]:nullptr;
            if(cap){k.eax=cap->eax;k.ecx=cap->ecx;k.args={};k.argc=std::uint32_t(cap->args.size());for(std::size_t i=0;i<cap->args.size();++i)k.args[i]=cap->args[i];}
            const bool globals=e->is_void==3||(t&1u);   // odd trials: random .data / .bss too (pointer globals reach the scratch heap)
            const int res=trial(t,k,pc+t*7919u,globals,cap);
            if(res==0)++same;else if(res==1)++both_threw;
        }
        // GAME_FUZZ=N (random inputs only): coverage-guided mutation. An input (registers, arguments,
        // memory seed) whose equal run reaches a block no equal run reached is kept and mutated in
        // turn; the loop stops after N runs in a row without a new block (or a difference).
        unsigned fuzz_runs=0;
        if(const char* fz=std::getenv("GAME_FUZZ");fz&&report.empty()&&!pc_caps){
            const unsigned patience=unsigned(std::strtoul(fz,nullptr,10));
            struct Input{PcRaceCall k;std::uint32_t seed;bool globals;};
            std::vector<Input> corpus;
            {Rng r{pc*0x9e3779b97f4a7c15ull};corpus.push_back({random_call(r),pc,e->is_void==3});}
            Rng m{pc^0x5bd1e995u};unsigned dry=0;
            while(dry<patience&&report.empty()){
                Input in=corpus[m.next()%corpus.size()];
                auto value=[&]{const std::uint32_t kind=m.next()%5u;return kind<2u?ScratchBase+(m.next()%(ScratchSize/4u))*4u:kind<3u?m.next()%8u:kind<4u?m.next()%256u:std::uint32_t(m.next());};
                switch(m.next()%4u){
                case 0:in.k.args[m.next()%std::max<std::uint32_t>(1u,std::min<std::uint32_t>(in.k.argc,8u))]=value();break;
                case 1:if(m.next()&1u)in.k.ecx=value();else in.k.eax=value();break;
                case 2:in.seed=std::uint32_t(m.next());break;
                default:in.globals=e->is_void==3||!in.globals;break;}
                const std::size_t before=eq.size();
                const int res=trial(trials+fuzz_runs,in.k,in.seed,in.globals,nullptr);++fuzz_runs;
                if(res==0)++same;else if(res==1)++both_threw;
                if(eq.size()>before){corpus.push_back(in);dry=0;}else ++dry;
            }
        }
        g_log=nullptr;
        if(pc_caps&&both_threw)std::printf("%06X CAPTURE-THREW %u of %u captures threw on both sides (a real state should run: check the capture)\n",pc,both_threw,trials);
        // the entry function's original blocks its equal runs reached (GAME_BLOCKS = fn_blocks.txt);
        // GAME_EQCOV=DIR: every block of the equal runs, entry and callees, in DIR/<pc>.eqcov
        std::string cover;
        if(const auto it=g_blocks.find(pc);it!=g_blocks.end()){unsigned n=0;for(const auto b:it->second)n+=eq.count(b)?1u:0u;
            char t3[64];std::snprintf(t3,sizeof t3,", blocks %u/%zu",n,it->second.size());cover=t3;}
        if(fuzz_runs){char t3[48];std::snprintf(t3,sizeof t3,", %u fuzz runs",fuzz_runs);cover+=t3;}
        if(const char* dir=std::getenv("GAME_EQCOV")){char f[64];std::snprintf(f,sizeof f,"/%06x.eqcov",pc);
            if(std::FILE* fp=std::fopen((std::string(dir)+f).c_str(),"w")){for(const auto b:eq)std::fprintf(fp,"%06X\n",unsigned(b));std::fclose(fp);}}
        if(!report.empty()){++bad;std::printf("%06X DIFF %s%s\n",pc,report.c_str(),cover.c_str());}
        else if(!same){++unverified;std::printf("%06X UNVERIFIED (zero equal cases; %u both threw)\n",pc,both_threw);}
        else std::printf("%06X ok (%u equal, %u both threw%s)\n",pc,same,both_threw,cover.c_str());
    }
    return bad?1:unverified?2:0;
}
