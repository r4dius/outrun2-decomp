#include "platform/preparation_priority.hpp"
#include "platform/background_pmt_discovery.hpp"
#include "enhancements/texture_packs.hpp"
#include "system/perf.hpp"
#include "system/race_load_guard.hpp"
#include "enhancements/arcade_models.hpp"   // arcade_find_data / arcade_extra_folder
#include "enhancements/tweaks.hpp"
#include "enhancements/video.hpp"   // write_options
#include "enhancements/pack_download.hpp"   // a pack kept as its zip (pack_zip_list / pack_zip_read)
#include "system/dev_hooks.hpp"
#include "enhancements/bc_encode.hpp"
#include <algorithm>
#include <thread>
#include <map>
#include <set>
#include <deque>
#include <condition_variable>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <zlib.h>
#if !defined(_WIN32)
#include <fcntl.h>
#include <unistd.h>
#endif

namespace outrun::enhancements {
namespace {
// A pack kept as its zip (packs/<name>.zip, pack_download.hpp): its files are "<zip>::<entry name>"
// in the lookups; the zip's directory, listed once (list_pack), is kept here for the readers.
constexpr const char ZipMark[]="::";
std::mutex g_zips_lock;
std::map<std::string,std::map<std::string,PackZipEntry>> g_zips;   // zip -> entry name -> entry
std::vector<std::uint8_t> read_zip_entry(const std::string& path){
    const auto at=path.rfind(ZipMark);
    const std::string zip=path.substr(0,at),name=path.substr(at+2);
    PackZipEntry e;
    {std::lock_guard<std::mutex> g(g_zips_lock);
     const auto z=g_zips.find(zip);if(z==g_zips.end())return {};
     const auto it=z->second.find(name);if(it==z->second.end())return {};
     e=it->second;}
    return pack_zip_read(zip,e);   // one read of the entry and one inflate (a 4096x4096 DDS: 64 MiB)
}
// A whole file in one read (an istreambuf_iterator copy goes a byte at a time: an HD pack's
// 64 MiB 4096x4096 picture took long enough to freeze the PS5's menus, r4dius 2026-11-03).
// OR2_ARCADE_TIMING logs each pack file read.
std::vector<std::uint8_t> read_whole_file(const std::string& path){
    const auto t0=std::chrono::steady_clock::now();
    if(path.find(ZipMark)!=std::string::npos){   // an entry of a pack's zip
        auto bytes=read_zip_entry(path);
        if(static const bool timing=std::getenv("OR2_ARCADE_TIMING")!=nullptr;timing)
            std::fprintf(stderr,"[texture_packs] read %s %zu KiB %.1f ms\n",path.c_str(),bytes.size()/1024,
                std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count());
        return bytes;
    }
    // 8 MiB reads straight into the vector: read(2) where there is one. Not stdio: an unbuffered
    // FreeBSD-style stream (the PS5's libc) reads a byte per system call (8 MiB took 19.6 s, 11-03).
    std::vector<std::uint8_t> bytes;
    std::error_code ec;const auto size=std::filesystem::file_size(path,ec);
    if(ec||!size)return bytes;
    bytes.resize(std::size_t(size));
#if defined(_WIN32)
    std::FILE* f=std::fopen(path.c_str(),"rb");if(!f){bytes.clear();return bytes;}
    for(std::size_t at=0;at<bytes.size();){const auto got=std::fread(bytes.data()+at,1,std::min<std::size_t>(bytes.size()-at,8u<<20),f);
        if(!got){bytes.clear();break;}at+=got;}
    std::fclose(f);
#else
    const int fd=::open(path.c_str(),O_RDONLY);if(fd<0){bytes.clear();return bytes;}
    for(std::size_t at=0;at<bytes.size();){const auto got=::read(fd,bytes.data()+at,std::min<std::size_t>(bytes.size()-at,8u<<20));
        if(got<=0){bytes.clear();break;}at+=std::size_t(got);}
    ::close(fd);
#endif
    if(static const bool timing=std::getenv("OR2_ARCADE_TIMING")!=nullptr;timing)
        std::fprintf(stderr,"[texture_packs] read %s %zu KiB %.1f ms\n",path.c_str(),bytes.size()/1024,
            std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count());
    return bytes;
}
constexpr std::uint32_t P1=2654435761u,P2=2246822519u,P3=3266489917u,P4=668265263u,P5=374761393u;
std::uint32_t rotl(std::uint32_t x,int r){return (x<<r)|(x>>(32-r));}
std::uint32_t read32(const std::uint8_t* p){std::uint32_t v;std::memcpy(&v,p,4);return v;}   // little-endian hosts
// A pack's DDS in a format the game's readers take: DXT1/3/5 (FourCC) and A8R8G8B8 / X8R8G8B8 (masks
// FF0000 / FF00 / FF) as they are; any other uncompressed layout (the masks of 8 to 32 bits per texel:
// A8B8G8R8, R8G8B8, R5G6B5, A1R5G5B5, A4R4G4B4, L8, A8L8, A8 ..., or a D3DFORMAT number as the FourCC)
// made A8R8G8B8, every face and mip level; a DX10 header's BC1/2/3 made DXT1/3/5, its 8-bit RGBA / BGRA
// A8R8G8B8. False for another format (BC4-7, floats): the pack file is skipped, the original texture stays
// (OutRun2006Tweaks reads DXT1/3/5, A8R8G8B8, A8B8G8R8, R8G8B8, R5G6B5, A4R4G4B4; the HD GUI Pack has A8B8G8R8).
bool normalize_pack_dds(std::vector<std::uint8_t>& d,std::string& why){
    if(d.size()<128||std::memcmp(d.data(),"DDS ",4)){why="not a DDS";return false;}
    const std::uint32_t height=read32(d.data()+12),width=read32(d.data()+16),levels=std::max(1u,read32(d.data()+28));
    std::uint32_t pf=read32(d.data()+80),fourcc=read32(d.data()+84),bits=read32(d.data()+88);
    std::uint32_t m[4]{read32(d.data()+92),read32(d.data()+96),read32(d.data()+100),read32(d.data()+104)};
    const std::uint32_t caps2=read32(d.data()+112);
    const unsigned faces=(caps2&0x200u)?6u:1u;
    std::size_t header=128;
    auto put=[&](std::size_t at,std::uint32_t v){std::memcpy(d.data()+at,&v,4);};
    auto masks=[&](std::uint32_t b,std::uint32_t r,std::uint32_t g,std::uint32_t bl,std::uint32_t a,std::uint32_t flags){bits=b;m[0]=r;m[1]=g;m[2]=bl;m[3]=a;pf=flags;};
    if(pf&4u){
        if(fourcc==0x31545844u||fourcc==0x33545844u||fourcc==0x35545844u)return true;
        if(fourcc==0x32545844u){put(84,0x33545844u);return true;}   // DXT2 / DXT4: premultiplied DXT3 / DXT5 blocks
        if(fourcc==0x34545844u){put(84,0x35545844u);return true;}
        if(fourcc==0x30315844u){   // 'DX10': the DXGI format after the header
            if(d.size()<148){why="short DX10 header";return false;}
            const std::uint32_t dxgi=read32(d.data()+128);
            const std::uint32_t four=dxgi==71u||dxgi==72u?0x31545844u:dxgi==74u||dxgi==75u?0x33545844u:dxgi==77u||dxgi==78u?0x35545844u:0u;
            if(four){d.erase(d.begin()+128,d.begin()+148);put(84,four);return true;}
            if(dxgi==28u||dxgi==29u)masks(32,0xffu,0xff00u,0xff0000u,0xff000000u,0x41u);
            else if(dxgi==87u||dxgi==91u)masks(32,0xff0000u,0xff00u,0xffu,0xff000000u,0x41u);
            else if(dxgi==88u||dxgi==93u)masks(32,0xff0000u,0xff00u,0xffu,0u,0x40u);
            else{why="DXGI format "+std::to_string(dxgi);return false;}
            header=148;
        }else switch(fourcc){   // D3DFORMAT numbers
            case 20:masks(24,0xff0000u,0xff00u,0xffu,0u,0x40u);break;
            case 21:masks(32,0xff0000u,0xff00u,0xffu,0xff000000u,0x41u);break;
            case 22:masks(32,0xff0000u,0xff00u,0xffu,0u,0x40u);break;
            case 23:masks(16,0xf800u,0x7e0u,0x1fu,0u,0x40u);break;
            case 24:masks(16,0x7c00u,0x3e0u,0x1fu,0u,0x40u);break;
            case 25:masks(16,0x7c00u,0x3e0u,0x1fu,0x8000u,0x41u);break;
            case 26:masks(16,0xf00u,0xf0u,0xfu,0xf000u,0x41u);break;
            case 28:masks(8,0u,0u,0u,0xffu,0x2u);break;
            case 32:masks(32,0xffu,0xff00u,0xff0000u,0xff000000u,0x41u);break;
            case 33:masks(32,0xffu,0xff00u,0xff0000u,0u,0x40u);break;
            case 50:masks(8,0xffu,0u,0u,0u,0x20000u);break;
            case 51:masks(16,0xffu,0u,0u,0xff00u,0x20001u);break;
            default:{char b[16];std::snprintf(b,sizeof b,"%08X",unsigned(fourcc));why=std::string("FourCC ")+b;return false;}
        }
    }else if(bits==32&&m[0]==0xff0000u&&m[1]==0xff00u&&m[2]==0xffu&&(m[3]==0xff000000u||m[3]==0u))return true;
    if(bits!=8&&bits!=16&&bits!=24&&bits!=32){why="bits per texel "+std::to_string(bits);return false;}
    const bool lum=(pf&0x20000u)!=0,alpha_only=(pf&0x2u)!=0&&!(pf&0x40u)&&!lum,has_alpha=(pf&0x3u)!=0&&m[3]!=0u;
    auto channel=[](std::uint32_t v,std::uint32_t mask)->std::uint8_t{
        if(!mask)return 0;unsigned s=0;while(!((mask>>s)&1u))++s;
        const std::uint32_t top=mask>>s,x=(v&mask)>>s;return std::uint8_t((std::uint64_t(x)*255u+top/2u)/top);};
    const unsigned bpp=bits/8u;
    // 32-bit texels whose channels are whole bytes (A8B8G8R8 and the like, most packs): a byte
    // permutation, in place (channel() of an 8-bit mask is the byte itself). The generic loop
    // below took ~100 ns a texel: 1.7 s for one 4096x4096 picture (PS5 menus, 11-03).
    auto byte_of=[](std::uint32_t mask)->int{for(int k=0;k<4;++k)if(mask==(0xffu<<(8*k)))return k;return -1;};
    static const bool generic=std::getenv("OR2_PACK_GENERIC")!=nullptr;   // A/B: the generic loop only
    if(!generic&&bpp==4&&header==128&&!alpha_only&&!lum&&byte_of(m[0])>=0&&byte_of(m[1])>=0&&byte_of(m[2])>=0&&(!has_alpha||byte_of(m[3])>=0)){
        const int rb=byte_of(m[0]),gb=byte_of(m[1]),bb=byte_of(m[2]),ab=has_alpha?byte_of(m[3]):-1;
        std::size_t texels=0;
        for(unsigned f=0;f<faces;++f){std::uint32_t w=width,h=height;
            for(std::uint32_t l=0;l<levels;++l){texels+=std::size_t(w)*h;w=std::max(1u,w/2);h=std::max(1u,h/2);}}
        if(128+texels*4>d.size()){why="file shorter than its levels";return false;}
        d.resize(128+texels*4);
        std::uint8_t* t=d.data()+128;
        for(std::size_t i=0;i<texels;++i,t+=4){
            const std::uint8_t r=t[rb],g=t[gb],b=t[bb],al=ab>=0?t[ab]:std::uint8_t(255);
            t[0]=b;t[1]=g;t[2]=r;t[3]=al;}
        const std::uint32_t flags=0x100fu|(levels>1?0x20000u:0u);std::memcpy(d.data()+8,&flags,4);
        const std::uint32_t pitch=width*4,fields[8]{32,0x41,0,32,0xff0000u,0xff00u,0xffu,0xff000000u};
        std::memcpy(d.data()+20,&pitch,4);std::memcpy(d.data()+76,fields,sizeof fields);
        return true;
    }
    std::vector<std::uint8_t> out(d.begin(),d.begin()+128);
    std::size_t at=header;
    for(unsigned f=0;f<faces;++f){
        std::uint32_t w=width,h=height;
        for(std::uint32_t l=0;l<levels;++l){
            const std::size_t n=std::size_t(w)*h;
            if(at+n*bpp>d.size()){why="file shorter than its levels";return false;}
            const std::size_t o=out.size();out.resize(o+n*4);
            for(std::size_t i=0;i<n;++i){
                std::uint32_t v=0;for(unsigned k=0;k<bpp;++k)v|=std::uint32_t(d[at+i*bpp+k])<<(8*k);
                std::uint8_t r,g,b,a;
                if(alpha_only){r=g=b=255;a=channel(v,m[3]);}
                else if(lum){r=g=b=channel(v,m[0]);a=has_alpha?channel(v,m[3]):255;}
                else{r=channel(v,m[0]);g=channel(v,m[1]);b=channel(v,m[2]);a=has_alpha?channel(v,m[3]):255;}
                std::uint8_t* p=out.data()+o+i*4;p[0]=b;p[1]=g;p[2]=r;p[3]=a;   // B, G, R, A as A8R8G8B8
            }
            at+=n*bpp;w=std::max(1u,w/2);h=std::max(1u,h/2);
        }
    }
    // the header as A8R8G8B8: pitch, pixel format (size 32, RGB | alpha pixels, 32 bits, masks)
    const std::uint32_t flags=0x100fu|(levels>1?0x20000u:0u);std::memcpy(out.data()+8,&flags,4);   // caps, height, width, pitch, pixel format (, mip count)
    const std::uint32_t pitch=width*4,fields[8]{32,0x41,0,32,0xff0000u,0xff00u,0xffu,0xff000000u};
    std::memcpy(out.data()+20,&pitch,4);std::memcpy(out.data()+76,fields,sizeof fields);
    d.swap(out);
    return true;
}
}
std::uint32_t xxh32(const std::uint8_t* p,std::size_t n,std::uint32_t seed){
    std::size_t i=0;std::uint32_t h;
    if(n>=16){
        std::uint32_t v[4]{seed+P1+P2,seed+P2,seed,seed-P1};
        for(;i+16<=n;i+=16)for(unsigned j=0;j<4;++j)v[j]=rotl(v[j]+read32(p+i+j*4)*P2,13)*P1;
        h=rotl(v[0],1)+rotl(v[1],7)+rotl(v[2],12)+rotl(v[3],18);
    }else h=seed+P5;
    h+=std::uint32_t(n);
    for(;i+4<=n;i+=4)h=rotl(h+read32(p+i)*P3,17)*P4;
    for(;i<n;++i)h=rotl(h+p[i]*P5,11)*P1;
    h^=h>>15;h*=P2;h^=h>>13;h*=P3;h^=h>>16;
    return h;
}
std::string texture_pack_name(std::uint32_t hash,std::uint32_t width,std::uint32_t height){
    char b[48];std::snprintf(b,sizeof b,"%X_%ux%u.dds",unsigned(hash),unsigned(width),unsigned(height));return b;
}
namespace {
// arcade_textures: the arcade table (arcade_texture_table.inc, generated) and the Lindbergh reader.
// transform 1: the arcade texture is a quarter of the PC's picture (the centre in its last texel),
// the whole one is the quarter turned a quarter, a half and three quarters around the centre.
struct ArcadeTexture { std::uint32_t hash; std::uint16_t width,height; const char* stem; std::uint16_t index; bool flip; std::uint8_t transform; };
// Two tables (tools/arcade/make_arcade.py --far): distant scenery (ENV files, skies) from the largest
// copy of each picture ("sharp", PC / PS5 / Xbox / Mac), or from the arcade's own distant copy as
// the cabinet shows it ("arcade": less memory, the Switch to try; the Vita has the tweak off and no row).
#if defined(__SWITCH__) || defined(OR2_VITA)
constexpr ArcadeTexture ArcadeTable[]{
#include "enhancements/arcade_texture_table_far.inc"
};
#else
constexpr ArcadeTexture ArcadeTable[]{
#include "enhancements/arcade_texture_table.inc"
};
#endif
std::uint32_t le32(const std::uint8_t* p){return std::uint32_t(p[0])|std::uint32_t(p[1])<<8|std::uint32_t(p[2])<<16|std::uint32_t(p[3])<<24;}
// The gzip members of an *_xmt.gz (a short header, then members such as mdl.bin and tex.bin):
// the one named `want`, inflated; empty when absent or damaged.
std::vector<std::uint8_t> xmt_member(const std::vector<std::uint8_t>& f,const char* want){
    std::size_t at=0;
    while(at+18<=f.size()){
        std::size_t i=at;
        while(i+3<=f.size()&&!(f[i]==0x1f&&f[i+1]==0x8b&&f[i+2]==8))++i;
        if(i+18>f.size())break;
        const unsigned flags=f[i+3];std::size_t j=i+10;std::string name;
        if(flags&4u){if(j+2>f.size())break;j+=2+(f[j]|f[j+1]<<8);}
        if(flags&8u){while(j<f.size()&&f[j])name+=char(f[j++]);++j;}
        if(flags&16u){while(j<f.size()&&f[j])++j;++j;}
        if(flags&2u)j+=2;
        if(j>=f.size())break;
        z_stream z{};if(inflateInit2(&z,-MAX_WBITS)!=Z_OK)break;
        z.next_in=const_cast<Bytef*>(f.data()+j);z.avail_in=uInt(f.size()-j);
        std::vector<std::uint8_t> out;int rc=Z_OK;
        const bool keep=name==want;
        std::vector<std::uint8_t> chunk(65536);
        while(rc==Z_OK){
            z.next_out=chunk.data();z.avail_out=uInt(chunk.size());rc=inflate(&z,Z_NO_FLUSH);
            if(keep)out.insert(out.end(),chunk.begin(),chunk.end()-std::ptrdiff_t(z.avail_out));
        }
        const std::size_t used=z.total_in;inflateEnd(&z);
        if(rc!=Z_STREAM_END)break;
        if(keep)return out;
        at=j+used+8;   // CRC32 + ISIZE
    }
    return {};
}
std::uint32_t dxt_level_bytes(unsigned format,std::uint32_t w,std::uint32_t h){
    return std::max(1u,(w+3)/4)*std::max(1u,(h+3)/4)*(format==0x0cu?8u:16u);
}
// RGBA texels of a DXT level (DXT1 with 1-bit alpha when c0 <= c1); rows as stored.
std::vector<std::uint8_t> dxt_rgba(const std::uint8_t* b,unsigned format,std::uint32_t w,std::uint32_t h){
    std::vector<std::uint8_t> out(std::size_t(w)*h*4);
    const std::uint32_t bw=std::max(1u,(w+3)/4),bh=std::max(1u,(h+3)/4);const unsigned bs=format==0x0cu?8u:16u;
    for(std::uint32_t by=0;by<bh;++by)for(std::uint32_t bx=0;bx<bw;++bx,b+=bs){
        const std::uint8_t* c=format==0x0cu?b:b+8;
        const unsigned c0=c[0]|c[1]<<8,c1=c[2]|c[3]<<8;std::uint8_t p[4][4]{};
        for(unsigned k=0;k<2;++k){const unsigned v=k?c1:c0,r=(v>>11)&31u,g=(v>>5)&63u,bl=v&31u;
            p[k][0]=std::uint8_t(r<<3|r>>2);p[k][1]=std::uint8_t(g<<2|g>>4);p[k][2]=std::uint8_t(bl<<3|bl>>2);p[k][3]=255;}
        if(format!=0x0cu||c0>c1){for(unsigned k=0;k<3;++k){p[2][k]=std::uint8_t((2*p[0][k]+p[1][k])/3);p[3][k]=std::uint8_t((p[0][k]+2*p[1][k])/3);}p[2][3]=p[3][3]=255;}
        else{for(unsigned k=0;k<3;++k)p[2][k]=std::uint8_t((p[0][k]+p[1][k])/2);p[2][3]=255;}
        const std::uint32_t bits=le32(c+4);
        unsigned a[8]{};std::uint64_t abits=0;
        if(format==0x0fu){a[0]=b[0];a[1]=b[1];
            if(a[0]>a[1])for(unsigned k=1;k<7;++k)a[k+1]=((7-k)*a[0]+k*a[1])/7;else{for(unsigned k=1;k<5;++k)a[k+1]=((5-k)*a[0]+k*a[1])/5;a[6]=0;a[7]=255;}
            for(unsigned k=0;k<6;++k)abits|=std::uint64_t(b[2+k])<<(8*k);}
        for(unsigned i=0;i<16;++i){
            const std::uint32_t x=bx*4+(i&3),y=by*4+(i>>2);if(x>=w||y>=h)continue;
            std::uint8_t* o=out.data()+(std::size_t(y)*w+x)*4;std::memcpy(o,p[(bits>>(2*i))&3u],4);
            if(format==0x0eu)o[3]=std::uint8_t(((b[i/2]>>((i&1)*4))&15u)*17u);
            else if(format==0x0fu)o[3]=std::uint8_t(a[(abits>>(3*i))&7u]);
        }
    }
    return out;
}
// The whole picture from its quarter (transform 1): an A8R8G8B8 DDS, one level; the loader makes
// the mip levels.
std::vector<std::uint8_t> quad_dds(const std::vector<std::uint8_t>& q,std::uint32_t n){
    const auto at=[&](std::uint32_t x,std::uint32_t y){return q.data()+(std::size_t(y)*n+x)*4;};
    const std::uint32_t m=2*n;std::vector<std::uint8_t> d(128+std::size_t(m)*m*4,0);
    const auto put=[&](std::size_t o,std::uint32_t v){std::memcpy(d.data()+o,&v,4);};
    std::memcpy(d.data(),"DDS ",4);put(4,124);put(8,0x100fu);put(12,m);put(16,m);put(20,m*4);put(28,1);
    put(76,32);put(80,0x41u);put(88,32);put(92,0xff0000u);put(96,0xff00u);put(100,0xffu);put(104,0xff000000u);put(108,0x1000u);
    for(std::uint32_t Y=0;Y<m;++Y)for(std::uint32_t X=0;X<m;++X){   // in the rows' stored order (the quarter's centre is its last texel)
        std::uint32_t x=X%n,y=Y%n,sx,sy;
        if(X<n&&Y<n){sx=x;sy=y;}                        // top left: the quarter
        else if(Y<n){sx=y;sy=n-1-x;}                    // top right: a quarter turn clockwise
        else if(X>=n){sx=n-1-x;sy=n-1-y;}               // bottom right: a half turn
        else{sx=n-1-y;sy=x;}                            // bottom left: three quarters
        const std::uint8_t* c=at(sx,sy);std::uint8_t* o=d.data()+128+(std::size_t(Y)*m+X)*4;
        o[0]=c[2];o[1]=c[1];o[2]=c[0];o[3]=c[3];   // B,G,R,A
    }
    return d;
}
// One DXT texture's rows the other way up, its mip levels too (blocks reordered, rows in a block reversed).
void dxt_flip(std::vector<std::uint8_t>& d,unsigned format,std::uint32_t w,std::uint32_t h,unsigned levels){
    const unsigned bs=format==0x0cu?8u:16u,colour=format==0x0cu?0u:8u;
    std::size_t at=128;
    for(unsigned l=0;l<levels;++l){
        const std::uint32_t bw=std::max(1u,(w+3)/4),bh=std::max(1u,(h+3)/4),rows=std::min(4u,h);
        const std::vector<std::uint8_t> lv(d.begin()+std::ptrdiff_t(at),d.begin()+std::ptrdiff_t(at+std::size_t(bw)*bh*bs));
        for(std::uint32_t by=0;by<bh;++by)for(std::uint32_t bx=0;bx<bw;++bx){
            std::uint8_t* o=d.data()+at+(std::size_t(by)*bw+bx)*bs;
            std::memcpy(o,lv.data()+(std::size_t(bh-1-by)*bw+bx)*bs,bs);
            std::reverse(o+colour+4,o+colour+4+rows);   // the colour indices: one byte a row
            if(format==0x0eu){   // DXT3 alpha: two bytes a row
                for(unsigned r=0;r<rows/2;++r)for(unsigned k=0;k<2;++k)std::swap(o[r*2+k],o[(rows-1-r)*2+k]);
            }else if(format==0x0fu){   // DXT5 alpha indices: 12 bits a row
                std::uint64_t bits=0;for(unsigned k=0;k<6;++k)bits|=std::uint64_t(o[2+k])<<(8*k);
                std::uint64_t r[4];for(unsigned k=0;k<4;++k)r[k]=(bits>>(12*k))&0xfffu;
                std::reverse(r,r+rows);
                bits=0;for(unsigned k=0;k<4;++k)bits|=r[k]<<(12*k);
                for(unsigned k=0;k<6;++k)o[2+k]=std::uint8_t(bits>>(8*k));
            }
        }
        at+=std::size_t(bw)*bh*bs;w=std::max(1u,w/2);h=std::max(1u,h/2);
    }
}
}
std::vector<std::uint8_t> arcade_texture_dds(const std::string& dir,std::uint32_t hash,std::uint32_t width,std::uint32_t height){
    const auto* e=std::lower_bound(std::begin(ArcadeTable),std::end(ArcadeTable),hash,[](const ArcadeTexture& a,std::uint32_t h){return a.hash<h;});
    while(e!=std::end(ArcadeTable)&&e->hash==hash&&!(e->width==width&&e->height==height))++e;
    if(e==std::end(ArcadeTable)||e->hash!=hash)return {};
    // tex.bin of the last files read (a stage loads its textures file by file), shared by the
    // threads that convert (the game's loading thread, the prefetch worker). The lock covers the
    // cache list only: the file is read and inflated, and the texture converted, outside it, so a
    // thread never waits for another one's conversion.
    static std::mutex lock;
    static std::vector<std::pair<std::string,std::shared_ptr<const std::vector<std::uint8_t>>>> cache;
    const std::string path=dir+"/"+e->stem+"_xmt.gz";
    std::shared_ptr<const std::vector<std::uint8_t>> bin;
    {std::lock_guard<std::mutex> guard(lock);
     const auto c=std::find_if(cache.begin(),cache.end(),[&](const auto& p){return p.first==path;});
     if(c!=cache.end())bin=c->second;}
    if(!bin){
        const std::vector<std::uint8_t> f=read_whole_file(path);if(f.empty())return {};
        bin=std::make_shared<const std::vector<std::uint8_t>>(xmt_member(f,"tex.bin"));
        std::lock_guard<std::mutex> guard(lock);
        if(std::find_if(cache.begin(),cache.end(),[&](const auto& p){return p.first==path;})==cache.end()){
            if(cache.size()>=4)cache.erase(cache.begin());
            cache.emplace_back(path,bin);}
    }
    const auto& t=*bin;
    // tex.bin: u32 0, count, 0x20; an Xbox XPR0 bundle at +0x20 (+8 header size; 0x14-byte records
    // from +0xC: +4 data offset, +0xC format dword: bits 8..15 format, 16..19 levels, 20..27 log2 size)
    if(t.size()<0x2c||std::memcmp(t.data()+0x20,"XPR0",4)||e->index>=le32(t.data()+4))return {};
    const std::size_t rec=0x2cu+std::size_t(e->index)*0x14u;if(rec+0x10>t.size())return {};
    const std::size_t base=0x20u+le32(t.data()+0x28),off=le32(t.data()+rec+4);
    const std::uint32_t fmt=le32(t.data()+rec+0xc),format=(fmt>>8)&0xffu,levels=std::max(1u,(fmt>>16)&15u);
    const std::uint32_t w=1u<<((fmt>>20)&15u),h=1u<<((fmt>>24)&15u);
    const char* fourcc=format==0x0cu?"DXT1":format==0x0eu?"DXT3":format==0x0fu?"DXT5":nullptr;
    if(!fourcc)return {};
    std::size_t bytes=0;{std::uint32_t lw=w,lh=h;for(unsigned l=0;l<levels;++l){bytes+=dxt_level_bytes(format,lw,lh);lw=std::max(1u,lw/2);lh=std::max(1u,lh/2);}}
    // format bit 2: a cube map (a reflection), six faces each starting on 128 bytes
    const bool cube=(fmt&4u)!=0;const unsigned faces=cube?6u:1u;const std::size_t stride=(bytes+127)&~std::size_t(127);
    if(base+off+(faces-1)*stride+bytes>t.size())return {};
    std::vector<std::uint8_t> d(128+bytes*faces,0);
    const auto put=[&](std::size_t o,std::uint32_t v){std::memcpy(d.data()+o,&v,4);};
    std::memcpy(d.data(),"DDS ",4);put(4,124);put(8,levels>1?0x2100fu:0x81007u);put(12,h);put(16,w);
    put(20,dxt_level_bytes(format,w,h));put(28,levels);put(76,32);put(80,4);std::memcpy(d.data()+84,fourcc,4);
    put(108,(levels>1?0x401008u:0x1000u)|(cube?8u:0u));if(cube)put(112,0xfe00u);
    for(unsigned face=0;face<faces;++face)std::memcpy(d.data()+128+face*bytes,t.data()+base+off+face*stride,bytes);
    if(e->flip)dxt_flip(d,format,w,h,levels);
    if(e->transform==1u){if(w!=h)return {};return quad_dds(dxt_rgba(d.data()+128,format,w,h),w);}
    return d;
}
#if OR2_ENHANCEMENTS
struct TexturePackSnapshot {
    std::unordered_map<std::string,std::string> files;
    std::string arcade_data;
    bool arcade_hud{};
};
namespace {
struct ArcadeHudTexture {std::uint32_t hash;std::uint16_t width,height;const char* stem;unsigned index;};
constexpr ArcadeHudTexture ArcadeHudTable[]{
#include "enhancements/arcade_hud_table.inc"
};
struct ArcadeHudRegion {std::uint16_t source,sx,sy,dx,dy,width,height;};
constexpr ArcadeHudRegion ArcadeHudRegions[]{
#include "enhancements/arcade_hud_regions.inc"
};
struct ArcadeHudRegionAtlas {
    std::uint32_t hash;
    std::uint16_t width,height;
    const char* stem;
    std::uint32_t source_hash;
    std::uint16_t begin,count;
};
constexpr ArcadeHudRegionAtlas ArcadeHudRegionAtlases[]{
#include "enhancements/arcade_hud_region_atlases.inc"
};
struct ArcadeHudXpr {std::vector<std::uint8_t> bytes;std::uint32_t hash{};};
std::shared_ptr<const ArcadeHudXpr> arcade_hud_xpr(const std::string& path){
    // A pack worker uses the captured data root and immutable decompressed XPR.
    static std::mutex lock;
    static std::map<std::string,std::shared_ptr<const ArcadeHudXpr>> cache;
    {std::lock_guard<std::mutex> guard(lock);const auto it=cache.find(path);if(it!=cache.end())return it->second;}
    const auto raw=arcade_xmt_member(read_whole_file(path),nullptr);
    if(raw.size()<12u)return {};
    const auto xpr=read32(raw.data()+4),count=read32(raw.data()+8);
    if(xpr>raw.size()||raw.size()-xpr<12u||std::memcmp(raw.data()+xpr,"XPR0",4)||count>4096u)return {};
    auto texture=std::make_shared<ArcadeHudXpr>();
    texture->bytes.resize(32u);
    std::memcpy(texture->bytes.data()+4,&count,4);
    texture->bytes.insert(texture->bytes.end(),raw.begin()+xpr,raw.end());
    texture->hash=xxh32(texture->bytes.data(),texture->bytes.size());
    std::lock_guard<std::mutex> guard(lock);
    if(cache.size()>=16u)cache.erase(cache.begin());
    cache[path]=texture;
    return texture;
}
struct HudPixels {unsigned width{},height{};std::vector<std::uint8_t> bgra;};
HudPixels hud_pixels(const std::uint8_t* dds,std::size_t size){
    if(size<128||std::memcmp(dds,"DDS ",4))return {};
    const auto w=read32(dds+16),h=read32(dds+12);
    if(!w||!h||w>2048u||h>2048u)return {};
    const auto* pixels=dds+128;
    if(!std::memcmp(dds+84,"DXT1",4)||!std::memcmp(dds+84,"DXT3",4)||!std::memcmp(dds+84,"DXT5",4)){
        const unsigned format=dds[87]=='1'?0x0cu:dds[87]=='3'?0x0eu:0x0fu;
        if(size-128<dxt_level_bytes(format,w,h))return {};
        auto out=dxt_rgba(pixels,format,w,h);
        for(std::size_t i=0;i<out.size();i+=4)std::swap(out[i],out[i+2]);
        return {w,h,std::move(out)};
    }
    const auto bytes=std::size_t(w)*h*4;
    if(size-128<bytes||read32(dds+80)!=0x41u||read32(dds+88)!=32u||
       read32(dds+92)!=0xff0000u||read32(dds+96)!=0xff00u||read32(dds+100)!=0xffu||read32(dds+104)!=0xff000000u)return {};
    return {w,h,{pixels,pixels+bytes}};
}
std::vector<std::uint8_t> arcade_hud_compose(const ArcadeHudRegionAtlas& atlas,const ArcadeHudXpr& xpr,
                                             const std::uint8_t* original,std::size_t size){
    if(xpr.hash!=atlas.source_hash)return {};
    auto dst=hud_pixels(original,size);
    if(dst.bgra.empty())return {};
    std::map<unsigned,HudPixels> sources;
    for(unsigned i=atlas.begin;i<unsigned(atlas.begin)+atlas.count;++i){
        const auto& r=ArcadeHudRegions[i];
        auto [it,inserted]=sources.try_emplace(r.source);
        if(inserted){
            const auto dds=arcade_xpr_dds(xpr.bytes,r.source);
            it->second=hud_pixels(dds.data(),dds.size());
        }
        const auto& src=it->second;
        if(r.sx+r.width>src.width||r.sy+r.height>src.height||
           r.dx+r.width>dst.width||r.dy+r.height>dst.height)return {};
        // Both sprite layouts count Y from the bottom, whereas the DDS stores the first row at the top.
        for(unsigned y=0;y<r.height;++y){
            const auto s=(std::size_t(src.height-r.sy-r.height+y)*src.width+r.sx)*4;
            const auto d=(std::size_t(dst.height-r.dy-r.height+y)*dst.width+r.dx)*4;
            std::memcpy(dst.bgra.data()+d,src.bgra.data()+s,std::size_t(r.width)*4);
        }
    }
    std::vector<std::uint8_t> dds(128+dst.bgra.size());
    std::memcpy(dds.data(),"DDS ",4);
    auto put=[&](unsigned at,std::uint32_t v){std::memcpy(dds.data()+at,&v,4);};
    put(4,124);put(8,0x100fu);put(12,dst.height);put(16,dst.width);put(20,dst.width*4);put(28,1);
    put(76,32);put(80,0x41u);put(88,32);put(92,0xff0000u);put(96,0xff00u);put(100,0xffu);put(104,0xff000000u);put(108,0x1000u);
    std::memcpy(dds.data()+128,dst.bgra.data(),dst.bgra.size());
    return dds;
}
std::optional<TexturePackHit> arcade_hud_find(const TexturePackSnapshot& snapshot,std::uint32_t hash,std::uint32_t width,
                                              std::uint32_t height,const std::uint8_t* original,std::size_t size){
    if(!snapshot.arcade_hud||snapshot.arcade_data.empty())return std::nullopt;
    const auto find_atlas=[&](const auto& entries){
        const auto* e=std::lower_bound(std::begin(entries),std::end(entries),hash,
            [](const auto& atlas,std::uint32_t h){return atlas.hash<h;});
        return e!=std::end(entries)&&e->hash==hash&&e->width==width&&e->height==height?e:nullptr;
    };
    if(const auto* atlas=find_atlas(ArcadeHudTable)){
        const std::string path=snapshot.arcade_data+"/"+atlas->stem+"_xst.gz";
        if(const auto xpr=arcade_hud_xpr(path)){
            auto dds=arcade_xpr_dds(xpr->bytes,atlas->index);
            if(!dds.empty())return TexturePackHit{std::move(dds),path};
        }
    }else if(const auto* atlas=find_atlas(ArcadeHudRegionAtlases)){
        const std::string path=snapshot.arcade_data+"/"+atlas->stem+"_xst.gz";
        if(const auto xpr=arcade_hud_xpr(path)){
            auto dds=arcade_hud_compose(*atlas,*xpr,original,size);
            if(!dds.empty())return TexturePackHit{std::move(dds),path};
        }
    }
    return std::nullopt;
}
}
namespace {
#if defined(__SWITCH__) || defined(OR2_VITA)
constexpr std::size_t PrefetchBudget=96u<<20;
#else
constexpr std::size_t PrefetchBudget=384u<<20;
#endif
// The arcade row of a PC texture, nullptr when the table has none.
const ArcadeTexture* arcade_row(std::uint32_t hash,std::uint32_t width,std::uint32_t height){
    const auto* e=std::lower_bound(std::begin(ArcadeTable),std::end(ArcadeTable),hash,[](const ArcadeTexture& a,std::uint32_t h){return a.hash<h;});
    while(e!=std::end(ArcadeTable)&&e->hash==hash&&!(e->width==width&&e->height==height))++e;
    return e==std::end(ArcadeTable)||e->hash!=hash?nullptr:e;
}
struct Want {std::uint32_t hash,width,height;};
// The PC textures of a PMT (16-byte header, system then video section): their hash and size, as the
// bank loader names them (pc_pmt_loader.cpp: the texture records follow the 0x3C-byte objects).
std::vector<Want> pmt_wants(const std::vector<std::uint8_t>& pmt){
    std::vector<Want> out;
    if(pmt.size()<16)return out;
    const std::size_t system=le32(pmt.data()+8),video=le32(pmt.data()+12);
    if(16+system+video>pmt.size()||system<0x18)return out;
    const std::uint8_t* s=pmt.data()+16;const std::uint8_t* v=s+system;
    const std::size_t header=0x18u+std::size_t(le32(s+4))*0x3cu;
    const std::size_t count=le32(s+8),records=header+count*4u+4u+0xcu;
    if(header>system||count>65536||records+count*0x14u>system)return out;
    for(std::size_t i=0;i<count;++i){
        const std::size_t rec=records+i*0x14u,source=le32(s+rec+4),size=std::size_t(le32(s+rec+0x10))+0x80u;
        if(source>video||size>video-source||size<128||std::memcmp(v+source,"DDS ",4))continue;
        const std::uint32_t hash=xxh32(v+source,size);
        const std::uint32_t width=le32(v+source+16),height=le32(v+source+12);
        if(arcade_row(hash,width,height))out.push_back({hash,width,height});
    }
    return out;
}
// The prefetch worker: a PC model file the game reads (its textures listed, those with an arcade row
// converted), or the textures a race section asked for before its texture step (arcade_textures_request).
// The converted textures stay in memory (the least recently used dropped past the budget), those
// converted where they were asked too: a bank loaded again (a later race, a section the menus
// loaded first) never converts them again.
// The folder the conversions read: arcade_models' data folder, else the one the texture lookups
// found (texture_packs_set_root). The worker and the lookups must agree: with only the second set,
// every arcade texture of a race was converted on the game thread (race_load_guard, 11-05).
std::string conversion_dir();
struct Prefetch{
    struct Job {std::string label;std::vector<std::uint8_t> bytes;bool compressed{},urgent{};std::vector<Want> wants;std::size_t next{};std::uint64_t seq{};};
    std::mutex lock;std::condition_variable wake;bool started{},stop{};
    std::thread worker,stage_worker;
    std::deque<Job> jobs;std::uint64_t seq{};
    std::unordered_map<std::string,std::vector<std::uint8_t>> ready;std::deque<std::string> order;std::size_t bytes{},dropped{};
    std::set<std::string> wanted;                          // asked by a race section, not converted yet
    // Asked by a race section and not taken yet: never dropped by the budget below. A section asked
    // for textures already converted, then the LRU dropped them before its texture step, and the game
    // thread converted them again (40-60 ms each, the race_load_guard on the PS5 host, 11-05).
    std::unordered_map<std::string,unsigned> pinned;
};
Prefetch& prefetch(){static auto* p=new Prefetch;return *p;}   // never destroyed: the worker may still run at exit
std::function<void()> g_worker_setup;
// `d` kept as the conversion of `name` (false when one is kept already); p.lock held.
bool keep_locked(Prefetch& p,const std::string& name,std::vector<std::uint8_t> d){
    if(p.ready.count(name))return false;
    p.bytes+=d.size();p.order.push_back(name);p.ready.emplace(name,std::move(d));
    // Port diagnostic (dev builds): OR2_ARCADE_BUDGET_MB, another budget (the consoles' on a PC).
    static const std::size_t budget=[]{const char* v=platform::DevSwitches?std::getenv("OR2_ARCADE_BUDGET_MB"):nullptr;return v?std::size_t(std::strtoul(v,nullptr,10))<<20:PrefetchBudget;}();
    for(std::size_t i=0;p.bytes>budget&&i<p.order.size();){   // the least recently used dropped, unless pinned
        const auto& front=p.order[i];
        if(p.pinned.count(front)||front==name){++i;continue;}
        const auto old=p.ready.find(front);
        if(old!=p.ready.end()){p.bytes-=old->second.size();p.ready.erase(old);++p.dropped;}
        p.order.erase(p.order.begin()+std::ptrdiff_t(i));
    }
    return true;
}
void prefetch_worker(){
    if(g_worker_setup)g_worker_setup();
    auto& p=prefetch();
    std::vector<std::uint8_t> chunk;
    for(;;){
        Prefetch::Job job;
        {std::unique_lock<std::mutex> g(p.lock);p.wake.wait(g,[&]{return p.stop||!p.jobs.empty();});
         if(p.stop)return;job=std::move(p.jobs.front());p.jobs.pop_front();}
        OR2_PERF_ZONE("arcade texture preparation");
        const auto t0=std::chrono::steady_clock::now();
        if(!job.bytes.empty()){
            std::vector<std::uint8_t> pmt;
            if(job.compressed){
                if(chunk.empty())chunk.resize(65536);
                z_stream z{};
                if(inflateInit(&z)==Z_OK){
                    z.next_in=job.bytes.data();z.avail_in=uInt(job.bytes.size());
                    int rc=Z_OK;
                    while(rc==Z_OK){z.next_out=chunk.data();z.avail_out=uInt(chunk.size());rc=inflate(&z,Z_NO_FLUSH);
                        pmt.insert(pmt.end(),chunk.begin(),chunk.end()-std::ptrdiff_t(z.avail_out));}
                    inflateEnd(&z);if(rc!=Z_STREAM_END)pmt.clear();
                }
            }else pmt=std::move(job.bytes);
            job.wants=pmt_wants(pmt);
            std::vector<std::uint8_t>().swap(job.bytes);
        }
        std::size_t made=0;bool yielded=false;
        for(;job.next<job.wants.size();++job.next){
            {std::lock_guard<std::mutex> g(p.lock);if(p.stop)return;
             if(platform::preparation_should_yield(job,p.jobs)){
                 platform::preparation_enqueue(p.jobs,std::move(job),true);yielded=true;break;
             }}
            const auto& w=job.wants[job.next];
            const auto name=texture_pack_name(w.hash,w.width,w.height);
            {std::lock_guard<std::mutex> g(p.lock);if(p.ready.count(name)){p.wanted.erase(name);continue;}}
            auto d=arcade_texture_dds(conversion_dir(),w.hash,w.width,w.height);   // empty when it cannot be made: still ready (the PC texture)
            std::lock_guard<std::mutex> g(p.lock);
            p.wanted.erase(name);
            if(keep_locked(p,name,std::move(d)))++made;
        }
        if(static const bool trace=std::getenv("OR2_ARCADE_TIMING")!=nullptr;trace&&!yielded){
            std::size_t bytes=0,textures=0,dropped=0;
            {std::lock_guard<std::mutex> guard(p.lock);bytes=p.bytes;textures=p.ready.size();dropped=p.dropped;}
            std::fprintf(stderr,"[arcade_prefetch] %s: completed; last segment %zu textures in %.1f ms (cache %.1f MB, %zu textures, %zu dropped)\n",job.label.c_str(),made,
                std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count(),double(bytes)/1048576.0,textures,dropped);
        }
    }
}
void queue_job(Prefetch::Job job){
    auto& p=prefetch();std::lock_guard<std::mutex> g(p.lock);
    if(p.stop)return;
    job.seq=++p.seq;platform::preparation_enqueue(p.jobs,std::move(job));
    if(!p.started){p.started=true;p.worker=std::thread(prefetch_worker);}
    p.wake.notify_one();
}
// The worker converts whenever the player has the arcade files, TEXTURES on or off: switching
// TEXTURES in a race then finds every arcade texture ready (r4dius 2026-10-21).
bool prefetch_on(){
    if(conversion_dir().empty())return false;
    static const bool off=platform::DevSwitches&&std::getenv("OR2_ARCADE_NO_PREFETCH")!=nullptr;   // Port diagnostic: A/B checks (dev builds)
    return !off;
}
// A copy of the texture `name` converted already (now the most recently used), else false.
bool cached_conversion(const std::string& name,std::vector<std::uint8_t>& out){
    auto& p=prefetch();std::lock_guard<std::mutex> g(p.lock);
    const auto it=p.ready.find(name);if(it==p.ready.end())return false;
    out=it->second;
    if(const auto pin=p.pinned.find(name);pin!=p.pinned.end()&&--pin->second==0u)p.pinned.erase(pin);   // taken by its section
    if(const auto o=std::find(p.order.begin(),p.order.end(),name);o!=p.order.end()){p.order.erase(o);p.order.push_back(name);}
    return true;
}
void keep_conversion(const std::string& name,const std::vector<std::uint8_t>& d){
    auto& p=prefetch();std::lock_guard<std::mutex> g(p.lock);(void)keep_locked(p,name,d);
}
}
void arcade_set_worker_setup(std::function<void()> setup){g_worker_setup=std::move(setup);}
void arcade_apply_worker_setup(){if(g_worker_setup)g_worker_setup();}
void arcade_prefetch_stage_environments(const std::string& root){
    // The retail tree may open before the arcade files are found (texture_packs_use_launch_folder): its
    // root kept, the prefetch starts from there once they are (an empty root: the one kept).
    static std::mutex lock;static std::string kept;std::string game_root;
    {std::lock_guard<std::mutex> g(lock);if(!root.empty())kept=root;game_root=kept;}
    if(game_root.empty()||!prefetch_on())return;
    static std::atomic<bool> started{false};if(started.exchange(true))return;
    auto& p=prefetch();std::lock_guard<std::mutex> guard(p.lock);if(p.stop)return;
    p.stage_worker=std::thread([game_root]{
        arcade_apply_worker_setup();   // the platform's worker core and priority (a background thread)
        auto lower=[](std::string s){for(auto& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return s;};
        std::error_code ec;unsigned n=0;
        // Background discovery is optional. A device/read error must not escape
        // a std::thread and terminate the application while other readers run.
        std::filesystem::directory_iterator top_it(game_root,ec),end;
        for(;!ec&&top_it!=end;top_it.increment(ec)){
            const auto& top=*top_it;
            const auto dir=lower(top.path().filename().string());
            if((dir!="bk"&&dir!="driver")||!top.is_directory(ec))continue;
            std::error_code child_error;
            const bool shared_environment=dir=="bk"&&!(platform::DevSwitches&&std::getenv("OR2_BACKGROUND_ENV_REFERENCE"));
            const auto files=platform::background_pmt_files(top.path(),shared_environment,child_error);
            for(const auto& path:files){
                {auto& p=prefetch();std::lock_guard<std::mutex> g(p.lock);if(p.stop)return;}
                const auto bytes=read_whole_file(path.string());
                if(!bytes.empty()){arcade_prefetch_textures(path.generic_string(),bytes,true);++n;}
            }
            if(child_error)std::fprintf(stderr,"[arcade_prefetch] scan stopped in %s: %s\n",
                top.path().string().c_str(),child_error.message().c_str());
        }
        if(ec)std::fprintf(stderr,"[arcade_prefetch] scan stopped in %s: %s\n",game_root.c_str(),ec.message().c_str());
        std::fprintf(stderr,"[arcade_prefetch] %u background and driver models queued\n",n);
    });
}
void arcade_prefetch_textures(const std::string& relative,const std::vector<std::uint8_t>& bytes,bool compressed){
    if(bytes.empty()||!prefetch_on())return;
    constexpr const char* Suffix="_pmt.sz";const std::size_t n=std::strlen(Suffix);
    if(relative.size()<=n)return;
    std::string tail=relative.substr(relative.size()-n);for(auto& c:tail)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
    if(tail!=Suffix)return;
    Prefetch::Job job;job.label=relative;job.bytes=bytes;job.compressed=compressed;
    queue_job(std::move(job));
}
std::vector<std::string> arcade_textures_request(const std::vector<std::pair<const std::uint8_t*,std::size_t>>& textures){
    std::vector<std::string> names;
    if(!prefetch_on())return names;
    Prefetch::Job job;job.label="race section";job.urgent=true;
    {auto& p=prefetch();
     for(const auto& [dds,size]:textures){
         if(!dds||size<128||std::memcmp(dds,"DDS ",4))continue;
         const std::uint32_t hash=xxh32(dds,size),width=read32(dds+16),height=read32(dds+12);
         if(!arcade_row(hash,width,height))continue;
         auto name=texture_pack_name(hash,width,height);
         std::lock_guard<std::mutex> g(p.lock);
         ++p.pinned[name];   // kept until the section takes it, converted already or not
         if(p.ready.count(name))continue;
         if(p.wanted.insert(name).second)job.wants.push_back({hash,width,height});
         names.push_back(std::move(name));
     }}
    if(!job.wants.empty())queue_job(std::move(job));
    return names;
}
std::vector<std::string> arcade_textures_request_pmt(const std::vector<std::uint8_t>& pmt){
    std::vector<std::string> names;
    if(!prefetch_on())return names;
    Prefetch::Job job;job.label="models switch";job.urgent=true;
    {auto& p=prefetch();std::lock_guard<std::mutex> g(p.lock);
     for(const auto& w:pmt_wants(pmt)){
         auto name=texture_pack_name(w.hash,w.width,w.height);
         if(p.ready.count(name))continue;
         if(p.wanted.insert(name).second)job.wants.push_back(w);
         names.push_back(std::move(name));
     }}
    if(!job.wants.empty())queue_job(std::move(job));
    return names;
}
bool arcade_textures_ready(const std::vector<std::string>& names){
    if(names.empty())return true;
    auto& p=prefetch();std::lock_guard<std::mutex> g(p.lock);
    for(const auto& n:names)if(p.wanted.count(n))return false;
    return true;
}
namespace {
std::string g_root;
std::unordered_map<std::string,std::string> g_files;   // lower-case relative path -> path
TexturePackSnapshotPtr g_files_snapshot;
std::unordered_map<std::string,std::string> g_names;   // lower-case file name -> its first path
std::unordered_map<std::string,std::string> g_arcade;  // textures/arcade: lower-case file name -> path (arcade_textures)
std::string g_arcade_data;   // the folder holding the player's Lindbergh *_xmt.gz files, if any
bool g_arcade_hud_available=false;
std::mutex g_conversion_lock;std::string g_conversion_dir;   // its copy for the worker (conversion_dir)
std::string conversion_dir(){
    if(auto d=arcade_data_dir();!d.empty())return d;
    std::lock_guard<std::mutex> g(g_conversion_lock);return g_conversion_dir;
}
std::string lower(std::string s){for(auto& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return s;}
// Port: HD pack read-ahead. A pack's pictures are large (an uncompressed 4096x4096 is 64 MiB) and
// a 2D bank installs all of its own at once: read there, the menus froze for seconds (PS5,
// r4dius 2026-11-03). The pack files a session reads are listed in their order in
// <launch folder>/cache/texture_packs_order.txt; the next session's worker reads them ahead in
// that order (within a memory budget) and the bank takes each whole from memory, or waits for the
// one being read, never shows the original first. Files not read ahead are read where asked, as before.
// options.ini's `key=0` (a switch with no Settings row).
bool option_off(const char* key){
    const auto& path=tweaks_options_path();if(path.empty())return false;
    std::FILE* f=std::fopen(path.c_str(),"r");if(!f)return false;
    char line[512];bool off=false;const std::string k=std::string(key)+"=";
    while(std::fgets(line,sizeof line,f))if(std::strncmp(line,k.c_str(),k.size())==0)off=line[k.size()]=='0';
    std::fclose(f);return off;
}
struct PackReadAhead {
    std::mutex m;std::condition_variable wake,done;
    std::deque<std::string> queue;           // paths still to read, in the recorded order
    std::string busy;                        // the one being read
    std::unordered_map<std::string,std::vector<std::uint8_t>> ready;
#if defined(__SWITCH__) || defined(OR2_VITA)
    std::size_t bytes{},budget{std::size_t(256)<<20};   // the handhelds' memory
#else
    std::size_t bytes{},budget{std::size_t(1)<<30};
#endif
    std::thread worker;bool stop{};
    std::string order_path;
    // Per order file (one per pack): the previous session's order as read at its first start, the
    // files this session noted, and whether the file was started over ("w") yet. An HD PACK switch
    // (forget / start) keeps them: restarting re-read a file this session had just truncated (PS5,
    // 11-04: 174 files, then 28 after each switch).
    std::map<std::string,std::vector<std::string>> previous;
    std::map<std::string,std::set<std::string>> recorded;
    std::set<std::string> rewritten;
    ~PackReadAhead(){shutdown();}
    void shutdown(){{std::lock_guard<std::mutex> g(m);stop=true;}wake.notify_all();if(worker.joinable())worker.join();
        {std::lock_guard<std::mutex> g(enc.m);enc.stop=true;}enc.wake.notify_all();if(enc.worker.joinable())enc.worker.join();}
    void run(){
        for(;;){std::string path;
            {std::unique_lock<std::mutex> g(m);wake.wait(g,[&]{return stop||(!queue.empty()&&bytes<budget);});
             if(stop)return;path=std::move(queue.front());queue.pop_front();busy=path;}
            bool encoded=false;
            auto data=read_pack(path,encoded);
            // Converted here too (the texel permutation of a 4096x4096 picture is ~20 ms): the bank
            // takes it as the game uses it; normalize_pack_dds on a converted file returns at once.
            if(std::string why;!data.empty())(void)normalize_pack_dds(data,why);   // a failure keeps the file as read: the caller reports it
            if(!encoded&&!data.empty())queue_encode(path,data);
            {std::lock_guard<std::mutex> g(m);if(!drop_busy){bytes+=data.size();ready[path]=std::move(data);}drop_busy=false;busy.clear();}
            done.notify_all();
        }
    }
    // The file's bytes: from the read-ahead (waiting for it when it is being read), else read here.
    std::vector<std::uint8_t> take(const std::string& path){
        {std::unique_lock<std::mutex> g(m);
         note(path);
         done.wait(g,[&]{return busy!=path;});
         if(auto it=ready.find(path);it!=ready.end()){auto data=std::move(it->second);bytes-=data.size();ready.erase(it);wake.notify_all();return data;}
         if(auto it=std::find(queue.begin(),queue.end(),path);it!=queue.end())queue.erase(it);}   // asked before its turn: read here
        bool encoded=false;
        return read_pack(path,encoded);
    }
    // Port (bc_encode.hpp): the pack's pictures made DXT1 / DXT5 once, kept in <launch folder>/cache/pack_bc
    // (hd_pack_compress=0 in options.ini: as they come). A file is read from there when encoded already
    // (`encoded`), else as it is in the pack; this session then encodes it on a background thread for the
    // next one (the first session loads as before, never waits for the encoder).
    std::string bc_dir;bool bc_on{true};
    std::string bc_path(const std::string& path){
        std::string dir;
        {std::lock_guard<std::mutex> g(m);if(bc_dir.empty()||!bc_on)return {};dir=bc_dir;}
        const std::string file=path.substr(0,path.find(ZipMark));   // a zipped pack: the zip itself
        std::error_code ec;const auto size=std::filesystem::file_size(file,ec);
        char name[64];std::snprintf(name,sizeof name,"/%08x%08x_%llx.dds",unsigned(xxh32(reinterpret_cast<const std::uint8_t*>(path.data()),path.size(),0)),
            unsigned(xxh32(reinterpret_cast<const std::uint8_t*>(path.data()),path.size(),1)),static_cast<unsigned long long>(ec?0:size));
        return dir+name;
    }
    std::vector<std::uint8_t> read_pack(const std::string& path,bool& encoded){
        if(const auto cached=bc_path(path);!cached.empty()){std::error_code ec;
            if(std::filesystem::is_regular_file(cached,ec)){auto d=read_whole_file(cached);if(dds_is_bc(d)){encoded=true;return d;}}}
        return read_whole_file(path);
    }
    struct Encoder { std::mutex m;std::condition_variable wake;std::deque<std::pair<std::string,std::vector<std::uint8_t>>> jobs;
        std::size_t bytes{};std::thread worker;bool stop{}; };
    Encoder enc;
    void queue_encode(const std::string& path,const std::vector<std::uint8_t>& data){
        const auto out=bc_path(path);if(out.empty())return;
        std::lock_guard<std::mutex> g(enc.m);
        if(enc.bytes+data.size()>(std::size_t(256)<<20))return;   // the next session encodes it
        enc.bytes+=data.size();enc.jobs.emplace_back(out,data);
        if(!enc.worker.joinable())enc.worker=std::thread([this]{encode_run();});
        enc.wake.notify_one();
    }
    void encode_run(){
        for(;;){std::pair<std::string,std::vector<std::uint8_t>> job;
            {std::unique_lock<std::mutex> g(enc.m);enc.wake.wait(g,[&]{return enc.stop||!enc.jobs.empty();});
             if(enc.stop)return;job=std::move(enc.jobs.front());enc.jobs.pop_front();enc.bytes-=job.second.size();}
            const auto t0=std::chrono::steady_clock::now();
            if(!dds_encode_bc(job.second))continue;   // not A8R8G8B8, or a size not a multiple of 4: kept as it comes
            std::error_code ec;std::filesystem::create_directories(std::filesystem::path(job.first).parent_path(),ec);
            const std::string tmp=job.first+".tmp";
            if(std::FILE* f=std::fopen(tmp.c_str(),"wb")){
                const bool ok=std::fwrite(job.second.data(),1,job.second.size(),f)==job.second.size();std::fclose(f);
                if(ok)std::filesystem::rename(tmp,job.first,ec);else std::filesystem::remove(tmp,ec);
            }
            if(static const bool timing=std::getenv("OR2_ARCADE_TIMING")!=nullptr;timing)
                std::fprintf(stderr,"[texture_packs] encoded %s %zu KiB %.1f ms\n",job.first.c_str(),job.second.size()/1024,
                    std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count());
        }
    }
    // Under m: the session's order, each file once. Opened for each line, never kept open: a held
    // file keeps its folder from being deleted on Windows (HD PACK's DELETE, the tests' temporary folders).
    void note(const std::string& path){
        if(order_path.empty()||!recorded[order_path].insert(path).second)return;
        std::error_code ec;std::filesystem::create_directories(std::filesystem::path(order_path).parent_path(),ec);
        if(std::FILE* f=std::fopen(order_path.c_str(),rewritten.insert(order_path).second?"w":"a")){std::fprintf(f,"%s\n",path.c_str());std::fclose(f);}
    }
    // HD PACK switched (texture_packs_poll): the old pack's files are dropped, the one being read too.
    void forget(){
        std::lock_guard<std::mutex> g(m);
        queue.clear();ready.clear();bytes=0;drop_busy=!busy.empty();
        order_path.clear();
        wake.notify_all();
    }
    bool drop_busy{};
    void start(const std::string& order_file,const std::unordered_map<std::string,std::string>& files){
        std::set<std::string> known;for(const auto& [k,v]:files)known.insert(v);
        std::lock_guard<std::mutex> g(m);
        if(!previous.count(order_file)){auto& last=previous[order_file];   // read once a session
            if(std::FILE* f=std::fopen(order_file.c_str(),"r")){char line[1024];
                while(std::fgets(line,sizeof line,f)){std::string s(line);while(!s.empty()&&(s.back()==char(10)||s.back()==char(13)))s.pop_back();if(!s.empty())last.push_back(s);}
                std::fclose(f);}}
        order_path=order_file;
        bc_dir=std::filesystem::path(order_file).parent_path().string()+"/pack_bc";
        bc_on=!option_off("hd_pack_compress");
        for(const auto& s:previous[order_file])if(known.count(s))queue.push_back(s);   // a file of the old order still in the pack
        if(!queue.empty()&&!worker.joinable())worker=std::thread([this]{run();});
        wake.notify_all();
        std::fprintf(stderr,"[texture_packs] read-ahead: %zu files from %s (budget %zu MiB)\n",queue.size(),order_file.c_str(),budget>>20);
    }
};
PackReadAhead& read_ahead(){static PackReadAhead r;return r;}
// OutRun2006Tweaks' six button textures (the pad folders apply to them only).
bool pad_texture(std::uint32_t h){
    for(const auto b:{0x455717B2u,0x1F77CB88u,0xFA7BBB13u,0x39229D64u,0xACF61D7Cu,0x31C58963u})if(h==b)return true;
    return false;
}
// Every regular file under `root` (`file(path, path relative to root with '/')`), folder by folder; an
// entry or folder that fails is skipped and the walk goes on. The number of failures: on the PS5's /app0,
// recursive_directory_iterator stopped at its first error and listed 1 file of the HD GUI Pack's 292
// (r4dius 2026-11-01).
template<class F> std::size_t walk_files(const std::string& root,F&& file){
    namespace fs=std::filesystem;
    std::size_t errors=0;std::vector<std::string> todo{root};
    while(!todo.empty()){
        const std::string dir=todo.back();todo.pop_back();
        std::error_code ec;fs::directory_iterator it(dir,ec);
        if(ec){++errors;continue;}
        for(;it!=fs::directory_iterator();it.increment(ec)){
            if(ec){++errors;break;}
            const std::string path=dir+"/"+it->path().filename().string();
            std::error_code e;const auto st=fs::status(path,e);
            if(e){++errors;continue;}
            if(fs::is_directory(st))todo.push_back(path);
            else if(fs::is_regular_file(st))file(path,path.substr(root.size()+1));
        }
    }
    return errors;
}
}
namespace {
std::string g_base;            // the launch folder texture_packs_set_root was given
std::string g_pack="load";     // HD PACK (texture_packs_select)
std::vector<std::string> g_pack_names;   // the folders of <launch folder>/packs, listed with the root
bool g_load_available{};
// <launch folder>/textures/<sub>, else the Steam game's pc/textures/<sub> (game_folder.hpp: an
// OutRun2006Tweaks install copied whole into pc/ with its packs; r4dius 2026-11-01).
std::string game_textures(const std::string& base,const char* sub){
    std::error_code ec;const std::string own=base+"/textures/"+sub,pc=base+"/pc/textures/"+sub;
    return std::filesystem::is_directory(own,ec)||!std::filesystem::is_directory(pc,ec)?own:pc;
}
// HD PACK's folder: none (off), the game's textures/load (load), else <launch folder>/packs/<pack>/
// with the pack's own tree kept as it came (textures/load/..., or load/..., or the files themselves).
std::string pack_root(const std::string& base,const std::string& pack){
    if(pack=="off")return {};
    if(pack=="load")return game_textures(base,"load");
    const std::string top=base+"/packs/"+pack;
    std::error_code ec;
    if(!std::filesystem::is_directory(top,ec)&&std::filesystem::is_regular_file(top+".zip",ec))return top+".zip";   // kept zipped (list_pack)
    for(const char* sub:{"/textures/load","/load"})if(std::filesystem::is_directory(top+sub,ec))return top+sub;
    return top;
}
// The read-ahead's order (PackReadAhead), one file per pack: each pack is read in its own order.
std::string pack_order_file(const std::string& base,const std::string& pack){
    return base+"/cache/texture_packs_order"+(pack=="load"?std::string():"_"+pack)+".txt";
}
struct PackIndex { std::string root;std::unordered_map<std::string,std::string> files,names;std::size_t errors{}; };
PackIndex list_pack(const std::string& root){
    PackIndex p;p.root=root;
    const auto file=[&p](const std::string& path,const std::string& rel){
        p.files[lower(rel)]=path;
        auto name=lower(rel.substr(rel.find_last_of('/')+1));
        p.names.emplace(name,path);
        // "<index>_<HASH>_<W>x<H>.dds" (OutRun2006Tweaks' dumps): also found by its "<HASH>_<W>x<H>.dds"
        if(const auto u=name.find('_');u!=std::string::npos&&u>0&&name.find('_',u+1)!=std::string::npos&&
           std::all_of(name.begin(),name.begin()+std::ptrdiff_t(u),[](char ch){return ch>='0'&&ch<='9';}))
            p.names.emplace(name.substr(u+1),path);
    };
    std::error_code ec;
    if(root.size()>4&&lower(root.substr(root.size()-4))==".zip"){   // a pack kept zipped: its tree as in a folder
        std::vector<PackZipEntry> entries;std::string error;
        if(!pack_zip_list(root,entries,error)){std::fprintf(stderr,"[texture_packs] %s: %s\n",root.c_str(),error.c_str());p.errors=1;return p;}
        const auto top=pack_zip_top(entries);
        std::map<std::string,PackZipEntry> directory;
        for(const auto& e:entries){
            std::string rel=e.name.substr(top.size());
            for(const char* sub:{"textures/load/","load/"})if(lower(rel).rfind(sub,0)==0){rel.erase(0,std::strlen(sub));break;}
            if(rel.empty()||lower(rel).rfind("textures/",0)==0)continue;   // textures/arcade and the like: not the HD pack's
            file(root+ZipMark+e.name,rel);
            directory.emplace(e.name,e);
        }
        std::lock_guard<std::mutex> g(g_zips_lock);g_zips[root]=std::move(directory);
        return p;
    }
    if(root.empty()||!std::filesystem::is_directory(root,ec))return p;
    p.errors=walk_files(root,file);
    return p;
}
// The lookups take this pack from now on (game thread).
void use_pack(PackIndex&& p,const std::string& order){
    g_root=std::move(p.root);g_files=std::move(p.files);g_names=std::move(p.names);
    g_files_snapshot=std::make_shared<const TexturePackSnapshot>(TexturePackSnapshot{g_files,g_arcade_data,arcade_hud_available()&&tweak_on(Tweak::ArcadeHud)});
    std::fprintf(stderr,"[texture_packs] HD pack %s: %zu files in %s (%zu unreadable entries)\n",g_pack.c_str(),g_files.size(),
        g_root.empty()?"(none)":g_root.c_str(),p.errors);
    if(g_files.empty()&&p.errors==0&&g_pack!="off"&&g_pack!="load"){
        // A removed named pack should require an explicit activation again.
        const auto& options=tweaks_options_path();
        std::error_code ec;
        if(!options.empty()&&std::filesystem::is_regular_file(options,ec))
            (void)write_options(options,{{"hd_pack","off"}});
        g_pack="off";
    }
    read_ahead().forget();
    if(!g_files.empty())read_ahead().start(order,g_files);
}
void list_pack_names(){
    g_pack_names.clear();
    std::error_code ec;
    for(std::filesystem::directory_iterator it(g_base+"/packs",ec),end;!ec&&it!=end;it.increment(ec)){
        std::error_code e;std::string name=it->path().filename().string();
        if(name.empty()||name[0]=='.')continue;
        const auto l=lower(name);
        if(it->is_directory(e)){if(l.size()>4&&l.substr(l.size()-4)==".tmp")continue;}   // an older download being unpacked
        else if(it->is_regular_file(e)&&l.size()>4&&l.substr(l.size()-4)==".zip"&&!(l.size()>8&&l.substr(l.size()-8)==".tmp.zip"))name.resize(name.size()-4);   // a pack kept zipped (not one downloading)
        else continue;
        if(std::find(g_pack_names.begin(),g_pack_names.end(),name)==g_pack_names.end())g_pack_names.push_back(name);
    }
    std::sort(g_pack_names.begin(),g_pack_names.end(),[](const std::string& a,const std::string& b){return lower(a)<lower(b);});
    g_load_available=std::filesystem::is_directory(game_textures(g_base,"load"),ec);
}
// A HD PACK switch: the new pack listed on a thread, put in place at once by texture_packs_poll.
struct PackSwitch { std::mutex m;std::thread worker;bool ready{};PackIndex index;std::string order; };
PackSwitch& pack_switch(){static auto* s=new PackSwitch;return *s;}   // never destroyed: the worker may still run at exit
}
void texture_packs_shutdown(){
    auto& p=prefetch();
    {std::lock_guard<std::mutex> g(p.lock);p.stop=true;p.jobs.clear();}
    p.wake.notify_all();
    if(p.stage_worker.joinable())p.stage_worker.join();
    if(p.worker.joinable())p.worker.join();
    auto& s=pack_switch();if(s.worker.joinable())s.worker.join();
    read_ahead().shutdown();
}
void texture_packs_set_root(const std::string& dir){
    const std::string base=dir.empty()?std::string("."):dir;
    if(base==g_base)return;
    g_base=base;g_arcade.clear();
    std::error_code ec;
    // The arcade pack (arcade_textures): 3D textures by "<HASH>_<W>x<H>.dds", in any folder.
    if(const std::string arcade=game_textures(base,"arcade");std::filesystem::is_directory(arcade,ec)){
        const auto errors=walk_files(arcade,[](const std::string& path,const std::string& rel){
            g_arcade.emplace(lower(rel.substr(rel.find_last_of('/')+1)),path);});
        std::fprintf(stderr,"[texture_packs] %zu arcade files in %s (%zu unreadable entries)\n",g_arcade.size(),arcade.c_str(),errors);
    }
    ec.clear();
    // The player's arcade files themselves: the *_xmt.gz of OutRun 2 SP SDX (or2g/disk0/Jennifer/data),
    // copied into <launch folder>/arcade (or with their folders kept).
    // Then the platform's own arcade folder (arcade_set_extra_folder: the PS5's assets/arcade).
    // A platform's first folder (arcade_set_first_folder: the PS5 title folder's arcade/) before it.
    g_arcade_data.clear();
    if(!arcade_first_folder().empty())g_arcade_data=arcade_find_data(arcade_first_folder());
    if(g_arcade_data.empty())g_arcade_data=arcade_find_data(base+"/arcade");
    if(g_arcade_data.empty()&&!arcade_extra_folder().empty())g_arcade_data=arcade_find_data(arcade_extra_folder());
    const auto hud_bank_present=[](const auto& entry){
        std::error_code ec;
        return std::filesystem::is_regular_file(g_arcade_data+"/"+entry.stem+"_xst.gz",ec);
    };
    g_arcade_hud_available=!g_arcade_data.empty()&&(
        std::any_of(std::begin(ArcadeHudTable),std::end(ArcadeHudTable),hud_bank_present)||
        std::any_of(std::begin(ArcadeHudRegionAtlases),std::end(ArcadeHudRegionAtlases),hud_bank_present));
    {std::lock_guard<std::mutex> g(g_conversion_lock);g_conversion_dir=g_arcade_data;}
    if(!g_arcade_data.empty())arcade_prefetch_stage_environments({});   // the retail tree's root, if open already
    if(!g_arcade_data.empty())std::fprintf(stderr,"[texture_packs] arcade files in %s\n",g_arcade_data.c_str());
    list_pack_names();
    use_pack(list_pack(pack_root(base,g_pack)),pack_order_file(base,g_pack));
}
void texture_packs_select(const std::string& pack){
    const std::string p=pack.empty()?std::string("load"):pack;
    if(p==g_pack&&(p!="load"||!g_files.empty()))return;
    g_pack=p;
    if(g_base.empty())return;   // options.ini, before the first listing: texture_packs_set_root takes it
    auto& s=pack_switch();
    if(s.worker.joinable())s.worker.join();   // a switch still listing (a quick second step): replaced
    {std::lock_guard<std::mutex> g(s.m);s.ready=false;}
    s.worker=std::thread([&s,root=pack_root(g_base,p),order=pack_order_file(g_base,p)]{
        auto index=list_pack(root);
        std::lock_guard<std::mutex> g(s.m);s.index=std::move(index);s.order=order;s.ready=true;});
}
bool texture_packs_poll(){
    const bool arcade_hud=arcade_hud_available()&&tweak_on(Tweak::ArcadeHud);
    if(g_files_snapshot&&g_files_snapshot->arcade_hud!=arcade_hud){
        g_files_snapshot=std::make_shared<const TexturePackSnapshot>(TexturePackSnapshot{g_files,g_arcade_data,arcade_hud});
        texture_packs_changed();return true;   // reload live 2D banks through the existing pack-switch path
    }
    auto& s=pack_switch();
    {std::lock_guard<std::mutex> g(s.m);if(!s.ready)return false;s.ready=false;}
    s.worker.join();
    use_pack(std::move(s.index),s.order);
    texture_packs_changed();   // the 3D textures (scene renderer); the 2D banks: the caller
    return true;
}
const std::string& texture_packs_selected(){
    // Keep looking in Game Folder at launch even when it currently has no textures.
    static const std::string off="off";
    return g_pack=="load"&&!g_base.empty()&&g_files.empty()?off:g_pack;
}
const std::vector<std::string>& texture_packs_names(){return g_pack_names;}
bool texture_packs_load_available(){return g_load_available;}
void texture_packs_refresh_names(){if(!g_base.empty())list_pack_names();}
namespace {
std::atomic<unsigned> g_generation{0};
int g_arcade_choice=-1;   // texture_packs_choose_arcade: -1 the TEXTURES tweak
bool arcade_chosen(){return g_arcade_choice>=0?g_arcade_choice!=0:tweak_on(Tweak::ArcadeTextures);}
}
void texture_packs_choose_arcade(int choice){g_arcade_choice=choice;}
bool texture_packs_arcade_chosen(){return arcade_chosen();}
bool arcade_texture_converted(std::uint32_t hash,std::uint32_t width,std::uint32_t height){
    if(!g_arcade.empty())return true;   // a DDS pack: read as it is
    auto& p=prefetch();std::lock_guard<std::mutex> g(p.lock);return p.ready.count(texture_pack_name(hash,width,height))!=0;
}
unsigned texture_packs_generation(){return g_generation.load();}
void texture_packs_changed(){g_generation.fetch_add(1);}
std::size_t texture_packs_file_count(){
    return g_files.size()+(tweak_on(Tweak::ArcadeHud)&&arcade_hud_available()?1u:0u)+(arcade_chosen()?g_arcade.size()+(g_arcade_data.empty()?0u:1u):0u);}
bool arcade_textures_available(){return !g_arcade.empty()||!g_arcade_data.empty();}
bool arcade_models_available(){return !g_arcade_data.empty();}
bool arcade_hud_available(){return g_arcade_hud_available;}
void texture_packs_use_launch_folder(){
    const auto& options=tweaks_options_path();const auto slash=options.find_last_of("/\\");
    texture_packs_set_root(slash==std::string::npos?std::string("."):options.substr(0,slash));
}
std::string texture_pack_source(std::uint32_t hash,std::uint32_t width,std::uint32_t height){
    const bool arcade=arcade_chosen();
    if(g_names.empty()&&!(arcade&&(!g_arcade.empty()||!g_arcade_data.empty())))return {};
    const auto key=texture_pack_name(hash,width,height),name=lower(key);
    if(const auto it=g_names.find(name);it!=g_names.end())return it->second;
    if(!arcade)return {};
    if(const auto it=g_arcade.find(name);it!=g_arcade.end())return it->second;
    if(g_arcade_data.empty()||!arcade_row(hash,width,height))return {};
    {auto& p=prefetch();std::lock_guard<std::mutex> g(p.lock);
     if(const auto it=p.ready.find(key);it!=p.ready.end()&&it->second.empty())return {};}   // could not be made: the PC texture
    return g_arcade_data;
}
std::optional<TexturePackHit> texture_pack_find_any(const std::uint8_t* dds,std::size_t size){
    const bool arcade=arcade_chosen();
    if((g_names.empty()&&!(arcade&&(!g_arcade.empty()||!g_arcade_data.empty())))||!dds||size<128||std::memcmp(dds,"DDS ",4))return std::nullopt;
    const std::uint32_t hash=xxh32(dds,size),width=read32(dds+16),height=read32(dds+12);
    const auto name=lower(texture_pack_name(hash,width,height));
    auto it=g_names.find(name);   // an HD pack first, then the arcade pack, then the arcade files
    if(it==g_names.end()){
        if(!arcade)return std::nullopt;
        if(g_arcade.empty()||(it=g_arcade.find(name))==g_arcade.end()){
            if(g_arcade_data.empty())return std::nullopt;
            const auto t0_=std::chrono::steady_clock::now();
            std::vector<std::uint8_t> d;   // converted ahead by the worker or earlier, else here (and kept)
            if(const auto key=texture_pack_name(hash,width,height);!cached_conversion(key,d)&&arcade_row(hash,width,height)){
                const platform::RaceSyncLoad guard("arcade_texture",key);   // converted here, not by the worker
                if(guard.on){auto& p=prefetch();std::lock_guard<std::mutex> g(p.lock);   // why the worker had not made it
                    std::fprintf(stderr,"[race_sync_load] arcade_texture %s: wanted=%d pinned=%d worker=%d dirs=%s|%s\n",key.c_str(),int(p.wanted.count(key)),
                        int(p.pinned.count(key)),int(prefetch_on()),arcade_data_dir().c_str(),g_arcade_data.c_str());}
                d=arcade_texture_dds(g_arcade_data,hash,width,height);keep_conversion(key,d);}
            if(static const bool timing=std::getenv("OR2_ARCADE_TIMING")!=nullptr;timing){static double total=0;static unsigned n=0;
                const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0_).count();total+=ms;++n;
                std::fprintf(stderr,"[arcade_timing] texture %08X %.2f ms (%u, total %.0f ms) thread %zx\n",unsigned(hash),ms,n,total,
                    std::hash<std::thread::id>{}(std::this_thread::get_id())&0xffffu);}
            if(d.empty())return std::nullopt;
            return TexturePackHit{std::move(d),g_arcade_data};
        }
    }
    TexturePackHit hit{read_ahead().take(it->second),it->second};if(hit.dds.empty())return std::nullopt;
    if(std::string why;!normalize_pack_dds(hit.dds,why)){std::fprintf(stderr,"[texture_packs] %s: %s, the original texture kept\n",it->second.c_str(),why.c_str());return std::nullopt;}
    return hit;
}
TexturePackSnapshotPtr texture_pack_snapshot(){return g_files_snapshot;}
std::optional<TexturePackHit> texture_pack_find(const std::string& xst,unsigned index,const std::uint8_t* dds,std::size_t size,const char* pad){
    return texture_pack_find(g_files_snapshot,xst,index,dds,size,pad);
}
std::optional<TexturePackHit> texture_pack_find(const TexturePackSnapshotPtr& snapshot,const std::string& xst,unsigned index,const std::uint8_t* dds,std::size_t size,const char* pad){
    if(!snapshot||!dds||size<128||std::memcmp(dds,"DDS ",4))return std::nullopt;
    const std::uint32_t height=read32(dds+12),width=read32(dds+16),hash=xxh32(dds,size);
    const std::string name=lower(texture_pack_name(hash,width,height)),indexed=std::to_string(index)+"_"+name;
    const std::string x=lower(xst);
    std::vector<std::string> tries;
    if(pad&&pad_texture(hash)){
        const std::string p=lower(pad);
        for(const auto& n:{indexed,name})tries.push_back(x+"/"+p+"/"+n);
        for(const auto& n:{indexed,name})tries.push_back(p+"/"+x+"/"+n);
        for(const auto& n:{indexed,name})tries.push_back(p+"/"+n);
    }
    for(const auto& n:{indexed,name})tries.push_back(x+"/"+n);
    for(const auto& n:{indexed,name})tries.push_back(n);
    for(const auto& t:tries){
        const auto it=snapshot->files.find(t);if(it==snapshot->files.end())continue;
        TexturePackHit hit{read_ahead().take(it->second),it->second};if(hit.dds.empty())continue;
        if(std::string why;!normalize_pack_dds(hit.dds,why)){std::fprintf(stderr,"[texture_packs] %s: %s, the original texture kept\n",it->second.c_str(),why.c_str());continue;}
        return hit;
    }
    return arcade_hud_find(*snapshot,hash,width,height,dds,size);
}
#endif
}
#include "enhancements/bc_encode.inc"   // the pack pictures' DXT1 / DXT5 encoder (bc_encode.hpp)
