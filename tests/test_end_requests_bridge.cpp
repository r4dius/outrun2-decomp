#include "system/runtime_attribution.hpp"
// Regression for the explicit END bindings used directly by 4A7690.
// This exercises real owner services. It does not run the goal script/body/tire loop.
#include "platform/native_runtime.hpp"
#include "platform/race_end_runtime.hpp"
#include "platform/vehicle_constructor.hpp"
#include "platform/embedded_exe_data.hpp"
#include "system/exe_image.hpp"
#include "driving/pc_matrix_stack.hpp"
#include "driving/pc_x87.hpp"
#include "enhancements/tweaks.hpp"
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
using namespace outrun;
namespace {
unsigned checks;
void require(bool value,const char* message) {
    ++checks;
    if(!value) throw std::runtime_error(message);
}
unsigned bits(float value) {
    unsigned result;
    std::memcpy(&result,&value,4);
    return result;
}
void put_float(std::vector<unsigned char>& bytes,unsigned offset,float value) {
    std::memcpy(bytes.data()+offset,&value,4);
}
constexpr unsigned Scratch=0x62010000,Matrix=0x0fd00000;
void run_case(unsigned pc,unsigned variant,platform::DrivingDataPack& pack) {
    auto owner=std::make_unique<platform::NativeRuntimeContext>();
    auto& car=owner->event_function36.car_select;
    platform::VehicleParameterChoice choice;
    platform::VehicleParameterSelection selection;
    require(platform::vehicle_creation_reset_49fa60(owner->vehicle_creation),"real queue reset");
    require(platform::vehicle_creation_append_49fa80(owner->vehicle_creation,8,0,0,1,0x4081),"real queue append");
    require(platform::vehicle_construct_4a5830(driving::Bytes(car.car_799d18.data(),car.car_799d18.size()),
        owner->vehicle_creation,pack,selection,driving::Bytes(car.shared_83db30.data(),car.shared_83db30.size()),&choice),
        "real vehicle constructor");
    const auto car_before=car.car_799d18;
    require(driving::Bytes(car.car_799d18.data(),car.car_799d18.size()).u32(0)==8&&
        owner->vehicle_creation.object[0x108]==1,"constructor consumed the declared event-8 record");
    std::array<unsigned char,128> scratch;
    scratch.fill(0xa5);
    driving::Bytes q(scratch.data(),scratch.size());
    for(unsigned i=0;i<3;++i) {
        q.putf(i*4,float(i+1));
        q.putf(16+i*4,float(int(i)*3-2));
    }
    const auto scratch_before=scratch;
    std::vector<unsigned char> before,after,expected;
    std::vector<unsigned char> expected_scratch(scratch.begin(),scratch.end());
    std::ptrdiff_t offset=0,final_offset=0,expected_offset=0;
    int depth=0,final_depth=0,expected_depth=0;
    unsigned result=0,expected_eax=0;
    bool entered=false,completed=false;
    const bool negative=pc==0x40a020||pc==0x40a270;
    const bool ok=platform::native_race_end_context_run(*owner,[&](platform::PcRaceContext& real) {
        entered=true;
        driving::pc_matrix_identity(real.matrices);
        driving::pc_matrix_translate_vector(real.matrices,{1,2,3});
        if(pc==0x40a0a0) driving::pc_matrix_rotate_z(real.matrices,.25f);
        if(pc==0x40a010) {
            driving::pc_matrix_push(real.matrices);
            driving::pc_matrix_translate_vector(real.matrices,{4,5,6});
        }
        if(pc==0x409ef0&&variant==1) real.matrices.capacity=1;
        real.m.map(Scratch,scratch.data(),scratch.size());
        offset=real.matrices.current_offset;
        depth=real.matrices.depth;
        before.assign(real.matrices.storage.data(),real.matrices.storage.data()+real.matrices.storage.size());
        expected=before;expected_offset=offset;expected_depth=depth;
        struct Capture {
            platform::PcRaceContext& context;
            std::vector<unsigned char>& output;
            std::ptrdiff_t& offset;
            int& depth;
            ~Capture() {
                output.assign(context.matrices.storage.data(),context.matrices.storage.data()+context.matrices.storage.size());
                offset=context.matrices.current_offset;depth=context.matrices.depth;
            }
        } capture{real,after,final_offset,final_depth};
        platform::PcRaceCall call{};
        call.pc=pc;call.eax=0x12345678;
        switch(pc) {
        case 0x409ef0:
            ++expected_depth;
            if(expected_depth<real.matrices.capacity) {
                std::memcpy(expected.data()+offset+64,before.data()+offset,64);
                expected_offset+=64;expected_eax=Matrix+expected_offset;
            } else expected_eax=expected_depth;
            break;
        case 0x40a010:--expected_depth;expected_offset-=64;expected_eax=call.eax;break;
        case 0x40a0a0:
            for(unsigned at:{0u,4u,8u,16u,20u,24u,32u,36u,40u})
                put_float(expected,offset+at,(at==0||at==20||at==40)?1.f:0.f);
            expected_eax=Matrix+offset;break;
        case 0x40a0d0:case 0x40a100:
            call.argc=1;call.args[0]=Scratch+64;
            for(unsigned at=0;at<64;at+=4)
                if(pc==0x40a0d0||at==0||at==4||at==8||at==16||at==20||at==24||at==32||at==36||at==40)
                    std::memcpy(expected_scratch.data()+64+at,before.data()+offset+at,4);
            expected_eax=Scratch+(pc==0x40a0d0?64:100);break;
        case 0x40a3e0:case 0x40a410:case 0x40a440: {
            const float angle=variant==0?0.f:variant==1?.125f:-.25f;
            call.argc=1;call.args[0]=bits(angle);
            const float sine=std::sin(angle),cosine=std::cos(angle);
            float rotation[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1},old[16];
            std::memcpy(old,before.data()+offset,64);
            if(pc==0x40a3e0) {rotation[5]=cosine;rotation[6]=sine;rotation[9]=-sine;rotation[10]=cosine;}
            else if(pc==0x40a410) {rotation[0]=cosine;rotation[2]=-sine;rotation[8]=sine;rotation[10]=cosine;}
            else {rotation[0]=cosine;rotation[1]=sine;rotation[4]=-sine;rotation[5]=cosine;}
            for(unsigned i=0;i<4;++i) for(unsigned j=0;j<4;++j) {
                // Keep the binary32 operations explicit, independently of the production matrix helper.
                volatile float p0=rotation[i*4]*old[j],p1=rotation[i*4+1]*old[4+j];
                volatile float p2=rotation[i*4+2]*old[8+j],p3=rotation[i*4+3]*old[12+j];
                volatile float a=p0+p1,b=a+p2,value=b+p3;
                put_float(expected,offset+(i*4+j)*4,value);
            }
            expected_eax=Matrix+offset;break;
        }
        case 0x40ef10:case 0x40efa0:
            call.argc=pc==0x40ef10?2:3;
            call.args[0]=pc==0x40ef10?Scratch:Scratch+64;
            call.args[1]=pc==0x40ef10?Scratch+16:Scratch;
            if(pc==0x40efa0) call.args[2]=Scratch+16;
            for(unsigned i=0;i<3;++i) put_float(expected_scratch,(pc==0x40ef10?0:64)+i*4,
                pc==0x40ef10?float(i+1)+float(int(i)*3-2):float(i+1)-float(int(i)*3-2));
            expected_eax=Scratch;break;
        case 0x4493a0: {
            const int value=variant==0?12345:variant==1?-32768:-1;
            call.ecx=unsigned(value);expected_eax=bits(float(value));break;
        }
        case 0x40a7d0:
            call.argc=2;call.args[0]=Scratch+64;call.args[1]=Scratch;
            for(unsigned i=0;i<3;++i) put_float(expected_scratch,64+i*4,float((i+1)*2));
            expected_eax=Scratch+64;break;
        case 0x40a020:break; // Existing requests leaf outside the justified direct-caller group.
        case 0x40a270:call.argc=1;call.args[0]=Scratch;break; // Still lacks a port.
        default:throw std::runtime_error("undeclared regression PC");
        }
        result=real.service(call);completed=true;
    });
    const auto& state=platform::native_race_end(*owner);
    if(!negative&&(!ok||!completed)) throw std::runtime_error(state.error);
    require(entered,"real END context entered");
    require(state.routed.at(pc)==1,"single END dispatch, without recursion");
    require(car.car_799d18==car_before,"full factory owner preserved");
    require(before.size()==1024&&after.size()==1024,"complete matrix storage captured");
    require(after==expected,"independent complete matrix output and sentinels");
    require(std::memcmp(scratch.data(),expected_scratch.data(),scratch.size())==0,"complete scratch output and sentinels");
    require(final_offset==expected_offset&&final_depth==expected_depth,"matrix depth and pointer contract");
    if(negative) {
        require(!ok&&!completed&&state.fault==pc,"precise retained unhandled-PC boundary");
        require(scratch==scratch_before&&after==before,"rejected calls have no output effects");
    } else {
        require(ok&&completed&&state.fault==0,"real END service completes");
        require(result==expected_eax,"defined EAX or ST0 result channel");
    }
}
}
int main(int argc,char** argv) {try {
    outrun::platform::runtime_attribution_set(true);
    const char* path=argc>1?argv[1]:std::getenv("OR2_EXE");
    require(path&&*path,"OR2_EXE must name the owned executable");
    std::ifstream input(path,std::ios::binary);
    std::vector<unsigned char> pe(std::istreambuf_iterator<char>(input),{}),image;
    std::string error;
    require(platform::exe_image_map_pe(pe,image,&error)&&platform::exe_image_verify(image,&error),"owned executable image");
    platform::exe_image_install(std::move(image));driving::x87_set_control(0x7f);
    for(unsigned i=0;i<unsigned(enhancements::Tweak::Count);++i) enhancements::set_tweak(enhancements::Tweak(i),false);
    enhancements::set_tweak_anisotropy(0);
    platform::DrivingDataPack pack;
    require(platform::parse_driving_data_pack(platform::EmbeddedDrivingData,platform::EmbeddedDrivingDataSize,pack,&error),"real parameter pack");
    unsigned failures=0,cases=0;
    for(unsigned pc:{0x409ef0u,0x40a0d0u,0x40a3e0u,0x40a410u,0x40a440u,0x40ef10u,0x40efa0u,0x4493a0u,
                    0x40a010u,0x40a0a0u,0x40a100u,0x40a7d0u,0x40a020u,0x40a270u}) {
        const unsigned variants=pc==0x409ef0?2:pc==0x40a3e0||pc==0x40a410||pc==0x40a440||pc==0x4493a0?3:1;
        for(unsigned variant=0;variant<variants;++variant) {
            ++cases;
            try {run_case(pc,variant,pack);}
            catch(const std::exception& e) {++failures;std::cerr<<"PC "<<std::hex<<pc<<std::dec<<" variant "<<variant<<": "<<e.what()<<'\n';}
        }
    }
    std::cout<<"END requests bridge: "<<checks<<" checks; "<<cases<<" cases; "<<failures<<" failures\n";
    return failures?1:0;
} catch(const std::exception& e) {std::cerr<<"END bridge regression: "<<e.what()<<'\n';return 1;}}
