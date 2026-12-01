#include "platform/render_capture.hpp"
#include <atomic>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>
#include <zlib.h>
namespace outrun::platform {
namespace {std::atomic<bool> requested{false};std::atomic<int> result{0};}
void request_render_capture(){requested.store(true,std::memory_order_release);}
bool take_render_capture_request(){return requested.exchange(false,std::memory_order_acq_rel);}
void render_capture_result(bool saved){result.store(saved?1:-1,std::memory_order_release);}
int take_render_capture_result(){return result.exchange(0,std::memory_order_acq_rel);}
bool write_capture_png(const std::string& path,std::uint32_t w,std::uint32_t h,const std::uint8_t* rgba,std::size_t bytes,std::size_t pitch){
    if(path.empty()||!rgba||!w||!h||w>16384u||h>16384u||pitch<std::size_t(w)*4u||
       std::size_t(h)>std::numeric_limits<std::size_t>::max()/pitch||bytes<std::size_t(h)*pitch)return false;
    const auto row=std::size_t(w)*4u+1u;
    std::vector<std::uint8_t> raw(row*h);
    for(std::uint32_t y=0;y<h;++y){auto* p=raw.data()+y*row;p[0]=0;std::memcpy(p+1,rgba+y*pitch,std::size_t(w)*4u);
        for(std::uint32_t x=0;x<w;++x)p[1+x*4u+3u]=255;}
    uLongf length=compressBound(uLong(raw.size()));std::vector<std::uint8_t> packed(length);
    if(compress2(packed.data(),&length,raw.data(),uLong(raw.size()),1)!=Z_OK)return false;
    packed.resize(length);
    auto* file=std::fopen(path.c_str(),"wb");if(!file)return false;
    bool ok=true;
    auto write=[&](const void* p,std::size_t n){if(n&&std::fwrite(p,1,n,file)!=n)ok=false;};
    auto word=[&](std::uint32_t n){const std::uint8_t b[]{std::uint8_t(n>>24),std::uint8_t(n>>16),std::uint8_t(n>>8),std::uint8_t(n)};write(b,4);};
    auto chunk=[&](const char* type,const std::uint8_t* p,std::size_t n){word(std::uint32_t(n));write(type,4);write(p,n);
        auto crc=crc32(0,reinterpret_cast<const Bytef*>(type),4);if(n)crc=crc32(crc,p,uInt(n));word(std::uint32_t(crc));};
    const std::uint8_t signature[]{137,80,78,71,13,10,26,10};write(signature,8);
    const std::uint8_t header[]{std::uint8_t(w>>24),std::uint8_t(w>>16),std::uint8_t(w>>8),std::uint8_t(w),
        std::uint8_t(h>>24),std::uint8_t(h>>16),std::uint8_t(h>>8),std::uint8_t(h),8,6,0,0,0};
    chunk("IHDR",header,sizeof header);chunk("IDAT",packed.data(),packed.size());chunk("IEND",nullptr,0);
    if(std::fclose(file))ok=false;return ok;
}
}
