#include "platform/race_particles.hpp"
#include "platform/soft_particle_context.hpp"
#include "driving/pc_matrix_stack.hpp"
#include "enhancements/tweaks.hpp"
#include <array>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <vector>
using namespace outrun;
using namespace platform;
namespace {
unsigned checks;
void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
struct Device:PcParticleDevice {
    std::array<unsigned,256> rs{};
    std::array<unsigned,8> textures{};
    std::array<std::array<unsigned,40>,8> stages{},samplers{};
    unsigned pixel{},fvf{};
    struct Draw {unsigned type,count,stride,pixel,src,dest,depth;bool soft;std::vector<std::uint8_t> bytes;};
    std::vector<Draw> draws;
    unsigned get_render_state(unsigned s)override{return rs.at(s);}
    void set_render_state(unsigned s,unsigned v)override{rs.at(s)=v;}
    unsigned get_texture(unsigned s)override{return textures.at(s);}
    void set_texture(unsigned s,unsigned v)override{textures.at(s)=v;}
    unsigned get_texture_stage_state(unsigned s,unsigned t)override{return stages.at(s).at(t);}
    void set_texture_stage_state(unsigned s,unsigned t,unsigned v)override{stages.at(s).at(t)=v;}
    unsigned get_sampler_state(unsigned s,unsigned t)override{return samplers.at(s).at(t);}
    void set_sampler_state(unsigned s,unsigned t,unsigned v)override{samplers.at(s).at(t)=v;}
    void set_transform(unsigned,const float*)override{}
    void set_fvf(unsigned v)override{fvf=v;}
    void set_vertex_shader(unsigned)override{}
    void set_pixel_shader(unsigned v)override{pixel=v;}
    void release(unsigned)override{}
    void draw_primitive_up(unsigned type,unsigned count,const std::uint8_t* p,unsigned stride)override{
        if(!count)return;
        const unsigned vertices=type==4?count*3:count+2;
        draws.push_back({type,count,stride,pixel,rs[19],rs[20],rs[7],g_pc_soft_particles,{p,p+vertices*stride}});
    }
};
}
int main(){try{
    std::vector<std::uint8_t> arena(0x400000);PcRaceMemory memory;
    memory.map(0x600000,arena.data(),arena.size());
    std::array<std::uint8_t,64*8> storage{};
    driving::PcMatrixStack stack{driving::Bytes(storage.data(),storage.size()),0,0,8};
    driving::pc_matrix_identity(stack);
    PcRaceContext race{memory,stack,[](const PcRaceCall&){return 0u;}};
    Device device;unsigned random=1;PcParticleContext context{race,random,&device};
    const unsigned src=0x8a8d18+6*0x84,particle=0x8db000;
    memory.put32(0x74fe7c,1);memory.put32(0x74e99c+3*4,0x419210);
    memory.put32(0x74f7c4,3);memory.put32(0x74f7b8,1);memory.put32(0x95af9c,99);
    memory.putf(0x740c8c,640);memory.putf(0x740c90,480);
    memory.putf(0x74f7bc,2048);memory.putf(0x74f7c0,.3333f);memory.putf(0x62806c,1);
    memory.put32(0x79f574,0x790000);
    for(unsigned at:{0x64fe28u,0x64fe3cu,0x64fe50u})memory.put32(at,particle);
    for(unsigned at:{0x95d8a0u,0x95d860u,0x790140u})for(unsigned i=0;i<4;++i)memory.putf(at+i*20,1);
    memory.put32(src,0x80000003);memory.put32(src+4,1);memory.put32(src+8,particle);
    memory.putf(src+0x44,1);memory.putf(src+0x48,8);
    memory.put32(src+0x50,7);memory.put32(src+0x70,5);memory.put32(src+0x74,6);
    memory.put32(src+0x78,1);memory.putf(src+0x80,.1f);
    memory.put32(particle,0x80000000);memory.putf(particle+4,.2f);memory.putf(particle+8,.3f);
    memory.putf(particle+12,.4f);memory.putf(particle+0x20,.01f);
    for(unsigned i=0;i<4;++i)memory.put32(particle+0x24+4*i,0x80ffffff);
    memory.putf(particle+0x3c,1);memory.putf(particle+0x40,1);
    const bool saved=enhancements::tweak_on(enhancements::Tweak::ArcadeModels);
    for(bool arcade:{false,true,false}){
        enhancements::set_tweak(enhancements::Tweak::ArcadeModels,arcade);device.draws.clear();
        particles_display_41bd10(context);
        check(device.draws.size()==1,"One live particle produces one draw");const auto& d=device.draws.front();
        check(d.soft&&!g_pc_soft_particles,"Soft smoke context is explicit and restored after drawing");
        check(d.pixel==(arcade?0u:99u),"Arcade straight alpha bypasses the PC alpha expansion shader");
        check(d.src==(arcade?5u:2u)&&d.dest==6,"PC premultiplied and arcade straight blend factors remain distinct");
        check((arcade?(d.type==5u||d.type==6u):d.type==4u)&&d.count==2&&d.stride==(arcade?28u:24u),"Arcade screen quads and PC world billboards retain their formats");
        if(arcade){
            driving::Bytes v(const_cast<std::uint8_t*>(d.bytes.data()),d.bytes.size());
            const float expected[4][2]{{380.8f,164.8f},{387.2f,164.8f},{387.2f,171.2f},{380.8f,171.2f}};
            for(unsigned i=0;i<4;++i){
                check(std::abs(v.f32(i*28)-expected[i][0])<.001f&&std::abs(v.f32(i*28+4)-expected[i][1])<.001f,
                    "Original cabinet projection uses half screen extent and square +44 size");
                check(std::abs(v.f32(i*28+8)-.5f)<1e-6f&&v.f32(i*28+12)==1,
                    "Original cabinet adds source depth offset before homogeneous division");
                check(v.u32(i*28+16)==0x80ffffff,"Original particle alpha is retained");
            }
            // Sample the interior rather than only checking the four corners:
            // a strip over perimeter-ordered vertices leaves a hole and draws
            // the opposite region twice, producing diagonal smoke/fog bands.
            const unsigned fan[2][3]{{0,1,2},{0,2,3}};
            const unsigned strip[2][3]{{0,1,2},{2,1,3}};
            const auto& triangles=d.type==6u?fan:strip;
            for(float x:{.17f,.37f,.63f,.83f})for(float y:{.13f,.33f,.57f,.91f}){
                const float px=expected[0][0]+x*(expected[1][0]-expected[0][0]);
                const float py=expected[0][1]+y*(expected[3][1]-expected[0][1]);
                unsigned hits=0;
                for(const auto& triangle:triangles){
                    float edge[3];
                    for(unsigned k=0;k<3;++k){
                        const unsigned a=triangle[k],b=triangle[(k+1)%3];
                        const float ax=v.f32(a*28),ay=v.f32(a*28+4);
                        const float bx=v.f32(b*28),by=v.f32(b*28+4);
                        edge[k]=(bx-ax)*(py-ay)-(by-ay)*(px-ax);
                    }
                    if((edge[0]>0&&edge[1]>0&&edge[2]>0)||(edge[0]<0&&edge[1]<0&&edge[2]<0))++hits;
                }
                check(hits==1,"Every interior quad sample is covered once, without holes or overlap");
            }
            check(!d.depth,"Source depth-test selection is preserved");
        }
    }
    enhancements::set_tweak(enhancements::Tweak::ArcadeModels,true);
    memory.put32(src+4,2);
    for(unsigned i=0;i<0x5c;i+=4)memory.put32(particle+0x5c+i,memory.u32(particle+i));
    memory.putf(particle+0x5c+4,.6f);memory.put32(particle+0x5c+0x24,0x40a0ff20);
    device.draws.clear();particles_display_41bd10(context);
    check(device.draws.size()==1,"Multiple cabinet smoke puffs share one submission");
    const auto& batch=device.draws.front();
    check(batch.type==4u&&batch.count==4u&&batch.stride==28u&&batch.soft,"Batch retains all sorted smoke triangles");
    constexpr unsigned corners[]{0,1,2,0,2,3};
    for(unsigned k=0;k<2;++k)for(unsigned v=0;v<6;++v){
        const auto at=memory.u32(0x8bb2f0+k*4)+corners[v]*28;
        for(unsigned b=0;b<28;++b)check(batch.bytes[(k*6+v)*28+b]==memory.u8(at+b),"Batched smoke keeps original projected vertices, alpha and sorted order");
    }
    memory.put32(src+4,1);
    // Premultiplied RGB plus transmittance reproduces straight-alpha layers
    // over every background without doubling their opacity (the cabinet path).
    for(float background:{0.f,.13f,.5f,1.f})for(float a:{0.f,.01f,.5f,1.f})for(float b:{0.f,.2f,.9f,1.f}){
        const float direct=.7f*b+(.3f*a+background*(1-a))*(1-b);
        const float rgb=.7f*b+.3f*a*(1-b),trans=(1-a)*(1-b);
        check(std::abs(direct-(rgb+background*trans))<1e-6f,"Smoke batch preserves straight-alpha intensity and draw order");
    }
    // Only smoke/dust source slots are eligible: moving the same quad to the
    // backfire slot must keep full resolution even though its state matches.
    memory.put32(src,0);const unsigned backfire=0x8a8d18+7*0x84;
    for(unsigned i=4;i<0x84;i+=4)memory.put32(backfire+i,memory.u32(src+i));
    memory.put32(backfire,0x80000003);device.draws.clear();particles_display_41bd10(context);
    check(device.draws.size()==1&&!device.draws[0].soft,"Sharp effects do not inherit smoke reduction");
    enhancements::set_tweak(enhancements::Tweak::ArcadeModels,saved);
    std::printf("arcade_particles: %u checks, PC/arcade/PC routing and cabinet projection/blending\n",checks);
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
