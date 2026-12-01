// LAN layer (pc_network.hpp): the translated network tick and its Winsock bridge.
#include "platform/pc_network.hpp"
#include "system/port_fault.hpp"
#include "system/fault_log.hpp"
#include "platform/native_runtime.hpp"
#include "platform/race_translated.hpp"
#include "platform/bulk_fallback.hpp"
#include "platform/bulk_native.hpp"
#include "system/exe_image.hpp"
#include "platform/translated_crt.hpp"
#include "platform/pc_address_view.hpp"
#include "platform/frontend_text.hpp"
#include "platform/race_end_runtime.hpp"
#include "platform/race_manager_runtime.hpp"
#include "platform/race_area_runtime.hpp"
#include "driving/pc_x87.hpp"
#include "driving/service_hole.hpp"
#include "platform/frontend_profiles.hpp"
#include "platform/frontend_rankings.hpp"
#include "platform/frontend_carousel.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/online_extras.hpp"
#include <map>
#include <set>
#include <chrono>
#include <cstdio>
#include <random>
#include <cstdlib>
#include <functional>
#include <cstring>
#include <memory>
#include <stdexcept>
namespace outrun::platform {
// The translated network module (pc_network_tr.cpp): the safety net for a network function without
// native code (none is reachable in play: no native caller, no data or immediate reference) and
// net_difftest's reference.
extern const TranslatedFunction network_functions[];
extern const TranslatedCodeData network_code_data[];
// The ranking / carousel list helpers 51B7B0..51F460 the network screens use (frontend_lists_tr.cpp).
extern const TranslatedFunction frontend_lists_functions[];
extern const TranslatedCodeData frontend_lists_code_data[];
// Host check only (CMake OR2_NETDIFF_REFERENCE): a translated reference for net_difftest's
// functions no other set translates. Its module sets these at start-up; null in every normal build.
const TranslatedFunction* netref_function_table=nullptr;
const TranslatedCodeData* netref_code_data_table=nullptr;
const TranslatedPops* netref_pops_table=nullptr;   // RET n of its vtable-only functions
namespace {
// The network module's private copy of the whole data region 62A000..98E000
// (.data initial values from the EXE image, .bss zero): its sessions, peers,
// lobby, screens and widgets. Shared state is mapped over it (the frontend owner,
// the active license...).
constexpr std::uint32_t DataBase=0x62a000u,DataEnd=0x98e000u;
// Frontend functions the network code and its screens call (thiscall; RET n): answered
// by native_frontend_owner_call with ECX (the owner 7B17E8, a screen object or its
// 465160 resource in the guest heap) and the n / 4 stack arguments.
// (generated from the closure's frontend externals: the owner methods 440D00..447800,
// the sprite / text / sound leaves 428000..42FFFF, the 465xxx resources, the screen base /
// input 48F480 / 48F4D0 / 48F5F0; 5816BD, the CRT array constructor, is answered in run).
constexpr TranslatedPops FrontendCalls[]{
    {0x4249f0u,0x0},{0x4287b0u,0x0},{0x4294c0u,0x0},{0x429530u,0x0},{0x429810u,0x0},{0x42c360u,0x0},{0x42c370u,0x0},
    {0x42c820u,0x0},{0x42c840u,0x0},{0x42ca60u,0x0},{0x42cc00u,0x0},{0x42cc60u,0x0},{0x42cca0u,0x0},
    {0x42ccb0u,0x0},{0x42cdd0u,0x0},{0x42d280u,0x0},{0x42d300u,0x0},{0x42fc90u,0x0},{0x43fa00u,0x0},
    {0x440e00u,0x4},{0x440e10u,0x0},{0x440e60u,0x0},{0x440ea0u,0x20},{0x440eb0u,0x4},{0x440ec0u,0x4},{0x440f70u,0xc},{0x441130u,0x0},
    {0x441260u,0x0},{0x4412c0u,0x0},{0x4412f0u,0x0},{0x441300u,0x4},{0x442ec0u,0x0},{0x442ef0u,0x0},
    {0x442f20u,0x8},{0x443040u,0x0},{0x4440f0u,0x4},{0x444780u,0x4},{0x444b20u,0xc},{0x4459f0u,0x4},
    {0x4464f0u,0x0},{0x446fc0u,0x0},{0x465160u,0x0},{0x465250u,0x0},{0x4652e0u,0x0},{0x4653c0u,0x10},
    {0x465770u,0x4},{0x465860u,0x2c},{0x465970u,0x0},{0x4659f0u,0x0},{0x465f30u,0x0},{0x4687c0u,0x8},{0x468880u,0x0},
    {0x468c00u,0x4},{0x468f20u,0x0},{0x469030u,0x4},{0x469130u,0x0},{0x48eec0u,0x0},{0x48f480u,0x0},
    {0x48f4d0u,0x0},{0x48f5f0u,0x4},{0x4c05f0u,0x0},{0x525150u,0x0},{0x525170u,0x0},{0x5251e0u,0x0},
    {0x525240u,0x0},{0x525270u,0x0},{0x5252d0u,0x0},{0x5816bdu,0x14},
    {0,0}};
// The sprite / text / sound leaves 428000..42FFFF are cdecl: their argument count is
// not in a RET n, the bridge gets the whole stack window (it reads what it needs).
bool cdecl_leaf(std::uint32_t pc){return (pc>=0x428000u&&pc<0x430000u)||pc==0x4249f0u;}
constexpr std::uint32_t HeapBase=0x0e000000u,HeapSize=0x400000u;
constexpr std::uint32_t OwnerBase=0x0ef00000u;         // [7B17E8]: the frontend owner 4035F0 returns
constexpr std::uint32_t StringBase=0x0ef80000u,StringSize=0x4000u;
constexpr std::uint32_t NtoaBase=0x0ef8c000u;           // inet_ntoa's buffer (below the bulk ports' frame stack 0EF90000)
constexpr std::uint32_t HostentBase=0x0ef8c100u;
constexpr std::uint32_t RaceKeysBase=0x0ef8e000u;       // [836370]'s race key table (map_state)        // gethostbyname's hostent (name, address list, addresses)
constexpr std::uint32_t TibBase=0x0efa0000u;          // the thread block FS: points at (SEH frames)
// Winsock imports (WS2_32 by ordinal) 5961F8..596244: fake thunks.
constexpr std::uint32_t IatBase=0x5961f8u,IatWords=20u,ThunkBase=0x0fa10000u;
enum : std::uint32_t {WsaStartup,SendTo,RecvFrom,Ntohs,Socket,Htons,Bind,IoctlSocket,CloseSocket,Recv,Send,Connect,Listen,Select,
                      InetNtoa,GetHostByName,InetAddr,WsaIoctl,WsaGetLastError,SetSockOpt};
constexpr std::uint32_t WsaEWouldBlock=10035u;
// KERNEL32 / ADVAPI32 imports 596000..596144 used by the Demonware code: fake thunks.
constexpr std::uint32_t SystemIatBase=0x596000u,SystemIatWords=0x52u,SystemThunkBase=0x0fa20000u;
enum : std::uint32_t {CryptAcquireContext=0,CryptGenRandom=1,QueryPerformanceCounter=0x3f,QueryPerformanceFrequency=0x41,
                      CloseHandle=0x3b,WaitForSingleObject=0x45,ResumeThread=0x49,CreateThread=0x4a,DebugBreak=0x50,GetTickCount=0x51};
// Demonware's worker threads (bdThread 565C10 over CreateThread / ResumeThread): the port has no
// threads, a thread runs to its end when it is resumed (the one user, the host lookup 534290 /
// 534260, finishes on its own and the caller polls its +18 state).
struct VirtualThread { std::uint32_t proc{},param{};bool started{}; };
struct VirtualSocket { bool used{},broadcast{},tcp{}; int fd{-1}; std::uint16_t port{}; };
struct State {
    PcRaceMemory memory;
    bool mapped{},started{};
    std::vector<std::vector<std::uint8_t>> data;
    std::unique_ptr<GuestHeap> heap;
    std::array<std::uint32_t,IatWords> iat{};
    std::array<std::uint32_t,SystemIatWords> system_iat{};
    std::array<std::uint8_t,StringSize> strings{};std::uint32_t strings_used{};
    std::array<std::uint8_t,0x20> ntoa{};
    std::array<std::uint8_t,0x100> hostent{};
    std::uint32_t cookie_735a00{0xbb40e64eu},last_error{};
    std::array<std::uint32_t,0x40> tib{};
    std::array<VirtualSocket,16> sockets{};
    PcNetworkPlatform platform;
    NativeNetworkStats stats;
    std::size_t fixed_mark{};                          // mappings after it are refreshed every outermost call
    unsigned depth{};                                  // nested run() calls (services calling back in)
    std::array<std::uint32_t,24> event_cars{};         // [799D18 + k * 0x3C]: the works of events 8..31
    std::vector<std::uint8_t> native_stack=std::vector<std::uint8_t>(0x10000);   // the native code's guest locals (0x0EFC0000)
    // native_network_call_on: the native code over another runtime's memory (which maps the
    // shared network regions), the calls leaving it to that runtime's service.
    PcRaceMemory* override_memory{};
    const PcRaceService* override_service{};
    // OR2_NET_DIFFTEST: one time source and one random source shared by the two runs of a case
    // (reset before each run), so code reading the clock (534A90) or the bd random bytes (534A70)
    // sees the same values on both sides.
    std::vector<VirtualThread> threads;
    // [836370]: the race key table 495930 reads ({key, 1} x 40, from the assignment pack's
    // menu_race_keys), at RaceKeysBase.
    std::array<std::uint32_t,80> race_keys{};std::uint32_t race_keys_ptr{};
    NativeRuntimeContext* context{};   // the runtime of the outermost call (a resumed thread runs on it)
    bool difftest{};
    std::uint64_t difftest_clock{};   // microseconds; each QueryPerformanceCounter read advances it 1000
    std::uint32_t difftest_random{};  // xorshift state of CryptGenRandom
};
// Each runtime owns a stable network arena, heap and socket table. Context-free
// frontend accessors use the last explicitly selected runtime.
struct Store;
Store* live_store{};
struct Store {
    State offline{};
    State* selected{&offline};
    PcNetworkPlatform platform;
    std::map<NativeRuntimeContext*,std::unique_ptr<State>> contexts;
    Store(){live_store=this;}
    ~Store(){live_store=nullptr;}
};
Store& store(){static Store value;return value;}
State& state(){return *store().selected;}
State& state(NativeRuntimeContext& c){
    auto& owners=store();
    auto& owned=owners.contexts[&c];
    if(!owned){owned=std::make_unique<State>();owned->platform=owners.platform;owned->context=&c;}
    owners.selected=owned.get();
    return *owned;
}
// Port enhancement (the online_server option, not in the PC game): the replacement server that
// 5349B0's gethostbyname resolves for the Demonware names; empty: the original names.
std::string& online_server(){static std::string host;return host;}
// Platform layer: copies EXE image bytes (the player's image ranges) into the guest memory.
bool exe_copy(std::uint32_t a,std::uint8_t* out,std::size_t n){
    bool any=false;
    for(std::size_t i=0;i<EmbeddedExeRangeCount;++i){const auto& e=EmbeddedExeRanges[i];
        const std::uint32_t lo=std::max(a,e.base),hi=std::min<std::uint32_t>(a+std::uint32_t(n),e.base+e.size);
        if(lo<hi){std::memcpy(out+(lo-a),e.data+(lo-e.base),hi-lo);any=true;}}
    return any;
}
void map_state(NativeRuntimeContext& c,State& s){
    auto& m=s.memory;
    if(!s.mapped){
        s.mapped=true;
        // The EXE code (the player's image): native ports from the bulk set read jump tables
        // inside it (4E68B0's 4E6C34...); the embedded ranges mapped after it keep precedence.
        if(const auto* text=exe_image_bytes(0x401000u,0x195000u))m.map_const(0x401000u,text,0x195000u);
        for(std::size_t i=0;i<EmbeddedExeRangeCount;++i)m.map_const(EmbeddedExeRanges[i].base,EmbeddedExeRanges[i].data,EmbeddedExeRanges[i].size);
        s.data.emplace_back(DataEnd-DataBase);(void)exe_copy(DataBase,s.data.back().data(),DataEnd-DataBase);
        m.map(DataBase,s.data.back().data(),DataEnd-DataBase);
        s.heap=std::make_unique<GuestHeap>(HeapBase,HeapSize);s.heap->map(m);
        for(std::uint32_t k=0;k<IatWords;++k)s.iat[k]=ThunkBase+k*4u;
        m.map(IatBase,reinterpret_cast<std::uint8_t*>(s.iat.data()),IatWords*4u);
        for(std::uint32_t k=0;k<SystemIatWords;++k)s.system_iat[k]=SystemThunkBase+k*4u;
        m.map(SystemIatBase,reinterpret_cast<std::uint8_t*>(s.system_iat.data()),SystemIatWords*4u);
        m.map(StringBase,s.strings.data(),s.strings.size());
        m.map(NtoaBase,s.ntoa.data(),s.ntoa.size());
        m.map(HostentBase,s.hostent.data(),s.hostent.size());
        m.map(0x0efc0000u,s.native_stack.data(),s.native_stack.size());
        m.map(0x735a00u,reinterpret_cast<std::uint8_t*>(&s.cookie_735a00),4);
        s.tib[0]=0xffffffffu;                              // FS:[0] SEH chain end
        m.map(TibBase,reinterpret_cast<std::uint8_t*>(s.tib.data()),s.tib.size()*4u);
        auto& owner=c.event_function36.object;
        m.map(OwnerBase,owner.data(),owner.size());
        m.put32(0x7b17e8u,OwnerBase);   // the owner pointer 4035F0 reads (for code reaching it outside network_external)
        // The record table 65F0C0 and its request 98A708 are the frontend's (FrontendRecordManager):
        // one copy, shared with the rankings screens.
        {auto& rec=c.event_function36.frontend_records;
         m.map(0x65f0c0u,rec.records.data(),rec.records.size());m.map(0x98a708u,rec.request.data(),rec.request.size());}
        // The active license 7C23E0 (0x40C bytes): the frontend's own copy (name, unlocks, settings).
        auto& license=c.event_function36.frontend_profiles.active;
        m.map(0x7c23e0u,license.data(),license.size());
        // Game state the network code shares with the native game (the race start 4F5270, the
        // network race services): the race-end blocks (event-4 work 780440, goal 8369B4..,
        // 7D68BC..7D68D3 session bytes, arcade .data...), the CommRace block 7DE418 / slot
        // 7DD138, the frontend manager flags 659944, 7DF108 / 7DF10F, the course / car choices.
        auto& end=native_race_end(c);
        end.state.map(m);
        static constexpr std::uint32_t Work4=0x780440u;
        m.map_const(0x799c28u,reinterpret_cast<const std::uint8_t*>(&Work4),4);   // [799C28] = the event-4 work
        auto& world=c.race.car_world;
        m.map(0x7de418u,world.commrace_7de418.data(),world.commrace_7de418.size());
        m.map(0x7dd138u,&world.slot_7dd138,1);
        m.map(0x659944u,reinterpret_cast<std::uint8_t*>(&end.frontend_manager_659944),4);
        m.map(0x7df108u,&c.start_mode.network_mode_7df108,1);
        m.map(0x7df10fu,&c.start_mode.network_player_count_7df10f,1);
        auto& common=c.event_function36.frontend_profiles.common;m.map(0x7b17f8u,common.data(),common.size());
        m.map(0x830364u,&c.event_function36.music_globals.track_830364,1);
        m.map(0x830374u,&c.event_function36.car_select.transmission_830374,1);
        m.map(0x83036du,&c.start_mode.vehicle_variant_83036d,1);
        m.map(0x655b59u,reinterpret_cast<std::uint8_t*>(&c.start_mode.course_choice_655b59),1);
        m.map(0x655b5au,&c.start_mode.vehicle_colour_655b5a,1);
        m.map(0x780258u,reinterpret_cast<std::uint8_t*>(&c.game_mode.game_variant),4);   // the game variant (3 / 4: LAN races)
        // 45ACB0's 525340(1): Demonware's allocators registered (bdAlloc / bdFree /
        // bdRealloc, answered over the guest heap below) and 85DEB4 latched.
        m.put32(0x85de8cu,0x525150u);m.put32(0x85de90u,0x525170u);m.put32(0x85de94u,0x5251e0u);
        m.put8(0x85deb4u,1);
        m.map(0x7f1938u,reinterpret_cast<std::uint8_t*>(&world.clock_7f1938),4);   // the race clock (packet times)
        // [8A8CAC]: the main loop's exit (417E10), set by the quit message 492B90 (code 0x17).
        m.map(0x8a8cacu,reinterpret_cast<std::uint8_t*>(&c.platform_init_state.global_8a8cac),4);
        s.fixed_mark=m.mark();
    }
    // Every call: the race cars the network code reads and writes (457790 / 457A60...):
    // the event work pointers 799D18 + k * 0x3C and the works themselves (the player car
    // 7804B0, events 9.. at 7815A0 + k * 0x10F0 while the race manager exists).
    if(s.depth)return;                                 // nested: the outer call's mappings (its guest stack) stay
    m.release(s.fixed_mark);
    for(std::uint32_t k=0;k<s.event_cars.size();++k){
        s.event_cars[k]=c.event_state.slots[8u+k].work_token;
        m.map(0x799d18u+k*0x3cu,reinterpret_cast<std::uint8_t*>(&s.event_cars[k]),4);
    }
    auto& player=c.event_function36.car_select.car_799d18;m.map(0x7804b0u,player.data(),player.size());
    auto& works=c.race.manager.car_works_7815a0;if(!works.empty())m.map(0x7815a0u,works.data(),works.size());
    m.map(0x78026cu,reinterpret_cast<std::uint8_t*>(&c.mode_state.current),4);       // the mode (45A0C0 runs in 16 / 18)
    m.map(0x78024cu,reinterpret_cast<std::uint8_t*>(&c.start_mode.course_preset),4); // the course preset
    // The races data 495930 (the course counts) reads, one storage with the native owners: the
    // loader / buffer / status 836350..836358 (496180: the races blob, 3 = loaded), the relocated
    // Races.bin at NativeRacesBlobBase, and [836370] the race key table.
    m.map(0x836350u,reinterpret_cast<std::uint8_t*>(&c.mission.manager.loader_836350),12);
    if(!c.mission.races_relocated.empty())m.map_const(NativeRacesBlobBase,c.mission.races_relocated.data(),c.mission.races_relocated.size());
    s.race_keys.fill(0);
    if(const auto* keys=c.start_mode.scene_owner_assignment_assets)
        for(std::size_t i=0;i<40;++i){s.race_keys[i*2]=keys->menu_race_keys[i];s.race_keys[i*2+1]=1u;}
    s.race_keys_ptr=RaceKeysBase;
    m.map_const(RaceKeysBase,reinterpret_cast<const std::uint8_t*>(s.race_keys.data()),sizeof s.race_keys);
    m.map(0x836370u,reinterpret_cast<std::uint8_t*>(&s.race_keys_ptr),4);
}
// A KERNEL32 / ADVAPI32 import (stdcall): the crypto provider (one fake handle, random
// bytes from the platform), the performance counter in microseconds; no threads.
// The KERNEL32 / ADVAPI32 import `index` (its stdcall arguments in a(n)): EAX, and the bytes
// it pops. Both the translated code's thunks and the native code (N::system_call) use it.
// Platform layer: the system imports bridged.
std::uint32_t run_list(NativeRuntimeContext& c,std::uint32_t pc,std::uint32_t ecx,const std::vector<std::uint32_t>& args,std::uint32_t eax_in=0);
std::uint32_t system_native(State& s,std::uint32_t index,const std::function<std::uint32_t(unsigned)>& a,std::uint32_t& pop){
    auto& m=s.memory;
    std::uint32_t eax=0;pop=0;
    switch(index){
    case CryptAcquireContext:pop=20;if(a(0))m.put32(a(0),1u);eax=1;break;
    case CryptGenRandom:{pop=12;static std::random_device device;
        // difftest: a random length (a count of up to 4 GB) faults on both sides instead of looping
        if(s.difftest&&a(1)>0x10000u)throw std::runtime_error("difftest: CryptGenRandom length");
        for(std::uint32_t i=0;i<a(1);++i){
            if(s.difftest){auto& r=s.difftest_random;r^=r<<13;r^=r>>17;r^=r<<5;m.put8(a(2)+i,std::uint8_t(r));}
            else m.put8(a(2)+i,std::uint8_t(device()));}
        eax=1;break;}
    case QueryPerformanceCounter:{pop=4;
        const auto us=s.difftest?(s.difftest_clock+=1000u):
            std::uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
        m.put32(a(0),std::uint32_t(us));m.put32(a(0)+4,std::uint32_t(us>>32));eax=1;break;}
    case QueryPerformanceFrequency:pop=4;m.put32(a(0),1000000u);m.put32(a(0)+4,0);eax=1;break;
    case CreateThread:{pop=24;   // (attributes, stack, start, parameter, flags, id*): created suspended (4)
        s.threads.push_back({a(2),a(3),false});
        eax=0x7000u+std::uint32_t(s.threads.size());
        if(a(5))m.put32(a(5),eax);
        if(!(a(4)&4u)){s.threads.back().started=true;if(!s.context)throw std::runtime_error("CreateThread: no runtime");(void)run_list(*s.context,a(2),0,{a(3)});}
        break;}
    case ResumeThread:{pop=4;   // the previous suspend count; the thread runs here, to its end
        const std::uint32_t i=a(0)-0x7001u;
        if(i>=s.threads.size()){eax=0xffffffffu;break;}
        eax=s.threads[i].started?0u:1u;
        if(!s.threads[i].started){s.threads[i].started=true;if(!s.context)throw std::runtime_error("ResumeThread: no runtime");
            (void)run_list(*s.context,s.threads[i].proc,0,{s.threads[i].param});}
        break;}
    case WaitForSingleObject:pop=8;eax=0;break;   // WAIT_OBJECT_0: every thread has ended when it is waited for
    case CloseHandle:pop=4;eax=1;break;   // a thread handle: nothing to release
    case GetTickCount:eax=s.difftest?std::uint32_t((s.difftest_clock+=1000u)/1000u):std::uint32_t(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());break;   // milliseconds (534B00)
    default:{char t[64];std::snprintf(t,sizeof t,"system import %03X not bridged",index*4u);throw std::runtime_error(t);}
    }
    return eax;
}
// Platform layer: the translated code's thunk for system_native.
bool system_import(State& s,or2x86::Cpu& cpu,std::uint32_t index){
    std::uint32_t pop=0;
    const std::uint32_t eax=system_native(s,index,[&](unsigned n){return translated_arg(cpu,n);},pop);
    translated_return(cpu,eax,pop);
    return true;
}
// The VS2005 CRT qsort (qsort.c, CUTOFF 8: shortsort below, median-of-three
// partition above), over guest memory, the compare run translated.
// CRT library code (a port addition, not game code).
void crt_qsort(PcRaceMemory& m,std::uint32_t base,std::uint32_t num,std::uint32_t width,
               const std::function<std::int32_t(std::uint32_t,std::uint32_t)>& comp){
    if(num<2||!width)return;
    auto swap=[&](std::uint32_t a,std::uint32_t b){
        if(a==b)return;
        for(std::uint32_t i=0;i<width;++i){const auto t=m.u8(a+i);m.put8(a+i,m.u8(b+i));m.put8(b+i,t);}};
    auto shortsort=[&](std::uint32_t lo,std::uint32_t hi){
        while(hi>lo){
            std::uint32_t max=lo;
            for(std::uint32_t p=lo+width;p<=hi;p+=width)if(comp(p,max)>0)max=p;
            swap(max,hi);hi-=width;
        }};
    std::uint32_t lostk[30],histk[30];int stkptr=0;
    std::uint32_t lo=base,hi=base+width*(num-1);
    for(;;){
        const std::uint32_t size=(hi-lo)/width+1;
        if(size<=8)shortsort(lo,hi);
        else{
            std::uint32_t mid=lo+(size/2)*width;
            if(comp(lo,mid)>0)swap(lo,mid);
            if(comp(lo,hi)>0)swap(lo,hi);
            if(comp(mid,hi)>0)swap(mid,hi);
            std::uint32_t loguy=lo,higuy=hi;
            for(;;){
                if(mid>loguy){do loguy+=width;while(loguy<mid&&comp(loguy,mid)<=0);}
                if(mid<=loguy){do loguy+=width;while(loguy<=hi&&comp(loguy,mid)<=0);}
                do higuy-=width;while(higuy>mid&&comp(higuy,mid)>0);
                if(higuy<loguy)break;
                swap(loguy,higuy);
                if(mid==higuy)mid=loguy;
            }
            higuy+=width;
            if(mid<higuy){do higuy-=width;while(higuy>mid&&comp(higuy,mid)==0);}
            if(mid>=higuy){do higuy-=width;while(higuy>lo&&comp(higuy,mid)==0);}
            if(higuy-lo>=hi-loguy){
                if(lo<higuy){lostk[stkptr]=lo;histk[stkptr]=higuy;++stkptr;}
                if(loguy<hi){lo=loguy;continue;}
            }else{
                if(loguy<hi){lostk[stkptr]=loguy;histk[stkptr]=hi;++stkptr;}
                if(lo<higuy){hi=higuy;continue;}
            }
        }
        if(--stkptr<0)return;
        lo=lostk[stkptr];hi=histk[stkptr];
    }
}
// Platform layer: byte-order helpers for the Winsock bridge (htonl / htons).
std::uint32_t be32(std::uint32_t v){return (v>>24)|((v>>8)&0xff00u)|((v<<8)&0xff0000u)|(v<<24);}
// Platform layer: htons / ntohs.
std::uint16_t swap16(std::uint32_t v){return std::uint16_t(((v&0xffu)<<8)|((v>>8)&0xffu));}
// A Winsock import (stdcall): EAX and the argument bytes popped.
std::uint32_t winsock_call(State& s,std::uint32_t index,const std::function<std::uint32_t(unsigned)>& a,std::uint32_t& pop);
// Platform layer: the translated code's thunk for winsock_call.
bool winsock(State& s,or2x86::Cpu& cpu,std::uint32_t index){
    std::uint32_t pop=0;
    const std::uint32_t eax=winsock_call(s,index,[&](unsigned n){return translated_arg(cpu,n);},pop);
    translated_return(cpu,eax,pop);
    return true;
}
// The Winsock import `index` with its arguments a(0..): EAX, and the argument bytes it pops.
// Platform layer: the Winsock bridge.
std::uint32_t winsock_call(State& s,std::uint32_t index,const std::function<std::uint32_t(unsigned)>& a,std::uint32_t& pop){
    auto& m=s.memory;auto& p=s.platform;
    auto socket_of=[&](std::uint32_t h)->VirtualSocket*{return h>=1u&&h<=s.sockets.size()&&s.sockets[h-1].used?&s.sockets[h-1]:nullptr;};
    auto bound=[&](VirtualSocket& v)->bool{
        if(v.fd>=0)return true;
        if(!p.open_udp)return false;
        v.fd=p.open_udp(v.port,v.broadcast);
        if(std::getenv("OR2_NET_TRACE"))std::fprintf(stderr,"[net] socket port %u broadcast %d -> fd %d\n",v.port,int(v.broadcast),v.fd);
        return v.fd>=0;};
    std::uint32_t eax=0;pop=0;
    switch(index){
    case WsaStartup:pop=8;{auto* d=m.at(a(1),0x190,true);std::memset(d,0,0x190);d[0]=2;d[1]=2;d[2]=2;d[3]=2;}eax=0;break;
    case Socket:pop=12;
        eax=0xffffffffu;
        if(a(0)==2u&&(a(1)==2u||a(1)==1u))for(std::uint32_t k=0;k<s.sockets.size();++k)if(!s.sockets[k].used){   // AF_INET: SOCK_DGRAM / SOCK_STREAM
            VirtualSocket v{true,false,a(1)==1u,-1,0};
            if(v.tcp){
                if(p.open_tcp)v.fd=p.open_tcp();else driving::service_hole("winsock_call","p.open_tcp");   // a platform without TCP: socket() fails
                if(v.fd<0)break;}
            s.sockets[k]=v;eax=k+1u;break;}
        if(eax==0xffffffffu)s.last_error=10024u;   // WSAEMFILE / no platform socket
        break;
    case SetSockOpt:pop=20;{auto* v=socket_of(a(0));
        if(v&&a(1)==0xffffu&&a(2)==0x20u)v->broadcast=m.u32(a(3))!=0u;   // SOL_SOCKET, SO_BROADCAST
        eax=v?0u:0xffffffffu;}break;
    case Bind:pop=12;{auto* v=socket_of(a(0));
        if(!v){eax=0xffffffffu;break;}
        v->port=swap16(m.u16(a(1)+2));
        eax=bound(*v)?0u:0xffffffffu;if(eax)s.last_error=10048u;}break;   // WSAEADDRINUSE
    case IoctlSocket:pop=12;eax=socket_of(a(0))?0u:0xffffffffu;break;          // FIONBIO: the platform sockets are non-blocking
    case CloseSocket:pop=4;if(auto* v=socket_of(a(0))){if(v->fd>=0&&p.close)p.close(v->fd);*v={};}eax=0;break;
    case Htons:case Ntohs:pop=4;eax=swap16(a(0));break;
    case SendTo:{pop=24;auto* v=socket_of(a(0));
        if(!v||!bound(*v)||!p.send_to){eax=0xffffffffu;s.last_error=10038u;break;}
        const std::uint32_t to=a(4);
        const int n=p.send_to(v->fd,m.at(a(1),a(2)),a(2),m.u32(to+4),std::uint16_t(m.u16(to+2)));
        eax=n<0?0xffffffffu:std::uint32_t(n);if(n>0)++state().stats.sent;
        if(std::getenv("OR2_NET_TRACE")){const auto ad=m.u32(to+4);
            std::fprintf(stderr,"[net] sendto %u.%u.%u.%u:%u %u bytes from port %u\n",ad&0xffu,(ad>>8)&0xffu,(ad>>16)&0xffu,ad>>24,swap16(m.u16(to+2)),a(2),v->port);}
        break;}
    case RecvFrom:{pop=24;auto* v=socket_of(a(0));
        if(v&&std::getenv("OR2_NET_TRACE")){static std::uint32_t polled=0;const std::uint32_t bit=1u<<(v->port&31u);
            static std::uint32_t polls=0;++polls;
            if(!(polled&bit)||polls%500u==0u){polled|=bit;std::fprintf(stderr,"[net] recvfrom polls port %u (tick %u, poll %u)\n",v->port,state().stats.ticks,polls);}}
        if(!v||!bound(*v)||!p.receive_from){eax=0xffffffffu;s.last_error=10038u;break;}
        std::uint32_t address=0;std::uint16_t port=0;
        const int n=p.receive_from(v->fd,m.at(a(1),a(2),true),a(2),address,port);
        if(n<=0){eax=0xffffffffu;s.last_error=n==0?WsaEWouldBlock:10054u;break;}
        if(a(4)){auto* sa=m.at(a(4),16,true);std::memset(sa,0,16);sa[0]=2;std::memcpy(sa+2,&port,2);std::memcpy(sa+4,&address,4);}
        if(a(5))m.put32(a(5),16);
        eax=std::uint32_t(n);++state().stats.received;
        if(std::getenv("OR2_NET_TRACE"))std::fprintf(stderr,"[net] recvfrom %u.%u.%u.%u:%u %d bytes on port %u\n",
            address&0xffu,(address>>8)&0xffu,(address>>16)&0xffu,address>>24,swap16(port),n,v->port);
        break;}
    // TCP (the online services). The platform sockets are non-blocking like the game's
    // (ioctlsocket FIONBIO): a pending operation answers SOCKET_ERROR / WSAEWOULDBLOCK.
    case Connect:{pop=12;auto* v=socket_of(a(0));
        if(!v||!v->tcp||!p.connect){eax=0xffffffffu;s.last_error=10038u;break;}   // WSAENOTSOCK
        const int r=p.connect(v->fd,m.u32(a(1)+4),m.u16(a(1)+2));
        if(std::getenv("OR2_NET_TRACE")){const auto ad=m.u32(a(1)+4);std::fprintf(stderr,"[net] connect %u.%u.%u.%u:%u -> %d\n",ad&0xffu,(ad>>8)&0xffu,(ad>>16)&0xffu,ad>>24,swap16(m.u16(a(1)+2)),r);}
        eax=r==0?0u:0xffffffffu;if(r==1)s.last_error=WsaEWouldBlock;else if(r<0)s.last_error=10061u;   // WSAECONNREFUSED
        break;}
    case Send:case Recv:{pop=16;auto* v=socket_of(a(0));
        if(!v||!v->tcp||!(index==Send?bool(p.send):bool(p.receive))){eax=0xffffffffu;s.last_error=10038u;break;}
        const int r=index==Send?p.send(v->fd,m.at(a(1),a(2)),a(2)):p.receive(v->fd,m.at(a(1),a(2),true),a(2));
        if(r==-2){eax=0xffffffffu;s.last_error=WsaEWouldBlock;break;}
        if(r<0){eax=0xffffffffu;s.last_error=10054u;break;}                     // WSAECONNRESET
        eax=std::uint32_t(r);if(r>0){if(index==Send)++state().stats.sent;else ++state().stats.received;}
        break;}
    case Listen:pop=8;   // the game listens on no TCP port: answered like a socket that cannot listen
        if(std::getenv("OR2_NET_TRACE"))std::fprintf(stderr,"[net] listen refused\n");
        eax=0xffffffffu;s.last_error=10045u;break;                                // WSAEOPNOTSUPP
    case Select:{pop=20;
        // fd_set: {u_int fd_count; SOCKET fd_array[64]}; each set keeps its ready sockets. The
        // timeout is not waited for (the platform sockets are polled once).
        std::uint32_t total=0;
        for(unsigned set=0;set<3u;++set){const std::uint32_t f=a(1+set);if(!f)continue;
            const std::uint32_t n=std::min<std::uint32_t>(m.u32(f),64u);std::uint32_t kept=0;
            for(std::uint32_t i=0;i<n;++i){const std::uint32_t h=m.u32(f+4u+i*4u);auto* v=socket_of(h);
                int r=0;
                if(v&&v->fd>=0){if(p.poll)r=p.poll(v->fd);else driving::service_hole("winsock_call","p.poll");}   // no readiness query: never ready
                const bool ready=r>0&&(set==0?(r&1):set==1?(r&2):(r&4));
                if(ready){m.put32(f+4u+kept*4u,h);++kept;}}
            m.put32(f,kept);total+=kept;}
        eax=total;break;}
    case GetHostByName:{pop=4;
        std::string name;for(std::uint32_t q=a(0);q&&name.size()<0x80;++q){const char ch=char(m.u8(q));if(!ch)break;name+=ch;}
        const std::string host=native_network_host_name(name);
        const auto list=p.resolve&&!host.empty()?p.resolve(host):std::vector<std::uint32_t>{};
        if(std::getenv("OR2_NET_TRACE"))std::fprintf(stderr,"[net] gethostbyname %s (%s): %zu addresses\n",name.c_str(),host.c_str(),list.size());
        if(list.empty()){eax=0;s.last_error=11001u;break;}                       // WSAHOST_NOT_FOUND
        // hostent at HostentBase: +0 h_name, +4 h_aliases, +8 h_addrtype 2, +A h_length 4,
        // +C h_addr_list; the list +10 (4 + null), aliases +24 (null), addresses +28, name +40.
        auto& h=s.hostent;h.fill(0);auto put=[&](std::size_t o,std::uint32_t v){std::memcpy(h.data()+o,&v,4);};
        put(0,HostentBase+0x40u);put(4,HostentBase+0x24u);h[8]=2;h[0xa]=4;put(0xc,HostentBase+0x10u);
        for(std::size_t i=0;i<list.size()&&i<4;++i){put(0x10+i*4,HostentBase+0x28u+std::uint32_t(i)*4u);put(0x28+i*4,list[i]);}
        std::memcpy(h.data()+0x40,name.data(),std::min<std::size_t>(name.size(),0xbf));
        eax=HostentBase;break;}
    case InetAddr:{pop=4;   // dotted quad -> network-order address; INADDR_NONE when it is not one
        std::string t;for(std::uint32_t q=a(0);q&&t.size()<0x20;++q){const char ch=char(m.u8(q));if(!ch)break;t+=ch;}
        unsigned b[4]{};char end=0;
        if(std::sscanf(t.c_str(),"%u.%u.%u.%u%c",&b[0],&b[1],&b[2],&b[3],&end)==4&&b[0]<256&&b[1]<256&&b[2]<256&&b[3]<256)
            eax=b[0]|(b[1]<<8)|(b[2]<<16)|(b[3]<<24);
        else eax=0xffffffffu;
        break;}
    case InetNtoa:{pop=4;const std::uint32_t v=a(0);char t[20];
        std::snprintf(t,sizeof t,"%u.%u.%u.%u",v&0xffu,(v>>8)&0xffu,(v>>16)&0xffu,v>>24);
        std::memcpy(s.ntoa.data(),t,std::strlen(t)+1);eax=NtoaBase;break;}
    case WsaIoctl:{pop=36;
        if(a(1)!=0x4004747fu||!p.interfaces){eax=0xffffffffu;s.last_error=10045u;break;}   // SIO_GET_INTERFACE_LIST only
        const auto list=p.interfaces();const std::uint32_t room=a(5)/0x4cu;std::uint32_t n=0;
        for(const auto& i:list){
            if(n>=room)break;
            auto* e=m.at(a(4)+n*0x4cu,0x4c,true);std::memset(e,0,0x4c);
            const std::uint32_t flags=1u|2u;std::memcpy(e,&flags,4);           // IFF_UP | IFF_BROADCAST
            auto addr=[&](std::size_t off,std::uint32_t v){e[off]=2;std::memcpy(e+off+4,&v,4);};
            addr(4,i.address);addr(0x1c,i.broadcast);addr(0x34,i.netmask);++n;
        }
        if(a(6))m.put32(a(6),n*0x4cu);
        eax=0;break;}
    case WsaGetLastError:pop=0;eax=s.last_error;break;
    default:{char t[64];std::snprintf(t,sizeof t,"Winsock import %u not bridged",index);throw std::runtime_error(t);}
    }
    return eax;
}
std::uint32_t run_list(NativeRuntimeContext& c,std::uint32_t pc,std::uint32_t ecx,const std::vector<std::uint32_t>& args,std::uint32_t eax_in);
std::uint32_t run(NativeRuntimeContext& c,std::uint32_t pc,std::uint32_t ecx=0,std::initializer_list<std::uint32_t> args={}){return run_list(c,pc,ecx,std::vector<std::uint32_t>(args));}
bool network_native(NativeRuntimeContext& c,State& s,std::uint32_t pc,std::uint32_t ecx,const std::uint32_t* args,std::size_t n,std::uint32_t& eax);
// The translated set's callee table: RET n of the frontend owner calls, then of every EXE function
// (bulk_pops, e.g. 493C10 RET 18h: the translated safety net calls native network functions as externals).
const TranslatedPops* network_pops(){
    static const std::vector<TranslatedPops> table=[]{
        std::vector<TranslatedPops> v;
        for(const auto* f=FrontendCalls;f->pc;++f)v.push_back(*f);
        for(const auto* p=bulk_pops_table();p->pc;++p)v.push_back(*p);
        v.push_back({0,0});return v;}();
    return table.data();
}
// A call leaving the network code (CRT, heap, frontend owner, race services), or a call of the
// translated safety net to a native network function.
std::uint32_t network_external(NativeRuntimeContext& c,State& s,const PcRaceCall& k){
        auto& m=s.memory;
        std::uint32_t eax=0;
        if(translated_crt_call(m,*s.heap,k,eax))return eax;
        switch(k.pc){
        case 0x4035f0u:return OwnerBase;                     // the frontend owner (7B17E8)
        // Race services of the LAN race tick 45A0C0: the mission timer [836388] and the stage
        // record 44C940 (the course records are the race's).
        case 0x495800u:return c.mission.manager.timer_836388;
        case 0x4505d0u:{std::uint32_t v;std::memcpy(&v,reinterpret_cast<const std::uint8_t*>(&c.race.manager.state)+(0x7d39dcu-RaceManagerState::base),4);return v;}   // mov eax,[7D39DC]
        case 0x44c940u:{   // cache 635F2C / 635F30, else the AREA stage record +8 (as the race end binding)
            auto& rt=c.game_mode.course_runtime;const std::uint32_t key=k.args[0];
            if(key==std::uint32_t(rt.stage_key_635f2c))return std::uint32_t(rt.stage_value_635f30);
            auto& area=native_race_area_memory(c,nullptr,true);
            std::uint32_t v=0;const std::int32_t n=area.i32(0x7d33c4u);const std::uint32_t base=area.u32(0x7d33bcu);
            for(std::int32_t i=0;i<n;++i)if(area.u32(base+std::uint32_t(i)*0x78u+4u)==key){v=area.u32(base+std::uint32_t(i)*0x78u+8u);break;}
            rt.stage_key_635f2c=std::int32_t(key);rt.stage_value_635f30=std::int32_t(v);return v;}
        case 0x4c05f0u:                                      // the arcade event-4 setup of the race (4F5150): native (arcade_attract)
            if(k.args[0]!=0x780440u||!native_race_end_event_invoke(c,0x4c05f0u))throw std::runtime_error("network: 4C05F0 on another work");
            return 0u;
        case 0x580cb0u:                                      // CRT qsort(base, count, width, compare)
            crt_qsort(m,k.args[0],k.args[1],k.args[2],[&](std::uint32_t x,std::uint32_t y){return std::int32_t(run(c,k.args[3],0,{x,y}));});
            return 0u;
        case 0x58165du:                                      // CRT `eh vector destructor iterator`(array, size, count, dtor): last element first
            for(std::uint32_t i=k.args[2];i-->0u;){
                const std::uint32_t element=k.args[0]+i*k.args[1];
                bool frontend=false;for(const auto* f=FrontendCalls;f->pc;++f)frontend|=f->pc==k.args[3];
                std::uint32_t eax=0;
                if(!frontend)(void)run(c,k.args[3],element);
                else if(!native_frontend_owner_call(c,k.args[3],element,nullptr,0,eax))throw std::runtime_error("network: array destructor failed");
            }
            return 0u;
        case 0x5816bdu:                                      // CRT `eh vector constructor iterator`(array, size, count, ctor, dtor)
            for(std::uint32_t i=0;i<k.args[2];++i){
                const std::uint32_t element=k.args[0]+i*k.args[1];
                bool frontend=false;for(const auto* f=FrontendCalls;f->pc;++f)frontend|=f->pc==k.args[3];
                std::uint32_t eax=0;
                if(!frontend)(void)run(c,k.args[3],element);
                else if(!native_frontend_owner_call(c,k.args[3],element,nullptr,0,eax))throw std::runtime_error("network: array constructor failed");
            }
            return 0u;
        // Demonware memory 5231D0 (bdAlloc) / 523210 (bdRealloc): the functions bd
        // registered in 85DE8C / 85DE94 (523174..523194), the CRT heap ones; 0 before.
        case 0x5231d0u:return m.u32(0x85de8cu)?s.heap->alloc(k.args[0]):0u;
        // The registered allocators themselves (bdFree 523200 calls [85DE90] = 525170).
        case 0x525150u:return s.heap->alloc(k.args[0]);
        case 0x525170u:s.heap->free(k.args[0]);return 0u;
        case 0x5251e0u:return s.heap->realloc(m,k.args[0],k.args[1]);
        case 0x523210u:return m.u32(0x85de94u)?s.heap->realloc(m,k.args[0],k.args[1]):0u;
        // 4164D0: common.dat saved (the Register / Login screen 4E03A0 once the account is made):
        // the license owners' save; 1 as the original when there is no owner to save through.
        case 0x4164d0u:
            if(auto* o=c.event_function36.license_owners)return o->save_common();
            driving::service_hole("network_external","4164D0 without license owners (common.dat not saved)");return 1u;
        case 0x465eb0u:{                                     // text table entry, copied to the pool
            const auto* table=c.event_function36.frontend_text;
            const auto* t=table?table->get(k.args[0]):nullptr;
            if(!t)throw std::runtime_error("465EB0 text "+std::to_string(k.args[0]));
            const auto n=std::uint32_t(t->size()+1);
            if(s.strings_used+n>s.strings.size())s.strings_used=0;
            std::memcpy(s.strings.data()+s.strings_used,t->c_str(),n);
            const std::uint32_t a=StringBase+s.strings_used;s.strings_used+=(n+3u)&~3u;return a;}
        }
        for(const auto* f=FrontendCalls;f->pc;++f)if(f->pc==k.pc){
            std::uint32_t eax=k.eax;   // EAX in (a frontend method that leaves EAX keeps it)
            if(!native_frontend_owner_call(c,k.pc,k.ecx,k.args.data(),cdecl_leaf(k.pc)?k.args.size():f->bytes/4u,eax)){
                char t[64];std::snprintf(t,sizeof t,"network: frontend call %06X failed",k.pc);throw std::runtime_error(t);}
            return eax;}
        {std::uint32_t eax=k.eax;   // the translated safety net calling a native network function (EAX in: a case that leaves EAX keeps it)
         if(network_native(c,s,k.pc,k.ecx,k.args.data(),std::min<std::size_t>(k.argc,k.args.size()),eax))return eax;}
        {static const TranslatedModule lists{frontend_lists_functions,nullptr,{},nullptr,nullptr,nullptr,frontend_lists_code_data};
         if(translated_has(lists,k.pc))   // a list helper: its translation (run_list picks that module)
             return run_list(c,k.pc,k.ecx,std::vector<std::uint32_t>(k.args.begin(),k.args.begin()+std::min<std::size_t>(k.argc,k.args.size())),k.eax);}
        char t[64];std::snprintf(t,sizeof t,"network: PC callee %08X not bridged",k.pc);throw std::runtime_error(t);
}
// The native network code (pc_network_native.inc): true when pc is ported (result in eax).
bool network_native(NativeRuntimeContext& c,State& s,std::uint32_t pc,std::uint32_t ecx,const std::uint32_t* args,std::size_t n,std::uint32_t& eax);
// Platform layer: runs PC function pc (native code first, translation as the fallback).
// eax_in: EAX at the call (a native case that leaves EAX, or the translated original, keeps it).
std::uint32_t run_list(NativeRuntimeContext& c,std::uint32_t pc,std::uint32_t ecx,const std::vector<std::uint32_t>& args,std::uint32_t eax_in){
    auto& s=state(c);
    map_state(c,s);
    s.context=&c;
    auto& m=s.memory;
    {struct Depth{unsigned& d;explicit Depth(unsigned& x):d(x){++d;}~Depth(){--d;}} depth{s.depth};
        std::uint32_t eax=eax_in;
        if(network_native(c,s,pc,ecx,args.data(),args.size(),eax))return eax;}
    // No native code: the translated original (the safety net), logged once per function.
    {static std::set<std::uint32_t> logged;
     if(logged.insert(pc).second){std::fprintf(stderr,"[net] first call %06X (translated fallback: to port)\n",pc);fault_log("translated network fallback reached: %06X",pc);}}
    TranslatedModule module{network_functions,network_pops(),{},nullptr,nullptr,nullptr,network_code_data};
    {static const TranslatedModule lists{frontend_lists_functions,nullptr,{},nullptr,nullptr,nullptr,frontend_lists_code_data};
     if(translated_has(lists,pc)){module.functions=frontend_lists_functions;module.code_data=frontend_lists_code_data;}}
    module.fs_base=TibBase;
    module.crt_random=&c.event_function36.pc_crt_random_state;   // CRT rand() 580F40: the game's seed
    const PcRaceService service=[&](const PcRaceCall& k){return network_external(c,s,k);};
    module.special=[&](or2x86::Cpu& cpu,std::uint32_t target)->bool{
        if(target>=ThunkBase&&target<ThunkBase+IatWords*4u)return winsock(s,cpu,(target-ThunkBase)/4u);
        if(target>=SystemThunkBase&&target<SystemThunkBase+SystemIatWords*4u)return system_import(s,cpu,(target-SystemThunkBase)/4u);
        return false;};
    struct Depth{unsigned& d;explicit Depth(unsigned& x):d(x){++d;}~Depth(){--d;}} depth{s.depth};
    // OR2_NET_TRLOG: each network function still entered translated, once (what is left to port).
    {static const bool log=std::getenv("OR2_NET_TRLOG")!=nullptr;static std::set<std::uint32_t> seen;
     if(log&&seen.insert(pc).second)std::fprintf(stderr,"[net-tr] first %06X\n",pc);}
    const std::uint32_t seh_head=s.tib[0];   // a fault unwinds past the frames the translation linked: the chain head is put back
    try{return translated_call_list(m,service,module,pc,TranslatedRegisters{eax_in,ecx,0,0,0,0},args);}
    catch(...){s.tib[0]=seh_head;throw;}
}
// Diagnostic, OR2_NET_CAPTURE=dir (host check only): the first real call of each native network function
// (OR2_NET_CAPTURE_LIST: a file of hex PCs, one per line; default every one) saved as a state for
// net_difftest's OR2_NET_DIFFTEST_STATES: dir/base.bin (every writable network region, once, at the
// first capture) and dir/<PC>.state (ECX, the arguments, the native scratch stack pointer, then
// the 4 KB pages that differ from base.bin). OR2_NET_CAPTURE_NTH=16,256,...: also the call of that
// number of each function, into dir/c<number>/ (made by the caller; base.bin written there too),
// a later state than the first call. Only the network runtime's own memory (not a call over
// another runtime's, native_network_call_on), never inside net_difftest.
void net_capture(State& s,std::uint32_t pc,std::uint32_t ecx,const std::uint32_t* args,std::size_t n,std::uint32_t sp){
    static const char* dir=std::getenv("OR2_NET_CAPTURE");
    if(!dir||s.difftest||s.override_memory)return;
    static const std::set<std::uint32_t> want=[]{std::set<std::uint32_t> v;
        if(const char* f=std::getenv("OR2_NET_CAPTURE_LIST"))if(FILE* fp=std::fopen(f,"r")){
            char line[64];while(std::fgets(line,sizeof line,fp)){unsigned a=0;if(std::sscanf(line,"%x",&a)==1)v.insert(a);}
            std::fclose(fp);}
        return v;}();
    static const std::set<unsigned> nth=[]{std::set<unsigned> v;
        if(const char* l=std::getenv("OR2_NET_CAPTURE_NTH"))for(const char* q=l;*q;){char* e;const unsigned k=unsigned(std::strtoul(q,&e,10));
            if(e==q)break;if(k>1u)v.insert(k);q=*e?e+1:e;}
        return v;}();
    static std::map<std::uint32_t,unsigned> calls;
    if(!want.empty()&&!want.count(pc))return;
    const unsigned count=++calls[pc];
    if(count!=1u&&!nth.count(count))return;
    std::string out=dir;if(count!=1u)out+="/c"+std::to_string(count);
    static std::map<std::uint32_t,std::vector<std::uint8_t>> base;   // region base -> its bytes at the first capture
    static bool have_base=false;
    static std::set<unsigned> based;   // the c<number> dirs given their base.bin
    std::vector<const PcRaceMemory::Region*> regions;std::vector<const std::uint8_t*> seen;
    for(const auto& g:s.memory.regions()){
        if(!g.writable||std::find(seen.begin(),seen.end(),g.data)!=seen.end())continue;
        seen.push_back(g.data);regions.push_back(&g);}
    char path[512];
    if(!have_base){
        have_base=true;
        for(const auto* g:regions)base[g->base].assign(g->data,g->data+g->size);}
    if(based.insert(count).second){
        std::snprintf(path,sizeof path,"%s/base.bin",out.c_str());
        FILE* f=std::fopen(path,"wb");if(!f)return;
        for(const auto* g:regions){
            const auto it=base.find(g->base);if(it==base.end())continue;
            const std::uint32_t h[2]{g->base,std::uint32_t(it->second.size())};std::fwrite(h,4,2,f);std::fwrite(it->second.data(),1,it->second.size(),f);}
        std::fclose(f);}
    std::snprintf(path,sizeof path,"%s/%06X.state",out.c_str(),pc);
    FILE* f=std::fopen(path,"wb");if(!f)return;
    const std::uint32_t h[4]{pc,ecx,std::uint32_t(n),sp};std::fwrite(h,4,4,f);
    for(std::size_t i=0;i<n;++i)std::fwrite(&args[i],4,1,f);
    for(const auto* g:regions){
        const auto it=base.find(g->base);
        for(std::size_t off=0;off<g->size;off+=0x1000u){
            const std::size_t len=std::min<std::size_t>(0x1000u,g->size-off);
            if(it!=base.end()&&it->second.size()==g->size&&std::memcmp(it->second.data()+off,g->data+off,len)==0)continue;
            const std::uint32_t p[2]{g->base+std::uint32_t(off),std::uint32_t(len)};std::fwrite(p,4,2,f);std::fwrite(g->data+off,1,len,f);}}
    std::fclose(f);
}
#include "platform/pc_network_native.inc"
// OR2_NET_DIFFTEST=pc,pc,... (hex, host check): each native network function against its
// translated original, on random cases: ECX and pointer arguments in a random scratch block
// of the guest heap, every writable byte of the network memory and EAX compared. A case where
// both fault is skipped; one faulting is a mismatch. Prints one "[netdiff]" line per function.
void net_difftest(NativeRuntimeContext& c){
    const char* list=std::getenv("OR2_NET_DIFFTEST");
    if(!list)return;
    enhancements::tweaks_all_off();   // compared with the original: every port enhancement off
    auto& s=state(c);
    map_state(c,s);
    auto& m=s.memory;
    const std::uint32_t scratch=s.heap->alloc(0x4000u);
    if(!scratch){std::fprintf(stderr,"[netdiff] no scratch block\n");return;}
    TranslatedModule module{network_functions,network_pops(),{},nullptr,nullptr,nullptr,network_code_data};
    module.fs_base=TibBase;module.crt_random=&c.event_function36.pc_crt_random_state;
    const PcRaceService service=[&](const PcRaceCall& k){return network_external(c,s,k);};
    module.special=[&](or2x86::Cpu& cpu,std::uint32_t target)->bool{
        if(target>=ThunkBase&&target<ThunkBase+IatWords*4u)return winsock(s,cpu,(target-ThunkBase)/4u);
        if(target==0x582e70u){   // CRT floor(double) in ST0 (SSE2 code): the references' callee (55A370)
            const std::uint64_t b=std::uint64_t(translated_arg(cpu,0))|std::uint64_t(translated_arg(cpu,1))<<32;double d;std::memcpy(&d,&b,8);
            cpu.fpu.push(or2x86::xv(std::floor(d)));translated_return(cpu,cpu.eax,0);return true;}
        if(target==0x5832d8u){   // CRT frexp(double, int*) in ST0: the references' callee (55A6D0)
            const std::uint64_t b=std::uint64_t(translated_arg(cpu,0))|std::uint64_t(translated_arg(cpu,1))<<32;double d;std::memcpy(&d,&b,8);
            int e=0;const double r=std::isfinite(d)?std::frexp(d,&e):d;m.put32(translated_arg(cpu,2),std::uint32_t(e));
            cpu.fpu.push(or2x86::xv(r));translated_return(cpu,cpu.eax,0);return true;}
        if(target>=SystemThunkBase&&target<SystemThunkBase+SystemIatWords*4u)return system_import(s,cpu,(target-SystemThunkBase)/4u);
        return false;};
    TranslatedModule refmod=module;refmod.functions=netref_function_table;refmod.code_data=netref_code_data_table;refmod.next=&module;refmod.pops=netref_pops_table?netref_pops_table:bulk_pops_table();   // netref_pops_table: bulk_pops plus the jump- and vtable-only network functions
    // The bulk / netref references' other callees: native when ported (checked on their own), else as the network code's.
    const PcRaceService ref_service=[&](const PcRaceCall& k){std::uint32_t eax=k.eax;   // EAX in: a native case that leaves EAX keeps the caller's
        if(network_native(c,s,k.pc,k.ecx,k.args.data(),k.argc,eax))return eax;
        return network_external(c,s,k);};
    struct Snap{std::vector<std::pair<std::uint8_t*,std::vector<std::uint8_t>>> r;};
    auto snap=[&]{Snap v;std::vector<const std::uint8_t*> seen;
        for(const auto& g:m.regions()){if(!g.writable||g.base==NativeStackBase||g.base==0x0ef90000u||std::find(seen.begin(),seen.end(),g.data)!=seen.end())continue;   // not the native code's scratch locals (its own and the bulk ports' 0EF90000)
            seen.push_back(g.data);v.r.push_back({g.data,std::vector<std::uint8_t>(g.data,g.data+g.size)});}
        return v;};
    auto load=[&](const Snap& v){for(const auto& [p,b]:v.r)std::memcpy(p,b.data(),b.size());};
    std::uint32_t rng=0x12345678u;auto next=[&]{rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;};
    // The shared time / random sources (State::difftest) and the socket table: each run starts from
    // the same clock, random state and sockets (the handles the game stores are table indexes);
    // sockets a run opened are closed before the next run.
    s.difftest=true;
    struct DifftestOff{State& s;~DifftestOff(){s.difftest=false;}} difftest_off{s};
    auto restore_sockets=[&](const std::array<VirtualSocket,16>& before){
        for(std::size_t k=0;k<s.sockets.size();++k){const auto& v=s.sockets[k];
            if(v.used&&v.fd>=0&&!(before[k].used&&before[k].fd==v.fd)&&s.platform.close)s.platform.close(v.fd);}
        s.sockets=before;};
    // OR2_NET_DIFFTEST_EAX=file of "PC dead|al" lines (work/decomp/verify/eax_dead.py: how much of
    // the function's EAX the EXE's callers read): EAX not compared (dead) or its low byte only (al).
    // OR2_NET_DIFFTEST_STATES=dir (OR2_NET_CAPTURE's real states): a function with a dir/<PC>.state
    // runs its trials from it (base.bin plus its pages, its ECX, arguments and native stack
    // pointer) instead of random memory; further trials mutate its arguments and its object (+0..3FF).
    const char* states_dir=std::getenv("OR2_NET_DIFFTEST_STATES");
    std::vector<std::pair<std::uint32_t,std::vector<std::uint8_t>>> state_base;
    auto read_pages=[](FILE* f,std::vector<std::pair<std::uint32_t,std::vector<std::uint8_t>>>& out){
        std::uint32_t p[2];
        while(std::fread(p,4,2,f)==2){std::vector<std::uint8_t> b(p[1]);if(std::fread(b.data(),1,b.size(),f)!=b.size())break;out.push_back({p[0],std::move(b)});}};
    if(states_dir){char path[512];std::snprintf(path,sizeof path,"%s/base.bin",states_dir);
        if(FILE* f=std::fopen(path,"rb")){read_pages(f,state_base);std::fclose(f);}}
    auto apply_pages=[&](const std::vector<std::pair<std::uint32_t,std::vector<std::uint8_t>>>& v){
        for(const auto& [at,b]:v)if(m.mapped(at,std::uint32_t(b.size())))std::memcpy(m.at(at,b.size(),true),b.data(),b.size());};
    std::map<std::uint32_t,char> eax_width;
    if(const char* f=std::getenv("OR2_NET_DIFFTEST_EAX"))if(FILE* fp=std::fopen(f,"r")){
        char line[128];
        while(std::fgets(line,sizeof line,fp)){unsigned a=0;char v[16]{};
            if(std::sscanf(line,"%x %15s",&a,v)==2&&(!std::strcmp(v,"dead")||!std::strcmp(v,"al")))eax_width[a]=v[0];}
        std::fclose(fp);}
    for(const char* q=list;*q;){
        char* e;const std::uint32_t pc=std::uint32_t(std::strtoul(q,&e,16));if(e==q)break;q=*e?e+1:e;
        // The reference: the network set, else the bulk set or the check-only netref set (their network calls go to the network set).
        // OR2_NET_DIFFTEST_EQCOV: the coverage reference (netcov, built as netref with its TRCOV block
        // hooks) first, for every function it translates.
        const bool cov_ref=std::getenv("OR2_NET_DIFFTEST_EQCOV")&&netref_function_table&&translated_has(refmod,pc);
        const bool bulk=!cov_ref&&!translated_has(module,pc)&&bulk_translated(pc);
        const bool ref=cov_ref||(!bulk&&!translated_has(module,pc)&&netref_function_table&&translated_has(refmod,pc));
        if(!bulk&&!ref&&!translated_has(module,pc)){std::fprintf(stderr,"[netdiff] %06X not translated\n",pc);continue;}
        unsigned same=0,diff=0,skipped=0,eax_only=0,fault_same=0,eax_unread=0,eax_stack=0;std::string first,eax_first;
        const auto width_it=eax_width.find(pc);const char width=width_it==eax_width.end()?0:width_it->second;
        std::map<std::uint32_t,std::uint32_t> saved_ptrs;
        // Methods of a screen object that fault on random memory (their UI resources hold random
        // sprite handles): ECX is a real object, allocated and built by its constructor once
        // (the native one) before the trials; the arguments stay random.
        static constexpr struct {std::uint32_t pc,size,ctor;} Built[]{
            {0x4c8140u,0x1f10u,0x4c8030u},{0x4c8710u,0x1f10u,0x4c8030u}};   // the guest room (screen 13, factory 441750)
        struct Captured{bool have{};std::uint32_t ecx{},sp{};std::vector<std::uint32_t> args;std::vector<std::pair<std::uint32_t,std::vector<std::uint8_t>>> pages;} cap;
        if(states_dir&&!state_base.empty()){char path[512];std::snprintf(path,sizeof path,"%s/%06X.state",states_dir,pc);
            if(FILE* f=std::fopen(path,"rb")){std::uint32_t h[4];
                if(std::fread(h,4,4,f)==4&&h[0]==pc&&h[2]<=16u){cap.ecx=h[1];cap.sp=h[3];cap.args.resize(h[2]);
                    if(std::fread(cap.args.data(),4,h[2],f)==h[2]){read_pages(f,cap.pages);cap.have=true;}}
                std::fclose(f);}}
        std::uint32_t self=cap.have?cap.ecx:scratch;
        for(const auto& b:Built)if(b.pc==pc&&!cap.have){
            const std::uint32_t o=s.heap->alloc(b.size);std::uint32_t r=0;
            try{if(o&&network_native(c,s,b.ctor,o,nullptr,0,r))self=o;}catch(const std::exception&){OR2_PORT_FAULT();}
            if(self==scratch&&o)s.heap->free(o);
            if(std::getenv("OR2_NET_DIFFTEST_WHY"))std::fprintf(stderr,"[netdiff]   %06X object %08X (%s)\n",pc,self,self==scratch?"constructor failed":"built");}
        // A trial's input: the seed of its random memory (scratch, the PTRS globals, the clock and
        // random sources), its arguments and dword patches over the scratch memory. The first 64
        // trials are fresh random inputs; with OR2_NET_DIFFTEST_EQCOV the further trials
        // (OR2_NET_DIFFTEST_TRIALS, default 512) mutate the inputs that reached new original blocks
        // (coverage-guided). The blocks of the equal trials are written to EQCOV/<pc>.hits.
        struct Input{std::uint32_t seed{};std::vector<std::uint32_t> args;std::vector<std::pair<std::uint32_t,std::uint32_t>> patches;};
        std::vector<Input> corpus;std::set<std::uint32_t> seen_blocks,eq_blocks;
        const char* eqcov=std::getenv("OR2_NET_DIFFTEST_EQCOV");
        const unsigned trials=eqcov?unsigned(std::strtoul(std::getenv("OR2_NET_DIFFTEST_TRIALS")?std::getenv("OR2_NET_DIFFTEST_TRIALS"):"512",nullptr,10)):64u;
        std::uint32_t pops=bulk_callee_pops(pc);   // RET n: the exact argument count (else cdecl: six)
        for(const auto* p=netref_pops_table;!pops&&p&&p->pc;++p)if(p->pc==pc)pops=p->bytes;
        auto interesting=[&]{static constexpr std::uint32_t V[]{0u,1u,2u,3u,4u,8u,0x10u,0x40u,0x7fu,0x80u,0xffu,0x100u,0xffffu,0x7fffffffu,0x80000000u,0xffffffffu};
            const auto r=next()%4u;return r==0?V[next()%16u]:r==1?scratch+(next()&0x3ff0u):r==2?next()&0xffu:next();};
        for(unsigned k=0;k<trials;++k){
            Input in;
            if(k<64u||corpus.empty())in.seed=next();
            else{in=corpus[next()%corpus.size()];   // a mutation of an input that found new blocks
                switch(next()%5u){
                case 0:if(!in.args.empty())in.args[next()%in.args.size()]=interesting();break;
                case 1:case 2:in.patches.push_back({(next()&0x3ffcu),interesting()});break;
                case 3:for(int i=0;i<4;++i)in.patches.push_back({(next()&0x3ffcu),interesting()});break;
                default:in.seed=next();break;}}
            std::uint32_t trng=in.seed|1u;auto tnext=[&]{trng^=trng<<13;trng^=trng>>17;trng^=trng<<5;return trng;};
            std::vector<std::uint32_t> args(pops?pops/4u:6u);
            if(cap.have){   // the captured state; its arguments (the first trial exact), patches over its object
                apply_pages(state_base);apply_pages(cap.pages);
                args=cap.args;if(args.size()<(pops?pops/4u:args.size()))args.resize(pops/4u,0);
                if(in.args.size()==args.size())args=in.args;else in.args=args;
                if(self)for(const auto& [off,v]:in.patches)if(m.mapped(self+(off&0x3fcu),4))m.put32(self+(off&0x3fcu),v);}
            else{
            for(std::uint32_t i=0;i<0x4000u;i+=4)m.put32(scratch+i,(tnext()&3u)?tnext()&0xffu:scratch+(tnext()&0x3ff0u));
            for(auto& v:args){const auto r=tnext()%4u;v=r==0?tnext()&7u:r==1?scratch+(tnext()&0x3ff0u):r==2?tnext()&0xffffu:tnext();}
            if(in.args.size()==args.size())args=in.args;else in.args=args;
            for(const auto& [off,v]:in.patches)m.put32(scratch+off,v);}
            if(pc==0x55a650u&&args.size()>=4u){   // Vorbis floor0 inverse2: a plausible block (vb +1C W, +40 setup with the block sizes), look (ln, order, empty maps, info: rate, dB range) and LSP memo
                const std::uint32_t vb=scratch,vd=scratch+0x100u,vi=scratch+0x140u,ci=scratch+0x180u,look=scratch+0x200u,maps=scratch+0x240u,info=scratch+0x280u,memo=scratch+0x400u,out=scratch+0x1000u;
                const std::uint32_t order=4u+(tnext()%28u);
                m.put32(vb+0x1cu,k&1u);m.put32(vb+0x40u,vd);m.put32(vd+4u,vi);m.put32(vi+0x1cu,ci);
                m.put32(ci,0x40u<<(tnext()%3u));m.put32(ci+4u,0x200u<<(tnext()%3u));
                m.put32(look,0x40u+(tnext()%0xc0u));m.put32(look+4u,order);m.put32(look+8u,maps);m.put32(maps,0);m.put32(maps+4u,0);m.put32(look+0x14u,info);
                m.put32(info+4u,(tnext()&1u)?44100u:22050u);m.put32(info+0x10u,0x40u+(tnext()%0x40u));
                float lsp=0.f;for(std::uint32_t i=0;i<order;++i){lsp+=0.02f+float(tnext()%1000u)*(2.9f/1000.f)/float(order);m.putf(memo+i*4u,lsp);}
                m.putf(memo+order*4u,float(tnext()%2000u)/10.f);
                args[0]=vb;args[1]=look;args[2]=(k%4u)?memo:0u;args[3]=out;}
            // OR2_NET_DIFFTEST_PTRS: global pointers (hex list, e.g. the online manager 98A6FC) aimed at
            // random scratch for these runs, so code behind them is reached; restored after the function.
            for(const char* g=cap.have?nullptr:std::getenv("OR2_NET_DIFFTEST_PTRS");g&&*g;){char* ge;const std::uint32_t at=std::uint32_t(std::strtoul(g,&ge,16));if(ge==g)break;g=*ge?ge+1:ge;
                if(!saved_ptrs.count(at))saved_ptrs[at]=m.u32(at);m.put32(at,scratch+0x2000u+(tnext()&0x1ff0u));}
            const Snap s0=snap();const GuestHeap h0=*s.heap;const auto su0=s.strings_used;   // the heap block lists and the text pool position too (their bytes are regions)
            const auto r0=c.event_function36.pc_crt_random_state;
            const FrontendSprites sprites0=c.event_function36.frontend_sprites;   // the UI handles (465860) the frontend calls hand out
            const std::uint64_t clock0=0x100000000ull+std::uint64_t(tnext())*1000u;const std::uint32_t random0=tnext()|1u;
            const auto sockets0=s.sockets;
            const auto threads0=s.threads;   // the thread table (CreateThread handles are its indexes)
            s.difftest_clock=clock0;s.difftest_random=random0;
            std::uint32_t et=0,en=0;bool ft=false,fn=false;std::string xt,xn;
            if(eqcov)or2x86::tr_coverage_trial_begin();
            translated_clear_stack_next();   // the same zeroed stack words as the native frames
            // a captured state: every native frame of both runs (the translated side's native callees
            // too) below the captured caller's frames
            const std::uint32_t sp_trial=N::sp();
            struct SpTrial{std::uint32_t v;~SpTrial(){N::sp()=v;}} sp_trial_back{sp_trial};
            if(cap.have&&cap.sp>NativeStackBase&&cap.sp<=NativeStackBase+NativeStackSize)N::sp()=cap.sp;
            // A captured state's callers' frames (the native scratch stack above its pointer, where
            // objects passed by address live): snap() leaves the native stack out, so they are kept
            // here as both runs start (patches included), put back for the native run and compared.
            const bool frames=cap.have&&cap.sp>NativeStackBase&&cap.sp<NativeStackBase+NativeStackSize;
            const std::uint32_t frames_len=frames?NativeStackBase+NativeStackSize-cap.sp:0u;
            auto frames_now=[&]{if(!frames)return std::vector<std::uint8_t>{};const std::uint8_t* p=m.at(cap.sp,frames_len,false);return std::vector<std::uint8_t>(p,p+frames_len);};
            const std::vector<std::uint8_t> frames_0=frames_now();
            {struct Depth{unsigned& d;explicit Depth(unsigned& x):d(x){++d;}~Depth(){--d;}} depth{s.depth};
             try{if(bulk){PcRaceCall k{};k.pc=pc;k.ecx=self;k.argc=std::uint32_t(args.size());for(std::size_t i=0;i<args.size()&&i<k.args.size();++i)k.args[i]=args[i];
                     et=bulk_call(m,ref_service,k,nullptr,&c.event_function36.pc_crt_random_state,&module);}
                 else et=translated_call_list(m,ref?ref_service:service,ref?refmod:module,pc,TranslatedRegisters{0,self,0,0,0,0},args);}catch(const std::exception& x){OR2_PORT_FAULT();ft=true;xt=x.what();if(std::getenv("OR2_NET_DIFFTEST_WHY"))std::fprintf(stderr,"[netdiff]   %06X translated: %s\n",pc,x.what());}}
            const std::vector<std::uint32_t> hits=eqcov?or2x86::tr_coverage_trial_take():std::vector<std::uint32_t>{};
            // A function returning in ST0 (translated_returns_st0): the native call protocol carries
            // ST0 as float bits in EAX, so the original's ST0 is what EAX is compared with.
            if(!ft&&translated_returns_st0(pc))et=translated_last_st0();
            if(eqcov){bool fresh=false;for(const auto b:hits)fresh|=seen_blocks.insert(b).second;if(fresh&&corpus.size()<4096u)corpus.push_back(in);}
            const Snap s1=snap();load(s0);*s.heap=h0;s.strings_used=su0;load(s0);c.event_function36.pc_crt_random_state=r0;
            restore_sockets(sockets0);s.difftest_clock=clock0;s.difftest_random=random0;
            c.event_function36.frontend_sprites=sprites0;s.threads=threads0;
            const std::vector<std::uint8_t> frames_t=frames_now();
            if(frames)std::memcpy(m.at(cap.sp,frames_len,true),frames_0.data(),frames_len);
            {struct Depth{unsigned& d;explicit Depth(unsigned& x):d(x){++d;}~Depth(){--d;}} depth{s.depth};
             const std::uint32_t sp0=N::sp();if(cap.have&&cap.sp>NativeStackBase&&cap.sp<=NativeStackBase+NativeStackSize)N::sp()=cap.sp;   // below the captured caller's frames
             struct SpBack{std::uint32_t v;~SpBack(){N::sp()=v;}} sp_back{sp0};
             try{if(!network_native(c,s,pc,self,args.data(),args.size(),en)){std::fprintf(stderr,"[netdiff] %06X not native\n",pc);load(s0);goto next_pc;}}
             catch(const std::exception& x){OR2_PORT_FAULT();fn=true;xn=x.what();if(std::getenv("OR2_NET_DIFFTEST_WHY"))std::fprintf(stderr,"[netdiff]   %06X native: %s\n",pc,x.what());}}
            {const std::vector<std::uint8_t> frames_n=frames_now();
             const Snap s2=snap();*s.heap=h0;s.strings_used=su0;load(s0);c.event_function36.pc_crt_random_state=r0;
             restore_sockets(sockets0);
             c.event_function36.frontend_sprites=sprites0;s.threads=threads0;
             if(ft&&fn&&xt!=xn){++skipped;continue;}   // both fault the same way: the memory up to the fault is still compared
             bool ok=ft==fn;std::string why=ok?"":(ft?"translated faults":"native faults");
             for(std::size_t r=0;ok&&r<s1.r.size()&&r<s2.r.size();++r){
                 const auto& x=s1.r[r].second;const auto& y=s2.r[r].second;
                 if(ft&&fn){bool tib=false;for(const auto& g:m.regions())if(g.data==s1.r[r].first){tib=g.base==TibBase;break;}if(tib)continue;}   // a fault leaves the translated SEH frame linked
                 for(std::size_t i=0;i<x.size()&&i<y.size();++i)if(x[i]!=y[i]){ok=false;char t[64];
                     std::uint32_t base=0;for(const auto& g:m.regions())if(g.data==s1.r[r].first){base=g.base;break;}
                     std::snprintf(t,sizeof t,"byte %08X %02X/%02X",base+std::uint32_t(i),x[i],y[i]);why=t;if(std::getenv("OR2_NET_DIFFTEST_WHY")){std::fprintf(stderr,"[netdiff]   %06X diff at %08X:",pc,base+std::uint32_t(i));for(std::size_t j=i&~std::size_t(15);j<(i&~std::size_t(15))+32&&j<x.size();++j)std::fprintf(stderr," %02X/%02X",x[j],y[j]);std::fputc(10,stderr);}break;}
             }
             if(ok&&!(ft&&fn))for(std::size_t i=0;i<frames_t.size()&&i<frames_n.size();++i)if(frames_t[i]!=frames_n[i]){   // the callers' frames of a captured state
                 ok=false;char t[64];std::snprintf(t,sizeof t,"byte %08X %02X/%02X (a caller's frame)",cap.sp+std::uint32_t(i),frames_t[i],frames_n[i]);why=t;break;}
             if(ok&&ft&&fn){++skipped;++fault_same;}
             else if(ok&&et!=en&&(width=='d'||(width=='a'&&(et&0xffu)==(en&0xffu)))){++same;++eax_unread;eq_blocks.insert(hits.begin(),hits.end());}   // the callers never read these bits
             // EAX left holding an address in a (dead) stack frame, possibly with AL set over it:
             // the two runs have different stacks (translated 0FF00000.., native frames at
             // NativeStackBase), so EAX is compared as "a stack address" on each side, with its two
             // low bits exact (a flag in AL, or the offset of a byte buffer within its dword).
             else if(ok&&et!=en&&(et&3u)==(en&3u)&&et>=TranslatedStackBase&&et<TranslatedStackBase+TranslatedStackSize
                     &&en>=NativeStackBase&&en<NativeStackBase+NativeStackSize){++same;++eax_stack;eq_blocks.insert(hits.begin(),hits.end());}
             else if(ok&&et!=en){++eax_only;if(eax_first.empty()){char t[48];std::snprintf(t,sizeof t,"eax %08X/%08X",et,en);eax_first=t;}}
             else if(ok){++same;eq_blocks.insert(hits.begin(),hits.end());}else{++diff;if(first.empty())first=why;}}
        }
        for(const auto& [at,v]:saved_ptrs)m.put32(at,v);
        if(self!=scratch)s.heap->free(self);
        if(eqcov){char path[512];std::snprintf(path,sizeof path,"%s/%06X.hits",eqcov,pc);
            if(FILE* f=std::fopen(path,"w")){
                std::fprintf(f,"# %06X trials %u same %u diff %u eax-only %u skipped %u corpus %zu blocks seen %zu equal %zu\n",pc,trials,same,diff,eax_only,skipped,corpus.size(),seen_blocks.size(),eq_blocks.size());
                for(const auto b:eq_blocks)std::fprintf(f,"%06X\n",unsigned(b));
                std::fprintf(f,"# seen\n");
                for(const auto b:seen_blocks)if(!eq_blocks.count(b))std::fprintf(f,"-%06X\n",unsigned(b));
                std::fclose(f);}}
        std::fprintf(stderr,"[netdiff] %06X same %u diff %u eax-only %u skipped %u%s%s%s%s%s%s\n",pc,same,diff,eax_only,skipped,
            ((fault_same?" (fault-same "+std::to_string(fault_same)+")":std::string())+(eax_unread?" (eax unread "+std::to_string(eax_unread)+")":std::string())+(eax_stack?" (eax stack address "+std::to_string(eax_stack)+")":std::string())).c_str(),
            first.empty()?"":" first: ",first.c_str(),eax_first.empty()?"":" eax: ",eax_first.c_str(),cap.have?" (state)":"");
        next_pc:;
    }
}
}
void native_network_map_shared(NativeRuntimeContext& c,PcRaceMemory& m){
    (void)state(c);
    native_network_map_shared(m);
}
void native_network_map_shared(PcRaceMemory& m){
    auto& s=state();if(!s.mapped)return;
    static constexpr struct {std::uint32_t base,size;} Shared[]{
        {0x7dd139u,0x7de418u-0x7dd139u},   // the players' car states (7DD140 + slot * 0x104..)
        {0x7e0418u,0x7f1840u-0x7e0418u},   // the received position history (7EE240 + player * 0x900..)
        {0x850b00u,0x40u},                 // the race start state (4F5320 / 4F53B0 / 4F5380)
        {0x7f9460u,0x200u},                // the LAN race manager 7F9460
        {0x7d688cu,0x7dd138u-0x7d688cu},   // start counters 7D68A4 / 7D68A8, sessions 7D68AC / 7D68B0 and the session objects 7D6958..
        {HeapBase,HeapSize}};              // the sessions' objects
    // Every network region inside a window, clipped, in the network memory's order (its overlays
    // keep their precedence).
    for(const auto& r:Shared)for(const auto& g:s.memory.regions()){
        const std::uint64_t lo=std::max<std::uint64_t>(g.base,r.base),hi=std::min<std::uint64_t>(std::uint64_t(g.base)+g.size,std::uint64_t(r.base)+r.size);
        if(lo>=hi)continue;
        if(g.writable)m.map(std::uint32_t(lo),g.data+(lo-g.base),std::size_t(hi-lo));
        else m.map_const(std::uint32_t(lo),g.data+(lo-g.base),std::size_t(hi-lo));
    }
}
// Platform layer: installs the host's sockets / DNS services.
void native_network_set_platform(PcNetworkPlatform p){
    auto& owners=store();owners.platform=std::move(p);
    owners.offline.platform=owners.platform;
    for(auto& entry:owners.contexts)entry.second->platform=owners.platform;
}
void native_network_release_context(NativeRuntimeContext& c){
    auto* owners=live_store;
    if(!owners)return;
    const auto found=owners->contexts.find(&c);
    if(found==owners->contexts.end())return;
    auto& s=*found->second;
    for(auto& socket:s.sockets){
        if(socket.used&&socket.fd>=0&&s.platform.close)s.platform.close(socket.fd);
    }
    // Never leave an accessor pointing at the erased arena. Other live
    // contexts retain their own mappings, guest allocations and sockets.
    if(owners->selected==&s)owners->selected=&owners->offline;
    owners->contexts.erase(found);
}
// Port enhancement: sets the online_server option's host (read at boot) for 5349B0's lookups.
void native_network_set_online_server(const std::string& host){online_server()=host;}
// 5349B0 (host lookup -> gethostbyname): the Demonware names (*.demonware.net: auth / lsg
// .outrun2.mmp, the stun servers) go to the replacement server when one is set (port
// enhancement); every other name, and every name without one, as asked.
std::string native_network_host_name(const std::string& name){
    static const std::string suffix=".demonware.net";
    const auto& host=online_server();
    if(host.empty()||name.size()<suffix.size()||name.compare(name.size()-suffix.size(),suffix.size(),suffix)!=0)return name;
    return host;
}
// Platform layer: failure counters of the network runtime (diagnostic).
NativeNetworkStats& native_network_stats(){return state().stats;}
// Platform layer: native_network_invoke with a brace list.
bool native_network_invoke(NativeRuntimeContext& c,std::uint32_t pc,std::uint32_t ecx,std::initializer_list<std::uint32_t> args,std::uint32_t* eax){
    return native_network_invoke(c,pc,ecx,std::vector<std::uint32_t>(args),eax);
}
// The native network code over another runtime's memory m: the LAN race end, which maps the
// shared network regions (native_network_map_shared), runs its 491900 message buffers and 4F5320
// sends here. The calls leaving the network code go to that runtime's service. False when the
// function has no native code.
bool native_network_call_on(NativeRuntimeContext& c,PcRaceMemory& m,const PcRaceService& service,const PcRaceCall& k,std::uint32_t& eax){
    auto& s=state(c);
    if(!s.started)return false;
    struct Swap{State& s;PcRaceMemory* memory;const PcRaceService* service;std::size_t mark;PcRaceMemory& m;
        ~Swap(){s.override_memory=memory;s.override_service=service;m.release(mark);}}
        swap{s,s.override_memory,s.override_service,m.mark(),m};
    if(!m.mapped(NativeStackBase,4))m.map(NativeStackBase,s.native_stack.data(),s.native_stack.size());
    s.override_memory=&m;s.override_service=&service;
    const std::vector<std::uint32_t> args(k.args.begin(),k.args.begin()+std::min<std::size_t>(k.argc,k.args.size()));
    eax=k.eax;   // EAX in: a native case that leaves EAX keeps the caller's
    return network_native(c,s,k.pc,k.ecx,args.data(),args.size(),eax);
}
// The bulk fallback's network hook (bulk_set_network_hook): a ported network function a bulk port
// calls (the lobby objects' constructors, 438900, 48F8E0, the bd address helpers) runs natively
// over that runtime's memory, on the network runtime's last context. False: translate it.
bool network_bulk_hook(PcRaceMemory& m,const PcRaceService& service,const PcRaceCall& k,std::uint32_t& eax){
    auto& s=state();
    if(!s.started||!s.context)return false;
    if(&m==&s.memory||&m==s.override_memory){   // a bulk port the network code itself runs: its own services
        const std::vector<std::uint32_t> args(k.args.begin(),k.args.begin()+std::min<std::size_t>(k.argc,k.args.size()));
        eax=k.eax;
        return network_native(*s.context,s,k.pc,k.ecx,args.data(),args.size(),eax);}
    return native_network_call_on(*s.context,m,service,k,eax);
}
// Platform layer: calls PC function pc in the network runtime; false (and counted) on a failure.
bool native_network_invoke(NativeRuntimeContext& c,std::uint32_t pc,std::uint32_t ecx,const std::vector<std::uint32_t>& args,std::uint32_t* eax){
    (void)state(c);
    if(state().stats.failures>=8u||!state().started)return false;
    try{const auto v=run_list(c,pc,ecx,args);if(eax)*eax=v;return true;}
    catch(const PcRaceUnmapped& u){OR2_PORT_FAULT();char t[96];std::snprintf(t,sizeof t,"%06X: unmapped PC address %08X",pc,u.address);state().stats.last_error=t;}
    catch(const std::exception& e){OR2_PORT_FAULT();char t[16];std::snprintf(t,sizeof t,"%06X: ",pc);state().stats.last_error=t+std::string(e.what());}
    ++state().stats.failures;
    // Loud (once per message): the caller gets no result, and after 8 failures the whole layer stops.
    {static std::set<std::string> told;
     if(told.insert(state().stats.last_error).second||std::getenv("OR2_NET_DEBUG"))
         std::fprintf(stderr,"[net] call failed (%u of 8 before the layer stops): %s\n",state().stats.failures,state().stats.last_error.c_str());}
    driving::service_hole("native_network_invoke","a bridge for every callee of the PC it runs (the call failed)");
    return false;
}
// Platform layer: guest memory accessors for the frontend (0 / no-op when unmapped).
std::uint8_t native_network_u8(std::uint32_t address){
    auto& s=state();if(!s.mapped||!s.memory.mapped(address,1))return 0;
    return s.memory.u8(address);
}
// Platform layer: guest memory read.
std::uint32_t native_network_u32(std::uint32_t address){
    auto& s=state();if(!s.mapped||!s.memory.mapped(address,4))return 0;
    return s.memory.u32(address);
}
// Platform layer: guest memory write.
void native_network_put8(std::uint32_t address,std::uint8_t value){
    auto& s=state();if(s.mapped&&s.memory.mapped(address,1))s.memory.put8(address,value);
}
// Platform layer: a host view of guest bytes (screen objects).
std::uint8_t* native_network_view(std::uint32_t address,std::uint32_t size){
    auto& s=state();if(!s.mapped||!size||!s.memory.mapped(address,size))return nullptr;
    return s.memory.at(address,size,true);
}
// Platform layer: a guest C string.
std::string native_network_string(std::uint32_t address){
    auto& s=state();if(!s.mapped||!address)return {};
    try{return guest_string(s.memory,address);}catch(const std::exception&){OR2_PORT_FAULT();return {};}
}
// Platform layer: the guest's printf over a guest format string.
std::string native_network_format(std::uint32_t format,const std::uint32_t* args,std::size_t n){
    auto& s=state();if(!s.mapped||!format)return {};
    std::size_t next=0;
    return guest_format(s.memory,format,[&]{return next<n?args[next++]:0u;});
}
// Platform layer: the guest heap size of an allocation.
std::uint32_t native_network_size(std::uint32_t address){auto& s=state();return s.heap?s.heap->size_of(address):0u;}
// Platform layer: runs a screen factory (442xxx) in the network runtime.
std::uint32_t native_network_screen_create(NativeRuntimeContext& c,std::uint32_t factory){
    std::uint32_t object=0;
    return native_network_invoke(c,factory,0,{},&object)?object:0u;
}
// Platform layer: calls vtable slot `slot` of a network screen object.
bool native_network_screen_slot(NativeRuntimeContext& c,std::uint32_t object,std::uint32_t slot,std::uint32_t& result){
    auto& s=state(c);result=0;
    if(!s.mapped||!s.memory.mapped(object,4))return false;
    const auto vtable=s.memory.u32(object);
    if(!s.memory.mapped(vtable+slot,4))return false;
    const auto method=s.memory.u32(vtable+slot);
    // Slot 0 is the deleting destructor (argument 1: free the object).
    return slot==0?native_network_invoke(c,method,object,{1u},&result):native_network_invoke(c,method,object,{},&result);
}
// Platform layer: the network runtime is up and healthy.
bool native_network_mapped(){return state().mapped&&state().started&&state().stats.failures<8u;}
// Platform layer: guest memory write.
void native_network_put32(std::uint32_t address,std::uint32_t value){
    auto& s=state();if(s.mapped&&s.memory.mapped(address,4))s.memory.put32(address,value);
}
// Platform layer: guest string write.
void native_network_put_string(std::uint32_t address,const std::string& value){
    auto& s=state();if(!s.mapped||!s.memory.mapped(address,std::uint32_t(value.size()+1)))return;
    guest_put_string(s.memory,address,value);
}
bool native_network_tick_454670(NativeRuntimeContext& c){
    (void)state(c);
    if(state().stats.failures>=8u)return false;   // latched: the layer stops after repeated faults (reported once each)
    try{
        // 45ACB0 (startup, 417740): bd memory, the service lists, 494270(0) on 83612C (state 1: WSAStartup, sockets).
        if(!state().started){
            auto& s=state();
            auto platform=std::move(s.platform);s=State{};s.platform=std::move(platform);
            s.started=true;s.context=&c;
            bulk_set_network_hook(network_bulk_hook);
            // The C++ static initializers of the network objects (the __xc table 62EAE8..
            // 62F120, in its order): sessions 7D6958 / 7DCBE0 / 7DBDC8, 830BEC, the service
            // 83612C, 85B358 / 85DED8 and the LAN session chain 988DB4..98AB70.
            {auto& s=state();map_state(c,s);N(c,s).init_objects();}
            (void)run(c,0x45acb0u);
            if(std::getenv("OR2_NET_DEBUG"))std::fprintf(stderr,"[net] tiger self-test 536C70: %u (0 = the five vectors match)\n",run(c,0x536c70u));
        }
        (void)run(c,0x454670u);++state().stats.ticks;
        {   // Port enhancement: UPnP, server notifications and chat (online_extras): signed in [7D68BC], online name 830C20.
            auto& m=state().memory;std::string name;
            for(std::uint32_t k=0;k<16u;++k){const char ch=char(m.u8(0x830c20u+k));if(!ch)break;name+=ch;}
            enhancements::online_extras_tick(state().platform,online_server(),name,m.u8(0x7d68bcu)!=0u);
        }
        {static const bool count=std::getenv("OR2_TR_COUNT")!=nullptr;if(count&&state().stats.ticks%600u==0u)translated_count_dump();}   // the translated entries so far (every module), also for runs ended by a timeout
        if(state().stats.ticks==120u)net_difftest(c);   // OR2_NET_DIFFTEST (host check)
        if(std::getenv("OR2_NET_DEBUG")&&state().stats.ticks%60u==1u){auto& m=state().memory;
            const auto session=m.u32(0x7d68acu);
            std::fprintf(stderr,"[net] tick %u state %u ready %u sent %u received %u session %08X active %u host %u started %u lan %u/%u start %u/%u flags %X versus %u variant %u\n",state().stats.ticks,m.u32(0x836140u),m.u8(0x830c30u),
                state().stats.sent,state().stats.received,session,session?m.u8(session+5):0u,session?m.u8(session+7):0u,session?m.u8(session+8):0u,m.u32(0x830bf0u),m.u8(0x830c00u),
                m.u32(0x7d68a4u),m.u32(0x7d68a8u),m.u32(0x659944u),m.u32(0x8369c0u),m.u32(0x780258u));
            std::fprintf(stderr,"[net]   mode %u requested %u pending %u event4 %02X work4 %08X %08X\n",c.mode_state.current,c.mode_state.requested,c.mode_state.transition_pending,
                c.event_state.slots[4].flags,m.u32(0x780440u),m.u32(0x780444u));}
        return true;}
    catch(const PcRaceUnmapped& u){OR2_PORT_FAULT();char t[96];std::snprintf(t,sizeof t,"454670: unmapped PC address %08X",u.address);state().stats.last_error=t;}
    catch(const std::exception& e){OR2_PORT_FAULT();state().stats.last_error=std::string("454670: ")+e.what();}
    ++state().stats.failures;
    if(std::getenv("OR2_NET_DEBUG")){static std::string printed;if(printed!=state().stats.last_error){printed=state().stats.last_error;std::fprintf(stderr,"[net] %s\n",printed.c_str());}}
    return false;
}
}
