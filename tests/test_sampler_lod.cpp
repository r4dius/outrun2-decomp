#include "platform/pc_soft_d3d9.hpp"
#include <cstdio>
#include <cstdlib>
using namespace outrun::platform;
static unsigned checks;
static void check(bool ok,const char* message){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
struct SamplerProbe:PcSoftD3D9Device {
    SamplerProbe():PcSoftD3D9Device(8,8){}
    using PcSoftD3D9Device::sample;
};
int main(){
    using namespace d3d9;
    SamplerProbe device;
    // Distinct solid colours identify the mip actually sampled. This exercises
    // the same base-mip rule the GPU sampler descriptors consume.
    const auto texture=device.create_texture(32,32,6,0,21,1);
    for(unsigned level=0;level<6;++level){
        const auto surface=device.get_surface_level(texture,level);unsigned pitch=0;
        auto* pixels=device.lock_rect(surface,pitch);check(pixels!=nullptr,"Lock every mip");
        const unsigned size=32u>>level;
        for(unsigned y=0;y<size;++y)for(unsigned x=0;x<size;++x){auto* p=pixels+y*pitch+x*4;p[0]=0;p[1]=0;p[2]=std::uint8_t(20+level*30);p[3]=255;}
        device.unlock_rect(surface);device.release(surface);
    }
    device.set_texture(0,texture);
    device.set_sampler_state(0,SAMP_MAGFILTER,1);device.set_sampler_state(0,SAMP_MINFILTER,1);
    auto red=[&]{return unsigned(std::lround(device.sample(0,{.5f,.5f,0,1},.5f,0,0,.5f).x*255));};
    for(unsigned mip:{1u,2u}){
        device.set_sampler_state(0,SAMP_MIPFILTER,mip);
        device.set_sampler_state(0,SAMP_MIPMAPLODBIAS,u(0.f));
        check(red()==140,"Finite zero bias retains distance-based mip selection");
        for(unsigned nan:{0xffffffffu,0x7fc00000u,0x7f800001u,0xff800001u}){
            device.set_sampler_state(0,SAMP_MIPMAPLODBIAS,nan);
            check(device.get_sampler_state(0,SAMP_MIPMAPLODBIAS)==nan,"Raw GetSamplerState bits remain intact");
            check(red()==20,"A NaN bias samples the base mip instead of thinning distant cutouts");
            device.set_sampler_state(0,SAMP_MAXMIPLEVEL,2);
            check(red()==80,"NaN preserves the authored base-level clamp");
            device.set_sampler_state(0,SAMP_MAXMIPLEVEL,0);
        }
        device.set_sampler_state(0,SAMP_MIPMAPLODBIAS,u(-1.f));check(red()==110,"A later finite bias restores normal mip selection");
    }
    device.set_sampler_state(0,SAMP_MIPFILTER,0);device.set_sampler_state(0,SAMP_MIPMAPLODBIAS,u(2.f));
    check(red()==20,"Explicit no-mip samplers retain their behavior");
    check(!sampler_nan_bias(0x7f800000u)&&!sampler_nan_bias(0xff800000u),"Infinity is distinct from a NaN");
    check(device.errors.empty(),"Sampler transition fixture has no device errors");
    std::printf("sampler LOD: %u checks\n",checks);return 0;
}
