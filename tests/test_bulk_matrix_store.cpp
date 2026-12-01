// Exercise the real bulk posture caller and TRAFFIC owner, then the matrix-store
// consumer. The source-only geometry uses the ordinary collision admission API.
#include "platform/native_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include "platform/bulk_fallback.hpp"
#include "platform/bulk_native.hpp"
#include "system/exe_image.hpp"
#include "driving/pc_x87.hpp"
#include "enhancements/tweaks.hpp"
#include "support/course_world_fixture.hpp"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
using namespace outrun;
namespace {
unsigned checks;
void require(bool value,const char* message){
    ++checks;if(!value)throw std::runtime_error(message);
}
constexpr unsigned Car=0x34200000,Shadow=Car+0x1000,Params=Car+0x2000,Wheels=Car+0x3000,Output=0x17005000;
void admit_world(platform::NativeRuntimeContext& c,testing::CourseWorldFixture& fixture){
    auto b=fixture.bytes();auto& owner=c.start_mode.scene_owner_course_world;
    for(unsigned lane=0;lane<4;++lane){
        auto q=b.sub(lane*4096,4096);q.putf(0x430,5);q.putf(0x434,5);
        constexpr unsigned begin=0x20040;
        const std::array<unsigned,8> sections{begin,begin+512,begin+516,begin+580,begin+628,begin+632,begin+634,begin+638};
        std::vector<unsigned char> bytes(4+sections[7]+4);
        driving::Bytes file(bytes.data(),bytes.size());
        file.put32(0,bytes.size()-4);std::memcpy(bytes.data()+4,"COLI0200",8);
        file.put32(12,1);file.put32(16,1);file.put32(20,64);
        for(unsigned i=0;i<8;++i)file.put32(24+i*4,sections[i]);
        std::memcpy(bytes.data()+68,fixture.grids[lane].data(),0x20000);
        for(auto entry:{std::array<unsigned,3>{0,0xc00,512},{1,0x180,1},{2,0x400,64},
                       {3,0x800,48},{5,0x200,2},{6,0x280,4}})
            std::memcpy(bytes.data()+4+sections[entry[0]],q.data()+entry[1],entry[2]);
        file.put32(4+sections[7],0xffffffff);
        std::string error;
        require(owner.admit_lane(lane,bytes.data(),bytes.size(),{},&error),"real collision admission");
    }
    for(unsigned group=0;group<2;++group){
        std::array<float,16> matrix;
        std::memcpy(matrix.data(),b.data()+0x4400+group*64,64);
        std::string error;
        require(owner.set_transform(group,matrix,&error),"declared geometry transform");
    }
    require(owner.query_ready(),"collision owner is ready through its API");
}
void run_case(unsigned index){
    auto fixture=std::make_unique<testing::CourseWorldFixture>(testing::make_course_world_fixture(0,21));
    testing::configure_world_boundary(*fixture,0,0);fixture->rebuild_grids();
    auto owner=std::make_unique<platform::NativeRuntimeContext>();admit_world(*owner,*fixture);
    owner->event_function36.car_select.race_prediction=fixture->prediction();
    std::array<unsigned char,0x1000> car;
    std::array<unsigned char,0x800> shadow;
    std::array<unsigned char,0xc00> params;
    std::array<unsigned char,4*0xf4> wheels;
    std::mt19937 random(0x503dd024u);
    for(auto& v:car)v=static_cast<unsigned char>(random());
    for(auto& v:shadow)v=static_cast<unsigned char>(random());
    for(auto& v:params)v=static_cast<unsigned char>(random());
    for(auto& v:wheels)v=static_cast<unsigned char>(random());
    driving::Bytes car_view(car.data(),car.size()),shadow_view(shadow.data(),shadow.size());
    driving::Bytes body(params.data(),params.size()),wheel(wheels.data(),wheels.size());
    testing::world_put_probe(car_view,0x14,{5,9,5});
    car_view.put16(0x2c,index&1?37:0);car_view.put16(0x2e,index&2?1234:0);
    car_view.put16(0x30,index&1?static_cast<unsigned short>(-64):0);
    car_view.put16(0x160,index&2?8191:0);car_view.put32(0x2b4,Params);
    shadow_view.put32(0x248,Wheels);shadow_view.putf(0x224,-.03125f);
    body.putf(0x260,-.25f);body.putf(0xb48,.35f);body.putf(0xb94,.45f);
    for(unsigned i=0;i<4;++i)wheel.putf(i*0xf4+8,.75f+.125f*i);
    std::array<unsigned char,64> output;output.fill(0xa5);
    const auto matrix=fixture->matrix();std::array<unsigned char,64> input_matrix;
    std::memcpy(input_matrix.data(),matrix.current().data(),64);
    const auto car_before=car;const auto params_before=params;
    unsigned external_store_calls=0,bulk_result=0,leaf_result=0;bool completed=false;
    const bool ok=platform::native_race_traffic_context_run(*owner,[&](platform::PcRaceContext& real){
        auto& memory=real.m;
        memory.map(Car,car.data(),car.size());memory.map(Shadow,shadow.data(),shadow.size());
        memory.map(Params,params.data(),params.size());memory.map(Wheels,wheels.data(),wheels.size());
        memory.map(Output,output.data(),output.size());
        for(unsigned at:{0x628254u,0x6281c0u,0x5e3034u})
            memory.map_const(at,platform::exe_image_bytes(at,4),4);
        real.matrices=fixture->matrix();
        platform::PcRaceService service=[&](const platform::PcRaceCall& call){
            if(call.pc==0x40a100)++external_store_calls;
            return real.service(call);
        };
        platform::PcRaceCall call{};call.pc=0x503dd0;call.argc=2;call.args[0]=Car;call.args[1]=Shadow;
        bulk_result=platform::bulk_call(memory,service,call,&real.matrices,nullptr,&platform::bulk_pure_callees());
        require(bulk_result==shadow_view.u32(0x30),"503DD0 must preserve computed d0 through the real40A010");
        require(real.matrices.depth==matrix.depth&&real.matrices.current_offset==matrix.current_offset,
                "real posture caller restores matrix depth and pointer");
        require(std::memcmp(input_matrix.data(),real.matrices.current().data(),64)==0,"real posture caller restores current matrix");
        call={};call.pc=0x40a100;call.argc=1;call.args[0]=Output;
        leaf_result=platform::bulk_call(memory,service,call,&real.matrices,nullptr,&platform::bulk_pure_callees());
        completed=true;
    });
    require(ok&&completed,"real503DD0 and40A100 must finish under the TRAFFIC service");
    require(external_store_calls==0,"40A100 must be served by the actual bulk matrix bridge");
    require(leaf_result==Output+0x24,"40A100 defined EAX is destination+24");
    for(unsigned offset=0;offset<64;offset+=4){
        const bool stored=offset==0||offset==4||offset==8||offset==16||offset==20||offset==24||offset==32||offset==36||offset==40;
        const std::array<unsigned char,4> sentinel{0xa5,0xa5,0xa5,0xa5};
        require(std::memcmp(output.data()+offset,stored?input_matrix.data()+offset:sentinel.data(),4)==0,
                "nine orientation stores and all untouched destination words");
        if(!stored)require(std::memcmp(car.data()+0x70+offset,car_before.data()+0x70+offset,4)==0,
                           "parent matrix destination preserves non-orientation words");
    }
    require(params==params_before,"real geometry/body services preserve parameter input");
}
}
int main(int argc,char** argv){try{
    const char* path=argc>1?argv[1]:std::getenv("OR2_EXE");
    require(path&&*path,"OR2_EXE must name the owned executable");
    std::ifstream input(path,std::ios::binary);
    std::vector<unsigned char> pe(std::istreambuf_iterator<char>(input),{}),image;std::string error;
    require(platform::exe_image_map_pe(pe,image,&error)&&platform::exe_image_verify(image,&error),"owned executable image");
    platform::exe_image_install(std::move(image));driving::x87_set_control(0x7f);
    for(unsigned i=0;i<unsigned(enhancements::Tweak::Count);++i)enhancements::set_tweak(enhancements::Tweak(i),false);
    enhancements::set_tweak_anisotropy(0);
    for(unsigned index=0;index<4;++index)run_case(index);
    std::cout<<"bulk matrix bridge: "<<checks<<" checks passed;4real503DD0 callers and4direct consumers\n";
    return 0;
}catch(const std::exception& error){std::cerr<<"bulk matrix bridge regression: "<<error.what()<<'\n';return 1;}}
