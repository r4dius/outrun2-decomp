#include "platform/race_robots.hpp"
#include "platform/extra_vehicle.hpp"
#include "driving/pc_matrix_stack.hpp"
#include "enhancements/frame_rate.hpp"
#include "platform/vehicle_constructor.hpp"
#include "platform/embedded_exe_data.hpp"
#include "system/exe_image.hpp"
#include <fstream>
#include <iterator>
#include <array>
#include <cmath>
#include <cstdio>
#include <stdexcept>
using namespace outrun;
int main(int argc,char** argv){try{
    if(argc==2){
        std::ifstream file(argv[1],std::ios::binary);std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)),{}),image;std::string error;
        if(!platform::exe_image_map_pe(bytes,image,&error))throw std::runtime_error(error);
        platform::exe_image_install(std::move(image));platform::build_exe_packs();
        platform::DrivingDataPack pack;if(!platform::parse_driving_data_pack(platform::EmbeddedDrivingData,platform::EmbeddedDrivingDataSize,pack,&error))throw std::runtime_error(error);
        std::array<std::uint8_t,platform::PcVehicleObjectBytes> object{};std::array<std::uint8_t,64> scratch{};
        platform::VehicleCreationQueue queue;queue.scud_f40_available=true;platform::VehicleParameterSelection selection;
        if(!platform::vehicle_creation_append_49fa80(queue,8,0,platform::ScudF40Model,1,0x4081)||
           !platform::vehicle_construct_4a5830(driving::Bytes(object.data(),object.size()),queue,pack,selection,driving::Bytes(scratch.data(),scratch.size())))throw std::runtime_error("Scud construction failed");
        const driving::Bytes car(object.data(),object.size());
        if(car.u8(0x11)!=8u||queue.visual_model(car)!=platform::ScudF40Model)throw std::runtime_error("Scud lost original F40 animation model");
        if(platform::exe_image_u32(0x5c0f00u+car.u8(0x11)*4u)!=platform::exe_image_u32(0x5c0f00u+8u*4u))throw std::runtime_error("F40 finish table changed");
        std::puts("Owned EXE: Scud retains original F40 model byte and animation selection");
    }

    platform::PcRaceMemory memory;
    std::array<std::uint8_t,4096> car{},stack{};
    std::array<std::uint8_t,256> work{};
    std::array<std::uint8_t,30*4> pointers{};
    std::array<std::uint8_t,0x128> layout{};
    std::uint32_t network=0;
    constexpr unsigned Car=0x11000000,Work=0x12000000,Layout=0x13000000;
    memory.map(Car,car.data(),car.size());memory.map(Work,work.data(),work.size());
    memory.map(0x5b2f68,pointers.data(),pointers.size());memory.map(Layout,layout.data(),layout.size());
    memory.map(0x7f94c0,reinterpret_cast<std::uint8_t*>(&network),4);
    driving::Bytes body(car.data(),car.size()),table(layout.data(),layout.size());
    for(unsigned model:{8u,23u})memory.put32(0x5b2f68+model*4,Layout);
    const std::array<std::array<float,3>,2> original{{{{-.312f,.52f,.12f}},{{.32f,.5f,.15f}}}};
    for(unsigned n=0;n<2;n++)for(unsigned axis=0;axis<3;axis++)table.putf(0x108+n*16+axis*4,original[n][axis]);
    for(unsigned offset:{0xb0u,0xf0u})for(unsigned i=0;i<16;i++)body.putf(offset+i*4,i%5==0?1.f:0.f);
    driving::PcMatrixStack matrices{driving::Bytes(stack.data(),stack.size()),0,0,64};
    driving::pc_matrix_identity(matrices);enhancements::set_display_rate(60);
    platform::PcRaceContext context{memory,matrices,{}};
    unsigned visual=platform::ScudF40Model;
    context.vehicle_visual_model=[&](std::uint32_t token){if(token!=Car)throw std::runtime_error("Unexpected car");return visual;};
    unsigned checks=0;
    for(unsigned model:{8u,23u})for(bool custom:{false,true})for(unsigned occupant=0;occupant<2;occupant++){
        body.put8(0x11,std::uint8_t(model));visual=custom?platform::ScudF40Model:model;
        platform::race_robot_driver_matrix_488af0(context,Work,occupant,Car);
        const auto expected=custom?(occupant?platform::ScudF40PassengerPosition:platform::ScudF40DriverPosition):original[occupant];
        for(unsigned axis=0;axis<3;axis++){
            const float actual=memory.f32(Work+0x10+0x30+axis*4);
            if(std::abs(actual-expected[axis])>1e-7f)throw std::runtime_error("Occupant anchor mismatch");
            checks++;
        }
        if(matrices.depth!=0)throw std::runtime_error("Unbalanced matrix stack");
    }
    std::printf("Scud occupant matrices: %u checks; original F40 anchors preserved\n",checks);
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}}
