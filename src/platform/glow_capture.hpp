#pragma once
// Port (not original code): the sky_glow capture (414E50) of two linear StretchRects, the 3D image
// to an intermediate (sky_glow_reduce) and that to the glow target, done as one pass.
//
// A linear StretchRect samples its source bilinearly at the centre of each destination texel:
// u = (x + 0.5) * src_w / dst_w - 0.5 (pc_soft_d3d9's model of D3D9's filter). Two of them give,
// for a target texel, the bilinear mix (weights of the second step) of the four intermediate texels
// around its centre, each of them the bilinear sample of the source at its own centre. The one
// pass computes exactly that, four bilinear source samples per target texel, without writing the
// intermediate: the only difference is the 8-bit rounding of the intermediate, at most 1 per channel.
// Inside the source the four positions never need texels outside it (src >= intermediate >= target).
// The Switch draws it with pc_glow_capture_fsh (the same arithmetic on the GPU's samplers).
#include <algorithm>
#include <cstdint>
namespace outrun::platform {
// Lindbergh MakeReduceBuff uses one bilinear draw, with a half-texel
// inset in 800x480 source units and an ortho ending at 199,119.
constexpr std::uint32_t ArcadeGlowFilter=0x100u;   // internal StretchRect filter
struct GlowSampleRect {float x,y,width,height;};
constexpr GlowSampleRect ArcadeGlowReduce{0.5f/800,0.5f/480,199.f/200,119.f/120};
constexpr GlowSampleRect ArcadeGlowIntermediate{0.5f/200,0.5f/120,199.f/200,119.f/120};
constexpr GlowSampleRect ArcadeGlowComposite{0.5f/200,0.5f/120,799.f/800,479.f/480};
// Transfer APIs use integer pixel rectangles. Round both endpoints so
// the fixed-point transfer is as close as the API permits.
inline std::int32_t glow_sample_pixel(float normalized,unsigned extent){
    return static_cast<std::int32_t>(normalized*float(extent)+0.5f);
}
// One linear StretchRect of RGBA8 images (pc_soft_d3d9's arithmetic, bit for bit).
inline void glow_stretch_linear(const std::uint8_t* in,std::uint32_t iw,std::uint32_t ih,std::uint8_t* out,std::uint32_t ow,std::uint32_t oh,
                                const GlowSampleRect* source=nullptr){
    for(std::uint32_t y=0;y<oh;++y)for(std::uint32_t x=0;x<ow;++x){
        std::uint8_t* o=out+(std::size_t(y)*ow+x)*4;
        const float u=source?(source->x+(float(x)+0.5f)/float(ow)*source->width)*float(iw)-0.5f:
            (float(x)+0.5f)*float(iw)/float(ow)-0.5f;
        const float v=source?(source->y+(float(y)+0.5f)/float(oh)*source->height)*float(ih)-0.5f:
            (float(y)+0.5f)*float(ih)/float(oh)-0.5f;
        const float fu=std::max(0.f,u),fv=std::max(0.f,v);
        const std::uint32_t x0=std::min(iw-1u,std::uint32_t(fu)),y0=std::min(ih-1u,std::uint32_t(fv));
        const std::uint32_t x1=std::min(iw-1u,x0+1u),y1=std::min(ih-1u,y0+1u);
        const float tx=fu-float(x0),ty=fv-float(y0);
        for(unsigned k=0;k<4;++k){
            const auto at=[&](std::uint32_t xx,std::uint32_t yy){return float(in[(std::size_t(yy)*iw+xx)*4+k]);};
            const float top=at(x0,y0)+(at(x1,y0)-at(x0,y0))*tx,bot=at(x0,y1)+(at(x1,y1)-at(x0,y1))*tx;
            o[k]=std::uint8_t(std::min(255.f,std::max(0.f,top+(bot-top)*ty+0.5f)));
        }
    }
}
// The two StretchRects (in -> mw x mh -> out) in one pass, rounded once.
inline void glow_stretch_twice(const std::uint8_t* in,std::uint32_t iw,std::uint32_t ih,std::uint32_t mw,std::uint32_t mh,
                               std::uint8_t* out,std::uint32_t ow,std::uint32_t oh){
    // The second step's mid texels and weights for one axis; then each mid texel's source sample.
    struct Tap{std::uint32_t m0,m1;float t;};
    const auto tap=[](std::uint32_t x,std::uint32_t mid,std::uint32_t dst){
        const float u=std::max(0.f,(float(x)+0.5f)*float(mid)/float(dst)-0.5f);
        const std::uint32_t m0=std::min(mid-1u,std::uint32_t(u));return Tap{m0,std::min(mid-1u,m0+1u),u-float(m0)};};
    struct Src{std::uint32_t s0,s1;float t;};
    const auto src=[](std::uint32_t m,std::uint32_t size,std::uint32_t mid){
        const float u=std::max(0.f,(float(m)+0.5f)*float(size)/float(mid)-0.5f);
        const std::uint32_t s0=std::min(size-1u,std::uint32_t(u));return Src{s0,std::min(size-1u,s0+1u),u-float(s0)};};
    for(std::uint32_t y=0;y<oh;++y){
        const Tap ty=tap(y,mh,oh);const Src sy[2]{src(ty.m0,ih,mh),src(ty.m1,ih,mh)};
        for(std::uint32_t x=0;x<ow;++x){
            const Tap tx=tap(x,mw,ow);const Src sx[2]{src(tx.m0,iw,mw),src(tx.m1,iw,mw)};
            std::uint8_t* o=out+(std::size_t(y)*ow+x)*4;
            for(unsigned k=0;k<4;++k){
                const auto at=[&](std::uint32_t xx,std::uint32_t yy){return float(in[(std::size_t(yy)*iw+xx)*4+k]);};
                const auto sample=[&](const Src& a,const Src& b){   // bilinear source sample of one mid texel
                    const float top=at(a.s0,b.s0)+(at(a.s1,b.s0)-at(a.s0,b.s0))*a.t,bot=at(a.s0,b.s1)+(at(a.s1,b.s1)-at(a.s0,b.s1))*a.t;
                    return top+(bot-top)*b.t;};
                const float top=sample(sx[0],sy[0])+(sample(sx[1],sy[0])-sample(sx[0],sy[0]))*tx.t;
                const float bot=sample(sx[0],sy[1])+(sample(sx[1],sy[1])-sample(sx[0],sy[1]))*tx.t;
                o[k]=std::uint8_t(std::min(255.f,std::max(0.f,top+(bot-top)*ty.t+0.5f)));
            }
        }
    }
}
}
