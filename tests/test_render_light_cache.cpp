#include "platform/pc_render_light_cache.hpp"
#include <cstdio>
#include <random>
#include <stdexcept>
using namespace outrun;
namespace {
unsigned checks;
void check(bool value){++checks;if(!value)throw std::runtime_error("Cached world-space light constants differ from the original arithmetic");}
void verify(platform::PcWorldLightCache& cache,const driving::PcMatrix16& inverse,const platform::render_state::Light (&lights)[5],const std::uint32_t (&enabled)[5]){
    const auto& actual=cache.get(inverse,lights,enabled);
    for(unsigned k=0;k<5;++k){
        if(!enabled[k])continue;
        const auto& light=lights[k];
        if(light.type!=1u){
            auto direction=driving::render_math::vec3_transform_normal({platform::render_state::f32(light.direction[0]),platform::render_state::f32(light.direction[1]),platform::render_state::f32(light.direction[2])},inverse);
            direction=driving::render_math::vec3_normalize(direction);
            const std::array<float,4> expected{direction[0],direction[1],direction[2],0.f};
            check(!std::memcmp(expected.data(),actual.direction[k].data(),16));
        }
        if(light.type!=3u){
            const auto position=driving::render_math::vec3_transform_coord({platform::render_state::f32(light.position[0]),platform::render_state::f32(light.position[1]),platform::render_state::f32(light.position[2])},inverse);
            const std::array<float,4> expected{position[0],position[1],position[2],0.f};
            check(!std::memcmp(expected.data(),actual.position[k].data(),16));
        }
    }
}
}
int main(){try{
    platform::PcWorldLightCache cache;
    std::mt19937 random(0x411060u);
    const auto precision=driving::x87_precision(),saved_precision=precision;
    const auto saved_profile=driving::pc_d3dx_cpu_profile();
    driving::PcMatrix16 inverse{1,.2f,.3f,0,.4f,2,.5f,0,.1f,.6f,3,0,12,-3,4,1};
    platform::render_state::Light lights[5]{};std::uint32_t enabled[5]{};
    for(auto mode:{driving::X87Precision::Single24,driving::X87Precision::Double53,driving::X87Precision::Extended64})
        for(auto profile:{driving::PcD3dxCpuProfile::ReferenceSse,driving::PcD3dxCpuProfile::GenericX87}){
            driving::x87_precision()=mode;driving::pc_d3dx_select_cpu_profile(profile);
            // Same key across precision/profile changes must not retain old math.
            verify(cache,inverse,lights,enabled);
            for(unsigned i=0;i<4096;++i){
                if(i%7u==0)for(auto& value:inverse)value=float(int(random()%65536u)-32768)/1024.f;
                auto& light=lights[random()%5u];light.type=random()%5u;
                for(auto& value:light.direction)value=platform::render_state::bits(float(int(random()%2048u)-1024)/128.f);
                for(auto& value:light.position)value=platform::render_state::bits(float(int(random()%65536u)-32768)/16.f);
                for(auto& on:enabled)on=random()%3u;
                for(unsigned repeat=0;repeat<3;++repeat)verify(cache,inverse,lights,enabled);
                // Changes unrelated to local coordinates must remain harmless.
                light.diffuse[0]^=random();light.specular[0]^=random();light.range^=random();verify(cache,inverse,lights,enabled);
            }
        }
    driving::pc_d3dx_select_cpu_profile(driving::PcD3dxCpuProfile::ReferenceSse);
    for(const std::uint32_t bits:{0u,0x80000000u,1u,0x007fffffu,0x7f800000u,0xff800000u,0x7fc12345u}){
        for(unsigned k=0;k<5;++k){enabled[k]=1;lights[k].type=k;lights[k].direction[0]=bits;lights[k].position[2]=bits;}
        verify(cache,inverse,lights,enabled);verify(cache,inverse,lights,enabled);
        inverse[0]=platform::render_state::f32(bits);verify(cache,inverse,lights,enabled);
    }
    driving::x87_precision()=saved_precision;driving::pc_d3dx_select_cpu_profile(saved_profile);
    std::printf("World light cache: %u bit-exact checks across live matrix/light changes, cache collisions and math modes\n",checks);
    return 0;
}catch(const std::exception& error){std::fprintf(stderr,"FAIL: %s\n",error.what());return 1;}}
