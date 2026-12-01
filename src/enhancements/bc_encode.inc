// Included by texture_packs.cpp (built wherever the HD texture packs are): bc_encode.hpp.
#include "enhancements/bc_encode.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace outrun::enhancements {
namespace {
constexpr std::uint32_t FourDxt1=0x31545844u,FourDxt3=0x33545844u,FourDxt5=0x35545844u;
std::uint32_t rd32(const std::uint8_t* p){std::uint32_t v;std::memcpy(&v,p,4);return v;}
void wr32(std::uint8_t* p,std::uint32_t v){std::memcpy(p,&v,4);}
struct Rgb {float r,g,b;};
std::uint16_t pack565(float r,float g,float b){
    auto q=[](float v,int top){const int x=int(std::lround(std::clamp(v,0.f,255.f)*float(top)/255.f));return std::clamp(x,0,top);};
    return std::uint16_t((q(r,31)<<11)|(q(g,63)<<5)|q(b,31));
}
Rgb unpack565(std::uint16_t c){
    const int r=(c>>11)&31,g=(c>>5)&63,b=c&31;
    return {float((r<<3)|(r>>2)),float((g<<2)|(g>>4)),float((b<<3)|(b>>2))};
}
float dist2(const Rgb& a,const Rgb& b){const float x=a.r-b.r,y=a.g-b.g,z=a.b-b.b;return x*x+y*y+z*z;}
// The four colours of endpoints c0, c1 in four-colour mode.
std::array<Rgb,4> palette(std::uint16_t c0,std::uint16_t c1){
    const Rgb a=unpack565(c0),b=unpack565(c1);
    return {a,b,Rgb{(2*a.r+b.r)/3,(2*a.g+b.g)/3,(2*a.b+b.b)/3},Rgb{(a.r+2*b.r)/3,(a.g+2*b.g)/3,(a.b+2*b.b)/3}};
}
// Nearest palette entries for the 16 texels; the summed squared error.
float assign(const Rgb (&px)[16],std::uint16_t c0,std::uint16_t c1,std::uint8_t (&idx)[16]){
    const auto p=palette(c0,c1);float err=0;
    for(unsigned i=0;i<16;++i){unsigned best=0;float bd=dist2(px[i],p[0]);
        for(unsigned k=1;k<4;++k)if(const float d=dist2(px[i],p[k]);d<bd){bd=d;best=k;}
        idx[i]=std::uint8_t(best);err+=bd;}
    return err;
}
// One colour block (8 bytes): endpoints along the texels' principal axis, then a least-squares
// refit of the endpoints to the chosen indices; always four-colour mode (c0 > c1) or one colour.
void encode_colour(const Rgb (&px)[16],std::uint8_t* out){
    Rgb mean{0,0,0};for(const auto& p:px){mean.r+=p.r;mean.g+=p.g;mean.b+=p.b;}
    mean.r/=16;mean.g/=16;mean.b/=16;
    float c[6]{};   // rr rg rb gg gb bb
    for(const auto& p:px){const float r=p.r-mean.r,g=p.g-mean.g,b=p.b-mean.b;c[0]+=r*r;c[1]+=r*g;c[2]+=r*b;c[3]+=g*g;c[4]+=g*b;c[5]+=b*b;}
    Rgb lo=px[0],hi=px[0];
    for(const auto& p:px){lo={std::min(lo.r,p.r),std::min(lo.g,p.g),std::min(lo.b,p.b)};hi={std::max(hi.r,p.r),std::max(hi.g,p.g),std::max(hi.b,p.b)};}
    Rgb axis{hi.r-lo.r,hi.g-lo.g,hi.b-lo.b};
    for(int it=0;it<4;++it){
        const Rgb v{c[0]*axis.r+c[1]*axis.g+c[2]*axis.b,c[1]*axis.r+c[3]*axis.g+c[4]*axis.b,c[2]*axis.r+c[4]*axis.g+c[5]*axis.b};
        const float n=std::max({std::fabs(v.r),std::fabs(v.g),std::fabs(v.b)});
        if(n<1e-6f)break;
        axis={v.r/n,v.g/n,v.b/n};
    }
    float pmin=1e30f,pmax=-1e30f;Rgb emin=mean,emax=mean;
    for(const auto& p:px){const float d=(p.r-mean.r)*axis.r+(p.g-mean.g)*axis.g+(p.b-mean.b)*axis.b;
        if(d<pmin){pmin=d;emin=p;}if(d>pmax){pmax=d;emax=p;}}
    std::uint16_t c0=pack565(emax.r,emax.g,emax.b),c1=pack565(emin.r,emin.g,emin.b);
    std::uint8_t idx[16];float err=assign(px,c0,c1,idx);
    // Refit: texel = a*e0 + b*e1 with (a, b) of its index; solve the 2x2 normal equations per channel.
    {static constexpr float W[4][2]{{1,0},{0,1},{2.f/3,1.f/3},{1.f/3,2.f/3}};
     float aa=0,ab=0,bb=0;Rgb ax{0,0,0},bx{0,0,0};
     for(unsigned i=0;i<16;++i){const float a=W[idx[i]][0],b=W[idx[i]][1];aa+=a*a;ab+=a*b;bb+=b*b;
         ax.r+=a*px[i].r;ax.g+=a*px[i].g;ax.b+=a*px[i].b;bx.r+=b*px[i].r;bx.g+=b*px[i].g;bx.b+=b*px[i].b;}
     const float det=aa*bb-ab*ab;
     if(std::fabs(det)>1e-6f){
         const Rgb e0{(bb*ax.r-ab*bx.r)/det,(bb*ax.g-ab*bx.g)/det,(bb*ax.b-ab*bx.b)/det};
         const Rgb e1{(aa*bx.r-ab*ax.r)/det,(aa*bx.g-ab*ax.g)/det,(aa*bx.b-ab*ax.b)/det};
         const std::uint16_t r0=pack565(e0.r,e0.g,e0.b),r1=pack565(e1.r,e1.g,e1.b);
         std::uint8_t idx2[16];
         if(const float e2=assign(px,r0,r1,idx2);e2<err){err=e2;c0=r0;c1=r1;std::memcpy(idx,idx2,16);}
     }}
    if(c0<c1){std::swap(c0,c1);static constexpr std::uint8_t Swap[4]{1,0,3,2};for(auto& i:idx)i=Swap[i];}
    if(c0==c1)std::memset(idx,0,16);
    std::uint32_t bits=0;for(unsigned i=0;i<16;++i)bits|=std::uint32_t(idx[i])<<(2*i);
    out[0]=std::uint8_t(c0);out[1]=std::uint8_t(c0>>8);out[2]=std::uint8_t(c1);out[3]=std::uint8_t(c1>>8);wr32(out+4,bits);
}
// One DXT5 alpha block (8 bytes): eight-level mode between the block's extremes.
void encode_alpha(const std::uint8_t (&a)[16],std::uint8_t* out){
    std::uint8_t hi=a[0],lo=a[0];for(auto v:a){hi=std::max(hi,v);lo=std::min(lo,v);}
    out[0]=hi;out[1]=lo;
    std::uint64_t bits=0;
    if(hi!=lo){
        int pal[8]{hi,lo};for(int k=1;k<7;++k)pal[k+1]=((7-k)*hi+k*lo+3)/7;
        for(unsigned i=0;i<16;++i){unsigned best=0;int bd=256;
            for(unsigned k=0;k<8;++k)if(const int d=std::abs(pal[k]-a[i]);d<bd){bd=d;best=k;}
            bits|=std::uint64_t(best)<<(3*i);}
    }
    for(unsigned k=0;k<6;++k)out[2+k]=std::uint8_t(bits>>(8*k));
}
// Texel (x, y) of a level, clamped (levels smaller than 4x4 repeat their edges).
const std::uint8_t* texel(const std::uint8_t* level,std::uint32_t w,std::uint32_t h,std::uint32_t x,std::uint32_t y){
    return level+(std::size_t(std::min(y,h-1))*w+std::min(x,w-1))*4;
}
}
bool dds_is_bc(const std::vector<std::uint8_t>& d){
    if(d.size()<128||std::memcmp(d.data(),"DDS ",4)||!(rd32(d.data()+80)&4u))return false;
    const auto f=rd32(d.data()+84);return f==FourDxt1||f==FourDxt3||f==FourDxt5;
}
bool dds_encode_bc(std::vector<std::uint8_t>& d){
    if(d.size()<128||std::memcmp(d.data(),"DDS ",4))return false;
    const std::uint32_t height=rd32(d.data()+12),width=rd32(d.data()+16),levels=std::max(1u,rd32(d.data()+28));
    if(rd32(d.data()+80)&4u||rd32(d.data()+88)!=32u||rd32(d.data()+92)!=0xff0000u||rd32(d.data()+96)!=0xff00u||rd32(d.data()+100)!=0xffu)return false;
    if(rd32(d.data()+112)&0x200u)return false;                                   // cube
    if(!width||!height||width%4u||height%4u||levels>16u)return false;
    std::size_t need=128;{std::uint32_t w=width,h=height;for(std::uint32_t l=0;l<levels;++l){need+=std::size_t(w)*h*4;w=std::max(1u,w/2);h=std::max(1u,h/2);}}
    if(d.size()<need)return false;
    const bool alpha_bits=rd32(d.data()+104)!=0u;
    bool opaque=true;
    if(alpha_bits)for(std::size_t i=128+3;i<need;i+=4)if(d[i]!=255){opaque=false;break;}
    const unsigned block=opaque?8u:16u;
    std::vector<std::uint8_t> out(d.begin(),d.begin()+128);
    std::size_t at=128;std::uint32_t w=width,h=height;
    for(std::uint32_t l=0;l<levels;++l){
        const std::uint32_t bw=(w+3)/4,bh=(h+3)/4;
        const std::size_t o=out.size();out.resize(o+std::size_t(bw)*bh*block);
        std::uint8_t* q=out.data()+o;const std::uint8_t* src=d.data()+at;
        for(std::uint32_t by=0;by<bh;++by)for(std::uint32_t bx=0;bx<bw;++bx,q+=block){
            Rgb px[16];std::uint8_t a[16];
            for(unsigned i=0;i<16;++i){const auto* t=texel(src,w,h,bx*4+(i&3u),by*4+(i>>2));px[i]={float(t[2]),float(t[1]),float(t[0])};a[i]=t[3];}
            if(opaque)encode_colour(px,q);
            else{encode_alpha(a,q);encode_colour(px,q+8);}
        }
        at+=std::size_t(w)*h*4;w=std::max(1u,w/2);h=std::max(1u,h/2);
    }
    // the header: linear size, the FourCC pixel format
    wr32(out.data()+8,0x81007u|(levels>1?0x20000u:0u));
    wr32(out.data()+20,std::uint32_t(std::size_t((width+3)/4)*((height+3)/4)*block));
    const std::uint32_t pf[8]{32,4,opaque?FourDxt1:FourDxt5,0,0,0,0,0};std::memcpy(out.data()+76,pf,sizeof pf);
    d.swap(out);
    return true;
}
}
