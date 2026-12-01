#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>

namespace outrun::platform {
namespace d3d9 {
enum : std::uint32_t {
    RS_ZENABLE=7,RS_FILLMODE=8,RS_SHADEMODE=9,RS_ZWRITEENABLE=14,RS_ALPHATESTENABLE=15,RS_LASTPIXEL=16,
    RS_SRCBLEND=19,RS_DESTBLEND=20,RS_CULLMODE=22,RS_ZFUNC=23,RS_ALPHAREF=24,RS_ALPHAFUNC=25,RS_DITHERENABLE=26,
    RS_ALPHABLENDENABLE=27,RS_FOGENABLE=28,RS_SPECULARENABLE=29,RS_FOGCOLOR=34,RS_FOGTABLEMODE=35,RS_FOGSTART=36,
    RS_FOGEND=37,RS_FOGDENSITY=38,RS_RANGEFOGENABLE=48,RS_STENCILENABLE=52,
    RS_STENCILFAIL=53,RS_STENCILZFAIL=54,RS_STENCILPASS=55,RS_STENCILFUNC=56,RS_STENCILREF=57,
    RS_STENCILMASK=58,RS_STENCILWRITEMASK=59,RS_TEXTUREFACTOR=60,RS_CLIPPING=136,
    RS_LIGHTING=137,RS_FOGVERTEXMODE=140,RS_COLORVERTEX=141,RS_LOCALVIEWER=142,RS_COLORWRITEENABLE=168,
    RS_BLENDOP=171,RS_SCISSORTESTENABLE=174,RS_SLOPESCALEDEPTHBIAS=175,RS_DEPTHBIAS=195,
    RS_TWOSIDEDSTENCILMODE=185,RS_CCW_STENCILFAIL=186,RS_CCW_STENCILZFAIL=187,RS_CCW_STENCILPASS=188,RS_CCW_STENCILFUNC=189,
    RS_SEPARATEALPHABLENDENABLE=206,RS_SRCBLENDALPHA=207,RS_DESTBLENDALPHA=208,RS_BLENDOPALPHA=209,
    SAMP_ADDRESSU=1,SAMP_ADDRESSV=2,SAMP_ADDRESSW=3,SAMP_BORDERCOLOR=4,SAMP_MAGFILTER=5,SAMP_MINFILTER=6,
    SAMP_MIPFILTER=7,SAMP_MIPMAPLODBIAS=8,SAMP_MAXMIPLEVEL=9,SAMP_MAXANISOTROPY=10,
    TSS_BUMPENVMAT00=7,TSS_BUMPENVMAT01=8,TSS_BUMPENVMAT10=9,TSS_BUMPENVMAT11=10,TSS_BUMPENVLSCALE=22,TSS_BUMPENVLOFFSET=23,
    CMP_NEVER=1,CMP_LESS=2,CMP_EQUAL=3,CMP_LESSEQUAL=4,CMP_GREATER=5,CMP_NOTEQUAL=6,CMP_GREATEREQUAL=7,CMP_ALWAYS=8,
    CULL_NONE=1,CULL_CW=2,CULL_CCW=3,
};
inline float f(std::uint32_t u){float v;std::memcpy(&v,&u,4);return v;}
inline std::uint32_t u(float v){std::uint32_t r;std::memcpy(&r,&v,4);return r;}
// Retail PMT layers can supply a NaN LOD bias (notably 0xffffffff). The
// original D3D9 renderer samples the base mip in that case. Substituting a
// zero bias alone instead selects smaller mips and thins distant cutouts.
// Keep GetSamplerState's raw word, but make this raster behavior explicit
// before handing the state to APIs where a NaN has undefined behavior.
inline bool sampler_nan_bias(std::uint32_t bias){return (bias&0x7fffffffu)>0x7f800000u;}
inline bool sampler_base_mip(std::uint32_t mip_filter,std::uint32_t bias){return mip_filter==0u||sampler_nan_bias(bias);}
inline float sampler_finite_bias(std::uint32_t bias){return sampler_nan_bias(bias)?0.f:f(bias);}
}
}
