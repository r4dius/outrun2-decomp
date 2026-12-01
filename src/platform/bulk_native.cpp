#include "platform/bulk_native.hpp"
#include "platform/race_requests.hpp"
#include "platform/race_name_entry.hpp"
#include "platform/sp_rankings.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/bulk_fallback.hpp"
#include "driving/pc_x87.hpp"
#include "platform/race_traffic.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <functional>
#include <iterator>
#include <limits>
#include <stdexcept>
namespace outrun::platform {
namespace {
using X87=driving::X87;
// Access to the module memory and calls, as the translated code makes them.
struct N {
    PcRaceContext& c;
    const BulkEnv& env;
    PcRaceMemory& m;
    N(PcRaceContext& cc,const BulkEnv& e):c(cc),env(e),m(cc.m){}
    std::uint32_t u32(std::uint32_t a)const{return m.u32(a);}
    std::uint16_t u16(std::uint32_t a)const{return m.u16(a);}
    std::uint8_t u8(std::uint32_t a)const{return m.u8(a);}
    float f32(std::uint32_t a)const{return m.f32(a);}
    void p32(std::uint32_t a,std::uint32_t v)const{m.put32(a,v);}
    void p16(std::uint32_t a,std::uint16_t v)const{m.put16(a,v);}
    void p8(std::uint32_t a,std::uint8_t v)const{m.put8(a,v);}
    void pf(std::uint32_t a,float v)const{m.putf(a,v);}
    // The renderer matrix stack word 89B564 (the current matrix) as translated code sees it: with
    // a native stack, its storage mapped at TranslatedMatrixBase while the returned guard lives.
    struct MatrixView{PcRaceMemory* m{};std::size_t mark{};std::uint32_t at{};
        MatrixView()=default;MatrixView(const MatrixView&)=delete;
        ~MatrixView(){if(m)m->release(mark);}};
    void current_matrix(MatrixView& v){
        if(!env.matrices){v.at=u32(0x89b564u);return;}
        auto& st=*env.matrices;
        if(!m.mapped(TranslatedMatrixBase,4)){v.m=&m;v.mark=m.mark();m.map(TranslatedMatrixBase,st.storage.data(),st.storage.size());}
        v.at=TranslatedMatrixBase+std::uint32_t(st.current_offset);}
    struct Regs{std::uint32_t eax{},ecx{},edx{},ebx{},esi{},edi{};};
    // A call with register arguments (a register-argument callee: its port, its translation, or the service).
    std::uint32_t callr(std::uint32_t pc,const Regs& r,std::initializer_list<std::uint32_t> args={}){
        PcRaceCall k{};k.pc=pc;k.eax=r.eax;k.ecx=r.ecx;k.edx=r.edx;k.ebx=r.ebx;k.esi=r.esi;k.edi=r.edi;k.argc=std::uint32_t(args.size());
        unsigned i=0;for(auto a:args)k.args[i++]=a;
        std::uint32_t res{};
        if(env.service_first&&env.service_first(pc))return c.service(k);
        if(bulk_native_call(c,env,k,res))return res;
        if(translated_d3dx_call(m,k,res))return res;
        if(bulk_in_module(pc)){res=bulk_call(m,c.service,k,env.matrices,env.crt_random,env.next);
            return translated_returns_xmm0(pc)?translated_last_xmm0():translated_returns_st0(pc)||bulk_native_st0(pc)?translated_last_st0():res;}
        return c.service(k);
    }
    std::uint32_t call(std::uint32_t pc,std::initializer_list<std::uint32_t> args,std::uint32_t ecx=0,std::uint32_t eax=0){
        PcRaceCall k{};k.pc=pc;k.ecx=ecx;k.eax=eax;k.argc=std::uint32_t(args.size());
        if(args.size()>k.args.size())throw std::logic_error("bulk native: too many call arguments");
        unsigned i=0;for(auto a:args)k.args[i++]=a;
        std::uint32_t r{};
        if(env.service_first&&env.service_first(pc))return c.service(k);
        if(bulk_native_call(c,env,k,r))return r;
        if(translated_d3dx_call(m,k,r))return r;
        if(bulk_in_module(pc)){   // an x87 result comes back as ST0: its float bits, as from a service
            r=bulk_call(m,c.service,k,env.matrices,env.crt_random,env.next);
            return translated_returns_st0(pc)||bulk_native_st0(pc)?translated_last_st0():r;}
        return c.service(k);
    }
    // A tail jump: pc with the caller's registers and stack arguments.
    std::uint32_t forward(std::uint32_t pc,const PcRaceCall& from){
        PcRaceCall k=from;k.pc=pc;
        std::uint32_t r{};
        if(env.service_first&&env.service_first(pc))return c.service(k);
        if(bulk_native_call(c,env,k,r))return r;
        if(bulk_in_module(pc))return bulk_call(m,c.service,k,env.matrices,env.crt_random,env.next);
        return c.service(k);
    }
};
// Locals the ports pass by address: a stack in a region of the module memory no PC data uses
// (mapped on first use; nested ports get their own frames).
constexpr std::uint32_t NativeStackBase=0x0ef90000u,NativeStackSize=0x10000u;
bool g_clear_frames{};
struct FrameGuardN {
    std::uint32_t at,size;
    FrameGuardN(N& n,std::uint32_t bytes):size((bytes+15u)&~15u){
        static thread_local std::array<std::uint8_t,NativeStackSize> stack{};
        static thread_local std::uint32_t top=NativeStackBase+NativeStackSize;
        if(!n.m.mapped(NativeStackBase,4))n.m.map(NativeStackBase,stack.data(),stack.size());
        if(top-size<NativeStackBase)throw std::logic_error("bulk native: frame stack overflow");
        top-=size;at=top;sp=&top;
        if(g_clear_frames)std::memset(stack.data()+(at-NativeStackBase),0,size);   // bulk_native_clear_frames (selftests)
    }
    ~FrameGuardN(){*sp+=size;}
    std::uint32_t* sp{};
    FrameGuardN(const FrameGuardN&)=delete;FrameGuardN& operator=(const FrameGuardN&)=delete;
};
std::uint32_t fbits(float f){std::uint32_t u;std::memcpy(&u,&f,4);return u;}
float ffrom(std::uint32_t u){float f;std::memcpy(&f,&u,4);return f;}
// x87 arithmetic in the game's precision control (driving::X87); _ftol2's low word.
using driving::X87;
std::uint32_t ftol(X87 v){return std::uint32_t(std::uint64_t(driving::x87_ftol64(v)));}
float st(X87 v){return driving::x87_float(v);}
// CVTTSS2SI: truncation; NaN / out of range give 0x80000000.
std::int32_t cvtt_ss(float f){return f>=-2147483648.0f&&f<2147483648.0f?std::int32_t(f):std::int32_t(0x80000000u);}
}
// The ported addresses (sorted).
static const std::uint32_t Ported[]={
    0x401070u,0x401530u,0x4015e0u,0x4021b0u,0x402200u,0x402210u,0x4022b0u,0x402300u,0x402370u,0x402630u,
    0x402890u,0x403080u,0x403560u,0x4035b0u,0x4035c0u,0x4035f0u,0x403690u,0x4036b0u,0x403fb0u,0x405f00u,
    0x406490u,0x406680u,0x409bb0u,0x409f30u,0x409f90u,0x40a010u,0x40a100u,0x40a170u,0x40a7d0u,0x40a900u,0x40a920u,
    0x40a980u,0x40aaf0u,0x40bd10u,0x40e3b0u,0x40ee20u,0x40f4d0u,0x411210u,0x411940u,0x411a50u,0x411b20u,
    0x411b40u,0x411b50u,0x411b60u,0x411bd0u,0x411f60u,0x4122e0u,0x4123b0u,0x412430u,0x412450u,0x4124e0u,0x412690u,0x412700u,0x412770u,0x412880u,0x412ad0u,0x412ce0u,0x412d60u,
    0x412d80u,0x412d90u,0x413070u,0x413090u,0x4130b0u,0x413200u,0x4138a0u,0x4138b0u,0x413910u,0x413930u,
    0x413990u,0x413a60u,0x413a90u,0x413b00u,0x414710u,0x414730u,0x4176d0u,0x417e30u,0x417f70u,0x417f80u,
    0x4197a0u,0x41bd40u,0x420b00u,0x423150u,0x423160u,0x423170u,0x4231b0u,0x4231d0u,0x423400u,0x423940u,
    0x423bd0u,0x423df0u,0x423f40u,0x424090u,0x4242f0u,0x4243c0u,0x429800u,0x429820u,0x429870u,0x429960u,0x429a70u,0x429ac0u,
    0x429b00u,0x429b60u,0x42c390u,0x42ca00u,0x42cfa0u,0x42dcc0u,0x42de60u,0x42def0u,0x42df70u,0x42df90u,
    0x42e020u,0x42e030u,0x42e050u,0x42e060u,0x42e0a0u,0x42e0b0u,0x42e0d0u,0x42e9c0u,0x42eac0u,0x42eb30u,
    0x42ed00u,0x42ef70u,0x42efc0u,0x42f320u,0x42fba0u,0x42fd90u,0x42fe20u,0x430200u,0x4303f0u,0x4304b0u,0x4304d0u,
    0x432cf0u,0x434f70u,0x436240u,0x437980u,0x4390b0u,0x43d2d0u,0x43d4a0u,0x43d4c0u,0x43db00u,0x43eee0u,
    0x43f880u,0x43f9e0u,0x440480u,0x4404b0u,0x4404e0u,0x440590u,0x440d90u,0x440da0u,0x445310u,0x445da0u,0x445ee0u,
    0x445ef0u,0x446120u,0x446150u,0x446190u,0x4461c0u,0x4461d0u,0x4461e0u,0x446220u,0x4462a0u,0x446420u,
    0x4464d0u,0x446510u,0x446710u,0x4467a0u,0x4468a0u,0x446930u,0x447100u,0x447460u,0x4485e0u,0x448730u,
    0x4487d0u,0x448850u,0x4488a0u,0x4489f0u,0x448a50u,0x448ce0u,0x449220u,0x449340u,0x449360u,0x4493d0u,
    0x449470u,0x449940u,0x449e30u,0x44b720u,0x44b7a0u,0x44bc40u,0x44bf80u,0x44bff0u,0x44c910u,0x44c930u,
    0x44c9a0u,0x44c9c0u,0x44d6c0u,0x44f7d0u,0x44f8b0u,0x44f920u,0x44f980u,0x44fb20u,0x44fb60u,0x44fba0u,
    0x44fbe0u,0x44fcc0u,0x451840u,0x451880u,0x451890u,0x451950u,0x451970u,0x452370u,0x453070u,0x453290u,
    0x4532a0u,0x4532b0u,0x4532c0u,0x4532d0u,0x4532f0u,0x4535f0u,0x4537b0u,0x453eb0u,0x454a70u,0x4550f0u,
    0x455130u,0x455940u,0x455b60u,0x455bf0u,0x456290u,0x4562c0u,0x456a60u,0x456d90u,0x456da0u,0x456e20u,
    0x4579d0u,0x457a20u,0x458410u,0x458460u,0x4586f0u,0x4593f0u,0x45a5d0u,0x45abc0u,0x45ae30u,0x45ae40u,
    0x45af40u,0x45af90u,0x45afa0u,0x45b840u,0x465790u,0x465aa0u,0x465df0u,0x465f30u,0x4662f0u,0x466340u,
    0x4664b0u,0x4665e0u,0x466dd0u,0x467a50u,0x468750u,0x468dc0u,0x468e00u,0x4690a0u,0x4695a0u,0x46bb90u,
    0x46bbf0u,0x46bd20u,0x46c250u,0x46c370u,0x46c450u,0x46c490u,0x46c8a0u,0x470210u,0x4758c0u,0x475e80u,
    0x475f50u,0x475f60u,0x477250u,0x477290u,0x477320u,0x477330u,0x477ed0u,0x47d950u,0x47f1e0u,0x480990u,
    0x481770u,0x4819c0u,0x481a40u,0x482820u,0x482de0u,0x483cb0u,0x483ed0u,0x484220u,0x4844b0u,0x484c90u,
    0x4872f0u,0x487310u,0x487910u,0x487920u,0x48b360u,0x48bd40u,0x48bdd0u,0x48bea0u,0x48bed0u,0x48c370u,
    0x48caa0u,0x48cad0u,0x48cae0u,0x48caf0u,0x48cbb0u,0x48cbe0u,0x48d600u,0x48d620u,0x48d650u,0x48d6d0u,
    0x48d7e0u,0x48d8a0u,0x48d950u,0x48dcc0u,0x48dd20u,0x48dd50u,0x48e500u,0x48e550u,0x48e570u,0x48e630u,
    0x48ee70u,0x48ef70u,0x48f2d0u,0x48f4d0u,0x48f5d0u,0x48f950u,0x48f980u,0x48f990u,0x48fa00u,0x48ff50u,
    0x48fff0u,0x491e70u,0x493c10u,0x493dd0u,0x493de0u,0x494010u,0x494030u,0x494070u,0x4940b0u,0x494480u,
    0x494490u,0x4954a0u,0x4954b0u,0x495500u,0x495510u,0x496130u,0x4961b0u,0x496320u,0x499c00u,0x499cc0u,
    0x499e80u,0x499eb0u,0x49b2a0u,0x49b2b0u,0x49d2f0u,0x49d460u,0x49e370u,0x49e4f0u,0x49e6a0u,0x49eef0u,
    0x49ef00u,0x49ef10u,0x49ef20u,0x49ef30u,0x49f3a0u,0x49f510u,0x49f780u,0x49f790u,0x49f800u,0x49f830u,
    0x49f840u,0x49f860u,0x4a7440u,0x4a75f0u,0x4a7690u,0x4a7b30u,0x4a7b40u,0x4a7c50u,0x4a7df0u,0x4a8720u,
    0x4a8870u,0x4a8e70u,0x4ad410u,0x4ad6c0u,0x4ad720u,0x4ad9d0u,0x4ada30u,0x4adf00u,0x4afe30u,0x4afe50u,
    0x4afe60u,0x4afe70u,0x4afeb0u,0x4afec0u,0x4afee0u,0x4b1880u,0x4b1b40u,0x4b1dc0u,0x4b3e30u,0x4b6e30u,0x4b6e80u,
    0x4b6f40u,0x4b6f60u,0x4b6fa0u,0x4b7030u,0x4b7100u,0x4b7110u,0x4b7120u,0x4b7130u,0x4b7140u,0x4b7180u,
    0x4b7200u,0x4b7360u,0x4b7380u,0x4b7440u,0x4b7450u,0x4b7600u,0x4b7660u,0x4b7730u,0x4b7c40u,0x4b7d20u,
    0x4b86b0u,0x4b8840u,0x4b88b0u,0x4b8a20u,0x4ba790u,0x4bab40u,0x4bb7c0u,0x4bc9c0u,0x4bea70u,0x4bead0u,
    0x4c53c0u,0x4c5420u,0x4c5530u,0x4c55b0u,0x4c5890u,0x4c59e0u,0x4c5bb0u,0x4c5bd0u,0x4c5bf0u,0x4c5d30u,
    0x4c5da0u,0x4c5dc0u,0x4c5df0u,0x4c5f50u,0x4c5fc0u,0x4c5fe0u,0x4c6050u,0x4c6120u,0x4c61a0u,0x4c62e0u,
    0x4c6f90u,0x4c6fb0u,0x4c8e90u,0x4c8ff0u,0x4c9b40u,0x4ca2e0u,0x4ca300u,0x4cb460u,0x4cc330u,0x4cc540u,
    0x4cd120u,0x4ce210u,0x4ce340u,0x4cecc0u,0x4cfa70u,0x4d06b0u,0x4d1b90u,0x4d1c50u,0x4d1c80u,0x4d1cf0u,
    0x4d2010u,0x4d2590u,0x4d2800u,0x4d3dd0u,0x4d3de0u,0x4d3e80u,0x4d3ee0u,0x4d4200u,0x4d43f0u,0x4d4430u,
    0x4d46e0u,0x4d5b20u,0x4d5c10u,0x4d5db0u,0x4d6860u,0x4d7240u,0x4d8e70u,0x4d8fc0u,0x4d9080u,0x4d9360u,
    0x4da3d0u,0x4db270u,0x4db320u,0x4db3a0u,0x4db400u,0x4db420u,0x4db450u,0x4dd1e0u,0x4dd480u,0x4dd6c0u,
    0x4dd990u,0x4dda40u,0x4dda90u,0x4ddae0u,0x4ddb30u,0x4dded0u,0x4de750u,0x4de7b0u,0x4de920u,0x4de930u,
    0x4de9b0u,0x4de9d0u,0x4dea40u,0x4deab0u,0x4deb40u,0x4deb60u,0x4debc0u,0x4debe0u,0x4df450u,0x4df6a0u,
    0x4df6c0u,0x4df7b0u,0x4df820u,0x4df8c0u,0x4dfa60u,0x4dfab0u,0x4dfba0u,0x4dfcf0u,0x4dfd10u,0x4dfde0u,
    0x4dfe10u,0x4dfe40u,0x4dfe80u,0x4dfec0u,0x4e0050u,0x4e0070u,0x4e00a0u,0x4e0600u,0x4e0720u,0x4e07a0u,
    0x4e08d0u,0x4e0920u,0x4e0950u,0x4e2000u,0x4e2950u,0x4e32a0u,0x4e3320u,0x4e33a0u,0x4e34e0u,0x4e3610u,
    0x4e36f0u,0x4e3760u,0x4e37a0u,0x4e3870u,0x4e3930u,0x4e3a00u,0x4e3ac0u,0x4e3ba0u,0x4e3d80u,0x4e3de0u,
    0x4e3e70u,0x4e4060u,0x4e4100u,0x4e4150u,0x4e4330u,0x4e43b0u,0x4e4430u,0x4e4700u,0x4e4730u,0x4e4770u,
    0x4e48a0u,0x4e4970u,0x4e4a70u,0x4e4b50u,0x4e4c60u,0x4e4d40u,0x4e4f00u,0x4e52e0u,0x4e5590u,0x4e5640u,
    0x4e5700u,0x4e5720u,0x4e5790u,0x4e5800u,0x4e58d0u,0x4e5a90u,0x4e5ad0u,0x4e5af0u,0x4e5b10u,0x4e5b20u,
    0x4e5bd0u,0x4e5d50u,0x4e5d70u,0x4e5db0u,0x4e5e20u,0x4e60c0u,0x4e6160u,0x4e6200u,0x4e6220u,0x4e62f0u,
    0x4e63a0u,0x4e63d0u,0x4e6620u,0x4e6720u,0x4e6810u,0x4e6830u,0x4e68b0u,0x4e6c80u,0x4e7130u,0x4e7600u,
    0x4e7680u,0x4e76f0u,0x4e7800u,0x4e7970u,0x4e7980u,0x4e7a60u,0x4e7a80u,0x4e7a90u,0x4e7b00u,0x4e7b60u,
    0x4e7d30u,0x4e7d50u,0x4e8a80u,0x4e8f60u,0x4e9c60u,0x4e9dc0u,0x4e9de0u,0x4eaf70u,0x4eb0e0u,0x4eb100u,
    0x4eb160u,0x4eb1c0u,0x4eb1e0u,0x4eb270u,0x4eb290u,0x4eb2c0u,0x4eb2e0u,0x4eb300u,0x4eb3f0u,0x4eb5b0u,
    0x4eb5d0u,0x4eb710u,0x4eb8d0u,0x4eb8f0u,0x4eb900u,0x4eb910u,0x4eb9c0u,0x4eb9e0u,0x4eba00u,0x4ebb50u,
    0x4ebd10u,0x4ebd30u,0x4ebd40u,0x4ebe40u,0x4ebf90u,0x4ec220u,0x4ec290u,0x4ec470u,0x4ec5b0u,0x4ec650u,
    0x4ec850u,0x4ec930u,0x4eca10u,0x4ecaf0u,0x4ecb00u,0x4ecb90u,0x4ecd20u,0x4ecd30u,0x4ecf90u,0x4eddb0u,
    0x4ef150u,0x4ef420u,0x4ef800u,0x4efdb0u,0x4efed0u,0x4f03e0u,0x4f0d70u,0x4f1460u,0x4f1490u,0x4f14c0u,
    0x4f1570u,0x4f15a0u,0x4f15d0u,0x4f15f0u,0x4f1620u,0x4f1650u,0x4f16c0u,0x4f1730u,0x4f1860u,0x4f1ca0u,
    0x4f2060u,0x4f2130u,0x4f21b0u,0x4f3810u,0x4f53c0u,0x4fa890u,0x4fbb30u,0x500230u,0x5024c0u,0x5033f0u,0x503570u,
    0x5035e0u,0x503780u,0x503dd0u,0x5051c0u,0x505370u,0x513240u,0x5134c0u,0x513590u,0x513750u,0x513e90u,
    0x514700u,0x514ac0u,0x514c10u,0x517730u,0x51b740u,0x51bfb0u,0x51d050u,0x51f7e0u,0x520990u,0x521c00u,
    0x535ef0u,
};
#include "platform/bulk_native_net_list.inc"
bool bulk_native_has(std::uint32_t pc){
    const auto* e=Ported+sizeof(Ported)/sizeof(Ported[0]);
    const auto* it=std::lower_bound(Ported,e,pc);
    return (it!=e&&*it==pc)||bulk_native_net_has(pc);
}
// Ports whose result is the x87 ST0 (returned as float bits in EAX).
static const std::uint32_t PortedSt0[]={
    0x401070u,0x449340u,0x449360u,0x449470u,0x449940u,0x449e30u,0x48cad0u,0x48cae0u,0x48caf0u,0x5134c0u,
};
bool bulk_native_st0(std::uint32_t pc){return std::find(std::begin(PortedSt0),std::end(PortedSt0),pc)!=std::end(PortedSt0);}
// Ports whose EAX the original leaves undefined (a stack byte, a scratch value): void.
static const std::uint32_t PortedVoid[]={
    0x401530u,0x405f00u,0x406490u,0x406680u,0x409bb0u,0x4130b0u,0x413930u,0x429a70u,0x4390b0u,0x445ef0u,
    0x446150u,0x446190u,0x446220u,0x4468a0u,0x446930u,0x44bf80u,0x44bff0u,0x44d6c0u,0x455130u,0x45a5d0u,
    0x465aa0u,0x468dc0u,0x468e00u,0x46bb90u,0x477ed0u,0x484c90u,0x48bdd0u,0x48d6d0u,0x4ad6c0u,0x4ad720u,
    0x4ad9d0u,0x4ada30u,0x4adf00u,0x4b7200u,0x4b7d20u,0x4d43f0u,0x4fa890u,0x500230u,0x5035e0u,0x503780u,
    // destructor bodies: EAX is the restored SEH head; their only caller, the scalar deleting
    // destructor (403693 / 4E5E23 / 4EB713 / 4EBB53), returns `mov eax,esi` without reading it
    0x4036b0u,0x4e5bd0u,0x4eb5d0u,0x4eba00u,
    // event callbacks whose EAX the event control never reads
    0x4b6e30u,0x4b7600u,0x4b7c40u,0x4f1860u,
};
// Host test hook (bulk_selftest): the ports' frames zeroed on allocation.
void bulk_native_clear_frames(bool on){g_clear_frames=on;}
bool bulk_native_void(std::uint32_t pc){return std::find(std::begin(PortedVoid),std::end(PortedVoid),pc)!=std::end(PortedVoid)||bulk_native_net_void(pc);}
// Ports whose original takes register arguments beyond EAX / ECX (PcRaceCall edx / ebx / esi / edi).
static const std::uint32_t PortedRegs[]={
    0x4015e0u,0x411b60u,0x411bd0u,0x411f60u,0x4122e0u,0x4123b0u,0x4124e0u,0x412690u,0x412700u,0x412770u,0x412880u,0x412ad0u,0x412ce0u,0x420b00u,0x423400u,0x423df0u,0x4243c0u,0x429b00u,
    0x42eac0u,0x42fba0u,0x430200u,0x44f980u,0x456290u,0x458460u,0x4662f0u,0x483ed0u,0x484220u,0x48bd40u,
    0x49e6a0u,0x4ad6c0u,0x4ad720u,0x4ad9d0u,0x4ada30u,0x4adf00u,0x500230u,0x5024c0u,0x5033f0u,0x503570u,
    0x5035e0u,0x503780u,
};
std::vector<std::uint32_t> bulk_native_reg_list(){std::vector<std::uint32_t> v;for(auto p:PortedRegs)if(p)v.push_back(p);return v;}
std::vector<std::uint32_t> bulk_native_list(){std::vector<std::uint32_t> v(std::begin(Ported),std::end(Ported));v.insert(v.end(),std::begin(PortedNet),std::end(PortedNet));return v;}
std::uint32_t (*bulk_boxes_4f9000)(PcRaceContext&,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)=traffic_boxes_4f9000;
bool bulk_native_call(PcRaceContext& c,const BulkEnv& env,const PcRaceCall& k,std::uint32_t& eax){
    N n(c,env);
    switch(k.pc){
    // 4F3810(dst,preset,count,index): return dst after four ordered DWORD copies.
    // Keep the real source-address API distinct from this hidden-destination ABI.
    // The original loads each word immediately before storing it: overlaps retain
    // that forward-copy behavior rather than the semantics of a snapshot/memmove.
    case 0x4f3810u:{
        const std::uint32_t dst=k.args[0];
        const std::uint32_t src=sp_record_4f3810(k.args[1],k.args[2],k.args[3]);
        for(std::uint32_t offset=0;offset<16u;offset+=4u)n.p32(dst+offset,n.u32(src+offset));
        eax=dst;return true;}
    // 4F1860: the course script lists released. The blobs of the lists 84D91C / 84D90C (4F14C0 entry
    // +0, 580C38); for each entry of 84D95C the first 84D92C entry with the same key: its release
    // function 71ED6C[i * 4] (cdecl) on the 84D95C entry +4; then the six list blocks (each
    // { count, data, used, capacity }) freed with their element destructors (4F1460 / 4F1570 on
    // +80, 4F16C0 / 4F1650 on the block, 4F1490 on +100; 5801A7) and zeroed.
    case 0x4f1860u:{
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n.u32(0x84d91cu));++i)n.call(0x580c38u,{n.u32(n.call(0x4f14c0u,{i},0x84d91cu))});
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n.u32(0x84d90cu));++i)n.call(0x580c38u,{n.u32(n.call(0x4f14c0u,{i},0x84d90cu))});
        for(std::uint32_t b=0;std::int32_t(b)<std::int32_t(n.u32(0x84d95cu));++b)
            for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n.u32(0x84d92cu));++i){
                const std::uint32_t key=n.u32(n.call(0x4f14c0u,{i},0x84d92cu));
                if(key!=n.u32(n.call(0x4f1730u,{b},0x84d95cu)))continue;
                const std::uint32_t e=n.call(0x4f1730u,{b},0x84d95cu);
                n.call(n.u32(0x71ed6cu+i*16u),{n.u32(e+4u)});
                break;}
        auto block=[&](std::uint32_t at,std::uint32_t helper,std::uint32_t field){
            if(const std::uint32_t v=n.u32(at+4u)){
                if(field==~0u)n.call(helper,{},v);
                else if(const std::uint32_t o=n.u32(v+field))n.call(helper,{1u},o);
                n.call(0x5801a7u,{v});}
            n.p32(at+4u,0u);n.p32(at+8u,0u);n.p32(at,0u);n.p32(at+0xcu,0u);};
        block(0x84d90cu,0x4f1460u,0x80u);
        block(0x84d91cu,0x4f1460u,0x80u);
        block(0x84d92cu,0x4f1570u,0x80u);
        block(0x84d94cu,0x4f16c0u,~0u);
        block(0x84d93cu,0x4f1490u,0x100u);
        block(0x84d95cu,0x4f1650u,~0u);
        eax=0u;return true;}
    // 40A7D0(out, v): D3DXVec3TransformCoord (43939A) of v by the current matrix ([89B564]).
    case 0x40a7d0u:{N::MatrixView mv;n.current_matrix(mv);
        eax=n.call(0x43939au,{k.args[0],k.args[1],mv.at});return true;}
    // 449470(angle): the angle wrapped: [5A29DC] taken off while above [6280C8], added while below
    // [5A29D8] (SSE); ST0 = the result (float bits).
    case 0x449470u:{float x;std::memcpy(&x,&k.args[0],4);
        const float hi=n.f32(0x6280c8u),step=n.f32(0x5a29dcu),lo=n.f32(0x5a29d8u);
        while(x>hi)x=x-step;
        while(lo>x)x=x+step;
        std::memcpy(&eax,&x,4);return true;}
    // 449940(sx, sy, &point, &out): the point through the current matrix (40A7D0); |z| below
    // [6281F0]: out = 0 and ST0 = [619A34]; else k = 1 / -z, out = (k*sx*x, y*(k*sy), z), ST0 = k*sy.
    case 0x449940u:{
        auto f=[](std::uint32_t u){float v;std::memcpy(&v,&u,4);return v;};
        std::array<std::uint8_t,16> local{};
        const auto mark=n.m.mark();constexpr std::uint32_t L=0x0efb7f00u;n.m.map(L,local.data(),local.size());
        n.call(0x40a7d0u,{L,k.args[2]});
        const float x=n.f32(L),y=n.f32(L+4u),z=n.f32(L+8u);
        n.m.release(mark);
        const std::uint32_t out=k.args[3];
        float r;
        if(n.f32(0x6281f0u)>std::fabs(z)){n.pf(out+8u,0.f);n.pf(out+4u,0.f);n.pf(out,0.f);r=n.f32(0x619a34u);}
        else{const float inv=n.f32(0x62806cu)/(0.f-z);
            n.pf(out,(inv*f(k.args[0]))*x);r=inv*f(k.args[1]);
            n.pf(out+4u,y*r);n.pf(out+8u,z);}
        std::memcpy(&eax,&r,4);return true;}
    // The matrix stack of the translated callers (89B564 current, 89B568 depth) when they run on a
    // native stack: 409F30 push an identity, 409F90 push a copy of the matrix at arg, 40A010 pop,
    // 40A170 load the matrix at arg (pc_matrix_stack). Without one the translation runs.
    case 0x409f30u:case 0x409f90u:case 0x40a010u:case 0x40a170u:{
        if(!env.matrices)return false;
        auto& st=*env.matrices;
        if(k.pc==0x409f30u)driving::pc_matrix_push_unit(st);
        else if(k.pc==0x409f90u)driving::pc_matrix_push_load(st,n.m.bytes(k.args[0],64));
        else if(k.pc==0x40a010u)driving::pc_matrix_pop(st);
        else driving::pc_matrix_load(st,n.m.bytes(k.args[0],64));
        eax=k.eax;return true;}
    // 40A100 stores the nine orientation words; EAX ends at destination+24.
    case 0x40a100u:{
        if(!env.matrices)return false;
        driving::pc_matrix_store_rotation(*env.matrices,n.m.bytes(k.args[0],44));
        eax=k.args[0]+0x24u;return true;}
    // 449360(angle): fsin; ST0 (float bits).
    case 0x449360u:{float a;std::memcpy(&a,&k.args[0],4);const float v=driving::x87_float(driving::x87_sin(driving::X87(a)));
        std::memcpy(&eax,&v,4);return true;}
    // 482820 / 481A40 / 46C250: the C2C request manager's ports (race_requests.cpp) when the
    // translated manager code calls them; outside its block the translation runs.
    case 0x482820u:case 0x481a40u:case 0x46c250u:return race_requests_native(c,k,eax);
    // 403080 (ECX = the joystick, vtable +44): the three 0x14-dword tables +1D4 / +224 / +274
    // cleared, +1D0 = 1. EAX = 0 (rep stos).
    case 0x403080u:{const std::uint32_t o=k.ecx;
        for(std::uint32_t i=0;i<0x3cu;++i)n.p32(o+0x1d4u+i*4u,0u);
        n.p8(o+0x1d0u,1u);eax=0u;return true;}
    // 403560 (ECX = the joystick, vtable +58): the first of the 32 buttons +2A4.. above 30, else -1.
    case 0x403560u:{const std::uint32_t o=k.ecx;eax=0xffffffffu;
        for(std::uint32_t i=0;i<0x20u;++i)if(n.u8(o+0x2a4u+i)>0x1eu){eax=i;break;}
        return true;}
    // 4B6E30 (event function 0x13 init): 40EC60(-1), 401050, 49A650 (a RET: its argument 1 when
    // 453300 and 455B20 <= 0, else 0), 49A650(0, 0), [842854] = -1.
    case 0x4b6e30u:{
        n.call(0x40ec60u,{0xffffffffu});n.call(0x401050u,{});
        const bool one=n.call(0x453300u,{})!=0u&&n.call(0x455b20u,{})==0u;
        n.call(0x49a650u,{one?1u:0u});n.call(0x49a650u,{0u,0u});
        n.p32(0x842854u,0xffffffffu);eax=0xffffffffu;return true;}
    // 4B7C40 (event function 0x13 destroy): 428600, 401030(0), 45AF40, 487240; [842860] = [842820] = 0,
    // [842880] toggled 0 / 1; the sprites 687774 / 687778 released, then 687774 = 428320(330001, 1, 0)
    // and 687778 = 428320(330000, 1, 0) unless it is held with [842888] = 1; [842888] = 1.
    case 0x4b7c40u:{
        n.call(0x428600u,{});n.call(0x401030u,{0u});n.call(0x45af40u,{});n.call(0x487240u,{});
        n.p32(0x842860u,0u);n.p32(0x842820u,0u);
        n.p32(0x842880u,n.u32(0x842880u)+1u>=2u?0u:n.u32(0x842880u)+1u);
        n.call(0x4285a0u,{n.u32(0x687774u)});n.p32(0x687774u,0xffffffffu);
        n.call(0x4285a0u,{n.u32(0x687778u)});n.p32(0x687778u,0xffffffffu);
        n.p32(0x687774u,n.call(0x428320u,{0x330001u,1u,0u}));
        if(std::int32_t(n.u32(0x687778u))>=0){
            if(n.u32(0x842888u)==1u){eax=1u;return true;}
            n.call(0x4285a0u,{n.u32(0x687778u)});n.p32(0x687778u,0xffffffffu);}
        eax=n.call(0x428320u,{0x330000u,1u,0u});n.p32(0x687778u,eax);
        n.p32(0x842888u,1u);eax=1u;return true;}
    // 521C00(flags) (ECX = the object, vtable 5EA328 +0): the base scalar deleting destructor:
    // vtable 5EA328, flag 1 frees it (5801A7). EAX = the object.
    case 0x521c00u:{const std::uint32_t o=k.ecx;n.p32(o,0x5ea328u);if(k.args[0]&1u)n.call(0x5801a7u,{o});eax=o;return true;}
    // 402370 (ECX = the object): its vtable +4C, then a tail jump to +48.
    case 0x402370u:{const std::uint32_t o=k.ecx;n.call(n.u32(n.u32(o)+0x4cu),{},o);eax=n.forward(n.u32(n.u32(o)+0x48u),k);return true;}
    // 49F840(work) (event functions 0x2A / 0x5B display): [work] 8 -> 46BD30, else 4AE5F0 (tail jumps).
    case 0x49f840u:eax=n.forward(n.u32(k.args[0])==8u?0x46bd30u:0x4ae5f0u,k);return true;
    // 4B7600 (event function 0x13 display): 49EED0; in entry state 0x16 (842840): 4B7180 (a tail jump
    // when 49EED0 gave 4), then while 43F910 < 0x960 the ranking board 4B46F0 (tail jump).
    case 0x4b7600u:{
        eax=n.call(0x49eed0u,{});
        if(n.u32(0x842840u)!=0x16u)return true;
        if(eax==4u){eax=n.forward(0x4b7180u,k);return true;}
        n.call(0x4b7180u,{});
        eax=n.call(0x43f910u,{});
        if(std::int32_t(eax)<0x960)name_entry_display_4b46f0(c);   // the ranking board (race_name_entry.cpp)
        return true;}
    // 4D1C50 (ECX = the screen): 51EDC0(+51C), the vtable +C of +273C8, then a tail jump to +27854's +C.
    case 0x4d1c50u:{const std::uint32_t o=k.ecx;
        n.call(0x51edc0u,{},o+0x51cu);
        n.call(n.u32(n.u32(o+0x273c8u)+0xcu),{},o+0x273c8u);
        PcRaceCall t=k;t.ecx=o+0x27854u;eax=n.forward(n.u32(n.u32(o+0x27854u)+0xcu),t);return true;}
    // 4E08D0 (ECX = the screen): while +143C is clear, 4ED3E0(+34), the vtable +8 / +C of +18C,
    // 4EDB90(+70) and a tail jump to 4EDB90(+FC); else AL = +143C.
    case 0x4e08d0u:{const std::uint32_t o=k.ecx;
        if(n.u8(o+0x143cu)){eax=(k.eax&~0xffu)|n.u8(o+0x143cu);return true;}
        n.call(0x4ed3e0u,{},o+0x34u);
        const std::uint32_t s=o+0x18cu;
        n.call(n.u32(n.u32(s)+8u),{},s);n.call(n.u32(n.u32(s)+0xcu),{},s);
        n.call(0x4edb90u,{},o+0x70u);
        PcRaceCall t=k;t.ecx=o+0xfcu;eax=n.forward(0x4edb90u,t);return true;}
    // 51F7E0(count): new[] count * 0x7C (580C33), each element constructed (521C60); 0 when the
    // allocation fails.
    case 0x51f7e0u:{const std::uint32_t count=k.args[0];
        const std::uint32_t at=n.call(0x580c33u,{count*0x7cu});
        if(at)for(std::uint32_t i=0;i<count;++i)n.call(0x521c60u,{},at+i*0x7cu);
        eax=at;return true;}
    // 402890 (ECX = the input device): unacquired when DirectInput ([8606E8]) and its device +C
    // exist: its vtable +C(0) succeeding releases the device (COM +8), +C = 0; +4 = 0. AL = 1.
    case 0x402890u:{const std::uint32_t o=k.ecx;
        std::uint32_t r=n.u32(0x8606e8u);
        if(r&&n.u32(o+0xcu)){
            r=n.u32(o+0xcu);
            r=n.call(n.u32(n.u32(o)+0xcu),{0u},o);
            if(r&0xffu){const std::uint32_t d=n.u32(o+0xcu);r=n.call(n.u32(n.u32(d)+8u),{d},d);n.p32(o+0xcu,0);}}
        n.p8(o+4u,0);eax=(r&~0xffu)|1u;return true;}
    // 4036B0 (ECX = the input device): the destructor: as the derived class (vtable 624B88, its
    // unacquire 624B94) then the base (624AD8, 624AE4): each time the device +C released (COM +8)
    // when DirectInput [8606E8] and +C exist and the unacquire succeeds; +4 = 0.
    case 0x4036b0u:{const std::uint32_t o=k.ecx;eax=0xffffffffu;   // EAX: the empty SEH chain fs:[0]
       
        for(const auto [vt,unacq]:{std::pair{0x624b88u,0x624b94u},std::pair{0x624ad8u,0x624ae4u}}){
            n.p32(o,vt);
            if(n.u32(0x8606e8u)&&n.u32(o+0xcu)){
                eax=n.call(n.u32(unacq),{0u},o);
                if(eax&0xffu){const std::uint32_t d=n.u32(o+0xcu);eax=n.call(n.u32(n.u32(d)+8u),{d},d);n.p32(o+0xcu,0);}}
            n.p8(o+4u,0);}
        return true;}
    // 4022B0(flags) (ECX = the input device): the base destructor (vtable 624AD8; the device +C
    // released as in 4036B0) and freed (5801A7) when bit 0. EAX = the device.
    case 0x4022b0u:{const std::uint32_t o=k.ecx;
        n.p32(o,0x624ad8u);
        if(n.u32(0x8606e8u)&&n.u32(o+0xcu)&&(n.call(n.u32(0x624ae4u),{0u},o)&0xffu)){
            const std::uint32_t d=n.u32(o+0xcu);n.call(n.u32(n.u32(d)+8u),{d},d);n.p32(o+0xcu,0);}
        n.p8(o+4u,0);
        if(k.args[0]&1u)n.call(0x5801a7u,{o});
        eax=o;return true;}
    // 403690(flags) (ECX = the input device): 4036B0, freed (5801A7) when bit 0. EAX = the device.
    case 0x403690u:n.call(0x4036b0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 403FB0: the input devices 8606D4[0..[95AEC4]-1] closed (vtable +8) and deleted (vtable +0
    // (1)), the slots cleared; DirectInput [8606E8] released (COM +8) and cleared.
    case 0x403fb0u:{
        eax=n.u32(0x95aec4u);
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n.u32(0x95aec4u));++i){
            std::uint32_t d=n.u32(0x8606d4u+i*4u);
            if(d)n.call(n.u32(n.u32(d)+8u),{},d);
            d=n.u32(0x8606d4u+i*4u);
            if(d)n.call(n.u32(n.u32(d)),{1u},d);
            n.p32(0x8606d4u+i*4u,0);eax=n.u32(0x95aec4u);}
        if(const std::uint32_t g=n.u32(0x8606e8u)){eax=n.call(n.u32(n.u32(g)+8u),{g},g);n.p32(0x8606e8u,0);}
        else eax=0;
        return true;}
    // 43F9E0(b) (cdecl): mov al,[esp+4] / mov [780270],al / ret: the game-state byte set; EAX keeps
    // the caller's upper bytes. 42F320(b): mov cl,[esp+4] / mov al,[95B250] / mov [95B250],cl / ret:
    // the sound byte exchanged, AL = the old byte (CL is clobbered with the argument). Raw guest
    // leaves of the key-44 owner 4D5C10/4D7140 (the typed owner keeps its own copies).
    case 0x43f9e0u:n.p8(0x780270u,std::uint8_t(k.args[0]));eax=(k.eax&~0xffu)|(k.args[0]&0xffu);return true;
    case 0x42f320u:{const std::uint8_t old=n.u8(0x95b250u);n.p8(0x95b250u,std::uint8_t(k.args[0]));
        eax=(k.eax&~0xffu)|old;return true;}
    // 42FBA0 (ESI = the track, -1: none): the streamed BGM: when sound is on ([95B248]) the
    // current stream [95B24C] deleted (vtable +0(1)) and cleared; then ".\Sound\%s" (6268EC) of
    // the track name 771AD8[track] opened as a kind-3 voice (411F60, device [74358C], 0x80,
    // the guid 607968, 0x40000) into 95B24C, and played looping at the volume [95B240] (412770)
    // when above -10000.
    case 0x42fba0u:{const std::uint32_t track=k.esi;eax=(n.u32(0x735a00u)&~0xffu)|n.u8(0x95b248u);
        if(!n.u8(0x95b248u))return true;
        if(const std::uint32_t c=n.u32(0x95b24cu))eax=n.call(n.u32(n.u32(c)),{1u},c);
        n.p32(0x95b24cu,0);
        if(track==0xffffffffu)return true;
        FrameGuardN fg(n,0x100u);
        n.call(0x5802ddu,{fg.at,0x6268ecu,n.u32(0x771ad8u+track*4u)});
        eax=n.callr(0x411f60u,{0,3u,n.u32(0x74358cu),0,0,0},
            {0x95b24cu,fg.at,3u,0x80u,n.u32(0x607968u),n.u32(0x60796cu),n.u32(0x607970u),n.u32(0x607974u),0x40000u});
        const std::uint32_t v=n.u32(0x95b24cu);
        if(!v)return true;
        eax=n.u32(0x95b240u);
        if(std::int32_t(eax)<=-10000)return true;
        eax=n.callr(0x412770u,{0,0,0,0,0,v},{1u,eax,0xffffffffu,0u,0u,0u});
        return true;}
    // 4EF800: the default area table 84BD08 (0, 3, 5, 0x14, 0xF, 5 x 4, 0x50, 0, -1). AL = 5.
    case 0x4ef800u:
        n.p16(0x84bd08u,0);n.p8(0x84bd0au,3u);n.p8(0x84bd0bu,5u);n.p8(0x84bd0cu,0x14u);n.p8(0x84bd0du,0xfu);
        for(std::uint32_t a=0x84bd0eu;a<0x84bd12u;++a)n.p8(a,5u);
        n.p8(0x84bd12u,0x50u);n.p8(0x84bd13u,0);n.p16(0x84bd14u,0xffffu);
        eax=(k.eax&~0xffu)|5u;return true;
    // 4B6F40: the demo record of the attract step [842860] (0x44 each) in the loaded data 45AE30;
    // 0 when none is loaded.
    case 0x4b6f40u:{const std::uint32_t d=n.call(0x45ae30u,{});eax=d?n.u32(0x842860u)*0x44u+d:0u;return true;}
    // 44FBE0(slot): an area loader slot dropped: steps 1..2 free the handle +14 (440CD0, checked
    // twice as the EXE does), steps 1, 2 and 4 clear +24 / +28 and close the file +8 (423BD0);
    // then 44F950 (EAX = slot) clears it. A null or unused slot is left alone.
    case 0x44fbe0u:{const std::uint32_t o=k.args[0];eax=k.eax;
        if(!o||!n.u32(o))return true;
        const std::int32_t st=std::int32_t(n.u32(o+4u));
        if(st>0&&(st<=2||st==4)){
            if(st<=2&&n.u32(o+0x14u))n.call(0x440cd0u,{o+0x14u});
            if(n.u32(o+0x14u))n.call(0x440cd0u,{o+0x14u});
            n.p32(o+0x24u,0);n.p32(o+0x28u,0);
            if(n.u32(o+8u))n.call(0x423bd0u,{n.u32(o+8u)});}
        eax=n.callr(0x44f950u,{o});return true;}
    // 45AE40(i): the attract data loader: state [7F1960] 0 requests the file 63E770[i] (44FD80
    // mode 9 into [7F1974], state 1, 1); 1 waits for it (44F880) and takes it (44FC60 into
    // 7F1958 / 7F1970 / 7F1964, state 2, 0; still loading: 1); 2: 0.
    case 0x45ae40u:{
        const std::uint32_t st=n.u32(0x7f1960u);
        if(st==0u){n.p32(0x7f1974u,n.call(0x44fd80u,{n.u32(0x63e770u+k.args[0]*4u),9u}));n.p32(0x7f1960u,1u);eax=1;return true;}
        if(st==1u){
            if(!n.call(0x44f880u,{n.u32(0x7f1974u)})){eax=1;return true;}
            n.call(0x44fc60u,{n.u32(0x7f1974u),0x7f1958u,0x7f1970u,0x7f1964u});
            n.p32(0x7f1974u,0);n.p32(0x7f1960u,2u);}
        eax=0;return true;}
    // 446510(i) (ECX = the rankings list): the caption of slot i on the current page (entry
    // [+408] * 8 + i, skipped when its +8 or +18 is -1): font 9, scale 1, colour 0xE, -1, glyph
    // set 0xA (slots above 1, X - 0x14) or 9 (X + 0x11) at the 59DC84 position (X - 59DCA4[i] +
    // 0x140, Y + 0xF0), the text 465EB0(+18) printed "%s" (626468, 42CDD0).
    case 0x446510u:{const std::uint32_t o=k.ecx,i=k.args[0];
        eax=i+n.u32(o+0x408u)*8u;
        if(n.u32(o+eax*4u+8u)==0xffffffffu||n.u32(o+eax*4u+0x18u)==0xffffffffu)return true;
        n.call(0x42ca60u,{9u});n.call(0x42cc60u,{0x3f800000u,0x3f800000u});n.call(0x42ccb0u,{0xeu});n.call(0x42cca0u,{0xffffffffu});
        std::int32_t x;
        if(std::int32_t(i)>1){n.call(0x42c360u,{0xau});x=cvtt_ss(n.f32(0x59dc84u+i*8u))-0x14;}
        else{n.call(0x42c360u,{9u});x=cvtt_ss(n.f32(0x59dc84u+i*8u))+0x11;}
        x=x-std::int32_t(n.u32(0x59dca4u+i*4u))+0x140;
        n.call(0x42cc00u,{std::uint32_t(x),std::uint32_t(cvtt_ss(n.f32(0x59dc88u+i*8u))+0xf0)});
        const std::uint32_t t=n.call(0x465eb0u,{n.u32(o+(i+n.u32(o+0x408u)*8u)*4u+0x18u)});
        eax=n.call(0x42cdd0u,{0x626468u,t});return true;}
    // 466340(slot): a ghost received into 672E08 taken for the slot: copied (449A60) into a
    // fresh 0x9CAC-byte record (580253) when tagged "NHOT", its whole size +100 copied again and
    // into a 0x9E00-byte work copy; kept when its course +4 is within 449C10(0, 0, 0xF, 0) ..
    // 449C10(0, 0x11, 0x1E, 0) and its checksum 449A80(work, size, with +FC = 0xFFFF) matches
    // +FC: copied into [7F9224] + slot * 0x9CAC, 4662B0 (EAX = record, ECX = slot), 7F91F8[slot]
    // = the second argument (2 when 0). Both blocks freed (580BC2).
    case 0x466340u:{
        const std::uint32_t rec=n.call(0x580253u,{0x9cacu}),work=n.call(0x580253u,{0x9e00u});
        for(std::uint32_t a=0;a<0x9e00u;a+=4u)n.p32(work+a,0);
        for(std::uint32_t a=0;a<0x9cacu;a+=4u)n.p32(rec+a,0);
        const std::int32_t slot=std::int8_t(std::uint8_t(k.args[0]));
        const std::uint32_t so=std::uint32_t(slot)*4u;
        n.p32(0x7f91f8u+so,0);
        n.call(0x449a60u,{rec,0x672e08u,0x120u});
        if(n.u32(rec)==0x544f484eu){
            const std::uint32_t size=n.u32(rec+0x100u);
            n.call(0x449a60u,{rec,0x672e08u,size});
            n.call(0x449a60u,{work,rec,0x9cacu});
            if(n.u32(rec+4u)>n.call(0x449c10u,{0u,0u,0xfu,0u})&&!(n.u32(rec+4u)>n.call(0x449c10u,{0u,0x11u,0x1eu,0u}))){
                n.p32(work+0xfcu,0xffffu);
                if((n.call(0x449a80u,{work,size})&0xffffu)==n.u32(rec+0xfcu)){
                    n.call(0x449a60u,{n.u32(0x7f9224u)+std::uint32_t(slot)*0x9cacu,rec,0x9cacu});
                    n.callr(0x4662b0u,{rec,std::uint32_t(slot)});
                    n.p32(0x7f91f8u+so,k.args[1]?k.args[1]:2u);}}}
        n.call(0x580bc2u,{work});eax=n.call(0x580bc2u,{rec});return true;}
    // 513E90(robot, mesh, bones) (the rob disp body when [712E34] = 0; it is 1 in the EXE): the
    // mesh's bone slots +10 (count +6) indexed (a set top bit: 8573D0[slot], else a local
    // table at +170 of the frame), the bone limit word +10 of 4F1EF0(robot). Flag 1 of [712E38]:
    // the rigid parts +8 (count +2, 8 bytes each: bone word, primitive) under the saved view
    // (40A0D0 / 40A170) times the bone (the bones array + bone * 0x40 when given and the top bit
    // is set, else 4F1EC0(robot, bone); none: 40A020), drawn by 405360(primitive, 0, 0, 0, -1,
    // 0). Flag 2: the skinned parts +C (count +4, 0x14 each: weights count +2, bone words +4,
    // primitive +10): each bone's matrix (bone x palette [+18] + slot * 0x40) stored at +70 of
    // the frame + n * 0x40, then 405580(primitive, 0, 0, -1, the matrices, count).
    case 0x513e90u:{const std::uint32_t rob=k.args[0],mesh=k.args[1],bones=k.args[2];
        FrameGuardN fg(n,0x580u);auto L=[&](std::uint32_t off){return fg.at+off;};
        eax=n.call(0x4f1ef0u,{},rob);
        const std::int16_t limit=std::int16_t(n.u16(eax+0x10u));
        const std::uint32_t flags=n.u32(0x712e38u),palette=n.u32(mesh+0x18u);
        std::uint32_t list=n.u32(mesh+0xcu),rigid=n.u32(mesh+8u);
        const std::int32_t slots=std::int16_t(n.u16(mesh+6u));
        eax=slots>0?std::uint32_t(slots):0u;                       // the loop counter
        for(std::int32_t i=0,cnt=slots;i<cnt;++i){
            const std::uint16_t v=n.u16(n.u32(mesh+0x10u)+std::uint32_t(i)*2u);
            if(v&0x8000u)n.p32(0x8573d0u+(v&0x7fffu)*4u,std::uint32_t(i));
            else n.p32(L(0x170u)+std::uint32_t(v)*4u,std::uint32_t(i));}
        auto bone_of=[&](std::uint32_t key){return n.call(0x4f1ec0u,{key},rob);};
        if(flags&1u){
            n.call(0x40a0d0u,{L(0x30u)});
            for(std::int32_t c=std::int16_t(n.u16(mesh+2u));c>0;--c,rigid+=8u){
                const std::uint32_t key=n.u32(rigid),idx=key&0x7fffu;
                if(!(std::int32_t(limit)>std::int32_t(idx)))continue;
                if(bones&&(key&0x8000u)){n.call(0x40a170u,{L(0x30u)});n.call(0x40a220u,{bones+idx*0x40u});}
                else if(!(key&0x8000u)){
                    if(const std::uint32_t r=bone_of(key)){n.call(0x40a170u,{L(0x30u)});n.call(0x40a220u,{r});}
                    else n.call(0x40a020u,{});}
                else n.call(0x40a020u,{});
                n.call(0x405360u,{n.u32(rigid+4u),0u,0u,0u,0xffffffffu,0u});}
            eax=n.call(0x40a170u,{L(0x30u)});}
        if(flags&2u){
            n.call(0x40a0d0u,{L(0x30u)});
            const std::int32_t parts=std::int16_t(n.u16(mesh+4u));
            eax=parts>0?0u:std::uint32_t(parts);                   // the part counter at the end
            for(std::int32_t c=parts;c>0;--c,list+=0x14u){
                const std::int32_t weights=std::int16_t(n.u16(list+2u));
                for(std::int32_t j=0;j<weights;++j){
                    const std::uint16_t w=n.u16(list+4u+std::uint32_t(j)*2u);
                    if(!(limit>std::int16_t(w&0x7fffu)))continue;
                    n.call(0x40a170u,{L(0x30u)});
                    std::uint32_t slot;
                    if(w&0x8000u){
                        slot=n.u32(0x8573d0u+(w&0x7fffu)*4u);
                        if(bones)n.call(0x40a220u,{bones+(w&0x7fffu)*0x40u});}
                    else{
                        const std::int32_t b=std::int16_t(w);
                        slot=n.u32(L(0x170u)+std::uint32_t(b)*4u);
                        if(const std::uint32_t r=bone_of(std::uint32_t(b)))n.call(0x40a220u,{r});}
                    n.call(0x40a220u,{palette+slot*0x40u});
                    n.call(0x40a0d0u,{L(0x70u)+std::uint32_t(j)*0x40u});}
                n.call(0x40a170u,{L(0x30u)});
                n.call(0x405580u,{n.u32(list+0x10u),0u,0u,0xffffffffu,L(0x70u),std::uint32_t(weights)});}}
        return true;}
    // ---- Functions the tracker files as platform but which hold game logic ----
    // 417E30: the renderer teardown: the COM objects 95AFCC / 95AFC4 / 95AFC8 released (+8) and
    // cleared, 40BD10, 40F650 (EBX = 95C058), 95B218 released, the block 956BEC freed (440CD0),
    // 4489C0, 413F50, the texture sets 956D88.. (0x2C each, 430200 with ESI), 429A70, 414DF0,
    // the Bink movie [95AF18] closed (import 596250), then 8A8C00 / 8A8C04 / 89A548 / 89F680 /
    // 95AF9C released when set and 8A8C84 / 955A40 released.
    case 0x417e30u:{
        auto release=[&](std::uint32_t at,bool clear){
            const std::uint32_t o=n.u32(at);if(!o&&clear)return;
            eax=n.call(n.u32(n.u32(o)+8u),{o});if(clear)n.p32(at,0);};
        release(0x95afccu,true);release(0x95afc4u,true);release(0x95afc8u,true);
        n.call(0x40bd10u,{});
        n.callr(0x40f650u,{0,0,0,0x95c058u});
        release(0x95b218u,true);
        n.call(0x440cd0u,{0x956becu});
        n.call(0x4489c0u,{});n.call(0x413f50u,{});
        for(std::uint32_t t=0x956d88u;t<0x957a6cu;t+=0x2cu)n.callr(0x430200u,{0,0,0,0,t});
        n.call(0x429a70u,{});n.call(0x414df0u,{});
        if(const std::uint32_t mv=n.u32(0x95af18u)){n.call(n.u32(0x596250u),{mv});n.p32(0x95af18u,0);}
        for(const std::uint32_t at:{0x8a8c00u,0x8a8c04u,0x89a548u,0x89f680u,0x95af9cu})release(at,true);
        release(0x8a8c84u,false);release(0x955a40u,false);
        return true;}
    // 42E0D0(name, id): one step of the PMT model loader for the resource 448810(id) (id kept in
    // 77142C; 440D50 by its kind +30, a [955A5C] ms sleep (import 596124)), by the state
    // [95B224]: 1 opens the file (4239C0 "rb") and reads its 0x10-byte header into 957BD0
    // (423CF0); 2 sizes the blocks (+3C = [957BD8], the main block 580253 with {base, kind} at
    // its end in +28; the texture block +8 from 451950 / 48BEA0 for kinds 0xA / 0xB, else
    // 411940([957BDC])) and reads both; 3 / 4 wait for them, 4 then builds the model (42E490,
    // EAX = the resource), closes the file and returns 0; 5 / 6 run 42E4F0 / 42E8C0 for up to
    // [628064] of the 449DF0 clock and, when they finish, 42E850 (EAX = the resource) / mark it
    // loaded (+10 = 1, +14 = 7, the texture block released by kind, state 0). 440D90 brackets.
    // EAX = 1 (0 when the file was just read).
    case 0x42e0d0u:{const std::uint32_t name=k.args[0],id=k.args[1];
        std::uint32_t ret=1;
        const std::uint32_t r=n.call(0x448810u,{id});
        n.p32(0x77142cu,id);
        n.call(0x581000u,{name,0x6268e4u});
        auto kind_in=[&](std::initializer_list<std::uint32_t> l){const std::uint32_t kd=n.u32(r+0x30u);for(auto v:l)if(kd==v)return 1u;return 0u;};
        n.call(0x440d50u,{kind_in({7u,5u,4u,9u})});
        n.call(n.u32(0x596124u),{n.u32(0x955a5cu)});
        const std::uint32_t file=n.u32(0x95b228u);
        auto budget=[&](auto step){   // the [628064] time slice of 449DF0
            const float t0=ffrom(n.call(0x449df0u,{}));
            auto running=[&]{return X87(ffrom(n.call(0x449df0u,{})))-X87(t0)<X87(n.f32(0x628064u));};
            if(!running())return false;
            // Port: file_load_slice_fix (enhancements/tweaks.hpp) ends the slice with the work.
            const bool early=enhancements::tweak_on(enhancements::Tweak::FileLoadSliceFix);
            bool done;do done=step();while(!(early&&done)&&running());
            return done;};
        switch(n.u32(0x95b224u)){
        case 1:{const std::uint32_t f=n.call(0x4239c0u,{name,0x6268e0u});n.p32(0x95b228u,f);
            if(f){n.p32(0x771424u,n.call(0x423cf0u,{0x957bd0u,0x10u,0u,f,0u}));n.p32(0x95b224u,2u);}
            break;}
        case 2:{
            if(!n.call(0x423e30u,{file,n.u32(0x771424u)}))break;
            n.call(0x440d90u,{name});
            n.p32(r+0x3cu,n.u32(0x957bd8u));
            n.call(0x440d10u,{kind_in({2u,3u})});
            n.call(0x440d50u,{kind_in({7u,1u,5u,4u,9u,3u})});
            const std::uint32_t blk=n.call(0x580253u,{n.u32(0x957bd8u)+8u});
            const std::uint32_t c=n.u32(0x957bd8u)+blk;
            n.p32(c,blk);n.p32(c+4u,n.u32(r+0x30u));n.p32(r+0x28u,c);
            n.call(0x440d30u,{});n.call(0x440d70u,{});
            n.call(0x49a650u,{n.u32(r+0x28u)});n.call(0x49a650u,{n.u32(r+0x28u)});
            n.p32(r+0x24u,0);n.p32(r+0x40u,n.u32(0x957bdcu));
            const std::uint32_t kd=n.u32(r+0x30u);
            if(kd==0xau)n.p32(r+8u,n.call(0x451950u,{}));
            else if(kd==0xbu)n.p32(r+8u,n.call(0x48bea0u,{}));
            else n.call(0x411940u,{n.u32(0x957bdcu),r+8u,0x6255d5u,0u,0x6255d5u});
            n.p32(0x771424u,n.call(0x423cf0u,{n.u32(n.u32(r+0x28u)),n.u32(0x957bd8u),0u,n.u32(0x95b228u),0u}));
            n.p32(0x771428u,n.call(0x423cf0u,{n.u32(r+8u),n.u32(0x957bdcu),0u,n.u32(0x95b228u),0u}));
            n.p32(0x95b224u,3u);break;}
        case 3:if(n.call(0x423e30u,{file,n.u32(0x771424u)}))n.p32(0x95b224u,4u);break;
        case 4:
            if(!n.call(0x423e30u,{file,n.u32(0x771428u)}))break;
            n.call(0x440d90u,{0u});
            n.callr(0x42e490u,{r});
            n.call(0x423bd0u,{n.u32(0x95b228u)});
            n.p32(0x95b224u,5u);ret=0;break;
        case 5:
            if(budget([&]{return (n.call(0x42e4f0u,{r})&0xffu)!=0;})){n.callr(0x42e850u,{r});n.p32(0x95b224u,6u);}
            break;
        case 6:
            // 42E8C0 takes the resource in EDI (42E3F0: edi = the 448810 record, no push).
            if(budget([&]{return (n.callr(0x42e8c0u,{0,0,0,0,0,r})&0xffu)!=0;})){
                const std::uint32_t tex=n.u32(r+8u);
                n.p32(r+0x10u,1u);n.p32(r+0x14u,7u);n.p32(0x95b224u,0);
                if(tex){const std::uint32_t kd=n.u32(r+0x30u);
                    if(kd==0xbu)n.call(0x48bed0u,{tex});else if(kd!=0xau)n.call(0x411a50u,{tex});
                    n.p32(r+8u,0);}}
            break;
        default:break;}
        n.call(0x440d70u,{});n.call(0x440d90u,{0u});
        eax=ret;return true;}
    // 42FE20 (EAX = the texture set, ECX = the file name): one step of the 2D texture set loader
    // for 956D88 + set * 0x2C (440D50 by its kind +28, a [955A5C] ms sleep), by the state
    // [95B254]: 1 opens the file and reads its 8-byte header into 95A540; 2 sizes the blocks (the
    // main one 580253([95A540] + 8) with {base, 0} at its end in +18, the texture block +10 by
    // 411940([95A544])) and reads both; 3 / 4 wait for them, 4 then builds the set (430090, ECX =
    // the set), closes the file and returns 0; 5 creates its textures (430120, ESI = the set) and
    // when done marks it loaded (+0 = 2, +14 = 3, the block +10 freed by 411A50, state 0). 440D90
    // brackets. EAX = 1 (0 when the file was just read).
    case 0x42fe20u:{const std::uint32_t name=k.ecx,set=k.eax*0x2cu+0x956d88u;
        std::uint32_t ret=1;
        {const std::uint32_t kd=n.u32(set+0x28u);n.call(0x440d50u,{kd==7u||kd==5u||kd==4u||kd==9u?1u:0u});}
        n.call(n.u32(0x596124u),{n.u32(0x955a5cu)});
        const std::uint32_t file=n.u32(0x95b258u);
        switch(n.u32(0x95b254u)){
        case 1:{const std::uint32_t f=n.call(0x4239c0u,{name,0x6268e0u});n.p32(0x95b258u,f);
            if(f){n.p32(0x772464u,n.call(0x423cf0u,{0x95a540u,8u,0u,f,0u}));n.p32(0x95b254u,2u);}
            break;}
        case 2:{
            if(!n.call(0x423e30u,{file,n.u32(0x772464u)}))break;
            n.call(0x440d90u,{name});n.call(0x440d10u,{0u});n.call(0x440d50u,{0u});
            const std::uint32_t blk=n.call(0x580253u,{n.u32(0x95a540u)+8u});
            const std::uint32_t c=n.u32(0x95a540u)+blk;
            n.p32(c,blk);n.p32(c+4u,0);n.p32(set+0x18u,c);
            n.call(0x440d30u,{});n.call(0x440d70u,{});
            n.call(0x49a650u,{n.u32(set+0x18u)});n.call(0x49a650u,{n.u32(set+0x18u)});
            n.call(0x411940u,{n.u32(0x95a544u),set+0x10u,0x6255d5u,0u,0x6255d5u});
            n.p32(0x772464u,n.call(0x423cf0u,{n.u32(n.u32(set+0x18u)),n.u32(0x95a540u),0u,n.u32(0x95b258u),0u}));
            n.p32(0x772468u,n.call(0x423cf0u,{n.u32(set+0x10u),n.u32(0x95a544u),0u,n.u32(0x95b258u),0u}));
            n.p32(0x95b254u,3u);break;}
        case 3:if(n.call(0x423e30u,{file,n.u32(0x772464u)}))n.p32(0x95b254u,4u);break;
        case 4:
            if(!n.call(0x423e30u,{file,n.u32(0x772468u)}))break;
            n.call(0x430090u,{},set);
            n.call(0x423bd0u,{n.u32(0x95b258u)});
            n.p32(0x95b254u,5u);ret=0;break;
        case 5:
            if(!(n.callr(0x430120u,{0,0,0,0,set})&0xffu))break;
            n.p32(set,2u);n.p32(set+0x14u,3u);
            if(n.call(0x411a50u,{n.u32(set+0x10u)}))n.p32(set+0x10u,0);
            n.p32(0x95b254u,0);break;
        default:break;}
        n.call(0x440d70u,{});n.call(0x440d90u,{0u});
        eax=ret;return true;}
    // ---- Functions the linear listing missed (call targets after a jump table, 2026-10-09) ----
    // 42ED00: the sound layer started: with a DirectSound device [74358C], 411B60([8A8C88], 2)
    // and the primary buffer 411BD0 (16-bit, 44100 Hz, stereo) succeed (else 0x80004005);
    // [95B248] = 1, [95B244] = the device caps +14 (vtable +10 with a 0x60-byte record), the 12
    // voices 95A458 (0x14 each) +0 = 0, the 0x260-byte channels 957BE8..95A448 reset (16 slots of
    // 0x24 each: -4 / +0 = 0, +4 = 0x40, +14 / +18 = 0, +1C = -1; +0..+14 = 0, +18 = -1, +1C = 0),
    // [957BE4] = 0x41. EAX = 0.
    case 0x42ed00u:{
        const std::uint32_t dev=n.u32(0x74358cu);
        if(!dev||std::int32_t(n.callr(0x411b60u,{0,0,0,0,dev},{n.u32(0x8a8c88u),2u}))<0){eax=0x80004005u;return true;}
        if(std::int32_t(n.callr(0x411bd0u,{0,0x10u,0,2u,0,0xac44u},{n.u32(0x74358cu)}))<0){eax=0x80004005u;return true;}
        {FrameGuardN fg(n,0x60u);for(std::uint32_t j=0;j<0x60u;j+=4u)n.p32(fg.at+j,0);n.p32(fg.at,0x60u);
         const std::uint32_t ds=n.u32(n.u32(0x74358cu));
         n.p8(0x95b248u,1u);
         n.call(n.u32(n.u32(ds)+0x10u),{ds,fg.at});
         n.p32(0x95b244u,n.u32(fg.at+0x14u));}
        for(std::uint32_t a=0x95a458u;a<0x95a548u;a+=0x14u)n.p32(a,0);
        for(std::uint32_t c=0x957be8u;c<0x95a448u;c+=0x260u){
            for(std::uint32_t j=0,e=c+0x24u;j<16u;++j,e+=0x24u){
                n.p32(e-4u,0);n.p32(e,0);n.p32(e+4u,0x40u);n.p32(e+0x14u,0);n.p32(e+0x18u,0);n.p32(e+0x1cu,0xffffffffu);}
            for(std::uint32_t w=0;w<0x18u;w+=4u)n.p32(c+w,0);
            n.p32(c+0x18u,0xffffffffu);n.p32(c+0x1cu,0);}
        n.p32(0x957be4u,0x41u);eax=0;return true;}
    // 445310(kind, -) (ECX = the network lobby screen): the selection of kind 0 (the row
    // [+484] of +280: 48F4E0, 444F40), 1 (+488: 48F4E0, 4430B0), 2 (+490: 48F4E0, 441200(+490),
    // +490 = 0, +494 = 0) or 3 (+498: 4430B0 when its 564C90 state is 0x46 / 0x48 / 0x47, 48F4E0,
    // 441200(+498), 441410(0) on +498) closed, then 443FA0(its 48F4E0 id; 0x53 for other kinds).
    case 0x445310u:{const std::uint32_t o=k.ecx;std::uint32_t id=0x53u;
        switch(k.args[0]){
        case 0:id=n.call(0x48f4e0u,{},n.u32(o+n.u32(o+0x484u)*4u+0x280u));n.call(0x444f40u,{},o);break;
        case 1:id=n.call(0x48f4e0u,{},n.u32(o+0x488u));n.call(0x4430b0u,{},o);break;
        case 2:id=n.call(0x48f4e0u,{},n.u32(o+0x490u));n.call(0x441200u,{n.u32(o+0x490u)},o);
            n.p32(o+0x490u,0);n.p8(o+0x494u,0);break;
        case 3:{const std::uint32_t b=o+0x498u;
            if(n.call(0x564c90u,{},n.u32(b))==0x46u||n.call(0x564c90u,{},n.u32(b))==0x48u||n.call(0x564c90u,{},n.u32(b))==0x47u)
                n.call(0x4430b0u,{},o);
            id=n.call(0x48f4e0u,{},n.u32(b));n.call(0x441200u,{n.u32(b)},o);n.call(0x441410u,{0u},b);break;}
        default:break;}
        n.call(0x443fa0u,{id},o);eax=0;return true;}
    // 45AF40: the attract data released: the block 7F1964 freed (440CD0) with 7F1958 = 0 when
    // held; 7F195C = 0, 7F1960 = 2 (done), 7F196C = 0xF.
    case 0x45af40u:
        eax=n.u32(0x7f1964u);
        if(eax){eax=n.call(0x440cd0u,{0x7f1964u});n.p32(0x7f1958u,0);}
        n.p32(0x7f195cu,0);n.p32(0x7f1960u,2u);n.p32(0x7f196cu,0xfu);return true;
    // 4D6860(scan code): the key name of a scan code from 5CC200 (12 bytes each: scan, vk, text):
    // the text 465EB0 printed into 84B100 (5802DD); EAX = the table end when absent.
    case 0x4d6860u:
        eax=0x5cc8c0u;
        for(std::uint32_t e=0x5cc200u;e<0x5cc8c0u;e+=12u)
            if(n.u32(e)==k.args[0]){eax=n.call(0x5802ddu,{0x84b100u,n.call(0x465eb0u,{n.u32(e+8u)})});break;}
        return true;
    // 4D8E70 (ECX = the ranking selector): the destructor body: vtable 5CCC54, the widget +158
    // (48E630), the resource +38 (465250), the base (48F4D0).
    case 0x4d8e70u:{const std::uint32_t o=k.ecx;
        n.p32(o,0x5ccc54u);n.call(0x48e630u,{},o+0x158u);eax=n.call(0x465250u,{},o+0x38u);
        n.p32(o,0x5c18c8u);return true;}   // 48F4D0 inline (EAX kept)
    // 4E2000 (ECX = the license screen): the destructor body: vtable 5CDC90, 4E1AC0, the members
    // +C2F0 (48E490), +B040 (48C520), +B004 (4EDAB0), +9D54 (48C520), the 3 panels +3580
    // (0x225C each, 4E0B90 through the vector destructor iterator 58165D), +1324 (4E0B90), the
    // widgets +E94 / +A08 / +57C (48E630), the resources +4D8 / +438 / +398 / +2F8 / +258 / +1B8
    // (465250), the base (48F4D0).
    case 0x4e2000u:{const std::uint32_t o=k.ecx;
        n.p32(o,0x5cdc90u);
        n.call(0x4e1ac0u,{},o);
        n.call(0x48e490u,{},o+0xc2f0u);n.call(0x48c520u,{},o+0xb040u);n.call(0x4edab0u,{},o+0xb004u);n.call(0x48c520u,{},o+0x9d54u);
        n.call(0x58165du,{o+0x3580u,0x225cu,3u,0x4e0b90u});
        n.call(0x4e0b90u,{},o+0x1324u);
        for(const std::uint32_t w:{0xe94u,0xa08u,0x57cu})n.call(0x48e630u,{},o+w);
        for(const std::uint32_t r:{0x4d8u,0x438u,0x398u,0x2f8u,0x258u,0x1b8u})eax=n.call(0x465250u,{},o+r);
        n.p32(o,0x5c18c8u);return true;}   // 48F4D0 inline (EAX kept)
    // ---- Functions whose module stand-ins return a constant (the EXE code, for coverage) ----
    // 4021B0(format, ...): the debug print: vsnprintf (580265) into a 0x100-byte stack buffer
    // that is then dropped. EAX = its result.
    case 0x4021b0u:{
        FrameGuardN fg(n,0x140u);const std::uint32_t buf=fg.at,va=fg.at+0x100u;
        for(std::uint32_t i=1;i<k.args.size()&&i<16u;++i)n.p32(va+(i-1u)*4u,k.args[i]);
        eax=n.call(0x580265u,{buf,0x100u,k.args[0],va});return true;}
    // 4035F0: the input owner singleton [7B17E8], made on first use (5802CF(0xDA4), 442B20;
    // 0 when the allocation fails).
    case 0x4035f0u:{
        eax=n.u32(0x7b17e8u);if(eax)return true;
        const std::uint32_t o=n.call(0x5802cfu,{0xda4u});
        eax=o?n.call(0x442b20u,{},o):0u;n.p32(0x7b17e8u,eax);return true;}
    // 417F70: [8A8CE0].
    case 0x417f70u:eax=n.u32(0x8a8ce0u);return true;
    // 41BD40: a tail jump to 49A650 (RET).
    case 0x41bd40u:eax=n.forward(0x49a650u,k);return true;
    // 423BD0(handle): the file cache entry of the handle (4243C0, EAX = 955A60, EDI = handle;
    // none: -1) closed: a pending read waited for (a fresh event, WaitForSingleObject, closed),
    // its close callback (+2C)+10 run, its buffer bit cleared in 955ABC ((+28 - [955AB8]) / 0x38),
    // then the entry pushed on the free list 955A7C under the semaphore [955A80] (released).
    case 0x423bd0u:{
        const std::uint32_t e=n.callr(0x4243c0u,{0x955a60u,0,0,0,0,k.args[0]});
        if(!e||!n.u32(e)){eax=0xffffffffu;return true;}
        const std::uint32_t f=n.u32(e),wait=n.u32(0x596114u);
        if(n.u32(f+0x1cu)){
            const std::uint32_t ev=n.call(n.u32(0x596118u),{0u,0u,1u,0u});
            n.p32(f+0x20u,ev);n.call(wait,{ev,0xffffffffu});
            n.call(n.u32(0x5960ecu),{n.u32(f+0x20u)});n.p32(f+0x20u,0);}
        if(const std::uint32_t cb=n.u32(n.u32(f+0x2cu)+0x10u))n.call(cb,{f});
        if(const std::uint32_t b=n.u32(f+0x28u)){
            const std::int32_t idx=std::int32_t(b-n.u32(0x955ab8u))/0x38;
            n.p32(0x955abcu,n.u32(0x955abcu)&~(1u<<(std::uint32_t(idx)&31u)));}
        const std::uint32_t sem=n.u32(0x955a80u);
        if(!sem||!n.call(wait,{sem,0xffffffffu})){
            n.p32(e+4u,n.u32(0x955a7cu));n.p32(0x955a7cu,e);
            n.call(n.u32(0x59611cu),{n.u32(0x955a80u),1u,0u});}
        eax=0;return true;}
    // 4243C0 (EAX = {head,semaphore}, EDI = node): unlink the matching file
    // cache node under its semaphore. 423BD0 then closes that node's file and
    // returns it to the free pool. The node, rather than its payload, is matched.
    // 4242F0: read sectors through the owner's Win32 file handle.
    case 0x4242f0u:{
        const auto owner=k.args[3];
        if(!owner){eax=0;return true;}
        FrameGuardN bytes_read(n,4u);n.p32(bytes_read.at,0);
        n.p32(0x955accu,k.args[1]<<11u);n.p32(0x955ad0u,0);n.p32(0x955ad4u,0);
        n.call(n.u32(0x59612cu),{n.u32(owner),n.u32(owner+8u),0,0});
        const auto ok=n.call(n.u32(0x5960e0u),{n.u32(owner),k.args[0],k.args[2]<<11u,bytes_read.at,0x955ac4u});
        if(!ok&&n.call(n.u32(0x59610cu),{})==997u){eax=0;return true;}
        eax=n.u32(bytes_read.at);return true;
    }
    case 0x4243c0u:{
        const auto queue=k.eax;
        if(const auto sem=n.u32(queue+4u);sem&&n.call(n.u32(0x596114u),{sem,0xffffffffu})!=0u){eax=0u;return true;}
        auto link=queue,node=n.u32(queue);
        while(node&&node!=k.edi){link=node+4u;node=n.u32(link);}
        if(node){n.p32(link,n.u32(node+4u));n.p32(node+4u,0u);}
        if(const auto sem=n.u32(queue+4u))n.call(n.u32(0x59611cu),{sem,1u,0u});
        eax=node;return true;}
    // 42DF70(i): the resource slot i (956D9C, 0x2C each) is resident (state 3).
    case 0x42df70u:eax=n.u32(0x956d9cu+k.args[0]*0x2cu)==3u?1u:0u;return true;
    // 42DF90: every resource slot 956D9C..957A80 is resident.
    case 0x42df90u:
        eax=1;for(std::uint32_t a=0x956d9cu;a<0x957a80u;a+=0x2cu)if(n.u32(a)!=3u){eax=0;break;}
        return true;
    // 42E020: 1 (the EXE returns it as is). 45B840: 10000. 440D90: an empty profiling marker
    // (EAX kept).
    case 0x42e020u:eax=1;return true;
    case 0x45b840u:eax=0x2710u;return true;
    case 0x440d90u:eax=k.eax;return true;
    // 43DB00(i): the course collision set i released: its words in the tables 780100..780228
    // cleared, its block [780218 + i*4] freed (580BC2); set 0 also clears 780190; then 43CC20(i).
    case 0x43db00u:{const std::uint32_t i=k.args[0]*4u;
        for(const std::uint32_t t:{0x7801e8u,0x7801f8u,0x780100u,0x780110u,0x780120u,0x780170u,0x780228u,
                                   0x780140u,0x780130u,0x780194u,0x780150u,0x780160u,0x780208u})n.p32(t+i,0);
        if(const std::uint32_t b=n.u32(0x780218u+i)){n.call(0x580bc2u,{b});n.p32(0x780218u+i,0);}
        if(!k.args[0])n.p8(0x780190u,0);
        eax=n.call(0x43cc20u,{k.args[0]});return true;}
    // 4489F0: every resource 7C2800 + n * 0x48 but the first and the kind-7 ones released: the
    // names 633558[n] equal to 5A2790 (581000 = 0) by 40AAF0, the others by 42EB30.
    case 0x4489f0u:{eax=k.eax;
        for(std::uint32_t e=0x7c2800u,nm=0x633558u;nm<0x633de4u;e+=0x48u,nm+=4u){
            if(nm==0x633558u||n.u32(e+0x14u)==7u)continue;
            eax=n.call(0x581000u,{n.u32(nm),0x5a2790u})?n.call(0x42eb30u,{e}):n.call(0x40aaf0u,{e});}
        return true;}
    // 44FCC0(file): when no area loader slot is busy (44FB60): [7D34C4] = file, [7D34A8] = 0.
    case 0x44fcc0u:
        eax=n.call(0x44fb60u,{});
        if(eax){eax=k.args[0];n.p32(0x7d34c4u,eax);n.p32(0x7d34a8u,0);}
        return true;
    // 455B60(i): the 957A6C object of the CommRace slot 7DF110[i] looked up (42E030), then 0.
    case 0x455b60u:n.call(0x42e030u,{n.u8(0x7df110u+k.args[0])});eax=0;return true;
    // 455BF0(i): the signed byte +74 of the 957A6C object (42E030) of the CommRace slot 7DF110[i].
    case 0x455bf0u:eax=std::uint32_t(std::int32_t(std::int8_t(n.u8(n.call(0x42e030u,{n.u8(0x7df110u+k.args[0])})+0x74u))));return true;
    // 48C370: the stage 12 scene init: 8303D0..8303D2 = 0, three 0xFA000-byte blocks 8303D4 /
    // 8303D8 / 8303DC (411940(size, &block, 6255D5, 0, 6255D5)), then 48BF20 (ECX = 83039C).
    case 0x48c370u:
        n.p8(0x8303d0u,0);n.p8(0x8303d1u,0);n.p8(0x8303d2u,0);
        for(const std::uint32_t b:{0x8303d4u,0x8303d8u,0x8303dcu})n.call(0x411940u,{0xfa000u,b,0x6255d5u,0u,0x6255d5u});
        eax=n.call(0x48bf20u,{},0x83039cu);return true;
    // 4BB7C0: for each network player (456D60) with a 957A6C object (455B60): its marks 2C00E0
    // then (a second pass) 2C00E1 (429530(sprite, 8.0, its CommRace position 455B00 x [5B4440] +
    // [5C6FBC] / [5C6FB8], 5, position)).
    case 0x4bb7c0u:
        for(const auto [sprite,base]:{std::pair{0x2c00e0u,0x5c6fbcu},std::pair{0x2c00e1u,0x5c6fb8u}})
            for(std::uint32_t i=0;i<((eax=n.call(0x456d60u,{}))&0xffu);++i){
                if(!n.call(0x455b60u,{i}))continue;
                const std::uint32_t pos=n.call(0x455b00u,{i})&0xffu;
                const float x=float(std::int32_t(pos))*n.f32(0x5b4440u)+n.f32(base);
                n.call(0x429530u,{sprite,0x41000000u,fbits(x),5u,pos});}
        return true;   // EAX: the last 456D60
    // 4F21B0: the RobMotion scheduler is not loading ([84DE64] != 1).
    case 0x4f21b0u:eax=n.u32(0x84de64u)!=1u?1u:0u;return true;
    // 51B740(id, which): the robot scene callback table 85B2F8 (0x10 each, up to a 0 id): the
    // id's word +4 / +8 / +C for which 0 / 1 / 2; 0 otherwise.
    case 0x51b740u:{eax=0;
        for(std::uint32_t e=0x85b2f8u;n.u32(e);e+=0x10u)
            if(n.u32(e)==k.args[0]){if(k.args[1]<3u)eax=n.u32(e+4u+k.args[1]*4u);break;}
        return true;}
    // 402200 / 402210 / 4035B0: the member address ECX + 0x54 / + 0x70 / + 0x3D0.
    case 0x402200u:eax=k.ecx+0x54u;return true;
    case 0x402210u:eax=k.ecx+0x70u;return true;
    case 0x4035b0u:eax=k.ecx+0x3d0u;return true;
    // 402630: -1.
    case 0x402630u:eax=0xffffffffu;return true;
    // 40A900(eye, at, up): D3DXMatrixLookAtRH (4393C4) into the current matrix ([89B564]).
    case 0x40a900u:{N::MatrixView mv;n.current_matrix(mv);
        eax=n.call(0x4393c4u,{mv.at,k.args[0],k.args[1],k.args[2]});return true;}
    // 40A920(l, r, b, t, near, far): D3DXMatrixPerspectiveOffCenterRH (43937C) into the current
    // matrix ([89B564]).
    case 0x40a920u:{N::MatrixView mv;n.current_matrix(mv);
        eax=n.call(0x43937cu,{mv.at,k.args[0],k.args[1],k.args[2],k.args[3],k.args[4],k.args[5]});return true;}
    // 4197A0(&a, &b): the qsort order of 4197D0's quads by their depth +C: 1 when a's is greater,
    // else (or unordered) -1.
    case 0x4197a0u:eax=n.f32(n.u32(k.args[0])+0xcu)>n.f32(n.u32(k.args[1])+0xcu)?1u:0xffffffffu;return true;
    // 42C390: the text position 956BB8 / 956BBA aligned by the flags 956BD8: unless bit 0, the
    // width 42C480(0.3) is taken off X (bit 2: half of it, centred); bit 3: Y += the height
    // 956BBE * [6281B8] (_ftol), else bit 4: Y -= the height.
    case 0x42c390u:{
        const std::uint8_t f=n.u8(0x956bd8u);eax=k.eax;
        if(!(f&1u)){
            const std::uint32_t w=n.call(0x42c480u,{0x3e99999au},0u,k.eax);
            if(f&4u){eax=std::uint32_t(-(std::int32_t(w)/2));n.p16(0x956bb8u,std::uint16_t(n.u16(0x956bb8u)+eax));}
            else{eax=w;n.p16(0x956bb8u,std::uint16_t(n.u16(0x956bb8u)-w));}}
        if(f&8u){
            eax=ftol(X87(std::int32_t(std::int16_t(n.u16(0x956bbeu))))*X87(n.f32(0x6281b8u)));
            n.p16(0x956bbau,std::uint16_t(n.u16(0x956bbau)+eax));}
        else if(f&0x10u)n.p16(0x956bbau,std::uint16_t(n.u16(0x956bbau)-n.u16(0x956bbeu)));
        return true;}
    // 445DA0(text): the wide characters outside 0x20..0x7B the font lacks: one of the 61 of
    // 59DC08 mapped by the 64 pairs of 59DB08 (unmatched: kept), any other one becomes 0xD1.
    case 0x445da0u:{
        eax=k.eax;
        for(std::uint32_t at=k.args[0];n.u16(at);at+=2u){
            const std::uint16_t c=n.u16(at);
            if(c>=0x20u&&c<=0x7bu)continue;
            std::uint32_t i=0;while(i<0x3du&&n.u16(0x59dc08u+i*2u)!=c)++i;
            eax=i;
            if(i==0x3du){n.p16(at,0xd1u);continue;}
            i=0;while(i<0x40u&&n.u16(0x59db08u+i*4u)!=c)++i;
            eax=i;
            if(i<0x40u){const std::uint16_t to=n.u16(0x59db0au+i*4u);eax=(i&~0xffffu)|to;n.p16(at,to);}
        }
        return true;}
    // 452370: the column [638E9C] when above 4, else -1.
    case 0x452370u:{const std::int32_t c=std::int32_t(n.u32(0x638e9cu));eax=c>4?std::uint32_t(c):0xffffffffu;return true;}
    // 453070: the rankings buffer [63960C].
    case 0x453070u:eax=n.u32(0x63960cu);return true;
    // 4535F0: the records 7D6770..7D688F cleared (7D6790 x 0x20 words, 7D6770..7D678C, 7D6810
    // x 0x1C words). EAX = 0.
    case 0x4535f0u:
        for(std::uint32_t a=0x7d6790u;a<0x7d6810u;a+=4u)n.p32(a,0);
        for(std::uint32_t a=0x7d6770u;a<0x7d678cu;a+=4u)n.p32(a,0);
        for(std::uint32_t a=0x7d6810u;a<0x7d6880u;a+=4u)n.p32(a,0);
        n.p32(0x7d678cu,0);eax=0;return true;
    // 4872F0: AL = the petty auto scene flag [82E7D4]. 487310: the steering override [82E7EC].
    case 0x4872f0u:eax=(k.eax&~0xffu)|n.u8(0x82e7d4u);return true;
    case 0x487310u:eax=n.u32(0x82e7ecu);return true;
    // 48CBE0(x) (ECX = the screen): 48EE80(ECX + 0x960, x).
    case 0x48cbe0u:eax=n.call(0x48ee80u,{k.ecx+0x960u,k.args[0]});return true;
    // 494070(t): a time against the limit 0x43C920: negative: kept; else the time left
    // (0x43C920 - t) clamped to 0..0x43C920.
    case 0x494070u:{const std::int32_t t=std::int32_t(k.args[0]);
        if(t<0){eax=std::uint32_t(t);return true;}
        const std::int32_t left=0x43c920-t;
        eax=left>=0x43c920?0x43c920u:left<0?0u:std::uint32_t(left);return true;}
    // 494480 / 494490: tail jumps to 45AAA0 / 4943D0.
    case 0x494480u:eax=n.forward(0x45aaa0u,k);return true;
    case 0x494490u:eax=n.forward(0x4943d0u,k);return true;
    // 401070: 1.0 ([62806C]) in ST0.
    case 0x401070u:eax=fbits(n.f32(0x62806cu));return true;
    // 40F4D0: jumps to 440D70 (the arena stack pop).
    case 0x40f4d0u:eax=n.forward(0x440d70u,k);return true;
    // 411B40 / 411B50: E_FAIL (stubs of 4 / 3 arguments).
    case 0x411b40u:case 0x411b50u:eax=0x80004005u;return true;
    // 412D80: vtable 625D3C, then 412450 (the base destructor).
    case 0x412d80u:n.p32(k.ecx,0x625d3cu);eax=n.forward(0x412450u,k);return true;
    // 413070(EAX = object): vtable 625D18, +4 / +8 / +C / +84 / +94 = 0.
    case 0x413070u:{const std::uint32_t o=k.eax;n.p32(o,0x625d18u);n.p32(o+4u,0);n.p32(o+0xcu,0);n.p32(o+0x94u,0);n.p32(o+8u,0);n.p32(o+0x84u,0);eax=o;return true;}
    // 413200(a, b, c, d): +4 = c, +88 = +8C = a, +90 = b, +84 = 1; S_OK when d is 1, else E_NOTIMPL.
    case 0x413200u:{const std::uint32_t o=k.ecx;n.p32(o+4u,k.args[2]);n.p32(o+0x88u,k.args[0]);n.p32(o+0x8cu,k.args[0]);
        n.p32(o+0x90u,k.args[1]);n.p32(o+0x84u,1u);eax=k.args[3]==1u?0u:0x80004001u;return true;}
    // 4138A0: vtable 625CF4.
    case 0x4138a0u:n.p32(k.ecx,0x625cf4u);eax=k.eax;return true;
    // 414710: +D0 kept within 0..10 (else 0), returned.
    case 0x414710u:{const std::int32_t v=std::int32_t(n.u32(k.ecx+0xd0u));if(v>10||v<0)n.p32(k.ecx+0xd0u,0);eax=n.u32(k.ecx+0xd0u);return true;}
    // 414730(EAX = n): n rounded up to 2, 4, 8, 16, 32, 64, 128, 256, 512 or 1024 (0..2 unchanged).
    case 0x414730u:{const std::uint32_t v=k.eax;
        if(v<=0x10u){if(v<=4u)eax=v<=2u?v:4u;else eax=v>8u?0x10u:8u;}
        else if(v<=0x40u)eax=v>0x20u?0x40u:0x20u;
        else if(v<=0x80u)eax=0x80u;
        else if(v<=0x100u)eax=0x100u;
        else eax=v>0x200u?0x400u:0x200u;
        return true;}
    // 417F80: [8A8CC4] = 0.
    case 0x417f80u:n.p32(0x8a8cc4u,0);eax=k.eax;return true;
    // 423150 / 423160: jumps to 4240E0 / 4242F0.
    case 0x423150u:eax=n.forward(0x4240e0u,k);return true;
    case 0x423160u:eax=n.forward(0x4242f0u,k);return true;
    // 423170(x): 1 when x and [955AC4] = 0x103 (STILL_ACTIVE), else 0.
    case 0x423170u:eax=k.args[0]&&n.u32(0x955ac4u)==0x103u?1u:0u;return true;
    // 429800: [7551B4].
    case 0x429800u:eax=n.u32(0x7551b4u);return true;
    // 429820: 956A68[0..74] = 1, 956938[0..74] = 0, the 0xC records 9565B0..956938 = {0, 2, ..}.
    case 0x429820u:{
        for(std::uint32_t i=0;i<0x4bu;++i)n.p32(0x956a68u+i*4u,1u);
        for(std::uint32_t i=0;i<0x4bu;++i)n.p32(0x956938u+i*4u,0u);
        for(std::uint32_t e=0x9565b4u;e<0x956938u;e+=0xcu){n.p32(e-4u,0u);n.p32(e,2u);}
        eax=0;return true;}
    // 42E050 / 42E0A0: [957A8C] / [957AF8].
    case 0x42e050u:eax=n.u32(0x957a8cu);return true;
    case 0x42e0a0u:eax=n.u32(0x957af8u);return true;
    // 42E0B0: [95B224] set to 1 when 0; the old value.
    case 0x42e0b0u:eax=n.u32(0x95b224u);if(!eax)n.p32(0x95b224u,1u);return true;
    // 436240: true when +18 / +24 / +2C / +28 are 0 and +14 is 9 (AL; EAX keeps the last word read).
    case 0x436240u:{const std::uint32_t o=k.ecx;
        for(std::uint32_t f:{0x18u,0x24u,0x2cu,0x28u}){const std::uint32_t v=n.u32(o+f);if(v){eax=v&~0xffu;return true;}}
        eax=n.u32(o+0x14u)==9u?1u:0u;return true;}
    // 437980: false when +20 / +24 / +28 is set or +4 is 1, else true (AL as 436240).
    case 0x437980u:{const std::uint32_t o=k.ecx;
        for(std::uint32_t f:{0x20u,0x24u,0x28u}){const std::uint32_t v=n.u32(o+f);if(v){eax=v&~0xffu;return true;}}
        eax=n.u32(o+4u)==1u?0u:1u;return true;}
    // 42CA00: the sprite renderer defaults 956BA0..956BEB: zero, +1C / +1E = 16 (words), +24 / +28
    // = 1.0, +2C = 0xFFC0C0C0, +30 = 4.
    case 0x42ca00u:
        for(std::uint32_t i=0;i<0x13u;++i)n.p32(0x956ba0u+i*4u,0);
        n.p16(0x956bbcu,0x10u);n.p16(0x956bbeu,0x10u);
        n.p32(0x956bc4u,0x3f800000u);n.p32(0x956bc8u,0x3f800000u);n.p32(0x956ba0u,0);
        n.p32(0x956bccu,0xffc0c0c0u);n.p32(0x956bd0u,4u);
        eax=0x10u;return true;
    // 42CFA0: the 2D node pool [[956BEC]] (size [956BF0]) zeroed, the layer heads 956C00[0..20],
    // the cursor 956BF4 and the count 95B220 to 0.
    case 0x42cfa0u:{
        const std::uint32_t pool=n.u32(n.u32(0x956becu)),size=n.u32(0x956bf0u);
        for(std::uint32_t i=0;i<(size>>2);++i)n.p32(pool+i*4u,0);
        for(std::uint32_t i=0;i<(size&3u);++i)n.p8(pool+(size&~3u)+i,0);
        for(std::uint32_t i=0;i<0x15u;++i)n.p32(0x956c00u+i*4u,0);
        n.p32(0x956bf4u,0);n.p32(0x95b220u,0);
        eax=0;return true;}
    // 42DE60: the 75 sprite instance records 956D88 (0x2C each: +4 / +8 = 0, +14 = 3) and
    // 956C58[0..74] cleared.
    case 0x42de60u:
        for(std::uint32_t i=0;i<0x339u;++i)n.p32(0x956d88u+i*4u,0);
        for(std::uint32_t i=0;i<0x4bu;++i)n.p32(0x956c58u+i*4u,0);
        for(std::uint32_t e=0x956d9cu,i=0;i<0x4bu;++i,e+=0x2cu){n.p32(e-0x10u,0);n.p32(e-0x14u,0);n.p32(e,3u);}
        eax=0;return true;
    // 43D4A0(i): the stage record count of 780140[i] less one (0 without the table).
    case 0x43d4a0u:{const std::uint32_t t=n.u32(0x780140u+k.args[0]*4u);eax=t?n.u32(t+0xcu)-1u:0u;return true;}
    // 43D4C0(i): 780208[i].
    case 0x43d4c0u:eax=n.u32(0x780208u+k.args[0]*4u);return true;
    // 43F880: the game mode words reset: 780274 = 780258 = 1, 78025C / 78026C / 780268 / 78024C /
    // 780244 / 780264 = 0.
    case 0x43f880u:
        n.p32(0x780274u,1u);n.p32(0x78025cu,0);n.p32(0x78026cu,0);n.p32(0x780268u,0);n.p32(0x780258u,1u);
        n.p32(0x78024cu,0);n.p32(0x780244u,0);n.p32(0x780264u,0);
        eax=0;return true;
    // 445EE0: +24 (byte) is 0.
    case 0x445ee0u:eax=n.u8(k.ecx+0x24u)==0u?1u:0u;return true;
    // 446120(a, b, c, d): +0 = a, +4 = b, +C = c (byte), +10 = d, +8 = 0.
    case 0x446120u:{const std::uint32_t o=k.ecx;n.p32(o,k.args[0]);n.p32(o+4u,k.args[1]);n.p32(o+0x10u,k.args[3]);n.p32(o+8u,0);
        n.p8(o+0xcu,std::uint8_t(k.args[2]));eax=k.args[3];return true;}
    // 4461C0 / 4461D0: the current pair's second / first word ([+0] + [+8] * 8).
    case 0x4461c0u:eax=n.u32(n.u32(k.ecx)+n.u32(k.ecx+8u)*8u+4u);return true;
    case 0x4461d0u:eax=n.u32(n.u32(k.ecx)+n.u32(k.ecx+8u)*8u);return true;
    // 4461E0(v): the pair whose second word is v made current (+8, AL = 1), else +8 = 0 and AL = 0
    // (EAX keeps the index / count above AL).
    case 0x4461e0u:{const std::uint32_t o=k.ecx;std::uint32_t i=0;
        if(std::int32_t(n.u32(o+4u))>0){
            for(std::uint32_t e=n.u32(o)+4u;;e+=8u){
                if(n.u32(e)==k.args[0]){n.p32(o+8u,i);eax=(i&~0xffu)|1u;return true;}
                ++i;if(!(std::int32_t(i)<std::int32_t(n.u32(o+4u))))break;
            }
        }
        n.p32(o+8u,0);eax=i&~0xffu;return true;}
    // 446420: +AC.
    case 0x446420u:eax=n.u32(k.ecx+0xacu);return true;
    // 4464D0(c): [+8 + ((signed char)c + [+408] * 8) * 4].
    case 0x4464d0u:{const std::int32_t c8=std::int8_t(std::uint8_t(k.args[0]));
        eax=n.u32(k.ecx+(std::uint32_t(c8)+n.u32(k.ecx+0x408u)*8u)*4u+8u);return true;}
    // 447100: +0 (byte) and +4..+6F cleared, the eight (min, max) pairs +70..+AF = (-32767, 32768).
    case 0x447100u:{const std::uint32_t o=k.ecx;n.p8(o,0);
        for(std::uint32_t a=o+4u;a<o+0x70u;a+=4u)n.p32(a,0);
        for(std::uint32_t a=o+0x70u;a<o+0xb0u;a+=8u){n.p32(a,0xffff8001u);n.p32(a+4u,0x8000u);}
        eax=0x8000u;return true;}
    // 4487D0: the resource table 7C2800 (0x2676 words) cleared, its 0x223 records (0x48 each from
    // 7C2800) get +14 = 7, +0 / +10 / +34 / +38 = 0.
    case 0x4487d0u:{
        for(std::uint32_t i=0;i<0x2676u;++i)n.p32(0x7c2800u+i*4u,0);
        std::uint32_t e=0x7c2814u;
        for(std::uint32_t i=0;i<0x223u;++i,e+=0x48u){n.p32(e-0x14u,0);n.p32(e-4u,0);n.p32(e,7u);n.p32(e+0x24u,0);n.p32(e+0x20u,0);}
        eax=e;return true;}
    // 4493D0(v): [7D2698] = v.
    case 0x4493d0u:n.p32(0x7d2698u,k.args[0]);eax=k.args[0];return true;
    // 44B720: jumps to 440D30.
    case 0x44b720u:eax=n.forward(0x440d30u,k);return true;
    // 44B7A0: [7D33D0] (byte) = 0.
    case 0x44b7a0u:n.p8(0x7d33d0u,0);eax=k.eax;return true;
    // 44BC40(v): v = 0 goes on to 4249F0(0x85), else returns v.
    case 0x44bc40u:if(k.args[0]){eax=k.args[0];return true;}
        {PcRaceCall f=k;f.args[0]=0x85u;f.eax=0;eax=n.forward(0x4249f0u,f);return true;}
    // 44F7D0: the area fade words 7D34A8..7D34C8: +08..+14 = [5A4570] [62814C] [5A456C] [5A4568],
    // the rest 0.
    case 0x44f7d0u:
        n.p32(0x7d34b0u,n.u32(0x5a4570u));n.p32(0x7d34b4u,n.u32(0x62814cu));n.p32(0x7d34b8u,n.u32(0x5a456cu));
        n.p32(0x7d34c4u,0);n.p32(0x7d34c0u,0);n.p32(0x7d34a8u,0);n.p32(0x7d34bcu,n.u32(0x5a4568u));n.p32(0x7d34c8u,0);n.p32(0x7d34acu,0);
        eax=0;return true;
    // 451840(i, r, g, b): fog record 7D3A10 + i*0x1C: +18 / +19 / +1A = r, g, b and +14 = 0x00RRGGBB.
    case 0x451840u:{const std::uint32_t e=0x7d3a10u+k.args[0]*0x1cu;
        const std::uint8_t r=std::uint8_t(k.args[1]),g=std::uint8_t(k.args[2]),b=std::uint8_t(k.args[3]);
        n.p8(e+0x1au,b);n.p8(e+0x18u,r);n.p8(e+0x19u,g);n.p32(e+0x14u,(std::uint32_t(r)<<16)|(std::uint32_t(g)<<8)|b);
        eax=e;return true;}
    // 451880(i) / 451890(i): 7D3A10 + i*0x1C / 7D3A00 + i*4.
    case 0x451880u:eax=0x7d3a10u+k.args[0]*0x1cu;return true;
    case 0x451890u:eax=0x7d3a00u+k.args[0]*4u;return true;
    // 451950: [7D3A68] toggled; the word 7D3A6C[old].
    case 0x451950u:{const std::uint32_t v=n.u32(0x7d3a68u)^1u;n.p32(0x7d3a68u,v);eax=n.u32(0x7d3a6cu+(v^1u)*4u);return true;}
    // 453290 / 4532A0 / 4532B0 / 4532C0 / 4532D0(v): 7D6748 / 7D674C / 7D672C / 7D6734 / 7D6738 = v.
    case 0x453290u:n.p32(0x7d6748u,k.args[0]);eax=k.args[0];return true;
    case 0x4532a0u:n.p32(0x7d674cu,k.args[0]);eax=k.args[0];return true;
    case 0x4532b0u:n.p32(0x7d672cu,k.args[0]);eax=k.args[0];return true;
    case 0x4532c0u:n.p32(0x7d6734u,k.args[0]);eax=k.args[0];return true;
    case 0x4532d0u:n.p32(0x7d6738u,k.args[0]);eax=k.args[0];return true;
    // 4532F0: [7D6748].
    case 0x4532f0u:eax=n.u32(0x7d6748u);return true;
    // 4537B0: the signed byte [7C24CA].
    case 0x4537b0u:eax=std::uint32_t(std::int32_t(std::int8_t(n.u8(0x7c24cau))));return true;
    // 454A70: [7D68BE] = 0, [7D68D4] = 1 (bytes), then 437F50 with ECX = 98AAE0.
    case 0x454a70u:{n.p8(0x7d68beu,0);n.p8(0x7d68d4u,1u);PcRaceCall f=k;f.ecx=0x98aae0u;eax=n.forward(0x437f50u,f);return true;}
    // 456E20(i): the byte 7DE47C + i*0x6C (in AL over i*0x6C).
    case 0x456e20u:{const std::uint32_t a=k.args[0]*0x6cu;eax=(a&~0xffu)|n.u8(a+0x7de47cu);return true;}
    // 4579D0: 456A60 with ECX = 7DE418.
    case 0x4579d0u:{PcRaceCall f=k;f.ecx=0x7de418u;eax=n.forward(0x456a60u,f);return true;}
    // 470210(a, b, i): the car work record: a = 0: 804480 + i*0x6120 (i above 5: 80FB10), else
    // 80A670 + i*0x5490.
    case 0x470210u:{const std::uint32_t i=k.args[2];
        if(k.args[0])eax=i*0x5490u+0x80a670u;else eax=std::int32_t(i)>5?0x80fb10u:i*0x6120u+0x804480u;return true;}
    // 475F50 / 475F60: jump to 475E80 / 4758C0.
    case 0x475f50u:eax=n.forward(0x475e80u,k);return true;
    case 0x475f60u:eax=n.forward(0x4758c0u,k);return true;
    // 477320: [80FB04]. 477330(i): [80FB00] + i*0xA0.
    case 0x477320u:eax=n.u32(0x80fb04u);return true;
    case 0x477330u:eax=k.args[0]*0xa0u+n.u32(0x80fb00u);return true;
    // 47F1E0(flag): the 80FB48 block (0x242 words) cleared, 810128 = 2, the byte 810444 = 3 with
    // flag else [78024C], the ten slot words 8101BC.. and 810438 / 810124 / 81043C / byte 81044C 0.
    case 0x47f1e0u:
        for(std::uint32_t i=0;i<0x242u;++i)n.p32(0x80fb48u+i*4u,0);
        n.p32(0x810128u,2u);n.p32(0x81043cu,0);
        n.p8(0x810444u,k.args[0]?3u:n.u8(0x78024cu));
        for(std::uint32_t a:{0x8101bcu,0x8101c0u,0x810258u,0x81025cu,0x8102f4u,0x8102f8u,0x810390u,0x810394u,0x81042cu,0x810430u})n.p32(a,0);
        n.p8(0x81044cu,0);n.p32(0x810438u,0);n.p32(0x810124u,0);
        eax=0;return true;
    // 4819C0 (a manager method): with a row whose record is type 0x18 and the player car, the
    // first request object of type 0x18 runs its vtable +18 (a tail call).
    case 0x4819c0u:{const std::uint32_t B=k.ecx;
        eax=n.u32(B+0x80u);if(!eax||!n.u32(B+0x7660u))return true;
        eax=n.u32(eax+0x58u);if(!eax||n.u32(eax)!=0x18u)return true;
        const std::uint32_t L=n.u32(B+0x78u);eax=L;if(!L)return true;
        const std::uint32_t first=n.u32(L+0xcu);n.p32(L+0x14u,first);
        eax=first?n.u32(first):0u;
        while(eax){
            if(n.u32(eax+8u)==0x18u){PcRaceCall f=k;f.ecx=eax;f.eax=eax;eax=n.forward(n.u32(n.u32(eax)+0x18u),f);return true;}
            const std::uint32_t L2=n.u32(B+0x78u),it=n.u32(L2+0x14u);eax=it;if(!it)return true;
            const std::uint32_t nx=n.u32(it+4u);n.p32(L2+0x14u,nx);eax=nx;if(!nx)return true;
            eax=n.u32(nx);
        }
        return true;}
    // 487910: jumps to 514C10.
    case 0x487910u:eax=n.forward(0x514c10u,k);return true;
    // 48B360: [656234] is one of 1E..3B, 46..4A, 4B..4F, 51, 53 (AL over the value).
    case 0x48b360u:{const std::int32_t v=std::int32_t(n.u32(0x656234u));
        const bool in=(v>=0x1e&&v<=0x3b)||(v>=0x46&&v<=0x4a)||(v>=0x4b&&v<=0x4f)||v==0x51||v==0x53;
        eax=(std::uint32_t(v)&~0xffu)|(in?1u:0u);return true;}
    // 48BEA0: the first free of the three slots 8303D0 (bytes) taken: its word 8303D4[i]; none: 0.
    case 0x48bea0u:
        for(std::uint32_t i=0;i<3u;++i)if(!n.u8(0x8303d0u+i)){n.p8(0x8303d0u+i,1u);eax=n.u32(0x8303d4u+i*4u);return true;}
        eax=0;return true;
    // 48BED0(v): the slots whose word is v freed.
    case 0x48bed0u:for(std::uint32_t i=0;i<3u;++i)if(n.u32(0x8303d4u+i*4u)==k.args[0])n.p8(0x8303d0u+i,0);eax=3u;return true;
    // 48DCC0(i) / 48DD50(i) (a list: +0 current, +4 count, +8 first node, nodes chained by
    // +5DC): node i's +8 = 0, and the current index moved past i when the next node's +8 is
    // set / node i's +8 = +4 = 1.
    case 0x48dcc0u:{const std::uint32_t L=k.ecx,i=k.args[0];
        auto node=[&](std::uint32_t j){std::uint32_t e=n.u32(L+8u);for(std::uint32_t d=0;e;++d){if(d==j)return e;e=n.u32(e+0x5dcu);}return 0u;};
        eax=node(i);n.p32(eax+8u,0);
        const std::uint32_t cur=n.u32(L);
        if(i==cur){
            const std::uint32_t j=i+1u;eax=n.u32(L+4u);
            if(std::int32_t(j)<std::int32_t(eax)){eax=node(j);if(n.u32(eax+8u))n.p32(L,cur+1u);}
        }
        return true;}
    case 0x48dd50u:{const std::uint32_t L=k.ecx,i=k.args[0];
        auto node=[&](std::uint32_t j){std::uint32_t e=n.u32(L+8u);for(std::uint32_t d=0;e;++d){if(d==j)return e;e=n.u32(e+0x5dcu);}return 0u;};
        n.p32(node(i)+8u,1u);eax=node(i);n.p32(eax+4u,1u);return true;}
    // 48E550(out): out = (+34, +38).
    case 0x48e550u:{const std::uint32_t o=k.args[0];n.p32(o,n.u32(k.ecx+0x34u));n.p32(o+4u,n.u32(k.ecx+0x38u));eax=o;return true;}
    // 48EE70(v): +450 = v.
    case 0x48ee70u:n.p32(k.ecx+0x450u,k.args[0]);eax=k.args[0];return true;
    // 48F950: 434F70 with ECX = 77FFEC.
    case 0x48f950u:{PcRaceCall f=k;f.ecx=0x77ffecu;eax=n.forward(0x434f70u,f);return true;}
    // 48F980: false (AL; four arguments).
    case 0x48f980u:eax=k.eax&~0xffu;return true;
    // 48F990(kind, alt): with alt 1 / 2 / 4 -> 1 / 2 / 0, without 1..5 -> 1, 2, 9, 7, 8; else 1.
    case 0x48f990u:{const std::uint32_t a=k.args[0];
        if(std::uint8_t(k.args[1])){eax=a==2u?2u:a==4u?0u:1u;return true;}
        static const std::uint32_t t[5]{1u,2u,9u,7u,8u};
        eax=a-1u<5u?t[a-1u]:1u;return true;}
    // 48FA00(id, by_index, kind, special, value): with by_index the index of id inside its band
    // (0..E, F..1D, 1E..2C, 2D..3B, 3C..40, 41..45, 46..4A, 4B..4F; 50..53 -> 5; else 0), or
    // value for kind 6 when special; without the class of id (1, 2, 8, 4 -> 1; 3, 5, 6, 9, A, C
    // -> 2; 7, B, D, E -> 3; F -> 4; 10 -> 5; else 0).
    case 0x48fa00u:{const std::int32_t a=std::int32_t(k.args[0]);
        if(std::uint8_t(k.args[1])){
            if(std::uint8_t(k.args[3])&&k.args[2]==6u){eax=k.args[4];return true;}
            static const std::int32_t lo[8]{0,0xf,0x1e,0x2d,0x3c,0x41,0x46,0x4b},hi[8]{0xe,0x1d,0x2c,0x3b,0x40,0x45,0x4a,0x4f};
            for(int b=0;b<8;++b)if(a>=lo[b]&&a<=hi[b]){eax=std::uint32_t(a-lo[b]);return true;}
            eax=a>=0x50&&a<=0x53?5u:0u;return true;}
        switch(a){
        case 0:eax=0;break;
        case 1:case 2:case 8:case 4:eax=1;break;
        case 3:case 5:case 6:case 9:case 0xa:case 0xc:eax=2;break;
        case 7:case 0xb:case 0xd:case 0xe:eax=3;break;
        case 0xf:eax=4;break;
        default:eax=a==0x10?5u:0u;break;
        }
        return true;}
    // 48FF50(&p): one UTF-8 character from *p (advanced past it); a broken sequence gives '?'
    // with *p at the offending byte.
    case 0x48ff50u:{const std::uint32_t pp=k.args[0];std::uint32_t p=n.u32(pp);
        std::uint32_t v=n.u8(p);++p;n.p32(pp,p);
        if(!(v&0x80u)){eax=v;return true;}
        std::uint32_t lead=1;
        if(v&0x40u)do{++lead;}while(v&(lead<8u?(0x80u>>lead):0u));
        v&=(1u<<(8u-lead))-1u;
        for(std::uint32_t left=lead-1u;std::int32_t(left)>0;--left){
            const std::uint32_t c=n.u8(p);++p;n.p32(pp,p);
            if(!(c&0x80u)||(c&0x40u)){--p;n.p32(pp,p);eax=0x3fu;return true;}
            v=(v<<6)|(c&0x3fu);
        }
        eax=v;return true;}
    // 48FFF0: vtable 627C30.
    case 0x48fff0u:n.p32(k.ecx,0x627c30u);eax=k.eax;return true;
    // 493C10(mode, kind, base, cond, index, extra): a text id: the kind's group (mode set: 1 -> 0,
    // 2 -> 1, 9 -> 2, 7 -> 3, 8 -> 4; else 0 -> 7, 1 -> 5, 2 -> 6; otherwise the group is extra,
    // 0 above 7) picks the first id 1, D, 17, 21, 75, C5, D1, DB, offset by base (+5 / +6 with
    // cond), or for groups 3 / 4 by 2A / 28 (cond = 1), C / A and index (+F with extra; a
    // negative index: base, +6 with extra).
    case 0x493c10u:{
        const std::uint32_t kind=k.args[1],base=k.args[2],cond=k.args[3],index=k.args[4],extra=k.args[5];
        std::uint32_t g=0xffffffffu;
        if(std::uint8_t(k.args[0])){
            switch(kind){case 1:g=0;break;case 2:g=1;break;case 7:g=3;break;case 8:g=4;break;case 9:g=2;break;default:break;}
        }else{
            switch(kind){case 0:g=7;break;case 1:g=5;break;case 2:g=6;break;default:break;}
        }
        if(g==0xffffffffu){g=extra;if(g>7u){eax=0;return true;}}
        static const std::uint32_t first[8]{1u,0xdu,0x17u,0x21u,0x75u,0xc5u,0xd1u,0xdbu};
        std::uint32_t v=first[g];
        switch(g){
        case 0:case 5:case 7:v+=cond?base+6u:base;break;
        case 1:case 2:case 6:v+=cond?base+5u:base;break;
        case 3:case 4:{
            const std::uint32_t big=g==3u?0x2au:0x28u,small=g==3u?0xcu:0xau;
            if(cond==1u)v+=big;
            if(std::int32_t(index)<0){v+=std::uint8_t(extra)?base+6u:base;}
            else{v+=small;v+=std::uint8_t(extra)?index+0xfu:index;}
            break;}
        }
        eax=v;return true;}
    // 493DE0(a, b, c, d): one of the 16 entries (0x14 each from +1D9F4, count +1DB20) appended:
    // {a, b, byte 0, c, d}. The count is read again before every store: entry 15's first word IS
    // the count (+1D9F4 + 15 * 0x14 = +1DB20), so with 15 entries `a` becomes the index of the rest.
    case 0x493de0u:{const std::uint32_t o=k.ecx;
        if(std::int32_t(n.u32(o+0x1db20u))>0xf){eax=n.u32(o+0x1db20u);return true;}
        auto at=[&](std::uint32_t off){return o+n.u32(o+0x1db20u)*0x14u+off;};
        n.p32(at(0x1d9f4u),k.args[0]);n.p32(at(0x1d9f8u),k.args[1]);n.p8(at(0x1d9fcu),0);
        n.p32(at(0x1da00u),k.args[2]);n.p32(at(0x1da04u),k.args[3]);
        n.p32(o+0x1db20u,n.u32(o+0x1db20u)+1u);eax=k.args[3];return true;}
    // 494010(i): entry i (0x40 each) has +30 or +34 set (AL over i << 6).
    case 0x494010u:{const std::uint32_t a=k.args[0]<<6;eax=(a&~0xffu)|((n.u32(a+k.ecx+0x30u)|n.u32(a+k.ecx+0x34u))?1u:0u);return true;}
    // 4940B0: all five entries (0x40 each) have +14 = -1.
    case 0x4940b0u:for(std::uint32_t i=0;i<5u;++i)if(n.u32(k.ecx+0x14u+i*0x40u)!=0xffffffffu){eax=0;return true;}
        eax=1;return true;
    // 4954A0: [836174] below 0x3C. 4954B0: [836174] is one of 1E..3B, 46..4A, 4B..4F, 51, 53 (AL).
    case 0x4954a0u:eax=std::int32_t(n.u32(0x836174u))<0x3c?1u:0u;return true;
    case 0x4954b0u:{const std::int32_t v=std::int32_t(n.u32(0x836174u));
        const bool in=(v>=0x1e&&v<=0x3b)||(v>=0x46&&v<=0x4a)||(v>=0x4b&&v<=0x4f)||v==0x51||v==0x53;
        eax=(std::uint32_t(v)&~0xffu)|(in?1u:0u);return true;}
    // 49B2A0(w): the countdown word [8367BC] = w (AX).
    case 0x49b2a0u:n.p16(0x8367bcu,std::uint16_t(k.args[0]));eax=(k.eax&0xffff0000u)|(k.args[0]&0xffffu);return true;
    // 49E370 / 49F780: jump to 49DD40 / 46BD30.
    case 0x49e370u:eax=n.forward(0x49dd40u,k);return true;
    case 0x49f780u:eax=n.forward(0x46bd30u,k);return true;
    // 49EEF0 / 49EF00 / 49EF10: the bytes 83DB01 / 83DB08 / 83DAE8 (AL).
    case 0x49eef0u:eax=(k.eax&~0xffu)|n.u8(0x83db01u);return true;
    case 0x49ef00u:eax=(k.eax&~0xffu)|n.u8(0x83db08u);return true;
    case 0x49ef10u:eax=(k.eax&~0xffu)|n.u8(0x83dae8u);return true;
    // 49EF20 / 49EF30(b): 83DB08 / 83DAE8 = b.
    case 0x49ef20u:n.p8(0x83db08u,std::uint8_t(k.args[0]));eax=(k.eax&~0xffu)|(k.args[0]&0xffu);return true;
    case 0x49ef30u:n.p8(0x83dae8u,std::uint8_t(k.args[0]));eax=(k.eax&~0xffu)|(k.args[0]&0xffu);return true;
    // 49F830(i): 83DB70 + i*0xFD4.
    case 0x49f830u:eax=k.args[0]*0xfd4u+0x83db70u;return true;
    // 4AFE50: vtable 5C5190, then 48D8A0.
    case 0x4afe50u:n.p32(k.ecx,0x5c5190u);eax=n.forward(0x48d8a0u,k);return true;
    // 4AFEB0 (event function 0x25 init, table 59BE78): the bytes 842198 / 842199 cleared, AL = 0.
    case 0x4afeb0u:n.p8(0x842198u,0);n.p8(0x842199u,0);eax=k.eax&~0xffu;return true;
    // 4AFEC0: the byte 842199 cleared; its old value (AL).
    case 0x4afec0u:{const std::uint8_t v=n.u8(0x842199u);if(v)n.p8(0x842199u,0);eax=(k.eax&~0xffu)|v;return true;}
    // 4B1DC0: [8427F0].
    case 0x4b1dc0u:eax=n.u32(0x8427f0u);return true;
    // 4B6F60: [842824] = 5C6A90, [84284C] = 12.
    case 0x4b6f60u:n.p32(0x842824u,0x5c6a90u);n.p32(0x84284cu,0xcu);eax=k.eax;return true;
    // 4B7100: the signed byte 842850. 4B7110: the byte 842874 (AL).
    case 0x4b7100u:eax=std::uint32_t(std::int32_t(std::int8_t(n.u8(0x842850u))));return true;
    case 0x4b7110u:eax=(k.eax&~0xffu)|n.u8(0x842874u);return true;
    // 4B7120 / 4B7130: the byte pair 5C6B7C[(signed char)[842851]] second / first (AL).
    case 0x4b7120u:case 0x4b7130u:{const std::uint32_t i=std::uint32_t(std::int32_t(std::int8_t(n.u8(0x842851u))));
        eax=(i&~0xffu)|n.u8(i*2u+(k.pc==0x4b7120u?0x5c6b7du:0x5c6b7cu));return true;}
    // 4B7140: [842858] counted; [842838] += [842848] (SSE), at most [5B43B8].
    case 0x4b7140u:{eax=n.u32(0x842858u)+1u;
        const float v=n.f32(0x842848u)+n.f32(0x842838u),top=n.f32(0x5b43b8u);
        n.pf(0x842838u,v);n.p32(0x842858u,eax);
        if(!(v<top)&&!std::isnan(v)&&!std::isnan(top))n.pf(0x842838u,top);   // comiss / jb: below or unordered keeps v
        return true;}
    // 4B7200: every 30 frames ([842834] counting down) the four cars 799D18.. ranked by their
    // segment (+64, highest first): their +10 bytes to 842844..842847.
    case 0x4b7200u:{
        const std::int32_t left=std::int32_t(n.u32(0x842834u));
        if(left>0){n.p32(0x842834u,std::uint32_t(left-1));eax=std::uint32_t(left-1);return true;}
        std::uint16_t seg[4];std::uint8_t id[4];
        for(std::uint32_t i=0;i<4u;++i){const std::uint32_t car=n.u32(0x799d18u+i*0x3cu);seg[i]=n.u16(car+0x64u);id[i]=n.u8(car+0x10u);}
        for(std::uint32_t i=0;i<4u;++i)for(std::uint32_t j=i+1u;j<4u;++j)
            if(seg[i]<seg[j]){std::swap(seg[i],seg[j]);std::swap(id[i],id[j]);}
        for(std::uint32_t i=0;i<4u;++i)n.p8(0x842844u+i,id[i]);
        n.p32(0x842834u,0x1eu);
        eax=0;return true;}   // (the original leaves a stack byte in EAX: void)
    // 4B7440: 4B7030 when [842840] is 0x16.
    case 0x4b7440u:if(n.u32(0x842840u)!=0x16u){eax=k.eax;return true;}eax=n.forward(0x4b7030u,k);return true;
    // 4D3DD0: 465250 on the sprite +18.
    case 0x4d3dd0u:{PcRaceCall f=k;f.ecx=k.ecx+0x18u;eax=n.forward(0x465250u,f);return true;}
    // 4DE920: the member +38's vtable +C (a tail call).
    case 0x4de920u:{PcRaceCall f=k;f.ecx=k.ecx+0x38u;f.eax=n.u32(k.ecx+0x38u);eax=n.forward(n.u32(f.eax+0xcu),f);return true;}
    // 4E5B10(v): [69AF9C] = v.
    case 0x4e5b10u:n.p32(0x69af9cu,k.args[0]);eax=k.args[0];return true;
    // 4E7A80 / 4E7D50 / 4ECAF0 / 4ECD20: jump to 4E7980 / 4E7CA0 / 4EC650 / 4ECB00.
    case 0x4e7a80u:eax=n.forward(0x4e7980u,k);return true;
    case 0x4e7d50u:eax=n.forward(0x4e7ca0u,k);return true;
    case 0x4ecaf0u:eax=n.forward(0x4ec650u,k);return true;
    case 0x4ecd20u:eax=n.forward(0x4ecb00u,k);return true;
    // 4EB1C0(key): key is 0x44 or 0x45. 4EBD40(key): key is 0x41. 4EB900: 1.
    case 0x4eb1c0u:eax=k.args[0]==0x44u||k.args[0]==0x45u?1u:0u;return true;
    case 0x4ebd40u:eax=k.args[0]==0x41u?1u:0u;return true;
    case 0x4eb900u:eax=1u;return true;
    // 4EB300 / 4EB5D0 / 4EB8F0 / 4EBA00 / 4EBD30: vtable 5CEC54 / 5CEC78 / 5CEC98 / 5CECB8 /
    // 5CECD8, then 48D8A0 (the screen base destructor).
    case 0x4eb300u:n.p32(k.ecx,0x5cec54u);eax=n.forward(0x48d8a0u,k);return true;
    case 0x4eb5d0u:n.p32(k.ecx,0x5cec78u);eax=n.forward(0x48d8a0u,k);return true;
    case 0x4eb8f0u:n.p32(k.ecx,0x5cec98u);eax=n.forward(0x48d8a0u,k);return true;
    case 0x4eba00u:n.p32(k.ecx,0x5cecb8u);eax=n.forward(0x48d8a0u,k);return true;
    case 0x4ebd30u:n.p32(k.ecx,0x5cecd8u);eax=n.forward(0x48d8a0u,k);return true;
    // 4EDDB0(s): strcmp(+24, s) as -1 / 0 / 1.
    case 0x4eddb0u:{std::uint32_t a=k.ecx+0x24u,b=k.args[0];
        for(;;++a,++b){const std::uint8_t x=n.u8(a),y=n.u8(b);if(x!=y){eax=x<y?0xffffffffu:1u;return true;}if(!x)break;}
        eax=0;return true;}
    // 4EF420: [84BCF4] = [84BCF8] = 0.
    case 0x4ef420u:n.p32(0x84bcf4u,0);n.p32(0x84bcf8u,0);eax=0;return true;
    // 4F15D0: +10..+1C = 0 (returns the object).
    case 0x4f15d0u:for(std::uint32_t a=0x10u;a<0x20u;a+=4u)n.p32(k.ecx+a,0);eax=k.ecx;return true;
    // 4F1CA0: +8 flags (bits 1..5 cleared, bit 0 set), +C..+1C = (0, 0, 0, 1, 0), +0 = +54 = 0.
    case 0x4f1ca0u:{const std::uint32_t o=k.ecx;n.p32(o+8u,(n.u32(o+8u)&0xffffffc1u)|1u);
        n.pf(o+0xcu,0.f);n.pf(o+0x10u,0.f);n.pf(o+0x14u,0.f);n.p32(o+0x18u,n.u32(0x62806cu));n.pf(o+0x1cu,0.f);
        n.p32(o,0);n.p32(o+0x54u,0);eax=o;return true;}
    // 4F53C0: [850B18].
    case 0x4f53c0u:eax=n.u32(0x850b18u);return true;
    // 51D050(src): copy of src +4..+33 (assignment operator; +0 kept).
    case 0x51d050u:{const std::uint32_t o=k.ecx,s=k.args[0];
        n.p32(o+4u,n.u32(s+4u));n.p32(o+8u,n.u32(s+8u));
        for(std::uint32_t a=0xcu;a<0x1cu;a+=2u)n.p16(o+a,n.u16(s+a));
        for(std::uint32_t a=0x1cu;a<0x2cu;a+=4u)n.p32(o+a,n.u32(s+a));
        for(std::uint32_t a=0x2cu;a<0x34u;++a)n.p8(o+a,n.u8(s+a));
        eax=o;return true;}
    // 520990(i): 5E99E8[i].
    case 0x520990u:eax=n.u32(0x5e99e8u+k.args[0]*4u);return true;
    // 411210(slot): the device matrix 95D860 + slot*0x40.
    case 0x411210u:eax=(k.args[0]<<6)+0x95d860u;return true;
    // 4176D0: [95AF3C] (byte) = 0.
    case 0x4176d0u:n.p8(0x95af3cu,0);eax=k.eax;return true;
    // 42E030(i): 957A6C[i], i = -1: the current [957AA0].
    case 0x42e030u:{std::uint32_t i=k.args[0];if(i==0xffffffffu)i=n.u32(0x957aa0u);eax=n.u32(0x957a6cu+i*4u);return true;}
    // 432CF0: jumps to 524CF0.
    case 0x432cf0u:eax=n.forward(0x524cf0u,k);return true;
    // 448A50(a, b): qsort comparison of the first words (-1 / 0 / 1, signed).
    case 0x448a50u:{const std::int32_t a=std::int32_t(n.u32(k.args[0])),b=std::int32_t(n.u32(k.args[1]));eax=a<b?0xffffffffu:a>b?1u:0u;return true;}
    // 44C910(i): the course record [7D33BC] + i*0x78 for 0 <= i < [7D33C4], else 0. 44C930: [7D33C4].
    case 0x44c910u:{const std::int32_t i=std::int32_t(k.args[0]);
        eax=i>=0&&i<std::int32_t(n.u32(0x7d33c4u))?std::uint32_t(i)*0x78u+n.u32(0x7d33bcu):0u;return true;}
    case 0x44c930u:eax=n.u32(0x7d33c4u);return true;
    // 44C9A0: the selected course's id ([[7D33BC] + [[7D3188]+24]*0x78]), 0x42 without one.
    case 0x44c9a0u:{const std::uint32_t i=n.u32(n.u32(0x7d3188u)+0x24u);eax=i==0xffffffffu?0x42u:n.u32(i*0x78u+n.u32(0x7d33bcu));return true;}
    // 456D90(i) / 456DA0(i) / 457A20(i): the player record 7DE418 + i*0x6C: +40 / +3C set / +F.
    case 0x456d90u:eax=n.u32(k.args[0]*0x6cu+0x7de458u);return true;
    case 0x456da0u:eax=n.u32(k.args[0]*0x6cu+0x7de454u)?1u:0u;return true;
    case 0x457a20u:eax=k.args[0]*0x6cu+0x7de427u;return true;
    // 465F30: [7F9228].
    case 0x465f30u:eax=n.u32(0x7f9228u);return true;
    // 46BBF0(car, i): the car model table 5B2F68[(signed char)car+11] + 0x98 + i*0x20.
    case 0x46bbf0u:{const std::int32_t m=std::int8_t(n.u8(k.args[0]+0x11u));
        eax=n.u32(0x5b2f68u+std::uint32_t(m)*4u)+(k.args[1]<<5)+0x98u;return true;}
    // 46BD20(c): the byte 5B39F4[(signed char)c] (AL over c).
    case 0x46bd20u:{const std::uint32_t i=std::uint32_t(std::int32_t(std::int8_t(std::uint8_t(k.args[0]))));eax=(i&~0xffu)|n.u8(i+0x5b39f4u);return true;}
    // 46C370: [800A64] = 1.
    case 0x46c370u:n.p32(0x800a64u,1u);eax=k.eax;return true;
    // 46C490(n, t): the camera [79F574] +378 = 1, +37C = n, +380 = t / n (SSE).
    case 0x46c490u:{const std::uint32_t cam=n.u32(0x79f574u);const float t=ffrom(k.args[1])/float(std::int32_t(k.args[0]));
        n.p32(cam+0x378u,1u);n.p32(cam+0x37cu,k.args[0]);n.pf(cam+0x380u,t);eax=cam;return true;}
    // 46C8A0(c): 0x1E -> 0x1D, else the second byte of the first pair of 5B3C74 whose first byte
    // (non-negative) is c.
    case 0x46c8a0u:{const std::uint8_t c=std::uint8_t(k.args[0]);
        if(c==0x1eu){eax=0x1du;return true;}
        for(std::uint32_t i=0;;++i){const std::int8_t v=std::int8_t(n.u8(0x5b3c74u+i*2u));
            if(v>=0&&std::uint8_t(v)==c){eax=std::uint32_t(std::int32_t(std::int8_t(n.u8(0x5b3c75u+i*2u))));return true;}}
    }
    // 487920(a, b): qsort comparison of the first words, unsigned: -1 below, else 0 (the original
    // never answers 1: sbb after jae is 0).
    case 0x487920u:eax=n.u32(k.args[0])<n.u32(k.args[1])?0xffffffffu:0u;return true;
    // 48CAA0: the word +38 (less 0x20 when +42 or +41 is set) as a signed word, less 0x50.
    case 0x48caa0u:{std::uint32_t v=n.u16(k.ecx+0x38u);if(n.u8(k.ecx+0x42u)||n.u8(k.ecx+0x41u))v-=0x20u;
        eax=std::uint32_t(std::int32_t(std::int16_t(std::uint16_t(v)))-0x50);return true;}
    // 48CAF0: the int +12AC in ST0.
    case 0x48caf0u:eax=fbits(float(std::int32_t(n.u32(k.ecx+0x12acu))));return true;
    // 48CBB0: the byte +12A4 is 0.
    case 0x48cbb0u:eax=n.u8(k.ecx+0x12a4u)==0u?1u:0u;return true;
    // 494030: 4378C0 with ECX = 98AAA0.
    case 0x494030u:{PcRaceCall f=k;f.ecx=0x98aaa0u;eax=n.forward(0x4378c0u,f);return true;}
    // 495500(i) / 495510(i): 836154[i] / 836178[i].
    case 0x495500u:eax=n.u32(0x836154u+k.args[0]*4u);return true;
    case 0x495510u:eax=n.u32(0x836178u+k.args[0]*4u);return true;
    // 4A8E70(out, x, y, z): out = (x, y, z).
    case 0x4a8e70u:{const std::uint32_t o=k.args[0];n.p32(o,k.args[1]);n.p32(o+4u,k.args[2]);n.p32(o+8u,k.args[3]);eax=o;return true;}
    // 4D4200(i): 0 when +BE0 is 0xCF; else +380 + i, or for i < 0 the record +3C of entry +380 (0x1C each).
    case 0x4d4200u:{const std::uint32_t o=k.ecx;
        if(n.u32(o+0xbe0u)==0xcfu){eax=0;return true;}
        const std::uint32_t c=n.u32(o+0x380u);
        eax=std::int32_t(k.args[0])<0?n.u32(c*0x1cu+o+0x3cu):c+k.args[0];return true;}
    // 4D8FC0: the member +158's vtable +C (a tail call).
    case 0x4d8fc0u:{PcRaceCall f=k;f.ecx=k.ecx+0x158u;f.eax=n.u32(k.ecx+0x158u);eax=n.forward(n.u32(f.eax+0xcu),f);return true;}
    // 4F03E0(i): the first word of 84D6CC[i] (0 without one).
    case 0x4f03e0u:{const std::uint32_t p=n.u32(0x84d6ccu+k.args[0]*4u);eax=p?n.u32(p):0u;return true;}
    // 4F0D70(i, set): 440110(5DA050[set*2] + i, 5DA068[record i (0x28 each) +1C of set's table]).
    case 0x4f0d70u:{const std::uint32_t i=k.args[0],set=k.args[1];
        const std::uint32_t p=n.u32(0x84d6ccu+set*4u),t=p?n.u32(p):0u;
        PcRaceCall f=k;f.args[1]=n.u32(0x5da068u+n.u32(t+i*0x28u+0x1cu)*4u);f.args[0]=n.u32(0x5da050u+set*8u)+i;
        f.eax=i;f.ecx=f.args[1];eax=n.forward(0x440110u,f);return true;}
    // 4FBB30 (a manager method): the last car of the player's +314 chain whose flag +C5C bit 0 is
    // clear and whose +B64 (signed word) is not positive, 0 without one.
    case 0x4fbb30u:{std::uint32_t c=n.u32(k.ecx+0x7660u);eax=0;if(!c)return true;
        for(c=n.u32(c+0x314u);c;){
            if(!(n.u8(c+0xc5cu)&1u)&&std::int16_t(n.u16(c+0xb64u))<=0){eax=c;c=n.u32(c+0x314u);continue;}
            c=n.u32(c+0x314u);
        }
        return true;}
    // 5051C0(v): [8514A0] = v. 505370(i, f): 8514A4[i] = f.
    case 0x5051c0u:n.p32(0x8514a0u,k.args[0]);eax=k.args[0];return true;
    case 0x505370u:n.p32(0x8514a4u+k.args[0]*4u,k.args[1]);eax=k.args[0];return true;
    // 42EFC0: with [95B23C] = 1 it is cleared and 42EE10 runs (EAX = 0xA0010000, ECX = [95A448]).
    case 0x42efc0u:if(n.u32(0x95b23cu)!=1u){eax=k.eax;return true;}
        {PcRaceCall f=k;f.ecx=n.u32(0x95a448u);n.p32(0x95b23cu,0);f.eax=0xa0010000u;eax=n.forward(0x42ee10u,f);return true;}
    // 449E30: the elapsed time in ST0: (int64 [7D2690] - [7D26A0]) * double [7D2688] * double [628098].
    case 0x449e30u:{
        const std::int64_t now=std::int64_t((std::uint64_t(n.u32(0x7d2694u))<<32)|n.u32(0x7d2690u));
        const std::int64_t then=std::int64_t((std::uint64_t(n.u32(0x7d26a4u))<<32)|n.u32(0x7d26a0u));
        auto dbl=[&](std::uint32_t a){const std::uint64_t u=(std::uint64_t(n.u32(a+4u))<<32)|n.u32(a);double d;std::memcpy(&d,&u,8);return d;};
        const X87 r=X87(static_cast<long long>(std::int64_t(std::uint64_t(now)-std::uint64_t(then))))*X87(dbl(0x7d2688u))*X87(dbl(0x628098u));
        eax=fbits(driving::x87_float(r));return true;}
    // 44F8B0(name): the live entry of 7D34D0..7D3650 (0x30 each; +4 not 4) named name (+10), else 0.
    case 0x44f8b0u:
        for(std::uint32_t e=0x7d34d0u;e<0x7d3650u;e+=0x30u){
            if(!n.u32(e)||n.u32(e+4u)==4u)continue;
            std::uint32_t a=k.args[0],b=n.u32(e+0x10u);bool same=true;
            for(;;++a,++b){const std::uint8_t x=n.u8(a),y=n.u8(b);if(x!=y){same=false;break;}if(!x)break;}
            if(same){eax=e;return true;}
        }
        eax=0;return true;
    // 44F920: a free entry of 7D34D0..7D3650 cleared and taken (+0 = 1), else 0.
    case 0x44f920u:
        for(std::uint32_t e=0x7d34d0u;e<0x7d3650u;e+=0x30u)if(!n.u32(e)){for(std::uint32_t i=0;i<0xcu;++i)n.p32(e+i*4u,0);n.p32(e,1u);eax=e;return true;}
        eax=0;return true;
    // 477250(seen): for each car record ([80FB00], 0xA0 each, [80FB04] of them) with +54 set and
    // +5C clear, seen[byte +72] = 1.
    case 0x477250u:{const std::int32_t cnt=std::int32_t(n.u32(0x80fb04u));
        if(cnt<=0){eax=std::uint32_t(cnt);return true;}
        std::uint32_t e=n.u32(0x80fb00u)+0x5cu;
        for(std::int32_t i=0;i<std::int32_t(n.u32(0x80fb04u));++i,e+=0xa0u)
            if(n.u32(e-8u)&&!n.u32(e))n.p8(k.args[0]+n.u8(e+0x16u),1u);
        eax=e;return true;}
    // 477290(seen, obj): seen[c] = 1 for each (signed) byte c of the list 64E090[obj+24].
    case 0x477290u:{const std::uint32_t o=k.args[1];if(!o){eax=0;return true;}
        const std::uint32_t t=0x64e090u+n.u32(o+0x24u)*8u;eax=0;
        if(std::int32_t(n.u32(t+4u))<=0)return true;
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n.u32(t+4u));++i){
            const std::int32_t c=std::int8_t(n.u8(n.u32(t)+i));n.p8(k.args[0]+std::uint32_t(c),1u);eax=i+1u;}
        return true;}
    // 4EFDB0(keep): without keep the 24 words 84BD08.. copied to 84C8E8.
    case 0x4efdb0u:if(k.args[0]){eax=k.args[0];return true;}
        for(std::uint32_t i=0;i<24u;++i)n.p32(0x84c8e8u+i*4u,n.u32(0x84bd08u+i*4u));
        eax=n.u32(0x84bd5cu);return true;
    // 4390B0(id, a, b, c): +50 = id, the strings a / b / c (c optional) copied to +14 / +25 / +36,
    // +4C = 0, +54 (byte) = 0, then 48F8E0 on +4 and +4 = 1.
    case 0x4390b0u:{const std::uint32_t o=k.ecx;n.p32(o+0x50u,k.args[0]);
        auto copy=[&](std::uint32_t d,std::uint32_t s){for(;;++d,++s){const std::uint8_t c=n.u8(s);n.p8(d,c);if(!c)break;}};
        copy(o+0x14u,k.args[1]);copy(o+0x25u,k.args[2]);if(k.args[3])copy(o+0x36u,k.args[3]);
        n.p32(o+0x4cu,0);n.p8(o+0x54u,0);
        n.call(0x48f8e0u,{},o+4u);n.p32(o+4u,1u);eax=0;return true;}   // (EAX: what the copies left)
    // 43D2D0(point, set, a, b, c, d): the four vectors of the course point record (0x30 each in
    // 780120[set]) turned by the set's matrix (44BED0) into a, b, c, d.
    case 0x43d2d0u:{const std::uint32_t set=k.args[1],rec=n.u32(0x780120u+set*4u)+k.args[0]*0x30u;
        n.call(0x409ef0u,{});
        n.call(0x40a170u,{n.call(0x44bed0u,{set})});
        n.call(0x40a820u,{k.args[2],rec});n.call(0x40a820u,{k.args[3],rec+0xcu});
        n.call(0x40a820u,{k.args[4],rec+0x18u});n.call(0x40a820u,{k.args[5],rec+0x24u});
        eax=n.call(0x40a010u,{});return true;}
    // 513240(&out, id, object): the debug camera's look-at point for the object: the path id in
    // the table 8572D8 ({id, list} x [8572DC]; none: [[79F574]+98] = 0, out = 0); of the list's
    // 4F1210(list, 8572C4) points (0x14 each, the point at +8) the nearest to the object's +14
    // (moved by the 44BEA0 matrix: 409F90, 40A240, 40A7D0, 40A010; distance 40F140, under
    // [59943C]). The first choice is taken at once; a new choice restarts the blend 8572E0 at
    // [62806C] from the previous one (8572E4), the same one advances it by [6280E8] (clamped
    // to 0..[62806C]) and the point is the blend from 8572E4 to it. EAX = &out.
    case 0x513240u:{const std::uint32_t out=k.args[0],id=k.args[1],obj=k.args[2];
        float x=0.f,y=0.f,z=0.f;
        [&]{
            std::uint32_t entry=0;
            for(std::uint32_t i=0,cnt=n.u32(0x8572dcu);i<cnt;++i)
                if(n.u32(n.u32(0x8572d8u)+i*8u)==id){entry=n.u32(0x8572d8u)+i*8u;break;}
            if(!entry){n.p32(n.u32(0x79f574u)+0x98u,0);return;}
            const std::uint32_t list=n.u32(entry+4u);
            float best=n.f32(0x59943cu);
            const std::uint32_t cnt=n.call(0x4f1210u,{list,0x8572c4u});
            if(!cnt)return;
            FrameGuardN fg(n,0x20u);const std::uint32_t Q=fg.at,P=fg.at+0x10u;
            std::uint32_t pick=0;
            for(std::uint32_t i=0;i<cnt;++i){
                const std::uint32_t e=list+i*0x14u;
                for(unsigned j=0;j<3u;++j){n.p32(P+j*4u,n.u32(e+8u+j*4u));n.p32(Q+j*4u,n.u32(obj+0x14u+j*4u));}
                n.call(0x409f90u,{n.call(0x44bea0u,{})});n.call(0x40a240u,{});
                n.call(0x40a7d0u,{Q,Q});n.call(0x40a010u,{});
                const float d=ffrom(n.call(0x40f140u,{P,Q}));
                if(best>d){best=d;pick=e;}
            }
            if(!pick)return;
            const std::uint32_t cur=n.u32(0x8572e8u);
            if(!cur){x=n.f32(pick+8u);y=n.f32(pick+0xcu);z=n.f32(pick+0x10u);n.p32(0x8572e4u,pick);n.p32(0x8572e8u,pick);return;}
            if(cur!=pick){
                n.pf(0x8572e0u,n.f32(0x62806cu));
                x=n.f32(cur+8u);y=n.f32(cur+0xcu);z=n.f32(cur+0x10u);
                n.p32(0x8572e4u,cur);n.p32(0x8572e8u,pick);return;}
            const float one=n.f32(0x62806cu);float t=n.f32(0x8572e0u);
            if(one>t){
                t+=n.f32(0x6280e8u);
                if(0.f>t)t=0.f;else if(t>one)t=one;
                n.pf(0x8572e0u,t);}
            const std::uint32_t from=n.u32(0x8572e4u);
            x=(n.f32(cur+8u)-n.f32(from+8u))*t+n.f32(from+8u);
            y=(n.f32(cur+0xcu)-n.f32(from+0xcu))*t+n.f32(from+0xcu);
            z=(n.f32(cur+0x10u)-n.f32(from+0x10u))*t+n.f32(from+0x10u);
        }();
        n.pf(out,x);n.pf(out+4u,y);n.pf(out+8u,z);
        eax=out;return true;}
    // 5134C0(k0, k1, t): the cubic Hermite value between the keys k0 = {x, v, -, m0} and k1 =
    // {x, v, m1} at t, in ST0 (the weights in SSE, the sum in x87); k0 = k1: its value.
    case 0x5134c0u:{const std::uint32_t a=k.args[0],b=k.args[1];
        if(a==b){eax=n.u32(a+4u);return true;}
        const float x0=n.f32(a),d=ffrom(k.args[2])-x0,h=n.f32(b)-x0,inv=n.f32(0x62806cu)/h;
        const float d2=d*d,inv2=inv*inv,s2=d2*inv2,c=s2*n.f32(0x6282a4u),s2d=s2*d,d2h=d2*inv,A=s2d-d2h,Bw=s2d*inv*n.f32(0x6280b0u);
        X87 r=(X87(A)-X87(d2h)+X87(d))*X87(n.f32(a+0xcu));
        r=r+(X87(Bw)-X87(c)+X87(n.f32(0x62806cu)))*X87(n.f32(a+4u));
        r=r+(X87(c)-X87(Bw))*X87(n.f32(b+4u));
        r=r+X87(A)*X87(n.f32(b+8u));
        eax=fbits(driving::x87_float(r));return true;}
    // 513590(curve, t): the curve's key cursor (+C previous, +10 current, keys of 0x10 from the
    // current) moved forward to the first key at or past t among the +2 (word) keys; none: 0.
    case 0x513590u:{const std::uint32_t c=k.args[0];const std::int32_t cnt0=std::int16_t(n.u16(c+2u));
        if(!cnt0){n.p32(c+0xcu,0);n.p32(c+0x10u,0);eax=k.eax;return true;}
        const float t=ffrom(k.args[1]);
        std::uint32_t prev=n.u32(c+0xcu),e=n.u32(c+0x10u);std::int32_t left=cnt0-1;
        while(left>0){if(n.f32(e)>=t)break;prev=e;e+=0x10u;--left;}
        if(left==0&&t>n.f32(e))prev=e;
        n.p32(c+0xcu,prev);n.p32(c+0x10u,e);eax=e;return true;}
    // 4EF150(i): +0 = 5CED30[i] - [5CEDF8] (SSE) nudged by 0 x the step for its range (5B0424 /
    // 5B4440 / 5B018C below 5CEDF4 / below 5CEDF0 / else), at least 0; +8 = the first of the 24
    // levels 5CED30 above it (-1 none).
    case 0x4ef150u:{const std::uint32_t o=k.ecx;
        float v=n.f32(0x5ced30u+k.args[0]*4u)-n.f32(0x5cedf8u);n.pf(o,v);
        float step;
        if(n.f32(0x5cedf4u)>v)step=n.f32(0x5b0424u);
        else if(n.f32(0x5cedf0u)>v)step=n.f32(0x5b4440u);
        else step=n.f32(0x5b018cu);
        v=step*0.0f+n.f32(o);n.pf(o,v);
        if(0.0f>v)n.pf(o,0.0f);
        for(std::uint32_t j=0;j<0x18u;++j)if(n.f32(0x5ced30u+j*4u)>n.f32(o)){n.p32(o+8u,j);eax=j;return true;}
        n.p32(o+8u,0xffffffffu);eax=0x18u;return true;}
    // 406490: the alpha queue 864F18 ([8999B4] entries of 0xC) sorted by depth: a pointer array
    // and a copy buffer from the arena (440D10 / 440D50 / 580253 / 440D30 / 440D70, each with
    // its {block, 4} trailer), 4499E0 over the pointers, the entries copied out and back in
    // order, both blocks freed (440CD0).
    case 0x406490u:{
        if(std::int32_t(n.u32(0x8999b4u))<=1){eax=n.u32(0x8999b4u);return true;}
        FrameGuardN fg(n,0x10u);const std::uint32_t A=fg.at,Bk=fg.at+4u;
        n.call(0x440d10u,{0});n.call(0x440d50u,{1u});
        {const std::uint32_t p=n.call(0x580253u,{n.u32(0x8999b4u)*4u+8u});
         const std::uint32_t blk=p+n.u32(0x8999b4u)*4u;n.p32(blk,p);n.p32(blk+4u,4u);n.p32(A,blk);}
        n.call(0x440d30u,{});n.call(0x440d70u,{});
        const std::uint32_t ptrs=n.u32(n.u32(A));
        if(!ptrs){eax=n.u32(A);return true;}
        n.call(0x440d10u,{0});n.call(0x440d50u,{1u});
        {const std::uint32_t q=n.call(0x580253u,{n.u32(0x8999b4u)*12u+8u});
         const std::uint32_t blk=q+n.u32(0x8999b4u)*12u;n.p32(blk,q);n.p32(blk+4u,4u);n.p32(Bk,blk);}
        n.call(0x440d30u,{});n.call(0x440d70u,{});
        const std::uint32_t copy=n.u32(n.u32(Bk));
        if(!copy){eax=n.call(0x440cd0u,{A});return true;}
        const std::uint32_t cnt=n.u32(0x8999b4u);
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(cnt);++i)n.p32(ptrs+i*4u,0x864f18u+i*12u);
        n.call(0x4499e0u,{ptrs,0u,cnt-1u});
        const std::uint32_t c2=n.u32(0x8999b4u);
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(c2);++i){const std::uint32_t s=n.u32(ptrs+i*4u);
            for(std::uint32_t w=0;w<12u;w+=4u)n.p32(copy+i*12u+w,n.u32(s+w));}
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(c2);++i)
            for(std::uint32_t w=0;w<12u;w+=4u)n.p32(0x864f18u+i*12u+w,n.u32(copy+i*12u+w));
        n.call(0x440cd0u,{A});
        eax=n.call(0x440cd0u,{Bk});return true;}
    // 406680(token, texture): the texture slot (token & 0xFFFF) of bank token >> 16 (1..0x222,
    // loaded, with a table and the slot in range) set to texture.
    case 0x406680u:{const std::uint32_t bank=k.args[0]>>16,idx=k.args[0]&0xffffu;eax=bank;
        if(bank&&bank<0x223u){const std::uint32_t r=n.call(0x448810u,{bank}),res=n.u32(r);
            if(res){const std::uint32_t t=n.u32(r+0x24u);
                if(t&&idx<n.u32(res+8u))n.p32(n.u32(t)+idx*4u,k.args[1]);}}
        return true;}
    // 40EE20(EAX = path): the whole file read ("rb" 62563C) into an arena block with its
    // {block, 0} trailer (440D10(0) / 440D50(0) / 580253 / 440D30 / 440D70; 49A650 twice);
    // the data or 0.
    case 0x40ee20u:{
        const std::uint32_t f=n.call(0x580762u,{k.eax,0x62563cu});
        if(!f){eax=0;return true;}
        n.call(0x580adcu,{f,0u,2u});
        const std::uint32_t size=n.call(0x580a0cu,{f});
        n.call(0x58067du,{f});
        n.call(0x440d10u,{0});n.call(0x440d50u,{0});
        const std::uint32_t p=n.call(0x580253u,{size+8u});
        const std::uint32_t blk=p+size;n.p32(blk,p);n.p32(blk+4u,0);
        n.call(0x440d30u,{});n.call(0x440d70u,{});
        n.call(0x49a650u,{blk});n.call(0x49a650u,{blk});
        const std::uint32_t data=n.u32(blk);
        if(data)n.call(0x58085eu,{data,size,1u,f});
        n.call(0x580b71u,{f});
        eax=data;return true;}
    // 411940(size, &out): a tracked allocation: a free slot of the 1000-entry table 8A54D0
    // ({block, block, size}), malloc 580253(size), the count 89F6F8 / total 89F6FC / peak 89F700
    // updated; 1, else 0 with out = 0 and a debug line (4021B0: 625CA0 / 625C74 / 625C40).
    case 0x411940u:{const std::uint32_t size=k.args[0],out=k.args[1];
        if(!out){n.call(0x4021b0u,{0x625ca0u});eax=0;return true;}
        std::uint32_t i=0;while(i<1000u&&n.u32(0x8a54d4u+i*12u))++i;
        if(i>=1000u){n.p32(out,0);n.call(0x4021b0u,{0x625c74u});eax=0;return true;}
        const std::uint32_t e=0x8a54d0u+i*12u,p=n.call(0x580253u,{size});
        n.p32(e+4u,p);n.p32(e+8u,size);
        if(!p){n.call(0x4021b0u,{0x625c40u});n.p32(out,0);eax=0;return true;}
        n.p32(e,p);n.p32(out,p);
        const std::uint32_t total=n.u32(0x89f6fcu)+size;
        n.p32(0x89f6f8u,n.u32(0x89f6f8u)+1u);n.p32(0x89f6fcu,total);
        if(total>n.u32(0x89f700u))n.p32(0x89f700u,total);
        eax=1;return true;}
    // 411A50(block): its tracked entry freed (580BC2) and cleared, the statistics updated; 1,
    // else 0.
    case 0x411a50u:{std::uint32_t i=0;while(i<1000u&&n.u32(0x8a54d0u+i*12u)!=k.args[0])++i;
        if(i>=1000u){eax=0;return true;}
        const std::uint32_t e=0x8a54d0u+i*12u,size=n.u32(e+8u);
        n.call(0x580bc2u,{n.u32(e+4u)});
        n.p32(e+4u,0);n.p32(e,0);n.p32(e+4u,0);n.p32(e+8u,0);
        const std::uint32_t total=n.u32(0x89f6fcu)-size;
        n.p32(0x89f6f8u,n.u32(0x89f6f8u)-1u);n.p32(0x89f6fcu,total);
        if(total>n.u32(0x89f700u))n.p32(0x89f700u,total);
        eax=1;return true;}
    // 412430 / 412D60(flags): scalar deleting destructors (412450 / 412D80; flag 1 frees, 5801A7).
    case 0x412430u:case 0x412d60u:{const std::uint32_t o=k.ecx;
        n.call(k.pc==0x412430u?0x412450u:0x412d80u,{},o);
        if(k.args[0]&1u)n.call(0x5801a7u,{o});
        eax=o;return true;}
    // 413090 / 413910(flags): scalar deleting destructors of the music stream classes (4130B0 /
    // 413930 with the object as their argument; flag 1 frees, 5801A7).
    case 0x413090u:case 0x413910u:{const std::uint32_t o=k.ecx;
        n.call(k.pc==0x413090u?0x4130b0u:0x413930u,{o});
        if(k.args[0]&1u)n.call(0x5801a7u,{o});
        eax=o;return true;}
    // 4130B0(o): destructor: vtable 625D18, 4135C0, the buffer +4 freed (580C38) unless +84 is
    // set (+4 = 0), then the base vtable 625CF4.
    case 0x4130b0u:{const std::uint32_t o=k.args[0];n.p32(o,0x625d18u);
        n.call(0x4135c0u,{},o);
        if(!n.u32(o+0x84u)){n.call(0x580c38u,{n.u32(o+4u)});n.p32(o+4u,0);}
        n.p32(o,0x625cf4u);eax=0;return true;}
    // 4138B0(o): the Ogg reader constructor: vtable 625CD0, +C = 0, the 0x12-byte WAVEFORMATEX +4
    // (operator new 5802CF), +8 = 0.
    case 0x4138b0u:{const std::uint32_t o=k.args[0];n.p32(o,0x625cd0u);n.p32(o+0xcu,0);
        n.p32(o+4u,n.call(0x5802cfu,{0x12u}));n.p32(o+8u,0);eax=o;return true;}
    // 413930(o): its destructor: vtable 625CD0, +4 deleted (5801A7), ov_clear(+10) (549A60), base
    // vtable 625CF4.
    case 0x413930u:{const std::uint32_t o=k.args[0];n.p32(o,0x625cd0u);
        n.call(0x5801a7u,{n.u32(o+4u)});n.p32(o+4u,0);n.call(0x549a60u,{o+0x10u});
        n.p32(o,0x625cf4u);eax=0;return true;}
    // 413990(path, -, -): open: fopen "rb" (+C), ov_open(+10) (54B150), the PCM format +4 from
    // ov_info (54AB70: channels, rate; 16 bits) and the byte length +8 = ov_pcm_total (549B60) x
    // block align; E_FAIL when the file or the stream does not open.
    case 0x413990u:{const std::uint32_t o=k.ecx;
        const std::uint32_t f=n.call(0x580762u,{k.args[0],0x62563cu});n.p32(o+0xcu,f);
        if(!f){eax=0x80004005u;return true;}
        if(std::int32_t(n.call(0x54b150u,{f,o+0x10u,0u,0u}))<0){n.call(0x580b71u,{n.u32(o+0xcu)});eax=0x80004005u;return true;}
        const std::uint32_t info=n.call(0x54ab70u,{o+0x10u,0xffffffffu});
        n.p16(n.u32(o+4u)+0x10u,0x12u);
        n.p16(n.u32(o+4u),1u);
        n.p16(n.u32(o+4u)+2u,n.u16(info+4u));
        n.p16(n.u32(o+4u)+0xeu,0x10u);
        n.p32(n.u32(o+4u)+4u,n.u32(info+8u));
        {const std::uint32_t w=n.u32(o+4u);const std::int32_t bits=std::int32_t(n.u16(w+0xeu))*std::int32_t(n.u16(w+2u));
         n.p16(w+0xcu,std::uint16_t(bits/8));}
        {const std::uint32_t w=n.u32(o+4u);n.p32(w+8u,std::uint32_t(n.u16(w+0xcu))*n.u32(w+4u));}
        const std::uint32_t total=n.call(0x549b60u,{o+0x10u,0xffffffffu});
        n.p32(o+8u,total*n.u16(n.u32(o+4u)+0xcu));
        eax=0;return true;}
    // 413A60: +4 deleted (5801A7, +4 = 0) and ov_clear(+10).
    case 0x413a60u:{const std::uint32_t o=k.ecx;n.call(0x5801a7u,{n.u32(o+4u)});n.p32(o+4u,0);
        eax=n.call(0x549a60u,{o+0x10u});return true;}
    // 413A90(buffer, length, &read): ov_read (54ABB0: little endian, 16-bit, signed) until
    // length bytes or the end; *read = the bytes read; S_OK.
    case 0x413a90u:{const std::uint32_t o=k.ecx,buf=k.args[0];std::uint32_t left=k.args[1],got=0;
        FrameGuardN fg(n,4u);n.p32(fg.at,0);
        while(left){
            const std::uint32_t r=n.call(0x54abb0u,{o+0x10u,buf+got,left,0u,2u,1u,fg.at});
            if(!r)break;
            got+=r;left-=r;
        }
        n.p32(k.args[2],got);eax=0;return true;}
    // 413B00: ov_time_seek(+10, [628090]) (54AA10); E_FAIL when it fails.
    case 0x413b00u:{const std::uint32_t r=n.call(0x54aa10u,{k.ecx+0x10u,n.u32(0x628090u),n.u32(0x628094u)});
        eax=r?0x80004005u:0u;return true;}
    // 429870(EAX = bank): the sprite bank loader state machine (record 9565B0 + (bank-0x20)*0xC):
    // state 0 opens 755860[bank] (44FD80, handle 9565AC; none: done), state 1 waits for it
    // (44F880) then reads it (44FC60 into 956938[bank], 956A64, record +8), registers it (429AC0)
    // and ends (record +0 = +4 = 2). 1 while loading.
    case 0x429870u:{const std::uint32_t i=k.eax-0x20u,e=0x9565b0u+i*12u;
        const std::uint32_t st=n.u32(e+4u);
        auto done=[&]{n.p32(0x9565acu,0);n.p32(e,2u);n.p32(e+4u,2u);eax=0;};
        if(st==0u){const std::uint32_t name=n.u32(0x755860u+i*4u);
            if(!name){done();return true;}
            n.p32(0x9565acu,n.call(0x44fd80u,{name,n.u32(0x956a68u+i*4u)}));n.p32(e+4u,1u);eax=1;return true;}
        if(st!=1u){eax=0;return true;}
        if(!n.call(0x44f880u,{n.u32(0x9565acu)})){eax=1;return true;}
        n.call(0x44fc60u,{n.u32(0x9565acu),0x956938u+i*4u,0x956a64u,e+8u});
        n.call(0x429ac0u,{},0,i);
        done();return true;}
    // 429960: the first sprite bank record not finished (+4 != 2) advanced (429870); 1 while one is.
    case 0x429960u:{std::uint32_t b=0x20u;
        for(std::uint32_t e=0x9565b4u;e<0x9567b8u;e+=12u,++b)if(n.u32(e)!=2u){n.call(0x429870u,{},0,b);break;}
        eax=b!=0x4bu?1u:0u;return true;}
    // 429A70: the sprite bank records released (440CD0 on +8 when loaded, 956938[i] = 0) and reset
    // (+0 = 0, +4 = 2).
    case 0x429a70u:{std::uint32_t d=0x956938u;
        for(std::uint32_t e=0x9565b8u;e<0x9567bcu;e+=12u,d+=4u){
            if(n.u32(e)){n.call(0x440cd0u,{e});n.p32(d,0);}
            n.p32(e-8u,0);n.p32(e-4u,2u);}
        eax=0;return true;}
    // 42DCC0: the 2D node pool: 0x25300 bytes from the arena (440D10(0) / 440D50(1) / 580253 /
    // 440D30 / 440D70, its {block, 4} trailer at 956BEC; 49A650 twice), zeroed; cursor 956BF4 = 0.
    case 0x42dcc0u:{
        n.p32(0x956bf0u,0x25300u);
        n.call(0x440d10u,{0});n.call(0x440d50u,{1u});
        const std::uint32_t p=n.call(0x580253u,{n.u32(0x956bf0u)+8u});
        const std::uint32_t blk=n.u32(0x956bf0u)+p;n.p32(blk,p);n.p32(blk+4u,4u);n.p32(0x956becu,blk);
        n.call(0x440d30u,{});n.call(0x440d70u,{});
        n.call(0x49a650u,{n.u32(0x956becu)});n.call(0x49a650u,{n.u32(0x956becu)});
        {const std::uint32_t pool=n.u32(n.u32(0x956becu)),size=n.u32(0x956bf0u);
         for(std::uint32_t i=0;i<(size>>2);++i)n.p32(pool+i*4u,0);
         for(std::uint32_t i=0;i<(size&3u);++i)n.p8(pool+(size&~3u)+i,0);}
        n.p32(0x956bf4u,0);eax=0;return true;}
    // 42DEF0: the first sprite instance record (956D88, 0x2C each, 75) whose +14 is not 3 advanced:
    // state 0 -> 1 (and [95B254] = 1 once), then 42FE20(EAX = i, ECX = 639CB8[language * 75 + i]);
    // 1 while one is.
    case 0x42def0u:{std::uint32_t i=0;
        for(std::uint32_t e=0x956d9cu;e<0x957a80u;e+=0x2cu,++i)if(n.u32(e)!=3u)break;
        if(i<0x4bu){const std::uint32_t r=i*0x2cu+0x956d88u,st=n.u32(r+0x14u);
            if(st<=1u){
                if(st==0u){if(!n.u32(0x95b254u))n.p32(0x95b254u,1u);n.p32(r+0x14u,1u);}
                const std::uint32_t lang=n.call(0x4493c0u,{});
                n.call(0x42fe20u,{},n.u32(0x639cb8u+(lang*0x4bu+i)*4u),i);
            }
        }
        eax=i!=0x4bu?1u:0u;return true;}
    // 42E060: the font blocks 957A6C[0..[957B04]-1] and [957A8C] freed (580BC2).
    case 0x42e060u:{
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n.u32(0x957b04u));++i)n.call(0x580bc2u,{n.u32(0x957a6cu+i*4u)});
        eax=n.call(0x580bc2u,{n.u32(0x957a8cu)});return true;}
    // 430200 (ESI = the set): a texture set released when used ([ESI]): each live entry of the
    // table +8 (count [+4]+8) released (its vtable +8, COM style) and cleared, +8 = 0; the block
    // +18 freed (440CD0(&+18)) with +4 = +18 = 0; the handle +10 closed (411A50); [ESI] = 0,
    // +14 = 3. EAX = 0.
    case 0x430200u:{const std::uint32_t o=k.esi;
        if(n.u32(o)){
            if(n.u32(o+8u)){
                for(std::uint32_t i=0;i<n.u32(n.u32(o+4u)+8u);++i){
                    const std::uint32_t e=n.u32(o+8u)+i*4u,p=n.u32(e);
                    if(p){n.call(n.u32(n.u32(p)+8u),{p},p);n.p32(n.u32(o+8u)+i*4u,0);}}
                n.p32(o+8u,0);}
            if(n.u32(o+0x18u)){n.call(0x440cd0u,{o+0x18u});n.p32(o+4u,0);n.p32(o+0x18u,0);}
            if(n.u32(o+0x10u))n.call(0x411a50u,{n.u32(o+0x10u)});
            n.p32(o,0);n.p32(o+0x14u,3u);}
        eax=0;return true;}
    // 4303F0: the config reader's next token: at the end of the block ([95A54C] = [95B260]) the
    // next block is read (4304D0; none: 0); a 0xFF byte ends it (0); strtok(95A558 + [95A54C],
    // " \t\n\r\n") (581279): none: [95A54C] = [95B260], 0; else [95A54C] past the token and
    // its terminator, EAX = the token.
    case 0x4303f0u:{
        if(n.u32(0x95a54cu)==n.u32(0x95b260u)&&!(n.call(0x4304d0u,{})&0xffu)){eax=0;return true;}
        const std::uint32_t at=0x95a558u+n.u32(0x95a54cu);
        if(n.u8(at)==0xffu){eax=0;return true;}
        FrameGuardN fg(n,8u);
        const std::uint8_t delims[6]={0x20u,9u,0xau,0xdu,0xau,0u};
        for(unsigned i=0;i<6u;++i)n.p8(fg.at+i,delims[i]);
        const std::uint32_t t=n.call(0x581279u,{at,fg.at});
        if(!t){n.p32(0x95a54cu,n.u32(0x95b260u));eax=0;return true;}
        std::uint32_t len=0;while(n.u8(t+len))++len;
        n.p32(0x95a54cu,t+len+1u-0x95a558u);
        eax=t;return true;}
    // 4304B0(&value): the next config token (4303F0) as a number (atoi, 5813B6) into *value;
    // AL = 1 (EAX's upper bytes from atoi), or 0 without a token.
    case 0x4304b0u:{
        const std::uint32_t t=n.call(0x4303f0u,{});
        if(!t){eax=0;return true;}
        const std::uint32_t v=n.call(0x5813b6u,{t});n.p32(k.args[0],v);
        eax=(v&~0xffu)|1u;return true;}
    // 4304D0: the config reader's next 0x800-byte block (fseek to [95A550] in [95AD58], fread into
    // 95A558, the rest zeroed, length 95B260) cut after its last blank (space / tab / LF): 95A54C
    // = 0, the offset 95A550 advanced. False at the end of the file.
    case 0x4304d0u:{
        n.call(0x580adcu,{n.u32(0x95ad58u),n.u32(0x95a550u),0});
        std::uint32_t len=n.call(0x58085eu,{0x95a558u,1u,0x800u,n.u32(0x95ad58u)});
        for(std::uint32_t i=len;i<0x800u;++i)n.p8(0x95a558u+i,0);
        n.p32(0x95b260u,len);
        if(!len){eax=0;return true;}
        n.p32(0x95a54cu,0);
        for(;;--len){const std::uint8_t c=n.u8(0x95a557u+len);if(c==0x20u||c==9u||c==0xau)break;}
        n.p32(0x95a550u,n.u32(0x95a550u)+len);n.p32(0x95b260u,len);
        eax=1;return true;}
    // 440480 / 4404B0(a, b): event 8 set up (440110(8, 0x28 / 0x29)), then 49FA80(8, 0, a, b, 0x4081).
    case 0x440480u:case 0x4404b0u:
        n.call(0x440110u,{8u,k.pc==0x440480u?0x28u:0x29u});
        eax=n.call(0x49fa80u,{8u,0u,k.args[0],k.args[1],0x4081u});return true;
    // 4404E0(a): the four car events 8..11 reset (flags bits 3/4 cleared, bit 0 set; work +10..+18
    // and +20 from 59C1C0.., +1C = 0, +C = 59981C[event*6]); car 0 starts 49FA80(8, 0, a, 0, 0x4081),
    // the others 4AD1A0(event, n + 1, 0, 0).
    case 0x4404e0u:
        for(std::uint32_t i=0;i<4u;++i){
            const std::uint32_t ev=i+8u,w=0x799b30u+ev*0x3cu;
            n.p8(0x79fb48u+ev,std::uint8_t((n.u8(0x79fb50u+i)&0xe7u)|1u));
            n.p32(w+0x10u,n.u32(0x59c1c0u));n.p32(w+0x14u,n.u32(0x59c1c4u));n.p32(w+0x18u,n.u32(0x59c1c8u));
            n.p32(w+0x20u,n.u32(0x59c1d0u));n.p32(w+0x1cu,0);n.p32(w+0xcu,n.u32(0x59981cu+ev*24u));
            if(!i)eax=n.call(0x49fa80u,{8u,0u,k.args[0],0u,0x4081u});
            else eax=n.call(0x4ad1a0u,{ev,(i+1u)&0xffu,0u,0u});
        }
        return true;
    // 440590(c): the same four events with the 59C594.. work: car 0 as 49FA80(8, c, mode, 0,
    // 0x4081) with mode 6 / 0 / 9 / 5 for c = 0..3, the others 49FA80(event, n == c ? 0 : n, 0, 0,
    // 0x4081) (n in the low byte of a word holding the caller's ECX above it); each then
    // 49F7C0(event, 60).
    case 0x440590u:{const std::uint32_t c=k.args[0];std::uint32_t local=k.ecx&~0xffu,edi=local;
        for(std::uint32_t i=0;i<4u;++i){
            const std::uint32_t ev=i+8u,w=0x799b30u+ev*0x3cu;
            n.p8(0x79fb48u+ev,std::uint8_t((n.u8(0x79fb50u+i)&0xe7u)|1u));
            n.p32(w+0x10u,n.u32(0x59c594u));n.p32(w+0x14u,n.u32(0x59c598u));n.p32(w+0x18u,n.u32(0x59c59cu));
            n.p32(w+0x1cu,n.u32(0x59c5a0u));n.p32(w+0x20u,n.u32(0x59c5a4u));n.p32(w+0xcu,n.u32(0x59981cu+ev*24u));
            if(!i){
                const std::uint32_t sc=std::uint32_t(std::int32_t(std::int8_t(std::uint8_t(c))));
                static const std::uint32_t mode[4]{6u,0u,9u,5u};
                if(sc<4u)edi=mode[sc];
                n.call(0x49fa80u,{ev,c,edi,0u,0x4081u});
            }else if(std::uint8_t(i)==std::uint8_t(c))n.call(0x49fa80u,{ev,0u,0u,0u,0x4081u});
            else n.call(0x49fa80u,{ev,local,0u,0u,0x4081u});
            eax=n.call(0x49f7c0u,{ev,0x3cu});
            local=(local&~0xffu)|((i+1u)&0xffu);
        }
        return true;}
    // 440DA0: the four 0xA0-byte members +40C constructed (vector constructor 58165D with 465250).
    case 0x440da0u:eax=n.call(0x58165du,{k.ecx+0x40cu,0xa0u,4u,0x465250u});return true;
    // 445EF0: a moving 2D point (+24 active): position +0 += velocity +18 x the frame step
    // ([[4035F0]+DA0], 40F050 / 40EF10); when each axis with a velocity has passed its target
    // +C / +10 (an axis without velocity counts as there), the point snaps to the target and stops.
    case 0x445ef0u:{const std::uint32_t o=k.ecx;
        if(!n.u8(o+0x24u)){eax=0;return true;}
        bool doneX=n.f32(o+0x18u)==0.0f,doneY=n.f32(o+0x1cu)==0.0f;
        const std::uint32_t step=n.u32(n.call(0x4035f0u,{})+0xda0u);
        FrameGuardN fg(n,0x10u);
        n.call(0x40f050u,{fg.at,o+0x18u,step});
        n.call(0x40ef10u,{o,fg.at});
        auto passed=[&](std::uint32_t v,std::uint32_t pos,std::uint32_t target){
            const float vel=n.f32(v);
            if(0.0f>vel&&n.f32(target)>=n.f32(pos))return true;
            if(vel>0.0f&&n.f32(pos)>=n.f32(target))return true;
            return false;};
        if(passed(o+0x18u,o,o+0xcu))doneX=true;
        if(passed(o+0x1cu,o+4u,o+0x10u))doneY=true;
        if(doneX&&doneY){for(std::uint32_t q=0;q<12u;q+=4u)n.p32(o+q,n.u32(o+0xcu+q));n.p8(o+0x24u,0);}
        eax=0;return true;}
    // 446150 / 446190: a list cursor (+8 of +4 items, +C wraps) moved down / up with the cursor
    // sound 4249F0(1).
    case 0x446150u:{const std::uint32_t o=k.ecx,cur=n.u32(o+8u);
        if(cur==n.u32(o+4u)-1u){if(!n.u8(o+0xcu)){eax=0;return true;}n.p32(o+8u,0);}
        else n.p32(o+8u,cur+1u);
        eax=n.call(0x4249f0u,{1u});return true;}
    case 0x446190u:{const std::uint32_t o=k.ecx,cur=n.u32(o+8u);
        if(!cur){if(!n.u8(o+0xcu)){eax=0;return true;}n.p32(o+8u,n.u32(o+4u)-1u);}
        else n.p32(o+8u,cur-1u);
        eax=n.call(0x4249f0u,{1u});return true;}
    // 446220(x, y, width): the list's arrows (sprite 3004A at layer +10, -1): left at (x-12, y+3)
    // unless at the first item, right at (x+width-12, y+3) unless at the last (both with +C wrap).
    case 0x446220u:{const std::uint32_t o=k.ecx,x=k.args[0],y=k.args[1];
        const float layer=float(std::int32_t(n.u32(o+0x10u)));
        if(n.u8(o+0xcu)||std::int32_t(n.u32(o+8u))>0)n.call(0x42d280u,{0x3004au,x-0xcu,y+3u,0u,fbits(layer),0xffffffffu});
        if(n.u8(o+0xcu)||std::int32_t(n.u32(o+8u))<std::int32_t(n.u32(o+4u)-1u))n.call(0x42d280u,{0x3004au,x+k.args[2]-0xcu,y+3u,1u,fbits(layer),0xffffffffu});
        eax=0;return true;}
    // 4485E0: the resource manager's constructor: +0 = -1, its record arrays cleared (100, 20, 100,
    // 100 of 0x20; 200 of 0x30; 620 of 0x1C; 40 of 0x58; 200 of 0x30; 620 of 0x1C) and the four
    // 0xB0 tables +10924 (447100).
    case 0x4485e0u:{const std::uint32_t o=k.ecx;n.p32(o,0xffffffffu);
        auto r20=[&](std::uint32_t base,std::uint32_t cnt){for(std::uint32_t i=0;i<cnt;++i){const std::uint32_t e=base+i*0x20u;n.p8(e+8u,0);n.p32(e,0);n.p32(e+4u,0);}};
        auto r30=[&](std::uint32_t base){for(std::uint32_t i=0;i<200u;++i){const std::uint32_t e=base+i*0x30u;n.p8(e+0x18u,0);n.p32(e,0);for(std::uint32_t q=4u;q<0x18u;q+=4u)n.p32(e+q,0);}};
        auto r1c=[&](std::uint32_t base){for(std::uint32_t i=0;i<0x26cu;++i){const std::uint32_t e=base+i*0x1cu;n.p8(e+4u,0);n.p32(e,0);}};
        r20(o+0x18u,100u);r20(o+0xc98u,20u);r20(o+0xf18u,100u);r20(o+0x1b98u,100u);
        r30(o+0x2818u);r1c(o+0x4d98u);
        for(std::uint32_t i=0;i<0x28u;++i){const std::uint32_t e=o+0x9168u+i*0x58u;n.p8(e+0x40u,0);n.p32(e,0);for(std::uint32_t q=4u;q<0x40u;q+=4u)n.p32(e+q,0);}
        r30(o+0x9f28u);r1c(o+0xc4a8u);
        for(std::uint32_t i=0;i<4u;++i)n.call(0x447100u,{},o+0x10924u+i*0xb0u);
        eax=o;return true;}
    // 448730: the resource system start: [7B17F0] = 0, the manager 7B17F8 constructed (4485E0) and
    // 7C23E0 (4471A0), the pack 59DCE4 opened ("rb", 4239C0): its size (423F10) read into 7B17FC
    // (423CB0) and closed (423BD0); then 4162D0.
    case 0x448730u:{
        n.p32(0x7b17f0u,0);
        n.call(0x4485e0u,{},0x7b17f8u);
        n.call(0x4471a0u,{},0x7c23e0u);
        const std::uint32_t f=n.call(0x4239c0u,{0x59dce4u,0x62563cu});
        if(f){const std::uint32_t size=n.call(0x423f10u,{f});n.call(0x423cb0u,{0x7b17fcu,size,1u,f});n.call(0x423bd0u,{f});}
        eax=n.call(0x4162d0u,{});return true;}
    // 4488A0: one step of the resource loader: the pending record [633DE4] polled (448850; done:
    // -1), else the first record of 7C2800 (0x48 each) not idle (+14 != 7): state 0 marks 1 (and
    // 42E0B0), states 0 / 1 start 42E0D0(633558[i], i); it becomes pending. 1 while busy; none: the
    // loader flag 7CC1D8 cleared, 0.
    case 0x4488a0u:{
        if(!n.u32(0x7cc1d8u)){eax=0;return true;}
        if(n.u32(0x633de4u)!=0xffffffffu){
            if(n.call(0x448850u,{n.u32(0x633de4u)})){eax=1;return true;}
            n.p32(0x633de4u,0xffffffffu);}
        std::uint32_t i=0;
        for(std::uint32_t e=0x7c2814u;e<0x7cc1ecu;e+=0x48u,++i)if(n.u32(e)!=7u)break;
        if(i>=0x223u){n.p32(0x7cc1d8u,0);eax=0;return true;}
        const std::uint32_t rec=0x7c2800u+i*0x48u,st=n.u32(rec+0x14u);
        if(st<=1u){
            if(st==0u){n.call(0x42e0b0u,{});n.p32(rec+0x14u,1u);}
            n.call(0x42e0d0u,{n.u32(0x633558u+i*4u),i});
        }
        n.p32(0x633de4u,i);eax=1;return true;}
    // 448CE0: the frame layer table 7D2618..7D2683 cleared, the 2D queue reset (42CFA0), 7D2614 = 0.
    case 0x448ce0u:
        for(std::uint32_t a=0x7d2618u;a<0x7d2684u;a+=4u)n.p32(a,0);
        eax=n.call(0x42cfa0u,{});n.p32(0x7d2614u,0);return true;
    // 44BF80(items, n, seed): a seeded shuffle: srand(seed) (580F33), then for i = n..2 the 16-bit
    // LCG [6A4E34] = v * 0x5E5 + 0x29 picks j = v % i and swaps items[i-1] / items[j].
    case 0x44bf80u:{const std::uint32_t arr=k.args[0];std::uint32_t cnt=k.args[1];
        const std::uint32_t seed=k.args[2]&0xffffu;n.p32(0x6a4e34u,seed);
        eax=n.call(0x580f33u,{seed});
        for(;std::int32_t(cnt)>1;--cnt){
            const std::uint32_t v=(n.u32(0x6a4e34u)*0x5e5u+0x29u)&0xffffu;n.p32(0x6a4e34u,v);
            const std::uint32_t j=v%cnt,a=arr+(cnt-1u)*4u,b=arr+j*4u;
            eax=n.u32(a);const std::uint32_t t=n.u32(b);n.p32(a,t);n.p32(b,eax);
        }
        return true;}
    // 44BFF0: [7D2D8C] = 1, the block [7D2D88] freed (580C38) and cleared.
    case 0x44bff0u:{const std::uint32_t b=n.u32(0x7d2d88u);n.p32(0x7d2d8cu,1u);
        if(b){n.call(0x580c38u,{b});n.p32(0x7d2d88u,0);}
        eax=0;return true;}
    // 44D6C0(slot, course): the slot's record (44C8D0) gets +1C = course, +14 = 6A54E0[course];
    // slot 0 also sets 7D30C4 / 7D2DFC = course and 7D30BC / 7D2DF4 = 6A54E0[course].
    case 0x44d6c0u:{const std::uint32_t slot=k.args[0],c=k.args[1];
        const std::uint32_t r=n.call(0x44c8d0u,{slot});
        if(r){n.p32(r+0x1cu,c);n.p32(r+0x14u,n.u32(0x6a54e0u+c*4u));}
        if(!slot){n.p32(0x7d30c4u,c);const std::uint32_t v=n.u32(0x6a54e0u+n.u32(r+0x1cu)*4u);
            n.p32(0x7d2dfcu,c);n.p32(0x7d30bcu,v);n.p32(0x7d2df4u,n.u32(0x6a54e0u+n.u32(r+0x1cu)*4u));}
        eax=0;return true;}
    // 44FBA0: the loading step: 423F30, 44FB20, then the first busy of 4488A0 / 42DEF0 / 429960 /
    // 4F2130, else 45AEC0.
    case 0x44fba0u:
        n.call(0x423f30u,{});n.call(0x44fb20u,{});
        for(std::uint32_t pc:{0x4488a0u,0x42def0u,0x429960u,0x4f2130u})if((eax=n.call(pc,{}))!=0u)return true;
        eax=n.call(0x45aec0u,{});return true;
    // 451970: the two 0x7D000-byte fog/light buffers 7D3A6C / 7D3A70 allocated (411940) in arena 0
    // (440D50 / 440D70); [7D3A68] = 1.
    case 0x451970u:
        n.call(0x440d50u,{0});
        n.p32(0x7d3a68u,1u);
        n.call(0x411940u,{0x7d000u,0x7d3a6cu,0x6255d5u,0u,0x6255d5u});
        n.call(0x411940u,{0x7d000u,0x7d3a70u,0x6255d5u,0u,0x6255d5u});
        eax=n.call(0x440d70u,{});return true;
    // 4550F0: a debug text line: 42CA60(1), 42CCB0(5), 42C360(4), position (320, 400) (42CC00),
    // the string 5A917C (42CCE0).
    case 0x4550f0u:
        n.call(0x42ca60u,{1u});n.call(0x42ccb0u,{5u});n.call(0x42c360u,{4u});n.call(0x42cc00u,{0x140u,0x190u});
        eax=n.call(0x42cce0u,{0x5a917cu});return true;
    // 455130: [7EE230] = 417F70() unless [7DF34C] is set with the byte 7DF108 clear.
    case 0x455130u:
        if(n.u32(0x7df34cu)&&!n.u8(0x7df108u)){eax=0;return true;}
        eax=n.call(0x417f70u,{});n.p32(0x7ee230u,eax);return true;
    // 456A60: the player records (count +0, 0x6C each from +4) whose entry +0 matches its +4
    // index with state 3 or 4, recently heard ([7F1938] - +54 below 255, or always without
    // 4F53B0) and +50 set.
    case 0x456a60u:{const std::uint32_t o=k.ecx;std::uint32_t c=0;
        if(!n.u32(o)){eax=0;return true;}
        for(std::uint32_t i=0,e=o+4u;i<n.u32(o);++i,e+=0x6cu){
            std::int32_t d=std::int32_t(n.u32(0x7f1938u)-n.u32(e+0x54u));
            if(!(n.call(0x4f53b0u,{})&0xffu))d=0;
            const std::uint32_t p=n.u32(e);
            if(n.u16(p)==n.u32(e+4u)){const std::uint32_t st=n.u32(p+8u);
                if((st==3u||st==4u)&&d<0xff&&n.u32(e+0x50u))++c;}
        }
        eax=c;return true;}
    // 458410(p): p's +C equals 44BDD0() (p+0 = 0) or 450560(44BE00()).
    case 0x458410u:{const std::uint32_t p=k.args[0];
        const std::uint32_t v=n.u32(p)?n.call(0x450560u,{n.call(0x44be00u,{})}):n.call(0x44bdd0u,{});
        eax=n.u32(p+0xcu)==v?1u:0u;return true;}
    // 45ABC0(car): for an active car (flag 7E16FC of its work, bit 0) 45A5D0, 4F6E40 when +334 !=
    // +11, 4A4010; 1, else 0.
    case 0x45abc0u:{const std::uint32_t car=k.args[0];
        if(!(n.u8((n.u32(car)-8u)*0x85cu+0x7e16fcu)&1u)){eax=0;return true;}
        n.call(0x45a5d0u,{car});
        if(n.u8(car+0x334u)!=n.u8(car+0x11u))n.call(0x4f6e40u,{car});
        n.call(0x4a4010u,{car});
        eax=1;return true;}
    // 468750(dst, n): the name +5F4 copied (581780(dst, +5F4, n)).
    case 0x468750u:eax=n.call(0x581780u,{k.args[0],k.ecx+0x5f4u,k.args[1]});return true;
    // 468DC0: the name editor's backspace: the length +6F6 (signed word) less one, the cursor
    // sound 4249F0(0x40), the name +5F4 cut there.
    case 0x468dc0u:{const std::uint32_t o=k.ecx;const std::int16_t len=std::int16_t(n.u16(o+0x6f6u));
        if(len>0){n.p16(o+0x6f6u,std::uint16_t(len-1));n.call(0x4249f0u,{0x40u});
            n.p8(o+0x5f4u+std::uint32_t(std::int32_t(std::int16_t(n.u16(o+0x6f6u)))),0);}
        eax=0;return true;}
    // 468E00: the screen's [+550] sprites (0xA0 each from +F0) cleared (465250).
    case 0x468e00u:{const std::uint32_t o=k.ecx;
        if(std::int32_t(n.u32(o+0x550u))>0)
            for(std::int8_t b=0;std::int32_t(b)<std::int32_t(n.u32(o+0x550u));++b)n.call(0x465250u,{},o+0xf0u+std::uint32_t(std::int32_t(b))*0xa0u);
        eax=0;return true;}
    // 4690A0: the name entry screen's destructor: vtable 5B0CA0, 468F20, its sprites (+554, the
    // seven of +F0 (vector destructor 58165D with 465250), +4C) and the base 48E500.
    case 0x4690a0u:{const std::uint32_t o=k.ecx;n.p32(o,0x5b0ca0u);
        n.call(0x468f20u,{},o);
        n.call(0x465250u,{},o+0x554u);
        n.call(0x58165du,{o+0xf0u,0xa0u,7u,0x465250u});
        eax=n.call(0x465250u,{},o+0x4cu);
        n.p32(o,0x5c1888u);n.p32(o,0x5c18c8u);return true;}   // 48E500 -> 48F4D0 inline (EAX kept)
    // 4695A0(flags): its scalar deleting destructor (flag 1 frees, 5801A7).
    case 0x4695a0u:{const std::uint32_t o=k.ecx;n.call(0x4690a0u,{},o);if(k.args[0]&1u)n.call(0x5801a7u,{o});eax=o;return true;}
    // 46BB90: the shared car's environment texture: 406680(5B2FE4[model * 2], 414040()).
    case 0x46bb90u:{const std::uint32_t car=n.u32(0x799d18u);const std::uint32_t t=n.call(0x414040u,{});
        n.call(0x406680u,{n.u32(0x5b2fe4u+std::uint32_t(std::int32_t(std::int8_t(n.u8(car+0x11u))))*8u),t});eax=0;return true;}
    // 475E80(car): a car (re)placed: 46F350, flags +4 (bits 0 / 5 / 6 cleared, 1 and 7 set),
    // +B62 = 0 in variant 4 else 60, +B64 / +B6C / +B6D = 0, +C5C bit 0 cleared, the matrices
    // +C90 / +CD0 reset (40A060), +D28 = the position +14, +DD8 / +DDC = [5B005C], +DBC..+DC4 = 1,
    // then 440BD0(event, 0x40).
    case 0x475e80u:{const std::uint32_t c=k.args[0];
        n.call(0x46f350u,{c});
        n.p32(c+4u,(n.u32(c+4u)&0xffffff9eu)|0x82u);
        n.p16(c+0xb62u,0x3cu);
        const std::uint32_t v4=n.u32(0x780258u)==4u?1u:0u;
        n.p16(c+0xb64u,0);n.p8(c+0xb6cu,0);n.p8(c+0xb6du,0);
        n.p16(c+0xb62u,std::uint16_t((v4-1u)&0x3cu));
        n.p32(c+0xc5cu,n.u32(c+0xc5cu)&0xfffffffeu);
        n.call(0x40a060u,{c+0xc90u});n.call(0x40a060u,{c+0xcd0u});
        for(std::uint32_t q=0;q<12u;q+=4u)n.p32(c+0xd28u+q,n.u32(c+0x14u+q));
        n.p32(c+0xdd8u,n.u32(0x5b005cu));n.p32(c+0xddcu,n.u32(0x5b005cu));
        n.p32(c+0xdbcu,n.u32(0x62806cu));n.p32(c+0xdc0u,n.u32(0x62806cu));n.p32(c+0xdc4u,n.u32(0x62806cu));
        eax=n.call(0x440bd0u,{n.u32(c),0x40u});return true;}
    // 477ED0: the 44 course objects shown (499BA0) get their texture (the 5B3CB8 pairs {id, token},
    // 406680(token, 414040())); outside variants 0 / 7 / 8 / 9 without 4962A0 also 0xE0014.
    case 0x477ed0u:{const std::uint32_t variant=n.u32(0x780258u);
        for(std::uint32_t b=0;b<0x2cu;++b){
            if(!n.call(0x499ba0u,{b}))continue;
            std::uint32_t i=0;
            for(;;++i){const std::int32_t id=std::int32_t(n.u32(0x5b3cb8u+i*8u));if(id>=0&&id==std::int32_t(std::int8_t(std::uint8_t(b))))break;}
            const std::uint32_t token=n.u32(0x5b3cbcu+i*8u);
            n.call(0x406680u,{token,n.call(0x414040u,{})});
        }
        if(variant&&!(n.call(0x4962a0u,{})&0xffu)&&variant!=7u&&variant!=8u&&variant!=9u)
            n.call(0x406680u,{0xe0014u,n.call(0x414040u,{})});
        eax=0;return true;}
    // 480990(car, slot): with the slot's link record (80FBE8 + slot*0xA4) the car follows it:
    // flag bits 24..25 from the player, the old position saved to +16C, the new one = +16C + the
    // step +20.., the angle words +2C.. from +17C.., the wheel turns +40 / +44 advanced by
    // 4493B0(distance / wheel size * [6282C0]), +64 = 43F370 (segment), +260 / +262 the player's
    // offset; else 480220.
    case 0x480990u:{const std::uint32_t c=k.args[0],slot=k.args[1];
        if(!n.u32(slot*0xa4u+0x80fbe8u)){PcRaceCall f=k;f.ecx=slot*0xa4u;f.eax=slot;eax=n.forward(0x480220u,f);return true;}
        const std::uint32_t pl=n.u32(0x799d18u);
        const std::uint32_t f=n.u32(c+4u);n.p32(c+4u,f^((n.u32(pl+4u)^f)&0x3000000u));
        for(std::uint32_t q=0;q<12u;q+=4u)n.p32(c+0x16cu+q,n.u32(c+0x14u+q));
        n.pf(c+0x14u,n.f32(c+0x20u)+n.f32(c+0x16cu));
        n.pf(c+0x18u,n.f32(c+0x170u)+n.f32(c+0x24u));
        n.pf(c+0x1cu,n.f32(c+0x174u)+n.f32(c+0x28u));
        n.p16(c+0x2cu,n.u16(c+0x17cu));n.p16(c+0x2eu,n.u16(c+0x17eu));n.p16(c+0x30u,n.u16(c+0x180u));
        const std::uint32_t dbits=n.call(0x40f140u,{c+0x14u,c+0x16cu});   // ST0 as float bits
        const float d=ffrom(dbits);
        const std::uint32_t wheel=n.call(0x4866c0u,{std::uint32_t(std::int32_t(std::int8_t(n.u8(c+0x11u))))});
        const float turn=driving::x87_float(X87(d)/X87(n.f32(wheel+8u))*X87(n.f32(0x6282c0u)));
        n.p16(c+0x40u,std::uint16_t(n.u16(c+0x40u)+n.call(0x4493b0u,{fbits(turn)})));
        const float turn2=driving::x87_float(X87(d)/X87(n.f32(wheel+8u))*X87(n.f32(0x6282c0u)));
        n.p16(c+0x44u,std::uint16_t(n.u16(c+0x44u)+n.call(0x4493b0u,{fbits(turn2)})));
        const std::uint16_t seg=std::uint16_t(n.call(0x43f370u,{c+0x14u}));
        n.p16(c+0x64u,seg);n.p16(c+0x262u,n.u16(c+0x260u));
        n.p16(c+0x260u,std::uint16_t(n.u16(pl+0x25eu)+seg));
        eax=1;return true;}
    // 481770: the request manager's constructor: its sprite arrays +5828 (15) / +6188 (31)
    // constructed (vector constructor 5816BD with 465160 / 465250), the sprite +74E8 (465160),
    // 481250(1); +60 / +EC / +88 = 0.
    case 0x481770u:{const std::uint32_t B=k.ecx;
        n.call(0x5816bdu,{B+0x5828u,0xa0u,0xfu,0x465160u,0x465250u});
        n.call(0x5816bdu,{B+0x6188u,0xa0u,0x1fu,0x465160u,0x465250u});
        n.call(0x465160u,{},B+0x74e8u);
        n.call(0x481250u,{1u},B);
        n.p32(B+0x60u,0);n.p32(B+0xecu,0);n.p32(B+0x88u,0);
        eax=B;return true;}
    // 482DE0: its destructor: 482CF0, the sprite +74E8 and the arrays +6188 / +5828 destroyed
    // (465250, vector destructor 58165D).
    case 0x482de0u:{const std::uint32_t B=k.ecx;
        n.call(0x482cf0u,{},B);
        n.call(0x465250u,{},B+0x74e8u);
        n.call(0x58165du,{B+0x6188u,0xa0u,0x1fu,0x465250u});
        eax=n.call(0x58165du,{B+0x5828u,0xa0u,0xfu,0x465250u});return true;}
    // 48D600: the screen's window +960 vtable +8; 0.
    case 0x48d600u:{const std::uint32_t w=k.ecx+0x960u;n.call(n.u32(n.u32(w)+8u),{},w);eax=0;return true;}
    // 48D620: window +960 vtable +C, the list +38 (48DDA0), then the menu +4D4 vtable +C (a tail call).
    case 0x48d620u:{const std::uint32_t o=k.ecx;
        n.call(n.u32(n.u32(o+0x960u)+0xcu),{},o+0x960u);
        const std::uint32_t r=n.call(0x48dda0u,{},o+0x38u);
        PcRaceCall f=k;f.ecx=o+0x4d4u;f.eax=r;eax=n.forward(n.u32(n.u32(o+0x4d4u)+0xcu),f);return true;}
    // 48D650: the frontend screen base constructor: 48F480, vtable 5C1868, the list +38 (48E310),
    // the menu +4D4 (48E590), the window +960 (48C490), +4D0 = 0.
    case 0x48d650u:{const std::uint32_t o=k.ecx;
        n.call(0x48f480u,{},o);n.p32(o,0x5c1868u);
        n.call(0x48e310u,{},o+0x38u);n.p32(o+0x4d0u,0);
        n.call(0x48e590u,{},o+0x4d4u);n.call(0x48c490u,{},o+0x960u);
        n.p32(o+0x4d0u,0);eax=o;return true;}
    // 48D6D0: the screen opens: the menu +4D4 vtable +4, a layout (48D570) whose box is the
    // window rectangle 65771C.. (rounded with [628244], inset on the right / bottom) given to
    // the menu (48F2D0), then the window +960 opened (48D0C0) with the pending style [8303E0]
    // (taken, else 0x11). True.
    case 0x48d6d0u:{const std::uint32_t o=k.ecx,m=o+0x4d4u;
        n.p32(o+0x4d0u,0);
        n.call(n.u32(n.u32(m)+4u),{},m);
        FrameGuardN fg(n,0x438u);const std::uint32_t L=fg.at;
        n.call(0x48d570u,{},L);
        auto cvtt=[](float v)->std::uint32_t{if(!(v>-2147483649.0f&&v<2147483648.0f))return 0x80000000u;return std::uint32_t(std::int32_t(v));};
        const float x=n.f32(0x65771cu),h=n.f32(0x628244u);
        n.p32(L+0x40cu,cvtt(x+h));n.p32(L+0x414u,cvtt(n.f32(0x657720u)+h));
        n.p32(L+0x410u,cvtt(n.f32(0x657730u)+x-h));n.p32(L+0x418u,cvtt(n.f32(0x657734u)+x-h));
        n.call(0x48f2d0u,{L},m);
        std::uint32_t style=0x11u;
        if(const std::uint32_t s=n.u32(0x8303e0u)){style=s;n.p32(0x8303e0u,0);}
        const std::uint32_t r=n.call(0x48d0c0u,{0x6255d5u,0x6255d5u,0u,n.u32(0x65771cu),n.u32(0x657720u),n.u32(0x657730u),n.u32(0x657734u),style,0u},o+0x960u);
        eax=(r&~0xffu)|1u;return true;}
    // 48D7E0: the screen closes: list +38 (48E440), +4D0 = 0, menu +4D4 vtable +10, window +960
    // vtable +10 (a tail call).
    case 0x48d7e0u:{const std::uint32_t o=k.ecx;
        n.call(0x48e440u,{},o+0x38u);n.p32(o+0x4d0u,0);
        const std::uint32_t r=n.call(n.u32(n.u32(o+0x4d4u)+0x10u),{},o+0x4d4u);
        PcRaceCall f=k;f.ecx=o+0x960u;f.eax=r;eax=n.forward(n.u32(n.u32(o+0x960u)+0x10u),f);return true;}
    // 48D8A0: the screen base destructor: vtable 5C1868, closes (as 48D7E0), then its members'
    // destructors 48C520 (+960), 48E630 (+4D4), 48E490 (+38) and 48F4D0.
    case 0x48d8a0u:{const std::uint32_t o=k.ecx;n.p32(o,0x5c1868u);
        n.call(0x48e440u,{},o+0x38u);n.p32(o+0x4d0u,0);
        n.call(n.u32(n.u32(o+0x4d4u)+0x10u),{},o+0x4d4u);
        n.call(n.u32(n.u32(o+0x960u)+0x10u),{},o+0x960u);
        n.call(0x48c520u,{},o+0x960u);n.call(0x48e630u,{},o+0x4d4u);eax=n.call(0x48e490u,{},o+0x38u);
        n.p32(o,0x5c18c8u);return true;}   // 48F4D0 inline (EAX kept)
    // 48D950 / 48E570 / 48EF70(flags): scalar deleting destructors (48D8A0 / 48E500 / 48E630;
    // flag 1 frees, 5801A7). 48F5D0(flags): vtable 5C18C8, then the same.
    case 0x48d950u:case 0x48e570u:case 0x48ef70u:case 0x48f5d0u:{const std::uint32_t o=k.ecx;
        if(k.pc==0x48f5d0u)n.p32(o,0x5c18c8u);
        else if(k.pc==0x48e570u){n.p32(o,0x5c1888u);n.p32(o,0x5c18c8u);}   // 48E500 -> 48F4D0 inline
        else n.call(k.pc==0x48d950u?0x48d8a0u:0x48e630u,{},o);
        if(k.args[0]&1u)n.call(0x5801a7u,{o});
        eax=o;return true;}
    // 48DD20(i): 48DCC0(i), then node i's +4 = 0.
    case 0x48dd20u:{const std::uint32_t L=k.ecx,i=k.args[0];
        n.call(0x48dcc0u,{i},L);
        std::uint32_t e=n.u32(L+8u);for(std::uint32_t d=0;e&&d!=i;++d)e=n.u32(e+0x5dcu);
        n.p32(e+4u,0);eax=e;return true;}
    // 491E70(item, label, text, x, y, w, h): a menu line: +0 item, +4 label, +8 text, +C its string
    // (item + 0x20 with +28 = 1, else text or ""), the box +10..+1C, +29 = 48F980(box) (on
    // 659930), +2A label set, +2B text without label, +2C item with a first word, +2E the text's
    // +2B when it has a label or no item, the other flags 0.
    case 0x491e70u:{const std::uint32_t o=k.ecx,item=k.args[0],label=k.args[1],text=k.args[2];
        n.p32(o+4u,label);n.p32(o,item);n.p32(o+8u,text);
        if(item){n.p8(o+0x28u,1u);n.p32(o+0xcu,item+0x20u);}
        else{n.p8(o+0x28u,0);n.p32(o+0xcu,text?text:0x6255d5u);}
        for(std::uint32_t i=0;i<4u;++i)n.p32(o+0x10u+i*4u,k.args[3+i]);
        const std::uint32_t r=n.call(0x48f980u,{k.args[3],k.args[4],k.args[5],k.args[6]},0x659930u,k.args[3]);
        const std::uint8_t al=std::uint8_t(r),dl=label?1u:0u;
        n.p8(o+0x29u,al);n.p8(o+0x2au,dl);
        n.p8(o+0x2bu,text&&!label?1u:0u);
        n.p8(o+0x2cu,item&&n.u32(item)?1u:0u);
        for(std::uint32_t b:{0x2du,0x2eu,0x30u,0x31u,0x32u,0x33u,0x34u,0x35u,0x36u})n.p8(o+b,0);
        if(text&&(label||!item))n.p8(o+0x2eu,n.u8(text+0x2bu));
        n.p8(o+0x2fu,0);n.p8(o+0x37u,0);
        if(al||dl){n.p8(o+0x2du,0);n.p8(o+0x30u,0);}
        eax=r;return true;}
    // 496130: [836368] = 1, the file 5C1D8C read into 836360 (4F12A0), [836370] = 4F1A90(5C1D78, 836360).
    case 0x496130u:
        n.p32(0x836368u,1u);
        n.call(0x4f12a0u,{0x5c1d8cu,0x836360u,0u,0u});
        eax=n.call(0x4f1a90u,{0x5c1d78u,0x836360u});n.p32(0x836370u,eax);return true;
    // 499C00: the ten race sounds 87, 83, 88, 85, 82, 84, 89, 81, 86, 80 loaded (448AD0(id, 8)),
    // each marking its byte of 8367C0..8367C9.
    case 0x499c00u:{
        static const std::uint32_t ids[10]{0x87u,0x83u,0x88u,0x85u,0x82u,0x84u,0x89u,0x81u,0x86u,0x80u};
        for(std::uint32_t i=0;i<10u;++i){eax=n.call(0x448ad0u,{ids[i],8u});n.p8(0x8367c0u+i,1u);}
        return true;}
    // 499E80: 8367EC = 0, the bytes 8369A8 / 836918 = 0, 43F900(0x1E0), 424940(0).
    case 0x499e80u:
        n.p32(0x8367ecu,0);n.p8(0x8369a8u,0);n.p8(0x836918u,0);
        n.call(0x43f900u,{0x1e0u});eax=n.call(0x424940u,{0u});return true;
    // 49B2B0(w): the countdown [8367BC] -= w unless 43F9C0 (paused).
    case 0x49b2b0u:{const std::uint32_t r=n.call(0x43f9c0u,{});
        if(r&0xffu){eax=r;return true;}
        n.p16(0x8367bcu,std::uint16_t(n.u16(0x8367bcu)-k.args[0]));eax=(r&0xffff0000u)|(k.args[0]&0xffffu);return true;}
    // 49D460: 43F8C0(0x10) when 43FA90, 43F990(0x1D) when 43F980, the countdown [8367BC] - 1
    // unless 43F9C0.
    case 0x49d460u:
        if(n.call(0x43fa90u,{}))n.call(0x43f8c0u,{0x10u});
        if(n.call(0x43f980u,{}))n.call(0x43f990u,{0x1du});
        eax=n.call(0x43f9c0u,{});
        if(!(eax&0xffu))n.p16(0x8367bcu,std::uint16_t(n.u16(0x8367bcu)-1u));
        return true;
    // 49F790(work): the player car (event 8): 49A650 then 46BB20, else 470560.
    case 0x49f790u:{const std::uint32_t w=k.args[0];
        if(n.u32(w)==8u){n.call(0x49a650u,{w});eax=n.call(0x46bb20u,{w});}
        else eax=n.call(0x470560u,{w});
        return true;}
    // 49F800: 49A650(83DB70 + i*0xFD4, 680BF4[i]) for the four cars.
    case 0x49f800u:for(std::uint32_t i=0;i<4u;++i)eax=n.call(0x49a650u,{0x83db70u+i*0xfd4u,n.u32(0x680bf4u+i*4u)});return true;
    // 4A7B30: 4A7690(0) on the car given (ECX = it, EAX = 0).
    case 0x4a7b30u:eax=n.call(0x4a7690u,{0u},k.args[0],0u);return true;
    // 4A75F0: a car reset: the work block 82E7F0 (0x900 bytes) cleared, 4A5830, 4A69F0 filling
    // it from the car, 519300(car, block), 47F260(8, 0, 0, 83DB70); car +13 = 0, +68 = 44C2C0();
    // its counter 841F70[car[0]] post-incremented into 480220(car, 0, n); the position +14
    // copied to +D28; then 4F6E40, 46BA20, 46BBC0 and 4A2EE0 (its result) on the car.
    case 0x4a75f0u:{const std::uint32_t o=k.args[0];
        for(std::uint32_t i=0;i<0x900u;i+=4u)n.p32(0x82e7f0u+i,0);
        n.call(0x4a5830u,{},0u,0u);
        n.call(0x4a69f0u,{},o,0x82e7f0u);
        n.call(0x519300u,{o,0x82e7f0u});
        n.call(0x47f260u,{8u,0u,0u,0x83db70u});
        n.p8(o+0x13u,0);
        n.p32(o+0x68u,n.call(0x44c2c0u,{}));
        const std::uint32_t slot=0x841f70u+n.u32(o)*4u,cnt=n.u32(slot);
        n.p32(slot,cnt+1u);
        n.call(0x480220u,{o,0u,cnt});
        for(std::uint32_t i=0;i<12u;i+=4u)n.p32(o+0xd28u+i,n.u32(o+0x14u+i));
        n.call(0x4f6e40u,{o});n.call(0x46ba20u,{o});n.call(0x46bbc0u,{o});
        eax=n.call(0x4a2ee0u,{o});return true;}
    // 4A7B40: the same reset for the car of slot 440B80() - 8: 47F1E0(0), its block 83DB70 +
    // slot * 0xFD4 set up (49A650(block, [680C10])) and announced (47F260(8, 0, 0, block)), its
    // counter 841F90[slot] restarted from 0, then its 841B40[slot] pending steps run through
    // 4A7690(0) and cleared. EAX: the last count read.
    case 0x4a7b40u:{
        const std::uint32_t slot=n.call(0x440b80u,{})-8u;
        n.call(0x47f1e0u,{0u});
        const std::uint32_t blk=slot*0xfd4u+0x83db70u;
        n.call(0x49a650u,{blk,n.u32(0x680c10u)});
        n.call(0x47f260u,{8u,0u,0u,blk});
        const std::uint32_t o=k.args[0],slot90=slot*4u+0x841f90u;
        n.p32(slot90,0);
        for(std::uint32_t i=0;i<0x900u;i+=4u)n.p32(0x82e7f0u+i,0);
        n.call(0x4a5830u,{},0u,0u);
        n.call(0x4a69f0u,{},o,0x82e7f0u);
        n.call(0x519300u,{o,0x82e7f0u});
        n.p8(o+0x13u,0);
        n.p32(o+0x68u,n.call(0x44c2c0u,{}));
        const std::uint32_t cnt=n.u32(slot90);
        n.p32(slot90,cnt+1u);
        n.call(0x480220u,{o,0u,cnt});
        for(std::uint32_t i=0;i<12u;i+=4u)n.p32(o+0xd28u+i,n.u32(o+0x14u+i));
        n.call(0x4f6e40u,{o});n.call(0x46ba20u,{o});n.call(0x46bbc0u,{o});
        n.call(0x4a2ee0u,{o});
        const std::uint32_t pend=slot*4u+0x841b40u;
        eax=n.u32(pend);
        if(eax){
            for(std::uint32_t i=1u;i<=eax;++i){n.call(0x4a7690u,{0u},o,0u);eax=n.u32(pend);}
            n.p32(pend,0);}
        return true;}
    // 4A7DF0: a car step: type 8 goes to 4A7690(0) with EAX = its byte +10; else its counter
    // 841F90[+10] post-incremented into 480220(car, +10, n) (0: 4401D0(car[0])), the heading of
    // the vector +16C -> +14 (40EFA0, 449800, the angle * [6282C0] to 4493B0) stored at +160
    // and minus +2E at +162, then 4A2650(car), 40A060(car + F0), 4A2EE0(car) (its result).
    case 0x4a7df0u:{const std::uint32_t o=k.args[0];
        const std::uint32_t idx=n.u8(o+0x10u);
        if(n.u32(o)==8u){eax=n.call(0x4a7690u,{0u},o,idx);return true;}
        const std::uint32_t slot=idx*4u+0x841f90u,cnt=n.u32(slot);
        n.p32(slot,cnt+1u);
        if(!n.call(0x480220u,{o,std::uint32_t(n.u8(o+0x10u)),cnt}))n.call(0x4401d0u,{n.u32(o)});
        FrameGuardN fg(n,0x18u);const std::uint32_t L=fg.at;
        n.call(0x40efa0u,{L,o+0x16cu,o+0x14u});
        n.call(0x449800u,{L+0xcu,L});
        const std::uint16_t a=std::uint16_t(n.call(0x4493b0u,{fbits(n.f32(L+0x10u)*n.f32(0x6282c0u))}));
        n.p16(o+0x160u,a);n.p16(o+0x162u,std::uint16_t(a-n.u16(o+0x2eu)));
        n.call(0x4a2650u,{o});n.call(0x40a060u,{o+0xf0u});
        eax=n.call(0x4a2ee0u,{o});return true;}
    // 4AFE30: a screen object: the 48D650 base, vtable 5C5190, +8 = 0x44. EAX: it.
    case 0x4afe30u:n.call(0x48d650u,{},k.ecx);n.p32(k.ecx,0x5c5190u);n.p32(k.ecx+8u,0x44u);eax=k.ecx;return true;
    // 4AFE60: 48D600 on it, then 2.
    case 0x4afe60u:n.call(0x48d600u,{},k.ecx);eax=2u;return true;
    // 4AFE70: the window +960 and the menu +4D4 each told vtable +10, then 4409C0.
    case 0x4afe70u:{const std::uint32_t o=k.ecx;
        n.call(n.u32(n.u32(o+0x960u)+0x10u),{},o+0x960u);
        PcRaceCall f=k;f.ecx=o+0x4d4u;
        f.eax=n.call(n.u32(n.u32(o+0x4d4u)+0x10u),{},o+0x4d4u);
        eax=n.forward(0x4409c0u,f);return true;}
    // 4AFEE0: the scalar deleting destructor: 4AFE50, freed (5801A7) when bit 0 of the flag.
    case 0x4afee0u:n.call(0x4afe50u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4A7C50: a car step: type 8 goes to 4A7690(1); else, unless 49B2D0() (the race clock)
    // is past 60 (then flag 0x2000 of +C5C cleared and the gap +B68 = 0), flag 0x2000 set at
    // exactly 60, its counter 841F90[type - 8] post-incremented into 480220(car, type - 8, n)
    // (0: 4401D0(type)), 4A2650(car), 40A060(car + F0); then the gap +B68 eased by [5C3730]:
    // within 2 of the leader [799D18] (+260) down to [62813C], else up to [628064].
    case 0x4a7c50u:{const std::uint32_t o=k.args[0],t=n.u32(o),e=t-8u;
        if(t==8u){eax=n.call(0x4a7690u,{1u},o,0u);return true;}
        const std::uint32_t lead=n.u32(0x799d18u);
        if(std::int16_t(n.call(0x49b2d0u,{}))>0x3c){
            eax=n.u32(o+0xc5cu)&0xffffdfffu;n.p32(o+0xc5cu,eax);n.pf(o+0xb68u,0.f);return true;}
        if(std::uint16_t(n.call(0x49b2d0u,{}))==0x3cu)n.p32(o+0xc5cu,n.u32(o+0xc5cu)|0x2000u);
        const std::uint32_t slot=e*4u+0x841f90u,cnt=n.u32(slot);
        n.p32(slot,cnt+1u);
        if(!n.call(0x480220u,{o,e,cnt}))n.call(0x4401d0u,{n.u32(o)});
        n.call(0x4a2650u,{o});
        eax=n.call(0x40a060u,{o+0xf0u});
        const std::int32_t d=std::int32_t(n.u16(o+0x260u))-std::int32_t(n.u16(lead+0x260u));
        const float g=n.f32(o+0xb68u);
        if(d<=2){const float lo=n.f32(0x62813cu);n.pf(o+0xb68u,g>lo?g-n.f32(0x5c3730u):lo);}
        else{const float hi=n.f32(0x628064u);n.pf(o+0xb68u,hi>g?g+n.f32(0x5c3730u):hi);}
        return true;}
    // 4A8720: a car restarted: its slot 440B30(car) - 8 set up (49A650(block, [680C14 + slot*4]),
    // 47F260(type, slot, 0, block)) and its counter cleared; type 8 gets the full reset of
    // 4A7B40 and its pending steps through 4A7690(1), the others 4AD1F0 and their steps
    // through 4A7C50. EAX: the last count read.
    case 0x4a8720u:{const std::uint32_t o=k.args[0];
        const std::uint32_t ty=n.call(0x440b30u,{o}),slot=ty-8u;
        const std::uint32_t blk=slot*0xfd4u+0x83db70u;
        n.call(0x49a650u,{blk,n.u32(slot*4u+0x680c14u)});
        n.call(0x47f260u,{ty,slot,0u,blk});
        const std::uint32_t slot90=slot*4u+0x841f90u,pend=slot*4u+0x841b40u;
        n.p32(slot90,0);
        if(ty==8u){
            for(std::uint32_t i=0;i<0x900u;i+=4u)n.p32(0x82e7f0u+i,0);
            n.call(0x4a5830u,{},0u,0u);
            n.call(0x4a69f0u,{},o,0x82e7f0u);
            n.call(0x519300u,{o,0x82e7f0u});
            n.p8(o+0x13u,0);
            n.p32(o+0x68u,n.call(0x44c2c0u,{}));
            const std::uint32_t cnt=n.u32(slot90);
            n.p32(slot90,cnt+1u);
            n.call(0x480220u,{o,0u,cnt});
            for(std::uint32_t i=0;i<12u;i+=4u)n.p32(o+0xd28u+i,n.u32(o+0x14u+i));
            n.call(0x4f6e40u,{o});n.call(0x46ba20u,{o});n.call(0x46bbc0u,{o});
            n.call(0x4a2ee0u,{o});
            eax=n.u32(pend);
            if(eax){for(std::uint32_t i=1u;i<=eax;++i){n.call(0x4a7690u,{1u},o,0u);eax=n.u32(pend);}n.p32(pend,0);}
            return true;}
        n.call(0x4ad1f0u,{o});
        eax=n.u32(pend);
        if(eax){for(std::uint32_t i=1u;i<=eax;++i){n.call(0x4a7c50u,{o});eax=n.u32(pend);}n.p32(pend,0);}
        return true;}
    // 4A8870: a car placed on the grid: type 8 (440B30) gets the reset of 4A75F0 on its slot
    // +10 and its pending steps through 4A7690(0); the others 4704A0, then the next grid entry
    // 841AC0 + [841BC8]*16 (type, +4, slot +10, +11, +12; the index incremented), announced
    // (47F260(type, slot, 0, block)), +324 = 5, +328 = 0, 4F6E40 and its steps through 4A7DF0.
    case 0x4a8870u:{const std::uint32_t o=k.args[0];
        const std::uint32_t ty=n.call(0x440b30u,{o});
        auto pend=[&]{return std::uint32_t(n.u8(o+0x10u))*4u+0x841b40u;};
        auto cnt90=[&]{return std::uint32_t(n.u8(o+0x10u))*4u+0x841f90u;};
        if(ty==8u){
            for(std::uint32_t i=0;i<0x900u;i+=4u)n.p32(0x82e7f0u+i,0);
            n.call(0x4a5830u,{},0u,0u);
            n.call(0x4a69f0u,{},o,0x82e7f0u);
            n.call(0x519300u,{o,0x82e7f0u});
            const std::uint32_t idx=n.u8(o+0x10u);
            n.call(0x47f260u,{8u,idx,0u,idx*0xfd4u+0x83db70u});
            n.p32(cnt90(),0);n.p8(o+0x13u,0);
            n.p32(o+0x68u,n.call(0x44c2c0u,{}));
            const std::uint32_t s=cnt90(),cnt=n.u32(s);
            n.p32(s,cnt+1u);
            n.call(0x480220u,{o,std::uint32_t(n.u8(o+0x10u)),cnt});
            for(std::uint32_t i=0;i<12u;i+=4u)n.p32(o+0xd28u+i,n.u32(o+0x14u+i));
            n.call(0x4f6e40u,{o});n.call(0x46ba20u,{o});n.call(0x46bbc0u,{o});
            n.call(0x4a2ee0u,{o});
            eax=n.u32(pend());
            if(eax){for(std::uint32_t i=1u;;++i){
                    n.call(0x4a7690u,{0u},o,n.u8(o+0x10u));eax=n.u8(o+0x10u);
                    if(i+1u>n.u32(pend()))break;}
                n.p32(pend(),0);}
            return true;}
        n.call(0x4704a0u,{o});
        const std::uint8_t cl=n.u8(0x841bc8u);
        const std::uint32_t e=std::uint32_t(std::int32_t(std::int8_t(cl)))*16u;
        n.p32(o,n.u32(e+0x841ac0u));
        n.p32(o+4u,n.u32(e+0x841ac4u));
        n.p8(o+0x10u,n.u8(e+0x841accu));
        n.p8(o+0x11u,n.u8(e+0x841ac8u));
        n.p8(o+0x12u,n.u8(e+0x841acdu));
        const std::uint32_t idx=n.u8(o+0x10u);
        n.p8(0x841bc8u,std::uint8_t(cl+1u));
        n.call(0x47f260u,{ty,idx,0u,idx*0xfd4u+0x83db70u});
        n.p32(cnt90(),0);
        n.p32(o+0x324u,5u);n.p8(o+0x328u,0);
        n.call(0x4f6e40u,{o});
        eax=n.u32(pend());
        if(eax){for(std::uint32_t i=1u;i<=eax;++i){n.call(0x4a7df0u,{o});eax=n.u32(pend());}n.p32(pend(),0);}
        return true;}
    // 4B6E80: the result screen voice: at frame 0x708 (43F910) the rank voice 5C6B68[455C20()]
    // (ranks above 1) played (428320(id, 9, 2) -> 842854), at 0x12C it is stopped (4285A0);
    // then 43FA90 and, while 47F110() is 0, 43F900(0) (a tail jump).
    case 0x4b6e80u:{const std::uint32_t t=n.call(0x43f910u,{});
        if(t==0x708u){const std::uint32_t r=n.call(0x455c20u,{});
            if(r>1u)n.p32(0x842854u,n.call(0x428320u,{n.u32(r*4u+0x5c6b68u),9u,2u}));}
        else if(t==0x12cu)n.call(0x4285a0u,{n.u32(0x842854u)});
        n.call(0x43fa90u,{});
        eax=n.call(0x47f110u,{});
        if(!eax){PcRaceCall f=k;f.args[0]=0;f.eax=0;eax=n.forward(0x43f900u,f);}
        return true;}
    // 4B6FA0: the name entry cursor: pads 0x40 (left) / 0x80 (right) of 4536F0; the first
    // press only arms 842828; then the letter 842874 moves down / up through 0..0xE, its bank
    // 84286C flipping when it wraps; 842850 = 1 (changed).
    case 0x4b6fa0u:{
        const std::uint32_t l=n.call(0x4536f0u,{0x40u}),r=n.call(0x4536f0u,{0x80u});
        eax=r;
        if(!(l|r))return true;
        if(!n.u8(0x842828u)){n.p8(0x842828u,1u);return true;}
        if(l){const std::uint8_t v=std::uint8_t(n.u8(0x842874u)-1u);n.p8(0x842874u,v);
            if(std::int8_t(v)<0){const std::uint8_t b=n.u8(0x84286cu);n.p8(0x842874u,0xeu);n.p8(0x84286cu,b==0?1u:0u);}}
        if(r){const std::uint8_t v=std::uint8_t(n.u8(0x842874u)+1u);n.p8(0x842874u,v);
            eax=(eax&~0xffu)|v;
            if(std::int8_t(v)>0xe){const std::uint8_t b=n.u8(0x84286cu);eax=(eax&~0xffu)|b;
                n.p8(0x842874u,0);n.p8(0x84286cu,b==0?1u:0u);}}
        n.p8(0x842850u,1u);return true;}
    // 4B7030: the name entry letters drawn (429530(0x32000C, 0, 0, 2, sprite)): a blank, the
    // letter 842874 + 10, the bank 84286C + 25 and the two arrows of 5C6B7C[842851] (+1D, +1B);
    // before the first change the letter is 49EEE0() and the rest the defaults.
    case 0x4b7030u:{
        if(!n.u8(0x842828u)){eax=k.eax&~0xffu;return true;}
        std::uint32_t si,di,bx,bp;
        if(n.u8(0x842850u)){
            const std::uint32_t a=std::uint32_t(std::int32_t(std::int8_t(n.u8(0x842851u))))*2u;
            si=std::uint32_t(std::int32_t(std::int8_t(n.u8(0x842874u))))+10u;
            di=std::uint32_t(std::int32_t(std::int8_t(n.u8(0x84286cu))))+0x19u;
            bx=std::uint32_t(std::int32_t(std::int8_t(n.u8(a+0x5c6b7du))))+0x1bu;
            bp=std::uint32_t(std::int32_t(std::int8_t(n.u8(a+0x5c6b7cu))))+0x1du;}
        else{si=(n.call(0x49eee0u,{})&0xffu)+10u;di=0x19u;bx=0x1cu;bp=0x1eu;}
        for(std::uint32_t s:{0u,si,di,bx,bp})eax=n.call(0x429530u,{0x32000cu,0u,0u,2u,s});
        return true;}
    // 4B7180: the fading banner: while 842838 > [619A34] a sprite (42A070) of kind 0x3000A,
    // alpha 842838 * [5A91B8] over the colour 84283C, at ([628148], [628134]), drawn by
    // 42CFE0(sprite, 2.0).
    case 0x4b7180u:{
        if(!(n.f32(0x842838u)>n.f32(0x619a34u))){eax=k.eax;return true;}
        FrameGuardN fg(n,0x48u);const std::uint32_t L=fg.at;
        n.call(0x42a070u,{L});
        const std::uint32_t a=ftol(X87(n.f32(0x842838u))*X87(n.f32(0x5a91b8u)));
        n.p32(L,0x3000au);
        n.pf(L+0x14u,n.f32(0x628148u));
        n.p32(L+0x2cu,(a<<24)|(n.u32(0x84283cu)&0xffffffu));
        n.pf(L+0x18u,n.f32(0x628134u));
        eax=n.call(0x42cfe0u,{L,0x40000000u});return true;}
    // 4B7360: the sound 687778 stopped (4285A0) and forgotten.
    case 0x4b7360u:eax=n.call(0x4285a0u,{n.u32(0x687778u)});n.p32(0x687778u,0xffffffffu);return true;
    // 4B7660: the attract loop sounds: 428600, the 842860 / 842830 / 842820 state reset, both
    // sounds 687774 / 687778 stopped, then 687774 = 428320(0x330001, 1, 0) and 687778 =
    // 428320(0x330000, 1, 0) (842888 = 1), unless that one is already playing.
    case 0x4b7660u:{
        n.call(0x428600u,{});n.call(0x49a650u,{});n.call(0x49a650u,{1u});
        const std::uint32_t a=n.u32(0x687774u);
        n.p32(0x842860u,0);n.p32(0x842830u,1u);n.p32(0x842820u,0);
        n.call(0x4285a0u,{a});
        const std::uint32_t b=n.u32(0x687778u);
        n.p32(0x687774u,0xffffffffu);
        n.call(0x4285a0u,{b});
        eax=n.u32(0x687774u);
        n.p32(0x687778u,0xffffffffu);
        if(std::int32_t(eax)<0){
            n.p32(0x687774u,n.call(0x428320u,{0x330001u,1u,0u}));
            eax=n.u32(0x687778u);
            if(std::int32_t(eax)>=0){
                if(n.u32(0x842888u)==1u)return true;
                n.call(0x4285a0u,{eax});n.p32(0x687778u,0xffffffffu);}}
        eax=n.call(0x428320u,{0x330000u,1u,0u});
        n.p32(0x687778u,eax);n.p32(0x842888u,1u);return true;}
    // 4B8840: the ending sequence: the sounds 84288C = 428460(0x2E0046, 2, 0, 0, 0) and
    // 8428B0 = 428460(0x2E0055, 3, 1, 0, 10), its state 842894..8428B4 cleared (842898 = -1),
    // then 4B7630 (a tail jump).
    case 0x4b8840u:{
        const std::uint32_t a=n.call(0x428460u,{0x2e0046u,2u,0u,0u,0u});
        n.p32(0x84288cu,a);
        PcRaceCall f=k;f.eax=n.call(0x428460u,{0x2e0055u,3u,1u,0u,0xau});
        for(std::uint32_t p:{0x8428b4u,0x8428a0u,0x8428a4u,0x8428a8u,0x8428acu,0x842894u})n.p32(p,0);
        n.p32(0x8428b0u,f.eax);n.p32(0x842898u,0xffffffffu);
        eax=n.forward(0x4b7630u,f);return true;}
    // 4B88B0: both ending sounds stopped (4285A0; the second as a tail jump).
    case 0x4b88b0u:{
        PcRaceCall f=k;f.eax=n.call(0x4285a0u,{n.u32(0x84288cu)});
        f.ecx=n.u32(0x8428b0u);f.args[0]=f.ecx;
        eax=n.forward(0x4285a0u,f);return true;}
    // 4BC9C0: 84477C = 0, 4BC390, 844730 = 0.
    case 0x4bc9c0u:n.p32(0x84477cu,0);eax=n.call(0x4bc390u,{});n.p32(0x844730u,0);return true;
    // 4BEA70: for the five cars 799D54 (stride 0x3C) whose 79FB51 mode is 2 and that 4BA0E0
    // accepts: 4BBC70(arg, min(car +10, 3)) with the car in EDI (4BEA80 mov edi,[ebx]; 4BBC70
    // reads its tracked car from EDI at 4BBC88, race_hud_navi marker_4bbc70).
    case 0x4bea70u:{eax=k.eax;
        for(std::uint32_t i=0;i<5u;++i){
            const std::uint32_t car=n.u32(0x799d54u+i*0x3cu);
            std::uint32_t lvl=n.u8(car+0x10u);if(lvl>=3u)lvl=3u;
            const std::uint8_t mode=n.u8(0x79fb51u+i)&3u;
            eax=(eax&~0xffu)|mode;
            if(mode!=2u)continue;
            eax=n.call(0x4ba0e0u,{car});
            if(eax){N::Regs r{};r.edi=car;eax=n.callr(0x4bbc70u,r,{k.args[0],lvl});}}
        return true;}
    // 4BEAD0: the leader [799D18] through 4B99E0, 4BC7D0 (EAX = it) and 4BEA70; 844730
    // incremented (EAX).
    case 0x4bead0u:{const std::uint32_t o=n.u32(0x799d18u);
        n.call(0x4b99e0u,{o});n.call(0x4bc7d0u,{},0u,o);n.call(0x4bea70u,{o});
        eax=n.u32(0x844730u)+1u;n.p32(0x844730u,eax);return true;}
    // 4C53C0: the destructor: vtable 5C9518, 4C5350, the list +34 (4690A0), the 48F4D0 base.
    case 0x4c53c0u:n.p32(k.ecx,0x5c9518u);n.call(0x4c5350u,{},k.ecx);eax=n.call(0x4690a0u,{},k.ecx+0x34u);n.p32(k.ecx,0x5c18c8u);return true;   // 48F4D0 inline (EAX kept)
    // 4C5530: the model +34 released (51BC30), +14C = 0.
    case 0x4c5530u:eax=n.call(0x51bc30u,{},k.ecx+0x34u);n.p8(k.ecx+0x14cu,0);return true;
    // 4C55B0 / 4C59E0 / 4C5F50: destructors: their vtable, the model +34 released (51BC30;
    // 4C55B0 also clears +14C), the list +38 (465250), the 48F4D0 base.
    case 0x4c55b0u:case 0x4c59e0u:case 0x4c5f50u:{const std::uint32_t o=k.ecx;
        n.p32(o,k.pc==0x4c55b0u?0x5c95ccu:k.pc==0x4c59e0u?0x5c966cu:0x5c9744u);
        n.call(0x51bc30u,{},o+0x34u);
        if(k.pc==0x4c55b0u)n.p8(o+0x14cu,0);
        eax=n.call(0x465250u,{},o+0x38u);
        n.p32(o,0x5c18c8u);return true;}   // 48F4D0 inline (EAX kept)
    // 4C6F90: 4ED3E0 on +34, then the object +70 told vtable +C (a tail jump).
    case 0x4c6f90u:{const std::uint32_t o=k.ecx;n.call(0x4ed3e0u,{},o+0x34u);
        PcRaceCall f=k;f.ecx=o+0x70u;f.eax=n.u32(o+0x70u);eax=n.forward(n.u32(f.eax+0xcu),f);return true;}
    // 4C6FB0: 4EDA60 on +34, the object +70 told vtable +10, 68DC70 = 500.
    case 0x4c6fb0u:{const std::uint32_t o=k.ecx;n.call(0x4eda60u,{},o+0x34u);
        eax=n.call(n.u32(n.u32(o+0x70u)+0x10u),{},o+0x70u);n.p32(0x68dc70u,0x1f4u);return true;}
    // 4CC330: each of the +27F90 entries of the list +33C added (51E140(1, i, 0, 0, 0, 0, 1, i,
    // 0, 1, 1, count)), then the list closed (51F280(0, 0, 1)).
    case 0x4cc330u:{const std::uint32_t o=k.ecx;
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(n.u32(o+0x27f90u));++i)
            n.call(0x51e140u,{1u,i,0u,0u,0u,0u,1u,i,0u,1u,1u,n.u32(o+0x27f90u)},o+0x33cu);
        eax=n.call(0x51f280u,{0u,0u,1u},o+0x33cu);return true;}
    // 4C5420: the scalar deleting destructor: 4C53C0, freed (5801A7) when bit 0 of the flag.
    case 0x4c5420u:n.call(0x4c53c0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4C5890: the scalar deleting destructor: 4C55B0, freed (5801A7) when bit 0 of the flag.
    case 0x4c5890u:n.call(0x4c55b0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4C5BB0: the scalar deleting destructor: 4C59E0, freed (5801A7) when bit 0 of the flag.
    case 0x4c5bb0u:n.call(0x4c59e0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4C5DA0: the scalar deleting destructor: 4C5D30, freed (5801A7) when bit 0 of the flag.
    case 0x4c5da0u:n.call(0x4c5d30u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4C5FC0: the scalar deleting destructor: 4C5F50, freed (5801A7) when bit 0 of the flag.
    case 0x4c5fc0u:n.call(0x4c5f50u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4C62E0: the scalar deleting destructor: 4C6120, freed (5801A7) when bit 0 of the flag.
    case 0x4c62e0u:n.call(0x4c6120u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4C8FF0: the scalar deleting destructor: 4C8E90, freed (5801A7) when bit 0 of the flag.
    case 0x4c8ff0u:n.call(0x4c8e90u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4CA2E0: the scalar deleting destructor: 4C9B40, freed (5801A7) when bit 0 of the flag.
    case 0x4ca2e0u:n.call(0x4c9b40u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4C8E90: the destructor: vtable 5C9A70, 84B0EA = 0, its parts released (48C450 +34,
    // 465250 +1530, 51BC30 +C8, the optional +15D4 when +15D0), 4C5110, then the members
    // +15D4, +1530, +1490 (465250), +1E0 (48C520), +CC (465250), 49A650 on +34; 48F4D0 inline.
    case 0x4c8e90u:{const std::uint32_t o=k.ecx;
        n.p32(o,0x5c9a70u);n.p8(0x84b0eau,0);
        n.call(0x48c450u,{},o+0x34u);n.call(0x465250u,{},o+0x1530u);n.call(0x51bc30u,{},o+0xc8u);
        if(n.u8(o+0x15d0u))n.call(0x465250u,{},o+0x15d4u);
        n.p8(o+0x15d0u,0);
        n.call(0x4c5110u,{});
        n.call(0x465250u,{},o+0x15d4u);n.call(0x465250u,{},o+0x1530u);n.call(0x465250u,{},o+0x1490u);
        n.call(0x48c520u,{},o+0x1e0u);
        n.call(0x465250u,{},o+0xccu);
        eax=n.call(0x49a650u,{},o+0x34u);
        n.p32(o,0x5c18c8u);return true;}
    // 4C9B40: the destructor: vtable 5C9F3C, the model +35C (51BC30), its lists +3C, the
    // optional +21C (when +224 is not -1), +360, +2BC, +21C, +17C, +DC, +3C (465250).
    case 0x4c9b40u:{const std::uint32_t o=k.ecx;
        n.p32(o,0x5c9f3cu);
        n.call(0x51bc30u,{},o+0x35cu);n.call(0x465250u,{},o+0x3cu);
        if(n.u32(o+0x224u)!=0xffffffffu)n.call(0x465250u,{},o+0x21cu);
        for(std::uint32_t m:{0x360u,0x2bcu,0x21cu,0x17cu,0xdcu,0x3cu})eax=n.call(0x465250u,{},o+m);
        n.p32(o,0x5c18c8u);return true;}
    // 4CE340: the list +298 filled with 6 entries (15 when +EC is set; 51E140(+EC ? 2 : 1, i,
    // 0, 0, 0, 0, 1, i, 0, 1, 1, count)), then closed (51F280(0, 0, 1)).
    case 0x4ce340u:{const std::uint32_t o=k.ecx,a=n.u32(o+0xecu),cnt=a?15u:6u,kind=a?2u:1u;
        for(std::uint32_t i=0;i<cnt;++i)n.call(0x51e140u,{kind,i,0u,0u,0u,0u,1u,i,0u,1u,1u,cnt},o+0x298u);
        eax=n.call(0x51f280u,{0u,0u,1u},o+0x298u);return true;}
    // 4D1C80: its parts released: the model +38 (51BC30), the lists +330, +3D0, +470, +150,
    // +290, +1F0 (465250), +51C (51C600); +512 = 0.
    case 0x4d1c80u:{const std::uint32_t o=k.ecx;
        n.call(0x51bc30u,{},o+0x38u);
        for(std::uint32_t m:{0x330u,0x3d0u,0x470u,0x150u,0x290u,0x1f0u})n.call(0x465250u,{},o+m);
        eax=n.call(0x51c600u,{},o+0x51cu);n.p8(o+0x512u,0);return true;}
    // 4D1CF0(i): the list +1F0 rebuilt with the sprite 5CAD60[i] (465860(its three words,
    // 0xF, 0, 25.0, -338.0, 1, 1, 1, 0)) and closed (465970).
    case 0x4d1cf0u:{const std::uint32_t s=k.ecx+0x1f0u,a=k.args[0]*12u;
        n.call(0x465250u,{},s);
        n.call(0x465860u,{n.u32(a+0x5cad60u),n.u32(a+0x5cad64u),n.u32(a+0x5cad68u),0xfu,0u,0x41c80000u,0xc3a90000u,0x3f800000u,0x3f800000u,0x3f800000u,0u},s);
        eax=n.call(0x465970u,{},s);return true;}
    // 4D2800: the scalar deleting destructor: 4D2010, freed (5801A7) when bit 0 of the flag.
    case 0x4d2800u:n.call(0x4d2010u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4D7240: the scalar deleting destructor: 4D5C10, freed (5801A7) when bit 0 of the flag.
    case 0x4d7240u:n.call(0x4d5c10u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4DD480: the scalar deleting destructor: 4DD1E0, freed (5801A7) when bit 0 of the flag.
    case 0x4dd480u:n.call(0x4dd1e0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4DDED0: the scalar deleting destructor: 4DD6C0, freed (5801A7) when bit 0 of the flag.
    case 0x4dded0u:n.call(0x4dd6c0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4DE9B0: the scalar deleting destructor: 4DE750, freed (5801A7) when bit 0 of the flag.
    case 0x4de9b0u:n.call(0x4de750u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4DEBC0: the scalar deleting destructor: 4DEA40, freed (5801A7) when bit 0 of the flag.
    case 0x4debc0u:n.call(0x4dea40u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4DF8C0: the scalar deleting destructor: 4DF450, freed (5801A7) when bit 0 of the flag.
    case 0x4df8c0u:n.call(0x4df450u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4E0050: the scalar deleting destructor: 4DFBA0, freed (5801A7) when bit 0 of the flag.
    case 0x4e0050u:n.call(0x4dfba0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4E0950: the scalar deleting destructor: 4E0720, freed (5801A7) when bit 0 of the flag.
    case 0x4e0950u:n.call(0x4e0720u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4E2950: the scalar deleting destructor: 4E2000, freed (5801A7) when bit 0 of the flag.
    case 0x4e2950u:n.call(0x4e2000u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4E3BA0: the scalar deleting destructor: 4E33A0, freed (5801A7) when bit 0 of the flag.
    case 0x4e3ba0u:n.call(0x4e33a0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4E4D40: the scalar deleting destructor: 4E4430, freed (5801A7) when bit 0 of the flag.
    case 0x4e4d40u:n.call(0x4e4430u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4E5700: the scalar deleting destructor: 4E5640, freed (5801A7) when bit 0 of the flag.
    case 0x4e5700u:n.call(0x4e5640u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4E5AF0: the scalar deleting destructor: 4E5790, freed (5801A7) when bit 0 of the flag.
    case 0x4e5af0u:n.call(0x4e5790u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4E5E20: the scalar deleting destructor: 4E5BD0, freed (5801A7) when bit 0 of the flag.
    case 0x4e5e20u:n.call(0x4e5bd0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4E6200: the scalar deleting destructor: 4E6160, freed (5801A7) when bit 0 of the flag.
    case 0x4e6200u:n.call(0x4e6160u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4E6810: the scalar deleting destructor: 4E62F0, freed (5801A7) when bit 0 of the flag.
    case 0x4e6810u:n.call(0x4e62f0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4E7A60: the scalar deleting destructor: 4E7680, freed (5801A7) when bit 0 of the flag.
    case 0x4e7a60u:n.call(0x4e7680u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4E7D30: the scalar deleting destructor: 4E7B00, freed (5801A7) when bit 0 of the flag.
    case 0x4e7d30u:n.call(0x4e7b00u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4E8F60: the scalar deleting destructor: 4E8A80, freed (5801A7) when bit 0 of the flag.
    case 0x4e8f60u:n.call(0x4e8a80u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4E9DC0: the scalar deleting destructor: 4E9C60, freed (5801A7) when bit 0 of the flag.
    case 0x4e9dc0u:n.call(0x4e9c60u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4EB0E0: the scalar deleting destructor: 4EAF70, freed (5801A7) when bit 0 of the flag.
    case 0x4eb0e0u:n.call(0x4eaf70u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4EB2C0: the scalar deleting destructor: 4EB160, freed (5801A7) when bit 0 of the flag.
    case 0x4eb2c0u:n.call(0x4eb160u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4EB3F0: the scalar deleting destructor: 4EB300, freed (5801A7) when bit 0 of the flag.
    case 0x4eb3f0u:n.call(0x4eb300u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4EB710: the scalar deleting destructor: 4EB5D0, freed (5801A7) when bit 0 of the flag.
    case 0x4eb710u:n.call(0x4eb5d0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4EB9C0: the scalar deleting destructor: 4EB8F0, freed (5801A7) when bit 0 of the flag.
    case 0x4eb9c0u:n.call(0x4eb8f0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4EBB50: the scalar deleting destructor: 4EBA00, freed (5801A7) when bit 0 of the flag.
    case 0x4ebb50u:n.call(0x4eba00u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4EBE40: the scalar deleting destructor: 4EBD30, freed (5801A7) when bit 0 of the flag.
    case 0x4ebe40u:n.call(0x4ebd30u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4231B0(_, n, size): the allocator import [753D2C](n * size).
    case 0x4231b0u:eax=n.call(n.u32(0x753d2cu),{k.args[1]*k.args[2]});return true;
    // 4231D0(_, p): the free import [753D30](p).
    case 0x4231d0u:eax=n.call(n.u32(0x753d30u),{k.args[1]});return true;
    // 4DB400: 51EDC0 on +44, then the object +27144 told vtable +C (a tail jump).
    case 0x4db400u:{const std::uint32_t o=k.ecx;n.call(0x51edc0u,{},o+0x44u);
        PcRaceCall f=k;f.ecx=o+0x27144u;f.eax=n.u32(f.ecx);eax=n.forward(n.u32(f.eax+0xcu),f);return true;}
    // 4DEB40: the lists +34 and +D4 cleared (465250; the second a tail jump).
    case 0x4deb40u:{PcRaceCall f=k;f.eax=n.call(0x465250u,{},k.ecx+0x34u);f.ecx=k.ecx+0xd4u;eax=n.forward(0x465250u,f);return true;}
    // 4DF6A0: 4EDA60 on +34, +2710 = 1, then 441130 on the 4035F0 object (a tail jump).
    case 0x4df6a0u:{n.call(0x4eda60u,{},k.ecx+0x34u);n.p8(k.ecx+0x2710u,1u);
        PcRaceCall f=k;f.eax=f.ecx=n.call(0x4035f0u,{});eax=n.forward(0x441130u,f);return true;}
    // 4DFCF0: 4EDA60 on +38, +1B63 = 1.
    case 0x4dfcf0u:eax=n.call(0x4eda60u,{},k.ecx+0x38u);n.p8(k.ecx+0x1b63u,1u);return true;
    // 4E5AD0: 48E440 on +12EC, then the object +34 told vtable +10 (a tail jump).
    case 0x4e5ad0u:{const std::uint32_t o=k.ecx;n.call(0x48e440u,{},o+0x12ecu);
        PcRaceCall f=k;f.ecx=o+0x34u;f.eax=n.u32(f.ecx);eax=n.forward(n.u32(f.eax+0x10u),f);return true;}
    // 4E5D50: the object +34 told vtable +C, then 48CBB0 on it (a tail jump).
    case 0x4e5d50u:{const std::uint32_t s=k.ecx+0x34u;
        PcRaceCall f=k;f.eax=n.call(n.u32(n.u32(s)+0xcu),{},s);f.ecx=s;eax=n.forward(0x48cbb0u,f);return true;}
    // 4E7970: 4C5110 (a tail jump) when 4C50C0() is true.
    case 0x4e7970u:{PcRaceCall f=k;f.eax=n.call(0x4c50c0u,{});
        eax=(f.eax&0xffu)?n.forward(0x4c5110u,f):f.eax;return true;}
    // 4EB270: 48D600, then 2 unless the vtable +14(1) answers true (0).
    case 0x4eb270u:{const std::uint32_t o=k.ecx;n.call(0x48d600u,{},o);
        eax=n.call(n.u32(n.u32(o)+0x14u),{1u},o)?0u:2u;return true;}
    // 4EB2E0 / 4EB5B0 / 4EB8D0 / 4EB9E0 / 4EBD10: screen objects: the 48D650 base, their
    // vtable and id (+8). EAX: it.
    case 0x4eb2e0u:case 0x4eb5b0u:case 0x4eb8d0u:case 0x4eb9e0u:case 0x4ebd10u:{const std::uint32_t o=k.ecx;
        n.call(0x48d650u,{},o);
        const std::uint32_t i=k.pc==0x4eb2e0u?0u:k.pc==0x4eb5b0u?1u:k.pc==0x4eb8d0u?2u:k.pc==0x4eb9e0u?3u:4u;
        static const std::uint32_t vt[5]{0x5cec54u,0x5cec78u,0x5cec98u,0x5cecb8u,0x5cecd8u};
        n.p32(o,vt[i]);n.p32(o+8u,0x46u+i);eax=o;return true;}
    // 4ECF90: 48F930 on the menu 659930, 4ECD30 on it; AL = 1.
    case 0x4ecf90u:n.call(0x48f930u,{},0x659930u);eax=(n.call(0x4ecd30u,{},k.ecx)&~0xffu)|1u;return true;
    // 514C10(p): 514AC0(p) on the record 8577D8 + p[0] * 0x60.
    case 0x514c10u:{const std::uint32_t a=k.args[0];eax=n.call(0x514ac0u,{a},n.u32(a)*0x60u+0x8577d8u);return true;}
    // 51BFB0: 445EE0, then 445EF0 (a tail jump) when +24 is set.
    case 0x51bfb0u:{const std::uint32_t o=k.ecx;PcRaceCall f=k;
        f.eax=(n.call(0x445ee0u,{},o)&~0xffu)|n.u8(o+0x24u);f.ecx=o;
        eax=(f.eax&0xffu)?n.forward(0x445ef0u,f):f.eax;return true;}
    // 402300: the font holder reset: vtable 624AD8; with a device (8606E8) and a font +C, the
    // font released (its vtable +8) once [624AE4](0) agrees; +4 = 0.
    case 0x402300u:{const std::uint32_t o=k.ecx;n.p32(o,0x624ad8u);
        eax=n.u32(0x8606e8u);
        if(eax&&n.u32(o+0xcu)){
            eax=n.call(n.u32(0x624ae4u),{0u});
            if(eax&0xffu){const std::uint32_t f=n.u32(o+0xcu);eax=n.call(n.u32(n.u32(f)+8u),{f});n.p32(o+0xcu,0);}}
        n.p8(o+4u,0);return true;}
    // 4035C0(array, stride, count, method): the method called on each of the count elements
    // (an array constructor / destructor iterator). EAX: count - 1 when none.
    case 0x4035c0u:{const std::uint32_t cnt=k.args[2];eax=cnt-1u;
        if(std::int32_t(eax)<0)return true;
        std::uint32_t p=k.args[0];
        for(std::uint32_t i=cnt;i;--i){eax=n.call(k.args[3],{},p);p+=k.args[1];}
        return true;}
    // 40E3B0: the shutdown of the sound objects: 95B24C deleted (its vtable +0(1)), the twelve
    // channels closed (42F290(i)), the device 89BD54 released (vtable +8).
    case 0x40e3b0u:{const std::uint32_t c=n.u32(0x95b24cu);
        if(c)n.call(n.u32(n.u32(c)),{1u},c);
        n.p32(0x95b24cu,0);
        for(std::uint32_t i=0;i<12u;++i)n.call(0x42f290u,{i});
        eax=n.u32(0x89bd54u);
        if(eax){eax=n.call(n.u32(n.u32(eax)+8u),{eax});n.p32(0x89bd54u,0);}
        return true;}
    // 423F40(dst, size, n, stream): the stream's read callback (+2C +8)(dst, size * n, state);
    // a positive count advances the state's position +8 and +4 (the high mark +10 follows).
    case 0x423f40u:{eax=0;if(!k.args[3])return true;
        const std::uint32_t s=n.u32(k.args[3]),f=n.u32(n.u32(s+0x2cu)+8u);
        if(!f)return true;
        eax=n.call(f,{k.args[0],k.args[1]*k.args[2],s});
        if(std::int32_t(eax)>0){
            n.p32(s+8u,n.u32(s+8u)+eax);
            const std::uint32_t pos=n.u32(s+4u)+eax;n.p32(s+4u,pos);
            if(pos>n.u32(s+0x10u))n.p32(s+0x10u,pos);}
        return true;}
    // 424090: the file thread: whenever a name is queued (95B008) it is opened
    // (CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0x60000000, 0) ->
    // 752FDC), 95B004 cleared, then Sleep([955AD8]); forever.
    case 0x424090u:{const std::uint32_t cf=n.u32(0x5960d4u),sl=n.u32(0x596120u);
        for(;;){
            if(n.u8(0x95b008u))n.p32(0x752fdcu,n.call(cf,{0x95b008u,0x80000000u,1u,0u,3u,0x60000000u,0u}));
            const std::uint32_t ms=n.u32(0x955ad8u);
            n.p8(0x95b004u,0);
            n.call(sl,{ms});}}
    // 4DB420: the model +26EE8 released (51BC30), +3D = 0, the lists +270A0 and +27000 cleared
    // (465250; the second a tail jump).
    case 0x4db420u:{const std::uint32_t o=k.ecx;n.call(0x51bc30u,{},o+0x26ee8u);n.p8(o+0x3du,0);
        PcRaceCall f=k;f.eax=n.call(0x465250u,{},o+0x270a0u);f.ecx=o+0x27000u;eax=n.forward(0x465250u,f);return true;}
    // 4DDA40 / 4DDA90 / 4DDAE0(i): a digit list (+2CC / +36C / +40C) rebuilt with the sprite
    // 440072 / 440074 / 440071 frame i + 1 (465860(id, i+1, i+1, 4, 0, 0, 0, 1, 1, 1, 0)),
    // closed (465970), then 4249F0(1).
    case 0x4dda40u:case 0x4dda90u:case 0x4ddae0u:{
        const std::uint32_t off=k.pc==0x4dda40u?0x2ccu:k.pc==0x4dda90u?0x36cu:0x40cu;
        const std::uint32_t id=k.pc==0x4dda40u?0x440072u:k.pc==0x4dda90u?0x440074u:0x440071u;
        const std::uint32_t s=k.ecx+off,a=k.args[0]+1u;
        n.call(0x465250u,{},s);
        n.call(0x465860u,{id,a,a,4u,0u,0u,0u,0x3f800000u,0x3f800000u,0x3f800000u,0u},s);
        n.call(0x465970u,{},s);
        eax=n.call(0x4249f0u,{1u});return true;}
    // 4DFA60: unless +2710, 4ED3E0 on +34 and the object +74 told vtable +8 and +C; then, when
    // +2718, 4ED3E0 on +1324 and its object +1360 told vtable +C (a tail jump).
    case 0x4dfa60u:{const std::uint32_t o=k.ecx;
        if(n.u8(o+0x2710u)){eax=(k.eax&~0xffu)|n.u8(o+0x2710u);return true;}
        n.call(0x4ed3e0u,{},o+0x34u);
        const std::uint32_t e=o+0x74u;
        n.call(n.u32(n.u32(e)+8u),{},e);
        eax=n.call(n.u32(n.u32(e)+0xcu),{},e);
        eax=(eax&~0xffu)|n.u8(o+0x2718u);
        if(!(eax&0xffu))return true;
        const std::uint32_t s=o+0x1324u;
        n.call(0x4ed3e0u,{},s);
        PcRaceCall f=k;f.ecx=s+0x3cu;f.eax=n.u32(f.ecx);eax=n.forward(n.u32(f.eax+0xcu),f);return true;}
    // 4DFAB0: +2718 = 0, 4EDA60 on +34 and +1324, their objects +74 / +1360 told vtable +10
    // (the second a tail jump).
    case 0x4dfab0u:{const std::uint32_t o=k.ecx;n.p8(o+0x2718u,0);
        n.call(0x4eda60u,{},o+0x34u);
        n.call(n.u32(n.u32(o+0x74u)+0x10u),{},o+0x74u);
        const std::uint32_t s=o+0x1324u;
        PcRaceCall f=k;f.eax=n.call(0x4eda60u,{},s);f.ecx=s+0x3cu;
        eax=n.forward(n.u32(n.u32(f.ecx)+0x10u),f);return true;}
    // 4DFDE0 / 4DFE10: the name field +1B48 (16 bytes + 0) / the code field +1B58 (8 bytes + 0)
    // cleared and given to its edit box +1A30 / +1ABC (4EDCF0).
    case 0x4dfde0u:{const std::uint32_t p=k.ecx+0x1b48u;
        for(std::uint32_t i=0;i<16u;i+=4u)n.p32(p+i,0);n.p8(p+0x10u,0);
        eax=n.call(0x4edcf0u,{p},k.ecx+0x1a30u);return true;}
    case 0x4dfe10u:{const std::uint32_t p=k.ecx+0x1b58u;
        n.p32(p,0);n.p32(p+4u,0);n.p8(p+8u,0);
        eax=n.call(0x4edcf0u,{p},k.ecx+0x1abcu);return true;}
    // 4DFE40 / 4DFE80: the field +1B48 / +1B58 checked: 1 when shorter than 6 / 4 characters,
    // 2 when it holds a space (581090(field, ' ')), else 0.
    case 0x4dfe40u:case 0x4dfe80u:{const std::uint32_t p=k.ecx+(k.pc==0x4dfe40u?0x1b48u:0x1b58u);
        std::uint32_t len=0;while(n.u8(p+len))++len;
        if(len<(k.pc==0x4dfe40u?6u:4u)){eax=1u;return true;}
        eax=n.call(0x581090u,{p,0x20u})?2u:0u;return true;}
    // 4E0070: unless +1B63, 4DFD10, 4ED3E0 on +38, then the object +780 told vtable +C (a tail
    // jump).
    case 0x4e0070u:{const std::uint32_t o=k.ecx;
        if(n.u8(o+0x1b63u)){eax=(k.eax&~0xffu)|n.u8(o+0x1b63u);return true;}
        n.call(0x4dfd10u,{},o);n.call(0x4ed3e0u,{},o+0x38u);
        PcRaceCall f=k;f.ecx=o+0x780u;f.eax=n.u32(f.ecx);eax=n.forward(n.u32(f.eax+0xcu),f);return true;}
    // 4E0920: 4EDA60 on +34, the object +18C told vtable +10, 4EDC80 on +70 and +FC (the second
    // a tail jump).
    case 0x4e0920u:{const std::uint32_t o=k.ecx;
        n.call(0x4eda60u,{},o+0x34u);
        n.call(n.u32(n.u32(o+0x18cu)+0x10u),{},o+0x18cu);
        PcRaceCall f=k;f.eax=n.call(0x4edc80u,{},o+0x70u);f.ecx=o+0xfcu;eax=n.forward(0x4edc80u,f);return true;}
    // 4E3760: 4EDA60 on +4444, the fade +3194 started (48CB00([699308], [699320], 0.15)),
    // +4480 = 1.
    case 0x4e3760u:{const std::uint32_t o=k.ecx;n.call(0x4eda60u,{},o+0x4444u);
        eax=n.call(0x48cb00u,{n.u32(0x699308u),n.u32(0x699320u),0x3e19999au},o+0x3194u);
        n.p8(o+0x4480u,1u);return true;}
    // 4E4100 / 4E52E0: the three flags +1DC0 (stride 0x9E4) cleared, 441130 on the 4035F0
    // object, the fade +130 started (48CB00([699308], [699310], 0.15) / ([699ABC],
    // [699AC4], 0.15)), +318C = 1.
    case 0x4e4100u:case 0x4e52e0u:{const std::uint32_t o=k.ecx;
        for(std::uint32_t i=0;i<3u;++i)n.p8(o+0x1dc0u+i*0x9e4u,0);
        n.call(0x441130u,{},n.call(0x4035f0u,{}));
        const bool a=k.pc==0x4e4100u;
        eax=n.call(0x48cb00u,{n.u32(a?0x699308u:0x699abcu),n.u32(a?0x699310u:0x699ac4u),0x3e19999au},o+0x130u);
        n.p8(o+0x318cu,1u);return true;}
    // 4E4700: the objects +130 and +3194 told vtable +10, then 441130 on the 4035F0 object (a
    // tail jump).
    case 0x4e4700u:{const std::uint32_t o=k.ecx;
        n.call(n.u32(n.u32(o+0x130u)+0x10u),{},o+0x130u);
        n.call(n.u32(n.u32(o+0x3194u)+0x10u),{},o+0x3194u);
        PcRaceCall f=k;f.eax=f.ecx=n.call(0x4035f0u,{});eax=n.forward(0x441130u,f);return true;}
    // 4E4730: the object +3194 told vtable +10, 441130 on the 4035F0 object, +4444 = 1, then
    // 4EDA60 on +4454 (a tail jump).
    case 0x4e4730u:{const std::uint32_t o=k.ecx;
        n.call(n.u32(n.u32(o+0x3194u)+0x10u),{},o+0x3194u);
        PcRaceCall f=k;f.eax=n.call(0x441130u,{},n.call(0x4035f0u,{}));
        n.p8(o+0x4444u,1u);f.ecx=o+0x4454u;eax=n.forward(0x4eda60u,f);return true;}
    // 4E5A90: the object +34 told vtable +C; when its fade is over (48CBB0) and +12E4 is
    // clear, 48DDA0 on +12EC (a tail jump).
    case 0x4e5a90u:{const std::uint32_t o=k.ecx,e=o+0x34u;
        n.call(n.u32(n.u32(e)+0xcu),{},e);
        eax=n.call(0x48cbb0u,{},e);
        if(!(eax&0xffu))return true;
        eax=(eax&~0xffu)|n.u8(o+0x12e4u);
        if(eax&0xffu)return true;
        PcRaceCall f=k;f.eax=eax;f.ecx=o+0x12ecu;eax=n.forward(0x48dda0u,f);return true;}
    // 4E5D70: the eight list pairs +12EC / +17EC (stride 0xA0) cleared (465250), +12E4 = 0,
    // then the object +34 told vtable +10 (a tail jump).
    case 0x4e5d70u:{const std::uint32_t o=k.ecx;
        for(std::uint32_t i=0;i<8u;++i){const std::uint32_t s=o+0x17ecu+i*0xa0u;n.call(0x465250u,{},s-0x500u);n.call(0x465250u,{},s);}
        PcRaceCall f=k;f.eax=n.u32(o+0x34u);f.ecx=o+0x34u;n.p8(o+0x12e4u,0);
        eax=n.forward(n.u32(f.eax+0x10u),f);return true;}
    // 4E63A0: the object +D20 told vtable +10, 4EDA60 on +34, the list +70 cleared (465250, a
    // tail jump).
    case 0x4e63a0u:{const std::uint32_t o=k.ecx;
        n.call(n.u32(n.u32(o+0xd20u)+0x10u),{},o+0xd20u);
        PcRaceCall f=k;f.eax=n.call(0x4eda60u,{},o+0x34u);f.ecx=o+0x70u;eax=n.forward(0x465250u,f);return true;}
    // 4E63D0: 4EDA60 on +34, the list +70 cleared, 441130 on the 4035F0 object; +26F4 = 2,
    // +26F0 = 1.
    case 0x4e63d0u:{const std::uint32_t o=k.ecx;
        n.call(0x4eda60u,{},o+0x34u);n.call(0x465250u,{},o+0x70u);
        eax=n.call(0x441130u,{},n.call(0x4035f0u,{}));
        n.p32(o+0x26f4u,2u);n.p8(o+0x26f0u,1u);return true;}
    // 4EB290: 4409C0 unless the race variant is 4, then the window +960 told vtable +10 (a
    // tail jump).
    case 0x4eb290u:{const std::uint32_t o=k.ecx;
        if(n.u32(0x780258u)!=4u)n.call(0x4409c0u,{},o);
        PcRaceCall f=k;f.ecx=o+0x960u;f.eax=n.u32(f.ecx);eax=n.forward(n.u32(f.eax+0x10u),f);return true;}
    // 4EC290: 4EDA60 on +1A8, the object +1E4 told vtable +10, 441130 on the 4035F0 object,
    // 4C50E0(7).
    case 0x4ec290u:{const std::uint32_t o=k.ecx;
        n.call(0x4eda60u,{},o+0x1a8u);
        n.call(n.u32(n.u32(o+0x1e4u)+0x10u),{},o+0x1e4u);
        n.call(0x441130u,{},n.call(0x4035f0u,{}));
        eax=n.call(0x4c50e0u,{7u});return true;}
    // 4F1460 / 4F1490 / 4F1570 / 4F15A0(flags): scalar deleting destructors of chained nodes:
    // the next node (+80 / +100 / +80 / +20) deleted first, freed (5801A7) when bit 0.
    case 0x4f1460u:case 0x4f1490u:case 0x4f1570u:case 0x4f15a0u:{const std::uint32_t o=k.ecx;
        const std::uint32_t off=k.pc==0x4f1490u?0x100u:k.pc==0x4f15a0u?0x20u:0x80u;
        if(const std::uint32_t c=n.u32(o+off))n.call(k.pc,{1u},c);
        if(k.args[0]&1u)n.call(0x5801a7u,{o});
        eax=o;return true;}
    // 4F15F0 / 4F1620: the chain +14 (4F15A0 nodes) / +8 (4F1570 nodes) deleted.
    case 0x4f15f0u:case 0x4f1620u:{const bool a=k.pc==0x4f15f0u;
        const std::uint32_t s=n.u32(k.ecx+(a?0x14u:8u));
        if(!s){eax=k.eax;return true;}
        if(const std::uint32_t c=n.u32(s+(a?0x20u:0x80u)))n.call(a?0x4f15a0u:0x4f1570u,{1u},c);
        eax=n.call(0x5801a7u,{s});return true;}
    // 517730(node, a, out): 409F90(node + 10), 40A270(node + 5C), 40EFF0(out, node + 50, a),
    // 40A7D0(out, out), then 40A010 (a tail jump).
    case 0x517730u:{const std::uint32_t s=k.args[0],o=k.args[2];
        n.call(0x409f90u,{s+0x10u});n.call(0x40a270u,{s+0x5cu});
        n.call(0x40eff0u,{o,s+0x50u,k.args[1]});
        PcRaceCall f=k;f.eax=n.call(0x40a7d0u,{o,o});f.ecx=s+0x5cu;eax=n.forward(0x40a010u,f);return true;}
    // 40BD10: the render resources dropped: the device 89BD60 told vtable +1AC(0), the texture
    // list 95AEEC unlinked (each entry's texture +4 released, the entry freed), the twelve
    // surfaces 89B5B4..89B5E0 released and cleared.
    case 0x40bd10u:{const std::uint32_t d=n.u32(0x89bd60u);
        n.call(n.u32(n.u32(d)+0x1acu),{d,0u});
        for(std::uint32_t e=n.u32(0x95aeecu);e;e=n.u32(0x95aeecu)){
            const std::uint32_t nx=n.u32(e+8u),c=n.u32(e+4u);
            n.p32(0x95aeecu,nx);n.call(n.u32(n.u32(c)+8u),{c});
            n.call(0x5801a7u,{e});}
        for(std::uint32_t p=0x89b5b4u;p<0x89b5e4u;p+=4u){
            eax=n.u32(p);
            if(eax){eax=n.call(n.u32(n.u32(eax)+8u),{eax});n.p32(p,0);}}
        return true;}
    // 412450: the destructor of a mesh set: vtable 625D40, 412880 (EAX = -1), the two
    // textures of each of the +10 entries (+4 array, stride 0x48) released, the array freed
    // (580C38), the owner +C deleted (its vtable +0(1)).
    case 0x412450u:{const std::uint32_t o=k.ecx;
        n.p32(o,0x625d40u);
        n.callr(0x412880u,{0xffffffffu,o,0,0,o});
        for(std::uint32_t i=0,e=0;i<n.u32(o+0x10u);++i,e+=0x48u){
            if(const std::uint32_t c=n.u32(n.u32(o+4u)+e)){n.call(n.u32(n.u32(c)+8u),{c});n.p32(n.u32(o+4u)+e,0);}
            if(const std::uint32_t c=n.u32(n.u32(o+4u)+e+4u)){n.call(n.u32(n.u32(c)+8u),{c});n.p32(n.u32(o+4u)+e+4u,0);}}
        eax=n.call(0x580c38u,{n.u32(o+4u)});
        const std::uint32_t c=n.u32(o+0xcu);
        n.p32(o+4u,0);
        if(c)eax=n.call(n.u32(n.u32(c)),{1u},c);
        n.p32(o+0xcu,0);return true;}
    // 4D5DB0: the screen leaves: 4409C0 (ECX: the mode +218 of 4035F0()) when mode 3 outside
    // variant 4, or when 84B200 is set (cleared); in mode 3 unless +4 is 0x21 the 4035F0
    // object is given 43F8F0() (440DE0); then 48E440 on +34 and 4C5440 on +73C, +7FC, +8BC (a
    // tail jump).
    case 0x4d5db0u:{const std::uint32_t o=k.ecx;
        const std::uint32_t m=n.u32(n.call(0x4035f0u,{})+0x218u);
        if((m==3u&&n.u32(0x780258u)!=4u)||n.u8(0x84b200u)==1u){n.call(0x4409c0u,{},m);n.p8(0x84b200u,0);}
        if(n.u32(n.call(0x4035f0u,{})+0x218u)==3u&&n.u32(o+4u)!=0x21u){
            const std::uint32_t g=n.call(0x4035f0u,{});
            n.call(0x440de0u,{n.call(0x43f8f0u,{})},g);}
        n.call(0x48e440u,{},o+0x34u);n.call(0x4c5440u,{},o+0x73cu);
        PcRaceCall f=k;f.eax=n.call(0x4c5440u,{},o+0x7fcu);f.ecx=o+0x8bcu;eax=n.forward(0x4c5440u,f);return true;}
    // 4DB320: the screen opens: +27140 = 0, the text +27144 emptied (48EE80(text, "")), +38 /
    // +34 = 0, 493DD0 on 65F0C0, the model +44 reset (51C600, 51C440(1, 0)); for the entry
    // modes 0, 4, 5 and 6 (6 also sets 672DF8) 4DB1E0(0, 5).
    case 0x4db320u:{const std::uint32_t o=k.ecx;
        n.p8(o+0x27140u,0);
        n.call(0x48ee80u,{o+0x27144u,0x6255d5u});
        n.p32(o+0x38u,0);n.p8(o+0x34u,0);
        n.call(0x493dd0u,{},0x65f0c0u);
        n.call(0x51c600u,{},o+0x44u);
        eax=n.call(0x51c440u,{1u,0u},o+0x44u);
        const std::uint8_t al=n.u8(o+0x26161u);
        eax=(eax&~0xffu)|al;
        if(al==6u)n.p8(0x672df8u,1u);
        if(al==0||al==4u||al==5u||al==6u)eax=n.call(0x4db1e0u,{0u,5u},o);
        return true;}
    // 4DB3A0(i): the list +27000 rebuilt with the sprite 5CD7C8[i] (465860(its three words,
    // 0xF, 0, 25.0, -338.0, 1, 1, 1, 0)) and closed (465970).
    case 0x4db3a0u:{const std::uint32_t s=k.ecx+0x27000u,a=k.args[0]*12u;
        n.call(0x465250u,{},s);
        n.call(0x465860u,{n.u32(a+0x5cd7c8u),n.u32(a+0x5cd7ccu),n.u32(a+0x5cd7d0u),0xfu,0u,0x41c80000u,0xc3a90000u,0x3f800000u,0x3f800000u,0x3f800000u,0u},s);
        eax=n.call(0x465970u,{},s);return true;}
    // 4DD1E0 / 4DE750: destructors: vtable 5CD8D4 / 5CDA30, the lists +14C and +38 (465250) /
    // the window +38 (48C520), the 48F4D0 base (inline).
    case 0x4dd1e0u:{const std::uint32_t o=k.ecx;n.p32(o,0x5cd8d4u);
        n.call(0x465250u,{},o+0x14cu);eax=n.call(0x465250u,{},o+0x38u);n.p32(o,0x5c18c8u);return true;}
    case 0x4de750u:{const std::uint32_t o=k.ecx;n.p32(o,0x5cda30u);
        eax=n.call(0x48c520u,{},o+0x38u);n.p32(o,0x5c18c8u);return true;}
    // 4DDB30: the menu +A78 reopened: vtable +4 (with +1184 = 0), then +1184 = 1, 468780(1,
    // 0x10), its text from +5EC (48EEC0 -> 468710), 4687C0(0, 60.0), 468D70(1).
    case 0x4ddb30u:{const std::uint32_t o=k.ecx,e=o+0xa78u;
        n.p8(o+0x1184u,0);
        n.call(n.u32(n.u32(e)+4u),{},e);
        n.p8(o+0x1184u,1u);
        n.call(0x468780u,{1u,0x10u},e);
        n.call(0x468710u,{n.call(0x48eec0u,{},o+0x5ecu)},e);
        n.call(0x4687c0u,{0u,0x42700000u},e);
        eax=n.call(0x468d70u,{1u},e);return true;}
    // 4DE930: the window +38 told vtable +10; 4409C0 when +12E8 (cleared); in state 3 the
    // course result is booked (450230(7), 7C24EC += 4505D0(), flag 2 of 7C27D4, 4857C0) and
    // the next screen chosen (43F8C0(0x22) when 43F860(), else 0x1B).
    case 0x4de930u:{const std::uint32_t o=k.ecx;
        eax=n.call(n.u32(n.u32(o+0x38u)+0x10u),{},o+0x38u);
        eax=(eax&~0xffu)|n.u8(o+0x12e8u);
        if(eax&0xffu){eax=n.call(0x4409c0u,{},o+0x38u);n.p8(o+0x12e8u,0);}
        if(n.u32(o+0x34u)!=3u)return true;
        n.call(0x450230u,{7u});
        const std::uint32_t s=n.u32(0x7c24ecu),r=n.call(0x4505d0u,{});
        n.p8(0x7c27d4u,n.u8(0x7c27d4u)|2u);n.p32(0x7c24ecu,r+s);
        n.call(0x4857c0u,{});
        eax=n.call(0x43f8c0u,{(n.call(0x43f860u,{})&0xffu)?0x22u:0x1bu});return true;}
    // 4DE9D0: the constructor: the 48F480 base, vtable 5CDA6C, the lists +34 and +D4
    // (465160), +8 = 0x14, +174 = 0. EAX: it.
    case 0x4de9d0u:{const std::uint32_t o=k.ecx;
        n.call(0x48f480u,{},o);n.p32(o,0x5cda6cu);
        n.call(0x465160u,{},o+0x34u);n.call(0x465160u,{},o+0xd4u);
        n.p32(o+8u,0x14u);n.p8(o+0x174u,0);eax=o;return true;}
    // 4DEA40: its destructor: vtable 5CDA6C, the lists +D4 and +34 (465250), the 48F4D0 base
    // (inline).
    case 0x4dea40u:{const std::uint32_t o=k.ecx;n.p32(o,0x5cda6cu);
        n.call(0x465250u,{},o+0xd4u);eax=n.call(0x465250u,{},o+0x34u);n.p32(o,0x5c18c8u);return true;}
    // 4DEAB0: the logo screen opens: +174 = 0, the logo (465860(0x440003, 0, 0xE, 9, 1, ...)
    // on +34, closed) and its shine (0x440003, 0xE, 0x1F, 9, 0, ... on +D4), the 4035F0 fade
    // 440F70(1, 0x1E, 7). AL = 1.
    case 0x4deab0u:{const std::uint32_t o=k.ecx;
        n.p8(o+0x174u,0);
        n.call(0x465860u,{0x440003u,0u,0xeu,9u,1u,0u,0u,0x3f800000u,0x3f800000u,0x3f800000u,0u},o+0x34u);
        n.call(0x465970u,{},o+0x34u);
        n.call(0x465860u,{0x440003u,0xeu,0x1fu,9u,0u,0u,0u,0x3f800000u,0x3f800000u,0x3f800000u,0u},o+0xd4u);
        eax=(n.call(0x440f70u,{1u,0x1eu,7u},n.call(0x4035f0u,{}))&~0xffu)|1u;return true;}
    // 4DEB60: the logo leaves: the shine +D4 cleared, 441130 on the 4035F0 object, the logo +34
    // rebuilt mirrored (465860(0x440003, 0xE, 0, 9, 1, 0, 0, 1, 1, -1, 0)) and closed; +174 = 1.
    case 0x4deb60u:{const std::uint32_t o=k.ecx;
        n.call(0x465250u,{},o+0xd4u);
        n.call(0x441130u,{},n.call(0x4035f0u,{}));
        n.call(0x465250u,{},o+0x34u);
        n.call(0x465860u,{0x440003u,0xeu,0u,9u,1u,0u,0u,0x3f800000u,0x3f800000u,0xbf800000u,0u},o+0x34u);
        eax=n.call(0x465970u,{},o+0x34u);n.p8(o+0x174u,1u);return true;}
    // 4DEBE0: the logo step: the list +34 played (4659F0); once it ends (4652E0): when left
    // (+174) the next screen +178; else the shine +D4 played (closed first when its +DC is
    // -1) and, once 4164F0() agrees, +4 = 0x17, +178 = 4 and 4DEB60. EAX: 0 otherwise.
    case 0x4debe0u:{const std::uint32_t o=k.ecx;
        n.call(0x4659f0u,{},o+0x34u);
        eax=0;
        if(!n.call(0x4652e0u,{},o+0x34u))return true;
        if(n.u8(o+0x174u)){eax=n.u32(o+0x178u);return true;}
        if(n.u32(o+0xdcu)==0xffffffffu)n.call(0x465970u,{},o+0xd4u);
        n.call(0x4659f0u,{},o+0xd4u);
        if(n.call(0x4164f0u,{})&0xffu){n.p32(o+4u,0x17u);n.p32(o+0x178u,4u);n.call(0x4deb60u,{},o);}
        eax=0;return true;}
    // 4DF450 / 4E0720: destructors: vtable 5CDADC (the windows +1360 / +74 (48C520) and the
    // boxes +1324 / +34 (4EDAB0)) / 5CDB60 (the window +18C, 49A650 on +FC and +70, the box
    // +34); the 48F4D0 base (inline).
    case 0x4df450u:{const std::uint32_t o=k.ecx;n.p32(o,0x5cdadcu);
        n.call(0x48c520u,{},o+0x1360u);n.call(0x4edab0u,{},o+0x1324u);
        n.call(0x48c520u,{},o+0x74u);eax=n.call(0x4edab0u,{},o+0x34u);
        n.p32(o,0x5c18c8u);return true;}
    case 0x4e0720u:{const std::uint32_t o=k.ecx;n.p32(o,0x5cdb60u);
        n.call(0x48c520u,{},o+0x18cu);n.call(0x49a650u,{},o+0xfcu);n.call(0x49a650u,{},o+0x70u);
        eax=n.call(0x4edab0u,{},o+0x34u);n.p32(o,0x5c18c8u);return true;}
    // 4DF7B0(key): the window +3C told vtable +8, then by key (the table 4DF800): 0 -> 1 + (+0
    // set), 1 -> 2, 2 -> 4ED250, 3 -> 4ED2A0; else 0.
    case 0x4df7b0u:{const std::uint32_t o=k.ecx;
        n.call(n.u32(n.u32(o+0x3cu)+8u),{},o+0x3cu);
        const std::uint32_t a=k.args[0];
        const std::uint32_t t=a<=4u?n.u32(0x4df800u+a*4u):0x4df7f7u;
        if(t==0x4df7ccu)eax=(n.u32(o)?1u:0u)+1u;
        else if(t==0x4df7dau)eax=2u;
        else if(t==0x4df7e3u){n.call(0x4ed250u,{},o);eax=0;}
        else if(t==0x4df7f0u){n.call(0x4ed2a0u,{},o);eax=0;}
        else if(t==0x4df7f7u)eax=0;
        else throw std::logic_error("bulk native 4DF7B0: unknown jump table target");
        return true;}
    // 4E0600: the windows +780 and +74 told vtable +10, 4EDA60 on +38, the name / code fields
    // cleared into their boxes (as 4DFDE0 / 4DFE10), then 441130 on the 4035F0 object (a tail
    // jump).
    case 0x4e0600u:{const std::uint32_t o=k.ecx;
        n.call(n.u32(n.u32(o+0x780u)+0x10u),{},o+0x780u);
        n.call(0x4eda60u,{},o+0x38u);
        n.call(n.u32(n.u32(o+0x74u)+0x10u),{},o+0x74u);
        const std::uint32_t p=o+0x1b48u;
        for(std::uint32_t i=0;i<16u;i+=4u)n.p32(p+i,0);n.p8(p+0x10u,0);
        n.call(0x4edcf0u,{p},o+0x1a30u);
        const std::uint32_t q=o+0x1b58u;
        n.p32(q,0);n.p32(q+4u,0);n.p8(q+8u,0);
        n.call(0x4edcf0u,{q},o+0x1abcu);
        PcRaceCall f=k;f.eax=f.ecx=n.call(0x4035f0u,{});eax=n.forward(0x441130u,f);return true;}
    // 4E32A0 / 4E4330: constructors: the texts +0 and +48C (48E590), the models +92C, +968,
    // +9A4 (51C000). EAX: it.
    case 0x4e32a0u:case 0x4e4330u:{const std::uint32_t o=k.ecx;
        n.call(0x48e590u,{},o);n.call(0x48e590u,{},o+0x48cu);
        for(std::uint32_t m:{0x92cu,0x968u,0x9a4u})n.call(0x51c000u,{},o+m);
        eax=o;return true;}
    // 4E3320 / 4E43B0: their destructors: the models +9A4, +968, +92C (51BF10), the texts +48C
    // and +0 (48E630).
    case 0x4e3320u:case 0x4e43b0u:{const std::uint32_t o=k.ecx;
        for(std::uint32_t m:{0x9a4u,0x968u,0x92cu})eax=n.call(0x51bf10u,{},o+m);
        eax=n.call(0x48e630u,{},o+0x48cu,eax);eax=n.call(0x48e630u,{},o,eax);return true;}
    // 4E36F0: the caption +3194: with 830D70 the message 0x26F (465EB0 -> 48CA40); else it is
    // emptied and the box +4444 placed (4ED8A0(48CAD0(), 48CAE0() + [5B4438])), then 4ED3E0
    // on the box (a tail jump).
    case 0x4e36f0u:{const std::uint32_t o=k.ecx,s=o+0x3194u,b=o+0x4444u;
        if(n.u8(0x830d70u)){eax=n.call(0x48ca40u,{s,n.call(0x465eb0u,{0x26fu})});return true;}
        n.call(0x48ca40u,{s,0x6255d5u});
        // 48CAE0 / 48CAD0 inline (x87): the two words 4ED8A0 takes (pushed around the 48CAD0
        // call).
        const float y=st(X87(n.f32(s+0x1284u))+X87(n.f32(0x5c1858u))+X87(n.f32(0x5b4438u)));
        const float x=st(X87(n.f32(s+0x1280u))+X87(n.f32(0x628074u)));
        PcRaceCall f=k;f.eax=n.call(0x4ed8a0u,{fbits(x),fbits(y)},b);f.ecx=b;
        eax=n.forward(0x4ed3e0u,f);return true;}
    // 4E3D80: the visible rows: 659940 = first +34 + scroll +3C; up to three of the +38 rows
    // filled (4E3A00(scroll + i) on +13E0 + i * 0x9E4) and placed (5CDCE0[i] -> +1D04).
    case 0x4e3d80u:{const std::uint32_t o=k.ecx;
        n.p32(0x659940u,n.u32(o+0x34u)+n.u32(o+0x3cu));
        eax=n.u32(o+0x38u);
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(eax);){
            if(i>=3u)break;
            const std::uint32_t r=o+0x1d04u+i*0x9e4u;
            n.call(0x4e3a00u,{n.u32(o+0x3cu)+i},r-0x924u);
            n.p32(r,n.u32(i*8u+0x5cdce0u));n.p32(r+4u,n.u32(i*8u+0x5cdce4u));
            eax=n.u32(o+0x38u);++i;}
        return true;}
    // 4E3DE0: the help caption +3194 reopened (+4482 = 1, +4480 / +4481 = 0, vtable +4) with
    // the message 0x3A1 (48D0C0(text, "", 0, [699308], [699320], [699324], [699328], 0xB,
    // 0)) and faded in (48CB00([69931C], [699320], 0.15)); then 4E3610 (a tail jump).
    case 0x4e3de0u:{const std::uint32_t o=k.ecx,e=o+0x3194u;
        const std::uint32_t vt=n.u32(e);
        n.p8(o+0x4482u,1u);n.p8(o+0x4480u,0);n.p8(o+0x4481u,0);
        n.call(n.u32(vt+4u),{},e);
        const std::uint32_t a=n.u32(0x699328u),b=n.u32(0x699324u),c=n.u32(0x699320u),d=n.u32(0x699308u);
        const std::uint32_t t=n.call(0x465eb0u,{0x3a1u});
        n.call(0x48d0c0u,{t,0x6255d5u,0u,d,c,b,a,0xbu,0u},e);
        PcRaceCall f=k;f.eax=n.call(0x48cb00u,{n.u32(0x69931cu),n.u32(0x699320u),0x3e19999au},e);f.ecx=o;
        eax=n.forward(0x4e3610u,f);return true;}
    // 4E4F00: up to three of the +38 rows from the scroll +3C filled (4E4B50(i) on +13E0 +
    // row * 0x9E4) and placed (5CDD44[row] -> +1D04).
    case 0x4e4f00u:{const std::uint32_t o=k.ecx;
        eax=n.u32(o+0x3cu);
        for(std::uint32_t i=eax;std::int32_t(i)<std::int32_t(eax+3u);){
            if(std::int32_t(i)>=std::int32_t(n.u32(o+0x38u)))break;
            n.call(0x4e4b50u,{i},(i-eax)*0x9e4u+o+0x13e0u);
            std::uint32_t j=i-n.u32(o+0x3cu);
            n.p32(j*0x9e4u+o+0x1d04u,n.u32(j*8u+0x5cdd44u));
            j=i-n.u32(o+0x3cu);
            n.p32(j*0x9e4u+o+0x1d08u,n.u32(j*8u+0x5cdd48u));
            eax=n.u32(o+0x3cu);++i;}
        return true;}
    // 4E5720: the constructor: the 48F480 base, vtable 5CDDB4, the window +34 (48C490), the
    // text +12EC (48E310), +8 = 0x29. EAX: it.
    case 0x4e5720u:{const std::uint32_t o=k.ecx;
        n.call(0x48f480u,{},o);n.p32(o,0x5cddb4u);
        n.call(0x48c490u,{},o+0x34u);n.call(0x48e310u,{},o+0x12ecu);
        n.p32(o+8u,0x29u);eax=o;return true;}
    // 4E5790: its destructor: vtable 5CDDB4, the text +12EC (48E490), the window +34 (48C520),
    // the 48F4D0 base (inline).
    case 0x4e5790u:{const std::uint32_t o=k.ecx;n.p32(o,0x5cddb4u);
        n.call(0x48e490u,{},o+0x12ecu);eax=n.call(0x48c520u,{},o+0x34u);n.p32(o,0x5c18c8u);return true;}
    // 48CAD0 / 48CAE0: the window's width +1280 + [628074] / height +1284 + [5C1858] (x87).
    case 0x48cad0u:eax=fbits(st(X87(n.f32(k.ecx+0x1280u))+X87(n.f32(0x628074u))));return true;
    case 0x48cae0u:eax=fbits(st(X87(n.f32(k.ecx+0x1284u))+X87(n.f32(0x5c1858u))));return true;
    // 4E5DB0(next): the eight list pairs +12EC / +17EC cleared, the window +34 faded
    // (48CB00([69AF88], [69AF90], 0.15)); +12E4 = 1, +4 = next, +12E8 = 4.
    case 0x4e5db0u:{const std::uint32_t o=k.ecx;
        for(std::uint32_t i=0;i<8u;++i){const std::uint32_t s=o+0x17ecu+i*0xa0u;n.call(0x465250u,{},s-0x500u);n.call(0x465250u,{},s);}
        eax=n.call(0x48cb00u,{n.u32(0x69af88u),n.u32(0x69af90u),0x3e19999au},o+0x34u);
        n.p8(o+0x12e4u,1u);n.p32(o+4u,k.args[0]);n.p32(o+0x12e8u,4u);return true;}
    // 4E6830: unless +26F0, 4ED3E0 on the box +34, the text +110 coloured (48EF30(+1FE1 ?
    // 0xFFE9C627 : -1), vtable +C), 4E6410, the window +D20 sized to the box width (4ED810)
    // * [628074] (48CAC0), told vtable +8 and +C (a tail jump).
    case 0x4e6830u:{const std::uint32_t o=k.ecx;
        if(n.u8(o+0x26f0u)){eax=(k.eax&~0xffu)|n.u8(o+0x26f0u);return true;}
        const std::uint32_t b=o+0x34u,e=o+0x110u,w=o+0xd20u;
        n.call(0x4ed3e0u,{},b);
        n.call(0x48ef30u,{n.u8(o+0x1fe1u)?0xffe9c627u:0xffffffffu},e);
        n.call(n.u32(n.u32(e)+0xcu),{},e);
        n.call(0x4e6410u,{},o);
        const float p=float(std::int32_t(n.call(0x4ed810u,{},b)))*n.f32(0x628074u);
        const std::uint32_t v=p>=-2147483648.f&&p<2147483648.f?std::uint32_t(std::int32_t(p)):0x80000000u;   // cvttss2si
        n.call(0x48cac0u,{v},w);
        n.call(n.u32(n.u32(w)+8u),{},w);
        PcRaceCall f=k;f.ecx=w;f.eax=n.u32(w);eax=n.forward(n.u32(f.eax+0xcu),f);return true;}
    // 4E7600 / 4E7A90: constructors: the 48F480 base, vtable 5CDF3C / 5CE07C, 0x42 / 0x1E texts
    // of 0x48C bytes at +38 (5816BD with 48E590 / 48E630), 4E7600 also the text +12C50; +8 =
    // 0x1B / 0x1C. EAX: it.
    case 0x4e7600u:case 0x4e7a90u:{const std::uint32_t o=k.ecx;const bool a=k.pc==0x4e7600u;
        n.call(0x48f480u,{},o);n.p32(o,a?0x5cdf3cu:0x5ce07cu);
        n.call(0x5816bdu,{o+0x38u,0x48cu,a?0x42u:0x1eu,0x48e590u,0x48e630u});
        if(a)n.call(0x48e590u,{},o+0x12c50u);
        n.p32(o+8u,a?0x1bu:0x1cu);eax=o;return true;}
    // 4E7680 / 4E7B00: their destructors: the vtable, 4E7680 the text +12C50 (48E630), the
    // texts +38 (58165D with 48E630), the 48F4D0 base (inline).
    case 0x4e7680u:case 0x4e7b00u:{const std::uint32_t o=k.ecx;const bool a=k.pc==0x4e7680u;
        n.p32(o,a?0x5cdf3cu:0x5ce07cu);
        if(a)n.call(0x48e630u,{},o+0x12c50u);
        eax=n.call(0x58165du,{o+0x38u,0x48cu,a?0x42u:0x1eu,0x48e630u});
        n.p32(o,0x5c18c8u);return true;}
    // 4E7B60: the thirty rows +38 (stride 0x48C) reset (vtable +4), given their text
    // 69CD58[i] (48F280(row, 626468, 0, -1, text)), placed at (75, i * [69CDD0] +
    // [69CDD4]) (48E530) and coloured (48EF40(8 + i / 5)); +34 = 0. AL = 1.
    case 0x4e7b60u:{const std::uint32_t o=k.ecx;
        std::uint32_t bp=0,bx=8u;
        for(std::uint32_t i=0;i<0x1eu;++i){
            if(std::int32_t(i)>=std::int32_t(bp+5u)){bp=i;++bx;}
            const std::uint32_t s=o+0x38u+i*0x48cu;
            n.call(n.u32(n.u32(s)+4u),{},s);
            n.call(0x48f280u,{s,0x626468u,0u,0xffffffffu,n.u32(i*4u+0x69cd58u)});
            const float y=float(std::int32_t(i))*n.f32(0x69cdd0u)+n.f32(0x69cdd4u);
            n.call(0x48e530u,{0x42960000u,fbits(y)},s);
            eax=n.call(0x48ef40u,{bx},s);}
        n.p32(o+0x34u,0);eax=(eax&~0xffu)|1u;return true;}
    // 4EB100: the constructor: the 48D650 base, vtable 5CEC34, the box +1C10 (4ED950), +8 =
    // 0x41. EAX: it.
    case 0x4eb100u:{const std::uint32_t o=k.ecx;
        n.call(0x48d650u,{},o);n.p32(o,0x5cec34u);n.call(0x4ed950u,{},o+0x1c10u);
        n.p32(o+8u,0x41u);eax=o;return true;}
    // 4EB160: its destructor: vtable 5CEC34, the box +1C10 (4EDAB0), the 48D8A0 base.
    case 0x4eb160u:{const std::uint32_t o=k.ecx;n.p32(o,0x5cec34u);
        n.call(0x4edab0u,{},o+0x1c10u);eax=n.call(0x48d8a0u,{},o);return true;}
    // 4EB1E0: the screen opens (48D6D0), +1C05 = 1, its window +960 opened with the messages
    // 0x33B / 0x338 (48D0C0(title, text, 1, 100, 150, 440, 100, 0x11, 0)), the hint 0x210
    // (48CBC0), 48CEF0(1, 0); 440930 outside variant 4. AL = 1.
    case 0x4eb1e0u:{const std::uint32_t o=k.ecx,w=o+0x960u;
        n.call(0x48d6d0u,{},o);
        n.p8(o+0x1c05u,1u);
        const std::uint32_t t1=n.call(0x465eb0u,{0x338u}),t2=n.call(0x465eb0u,{0x33bu});
        n.call(0x48d0c0u,{t2,t1,1u,0x42c80000u,0x43160000u,0x43dc0000u,0x42c80000u,0x11u,0u},w);
        n.call(0x48cbc0u,{n.call(0x465eb0u,{0x210u})},w);
        eax=n.call(0x48cef0u,{1u,0u},w);
        if(n.u32(0x780258u)!=4u)eax=n.call(0x440930u,{});
        eax=(eax&~0xffu)|1u;return true;}
    // 4EC220(i, x, y, w, colour): the list arrows: left (42D280(0x3004A, x - 12, y + 3, 0,
    // colour, -1)) unless at the first entry, right (at x + w - 12, mirrored) unless at the
    // last of +78.
    case 0x4ec220u:{const std::uint32_t i=k.args[0],x=k.args[1],y=k.args[2];
        eax=i;
        if(std::int32_t(i)>0)eax=n.call(0x42d280u,{0x3004au,x-0xcu,y+3u,0u,k.args[4],0xffffffffu});
        if(std::int32_t(i)<std::int32_t(n.u32(k.ecx+0x78u)-1u))eax=n.call(0x42d280u,{0x3004au,x+k.args[3]-0xcu,y+3u,1u,k.args[4],0xffffffffu});
        else eax=i;
        return true;}
    // 4ECB00: the window +1E4 told vtable +8, then by the pad answer (vtable +14(1); the table
    // 4ECB6C): 0 -> 4ECA10 and 2, 1 -> 2 alone (4ECB2E), 2 -> 4ED250 on +1A8, 3 -> 4EC930,
    // 4 -> 4ED2A0 on +1A8, 5 -> 4EC850; else 0.
    case 0x4ecb00u:{const std::uint32_t o=k.ecx;
        n.call(n.u32(n.u32(o+0x1e4u)+8u),{},o+0x1e4u);
        const std::uint32_t r=n.call(n.u32(n.u32(o)+0x14u),{1u},o);
        const std::uint32_t t=r<=5u?n.u32(0x4ecb6cu+r*4u):0x4ecb65u;
        eax=0;
        if(t==0x4ecb27u){n.call(0x4eca10u,{},o);eax=2u;}
        else if(t==0x4ecb2eu)eax=2u;
        else if(t==0x4ecb35u)n.call(0x4ed250u,{},o+0x1a8u);
        else if(t==0x4ecb44u)n.call(0x4ed2a0u,{},o+0x1a8u);
        else if(t==0x4ecb53u)n.call(0x4ec930u,{},o);
        else if(t==0x4ecb5eu)n.call(0x4ec850u,{},o);
        else if(t!=0x4ecb65u)throw std::logic_error("bulk native 4ECB00: unknown jump table target");
        return true;}
    // 4F1650 / 4F16C0: chained pages: the next page (+400 / +280) destroyed and freed first,
    // then the 0x20 slots of 0x20 / 0x14 bytes (58165D with 4F15F0 / 4F1620).
    case 0x4f1650u:case 0x4f16c0u:{const std::uint32_t o=k.ecx;const bool a=k.pc==0x4f1650u;
        if(const std::uint32_t s=n.u32(o+(a?0x400u:0x280u))){n.call(k.pc,{},s);n.call(0x5801a7u,{s});}
        eax=n.call(0x58165du,{o,a?0x20u:0x14u,0x20u,a?0x4f15f0u:0x4f1620u});return true;}
    // 4CC540: the screen opens: +271E0 = 0, the text +271E4 emptied, +34 / +330 = 0, 493DD0 on
    // 65F0C0, the model +33C reset (51C600, 51C440(5 when +27F98 is 5, else 6, 0)); entry mode
    // 0 -> 4CC170(+EC, 0, 5); modes 1..3 -> 4CC410 and 51F280(mode, +34, 0) on the model.
    case 0x4cc540u:{const std::uint32_t o=k.ecx,m=o+0x33cu;
        n.p8(o+0x271e0u,0);
        n.call(0x48ee80u,{o+0x271e4u,0x6255d5u});
        n.p32(o+0x34u,0);n.p8(o+0x330u,0);
        n.call(0x493dd0u,{},0x65f0c0u);
        n.call(0x51c600u,{},m);
        eax=n.call(0x51c440u,{n.u32(o+0x27f98u)==5u?5u:6u,0u},m);
        const std::uint8_t al=n.u8(o+0x26459u);
        eax=(eax&~0xffu)|al;
        if(!al){eax=n.call(0x4cc170u,{n.u32(o+0xecu),0u,5u},o);return true;}
        if(al==1u||al==2u||al==3u){
            n.call(0x4cc410u,{},o);
            eax=n.call(0x51f280u,{std::uint32_t(n.u8(o+0x26459u)),std::uint32_t(n.u8(o+0x34u)),0u},m);}
        return true;}
    // 4BAB40(font, x, y, text, scale, colour): a string drawn: digits as sprites of the font's
    // table 688DE0 + font * 40 (42D280(sprite, x, y, 0, float(scale), colour)), other
    // characters through 42CC30 / 42CC00(x, y + advance); x advances by 5C6F28[font].
    case 0x4bab40u:{
        const std::uint32_t font=k.args[0],tbl=font*40u+0x688de0u,adv=n.u32(font*4u+0x5c6f28u);
        FrameGuardN fg(n,8u);const std::uint32_t L=fg.at;   // the local and the text slot 42CC30 takes by address
        n.p32(L+4u,k.args[3]);
        std::uint32_t p=k.args[3],x=k.args[1];
        const std::uint32_t y=k.args[2];
        std::uint8_t c=n.u8(p);
        eax=(font&~0xffu)|c;
        while(c){
            if(c>=0x30u&&c<=0x39u){
                const float sc=float(std::int32_t(k.args[4]));
                eax=n.call(0x42d280u,{n.u32(tbl+(c-0x30u)*4u),x,y,0u,fbits(sc),k.args[5]});}
            else{n.call(0x42cc30u,{L,L+4u});eax=n.call(0x42cc00u,{k.args[1],y+adv});}
            c=n.u8(p+1u);eax=(eax&~0xffu)|c;x+=adv;++p;}
        return true;}
    // 466DD0: the downloaded ghost (7F92B8): when its block 7F9224 carries the "NHOT" tag
    // (+13958) and 465EC0() agrees, it is copied to 7F9228 (0x272B words), 48B320, 4665E0,
    // 7F92C4 = 0. AL: 0 without the tag, else 1.
    case 0x466dd0u:{
        if(!n.u32(0x7f92b8u)){eax=1u;return true;}
        const std::uint32_t a=n.u32(0x7f9224u);
        if(!a||n.u32(a+0x13958u)!=0x544f484eu){eax=a&~0xffu;return true;}
        eax=n.call(0x465ec0u,{});
        if(eax){
            const std::uint32_t src=n.u32(0x7f9224u)+0x13958u,dst=n.u32(0x7f9228u);
            for(std::uint32_t i=0;i<0x272bu*4u;i+=4u)n.p32(dst+i,n.u32(src+i));
            eax=n.call(0x4665e0u,{},0,n.call(0x48b320u,{}));
            n.p32(0x7f92c4u,0);}
        eax=(eax&~0xffu)|1u;return true;}
    // 467A50: unless a ghost is pending (7F92B8) or 4962A0() answers, once 465EC0() agrees the
    // record 830C10 is saved (48B320, 4675F0(830C10) with AX = that code, 48B320, 4664B0) and
    // 7F92C4 = 0. AL = 1.
    case 0x467a50u:{
        eax=n.u32(0x7f92b8u);
        if(!eax){
            eax=n.call(0x4962a0u,{});
            if(eax&0xffu)n.p32(0x7f92c4u,0);
            else{
                eax=n.call(0x465ec0u,{});
                if(eax){const std::uint32_t code=n.call(0x48b320u,{});n.call(0x4675f0u,{0x830c10u},0,code);eax=n.call(0x4664b0u,{},0,n.call(0x48b320u,{}));n.p32(0x7f92c4u,0);}}}
        eax=(eax&~0xffu)|1u;return true;}
    // 42FD90: the master volume applied: the stream 95B24C (playing, +14 bit 7) gets
    // [95B240] (its buffer's vtable +3C), then each of the 577 sound slots 7763F0 (stride
    // 0x14) its level (+-4 - 15) * 300 + log10([957BE4] * [62817C]) * [628178] in
    // hundredths of dB (412B60, EAX = -1).
    case 0x42fd90u:{
        eax=(k.eax&~0xffu)|n.u8(0x95b248u);
        if(!(eax&0xffu))return true;
        eax=n.u32(0x95b24cu);
        if(eax&&(n.u8(eax+0x14u)&0x80u)){
            const std::uint32_t b=n.u32(n.u32(eax+4u));
            eax=n.call(n.u32(n.u32(b)+0x3cu),{b,n.u32(0x95b240u)});}
        // fild * [62817C]; fldlg2; fyl2x (unrounded, as the translation); * [628178].
        const X87 x=X87(std::int32_t(n.u32(0x957be4u)))*X87(n.f32(0x62817cu));
        const X87 v=X87(driving::x87_value_t(0.301029995663981195213738894724493027L)*std::log2(x.v))*X87(n.f32(0x628178u));
        for(std::uint32_t s=0x7763f0u;s<0x779104u;s+=0x14u){
            const std::uint32_t o=n.u32(s);
            if(!o)continue;
            const std::uint32_t lv=ftol(X87(std::int32_t((std::uint32_t(n.u16(s-4u))-0xfu)*0x12cu))+v);
            eax=n.call(0x412b60u,{lv},o,0xffffffffu);}
        return true;}
    // 4DFBA0 / 4DB450 / 4E5BD0: destructors: their vtable, their members released, the
    // 48F4D0 base (inline). 4DFBA0 (5CDB44): 49A650 on +1ABC and +1A30, the window +780
    // (48C520), the list +74 (4690A0), the box +38 (4EDAB0). 4DB450 (5CD81C): the text +27144
    // (48E630), the lists +270A0, +27000, +26EEC (465250), 4CAE00 on +44. 4E5BD0 (5CDEF0):
    // +12E4 = 0, the eight lists +17EC and +12EC (58165D with 465250), the window +34.
    case 0x4dfba0u:{const std::uint32_t o=k.ecx;n.p32(o,0x5cdb44u);
        n.call(0x49a650u,{},o+0x1abcu);n.call(0x49a650u,{},o+0x1a30u);
        n.call(0x48c520u,{},o+0x780u);n.call(0x4690a0u,{},o+0x74u);
        eax=n.call(0x4edab0u,{},o+0x38u);n.p32(o,0x5c18c8u);return true;}
    case 0x4db450u:{const std::uint32_t o=k.ecx;n.p32(o,0x5cd81cu);
        n.call(0x48e630u,{},o+0x27144u);
        for(std::uint32_t m:{0x270a0u,0x27000u,0x26eecu})n.call(0x465250u,{},o+m);
        eax=n.call(0x4cae00u,{},o+0x44u);n.p32(o,0x5c18c8u);return true;}
    case 0x4e5bd0u:{const std::uint32_t o=k.ecx;n.p32(o,0x5cdef0u);
        n.p8(o+0x12e4u,0);
        n.call(0x58165du,{o+0x17ecu,0xa0u,8u,0x465250u});
        n.call(0x58165du,{o+0x12ecu,0xa0u,8u,0x465250u});
        eax=n.call(0x48c520u,{},o+0x34u);n.p32(o,0x5c18c8u);return true;}
    // 514AC0(p): a shadow record drawn when its flags +4 have bit 15 (and bit 2 when bit 3):
    // 409F90(p + 10), 4052B0, the record 82F5F0 + p[0] * 0xA4 built (514280(rec, 82F388[p+8],
    // 514EB0(p), 0, -1)), 513D10(rec), 513E40(rec, +50, +58) and (rec, +54, +5C), 4052C0,
    // 40A010.
    case 0x514ac0u:{const std::uint32_t o=k.ecx,p=k.args[0];
        eax=n.u32(p+4u);
        const std::uint32_t rec=n.u32(p)*0xa4u+0x82f5f0u;
        if(!(eax&0x8000u)||((eax&8u)&&!(eax&4u)))return true;
        n.call(0x409f90u,{p+0x10u});
        n.call(0x4052b0u,{});
        const std::uint32_t r=n.call(0x514eb0u,{p});
        n.call(0x514280u,{rec,n.u32(n.u32(p+8u)*4u+0x82f388u),r,0u,0xffffffffu});
        n.call(0x513d10u,{rec},o);
        n.call(0x513e40u,{rec,n.u32(o+0x50u),n.u32(o+0x58u)},o);
        n.call(0x513e40u,{rec,n.u32(o+0x54u),n.u32(o+0x5cu)},o);
        n.call(0x4052c0u,{});
        eax=n.call(0x40a010u,{});return true;}
    // 4E8A80 / 4E6160: destructors: vtable 5CE4C0 (4E8A30, the lists +5D4, +534, +494, the
    // seven lists +34 (58165D)) / 5CDF08 (the window +880, the text +3F4, the list +354, the
    // four lists +D4, the list +34); the 48F4D0 base (inline).
    case 0x4e8a80u:{const std::uint32_t o=k.ecx;n.p32(o,0x5ce4c0u);
        n.call(0x4e8a30u,{},o);
        for(std::uint32_t m:{0x5d4u,0x534u,0x494u})n.call(0x465250u,{},o+m);
        eax=n.call(0x58165du,{o+0x34u,0xa0u,7u,0x465250u});n.p32(o,0x5c18c8u);return true;}
    case 0x4e6160u:{const std::uint32_t o=k.ecx;n.p32(o,0x5cdf08u);
        n.call(0x48c520u,{},o+0x880u);n.call(0x48e630u,{},o+0x3f4u);n.call(0x465250u,{},o+0x354u);
        n.call(0x58165du,{o+0xd4u,0xa0u,4u,0x465250u});
        eax=n.call(0x465250u,{},o+0x34u);n.p32(o,0x5c18c8u);return true;}
    // 4E60C0 / 4DF820: constructors. 4E60C0: the 48F480 base, vtable 5CDF08, the list +34, four
    // lists +D4 (5816BD), the list +354, the text +3F4, the window +880. 4DF820: the base,
    // vtable 5CDADC, the boxes +34 / +1324 (4ED950) with their windows +74 / +1360 (48C490),
    // +8 = 0x1D, +2710 = 0, +2714 = 2, +70 = 0. EAX: it.
    case 0x4e60c0u:{const std::uint32_t o=k.ecx;
        n.call(0x48f480u,{},o);n.p32(o,0x5cdf08u);
        n.call(0x465160u,{},o+0x34u);
        n.call(0x5816bdu,{o+0xd4u,0xa0u,4u,0x465160u,0x465250u});
        n.call(0x465160u,{},o+0x354u);n.call(0x48e590u,{},o+0x3f4u);n.call(0x48c490u,{},o+0x880u);
        eax=o;return true;}
    case 0x4df820u:{const std::uint32_t o=k.ecx;
        n.call(0x48f480u,{},o);n.p32(o,0x5cdadcu);
        n.call(0x4ed950u,{},o+0x34u);n.call(0x48c490u,{},o+0x74u);
        n.call(0x4ed950u,{},o+0x1324u);n.call(0x48c490u,{},o+0x1360u);
        n.p32(o+8u,0x1du);n.p8(o+0x2710u,0);n.p32(o+0x2714u,2u);n.p32(o+0x70u,0);
        eax=o;return true;}
    // 4EC5B0: the course list: the first seven courses and those 4474E0 (on 7C23E0) unlocks
    // of the 28 (5C9AB0) collected into +12C (count +1A4), the list +1734 sized
    // (445FE0(0, count - 1, 0, 7)) and set to the current course 48B1E0() (446100; -1 when
    // absent).
    case 0x4ec5b0u:{const std::uint32_t o=k.ecx;
        n.p32(o+0x1a4u,0);
        for(std::uint32_t i=0;i<0x1cu;++i){
            if(i>6u&&!(n.call(0x4474e0u,{n.u32(i*4u+0x5c9ab0u)},0x7c23e0u)&0xffu))continue;
            const std::uint32_t c=n.u32(o+0x1a4u);
            n.p32(o+c*4u+0x12cu,i);n.p32(o+0x1a4u,n.u32(o+0x1a4u)+1u);}
        const std::uint32_t cur=std::uint32_t(std::int32_t(std::int8_t(n.call(0x48b1e0u,{}))));
        const std::uint32_t cnt=n.u32(o+0x1a4u);
        std::uint32_t sel=0xffffffffu;
        for(std::uint32_t j=0;std::int32_t(j)<std::int32_t(cnt);++j)if(n.u32(o+j*4u+0x12cu)==cur){sel=j;break;}
        n.call(0x445fe0u,{0u,n.u32(o+0x1a4u)-1u,0u,7u},o+0x1734u);
        eax=n.call(0x446100u,{sel},o+0x1734u);return true;}
    // 4E4060: the list screen step: the window +130 told vtable +C; unless +318C: the caption
    // redone (4E36F0) once its fade +3194 is over when +4482; once the window's fade is over
    // 51BFD0 on +F4, 4E37A0 and up to three rows 4E3930 (+13E0, stride 0x9E4); then the
    // caption told vtable +C (a tail jump).
    case 0x4e4060u:{const std::uint32_t o=k.ecx,e=o+0x130u;
        eax=n.call(n.u32(n.u32(e)+0xcu),{},e);
        eax=(eax&~0xffu)|n.u8(o+0x318cu);
        if(eax&0xffu)return true;
        eax=(eax&~0xffu)|n.u8(o+0x4482u);
        if(eax&0xffu){eax=n.call(0x48cbb0u,{},o+0x3194u);if(eax&0xffu)eax=n.call(0x4e36f0u,{},o);}
        eax=n.call(0x48cbb0u,{},e);
        if(eax&0xffu){
            n.call(0x51bfd0u,{},o+0xf4u);
            n.call(0x4e37a0u,{},o);
            eax=n.u32(o+0x38u);
            for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(eax);){
                if(i>=3u)break;
                n.call(0x4e3930u,{},o+0x13e0u+i*0x9e4u);
                eax=n.u32(o+0x38u);++i;}}
        PcRaceCall f=k;f.eax=eax;f.ecx=o+0x3194u;eax=n.forward(n.u32(n.u32(f.ecx)+0xcu),f);return true;}
    // 4F14C0(i): the address of slot i of a paged array (pages of 32 words chained at +80,
    // allocated on demand by 5802CF(0x84)): the cursor page +8 / its index +C is reused when
    // i is past it; +0 tracks the highest index + 1.
    case 0x4f14c0u:{const std::uint32_t o=k.ecx,idx=k.args[0];
        std::uint32_t s=std::uint32_t(std::int32_t(idx)>>5);
        const std::uint32_t page=s;
        auto alloc=[&]{const std::uint32_t p=n.call(0x5802cfu,{0x84u});if(p){n.p32(p+0x80u,0);return p;}return 0u;};
        if(!n.u32(o+4u)){const std::uint32_t p=alloc();n.p32(o+4u,p);n.p32(o+8u,p);}
        const std::uint32_t c=n.u32(o+0xcu);
        std::uint32_t a;
        if(std::int32_t(s)>=std::int32_t(c)){a=n.u32(o+8u);s-=c;}else a=n.u32(o+4u);
        for(;s;--s){const std::uint32_t b=a+0x80u;a=n.u32(b);if(!a){a=alloc();n.p32(b,a);}}
        if(std::int32_t(idx)>=std::int32_t(n.u32(o)))n.p32(o,idx+1u);
        n.p32(o+8u,a);n.p32(o+0xcu,page);
        eax=a+(idx&0x1fu)*4u;return true;}
    // 4E5B20 / 4E5590: constructors. 4E5B20: the 48F480 base, vtable 5CDEF0, the window +34,
    // eight list pairs +12EC / +17EC (5816BD), +12E4 = 0, +8 = 0x2A, 84B344 = -1. 4E5590:
    // the base, vtable 5CDD9C, the lists +34, +D4, +174, the text +224, the box +6B0, the
    // window +6F0, the menu +19A4 (468E40). EAX: it.
    case 0x4e5b20u:{const std::uint32_t o=k.ecx;
        n.call(0x48f480u,{},o);n.p32(o,0x5cdef0u);
        n.call(0x48c490u,{},o+0x34u);
        n.call(0x5816bdu,{o+0x12ecu,0xa0u,8u,0x465160u,0x465250u});
        n.call(0x5816bdu,{o+0x17ecu,0xa0u,8u,0x465160u,0x465250u});
        n.p8(o+0x12e4u,0);n.p32(o+8u,0x2au);eax=o;n.p32(0x84b344u,0xffffffffu);return true;}
    case 0x4e5590u:{const std::uint32_t o=k.ecx;
        n.call(0x48f480u,{},o);n.p32(o,0x5cdd9cu);
        for(std::uint32_t m:{0x34u,0xd4u,0x174u})n.call(0x465160u,{},o+m);
        n.call(0x48e590u,{},o+0x224u);n.call(0x4ed950u,{},o+0x6b0u);
        n.call(0x48c490u,{},o+0x6f0u);n.call(0x468e40u,{},o+0x19a4u);
        eax=o;return true;}
    // 4DE7B0: the result window +38 opened with the message of the mode 830BF4 (0x23E for 6 /
    // 7, 0x240 for 8, else 0x242) (48D0C0("", text, 1, [6961F4..696200], 0xE, 0)), the hint
    // 0x210, 48CEF0(1, 0); +34 = 0, 440930, +12E8 = 1. AL = 1.
    case 0x4de7b0u:{const std::uint32_t o=k.ecx,e=o+0x38u;
        const std::int32_t v=std::int32_t(n.u32(0x830bf4u));
        const std::uint32_t t=n.call(0x465eb0u,{v<6?0x242u:v<=7?0x23eu:v==8?0x240u:0x242u});
        n.call(n.u32(n.u32(e)+4u),{},e);
        n.call(0x48d0c0u,{0x6255d5u,t,1u,n.u32(0x6961f4u),n.u32(0x6961f8u),n.u32(0x6961fcu),n.u32(0x696200u),0xeu,0u},e);
        n.call(0x48cbc0u,{n.call(0x465eb0u,{0x210u})},e);
        n.call(0x48cef0u,{1u,0u},e);
        n.p32(o+0x34u,0);
        eax=(n.call(0x440930u,{})&~0xffu)|1u;
        n.p8(o+0x12e8u,1u);return true;}
    // 4EB910: the screen opens (48D6D0), its window +960 reset (vtable +4), +1C05 = 1, the
    // window opened with the message 0x26A over the text 0x422 formatted (5802DD(buffer,
    // 626468, text)) (48D0C0(title, buffer, 1, [6A0A24..6A0A30], 0x11, 0)), the hint 0x210,
    // 48CEF0(1, 0). AL = 1.
    case 0x4eb910u:{const std::uint32_t o=k.ecx,w=o+0x960u;
        FrameGuardN fg(n,0x100u);const std::uint32_t L=fg.at;
        n.call(0x48d6d0u,{},o);
        n.call(n.u32(n.u32(w)+4u),{},w);
        n.p8(o+0x1c05u,1u);
        n.call(0x5802ddu,{L,0x626468u,n.call(0x465eb0u,{0x422u})});
        const std::uint32_t a=n.u32(0x6a0a24u),b=n.u32(0x6a0a28u),c=n.u32(0x6a0a2cu),d=n.u32(0x6a0a30u);
        n.call(0x48d0c0u,{n.call(0x465eb0u,{0x26au}),L,1u,a,b,c,d,0x11u,0u},w);
        n.call(0x48cbc0u,{n.call(0x465eb0u,{0x210u})},w);
        eax=(n.call(0x48cef0u,{1u,0u},w)&~0xffu)|1u;return true;}
    // 4E62F0: the destructor: vtable 5CDF20, the list +1FE4 (4690A0), the window +D20, twelve
    // entries +68C (58165D with 49A650), the text +110, the list +70, the box +34; the
    // 48F4D0 base (inline).
    case 0x4e62f0u:{const std::uint32_t o=k.ecx;n.p32(o,0x5cdf20u);
        n.call(0x4690a0u,{},o+0x1fe4u);n.call(0x48c520u,{},o+0xd20u);
        n.call(0x58165du,{o+0x68cu,0x8cu,0xcu,0x49a650u});
        n.call(0x48e630u,{},o+0x110u);n.call(0x465250u,{},o+0x70u);
        eax=n.call(0x4edab0u,{},o+0x34u);n.p32(o,0x5c18c8u);return true;}
    // 4DB270: the five entries of the model +44 added (51E140(5, i, 0, 0, 0, 0, 1, i, 0, 1, 0,
    // -1); in mode 5 the slots 65F0C0 (stride 0x40) numbered from +38 + 1) and closed, the
    // caption +26204 written (48EE80(caption, text 0x343, [672E00])); a pending reset
    // (672DF8, cleared) sets +38 to [65F0C0] - 1 (0 when 65F0D4 is -1).
    case 0x4db270u:{const std::uint32_t o=k.ecx,m=o+0x44u;
        for(std::uint32_t i=0;i<5u;++i){
            if(n.u8(o+0x26161u)==5u)n.p32(0x65f0c0u+i*0x40u,n.u32(o+0x38u)+i+1u);
            n.call(0x51e140u,{5u,i,0u,0u,0u,0u,1u,i,0u,1u,0u,0xffffffffu},m);}
        n.call(0x51f280u,{0u,0u,1u},m);
        const std::uint32_t t=n.call(0x465eb0u,{0x343u});
        eax=n.call(0x48ee80u,{o+0x26204u,t,n.u32(0x672e00u)});
        eax=(eax&~0xffu)|n.u8(0x672df8u);
        if(!(eax&0xffu))return true;
        const std::uint32_t c=n.u32(0x65f0d4u);
        n.p8(0x672df8u,0);
        n.p32(o+0x38u,c!=0xffffffffu?n.u32(0x65f0c0u)-1u:0u);
        return true;}
    // 4DD990(i): the list +4AC rebuilt with the sprite 5CD8F0[i] (465860(its three words, 5,
    // 0, 0, 0, 1, 1, 1, 0)) and closed; for i = 8 also the badge +22C (0x440076 frames 2..2,
    // 4, at (-84, 110)); then 4249F0(1).
    case 0x4dd990u:{const std::uint32_t o=k.ecx,s=o+0x4acu,i=k.args[0],a=i*12u;
        n.call(0x465250u,{},s);
        n.call(0x465860u,{n.u32(a+0x5cd8f0u),n.u32(a+0x5cd8f4u),n.u32(a+0x5cd8f8u),5u,0u,0u,0u,0x3f800000u,0x3f800000u,0x3f800000u,0u},s);
        n.call(0x465970u,{},s);
        if(i==8u){const std::uint32_t b=o+0x22cu;
            n.call(0x465250u,{},b);
            n.call(0x465860u,{0x440076u,2u,2u,4u,0u,0xc2a80000u,0x42dc0000u,0x3f800000u,0x3f800000u,0x3f800000u,0u},b);
            n.call(0x465970u,{},b);}
        eax=n.call(0x4249f0u,{1u});return true;}
    // 4E5640: the destructor of 4E5590: vtable 5CDD9C, the menu +19A4 (4690A0), the window
    // +6F0, the box +6B0, the text +224, the lists +174, +D4, +34; the 48F4D0 base (inline).
    case 0x4e5640u:{const std::uint32_t o=k.ecx;n.p32(o,0x5cdd9cu);
        n.call(0x4690a0u,{},o+0x19a4u);n.call(0x48c520u,{},o+0x6f0u);n.call(0x4edab0u,{},o+0x6b0u);
        n.call(0x48e630u,{},o+0x224u);n.call(0x465250u,{},o+0x174u);n.call(0x465250u,{},o+0xd4u);
        eax=n.call(0x465250u,{},o+0x34u);n.p32(o,0x5c18c8u);return true;}
    // 4E33A0 / 4E4430: list screen destructors: vtable 5CDD20 / 5CDD84, the box +4444 / +4454,
    // the caption +3194, the three rows +13E0 (58165D with 4E3320 / 4E43B0), the window +130,
    // the model +F4 (51BF10), the three models +40 (58165D with 51BF10); the 48F4D0 base.
    case 0x4e33a0u:case 0x4e4430u:{const std::uint32_t o=k.ecx;const bool a=k.pc==0x4e33a0u;
        n.p32(o,a?0x5cdd20u:0x5cdd84u);
        n.call(0x4edab0u,{},o+(a?0x4444u:0x4454u));
        n.call(0x48c520u,{},o+0x3194u);
        n.call(0x58165du,{o+0x13e0u,0x9e4u,3u,a?0x4e3320u:0x4e43b0u});
        n.call(0x48c520u,{},o+0x130u);
        n.call(0x51bf10u,{},o+0xf4u);
        eax=n.call(0x58165du,{o+0x40u,0x3cu,3u,0x51bf10u});
        n.p32(o,0x5c18c8u);return true;}
    // 4E7130: the twelve option values (lists +59C, stride 0x14) saved to 84B370 when +1FE2,
    // else restored from it (after 48F930 on 659930), the name 84B3A0 copied to +1FD0 (16
    // characters, 581780), 4E6C80, the list +650 set to [84B394].
    case 0x4e7130u:{const std::uint32_t o=k.ecx;
        if(n.u8(o+0x1fe2u)){
            for(std::uint32_t i=0;i<12u;++i){eax=n.call(0x4461c0u,{},o+0x59cu+i*0x14u);n.p32(0x84b370u+i*4u,eax);}
            return true;}
        n.call(0x48f930u,{},0x659930u);
        for(std::uint32_t i=0;i<12u;++i)n.call(0x4461e0u,{n.u32(0x84b370u+i*4u)},o+0x59cu+i*0x14u);
        if(n.u8(0x84b3a0u))n.call(0x581780u,{o+0x1fd0u,0x84b3a0u,0x10u});
        else n.p8(o+0x1fd0u,0);
        n.call(0x4e6c80u,{},o);
        eax=n.call(0x4461e0u,{n.u32(0x84b394u)},o+0x650u);return true;}
    // 4E3A00(i): a ranking row (when +9E0 is set) filled from the record 830E0C + i * 0xB8:
    // its twelve flag bytes (+1C, +20..+2A) to +918.., its name written (48EE80(row, name)).
    // AL: 1, else 0.
    case 0x4e3a00u:{const std::uint32_t o=k.ecx;
        if(!n.u8(o+0x9e0u)){eax=k.eax&~0xffu;return true;}
        const std::uint32_t e=k.args[0]*0xb8u;
        n.p8(o+0x918u,n.u8(e+0x830e28u));
        for(std::uint32_t i=0;i<11u;++i)n.p8(o+0x919u+i,n.u8(e+0x830e2cu+i));
        eax=(n.call(0x48ee80u,{o,n.u32(e+0x830e0cu)})&~0xffu)|1u;return true;}
    // 4E3870: a ranking row reset: a layout (48D570) with style 9 / 10 and colour 0xFF3F474A
    // (vtable +4, then 48F2D0(layout)), its flag bytes +918..+923 and the floats +924 / +928
    // cleared, +9E0 = 1.
    // 48F2D0(style): the text box prints the style's text (48EE80(this, style)), then takes its
    // layout: +45C = style +408, the box +460..+46C = style +40C..+418 (+4D = 1 when it has a width
    // and a height), +450 / +474 / +454 / +47C / +478 / +470 = style +400 / +420 / +404 / +428 /
    // +424 / +41C, the position 48E510(style +42C, +430), +480 = style +434. EAX: 48E510's.
    case 0x48f2d0u:{const std::uint32_t o=k.ecx,st=k.args[0];
        n.call(0x48ee80u,{o,st});
        n.p32(o+0x45cu,n.u32(st+0x408u));
        for(std::uint32_t q=0;q<16u;q+=4u)n.p32(o+0x460u+q,n.u32(st+0x40cu+q));
        if(std::int32_t(n.u32(o+0x468u)-n.u32(o+0x460u))>0&&std::int32_t(n.u32(o+0x46cu)-n.u32(o+0x464u))>0)n.p8(o+0x4du,1u);
        n.p32(o+0x450u,n.u32(st+0x400u));n.p32(o+0x474u,n.u32(st+0x420u));n.p32(o+0x454u,n.u32(st+0x404u));
        n.p32(o+0x47cu,n.u32(st+0x428u));n.p32(o+0x478u,n.u32(st+0x424u));n.p8(o+0x470u,n.u8(st+0x41cu));
        eax=n.call(0x48e510u,{n.u32(st+0x42cu),n.u32(st+0x430u)},o);
        n.p32(o+0x480u,n.u32(st+0x434u));return true;}
    // 535EF0(this): EAX = this + 4.
    case 0x535ef0u:eax=k.ecx+4u;return true;
    case 0x4e3870u:{const std::uint32_t o=k.ecx;
        FrameGuardN fg(n,0x438u);const std::uint32_t L=fg.at;
        n.call(0x48d570u,{},L);
        const std::uint32_t vt=n.u32(o);
        n.p8(L,0);n.p32(L+0x400u,9u);n.p32(L+0x404u,0xau);n.p8(L+0x41cu,0);n.p32(L+0x420u,0xff3f474au);
        n.call(n.u32(vt+4u),{},o);
        eax=n.call(0x48f2d0u,{L},o);
        for(std::uint32_t i=0;i<12u;++i)n.p8(o+0x918u+i,0);
        n.pf(o+0x924u,0.f);n.pf(o+0x928u,0.f);n.p8(o+0x9e0u,1u);return true;}
    // 4D9360: the five entries of the model +33C added (51E140(0, +271E0 + i, 0, 0, 0, 0, 1,
    // i, 0, 1, 0, -1); in mode 5 the slots 65F0C0 numbered from +271E0 + 1) and closed, the
    // caption +264FC written (48EE80(caption, text 0x343, [672E00])); a pending reset
    // (672DF8, cleared) sets +271E0 to [65F0C0] - 1 (0 when 65F0D4 is -1).
    case 0x4d9360u:{const std::uint32_t o=k.ecx,m=o+0x33cu;
        for(std::uint32_t i=0;i<5u;++i){
            if(n.u8(o+0x26459u)==5u)n.p32(0x65f0c0u+i*0x40u,n.u32(o+0x271e0u)+i+1u);
            n.call(0x51e140u,{0u,n.u32(o+0x271e0u)+i,0u,0u,0u,0u,1u,i,0u,1u,0u,0xffffffffu},m);}
        n.call(0x51f280u,{0u,0u,1u},m);
        const std::uint32_t t=n.call(0x465eb0u,{0x343u});
        eax=n.call(0x48ee80u,{o+0x264fcu,t,n.u32(0x672e00u)});
        eax=(eax&~0xffu)|n.u8(0x672df8u);
        if(!(eax&0xffu))return true;
        const std::uint32_t c=n.u32(0x65f0d4u);
        n.p8(0x672df8u,0);
        if(c!=0xffffffffu){eax=n.u32(0x65f0c0u)-1u;n.p32(o+0x271e0u,eax);}
        else n.p32(o+0x271e0u,0);
        return true;}
    // 514700(set): the +10 lights of the set (records +1C, stride 0x350) not masked by
    // 712E44 drawn: 409EF0, 40A220(record), the turns 4493A0(ECX = [712E40] / [8577D0]) *
    // [628254] (40A410 / 40A3E0), 40A290(0, 0, [712E3C]), 40A360(0.1, 0.1, 0.2),
    // 405360(0, 1, 0, 0, -1, 0), 40A010.
    case 0x514700u:{const std::uint32_t p=k.args[0];
        std::uint32_t rec=n.u32(p+0x1cu);
        eax=k.eax;
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(std::int16_t(n.u16(p+0x10u)));++i,rec+=0x350u){
            eax=1u<<(i&31u);
            if(n.u32(0x712e44u)&eax)continue;
            n.call(0x409ef0u,{});
            n.call(0x40a220u,{rec});
            const float a=st(X87(ffrom(n.call(0x4493a0u,{},n.u16(0x712e40u))))*X87(n.f32(0x628254u)));
            n.call(0x40a410u,{fbits(a)});
            const float b=st(X87(ffrom(n.call(0x4493a0u,{},n.u16(0x8577d0u))))*X87(n.f32(0x628254u)));
            n.call(0x40a3e0u,{fbits(b)});
            n.call(0x40a290u,{0u,0u,n.u32(0x712e3cu)});
            n.call(0x40a360u,{0x3dcccccdu,0x3dcccccdu,0x3e4ccccdu});
            n.call(0x405360u,{0u,1u,0u,0u,0xffffffffu,0u});
            eax=n.call(0x40a010u,{});}
        return true;}
    // 4DFD10: the name entry boxes placed: 697D74 = the window +780 left (48CAF0) + [5CDB5C];
    // the name box +1A30 at (0x150, it) and the code box +1ABC at (0x150, it + [628074])
    // (4EDCC0, 4EDB90); the code box shows the code +1B58 masked with '#'.
    case 0x4dfd10u:{const std::uint32_t o=k.ecx;
        FrameGuardN fg(n,0x10u);const std::uint32_t B=fg.at+4u;   // the 12-byte buffer
        // 48CAF0 inline: fild of +12AC, kept exact by the x87 until the store.
        const float x=st(X87(std::int32_t(n.u32(o+0x780u+0x12acu)))+X87(n.f32(0x5cdb5cu)));
        n.pf(0x697d74u,x);
        n.call(0x4edcc0u,{0x150u,ftol(X87(n.f32(0x697d74u)))},o+0x1a30u);
        n.call(0x4edb90u,{},o+0x1a30u);
        const std::uint32_t y=ftol(X87(n.f32(0x697d74u))+X87(n.f32(0x628074u)));
        n.call(0x4edcc0u,{0x150u,y},o+0x1abcu);
        const std::uint32_t s=o+0x1b58u;
        n.call(0x581780u,{B,s,8u});
        auto len=[&]{std::uint32_t l=0;while(n.u8(s+l))++l;return l;};
        if(len())for(std::uint32_t c=0;c<len();++c)n.p8(B+c,0x23u);
        n.call(0x4edcf0u,{B},o+0x1abcu);
        eax=n.call(0x4edb90u,{},o+0x1abcu);return true;}
    // 4E00A0(key): the name entry keys (the table 4E0150): edit the name / code field (the
    // one being typed, through the keyboard +74: 468750(field, 16 / 8), the name box +1A30
    // updated when 4EDDB0 accepts it), clear the field being typed (4DFDE0 / 4DFE10) and
    // close the keyboard (both flags cleared, 468D70(0)).
    case 0x4e00a0u:{const std::uint32_t o=k.ecx,a=k.args[0];
        eax=a;
        const std::uint32_t t=a<=5u?n.u32(0x4e0150u+a*4u):0x4e012au;
        auto close=[&]{n.p8(o+0x1b61u,0);n.p8(o+0x1b62u,0);eax=n.call(0x468d70u,{0u},o+0x74u);};
        if(t==0x4e00b3u){
            eax=(eax&~0xffu)|n.u8(o+0x1b61u);
            if(eax&0xffu)eax=n.call(0x4dfde0u,{},o);
            else{eax=(eax&~0xffu)|n.u8(o+0x1b62u);if(eax&0xffu)eax=n.call(0x4dfe10u,{},o);}
            close();}
        else if(t==0x4e00d7u)close();
        else if(t==0x4e00f3u){
            eax=(eax&~0xffu)|n.u8(o+0x1b61u);
            if(eax&0xffu){const std::uint32_t p=o+0x1b48u;
                n.call(0x468750u,{p,0x10u},o+0x74u);
                eax=n.call(0x4eddb0u,{p},o+0x1a30u);
                if(eax)eax=n.call(0x4edcf0u,{p},o+0x1a30u);}
            else{eax=(eax&~0xffu)|n.u8(o+0x1b62u);if(eax&0xffu)eax=n.call(0x468750u,{o+0x1b58u,8u},o+0x74u);}}
        else if(t!=0x4e012au)throw std::logic_error("bulk native 4E00A0: unknown jump table target");
        return true;}
    // 4E6220: the options screen constructor: the 48F480 base, vtable 5CDF20, the box +34,
    // the list +70, the text +110, twelve entries +68C (5816BD with 570AC0 / 49A650), the
    // window +D20, the menu +1FE4 (468E40); +26F0, +1FE1..+1FE3 = 0, +8 = 0x19. EAX: it.
    case 0x4e6220u:{const std::uint32_t o=k.ecx;
        n.call(0x48f480u,{},o);n.p32(o,0x5cdf20u);
        n.call(0x4ed950u,{},o+0x34u);n.call(0x465160u,{},o+0x70u);n.call(0x48e590u,{},o+0x110u);
        n.call(0x5816bdu,{o+0x68cu,0x8cu,0xcu,0x570ac0u,0x49a650u});
        n.call(0x48c490u,{},o+0xd20u);n.call(0x468e40u,{},o+0x1fe4u);
        n.p8(o+0x26f0u,0);n.p8(o+0x1fe2u,0);n.p8(o+0x1fe1u,0);n.p8(o+0x1fe3u,0);
        n.p32(o+8u,0x19u);eax=o;return true;}
    // 4E3930: a ranking row drawn (when +9E0): placed at (+924 + [628138], +928) (48E530),
    // vtable +C, the text style (42CA60(9), 42CCB0(10), 42CCA0(0xFF3F474A), 42C360(2)) at
    // (+924 + [5CDD38], +928 + [6280B0]) (42CC00), and when +918 the mark 0x47E (+919) or
    // 0x471 (42CDD0).
    case 0x4e3930u:{const std::uint32_t o=k.ecx;
        eax=(k.eax&~0xffu)|n.u8(o+0x9e0u);
        if(!(eax&0xffu))return true;
        auto cvtt=[](float p){return p>=-2147483648.f&&p<2147483648.f?std::uint32_t(std::int32_t(p)):0x80000000u;};
        n.call(0x48e530u,{fbits(n.f32(o+0x924u)+n.f32(0x628138u)),n.u32(o+0x928u)},o);
        n.call(n.u32(n.u32(o)+0xcu),{},o);
        n.call(0x42ca60u,{9u});n.call(0x42ccb0u,{0xau});n.call(0x42cca0u,{0xff3f474au});n.call(0x42c360u,{2u});
        const std::uint32_t y=cvtt(n.f32(o+0x928u)+n.f32(0x6280b0u)),x=cvtt(n.f32(o+0x924u)+n.f32(0x5cdd38u));
        eax=n.call(0x42cc00u,{x,y});
        eax=(eax&~0xffu)|n.u8(o+0x918u);
        if(!(eax&0xffu))return true;
        eax=n.call(0x42cdd0u,{n.call(0x465eb0u,{n.u8(o+0x919u)?0x47eu:0x471u})});return true;}
    // 4E37A0 / 4E48A0: up to three of the +38 row icons (+40, stride 0x3C) set: 0x2C01BC for
    // the selected row (+34 - +3C), 0x2C01BD for an empty row (its four flags at +1D02.. /
    // +1D01.. clear), else 0x2C0209 (51BF50(id, 9, 0, x, y, -1) at 5CDCE0 / 5CDD44[i], then
    // 51BFD0).
    case 0x4e37a0u:case 0x4e48a0u:{const std::uint32_t o=k.ecx;const bool a=k.pc==0x4e37a0u;
        const std::uint32_t tbl=a?0x5cdce0u:0x5cdd44u;
        eax=n.u32(o+0x38u);
        for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(eax);){
            if(i>=3u)break;
            const std::uint32_t m=o+0x40u+i*0x3cu,b=o+(a?0x1d03u:0x1d02u)+i*0x9e4u;
            std::uint32_t id;
            if(i==n.u32(o+0x34u)-n.u32(o+0x3cu))id=0x2c01bcu;
            else if(!n.u8(b-1u)&&!n.u8(b)&&!n.u8(b-5u)&&!n.u8(b-4u))id=0x2c01bdu;
            else id=0x2c0209u;
            n.call(0x51bf50u,{id,9u,0u,n.u32(tbl+i*8u),n.u32(tbl+i*8u+4u),0xffffffffu},m);
            n.call(0x51bfd0u,{},m);
            eax=n.u32(o+0x38u);++i;}
        return true;}
    // 4CFA70: the five entries of the model +3DC added (51E140(6, +27280 + i, 0, 0, 0, 0, 1,
    // i, 0, 1, 0, -1)) and closed, the caption +2659C written (48EE80(caption, text 0x343,
    // [672E00])); a pending reset (672DF8, cleared) sets +27280 to [65F0C0] - 1 (0 when
    // 65F0D4 is -1).
    case 0x4cfa70u:{const std::uint32_t o=k.ecx,m=o+0x3dcu;
        for(std::uint32_t i=0;i<5u;++i)n.call(0x51e140u,{6u,n.u32(o+0x27280u)+i,0u,0u,0u,0u,1u,i,0u,1u,0u,0xffffffffu},m);
        n.call(0x51f280u,{0u,0u,1u},m);
        const std::uint32_t t=n.call(0x465eb0u,{0x343u});
        eax=n.call(0x48ee80u,{o+0x2659cu,t,n.u32(0x672e00u)});
        eax=(eax&~0xffu)|n.u8(0x672df8u);
        if(!(eax&0xffu))return true;
        const std::uint32_t c=n.u32(0x65f0d4u);
        n.p8(0x672df8u,0);
        if(c!=0xffffffffu){eax=n.u32(0x65f0c0u)-1u;n.p32(o+0x27280u,eax);}
        else n.p32(o+0x27280u,0);
        return true;}
    // 4E5800: the help window +34 reopened (+12E4 = 0, vtable +4) with the message 0x39F
    // (48D0C0(text, "", 0, [69A8C8], [69A8D0], [69A8D4], [69A8D8], 0xB, 0)) and faded in
    // (48CB00([69A8CC], [69A8D0], 0.15)); +4 = 0x21, the text +12EC laid out (48D970(69A838,
    // 1, 10, 9, 0, 0x60, 0, 0), 48E390(0..4)), +1764 = 0. AL = 1.
    case 0x4e5800u:{const std::uint32_t o=k.ecx,e=o+0x34u,s=o+0x12ecu;
        const std::uint32_t vt=n.u32(e);
        n.p8(o+0x12e4u,0);
        n.call(n.u32(vt+4u),{},e);
        const std::uint32_t a=n.u32(0x69a8d8u),b=n.u32(0x69a8d4u),c=n.u32(0x69a8d0u),d=n.u32(0x69a8c8u);
        n.call(0x48d0c0u,{n.call(0x465eb0u,{0x39fu}),0x6255d5u,0u,d,c,b,a,0xbu,0u},e);
        n.call(0x48cb00u,{n.u32(0x69a8ccu),n.u32(0x69a8d0u),0x3e19999au},e);
        n.p32(o+4u,0x21u);
        n.call(0x48d970u,{0x69a838u,1u,0xau,9u,0u,0x60u,0u,0u},s);
        for(std::uint32_t i=0;i<5u;++i)eax=n.call(0x48e390u,{i},s);
        n.p32(o+0x1764u,0);eax=(eax&~0xffu)|1u;return true;}
    // 4E7980: the scrolling list of 0x42 rows (+38, stride 0x48C): rows from [69C6A8] - +34 *
    // [69C6A4] (whole pixels) spaced [69C6A4]; those inside (-step, [6280DC]] are placed (48E530(75,
    // y)), coloured (selected +34: 0xFF80FFFF, else 0xFF808080; 48EF30) and told vtable +C;
    // then the cursor +12C50 told vtable +C when +130E4 (a tail jump).
    case 0x4e7980u:{const std::uint32_t o=k.ecx;
        auto cvtt=[](float p){return p>=-2147483648.f&&p<2147483648.f?std::uint32_t(std::int32_t(p)):0x80000000u;};
        float x1=n.f32(0x69c6a4u);
        eax=cvtt(n.f32(0x69c6a8u)-float(std::int32_t(n.u32(o+0x34u)))*x1);
        const float base=float(std::int32_t(eax));
        for(std::uint32_t i=0;i<0x42u;++i){
            const std::uint32_t s=o+0x38u+i*0x48cu;
            const float y=float(std::int32_t(i))*x1+base;
            if(0.f-x1>=y||y>n.f32(0x6280dcu))continue;
            n.call(0x48e530u,{0x42960000u,fbits(y)},s);
            n.call(0x48ef30u,{i==n.u32(o+0x34u)?0xff80ffffu:0xff808080u},s);
            eax=n.call(n.u32(n.u32(s)+0xcu),{},s);
            x1=n.f32(0x69c6a4u);}
        eax=(eax&~0xffu)|n.u8(o+0x130e4u);
        if(!(eax&0xffu))return true;
        PcRaceCall f=k;f.ecx=o+0x12c50u;f.eax=n.u32(f.ecx);eax=n.forward(n.u32(f.eax+0xcu),f);return true;}
    // 4E3AC0 / 4E4C60: list screen constructors: the 48F480 base, vtable 5CDD20 / 5CDD84,
    // three models +40 (5816BD with 51C000 / 51BF10), the model +F4, the window +130, three
    // rows +13E0 (4E32A0 / 4E4330 and their destructors), the caption +3194, the box +4444 /
    // +4454; +8 = 0x20 / 0x21, +318C = 0, +3190 = 2. EAX: it.
    case 0x4e3ac0u:case 0x4e4c60u:{const std::uint32_t o=k.ecx;const bool a=k.pc==0x4e3ac0u;
        n.call(0x48f480u,{},o);n.p32(o,a?0x5cdd20u:0x5cdd84u);
        n.call(0x5816bdu,{o+0x40u,0x3cu,3u,0x51c000u,0x51bf10u});
        n.call(0x51c000u,{},o+0xf4u);n.call(0x48c490u,{},o+0x130u);
        n.call(0x5816bdu,{o+0x13e0u,0x9e4u,3u,a?0x4e32a0u:0x4e4330u,a?0x4e3320u:0x4e43b0u});
        n.call(0x48c490u,{},o+0x3194u);n.call(0x4ed950u,{},o+(a?0x4444u:0x4454u));
        n.p32(o+8u,a?0x20u:0x21u);n.p8(o+0x318cu,0);n.p32(o+0x3190u,2u);eax=o;return true;}
    // 4ECA10: the free-run choices applied: the car (list +16EC into +34, clamped to +AC) and
    // its colour (+171C into +B0, clamped to +128) (48B130 / 48B150), the transmission
    // (48B190: 1 when 84B390 and 84B394 are 1, or 48B140() >= 15 otherwise), the music
    // (+1704, 48B170) and the course (+1734 into +12C, clamped to +1A4; 68F370 -> 48B1D0).
    case 0x4eca10u:{const std::uint32_t o=k.ecx;
        std::uint32_t a=n.call(0x446080u,{},o+0x16ecu),b=n.call(0x446080u,{},o+0x171cu);
        if(std::int32_t(a)<0||std::int32_t(a)>=std::int32_t(n.u32(o+0xacu)))a=0;
        if(std::int32_t(b)<0||std::int32_t(b)>=std::int32_t(n.u32(o+0x128u)))b=0;
        n.call(0x48b130u,{n.u8(o+a*4u+0x34u)});
        std::uint32_t f;
        if(n.u32(0x84b390u)==1u)f=n.u32(0x84b394u)==1u?1u:0u;
        else f=std::int8_t(n.call(0x48b140u,{}))>=0xf?1u:0u;
        n.call(0x48b190u,{f});
        n.call(0x48b150u,{n.u8(o+b*4u+0xb0u)});
        n.call(0x48b170u,{n.call(0x446080u,{},o+0x1704u)});
        std::uint32_t c=n.call(0x446080u,{},o+0x1734u);
        if(std::int32_t(c)<0||std::int32_t(c)>=std::int32_t(n.u32(o+0x1a4u)))c=0;
        eax=n.call(0x48b1d0u,{n.u8(n.u32(o+c*4u+0x12cu)*4u+0x68f370u)});return true;}
    // 4EC850 / 4EC930: the free-run menu row +1A8 stepped left / right (446010 / 446050 on its
    // list +16EC + row * 0x18); row 0 (the car) refreshes the choices (4EC470) and the car
    // name box +15AC (4EDAF0(name 0x1C9 + colour, [6A1E94], the window +1E4 bottom (48CAE0) +
    // [5CED00], [6A1E80], 0xFF3F474A)); row 2 keeps the colour in +297C; then 4EC2D0(row).
    case 0x4ec850u:case 0x4ec930u:{const std::uint32_t o=k.ecx;
        n.call(k.pc==0x4ec850u?0x446010u:0x446050u,{},n.u32(o+0x1a8u)*0x18u+o+0x16ecu);
        const std::uint32_t row=n.u32(o+0x1a8u);
        if(row==0){
            n.call(0x4ec470u,{},o);
            n.call(0x446080u,{},o+0x16ecu);
            const std::uint32_t e=n.call(0x446080u,{},o+0x171cu);
            n.call(0x446080u,{},o+0x1734u);
            const std::uint32_t c=n.u32(0x6a1e80u);
            // 48CAE0 inline (x87).
            const std::uint32_t x=ftol(X87(n.f32(o+0x1e4u+0x1284u))+X87(n.f32(0x5c1858u))+X87(n.f32(0x5ced00u)));
            const float yf=n.f32(0x6a1e94u);
            const std::uint32_t y=yf>=-2147483648.f&&yf<2147483648.f?std::uint32_t(std::int32_t(yf)):0x80000000u;
            const std::uint32_t t=n.call(0x465eb0u,{n.u32(o+e*4u+0xb0u)+0x1c9u});
            n.call(0x4edaf0u,{t,y,x,c,0xff3f474au},o+0x15acu);}
        else if(row==2u){const std::uint32_t r=n.call(0x446080u,{},o+0x171cu);n.p8(o+0x297cu,n.u8(o+r*4u+0xb0u));}
        eax=n.call(0x4ec2d0u,{n.u32(o+0x1a8u)},o);return true;}
    // 4E3610: the caption box +4444 laid out from the caption +3194: its text (4ECFB0(6991D8,
    // the 48CA90(1, 0, 0) width)), styles 4ED9B0(6 / 10 / 8, 0), 4ED8C0(12), 4ED880(17), placed
    // (4ED8A0(48CAD0(), 48CAE0() + [5B4438])), 4ED360(1), 4ED360(2), 4ED8D0; the caption's
    // width set to the box's (4ED810) * [628074], at least [5CDB5C] (48CAC0).
    case 0x4e3610u:{const std::uint32_t o=k.ecx,e=o+0x3194u,b=o+0x4444u;
        auto cvtt=[](float p){return p>=-2147483648.f&&p<2147483648.f?std::uint32_t(std::int32_t(p)):0x80000000u;};
        const std::uint32_t w=n.call(0x48ca90u,{},e);
        n.call(0x4ecfb0u,{0x6991d8u,fbits(float(std::int32_t(w))),1u,0u,0u},b);
        n.call(0x4ed9b0u,{6u,0u},b);n.call(0x4ed9b0u,{0xau,0u},b);n.call(0x4ed9b0u,{8u,0u},b);
        n.call(0x4ed8c0u,{0xcu},b);n.call(0x4ed880u,{0x41880000u},b);
        // 48CAE0 / 48CAD0 inline (x87).
        const float y=st(X87(n.f32(e+0x1284u))+X87(n.f32(0x5c1858u))+X87(n.f32(0x5b4438u)));
        const float x=st(X87(n.f32(e+0x1280u))+X87(n.f32(0x628074u)));
        n.call(0x4ed8a0u,{fbits(x),fbits(y)},b);
        n.call(0x4ed360u,{1u},b);n.call(0x4ed360u,{2u},b);n.call(0x4ed8d0u,{},b);
        float v=float(std::int32_t(cvtt(float(std::int32_t(n.call(0x4ed810u,{},b)))*n.f32(0x628074u))));
        const float lo=n.f32(0x5cdb5cu);
        if(!(v>lo))v=lo;
        eax=n.call(0x48cac0u,{cvtt(v)},e);return true;}
    // 4E4A70: a ranking row drawn (when +9E0), as 4E3930, with the mark 0x289 (+918 and +919),
    // 0x47E (+918) or 0x471.
    case 0x4e4a70u:{const std::uint32_t o=k.ecx;
        eax=(k.eax&~0xffu)|n.u8(o+0x9e0u);
        if(!(eax&0xffu))return true;
        auto cvtt=[](float p){return p>=-2147483648.f&&p<2147483648.f?std::uint32_t(std::int32_t(p)):0x80000000u;};
        n.call(0x48e530u,{fbits(n.f32(o+0x924u)+n.f32(0x628138u)),n.u32(o+0x928u)},o);
        n.call(n.u32(n.u32(o)+0xcu),{},o);
        n.call(0x42ca60u,{9u});n.call(0x42ccb0u,{0xau});n.call(0x42cca0u,{0xff3f474au});n.call(0x42c360u,{2u});
        const std::uint32_t y=cvtt(n.f32(o+0x928u)+n.f32(0x6280b0u)),x=cvtt(n.f32(o+0x924u)+n.f32(0x5cdd38u));
        n.call(0x42cc00u,{x,y});
        const std::uint32_t id=n.u8(o+0x918u)?(n.u8(o+0x919u)?0x289u:0x47eu):0x471u;
        eax=n.call(0x42cdd0u,{n.call(0x465eb0u,{id})});return true;}
    // 4D2010 / 4D5C10: destructors. 4D2010 (5CADE4): the texts +27854 / +273C8 (48E630),
    // 4CAE00 on +51C, the lists +470, +3D0, +330, +290, +1F0, +150, +3C. 4D5C10 (5CCBB4):
    // 43F9E0(0), 42F320(0), the list +1CAC, the box +1C6C, the window +9BC, the lists +8C0,
    // +800, +740, four entries +4AC (58165D with 49A650), the text +34 (48E490). The 48F4D0
    // base (inline).
    case 0x4d2010u:{const std::uint32_t o=k.ecx;n.p32(o,0x5cade4u);
        n.call(0x48e630u,{},o+0x27854u);n.call(0x48e630u,{},o+0x273c8u);n.call(0x4cae00u,{},o+0x51cu);
        for(std::uint32_t m:{0x470u,0x3d0u,0x330u,0x290u,0x1f0u,0x150u,0x3cu})eax=n.call(0x465250u,{},o+m);
        n.p32(o,0x5c18c8u);return true;}
    case 0x4d5c10u:{const std::uint32_t o=k.ecx;n.p32(o,0x5ccbb4u);
        n.call(0x43f9e0u,{0u});n.call(0x42f320u,{0u});
        n.call(0x465250u,{},o+0x1cacu);n.call(0x4edab0u,{},o+0x1c6cu);n.call(0x48c520u,{},o+0x9bcu);
        for(std::uint32_t m:{0x8c0u,0x800u,0x740u})n.call(0x465250u,{},o+m);
        n.call(0x58165du,{o+0x4acu,0x8cu,4u,0x49a650u});
        eax=n.call(0x48e490u,{},o+0x34u);n.p32(o,0x5c18c8u);return true;}
    // 4DF6C0(text): a message box: its window +3C reopened (vtable +4) with the text
    // (48D0C0("", text, 0, [6976BC..6976C8], 10, 0)), 48CEF0(1, 0x19); the box itself sized
    // to the window text (4ECFB0(0, 48CA90(1, 0, 0) width)), +13 = 0, placed at (48CAD0(),
    // 48CAF0() + [6281E8]) (4ED8A0), 4ED880(17), 4ED8C0(11), the buttons 0x1F1 / 0x1F2
    // (4ED160(text, 0)), 4F1CE0(1). AL = 1.
    case 0x4df6c0u:{const std::uint32_t o=k.ecx,e=o+0x3cu;
        n.call(n.u32(n.u32(e)+4u),{},e);
        n.call(0x48d0c0u,{0x6255d5u,k.args[0],0u,n.u32(0x6976bcu),n.u32(0x6976c0u),n.u32(0x6976c4u),n.u32(0x6976c8u),0xau,0u},e);
        n.call(0x48cef0u,{1u,0x19u},e);
        const std::uint32_t w=n.call(0x48ca90u,{},e);
        n.call(0x4ecfb0u,{0u,fbits(float(std::int32_t(w))),1u,0u,0u},o);
        n.p8(o+0x13u,0);
        // 48CAF0 / 48CAD0 inline (x87).
        const float y=st(X87(std::int32_t(n.u32(e+0x12acu)))+X87(n.f32(0x6281e8u)));
        const float x=st(X87(n.f32(e+0x1280u))+X87(n.f32(0x628074u)));
        n.call(0x4ed8a0u,{fbits(x),fbits(y)},o);
        n.call(0x4ed880u,{0x41880000u},o);n.call(0x4ed8c0u,{0xbu},o);
        n.call(0x4ed160u,{n.call(0x465eb0u,{0x1f1u}),0u},o);
        n.call(0x4ed160u,{n.call(0x465eb0u,{0x1f2u}),0u},o);
        eax=(n.call(0x4f1ce0u,{1u},o)&~0xffu)|1u;return true;}
    // 4D2590: the screen opens: +273C4 = 0, the text +273C8 emptied, +273C0 / +34 = 0, 493DD0
    // on 65F0C0, the model +51C reset (51C600, 51C440(1, 0)); entry modes 0, 4, 5, 6 (6 sets
    // 672DF8) -> 4D1AA0(0, 5); modes 1..3: 85B324 = (+514 set), the ten entries added
    // (51E140(7, i, 1, 4, 1, 2, 0, (short)+EC, i, 0, 0, -1)) and the model closed
    // (51F280(mode, +273C0, 0)).
    case 0x4d2590u:{const std::uint32_t o=k.ecx,m=o+0x51cu;
        n.p8(o+0x273c4u,0);
        n.call(0x48ee80u,{o+0x273c8u,0x6255d5u});
        n.p32(o+0x273c0u,0);n.p8(o+0x34u,0);
        n.call(0x493dd0u,{},0x65f0c0u);
        n.call(0x51c600u,{},m);
        eax=n.call(0x51c440u,{1u,0u},m);
        const std::uint8_t al=n.u8(o+0x26639u);
        eax=(eax&~0xffu)|al;
        if(al==0||al==4u||al==5u||al==6u){
            if(al==6u)n.p8(0x672df8u,1u);
            eax=n.call(0x4d1aa0u,{0u,5u},o);return true;}
        if(al!=1u&&al!=2u&&al!=3u)return true;
        n.p8(0x85b324u,n.u8(o+0x514u)?1u:0u);
        // The word is pushed as EBX after movsx bx: its upper half is the caller's EBX
        // (taken as 0 here; 51E140 mostly reads it as a short, some callees get the word).
        const std::uint32_t bx=std::uint16_t(std::int16_t(std::int8_t(n.u8(o+0xecu))));
        for(std::uint32_t i=0;i<10u;++i)n.call(0x51e140u,{7u,i,1u,4u,1u,2u,0u,bx,i,0u,0u,0xffffffffu},m);
        eax=n.call(0x51f280u,{std::uint32_t(n.u8(o+0x26639u)),std::uint32_t(n.u8(o+0x273c0u)),0u},m);return true;}
    // 4D1B90: the five entries of the model +51C added (51E140(7, +273C0 + i, 0, 0, 0, 0, 1,
    // i, 0, 1, 0, -1); in mode 5 the slots 65F0C0 numbered from +273C0 + 1) and closed, the
    // caption +266DC written (48EE80(caption, text 0x343, [672E00])); a pending reset
    // (672DF8, cleared) sets +273C0 to [65F0C0] - 1 (0 when 65F0D4 is -1).
    case 0x4d1b90u:{const std::uint32_t o=k.ecx,m=o+0x51cu;
        for(std::uint32_t i=0;i<5u;++i){
            if(n.u8(o+0x26639u)==5u)n.p32(0x65f0c0u+i*0x40u,n.u32(o+0x273c0u)+i+1u);
            n.call(0x51e140u,{7u,n.u32(o+0x273c0u)+i,0u,0u,0u,0u,1u,i,0u,1u,0u,0xffffffffu},m);}
        n.call(0x51f280u,{0u,0u,1u},m);
        const std::uint32_t t=n.call(0x465eb0u,{0x343u});
        eax=n.call(0x48ee80u,{o+0x266dcu,t,n.u32(0x672e00u)});
        eax=(eax&~0xffu)|n.u8(0x672df8u);
        if(!(eax&0xffu))return true;
        const std::uint32_t c=n.u32(0x65f0d4u);
        n.p8(0x672df8u,0);
        if(c!=0xffffffffu){eax=n.u32(0x65f0c0u)-1u;n.p32(o+0x273c0u,eax);}
        else n.p32(o+0x273c0u,0);
        return true;}
    // 4E6720(key): the options name field keys (the table 4E67F4): accept or cancel the
    // keyboard +1FE4 (+1FE3 = 0, 468D70(0); the name +1FD0 copied from / back to 84B3A0, 16
    // characters; +D1C = 1), or type into it while open (468750(name, 16); +D1C = 1 when its
    // length changed).
    case 0x4e6720u:{const std::uint32_t o=k.ecx,a=k.args[0],nm=o+0x1fd0u;
        eax=a;
        const std::uint32_t t=a<=5u?n.u32(0x4e67f4u+a*4u):0x4e67efu;
        auto len=[&]{std::uint32_t l=0;while(n.u8(nm+l))++l;return l;};
        if(t==0x4e6737u||t==0x4e676cu){
            n.p8(o+0x1fe3u,0);
            n.call(0x468d70u,{0u},o+0x1fe4u);
            eax=t==0x4e6737u?n.call(0x581780u,{nm,0x84b3a0u,0x10u}):n.call(0x581780u,{0x84b3a0u,nm,0x10u});
            n.p8(o+0xd1cu,1u);}
        else if(t==0x4e67a1u){
            eax=(eax&~0xffu)|n.u8(o+0x1fe3u);
            if(eax&0xffu){
                const std::uint32_t l0=len();
                n.call(0x468750u,{nm,0x10u},o+0x1fe4u);
                eax=len();
                if(eax!=std::uint32_t(std::int32_t(std::int8_t(l0))))n.p8(o+0xd1cu,1u);}}
        else if(t!=0x4e67efu)throw std::logic_error("bulk native 4E6720: unknown jump table target");
        return true;}
    // 4DD6C0: the destructor: vtable 5CD9F8, the menu +A78 (4690A0), the text +5EC, the lists
    // +54C, +4AC, +40C, +36C, +2CC, +22C, +18C, +EC, +4C; the 48F4D0 base (inline).
    case 0x4dd6c0u:{const std::uint32_t o=k.ecx;n.p32(o,0x5cd9f8u);
        n.call(0x4690a0u,{},o+0xa78u);n.call(0x48e630u,{},o+0x5ecu);
        for(std::uint32_t m:{0x54cu,0x4acu,0x40cu,0x36cu,0x2ccu,0x22cu,0x18cu,0xecu,0x4cu})eax=n.call(0x465250u,{},o+m);
        n.p32(o,0x5c18c8u);return true;}
    // 4E6620: the option list +628 refilled for the mode 4461C0(+614) (the table 4E66B0):
    // 446120(69BED0, 20 / 69BF70, 4 / 69BF90, 3 / else 69BEC0, 2, 0, 10).
    case 0x4e6620u:{const std::uint32_t o=k.ecx;
        const std::uint32_t r=n.call(0x4461c0u,{},o+0x614u);
        const std::uint32_t t=r<=3u?n.u32(0x4e66b0u+r*4u):0x4e6691u;
        std::uint32_t tbl,cnt;
        if(t==0x4e663au){tbl=0x69bed0u;cnt=0x14u;}
        else if(t==0x4e6657u){tbl=0x69bf70u;cnt=4u;}
        else if(t==0x4e6674u){tbl=0x69bf90u;cnt=3u;}
        else if(t==0x4e6691u){tbl=0x69bec0u;cnt=2u;}
        else throw std::logic_error("bulk native 4E6620: unknown jump table target");
        eax=n.call(0x446120u,{tbl,cnt,0u,0xau},o+0x628u);return true;}
    // 4E4970: a ranking row reset (with its second text +48C): a layout (48D570) with style 9 /
    // 10, colour 0xFF3F474A and the words +40C..+418 cleared, both texts reset (vtable +4) and
    // given it (48F2D0); the flags +918..+922 and the floats +924 / +928 cleared, +9E0 = 1.
    case 0x4e4970u:{const std::uint32_t o=k.ecx,t=o+0x48cu;
        FrameGuardN fg(n,0x438u);const std::uint32_t L=fg.at;
        n.call(0x48d570u,{},L);
        const std::uint32_t vt=n.u32(o);
        n.p32(L+0x40cu,0);n.p32(L+0x410u,0);n.p32(L+0x414u,0);
        n.p8(L,0);n.p32(L+0x400u,9u);n.p32(L+0x404u,0xau);n.p8(L+0x41cu,0);n.p32(L+0x420u,0xff3f474au);n.p32(L+0x418u,0);
        n.call(n.u32(vt+4u),{},o);
        n.call(n.u32(n.u32(t)+4u),{},t);
        n.call(0x48f2d0u,{L},o);
        eax=n.call(0x48f2d0u,{L},t);
        for(std::uint32_t i=0;i<11u;++i)n.p8(o+0x918u+i,0);
        n.pf(o+0x924u,0.f);n.pf(o+0x928u,0.f);n.p8(o+0x9e0u,1u);return true;}
    // 4CA300: a destructor body: the lists +13AC, +130C, +126C, +11CC, +112C, +108C, +FEC,
    // +F4C, +EAC, +E0C (465250), the texts +980, +4F4, +68 (48E630).
    case 0x4ca300u:{const std::uint32_t o=k.ecx;
        for(std::uint32_t m:{0x13acu,0x130cu,0x126cu,0x11ccu,0x112cu,0x108cu,0xfecu,0xf4cu,0xeacu,0xe0cu})eax=n.call(0x465250u,{},o+m);
        eax=n.call(0x48e630u,{},o+0x980u,eax);eax=n.call(0x48e630u,{},o+0x4f4u,eax);
        eax=n.call(0x48e630u,{},o+0x68u,eax);return true;}
    // 4E76F0: the 0x42 rows +38 (stride 0x48C) reset (vtable +4), given the name 44BE80(i)
    // (rows below 60 interleaved in two columns of 30: (i % 2) * 30 + i / 2) (48F280(row,
    // 626468, 9, -1, name)), placed at (75, i * [69C6A4] + [69C6A8]) and coloured (8 + i / 5);
    // the title +12C50 (5CDF54, 0xFF0000FF) at (285, [69C6A8]) colour 10; +34 = 0. AL = 1.
    case 0x4e76f0u:{const std::uint32_t o=k.ecx;
        std::uint32_t bp=0,col=8u;
        for(std::uint32_t i=0;i<0x42u;++i){
            if(std::int32_t(i)>=std::int32_t(bp+5u)){bp=i;++col;}
            const std::uint32_t s=o+0x38u+i*0x48cu;
            n.call(n.u32(n.u32(s)+4u),{},s);
            const std::uint32_t t=n.call(0x44be80u,{i<0x3cu?(i%2u)*0x1eu+i/2u:i});
            n.call(0x48f280u,{s,0x626468u,9u,0xffffffffu,t});
            n.call(0x48e530u,{0x42960000u,fbits(float(std::int32_t(i))*n.f32(0x69c6a4u)+n.f32(0x69c6a8u))},s);
            n.call(0x48ef40u,{col},s);}
        const std::uint32_t c=o+0x12c50u;
        n.call(n.u32(n.u32(c)+4u),{},c);
        n.call(0x48f280u,{c,0x626468u,0u,0xff0000ffu,0x5cdf54u});
        n.call(0x48e530u,{0x438e8000u,n.u32(0x69c6a8u)},c);
        eax=n.call(0x48ef40u,{0xau},c);
        n.p32(o+0x34u,0);eax=(eax&~0xffu)|1u;return true;}
    // 4E4B50(i): a ranking row (when +9E0) filled from the record 830E0C + i * 0xB8: its
    // eleven flag bytes (+20..+2A) to +918.., its time text +48C (the record's +2B, prefixed
    // by the message 0x289 through 624CE8 when not empty), its name. AL: 1, else 0.
    case 0x4e4b50u:{const std::uint32_t o=k.ecx;
        if(!n.u8(o+0x9e0u)){eax=k.eax&~0xffu;return true;}
        const std::uint32_t e=k.args[0]*0xb8u,name=e+0x830e37u,t=o+0x48cu;
        for(std::uint32_t i=0;i<11u;++i)n.p8(o+0x918u+i,n.u8(e+0x830e2cu+i));
        n.call(0x48ee80u,{t,name});
        if(n.u8(name))n.call(0x48ee80u,{t,0x624ce8u,n.call(0x465eb0u,{0x289u}),name});
        eax=(n.call(0x48ee80u,{o,n.u32(e+0x830e0cu)})&~0xffu)|1u;return true;}
    // 4F1730(i): the address of slot i of a paged array of 0x20-byte entries (pages of 32
    // entries chained at +400, allocated on demand by 5802CF(0x404) and constructed by 5816BD
    // with 4F15D0 / 4F15F0), as 4F14C0.
    case 0x4f1730u:{const std::uint32_t o=k.ecx,idx=k.args[0];
        std::uint32_t s=std::uint32_t(std::int32_t(idx)>>5);
        const std::uint32_t page=s;
        auto alloc=[&]{const std::uint32_t p=n.call(0x5802cfu,{0x404u});
            if(!p)return 0u;
            n.call(0x5816bdu,{p,0x20u,0x20u,0x4f15d0u,0x4f15f0u});n.p32(p+0x400u,0);return p;};
        if(!n.u32(o+4u)){const std::uint32_t p=alloc();n.p32(o+4u,p);n.p32(o+8u,p);}
        const std::uint32_t c=n.u32(o+0xcu);
        std::uint32_t a;
        if(std::int32_t(s)>=std::int32_t(c)){a=n.u32(o+8u);s-=c;}else a=n.u32(o+4u);
        for(;s;--s){const std::uint32_t b=a+0x400u;a=n.u32(b);if(!a){a=alloc();n.p32(b,a);}}
        if(std::int32_t(idx)>=std::int32_t(n.u32(o)))n.p32(o,idx+1u);
        n.p32(o+8u,a);n.p32(o+0xcu,page);
        eax=a+(idx&0x1fu)*0x20u;return true;}
    // 48F4D0 / 48E500 / 48E630: the base destructors: vtables 5C18C8 / 5C1888 then 5C18C8 /
    // 5C18A0, 5C1888 and 5C18C8 (tail jumps); EAX as the caller had it.
    case 0x48f4d0u:n.p32(k.ecx,0x5c18c8u);eax=k.eax;return true;
    case 0x48e500u:n.p32(k.ecx,0x5c1888u);n.p32(k.ecx,0x5c18c8u);eax=k.eax;return true;
    case 0x48e630u:n.p32(k.ecx,0x5c18a0u);n.p32(k.ecx,0x5c1888u);n.p32(k.ecx,0x5c18c8u);eax=k.eax;return true;
    // 4E34E0 / 4E4770: the list arrows and frame corners (42D280 sprites 0x2C0251..0x2C0254,
    // size 14) around the box at 699304 / 699AB8 (+8 + +10, +C + +14), once the window +130
    // fade is over; the up / down arrows only when the scroll +34 can move (0 < +34 < +38 - 1).
    case 0x4e34e0u:case 0x4e4770u:{const std::uint32_t o=k.ecx,b=k.pc==0x4e34e0u?0x699304u:0x699ab8u;
        eax=n.call(0x48cbb0u,{},o+0x130u);
        if(!(eax&0xffu))return true;
        auto cvtt=[](float p){return p>=-2147483648.f&&p<2147483648.f?std::uint32_t(std::int32_t(p)):0x80000000u;};
        auto s16=[](std::uint32_t v){return std::uint32_t(std::int32_t(std::int16_t(v)));};
        const float A=n.f32(b+0x10u)+n.f32(b+8u);
        const std::uint32_t bx=cvtt(A-n.f32(0x6281d0u));
        const float B=n.f32(b+0x14u)+n.f32(b+0xcu);
        const std::uint32_t di=cvtt(A-n.f32(0x628100u));
        const float a0=A-n.f32(0x5b4354u);
        const std::uint32_t bp=cvtt(B-n.f32(0x628244u));
        const std::uint32_t y2=cvtt(B+n.f32(0x628248u)),cx=cvtt(B-n.f32(0x6280b0u)),dx=cvtt(a0);
        n.call(0x42d280u,{0x2c0252u,s16(dx),s16(cx),0u,0x41600000u,0xffffffffu});
        n.call(0x42d280u,{0x2c0251u,s16(bx),s16(cx),0u,0x41600000u,0xffffffffu});
        eax=n.u32(o+0x34u);
        if(std::int32_t(eax)>0)n.call(0x42d280u,{0x2c0253u,s16(di),s16(bp),0u,0x41600000u,0xffffffffu});
        eax=n.u32(o+0x34u);
        if(std::int32_t(eax)<std::int32_t(n.u32(o+0x38u)-1u))eax=n.call(0x42d280u,{0x2c0254u,s16(di),s16(y2),0u,0x41600000u,0xffffffffu});
        return true;}
    // 4EC470: the free-run colours of the chosen car (list +16EC into +34): colours 1..8 the car
    // has (4BFA70(car, c) on the PC version (+16CC = 1), else 447730 on 7C23E0) collected into
    // +B0 (count +128), the colour list +171C sized (445FE0(0, count - 1, 0, 7)) and set to
    // the kept colour +297C (else the car's default 46BD20 on the PC version, else -1; 0 on
    // the other version) (446100); +297C = the colour now selected.
    case 0x4ec470u:{const std::uint32_t o=k.ecx,m=o+0x16ecu,cl=o+0x171cu;
        const bool pc=n.u8(o+0x16ccu)==1u;
        n.p32(o+0x128u,0);
        auto add=[&](std::uint32_t c){const std::uint32_t i=n.u32(o+0x128u);n.p32(o+i*4u+0xb0u,c);n.p32(o+0x128u,n.u32(o+0x128u)+1u);};
        for(std::uint32_t c=1u;c<9u;++c){
            const std::uint32_t car=n.u32(o+n.call(0x446080u,{},m)*4u+0x34u);
            if(pc?n.call(0x4bfa70u,{car,c})!=0:(n.call(0x447730u,{car,c},0x7c23e0u)&0xffu)!=0)add(c);}
        n.call(0x445fe0u,{0u,n.u32(o+0x128u)-1u,0u,7u},cl);
        auto find=[&](std::uint32_t want)->std::int32_t{const std::uint32_t cnt=n.u32(o+0x128u);
            for(std::uint32_t j=0;std::int32_t(j)<std::int32_t(cnt);++j)if(n.u32(o+j*4u+0xb0u)==want)return std::int32_t(j);
            return -1;};
        std::int32_t sel=find(std::uint32_t(std::int32_t(std::int8_t(n.u8(o+0x297cu)))));
        if(sel<0){
            if(pc){const std::uint32_t c=n.call(0x446080u,{},m);
                sel=find(std::uint32_t(std::int32_t(std::int8_t(n.call(0x46bd20u,{std::uint32_t(n.u8(o+c*4u+0x34u))})))));}
            else sel=0;}
        n.call(0x446100u,{std::uint32_t(sel)},cl);
        eax=n.call(0x446080u,{},cl);
        const std::uint8_t b=n.u8(o+eax*4u+0xb0u);
        eax=(eax&~0xffu)|b;n.p8(o+0x297cu,b);return true;}
    // 4E9C60: the destructor: vtable 5CE71C, 4E9BB0, the text +3FFC, the lists +3F5C, +3EBC,
    // +3E1C, the list arrays +251C / +C1C (40 each) and +8FC / +5DC / +2BC (5 each) (58165D
    // with 465250), the lists +21C, +17C, +DC, +3C; the 48F4D0 base.
    case 0x4e9c60u:{const std::uint32_t o=k.ecx;n.p32(o,0x5ce71cu);
        n.call(0x4e9bb0u,{},o);n.call(0x48e630u,{},o+0x3ffcu);
        for(std::uint32_t m:{0x3f5cu,0x3ebcu,0x3e1cu})n.call(0x465250u,{},o+m);
        n.call(0x58165du,{o+0x251cu,0xa0u,0x28u,0x465250u});n.call(0x58165du,{o+0xc1cu,0xa0u,0x28u,0x465250u});
        for(std::uint32_t m:{0x8fcu,0x5dcu,0x2bcu})n.call(0x58165du,{o+m,0xa0u,5u,0x465250u});
        for(std::uint32_t m:{0x21cu,0x17cu,0xdcu,0x3cu})eax=n.call(0x465250u,{},o+m);
        eax=n.call(0x48f4d0u,{},o,eax);return true;}
    // 4E7800: the course select step: the row +34 as a course (rows below 60 interleaved: (row
    // % 2) * 30 + row / 2); the cursor +130E4 shown for the courses the tables 4E7920 / 4E7918
    // mark while pad 0x10 (4536C0) is held; then by the pad answer (vtable +14(1); the table
    // 4E7934): pick (635F34 / 635F38 = the course, 7D33B0 = the cursor for the courses of
    // 4E7950 / 4E7948, else 635F38 = 0; 440DF0(3) on 4035F0(), +4 = 0x1C; 1), back (2), up /
    // down (the row wraps through 0..0x41; 0).
    case 0x4e7800u:{const std::uint32_t o=k.ecx;
        const std::int32_t a=std::int32_t(n.u32(o+0x34u));
        const std::uint32_t v=a<0x3c?std::uint32_t((a%2)*30+a/2):std::uint32_t(a);
        const std::uint32_t r=n.call(n.u32(n.u32(o)+0x14u),{1u},o);
        auto sub=[&](std::uint32_t bytes,std::uint32_t words){return n.u32(words+std::uint32_t(n.u8(bytes+(v-0xau)))*4u);};
        if(n.call(0x4536c0u,{0x10u})&&v-0xau<=0x13u){
            const std::uint32_t t=sub(0x4e7920u,0x4e7918u);
            if(t==0x4e7857u)n.p8(o+0x130e4u,1u);
            else if(t==0x4e7860u)n.p8(o+0x130e4u,0);
            else throw std::logic_error("bulk native 4E7800: unknown jump table target");}
        else n.p8(o+0x130e4u,0);
        const std::uint32_t t=r<=4u?n.u32(0x4e7934u+r*4u):0x4e7912u;
        if(t==0x4e7876u){
            n.p32(0x635f34u,v);n.p32(0x635f38u,v);n.p32(0x7d33b0u,0);
            bool cursor=false;
            if(v-0xau<=0x13u){const std::uint32_t t2=sub(0x4e7950u,0x4e7948u);
                if(t2==0x4e789eu)cursor=n.u8(o+0x130e4u)!=0;
                else if(t2!=0x4e78b2u)throw std::logic_error("bulk native 4E7800: unknown jump table target");}
            if(cursor)n.p32(0x7d33b0u,1u);else n.p32(0x635f38u,0);
            n.call(0x440df0u,{3u},n.call(0x4035f0u,{}));
            n.p32(o+4u,0x1cu);eax=1u;}
        else if(t==0x4e78d6u)eax=2u;
        else if(t==0x4e78dfu){const std::int32_t c=std::int32_t(n.u32(o+0x34u));n.p32(o+0x34u,c>0?std::uint32_t(c-1):0x41u);eax=0;}
        else if(t==0x4e78fdu){const std::int32_t c=std::int32_t(n.u32(o+0x34u));n.p32(o+0x34u,c<0x41?std::uint32_t(c+1):0u);eax=0;}
        else if(t==0x4e7912u)eax=0;
        else throw std::logic_error("bulk native 4E7800: unknown jump table target");
        return true;}
    // 40AAF0(mesh): a mesh released: the device's stages 0..3 untextured (vtable +104(stage,
    // 0)), +170(0), +1A0(0), +190(0 / 1, 0, 0, 0); its parts freed (440CD0): the +C sub-meshes
    // of the block +20 (stride 0x3C, their four words cleared first) and the block, +1C (+0
    // cleared), +28, +2C, +24, the buffer +8 (411A50); its counts reset (+14 = 7). EAX: 0.
    case 0x40aaf0u:{
        for(std::uint32_t s=0;s<4u;++s){const std::uint32_t d=n.u32(0x89bd60u);n.call(n.u32(n.u32(d)+0x104u),{d,s,0u});}
        {const std::uint32_t d=n.u32(0x89bd60u);n.call(n.u32(n.u32(d)+0x170u),{d,0u});}
        {const std::uint32_t d=n.u32(0x89bd60u);n.call(n.u32(n.u32(d)+0x1a0u),{d,0u});}
        {const std::uint32_t d=n.u32(0x89bd60u);n.call(n.u32(n.u32(d)+0x190u),{d,0u,0u,0u,0u});}
        {const std::uint32_t d=n.u32(0x89bd60u);n.call(n.u32(n.u32(d)+0x190u),{d,1u,0u,0u,0u});}
        const std::uint32_t p=k.args[0];
        if(n.u32(p+0x20u)){
            const std::uint32_t cnt=n.u32(p+0xcu),q=n.u32(n.u32(p+0x20u));
            if(std::int32_t(cnt)>0)for(std::uint32_t i=0,e=q+4u;i<cnt;++i,e+=0x3cu)
                if(n.u32(e-4u)){n.p32(e+4u,0);n.p32(e,0);n.p32(e+8u,0);n.p32(e+0xcu,0);n.call(0x440cd0u,{e-4u});}
            n.call(0x440cd0u,{p+0x20u});}
        if(n.u32(p+0x1cu)){n.call(0x440cd0u,{p+0x1cu});n.p32(p,0);}
        if(n.u32(p+0x28u)){n.call(0x440cd0u,{p+0x28u});n.p32(p+0x28u,0);}
        if(n.u32(p+0x2cu)){n.call(0x440cd0u,{p+0x2cu});n.p32(p+0x2cu,0);}
        if(n.u32(p+0x24u))n.call(0x440cd0u,{p+0x24u});
        if(const std::uint32_t b=n.u32(p+8u))n.call(0x411a50u,{b});
        for(std::uint32_t m:{8u,0x10u,0xcu,0x18u,0x3cu,0x40u})n.p32(p+m,0);
        n.p8(p+0x44u,0);n.p8(p+0x45u,0);n.p32(p+0x14u,7u);
        eax=0;return true;}
    // 4EAF70: the destructor: vtable 5CEC1C, 4EAEB0, the text +1F7C, the lists +1EDC, +1E3C,
    // +1D9C, +1CFC, the list arrays +139C / +A3C (15 each) and +7BC / +53C / +2BC (4 each)
    // (58165D with 465250), the lists +21C, +17C, +DC, +3C; the 48F4D0 base.
    case 0x4eaf70u:{const std::uint32_t o=k.ecx;n.p32(o,0x5cec1cu);
        n.call(0x4eaeb0u,{},o);n.call(0x48e630u,{},o+0x1f7cu);
        for(std::uint32_t m:{0x1edcu,0x1e3cu,0x1d9cu,0x1cfcu})n.call(0x465250u,{},o+m);
        n.call(0x58165du,{o+0x139cu,0xa0u,0xfu,0x465250u});n.call(0x58165du,{o+0xa3cu,0xa0u,0xfu,0x465250u});
        for(std::uint32_t m:{0x7bcu,0x53cu,0x2bcu})n.call(0x58165du,{o+m,0xa0u,4u,0x465250u});
        for(std::uint32_t m:{0x21cu,0x17cu,0xdcu,0x3cu})eax=n.call(0x465250u,{},o+m);
        eax=n.call(0x48f4d0u,{},o,eax);return true;}
    // 49D2F0: the race start of the leader [799D18]: its place reset (4B9770(car, 0,
    // -4B99D0(car), -1)); the time limit from the course times (44DD60(model, 1 / 0), the
    // remaining part (+64 plus 44DD60(model, 0) when +5C), 44DC70(variant, model, [7C24C0])
    // scaled by 1 - part / total (at least 0), + 60, + 600 for course kind 4 (44C940)),
    // clamped to 1200 (the excess to 450600), + 600 to 44FE30; the score helpers cleared
    // (44FE50, 450110, 450140, 44FEF0, 450230 with 0), 43F900(0xF0), 8367B0 += 1, 8367BC =
    // 300, 42E020(0, 401070(), 60), 401030(1), 49A650, 4871A0(7).
    case 0x49d2f0u:{
        const std::uint32_t var=n.u32(0x780258u),s=n.u32(0x799d18u);
        const std::uint32_t r=n.call(0x4b99d0u,{s});
        n.call(0x4b9770u,{s,0u,0u-r,0xffffffffu});
        const std::uint32_t t1=n.call(0x44dd60u,{n.u32(s+0x68u),1u});
        const std::uint16_t tot=std::uint16_t(t1+n.call(0x44dd60u,{n.u32(s+0x68u),0u}));
        std::uint16_t part;
        if(!n.u32(s+0x5cu))part=n.u16(s+0x64u);
        else{const std::uint32_t t0=n.call(0x44dd60u,{n.u32(s+0x68u),0u});part=std::uint16_t(t0+n.u16(s+0x64u));}
        float f=n.f32(0x62806cu)-float(std::int16_t(part))/float(std::int16_t(tot));
        if(0.f>f)f=0.f;
        const std::uint32_t t=n.call(0x44dc70u,{var,n.u32(s+0x68u),n.u32(0x7c24c0u)});
        const float p=float(std::int32_t(t))*f;
        std::uint32_t lim=(p>=-2147483648.f&&p<2147483648.f?std::uint32_t(std::int32_t(p)):0x80000000u)+0x3cu;
        if(n.call(0x44c940u,{n.u32(s+0x68u)})==4u)lim+=0x258u;
        if(std::int32_t(lim)<0x4b0){n.call(0x450600u,{0x4b0u-lim});lim=0x4b0u;}
        else n.call(0x450600u,{0u});
        n.call(0x44fe30u,{lim+0x258u});
        for(std::uint32_t pc:{0x44fe50u,0x450110u,0x450140u,0x44fef0u,0x450230u})n.call(pc,{0u});
        n.call(0x43f900u,{0xf0u});
        n.p16(0x8367b0u,std::uint16_t(n.u16(0x8367b0u)+1u));
        n.p16(0x8367bcu,0x12cu);
        n.call(0x42e020u,{0u,n.call(0x401070u,{}),0x3cu});
        n.call(0x401030u,{1u});
        n.call(0x49a650u,{});
        eax=n.call(0x4871a0u,{7u});return true;}
    // 4E07A0: the name entry screen opens: +143C / +188 = 0, the 4035F0 fade 440F70(1, 0x1E,
    // 7), its window +18C reopened (vtable +4) with the message 0x3D3 (48D0C0(text, "", 0,
    // [698444..698450], 7, 0)), the box +34 sized to the window text (4ECFB0(0, 48CA90(1, 1,
    // 12))), +47 = 0, placed (4ED8A0(48CAD0(), 48CAE0() + [5B4438])), 4ED880(17),
    // 4ED8C0(13), +49 = 1, the window width (4ED810() + 2) * [628074] (48CAC0); 442F20(0, 0)
    // and 440EA0(4, 0x295, -1, -1, -1, -1, 8, 0x296) on 4035F0(). AL = 1.
    case 0x4e07a0u:{const std::uint32_t o=k.ecx,e=o+0x18cu,b=o+0x34u;
        auto cvtt=[](float p){return p>=-2147483648.f&&p<2147483648.f?std::uint32_t(std::int32_t(p)):0x80000000u;};
        n.p8(o+0x143cu,0);n.p32(o+0x188u,0);
        n.call(0x440f70u,{1u,0x1eu,7u},n.call(0x4035f0u,{}));
        const std::uint32_t vt=n.u32(e);
        n.p32(o+0x188u,0);
        n.call(n.u32(vt+4u),{},e);
        const std::uint32_t a=n.u32(0x698450u),bb=n.u32(0x69844cu),c=n.u32(0x698448u),d=n.u32(0x698444u);
        n.call(0x48d0c0u,{n.call(0x465eb0u,{0x3d3u}),0x6255d5u,0u,d,c,bb,a,7u,0u},e);
        const std::uint32_t w=n.call(0x48ca90u,{},e);
        n.call(0x4ecfb0u,{0u,fbits(float(std::int32_t(w))),1u,1u,0xcu},b);
        n.p8(o+0x47u,0);
        // 48CAE0 / 48CAD0 inline (x87).
        const float y=st(X87(n.f32(e+0x1284u))+X87(n.f32(0x5c1858u))+X87(n.f32(0x5b4438u)));
        const float x=st(X87(n.f32(e+0x1280u))+X87(n.f32(0x628074u)));
        n.call(0x4ed8a0u,{fbits(x),fbits(y)},b);
        n.call(0x4ed880u,{0x41880000u},b);n.call(0x4ed8c0u,{0xdu},b);
        n.p8(o+0x49u,1u);
        n.call(0x48cac0u,{cvtt(float(std::int32_t(n.call(0x4ed810u,{},b)+2u))*n.f32(0x628074u))},e);
        n.call(0x442f20u,{0u,0u},n.call(0x4035f0u,{}));
        eax=(n.call(0x440ea0u,{4u,0x295u,0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,8u,0x296u},n.call(0x4035f0u,{}))&~0xffu)|1u;
        return true;}
    // 4DFEC0: the name entry check message in the window +780 (48CA40(window, text 465EB0(id)
    // [, arg])): while typing the name (+38 = 0, name set) 4DFE40's verdict (0x3A9, 0x3AA / 6,
    // 0x3AB), while typing the code (+38 = 1, code set) 4DFE80's (0x3AC, 0x3AD / 4, 0x3AE),
    // else by +38: 0x3AF / 6, 0x3B0 / 4, and for 2: 0x3D8 when 84B21C, else 0x3B2 when either
    // check fails, else 0x3B1.
    case 0x4dfec0u:{const std::uint32_t o=k.ecx,w=o+0x780u;
        auto len=[&](std::uint32_t p){std::uint32_t l=0;while(n.u8(p+l))++l;return l;};
        auto msg=[&](std::uint32_t id){eax=n.call(0x48ca40u,{w,n.call(0x465eb0u,{id})});};
        auto msg2=[&](std::uint32_t id,std::uint32_t a){eax=n.call(0x48ca40u,{w,n.call(0x465eb0u,{id}),a});};
        if(len(o+0x1b48u)&&!n.u32(o+0x38u)){
            const std::uint32_t r=n.call(0x4dfe40u,{},o);
            if(r==0){msg(0x3a9u);return true;}
            if(r==1u){msg2(0x3aau,6u);return true;}
            if(r==2u){msg(0x3abu);return true;}}
        if(len(o+0x1b58u)&&n.u32(o+0x38u)==1u){
            const std::uint32_t r=n.call(0x4dfe80u,{},o);
            if(r==0){msg(0x3acu);return true;}
            if(r==1u){msg2(0x3adu,4u);return true;}
            if(r==2u){msg(0x3aeu);return true;}}
        const std::uint32_t m=n.u32(o+0x38u);
        if(m==0){msg2(0x3afu,6u);return true;}
        if(m==1u){msg2(0x3b0u,4u);return true;}
        if(m!=2u){eax=m-2u;return true;}
        const bool bad=n.call(0x4dfe80u,{},o)!=0||n.call(0x4dfe40u,{},o)!=0;
        msg(n.u8(0x84b21cu)?0x3d8u:bad?0x3b2u:0x3b1u);return true;}
    // 4ECB90: the free-run car list +34 (count +AC): cars 0..9 on the PC version (+16CC = 1),
    // else those of the 30 that 4EBF90 accepts; the list +16EC sized (445FE0(0, count - 1, 0,
    // 7)) and set to the current car 48B140() (446100; 0 when absent), then 4EC470 (a tail
    // jump).
    case 0x4ecb90u:{const std::uint32_t o=k.ecx,l=o+0x16ecu;
        n.p32(o+0xacu,0);
        auto add=[&](std::uint32_t c){n.p32(o+n.u32(o+0xacu)*4u+0x34u,c);n.p32(o+0xacu,n.u32(o+0xacu)+1u);};
        if(n.u8(o+0x16ccu)==1u)for(std::uint32_t c=0;c<10u;++c)add(c);
        else for(std::uint32_t c=0;c<0x1eu;++c)if(n.call(0x4ebf90u,{c},o)&0xffu)add(c);
        n.call(0x445fe0u,{0u,n.u32(o+0xacu)-1u,0u,7u},l);
        const std::uint32_t cur=std::uint32_t(std::int32_t(std::int8_t(n.call(0x48b140u,{}))));
        const std::uint32_t cnt=n.u32(o+0xacu);
        std::uint32_t sel=0;
        for(std::uint32_t j=0;std::int32_t(j)<std::int32_t(cnt);++j)if(n.u32(o+j*4u+0x34u)==cur){sel=j;break;}
        PcRaceCall f=k;f.eax=n.call(0x446100u,{sel},l);f.ecx=o;eax=n.forward(0x4ec470u,f);return true;}
    // 4B86B0: the name entry screen opens: 455940(1); in mode 4 (49EED0) the entry slot 842884
    // advances (wrapping at [84284C]); 428600, 401030(0), 45AF40, 487240; its state reset
    // (842860 / 842820 / 842858 = 0, the letter bytes 842850 / 842874 / 84286C / 842828 = 0,
    // 842851 = 3, 84283C = -1, 842838 / 842848 = 0.0); both sounds 687774 / 687778 stopped,
    // then 687774 = 428320(0x330001, 1, 0) and 687778 = 428320(0x330000, 1, 0) with 842888 = 2
    // in mode 4, else 1, unless already playing in that state.
    case 0x4b86b0u:{
        n.call(0x455940u,{1u});
        const std::uint32_t m=n.call(0x49eed0u,{});
        if(m==4u){const std::uint8_t a=std::uint8_t(n.u8(0x842884u)+1u);
            n.p8(0x842884u,a);
            if(std::int32_t(std::int8_t(a))>=std::int32_t(n.u32(0x84284cu))||std::int8_t(a)<0)n.p8(0x842884u,0);}
        n.call(0x428600u,{});n.call(0x401030u,{0u});n.call(0x45af40u,{});n.call(0x487240u,{});
        const std::uint32_t x=n.u32(0x687774u);
        n.p32(0x842860u,0);n.p32(0x842820u,0);
        n.p8(0x842850u,0);n.p8(0x842874u,0);n.p8(0x84286cu,0);n.p8(0x842851u,3u);n.p8(0x842828u,0);
        n.p32(0x84283cu,0xffffffffu);n.p32(0x842858u,0);n.pf(0x842838u,0.f);n.pf(0x842848u,0.f);
        n.call(0x4285a0u,{x});
        const std::uint32_t y=n.u32(0x687778u);
        n.p32(0x687774u,0xffffffffu);
        n.call(0x4285a0u,{y});
        const std::uint32_t a=n.u32(0x687774u);
        n.p32(0x687778u,0xffffffffu);
        const std::uint32_t want=m==4u?2u:1u;
        if(std::int32_t(a)<0){
            n.p32(0x687774u,n.call(0x428320u,{0x330001u,1u,0u}));
            eax=n.u32(0x687778u);
            if(std::int32_t(eax)>=0){
                if(n.u32(0x842888u)==want)return true;
                n.call(0x4285a0u,{eax});n.p32(0x687778u,0xffffffffu);}}
        eax=n.call(0x428320u,{0x330000u,1u,0u});
        n.p32(0x842888u,want);n.p32(0x687778u,eax);return true;}
    // 499EB0: the continue screen states (8369A8 through the table 49A03C, its timer 836918):
    // 0 waits 29 frames; 1 reads the left / right choice (453720(0), pads 0x40 / 0x80) into
    // 8367EC (a change goes to state 3), blinks, and once 43FA90() agrees closes (43F900(0),
    // 424940(0x40), state 2); 2 counts down (424940(0x164) and back to 1 after 15 frames); 3
    // after 29 frames books the choice (44FE30(-100) when yes), 43F8C0(0x10), 4409C0. Then
    // 43F990(0x1D) when 43F980().
    case 0x499eb0u:{
        const std::int32_t st8=std::int8_t(n.u8(0x8369a8u));
        const std::uint32_t t=std::uint32_t(st8)<=3u?n.u32(0x49a03cu+std::uint32_t(st8)*4u):0u;
        auto tick=[&]{const std::uint8_t v=std::uint8_t(n.u8(0x836918u)+1u);n.p8(0x836918u,v);return std::int8_t(v);};
        auto leave=[&]{n.call(0x43f900u,{0u});n.call(0x424940u,{0x40u});n.p8(0x8369a8u,2u);n.p8(0x836918u,0);};
        auto choose=[&]{
            const std::uint32_t s=n.call(0x453720u,{0u}),e=n.u32(0x8367ecu);
            if(std::int32_t(s)<-0x40||n.call(0x4536c0u,{0x40u}))n.p32(0x8367ecu,1u);
            else if(std::int32_t(s)>0x40||n.call(0x4536c0u,{0x80u}))n.p32(0x8367ecu,0);
            if(e!=n.u32(0x8367ecu)){n.p8(0x8369a8u,3u);n.p8(0x836918u,0);return;}
            if(tick()>=0x3b)n.p8(0x836918u,0);
            if(n.call(0x4bfb20u,{}))n.call(0x43f920u,{0x1e0u});
            if(n.call(0x43fa90u,{}))leave();};
        if(t==0x499ecau){if(tick()>0x1c){n.p8(0x8369a8u,1u);n.p8(0x836918u,0);choose();}}
        else if(t==0x499eebu)choose();
        else if(t==0x499fadu){
            n.p8(0x836918u,std::uint8_t(n.u8(0x836918u)+1u));
            if(n.call(0x4bfb20u,{}))n.call(0x43f920u,{0x1e0u});
            if(n.call(0x43fa90u,{}))leave();
            else if(std::int8_t(n.u8(0x836918u))>0xe){n.call(0x424940u,{0x164u});n.p8(0x8369a8u,1u);}}
        else if(t==0x499ff5u){
            if(tick()>=0x1d){
                if(n.u32(0x8367ecu))n.call(0x44fe30u,{0xffffff9cu});
                n.call(0x43f8c0u,{0x10u});n.call(0x4409c0u,{});}}
        else if(t!=0)throw std::logic_error("bulk native 499EB0: unknown jump table target");
        eax=n.call(0x43f980u,{});
        if(eax)eax=n.call(0x43f990u,{0x1du});
        return true;}
    // 4A7440(car): a car put back on the grid: 4A6ED0 and 46F350 run with its vectors +2D8 /
    // +2E4 and the words 82EA7A / 82EB6E kept around them; +5C = 0, +66 = 3; the speed +14..+1C
    // (forward [6280B0], [5C1C70] when 49EEE0() in modes 2..4 of variant 3, else 0); its
    // angles / timers +2C.., +160.., +B62.., +D10.. cleared, flags +4 &= ~0x42 | 0xA1, +300 =
    // [6280A0], +329 = 0xFF, +D24 = 0, +D28.. = the speed. EAX: car + 14.
    case 0x4a7440u:{const std::uint32_t c=k.args[0],e1=c+0x2d8u,e2=c+0x2e4u;
        const std::uint32_t a0=n.u32(e1),a1=n.u32(e1+4u),a2=n.u32(e1+8u),b0=n.u32(e2),b1=n.u32(e2+4u),b2=n.u32(e2+8u);
        const std::uint16_t w1=n.u16(0x82ea7au),w2=n.u16(0x82eb6eu);
        n.call(0x4a6ed0u,{c});n.call(0x46f350u,{c});
        n.p32(e1,a0);n.p32(e1+4u,a1);n.p32(e2,b0);n.p32(e1+8u,a2);n.p32(e2+4u,b1);n.p32(e2+8u,b2);
        n.p16(0x82eb6eu,w2);n.p16(0x82ea7au,w1);
        n.p32(c+0x5cu,0);n.p8(c+0x66u,3u);
        bool mode=false;
        if(n.u32(0x78026cu)==3u)mode=n.call(0x49eed0u,{})==2u||n.call(0x49eed0u,{})==3u||n.call(0x49eed0u,{})==4u;
        if(mode){
            if(n.call(0x49eee0u,{})&0xffu){n.pf(c+0x14u,n.f32(0x6280b0u));n.pf(c+0x18u,0.f);n.pf(c+0x1cu,n.f32(0x5c1c70u));}
            else n.pf(c+0x14u,0.f);}
        else{n.pf(c+0x18u,0.f);n.pf(c+0x1cu,0.f);n.pf(c+0x14u,0.f);}
        const std::uint32_t f=n.u32(c+4u),x1=n.u32(0x6280a0u),s0=n.u32(c+0x14u);
        for(std::uint32_t m:{0x2cu,0x2eu,0x30u,0x160u,0x162u})n.p16(c+m,0);
        n.p32(c+4u,(f&0xffffffbdu)|0xa1u);
        const std::uint32_t s1=n.u32(c+0x18u);
        n.p16(c+0xb62u,0);n.p16(c+0xb64u,0);
        n.p32(c+0xd10u,0);n.p32(c+0xd14u,0);n.p32(c+0xd18u,0);
        n.p32(c+0x300u,x1);n.p8(c+0x329u,0xffu);n.pf(c+0xd24u,0.f);
        n.p32(c+0xd28u,s0);
        const std::uint32_t s2=n.u32(c+0x1cu);
        n.p32(c+0xd2cu,s1);n.p32(c+0xd30u,s2);
        eax=c+0x14u;return true;}
    // 4E58D0: the help screen step: the window +34 told vtable +8; once its fade is over a
    // pending result (+12E4, cleared) is returned (+12E8); else by the pad answer (vtable
    // +14(1); the tables 4E5A60 / 4E5A74 for the help page +12EC): back (+4 = 0x21 / 0x2A and
    // a pending 4, 4E5B10(0x29) for the latter), the pages (491FE0(8 / 9, 0) on 830D48, the
    // contact page 492690(15, text 0x42C formatted with [830D54], -1, 10) and 4459F0(0)),
    // scroll (48DC10 / 48DC60(1) on +12EC, +1764 = its first word). EAX: 0.
    case 0x4e58d0u:{const std::uint32_t o=k.ecx,e=o+0x34u;
        n.call(n.u32(n.u32(e)+8u),{},e);
        eax=0;
        if(!(n.call(0x48cbb0u,{},e)&0xffu))return true;
        if(n.u8(o+0x12e4u)){eax=n.u32(o+0x12e8u);n.p8(o+0x12e4u,0);return true;}
        const std::uint32_t r=n.call(n.u32(n.u32(o)+0x14u),{1u},o);
        std::uint32_t t=r<=4u?n.u32(0x4e5a60u+r*4u):0x4e5a55u;
        if(t==0x4e5931u){
            const std::uint32_t c=n.u32(o+0x12ecu);
            n.p32(o+4u,0x21u);n.p8(o+0x12e4u,1u);n.p32(o+0x12e8u,4u);
            t=c<=4u?n.u32(0x4e5a74u+c*4u):0x4e5a55u;}
        eax=0;
        if(t==0x4e595au)n.call(0x491fe0u,{8u,0u},0x830d48u);
        else if(t==0x4e5973u)n.call(0x491fe0u,{9u,0u},0x830d48u);
        else if(t==0x4e598cu){
            FrameGuardN fg(n,0x100u);const std::uint32_t L=fg.at;
            const std::uint32_t f=n.call(0x465eb0u,{0x42cu});
            n.call(0x5802ddu,{L,f,n.u32(0x830d54u)});
            n.call(0x492690u,{0xfu,L,0xffffffffu,0xau});
            n.call(0x4459f0u,{0u},n.call(0x4035f0u,{}));}
        else if(t==0x4e59d4u){n.call(0x4e5b10u,{0x29u});n.p32(o+0x12e8u,4u);n.p32(o+4u,0x2au);n.p8(o+0x12e4u,1u);}
        else if(t==0x4e59fdu){n.p32(o+0x12e8u,4u);n.p32(o+4u,0x21u);n.p8(o+0x12e4u,1u);}
        else if(t==0x4e5a1cu||t==0x4e5a3eu){
            n.call(t==0x4e5a1cu?0x48dc10u:0x48dc60u,{1u},o+0x12ecu);
            n.p32(o+0x1764u,n.u32(o+0x12ecu));}
        else if(t!=0x4e5a55u)throw std::logic_error("bulk native 4E58D0: unknown jump table target");
        eax=0;return true;}
    // 4B3E30: the ending sequence state reset: 8426EC / 8427E4 = 1, its counters and slots
    // cleared (842710..84271C, 8427F4, 8426F4, 8426FC = -1), 4B2080(0) (EAX = 8423C0), then
    // the five records 8423C0 + ([8426F0] + j) * 0x48: +24 / +2C = 0, +28 / +30 = 5C68F4 -
    // j * 4, +34 / +38 = 5C5210[j], +40 = -1. EAX: the last record.
    case 0x4b3e30u:{
        n.p32(0x8426ecu,1u);n.p32(0x8427e4u,1u);
        n.p32(0x8426f0u,0);n.p32(0x842708u,0);n.p32(0x84270cu,0);
        for(std::uint32_t a:{0x842710u,0x842714u,0x842718u,0x84271cu})n.p32(a,0xffffffffu);
        for(std::uint32_t a:{0x842720u,0x8427e0u,0x8427f0u,0x8427e8u,0x8427ecu})n.p32(a,0);
        n.p32(0x8427f4u,0xffffffffu);
        n.call(0x4b2080u,{0u},0u,0x8423c0u);
        n.p32(0x8426f4u,0xffffffffu);n.p32(0x8426fcu,0xffffffffu);n.p32(0x8426f8u,0);
        auto rec=[&](std::uint32_t j){return n.u32(0x8426f0u)*0x48u+0x8423c0u+j*0x48u;};
        auto tail=[&](std::uint32_t b,std::uint32_t j,bool m40first,bool z24first,bool m40mid){
            const std::uint32_t c=n.u32(0x5c68f4u-j*4u);
            if(m40first)n.p32(b+0x40u,0xffffffffu);
            std::uint32_t z,y;
            if(z24first){n.pf(b+0x24u,0.f);z=n.u32(b+0x24u);n.p32(b+0x28u,c);y=n.u32(b+0x28u);}
            else{n.p32(b+0x28u,c);y=n.u32(b+0x28u);n.pf(b+0x24u,0.f);z=n.u32(b+0x24u);}
            if(m40mid)n.p32(b+0x40u,0xffffffffu);
            n.p32(b+0x2cu,z);
            const std::uint32_t lo=n.u32(0x5c5210u+j*8u);
            n.p32(b+0x30u,y);
            const std::uint32_t hi=n.u32(0x5c5214u+j*8u);
            n.p32(b+0x34u,lo);n.p32(b+0x38u,hi);
            if(!m40first&&!m40mid)n.p32(b+0x40u,0xffffffffu);
            return b;};
        tail(rec(0),0,false,false,false);
        tail(rec(1),1,false,false,false);
        {// record 2: +40 is stored before +34 / +38
            const std::uint32_t b=rec(2),c=n.u32(0x5c68ecu);
            n.pf(b+0x24u,0.f);const std::uint32_t z=n.u32(b+0x24u);
            n.p32(b+0x28u,c);const std::uint32_t y=n.u32(b+0x28u);
            n.p32(b+0x2cu,z);const std::uint32_t lo=n.u32(0x5c5220u);
            n.p32(b+0x30u,y);const std::uint32_t hi=n.u32(0x5c5224u);
            n.p32(b+0x40u,0xffffffffu);n.p32(b+0x34u,lo);n.p32(b+0x38u,hi);}
        tail(rec(3),3,true,true,false);
        eax=tail(rec(4),4,false,true,true);
        return true;}
    // 4E4150: the ranking screen step: 442F20(0, 0) and 440EA0(4, 0x295, -1, -1, -1, -1, 8,
    // 0x296) on 4035F0(), the arrows (4E34E0), the window +130 told vtable +8; once its fade is
    // over: a pending result (+318C) returns +3190; the help caption (+4482) runs 4E3E70 (2:
    // 4E3760, 0; else its answer); else 4E3460, 4E3D80, 51BFB0 on +F4 and by the pad answer
    // (vtable +14(1); the table 4E4304): the network ranking message (492690(3, text 0x375,
    // -1, 10), 4459F0(0)), the selected record (492520(0, 1), 4920E0(1), 492280(+34, 1, 1) on
    // 830D48, 4E3DE0), back (+3190 = 2 / 4 with 440DF0(0x21), 4E4100), up / down (+34 within
    // +38, the scroll +3C following). EAX: 0 otherwise.
    case 0x4e4150u:{const std::uint32_t o=k.ecx,e=o+0x130u;
        n.call(0x442f20u,{0u,0u},n.call(0x4035f0u,{}));
        n.call(0x440ea0u,{4u,0x295u,0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,8u,0x296u},n.call(0x4035f0u,{}));
        n.call(0x4e34e0u,{},o);
        n.call(n.u32(n.u32(e)+8u),{},e);
        eax=0;
        if(!(n.call(0x48cbb0u,{},e)&0xffu))return true;
        if(n.u8(o+0x318cu)){eax=n.u32(o+0x3190u);return true;}
        if(n.u8(o+0x4482u)){
            eax=n.call(0x4e3e70u,{},o);
            if(eax==2u){n.call(0x4e3760u,{},o);eax=0;}
            return true;}
        n.call(0x4e3460u,{},o);n.call(0x4e3d80u,{},o);n.call(0x51bfb0u,{},o+0xf4u);
        const std::uint32_t r=n.call(n.u32(n.u32(o)+0x14u),{1u},o);
        const std::uint32_t t=r<=8u?n.u32(0x4e4304u+r*4u):0x4e42fdu;
        eax=0;
        if(t==0x4e4216u){
            n.call(0x492690u,{3u,n.call(0x465eb0u,{0x375u}),0xffffffffu,0xau});
            n.call(0x4459f0u,{0u},n.call(0x4035f0u,{}));}
        else if(t==0x4e4242u){
            if(std::int32_t(n.u32(o+0x38u))>0){
                n.call(0x492520u,{0u,1u},0x830d48u);n.call(0x4920e0u,{1u},0x830d48u);
                n.call(0x492280u,{n.u32(o+0x34u),1u,1u},0x830d48u);
                n.call(0x4e3de0u,{},o);}}
        else if(t==0x4e4285u){n.p32(o+0x3190u,2u);n.call(0x4e4100u,{},o);}
        else if(t==0x4e429bu){
            std::int32_t a=std::int32_t(n.u32(o+0x34u));
            if(a>0){const std::int32_t c=std::int32_t(n.u32(o+0x3cu));--a;n.p32(o+0x34u,std::uint32_t(a));
                if(a<c&&a>=0)n.p32(o+0x3cu,std::uint32_t(c-1));}}
        else if(t==0x4e42bau){
            const std::int32_t c=std::int32_t(n.u32(o+0x38u));std::int32_t a=std::int32_t(n.u32(o+0x34u));
            if(a<c-1){++a;n.p32(o+0x34u,std::uint32_t(a));
                if(a>=3){const std::int32_t s=std::int32_t(n.u32(o+0x3cu));if(s<c-3)n.p32(o+0x3cu,std::uint32_t(s+1));}}}
        else if(t==0x4e42e3u){n.p32(o+0x3190u,4u);n.call(0x440df0u,{0x21u},o);n.call(0x4e4100u,{},o);}
        else if(t!=0x4e42fdu)throw std::logic_error("bulk native 4E4150: unknown jump table target");
        eax=0;return true;}
    // 4E6C80: the options BGM list +650 refilled for the sound mode 4461C0(+63C): stereo 1 ->
    // the pair 69BFCC; 0 -> 84B348 built: on the select-all screen (442EF0() = 12) the tracks
    // the unlocks allow (447520 on 7C23E0 for 0..14, mapped by 5E3104, and any of 16..29),
    // entries ([69BFB8 + n * 4], n); else the single current track [84B394]; then (446120(list,
    // count, 0, 10)) and, off that screen, 4461E0([84B394]). Other modes pass an uninitialised
    // pair in the EXE (0 here).
    case 0x4e6c80u:{const std::uint32_t o=k.ecx,l=o+0x650u;
        const bool all=n.call(0x442ef0u,{},n.call(0x4035f0u,{}))==0xcu;
        const std::uint32_t r=n.call(0x4461c0u,{},o+0x63cu);
        std::uint32_t list=0,cnt=0;
        if(r==1u){list=0x69bfccu;cnt=2u;}
        else if(r==0&&all){
            FrameGuardN fg(n,0x20u);const std::uint32_t L=fg.at;   // the flags E-14..E-2
            for(std::uint32_t i=0;i<0x14u;i+=4u)n.p32(L+i,0);
            for(std::uint32_t i=0;i<0xfu;++i)
                if(n.call(0x447520u,{i},0x7c23e0u)&0xffu)n.p8(L+n.u32(i*4u+0x5e3104u),1u);
            const std::uint8_t bl=n.u8(L+0x12u);
            bool any=false;
            for(std::uint32_t i=0x10u;i<0x1eu;++i)if(n.call(0x447520u,{i},0x7c23e0u)&0xffu){any=true;break;}
            n.p32(0x84b348u,n.u32(0x69bfb8u));n.p32(0x84b34cu,0);
            std::uint32_t c=1u;
            auto put=[&](std::uint32_t name,std::uint32_t id){n.p32(c*8u+0x84b348u,name);n.p32(c*8u+0x84b34cu,id);++c;};
            if(n.u8(L+0xeu)){n.p32(0x84b354u,1u);n.p32(0x84b350u,n.u32(0x69bfbcu));c=2u;}
            if(n.u8(L+0xfu)||n.u8(L+0x10u))put(n.u32(0x69bfc0u),2u);
            if(n.u8(L+0x11u)||bl)put(n.u32(0x69bfc4u),3u);
            if(any)put(n.u32(0x69bfc8u),4u);
            list=0x84b348u;cnt=c;}
        else if(r==0){
            const std::uint32_t cur=n.u32(0x84b394u);
            n.p32(0x84b34cu,cur);n.p32(0x84b348u,n.u32(cur*4u+0x69bfb8u));
            list=0x84b348u;cnt=0;}
        eax=n.call(0x446120u,{list,cnt,0u,0xau},l);
        if(!all)eax=n.call(0x4461e0u,{n.u32(0x84b394u)},l);
        return true;}
    // 4B8A20: the ending credits frame: the rank 455C20 and time 455AB0; the new medals of
    // 4B89E0 lit (8428A0..8428AC); the jingle 401000(0, 0x1F, 1) once (842898), stopped with
    // the time (401030(0)); in phase 1 the time drawn (sprites 0x2E000D: minutes / 600 % 10
    // at (300, 231), / 60 % 10 at (345, 231)) and the medals of each rank (0x2E0047 animated
    // by the frame 842894, else 0x2E0048) at 687E24[rank - 2], 340; phase 0 switches to 1 at
    // frame 10 (the sound 8428B0 restarted: 428460(0x2E0055, 3, 1, 10, 10)). 842894 counts
    // frames (EAX).
    case 0x4b8a20u:{
        const std::uint32_t si=std::uint32_t(std::int32_t(std::int16_t(n.call(0x455ab0u,{}))));
        const std::uint32_t bp=n.call(0x455c20u,{});
        const std::uint32_t f=n.call(0x4b89e0u,{});
        for(std::uint32_t j=0;j<4u;++j)if(f&(1u<<j))n.p32(0x8428a0u+j*4u,1u);
        if(!n.u32(0x842894u)&&n.u32(0x842898u)==0xffffffffu){n.p32(0x842898u,0x1fu);n.call(0x401000u,{0u,0x1fu,1u});}
        if(!si&&n.u32(0x842898u)!=0xffffffffu){n.p32(0x842898u,0xffffffffu);n.call(0x401030u,{0u});}
        const std::uint32_t ph=n.u32(0x8428b4u);
        if(ph==0){
            if(n.u32(0x842894u)==0xau){
                const std::uint32_t snd=n.u32(0x8428b0u);
                n.p32(0x8428b4u,1u);
                n.call(0x4285a0u,{snd});
                n.p32(0x8428b0u,n.call(0x428460u,{0x2e0055u,3u,1u,0xau,0xau}));}}
        else if(ph==1u&&std::int32_t(si)>=0){
            const std::int32_t t=std::int32_t(si);
            n.call(0x429530u,{0x2e000du,0x43960000u,0x43670000u,5u,std::uint32_t(t/600%10)});
            n.call(0x429530u,{0x2e000du,0x43ac8000u,0x43670000u,5u,std::uint32_t(t/60%10)});
            for(std::uint32_t i=0;std::int32_t(i)<std::int32_t(bp);++i){
                const float x=float(std::int32_t(n.u32((bp-2u)*16u+0x687e24u+i*4u)));
                if(n.u32(0x8428a0u+i*4u)){
                    const std::int32_t fr=std::int32_t(n.u32(0x842894u));
                    n.call(0x429530u,{0x2e0047u,fbits(x),0x43aa0000u,5u,std::uint32_t(fr%60)+i*0x3cu});}
                else n.call(0x429530u,{0x2e0048u,fbits(x),0x43aa0000u,5u,i});}}
        eax=n.u32(0x842894u)+1u;n.p32(0x842894u,eax);return true;}
    // 4E3E70: the ranking help caption step: the caption +3194 told vtable +8; once its fade is
    // over: closing (+4480): +4482 = 0 and either the network page (+4481: 4E5B10(0x20), +4 =
    // 0x2A, 4) or the pending result +4484; else the yes / no box +4444 kept on a valid button
    // (4ED0D0(1) +8; 4ED360 / 4ED390(1) by 830D76), the caption sized to it (4ED810 *
    // [628074], at least [5CDB5C]; 48CAC0), then by the pad answer (vtable +14(1); the table
    // 4E4040): accept (button 0: the record download 491FE0(4 / 1, 0) on 830D48, or the full
    // list message 0x464 when 4920D0() >= 100; buttons 1 / 2: +4 = 0x53; +4484 = 0 / 2,
    // 4E3760), cancel (+4484 = 2, 4E3760), left / right (4ED250 / 4ED2A0). EAX: 0.
    case 0x4e3e70u:{const std::uint32_t o=k.ecx,e=o+0x3194u,b=o+0x4444u;
        auto cvtt=[](float p){return p>=-2147483648.f&&p<2147483648.f?std::uint32_t(std::int32_t(p)):0x80000000u;};
        n.call(n.u32(n.u32(e)+8u),{},e);
        eax=0;
        if(!(n.call(0x48cbb0u,{},e)&0xffu))return true;
        if(n.u8(o+0x4480u)){
            n.p8(o+0x4482u,0);
            if(n.u8(o+0x4481u)){n.call(0x4e5b10u,{0x20u});n.p32(o+4u,0x2au);eax=4u;}
            else eax=n.u32(o+0x4484u);
            return true;}
        if(!n.u8(0x830d76u)){if(n.u32(n.call(0x4ed0d0u,{1u},b)+8u))n.call(0x4ed360u,{1u},b);}
        else{if(!n.u32(n.call(0x4ed0d0u,{1u},b)+8u))n.call(0x4ed390u,{1u},b);}
        float v=float(std::int32_t(cvtt(float(std::int32_t(n.call(0x4ed810u,{},b)))*n.f32(0x628074u))));
        const float lo=n.f32(0x5cdb5cu);
        if(!(v>lo))v=lo;
        n.call(0x48cac0u,{cvtt(v)},e);
        const std::uint32_t r=n.call(n.u32(n.u32(o)+0x14u),{1u},o);
        const std::uint32_t t=r<=4u?n.u32(0x4e4040u+r*4u):0x4e403au;
        eax=0;
        if(t==0x4e3f63u){
            const std::uint32_t sel=n.u32(b);
            if(sel==0){
                if(n.u8(0x830d7eu))n.call(0x491fe0u,{4u,0u},0x830d48u);
                else if(std::int32_t(n.call(0x4920d0u,{},0x830d48u))>=100){
                    n.call(0x492690u,{0x1du,n.call(0x465eb0u,{0x464u}),0xffffffffu,0xau});
                    n.call(0x4459f0u,{0u},n.call(0x4035f0u,{}));
                    n.p32(o+0x4484u,0);eax=0;return true;}
                else n.call(0x491fe0u,{1u,0u},0x830d48u);
                n.p32(o+0x4484u,0);}
            else{n.p32(o+0x4484u,2u);if(sel==1u||sel==2u)n.p32(o+4u,0x53u);}
            n.call(0x4e3760u,{},o);}
        else if(t==0x4e400fu){n.p32(o+0x4484u,2u);n.call(0x4e3760u,{},o);}
        else if(t==0x4e4026u)n.call(0x4ed250u,{},b);
        else if(t==0x4e4033u)n.call(0x4ed2a0u,{},b);
        else if(t!=0x4e403au)throw std::logic_error("bulk native 4E3E70: unknown jump table target");
        eax=0;return true;}
    // 4EC650: the free-run menu drawn: the box +1A8 (4ED3E0), the window +1E4 told vtable +C,
    // the four rows (the table 4EC834) at x = the window bottom (48CAE0) + row * [628074] +
    // [628138]: the car / colour / course arrows 4EC220(choice, [6A1E94], x, [6A1E7C], 7)
    // on +34 / +B0 / +12C (the car clamped to +AC), the music list 446090([6A1E94], x,
    // [6A1E7C]); then the four buttons +1494 (stride 0x8C) 4F1CE0(7), 4EDB90.
    case 0x4ec650u:{const std::uint32_t o=k.ecx,w=o+0x1e4u;
        n.call(0x4ed3e0u,{},o+0x1a8u);
        n.call(n.u32(n.u32(w)+0xcu),{},w);
        std::uint32_t a=n.call(0x446080u,{},o+0x16ecu);
        const std::uint32_t b=n.call(0x446080u,{},o+0x171cu),c=n.call(0x446080u,{},o+0x1734u);
        if(std::int32_t(a)<0||std::int32_t(a)>=std::int32_t(n.u32(o+0xacu)))a=0;
        for(std::uint32_t i=0;i<4u;++i){
            const std::uint32_t t=n.u32(0x4ec834u+i*4u),col=n.u32(0x6a1e7cu);
            // 48CAE0 inline (x87): its result + row * [628074] + [628138].
            const X87 y=X87(n.f32(w+0x1284u))+X87(n.f32(0x5c1858u));
            const std::uint32_t x=ftol(y+X87(std::int32_t(i))*X87(n.f32(0x628074u))+X87(n.f32(0x628138u)));
            const float zf=n.f32(0x6a1e94u);
            const std::uint32_t z=zf>=-2147483648.f&&zf<2147483648.f?std::uint32_t(std::int32_t(zf)):0x80000000u;
            if(t==0x4ec6e0u)n.call(0x4ec220u,{a,z,x,col,0x40e00000u},o+0x34u);
            else if(t==0x4ec726u)n.call(0x4ec220u,{b,z,x,col,0x40e00000u},o+0xb0u);
            else if(t==0x4ec76cu)n.call(0x4ec220u,{c,z,x,col,0x40e00000u},o+0x12cu);
            else if(t==0x4ec7b2u)n.call(0x446090u,{z,x,col},o+0x16ecu+i*0x18u);
            else throw std::logic_error("bulk native 4EC650: unknown jump table target");}
        for(std::uint32_t j=0;j<4u;++j){const std::uint32_t s=o+0x1494u+j*0x8cu;n.call(0x4f1ce0u,{7u},s);eax=n.call(0x4edb90u,{},s);}
        return true;}
    // 49F860(car): a car's steering towards its target +DE0 while moving (|+20..+28| >
    // [5A29E0]): the turn (the offset to the target off the heading +16C, normalised, its
    // length over the speed + [628064], negated on the other side) eases +DDC (its step +DDC
    // - +DD8 kept within [5C368C]..[6280EC], the turn added above [5C3688]; +DDC within
    // [5C1C70]..[628248]); the target moved by the speed * +DDC * +DBC (40F050) and the car's
    // position +14 aimed at it (40EF10); on the leader's course the position is kept on the
    // road by 43EB60(0x400, ...) unless it answers 1.
    case 0x49f860u:{const std::uint32_t c=k.args[0],lead=n.u32(0x799d18u);
        FrameGuardN fg(n,0x28u);const std::uint32_t L=fg.at,V=L+4u,T=L+0x10u,W=L+0x1cu;
        n.p32(L,0);
        n.p32(V,n.u32(c+0x20u));n.p32(V+4u,n.u32(c+0x24u));n.p32(V+8u,n.u32(c+0x28u));
        const float len=ffrom(n.call(0x40f0e0u,{V}));
        if(len>n.f32(0x5a29e0u)){
            n.call(0x40efa0u,{W,c+0x16cu,c+0xde0u});
            n.call(0x40efa0u,{W,c+0x14u,W});
            n.call(0x40ef70u,{W,V});
            std::uint32_t turn=ftol(X87(ffrom(n.call(0x40f0e0u,{W})))/X87(len)+X87(n.f32(0x628064u)));
            if(n.f32(0x619a34u)>ffrom(n.call(0x40efd0u,{V,W})))turn=0u-turn;
            float x0=n.f32(c+0xddcu)-n.f32(c+0xdd8u);
            if(n.f32(0x5c368cu)>x0)x0=n.f32(0x5c368cu);
            else if(x0>n.f32(0x6280ecu))x0=n.f32(0x6280ecu);
            float x1=n.f32(c+0xddcu)-x0;
            n.pf(c+0xddcu,x1);
            if(len>n.f32(0x5c3688u)){x1=x1-float(std::int32_t(turn));n.pf(c+0xddcu,x1);}
            float r=n.f32(0x5c1c70u);
            if(!(r>n.f32(c+0xddcu))){const float v=n.f32(c+0xddcu);r=n.f32(0x628248u);if(!(v>r))r=v;}
            n.pf(c+0xddcu,r);}
        n.call(0x40f050u,{c+0xde0u,V,fbits(n.f32(c+0xddcu)*n.f32(c+0xdbcu))});
        n.call(0x40ef10u,{c+0x14u,c+0xde0u});
        eax=n.u32(lead+0x68u);
        if(n.u32(c+0x68u)==eax&&n.u32(c+0x5cu)==n.u32(lead+0x5cu)){
            n.p32(T,n.u32(c+0x14u));n.p32(T+4u,n.u32(c+0x18u));n.p32(T+8u,n.u32(c+0x1cu));
            n.call(0x43eb60u,{0x400u,T,0u,0u,L});
            eax=n.u32(L);
            if(eax!=1u){eax=n.u32(T);n.p32(c+0x14u,eax);n.p32(c+0x18u,n.u32(T+4u));n.p32(c+0x1cu,n.u32(T+8u));}}
        return true;}
    // 4EBF90(car): whether the free-run screen offers the car: the filter +16CB (the table
    // 4EC194: 1 only the car of type 14, 2 types 15 / 16, 3 types 17 / 18 (5E3104), 4 the cars
    // from 15), then the car's unlock (the table 4EC1A4: one bit of +16D4, bit 0 of +16D6 /
    // +16D7, or always).
    case 0x4ebf90u:{const std::uint32_t o=k.ecx,car=k.args[0];
        const std::int32_t mode=std::int8_t(n.u8(o+0x16cbu));
        eax=std::uint32_t(mode);
        bool check=true;
        if(mode!=0&&std::uint32_t(mode-1)<=3u){
            eax=std::uint32_t(mode-1);
            const std::uint32_t t=n.u32(0x4ec194u+eax*4u);
            if(t==0x4ebfacu)check=n.u32(car*4u+0x5e3104u)==0xeu;
            else if(t==0x4ebfbbu){eax=n.u32(car*4u+0x5e3104u);check=eax==0xfu||eax==0x10u;}
            else if(t==0x4ebfccu){eax=n.u32(car*4u+0x5e3104u);check=eax==0x11u||eax==0x12u;}
            else if(t==0x4ebfddu)check=std::int32_t(car)>=0xf;
            else throw std::logic_error("bulk native 4EBF90: unknown jump table target");}
        if(!check||car>0x1du){eax&=~0xffu;return true;}
        const std::uint32_t t=n.u32(0x4ec1a4u+car*4u);
        struct B{std::uint32_t at;int bit;};
        static const B bits[]={{0x4ebfeeu,4},{0x4ebffdu,8},{0x4ec01fu,0x1c},{0x4ec02eu,0xa},{0x4ec03du,6},
            {0x4ec04cu,0x1a},{0x4ec05bu,0x16},{0x4ec06au,0xc},{0x4ec079u,0xe},{0x4ec096u,0x12},{0x4ec0a5u,0x14},
            {0x4ec0b4u,5},{0x4ec0c3u,1},{0x4ec0d1u,9},{0x4ec0e0u,0x19},{0x4ec0efu,3},{0x4ec0feu,0x1d},{0x4ec10du,0xb},
            {0x4ec11cu,7},{0x4ec12bu,0x1b},{0x4ec13au,0x17},{0x4ec149u,0xd},{0x4ec158u,0xf},{0x4ec167u,0x11},
            {0x4ec176u,0x13},{0x4ec185u,0x15}};
        for(const auto& b:bits)if(b.at==t){eax=(n.u32(o+0x16d4u)>>b.bit)&1u;return true;}
        if(t==0x4ec00cu){eax=n.u8(o+0x16d7u)&1u;return true;}
        if(t==0x4ec088u){eax=n.u8(o+0x16d6u)&1u;return true;}
        if(t==0x4ec01au){eax=(eax&~0xffu)|1u;return true;}
        throw std::logic_error("bulk native 4EBF90: unknown jump table target");}
    // 4ECD30: the free-run screen opens: the unlock record 65A7A4 (10 words) copied to +16C4,
    // the window +1E4 opened with the message 0x2C (48D0C0(text, "", 0, [6A1E84..6A1E90], 5,
    // 0)), the menu box +1A8 laid out (4ECFB0(6A1E4C, the 48CA90(1, 0, 0) width), +1BB = 0,
    // placed (4ED8A0(48CAD0(), 48CAE0() + [628138])), 4ED880(17), 4ED8C0(6), the rows 0x1A4,
    // 0x1C3, 0x1C9, 0x1D2 (4ED160(text, 0))); a text layout (48D570: style 9 / 7, colour
    // 0xFF3F474A, scale [5C1C74] / [5C1C70]) given to the four labels +174C (stride 0x48C,
    // reset, 48F2D0, placed at ([6A1E94], 48CAE0() + i * [628074] + [628138])); the choices
    // loaded (+297C = 48B160(), 4ECB90, 4EC5B0, the music list +1704 445FE0(0x1C4, 0x1C5, 0, 7)
    // set to 48B180()), 4C50E0(5), the 4035F0 fade 440F70(1, 0x1E, 7), 4EC2D0(0..3).
    case 0x4ecd30u:{const std::uint32_t o=k.ecx,w=o+0x1e4u,b=o+0x1a8u;
        FrameGuardN fg(n,0x43cu);const std::uint32_t Y=fg.at+4u;
        const std::uint32_t a90=n.u32(0x6a1e90u),a88=n.u32(0x6a1e88u);
        for(std::uint32_t i=0;i<40u;i+=4u)n.p32(o+0x16c4u+i,n.u32(0x65a7a4u+i));
        const std::uint32_t a84=n.u32(0x6a1e84u),a8c=n.u32(0x6a1e8cu);
        n.call(0x48d0c0u,{n.call(0x465eb0u,{0x2cu}),0x6255d5u,0u,a84,a88,a8c,a90,5u,0u},w);
        n.call(0x48d570u,{},Y);
        n.p32(Y+0x42cu,n.u32(0x5c1c74u));
        n.p8(Y,0);n.p32(Y+0x400u,9u);n.p32(Y+0x404u,7u);n.p32(Y+0x420u,0xff3f474au);
        n.p32(Y+0x430u,n.u32(0x5c1c70u));n.p32(Y+0x434u,9u);
        const std::uint32_t wv=n.call(0x48ca90u,{},w);
        n.call(0x4ecfb0u,{0x6a1e4cu,fbits(float(std::int32_t(wv))),1u,0u,0u},b);
        n.p8(o+0x1bbu,0);
        // 48CAE0 / 48CAD0 inline (x87).
        auto top=[&]{return X87(n.f32(w+0x1284u))+X87(n.f32(0x5c1858u));};
        const float y=st(top()+X87(n.f32(0x628138u)));
        const float x=st(X87(n.f32(w+0x1280u))+X87(n.f32(0x628074u)));
        n.call(0x4ed8a0u,{fbits(x),fbits(y)},b);
        n.call(0x4ed880u,{0x41880000u},b);n.call(0x4ed8c0u,{6u},b);
        for(std::uint32_t id:{0x1a4u,0x1c3u,0x1c9u,0x1d2u})n.call(0x4ed160u,{n.call(0x465eb0u,{id}),0u},b);
        n.p32(Y+0x434u,9u);
        for(std::uint32_t i=0;i<4u;++i){const std::uint32_t s=o+0x174cu+i*0x48cu;
            n.call(n.u32(n.u32(s)+4u),{},s);
            n.call(0x48f2d0u,{Y},s);
            const float yy=st(top()+X87(std::int32_t(i))*X87(n.f32(0x628074u))+X87(n.f32(0x628138u)));
            n.call(0x48e530u,{n.u32(0x6a1e94u),fbits(yy)},s);}
        n.p8(o+0x297cu,std::uint8_t(n.call(0x48b160u,{})));
        n.call(0x4ecb90u,{},o);n.call(0x4ec5b0u,{},o);
        n.call(0x445fe0u,{0x1c4u,0x1c5u,0u,7u},o+0x1704u);
        n.call(0x446100u,{std::uint32_t(std::int32_t(std::int8_t(n.call(0x48b180u,{}))))},o+0x1704u);
        n.call(0x4c50e0u,{5u});
        n.call(0x440f70u,{1u,0x1eu,7u},n.call(0x4035f0u,{}));
        for(std::uint32_t i=0;i<4u;++i)eax=n.call(0x4ec2d0u,{i},o);
        return true;}
    // 49F510(_, gear, mt): the best ghost of the course loaded: 47F1E0(0); with a chosen ghost
    // (4B7100) the slots 83DB70 / 83EB44 read by 480BC0(slot, 4B7110(), 4B7120(), 4B7130(), 0
    // / 1), else every (transmission, kind) combination 480BC0(slot, 49EEE0(), ...) into
    // 83EB44; each "QHOT" record faster than 83DB70 replaces it (449A60(83DB70, 83EB44,
    // 0xFD4)); 841F90 / 841B40 = 0; *gear / *mt = the record's +28 / +31 (0 / 1 without).
    case 0x49f510u:{
        constexpr std::uint32_t A=0x83db70u,B=0x83eb44u,QHOT=0x544f4851u;
        n.call(0x47f1e0u,{0u});
        auto keep=[&]{if(n.u32(B)==QHOT&&std::int32_t(n.u32(A+4u))>std::int32_t(n.u32(B+4u)))n.call(0x449a60u,{A,B,0xfd4u});};
        auto chosen=[&](std::uint32_t slot,std::uint32_t last){
            const std::uint32_t c=n.call(0x4b7130u,{}),b=n.call(0x4b7120u,{});
            const std::uint32_t a=std::uint32_t(std::int32_t(std::int8_t(n.call(0x4b7110u,{}))));
            n.call(0x480bc0u,{slot,a,b,c,last});};
        if(n.call(0x4b7100u,{})){chosen(A,0u);chosen(B,1u);keep();}
        else{
            auto load=[&](std::uint32_t slot,std::uint32_t p,std::uint32_t q,std::uint32_t r){
                n.call(0x480bc0u,{slot,n.call(0x49eee0u,{})&0xffu,p,q,r});};
            load(A,1u,1u,0u);load(B,1u,1u,1u);keep();
            // The last word is pushed from a stack slot whose low byte is the counter: its
            // upper bytes are the caller's ECX saved there.
            for(std::uint32_t pq:{0x10u,0x01u,0x00u})
                for(std::uint32_t c=0;c<2u;++c){load(B,pq>>4,pq&1u,(k.ecx&~0xffu)|c);keep();}}
        const std::uint32_t m=n.u32(A);
        n.p32(0x841f90u,0);n.p32(0x841b40u,0);
        if(m==QHOT){n.p8(k.args[1],n.u8(0x83db98u));eax=(k.args[1]&~0xffu)|n.u8(0x83dba1u);n.p8(k.args[2],std::uint8_t(eax));}
        else{n.p8(k.args[1],0);n.p8(k.args[2],1u);eax=m;}
        return true;}
    // 4B1B40(kind, mode, index): the five ending-ranking records of the page of index (8423C0
    // + (page * 5 + i) * 0x48) filled from the save's records (4F3870 / 4F3810 / 4F3910 by
    // kind on [842708] (+ [8427E8] / [8427EC]); mode 5 by row, mode 6 the fixed rows of the
    // table 4B1DA0, else by mode and index): +44 = kind, +4 = i, +0 = 1, +3C / +40 = -1, the
    // record's words split into +8, +C, +10, +14 (4 name bytes), +1A..+1C, +20. A kind without
    // a record keeps the previous record's words (the EXE: an uninitialised local first; 0
    // here).
    case 0x4b1b40u:{const std::uint32_t kind=k.args[0],mode=k.args[1];
        const std::uint32_t base=std::uint32_t(std::int32_t(k.args[2])/5*5);
        FrameGuardN fg(n,0xc4u);const std::uint32_t L=fg.at,R=L;
        for(std::uint32_t i=0;i<16u;i+=4u)n.p32(R+i,0);
        for(std::uint32_t i=0;i<5u;++i){
            const std::uint32_t rec=(base+i)*0x48u+0x8423c0u;
            n.p32(rec+0x44u,kind);
            std::uint32_t p=0;bool got=true;
            const std::uint32_t s=n.u32(0x842708u);
            if(mode==5u){
                if(kind==0)p=n.call(0x4f3870u,{L+0x44u,s,n.u32(0x8427e8u),n.u32(0x8427ecu),i,0u});
                else if(kind==1u)p=n.call(0x4f3810u,{L+0xa4u,s,i,0u});
                else if(kind==2u)p=n.call(0x4f3910u,{L+0x64u,s,i,0u});
                else got=false;}
            else if(mode==6u){
                const std::uint32_t t=n.u32(0x4b1da0u+i*4u);
                if(t==0x4b1c1au)p=n.call(0x4f3810u,{L+0x84u,s,0u,0u});
                else if(t==0x4b1c3au)p=n.call(0x4f3870u,{L+0x14u,s,0u,0u,1u,0u});
                else if(t==0x4b1c53u)p=n.call(0x4f3870u,{L+0x24u,s,1u,0u,2u,0u});
                else if(t==0x4b1c6cu)p=n.call(0x4f3870u,{L+0x34u,s,0u,1u,3u,0u});
                else if(t==0x4b1c82u)p=n.call(0x4f3870u,{L+0x54u,s,1u,1u,4u,0u});
                else throw std::logic_error("bulk native 4B1B40: unknown jump table target");}
            else{
                if(kind==0)p=n.call(0x4f3870u,{L+0xb4u,s,n.u32(0x8427e8u),n.u32(0x8427ecu),mode,base+i});
                else if(kind==1u)p=n.call(0x4f3810u,{L+0x94u,s,mode,base+i});
                else if(kind==2u)p=n.call(0x4f3910u,{L+0x74u,s,mode,base+i});
                else got=false;}
            if(got)for(std::uint32_t j=0;j<16u;j+=4u)n.p32(R+j,n.u32(p+j));
            n.p32(rec+8u,n.u32(R)&0xffffffu);
            n.p32(rec+0x10u,n.u32(R+8u)&0xfffu);
            n.p32(rec+4u,i);n.p32(rec,1u);n.p32(rec+0x3cu,0xffffffffu);n.p32(rec+0x40u,0xffffffffu);
            n.call(0x581780u,{rec+0x14u,R+0xcu,4u});
            const std::uint32_t c=n.u32(R);
            n.p8(rec+0x1au,std::uint8_t((c>>28)&0xfu));
            n.p32(rec+0xcu,n.u32(R+4u));
            n.p32(rec+0x20u,(c>>24)&0xfu);
            const std::uint32_t d=n.u32(R+8u);
            n.p8(rec+0x1bu,std::uint8_t((d>>17)&1u));
            eax=((d>>18)&~0xffu)|((d>>18)&1u);
            n.p8(rec+0x1cu,std::uint8_t(eax));}
        return true;}
    // 4B1880(kind, save, a, b, mode, start, c): the ending ranking page loaded: start < 0
    // returns the current page's +4; while not busy (842720 != 5) the five records 8423C0 +
    // i * 0x48 are filled from the save (4F3870(save, a, b, mode, start + i) / 4F3810 /
    // 4F3910(save, mode, start + i) by kind; start above 5 counts from 0) as 4B1B40 does; a
    // different save / kind / a / b stops the four voices 842710..84271C (and 8427F4 = -1), a
    // different mode the two music voices (842720 = mode); then the page state (842708 =
    // save, 8427EC = b, 8426EC = kind, 8427F0 = c, 8427E8 = a, 8426F8 = 0, 8426FC = the old
    // 8426F0 (EAX), 84270C = 5C62AC[(b + kind * 2) * 2 + a]). Records without data keep the
    // previous words (an uninitialised local first: 0 here).
    case 0x4b1880u:{
        const std::uint32_t kind=k.args[0],save=k.args[1],a=k.args[2],b=k.args[3],mode=k.args[4];
        const std::uint32_t S0=n.u32(0x842708u),S1=n.u32(0x8426ecu),S5=n.u32(0x8426f0u),S3=n.u32(0x8427ecu),S2=n.u32(0x8427e8u),S4=n.u32(0x842720u);
        std::uint32_t start=k.args[5];
        if(std::int32_t(start)<0){eax=n.u32(S5*0x48u+0x8423c4u);return true;}
        if(std::int32_t(start)>5)start=0;
        if(S4==5u){eax=0;return true;}
        FrameGuardN fg(n,0x58u);const std::uint32_t L=fg.at,R=L+0x18u;
        for(std::uint32_t i=0;i<16u;i+=4u)n.p32(R+i,0);
        n.p32(0x8426f0u,0);
        for(std::uint32_t i=0;i<5u;++i,++start){
            const std::uint32_t rec=0x8423c0u+i*0x48u;
            n.p32(rec+0x44u,kind);
            std::uint32_t p=0;bool got=true;
            if(kind==0)p=n.call(0x4f3870u,{L+0x48u,n.u32(0x842708u),a,b,mode,start});
            else if(kind==1u)p=n.call(0x4f3810u,{L+0x38u,n.u32(0x842708u),mode,start});
            else if(kind==2u)p=n.call(0x4f3910u,{L+0x28u,n.u32(0x842708u),mode,start});
            else got=false;
            if(got)for(std::uint32_t j=0;j<16u;j+=4u)n.p32(R+j,n.u32(p+j));
            n.p32(rec+8u,n.u32(R)&0xffffffu);
            n.p32(rec+0x10u,n.u32(R+8u)&0xfffu);
            n.p32(rec+4u,start);n.p32(rec,1u);n.p32(rec+0x3cu,0xffffffffu);n.p32(rec+0x40u,0xffffffffu);
            n.call(0x581780u,{rec+0x14u,R+0xcu,4u});
            const std::uint32_t c=n.u32(R);
            n.p8(rec+0x1au,std::uint8_t((c>>28)&0xfu));
            n.p32(rec+0xcu,n.u32(R+4u));
            n.p32(rec+0x20u,(c>>24)&0xfu);
            const std::uint32_t d=n.u32(R+8u);
            n.p8(rec+0x1bu,std::uint8_t((d>>17)&1u));
            n.p8(rec+0x1cu,std::uint8_t((d>>18)&1u));
            n.p32(rec+0x44u,kind);}
        if(!(S0==save&&S1==kind&&S2==a&&S3==b)){
            for(std::uint32_t v:{0x842714u,0x842710u,0x842718u,0x84271cu})n.call(0x4285a0u,{n.u32(v)});
            for(std::uint32_t v:{0x842714u,0x842710u,0x842718u,0x84271cu,0x8427f4u})n.p32(v,0xffffffffu);}
        if(S4!=mode){
            n.call(0x4285a0u,{n.u32(0x842718u)});n.call(0x4285a0u,{n.u32(0x84271cu)});
            n.p32(0x842718u,0xffffffffu);n.p32(0x84271cu,0xffffffffu);n.p32(0x842720u,mode);}
        n.p32(0x842708u,save);n.p32(0x8427ecu,b);n.p32(0x8426ecu,kind);n.p32(0x8427f0u,k.args[6]);
        const std::uint32_t snd=n.u32(((b+kind*2u)*2u+a)*4u+0x5c62acu);
        n.p32(0x8427e8u,a);n.p32(0x8426f8u,0);n.p32(0x8426fcu,S5);n.p32(0x84270cu,snd);
        eax=S5;return true;}
    // 4E68B0: the options screen's twelve rows set up (48F930 on 659930 first): each list
    // +59C + i * 0x14 filled with its choices (the table 4E6C34: fixed name tables, the
    // display mode by 84B388 (the table 4E6C64), the music row as 4E6C80 builds it) and set
    // to the saved value 84B370[i] (446120(names, count, 0, 10), 4461E0), its label box +68C
    // + i * 0x8C given the chosen name (4EDAF0(465EB0(4461D0()), 0x140, i * [628074], 0x88,
    // 0xFF3F474A), 4F1CE0(10)); the flags +1FE1 / +1FE2 / +47 by screen 12 / 13 (442EF0).
    // Rows whose case sets nothing keep the previous row's names and count (the object
    // itself before the first). EAX: 12.
    case 0x4e68b0u:{const std::uint32_t o=k.ecx;
        n.call(0x48f930u,{},0x659930u);
        std::uint32_t names=o,cnt=o;
        auto screen=[&]{return n.call(0x442ef0u,{},n.call(0x4035f0u,{}));};
        for(std::uint32_t i=0;i<0xcu;++i){
            const std::uint32_t t=n.u32(0x4e6c34u+i*4u);
            struct F{std::uint32_t at,names,cnt;};
            static const F fixed[]={{0x4e68f0u,0x69bd54u,2u},{0x4e68fau,0x69bd68u,0x1au},{0x4e6909u,0x69be38u,1u},
                {0x4e6918u,0x69be40u,5u},{0x4e6927u,0x69be68u,6u},{0x4e6936u,0x69be98u,2u},{0x4e6940u,0x69bea8u,3u},
                {0x4e6997u,0x69bfa8u,2u},{0x4e6b1fu,0x69bfdcu,2u},{0x4e6b26u,0x69bfecu,2u}};
            bool done=false;
            for(const auto& f:fixed)if(f.at==t){names=f.names;cnt=f.cnt;done=true;}
            if(done){}
            else if(t==0x4e694fu){
                const std::uint32_t v=n.u32(0x84b388u);
                const std::uint32_t t2=v<=3u?n.u32(0x4e6c64u+v*4u):0x4e6960u;
                if(t2==0x4e6960u){names=0x69bec0u;cnt=2u;}
                else if(t2==0x4e696au){names=0x69bed0u;cnt=0x14u;}
                else if(t2==0x4e6979u){names=0x69bf70u;cnt=4u;}
                else if(t2==0x4e6988u){names=0x69bf90u;cnt=3u;}
                else throw std::logic_error("bulk native 4E68B0: unknown jump table target");}
            else if(t==0x4e69a1u){
                if(screen()==0xcu){
                    const std::uint32_t m=n.u32(0x84b390u);
                    if(m==0){
                        FrameGuardN fg(n,0x20u);const std::uint32_t L=fg.at;
                        for(std::uint32_t j=0;j<0x14u;j+=4u)n.p32(L+j,0);
                        for(std::uint32_t j=0;j<0xfu;++j)
                            if(n.call(0x447520u,{j},0x7c23e0u)&0xffu)n.p8(L+n.u32(j*4u+0x5e3104u),1u);
                        const std::uint8_t bl=n.u8(L+0x12u);
                        bool any=false;
                        for(std::uint32_t j=0x10u;j<0x1eu;++j)if(n.call(0x447520u,{j},0x7c23e0u)&0xffu){any=true;break;}
                        n.p32(0x84b348u,n.u32(0x69bfb8u));n.p32(0x84b34cu,0);
                        std::uint32_t c=1u;
                        auto put=[&](std::uint32_t nm,std::uint32_t id){n.p32(c*8u+0x84b348u,nm);n.p32(c*8u+0x84b34cu,id);++c;};
                        if(n.u8(L+0xeu)){n.p32(0x84b354u,1u);n.p32(0x84b350u,n.u32(0x69bfbcu));c=2u;}
                        if(n.u8(L+0xfu)||n.u8(L+0x10u))put(n.u32(0x69bfc0u),2u);
                        if(n.u8(L+0x11u)||bl)put(n.u32(0x69bfc4u),3u);
                        if(any)put(n.u32(0x69bfc8u),4u);
                        names=0x84b348u;cnt=c;}
                    else if(m==1u){names=0x69bfccu;cnt=2u;}}
                else{
                    const std::uint32_t r=n.call(0x4461c0u,{},o+0x63cu);
                    if(r==0){const std::uint32_t cur=n.u32(0x84b394u);
                        n.p32(0x84b34cu,cur);n.p32(0x84b348u,n.u32(cur*4u+0x69bfb8u));names=0x84b348u;cnt=0;}
                    else if(r==1u){names=0x69bfccu;cnt=2u;}}}
            else throw std::logic_error("bulk native 4E68B0: unknown jump table target");
            const std::uint32_t l=o+0x59cu+i*0x14u,bx=o+0x68cu+i*0x8cu;
            n.call(0x446120u,{names,cnt,0u,0xau},l);
            n.call(0x4461e0u,{n.u32(i*4u+0x84b370u)},l);
            const float yf=float(std::int32_t(i))*n.f32(0x628074u);
            const std::uint32_t y=yf>=-2147483648.f&&yf<2147483648.f?std::uint32_t(std::int32_t(yf)):0x80000000u;
            n.call(0x4edaf0u,{n.call(0x465eb0u,{n.call(0x4461d0u,{},l)}),0x140u,y,0x88u,0xff3f474au},bx);
            n.call(0x4f1ce0u,{0xau},bx);
            if(screen()==0xcu){n.p8(o+0x1fe2u,1u);n.p8(o+0x1fe1u,0);n.p8(o+0x47u,0);}
            else{
                if(screen()==0xdu){n.call(0x4461e0u,{n.u32(i*4u+0x84b370u)},l);n.p8(o+0x1fe1u,1u);n.p8(o+0x47u,1u);}
                n.p8(o+0x1fe2u,0);}}
        eax=0xcu;return true;}
    // 503DD0(car, shadow): a car's shadow frame: the car's matrix pushed (409EF0, 40A0A0, its
    // turns +2E / +2C / +30 through 4493A0 * [628254] to 40A410 / 40A3E0 / 40A440, 40A100 of
    // the car +70 and of the shadow +10); the road under the car (43EB60(0x400, car + 14, &face,
    // 0, 0) and 43D1D0 into three points) gives the ground normal (cross product, normalised)
    // and with the heading +160 (449360 / 449370 of 4493A0 * [628254]) the shadow's axes
    // +10 / +20 / +30 (and +5C.. scaled by [5E3034]); the shadow keeps the car position
    // (+640.., +40.., +634.. = +640 + normal * [6281C0], +628.. = the normal), +44 raised by
    // the model's [+2B4 +260]; its four corner sprites (+248, stride 0xF4) get the heights
    // [+2B4 +B48] / [+B94] less the shadow's +224. EAX: 40A010().
    case 0x503dd0u:{const std::uint32_t c=k.args[0],o=k.args[1];
        FrameGuardN fg(n,0x34u);const std::uint32_t L=fg.at;
        n.call(0x409ef0u,{});n.call(0x40a0a0u,{});
        auto turn=[&](std::uint32_t off){
            const std::uint32_t r=n.call(0x4493a0u,{},std::uint32_t(std::int32_t(std::int16_t(n.u16(c+off)))));
            return fbits(st(X87(ffrom(r))*X87(n.f32(0x628254u))));};
        n.call(0x40a410u,{turn(0x2eu)});
        n.call(0x40a3e0u,{turn(0x2cu)});
        n.call(0x40a440u,{turn(0x30u)});
        n.call(0x40a100u,{c+0x70u});
        n.call(0x40a100u,{o+0x10u});
        const std::uint32_t face=n.call(0x43eb60u,{0x400u,c+0x14u,L,0u,0u});
        for(std::uint32_t i=0;i<12u;i+=4u)n.p32(o+0x640u+i,n.u32(c+0x14u+i));
        for(std::uint32_t i=0;i<12u;i+=4u)n.p32(o+0x40u+i,n.u32(c+0x14u+i));
        n.pf(o+0x44u,n.f32(n.u32(c+0x2b4u)+0x260u)+n.f32(o+0x44u));
        n.call(0x43d1d0u,{n.u32(L),face,L+4u,L+0x1cu,L+0x10u,L+0x28u});
        {   const float b0=n.f32(L+0x10u),b1=n.f32(L+0x14u),b2=n.f32(L+0x18u);
            n.pf(L+4u,n.f32(L+4u)-b0);n.pf(L+8u,n.f32(L+8u)-b1);n.pf(L+0xcu,n.f32(L+0xcu)-b2);
            const float c0=n.f32(L+0x1cu)-b0,c1=n.f32(L+0x20u)-b1;
            n.pf(L+0x20u,c1);
            const float c2=n.f32(L+0x24u)-b2;
            n.pf(L+0x1cu,c0);n.pf(L+0x24u,c2);}
        n.call(0x40eff0u,{L+0x10u,L+0x1cu,L+4u});
        n.call(0x40ef00u,{L+0x10u});
        {   const float kk=n.f32(0x6281c0u);
            const std::uint32_t B0=n.u32(L+0x10u),B1=n.u32(L+0x14u),B2=n.u32(L+0x18u);
            n.pf(o+0x634u,ffrom(B0)*kk+n.f32(o+0x640u));
            n.pf(o+0x638u,ffrom(B1)*kk+n.f32(o+0x644u));
            n.p32(o+0x628u,B0);n.p32(o+0x62cu,B1);
            const float z=ffrom(B2)*kk+n.f32(o+0x648u);
            n.p32(o+0x630u,B2);n.pf(o+0x63cu,z);
            n.p32(L+0x20u,B1);n.p32(L+0x1cu,B0);n.p32(L+0x24u,B2);}
        n.p32(L+4u,n.call(0x449360u,{turn(0x160u)}));
        n.pf(L+8u,0.f);
        n.p32(L+0xcu,n.call(0x449370u,{turn(0x160u)}));
        n.call(0x40f280u,{L+4u,L+4u,L+0x1cu});
        n.call(0x40ef00u,{L+4u});
        n.call(0x40eff0u,{L+0x10u,L+0x1cu,L+4u});
        const float x3=n.f32(o+0x224u);
        n.p32(o+0x10u,n.u32(L+0x10u));n.p32(o+0x14u,n.u32(L+0x14u));n.p32(o+0x18u,n.u32(L+0x18u));
        const std::uint32_t d0=n.u32(L+4u),d2=n.u32(L+0xcu);
        n.p32(o+0x20u,n.u32(L+0x1cu));
        const float m=n.f32(0x5e3034u);
        n.p32(o+0x24u,n.u32(L+0x20u));n.p32(o+0x28u,n.u32(L+0x24u));
        n.p32(o+0x34u,n.u32(L+8u));n.p32(o+0x30u,d0);n.p32(o+0x38u,d2);
        n.pf(o+0x60u,n.f32(L+8u)*m);n.pf(o+0x64u,n.f32(L+0xcu)*m);n.pf(o+0x5cu,ffrom(d0)*m);
        {   const std::uint32_t q=n.u32(o+0x248u),p=n.u32(c+0x2b4u);
            const float hb=n.f32(p+0xb48u),hc=n.f32(p+0xb94u);
            const float x0=hb-x3,nx=0.f-x3,x1=hc-x3;
            const float v0=n.f32(q+8u)-x0;
            n.pf(q+0x28u,x0);n.pf(q+0x2cu,nx);n.pf(q+0x18u,v0);
            const std::uint32_t q2=q+0xf4u,q3=q2+0xf4u,q4=q3+0xf4u;
            const float v1=n.f32(q2+8u);
            n.pf(q2+0x28u,x0);
            const float v2=n.f32(q3+8u);
            n.pf(q2+0x2cu,nx);n.pf(q2+0x18u,v1-x0);
            n.pf(q3+0x18u,v2-x1);
            const float v3=n.f32(q4+8u);
            n.pf(q3+0x28u,x1);n.pf(q3+0x2cu,nx);
            n.pf(q4+0x28u,x1);n.pf(q4+0x2cu,nx);n.pf(q4+0x18u,v3-x1);}
        eax=n.call(0x40a010u,{},0u,d0);return true;}
    // 4A7690(restart) (ECX = car, EAX = slot): a car step on its rails: the position / turns /
    // matrix +14.., +2C.., +5C.. saved to +16C.., +17C.., +184..; its route advanced (480220 or,
    // when restarting, 480990(car, slot, 841F90[slot]++)) unless parked (before 60 s of the
    // race clock and nothing pending, outside the variant 3 mode 4 cars); the heading and
    // pitch kept, the speed +20.. rotated by the route turn (40EFA0 / 40F280 / 40F1F0 /
    // 40EF10 with 82EE18) and the position put back; the car matrix built (40A0A0, its turns,
    // 40A100, 487740, 40A270, 40A7D0 / 40A270 with 82EA10, 40A0D0(82E800)); the shared car work
    // 82E7F0 refreshed (the speed / [7162C4] into 82E84C.., 502C90, the gear byte +32 kept in
    // 82EA7A / 82EB6E, the race-mode flag 8 of +4 and [82E7F0], 4A4010, 4A61F0, 5170D0, the
    // wheel rest heights, 519830, 4A1B70, 4A1A90, 4A63C0, 4A65C0, 4A1140, 4A1680); the car
    // updates (4A2400 outside variant 3 mode 4, 4A25F0, 4A2650, 4A2910, 4A45F0, 4A4710), the
    // wheel angles +40.. from 82EA78.., the timers +DA4 / +D90 / +D22 / +D23 counted down,
    // 4A2EE0. EAX: 40A010().
    case 0x4a7690u:{const std::uint32_t o=k.ecx,slot=k.eax,bp=o+0x14u,di=o+0x16cu;
        constexpr std::uint32_t W=0x82e7f0u;
        FrameGuardN fg(n,0x24u);const std::uint32_t P=fg.at,V1=P+0xcu,V2=P+0x18u;
        auto turn=[&](std::uint32_t off){
            const std::uint32_t r=n.call(0x4493a0u,{},std::uint32_t(std::int32_t(std::int16_t(n.u16(o+off)))));
            return fbits(st(X87(ffrom(r))*X87(n.f32(0x628254u))));};
        n.p32(di,n.u32(bp));
        const std::uint16_t h=n.u16(o+0x2eu);
        n.p32(di+4u,n.u32(bp+4u));n.p32(di+8u,n.u32(bp+8u));
        const std::uint16_t pch=n.u16(o+0x2cu),rl=n.u16(o+0x30u);
        n.p16(o+0x17cu,pch);n.p16(o+0x17eu,h);n.p16(o+0x180u,rl);
        for(std::uint32_t i=0;i<16u;i+=4u)n.p32(o+0x184u+i,n.u32(o+0x5cu+i));
        n.p32(o+0x2f0u,n.u32(o+0x2f0u)&0xfffffffeu);
        n.call(0x409ef0u,{});
        n.p32(o+0x38u,0);
        bool run=false;
        if(n.u32(0x78026cu)==3u&&n.call(0x49eed0u,{})==4u&&n.u8(o+0x10u))run=true;
        else if(std::int16_t(n.call(0x49b2d0u,{}))<0x3c)run=true;
        else run=n.u32(slot*4u+0x841b40u)!=0;
        if(run){
            const std::uint32_t c=n.u32(slot*4u+0x841f90u);
            n.p32(slot*4u+0x841f90u,c+1u);
            n.call(k.args[0]?0x480990u:0x480220u,{o,slot,c});}
        const std::uint16_t a2c=n.u16(o+0x17cu),a30=n.u16(o+0x180u);
        n.p16(o+0x2cu,a2c);n.p16(o+0x30u,a30);
        n.call(0x40efa0u,{P,bp,di});
        n.p32(V2,n.u32(0x82ee18u));n.p32(V2+4u,n.u32(0x82ee1cu));
        n.p32(V1,n.u32(o+0x20u));
        n.p32(V2+8u,n.u32(0x82ee20u));
        n.p32(V1+4u,n.u32(o+0x24u));n.p32(V1+8u,n.u32(o+0x28u));
        n.call(0x40f280u,{P,P,V2});
        n.call(0x40f1f0u,{V1,V1,V2});
        n.call(0x40ef10u,{P,V1});
        {   const std::uint32_t d0=n.u32(di),d1=n.u32(di+4u);
            n.p32(o+0x20u,n.u32(P));n.p32(bp,d0);
            const std::uint32_t d2=n.u32(di+8u);
            n.p32(o+0x24u,n.u32(P+4u));n.p32(bp+4u,d1);n.p32(o+0x28u,n.u32(P+8u));n.p32(bp+8u,d2);}
        n.call(0x40a0a0u,{});
        n.call(0x40a410u,{turn(0x2eu)});
        n.call(0x40a3e0u,{turn(0x2cu)});
        n.call(0x40a440u,{turn(0x30u)});
        n.call(0x40a100u,{o+0x70u});
        n.call(0x487740u,{o});
        n.call(0x40a270u,{bp});
        n.call(0x40a7d0u,{V2,0x82ea10u});
        n.call(0x40a270u,{V2});
        n.call(0x40a0d0u,{0x82e800u});
        {   const float s=n.f32(0x62806cu)/n.f32(0x7162c4u);
            n.pf(0x82e84cu,s*n.f32(o+0x20u));n.pf(0x82e850u,s*n.f32(o+0x24u));n.pf(0x82e854u,s*n.f32(o+0x28u));}
        const std::uint16_t gear=n.u16(o+0x32u);
        n.p32(o+0x34u,0xffu);
        n.call(0x502c90u,{o,W});
        n.p8(o+0x283u,0);n.p16(o+0x32u,gear);n.p16(0x82ea7au,gear);n.p16(0x82eb6eu,gear);
        {   const std::uint32_t v=n.u32(0x78026cu);
            const std::int16_t t=std::int16_t(n.call(0x49b2d0u,{}));
            if(v==0xdu||(v==0x10u&&t>0x3c)){n.p32(o+4u,n.u32(o+4u)|8u);n.p32(W,0);}
            else{n.p32(o+4u,n.u32(o+4u)&0xfffffff7u);n.p32(W,1u);}}
        n.call(0x4a4010u,{o});
        n.call(0x4a61f0u,{o},0u,W);
        n.call(0x5170d0u,{W});
        for(std::uint32_t j=0;j<4u;++j){
            const std::uint32_t wh=n.u32(0x82ea38u+j*4u),p=n.u32(o+0x2b4u);
            n.pf(wh+0x28u,n.f32(wh+8u)-n.f32(p+(j<2u?0x558u:0x5a4u)));}
        n.call(0x519830u,{o,W});
        if(n.call(0x49eed0u,{})!=2u)n.p8(o+0x25cu,n.u8(o+0x25cu)&0x7fu);
        n.call(0x4a1b70u,{o,W});n.call(0x4a1a90u,{o,W});
        n.callr(0x4a63c0u,{0,0,0,W,0,0});   // 4A7A30: EBX = 82E7F0 (the original's register argument)
        n.call(0x4a65c0u,{},0u,W);
        n.callr(0x4a1140u,{0,0,0,0,o,W});   // 4A7A3A..4A7A43: ESI = car, EDI = 82E7F0
        n.call(0x4a1680u,{W});
        n.p16(o+0x1fcu,n.u16(o+0x2cu));
        if(!(n.u32(0x78026cu)==3u&&n.call(0x49eed0u,{})==4u))n.call(0x4a2400u,{o});
        for(std::uint32_t pc:{0x4a25f0u,0x4a2650u,0x4a2910u,0x4a45f0u,0x4a4710u})n.call(pc,{o});
        n.p16(o+0x40u,n.u16(0x82ea78u));n.p16(o+0x42u,n.u16(0x82eb6cu));n.p16(o+0x44u,n.u16(0x82ec60u));
        const std::uint8_t t1=n.u8(o+0xda4u);
        n.p16(o+0x46u,n.u16(0x82ed54u));
        if(std::int8_t(t1)>0)n.p8(o+0xda4u,std::uint8_t(t1-1u));
        if(std::int32_t(n.u32(o+0xd90u))>0)n.p32(o+0xd90u,n.u32(o+0xd90u)-1u);
        if(std::int8_t(n.u8(o+0xd22u))>0)n.p8(o+0xd22u,std::uint8_t(n.u8(o+0xd22u)-1u));
        if(std::int8_t(n.u8(o+0xd23u))>0)n.p8(o+0xd23u,std::uint8_t(n.u8(o+0xd23u)-1u));
        n.call(0x4a2ee0u,{o});
        eax=n.call(0x40a010u,{});return true;}
    // 4B7730: the ending loader, resumed at the step of its state 842840 (the table 4B7BEC):
    // the sounds and textures queued (44FCC0, 43DB00, 448AD0 / 44DBB0 / 488090 / 46BBE0 ids,
    // 499C00, 4F2020), then each loading step polled until it finishes (448980 / 4F21B0,
    // 43DBA0 / 44AA80 / 44C310 / 4F10D0 / 4F0430 of the 44C220 files, 44A080, 44C2E0,
    // 4F0380 / 4F0400 / 46FC30, 4EF860 / 4EF850, 49A650, 47F110, the sound 842864 ready
    // (428880 = 3) once 84282C reaches 842870); then the ending starts (4AD190 / 47F1E0 /
    // 4404E0 / 43F900(0x1252) or 4404B0(0, 1), the 440110 table, 4518A0, 4871A0(16 / 15),
    // state 0x16, 4B7630, the loader sound stopped: a tail jump to 4285A0). Past the table
    // (state > 20) the running screen: 43FA90, 42E020(0, 0, 120) at frame 120, 49B2B0(1)
    // while the clock runs, 4B6FA0 (a tail jump).
    case 0x4b7730u:{
        n.call(0x49eed0u,{});
        const std::uint32_t s=n.u32(0x842840u);
        auto running=[&]{
            n.call(0x43fa90u,{});
            eax=n.call(0x43f910u,{});
            if(eax==0x78u)n.call(0x42e020u,{0u,0u,0x78u});
            eax=n.call(0x49b2d0u,{});
            if(std::int16_t(eax)>0)eax=n.call(0x49b2b0u,{1u});
            PcRaceCall f=k;f.eax=eax;eax=n.forward(0x4b6fa0u,f);};
        if(s>0x14u){running();return true;}
        const std::uint32_t t=n.u32(0x4b7becu+s*4u);
        auto st8=[&](std::uint32_t v){n.p32(0x842840u,v);};
        auto file=[&](std::uint32_t id){return n.call(0x44c220u,{id});};
        // The steps in address order; each returns false to stop (the loader waits).
        struct Step{std::uint32_t at;std::function<bool()> run;};
        const Step steps[]={
            {0x4b774au,[&]{
                n.call(0x44fcc0u,{0u});n.call(0x43db00u,{0u});st8(0x12u);return true;}},
            {0x4b7765u,[&]{
                n.call(0x448ad0u,{n.call(0x46bbe0u,{0u}),8u});
                n.call(0x499c00u,{});
                n.call(0x448ad0u,{0xbau,8u});n.call(0x448ad0u,{0x57u,8u});
                n.call(0x448ad0u,{n.call(0x488090u,{0u}),8u});
                n.call(0x448ad0u,{n.call(0x488090u,{1u}),8u});
                n.call(0x448ad0u,{0xbbu,8u});
                for(std::uint32_t id:{0u,2u,6u,0xau})n.call(0x448ad0u,{n.call(0x44dbb0u,{id}),9u});
                static const std::uint32_t q[][2]={{6,0},{4,0},{0x23,1},{0x24,1},{0x25,1},{0x26,1},{0x27,1},{0x22,1},{0x20,0}};
                for(const auto& e:q)eax=n.call(0x4f2020u,{e[0],e[1]});
                st8(0x13u);return true;}},
            {0x4b787cu,[&]{eax=n.call(0x448980u,{});if(!eax)return false;eax=n.call(0x4f21b0u,{});if(!eax)return false;st8(1u);return true;}},
            {0x4b78a0u,[&]{eax=n.call(0x43dba0u,{file(0u),0u});if(eax)return false;st8(2u);return true;}},
            {0x4b78c7u,[&]{eax=n.call(0x43db00u,{1u});st8(3u);return true;}},
            {0x4b78dbu,[&]{eax=n.call(0x43dba0u,{file(1u),1u});if(eax)return false;st8(4u);return true;}},
            {0x4b7902u,[&]{eax=n.call(0x44a080u,{});st8(5u);return true;}},
            {0x4b7911u,[&]{const std::uint32_t a=file(7u),b=file(6u),c=file(5u);
                eax=n.call(0x44aa80u,{c,b,a});if(eax)return false;st8(6u);return true;}},
            {0x4b794cu,[&]{eax=n.call(0x44c2e0u,{});st8(7u);return true;}},
            {0x4b795bu,[&]{eax=n.call(0x44c310u,{file(4u),0u});if(eax)return false;
                eax=n.call(0x44c310u,{file(0xcu),1u});if(eax)return false;st8(8u);return true;}},
            {0x4b799fu,[&]{n.call(0x4f0380u,{0u});n.call(0x4f0400u,{0u});n.call(0x46fc30u,{0u});
                n.call(0x4ef860u,{});eax=n.call(0x4ef850u,{});st8(9u);return true;}},
            {0x4b79cbu,[&]{eax=n.call(0x4f10d0u,{file(8u),0u});if(eax)return false;
                eax=n.call(0x4f0430u,{file(0xau),0u});if(eax)return false;st8(0xau);return true;}},
            {0x4b7a0eu,[&]{n.call(0x4f0380u,{1u});n.call(0x4f0400u,{1u});eax=n.call(0x46fc30u,{1u});st8(0xbu);return true;}},
            {0x4b7a30u,[&]{eax=n.call(0x4f10d0u,{file(9u),1u});if(eax)return false;
                eax=n.call(0x4f0430u,{file(0xbu),1u});if(eax)return false;
                st8(0xcu);eax=n.call(0x44fcc0u,{0u});return true;}},
            {0x4b7a7du,[&]{st8(0xeu);return true;}},
            {0x4b7a87u,[&]{eax=n.call(0x49a650u,{});st8(0xfu);return true;}},
            {0x4b7a96u,[&]{eax=n.call(0x47f110u,{});return eax==0;}},
            {0x4b7aa3u,[&]{st8(0x11u);return true;}},
            {0x4b7aadu,[&]{eax=n.u32(0x84282cu);if(eax!=n.u32(0x842870u))return false;
                eax=n.call(0x428880u,{n.u32(0x842864u)});if(eax!=3u)return false;st8(0x14u);return true;}},
            {0x4b7ae0u,[&]{
                if(n.u32(0x842880u)){n.call(0x4ad190u,{});n.call(0x47f1e0u,{0u});n.call(0x4404e0u,{0u});n.call(0x43f900u,{0x1252u});}
                else n.call(0x4404b0u,{0u,1u});
                static const std::uint32_t q[][2]={{0x167,0x32},{0x181,0xd},{0x186,0x43},{0x187,0x14},{0x18d,0x1b},{0x183,0x34},{0x16a,0x38},{0x16b,0x3a}};
                for(const auto& e:q)n.call(0x440110u,{e[0],e[1]});
                n.call(0x4518a0u,{});
                n.call(0x4871a0u,{n.u32(0x842880u)?0x10u:0xfu});
                st8(0x16u);
                PcRaceCall f=k;f.eax=n.call(0x4b7630u,{});f.args[0]=n.u32(0x842864u);
                eax=n.forward(0x4285a0u,f);return false;}}};
        std::size_t i=0;
        while(i<std::size(steps)&&steps[i].at!=t)++i;
        if(i==std::size(steps)){
            if(t==0x4b7be9u){eax=s;return true;}   // a state with nothing to do: EAX the table index
            if(t==0x4b7bb4u){running();return true;}
            throw std::logic_error("bulk native 4B7730: unknown jump table target");}
        for(;i<std::size(steps);++i)if(!steps[i].run())break;
        return true;}
    // 434F70: the race setup record built from the menu choices 8360D8..8360FC (the jump
    // tables 435490.. of the EXE as value maps): +0 = 1; each choice 0 gives -1 ("any"), the
    // others the item (choice - 1, or the choice itself for the course +8); the course +14 /
    // +18 split by the course set 8360E8 (sets 2..4: the course numbers from 1, 0x16, 0x1A
    // rebased; unknown values shift the old +18); +1C / +2C / +34 = -1.
    case 0x434f70u:{const std::uint32_t o=k.ecx;
        auto choice=[&](std::uint32_t at,std::uint32_t field,std::uint32_t lo,std::uint32_t hi,std::int32_t bias){
            const std::uint32_t v=n.u32(at);
            if(v==0)n.p32(o+field,0xffffffffu);
            else if(v>=lo&&v<=hi)n.p32(o+field,std::uint32_t(std::int32_t(v)+bias));};
        n.p32(o,1u);
        choice(0x8360d8u,4u,1u,2u,-1);
        choice(0x8360dcu,8u,1u,0x19u,0);
        choice(0x8360e4u,0xcu,1u,6u,-1);
        choice(0x8360e0u,0x10u,1u,5u,-1);
        const std::uint32_t e=n.u32(0x8360e8u),f=n.u32(0x8360ecu);
        if(e==0){n.p32(o+0x14u,0xffffffffu);n.p32(o+0x18u,0xffffffffu);}
        else if(e==1u){n.p32(o+0x14u,0);
            if(f==0)n.p32(o+0x18u,0xffffffffu);else if(f==1u)n.p32(o+0x18u,0);else if(f==2u)n.p32(o+0x18u,1u);}
        else if(e==2u){n.p32(o+0x14u,1u);
            if(f==0)n.p32(o+0x18u,0xfffffffdu);else if(f<=0x14u)n.p32(o+0x18u,f-1u);else n.p32(o+0x18u,n.u32(o+0x18u)-2u);}
        else if(e==3u){n.p32(o+0x14u,2u);
            if(f==0)n.p32(o+0x18u,0xffffffe9u);else if(f<=4u)n.p32(o+0x18u,f-1u);else n.p32(o+0x18u,n.u32(o+0x18u)-0x16u);}
        else if(e==4u){n.p32(o+0x14u,3u);
            if(f==0)n.p32(o+0x18u,0xffffffe5u);else if(f<=3u)n.p32(o+0x18u,f-1u);else n.p32(o+0x18u,n.u32(o+0x18u)-0x1au);}
        n.p32(o+0x1cu,0xffffffffu);
        choice(0x8360f4u,0x20u,1u,5u,-1);
        {const std::uint32_t h=n.u32(0x8360f0u);
            if(h==0)n.p32(o+0x24u,0xffffffffu);else if(h==2u)n.p32(o+0x24u,0);else if(h==3u)n.p32(o+0x24u,1u);}
        choice(0x8360f8u,0x28u,1u,2u,-1);
        n.p32(o+0x2cu,0xffffffffu);
        const std::uint32_t j=n.u32(0x8360fcu);
        n.p32(o+0x34u,0xffffffffu);
        choice(0x8360fcu,0x30u,1u,2u,-1);
        eax=j>2u?j-2u:0u;return true;}
#include "platform/bulk_native_net.inc"
    // 4593F0(pos, vel, a2, rec, flag, path, t): a point of a 15-key course path at time t.
    // The key e is the first one (from +638, cyclic) whose time +63C passes t, k the one before
    // it; each key's course record (+648, 16 bytes) gives two course points P0 / P1 (470210 /
    // 46FFC0, transformed by the record's matrix: 456290 inlined) and the key a point on that
    // segment at its distance (the float at path + (key + 50) * 32), set aside by its width +644. pos = the lerp of the two key points at t, vel = their difference
    // times (fraction at t - fraction at t - 1); then 40EFA0 / 449800 (a2 from that difference),
    // rec = e's record, flag = its +658, and the course block under pos (43EB60, 401810).
    // 0 when a record is not on the course.
    case 0x4593f0u:{const std::uint32_t o=k.args[5];const std::int32_t t=std::int32_t(k.args[6]);
        FrameGuardN fg(n,0x90u);auto L=[&](std::uint32_t off){return fg.at+off;};
        for(std::uint32_t j=0;j<0x90u;j+=4u)n.p32(fg.at+j,0);
        const std::int32_t start=std::int32_t(n.u32(o+0x638u));
        std::int32_t e=start;unsigned i=0;
        for(;i<15u;++i){if(std::int32_t(n.u32(o+std::uint32_t(e)*32u+0x63cu))>t)break;e=(e+1)%15;}
        if(i==15u)e=(start+14)%15;
        const std::int32_t kk=(e+14)%15;
        const std::uint32_t pk=o+std::uint32_t(kk)*32u,pe=o+std::uint32_t(e)*32u,R=L(0x54u),P0=L(0x64u),P1=L(0x78u);
        auto record=[&](std::uint32_t from){for(std::uint32_t j=0;j<16u;j+=4u)n.p32(R+j,n.u32(from+j));};
        auto on_owner=[&]{const std::uint32_t w=n.u32(R)==0?n.call(0x44bdd0u,{}):n.call(0x450560u,{n.call(0x44be00u,{})});return n.u32(R+0xcu)==w;};
        auto seg=[&]{return n.call(0x470210u,{n.u32(R),0u,std::uint32_t(std::int32_t(std::int8_t(n.u8(R+0xau))))});};
        auto point=[&](std::uint32_t s,std::uint32_t P){
            n.call(0x46ffc0u,{s+std::uint32_t(std::int32_t(std::int16_t(n.u16(R+8u))))*6u+4u,P});
            n.call(0x409f90u,{n.u32(R+4u)?n.call(0x44bec0u,{}):n.call(0x44bea0u,{})});
            n.call(0x40a7d0u,{P,P});n.call(0x40a010u,{});};
        auto fail=[&]{eax=0;return true;};
        record(pk+0x648u);
        if(!on_owner())return fail();
        std::uint32_t s=seg();if(n.u16(s)!=0x4f53u)return fail();
        point(s,P0);
        if(!n.call(0x46fe70u,{R,1u}))return fail();
        if(!on_owner())return fail();
        s=seg();if(n.u16(s)!=0x4f53u)return fail();
        point(s,P1);
        float dx,dy,dz,len3,len2;
        auto deltas=[&](bool x87_dy){
            dy=x87_dy?st(X87(n.f32(P1+4u))-X87(n.f32(P0+4u))):n.f32(P1+4u)-n.f32(P0+4u);
            dz=n.f32(P1+8u)-n.f32(P0+8u);dx=n.f32(P1)-n.f32(P0);
            const float sx=dx*dx,sz=dz*dz;
            len3=st(driving::x87_sqrt(X87(dy)*X87(dy)+X87(sx)+X87(sz)));
            len2=st(driving::x87_sqrt(X87(sx)+X87(sz)));
            n.pf(L(0x30u),dx);n.pf(L(0x34u),dy);n.pf(L(0x38u),dz);};
        deltas(false);
        const float one=n.f32(0x62806cu);
        {const float sa=n.f32(o+std::uint32_t(kk+50)*32u)/len3,w=n.f32(pk+0x644u),inv=one/len2;
            const float ax=sa*dx+n.f32(P0),ay=sa*dy+n.f32(P0+4u),az=sa*dz+n.f32(P0+8u);
            n.pf(L(0x3cu),inv*dz*w+ax);n.pf(L(0x40u),ay);n.pf(L(0x44u),az-inv*dx*w);}
        if(n.u16(pk+0x650u)!=n.u16(pe+0x650u)){
            record(pe+0x648u);
            if(!n.call(0x458410u,{R}))return fail();
            s=seg();if(n.u16(s)!=0x4f53u)return fail();
            point(s,P0);
            if(!n.call(0x46fe70u,{R,1u}))return fail();
            if(!n.call(0x458410u,{R}))return fail();
            s=seg();if(n.u16(s)!=0x4f53u)return fail();
            point(s,P1);
            deltas(true);}
        const float sb=n.f32(o+std::uint32_t(e+50)*32u)/len3,w=n.f32(pe+0x644u),inv=one/len2;
        const float bx=w*inv*dz+(sb*dx+n.f32(P0)),by=sb*dy+n.f32(P0+4u),bz=sb*dz+n.f32(P0+8u)-w*inv*dx;
        n.pf(L(0x48u),bx);n.pf(L(0x4cu),by);n.pf(L(0x50u),bz);
        const float ax=n.f32(L(0x3cu)),ay=n.f32(L(0x40u)),az=n.f32(L(0x44u));
        const std::int32_t tk=std::int32_t(n.u32(pk+0x63cu)),span=std::int32_t(n.u32(pe+0x63cu)-std::uint32_t(tk));
        const float fr=float(std::int32_t(std::uint32_t(t)-std::uint32_t(tk)))/float(span);
        const std::uint32_t pos=k.args[0],vel=k.args[1];
        n.pf(pos,(bx-ax)*fr+ax);n.pf(pos+4u,(by-ay)*fr+ay);n.pf(pos+8u,(bz-az)*fr+az);
        const float fr1=float(std::int32_t(std::uint32_t(t)-std::uint32_t(tk)-1u))/float(span),m=fr-fr1;
        n.pf(vel,(bx-ax)*m);n.pf(vel+4u,(by-ay)*m);n.pf(vel+8u,(bz-az)*m);
        n.call(0x40efa0u,{L(0x30u),L(0x3cu),L(0x48u)});
        n.call(0x449800u,{k.args[2],L(0x30u)});
        const std::uint32_t rec=k.args[3];
        for(std::uint32_t j=0;j<16u;j+=4u)n.p32(rec+j,n.u32(pe+0x648u+j));
        n.p16(k.args[4],n.u16(pe+0x658u));
        const std::uint32_t r=n.call(0x43eb60u,{0x400u,pos,L(0x24u),L(0x2cu),L(0x28u)});
        const std::uint32_t c=n.u32(L(0x24u));
        if(c!=0xffffffffu){n.p32(rec,r);n.p16(rec+8u,std::uint16_t(n.call(0x401810u,{r,c})));}
        eax=1;return true;}
    // 4FA890: the car-to-car contacts of the results scene (no reaction): every live car (event
    // records 8..1F) gets its flags +4 &= FBA6FFFF, +AE8 / +DD4 = 0x19A and its boxes reset as
    // the traffic pass does; then each pair within reach (radius |+D24| + model +18, 40F140)
    // has its box pairs tested both ways (4F9000, race_traffic's port), the hit records kept in
    // the boxes and +AE8 = the other car's +0 on a hit; last, each box's previous pose
    // (+338 / +354 / +360) takes the current one (+710 / +72C / +738).
    case 0x4fa890u:{
        FrameGuardN fg(n,0x200u);auto L=[&](std::uint32_t off){return fg.at+off;};
        auto live=[&](std::uint32_t id){return (n.u8(id+0x79fb48u)&3u)==2u;};
        auto car=[&](std::uint32_t id){return n.u32(0x799d18u+(id-8u)*0x3cu);};
        auto stf=[&](std::uint32_t bits){float f;std::memcpy(&f,&bits,4);return X87(f);};
        auto rec_clear=[&](std::uint32_t r){n.p32(r,0);for(std::uint32_t j=0;j<4u;++j){const std::uint32_t q=r+0xcu+j*0x34u;n.p32(q-4u,0);n.p32(q,0xffffffffu);n.p32(q-8u,0);}};
        for(std::uint32_t id=8;id<0x20u;++id){
            if(!live(id))continue;
            const std::uint32_t a=car(id);
            const std::uint32_t f=n.u32(a+4u)&0xfba6ffffu;
            n.p32(a+0xae8u,0x19au);n.p32(a+0xdd4u,0x19au);n.p32(a+4u,f);
            for(std::uint32_t kb=0;kb<n.u8(a+0x335u);++kb){
                const std::uint32_t bp=a+0x44cu+kb*0x1ecu;
                n.p32(bp-0xe0u,0);
                for(std::uint32_t j=0;j<4u;++j){const std::uint32_t q=bp-0xd4u+j*0x34u;n.p32(q-4u,0);n.p32(q,0xffffffffu);n.p32(q-8u,0);}
                n.p32(bp-0xcu,0);
                for(std::uint32_t j=0;j<4u;++j){const std::uint32_t q=bp+j*0x34u;n.p32(q-4u,0);n.p32(q,0xffffffffu);n.p32(q-8u,0);}
                for(std::uint32_t q=0;q<0x10u;q+=4u)n.p32(bp+0xc8u+q,0);
                for(std::uint32_t q=0;q<0x1cu;q+=4u)n.p32(bp+0x2c4u+q,n.u32(bp-0x114u+q));
                for(std::uint32_t q=0;q<0xcu;q+=4u)n.p32(bp+0x2e0u+q,n.u32(bp-0xf8u+q));
                for(std::uint32_t q=0;q<0xcu;q+=4u)n.p32(bp+0x2ecu+q,n.u32(bp-0xecu+q));
                if(n.f32(a+0xd24u)>n.f32(0x6281f0u)){
                    const float lo=n.f32(bp-0x10cu)+n.f32(a+0xd24u);n.pf(bp-0x10cu,lo);
                    const float hi=n.f32(bp-0x100u)+n.f32(a+0xd24u);
                    const float r=n.f32(bp-0xfcu),d=(lo-hi)*n.f32(0x628064u);
                    n.pf(bp-0x100u,hi);
                    const std::uint32_t q=fbits(r*r-d*d);
                    const X87 r1=stf(n.call(0x449380u,{n.call(0x449390u,{q})}));
                    n.pf(bp-0xf8u,st(X87(n.f32(bp-0x114u))-r1));
                    const X87 r2=stf(n.call(0x449380u,{n.call(0x449390u,{q})}));
                    n.pf(bp-0xecu,st(r2+X87(n.f32(bp-0x108u))));}
            }
        }
        const std::uint32_t R1=L(0x58u),R2=L(0x12cu);
        for(std::uint32_t id=8;id<0x20u;++id){
            if(!live(id))continue;
            const std::uint32_t a=car(id);
            n.call(0x409ef0u,{});
            {const std::uint32_t md=n.call(0x4866c0u,{std::uint32_t(std::int32_t(std::int8_t(n.u8(a+0x11u))))});
                const std::uint32_t rad=n.u32(md+0x18u);
                n.pf(L(0x20u),st(stf(n.call(0x449390u,{n.u32(a+0xd24u)}))+stf(rad)));}
            for(std::uint32_t idb=id+1u;idb<0x20u;++idb){
                if(!live(idb))continue;
                const std::uint32_t b=car(idb);
                const std::uint32_t md=n.call(0x4866c0u,{std::uint32_t(std::int32_t(std::int8_t(n.u8(b+0x11u))))});
                const std::uint32_t rad=n.u32(md+0x18u);
                const float radb=st(stf(n.call(0x449390u,{n.u32(b+0xd24u)}))+stf(rad));
                n.pf(L(0x14u),radb);
                const X87 dist=stf(n.call(0x40f140u,{b+0x14u,a+0x14u}));
                if(dist>=X87(n.f32(L(0x14u)))+X87(n.f32(L(0x20u))))continue;   // fcomip; jae (unordered falls through)
                if(!n.u8(a+0x335u))continue;
                const float halfb=n.f32(L(0x14u))*n.f32(0x628064u);
                for(std::uint32_t i=0;i<n.u8(a+0x335u);++i){
                    if(n.f32(b+0x2dcu)-halfb>n.f32(a+0x33cu+i*0x1ecu))continue;
                    rec_clear(R2);
                    if(!n.u8(b+0x335u))continue;
                    const float halfa=n.f32(L(0x20u))*n.f32(0x628064u);
                    for(std::uint32_t j=0;j<n.u8(b+0x335u);++j){
                        if(n.f32(a+0x2dcu)-halfa>n.f32(b+0x33cu+j*0x1ecu))continue;
                        rec_clear(R1);
                        bool hit=false;
                        if(bulk_boxes_4f9000(n.c,R1,b,a,j,i)){
                            const std::uint32_t dst=b+0x36cu+i*0xd4u+j*0x1ecu;
                            for(std::uint32_t q=0;q<0xd4u;q+=4u)n.p32(dst+q,n.u32(R1+q));
                            hit=true;}
                        if(bulk_boxes_4f9000(n.c,R2,a,b,i,j)){
                            const std::uint32_t dst=a+0x36cu+i*0x1ecu+j*0xd4u;
                            for(std::uint32_t q=0;q<0xd4u;q+=4u)n.p32(dst+q,n.u32(R2+q));
                            hit=true;}
                        if(hit)n.p32(a+0xae8u,n.u32(b));
                    }
                }
            }
            n.call(0x40a010u,{});
        }
        for(std::uint32_t id=8;id<0x20u;++id){
            if(!live(id))continue;
            const std::uint32_t a=car(id);
            for(std::uint32_t kb=0;kb<n.u8(a+0x335u);++kb){
                const std::uint32_t p=a+0x338u+kb*0x1ecu;
                for(std::uint32_t q=0;q<0x1cu;q+=4u)n.p32(p+q,n.u32(p+0x3d8u+q));
                for(std::uint32_t q=0;q<0xcu;q+=4u)n.p32(p+0x1cu+q,n.u32(p+0x3f4u+q));
                for(std::uint32_t q=0;q<0xcu;q+=4u)n.p32(p+0x28u+q,n.u32(p+0x400u+q));}
        }
        return true;}
    // 4B7D20: the results sequence. Kind 49EED0 = 3 / 4 first steps its result list (the request
    // 842864 when done: 4285A0, next one 428320 0x320000 / 0x320002 / 0x320007, 4B72F0 / 4B7360)
    // and in kind 4 may end at the last entry (43F900(0)). Then the step 842840 (table 4B864C,
    // each step falling into the next): 0 the camera / sounds, 12 the scene sounds and
    // effects, 13 the loads (448980, 4F21B0, 42DF90), 1 / 4..9 the race banks (43DBA0, 44A080,
    // 44AA80, 44C2E0, 44C310, 4F0380 / 4F0400, 4F10D0, 4F0430), 0xC..0x11 waiting for the
    // list, 0x14 the result scene (440590 / 440480, 4F0D10, 440110 sounds, 4871A0) then 0x15 /
    // 0x16; 0x15 waits for the 4 player cars (4B7200, 4BC9C0); above: the running scene
    // (clock 43F910: at 0x960 the result entry 4B1880 / 428320, kind 4 cars 4B7200 / 4BEAD0 /
    // 4FA890, before it the entry browser 4536F0 / 4B1DC0 / 4B1880; 4B0970, 49B2B0, the player
    // car's fade 842838 or its goal check 455940 / 4B7140, 42E020 at 0x3C, 43FA90).
    case 0x4b7d20u:{
        FrameGuardN fg(n,0x10u);const std::uint32_t L0c=fg.at,L10=fg.at+4u;n.p32(L0c,0);n.p32(L10,0);
        auto s32=[&](std::uint32_t a){return std::int32_t(n.u32(a));};
        auto u8r=[&](std::uint32_t v){return v&0xffu;};
        const std::uint32_t ebp=n.call(0x44c2c0u,{});
        const std::uint32_t edi=n.call(0x49eed0u,{});
        bool head_tail=false;   // 4B7E00 / 4B7E05: kind 4's end check
        bool check_end=false;
        if(edi==3u||edi==4u){
            if(n.call(0x428880u,{n.u32(0x842864u)})==3u&&s32(0x842864u)>=0&&s32(0x84282cu)<s32(0x842870u)){
                n.p32(0x84282cu,n.u32(0x84282cu)+1u);
                n.call(0x4285a0u,{n.u32(0x842864u)});
                if(edi==4u){
                    if(n.call(0x455c20u,{})>1u){n.p32(0x842864u,n.call(0x428320u,{0x320007u,edi,1u}));n.call(0x4b7360u,{});}
                    else n.p32(0x842864u,n.call(0x428320u,{0x320002u,edi,1u}));
                    check_end=true;}
                else{n.p32(0x842864u,n.call(0x428320u,{0x320000u,4u,1u}));n.call(0x4b72f0u,{2u});}
            }else head_tail=true;
        }
        if(head_tail&&edi==4u)check_end=true;
        if(check_end&&n.call(0x455c20u,{})==1u){
            if(n.u32(0x84282cu)!=n.u32(0x842870u))return true;
            if(n.call(0x428880u,{n.u32(0x842864u)})!=3u)return true;
            n.call(0x43f900u,{0u});return true;}
        auto cars_ready=[&]{   // 4B8399
            for(std::uint32_t i=0;i<4u;++i)if((n.u8(0x79fb50u+i)&3u)!=2u)return true;
            n.p32(0x842834u,0);n.call(0x4b7200u,{});n.call(0x4bc9c0u,{});n.p32(0x842840u,0x16u);return true;};
        const std::uint32_t state=n.u32(0x842840u);
        if(state<=0x15u){
            switch(state){
            case 0:
                if(n.call(0x453300u,{})&&!n.call(0x455b20u,{})&&!(edi==4u&&n.call(0x455c20u,{})==1u)){
                    n.call(0x401000u,{0u,u8r(n.call(0x49eef0u,{0u}))});
                    const std::uint32_t f=n.call(0x427aa0u,{u8r(n.call(0x49eef0u,{0u}))});
                    n.call(0x42e020u,{0u,f,0u});}
                n.call(0x44fcc0u,{0u});n.call(0x43db00u,{0u});
                n.call(0x49f510u,{8u,L0c,L10},L0c);   // ECX: lea ecx,[L0c] (49F510 pushes it)
                n.call(0x49ef20u,{n.u32(L0c)});n.call(0x49ef30u,{n.u32(L10)});
                n.p32(0x842840u,0x12u);
                [[fallthrough]];
            case 0x12:
                if(edi==4u){
                    const std::uint32_t i=n.call(0x455c10u,{})-1u;
                    n.call(0x49f800u,{i});
                    const std::uint32_t r=n.call(0x49f830u,{i});
                    n.call(0x448ad0u,{n.call(0x46bbe0u,{std::uint32_t(std::int32_t(std::int8_t(n.u8(r+0x28u))))}),8u});
                    n.call(0x499c00u,{});}
                else n.call(0x448ad0u,{n.call(0x46bbe0u,{u8r(n.call(0x49ef00u,{0u}))}),0u});   // its second word: 49EF00's pushed 0
                n.call(0x448ad0u,{0xbau,8u});n.call(0x448ad0u,{0x57u,8u});
                n.call(0x448ad0u,{n.call(0x488090u,{0u}),8u});n.call(0x448ad0u,{n.call(0x488090u,{1u}),8u});
                n.call(0x448ad0u,{0xbbu,8u});
                for(std::uint32_t v:{0u,2u,6u,10u,1u,3u,7u})n.call(0x448ad0u,{n.call(0x44dbb0u,{v}),9u});
                if(edi==4u){
                    n.call(0x448ad0u,{0xbcu,8u});
                    n.call(0x42deb0u,{0x2du,8u});n.call(0x429920u,{0x2du,8u});
                    n.call(0x42deb0u,{0x2bu,8u});n.call(0x429920u,{0x2bu,8u});}
                n.call(0x4f2020u,{6u,0u});n.call(0x4f2020u,{4u,0u});
                for(std::uint32_t v:{0x23u,0x24u,0x25u,0x26u,0x27u,0x22u})n.call(0x4f2020u,{v,1u});
                n.call(0x4f2020u,{0x20u,0u});
                if(!ebp){
                    const std::uint32_t md=n.u32(0x78024cu);
                    n.call(0x448ad0u,{md==1u||md==3u?0xc3u:0x12bu,9u});
                    n.call(0x4f2020u,{0x17u,1u});n.call(0x4f2020u,{0x21u,1u});}
                n.p32(0x842840u,0x13u);
                [[fallthrough]];
            case 0x13:
                if(!n.call(0x448980u,{}))return true;
                if(!n.call(0x4f21b0u,{}))return true;
                if(edi==4u&&!n.call(0x42df90u,{}))return true;
                n.p32(0x842840u,1u);
                [[fallthrough]];
            case 1:
                if(n.call(0x43dba0u,{n.call(0x44c220u,{0u}),0u}))return true;
                [[fallthrough]];
            case 2:case 3:
                n.p32(0x842840u,4u);
                [[fallthrough]];
            case 4:
                n.call(0x44a080u,{});
                n.p32(0x842840u,5u);
                [[fallthrough]];
            case 5:{
                const std::uint32_t r7=n.call(0x44c220u,{7u}),r6=n.call(0x44c220u,{6u}),r5=n.call(0x44c220u,{5u});
                if(n.call(0x44aa80u,{r5,r6,r7}))return true;
                n.p32(0x842840u,6u);}
                [[fallthrough]];
            case 6:
                n.call(0x44c2e0u,{});
                n.p32(0x842840u,7u);
                [[fallthrough]];
            case 7:
                if(n.call(0x44c310u,{n.call(0x44c220u,{4u}),0u}))return true;
                if(n.call(0x44c310u,{n.call(0x44c220u,{0xcu}),1u}))return true;
                n.p32(0x842840u,8u);
                [[fallthrough]];
            case 8:
                n.call(0x4f0380u,{0u});n.call(0x4f0400u,{0u});
                n.p32(0x842840u,9u);
                [[fallthrough]];
            case 9:
                if(n.call(0x4f10d0u,{n.call(0x44c220u,{8u}),0u}))return true;
                if(n.call(0x4f0430u,{n.call(0x44c220u,{0xau}),0u}))return true;
                [[fallthrough]];
            case 10:case 11:
                n.p32(0x842840u,0xcu);
                [[fallthrough]];
            case 12:case 13:case 14:case 15:case 16:case 17:
                if(n.u32(0x84282cu)!=n.u32(0x842870u))return true;
                if(n.call(0x428880u,{n.u32(0x842864u)})!=3u)return true;
                n.p32(0x842840u,0x14u);
                [[fallthrough]];
            case 0x14:{
                if(edi==4u){const std::uint32_t r=n.call(0x455c10u,{});n.call(0x440590u,{(r&0xffffff00u)|((r-1u)&0xffu)});}
                else{const std::uint32_t r=n.call(0x49ef10u,{});n.call(0x440480u,{u8r(n.call(0x49ef00u,{r})),r});}
                n.call(0x4f0d10u,{0u});n.call(0x4f0d10u,{1u});
                static const std::uint32_t snd[][2]={{0x167u,0x32u},{0x181u,0xdu},{0x186u,0x43u},{0x187u,0x14u},{0x18du,0x1bu},{0x183u,0x34u},{0x16au,0x38u},{0x16bu,0x3au}};
                for(const auto& s:snd)n.call(0x440110u,{s[0],s[1]});
                if(!ebp)n.call(0x440110u,{0x16cu,0x3bu});
                n.call(0x4518a0u,{});
                if(!(n.u8(0x842850u)&&n.u8(0x84286cu))&&edi!=4u){
                    const std::uint8_t b=n.u8(ebp+0x5c6b58u);
                    n.p8(L10,b);
                    if(std::int8_t(b)>0)n.call(0x4871a0u,{n.u32(L10)});}
                n.p32(0x842840u,edi==4u?0x15u:0x16u);
                n.call(0x4285a0u,{n.u32(0x842864u)});
                n.call(0x4b7630u,{});
                return true;}
            case 0x15:return cars_ready();
            }
        }
        // 4B83DD: the result scene running.
        const std::uint32_t clk=n.call(0x43f910u,{});
        if(clk==0x960u){
            const std::uint32_t e=std::uint32_t(std::int32_t(std::int8_t(n.u8(0x842884u))))*16u+n.u32(0x842824u);
            n.p32(0x84287cu,0);
            const std::uint32_t cnt=n.call(0x455c20u,{});
            const std::uint32_t kind=n.call(0x49eed0u,{});
            if(kind==3u){
                n.call(0x4b3e30u,{0u});
                n.call(0x4b1880u,{n.u32(e),n.u32(e+4u),n.u32(e+8u),n.u32(e+0xcu),n.u32(0x842878u),n.u32(0x84287cu),0u});}
            else if(kind==4u&&cnt>1u)n.p32(0x842854u,n.call(0x428320u,{n.u32(cnt*4u+0x5c6b68u),9u,2u}));
            n.p32(0x84285cu,0x960u);}
        auto browse=[&]{
            const std::uint32_t up=n.call(0x4536f0u,{0x40u}),down=n.call(0x4536f0u,{0x80u});
            if(n.call(0x4b1dc0u,{})&&n.call(0x43f910u,{})==0x384u){
                const std::uint32_t e=std::uint32_t(std::int32_t(std::int8_t(n.u8(0x842884u))))*16u+n.u32(0x842824u);
                const std::uint32_t w=n.u32(e+4u);
                if(w==2u||w==3u)return;
                n.call(0x4b1880u,{n.u32(e),w,n.u32(e+8u),n.u32(e+0xcu),5u,n.u32(0x84287cu),1u});return;}
            if(!(down|up))return;
            if(down){std::int32_t v=s32(0x842878u)+1;n.p32(0x842878u,std::uint32_t(v));if(v>4)n.p32(0x842878u,0);}
            if(up){std::int32_t v=s32(0x842878u)-1;n.p32(0x842878u,std::uint32_t(v));if(v<0)n.p32(0x842878u,4u);}
            const std::uint32_t e=std::uint32_t(std::int32_t(std::int8_t(n.u8(0x842884u))))*16u+n.u32(0x842824u);
            n.call(0x4b1880u,{n.u32(e),n.u32(e+4u),n.u32(e+8u),n.u32(e+0xcu),n.u32(0x842878u),n.u32(0x84287cu),1u});};
        if(n.call(0x49eed0u,{})==4u){n.call(0x4b7200u,{});n.call(0x4bead0u,{});n.call(0x4fa890u,{});}
        else if(std::int32_t(clk)<0x960)browse();
        n.call(0x4b0970u,{});
        if(!n.call(0x4872e0u,{})&&std::int16_t(n.call(0x49b2d0u,{}))>0)n.call(0x49b2b0u,{1u});
        if((n.u8(0x79fb50u)&3u)==2u){
            const std::uint32_t pc=n.u32(0x799d18u);
            if(std::int32_t(n.call(0x43f910u,{}))<0x3c){
                const float v=n.f32(0x842848u)+n.f32(0x842838u),top=n.f32(0x5b43b8u);
                n.pf(0x842838u,v);
                if(v>=top)n.pf(0x842838u,top);
                n.p32(0x842858u,n.u32(0x842858u)+1u);}
            else{
                const std::uint32_t r=n.call(0x43d470u,{n.u32(pc+0x5cu)});
                const std::int32_t lim=std::int32_t(r&0xffffu)-0x1e;
                if(n.call(0x455940u,{std::int32_t(std::int16_t(n.u16(pc+0x64u)))>=lim?1u:0u}))n.call(0x4b7140u,{});}
        }
        if(n.call(0x43f910u,{})==0x3cu)n.call(0x42e020u,{0u,0u,0x3cu});
        n.call(0x43fa90u,{});
        return true;}
    // 4CB460: the scalar deleting destructor: 4CAEB0, freed (5801A7) when bit 0 of the flag.
    case 0x4cb460u:n.call(0x4caeb0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4CD120: the scalar deleting destructor: 4CCAF0, freed (5801A7) when bit 0 of the flag.
    case 0x4cd120u:n.call(0x4ccaf0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4CE210: the scalar deleting destructor: 4CDEA0, freed (5801A7) when bit 0 of the flag.
    case 0x4ce210u:n.call(0x4cdea0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4CECC0: the scalar deleting destructor: 4CE830, freed (5801A7) when bit 0 of the flag.
    case 0x4cecc0u:n.call(0x4ce830u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4D06B0: the scalar deleting destructor: 4D00D0, freed (5801A7) when bit 0 of the flag.
    case 0x4d06b0u:n.call(0x4d00d0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4D5B20: the scalar deleting destructor: 4D5760, freed (5801A7) when bit 0 of the flag.
    case 0x4d5b20u:n.call(0x4d5760u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4D9080: the scalar deleting destructor: 4D8E70, freed (5801A7) when bit 0 of the flag.
    case 0x4d9080u:n.call(0x4d8e70u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 4DA3D0: the scalar deleting destructor: 4D9CB0, freed (5801A7) when bit 0 of the flag.
    case 0x4da3d0u:n.call(0x4d9cb0u,{},k.ecx);if(k.args[0]&1u)n.call(0x5801a7u,{k.ecx});eax=k.ecx;return true;
    // 45AE30: the demo record loader [7F1958].
    case 0x45ae30u:eax=n.u32(0x7f1958u);return true;
    // 45AF90 / 45AFA0: the word of the tables 64AA00 / 64AA18 at the index 4493C0.
    case 0x45af90u:eax=n.u32(n.call(0x4493c0u,{})*4u+0x64aa00u);return true;
    case 0x45afa0u:eax=n.u32(n.call(0x4493c0u,{})*4u+0x64aa18u);return true;
    // 46C450(a, b): 4FC390(a, b) on the object 7F9460.
    case 0x46c450u:eax=n.call(0x4fc390u,{k.args[0],k.args[1]},0x7f9460u);return true;
    // 47D950(a): 47CF40(a, 1), then a jump to 47D8B0 (the same arguments).
    case 0x47d950u:{PcRaceCall f=k;f.eax=n.call(0x47cf40u,{k.args[0],1u});f.ecx=0;eax=n.forward(0x47d8b0u,f);return true;}
    // 493DD0: a jump to 435FF0 on the object 98A708.
    case 0x493dd0u:{PcRaceCall f=k;f.ecx=0x98a708u;eax=n.forward(0x435ff0u,f);return true;}
    // 4BA790: at the step 0x12C (450670) 4BA3A0 and the sound 424940(0x5D).
    case 0x4ba790u:eax=n.call(0x450670u,{});if(eax==0x12cu){n.call(0x4ba3a0u,{});eax=n.call(0x424940u,{0x5du});}return true;
    // 4C5BD0 / 4C5DC0: the screen kind +4 = 0x53 and its text 51B7B0(5C9684, 0, 4) / (5C96D8, 0, 6)
    // on +34 (4C5DC0 also clears 84AA00 and sets 68C81C = 3); AL = 1.
    case 0x4c5bd0u:n.p32(k.ecx+4u,0x53u);eax=(n.call(0x51b7b0u,{0x5c9684u,0u,4u},k.ecx+0x34u)&~0xffu)|1u;return true;
    case 0x4c5dc0u:n.p32(k.ecx+4u,0x53u);eax=(n.call(0x51b7b0u,{0x5c96d8u,0u,6u},k.ecx+0x34u)&~0xffu)|1u;
        n.p8(0x84aa00u,0);n.p32(0x68c81cu,3u);return true;
    // 44F980 (ESI = the job): one step of a pending file job (see 44FB20, its only caller): step
    // 0 opens +10 (4239C0, mode 5A4584 when +20 = 1: 423F10, else 5A457C: 423CF0 into +1C), 1
    // waits for the read (423E30), sizes the name (580253) and starts the transfer (440D10 /
    // 440D50 by the kind +2C, 440D30, 440D70; 423CF0), 2 waits and closes (423BD0, step 4);
    // 440D90 brackets it. EAX = the closing 440D90's.
    case 0x44f980u:{const std::uint32_t s=k.esi;
        n.call(0x440d90u,{n.u32(s+0x10u)});
        auto end=[&](std::uint32_t ax){n.call(0x440d90u,{0u},0,ax);eax=ax;};   // 440D90 keeps EAX
        std::uint32_t step=n.u32(s+4u);
        if(step>2u){end(step-2u);return true;}
        if(step==0u){
            if(n.u32(s+0x20u)==1u){
                const std::uint32_t r=n.call(0x4239c0u,{n.u32(s+0x10u),0x5a4584u});n.p32(s+8u,r);
                if(!r){end(0);return true;}
                n.p32(s+0x1cu,n.call(0x423f10u,{r}));}
            else{
                const std::uint32_t r=n.call(0x4239c0u,{n.u32(s+0x10u),0x5a457cu});n.p32(s+8u,r);
                if(!r){end(0);return true;}
                n.p32(s+0xcu,n.call(0x423cf0u,{s+0x1cu,4u,0u,r,0u}));}
            n.p32(s+4u,1u);step=1u;}
        if(step==1u){
            if(n.u32(s+0x20u)!=1u&&!n.call(0x423e30u,{n.u32(s+8u),n.u32(s+0xcu)})){end(0);return true;}
            if(!n.u32(s+0x24u)){
                n.call(0x440d90u,{n.u32(s+0x10u)});
                {const std::uint32_t m=n.u32(s+0x2cu);n.call(0x440d10u,{m==2u||m==3u?1u:0u});}
                {const std::uint32_t m=n.u32(s+0x2cu);n.call(0x440d50u,{m==7u||m==1u||m==5u||m==4u||m==9u||m==3u?1u:0u});}
                const std::uint32_t len=n.call(0x580253u,{n.u32(s+0x1cu)+8u});
                const std::uint32_t c=n.u32(s+0x1cu)+len;
                n.p32(c,len);n.p32(c+4u,n.u32(s+0x2cu));n.p32(s+0x14u,c);
                n.call(0x440d30u,{});n.call(0x440d70u,{});
                n.p32(s+0x24u,n.u32(n.u32(s+0x14u)));}
            n.p32(s+0xcu,n.call(0x423cf0u,{n.u32(s+0x24u),n.u32(s+0x1cu),0u,n.u32(s+8u),0u}));
            n.p32(s+4u,2u);}
        if(n.call(0x423e30u,{n.u32(s+8u),n.u32(s+0xcu)})){
            n.call(0x440d90u,{0x44fb4du});   // no argument pushed: its stack word is 44F980's return address
            const std::uint32_t closed=n.call(0x423bd0u,{n.u32(s+8u)});
            n.p32(s+8u,0);n.p32(s+4u,4u);end(closed);return true;}
        end(0);
        return true;}
    // 44FB60: no area loader slot busy: 0 when one of 7D34D0.. (8 x 0x30) is used (+0) with its
    // step +4 in 0..2, else 1.
    case 0x44fb60u:
        eax=1;
        for(std::uint32_t q=0x7d34d0u;q<0x7d3650u;q+=0x30u){
            const std::int32_t st=std::int32_t(n.u32(q+4u));
            if(n.u32(q)&&st>=0&&st<=2){eax=0;break;}}
        return true;
    // 44FB20: the first pending file job of the table 7D34D0 (8 x 0x30: +0 used, +4 step 0..2)
    // advanced by 44F980 (ESI = the job). EAX = 0.
    case 0x44fb20u:{
        for(std::uint32_t s=0x7d34d0u;s<0x7d3650u;s+=0x30u){
            if(!n.u32(s))continue;
            const std::int32_t st0=std::int32_t(n.u32(s+4u));
            if(st0<0||st0>2)continue;
            n.callr(0x44f980u,{0,0,0,0,s,0});break;
        }
        eax=0;return true;}
    // 4961B0: the buffer 836354 freed (580C38), 836350 = 0, 836358 = 1.
    case 0x4961b0u:{const std::uint32_t b=n.u32(0x836354u);n.p32(0x836350u,0);eax=n.call(0x580c38u,{b});
        n.p32(0x836354u,0);n.p32(0x836358u,1u);return true;}
    // 496320: the records list (477320 entries, at most 100) into 8361C0: per entry (477330) its
    // bytes +72 / +73 and the word ftol(+20 * [628168]).
    case 0x496320u:{
        std::uint32_t cnt=n.call(0x477320u,{});n.p32(0x83639cu,cnt);
        if(cnt>100u){cnt=100u;n.p32(0x83639cu,cnt);}
        eax=cnt;
        for(std::uint32_t i=0;i<n.u32(0x83639cu);++i){
            const std::uint32_t e=n.call(0x477330u,{i});
            n.p8(0x8361c0u+i*4u,n.u8(e+0x72u));n.p8(0x8361c1u+i*4u,n.u8(e+0x73u));
            eax=ftol(X87(n.f32(e+0x20u))*X87(n.f32(0x628168u)));
            n.p16(0x8361c2u+i*4u,std::uint16_t(eax));
            eax=n.u32(0x83639cu);}
        return true;}
    // 49F3A0(p, on): with on, p += the offset of the course 44C2C0 (680AE8 + i * 16, x and y).
    case 0x49f3a0u:{const std::uint32_t i=n.call(0x44c2c0u,{});eax=i;
        if(k.args[1]){const std::uint32_t t=i*16u,p=k.args[0];
            n.pf(p,n.f32(t+0x680ae8u)+n.f32(p));n.pf(p+4u,n.f32(t+0x680aecu)+n.f32(p+4u));eax=p;}
        return true;}
    // 4C5D30 / 4C6120: destructors: their vtable 5C96C0 / 5C97A8, the model +34 released
    // (51BC30), the lists (465250: 4C6120 +14C first) and +38, the 48F4D0 base (EAX kept).
    case 0x4c5d30u:case 0x4c6120u:{const std::uint32_t o=k.ecx;
        n.p32(o,k.pc==0x4c5d30u?0x5c96c0u:0x5c97a8u);
        n.call(0x51bc30u,{},o+0x34u);
        if(k.pc==0x4c6120u)n.call(0x465250u,{},o+0x14cu);
        eax=n.call(0x465250u,{},o+0x38u);
        n.p32(o,0x5c18c8u);return true;}
    // 4C5BF0 / 4C5DF0 / 4C61A0: online menu screens' updates: the model +34 stepped (51BE30) and
    // the screen's answer (vtable +14(1)): 0 = accepted (440E00 on 4035F0's object, then by
    // the screen), 1 = 2 (4C61A0: +1F0 = 2 and 4C6050), 3 / 5 the model's back / next
    // (51BBA0 / 51BB10).
    case 0x4c5bf0u:{const std::uint32_t o=k.ecx;
        n.call(0x51be30u,{},o+0x34u);
        const std::uint32_t r=n.call(n.u32(n.u32(o)+0x14u),{1u},o);
        eax=0;
        if(r==0u){
            const std::uint32_t v=n.u32(0x68c164u+n.u32(o+0xe8u)*8u);n.p32(o+4u,v);
            if(v==8u){n.call(0x440e00u,{0u},n.call(0x4035f0u,{0u}));n.p32(o+4u,8u);eax=1;}
            else{
                n.call(0x440e00u,{1u},n.call(0x4035f0u,{1u}));
                if(!n.u8(0x7d68bcu)){n.p32(0x63aa6cu,1u);n.p32(o+4u,0x16u);eax=4;}
                else{n.p32(o+4u,7u);eax=1;}}}
        else if(r==1u)eax=2;
        else if(r==3u)n.call(0x51bba0u,{},o+0x34u);
        else if(r==5u)n.call(0x51bb10u,{},o+0x34u);
        return true;}
    case 0x4c5df0u:{const std::uint32_t o=k.ecx;
        n.call(0x51be30u,{},o+0x34u);
        n.p8(0x84aa00u,0);
        const std::uint32_t r=n.call(n.u32(n.u32(o)+0x14u),{1u},o);
        eax=0;
        if(r==0u){
            n.call(0x440e00u,{1u},n.call(0x4035f0u,{1u}));
            for(std::uint32_t i=0;;++i){const std::uint8_t c=n.u8(0x830c20u+i);n.p8(0x830c10u+i,c);if(!c)break;}
            const std::uint32_t m=n.u32(o+0xe8u);
            if(m==0u){n.p32(0x68c81cu,0);n.p32(0x7d68d8u,0x16u);n.call(0x454140u,{1u,1u});}
            else if(m==1u){n.p32(0x68c81cu,1u);n.p8(0x84aa00u,1u);n.p32(o+4u,0x1au);eax=4;}
            else{n.p32(0x68c81cu,2u);n.p32(0x7d68d8u,0x16u);n.call(0x454100u,{1u});}}
        else if(r==1u)eax=2;
        else if(r==3u)n.call(0x51bba0u,{},o+0x34u);
        else if(r==5u)n.call(0x51bb10u,{},o+0x34u);
        return true;}
    case 0x4c61a0u:{const std::uint32_t o=k.ecx;
        n.call(0x4659f0u,{},o+0x14cu);
        if(!n.call(0x4652e0u,{},o+0x14cu)&&n.u32(o+0x154u)!=0xffffffffu){eax=0;return true;}
        if(n.u8(o+0x1ecu)){eax=n.u32(o+0x1f0u);return true;}
        n.call(0x51be30u,{},o+0x34u);
        const std::uint32_t r=n.call(n.u32(n.u32(o)+0x14u),{1u},o);
        eax=0;
        if(r==0u){
            n.call(0x440e00u,{0u},n.call(0x4035f0u,{0u}));
            for(std::uint32_t i=0;;++i){const std::uint8_t c=n.u8(0x7c23e0u+i);n.p8(0x830c10u+i,c);if(!c)break;}
            n.call(0x4164f0u,{},0x659930u);
            if(n.u8(0x830c30u)){
                const std::uint32_t m=n.u32(o+0xe8u);
                if(m==0u){n.p32(0x7d68d8u,0x16u);n.call(0x454140u,{0u,1u});}
                else if(m==1u){n.p32(0x7d68d8u,0x16u);n.call(0x454220u,{1u});n.call(0x454100u,{0u});}
                else n.call(0x4c6050u,{},o);}
            else n.call(0x48fc70u,{0u},0x659930u);}
        else if(r==1u){n.p32(o+0x1f0u,2u);n.call(0x4c6050u,{},o);}
        else if(r==3u)n.call(0x51bba0u,{},o+0x34u);
        else if(r==5u)n.call(0x51bb10u,{},o+0x34u);
        return true;}
    // 4C5FE0: the screen kind +4 = 0x53, +1EC / +1F0 cleared, its text 51B7B0(5C9760, 0, 4) on
    // +34, the fade +14C started (465860(4400DF, 0, 14, 4, 3, 0, 0, 1, 1, 1, 0), 465970); AL = 1.
    case 0x4c5fe0u:{const std::uint32_t o=k.ecx;
        n.p8(o+0x1ecu,0);n.p32(o+0x1f0u,0);n.p32(o+4u,0x53u);
        n.call(0x51b7b0u,{0x5c9760u,0u,4u},o+0x34u);
        n.call(0x465860u,{0x4400dfu,0u,0xeu,4u,3u,0u,0u,0x3f800000u,0x3f800000u,0x3f800000u,0u},o+0x14cu);
        eax=(n.call(0x465970u,{},o+0x14cu)&~0xffu)|1u;return true;}
    // 4C6050: the model +34 released (51BC30), the fade +14C restarted backwards (465250,
    // 465860(4400DF, 14, 0, 4, 3, 0, 0, 1, 1, -1, 0), 465970), +1EC = 1.
    case 0x4c6050u:{const std::uint32_t o=k.ecx;
        n.call(0x51bc30u,{},o+0x34u);n.call(0x465250u,{},o+0x14cu);
        n.call(0x465860u,{0x4400dfu,0xeu,0u,4u,3u,0u,0u,0x3f800000u,0x3f800000u,0xbf800000u,0u},o+0x14cu);
        eax=n.call(0x465970u,{},o+0x14cu);n.p8(o+0x1ecu,1u);return true;}
    // 499CC0: unless 43F860, 48B140 and, for the race kinds 780258 0..2 / 6..9, the course music
    // 428460(2F0002 / 2F0003 / 2F0000 / 2F0001 by the mode 78024C, else the caller's ECX word,
    // 2, 0, 0, 0x77).
    case 0x499cc0u:{
        eax=n.call(0x43f860u,{});if(eax&0xffu)return true;
        n.call(0x48b140u,{});
        const std::uint32_t m=n.u32(0x780258u);eax=n.u32(0x78024cu);
        if(m>9u||(m>=3u&&m<=5u))return true;
        const std::uint32_t e=eax;
        const std::uint32_t id=e==0u?0x2f0002u:e==1u?0x2f0003u:e==2u?0x2f0000u:e==3u?0x2f0001u:k.ecx;   // push ecx at entry: [esp]
        eax=n.call(0x428460u,{id,2u,0u,0u,0x77u});return true;}
    // 4B7380: the result sequence reset (ECX = its first request id): 40EC60(-1), 43F940(0),
    // 44C0A0(0), 49FA60, 49A650, 44C0D0, 49A650, 4EFB50(0), 49B2A0(60), 455C20, the request
    // 428320(ECX, 4, 1) into 842864 and the sequence words cleared (842870 = 1, 842851 = 3).
    case 0x4b7380u:{
        n.call(0x40ec60u,{0xffffffffu});n.call(0x43f940u,{0u});n.call(0x44c0a0u,{0u});
        n.call(0x49fa60u,{});n.call(0x49a650u,{});n.call(0x44c0d0u,{});n.call(0x49a650u,{});
        n.call(0x4efb50u,{0u});n.call(0x49b2a0u,{0x3cu});
        n.p32(0x842840u,0);n.p32(0x842860u,0);n.p32(0x842830u,1u);n.p32(0x842820u,0);
        n.call(0x455c20u,{});
        eax=n.call(0x428320u,{k.ecx,4u,1u});
        n.p8(0x842875u,0);n.p32(0x842878u,0);n.p32(0x84285cu,0);n.p32(0x84287cu,0);n.p32(0x84282cu,0);
        n.p8(0x842850u,0);n.p8(0x842874u,0);n.p8(0x84286cu,0);n.p8(0x842828u,0);
        n.p32(0x842864u,eax);n.p32(0x842870u,1u);n.p8(0x842851u,3u);return true;}
    // 4B7450: the result sequence start: the course / camera set (kind 4: 43F940(3), 44C0A0(1);
    // else the replay course 43F950 / 44DA00 when 842850 and 84286C, 43F940(0), 44C0A0(842874 or
    // 49EEE0)), the resets as 4B7380 plus 401050, the first request (842868 = 320006 / 320002
    // by kind) 428320(842868, 4, 1) into 842864 (kind 3 drops 687778 first, 4285A0), the
    // entry 842884 kept when 0 <= it < 84284C, 842870 = 1 (kind 3) / 455C20 != 1 (kind 4),
    // 842838 = 0, 842858 = 0, 84283C = -1, 842848 = [6280E8].
    case 0x4b7450u:{
        n.call(0x455c20u,{});n.call(0x40ec60u,{0xffffffffu});
        if(n.call(0x49eed0u,{})==4u){n.call(0x43f940u,{3u});n.call(0x44c0a0u,{1u});}
        else{
            if(n.u8(0x842850u)&&n.u8(0x84286cu)){n.call(0x43f950u,{1u});n.call(0x44da00u,{1u,0u});}
            n.call(0x43f940u,{0u});
            const std::uint32_t v=n.u8(0x842850u)?std::uint32_t(n.u8(0x842874u)):n.call(0x49eee0u,{});
            n.call(0x44c0a0u,{v});}
        n.call(0x49fa60u,{});n.call(0x49a650u,{});n.call(0x44c0d0u,{});n.call(0x49a650u,{});
        n.call(0x4efb50u,{0u});n.call(0x49b2a0u,{0x3cu});n.call(0x401050u,{});
        n.p32(0x842840u,0);n.p32(0x842860u,0);n.p32(0x842830u,1u);n.p32(0x842820u,0);
        {const std::uint32_t t=n.call(0x49eed0u,{});if(t==3u)n.p32(0x842868u,0x320006u);else if(t==4u)n.p32(0x842868u,0x320002u);}
        n.p32(0x842864u,n.call(0x428320u,{n.u32(0x842868u),4u,1u}));
        if(n.call(0x49eed0u,{})==3u){n.call(0x4285a0u,{n.u32(0x687778u)});n.p32(0x687778u,0xffffffffu);}
        {const std::int8_t e=std::int8_t(n.u8(0x842884u));const std::int32_t lim=std::int32_t(n.u32(0x84284cu));
            n.p8(0x842875u,0);n.p32(0x842878u,0);n.p32(0x84285cu,0);n.p32(0x84287cu,0);
            if(!(std::int32_t(e)<lim&&e>=0))n.p8(0x842884u,0);}
        eax=n.call(0x49eed0u,{});n.p32(0x84282cu,0);
        if(eax==3u)n.p32(0x842870u,1u);
        else if(eax==4u){eax=n.call(0x455c20u,{})!=1u?1u:0u;n.p32(0x842870u,eax);}
        n.pf(0x842838u,0.f);n.p32(0x842858u,0);n.p32(0x84283cu,0xffffffffu);n.p32(0x842848u,n.u32(0x6280e8u));
        return true;}
    // 465DF0: the text table of the language 4493C0 (file 64B91C[i], mode 62563C) read whole into
    // 7F8D70 (the previous one freed, 580BC2; 580253 / 423CB0 / 423BD0), its offset list from +8
    // (7F8D74) relocated and each UTF-16 string narrowed in place; 7F8D78 = the count.
    case 0x465df0u:{
        n.p32(0x7f8d78u,0);
        const std::uint32_t f=n.call(0x4239c0u,{n.u32(n.call(0x4493c0u,{})*4u+0x64b91cu),0x62563cu});
        eax=0;if(!f)return true;
        const std::uint32_t size=n.call(0x423f10u,{f});
        if(const std::uint32_t old=n.u32(0x7f8d70u))n.call(0x580bc2u,{old});
        const std::uint32_t buf=n.call(0x580253u,{size});n.p32(0x7f8d70u,buf);
        n.call(0x423cb0u,{buf,1u,size,f});
        n.call(0x423bd0u,{f});
        const std::uint32_t b=n.u32(0x7f8d70u);
        std::uint32_t s=b+8u;n.p32(0x7f8d74u,s);
        if(!n.u32(s))return true;
        std::uint32_t cnt=n.u32(0x7f8d78u);
        do{
            std::uint32_t a=n.u32(s)+b;n.p32(s,a);
            std::uint32_t o=a;
            while(n.u16(a)){n.p8(o,n.u8(a));a+=2u;++o;}
            n.p8(o,0);s+=4u;++cnt;
        }while(n.u32(s));
        n.p32(0x7f8d78u,cnt);return true;}
    // 411B20(object): Release (vtable +8) when not null; 1.
    case 0x411b20u:if(const std::uint32_t p=k.args[0])n.call(n.u32(n.u32(p)+8u),{p});eax=1;return true;
    // 44C9C0: the area kind of the current area record (7D3188 +28 into 7D33BC, 0x78 each), 0x42
    // when it has none or when 48B310 and 48B350 both hold.
    case 0x44c9c0u:{
        const bool skip=(n.call(0x48b310u,{})&0xffu)&&(n.call(0x48b350u,{})&0xffu);
        if(!skip){const std::uint32_t v=n.u32(n.u32(0x7d3188u)+0x28u);if(v!=0xffffffffu){eax=n.u32(v*0x78u+n.u32(0x7d33bcu));return true;}}
        eax=0x42u;return true;}
    // 453EB0(id, value) (ECX = the list): the record 453E70(id) gets +26C = 1 and +26D = value.
    case 0x453eb0u:eax=n.call(0x453e70u,{k.args[0]},k.ecx);if(eax){n.p8(eax+0x26cu,1u);n.p8(eax+0x26du,std::uint8_t(k.args[1]));}return true;
    // 4EFED0(which): 6A5DC4 = the 6 words of 6A5DDC, or 84BD08 = the 24 words of 84C8E8.
    case 0x4efed0u:
        if(k.args[0]){for(std::uint32_t i=0;i<0x18u;i+=4u)n.p32(0x6a5dc4u+i,n.u32(0x6a5ddcu+i));eax=n.u32(0x6a5de8u);}
        else{for(std::uint32_t i=0;i<0x60u;i+=4u)n.p32(0x84bd08u+i,n.u32(0x84c8e8u+i));eax=n.u32(0x84c93cu);}
        return true;
    // 4F2060(i): the save file slot i (84D978 + i * 16, state +4): 0 starts its load
    // (44FD80 of the name 5DA2DC % [84D970 + i * 16] into 84DE78, state 1; done (state 2) when i
    // is past 84DE70 or 84DD68[i] is set), 1 polls it (44F880) and finishes (44FC60(job,
    // &84DD68[i], &i, slot), state 2); 1 while loading.
    case 0x4f2060u:{const std::uint32_t i=k.args[0],s=i*16u;
        const std::uint32_t st=n.u32(0x84d97cu+s);
        eax=0;
        if(st==0u){
            if(std::int32_t(i)>=std::int32_t(n.u32(0x84de70u))||n.u32(i*4u+0x84dd68u)){n.p32(0x84d97cu+s,2u);return true;}
            n.call(0x5802ddu,{0x84de78u,0x5da2dcu,n.u32(s+n.u32(0x84d970u))});
            n.p32(0x84d980u+s,n.call(0x44fd80u,{0x84de78u,n.u32(0x84d984u+s)}));
            n.p32(0x84d97cu+s,1u);eax=1;return true;}
        if(st==1u){
            if(!n.call(0x44f880u,{n.u32(0x84d980u+s)})){eax=1;return true;}
            FrameGuardN fg(n,4u);n.p32(fg.at,i);   // &i: the argument's own stack slot
            n.call(0x44fc60u,{n.u32(0x84d980u+s),i*4u+0x84dd68u,fg.at,0x84d978u+s});
            n.p32(0x84d980u+s,0);n.p32(0x84d97cu+s,2u);}
        return true;}
    // 4F2130: the save slots' loader step: the slot in progress (6A81E8) first, else the first
    // slot not done (4F2060, 6A81E8 = it); 84DE64 = 0 when all are done.
    case 0x4f2130u:{
        eax=0;if(!n.u32(0x84de64u))return true;
        if(const std::uint32_t e=n.u32(0x6a81e8u);e!=0xffffffffu){
            if(n.call(0x4f2060u,{e})){eax=1;return true;}
            n.p32(0x6a81e8u,0xffffffffu);}
        for(std::uint32_t i=0,a=0x84d97cu;a<0x84dd6cu;++i,a+=16u)
            if(n.u32(a)!=2u){n.call(0x4f2060u,{i});n.p32(0x6a81e8u,i);eax=1;return true;}
        n.p32(0x84de64u,0);return true;}
    // 458460 (EAX = the record, EDI = the point; result in XMM0, its bits in EAX here): the
    // point's parameter along the record's course segment P0 -> P1 (each point 46FFC0,
    // transformed as 456290), clamped to 0..1; 0 when the record is not on the course.
    case 0x458460u:{const std::uint32_t rec=k.eax,P=k.edi;float t=0.f;
        [&]{
            FrameGuardN fh(n,0x60u);auto L=[&](std::uint32_t off){return fh.at+off;};
            for(std::uint32_t j=0;j<0x60u;j+=4u)n.p32(fh.at+j,0);
            const std::uint32_t R=L(0x1cu),P0=L(0x2cu),P1=L(0x40u);
            for(std::uint32_t j=0;j<16u;j+=4u)n.p32(R+j,n.u32(rec+j));
            auto on_owner=[&]{const std::uint32_t v=n.u32(R)==0?n.call(0x44bdd0u,{}):n.call(0x450560u,{n.call(0x44be00u,{})});return n.u32(R+0xcu)==v;};
            auto seg=[&]{return n.call(0x470210u,{n.u32(R),0u,std::uint32_t(std::int32_t(std::int8_t(n.u8(R+0xau))))});};
            auto point=[&](std::uint32_t s,std::uint32_t Q){
                n.call(0x46ffc0u,{s+std::uint32_t(std::int32_t(std::int16_t(n.u16(R+8u))))*6u+4u,Q});
                n.call(0x409f90u,{n.u32(R+4u)?n.call(0x44bec0u,{}):n.call(0x44bea0u,{})});
                n.call(0x40a7d0u,{Q,Q});n.call(0x40a010u,{});};
            if(!on_owner())return;
            std::uint32_t s=seg();if(n.u16(s)!=0x4f53u)return;
            point(s,P0);
            if(!n.call(0x46fe70u,{R,1u}))return;
            if(!n.call(0x458410u,{R}))return;
            s=seg();if(n.u16(s)!=0x4f53u)return;
            point(s,P1);
            const float p0x=n.f32(P0),p0y=n.f32(P0+4u),p0z=n.f32(P0+8u);
            const float dx=n.f32(P1)-p0x,dz=n.f32(P1+8u)-p0z,dy=n.f32(P1+4u)-p0y;
            const float len2=dz*dz+dy*dy+dx*dx;
            n.pf(L(0x10u),dx);n.pf(L(0x14u),dy);n.pf(L(0x18u),dz);
            n.pf(L(4u),n.f32(P)-p0x);n.pf(L(8u),n.f32(P+4u)-p0y);n.pf(L(0xcu),n.f32(P+8u)-p0z);
            n.pf(L(0u),len2);
            float bits_dot;{const std::uint32_t r=n.call(0x40efd0u,{L(0x10u),L(4u)});std::memcpy(&bits_dot,&r,4);}
            t=st(X87(bits_dot)/X87(len2));
            const float one=n.f32(0x62806cu);
            if(!(X87(t)<X87(one))&&!std::isnan(t)){t=one;return;}
            if(0.f>t)t=0.f;
        }();
        eax=fbits(t);return true;}
    // 45A5D0(car): a path-driven car's step: its path (7E16F8 + (id - 8) * 0x85C) gives +DCC,
    // +DD0 and the position word +260; 4593F0 at the clock 4F53C0 places it (pos +14, vel +20,
    // the angles into +2C / +2E / +30 through 4493B0(a * [6282C0]), the record +5C, its +260);
    // a record change on/off the course moves +25E by 43D470; the path flags +4 set +DC8, +12,
    // +D21, +11, the bits of +2F0 / +C5C and +B58 = 0x12; +B08 = 0; +1050 = the progress of the
    // position along the record's segment (458460, register arguments: inlined).
    case 0x45a5d0u:{const std::uint32_t o=k.args[0];
        FrameGuardN fg(n,0x30u);const std::uint32_t V=fg.at+0x10u,Ang=fg.at+0x1cu;
        for(std::uint32_t j=0;j<0x30u;j+=4u)n.p32(fg.at+j,0);
        n.call(0x4f53c0u,{});
        const std::uint32_t path=(n.u32(o)-8u)*0x85cu+0x7e16f8u,rec=o+0x5cu,flag=o+0x260u;
        const std::uint32_t old=n.u32(o+0x5cu);
        n.p16(o+0xdd0u,n.u16(path+0xeu));n.p32(o+0xdccu,n.u32(path));n.p16(flag,n.u16(path+0x10u));
        n.call(0x4593f0u,{o+0x14u,V,Ang,rec,flag,path,n.call(0x4f53c0u,{})});
        auto step=[&](std::uint32_t arg,bool add){const std::uint16_t d=std::uint16_t(n.call(0x43d470u,{arg}));
            n.p16(o+0x25eu,std::uint16_t(add?n.u16(o+0x25eu)+d:n.u16(o+0x25eu)-d));};
        const bool near=std::int16_t(n.u16(o+0x64u))<0x32;
        if(!n.u32(rec)){if(old){if(near)step(1u,true);else step(0u,false);}}
        else if(!old){if(near)step(0u,true);else step(1u,false);}
        for(std::uint32_t j=0;j<12u;j+=4u)n.p32(o+0x20u+j,n.u32(V+j));
        const std::uint16_t w=std::uint16_t(n.u16(o+0x25eu)+n.u16(o+0x64u));
        const float kk=n.f32(0x6282c0u);
        n.p16(flag,w);
        n.p16(o+0x2cu,std::uint16_t(n.call(0x4493b0u,{fbits(n.f32(Ang)*kk)})));
        n.p16(o+0x2eu,std::uint16_t(n.call(0x4493b0u,{fbits(n.f32(Ang+4u)*kk)})));
        n.p16(o+0x30u,std::uint16_t(n.call(0x4493b0u,{fbits(n.f32(Ang+8u)*kk)})));
        auto b4=[&]{return n.u32(path+4u);};
        n.p8(o+0xdc8u,std::uint8_t((b4()>>3)&0xfu));n.p8(o+0x12u,std::uint8_t((b4()>>11)&3u));
        n.p8(o+0xd21u,std::uint8_t((b4()>>19)&0xfu));n.p8(o+0x11u,std::uint8_t((b4()>>13)&0x1fu));
        if(b4()&0x40000u)n.p32(o+0x2f0u,n.u32(o+0x2f0u)&~2u);
        {std::uint32_t v=n.u32(o+0x2f0u);v^=((b4()>>17)^v)&2u;n.p32(o+0x2f0u,v);
         v=((b4()>>21)&0x3cu)|(v&0xffffff83u);n.p32(o+0x2f0u,v);
         v^=((b4()>>20)^v)&0x380u;n.p32(o+0x2f0u,v);}
        {std::uint32_t v=n.u32(o+0xc5cu);v^=((b4()>>21)^v)&0x200u;n.p32(o+0xc5cu,v);
         v^=((b4()>>21)^v)&0x400u;n.p32(o+0xc5cu,v);
         v=(b4()&1u)?v&~1u:v|1u;n.p32(o+0xc5cu,v);}
        if(b4()&4u)n.p32(o+0xb58u,0x12u);
        n.pf(o+0xb08u,0.f);
        // 458460 (EAX = the record, EDI = the point): register arguments, result in XMM0.
        float t;{const std::uint32_t r=n.callr(0x458460u,{rec,0,0,0,0,o+0x14u});std::memcpy(&t,&r,4);}
        n.pf(o+0x1050u,t);
        return true;}
    // 48BDD0(model, base): a loaded model's offsets made pointers (+ base): +4 / +C, each part's
    // +20 (0x24 apart, count +0) and its elements (0x4C apart, count +1C: 48BD40 inlined, EAX =
    // the element, EDX = base: +8 / +C and, by the flags +49, +30..+44), each +C entry's +10
    // (0x18 apart, count +8). Null words stay null.
    case 0x48bdd0u:{const std::uint32_t p=k.args[0],base=k.args[1];
        if(!p)return true;
        auto rel=[&](std::uint32_t a){if(const std::uint32_t v=n.u32(a))n.p32(a,v+base);};
        rel(p+4u);rel(p+0xcu);
        for(std::int32_t i=0;i<std::int32_t(n.u32(p));++i){
            const std::uint32_t s=n.u32(p+4u)+std::uint32_t(i)*0x24u;
            rel(s+0x20u);
            for(std::int32_t j=0;j<std::int32_t(n.u32(s+0x1cu));++j){
                const std::uint32_t a=n.u32(s+0x20u)+std::uint32_t(j)*0x4cu;
                rel(a+8u);rel(a+0xcu);
                const std::uint8_t f=n.u8(a+0x49u);
                for(std::uint32_t b=0;b<6u;++b)if(f>>b&1u)rel(a+0x30u+b*4u);}}
        for(std::int32_t r=0;r<std::int32_t(n.u32(p+8u));++r)rel(n.u32(p+0xcu)+std::uint32_t(r)*0x18u+0x10u);
        return true;}
    // 429AC0 (EAX = the bank): each model of the bank 956938[i] (offset list from +0, 0-ended)
    // made a pointer, relocated (48BDD0(model, bank)) and its parts' faces tagged with the
    // bank (429B00 inlined, EBX = the model: each +C entry's +10 list (count +C, 0x14 apart)
    // |= (i + 0x20) << 16).
    case 0x429ac0u:{const std::uint32_t i=k.eax,b=n.u32(i*4u+0x956938u);
        eax=i;if(!n.u32(b))return true;
        const std::uint32_t tag=(i+0x20u)<<16;
        for(std::uint32_t s=b;;s+=4u){
            const std::uint32_t mdl=n.u32(s)+b;n.p32(s,mdl);
            n.call(0x48bdd0u,{mdl,b});
            const std::uint32_t r=n.u32(s);
            for(std::int32_t e=0;e<std::int32_t(n.u32(r+8u));++e){
                const std::uint32_t en=n.u32(r+0xcu)+std::uint32_t(e)*0x18u;
                for(std::int32_t q=0;q<std::int32_t(n.u32(en+0xcu));++q){
                    const std::uint32_t a=n.u32(en+0x10u)+std::uint32_t(q)*0x14u;n.p32(a,n.u32(a)|tag);}}
            eax=n.u32(s+4u);if(!eax)break;}
        return true;}
    // 456290 (EAX = the record's matrix flag, ESI = a point): the point through the course
    // matrix (44BEC0 when EAX, else 44BEA0: 409F90, 40A7D0(p, p), 40A010). EAX: 40A7D0's
    // result (D3DXVec3TransformCoord's pOut); the tail jump to 40A010 leaves it.
    case 0x456290u:{
        n.call(0x409f90u,{k.eax?n.call(0x44bec0u,{}):n.call(0x44bea0u,{})});
        const std::uint32_t out=n.call(0x40a7d0u,{k.esi,k.esi});
        n.call(0x40a010u,{},0,out);eax=out;return true;}
    // 48BD40 (EAX = an element, EDX = the base): +8 / +C and, by the flags +49, +30..+44 made
    // pointers (null words stay null).
    case 0x48bd40u:{const std::uint32_t a=k.eax,base=k.edx;
        auto rel=[&](std::uint32_t at){if(const std::uint32_t v=n.u32(at))n.p32(at,v+base);};
        rel(a+8u);rel(a+0xcu);
        const std::uint8_t f=n.u8(a+0x49u);
        for(std::uint32_t b=0;b<6u;++b)if(f>>b&1u)rel(a+0x30u+b*4u);
        eax=a;return true;}
    // 429B00 (EBX = a model, [esp+4] = the tag): each +C entry's +10 list (count +C, 0x14
    // apart) |= tag << 16.
    case 0x429b00u:{const std::uint32_t r=k.ebx,tag=k.args[0]<<16;
        std::int32_t e=0;
        for(;e<std::int32_t(n.u32(r+8u));++e){
            const std::uint32_t en=n.u32(r+0xcu)+std::uint32_t(e)*0x18u;
            for(std::int32_t q=0;q<std::int32_t(n.u32(en+0xcu));++q){
                const std::uint32_t a=n.u32(en+0x10u)+std::uint32_t(q)*0x14u;n.p32(a,n.u32(a)|tag);}}
        eax=std::int32_t(n.u32(r+8u))>0?std::uint32_t(e):n.u32(r+8u);return true;}
    // 448850(i): the text table i (7C2800 + i * 0x48, state +14): 0 starts it (42E0B0, state 1),
    // 0 / 1 then 42E0D0(633558[i], i); 1, or 0 for other states.
    case 0x448850u:{const std::uint32_t i=k.args[0],e=i*0x48u+0x7c2800u;
        const std::uint32_t st=n.u32(e+0x14u);
        if(st>1u){eax=0;return true;}
        if(st==0u){n.call(0x42e0b0u,{});n.p32(e+0x14u,1u);}
        n.call(0x42e0d0u,{n.u32(i*4u+0x633558u),i});
        eax=1;return true;}
    // 42EF70: once (95B23C), 95A448 = master 957BE4 - 1 and 42EE10(EAX = A0010000, ECX =
    // master >> 1) (register arguments).
    case 0x42ef70u:
        eax=n.u32(0x95b23cu);if(eax)return true;
        {const std::uint32_t m=n.u32(0x957be4u);n.p32(0x95a448u,m-1u);
         eax=n.callr(0x42ee10u,{0xa0010000u,std::uint32_t(std::int32_t(m)>>1)});}
        n.p32(0x95b23cu,1u);return true;
    // 4462A0(mode) (ECX = a fade): its sprite +18 started (465860(+B8, from, to, 4, kind, 0, 0, 1,
    // 1, 1, 0), 465970) over the frames of its row +8 (+BC frames each, from +C0): mode 0 the
    // first frame to the end (kind 1), 1 the first frame held (kind 0), else the whole row
    // (kind 3).
    case 0x4462a0u:{const std::uint32_t o=k.ecx,m=k.args[0];
        const std::uint32_t row=n.u32(o+8u),per=n.u32(o+0xbcu),first=n.u32(o+0xc0u);
        std::uint32_t a,d,s;
        if(m==0u){const std::uint32_t e=per*row;d=first+e;a=e+1u;s=1u;}
        else if(m==1u){a=per*row+first;d=a;s=0u;}
        else{a=row*per+first;d=(row+1u)*per;s=3u;}
        n.call(0x465860u,{n.u32(o+0xb8u),a,d,4u,s,0u,0u,0x3f800000u,0x3f800000u,0x3f800000u,0u},o+0x18u);
        eax=n.call(0x465970u,{},o+0x18u);return true;}
    // 4586F0: the object 85DED0 deleted (vtable +0(1)) and cleared.
    case 0x4586f0u:{const std::uint32_t p=n.u32(0x85ded0u);eax=k.eax;
        if(p){eax=n.call(n.u32(n.u32(p)),{1u},p);n.p32(0x85ded0u,0);}
        return true;}
    // 4662F0 (EDX = a ghost record): its size: 0x120 + per sample (+F8 of them, the flag byte
    // first) 0x1C / 0x14 for the first, 0x10 / 8 after (bit 0 of the sample's byte).
    case 0x4662f0u:{const std::uint32_t r=k.edx,cnt=n.u32(r+0xf8u);
        std::uint32_t at=r+0x120u,sz=0x120u;
        for(std::uint32_t i=0;i<cnt;++i){const std::uint32_t d=(n.u8(at)&1u)?(i?0x10u:0x1cu):(i?8u:0x14u);sz+=d;at+=d;}
        eax=sz;return true;}
    // 4664B0 / 4665E0 (AX = the car colour, < 0: 450320): the ghost record 7F9228 written:
    // name 830C10 at +104, tag "NHOT", colour +11D (4664B0 only when it has samples and the
    // time 4505D0 passed 600: +4 = 451180(1), the 15 x 4 lap words 450610(row, i) from +8,
    // +F8 = [7F8EF4]); then its checksum (a 0x9E00 buffer: 4662F0 size, 449A60 copy of 0x9CAC,
    // +FC = 0xFFFF, 449A80) into +FC.
    case 0x4664b0u:case 0x4665e0u:{
        const std::uint16_t colour=std::uint16_t(k.eax);
        if(k.pc==0x4664b0u){
            eax=n.u32(0x7f9228u);if(!n.u32(eax+0xf8u))return true;
            eax=n.call(0x4505d0u,{});if(std::int32_t(eax)<=0x258)return true;}
        const std::uint32_t s=n.u32(0x7f9228u);
        for(std::uint32_t i=0;;++i){const std::uint8_t c=n.u8(0x830c10u+i);n.p8(s+0x104u+i,c);if(!c)break;}
        n.p32(s,0x544f484eu);
        if(std::int16_t(colour)<0){const std::uint32_t v=n.call(0x450320u,{});n.p8(n.u32(0x7f9228u)+0x11du,std::uint8_t(v));}
        else n.p8(s+0x11du,std::uint8_t(colour));
        if(k.pc==0x4664b0u){
            n.p32(n.u32(0x7f9228u)+4u,n.call(0x451180u,{1u}));
            for(std::uint32_t row=0,off=8u;off<0xf8u;++row)
                for(std::uint32_t i=0;i<4u;++i,off+=4u){const std::uint32_t v=n.call(0x450610u,{row,i});n.p32(n.u32(0x7f9228u)+off,v);}
            n.p32(n.u32(0x7f9228u)+0xf8u,n.u32(0x7f8ef4u));}
        const std::uint32_t buf=n.call(0x580253u,{0x9e00u});
        const std::uint32_t rec=n.u32(0x7f9228u);
        const std::uint32_t size=n.callr(0x4662f0u,{0,0,rec});
        n.p32(rec+0x100u,size);
        for(std::uint32_t i=0;i<0x9e00u;i+=4u)n.p32(buf+i,0);
        n.call(0x449a60u,{buf,rec,0x9cacu});
        n.p32(buf+0xfcu,0xffffu);
        const std::uint32_t sum=n.call(0x449a80u,{buf,size})&0xffffu;
        n.p32(buf+0xfcu,sum);n.p32(n.u32(0x7f9228u)+0xfcu,sum);
        eax=n.call(0x580bc2u,{buf});return true;}
    // 412700, ESI = voice set: the first present non-playing buffer.
    // GetStatus writes the local status; its HRESULT is deliberately ignored.
    case 0x412700u:{
        const std::uint32_t o=k.esi;
        if(!n.u32(o+4u)){eax=0;return true;}
        FrameGuardN status(n,4u);
        for(std::uint32_t i=0;i<n.u32(o+0x10u);++i){
            const std::uint32_t b=n.u32(n.u32(o+4u)+i*0x48u);
            if(!b)continue;
            n.p32(status.at,0);
            n.call(n.u32(n.u32(b)+0x24u),{b,status.at});
            if(!(n.u8(status.at)&1u)){n.p32(o+0x18u,i);eax=i;return true;}
        }
        eax=0xffffffffu;return true;
    }
    // 4122E0, ESI = device owner, ECX = voice slot: append one fade.
    // The counter is converted through the PC's two x87 multiplications.
    case 0x4122e0u:{
        const std::uint32_t o=k.esi,count=n.u32(o+0x104u);
        if(std::int32_t(count)>=0x20){eax=0x80004005u;return true;}
        n.p32(o+4u+count*4u,k.ecx);
        FrameGuardN counter(n,8u);
        n.call(n.u32(0x5960fcu),{counter.at});
        const std::uint64_t raw=(std::uint64_t(n.u32(counter.at+4u))<<32)|n.u32(counter.at);
        std::int64_t tick;std::memcpy(&tick,&raw,sizeof tick);
        auto dbl=[&](std::uint32_t a){const std::uint64_t u=(std::uint64_t(n.u32(a+4u))<<32)|n.u32(a);double v;std::memcpy(&v,&u,sizeof v);return v;};
        const X87 elapsed=X87(static_cast<long long>(tick))*X87(dbl(o+0x110u))*X87(dbl(0x628098u));
        const std::uint32_t slot=n.u32(o+4u+n.u32(o+0x104u)*4u);
        n.pf(slot+0x44u,driving::x87_float(elapsed));
        n.p32(o+0x104u,n.u32(o+0x104u)+1u);
        eax=0;return true;
    }
    // 412770(flags, volume, frequency, pan, fade duration, fade target),
    // EDI = voice set: select, optionally queue a fade, restore/refill, play.
    // Property and Play HRESULTs are ignored; the selected index is returned.
    case 0x412770u:{
        const std::uint32_t o=k.edi;
        if(!n.u32(o+4u)){eax=0x800401f0u;return true;}
        const std::uint32_t index=n.callr(0x412700u,{0,0,0,0,o});
        if(index==0xffffffffu){eax=index;return true;}
        const std::uint32_t offset=index*0x48u;
        auto slot=[&]{return n.u32(o+4u)+offset;};
        const std::uint32_t b=n.u32(slot());
        n.p32(slot()+0x38u,k.args[4]);
        n.pf(slot()+0x3cu,driving::x87_float(X87(ffrom(k.args[5]))));
        n.p32(slot()+0x40u,k.args[1]);
        std::uint32_t volume=k.args[1];
        if(X87(ffrom(k.args[4]))>X87(0.f)){
            volume=std::uint32_t(-10000);
            n.callr(0x4122e0u,{0,slot(),0,0,n.u32(0x74358cu)});
        }
        if(!b){eax=0x80004005u;return true;}
        FrameGuardN restored(n,4u);n.p32(restored.at,k.args[4]);
        eax=n.callr(0x412690u,{0,0,0,restored.at,b});
        if(std::int32_t(eax)<0)return true;
        if(n.u32(restored.at)){
            eax=n.callr(0x4124e0u,{o},{b,0u});
            if(std::int32_t(eax)<0)return true;
        }
        auto method=[&](std::uint32_t at){return n.u32(n.u32(b)+at);};
        if(n.u8(o+0x14u)&0x80u)n.call(method(0x3cu),{b,volume});
        if(k.args[2]!=0xffffffffu&&(n.u8(o+0x14u)&0x20u))n.call(method(0x44u),{b,k.args[2]});
        if(n.u8(o+0x14u)&0x40u)n.call(method(0x40u),{b,k.args[3]});
        n.call(method(0x30u),{b,0u,0u,k.args[0]});
        n.p32(o+0x1cu,n.u32(o+0x1cu)+1u);
        eax=index;return true;
    }
    // 412690 (ESI = buffer, EBX = optional restored flag): S_FALSE when
    // not lost. Restoration uses the original pair of Restore calls per retry;
    // only DSERR_BUFFERLOST repeats, with Sleep(10) after the first call.
    case 0x412690u:{
        const std::uint32_t b=k.esi;
        if(!b){eax=0x800401f0u;return true;}
        if(k.ebx)n.p32(k.ebx,0);
        FrameGuardN status(n,4u);n.p32(status.at,k.ecx);
        eax=n.call(n.u32(n.u32(b)+0x24u),{b,status.at});
        if(std::int32_t(eax)<0)return true;
        if(!(n.u8(status.at)&2u)){eax=1;return true;}
        do{
            if(n.call(n.u32(n.u32(b)+0x50u),{b})==0x88780096u)
                n.call(n.u32(0x596100u),{10u});
            eax=n.call(n.u32(n.u32(b)+0x50u),{b});
        }while(eax==0x88780096u);
        if(k.ebx)n.p32(k.ebx,1u);
        eax=0;return true;
    }
    // 4124E0(buffer, loop), EAX = voice owner: restore, lock the full
    // buffer, rewind/read and pad or loop, then unlock. The first rewind
    // and Unlock HRESULTs are ignored, matching the original.
    case 0x4124e0u:{
        const std::uint32_t o=k.eax,b=k.args[0];
        if(!b){eax=0x800401f0u;return true;}
        eax=n.callr(0x412690u,{0,0,0,0,b});
        if(std::int32_t(eax)<0)return true;
        FrameGuardN frame(n,12u);
        for(std::uint32_t off=0;off<12u;off+=4u)n.p32(frame.at+off,0);
        eax=n.call(n.u32(n.u32(b)+0x2cu),{b,0u,n.u32(o+8u),frame.at,frame.at+4u,0u,0u,0u});
        if(std::int32_t(eax)<0)return true;
        auto reader=[&]{return n.u32(o+0xcu);};
        auto method=[&](std::uint32_t off){return n.u32(n.u32(reader())+off);};
        n.call(method(0x1cu),{},reader());
        const std::uint32_t at=n.u32(frame.at),length=n.u32(frame.at+4u),read=frame.at+8u;
        eax=n.call(method(0x10u),{at,length,read},reader());
        if(std::int32_t(eax)<0)return true;
        std::uint32_t got=n.u32(read);
        auto silence=[&](std::uint32_t start){
            const std::uint8_t value=n.u16(n.u32(reader()+4u)+0xeu)==8u?0x80u:0u;
            for(std::uint32_t i=start;i<length;++i)n.p8(at+i,value);
        };
        if(!got)silence(0);
        else if(got<length){
            if(!k.args[1])silence(got);
            else do{
                eax=n.call(method(0x1cu),{},reader());
                if(std::int32_t(eax)<0)return true;
                eax=n.call(method(0x10u),{at+got,length-got,read},reader());
                if(std::int32_t(eax)<0)return true;
                got+=n.u32(read);
            }while(got<length);
        }
        n.call(n.u32(n.u32(b)+0x4cu),{b,at,length,0u,0u});
        eax=0;return true;
    }

    // 412AD0 (ESI = a voice set, EAX = a voice or < 0 for all): whether the voice's DirectSound
    // buffer (+4 table, 0x48 apart; count +10) plays: GetStatus (vtable +24) bit 0, ORed over
    // all voices; 0 without buffers.
    // 412880 (ESI = the voice set, EAX = voice index or negative for all):
    // GetStatus tests playing bit 0; each playing buffer is stopped, rewound,
    // and removed from the active count. Only Stop HRESULTs form the result.
    case 0x412880u:{
        const std::uint32_t o=k.esi;
        if(!n.u32(o+4u)){eax=0x800401f0u;return true;}
        FrameGuardN status(n,4u);n.p32(status.at,k.ecx);
        std::uint32_t result=0;
        auto one=[&](std::uint32_t index){
            const std::uint32_t offset=index*0x48u;
            auto buffer=[&]{return n.u32(n.u32(o+4u)+offset);};
            std::uint32_t b=buffer();
            n.call(n.u32(n.u32(b)+0x24u),{b,status.at});
            if(!(n.u8(status.at)&1u))return;
            b=buffer();result|=n.call(n.u32(n.u32(b)+0x48u),{b});
            b=buffer();n.call(n.u32(n.u32(b)+0x34u),{b,0u});
            n.p32(o+0x1cu,n.u32(o+0x1cu)-1u);
        };
        if(std::int32_t(k.eax)>=0)one(k.eax);
        else for(std::uint32_t i=0;i<n.u32(o+0x10u);++i)one(i);
        eax=result;return true;
    }
    case 0x412ad0u:{const std::uint32_t o=k.esi;const std::int32_t i=std::int32_t(k.eax);
        if(!n.u32(o+4u)){eax=0;return true;}
        FrameGuardN fg(n,4u);const std::uint32_t S=fg.at;
        auto status=[&](std::uint32_t p){n.p32(S,0);n.call(n.u32(n.u32(p)+0x24u),{p,S});return n.u32(S)&1u;};
        if(i>=0){const std::uint32_t e=n.u32(o+4u)+std::uint32_t(i)*0x48u;
            if(!n.u32(e)){eax=0;return true;}
            eax=status(n.u32(n.u32(o+4u)+std::uint32_t(i)*0x48u));return true;}
        std::uint32_t r=0;
        for(std::uint32_t j=0;j<n.u32(o+0x10u);++j){const std::uint32_t p=n.u32(n.u32(o+4u)+j*0x48u);if(p)r|=status(p);}
        eax=r;return true;}
    // 412CE0(buffer, bytes, format, flags) (ESI = the voice object, EBX = its channel count): the
    // single-voice object (vtable 625D40 then 625D3C): a 0x48 voice table (580C33) holding the
    // buffer, +8 / +C / +10 = 1 / +14, 4124E0(EAX = it; first buffer, 0), the counters cleared,
    // +28 / +34 = EBX. EAX = the object.
    case 0x412ce0u:{const std::uint32_t o=k.esi;
        n.p32(o,0x625d40u);
        const std::uint32_t t=n.call(0x580c33u,{0x48u});n.p32(o+4u,t);
        if(t){n.p32(t,k.args[0]);n.p32(n.u32(o+4u)+4u,0);
            n.p32(o+8u,k.args[1]);n.p32(o+0x10u,1u);n.p32(o+0xcu,k.args[2]);n.p32(o+0x14u,k.args[3]);
            n.callr(0x4124e0u,{o},{n.u32(n.u32(o+4u)),0u});}
        for(std::uint32_t f:{0x18u,0x1cu,0x20u,0x24u,0x2cu,0x30u})n.p32(o+f,0);
        n.p32(o,0x625d3cu);n.p32(o+0x28u,k.ebx);n.p32(o+0x34u,k.ebx);
        eax=o;return true;}
    // 4123B0(a, b, c) (ESI = the voice object, EDI = the voice count, EBX = their buffers): the
    // voice table (0x48 each: buffer, 0) and its words, 4124E0(EAX = it; first buffer, 0);
    // +18 / +1C = 0 (nothing with no voices). EAX = the object.
    case 0x4123b0u:{const std::uint32_t o=k.esi,cnt=k.edi;
        n.p32(o,0x625d40u);eax=o;
        if(!cnt)return true;
        const std::uint32_t t=n.call(0x580c33u,{cnt*0x48u});n.p32(o+4u,t);
        if(t){
            for(std::uint32_t i=0;i<cnt;++i){n.p32(n.u32(o+4u)+i*0x48u,n.u32(k.ebx+i*4u));n.p32(n.u32(o+4u)+i*0x48u+4u,0);}
            n.p32(o+8u,k.args[0]);n.p32(o+0x10u,cnt);n.p32(o+0xcu,k.args[1]);n.p32(o+0x14u,k.args[2]);
            n.callr(0x4124e0u,{o},{n.u32(n.u32(o+4u)),0u});}
        n.p32(o+0x18u,0);n.p32(o+0x1cu,0);
        eax=o;return true;}
    // 411B60(window, cooperative level), ESI = device owner: replace the
    // previous COM device, initialize its cooperative level and clock scale.
    // Failed external calls retain the same partial ownership as the PC code.
    case 0x411b60u:{
        const std::uint32_t o=k.esi;
        if(const std::uint32_t old=n.u32(o)){
            n.call(n.u32(n.u32(old)+8u),{old});
            n.p32(o,0);
        }
        eax=n.call(n.u32(0x596018u),{0u,o,0u});
        if(std::int32_t(eax)<0)return true;
        const std::uint32_t ds=n.u32(o);
        eax=n.call(n.u32(n.u32(ds)+0x18u),{ds,k.args[0],k.args[1]});
        if(std::int32_t(eax)<0)return true;
        n.p32(o+0x104u,0);n.p32(o+0x108u,0);
        FrameGuardN fg(n,8u);
        n.call(n.u32(0x596104u),{fg.at});
        const std::uint64_t raw=(std::uint64_t(n.u32(fg.at+4u))<<32)|n.u32(fg.at);
        std::int64_t frequency;std::memcpy(&frequency,&raw,sizeof frequency);
        const std::uint64_t constant=(std::uint64_t(n.u32(0x6280acu))<<32)|n.u32(0x6280a8u);
        double one;std::memcpy(&one,&constant,sizeof one);
        const double scale=double(X87(one)/X87(static_cast<long long>(frequency)));
        std::uint64_t bits;std::memcpy(&bits,&scale,sizeof bits);
        n.p32(o+0x110u,std::uint32_t(bits));n.p32(o+0x114u,std::uint32_t(bits>>32));
        eax=0;return true;
    }
    // 411BD0(device) (ECX = bits per sample, EBX = channels, EDI = rate): the primary buffer
    // (CreateSoundBuffer with flags 1) set to that PCM format (SetFormat), then released;
    // the HRESULT (800401F0 without a device).
    case 0x411bd0u:{const std::uint32_t ds=n.u32(k.args[0]);
        if(!ds){eax=0x800401f0u;return true;}
        FrameGuardN fg(n,0x40u);auto F=[&](std::uint32_t off){return fg.at+off;};
        for(std::uint32_t j=0;j<0x40u;j+=4u)n.p32(fg.at+j,0);
        n.p32(F(0x18u),0x24u);n.p32(F(0x1cu),1u);
        eax=n.call(n.u32(n.u32(ds)+0xcu),{ds,F(0x18u),F(0),0u});
        if(std::int32_t(eax)<0)return true;
        const std::uint16_t bits=std::uint16_t(k.ecx),ch=std::uint16_t(k.ebx);
        const std::uint16_t align=std::uint16_t(std::uint16_t(bits>>3)*ch);
        const std::uint32_t W=F(4u);
        for(std::uint32_t j=0;j<0x10u;j+=4u)n.p32(W+j,0);
        n.p16(W,1u);n.p16(W+2u,ch);n.p32(W+4u,k.edi);n.p32(W+8u,std::uint32_t(align)*k.edi);n.p16(W+0xcu,align);n.p16(W+0xeu,bits);n.p16(W+0x10u,0);
        const std::uint32_t buf=n.u32(F(0));
        eax=n.call(n.u32(n.u32(buf)+0x38u),{buf,W});
        if(std::int32_t(eax)<0)return true;
        if(const std::uint32_t b=n.u32(F(0)))n.call(n.u32(n.u32(b)+8u),{b});
        eax=0;return true;}
    // 411F60(out, wave, kind, flags, guid x4, bytes per frame) (ECX = frame count, EDX = the
    // device pointer): a voice: the wave reader (kind 1: 413070, 0x98 bytes; 3: 4138B0, 0x2E0)
    // opened (vtable +4(wave, 0, 1)), a DirectSound buffer of count * bytes (flags | 0x10000,
    // the reader's format +4, the guid) and its 412CE0 object into *out; HRESULTs 800401F0 /
    // 80070057 / 8007000E on failures.
    case 0x411f60u:{const std::uint32_t pdev=k.edx,out=k.args[0],wave=k.args[1],kind=k.args[2];
        if(!n.u32(pdev)){eax=0x800401f0u;return true;}
        if(!wave||!out||(kind!=1u&&kind!=3u)){eax=0x80070057u;return true;}
        std::uint32_t obj=0;
        if(kind==1u){const std::uint32_t p=n.call(0x5802cfu,{0x98u});obj=p?n.callr(0x413070u,{p}):0u;}
        else{const std::uint32_t p=n.call(0x5802cfu,{0x2e0u});obj=p?n.call(0x4138b0u,{p}):0u;}
        if(!obj){eax=0x8007000eu;return true;}
        n.call(n.u32(n.u32(obj)+4u),{wave,0u,1u},obj);
        const std::uint32_t bytes=k.ecx*k.args[8];
        FrameGuardN fg(n,0x40u);auto F=[&](std::uint32_t off){return fg.at+off;};
        for(std::uint32_t j=0;j<0x40u;j+=4u)n.p32(fg.at+j,0);
        const std::uint32_t D=F(0x18u),B=F(0x10u);
        n.p32(D,0x24u);n.p32(D+4u,k.args[3]|0x10000u);n.p32(D+8u,bytes);n.p32(D+0x10u,n.u32(obj+4u));
        for(std::uint32_t j=0;j<4u;++j)n.p32(D+0x14u+j*4u,k.args[4+j]);
        const std::uint32_t ds=n.u32(pdev);
        eax=n.call(n.u32(n.u32(ds)+0xcu),{ds,D,B,0u});
        if(std::int32_t(eax)<0)return true;
        const std::uint32_t m=n.call(0x5802cfu,{0x38u});
        if(m)n.p32(out,n.callr(0x412ce0u,{0,0,0,k.args[8],m},{n.u32(B),bytes,obj,k.args[3]}));
        else n.p32(out,0);
        eax=0;return true;}
    // 412D90(voice, loop): a streaming voice's refill: its buffer (+4 table, first) restored
    // (412690(ESI = buffer, EBX = &lost); when lost, 4124E0 restarts it), the next +28 bytes at
    // +2C locked (Lock: a wrap is 8000FFFF), filled from the wave reader +C (vtable +10 Read;
    // at the end: silence 0x80 / 0 by the format's bits and +30 = 1, or with loop rewound by
    // vtable +1C and read again), unlocked; the play position (GetCurrentPosition) advances
    // +24 (wrapping at the size +8) and +20; an ended voice past the reader's length (vtable
    // +18) is stopped (+48); +2C moves on modulo +8. HRESULT (800401F0 without buffer / reader).
    case 0x412d90u:{const std::uint32_t o=k.args[0];
        if(!n.u32(o+4u)||!n.u32(o+0xcu)){eax=0x800401f0u;return true;}
        FrameGuardN fg(n,0x24u);auto D=[&](std::uint32_t off){return fg.at+off;};
        for(std::uint32_t j=0;j<0x24u;j+=4u)n.p32(fg.at+j,0);
        n.p32(D(0x1cu),o);
        auto buf=[&]{return n.u32(n.u32(o+4u));};
        auto vt=[&](std::uint32_t obj,std::uint32_t off){return n.u32(n.u32(obj)+off);};
        eax=n.callr(0x412690u,{0,0,0,D(0xcu),buf()});
        if(std::int32_t(eax)<0)return true;
        if(n.u32(D(0xcu))){
            const std::int32_t r=std::int32_t(n.callr(0x4124e0u,{o},{buf(),0u}));
            eax=r>=0?0u:std::uint32_t(r);return true;}
        {const std::uint32_t b=buf();
         eax=n.call(vt(b,0x2cu),{b,n.u32(o+0x2cu),n.u32(o+0x28u),D(0),D(0x1cu),D(8u),D(0x14u),0u});}
        if(std::int32_t(eax)<0)return true;
        if(n.u32(D(8u))){eax=0x8000ffffu;return true;}
        const std::uint32_t w=n.u32(o+0xcu);
        auto silence=[&](std::uint32_t at,std::uint32_t len){
            const std::uint8_t v=n.u16(n.u32(n.u32(o+0xcu)+4u)+0xeu)==8u?0x80u:0u;
            for(std::uint32_t i=0;i<len;++i)n.p8(at+i,v);};
        if(!n.u32(o+0x30u)){
            eax=n.call(vt(w,0x10u),{n.u32(D(0)),n.u32(D(0x1cu)),D(4u)},w);
            if(std::int32_t(eax)<0)return true;
            std::uint32_t got=n.u32(D(4u));
            if(got<n.u32(D(0x1cu))){
                if(!k.args[1]){silence(got+n.u32(D(0)),n.u32(D(0x1cu))-got);n.p32(o+0x30u,1u);}
                else do{
                    eax=n.call(vt(n.u32(o+0xcu),0x1cu),{},n.u32(o+0xcu));
                    if(std::int32_t(eax)<0)return true;
                    const std::uint32_t wr=n.u32(o+0xcu);
                    eax=n.call(vt(wr,0x10u),{n.u32(D(0))+got,n.u32(D(0x1cu))-got,D(4u)},wr);
                    if(std::int32_t(eax)<0)return true;
                    got+=n.u32(D(4u));
                }while(got<n.u32(D(0x1cu)));}}
        else{silence(n.u32(D(0)),n.u32(D(0x1cu)));n.p32(D(4u),n.u32(D(0x1cu)));}
        const std::uint32_t len1=n.u32(D(0x1cu));
        {const std::uint32_t b=buf();n.call(vt(b,0x4cu),{b,n.u32(D(0)),len1,0u,0u});}
        {const std::uint32_t b=buf();eax=n.call(vt(b,0x10u),{b,D(0x10u),0u});}
        if(std::int32_t(eax)<0)return true;
        const std::uint32_t prev=n.u32(o+0x20u),play=n.u32(D(0x10u));
        const std::uint32_t adv=play<prev?n.u32(o+8u)-prev+play:play-prev;
        n.p32(o+0x24u,n.u32(o+0x24u)+adv);n.p32(o+0x20u,play);
        if(n.u32(o+0x30u)){
            const std::uint32_t total=n.call(vt(n.u32(o+0xcu),0x18u),{},n.u32(o+0xcu));
            if(!(n.u32(o+0x24u)<total)){const std::uint32_t b=buf();n.call(vt(b,0x48u),{b});}}
        if(!n.u32(o+8u))throw std::runtime_error("412D90: divide by zero (DIV)");
        n.p32(o+0x2cu,(n.u32(o+0x2cu)+len1)%n.u32(o+8u));
        eax=0;return true;}
    // 465790 (ECX = a headline resource): reset: values 0, its request +8 dropped (4285A0 unless
    // +24) and -1, position / scale +40.. 0 / 1 (copies at +4C / +70), counters cleared, +8 / +C
    // / +10 = -1, +18 = 1.
    case 0x465790u:{const std::uint32_t o=k.ecx;
        n.p32(o,0);n.p32(o+4u,0);
        if(n.u32(o+8u)!=0xffffffffu){
            if(!n.u32(o+0x24u))n.call(0x4285a0u,{n.u32(o+8u)});
            n.p32(o+8u,0xffffffffu);n.p32(o+0x2cu,0);n.p32(o+0x28u,0);}
        for(std::uint32_t f:{0x40u,0x44u,0x48u,0x4cu,0x50u,0x54u})n.pf(o+f,0.f);
        const std::uint32_t one=n.u32(0x62806cu);
        for(std::uint32_t f:{0x64u,0x68u,0x6cu,0x70u,0x74u,0x78u})n.p32(o+f,one);
        for(std::uint32_t f:{0x1cu,0x20u,0x24u,0x28u,0x88u,0x8cu,0x90u,0x94u,0x98u,0x9cu})n.p32(o+f,0);
        n.p32(o+8u,0xffffffffu);n.p32(o+0xcu,0xffffffffu);n.p32(o+0x10u,0xffffffffu);n.p32(o+0x18u,1u);
        eax=one;return true;}
    // 465AA0 (ECX = a headline resource): its number drawn by its kind +24 (none without a
    // request +8): 1 the value +0 (4BAB40 text kind 5), 2 the pair +0 / +4 (with 429530's
    // marker when +28; kinds 12, the second line grey), 3 / 4 the scaled value (x [5B033C] in the
    // other language 7C24BC) with its unit sprite 42D280 (3003D / 3003C), 3 in grey; positions
    // from 64B270 / 64B274 + the resource's +40 / +44.
    case 0x465aa0u:{const std::uint32_t o=k.ecx;
        const std::uint32_t kind=n.u32(o+0x24u);
        if(!kind||n.u32(o+8u)==0xffffffffu)return true;
        FrameGuardN fg(n,0x10u);const std::uint32_t B=fg.at;
        float scale;std::uint32_t font;
        if(!n.u32(0x7c24bcu)){scale=n.f32(0x62806cu);font=0x3003du;}else{scale=n.f32(0x5b033cu);font=0x3003cu;}
        auto print=[&](std::uint32_t v){n.call(0x5802ddu,{B,0x5b0334u,v});};
        auto fx=[&](std::uint32_t c){return std::uint32_t(cvtt_ss(float(std::int32_t(n.u32(0x64b270u)))+n.f32(o+0x40u)+n.f32(c)));};
        auto fy=[&](std::uint32_t c){return std::uint32_t(cvtt_ss(float(std::int32_t(n.u32(0x64b274u)))+n.f32(o+0x44u)+n.f32(c)));};
        auto fy2=[&]{return std::uint32_t(cvtt_ss(float(std::int32_t(n.u32(0x64b274u)))+n.f32(o+0x44u)+n.f32(0x6281ccu)-n.f32(0x6282d4u)));};
        auto text=[&](std::uint32_t x,std::uint32_t y,std::uint32_t k5,std::uint32_t col){n.call(0x4bab40u,{2u,x,y,B,k5,col});};
        if(kind==1u){print(n.u32(o));const std::uint32_t y=fy(0x6281ccu),x=fx(0x6281c8u);text(x,y,5u,0xffffffffu);return true;}
        if(kind==2u){
            if(n.u32(o+4u)!=0xffffffffu&&n.u32(o+0x28u)==1u){
                n.call(0x429530u,{0x460062u,0x43340000u,0xc2dc0000u,0xbu,0u});
                print(n.u32(o));{const std::uint32_t y=fy(0x5b0330u),x=fx(0x5b032cu);text(x,y,0xcu,0xffffffffu);}
                print(n.u32(o+4u));{const std::uint32_t y=fy2(),x=fx(0x5b032cu);text(x,y,0xcu,0xffff8080u);}
                return true;}
            print(n.u32(o));const std::uint32_t y=fy2(),x=fx(0x6281c8u);text(x,y,0xcu,0xffffffffu);return true;}
        print(std::uint32_t(cvtt_ss(float(std::int32_t(n.u32(o)))*scale)));
        if(kind!=3u&&kind!=4u)return true;
        const std::uint32_t col=kind==4u?0xffffffffu:0xffff8080u;
        {const std::uint32_t y=fy(0x6281ccu),x=fx(0x6281c8u);text(x,y,5u,col);}
        const std::uint32_t y=fy(0x6281ccu);
        const std::uint32_t x=std::uint32_t(cvtt_ss(float(std::int32_t(n.u32(0x64b26cu)))+float(std::int32_t(n.u32(0x64b270u)))+n.f32(o+0x40u)+n.f32(0x6281c8u)));
        n.call(0x42d280u,{font,x,y,0u,0x40a00000u,col});
        return true;}
    // 484C90(camera, view, recompute): a camera's matrices: 409EF0, 483C10 when recompute, the
    // projection 40A980(+A0, +B8..+C8) under 409DF0 / 409E00(1); with view, its rotation
    // (-+130 / -+128 / -+12C) and position +F8 into +140 (the previous one kept at +180), else
    // +140 loaded; its inverse into +1C0 (409F90, 40A240, 40A0D0); +B4 / +B0 = [6281CC] /
    // [6281C8] over tan(+A0 / 2) / tan(+A4 / 2).
    case 0x484c90u:{const std::uint32_t cam=k.args[0];
        n.call(0x409ef0u,{});
        if(k.args[2])n.call(0x483c10u,{cam});
        n.call(0x40a980u,{n.u32(cam+0xa0u),n.u32(cam+0xb8u),n.u32(cam+0xbcu),n.u32(cam+0xc0u),n.u32(cam+0xc4u),n.u32(cam+0xc8u)});
        n.call(0x409df0u,{1u});n.call(0x409e00u,{1u});
        n.call(0x40a010u,{});
        const std::uint32_t view=cam+0x140u;
        if(k.args[1]){
            n.call(0x409f30u,{});
            n.call(0x40a440u,{fbits(0.f-n.f32(cam+0x130u))});
            n.call(0x40a3e0u,{fbits(0.f-n.f32(cam+0x128u))});
            n.call(0x40a410u,{fbits(0.f-n.f32(cam+0x12cu))});
            n.call(0x40a310u,{cam+0xf8u});
            for(std::uint32_t i=0;i<0x40u;i+=4u)n.p32(cam+0x180u+i,n.u32(view+i));
            n.call(0x40a0d0u,{view});}
        else n.call(0x409f90u,{view});
        n.call(0x409df0u,{0u});n.call(0x409e00u,{0u});
        n.call(0x40a010u,{});
        n.call(0x409f90u,{view});n.call(0x40a240u,{});n.call(0x40a0d0u,{cam+0x1c0u});
        n.call(0x40a010u,{});
        n.pf(cam+0xb4u,st(X87(n.f32(0x6281ccu))/driving::x87_tan(X87(n.f32(cam+0xa0u))*X87(n.f32(0x628064u)))));
        n.pf(cam+0xb0u,st(X87(n.f32(0x6281c8u))/driving::x87_tan(X87(n.f32(cam+0xa4u))*X87(n.f32(0x628064u)))));
        return true;}
    // 49E4F0: boot mode 0 init: the boot flags 83DAE8.. (83DAF4 = 1, 83DB01 / 83DAE8 = 1,
    // 83DB04 = 2, the rest 0, step 83DAF0 = 0), 4B6F60, 4B6F80, 7D2D84..90 (7D2D8C = 1).
    case 0x49e4f0u:
        n.p32(0x83daf4u,1u);
        for(std::uint32_t a:{0x83daf8u,0x83daeau,0x83db00u,0x83db09u,0x83daebu,0x83dae9u,0x83db08u})n.p8(a,0);
        n.p8(0x83db01u,1u);n.p8(0x83dae8u,1u);n.p8(0x83daecu,0);n.p32(0x83daf0u,0);n.p32(0x83db04u,2u);
        n.call(0x4b6f60u,{});eax=n.call(0x4b6f80u,{});
        n.p32(0x7d2d90u,0);n.p32(0x7d2d84u,0);n.p32(0x7d2d88u,0);n.p32(0x7d2d8cu,1u);return true;
    // 49E6A0: boot mode 0 steps (83DAF0, table 49E758, each falling into the next): 0 the
    // audio / text set-up (424600, 4276B0, 427DB0), 2 the sound banks 42DEB0(0 / 3 / 0x17, 8),
    // 3 waits for them (42DF90, 4299A0), 9 42CA00, 0xB waits for 45A310 (EBX as the caller had
    // it), 0xC the boot (44DA00(0, 0), 488B80, 496130, 4EF280, 43F8C0(0x20)).
    case 0x49e6a0u:{
        eax=n.u32(0x83daf0u);
        switch(eax){
        case 0:n.call(0x424600u,{});n.call(0x4276b0u,{});n.call(0x427db0u,{});[[fallthrough]];
        case 1:n.p32(0x83daf0u,2u);[[fallthrough]];
        case 2:n.call(0x42deb0u,{0u,8u});n.call(0x42deb0u,{3u,8u});n.call(0x42deb0u,{0x17u,8u});n.p32(0x83daf0u,3u);[[fallthrough]];
        case 3:
            eax=n.call(0x42df90u,{});if(!eax)return true;
            eax=n.call(0x4299a0u,{});if(!eax)return true;
            [[fallthrough]];
        case 4:case 5:case 6:case 7:case 8:n.p32(0x83daf0u,9u);[[fallthrough]];
        case 9:n.call(0x42ca00u,{});[[fallthrough]];
        case 10:n.p32(0x83daf0u,0xbu);[[fallthrough]];
        case 11:
            eax=n.callr(0x45a310u,{eax,0,0,k.ebx});if(!eax)return true;   // EBX: the caller's
            n.p32(0x83daf0u,0xcu);[[fallthrough]];
        case 12:
            n.call(0x44da00u,{0u,0u});n.call(0x488b80u,{});n.call(0x496130u,{});n.call(0x4ef280u,{});
            eax=n.call(0x43f8c0u,{0x20u});return true;
        default:return true;
        }}
    // 42E9C0(set) (ECX = the group count): a sound set's DirectSound objects released: per group
    // (0x3C apart from +18 of the table +20) and per voice of its header (+24 of them, 0x2C
    // apart in +18): each buffer of the voice (+18 counts, the -10 table, 4 bytes each per 16)
    // and the voice's duplicate (-14 table), Release (vtable +8) and cleared; +20 = 0.
    case 0x42e9c0u:{const std::uint32_t s=k.args[0];
        const std::uint32_t t=n.u32(s+0x20u);eax=t;
        if(t){const std::uint32_t base=n.u32(t);eax=base;}   // read before the count test
        if(t&&k.ecx){
            std::uint32_t g=n.u32(t)+0x18u;eax=n.u32(t);
            auto release=[&](std::uint32_t at){const std::uint32_t p=n.u32(at);n.call(n.u32(n.u32(p)+8u),{p});};
            for(std::uint32_t left=k.ecx;left;--left,g+=0x3cu){
                std::uint32_t off=0;
                for(std::int32_t v=0;v<std::int32_t(n.u32(n.u32(g)+0x24u));++v,off+=0x2cu){
                    for(std::int32_t b=0;b<std::int32_t(n.u32(n.u32(g+0x18u)+off));++b){
                        const std::uint32_t at=n.u32(g-0x10u)+std::uint32_t(v)*16u+std::uint32_t(b)*4u;
                        if(n.u32(at)){release(at);n.p32(n.u32(g-0x10u)+std::uint32_t(v)*16u+std::uint32_t(b)*4u,0);}}
                    const std::uint32_t at=n.u32(g-0x14u)+std::uint32_t(v)*4u;
                    if(n.u32(at)){release(at);n.p32(n.u32(g-0x14u)+std::uint32_t(v)*4u,0);}}}
            eax=0;}
        n.p32(s+0x20u,0);return true;}
    // 42EAC0(set) (EBX = the count): the set's buffers (+24 table) released (vtable +8) and
    // cleared, except the shared silent one [8A89F4]; +24 = 0.
    case 0x42eac0u:{const std::uint32_t s=k.args[0],keep=n.u32(0x8a89f4u);
        eax=n.u32(s+0x24u);
        if(eax){const std::uint32_t t=n.u32(eax);   // read before the count test
            for(std::int32_t i=0;i<std::int32_t(k.ebx);++i){const std::uint32_t p=n.u32(t+std::uint32_t(i)*4u);eax=p;
                if(p&&p!=keep){eax=n.call(n.u32(n.u32(p)+8u),{p});n.p32(t+std::uint32_t(i)*4u,0);}}}
        n.p32(s+0x24u,0);return true;}
    // 42EB30(set): a sound set closed: its groups (42E9C0, ECX = +C), its buffers (42EAC0, EBX
    // = the bank's count +8, with a bank +0), its file (+8: 48BED0 for kind +30 = 0xB, 411A50 unless 0xA), its
    // stream +28 (440CD0), then the set's words cleared (+14 = 7).
    case 0x42eb30u:{const std::uint32_t s=k.args[0];
        n.callr(0x42e9c0u,{0,n.u32(s+0xcu)},{s});
        if(const std::uint32_t b=n.u32(s))n.callr(0x42eac0u,{0,0,0,n.u32(b+8u)},{s});
        if(const std::uint32_t f=n.u32(s+8u)){
            const std::uint32_t m=n.u32(s+0x30u);
            if(m!=0xau){if(m==0xbu)n.call(0x48bed0u,{f});else n.call(0x411a50u,{f});}
            n.p32(s+8u,0);}
        if(n.u32(s+0x28u))n.call(0x440cd0u,{s+0x28u});
        for(std::uint32_t f:{0x20u,0x24u,0x0u,0x1cu,0x28u,0x2cu,0x4u,0x8u,0x10u})n.p32(s+f,0);
        n.p32(s+0x14u,7u);
        for(std::uint32_t f:{0xcu,0x18u,0x3cu,0x40u})n.p32(s+f,0);
        n.p8(s+0x44u,0);n.p8(s+0x45u,0);
        eax=0;return true;}
    // 423940(param): the file reader thread: while 95AFF8 = 1, wait on the event 955AB4 (import
    // 596114, 0 ms): a pending request is read (423530, EBX = the request local; then a full
    // wait) and 423670(request) finishes it; 95AFF8 = 0 at the end.
    case 0x423940u:{
        FrameGuardN fg(n,0x20u);const std::uint32_t R=fg.at;
        n.p32(fg.at+0xcu,0);
        const std::uint32_t wait=n.u32(0x596114u);
        while(n.u32(0x95aff8u)==1u){
            if(n.call(wait,{n.u32(0x955ab4u),0u})){
                n.callr(0x423530u,{0,0,0,R});
                n.call(wait,{n.u32(0x955ab4u),0xffffffffu});}
            n.call(0x423670u,{R});}
        n.p32(0x95aff8u,0);eax=0;return true;}
    // 423400(&index) (EBX = the file key, EDI = its sub key): the file cache slot (955A98, 0x10
    // each, 955AA0 of them): a slot holding the keys gets one more user (+C) and 1; else the next
    // free one from the round-robin cursor 955A9C (wrapping; the EXE spins while none is free)
    // takes the keys, one user, and 0.
    case 0x423400u:{const std::uint32_t out=k.args[0],cnt=n.u32(0x955aa0u),tab=n.u32(0x955a98u);
        for(std::uint32_t i=0;i<cnt;++i){const std::uint32_t e=tab+i*16u;
            if(n.u32(e)==k.ebx&&n.u32(e+8u)==k.edi){n.p32(out,i);n.p32(e+0xcu,n.u32(e+0xcu)+1u);eax=1;return true;}}
        std::uint32_t i=n.u32(0x955a9cu);
        for(std::uint64_t guard=0;n.u32(tab+i*16u+0xcu);++guard){
            if(guard>0x100000u)throw std::runtime_error("423400: no free file cache slot (the EXE spins)");
            ++i;if(!(i<cnt))i=0;}
        const std::uint32_t e=tab+i*16u;
        n.p32(out,i);n.p32(e,k.ebx);n.p32(e+8u,k.edi);n.p32(e+0xcu,n.u32(e+0xcu)+1u);
        ++i;n.p32(0x955a9cu,i<cnt?i:0u);
        eax=0;return true;}
    // 423DF0 (ESI = a request, EDI = the reader): unless ESI is 80000000, 423E30(reader,
    // request) polled until it answers, sleeping [955A5C] ms between (import 596124).
    case 0x423df0u:{eax=k.eax;if(k.esi==0x80000000u)return true;
        eax=n.call(0x423e30u,{k.edi,k.esi});
        while(!eax){n.call(n.u32(0x596124u),{n.u32(0x955a5cu)});eax=n.call(0x423e30u,{k.edi,k.esi});}
        return true;}
    // 4E9DE0(i, part) (ECX = a record): a nibble of the word +36E[i]: part 1 bits 4..7, 2 bits
    // 8..11, 3 bits 12..15, else bits 0..3.
    case 0x4e9de0u:{const std::uint32_t w=n.u16(k.ecx+0x36eu+k.args[0]*2u);
        switch(k.args[1]){case 1:eax=(w&0xffu)>>4&0xfu;break;case 2:eax=w>>8&0xfu;break;case 3:eax=w>>12;break;default:eax=w&0xfu;break;}
        return true;}
    // 455940(done): the LAN goal vote: offline (7DF34C = 0) or as host (7DF108) the argument
    // back; else the players 42E030(i) (the local one 7DF10B as -1) at state 5 (+29) counted:
    // 1 when the local player is done (its +29 = 0 with done) or fewer than the last count
    // 7DF1B4 are; with done the local record's +29 = 0 and the count reset, else +29 = 5 and
    // the count kept.
    case 0x455940u:{const std::uint32_t done=k.args[0];
        if(!n.u32(0x7df34cu)||n.u8(0x7df108u)){eax=done;return true;}
        std::uint32_t at5=0;
        for(std::int32_t i=0;i<std::int32_t(std::int8_t(n.u8(0x7df10au)));++i){
            const std::int32_t me=std::int8_t(n.u8(0x7df10bu));
            if(n.u8(n.call(0x42e030u,{i==me?0xffffffffu:std::uint32_t(i)})+0x29u)==5u)++at5;}
        const std::uint32_t local=n.call(0x42e030u,{0xffffffffu});
        std::uint32_t r=0;
        if(done&&!n.u8(local+0x29u))r=1;
        else if(std::int32_t(at5)<std::int32_t(n.u32(0x7df1b4u)))r=1;
        const std::uint32_t rec=n.u32(0x7f1888u);
        if(done){n.p8(rec+0x29u,0);n.p32(0x7df1b4u,0);}
        else{n.p8(rec+0x29u,5u);n.p32(0x7df1b4u,at5);}
        eax=r;return true;}
    // 449340(x): acos (the CRT 582300: atan2(sqrt((1 + x)(1 - x)), x)), its float bits.
    case 0x449340u:{float x;std::memcpy(&x,&k.args[0],4);
        eax=fbits(st(driving::x87_crt_acos_582300(x)));return true;}
    // 43EEE0(id, point, &poly, &kind_poly, &flags): GetYPositionProg_BK: in a course with the
    // alternative collision (78023C, or the player's route in kind 4; not with 451350(44C940(
    // 450380(8))) = 2; only in kinds 3 / 4 or with 4957F0 / 48B310 / 495490), the point (40A840
    // through 44BEC0 / 44BEA0's matrix) looked up in the grids 7801E8[3 or 2] then [0] (43CB40
    // cell, 43E7E0 with AX = its first polygon): a hit gives the polygon, 1 << its kind
    // (780100 table, 43CBC0), the kind polygon for 0xF00002 kinds, and the height in point+4
    // (40A7D0 back); a miss -1, 1 and [599440]; else the ordinary query 43EB60.
    case 0x43eee0u:{const std::uint32_t a0=k.args[0],a1=k.args[1],a2=k.args[2],a3=k.args[3],a4=k.args[4];
        std::uint32_t route=n.u32(0x78023cu);
        std::uint32_t esi=n.call(0x451350u,{n.call(0x44c940u,{n.call(0x450380u,{8u})})});
        const std::uint32_t kind=n.u32(0x780258u);
        if(kind==4u)route=n.u32(n.u32(0x799d18u)+0x5cu);
        auto fallback=[&]{eax=n.call(0x43eb60u,{a0,a1,a2,a3,a4});return true;};
        if(!route||esi==2u)return fallback();
        if(kind!=3u&&kind!=4u&&!(n.call(0x4957f0u,{})&0xffu)&&!(n.call(0x48b310u,{})&0xffu)&&!(n.call(0x495490u,{})&0xffu))return fallback();
        esi=esi==1u?3u:2u;
        n.call(0x409ef0u,{});
        FrameGuardN fg(n,0x20u);auto D=[&](std::uint32_t off){return fg.at+off;};
        for(std::uint32_t j=0;j<0x20u;j+=4u)n.p32(fg.at+j,0);
        std::uint16_t bx=0;
        auto probe=[&](std::uint32_t grid,std::uint32_t matrix,std::uint32_t idx)->bool{
            n.call(0x40a170u,{n.call(matrix,{})});
            n.call(0x40a840u,{D(8u),a1});
            const std::uint32_t x=n.u32(D(8u)),z=n.u32(D(0x10u));
            const std::uint32_t cell=n.call(0x43cb40u,{x,z});
            bx=n.u16(n.u32(grid)+cell*2u);
            n.callr(0x43e7e0u,{bx},{a0,x,D(0xcu),z,D(4u),D(0u),idx});
            return std::int32_t(n.u32(D(4u)))>=0&&bx;};
        bool hit=false;
        if(n.u32(0x7801e8u+esi*4u))hit=probe(0x7801e8u+esi*4u,0x44bec0u,esi);
        if(!hit){esi=0;if(n.u32(0x7801e8u))hit=probe(0x7801e8u,0x44bea0u,0u);}
        if(!hit){
            n.pf(a1+4u,n.f32(0x599440u));n.call(0x40a010u,{});
            if(a2)n.p32(a2,0xffffffffu);
            if(a4)n.p32(a4,1u);
            eax=0;return true;}
        n.callr(0x43cbc0u,{0,0,esi});
        const std::uint32_t poly=n.u32(D(4u));
        const std::uint32_t bit=1u<<(n.u8(poly+n.u32(0x780100u+esi*4u))&31u);
        if(a2)n.p32(a2,poly);
        if(a4)n.p32(a4,bit);
        if(a3&&(bit&0xf00002u))n.p32(a3,poly);
        n.call(0x40a7d0u,{D(0x14u),D(8u)});
        n.p32(a1+4u,n.u32(D(0x18u)));
        n.call(0x40a010u,{});
        eax=esi;return true;}
    // 4758C0(car): a path-driven car's frame: 4755C0 (EAX = car) saves its pose, the 30-frame
    // velocity history (+EA4 / +F1C / +F94, newest first) shifted and fed; unless 45ABC0
    // moved it, pos += vel; the speed +1C4 = |vel| (40F0E0; raised to [5B4398] when below it),
    // +1F4 = ftol(speed * [5A460C]); 49F860 sees the history's mean velocity, then the frame's
    // own; +B50 counts the frames with +C5C bits 7 / 8 (kept in bit 2); +48 = the engine rate
    // (+1F4 / the gear table 5B3E08 by +324 * the model's +4, 1500..10000); +34 = 0x80 / 0x100;
    // +D22 / +D23 count down; the wheel spin +40 / +44 += 4493B0(speed / model+8 * [6282C0]);
    // then 4A25F0, 470360 (models with wheels), +4 &= ~0x20000, 504E70, the course follow
    // 46E4B0 / 46E740 (ESI = car), 470570 / 470760 (EBX = ESI = car), 4A2400 / 4A2650 /
    // 4A2910 / 4A2EE0, +B62 / +B64 timers down.
    case 0x4758c0u:{const std::uint32_t car=k.args[0];
        const std::uint32_t model=n.call(0x4866c0u,{std::uint32_t(std::int32_t(std::int8_t(n.u8(car+0x11u))))});
        n.callr(0x4755c0u,{car});
        for(std::uint32_t base:{car+0xea4u,car+0xf1cu,car+0xf94u})
            for(std::uint32_t a=base+0x74u;a>base;a-=4u)n.p32(a,n.u32(a-4u));
        n.p32(car+0xea4u,n.u32(car+0x20u));n.p32(car+0xf1cu,n.u32(car+0x24u));n.p32(car+0xf94u,n.u32(car+0x28u));
        if(!n.call(0x45abc0u,{car})){
            n.pf(car+0x14u,n.f32(car+0x14u)+n.f32(car+0x20u));
            n.pf(car+0x18u,n.f32(car+0x18u)+n.f32(car+0x24u));
            n.pf(car+0x1cu,n.f32(car+0x1cu)+n.f32(car+0x28u));}
        FrameGuardN fg(n,0x10u);const std::uint32_t V=fg.at;
        n.p32(V,n.u32(car+0x20u));n.p32(V+4u,n.u32(car+0x24u));n.p32(V+8u,n.u32(car+0x28u));
        {float len;const std::uint32_t r=n.call(0x40f0e0u,{V});std::memcpy(&len,&r,4);
         n.pf(car+0x1c4u,len);
         const float lim=n.f32(0x5b4398u);
         if(X87(lim)>X87(len)&&len>n.f32(0x6281f0u)){
             n.call(0x40f050u,{V,V,fbits(lim/len)});
             for(std::uint32_t j=0;j<12u;j+=4u)n.p32(car+0x20u+j,n.u32(V+j));
             n.pf(car+0x1c4u,lim);}}
        n.p32(car+0x1f4u,ftol(X87(n.f32(car+0x1c4u))*X87(n.f32(0x5a460cu))));
        {float sx=0.f,sy=0.f,sz=0.f;
         for(std::uint32_t i=0;i<30u;++i){sx+=n.f32(car+0xea4u+i*4u);sy+=n.f32(car+0xf1cu+i*4u);sz+=n.f32(car+0xf94u+i*4u);}
         const float k30=n.f32(0x5a91bcu);
         n.pf(car+0x20u,sx*k30);n.pf(car+0x24u,sy*k30);n.pf(car+0x28u,sz*k30);}
        n.call(0x49f860u,{car});
        for(std::uint32_t j=0;j<12u;j+=4u)n.p32(car+0x20u+j,n.u32(V+j));
        {const std::uint32_t c=n.u32(car+0xc5cu);const std::uint32_t v=((((c>>1)|c)>>7^c)&4u)^c;n.p32(car+0xc5cu,v);
         n.p16(car+0xb50u,(v&4u)?std::uint16_t(n.u16(car+0xb50u)+1u):std::uint16_t(0));}
        {auto u=[&](std::uint32_t a){X87 x(std::int32_t(n.u32(a)));if(std::int32_t(n.u32(a))<0)x=x+X87(n.f32(0x628070u));return x;};
         X87 r=u(car+0x1f4u)/X87(n.f32(n.u32(car+0x324u)*20u+0x5b3e08u));
         r=r*u(model+4u);
         std::uint32_t rate=ftol(r);
         n.p32(car+0x48u,rate);
         if(rate<0x5dcu)n.p32(car+0x48u,0x5dcu);
         if(n.u32(car+0x48u)>0x2710u)n.p32(car+0x48u,0x2710u);}
        n.p32(car+0x34u,(n.u8(car+4u)&0x20u)&&!(n.u32(car+0xc5cu)&0x1000u)?0x80u:0x100u);
        for(std::uint32_t a:{car+0xd22u,car+0xd23u})if(std::int8_t(n.u8(a))>0)n.p8(a,std::uint8_t(n.u8(a)-1u));
        for(std::uint32_t a:{car+0x40u,car+0x44u}){
            const std::uint32_t d=n.call(0x4493b0u,{fbits(n.f32(car+0x1c4u)/n.f32(model+8u)*n.f32(0x6282c0u))});
            n.p16(a,std::uint16_t(n.u16(a)+d));}
        n.call(0x4a25f0u,{car});
        {const std::uint32_t m=n.call(0x4866c0u,{std::uint32_t(std::int32_t(std::int8_t(n.u8(car+0x11u))))});
         if(n.u32(n.u32(n.u32(m))+4u))n.call(0x470360u,{car});}
        n.p32(car+4u,n.u32(car+4u)&0xfffdffffu);
        n.call(0x504e70u,{car});
        bool follow=true;
        if(!n.u32(car+0x5cu)){
            const std::uint32_t r=n.u32(car+0x320u);
            if(n.f32(car+0x300u)>=n.f32(0x628324u)||r==0u||r==1u)follow=!n.call(0x46e4b0u,{car});}
        if(follow)n.callr(0x46e740u,{0,0,0,model,car,k.edi});
        n.callr(0x470570u,{0,0,0,car,car,k.edi});
        n.callr(0x470760u,{0,0,0,car,car,k.edi});
        n.call(0x4a2400u,{car});n.call(0x4a2650u,{car});n.call(0x4a2910u,{car});n.call(0x4a2ee0u,{car});
        if(std::int16_t(n.u16(car+0xb62u))>0)n.p16(car+0xb62u,std::uint16_t(n.u16(car+0xb62u)-1u));
        eax=n.u16(car+0xb64u);
        if(std::int16_t(eax)>0||n.u8(car+0xb6cu)){--eax;n.p16(car+0xb64u,std::uint16_t(eax));}
        return true;}
    // 483CB0(camera): its matrices +140 (loaded, 409F90, inverted 40A240) and +1C0 (40A0D0)
    // set, then the stack popped (40A010, tail jump). Debug camera only.
    case 0x483cb0u:{const std::uint32_t cam=k.args[0];
        n.call(0x409f90u,{cam+0x140u});n.call(0x40a240u,{});n.call(0x40a0d0u,{cam+0x1c0u});
        eax=n.call(0x40a010u,{});return true;}
    // 40A980(fov, aspect, near, far, shift x, shift y): the perspective 404310 into the current
    // matrix ([89B564]).
    case 0x40a980u:{N::MatrixView mv;n.current_matrix(mv);
        eax=n.call(0x404310u,{mv.at,k.args[0],k.args[1],k.args[2],k.args[3],k.args[4],k.args[5]});return true;}
    // 483ED0 (EBX = the camera): the pad-driven debug camera orbiting the target [799D18]
    // (no retail path reaches it): button 0x200 stops it (+98 = +9C = 0), 0x4000 hands over
    // (+98 = 1, +9C = 0); else the previous pose kept (+C / +24), the sticks 407930 +B0 / +B2 /
    // +C0 (by [62827C], dead zone [628120]..[5B0058]) move the offset +30 along the rows +40 /
    // +50 / +60 and +48 / +58 (40EF10 / 40EF70), the eye is the target +14 plus +30, looking at
    // it (409F30, 40A900 up 0, 1, 0) into +40; the projection 40A920 from +A0 / +B8 / +BC / +C0,
    // +D4 / +F8 = the eye, +140 = +40, 483CB0.
    case 0x483ed0u:{const std::uint32_t cam=k.ebx;
        const std::uint32_t pad=n.call(0x407930u,{});
        const std::uint32_t flags=n.u32(pad+4u),tgt=n.u32(0x799d18u);
        if(flags&0x200u){n.p32(cam+0x98u,0);n.p32(cam+0x9cu,0);eax=0;return true;}
        if(flags&0x4000u){n.p32(cam+0x9cu,0);n.p32(cam+0x98u,1u);eax=pad;return true;}
        if(!tgt){eax=pad;return true;}
        for(std::uint32_t j=0;j<12u;j+=4u){n.p32(cam+0xcu+j,n.u32(cam+j));n.p32(cam+0x24u+j,n.u32(cam+0x18u+j));}
        FrameGuardN fg(n,0x90u);auto A=[&](std::uint32_t off){return fg.at+off;};
        for(std::uint32_t j=0;j<0x90u;j+=4u)n.p32(fg.at+j,0);
        const float kk=n.f32(0x62827cu),hi=n.f32(0x5b0058u),lo=n.f32(0x628120u),c=n.f32(0x6280e4u);
        const float a=st(X87(std::int32_t(std::int16_t(n.u16(pad+0xb0u))))*X87(kk));
        const float m=float(-std::int32_t(std::int16_t(n.u16(pad+0xc0u))))*kk;
        n.pf(A(0x14u),a);n.pf(A(0x1cu),m);
        n.pf(A(0x2cu),n.f32(cam+0x44u)*c);
        const float b=st(X87(std::int32_t(std::int16_t(n.u16(pad+0xb2u))))*X87(kk));
        n.pf(A(0x30u),n.f32(cam+0x54u)*c);
        n.pf(A(0x18u),b);
        n.pf(A(0x34u),n.f32(cam+0x64u)*c);
        const float t1=st(X87(std::fabs(b))*X87(c));n.pf(A(0x10u),t1);
        n.pf(A(0x40u),n.f32(cam+0x68u)*t1);
        const X87 t2=X87(std::fabs(a))*X87(n.f32(0x5b0068u));
        n.pf(A(0x20u),st(t2*X87(n.f32(cam+0x40u))));
        n.pf(A(0x24u),st(t2*X87(n.f32(cam+0x50u))));
        n.pf(A(0x28u),st(t2*X87(n.f32(cam+0x60u))));
        n.pf(A(0x38u),st(X87(t1)*X87(n.f32(cam+0x48u))));
        n.pf(A(0x3cu),st(X87(t1)*X87(n.f32(cam+0x58u))));
        auto move=[&](float v,std::uint32_t vec){
            if(v>hi)n.call(0x40ef10u,{cam+0x30u,vec});else if(lo>v)n.call(0x40ef70u,{cam+0x30u,vec});};
        move(a,A(0x20u));move(b,A(0x2cu));move(m,A(0x38u));
        n.pf(A(0x44u),0.f);n.pf(A(0x4cu),0.f);n.pf(A(0x48u),n.f32(0x62806cu));
        n.pf(cam,n.f32(cam+0x30u)+n.f32(tgt+0x14u));
        n.pf(cam+4u,n.f32(tgt+0x18u)+n.f32(cam+0x34u));
        n.pf(cam+8u,n.f32(tgt+0x1cu)+n.f32(cam+0x38u));
        n.call(0x409f30u,{});
        n.call(0x40a900u,{cam,tgt+0x14u,A(0x44u)});
        n.call(0x40a0d0u,{cam+0x40u});
        n.call(0x409df0u,{0u});n.call(0x409e00u,{0u});
        {const X87 h=driving::x87_tan(X87(n.f32(cam+0xa0u))*X87(n.f32(0x628064u)))*X87(n.f32(cam+0xbcu));
         const float hf=st(h),w=n.f32(cam+0xb8u)*hf;
         n.call(0x40a920u,{fbits(0.f-w),fbits(w),fbits(-hf),fbits(hf),n.u32(cam+0xbcu),n.u32(cam+0xc0u)});}
        n.call(0x40a0d0u,{A(0x50u)});
        n.call(0x40a010u,{});
        for(std::uint32_t j=0;j<12u;j+=4u)n.p32(cam+0xd4u+j,n.u32(cam+j));
        for(std::uint32_t j=0;j<0x40u;j+=4u)n.p32(cam+0x140u+j,n.u32(cam+0x40u+j));
        for(std::uint32_t j=0;j<12u;j+=4u)n.p32(cam+0xf8u+j,n.u32(cam+j));
        eax=n.call(0x483cb0u,{cam});return true;}
    // 484220 (EBX = the camera): the pad-driven debug camera following the target [799D18] along
    // its path (no retail path reaches it): the previous position kept (+C); button 0x200 stops
    // it (+98 = +9C = 0); 0x800 jumps onto the target (+0 = its +14, +30.. = [6280B0], +9C = 1,
    // +98 = 0); else (4B8E20, the target's flag 0x40 cleared) the eye is the path point 513240
    // ([[7D3188]], the target) moved by the 44BEA0 matrix (+D4), looking at the target with up
    // 0, 1, 0 (0, 0, 1 when 40EFD0(up, the normalized 40EEB0 direction) is within
    // [5BA95C]..[5BA960]); the projection as 483ED0, +D4 = +0, +140 = +40, 483CB0.
    case 0x484220u:{const std::uint32_t cam=k.ebx;
        const std::uint32_t tgt=n.u32(0x799d18u);
        const std::uint32_t pad=n.call(0x407930u,{});
        for(std::uint32_t j=0;j<12u;j+=4u)n.p32(cam+0xcu+j,n.u32(cam+j));
        const std::uint32_t flags=n.u32(pad+4u);
        if(flags&0x200u){n.p32(cam+0x98u,0);n.p32(cam+0x9cu,0);eax=0;return true;}
        if(!tgt){eax=flags;return true;}
        if(flags&0x800u){
            const std::uint32_t v=n.u32(0x6280b0u);n.p32(cam+0x9cu,1u);
            for(std::uint32_t j=0;j<12u;j+=4u)n.p32(cam+j,n.u32(tgt+0x14u+j));
            n.p32(cam+0x30u,v);n.p32(cam+0x34u,v);n.p32(cam+0x38u,v);n.p32(cam+0x98u,0);
            eax=cam;return true;}
        n.call(0x4b8e20u,{});
        n.p32(tgt+4u,n.u32(tgt+4u)&~0x40u);
        FrameGuardN fg(n,0x90u);auto A=[&](std::uint32_t off){return fg.at+off;};
        for(std::uint32_t j=0;j<0x90u;j+=4u)n.p32(fg.at+j,0);
        {const std::uint32_t r=n.call(0x513240u,{A(0x40u),n.u32(n.u32(0x7d3188u)),tgt});
         for(std::uint32_t j=0;j<12u;j+=4u)n.p32(A(0x1cu)+j,n.u32(r+j));}
        n.pf(A(0x28u),0.f);n.pf(A(0x2cu),n.f32(0x62806cu));n.pf(A(0x30u),0.f);
        n.call(0x409f90u,{n.call(0x44bea0u,{})});
        n.call(0x40a7d0u,{A(0x1cu),A(0x1cu)});
        n.call(0x40a010u,{});
        n.call(0x409f30u,{});
        for(std::uint32_t j=0;j<12u;j+=4u)n.p32(cam+0xd4u+j,n.u32(A(0x1cu)+j));
        n.pf(A(0x34u),n.f32(tgt+0x14u)-n.f32(A(0x1cu)));
        n.pf(A(0x38u),n.f32(tgt+0x18u)-n.f32(A(0x20u)));
        n.pf(A(0x3cu),n.f32(tgt+0x1cu)-n.f32(A(0x24u)));
        n.call(0x40eeb0u,{A(0x34u)});
        const float r=ffrom(n.call(0x40efd0u,{A(0x28u),A(0x34u)}));
        if(n.f32(0x5ba960u)>r&&r>n.f32(0x5ba95cu)){n.pf(A(0x28u),0.f);n.pf(A(0x2cu),0.f);n.pf(A(0x30u),n.f32(0x62806cu));}
        n.call(0x40a900u,{A(0x1cu),tgt+0x14u,A(0x28u)});
        n.call(0x40a0d0u,{cam+0x40u});
        n.call(0x409df0u,{0u});n.call(0x409e00u,{0u});
        {const X87 h=driving::x87_tan(X87(n.f32(cam+0xa0u))*X87(n.f32(0x628064u)))*X87(n.f32(cam+0xbcu));
         const float hf=st(h),w=n.f32(cam+0xb8u)*hf;
         n.call(0x40a920u,{fbits(0.f-w),fbits(w),fbits(-hf),fbits(hf),n.u32(cam+0xbcu),n.u32(cam+0xc0u)});}
        n.call(0x40a0d0u,{A(0x50u)});
        n.call(0x40a010u,{});
        for(std::uint32_t j=0;j<12u;j+=4u)n.p32(cam+0xd4u+j,n.u32(cam+j));
        for(std::uint32_t j=0;j<0x40u;j+=4u)n.p32(cam+0x140u+j,n.u32(cam+0x40u+j));
        eax=n.call(0x483cb0u,{cam});return true;}
    // 4844B0 (EAX = the camera): the pad-driven debug camera (no retail path reaches it): the
    // previous pose kept (+C / +24), the pad 407930's sticks turn it (+1C / +18, by [6281C0])
    // and move it along its axes (+40 / +48 / +44 rows scaled 40EF10 / 40EF70; x5 with button
    // 0x800), buttons 0x2000 / 0x1000 up / down, 0x200 back to +F8; then its view (409F30,
    // 40A3E0 / 40A410 / 40A310 into +40), the projection 40A920 from +A0 / +B8 / +BC / +C0, and
    // the matrices +140 / +1C0 as 484C90 keeps them.
    case 0x4844b0u:{const std::uint32_t cam=k.eax;
        const std::uint32_t pad=n.call(0x407930u,{});
        for(std::uint32_t j=0;j<12u;j+=4u){n.p32(cam+0xcu+j,n.u32(cam+j));n.p32(cam+0x24u+j,n.u32(cam+0x18u+j));}
        FrameGuardN fg(n,0x80u);auto A=[&](std::uint32_t off){return fg.at+off;};
        for(std::uint32_t j=0;j<0x80u;j+=4u)n.p32(fg.at+j,0);
        const float kk=n.f32(0x62827cu),hi=n.f32(0x5b0058u),lo=n.f32(0x628120u),turn=n.f32(0x6281c0u);
        const float ax=float(std::int32_t(std::int16_t(n.u16(pad+0xb0u))))*kk,ay=float(std::int32_t(std::int16_t(n.u16(pad+0xb2u))))*kk;
        const float mz=float(std::int32_t(std::int16_t(n.u16(pad+0xbeu))))*kk,mx=float(-std::int32_t(std::int16_t(n.u16(pad+0xc0u))))*kk;
        n.pf(A(0xcu),mz);n.pf(A(4u),mx);
        if(ax>hi||lo>ax)n.pf(cam+0x1cu,n.f32(cam+0x1cu)-ax*turn);
        if(ay>hi||lo>ay)n.pf(cam+0x18u,ay*turn+n.f32(cam+0x18u));
        const float c=n.f32(0x6280e4u);
        const X87 t1=X87(std::fabs(n.f32(A(4u))))*X87(c);n.pf(A(8u),st(t1));
        const float t1f=n.f32(A(8u));
        n.pf(A(0x28u),n.f32(cam+0x44u)*c);
        const X87 t2=X87(std::fabs(n.f32(A(0xcu))))*X87(n.f32(0x5b0068u));
        n.pf(A(0x2cu),n.f32(cam+0x54u)*c);
        n.pf(A(0x1cu),st(t2*X87(n.f32(cam+0x40u))));
        n.pf(A(0x30u),n.f32(cam+0x64u)*c);
        n.pf(A(0x18u),n.f32(cam+0x68u)*t1f);
        n.pf(A(0x20u),st(t2*X87(n.f32(cam+0x50u))));
        n.pf(A(0x24u),st(t2*X87(n.f32(cam+0x60u))));
        n.pf(A(0x10u),st(X87(t1f)*X87(n.f32(cam+0x48u))));
        n.pf(A(0x14u),st(X87(t1f)*X87(n.f32(cam+0x58u))));
        if(mz>hi)n.call(0x40ef10u,{cam,A(0x1cu)});
        else if(lo>mz)n.call(0x40ef70u,{cam,A(0x1cu)});
        if(n.u32(pad+4u)&0x800u)n.call(0x40f050u,{A(0x10u),A(0x10u),0x40a00000u});
        const float m4=n.f32(A(4u));
        if(m4>n.f32(0x5b0058u))n.call(0x40ef10u,{cam,A(0x10u)});
        else if(n.f32(0x628120u)>m4)n.call(0x40ef70u,{cam,A(0x10u)});
        if(n.u32(pad+4u)&0x2000u)n.call(0x40ef10u,{cam,A(0x28u)});
        else if(n.u32(pad+4u)&0x1000u)n.call(0x40ef70u,{cam,A(0x28u)});
        if(n.u32(pad+4u)&0x200u)for(std::uint32_t j=0;j<12u;j+=4u)n.p32(cam+j,n.u32(cam+0xf8u+j));
        n.call(0x409f30u,{});
        n.call(0x40a3e0u,{fbits(0.f-n.f32(cam+0x18u))});
        n.call(0x40a410u,{fbits(0.f-n.f32(cam+0x1cu))});
        n.call(0x40a310u,{cam});
        n.call(0x40a0d0u,{cam+0x40u});
        n.call(0x409df0u,{0u});n.call(0x409e00u,{0u});
        {const X87 h=driving::x87_tan(X87(n.f32(cam+0xa0u))*X87(n.f32(0x628064u)))*X87(n.f32(cam+0xbcu));
         const float hf=st(h),w=n.f32(cam+0xb8u)*hf;
         n.call(0x40a920u,{fbits(0.f-w),fbits(w),fbits(-hf),fbits(hf),n.u32(cam+0xbcu),n.u32(cam+0xc0u)});}
        n.call(0x40a0d0u,{A(0x34u)});
        n.call(0x40a010u,{});
        for(std::uint32_t j=0;j<12u;j+=4u)n.p32(cam+0xd4u+j,n.u32(cam+j));
        for(std::uint32_t j=0;j<0x40u;j+=4u)n.p32(cam+0x140u+j,n.u32(cam+0x40u+j));
        for(std::uint32_t j=0;j<12u;j+=4u)n.p32(cam+0xf8u+j,n.u32(cam+j));
        n.call(0x409f90u,{cam+0x140u});n.call(0x40a240u,{});n.call(0x40a0d0u,{cam+0x1c0u});
        eax=n.call(0x40a010u,{});return true;}
    // 4D3DE0 / 4D3E80 / 4D3EE0(i) (ECX = the showroom): its fades restarted (465250, 465860,
    // 465970): +898 the frame (0x44009A, frames 0x1E..0 out in 4D3DE0, 0..0x1E in 4D3EE0) and
    // +938 the car name i (5CAE00 + i * 12: sprite, from, to; kind 1, backwards in 4D3EE0;
    // kind 0 alone in 4D3E80).
    case 0x4d3de0u:case 0x4d3e80u:case 0x4d3ee0u:{const std::uint32_t o=k.ecx,t=k.args[0]*12u+0x5cae00u;
        constexpr std::uint32_t One=0x3f800000u,MinusOne=0xbf800000u;
        auto fade=[&](std::uint32_t f,std::initializer_list<std::uint32_t> a){
            n.call(0x465250u,{},f);n.call(0x465860u,a,f);return n.call(0x465970u,{},f);};
        if(k.pc==0x4d3de0u){
            fade(o+0x898u,{0x44009au,0x1eu,0u,0u,1u,0u,0u,One,One,MinusOne,0u});
            eax=fade(o+0x938u,{n.u32(t),n.u32(t+4u),n.u32(t+8u),0u,1u,0u,0u,One,One,One,0u});}
        else if(k.pc==0x4d3e80u)
            eax=fade(o+0x938u,{n.u32(t),n.u32(t+4u),n.u32(t+8u),0u,0u,0u,0u,One,One,One,0u});
        else{
            fade(o+0x938u,{n.u32(t),n.u32(t+4u),n.u32(t+8u),0u,1u,0u,0u,One,One,MinusOne,0u});
            eax=fade(o+0x898u,{0x44009au,0u,0x1eu,0u,1u,0u,0u,One,One,One,0u});}
        return true;}
    // 4D43F0 (ECX = the showroom): each of the 30 cars (+44, 0x1C apart) available: its unlock
    // flag -10, else the play count 7C2404 reaches its requirement 4EF4D0(-8).
    case 0x4d43f0u:{const std::uint32_t o=k.ecx;
        const std::int32_t lim=cvtt_ss(n.f32(0x7c2404u));
        for(std::uint32_t j=0;j<30u;++j){const std::uint32_t e=o+0x44u+j*0x1cu;
            if(n.u8(e-0x10u)){n.p8(e,1u);eax=(eax&~0xffu)|n.u8(e-0x10u);}
            else{eax=n.call(0x4ef4d0u,{n.u32(e-8u)});n.p8(e,lim>=std::int32_t(eax)?1u:0u);}}
        return true;}
    // 446710(sprite, row, frames, first, loop) (ECX = a sprite animation): its words set (+B8
    // sprite, +BC frames per row, +C0 first, +4 / +C row, +10 loop, +14 = 15, +C5 = 1) and the
    // fade +18 started on frame first + 1 (465860(sprite, 1, first, 4, 1, 0, 0, 1, 1, 1, 0)).
    case 0x446710u:{const std::uint32_t o=k.ecx,spr=k.args[0],row=k.args[1],per=k.args[2],first=k.args[3];
        n.p32(o+0xbcu,per);n.p32(o+4u,row);n.p32(o+0xcu,row);
        n.p32(o+0xb8u,spr);n.p32(o+0xc0u,first);n.p8(o+0xc4u,0);n.p8(o+0xc5u,1u);
        n.p32(o,0);n.p32(o+8u,0);n.p8(o+0x10u,std::uint8_t(k.args[4]));n.p32(o+0x14u,0xfu);
        n.call(0x465860u,{spr,1u,first,4u,1u,0u,0u,0x3f800000u,0x3f800000u,0x3f800000u,0u},o+0x18u);
        eax=n.call(0x465970u,{},o+0x18u);return true;}
    // 4467A0 (ECX = a sprite animation): while active (+C5) its fade +18 steps (4659F0); a
    // finished frame (4652E0) with a sprite (+20 != -1) holds its row's first frame (465860(+B8,
    // f, f, 4, 0, ...), 465970), a finished one without starts the next cycle (4462A0(0)).
    case 0x4467a0u:{const std::uint32_t o=k.ecx,f=o+0x18u;
        eax=(k.eax&~0xffu)|n.u8(o+0xc5u);if(!(eax&0xffu))return true;   // mov al,[+C5]
        n.call(0x4659f0u,{},f);
        if(n.call(0x4652e0u,{},f)&&n.u32(o+0x20u)!=0xffffffffu){
            const std::uint32_t a=n.u32(o+0xbcu)*n.u32(o+8u)+n.u32(o+0xc0u);
            n.call(0x465860u,{n.u32(o+0xb8u),a,a,4u,0u,0u,0u,0x3f800000u,0x3f800000u,0x3f800000u,0u},f);
            eax=n.call(0x465970u,{},f);return true;}
        eax=n.call(0x4652e0u,{},f);
        if(eax&&n.u32(o+0x20u)==0xffffffffu)eax=n.call(0x4462a0u,{0u},o);
        return true;}
    // 4D4430 (ECX = the showroom): the lock sign +B3C over the car shown (+BE0: 0xCF none, < 0
    // the list entry +380, else +380 + it): unlocked (4474E0 on 7C23E0) frames 0x14..0x23 and
    // +B38 = 1, else 0..0xF and 0 (465970 unless none); the window +1FE0 reset (vtable +4,
    // 48EE70(9), 48F280(w, 5CBF04, 0, -1), 48E530(480, 368)).
    case 0x4d4430u:{const std::uint32_t o=k.ecx,f=o+0xb3cu;
        n.call(0x465250u,{},f);
        const std::uint32_t c=n.u32(o+0xbe0u);
        std::uint32_t id=0;
        if(c!=0xcfu)id=std::int32_t(c)<0?n.u32(n.u32(o+0x380u)*0x1cu+o+0x3cu):n.u32(o+0x380u)+c;
        if(n.call(0x4474e0u,{id},0x7c23e0u)&0xffu){
            n.call(0x465860u,{0x440033u,0x14u,0x23u,0u,0u,0u,0u,0x3f800000u,0x3f800000u,0x3f800000u,0u},f);n.p32(o+0xb38u,1u);}
        else{n.call(0x465860u,{0x440033u,0u,0xfu,0u,0u,0u,0u,0x3f800000u,0x3f800000u,0x3f800000u,0u},f);n.p32(o+0xb38u,0);}
        if(n.u32(o+0xbe0u)!=0xcfu)n.call(0x465970u,{},f);
        const std::uint32_t w=o+0x1fe0u;
        n.call(n.u32(n.u32(w)+4u),{},w);
        n.call(0x48ee70u,{9u},w);
        n.call(0x48f280u,{w,0x5cbf04u,0u,0xffffffffu});
        eax=n.call(0x48e530u,{0x43f00000u,0x43b80000u},w);return true;}
    // 4D46E0(car, next) (ECX = the showroom): +BE4 / +BE8 = them; an unlocked car (4474E0)
    // goes to state next (+37C); else the locked notice: the dialog +AA4 closed if open (48C360
    // / 48C260), its text 465EB0(0x3A5) shown (48D0C0 on +BEC), the sign +1E9C (frames 4 / 0
    // by the play count 7C2404 against 4EF4D0(car)), +28F8, the sound 4249F0(3 / 0x40), +1F3C = 3
    // and state 0x16.
    case 0x4d46e0u:{const std::uint32_t o=k.ecx,car=k.args[0];
        n.p32(o+0xbe8u,k.args[1]);n.p32(o+0xbe4u,car);
        eax=n.call(0x4474e0u,{car},0x7c23e0u);
        if(eax&0xffu){n.p32(o+0x37cu,n.u32(o+0xbe8u));return true;}
        if(n.call(0x48c360u,{},o+0xaa4u))n.call(0x48c260u,{},o+0xaa4u);
        n.call(0x48d0c0u,{n.call(0x465eb0u,{0x3a5u}),0x6255d5u,0u,0x43a50000u,0x43340000u,0x436f0000u,0x43020000u,0xcu,0u},o+0xbecu);
        const float plays=n.f32(0x7c2404u);
        const std::int32_t need=std::int32_t(n.call(0x4ef4d0u,{n.u32(o+0xbe4u)}));
        const std::uint32_t f=o+0x1e9cu;
        n.call(0x465250u,{},f);
        if(need>cvtt_ss(plays)){
            n.call(0x465860u,{0x4400d1u,4u,4u,0xdu,0u,0u,0u,0x3f800000u,0x3f800000u,0x3f800000u,0u},f);
            n.call(0x465970u,{},f);n.p8(o+0x28f8u,0);eax=n.call(0x4249f0u,{3u});}
        else{
            n.call(0x465860u,{0x4400d1u,0u,0u,0xdu,0u,0u,0u,0x3f800000u,0x3f800000u,0x3f800000u,0u},f);
            n.call(0x465970u,{},f);n.p8(o+0x28f8u,1u);eax=n.call(0x4249f0u,{0x40u});}
        n.p32(o+0x1f3cu,3u);n.p32(o+0x37cu,0x16u);return true;}
    // 4468A0 / 446930 (ECX = a sprite animation): the whole current row played (465860(+B8,
    // row * +BC + +C0, (row + 1) * +BC, 4, 3, ...), 465970), then the row steps on (4468A0:
    // up to +0 + +C; 446930: down to +0) with the sound 4249F0(1), wrapping to +0 / +4 when
    // +10 loops.
    case 0x4468a0u:case 0x446930u:{const std::uint32_t o=k.ecx;
        const std::uint32_t row=n.u32(o+8u),per=n.u32(o+0xbcu);
        n.call(0x465860u,{n.u32(o+0xb8u),row*per+n.u32(o+0xc0u),(row+1u)*per,4u,3u,0u,0u,0x3f800000u,0x3f800000u,0x3f800000u,0u},o+0x18u);
        eax=n.call(0x465970u,{},o+0x18u);
        const std::int32_t r=std::int32_t(n.u32(o+8u));
        if(k.pc==0x4468a0u){
            if(r<std::int32_t(n.u32(o)+n.u32(o+0xcu))){n.p32(o+8u,std::uint32_t(r+1));eax=n.call(0x4249f0u,{1u});}
            else if(n.u8(o+0x10u)){n.p32(o+8u,n.u32(o));eax=n.call(0x4249f0u,{1u});}}
        else{
            if(r>std::int32_t(n.u32(o))){n.p32(o+8u,std::uint32_t(r-1));eax=n.call(0x4249f0u,{1u});}
            else if(n.u8(o+0x10u)){n.p32(o+8u,n.u32(o+4u));eax=n.call(0x4249f0u,{1u});}}
        return true;}
    // 447460(i, cost) (ECX = the unlock book): item i (bit i % 8 of byte +28 + i / 8) bought: AL
    // = 0 when already set or the points +24 (ftol) are below cost; else the bit set, points -=
    // cost, AL = 1.
    case 0x447460u:{const std::uint32_t o=k.ecx;const std::int32_t i=std::int32_t(k.args[0]);
        const std::uint32_t cost=k.args[1];
        const std::int32_t idx=i/8,bit=i%8;
        const std::uint32_t at=o+0x28u+std::uint32_t(idx);
        const std::uint8_t b=n.u8(at);
        const std::uint32_t m=1u<<(std::uint32_t(bit)&31u);
        if(b&std::uint8_t(m)){eax=m&~0xffu;return true;}
        const std::uint32_t pts=ftol(X87(n.f32(o+0x24u)));
        if(pts<cost){eax=pts&~0xffu;return true;}
        const std::uint32_t sh=std::uint32_t(bit)&31u;
        n.p8(at,std::uint8_t((sh<8u?std::uint8_t(1u<<sh):std::uint8_t(0))|b));
        X87 c=X87(std::int32_t(cost));if(std::int32_t(cost)<0)c=c+X87(n.f32(0x628070u));
        n.pf(o+0x24u,st(X87(n.f32(o+0x24u))-c));
        eax=(pts&~0xffu)|1u;return true;}
    // 4AD410 (EAX = a part id): a ghost car part drawn: 4056D0(id, [84203C], 0, -1) when
    // 842038 and 842040, else 405360(id, 842038 ? 1 : 0, 0, 0, -1, 0).
    case 0x4ad410u:{const std::uint32_t id=k.eax;
        if(n.u32(0x842038u)){
            if(n.u32(0x842040u))eax=n.call(0x4056d0u,{id,n.u32(0x84203cu),0u,0xffffffffu});
            else eax=n.call(0x405360u,{id,1u,0u,0u,0xffffffffu,0u});}
        else eax=n.call(0x405360u,{id,0u,0u,0u,0xffffffffu,0u});
        return true;}
    // 4AD6C0 / 4AD9D0 (ESI = a car model's parts, EDI = the car): the blinking lamps: parts
    // +18 / +1C (4AD9D0: +1C / +20) by the car's +C5C bits 0x200 / 0x400, shown 15 frames of 30
    // (+B50), under the matrix push 409EF0 / 40A010.
    case 0x4ad6c0u:case 0x4ad9d0u:{const std::uint32_t d=k.esi,car=k.edi,a=k.pc==0x4ad6c0u?0x18u:0x1cu;
        eax=0xffffffffu;
        if(n.u32(d+a)==0xffffffffu||n.u32(d+a+4u)==0xffffffffu)return true;
        eax=n.u32(car+0xc5cu);if(!(eax&0x600u))return true;
        eax=n.u16(car+0xb50u);if(std::int32_t(eax%30u)<=15)return true;
        n.call(0x409ef0u,{});
        if(n.u32(car+0xc5cu)&0x200u)n.callr(0x4ad410u,{n.u32(d+a)});
        if(n.u32(car+0xc5cu)&0x400u)n.callr(0x4ad410u,{n.u32(d+a+4u)});
        eax=n.call(0x40a010u,{});return true;}
    // 4AD720 (EDI = a car model's parts, EBX = the car): its positioned parts (+9C list: id,
    // position; -1 ends) drawn in the car's paint (683980[+11], +12): 40A2D0(position), then
    // 4056D0(id, [84203C], paint, colour) / 405360(id, 1 or 0, 0, paint, colour, 0).
    // 4ADA30 (EDI): the same for the plain parts list +68 (paint 0, colour -1).
    case 0x4ad720u:case 0x4ada30u:{const std::uint32_t d=k.edi,car=k.ebx,lst=k.pc==0x4ad720u?0x9cu:0x68u;
        eax=n.u32(d+lst);if(!eax||n.u32(eax)==0xffffffffu)return true;
        for(std::uint32_t off=0;;off+=0x10u){
            n.call(0x409ef0u,{});
            n.call(0x40a2d0u,{n.u32(d+lst)+off+4u});
            std::uint32_t paint=0,colour=0xffffffffu;
            if(k.pc==0x4ad720u){paint=n.u32(std::uint32_t(std::int32_t(std::int8_t(n.u8(car+0x11u))))*4u+0x683980u);
                colour=std::uint32_t(std::int32_t(std::int8_t(n.u8(car+0x12u))));}
            const std::uint32_t id=n.u32(n.u32(d+lst)+off);
            if(n.u32(0x842038u)){
                if(n.u32(0x842040u))n.call(0x4056d0u,{id,n.u32(0x84203cu),paint,colour});
                else n.call(0x405360u,{id,1u,0u,paint,colour,0u});}
            else n.call(0x405360u,{id,0u,0u,paint,colour,0u});
            n.call(0x40a010u,{});
            eax=n.u32(n.u32(d+lst)+off+0x10u);
            if(eax==0xffffffffu)break;}
        return true;}
    // 4ADF00(parts, extra) (EBX = the car): a ghost car's LOD: 409FD0(car+F0), the body 4AD470
    // (AL = paint +12, ECX = 683980[+11], EDX = parts+0), 4AD4D0, the lamps 4AD6C0, 4AD7E0,
    // 4AD880, 40A010; the shadow part +4 (4056D0 with 1 - +2DC at least [6281F0] while +2C8 is
    // positive, else 405360); with extra, under 40A220(car+C90): its body, the brake / reverse
    // part (+18 when +38 > 0, +14 with +4 & 0x300), the lamps 4AD9D0, +10, 40A010.
    case 0x4adf00u:{const std::uint32_t car=k.ebx,parts=k.args[0],extra=k.args[1];
        auto paint=[&]{return n.u32(std::uint32_t(std::int32_t(std::int8_t(n.u8(car+0x11u))))*4u+0x683980u);};
        std::uint32_t r=n.call(0x409fd0u,{car+0xf0u});
        n.callr(0x4ad470u,{(r&~0xffu)|n.u8(car+0x12u),paint(),n.u32(parts)});
        n.callr(0x4ad4d0u,{0,0,0,0,car,parts});
        n.callr(0x4ad6c0u,{0,0,0,0,parts,car});
        n.callr(0x4ad7e0u,{0,0,0,0,car},{parts});
        n.call(0x4ad880u,{parts});
        n.call(0x40a010u,{});
        const std::uint32_t sh=n.u32(parts+4u);
        if(sh!=0xffffffffu){
            if(n.f32(car+0x2c8u)>n.f32(0x619a34u)){
                float v=n.f32(0x62806cu)-n.f32(car+0x2dcu);
                const float eps=n.f32(0x6281f0u);
                if(!(eps<v)&&!std::isnan(v))v=eps;
                n.call(0x4056d0u,{sh,fbits(v),0u,0xffffffffu});}
            else n.call(0x405360u,{sh,0u,0u,0u,0xffffffffu,0u});}
        eax=extra;if(!extra)return true;
        n.call(0x409ef0u,{});
        r=n.call(0x40a220u,{car+0xc90u});
        n.callr(0x4ad470u,{(r&~0xffu)|n.u8(car+0x12u),paint(),n.u32(extra)});
        std::uint32_t id=0xffffffffu;bool have=false;
        if(std::int32_t(n.u32(car+0x38u))>0){id=n.u32(extra+0x18u);have=true;}
        else if(n.u32(car+4u)&0x300u){id=n.u32(extra+0x14u);have=true;}
        if(have&&id!=0xffffffffu)n.callr(0x4ad410u,{id});
        n.callr(0x4ad9d0u,{0,0,0,0,extra,car});
        if(n.u32(extra+0x10u)!=0xffffffffu)n.callr(0x4ad410u,{n.u32(extra+0x10u)});
        eax=n.call(0x40a010u,{});return true;}
    // 5033F0(heading) (ESI = the car): a wall hit's rebound: +290 = 2 and, when the impact
    // speed (+DBC * +1C4 * [628100]) beats |+26C|, the new direction +286 = +D4C + 4493B0(
    // 449330(+26C, sqrt(a^2 - +26C^2)) * [6282C0]); else +286 = +160 - heading * 5 / 4, +290 = 0
    // and +282 = 0.
    case 0x5033f0u:{const std::uint32_t car=k.esi;
        const float a=st(X87(n.f32(car+0xdbcu))*X87(n.f32(car+0x1c4u))*X87(n.f32(0x628100u)));
        n.p32(car+0x290u,2u);
        X87 b;{const std::uint32_t r=n.call(0x449390u,{n.u32(car+0x26cu)});float f;std::memcpy(&f,&r,4);b=X87(f);}
        if(X87(a)>b){
            const float w=n.f32(car+0x26cu);
            const std::uint32_t s=n.call(0x449380u,{fbits(a*a-w*w)});
            float ang;{const std::uint32_t r=n.call(0x449330u,{n.u32(car+0x26cu),s});std::memcpy(&ang,&r,4);}
            const std::uint32_t d=n.call(0x4493b0u,{fbits(st(X87(ang)*X87(n.f32(0x6282c0u))))});
            eax=(d&0xffff0000u)|std::uint16_t(d+n.u16(car+0xd4cu));
            n.p16(car+0x286u,std::uint16_t(eax));return true;}
        const std::int32_t h=std::int32_t(std::int16_t(k.args[0]))*5/4;
        n.p32(car+0x290u,0);n.p16(car+0x286u,std::uint16_t(n.u16(car+0x160u)-std::uint16_t(h)));n.p8(car+0x282u,0);
        eax=std::uint32_t(h);return true;}
    // 503570(list, kind) (EDX = the surface, ECX = the car): a crash sound once a second (+D23
    // = 60): the first material bit (5E0F00) among the list's flags (+8 of each of the
    // surface's +68C records, 0x10 apart) picks the table 5E0EE0, its entry kind is played
    // (424940).
    case 0x503570u:{const std::uint32_t cnt=n.u32(k.edx+0x68cu),car=k.ecx;
        eax=0;
        if(std::int8_t(n.u8(car+0xd23u))>0)return true;
        n.p8(car+0xd23u,0x3cu);
        std::uint32_t mask=0;
        if(std::int32_t(cnt)>0)for(std::uint32_t i=0,p=k.args[0]+8u;i<cnt;++i,p+=0x10u)mask|=n.u32(p);
        std::uint32_t sel=0;
        for(std::uint32_t i=0;i<8u;++i)if(n.u32(0x5e0f00u+i*4u)&mask){sel=i;break;}
        eax=n.u32(n.u32(0x5e0ee0u+sel*4u)+k.args[1]*4u);
        if(eax)eax=n.call(0x424940u,{eax});
        return true;}
    // 5035E0(kind) (EAX = the car): the crash debug trace: for the player (id 8) outside its
    // sound guard (+D23), 49A650(mode, variant, +68 word, off-course, progress ratio) once or
    // twice by the kind (table 5036AC).
    case 0x5035e0u:{const std::uint32_t car=k.eax;
        if(std::int8_t(n.u8(car+0xd23u))>0||n.u32(car)!=8u)return true;
        const std::uint32_t route=n.u32(car+0x5cu);
        const std::uint32_t di=(k.edi&0xffff0000u)|n.u16(car+0x68u);
        const float f=float(std::int32_t(std::int16_t(n.u16(car+0x64u))));
        const std::uint32_t len=n.call(0x43d470u,{route})&0xffffu;
        const std::uint32_t mode=n.u32(0x780258u),variant=n.u32(0x78024cu),off=route==0u?1u:0u;
        const float v=f/float(std::int32_t(len))*n.f32(0x6282ccu);
        const std::uint32_t e=k.args[0]-1u;
        static constexpr std::uint8_t Kind[13]{0,1,2,2,1,0,2,2,2,2,2,1,1};
        const unsigned times=e<=0xcu&&Kind[e]<2u?2u:1u;
        for(unsigned t=0;t<times;++t)eax=n.call(0x49a650u,{mode,variant,di,off,fbits(v)});
        return true;}
    // 500230 (EBX = the car): the four wheels' contact frames: in the car's matrix (40A170 +10,
    // 40A220 +1E0), each wheel (+248 list) gets +70 = the car's +628 vector, its point (+4, +2C,
    // +C) through 517730, the arm Q = that x +628 (40F280) unless shorter than [5A29E0] (then
    // the wheel's +40), +D4 = its length (40EEB0), +58 = Q, +64 = normalise(+628 x Q) (40EFF0,
    // 40EF00), +EC = the heading of Q in the car (40A8A0, 449330(-x, -z) * [6282C0], 4493B0).
    case 0x500230u:{const std::uint32_t car=k.ebx;
        FrameGuardN fg(n,0x40u);auto D=[&](std::uint32_t off){return fg.at+off;};
        for(std::uint32_t j=0;j<0x40u;j+=4u)n.p32(fg.at+j,0);
        n.call(0x40a170u,{car+0x10u});n.call(0x40a220u,{car+0x1e0u});
        for(std::uint32_t j=0;j<12u;j+=4u)n.p32(D(0x10u)+j,n.u32(car+0x628u+j));
        for(std::uint32_t wi=0;wi<4u;++wi){
            const std::uint32_t w=n.u32(car+0x248u+wi*4u);
            for(std::uint32_t j=0;j<12u;j+=4u)n.p32(w+0x70u+j,n.u32(D(0x10u)+j));
            n.p32(D(0x28u),n.u32(w+4u));n.p32(D(0x2cu),n.u32(w+0x2cu));n.p32(D(0x30u),n.u32(w+0xcu));
            n.call(0x517730u,{car,D(0x28u),D(4u)});
            n.call(0x40f280u,{D(4u),D(4u),D(0x10u)});
            {const std::uint32_t r=n.call(0x40eeb0u,{D(4u)});n.p32(D(0),r);
             float len;std::memcpy(&len,&r,4);
             if(X87(n.f32(0x5a29e0u))>X87(len))for(std::uint32_t j=0;j<12u;j+=4u)n.p32(D(4u)+j,n.u32(w+0x40u+j));}
            n.call(0x40eff0u,{D(0x1cu),D(0x10u),D(4u)});
            n.call(0x40ef00u,{D(0x1cu)});
            n.p32(w+0xd4u,n.u32(D(0)));
            for(std::uint32_t j=0;j<12u;j+=4u){n.p32(w+0x58u+j,n.u32(D(4u)+j));n.p32(w+0x64u+j,n.u32(D(0x1cu)+j));}
            n.call(0x40a8a0u,{D(0x34u),w+0x58u});
            float ang;{const std::uint32_t r=n.call(0x449330u,{fbits(0.f-n.f32(D(0x34u))),fbits(0.f-n.f32(D(0x3cu)))});std::memcpy(&ang,&r,4);}
            eax=n.call(0x4493b0u,{fbits(st(X87(ang)*X87(n.f32(0x6282c0u))))});
            n.p16(w+0xecu,std::uint16_t(eax));}
        return true;}
    // 5024C0(stick) (EAX = the car): the manual gear change: the clutch +E84 handled (502420),
    // then unless 43F9F0: shift up (4536F0(0x80)) below the top gear (+2B4 +10A0), or down
    // (0x40) above first: the downshift through a revving engine (502070 in XMM0 against +2B4
    // +1644, below 0x80 +38 with +34 > 0x10) locks the wheels a moment (+D94 / +D98 / +D9C /
    // +D36, +296 = 0), else +296 = 3; +E84 = 0 on a request, +296 = 1 up.
    case 0x5024c0u:{const std::uint32_t car=k.eax;
        if(n.u32(car+0xe84u))n.call(0x502420u,{car});
        eax=n.call(0x43f9f0u,{});if(eax&0xffu)return true;
        if(n.call(0x4536f0u,{0x80u})){
            const std::uint32_t g=n.u32(car+0x208u);n.p32(car+0xe84u,0);eax=g;
            if(g<n.u32(n.u32(car+0x2b4u)+0x10a0u)){n.p32(car+0x208u,g+1u);n.p8(car+0x296u,1u);eax=g+1u;}
            return true;}
        eax=n.call(0x4536f0u,{0x40u});if(!eax)return true;
        const std::uint32_t g=n.u32(car+0x208u);n.p32(car+0xe84u,0);eax=g;
        if(g<=1u)return true;
        n.p32(car+0x208u,g-1u);
        float rev;{const std::uint32_t r=n.callr(0x502070u,{g-1u,0,0,car,k.args[0]});std::memcpy(&rev,&r,4);}
        if(!(rev<n.f32(n.u32(car+0x2b4u)+0x1644u))&&!std::isnan(rev)&&std::int32_t(n.u32(car+0x38u))<0x80&&std::int32_t(n.u32(car+0x34u))>0x10){
            eax=0x3cu;
            if(std::int8_t(n.u8(car+0xd36u))<0xc){n.p32(car+0xd94u,0xb4u);n.p32(car+0xd98u,0x3cu);}
            n.p32(car+0xd9cu,0x3cu);n.p8(car+0xd36u,0x50u);n.p8(car+0x296u,0);return true;}
        n.p8(car+0x296u,3u);return true;}
    // 503780(out) (EAX = the car, EBX = a course record): the course point of the record
    // (43E3B0(result, record, +1C0) into out, 0x64 bytes); for a route car on a near segment
    // (record +8 <= 0x28) both lanes 100 and 101 are tried and the one nearer the car's position
    // (40F140 to result +8) kept, its record written back.
    case 0x503780u:{const std::uint32_t car=k.eax,rec=k.ebx;
        FrameGuardN fg(n,0xf0u);auto D=[&](std::uint32_t off){return fg.at+off;};
        for(std::uint32_t j=0;j<0xf0u;j+=4u)n.p32(fg.at+j,0);
        if(!n.u32(car+0x5cu)||std::int16_t(n.u16(rec+8u))>0x28)
            n.call(0x43e3b0u,{D(0x24u),rec,n.u32(car+0x1c0u)});
        else{
            for(std::uint32_t j=0;j<16u;j+=4u){n.p32(D(0)+j,n.u32(rec+j));n.p32(D(0x10u)+j,n.u32(rec+j));}
            n.p32(D(4u),0x64u);
            n.call(0x43e3b0u,{D(0x24u),D(0),n.u32(car+0x1c0u)});
            n.p32(D(0x14u),0x65u);
            n.call(0x43e3b0u,{D(0x88u),D(0x10u),n.u32(car+0x1c0u)});
            const std::uint32_t r1=n.call(0x40f140u,{car+0x14u,D(0x2cu)});n.p32(D(0x20u),r1);
            float d2;{const std::uint32_t r2=n.call(0x40f140u,{car+0x14u,D(0x90u)});std::memcpy(&d2,&r2,4);}
            const std::uint32_t pick=X87(n.f32(D(0x20u)))>X87(d2)?D(0x10u):D(0);
            if(pick==D(0x10u))for(std::uint32_t j=0;j<0x64u;j+=4u)n.p32(D(0x24u)+j,n.u32(D(0x88u)+j));
            for(std::uint32_t j=0;j<16u;j+=4u)n.p32(rec+j,n.u32(pick+j));}
        for(std::uint32_t j=0;j<0x64u;j+=4u)n.p32(k.args[0]+j,n.u32(D(0x24u)+j));
        return true;}
    // 4015E0(i, scale) (EAX = the wind vector, EDI = a flag point, ESI = its new position): the
    // point moved: the hand matrix [89B564] turns the point's +40 vector (4393E2), scaled, plus
    // the velocity +1C and the wind; then its links (401720, EAX = ESI, EDX = the old
    // position): the row neighbour (+4 + i * 0x5C, length +50) with flag bit 2, the side ones
    // (-58 / +60, lengths [95AEAC] + +54 / +58) with bits 4 / 8, and the column one (-i * 0x5C
    // + 4, +4C).
    case 0x4015e0u:{const std::uint32_t wind=k.eax,pt=k.edi,out=k.esi,i=k.args[0];
        FrameGuardN fg(n,0x20u);auto D=[&](std::uint32_t off){return fg.at+off;};
        for(std::uint32_t j=0;j<12u;j+=4u){n.p32(out+j,n.u32(pt+4u+j));n.p32(D(j),n.u32(pt+4u+j));}
        {N::MatrixView mv;n.current_matrix(mv);n.call(0x4393e2u,{D(0xcu),pt+0x40u,mv.at});}
        float s;std::memcpy(&s,&k.args[1],4);
        const X87 tx=X87(n.f32(D(0xcu)))*X87(s),ty=X87(n.f32(D(0x10u)))*X87(s);
        const float tz=st(X87(n.f32(D(0x14u)))*X87(s));
        const X87 x1=tx+X87(n.f32(out));n.pf(out,st(x1));
        const X87 y1=ty+X87(n.f32(out+4u));n.pf(out+4u,st(y1));
        const X87 z1=X87(tz)+X87(n.f32(out+8u));n.pf(out+8u,st(z1));
        n.pf(out,st(X87(st(x1))+X87(n.f32(pt+0x1cu))));
        n.pf(out+4u,st(y1+X87(n.f32(pt+0x20u))));
        n.pf(out+8u,st(z1+X87(n.f32(pt+0x24u))));
        n.pf(out,st(X87(n.f32(out))+X87(n.f32(wind))));
        n.pf(out+4u,st(X87(n.f32(wind+4u))+X87(n.f32(out+4u))));
        n.pf(out+8u,st(X87(n.f32(wind+8u))+X87(n.f32(out+8u))));
        const std::uint8_t fl=n.u8(pt);
        if(fl&2u)n.callr(0x401720u,{out,i*0x5cu+pt+4u,D(0)},{n.u32(pt+0x50u)});
        if(n.u8(pt)&4u)n.callr(0x401720u,{out,pt-0x58u,D(0)},{fbits(st(X87(n.f32(0x95aeacu))+X87(n.f32(pt+0x54u))))});
        if(n.u8(pt)&8u)n.callr(0x401720u,{out,pt+0x60u,D(0)},{fbits(st(X87(n.f32(0x95aeacu))+X87(n.f32(pt+0x58u))))});
        eax=n.callr(0x401720u,{out,pt-i*0x5cu+4u,D(0)},{n.u32(pt+0x4cu)});
        return true;}
    // 401530 (EAX = the flag object, ECX = a point): the point's step: 4015E0 (wind 95AEB8,
    // row +4, scale +CAC) into a new position, the velocity +1C.. = (new - old) * [737724]
    // (y minus [737720] * [73771C]), the position +4 = new.
    case 0x401530u:{const std::uint32_t pt=k.ecx,o=k.eax;
        FrameGuardN fg(n,0x20u);auto D=[&](std::uint32_t off){return fg.at+off;};
        for(std::uint32_t j=0;j<12u;j+=4u){n.p32(D(0xcu)+j,n.u32(pt+4u+j));n.p32(D(j),n.u32(pt+4u+j));}
        n.callr(0x4015e0u,{0x95aeb8u,0,0,0,D(0),pt},{n.u32(o+4u),n.u32(o+0xcacu)});
        const X87 kv=X87(n.f32(0x737724u));
        n.pf(pt+0x1cu,st((X87(n.f32(D(0)))-X87(n.f32(D(0xcu))))*kv));
        const X87 vy=(X87(n.f32(D(4u)))-X87(n.f32(D(0x10u))))*kv;
        const X87 g=X87(n.f32(0x737720u))*X87(n.f32(0x73771cu));
        for(std::uint32_t j=0;j<12u;j+=4u)n.p32(pt+4u+j,n.u32(D(j)));
        n.pf(pt+0x20u,st(vy-g));
        n.pf(pt+0x24u,st((X87(n.f32(D(8u)))-X87(n.f32(D(0x14u))))*kv));
        return true;}
    // 4562C0(x, y) (ECX = the LAN message queue): while messages are queued (+194), the current
    // one (+180, 0x18 each: text id, name at +4) drawn at (x, y) in font 9 (42CA60 / 42C360):
    // its alpha fades in over 30 frames and out after 210 (+188); a wide pair (name width +18C
    // + text width +190 > 0x80) on two lines, else on one; shadowed (alpha << 24, then white);
    // the timer counts down by 43FA00 and the next message (modulo 16) gets 240 frames.
    case 0x4562c0u:{const std::uint32_t o=k.ecx;const std::int32_t x=std::int32_t(k.args[0]),y=std::int32_t(k.args[1]);
        eax=n.u32(o+0x194u);if(!eax)return true;
        const std::int32_t t=std::int32_t(n.u32(o+0x188u));
        std::uint32_t a;
        if(t>0xd2)a=std::uint32_t(cvtt_ss((n.f32(0x62806cu)-float(t-0xd2)*n.f32(0x5a91bcu))*n.f32(0x5a91b8u)));
        else if(t>0x1e)a=0xffu;
        else a=std::uint32_t(cvtt_ss(float(t)*n.f32(0x5a91bcu)*n.f32(0x5a91b8u)));
        n.call(0x42ca60u,{9u});n.call(0x42c360u,{0x101u});
        auto entry=[&]{return o+n.u32(o+0x180u)*24u;};
        auto pos=[&](std::int32_t px,std::int32_t py){n.call(0x42cc00u,{std::uint32_t(px),std::uint32_t(py)});};
        auto text=[&]{return n.call(0x465eb0u,{n.u32(entry())});};
        if(std::int32_t(n.u32(o+0x18cu)+n.u32(o+0x190u))>0x80){
            n.call(0x42cca0u,{a<<24});
            pos(x-std::int32_t(n.u32(o+0x18cu))+1,y-0x23);n.call(0x42cdd0u,{0x626468u,entry()+4u});
            pos(x-std::int32_t(n.u32(o+0x190u))+1,y-0x11);n.call(0x42cdd0u,{0x626468u,text()});
            n.call(0x42cca0u,{(a<<24)|0xffffffu});
            pos(x-std::int32_t(n.u32(o+0x18cu)),y-0x24);n.call(0x42cdd0u,{0x626468u,entry()+4u});
            pos(x-std::int32_t(n.u32(o+0x190u)),y-0x12);n.call(0x42cdd0u,{0x626468u,text()});}
        else{
            n.call(0x42cca0u,{a<<24});
            pos(x-std::int32_t(n.u32(o+0x18cu))-std::int32_t(n.u32(o+0x190u))-7,y-0x11);
            {const std::uint32_t s=text();n.call(0x42cdd0u,{0x5a91b0u,entry()+4u,s});}
            n.call(0x42cca0u,{(a<<24)|0xffffffu});
            {const std::int32_t w2=std::int32_t(n.u32(o+0x190u));pos(x-std::int32_t(n.u32(o+0x18cu))-w2-8,y-0x12);}
            {const std::uint32_t s=text();n.call(0x42cdd0u,{0x5a91b0u,entry()+4u,s});}}
        const std::int32_t left=std::int32_t(n.u32(o+0x188u))-std::int32_t(n.call(0x43fa00u,{}));
        n.p32(o+0x188u,std::uint32_t(left));eax=std::uint32_t(left);
        if(left<=0){
            n.p32(o+0x180u,std::uint32_t((std::int32_t(n.u32(o+0x180u))+1)%16));
            n.p32(o+0x188u,0xf0u);n.p32(o+0x194u,n.u32(o+0x194u)-1u);eax=n.u32(o+0x194u);}
        return true;}
    // 420B00 (EAX = the shader table): the five fixed pixel shaders (CreatePixelShader, vtable
    // +1A8, from 623CF0 / 623D40 / 623DA8 / 623BB0 / 623C88) into +4..+14.
    case 0x420b00u:{const std::uint32_t t=k.eax;
        static constexpr std::uint32_t Src[5]{0x623cf0u,0x623d40u,0x623da8u,0x623bb0u,0x623c88u};
        for(std::uint32_t i=0;i<5u;++i){const std::uint32_t d=n.u32(0x89bd60u);eax=n.call(n.u32(n.u32(d)+0x1a8u),{d,Src[i],t+4u+i*4u});}
        return true;}
    // 513750 (ECX = a robot display work): its set-up (the static constructor 595430's call):
    // +C = 0x19, the objects 448CD0([5E62F4]) at +10 / +14, [5E62F8] +18, [5E62FC] +1C, the
    // positions 5E6300.. at +20..+4C, +50 = 0x27, +54 = 0x38, 448CD0(5E64C0) +58, (5E64AC) +5C,
    // +4 / +8 = 0.
    case 0x513750u:{const std::uint32_t o=k.ecx;
        n.p32(o+0xcu,0x19u);
        {const std::uint32_t v=n.call(0x448cd0u,{n.u32(0x5e62f4u)});n.p32(o+0x14u,v);n.p32(o+0x10u,v);}
        n.p32(o+0x18u,n.call(0x448cd0u,{n.u32(0x5e62f8u)}));
        n.p32(o+0x1cu,n.call(0x448cd0u,{n.u32(0x5e62fcu)}));
        for(std::uint32_t j=0;j<0x30u;j+=4u)n.p32(o+0x20u+j,n.u32(0x5e6300u+j));
        n.p32(o+0x50u,0x27u);n.p32(o+0x54u,0x38u);
        n.p32(o+0x58u,n.call(0x448cd0u,{0x5e64c0u}));
        n.p32(o+0x5cu,n.call(0x448cd0u,{0x5e64acu}));
        n.p32(o+8u,0);n.p32(o+4u,0);
        eax=o;return true;}
    // 449220: the race render states recorded into a state block (device vtable +C0 begin /
    // +BC end, the block into a local): 40ED60 when 7D2614 is clear, 40EC70(1), then the
    // layers 3 and 5 (7D25F0, 410670, 40D840(0 / 1), 40BD80, the sprite banks 43FB40(8 / 0x20,
    // ...), 40BE70).
    case 0x449220u:{
        FrameGuardN fg(n,0x20u);const std::uint32_t L=fg.at;n.p32(L,0);
        {const std::uint32_t d=n.u32(0x89bd60u);n.call(n.u32(n.u32(d)+0xc0u),{d,L});}
        if(!n.u32(0x7d2614u))n.call(0x40ed60u,{});
        n.call(0x40ec70u,{1u});
        n.p32(0x7d25f0u,3u);n.call(0x410670u,{});n.call(0x40d840u,{0u});n.call(0x40bd80u,{3u});
        n.call(0x43fb40u,{8u,0x187u,0x187u});n.call(0x40be70u,{3u});
        n.p32(0x7d25f0u,5u);n.call(0x410670u,{});n.call(0x40d840u,{1u});n.call(0x40bd80u,{5u});
        n.call(0x43fb40u,{0x20u,0x183u,0x183u});n.call(0x43fb40u,{0x20u,0x186u,0x186u});n.call(0x43fb40u,{0x20u,0x20u,0x119u});
        n.call(0x43fb40u,{0x20u,0x190u,0x190u});n.call(0x43fb40u,{0x20u,0x18cu,0x18cu});
        n.call(0x40be70u,{5u});
        {const std::uint32_t d=n.u32(0x89bd60u);eax=n.call(n.u32(n.u32(d)+0xbcu),{d,L});}
        return true;}
    // 429B60: the 2D sprite renderer set up: 42DE60, 429820, the D3DX sprite (D3DXCreateSprite
    // import 4393FA) into 95B218, the batch words 956C00..956C50 and 956BA0.. cleared (sizes
    // 16 x 16, scale 1, colour FFC0C0C0, mode 4), then a jump to 42DCC0.
    case 0x429b60u:{
        n.call(0x42de60u,{});n.call(0x429820u,{});
        n.call(0x4393fau,{n.u32(0x89bd60u),0x95b218u});
        for(std::uint32_t a=0x956c00u;a<=0x956c50u;a+=4u)n.p32(a,0);
        for(std::uint32_t i=0;i<0x13u;++i)n.p32(0x956ba0u+i*4u,0);
        n.p16(0x956bbcu,0x10u);n.p16(0x956bbeu,0x10u);n.p32(0x956bc4u,0x3f800000u);n.p32(0x956bc8u,0x3f800000u);
        n.p32(0x956ba0u,0);n.p32(0x956bccu,0xffc0c0c0u);n.p32(0x956bd0u,4u);
        PcRaceCall f=k;f.eax=0x10u;eax=n.forward(0x42dcc0u,f);return true;}
    // 405F00 (EAX = a draw entry): its sub-meshes queued for depth sorting: under a pushed
    // matrix (409EF0 inlined) times [95D860] (D3DXMatrixMultiply), each part of the model +14
    // (header +1C: count +4, first part +0; parts 0x14 apart in +24) at LOD +20, each of its
    // sub-meshes (+28 list, 0x20 each; up to 0x80 queued, 8999B4) gets the centroid of the
    // vertices its primitive groups reference (+2C groups, 0x10 each: kind 4 lists, 5 triples
    // from one index, 6 a first vertex then one pair n times, 8 quads, 9 quadruples from one
    // index, 7 nothing; vertex +0/+4/+8 at stride +24 of the mesh +30 record), transformed
    // (D3DXVec3TransformCoord) into 864F18 + i * 12: z, the part, the sub-mesh. Pop at the end.
    case 0x405f00u:{const std::uint32_t entry=k.eax;
        N::MatrixView mv;
        auto cur=[&]{n.current_matrix(mv);return mv.at;};
        if(env.matrices)driving::pc_matrix_push(*env.matrices);
        else{const std::int32_t d=std::int32_t(n.u32(0x89b568u))+1;n.p32(0x89b568u,std::uint32_t(d));
            if(d<std::int32_t(n.u32(0x89b56cu))){const std::uint32_t c0=n.u32(0x89b564u);
                for(std::uint32_t j=0;j<0x40u;j+=4u)n.p32(c0+0x40u+j,n.u32(c0+j));n.p32(0x89b564u,c0+0x40u);}}
        n.p32(0x8999b4u,0);
        {const std::uint32_t c=cur();n.call(0x439394u,{c,c,0x95d860u});}
        FrameGuardN fg(n,0x10u);const std::uint32_t V=fg.at;
        const std::uint32_t hdr=n.u32(entry+0x1cu),model=n.u32(entry+0x14u),lod=n.u32(entry+0x20u);
        std::uint32_t part=n.u32(model+0x24u)+n.u32(hdr)*20u;
        for(std::int32_t pi=0;pi<std::int32_t(n.u32(hdr+4u));++pi,part+=0x14u){
            const std::uint32_t desc=n.u32(part)*0x2cu+n.u32(model+0x30u);
            std::uint32_t sub=n.u32(part+lod*4u+4u)*32u+n.u32(model+0x28u);
            for(std::int32_t si=0;si<std::int32_t(n.u32(part+lod*4u+0xcu));++si,sub+=0x20u){
                if(std::int32_t(n.u32(0x8999b4u))>0x80)break;
                const std::uint32_t vbase=n.u32(model+0x14u),stride=n.u32(desc+0x24u);
                const std::uint32_t vtx=n.u32(sub)*stride+n.u32(desc+8u)+vbase,idx=n.u32(desc+4u)+vbase;
                std::uint32_t grp=n.u32(sub+8u)*16u+n.u32(model+0x2cu);
                const std::int32_t groups=std::int32_t(n.u32(sub+0xcu));
                if(groups<=0)continue;
                X87 sx(0.f),sy(0.f),sz(0.f);std::uint32_t count=0;
                auto add=[&](std::uint32_t v){const std::uint32_t a=v*stride+vtx;
                    sx=sx+X87(n.f32(a));sy=sy+X87(n.f32(a+4u));sz=sz+X87(n.f32(a+8u));};
                for(std::int32_t g=0;g<groups;++g,grp+=0x10u){
                    std::uint32_t ip=idx+n.u32(grp+4u)*2u;
                    const std::uint32_t kind=n.u32(grp)-4u;
                    if(kind>5u)continue;
                    const std::uint32_t cnt=n.u32(grp+8u);
                    switch(kind){
                    case 0:if(!cnt)break;count+=cnt*3u;
                        for(std::uint32_t t=0;t<cnt;++t,ip+=6u){add(n.u16(ip));add(n.u16(ip+2u));add(n.u16(ip+4u));}break;
                    case 1:if(!cnt)break;count+=cnt*3u;
                        for(std::uint32_t t=0;t<cnt;++t,ip+=2u){const std::uint32_t v=n.u16(ip);add(v);add(v+1u);add(v+2u);}break;
                    case 2:{add(n.u16(ip));ip+=2u;++count;
                        if(!cnt)break;
                        const std::uint32_t v=n.u16(ip);count+=cnt*2u;
                        for(std::uint32_t t=0;t<cnt;++t){add(v);add(v+1u);}break;}
                    case 4:if(!cnt)break;count+=cnt*4u;
                        for(std::uint32_t t=0;t<cnt;++t,ip+=8u){add(n.u16(ip));add(n.u16(ip+2u));add(n.u16(ip+4u));add(n.u16(ip+6u));}break;
                    case 5:if(!cnt)break;count+=cnt*4u;
                        for(std::uint32_t t=0;t<cnt;++t,ip+=4u){const std::uint32_t v=n.u16(ip);add(v);add(v+1u);add(v+2u);add(v+3u);}break;
                    default:break;}}
                if(!count)continue;
                const X87 inv=X87(n.f32(0x62806cu))/X87(std::int32_t(count));
                const float invf=st(inv);
                n.pf(V,st(inv*sx));n.pf(V+4u,st(X87(invf)*X87(st(sy))));n.pf(V+8u,st(X87(invf)*X87(st(sz))));
                n.call(0x43939au,{V,V,cur()});
                const std::uint32_t q=n.u32(0x8999b4u);
                n.p32(q*12u+0x864f18u,n.u32(V+8u));n.p32(q*12u+0x864f1cu,part);n.p32(q*12u+0x864f20u,sub);
                n.p32(0x8999b4u,q+1u);}
        }
        if(env.matrices)driving::pc_matrix_pop(*env.matrices);
        else{const std::int32_t d=std::int32_t(n.u32(0x89b568u))-1;n.p32(0x89b568u,std::uint32_t(d));
            if(d>=0)n.p32(0x89b564u,n.u32(0x89b564u)-0x40u);}
        return true;}
    // 409BB0: the renderer matrix stack reset (64 identities, base 89A560 in 89B560, depth 1, the
    // current slot the second one) and the camera set-up: the projection 404310(current, fov
    // 3F5F66F3, aspect 4/3, 0.1, 5000, 0, 0) kept in 95D8A0, the identity in 95D860, 410FF0's
    // views in 95D8E0..95D9E0, 411060's in 95DA20 / 95DA60 / 95DAA0, each times [95DBE0]
    // transposed into the vertex shader constants 0x54 / 0x58 / 0x5C (vtable +178); then the pop.
    // With a native stack (the port's) the stack words are its own.
    case 0x409bb0u:{
        N::MatrixView mv;
        auto cur=[&]{n.current_matrix(mv);return mv.at;};
        constexpr std::uint32_t One=0x3f800000u;
        auto identity=[&](std::uint32_t a){for(std::uint32_t j=0;j<16u;++j)n.p32(a+j*4u,j%5u==0u?One:0u);};
        if(env.matrices){auto& st=*env.matrices;cur();
            for(std::uint32_t s=0;s<64u&&(s+1u)*64u<=st.storage.size();++s)identity(TranslatedMatrixBase+s*64u);
            st.depth=1;st.current_offset=0x40;st.capacity=0x40;}
        else{for(std::uint32_t s=0;s<64u;++s)identity(0x89a560u+s*64u);
            n.p32(0x89b56cu,0x40u);n.p32(0x89b568u,1u);n.p32(0x89b564u,0x89a5a0u);}
        n.p32(0x89b560u,0x89a560u);
        n.call(0x404310u,{cur(),0x3f5f66f3u,0x3faaaaabu,0x3dcccccdu,0x459c4000u,0u,0u});
        auto copy=[&](std::uint32_t to){const std::uint32_t c=cur();for(std::uint32_t j=0;j<0x40u;j+=4u)n.p32(to+j,n.u32(c+j));};
        copy(0x95d8a0u);
        identity(cur());
        copy(0x95d860u);
        n.call(0x410ff0u,{});
        for(std::uint32_t to:{0x95d8e0u,0x95d920u,0x95d960u,0x95d9a0u,0x95d9e0u})copy(to);
        n.call(0x411060u,{});
        FrameGuardN fg(n,0x40u);const std::uint32_t L=fg.at;
        const std::uint32_t regs[3][2]{{0x95da20u,0x54u},{0x95da60u,0x58u},{0x95daa0u,0x5cu}};
        for(const auto& r:regs){
            copy(r[0]);
            n.call(0x439394u,{L,cur(),0x95dbe0u});
            n.call(0x4393d0u,{L,L});
            const std::uint32_t d=n.u32(0x89bd60u);eax=n.call(n.u32(n.u32(d)+0x178u),{d,r[1],L,4u});}
        if(env.matrices)driving::pc_matrix_pop(*env.matrices);
        else{const std::int32_t d=std::int32_t(n.u32(0x89b568u))-1;n.p32(0x89b568u,std::uint32_t(d));
            if(d>=0)n.p32(0x89b564u,n.u32(0x89b564u)-0x40u);}
        return true;}
    default:return false;
    }
}
}
