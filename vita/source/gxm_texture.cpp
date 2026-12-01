#include "gxm_texture.hpp"
#include "gxm_context.hpp"
#include "gl_display.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>
namespace outrun::vita_runtime::gxm {
namespace {
bool pow2(unsigned v){return v&&!(v&(v-1u));}
// The swizzled order of sceGxm: within each square of the shorter side's size, the elements in
// Morton order (y in the even bits, x in the odd bits); the squares follow along the longer side.
std::uint32_t spread(std::uint32_t v){
    v&=0xffffu;v=(v|(v<<8))&0x00ff00ffu;v=(v|(v<<4))&0x0f0f0f0fu;v=(v|(v<<2))&0x33333333u;v=(v|(v<<1))&0x55555555u;return v;
}
void swizzle(std::uint8_t* dst,const std::uint8_t* src,unsigned columns,unsigned rows,unsigned element){
    const unsigned side=std::min(columns,rows),mask=side-1u,square=side*side;
    for(unsigned y=0;y<rows;++y)for(unsigned x=0;x<columns;++x){
        const std::uint32_t index=(spread(x&mask)<<1|spread(y&mask))+((x/side)+(y/side))*square;
        std::memcpy(dst+std::size_t(index)*element,src+(std::size_t(y)*columns+x)*element,element);
    }
}
// Elements (texels or 4x4 blocks) of a level: columns, rows, bytes each.
struct Layout {unsigned columns,rows,element;};
Layout layout(platform::PcDdsTexture::Format f,unsigned w,unsigned h){
    using F=platform::PcDdsTexture::Format;
    if(f==F::rgba8)return {w,h,4u};
    return {std::max(1u,(w+3u)/4u),std::max(1u,(h+3u)/4u),f==F::bc1?8u:16u};
}
SceGxmTextureFormat format_of(platform::PcDdsTexture::Format f){
    using F=platform::PcDdsTexture::Format;
    switch(f){case F::bc1:return SCE_GXM_TEXTURE_FORMAT_UBC1_ABGR;case F::bc2:return SCE_GXM_TEXTURE_FORMAT_UBC2_ABGR;
        case F::bc3:return SCE_GXM_TEXTURE_FORMAT_UBC3_ABGR;default:return SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR;}
}
}
bool make_dds_image(Image& image,const platform::PcDdsTexture& t){
    image=Image{};image.width=t.width;image.height=t.height;image.cube=t.cube;
    if(t.faces.empty()||t.faces[0].empty())return false;
    const unsigned faces=t.cube?6u:1u;
    if(t.cube&&t.faces.size()<6u)return false;
    if(t.cube){static unsigned traced=0;if(traced<12){++traced;char m[96];std::snprintf(m,sizeof m,"gxm cube %ux%u format %d levels %u",t.width,t.height,int(t.format),unsigned(t.faces[0].size()));vita_trace(m);}}
    // 28: diagnostic, compressed cube faces decoded to RGBA8 (level 0).
    if(t.cube&&g_vita_debug==28u&&t.format!=platform::PcDdsTexture::Format::rgba8){
        platform::PcDdsTexture r;r.width=t.width;r.height=t.height;r.levels=1;r.cube=true;r.format=platform::PcDdsTexture::Format::rgba8;
        r.faces.resize(6);for(unsigned f=0;f<6;++f)r.faces[f].push_back({t.faces[f][0].width,t.faces[f][0].height,platform::pc_dds_rgba(t,f,0)});
        return make_dds_image(image,r);}
    if(!pow2(t.width)||!pow2(t.height)||(g_vita_debug==27u&&!t.cube)){   // 27: diagnostic, every 2D texture linear RGBA
        // Not swizzlable: the texels of level 0 decoded to a linear RGBA8 image (2D only).
        if(t.cube)return false;
        {static unsigned traced=0;if(traced<40){++traced;char m[96];std::snprintf(m,sizeof m,"gxm texture %ux%u format %d: not a power of two, linear",t.width,t.height,int(t.format));vita_trace(m);}}
        const auto rgba=platform::pc_dds_rgba(t,0,0);
        return make_linear_image(image,t.width,t.height,rgba.data());
    }
    // Every level the file has (cube faces: level 0 only), each a swizzled power-of-two grid.
    unsigned levels=t.cube||g_vita_debug==21u?1u:unsigned(t.faces[0].size());   // 21: diagnostic, level 0 only
    for(unsigned l=0;l<levels;++l){const auto& level=t.faces[0][l];const auto g=layout(t.format,level.width,level.height);
        if(level.data.size()<std::size_t(g.columns)*g.rows*g.element||!pow2(g.columns)||!pow2(g.rows)){levels=l;break;}}
    // sceGxm's chain stops when the shorter side reaches one texel.
    {unsigned most=1;for(unsigned v=std::min(t.width,t.height);v>1;v>>=1)++most;levels=std::min(levels,most);}
    if(!levels)return false;
    std::size_t face_bytes=0;
    for(unsigned l=0;l<levels;++l){const auto& level=t.faces[0][l];const auto g=layout(t.format,level.width,level.height);face_bytes+=std::size_t(g.columns)*g.rows*g.element;}
    // Cube faces follow each other directly (level 0 only, the mip count field 0xF, as vitaGL sets it).
    const std::size_t face_stride=face_bytes;
    image.bytes=face_stride*faces;
    image.data=allocate(image.bytes,t.cube?2048u:SCE_GXM_TEXTURE_ALIGNMENT,true);if(!image.data)return false;
    for(unsigned f=0;f<faces;++f){auto* out=static_cast<std::uint8_t*>(image.data)+face_stride*f;
        for(unsigned l=0;l<levels;++l){
            const auto& level=t.faces[f][l];const auto g=layout(t.format,level.width,level.height);
            swizzle(out,level.data.data(),g.columns,g.rows,g.element);out+=std::size_t(g.columns)*g.rows*g.element;}
    }
    image.levels=levels;
    const auto format=format_of(t.format);
    if(t.cube){
        // The control words of vitaGL's vglInitCubeTexture with mipCount 0 (sceGxmTextureInitCube takes
        // no 0xF count): log2 sizes, cube type, the faces packed one after the other.
        auto* w=reinterpret_cast<std::uint32_t*>(&image.texture);const auto f=std::uint32_t(format);
        w[0]=(0xFu<<17)|0x3E00090u|(f&0x80000000u);
        w[1]=std::uint32_t(31-__builtin_clz(t.height))|0x40000000u|(std::uint32_t(31-__builtin_clz(t.width))<<16)|(f&0x1F000000u);
        w[2]=std::uint32_t(reinterpret_cast<std::uintptr_t>(image.data))&0xFFFFFFFCu;
        w[3]=((f&0x7000u)<<16)|0x80000000u;
        return true;
    }
    if(int r=sceGxmTextureInitSwizzled(&image.texture,image.data,format,t.width,t.height,levels);r<0){
        char m[96];std::snprintf(m,sizeof m,"gxm texture %ux%u levels %u: init failed %08x",t.width,t.height,levels,unsigned(r));vita_trace(m);
        release(image.data);image.data=nullptr;return false;}
    return true;
}
bool make_linear_image(Image& image,unsigned width,unsigned height,const std::uint8_t* rgba){
    image=Image{};image.width=width;image.height=height;image.linear=true;
    image.bytes=std::size_t(image.stride())*height*4u;
    image.data=allocate(image.bytes,SCE_GXM_TEXTURE_ALIGNMENT,true);if(!image.data)return false;
    auto* out=static_cast<std::uint8_t*>(image.data);
    if(!rgba)std::memset(out,0,image.bytes);
    else for(unsigned y=0;y<height;++y)std::memcpy(out+std::size_t(y)*image.stride()*4u,rgba+std::size_t(y)*width*4u,std::size_t(width)*4u);
    if(sceGxmTextureInitLinear(&image.texture,image.data,SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR,width,height,1)<0){release(image.data);image.data=nullptr;return false;}
    return true;
}
void update_linear_image(Image& image,const std::uint8_t* rgba,unsigned width,unsigned height){
    Image fresh;
    if(!make_linear_image(fresh,width,height,rgba))return;
    release_later(image.data);image=fresh;
}
void free_image(Image& image){release_later(image.data);image.data=nullptr;}
}
