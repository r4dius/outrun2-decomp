// Pure cold-registration bounds controls. No Vulkan/device/runtime fixture.
#include "render/native_pass_static_bounds.hpp"
#include <cstdio>
#include <stdexcept>
using namespace outrun::render;
namespace { unsigned checks{};void need(bool ok){++checks;if(!ok)throw std::runtime_error("Static bounds control failed");} }
int main(){
    NativePassStaticBoundsInput in{0,0,3,1,16,1,{16,16},{64,64,64,64}};
    auto r=native_pass_static_bounds(in);need(r.valid&&!r.sticky_stream1&&r.required==64);
    in.bytes[0]=63;r=native_pass_static_bounds(in);need(!r.valid&&r.stage==0&&r.frame==0&&r.required==64);
    in.bytes[0]=65;need(native_pass_static_bounds(in).valid);
    in.frames=4;in.stream_mask=3;in.ends[1]=20;in.bytes={68,68,68,68};
    r=native_pass_static_bounds(in);need(r.valid&&!r.sticky_stream1&&r.required==68);
    for(unsigned f=0;f<4;++f){in.bytes[f]=67;r=native_pass_static_bounds(in);
        need(!r.valid&&r.stage==1&&r.frame==f&&r.required==68);in.bytes[f]=68;}
    for(unsigned frames=2;frames<=4;++frames){in.frames=frames;need(native_pass_static_bounds(in).valid);}
    in.frames=1;in.bytes[0]=64;r=native_pass_static_bounds(in);
    need(r.valid&&r.sticky_stream1&&r.required==64); // inherited stream1 is NOT certified
    in.stream_mask=2;in.bytes[0]=0;r=native_pass_static_bounds(in);need(r.valid&&r.sticky_stream1);
    in.stream_mask=1;in.bytes[0]=64;in.base=-1;in.low=1;in.high=4;
    r=native_pass_static_bounds(in);need(r.valid&&r.required==64);
    in.low=0;need(!native_pass_static_bounds(in).valid);
    in.base=0;in.low=4;in.high=3;need(!native_pass_static_bounds(in).valid);
    in.low=0;in.frames=0;need(!native_pass_static_bounds(in).valid);
    in.frames=5;need(!native_pass_static_bounds(in).valid);
    in.frames=1;in.stride=0;need(!native_pass_static_bounds(in).valid);
    in.stride=16;in.stream_mask=4;need(!native_pass_static_bounds(in).valid);
    in.stream_mask=0;need(native_pass_static_bounds(in).valid);
    in.stream_mask=1;in.base=2147483647;in.high=0xffffffffu;in.stride=0xffffffffu;
    in.bytes.fill(~std::uint64_t{0});need(!native_pass_static_bounds(in).valid); // checked multiply
    std::printf("STATIC_BOUNDS_PASS checks=%u\n",checks);
}
