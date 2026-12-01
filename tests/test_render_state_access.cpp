#include "platform/pc_render_state_access.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/pc_ordered_material_program.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>

using namespace outrun::platform;
namespace {
unsigned checks;
void require(bool value,const char* message){++checks;if(!value){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
struct Device:PcSoftD3D9Device {
    Device():PcSoftD3D9Device(1,1){}
    unsigned getters{},constant_sets{};
    bool expose{true};
    const PcD3D9StateDevice* state_mirror()const override{return expose?this:nullptr;}
    std::uint32_t get_render_state(std::uint32_t key)override{++getters;return PcD3D9StateDevice::get_render_state(key);}
    std::uint32_t get_texture_stage_state(std::uint32_t slot,std::uint32_t key)override{++getters;return PcD3D9StateDevice::get_texture_stage_state(slot,key);}
    std::uint32_t get_sampler_state(std::uint32_t slot,std::uint32_t key)override{++getters;return PcD3D9StateDevice::get_sampler_state(slot,key);}
    void set_vertex_shader_constant_f(std::uint32_t start,const float* data,std::uint32_t count)override{
        ++constant_sets;PcD3D9StateDevice::set_vertex_shader_constant_f(start,data,count);
    }
    void set_pixel_shader_constant_f(std::uint32_t start,const float* data,std::uint32_t count)override{
        ++constant_sets;PcD3D9StateDevice::set_pixel_shader_constant_f(start,data,count);
    }
};
template<class T> bool same(const T& a,const T& b){return !std::memcmp(&a,&b,sizeof a);}
void compare(const Device& a,const Device& b){
    require(same(a.render,b.render)&&same(a.sampler,b.sampler)&&same(a.stage,b.stage),"Live fixed-function state matches the getter path");
    require(same(a.vs_constants,b.vs_constants)&&same(a.ps_constants,b.ps_constants),"Constant bits match, including signed zero and NaN payloads");
    require(same(a.streams,b.streams)&&a.indices==b.indices&&a.declaration==b.declaration&&a.vertex_shader==b.vertex_shader&&a.pixel_shader==b.pixel_shader,"Draw bindings match");
    require(a.vs_dirty_lo==b.vs_dirty_lo&&a.vs_dirty_hi==b.vs_dirty_hi,"Changed vertex-constant upload range matches");
}
}
int main(){
    Device reference,candidate;
    PcRenderStateAccess old(reference,false),fast(candidate,true);
    std::mt19937 random(0x408c80u);
    const std::uint32_t special[]{0u,0x80000000u,1u,0x007fffffu,0x7f800000u,0xff800000u,0x7fc12345u,0xffc54321u};
    for(unsigned step=0;step<20000;++step){
        const auto value=std::uint32_t(random()),slot=std::uint32_t(random()%18u),key=std::uint32_t(random()%270u);
        float constants[32];
        for(unsigned k=0;k<32;++k){const auto bits=step&1u?special[random()%8u]:std::uint32_t(random());std::memcpy(constants+k,&bits,4);}
        const auto start=std::uint32_t(random()%258u),count=std::uint32_t(random()%9u);
        // Duplicate commands exercise redundant setters. Between draws, bypass
        // the access helper to simulate sprite restoration or external effects.
        for(unsigned repeat=0;repeat<2;++repeat){
            old.render(key,value);fast.render(key,value);
            old.stage(slot,key%35u,value);fast.stage(slot,key%35u,value);
            old.sampler(slot,key%16u,value);fast.sampler(slot,key%16u,value);
            old.vertex_constants(start,constants,count);fast.vertex_constants(start,constants,count);
            old.pixel_constants(start%10u,constants,count);fast.pixel_constants(start%10u,constants,count);
            old.declaration(value);fast.declaration(value);old.vertex_shader(value);fast.vertex_shader(value);
            old.pixel_shader(value);fast.pixel_shader(value);old.indices(value);fast.indices(value);
            old.stream(slot,value,key,count);fast.stream(slot,value,key,count);
        }
        if(step%7u==0){
            reference.PcD3D9StateDevice::set_render_state(key,value^1u);candidate.PcD3D9StateDevice::set_render_state(key,value^1u);
            reference.PcD3D9StateDevice::set_vertex_shader_constant_f(0,constants,1);candidate.PcD3D9StateDevice::set_vertex_shader_constant_f(0,constants,1);
            old.render(key,value);fast.render(key,value);old.vertex_constants(0,constants,1);fast.vertex_constants(0,constants,1);
        }
        compare(reference,candidate);
    }
    require(candidate.getters==0&&reference.getters>100000u,"Opted-in comparisons omit virtual getters");
    require(candidate.constant_sets<reference.constant_sets,"Duplicate constant setters are omitted");
    Device fallback;fallback.expose=false;PcRenderStateAccess unavailable(fallback,true);
    unavailable.render(7,1);unavailable.sampler(0,1,1);unavailable.stage(0,1,1);
    require(fallback.getters==3,"A device without a mirror retains virtual getters");
    {
        Device source,target;PcMaterialDeviceState a,b;
        a.capture(source);target.set_render_state(d3d9::RS_ALPHABLENDENABLE,1);
        target.set_sampler_state(0,d3d9::SAMP_ADDRESSV,3);target.set_texture_stage_state(0,7,0x3f800000u);
        const std::uint32_t raw[]{0x80000000u,0x7fc01234u,0x3f800000u,0};float c[4];std::memcpy(c,raw,16);
        target.set_pixel_shader_constant_f(2,c,1);b.capture(target);
        PcMaterialDeviceProgram program;program.compile(a,b);
        source.set_render_state(d3d9::RS_DEPTHBIAS,0xb7000000u);
        const float matrix[4]{2,3,4,5};source.set_vertex_shader_constant_f(64,matrix,1);
        program.apply(source);PcMaterialDeviceState actual;actual.capture(source);
        b.render[d3d9::RS_DEPTHBIAS]=0xb7000000u;
        require(actual==b,"Ordered material transitions preserve all changed state and raw constant payloads");
        require(!std::memcmp(source.vs_constants[64].data(),matrix,16),"Material programs retain live object transforms");
        require(source.render[d3d9::RS_DEPTHBIAS]==0xb7000000u,"Unchanged inherited depth bias is not overwritten");
    }
    std::printf("Render state access: %u checks, getters %u -> %u, constant setters %u -> %u\n",checks,reference.getters,candidate.getters,reference.constant_sets,candidate.constant_sets);
}
