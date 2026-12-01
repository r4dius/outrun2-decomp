// The collision lanes' cumulative course-length offsets [780208 + lane * 4] (43DBA0, matching
// m4/course_load.cpp; read back by 43D4C0, e.g. the LAN cars' +25E in 457DB0). At a lane's
// load the original takes 43D470(other lane): the course section (CS) of that lane's last
// primary polygon ([780228][count - 1]), and slot 1 writes the offsets of lanes 1, 2 and 3.
// Synthetic COLI0200 roots: 8 primary polygons whose sections run 0,0,1,1,2,2,3,3 (last CS 3,
// polygon count - 1 = 7), and a second root of 6 polygons 0,0,1,1,2,2 (last CS 2).
#include "platform/course_world_runtime.hpp"
#include "platform/native_runtime.hpp"
#include "platform/pc_address_view.hpp"
#include "platform/race_traffic_runtime.hpp"
#include <memory>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <utility>
#include <vector>
using namespace outrun;
namespace {
unsigned checks{};
void require(bool value,const char* text){++checks;if(!value)throw std::runtime_error(text);}
void put16(std::vector<std::uint8_t>& b,std::size_t at,std::uint32_t v){b[at]=std::uint8_t(v);b[at+1]=std::uint8_t(v>>8);}
void put32(std::vector<std::uint8_t>& b,std::size_t at,std::uint32_t v){for(unsigned i=0;i<4;++i)b[at+i]=std::uint8_t(v>>(i*8));}
// A COLI0200 root of `sections.size()` primary polygons with those course sections.
std::vector<std::uint8_t> root(const std::vector<std::uint16_t>& sections){
    const unsigned n=unsigned(sections.size()),base=0x20040u;
    const unsigned s0=base,s1=s0+2u,s2=s1+n,s3=s2+64u*n,s4=s3+48u*n,s5=s4+n,s6=s5+2u*n,s7=s6+16u*n;
    std::vector<std::uint8_t> raw(4u+s7+4u*n);
    put32(raw,0,unsigned(raw.size()-4u));std::memcpy(raw.data()+4,"COLI0200",8);
    put32(raw,12,n);put32(raw,16,n);put32(raw,20,64);
    const unsigned sec[8]{s0,s1,s2,s3,s4,s5,s6,s7};
    for(unsigned i=0;i<8;++i)put32(raw,24+i*4,sec[i]);
    for(unsigned i=0;i<n;++i)put16(raw,4u+s5+i*2u,sections[i]);
    return raw;
}
bool admit(platform::CourseWorldRuntime& w,std::uint32_t lane,const std::vector<std::uint8_t>& raw){
    std::string error;return w.admit_lane(lane,raw.data(),raw.size(),{},&error);
}
}
int main(){
    try{
        const auto lane0=root({0,0,1,1,2,2,3,3}),lane1=root({0,0,1,1,2,2});
        platform::CourseWorldRuntime w;
        require(admit(w,0,lane0),"lane 0 admitted");
        for(std::uint32_t k=0;k<4;++k)require(w.length_offset(k)==0,"lane 0 alone: lane 1 has no root, 43D470(1) = 0, no offset");
        require(admit(w,1,lane1),"lane 1 admitted");
        // slot 1: [78020C] = [780210] = [780214] = [780208] + 43D470(0) + 1 = 0 + 3 + 1
        require(w.length_offset(1)==4,"lane 1 offset uses lane 0's last CS (3), not its polygon count - 1 (7)");
        require(w.length_offset(2)==4,"lane 2 offset follows lane 1");
        require(w.length_offset(3)==4,"lane 3 offset follows lane 1 (43DBA0 writes 780214 too)");
        require(w.length_offset(0)==0,"lane 0 offset unchanged by a lane 1 load");
        // slot 0 reloaded: [780208] = [78020C] + 43D470(1) + 1 = 4 + 2 + 1
        require(admit(w,0,lane0),"lane 0 reloaded");
        require(w.length_offset(0)==7,"lane 0 offset uses lane 1's last CS (2)");
        // a move keeps the offsets with the course (the copy already did)
        platform::CourseWorldRuntime moved(std::move(w));
        require(moved.length_offset(0)==7&&moved.length_offset(1)==4&&moved.length_offset(3)==4,"move keeps the length offsets");
        require(w.length_offset(0)==0&&w.length_offset(1)==0,"moved-from course has no offsets left");
        // 43DB00 releases a lane: its offset is cleared, the others stay
        moved.release_lane(1);
        require(moved.length_offset(1)==0&&moved.length_offset(0)==7,"release clears only the released lane");
        // Real traffic/request context: the championship group-6 replay used to
        // latch at its first polygon-root access (780110), despite loaded COLI.
        auto runtime=std::make_unique<platform::NativeRuntimeContext>();
        // The unit has no retail EXE. Install an explicit synthetic initializer;
        // real application initialization supplies this range from its own EXE.
        platform::PcExeRange* projection_range=nullptr;
        for(std::size_t i=0;i<platform::EmbeddedExeRangeCount;++i){auto& q=platform::EmbeddedExeRanges[i];
            if(q.base<=0x780030u&&std::uint64_t(q.base)+q.size>=0x780070u){projection_range=&q;break;}}
        require(projection_range!=nullptr,"projected sprite source range is declared");
        std::vector<std::uint8_t> projection_source(projection_range->size);
        const auto* saved_projection=projection_range->data;projection_range->data=projection_source.data();
        struct RestoreProjection{platform::PcExeRange& r;const std::uint8_t* p;~RestoreProjection(){r.data=p;}} restore_projection{*projection_range,saved_projection};
        runtime->game_mode.game_variant=5u; // the request/Heart Attack owner maps projected sprites
        auto& world=runtime->start_mode.scene_owner_course_world;
        auto verify=[&](bool loaded){
            bool called=false;
            require(platform::native_race_traffic_context_run(*runtime,[&](platform::PcRaceContext& ctx){
                called=true;
                const auto old_bias=ctx.m.u32(0x780068u);
                ctx.m.put32(0x780068u,0xbc23d70au);
                require(ctx.m.u32(0x780068u)==0xbc23d70au,"projected sprite depth matrix is writable in the real request context");
                ctx.m.put32(0x780068u,old_bias);

                for(const auto root:{0x780100u,0x780110u,0x780120u,0x780140u,
                                     0x7801e8u,0x7801f8u,0x780218u,0x780228u}){
                    const auto pointer=ctx.m.u32(root);
                    require((pointer!=0u)==loaded,"request collision root follows its loaded owner");
                    for(unsigned k=1;k<4;++k)require(ctx.m.u32(root+k*4u)==0u,"unloaded collision lanes have null roots");
                }
                if(loaded){
                    const auto tables=world.tables();
                    const auto& polygons=tables.courses[0].polygons;
                    require(std::memcmp(ctx.m.at(ctx.m.u32(0x780110u),polygons.size()),
                                        polygons.data(),polygons.size())==0,"request polygon bytes come from the current owner");
                }
            })&&called,"traffic/request context completes without latching");
        };
        verify(false);
        require(admit(world,0,lane0)&&world.set_transform(0,platform::course_world_identity_transform()),"request fixture loads collision owner");
        verify(true);
        world.release_lane(0);verify(false);
        require(admit(world,0,lane1)&&world.set_transform(0,platform::course_world_identity_transform()),"request fixture reloads a different collision owner");verify(true);
        world.reset();verify(false);

    }catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s (after %u checks)\n",e.what(),checks);return 1;}
    std::printf("course world offsets: %u checks passed\n",checks);
    return 0;
}
