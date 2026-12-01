#include "enhancements/button_icons.hpp"
#include "enhancements/tweaks.hpp"
#include <algorithm>
#include <unordered_map>
#include <set>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <zlib.h>

namespace outrun::enhancements {
namespace {
std::uint32_t be32(const std::uint8_t* p){return std::uint32_t(p[0])<<24|std::uint32_t(p[1])<<16|std::uint32_t(p[2])<<8|p[3];}
std::uint32_t le32(const std::uint8_t* p){return std::uint32_t(p[0])|std::uint32_t(p[1])<<8|std::uint32_t(p[2])<<16|std::uint32_t(p[3])<<24;}
// One button per family for each window key (the order of window_key_icons()).
struct KeyButtons { const char* ps; const char* xbox; const char* nx; const char* vita; };
constexpr std::array<KeyButtons,WindowKeyIconCount> Buttons{{
    {"r2","rt","zr",nullptr},                           // 135 Tab: 0x2000 -> ZR (the Vita has no R2)
    {"dpad_right","dpad_right","dpad_right","dpad_right"},   // 136 Right
    {"dpad_left","dpad_left","dpad_left","dpad_left"},  // 137 Left
    // F1 / F2 (help-bar features 0x10 / 0x8000 and 0x20 / 0x4000, 6321E8): the left / top face
    // buttons by place, the ones game_host gives them (L / R only once the four face buttons are
    // taken, user 2026-10-18), not the PC device's L / R.
    {"triangle","y","x","triangle"},                    // 138 F2: the top face button
    {"square","x","y","square"},                        // 139 F1: the left face button
    {"circle","b","b","circle"},                        // 13A Esc: back, 0x4 -> B
    {"cross","a","a","cross"},                          // 13B Enter: confirm, 0x2 -> A
    {"dpad_down","dpad_down","dpad_down","dpad_down"},  // 13C Down
    {"dpad_up","dpad_up","dpad_up","dpad_up"}}};        // 13D Up
int paeth(int a,int b,int c){const int p=a+b-c,pa=std::abs(p-a),pb=std::abs(p-b),pc=std::abs(p-c);
    return pa<=pb&&pa<=pc?a:pb<=pc?b:c;}
std::uint16_t rgb565(int r,int g,int b){return std::uint16_t((r*31+127)/255<<11|(g*63+127)/255<<5|(b*31+127)/255);}
void unpack565(std::uint16_t c,int out[3]){
    const int r=c>>11&31,g=c>>5&63,b=c&31;out[0]=r<<3|r>>2;out[1]=g<<2|g>>4;out[2]=b<<3|b>>2;}
}

const std::array<WindowKeyIcon,WindowKeyIconCount>& window_key_icons(){
    static const std::array<WindowKeyIcon,WindowKeyIconCount> icons{{
        {0x135,{0,100,42,128},"Tab"},{0x136,{70,100,98,128},"Right"},{0x137,{98,100,126,128},"Left"},
        {0x138,{0,72,28,100},"F2"},{0x139,{28,72,56,100},"F1"},{0x13a,{56,72,84,100},"Esc"},
        {0x13b,{84,72,112,100},"Enter"},{0x13c,{0,44,28,72},"Down"},{0x13d,{42,100,70,128},"Up"}}};
    return icons;
}
const char* button_icon_name(ButtonFamily family,std::uint16_t scene){
    const auto& icons=window_key_icons();
    for(std::size_t i=0;i<icons.size();++i)if(icons[i].scene==scene){
        switch(family){
        case ButtonFamily::PlayStation:return Buttons[i].ps;
        case ButtonFamily::Xbox:return Buttons[i].xbox;
        case ButtonFamily::Switch:return Buttons[i].nx;
        case ButtonFamily::Vita:return Buttons[i].vita;
        default:return nullptr;
        }
    }
    return nullptr;
}
const char* button_family_dir(ButtonFamily f){
    return f==ButtonFamily::PlayStation?"ps":f==ButtonFamily::Xbox?"xbox":f==ButtonFamily::Switch?"switch":
           f==ButtonFamily::Vita?"vita":nullptr;
}
bool parse_button_icons(const std::string& value,int& out){
    std::string v;for(const char c:value)if(c!=' '&&c!='\t'&&c!='\r')v.push_back(char(c>='A'&&c<='Z'?c-'A'+'a':c));
    if(v=="auto"){out=-1;return true;}
    if(v=="ps"){out=int(ButtonFamily::PlayStation);return true;}
    if(v=="xbox"){out=int(ButtonFamily::Xbox);return true;}
    if(v=="switch"){out=int(ButtonFamily::Switch);return true;}
    if(v=="vita"){out=int(ButtonFamily::Vita);return true;}
    if(v=="off"||v=="0"){out=int(ButtonFamily::None);return true;}
    return false;
}
ButtonFamily button_family_default(){
#if defined(OR2_PS4)||defined(OR2_PS5)
    return ButtonFamily::PlayStation;
#elif defined(OR2_XBOX)
    return ButtonFamily::Xbox;
#elif defined(__SWITCH__)
    return ButtonFamily::Switch;
#elif defined(OR2_VITA)
    return ButtonFamily::Vita;
#else
    return ButtonFamily::None;   // the PC: keyboard keys (pad detection later)
#endif
}

bool decode_png(const std::uint8_t* data,std::size_t size,RgbaImage& out){
    static constexpr std::uint8_t Sig[8]{0x89,'P','N','G','\r','\n',0x1a,'\n'};
    if(!data||size<8||std::memcmp(data,Sig,8)!=0)return false;
    std::uint32_t w=0,h=0;std::uint8_t depth=0,type=0,interlace=0;
    std::vector<std::uint8_t> idat,palette,trns;
    for(std::size_t p=8;p+12<=size;){
        const auto len=be32(data+p);const auto* tag=data+p+4;
        if(len>size-p-12)return false;
        const auto* body=data+p+8;
        if(!std::memcmp(tag,"IHDR",4)){
            if(len<13)return false;
            w=be32(body);h=be32(body+4);depth=body[8];type=body[9];interlace=body[12];
        }else if(!std::memcmp(tag,"PLTE",4))palette.assign(body,body+len);
        else if(!std::memcmp(tag,"tRNS",4))trns.assign(body,body+len);
        else if(!std::memcmp(tag,"IDAT",4))idat.insert(idat.end(),body,body+len);
        else if(!std::memcmp(tag,"IEND",4))break;
        p+=12+std::size_t(len);
    }
    unsigned channels=0;
    switch(type){case 0:channels=1;break;case 2:channels=3;break;case 3:channels=1;break;case 4:channels=2;break;case 6:channels=4;break;default:return false;}
    if(depth!=8||interlace!=0||w==0||h==0||w>4096||h>4096||(type==3&&palette.size()<3))return false;
    const std::size_t stride=std::size_t(w)*channels;
    std::vector<std::uint8_t> raw(std::size_t(h)*(stride+1));
    uLongf got=uLongf(raw.size());
    if(uncompress(raw.data(),&got,idat.data(),uLong(idat.size()))!=Z_OK||got!=raw.size())return false;
    std::vector<std::uint8_t> img(std::size_t(h)*stride);
    for(std::uint32_t y=0;y<h;++y){
        const std::uint8_t f=raw[y*(stride+1)];const auto* src=raw.data()+y*(stride+1)+1;
        auto* row=img.data()+y*stride;const auto* up=y?row-stride:nullptr;
        for(std::size_t x=0;x<stride;++x){
            const int a=x>=channels?row[x-channels]:0,b=up?up[x]:0,c=(up&&x>=channels)?up[x-channels]:0;
            int v=src[x];
            switch(f){case 0:break;case 1:v+=a;break;case 2:v+=b;break;case 3:v+=(a+b)/2;break;case 4:v+=paeth(a,b,c);break;default:return false;}
            row[x]=std::uint8_t(v);
        }
    }
    out.width=w;out.height=h;out.pixels.assign(std::size_t(w)*h*4,0);
    for(std::size_t i=0;i<std::size_t(w)*h;++i){
        auto* o=out.pixels.data()+i*4;const auto* s=img.data()+i*channels;
        switch(type){
        case 0:o[0]=o[1]=o[2]=s[0];o[3]=255;break;
        case 4:o[0]=o[1]=o[2]=s[0];o[3]=s[1];break;
        case 2:o[0]=s[0];o[1]=s[1];o[2]=s[2];o[3]=255;break;
        case 6:std::memcpy(o,s,4);break;
        case 3:{const std::size_t k=s[0];if(k*3+2>=palette.size())return false;
            o[0]=palette[k*3];o[1]=palette[k*3+1];o[2]=palette[k*3+2];o[3]=k<trns.size()?trns[k]:255;break;}
        }
    }
    return true;
}

void dxt5_decode_block(const std::uint8_t* b,std::uint8_t rgba[64]){
    int alpha[8];alpha[0]=b[0];alpha[1]=b[1];
    if(alpha[0]>alpha[1])for(int i=1;i<7;++i)alpha[i+1]=((7-i)*alpha[0]+i*alpha[1])/7;
    else{for(int i=1;i<5;++i)alpha[i+1]=((5-i)*alpha[0]+i*alpha[1])/5;alpha[6]=0;alpha[7]=255;}
    std::uint64_t abits=0;for(int i=0;i<6;++i)abits|=std::uint64_t(b[2+i])<<(8*i);
    const std::uint16_t c0=std::uint16_t(b[8]|b[9]<<8),c1=std::uint16_t(b[10]|b[11]<<8);
    int col[4][3];unpack565(c0,col[0]);unpack565(c1,col[1]);
    for(int k=0;k<3;++k){
        if(c0>c1){col[2][k]=(2*col[0][k]+col[1][k])/3;col[3][k]=(col[0][k]+2*col[1][k])/3;}
        else{col[2][k]=(col[0][k]+col[1][k])/2;col[3][k]=0;}
    }
    const std::uint32_t cbits=le32(b+12);
    for(int i=0;i<16;++i){
        const int ci=int(cbits>>(2*i)&3u),ai=int(abits>>(3*i)&7u);
        rgba[i*4]=std::uint8_t(col[ci][0]);rgba[i*4+1]=std::uint8_t(col[ci][1]);rgba[i*4+2]=std::uint8_t(col[ci][2]);
        rgba[i*4+3]=std::uint8_t(alpha[ai]);
    }
}
void dxt5_encode_block(const std::uint8_t rgba[64],std::uint8_t* b){
    // Alpha: the 8-value mode between the block's extremes (a0 > a1), nearest index per pixel.
    int amin=255,amax=0;for(int i=0;i<16;++i){amin=std::min<int>(amin,rgba[i*4+3]);amax=std::max<int>(amax,rgba[i*4+3]);}
    std::uint64_t abits=0;
    if(amax==amin){b[0]=b[1]=std::uint8_t(amax);}
    else{
        b[0]=std::uint8_t(amax);b[1]=std::uint8_t(amin);
        int alpha[8]{amax,amin};for(int i=1;i<7;++i)alpha[i+1]=((7-i)*amax+i*amin)/7;
        for(int i=0;i<16;++i){int best=0,err=256;
            for(int k=0;k<8;++k){const int e=std::abs(alpha[k]-rgba[i*4+3]);if(e<err){err=e;best=k;}}
            abits|=std::uint64_t(best)<<(3*i);}
    }
    for(int i=0;i<6;++i)b[2+i]=std::uint8_t(abits>>(8*i));
    // Colour, four-colour mode, from the visible pixels (all of them when none is). Two endpoint
    // candidates, the one with the smaller error kept: the bounding box's corners, and the two
    // pixels farthest apart (a red ring on a grey disc: the box's corners are orange and dark, which
    // smeared the Circle icon, user 2026-10-18).
    bool vis[16];bool any=false;
    for(int pass=0;pass<2&&!any;++pass)for(int i=0;i<16;++i){vis[i]=pass==1||rgba[i*4+3]!=0;any|=vis[i];}
    int lo[3]{255,255,255},hi[3]{0,0,0};
    for(int i=0;i<16;++i)if(vis[i])for(int k=0;k<3;++k){lo[k]=std::min<int>(lo[k],rgba[i*4+k]);hi[k]=std::max<int>(hi[k],rgba[i*4+k]);}
    int far0=0,far1=0,fard=-1;
    for(int i=0;i<16;++i)if(vis[i])for(int j=i+1;j<16;++j)if(vis[j]){
        int d=0;for(int k=0;k<3;++k){const int e=rgba[i*4+k]-rgba[j*4+k];d+=e*e;}
        if(d>fard){fard=d;far0=i;far1=j;}}
    auto encode=[&](std::uint16_t c0,std::uint16_t c1,std::uint32_t& cbits)->long long{
        if(c0<c1)std::swap(c0,c1);
        cbits=0;long long total=0;
        int col[4][3];unpack565(c0,col[0]);unpack565(c1,col[1]);
        for(int k=0;k<3;++k){col[2][k]=(2*col[0][k]+col[1][k])/3;col[3][k]=(col[0][k]+2*col[1][k])/3;}
        const int n=c0!=c1?4:1;
        for(int i=0;i<16;++i){int best=0,err=1<<30;
            for(int c=0;c<n;++c){int e=0;for(int k=0;k<3;++k){const int d=col[c][k]-rgba[i*4+k];e+=d*d;}if(e<err){err=e;best=c;}}
            cbits|=std::uint32_t(best)<<(2*i);if(vis[i])total+=err;}
        return total;};
    std::uint16_t c0=rgb565(hi[0],hi[1],hi[2]),c1=rgb565(lo[0],lo[1],lo[2]);
    std::uint32_t cbits=0;long long err=encode(c0,c1,cbits);
    if(fard>0){
        const std::uint16_t f0=rgb565(rgba[far0*4],rgba[far0*4+1],rgba[far0*4+2]),f1=rgb565(rgba[far1*4],rgba[far1*4+1],rgba[far1*4+2]);
        std::uint32_t fbits=0;
        if(encode(f0,f1,fbits)<err){c0=f0;c1=f1;cbits=fbits;}
    }
    if(c0<c1)std::swap(c0,c1);
    if(c0==c1)cbits=0;
    b[8]=std::uint8_t(c0);b[9]=std::uint8_t(c0>>8);b[10]=std::uint8_t(c1);b[11]=std::uint8_t(c1>>8);
    for(int i=0;i<4;++i)b[12+i]=std::uint8_t(cbits>>(8*i));
}

void dxt1_decode_block(const std::uint8_t* b,std::uint8_t rgba[64]){
    const std::uint16_t c0=std::uint16_t(b[0]|b[1]<<8),c1=std::uint16_t(b[2]|b[3]<<8);
    int col[4][4];unpack565(c0,col[0]);unpack565(c1,col[1]);col[0][3]=col[1][3]=col[2][3]=255;col[3][3]=255;
    for(int k=0;k<3;++k){
        if(c0>c1){col[2][k]=(2*col[0][k]+col[1][k])/3;col[3][k]=(col[0][k]+2*col[1][k])/3;}
        else{col[2][k]=(col[0][k]+col[1][k])/2;col[3][k]=0;}
    }
    if(c0<=c1)col[3][3]=0;   // three colours and transparent
    const std::uint32_t bits=le32(b+4);
    for(int i=0;i<16;++i){const int ci=int(bits>>(2*i)&3u);for(int k=0;k<4;++k)rgba[i*4+k]=std::uint8_t(col[ci][k]);}
}
void dxt1_encode_block(const std::uint8_t rgba[64],std::uint8_t* b){
    // Alpha below 128 is cut (DXT1's one-bit alpha): with such a pixel, the three-colour mode.
    bool cut=false;int lo[3]{255,255,255},hi[3]{0,0,0};bool any=false;
    for(int i=0;i<16;++i){if(rgba[i*4+3]<128){cut=true;continue;}any=true;
        for(int k=0;k<3;++k){lo[k]=std::min<int>(lo[k],rgba[i*4+k]);hi[k]=std::max<int>(hi[k],rgba[i*4+k]);}}
    if(!any){lo[0]=lo[1]=lo[2]=hi[0]=hi[1]=hi[2]=0;}
    std::uint16_t c0=rgb565(hi[0],hi[1],hi[2]),c1=rgb565(lo[0],lo[1],lo[2]);
    if(cut?c0>c1:c0<c1)std::swap(c0,c1);
    if(!cut&&c0==c1&&c0!=0)c1=std::uint16_t(c0-1);   // keep four-colour mode (c0 > c1)
    int col[4][3];unpack565(c0,col[0]);unpack565(c1,col[1]);
    for(int k=0;k<3;++k){
        if(!cut){col[2][k]=(2*col[0][k]+col[1][k])/3;col[3][k]=(col[0][k]+2*col[1][k])/3;}
        else{col[2][k]=(col[0][k]+col[1][k])/2;col[3][k]=0;}
    }
    std::uint32_t bits=0;
    for(int i=0;i<16;++i){
        int best=0;
        if(cut&&rgba[i*4+3]<128)best=3;
        else{int err=1<<30;
            for(int c=0;c<(cut?3:4);++c){int e=0;for(int k=0;k<3;++k){const int d=col[c][k]-rgba[i*4+k];e+=d*d;}if(e<err){err=e;best=c;}}}
        bits|=std::uint32_t(best)<<(2*i);
    }
    b[0]=std::uint8_t(c0);b[1]=std::uint8_t(c0>>8);b[2]=std::uint8_t(c1);b[3]=std::uint8_t(c1>>8);
    for(int i=0;i<4;++i)b[4+i]=std::uint8_t(bits>>(8*i));
}

static std::vector<std::uint8_t> fit_button_image(const RgbaImage& image,unsigned cw,unsigned ch,float margin){
    const float s=std::min((float(cw)-margin)/float(image.width),(float(ch)-margin)/float(image.height));
    const float dw=float(image.width)*s,dh=float(image.height)*s,ox=(float(cw)-dw)*0.5f,oy=(float(ch)-dh)*0.5f;
    std::vector<std::uint8_t> fit(std::size_t(cw)*ch*4,0);
    for(unsigned y=0;y<ch;++y)for(unsigned x=0;x<cw;++x){
        float acc[4]{};
        for(unsigned sy=0;sy<4;++sy)for(unsigned sx=0;sx<4;++sx){
            const float fx=(float(x)+(float(sx)+0.5f)/4.f-ox)/s,fy=(float(y)+(float(sy)+0.5f)/4.f-oy)/s;
            if(fx<0||fy<0||fx>=float(image.width)||fy>=float(image.height))continue;
            const auto* p=image.pixels.data()+(std::size_t(fy)*image.width+std::size_t(fx))*4;
            const float a=float(p[3])/255.f;
            acc[0]+=float(p[0])*a;acc[1]+=float(p[1])*a;acc[2]+=float(p[2])*a;acc[3]+=a;
        }
        auto* o=fit.data()+(std::size_t(y)*cw+x)*4;
        if(acc[3]>0){for(int k=0;k<3;++k)o[k]=std::uint8_t(std::lround(std::min(255.f,acc[k]/acc[3])));
            o[3]=std::uint8_t(std::lround(std::min(255.f,acc[3]/16.f*255.f)));}
    }
    return fit;
}

static bool draw_icon_level(std::vector<std::uint8_t>& dds,const std::array<std::uint16_t,4>& crop,const RgbaImage& image){
    if(dds.size()<128||std::memcmp(dds.data(),"DDS ",4)!=0)return false;
    const bool dxt5=std::memcmp(dds.data()+84,"DXT5",4)==0,dxt1=std::memcmp(dds.data()+84,"DXT1",4)==0;
    const bool bgra=le32(dds.data()+80)==0x41u&&le32(dds.data()+88)==32u&&
        le32(dds.data()+92)==0xff0000u&&le32(dds.data()+96)==0xff00u&&
        le32(dds.data()+100)==0xffu&&le32(dds.data()+104)==0xff000000u;
    if(!dxt5&&!dxt1&&!bgra)return false;
    const std::size_t block_bytes=dxt5?16:8;
    const std::uint32_t h=le32(dds.data()+12),w=le32(dds.data()+16),mips=le32(dds.data()+28);
    const std::size_t bw=(w+3)/4,bh=(h+3)/4;
    if(mips>1||w==0||h==0||dds.size()<128+(bgra?std::size_t(w)*h*4:bw*bh*block_bytes))return false;
    const unsigned l=crop[0],t=crop[1],r=crop[2],b=crop[3];
    if(l>=r||t>=b||r>w||b>h||image.width==0||image.height==0||image.pixels.size()<std::size_t(image.width)*image.height*4)return false;
    // The image fitted into the crop, aspect kept, centred; premultiplied 4x4 supersampling. A button
    // crop (up to 42 pixels) keeps a one-pixel transparent border: the sprite quad ends at the crop,
    // so a disc touching it lost its anti-aliased right edge under the filtering (user 2026-10-18).
    const unsigned cw=r-l,ch=b-t;
    const float margin=(cw<=42u&&ch<=42u)?2.0f:0.0f;
    const auto fit=fit_button_image(image,cw,ch,margin);
    if(bgra){
        // Arcade HUD composition produces an uncompressed atlas. Apply the
        // platform prompts last, with the same bottom-up rows as retail DDS.
        for(unsigned y=t;y<b;++y)for(unsigned x=l;x<r;++x){
            const auto* from=fit.data()+(std::size_t(y-t)*cw+x-l)*4;
            auto* to=dds.data()+128+(std::size_t(h-1-y)*w+x)*4;
            to[0]=from[2];to[1]=from[1];to[2]=from[0];to[3]=from[3];
        }
        return true;
    }
    // Upright row y is the DDS's row h-1-y. Every block the crop touches: decode, replace, encode.
    const unsigned row0=h-b,row1=h-t;   // DDS rows [row0, row1)
    for(unsigned by=row0/4;by<(row1+3)/4;++by)for(unsigned bx=l/4;bx<(r+3)/4;++bx){
        auto* block=dds.data()+128+(std::size_t(by)*bw+bx)*block_bytes;
        std::uint8_t px[64];if(dxt5)dxt5_decode_block(block,px);else dxt1_decode_block(block,px);
        for(unsigned j=0;j<4;++j)for(unsigned i=0;i<4;++i){
            const unsigned x=bx*4+i,row=by*4+j;
            if(x<l||x>=r||row<row0||row>=row1)continue;
            const unsigned uy=h-1-row;
            std::memcpy(px+(j*4+i)*4,fit.data()+(std::size_t(uy-t)*cw+(x-l))*4,4);
        }
        if(dxt5)dxt5_encode_block(px,block);else dxt1_encode_block(px,block);
    }
    return true;
}

// Patch every mip with the same upright footprint. Validate the complete chain before writing;
// HD replacements may contain mips even though the retail UI atlases have only level zero.
bool dxt5_draw_icon(std::vector<std::uint8_t>& dds,const std::array<std::uint16_t,4>& crop,const RgbaImage& image){
    if(dds.size()<128||std::memcmp(dds.data(),"DDS ",4))return false;
    const bool bc3=!std::memcmp(dds.data()+84,"DXT5",4),bc1=!std::memcmp(dds.data()+84,"DXT1",4);
    const bool bgra=le32(dds.data()+80)==0x41u&&le32(dds.data()+88)==32u&&
        le32(dds.data()+92)==0xff0000u&&le32(dds.data()+96)==0xff00u&&
        le32(dds.data()+100)==0xffu&&le32(dds.data()+104)==0xff000000u;
    const auto w=le32(dds.data()+16),h=le32(dds.data()+12),levels=std::max(1u,le32(dds.data()+28));
    if((!bc3&&!bc1&&!bgra)||!w||!h||w>65535u||h>65535u||levels>16u||crop[0]>=crop[2]||crop[1]>=crop[3]||crop[2]>w||crop[3]>h)return false;
    std::size_t end=128;auto mw=w,mh=h;
    for(unsigned level=0;level<levels;++level){
        const std::size_t bytes=bgra?std::size_t(mw)*mh*4:std::size_t((mw+3)/4)*((mh+3)/4)*(bc3?16u:8u);
        if(bytes>dds.size()-std::min(end,dds.size()))return false;
        end+=bytes;if(level+1<levels&&mw==1&&mh==1)return false;
        mw=std::max(1u,mw/2);mh=std::max(1u,mh/2);
    }
    std::size_t at=128;mw=w;mh=h;
    for(unsigned level=0;level<levels;++level){
        const std::size_t bytes=bgra?std::size_t(mw)*mh*4:std::size_t((mw+3)/4)*((mh+3)/4)*(bc3?16u:8u);
        std::vector<std::uint8_t> mip(dds.begin(),dds.begin()+128);mip.insert(mip.end(),dds.begin()+at,dds.begin()+at+bytes);
        auto put=[&](unsigned off,std::uint32_t v){for(unsigned k=0;k<4;++k)mip[off+k]=std::uint8_t(v>>(k*8));};
        put(12,mh);put(16,mw);put(28,1);
        const std::array<std::uint16_t,4> c{std::uint16_t(std::uint64_t(crop[0])*mw/w),std::uint16_t(std::uint64_t(crop[1])*mh/h),
            std::uint16_t((std::uint64_t(crop[2])*mw+w-1)/w),std::uint16_t((std::uint64_t(crop[3])*mh+h-1)/h)};
        if(!draw_icon_level(mip,c,image))return false;
        std::copy(mip.begin()+128,mip.end(),dds.begin()+at);
        at+=bytes;mw=std::max(1u,mw/2);mh=std::max(1u,mh/2);
    }
    return true;
}

namespace {
std::optional<RgbaImage> read_png(const std::string& path){
    std::ifstream in(path,std::ios::binary);if(!in)return std::nullopt;
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
    RgbaImage image;if(!decode_png(bytes.data(),bytes.size(),image)){std::fprintf(stderr,"[button_icons] %s: not a supported PNG\n",path.c_str());return std::nullopt;}
    return image;
}
#include "enhancements/button_icons_data.inc"   // Project artwork only
std::optional<RgbaImage> find_png(const EmbeddedButtonIcon* icons,std::size_t count,const char* dir,const char* name){
    for(std::size_t i=0;i<count;++i)if(!std::strcmp(icons[i].family,dir)&&!std::strcmp(icons[i].name,name)){
        RgbaImage image;if(decode_png(icons[i].data,icons[i].size,image))return image;
        std::fprintf(stderr,"[button_icons] built-in %s/%s: not a supported PNG\n",dir,name);return std::nullopt;
    }
    return std::nullopt;
}
// The DDS of texture `index` in an inflated XST, as pc_sprite_bank_load_xst reads it.
bool xst_texture(std::vector<std::uint8_t>& xst,unsigned index,std::size_t& at,std::size_t& size){
    if(xst.size()<8)return false;
    const std::uint32_t meta=le32(xst.data()),pixels=le32(xst.data()+4);
    if(std::uint64_t(meta)+pixels+8u!=xst.size()||meta<32)return false;
    const std::size_t table=0xcu+le32(xst.data()+8+4),count=le32(xst.data()+8+8);
    if(index>=count||table+(index+1)*0x14u>meta)return false;
    const auto* e=xst.data()+8+table+index*0x14u;
    at=8u+meta+le32(e+4);size=le32(e+0x10);
    return e[0xd]!=0&&size>=128&&at<=xst.size()&&size<=xst.size()-at;
}
}
ButtonIconSets button_icon_sets_built_in(){
    // The release packager checks that the project artwork is embedded.
    static volatile const char marker[]="OR2-CUSTOM-BUTTON-ICONS-1";(void)marker[0];
    return {nullptr,0,true};
}
const std::vector<ButtonImageTarget>& button_image_targets(){
    static const std::vector<ButtonImageTarget> targets=[]{
        std::vector<ButtonImageTarget> t;
        for(const auto& icon:window_key_icons())t.push_back({ButtonIconBank,ButtonIconTexture,icon.crop,icon.scene,nullptr,false});
        // GAME: continue / retry / next / exit (scenes 0x68..0x6B) use their own key tiles,
        // not the window atlas. 49D9C0 reads feature 4/8/0x10 = confirm / back / retry: the retry
        // tile (the PC's F1) shows F1's X button, which game_host's map_pad gives the job of L in
        // mode 35.
        // dy: measured on the PS5's race-end screen (4K capture, 11-03): the buttons sat 2 to 4 units
        // above the middle of their text.
        t.push_back({0x2b,1,{833,217,861,245},0x13a,nullptr,false,3.5f});
        t.push_back({0x2b,1,{861,217,889,245},0x13b,nullptr,false,3.5f});
        t.push_back({0x2b,1,{996,40,1024,68},0x139,nullptr,false,2.0f});
        // CONGRATS: both the original pad-A and keyboard-Enter variants mean confirm.
        t.push_back({0x42,1,{425,230,453,258},0x13b,nullptr,false});
        t.push_back({0x42,1,{453,230,481,258},0x13b,nullptr,false});
        // SUMO_FE: car-class / music-list / rankings Tab, separate from ETC's window Tab.
        t.push_back({0x44,126,{664,156,706,184},0x135,nullptr,true,2.0f});   // align with CHANGE CLASS
        return t;
    }();
    return targets;
}
const char* button_target_name(ButtonFamily family,const ButtonImageTarget& t){
    return t.name?t.name:button_icon_name(family,t.scene);
}
unsigned button_icons_patch_texture_dir(std::uint32_t bank,std::uint32_t texture,std::uint32_t language,
                                 std::vector<std::uint8_t>& dds,std::uint32_t original_width,std::uint32_t original_height,ButtonFamily family,
                                 const std::string& dir,const ButtonIconSets& sets){
    (void)language;
    if(family==ButtonFamily::None||!original_width||!original_height||dds.size()<128)return 0;
    const auto width=le32(dds.data()+16),height=le32(dds.data()+12);
    if(!width||!height||width>65535u||height>65535u)return 0;
    const char* fam=button_family_dir(family);
    auto image_for=[&](const std::string& name)->std::optional<RgbaImage>{
        if(!dir.empty())if(auto i=read_png(dir+"/"+name+".png"))return i;
        const char* custom_family=family==ButtonFamily::Vita?"ps":fam;
        if(sets.custom)if(auto i=find_png(CustomButtonIcons.data(),CustomButtonIcons.size(),custom_family,name.c_str()))return i;
        if(auto i=find_png(sets.icons,sets.count,fam,name.c_str()))return i;
        return std::nullopt;
    };
    unsigned done=0;
    for(const auto& t:button_image_targets()){
        if(t.bank!=bank||t.texture!=texture)continue;
        if(t.crop[2]>original_width||t.crop[3]>original_height)continue;
        const char* name=button_target_name(family,t);if(!name)continue;
        auto image=image_for(name);
        // White artwork on a light panel uses the menu text's dark grey instead.
        if(image&&t.light){
            std::uint64_t sum{},count{};auto& p=image->pixels;
            for(std::size_t i=0;i+3<p.size();i+=4)if(p[i+3]>127){sum+=p[i]+p[i+1]+p[i+2];count+=3;}
            if(count&&sum/count>200)for(std::size_t i=0;i+3<p.size();i+=4){p[i]=0x3f;p[i+1]=0x47;p[i+2]=0x4a;}
        }
        const std::array<std::uint16_t,4> crop{
            std::uint16_t(std::uint64_t(t.crop[0])*width/original_width),std::uint16_t(std::uint64_t(t.crop[1])*height/original_height),
            std::uint16_t((std::uint64_t(t.crop[2])*width+original_width-1)/original_width),
            std::uint16_t((std::uint64_t(t.crop[3])*height+original_height-1)/original_height)};
        if(image&&dxt5_draw_icon(dds,crop,*image))++done;
    }
    return done;
}
unsigned button_icons_patch_bank(std::uint32_t bank,std::uint32_t language,std::vector<std::uint8_t>& xst,ButtonFamily family,
                                 const std::string& dir,const ButtonIconSets& sets){
    if(family==ButtonFamily::None)return 0;
    unsigned done=0;std::vector<std::uint32_t> patched;
    for(const auto& t:button_image_targets()){
        if(t.bank!=bank||std::find(patched.begin(),patched.end(),t.texture)!=patched.end())continue;
        patched.push_back(t.texture);
        std::size_t at{},size{};if(!xst_texture(xst,t.texture,at,size))continue;
        std::vector<std::uint8_t> dds(xst.begin()+at,xst.begin()+at+size);
        done+=button_icons_patch_texture_dir(bank,t.texture,language,dds,le32(dds.data()+16),le32(dds.data()+12),family,dir,sets);
        std::copy(dds.begin(),dds.end(),xst.begin()+at);
    }
    return done;
}
unsigned button_icons_patch_xst_dir(std::vector<std::uint8_t>& xst,ButtonFamily family,const std::string& dir,const ButtonIconSets& sets){
    return button_icons_patch_bank(ButtonIconBank,0,xst,family,dir,sets);
}

#if OR2_ENHANCEMENTS
namespace { int g_option=-1;bool g_reload{}; }
namespace {
struct QuadOffset { float u0,v0,u1,v1,dy; };
std::unordered_map<std::uint32_t,std::vector<QuadOffset>> g_quad_offsets;   // device texture -> its targets with a dy
std::unordered_map<std::uint32_t,std::vector<std::uint32_t>> g_bank_textures;  // bank -> the textures noted
struct PromptTexture { ButtonImageTarget target; std::uint32_t texture; };
std::unordered_map<std::uint32_t,std::vector<PromptTexture>> g_prompt_textures;
}
void button_icons_note_bank(std::uint32_t bank,const std::vector<std::uint32_t>& textures){
    for(const auto t:g_bank_textures[bank]){g_quad_offsets.erase(t);g_prompt_textures.erase(t);}   // the bank's previous load
    g_bank_textures[bank]=textures;
    const auto family=button_family();
    for(const auto& t:button_image_targets()){   // crops in the original atlas' texels
        if(t.bank!=bank||t.dy==0.f||t.texture>=textures.size()||!textures[t.texture]||!button_target_name(family,t))continue;
        g_quad_offsets[textures[t.texture]].push_back({float(t.crop[0]),float(t.crop[1]),float(t.crop[2]),float(t.crop[3]),t.dy});
    }
}
void button_icons_note_prompt(std::uint32_t source,const ButtonImageTarget& target,std::uint32_t replacement){
    if(source&&replacement)g_prompt_textures[source].push_back({target,replacement});
}
std::uint32_t button_icon_prompt_texture(std::uint32_t source,float u0,float v0,float u1,float v1,float height){
    if(button_family()==ButtonFamily::None)return 0;
    const auto it=g_prompt_textures.find(source);if(it==g_prompt_textures.end())return 0;
    for(const auto& p:it->second){
        const auto& q=p.target.crop;
        if(std::fabs(u0-q[0])>1.01f||std::fabs(u1-q[2])>1.01f)continue;
        if((std::fabs(v0-q[1])<=1.01f&&std::fabs(v1-q[3])<=1.01f)||
           (std::fabs(v0-(height-q[3]))<=1.01f&&std::fabs(v1-(height-q[1]))<=1.01f))return p.texture;
    }
    return 0;
}
bool button_icons_prompt_hd(const ButtonImageTarget& target,std::vector<std::uint8_t>& out){
    const auto family=button_family();const char* name=button_target_name(family,target);
    if(family==ButtonFamily::None||!name)return false;
    const auto& options=tweaks_options_path();const auto slash=options.find_last_of("/\\");
    const auto home=slash==std::string::npos?std::string("."):options.substr(0,slash);
    const auto* fam=button_family_dir(family);
    auto artwork=read_png(home+"/enhancements/buttons/"+fam+"/"+name+".png");
    if(!artwork)artwork=find_png(CustomButtonIcons.data(),CustomButtonIcons.size(),family==ButtonFamily::Vita?"ps":fam,name);
    if(!artwork)return false;
    const unsigned width=(target.crop[2]-target.crop[0])*4u,height=(target.crop[3]-target.crop[1])*4u;
    if(target.light){
        std::uint64_t sum{},count{};auto& p=artwork->pixels;
        for(std::size_t i=0;i+3<p.size();i+=4)if(p[i+3]>127){sum+=p[i]+p[i+1]+p[i+2];count+=3;}
        if(count&&sum/count>200)for(std::size_t i=0;i+3<p.size();i+=4){p[i]=0x3f;p[i+1]=0x47;p[i+2]=0x4a;}
    }
    const auto fit=fit_button_image(*artwork,width,height,0.f);
    std::vector<std::uint8_t> dds(128+std::size_t(width)*height*4);
    std::memcpy(dds.data(),"DDS ",4);
    const auto put=[&](unsigned at,std::uint32_t word){std::memcpy(dds.data()+at,&word,4);};
    put(4,124);put(8,0x100f);put(12,height);put(16,width);put(20,width*4);put(28,1);
    put(76,32);put(80,0x41);put(88,32);put(92,0xff0000);put(96,0xff00);put(100,0xff);put(104,0xff000000);put(108,0x1000);
    for(unsigned y=0;y<height;++y)for(unsigned x=0;x<width;++x){
        const auto* rgba=fit.data()+(std::size_t(y)*width+x)*4;
        auto* bgra=dds.data()+128+(std::size_t(height-1-y)*width+x)*4;
        bgra[0]=rgba[2];bgra[1]=rgba[1];bgra[2]=rgba[0];bgra[3]=rgba[3];
    }
    out=std::move(dds);return true;
}
float button_icon_quad_dy(std::uint32_t texture,float u0,float v0,float u1,float v1,float height){
    if(button_family()==ButtonFamily::None)return 0.f;
    const auto it=g_quad_offsets.find(texture);if(it==g_quad_offsets.end())return 0.f;
    if(static const bool trace=std::getenv("OR2_BUTTON_DY_TRACE")!=nullptr;trace){   // Port diagnostic: the rectangles asked
        static std::set<std::uint64_t> seen;const auto k=(std::uint64_t(texture)<<40)^(std::uint64_t(u0)<<30)^(std::uint64_t(v0)<<20)^(std::uint64_t(u1)<<10)^std::uint64_t(v1);
        if(seen.insert(k).second)std::fprintf(stderr,"[button_dy] tex %u rect %.1f,%.1f..%.1f,%.1f\n",texture,u0,v0,u1,v1);}
    const float e=1.f;   // a texel of slack: the half-texel offsets
    for(const auto& q:it->second){
        if(u0>=q.u0-e&&u1<=q.u1+e&&v0>=q.v0-e&&v1<=q.v1+e)return q.dy;
        if(height>0.f&&u0>=q.u0-e&&u1<=q.u1+e&&v0>=height-q.v1-e&&v1<=height-q.v0+e)return q.dy;   // rows bottom-up
    }
    return 0.f;
}
void button_icons_request_reload(){g_reload=true;}
bool button_icons_take_reload(){const bool r=g_reload;g_reload=false;return r;}
void set_button_icons_option(int value){g_option=value;}
int button_icons_option(){return g_option;}
ButtonFamily button_family(){return g_option<0?button_family_default():ButtonFamily(g_option);}
unsigned button_icons_patch_xst(std::uint32_t bank,std::uint32_t language,std::vector<std::uint8_t>& xst){
    const auto family=button_family();
    if(family==ButtonFamily::None)return 0;
    bool target=false;for(const auto& t:button_image_targets())target|=t.bank==bank;
    if(!target)return 0;
    const auto& options=tweaks_options_path();
    const auto slash=options.find_last_of("/\\");
    const std::string home=slash==std::string::npos?std::string("."):options.substr(0,slash);
    const std::string dir=home+"/enhancements/buttons/"+button_family_dir(family);
    const auto sets=button_icon_sets_built_in();
    const unsigned done=button_icons_patch_bank(bank,language,xst,family,dir,sets);
    static std::map<std::uint32_t,bool> said;
    if(!said[bank*8u+unsigned(family)]){said[bank*8u+unsigned(family)]=true;
        std::fprintf(stderr,"[button_icons] %s bank %02X: %u images (%s first, then project artwork)\n",button_family_dir(family),unsigned(bank),done,dir.c_str());}
    return done;
}
bool button_icons_window_hd(const std::uint8_t* source,std::size_t size,std::vector<std::uint8_t>& out){
    const auto family=button_family();
    if(family!=ButtonFamily::PlayStation&&family!=ButtonFamily::Xbox&&family!=ButtonFamily::Switch)return false;
    constexpr unsigned Original=128,Scale=4,Edge=Original*Scale;
    if(!source||size!=128+Original*Original||std::memcmp(source,"DDS ",4)!=0||
       le32(source+12)!=Original||le32(source+16)!=Original||
       le32(source+28)>1||std::memcmp(source+84,"DXT5",4)!=0)return false;

    const auto* family_name=button_family_dir(family);
    const auto& options=tweaks_options_path();
    const auto slash=options.find_last_of("/\\");
    const auto home=slash==std::string::npos?std::string("."):options.substr(0,slash);
    const auto directory=home+"/enhancements/buttons/"+family_name;
    std::vector<std::uint8_t> dds(128+Edge*Edge*4);
    std::memcpy(dds.data(),"DDS ",4);
    const auto put=[&](std::size_t offset,std::uint32_t word){std::memcpy(dds.data()+offset,&word,4);};
    put(4,124);put(8,0x100fu);put(12,Edge);put(16,Edge);put(20,Edge*4);put(28,1);
    put(76,32);put(80,0x41u);put(88,32);put(92,0xff0000u);put(96,0xff00u);
    put(100,0xffu);put(104,0xff000000u);put(108,0x1000u);
    const auto pixel=[&](unsigned x,unsigned y,const std::uint8_t* rgba){
        auto* bgra=dds.data()+128+(std::size_t(y)*Edge+x)*4;
        bgra[0]=rgba[2];bgra[1]=rgba[1];bgra[2]=rgba[0];bgra[3]=rgba[3];
    };
    // The original DDS is bottom-up. Keep its fallback glyphs and any other artwork in place.
    for(unsigned by=0;by<Original/4;++by)for(unsigned bx=0;bx<Original/4;++bx){
        std::uint8_t rgba[64];
        dxt5_decode_block(source+128+(by*(Original/4)+bx)*16,rgba);
        for(unsigned y=0;y<4;++y)for(unsigned x=0;x<4;++x)
            for(unsigned dy=0;dy<Scale;++dy)for(unsigned dx=0;dx<Scale;++dx)
                pixel((bx*4+x)*Scale+dx,(by*4+y)*Scale+dy,rgba+(y*4+x)*4);
    }
    bool replaced=false;
    for(const auto& icon:window_key_icons()){
        const char* name=button_icon_name(family,icon.scene);
        if(!name)continue;
        auto artwork=read_png(directory+"/"+name+".png");
        if(!artwork)artwork=find_png(CustomButtonIcons.data(),CustomButtonIcons.size(),family_name,name);
        if(!artwork)continue;
        const auto& c=icon.crop;
        const unsigned width=(c[2]-c[0])*Scale,height=(c[3]-c[1])*Scale;
        const auto fit=fit_button_image(*artwork,width,height,0.f);
        for(unsigned y=0;y<height;++y)for(unsigned x=0;x<width;++x)
            pixel(c[0]*Scale+x,Edge-1-c[1]*Scale-y,fit.data()+(std::size_t(y)*width+x)*4);
        replaced=true;
    }
    if(!replaced)return false;
    out=std::move(dds);
    return true;
}
unsigned button_icons_patch_texture(std::uint32_t bank,std::uint32_t texture,std::uint32_t language,std::vector<std::uint8_t>& dds,
                                    std::uint32_t original_width,std::uint32_t original_height){
    const auto family=button_family();if(family==ButtonFamily::None)return 0;
    const auto& options=tweaks_options_path();const auto slash=options.find_last_of("/\\");
    const std::string home=slash==std::string::npos?std::string("."):options.substr(0,slash);
    return button_icons_patch_texture_dir(bank,texture,language,dds,original_width,original_height,family,
        home+"/enhancements/buttons/"+button_family_dir(family),button_icon_sets_built_in());
}
#endif
}
