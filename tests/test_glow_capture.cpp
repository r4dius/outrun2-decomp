// sky_glow capture in one pass (platform/glow_capture.hpp, the Switch's pc_glow_capture_fsh) against
// the two linear StretchRects it replaces (pc_soft_d3d9's arithmetic): SKY GLOW Fast and Full at
// 720p and 1080p, on synthetic images and, with OR2_GLOW_FRAMES=<folder>, on captured frames
// (*.rgba: width and height as two little-endian u32, then the RGBA8 pixels). Only the 8-bit
// rounding of the skipped intermediate may differ: at most 1 per channel.
#include <utility>
#include "platform/glow_capture.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
using namespace outrun::platform;
namespace {
unsigned failures=0,cases=0;
struct Image{std::uint32_t w{},h{};std::vector<std::uint8_t> rgba;};
// The glow's sizes (sky_glow.cpp): Fast 160 x 120 through 640 x 480; Full a quarter of the image
// (160 x 120 at least) through twice that.
void compare(const Image& in,bool fast,const std::string& name){
    const std::uint32_t tw=fast?160u:std::max(160u,in.w/4u),th=fast?120u:std::max(120u,in.h/4u);
    const std::uint32_t mw=tw*(fast?4u:2u),mh=th*(fast?4u:2u);
    std::vector<std::uint8_t> mid(std::size_t(mw)*mh*4),two(std::size_t(tw)*th*4),one(two.size());
    glow_stretch_linear(in.rgba.data(),in.w,in.h,mid.data(),mw,mh);
    glow_stretch_linear(mid.data(),mw,mh,two.data(),tw,th);
    glow_stretch_twice(in.rgba.data(),in.w,in.h,mw,mh,one.data(),tw,th);
    unsigned max_diff=0;std::uint64_t sum=0,differ=0;
    for(std::size_t k=0;k<two.size();++k){
        const unsigned d=unsigned(std::abs(int(two[k])-int(one[k])));
        max_diff=std::max(max_diff,d);sum+=d;differ+=d!=0u;
    }
    ++cases;
    std::printf("%-34s %s %ux%u -> %ux%u -> %ux%u: max %u, mean %.4f, %.2f%% of channels differ\n",name.c_str(),fast?"Fast":"Full",
        in.w,in.h,mw,mh,tw,th,max_diff,double(sum)/double(two.size()),100.0*double(differ)/double(two.size()));
    if(max_diff>1u){++failures;std::printf("FAIL: %s %s: a difference over 1\n",name.c_str(),fast?"Fast":"Full");}
}
Image synthetic(std::uint32_t w,std::uint32_t h,unsigned kind){
    Image im{w,h,std::vector<std::uint8_t>(std::size_t(w)*h*4)};
    std::uint32_t seed=0x2545f491u+kind;
    for(std::uint32_t y=0;y<h;++y)for(std::uint32_t x=0;x<w;++x){
        std::uint8_t* p=im.rgba.data()+(std::size_t(y)*w+x)*4;
        for(unsigned c=0;c<4;++c){
            seed=seed*1664525u+1013904223u;
            // 0: noise; 1: gradients with hard edges (sky / road / signs); 2: thin bright lines
            p[c]=kind==0?std::uint8_t(seed>>24):kind==1?std::uint8_t(((x*(c+1)+y*3)/5)^((x/37+y/23)&1?0xffu:0u)):
                 std::uint8_t(((x+c)%7==0||(y+c)%5==0)?255u:(seed>>28)*3u);
        }
    }
    return im;
}
}
int main(){
    for(const auto [w,h]:{std::pair{1280u,720u},std::pair{1920u,1080u},std::pair{640u,480u}})
        for(unsigned kind=0;kind<3;++kind){
            const Image im=synthetic(w,h,kind);
            const char* const names[]{"noise","gradients and edges","thin lines"};
            for(bool fast:{true,false})compare(im,fast,names[kind]);
        }
    if(const char* dir=std::getenv("OR2_GLOW_FRAMES")){
        for(const auto& e:std::filesystem::directory_iterator(dir)){
            if(e.path().extension()!=".rgba")continue;
            std::ifstream f(e.path(),std::ios::binary);Image im;
            f.read(reinterpret_cast<char*>(&im.w),4);f.read(reinterpret_cast<char*>(&im.h),4);
            if(!f||!im.w||!im.h||im.w>8192u||im.h>8192u){std::printf("FAIL: %s: bad header\n",e.path().string().c_str());++failures;continue;}
            im.rgba.resize(std::size_t(im.w)*im.h*4);f.read(reinterpret_cast<char*>(im.rgba.data()),std::streamsize(im.rgba.size()));
            if(!f){std::printf("FAIL: %s: short file\n",e.path().string().c_str());++failures;continue;}
            for(bool fast:{true,false})compare(im,fast,e.path().filename().string());
        }
    }
    std::printf("glow capture: %u cases, %u over 1\n",cases,failures);
    return failures?1:0;
}
