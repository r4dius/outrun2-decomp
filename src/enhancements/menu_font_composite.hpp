#pragma once
// The licence card has lettering baked into its background, rather than
// separate SPRANI labels. Rebuild it from owned pixels and the shared font.
#include "enhancements/menu_font_labels.hpp"
#include "platform/pc_dds.hpp"
#if OR2_ENHANCEMENTS
#include "platform/pc_file_texture.hpp"
#endif
namespace outrun::enhancements {
inline bool menu_font_licence_card(unsigned bank,unsigned index,const platform::PcTextureFileRequest& source,std::vector<std::uint8_t>& out){
#if OR2_ENHANCEMENTS
    if(bank!=0x44u||index!=65u||!menu_font_enabled())return false;
    platform::PcDdsTexture local_texture;const platform::PcDdsTexture* texture=nullptr;
    const std::vector<std::uint8_t>* prepared_rgba=nullptr;
    if(source.decoded){
        auto& decoded=*source.decoded;
        if(!platform::pc_take_texture_file(decoded))return false;
        // This replacement is optional. A refused card/font must leave the
        // completed upload available to the ordinary texture creator.
        texture=&decoded.texture;
        if(!decoded.rgba.empty()&&!decoded.rgba[0].empty()&&decoded.rgba[0][0].size()==512u*512u*4)
            prepared_rgba=&decoded.rgba[0][0];
    }else{
        std::string error;if(!platform::pc_texture_file_parse(source,local_texture,error))return false;
        texture=&local_texture;
    }
    if(texture->width!=512||texture->height!=512)return false;
    std::vector<std::uint8_t> local_rgba;
    if(!prepared_rgba){local_rgba=platform::pc_dds_rgba(*texture,0,0);prepared_rgba=&local_rgba;}
    const auto& rgba=*prepared_rgba;if(rgba.size()!=512u*512u*4)return false;
    // The undecorated list panel above the card supplies its patterned paper.
    // Keep the card border, portrait, barcode and decorative identification.
    const auto pixel=[&](unsigned x,unsigned y){return rgba.data()+((511-y)*512+x)*4;};
    struct Label{unsigned x,y,w,h,cap,color;const char* text;int dx,dy;};
    constexpr Label labels[]{
        {9,319,145,21,14,0x969fad,"OUTRUN LICENSE",0,0},
        {87,389,102,17,11,0x172d4c,"1. COMPLETE:",122,10},
        {87,412,102,17,11,0x172d4c,"2. VS RANK:",123,10},
        {87,435,102,17,11,0x172d4c,"3. WIN RATIO:",121,-45},
        {87,458,102,17,11,0x172d4c,"4. DRIVE TIME:",118,4},
        {9,489,28,19,15,0x172d4c,"OM",0,0}};
#if defined(__SWITCH__) || defined(OR2_VITA)
    constexpr unsigned scale=4;
#else
    constexpr unsigned scale=8;
#endif
    constexpr unsigned width=512*scale;
    out.assign(128+std::size_t(width)*width*4,0);
    const auto word=[&](unsigned at,unsigned v){std::memcpy(out.data()+at,&v,4);};
    std::memcpy(out.data(),"DDS ",4);word(4,124);word(8,0x100f);word(12,width);word(16,width);word(20,width*4);
    word(76,32);word(80,0x41);word(88,32);word(92,0x00ff0000);word(96,0x0000ff00);word(100,0x000000ff);word(104,0xff000000);word(108,0x1000);
    for(unsigned y=0;y<width;++y)for(unsigned x=0;x<width;++x)
        std::memcpy(out.data()+128+(std::size_t(width-1-y)*width+x)*4,pixel(x/scale,y/scale),4);
    for(const auto& label:labels){
        for(unsigned y=0;y<label.h*scale;++y)for(unsigned x=0;x<label.w*scale;++x){
            // Erase only the old ink and its compressed one-pixel fringe.
            // The clean patterned paper on the right supplies matching donor
            // pixels; leaving the remaining paper intact avoids visible boxes.
            bool ink=false;const int threshold=label.color==0x969fadu?205:145;
            for(int yy=-1;yy<=1;++yy)for(int xx=-1;xx<=1;++xx){
                const auto* p=pixel(unsigned(int(label.x+x/scale)+xx),unsigned(int(label.y+y/scale)+yy));
                ink|=std::min({p[0],p[1],p[2]})<threshold;
            }
            if(!ink)continue;
            const auto* background=label.dx?pixel(label.x+x/scale+label.dx,unsigned(int(label.y+y/scale)+label.dy)):pixel(280,label.y+y/scale);
            std::memcpy(out.data()+128+(std::size_t(width-1-label.y*scale-y)*width+label.x*scale+x)*4,background,4);
        }
        const auto bitmap=menu_font_label_bitmap(label.text);if(!bitmap.dds)return false;
        unsigned bw{},bh{};std::memcpy(&bw,bitmap.dds->data()+16,4);std::memcpy(&bh,bitmap.dds->data()+12,4);
        const float factor=float(label.cap)*scale/(85.f/8.f);
        const unsigned dw=unsigned(std::ceil(bitmap.width*factor)),dh=unsigned(std::ceil(bitmap.height*factor));
        for(unsigned y=0;y<dh&&y<label.h*scale;++y)for(unsigned x=0;x<dw&&x<label.w*scale;++x){
            const unsigned sx=std::min(bw-1,unsigned(x*8/factor)),sy=std::min(bh-1,unsigned(y*8/factor));
            const unsigned alpha=(*bitmap.dds)[128+(std::size_t(bh-1-sy)*bw+sx)*4+3];
            auto* dest=out.data()+128+(std::size_t(width-1-label.y*scale-y)*width+label.x*scale+x)*4;
            for(unsigned c=0;c<3;++c)dest[c]=std::uint8_t((dest[c]*(255-alpha)+((label.color>>(16-c*8))&255)*alpha+127)/255);
        }
    }
    // The renderer's uncompressed DDS path expects BGRA byte order.
    for(std::size_t at=128;at<out.size();at+=4)std::swap(out[at],out[at+2]);
    return true;
#else
    return false;
#endif
}
}
