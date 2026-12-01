#pragma once
#include "enhancements/config.hpp"
#include "platform/frontend_text.hpp"
#include "system/dev_hooks.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <vector>
#if OR2_ENHANCEMENTS
#include <zlib.h>
#endif

namespace outrun::enhancements {
inline bool menu_font_enabled(){return platform::dev_hooks().experimental_menu_font&&!platform::dev_hooks().original_menu_font;}
#if OR2_ENHANCEMENTS
namespace menu_font_detail {
#include "enhancements/menu_font_data.inc"
}
inline bool apply_menu_font(platform::FrontendFont& font){
    if(!menu_font_enabled())return false;
    if(font.token!=9u||font.first!=32u||font.metrics.size()!=192u)return false;
    using namespace menu_font_detail;
    font.atlas_cell_width=font.atlas_cell_height=MenuFontCell;
    font.spacing_x=0.f;
    font.layout_metrics.resize(192);
    font.layout_ink.resize(192);
    for(unsigned i=0;i<192;++i){
        font.layout_metrics[i]={MenuFontOffsets[i],MenuFontAdvances[i]};
        font.layout_ink[i]={MenuFontInk[i][0],MenuFontInk[i][1]};
    }
    font.layout_pairs.assign(192*192,0.f);
    for(const auto& pair:MenuFontPairs)font.layout_pairs[pair.left*192+pair.right]=pair.adjustment;
    return true;
}
inline const std::vector<std::uint8_t>& menu_font_alpha(){
    using namespace menu_font_detail;
    static const std::vector<std::uint8_t> alpha=[] {
        std::vector<std::uint8_t> bytes(MenuFontWidth*MenuFontHeight);
        uLongf size=bytes.size();
        if(uncompress(bytes.data(),&size,MenuFontAlphaZ,sizeof(MenuFontAlphaZ))!=Z_OK||size!=bytes.size())bytes.clear();
        return bytes;
    }();
    return alpha;
}
// One baked alpha atlas, no runtime font rasterizer. Logical texels remain
// 512x256; both glyph geometry and texture selection are installed together.
inline bool menu_font_dds(std::vector<std::uint8_t>& out){
    if(!menu_font_enabled())return false;
    using namespace menu_font_detail;
    const auto& alpha=menu_font_alpha();
    if(alpha.empty())return false;
#if defined(__SWITCH__) || defined(OR2_VITA)
    constexpr unsigned divisor=2; // Whole-atlas 4x variant for lower resolutions.
#else
    constexpr unsigned divisor=1;
#endif
    constexpr unsigned width=MenuFontWidth/divisor,height=MenuFontHeight/divisor;
    out.assign(128+std::size_t(width)*height*4,255);
    std::fill(out.begin(),out.begin()+128,0);
    std::memcpy(out.data(),"DDS ",4);
    const auto word=[&](unsigned at,unsigned value){std::memcpy(out.data()+at,&value,4);};
    word(4,124);word(8,0x100fu);word(12,height);word(16,width);word(20,width*4);
    word(76,32);word(80,0x41);word(88,32);word(92,0x00ff0000);
    word(96,0x0000ff00);word(100,0x000000ff);word(104,0xff000000);word(108,0x1000);
    for(unsigned y=0;y<height;++y)for(unsigned x=0;x<width;++x){
        unsigned sum=0;
        for(unsigned dy=0;dy<divisor;++dy)for(unsigned dx=0;dx<divisor;++dx)
            sum+=alpha[std::size_t(y*divisor+dy)*MenuFontWidth+x*divisor+dx];
        out[128+(std::size_t(height-1-y)*width+x)*4+3]=std::uint8_t((sum+divisor*divisor/2)/(divisor*divisor));
    }
    return true;
}
#else
inline bool apply_menu_font(platform::FrontendFont&){return false;}
inline bool menu_font_dds(std::vector<std::uint8_t>&){return false;}
#endif
}
