#include "platform/race_area.hpp"
#include "platform/rob_motion.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <thread>
using outrun::platform::PcRaceMemory;
static unsigned checks{};
static void check(bool ok,const char* message){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
static void compare(PcRaceMemory& m,unsigned a,unsigned n){
    const auto& regions=m.regions();std::size_t owner=regions.size();bool valid=true;
    for(unsigned p=a;p<a+n;++p){std::size_t found=regions.size();
        for(std::size_t i=regions.size();i-->0;)if(p>=regions[i].base&&p-regions[i].base<regions[i].size){found=i;break;}
        if(p==a)owner=found;
        if(found==regions.size()||found!=owner){valid=false;break;}}
    check(m.mapped(a,n)==valid,"Overlapping intervals agree with byte ownership");
    if(valid){auto* expected=regions[owner].data+(a-regions[owner].base);
        check(m.at(a,n)==expected,"Shared table uses the current backing pointer");
        bool writable=true;try{check(m.at(a,n,true)==expected,"Writable lookup uses current backing pointer");}catch(const std::logic_error&){writable=false;}
        check(writable==regions[owner].writable,"Shared table uses current write permissions");}
}
static void boundaries(){
    unsigned char a[80]{},b[80]{},overlay[16]{};
    PcRaceMemory m;m.map(0x1000,a,64);m.map(0x1010,overlay,16);
    const auto initial_layout=m.layout_version();
    m.clear();m.map(0x1000,a,64);m.map(0x1010,overlay,16);
    check(m.layout_version()==initial_layout,"An identical remap retains layout identity");
    a[0]=99;check(m.layout_version()==initial_layout,"Mutable bytes do not invalidate region identity");
    PcRaceMemory other;other.map(0x1000,a,64);other.map(0x1010,overlay,16);
    check(other.layout_version()!=initial_layout,"Different owners cannot share a layout token accidentally");
    check(m.at(0x1000,4,true)==a,"First backing storage warms the table");
    m.clear();m.map_const(0x1000,b,64);m.map(0x1010,overlay,16);
    check(m.layout_version()!=initial_layout,"Backing storage and permissions invalidate layout identity");
    check(m.at(0x1000,4)==b,"Changed storage does not reuse a stale address");
    bool refused=false;try{m.at(0x1000,4,true);}catch(const std::logic_error&){refused=true;}
    check(refused,"Changed read-only mapping rejects writes after a cache hit");
    check(!m.mapped(0x100c,8),"A lookup cannot straddle an overlay boundary");
    const auto mark=m.mark();m.map(0x1000,a,8);check(m.at(0x1000,4,true)==a,"New temporary overlay takes priority");
    m.release(mark);check(m.at(0x1000,4)==b,"Removing an overlay restores the current base storage");
    m.release(1);check(m.at(0x1010,4)==b+16,"Removing a built mapping changes interval ownership");
    m.clear();m.map(0x1000,a,32);m.map_const(0x1000,b,64);check(m.at(0x1020,4)==b+32,"Changed region size rebuilds the layout");
    m.clear();m.map_const(0x1000,b,64);m.map(0x1000,a,32);check(m.at(0x1000,4,true)==a,"Region order remains part of the layout");
    m.clear();m.map(0xfffffff0u,a,32);check(m.at(0xfffffffcu,4)==a+12,"Region endpoints use 64-bit arithmetic");
    check(m.mapped(0x10,0)==false,"Zero-size lookup still checks a mapped endpoint");
}
static void randomized(){
    std::mt19937 random(0x2006);unsigned char storage[2][32][128]{};
    PcRaceMemory m;
    for(unsigned layout=0;layout<100;++layout){
        unsigned bases[32],sizes[32];for(unsigned i=0;i<32;++i){bases[i]=0x2000+(random()%96);sizes[i]=1+(random()%32);}
        for(unsigned backing=0;backing<2;++backing){m.clear();
            for(unsigned i=0;i<32;++i){if((i+backing)&1)m.map(bases[i],storage[backing][i],sizes[i]);else m.map_const(bases[i],storage[backing][i],sizes[i]);}
            for(unsigned i=0;i<100;++i)compare(m,0x2000+random()%128,1+random()%12);
            const auto mark=m.mark();for(unsigned i=0;i<10;++i)m.map(0x2030+i,storage[backing][i],16);
            for(unsigned i=0;i<40;++i)compare(m,0x2020+random()%64,1+random()%12);
            m.release(mark);for(unsigned i=0;i<40;++i)compare(m,0x2020+random()%64,1+random()%12);
        }
    }
}
static void benchmark(){
    constexpr unsigned layouts=64,regions=370,iterations=3000;
    std::vector<unsigned char> storage(layouts*regions*16);std::uint64_t sum=0;
    const auto begin=std::chrono::steady_clock::now();
    for(unsigned iteration=0;iteration<iterations;++iteration){PcRaceMemory m;
        const auto backing=(iteration%layouts)*regions*16;
        for(unsigned i=0;i<regions;++i)m.map(0x4000+i*32,storage.data()+backing+i*16,16);
        sum+=reinterpret_cast<std::uintptr_t>(m.at(0x4000+(iteration%regions)*32,4));}
    const auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-begin).count();
    std::printf("memory-layout-benchmark: regions=%u calls=%u CPU=%.6fms/call checksum=%llu\n",regions,iterations,double(ns)/iterations/1e6,(unsigned long long)sum);
}
// RobotHeap (580253 / 580BC2 of the race robots): races repeated in one
// session must reuse the freed blocks instead of exhausting the range
// (PS5 2026-10-14: flagman and rivals gone after a few RETRYs).
static void robot_heap_races(){
    outrun::platform::RobotHeap heap;
    const unsigned sizes[]={0x2c40,0x1a0,0x2c40,0x9c0};
    unsigned first[4]{};std::uint32_t high=0;
    for(unsigned race=0;race<200;++race){
        unsigned got[4]{};
        for(unsigned i=0;i<4;++i){got[i]=heap.malloc(sizes[i]);check(got[i]!=0,"Robot heap still answers after many races");
            check(heap.fresh==(race==0),"Only the first race adds blocks");}
        if(race==0){for(unsigned i=0;i<4;++i)first[i]=got[i];high=heap.next;}
        else for(unsigned i=0;i<4;++i)check(got[i]==first[i]||got[i]==first[i^2],"A race reuses the previous race's blocks");
        check(heap.next==high,"The range does not grow race after race");
        for(unsigned i=0;i<4;++i)heap.free(got[i]);
    }
    check(heap.blocks.size()==4&&heap.reused==199u*4u,"Four blocks serve every race");
    const auto a=heap.malloc(0x100);const auto b=heap.malloc(0x100);
    check(a!=b&&a&&b,"Live blocks never share an address");
}
int main(int argc,char** argv){if(argc==2&&std::strcmp(argv[1],"--benchmark")==0){benchmark();return 0;}
    boundaries();randomized();robot_heap_races();
    // Each worker reuses only its own tables; another thread's stale backing
    // pointers must never be consulted when the address layout is identical.
    bool valid[2]{};std::thread workers[2];
    for(unsigned i=0;i<2;++i)workers[i]=std::thread([&,i]{unsigned char bytes[64]{};PcRaceMemory m;
        m.map(0x7000,bytes,64);valid[i]=m.at(0x7000,4,true)==bytes;});
    for(auto& worker:workers)worker.join();check(valid[0]&&valid[1],"Layout caches remain thread-local");
    std::printf("race-memory: %u boundary, mapping and permission checks passed\n",checks);return 0;}
