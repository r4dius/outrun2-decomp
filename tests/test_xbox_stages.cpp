// OutRun 2 Xbox bonus sections (enhancements/xbox_stages.hpp) from the player's data2.cvm: every file
// of the seven sections converts and is accepted by the port's own readers, and each section's slot
// descriptor (platform/xbox_course_slot.hpp) keeps the host's fields and takes the section's; the two
// junctions between sections convert and their ends are found by their token.
// Usage: test_xbox_stages <folder holding xbox/data2.cvm>
#include "enhancements/xbox_stages.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/course_collision_pack.hpp"
#include "platform/course_asset_pack.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/native_runtime.hpp"
#include "platform/xbox_course_slot.hpp"
#include "system/exe_image.hpp"
#include <array>
#include <memory>
#include "pc_pmt.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
using Bytes=std::vector<std::uint8_t>;
namespace x=outrun::enhancements;
namespace outrun::platform { std::uint32_t native_scene_owner_collision_43dba0(NativeRuntimeContext&,std::uint32_t,std::uint32_t); }
static unsigned checks;
static void check(bool ok,const std::string& m){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",m.c_str());std::exit(1);}}
static std::uint32_t u32(const Bytes& b,std::size_t o){std::uint32_t v=0;if(o+4<=b.size())std::memcpy(&v,b.data()+o,4);return v;}
int main(int argc,char** argv){
    check(argc==2,"Provide the folder holding xbox/data2.cvm");
    x::tweaks_load(std::string(argv[1])+"/options.ini");   // the launch folder (xbox/ beside it)
    check(x::xbox_stages_available(),"xbox/data2.cvm found and holds the bonus stages");
    unsigned models=0;
    for(int s=0;s<x::XboxSectionCount;++s){
        const std::string c=x::xbox_section_code(s);
        Bytes b;
        check(x::xbox_stage_file(s,x::XboxStageFile::Collision,b),c+" collision converts");
        outrun::platform::CourseCollisionPack pack;std::string error;
        check(outrun::platform::parse_pc_coli0200(b.data(),b.size(),pack,&error),c+" collision admitted: "+error);
        for(const auto k:{x::XboxStageFile::Sections,x::XboxStageFile::EnvironmentSections,x::XboxStageFile::Fog,x::XboxStageFile::Sun,x::XboxStageFile::Spline}){
            check(x::xbox_stage_file(s,k,b)&&b.size()>4&&u32(b,0)==b.size()-4,c+" sized file "+std::to_string(int(k)));
        }
        for(const auto k:{x::XboxStageFile::CourseModel,x::XboxStageFile::EnvironmentModel,x::XboxStageFile::SkyModel,x::XboxStageFile::ObjectModel}){
            const bool has=x::xbox_stage_file(s,k,b);
            if(k==x::XboxStageFile::ObjectModel){check(has==(c=="6A"||c=="7B"),c+" object model only for 6A and 7B");if(!has)continue;}
            check(has,c+" model "+std::to_string(int(k))+" converts");
            const auto view=outrun::assets::inspect_pc_pmt(outrun::assets::ByteView(b));
            check(!view.objects.empty(),c+" model "+std::to_string(int(k))+" has objects");
            ++models;
        }
        // The slot descriptor on a host made of markers: the host's fields stay, the section's come in.
        std::uint8_t host[0x98];for(unsigned i=0;i<0x98;i+=4){const std::uint32_t v=0xA0000000u|i;std::memcpy(host+i,&v,4);}
        Bytes d,route;
        check(x::xbox_stage_host_descriptor(s,host,0x0098D000u,d,route)&&d.size()==0x98,c+" slot descriptor");
        for(unsigned o:{0x00u,0x04u,0x08u,0x0Cu,0x10u,0x20u,0x24u,0x28u,0x2Cu,0x38u,0x44u,0x48u,0x4Cu,0x50u,0x54u,0x58u,0x60u,0x64u,0x68u,0x6Cu})
            check(u32(d,o)==(0xA0000000u|o),c+" host field kept "+std::to_string(o));
        check(u32(d,0x30)==0&&u32(d,0x34)==0&&u32(d,0x70)==0&&u32(d,0x78)==0,c+" no object lists");
        check(u32(d,0x74)==0x0098D000u,c+" route address");
        check(route.size()>=8&&route.size()%4==0&&route[route.size()-4]==0xFF&&route[route.size()-3]==0xFF,c+" route ends");
        check((u32(d,0x7C)>>16)==(u32(d,0x7C)&0xFFFFu)&&(u32(d,0x7C)&0xFFFFu)>0x40,c+" course length");
    }
    // The junctions between sections: collision, model, one end ahead of the start, the left one to the
    // left (BK_1Q) and the right one to the right (BK_1N).
    for(int j=0;j<x::XboxJunctionCount;++j){
        const std::string c=j==0?"BK_1N":"BK_1Q";
        Bytes b;
        check(x::xbox_junction_file(j,x::XboxJunctionFile::Collision,b),c+" collision converts");
        outrun::platform::CourseCollisionPack pack;std::string error;
        check(outrun::platform::parse_pc_coli0200(b.data(),b.size(),pack,&error),c+" collision admitted: "+error);
        check(x::xbox_junction_file(j,x::XboxJunctionFile::Model,b),c+" model converts");
        check(!outrun::assets::inspect_pc_pmt(outrun::assets::ByteView(b)).objects.empty(),c+" model has objects");
        ++models;
        float end[6];std::uint32_t length=0;
        check(x::xbox_junction_end(j,end,length),c+" end");
        check(end[2]<-500.f&&(j==0?end[0]>500.f:end[0]<-500.f)&&length>0x40&&length<0x1000,c+" end ahead on its side");
        check(x::xbox_junction_end_of(0x0098D800u)==nullptr,c+" no token before a course");
        x::xbox_junction_set_token(j,0x0098D800u+0x98u*unsigned(j),end);
        const float* e=x::xbox_junction_end_of(0x0098D800u+0x98u*unsigned(j));
        check(e&&std::memcmp(e,end,sizeof end)==0,c+" end by token");
        x::xbox_junction_set_token(j,0u,end);
    }
    // A junction's donor files read as the junction's, exact path only.
    x::xbox_stage_redirect_file("\\BK\\cs_BK_TULI_pmt.sz",0,x::XboxJunctionFile::Model);
    {   Bytes a,b;
        check(x::xbox_stage_redirect_read("BK/CS_BK_TULI_pmt.sz",a)&&x::xbox_junction_file(0,x::XboxJunctionFile::Model,b)&&a==b,"donor model redirected");
        check(!x::xbox_stage_redirect_read("BK/cs_BK_PALM_pmt.sz",a),"other BK files kept");
        x::xbox_stage_redirect_clear();
        check(!x::xbox_stage_redirect_read("BK/cs_BK_TULI_pmt.sz",a),"redirect cleared");}
    // Exercise both descriptor copies and reversible ownership across entire
    // courses, individual sections, repeated races and invalid selections.
    namespace pf=outrun::platform;
    check(pf::exe_image_autoload(),"owned PC executable available (OR2_EXE)");
    auto context=std::make_unique<pf::NativeRuntimeContext>();
    pf::CourseAssetPack course_pack;
    course_pack.descriptors.primary_count=66;
    course_pack.descriptors.secondary_count=77;
    course_pack.descriptors.world_resource_fields_present=true;
    for(unsigned i=0;i<66;++i){
        const auto token=pf::exe_image_u32(0x6A54E0u+4u*i);
        auto& bytes=course_pack.descriptors.storage[i];
        std::memcpy(bytes.data(),pf::exe_image_bytes(token,0x98),0x98);
        course_pack.descriptors.primary[i]={token,bytes.data(),bytes.size()};
    }
    for(unsigned i=0;i<77;++i)course_pack.descriptors.secondary_tokens[i]=pf::exe_image_u32(0x6A55E8u+4u*i);
    pf::RetailAssetStore retail;retail.root=argv[1];
    context->game_mode.course_retail=&retail;
    context->event_function36.retail_assets=&retail;
    pf::retail_asset_set_background_synchronous(true);
    std::array<Bytes,7> originals;
    std::array<std::uint32_t,3> secondary{};
    for(int i=0;i<7;++i){
        const auto host=pf::xbox_course_slot_host(i);
        const auto token=pf::exe_image_u32(0x6A54E0u+4u*unsigned(host));
        originals[i].assign(pf::exe_image_bytes(token,0x98),pf::exe_image_bytes(token,0x98)+0x98);
        std::memcpy(course_pack.descriptors.storage[host].data(),originals[i].data(),0x98);
    }
    for(unsigned i=0;i<3;++i){
        secondary[i]=pf::exe_image_u32(0x6A55E8u+4u*(72u+i));
        course_pack.descriptors.secondary_tokens[72u+i]=secondary[i];
    }
    context->game_mode.course_assets=&course_pack;
    const auto restored=[&]{
        check(!pf::xbox_course_slot_any()&&!pf::xbox_course_slot_records_active(),"normal course has no Xbox ownership");
        check(!x::xbox_goal_token(pf::ExePortAreaVa+0x800u+2u*0x98u),"normal course has no Xbox goal marker");
        for(int i=0;i<7;++i){
            const auto host=pf::xbox_course_slot_host(i);
            const auto token=pf::exe_image_u32(0x6A54E0u+4u*unsigned(host));
            check(std::memcmp(pf::exe_image_bytes(token,0x98),originals[i].data(),0x98)==0,"original image descriptor restored");
            check(std::memcmp(course_pack.descriptors.storage[host].data(),originals[i].data(),0x98)==0,"original pack descriptor restored");
        }
        for(unsigned i=0;i<3;++i){
            check(pf::exe_image_u32(0x6A55E8u+4u*(72u+i))==secondary[i],"original secondary image token restored");
            check(course_pack.descriptors.secondary_tokens[72u+i]==secondary[i],"original secondary pack token restored");
        }
        Bytes b;check(!x::xbox_stage_redirect_read("Stage/LAKE/cs_CS_LAKE_pmt.sz",b),"normal host reads are not redirected");
    };
    restored();
    for(const int selected:{0,0,1,1,0}){
        check(pf::xbox_course_slot_course(*context,selected),"whole Xbox course applies");
        check(pf::xbox_course_slot_any()&&pf::xbox_course_slot_records_active(),"whole course suppresses host records and ghosts");
        check(x::xbox_goal_token(pf::ExePortAreaVa+0x800u+2u*0x98u),"Xbox goal loads collision even without a backdrop");
        auto records=pf::xbox_course_slot_records(nullptr,"OutrunCourse");
        check(records.count==(selected==0?4:3),"complete section chain");
        const auto snapshot=Bytes(static_cast<const std::uint8_t*>(records.records),static_cast<const std::uint8_t*>(records.records)+records.bytes);
        check(pf::native_course_load_named(*context,"csc_data_2_ren","csc_data_2_ren_course",-1,0),"Time Attack named course loads");
        check(context->game_mode.course_runtime.active_count_7d33c4==records.count,"Time Attack uses bonus sections, not the fifteen host stages");
        for(unsigned j=0;j<2;++j){
            auto& selected_record=context->game_mode.course_runtime.selected_7d30a8;
            const auto token=pf::exe_image_u32(0x6A55E8u+4u*(72u+j));
            std::memcpy(selected_record.data()+0x18,&token,4);
            auto& start=context->start_mode;start.scene_owner_course_world.release_lane(1);
            start.scene_owner_collision_lane_state[1]=0;
            unsigned busy=1;
            for(unsigned attempt=0;busy&&attempt<8;++attempt)
                busy=pf::native_scene_owner_collision_43dba0(*context,pf::exe_image_u32(token+0x0C),1);
            check(!busy,"Xbox junction collision admitted through the actual owner");
            const auto& world=start.scene_owner_course_world;
            for(unsigned lane=2;lane<4;++lane){
                check(world.lane_loaded(lane),"Time Attack alternate collision root stays available");
                check(world.source_identity(lane).payload_crc32==world.source_identity(1).payload_crc32&&
                      world.source_identity(lane).path_token==world.source_identity(1).path_token,
                      "Time Attack alternatives follow the current junction, including right-to-left changes");
            }
        }
        check(pf::xbox_course_slot_course(*context,selected),"repeat course keeps ownership");
        auto repeat=pf::xbox_course_slot_records(nullptr,"OutrunCourse");
        check(Bytes(static_cast<const std::uint8_t*>(repeat.records),static_cast<const std::uint8_t*>(repeat.records)+repeat.bytes)==snapshot,"repeat course preserves its complete chain");
    }
    check(pf::xbox_course_slot_apply(*context,1u<<6),"whole course to individual section");
    check(pf::xbox_course_slot_any()&&!pf::xbox_course_slot_records_active(),"individual section suppresses host records");
    check(pf::xbox_course_slot_course(*context,-1),"individual section to normal course");restored();
    check(!pf::xbox_course_slot_apply(*context,1u<<7),"invalid section rejected");restored();
    check(pf::xbox_course_slot_course(*context,0),"bonus before invalid course");
    check(!pf::xbox_course_slot_course(*context,2),"invalid course rejects and restores the host");restored();
    check(pf::xbox_course_slot_course(*context,1),"bonus course after normal race");
    check(pf::xbox_course_slot_course(*context,-1),"bonus course to normal race");restored();
    std::printf("xbox stages: %u checks, %u models\n",checks,models);
    return 0;
}
