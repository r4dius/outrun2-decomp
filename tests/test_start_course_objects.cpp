// START must hand loaded placements and motions to the same AREA owner used in races.
#include "platform/native_runtime.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/retail_asset_store.hpp"
#include "system/exe_image.hpp"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <memory>
#include <stdexcept>
using namespace outrun::platform;
static unsigned checks;
static void check(bool ok,const char* text){++checks;if(!ok)throw std::runtime_error(text);}
static std::vector<std::uint8_t> inflate(const std::string& path){
    std::ifstream f(path,std::ios::binary);std::vector<std::uint8_t> raw{std::istreambuf_iterator<char>(f),{}},out;
    std::string error;check(retail_asset_inflate_sz(raw,out,&error),"Inflate genuine owned course object file");return out;
}
int main(int argc,char** argv){try{
    check(argc==2,"Provide owned PC game root");check(exe_image_autoload(),"Load hash-verified original tables");
    auto c=std::make_unique<NativeRuntimeContext>();auto& s=c->start_mode;
    s.scene_owner_object_files[0]=inflate(std::string(argv[1])+"/Stage/tuli/oso_cs_tuli.sz");
    s.scene_owner_object_files[1]=inflate(std::string(argv[1])+"/Stage/tuli/oso_dyn_cs_tuli_bin.sz");
    s.scene_owner_object_states={2,2};
    // Event setup records are native metadata; the placement functions come from the owned EXE.
    for(unsigned i=0;i<c->event_descriptors.size();++i)c->event_descriptors[i].descriptor_token=0x599808u+i*24u;
    c->event_functions[0x42].init_callback=0x4a9f80u;
    c->event_functions[0x42].ctrl_callback=0x4aa070u;
    std::uint32_t lane=0,result=~0u;
    check(native_start_owned_call(*c,0x4f0d10u,&lane,1,result)&&result==0,"START opens the ordinary first-stage lane");
    auto& o=native_race_area(*c);check(o.object_events_opened==24,"All 24 authored Tulip objects open at the start");
    for(unsigned i=0;i<13;++i)check(c->event_state.slots[0x20+i].init_callback==0x4a9f80u&&c->event_state.slots[0x20+i].ctrl_callback==0x4aa070u,"Each windmill receives its original rotating-object event");
    check(o.placements[0].handle!=0&&o.dynamics[0].payload!=0,"Both placements and motion data reach AREA");
    auto& m=native_race_area_memory(*c,nullptr,true);
    check(m.u32(o.placements[0].handle)==o.placements[0].handle-(unsigned(o.placements[0].image.size())-8u),"Placement handle points into retained owner storage");
    check(m.u32(o.dynamics[0].payload)==0u,"Tulip motion terminator stays null");
    s.scene_owner_object_files[1]=inflate(std::string(argv[1])+"/Stage/snow/oso_dyn_cs_snow_bin.sz");
    ++s.scene_owner_object_identities[1].payload_crc32;++c->completed_frames;
    auto& snow=native_race_area_memory(*c,nullptr,true);
    check(snow.u32(o.dynamics[0].payload)>o.dynamics[0].payload,"Genuine Snow Mountain motion pointers relocate into retained owner storage");
    const auto motions=o.dynamics[0].image;
    ++c->completed_frames;native_race_area_memory(*c,nullptr,true);
    check(o.dynamics[0].image==motions,"Later frames do not relocate motions twice");
    o.placements[0].token=0x123456u;
    ++c->completed_frames;native_race_area_memory(*c,nullptr,true);
    check(o.placements[0].token==0x123456u,"START does not overwrite a lane subsequently owned by AREA");
    check(s.scene_owner_object_files[0].size()>4&&s.scene_owner_object_files[1].size()>4,"The comparison used nonempty retail files");
    std::printf("start_course_objects: %u checks; 24 genuine placements, 13 windmills, retained relocated motions\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
