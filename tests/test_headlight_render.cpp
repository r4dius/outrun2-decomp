// Read-only VB capture from the owned original, obtained at its real DrawPrimitive.
#include "platform/pc_headlight_pool.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "enhancements/tweaks.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
int main(int argc,char** argv){
    if(argc!=2){std::fprintf(stderr,"Provide the original game's captured 160-vertex headlight buffer\n");return 2;}
    std::ifstream input(argv[1],std::ios::binary);
    const std::vector<unsigned char> expected{std::istreambuf_iterator<char>(input),{}};
    const auto actual=outrun::platform::pc_headlight_vertices_4171f0();
    if(expected.size()!=160*24||actual.size()!=expected.size()){std::fprintf(stderr,"Missing or incompatible original buffer\n");return 2;}
    unsigned checked=0,different=0;float error=0;
    for(unsigned at=0;at<actual.size();at+=4){
        if(at%24==12){if(std::memcmp(expected.data()+at,actual.data()+at,4)){std::fprintf(stderr,"Headlight vertex colour differs at %u\n",at);return 1;}}
        else{float a,b;std::memcpy(&a,actual.data()+at,4);std::memcpy(&b,expected.data()+at,4);
            const float e=std::fabs(a-b);error=std::max(error,e);
            if(!std::isfinite(e)||e>2e-5f*std::max(1.f,std::fabs(b))){std::fprintf(stderr,"Headlight float differs at %u: %.9g vs %.9g\n",at,a,b);return 1;}}
        different+=std::memcmp(expected.data()+at,actual.data()+at,4)!=0;++checked;
    }
    using namespace outrun;using namespace platform;
    struct Device:PcSoftD3D9Device{unsigned calls{};Device():PcSoftD3D9Device(8,8){}
        void draw_primitive_up(unsigned,unsigned,const void*,unsigned)override{++calls;}} device;
    PcRenderGlobals globals;PcFlushContext flush{device,globals,[](unsigned)->PcPmtResources*{return nullptr;},{},1};
    std::array<unsigned char,0x300> car{};driving::Bytes cb(car.data(),car.size());cb.put32(4,0x900);
    for(unsigned i=0;i<4;++i)cb.putf(0xb0+i*20,1.f);
    std::array<unsigned char,64*8> stack{};driving::PcMatrixStack matrices{driving::Bytes(stack.data(),stack.size()),0,0,8};driving::pc_matrix_identity(matrices);
    const auto texture=device.create_texture(2,2,1,0,0x15,1);
    const bool saved=enhancements::tweak_on(enhancements::Tweak::ArcadeModels);
    for(bool arcade:{false,true,false}){
        enhancements::set_tweak(enhancements::Tweak::ArcadeModels,arcade);device.calls=0;
        const bool drawn=pc_headlight_display_4695c0(cb,flush,device,matrices,actual,texture);
        if(drawn==arcade||device.calls!=(arcade?0u:20u)){std::fprintf(stderr,"FAIL: PC pool is duplicated over arcade projected headlights\n");return 1;}
    }
    enhancements::set_tweak(enhancements::Tweak::ArcadeModels,saved);
    std::printf("headlight_render: %u independent original words; %u bit differences; maximum float error %.9g; PC/arcade/PC draw routing passed\n",checked,different,error);return 0;
}
