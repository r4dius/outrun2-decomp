#include "render/native_pass_uniforms.hpp"
#include "render/native_pass_vertex_usage.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace {
unsigned checks;
void need(bool ok){++checks;if(!ok)throw std::runtime_error("Native pass uniform control failed");}
float word(const outrun::render::NativePassUniforms::ByteRange& range,unsigned index){
    need((index+1u)*sizeof(float)<=range.size);float value;
    std::memcpy(&value,static_cast<const unsigned char*>(range.data)+index*sizeof(float),sizeof value);return value;
}
}
int main(){try{
    namespace p=outrun::platform;using U=outrun::render::NativePassUniforms;
    p::native_pass_api::Begin begin;
    begin.raster.viewport={0u,0u,640u,480u,0u,0x3f800000u};
    begin.inputs.arithmetic_terms[0]={1.f,2.f,3.f,.375f};
    begin.uniform_seed.material_diffuse={.25f,.5f,.75f,.375f};
    U packed;packed.seed(begin);need(!packed.constants_ready());
    const auto ranges=packed.ranges(96u);
    const std::array<std::size_t,5> sizes{128u,272u,48u,1536u,16u};
    std::array<std::vector<unsigned char>,5> original;
    for(unsigned k=0;k<ranges.size();++k){need(ranges[k].size==sizes[k]);
        const auto* bytes=static_cast<const unsigned char*>(ranges[k].data);original[k].assign(bytes,bytes+ranges[k].size);}
    need(word(ranges[2],11u)==0.f&&word(ranges[4],0u)==1.f/640.f&&word(ranges[4],1u)==1.f/480.f);
    need(word(ranges[4],2u)==0.f&&word(ranges[4],3u)==0.f);
    need(word(ranges[3],18u*4u+3u)==.375f&&packed.vertex_c0w()==.375f);
    packed.uploads_consumed(31u);packed.set_output(.5f,2.f,3.f);packed.prologue(begin);
    const auto scaled=packed.ranges(96u);need(packed.dirty_mask()==((1u<<2)|(1u<<4)));
    need(word(scaled[2],11u)==3.f&&word(scaled[4],0u)==1.f/320.f&&word(scaled[4],1u)==1.f/960.f);
    need(word(scaled[4],2u)==0.f&&word(scaled[4],3u)==3.f);
    for(unsigned k=0;k<scaled.size();++k){auto expected=original[k];
        if(k==2u){const float diag=3.f;std::memcpy(expected.data()+11u*sizeof(float),&diag,sizeof diag);}
        if(k==4u){const std::array<float,4> fix{1.f/320.f,1.f/960.f,0.f,3.f};std::memcpy(expected.data(),fix.data(),sizeof fix);}
        need(!std::memcmp(expected.data(),scaled[k].data,expected.size()));}
    packed.uploads_consumed(31u);packed.set_output(.5f,2.f,3.f);packed.prologue(begin);need(!packed.dirty_mask());
    packed.set_output(1.f,1.f,0.f);packed.prologue(begin);const auto reset=packed.ranges(96u);
    for(unsigned k=0;k<reset.size();++k)need(!std::memcmp(original[k].data(),reset[k].data,original[k].size()));
    need(packed.ranges(0u)[3].size==0u&&packed.ranges(97u)[3].size==0u);
    need(!outrun::render::native_pass_vertex_usage(nullptr,0u).known);
    std::printf("NATIVE_PASS_UNIFORMS_PASS checks=%u pc_default=1 switch_scale_diag=1 five_ranges_strict=1 no_assets_or_gpu=1\n",checks);
    return 0;
}catch(const std::exception& error){std::fprintf(stderr,"NATIVE_PASS_UNIFORMS_FAIL: %s\n",error.what());return 1;}}
