#pragma once
// Shared replacements for ordinary menu lettering stored as sprite images.
// Animated transforms remain with the original sprite; decorative artwork is
// deliberately absent from the annotation table.
#include "enhancements/menu_font.hpp"
#include "platform/frontend_text.hpp"
#include <cmath>
#include <memory>
#include <map>
#include <string_view>

namespace outrun::enhancements {
struct MenuFontImageLabel {
    unsigned token;
    int left,top,right,bottom,ink_x,ink_y,cap_height;
    int ink_width,anchor,line_step;
    unsigned color;
    const char* text;
    float letter_spacing{},word_spacing{},scale_x{1.f};
};
inline constexpr MenuFontImageLabel MenuFontImageLabels[]{
#include "enhancements/menu_font_labels.inc"
};
inline const MenuFontImageLabel* menu_font_image_label(unsigned token,float left,float top,float right,float bottom){
#if OR2_ENHANCEMENTS
    if(!menu_font_enabled())return nullptr;
    const auto first=std::lower_bound(std::begin(MenuFontImageLabels),std::end(MenuFontImageLabels),token,
        [](const auto& entry,unsigned value){return entry.token<value;});
    for(auto entry=first;entry!=std::end(MenuFontImageLabels)&&entry->token==token;++entry)
        if(left==entry->left&&top==entry->top&&right==entry->right&&bottom==entry->bottom)return entry;
#endif
    return nullptr;
}
struct MenuFontLabelBitmap {
    std::shared_ptr<const std::vector<std::uint8_t>> dds;
    float width{},height{},top{};
};
inline MenuFontLabelBitmap menu_font_label_bitmap(std::string_view text,float line_step=17.f,unsigned align=0,float letter_spacing=0,float word_spacing=0){
    MenuFontLabelBitmap result;
#if OR2_ENHANCEMENTS
    using namespace menu_font_detail;
    const auto& alpha=menu_font_alpha();
    if(alpha.empty()||text.empty())return result;
    platform::FrontendFont font;
    font.token=9;font.first=32;font.width=font.height=17;font.metrics.resize(192);
    if(!apply_menu_font(font))return result;
    for(auto& metric:font.layout_metrics)metric[1]+=letter_spacing;
    font.layout_metrics[0][1]+=word_spacing;
    // This is an off-screen word texture, not a window at X=0. Negative
    // bearings must survive so the first A, J or accented i is never clipped.
    platform::FrontendTextStyle style;style.clip_left=-32768;style.clip_right=32767;
    platform::FrontendTextCursor cursor{};
    std::vector<platform::FrontendGlyph> glyphs;
    if(!platform::frontend_text_draw_advance(font,style,cursor,text,glyphs)||glyphs.empty())return result;
    float left=0,right=0,max_y=0;
    std::map<float,float> line_widths;
    for(const auto& glyph:glyphs)line_widths[glyph.y]=std::max(line_widths[glyph.y],glyph.x+float(glyph.right-glyph.left));
    float widest=0;for(const auto& line:line_widths)widest=std::max(widest,line.second);
    for(auto& glyph:glyphs){
        glyph.x+=(widest-line_widths[glyph.y])*(align==2?1.f:align==1?.5f:0.f);
        glyph.y=glyph.y/17.f*line_step;max_y=std::max(max_y,glyph.y);
    }
    for(const auto& glyph:glyphs){left=std::min(left,glyph.x);right=std::max(right,glyph.x+float(glyph.right-glyph.left));}
    const int start=int(std::floor(left*MenuFontScale)),width=int(std::ceil(right*MenuFontScale))-start;
    const int height=int(std::ceil(max_y*MenuFontScale))+MenuFontCell*MenuFontScale;
    if(width<=0||width>8192||height<=0||height>8192||std::uint64_t(width)*height>16u*1024u*1024u)return result;
    std::vector<std::uint8_t> mask(std::size_t(width)*height);
    for(const auto& glyph:glyphs){
        const int x0=int(std::round(glyph.x*MenuFontScale))-start;
        const int y0=int(std::round(glyph.y*MenuFontScale));
        for(int y=0;y<int(MenuFontCell*MenuFontScale);++y)for(int x=0;x<(glyph.right-glyph.left)*int(MenuFontScale);++x){
            const int dest=x0+x;if(dest<0||dest>=width)continue;
            const auto value=alpha[std::size_t(glyph.top*MenuFontScale+y)*MenuFontWidth+glyph.left*MenuFontScale+x];
            auto& pixel=mask[std::size_t(y+y0)*width+dest];
            pixel=std::uint8_t(pixel+value-(unsigned(pixel)*value+127)/255);
        }
    }
    int x0=width,x1=0,y0=height,y1=0;
    for(int y=0;y<height;++y)for(int x=0;x<width;++x)if(mask[std::size_t(y)*width+x]){
        x0=std::min(x0,x);x1=std::max(x1,x+1);y0=std::min(y0,y);y1=std::max(y1,y+1);
    }
    if(x1<=x0||y1<=y0)return result;
    const unsigned cropped_width=x1-x0,cropped_height=y1-y0;
    auto dds=std::make_shared<std::vector<std::uint8_t>>(128+std::size_t(cropped_width)*cropped_height*4,255);
    std::fill(dds->begin(),dds->begin()+128,0);std::memcpy(dds->data(),"DDS ",4);
    const auto word=[&](unsigned at,unsigned value){std::memcpy(dds->data()+at,&value,4);};
    word(4,124);word(8,0x100f);word(12,cropped_height);word(16,cropped_width);word(20,cropped_width*4);
    word(76,32);word(80,0x41);word(88,32);word(92,0x00ff0000);word(96,0x0000ff00);
    word(100,0x000000ff);word(104,0xff000000);word(108,0x1000);
    for(unsigned y=0;y<cropped_height;++y)for(unsigned x=0;x<cropped_width;++x)
        (*dds)[128+(std::size_t(cropped_height-1-y)*cropped_width+x)*4+3]=mask[std::size_t(y+y0)*width+x+x0];
    result.dds=std::move(dds);
    result.width=float(cropped_width)/MenuFontScale;result.height=float(cropped_height)/MenuFontScale;
    result.top=float(y0)/MenuFontScale;
#endif
    return result;
}
}
