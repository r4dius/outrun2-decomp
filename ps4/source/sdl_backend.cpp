// PS4 display for the PS5 port's SDL presenter (ps5/source/sdl_backend.hpp).
// OpenOrbis ships SDL 2.0.9, without SDL_RenderGeometry or texture scale
// modes, so the frame is composed on the CPU (textured, coloured quads and
// RGBA blits, alpha blended like the PS5 SDL path) and SDL only presents it.
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "sdl_backend.hpp"
#include "platform/pc_dds.hpp"
#include "title_folder.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <stdexcept>

namespace outrun::ps5_runtime {
namespace {
struct CpuImage {unsigned width{},height{};std::vector<std::uint8_t> rgba;};
// The composed frame and the decoded images of one display.
struct Composer {
    std::vector<std::uint32_t> frame;        // RGBA8 in memory order
    std::map<const void*,std::unique_ptr<CpuImage>> images;
    SDL_Texture* target{};
};
std::map<const SdlDisplay*,Composer> composers;
inline void blend(std::uint8_t* d,unsigned r,unsigned g,unsigned b,unsigned a){
    if(a==0)return;
    if(a==255){d[0]=std::uint8_t(r);d[1]=std::uint8_t(g);d[2]=std::uint8_t(b);d[3]=255;return;}
    const unsigned ia=255-a;
    d[0]=std::uint8_t((r*a+d[0]*ia+127)/255);d[1]=std::uint8_t((g*a+d[1]*ia+127)/255);
    d[2]=std::uint8_t((b*a+d[2]*ia+127)/255);d[3]=std::uint8_t(a+(d[3]*ia+127)/255);
}
CpuImage* image_of(SDL_Texture* t){return reinterpret_cast<CpuImage*>(t);}
}
SdlDisplay::~SdlDisplay(){
    auto i=composers.find(this);
    if(i!=composers.end()){if(i->second.target)SDL_DestroyTexture(i->second.target);composers.erase(i);}
    if(renderer_)SDL_DestroyRenderer(renderer_);
    if(window_)SDL_DestroyWindow(window_);
}
bool SdlDisplay::open(unsigned w,unsigned h,std::string& error){
    width_=w;height_=h;
    // The homebrew VideoOut backend shows a 1920x1080 display.
    window_=SDL_CreateWindow("OutRun 2006 PS4",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1920,1080,SDL_WINDOW_SHOWN);
    if(!window_){error=SDL_GetError();return false;}
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"linear");
    renderer_=SDL_CreateRenderer(window_,-1,SDL_RENDERER_SOFTWARE);
    if(!renderer_){error=SDL_GetError();return false;}
    if(SDL_RenderSetLogicalSize(renderer_,int(w),int(h))<0){error=SDL_GetError();return false;}
    auto& c=composers[this];
    c.frame.assign(std::size_t(w)*h,0);
    c.target=SDL_CreateTexture(renderer_,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,int(w),int(h));
    if(!c.target){error=SDL_GetError();return false;}
    std::fprintf(stdout,"PS4 display: SDL driver=%s, software D3D9 + CPU composition %ux%u\n",SDL_GetCurrentVideoDriver(),w,h);
    return true;
}
void SdlDisplay::clear(){auto& f=composers.at(this).frame;std::fill(f.begin(),f.end(),0xff000000u);}
SDL_Texture* SdlDisplay::upload(const void* key,const std::uint8_t* pixels,unsigned w,unsigned h,bool update){
    if(!pixels||!w||!h)throw std::runtime_error("invalid display texture");
    auto& slot=composers.at(this).images[key];bool fresh=false;
    if(!slot||slot->width!=w||slot->height!=h){slot=std::make_unique<CpuImage>();slot->width=w;slot->height=h;fresh=true;}
    if(fresh||update)slot->rgba.assign(pixels,pixels+std::size_t(w)*h*4);
    textures_[key]={reinterpret_cast<SDL_Texture*>(slot.get()),w,h};
    return reinterpret_cast<SDL_Texture*>(slot.get());
}
SDL_Texture* SdlDisplay::texels(const void* key,platform::MeshPreviewTextureFormat f,unsigned w,unsigned h,const std::vector<std::uint8_t>& bytes){
    auto i=textures_.find(key);if(i!=textures_.end())return i->second.texture;
    platform::PcDdsTexture texture{};texture.width=w;texture.height=h;texture.levels=1;
    texture.format=f==platform::MeshPreviewTextureFormat::bc1?platform::PcDdsTexture::Format::bc1:
        f==platform::MeshPreviewTextureFormat::bc2?platform::PcDdsTexture::Format::bc2:
        f==platform::MeshPreviewTextureFormat::bc3?platform::PcDdsTexture::Format::bc3:platform::PcDdsTexture::Format::rgba8;
    texture.faces.resize(1);texture.faces[0].push_back({w,h,bytes});
    auto rgba=platform::pc_dds_rgba(texture,0,0);
    if(rgba.size()!=std::size_t(w)*h*4)throw std::runtime_error("DDS decode size mismatch");
    return upload(key,rgba.data(),w,h,false);
}
// Two triangles (0,1,2) (2,3,0), perspective-free like SDL_RenderGeometry:
// vertex colours and texture coordinates interpolate linearly in screen space.
void SdlDisplay::quad(const std::array<platform::MeshPreviewVertex,4>& v,SDL_Texture* texture,unsigned,unsigned){
    const auto* image=image_of(texture);auto& frame=composers.at(this).frame;
    float x[4],y[4];
    for(unsigned k=0;k<4;++k){x[k]=(v[k].position[0]+1)*0.5f*float(width_);y[k]=(1-v[k].position[1])*0.5f*float(height_);}
    const unsigned tris[2][3]{{0,1,2},{2,3,0}};
    for(const auto& t:tris){
        const unsigned a=t[0],b=t[1],c=t[2];
        const float area=(x[b]-x[a])*(y[c]-y[a])-(x[c]-x[a])*(y[b]-y[a]);
        if(std::fabs(area)<1e-6f)continue;
        const int x0=std::max(0,int(std::floor(std::min({x[a],x[b],x[c]})))),x1=std::min(int(width_)-1,int(std::ceil(std::max({x[a],x[b],x[c]}))));
        const int y0=std::max(0,int(std::floor(std::min({y[a],y[b],y[c]})))),y1=std::min(int(height_)-1,int(std::ceil(std::max({y[a],y[b],y[c]}))));
        for(int py=y0;py<=y1;++py)for(int px=x0;px<=x1;++px){
            const float sx=float(px)+0.5f,sy=float(py)+0.5f;
            const float wa=((x[b]-sx)*(y[c]-sy)-(x[c]-sx)*(y[b]-sy))/area;
            const float wb=((x[c]-sx)*(y[a]-sy)-(x[a]-sx)*(y[c]-sy))/area;
            const float wc=1-wa-wb;
            if(wa<0||wb<0||wc<0)continue;
            auto lerp=[&](auto get){return wa*get(v[a])+wb*get(v[b])+wc*get(v[c]);};
            float col[4];
            for(unsigned i=0;i<4;++i)col[i]=std::clamp(lerp([i](const platform::MeshPreviewVertex& q){return q.color[i];}),0.0f,1.0f);
            float tr=1,tg=1,tb=1,ta=1;
            if(image&&image->width&&image->height){
                const float u=std::clamp(lerp([](const platform::MeshPreviewVertex& q){return q.uv[0];}),0.0f,1.0f);
                const float w=std::clamp(lerp([](const platform::MeshPreviewVertex& q){return q.uv[1];}),0.0f,1.0f);
                const unsigned tx=std::min(image->width-1,unsigned(u*float(image->width)));
                const unsigned ty=std::min(image->height-1,unsigned(w*float(image->height)));
                const auto* s=&image->rgba[(std::size_t(ty)*image->width+tx)*4];
                tr=s[0]/255.0f;tg=s[1]/255.0f;tb=s[2]/255.0f;ta=s[3]/255.0f;
            }
            blend(reinterpret_cast<std::uint8_t*>(&frame[std::size_t(py)*width_+unsigned(px)]),
                unsigned(tr*col[0]*255.0f+0.5f),unsigned(tg*col[1]*255.0f+0.5f),unsigned(tb*col[2]*255.0f+0.5f),unsigned(ta*col[3]*255.0f+0.5f));
        }
    }
}
void SdlDisplay::rgba(const void* key,const std::uint8_t* bytes,unsigned w,unsigned h,int x,int y,int width,int height){
    if(!bytes||!w||!h||width<=0||height<=0)return;
    (void)key;auto& frame=composers.at(this).frame;
    const int dx0=std::max(0,x),dx1=std::min(int(width_),x+width),dy0=std::max(0,y),dy1=std::min(int(height_),y+height);
    for(int py=dy0;py<dy1;++py){
        const unsigned sy=std::min(h-1,unsigned((std::int64_t(py-y)*h)/height));
        for(int px=dx0;px<dx1;++px){
            const unsigned sx=std::min(w-1,unsigned((std::int64_t(px-x)*w)/width));
            const auto* s=bytes+(std::size_t(sy)*w+sx)*4;
            blend(reinterpret_cast<std::uint8_t*>(&frame[std::size_t(py)*width_+unsigned(px)]),s[0],s[1],s[2],s[3]);
        }
    }
}
bool SdlDisplay::present(std::string& error){
    auto& c=composers.at(this);
    // Checks without a screen grab: with screenshot.flag in the title folder,
    // every 300th frame (up to 40) is saved there as frame-NNNNN.ppm.
    static const std::string user=ps4_runtime::title_directory();
    static const bool dump=[]{if(auto* f=std::fopen((user+"/screenshot.flag").c_str(),"rb")){std::fclose(f);return true;}return false;}();
    static unsigned frames=0,dumps=0;
    if(dump&&++frames%300==0&&dumps<40){
        char name[32];std::snprintf(name,sizeof name,"/frame-%05u.ppm",frames);
        if(auto* f=std::fopen((user+name).c_str(),"wb")){
            std::fprintf(f,"P6\n%u %u\n255\n",width_,height_);
            std::vector<std::uint8_t> row(std::size_t(width_)*3);
            for(unsigned y=0;y<height_;++y){
                for(unsigned x=0;x<width_;++x){const auto* p=reinterpret_cast<const std::uint8_t*>(&c.frame[std::size_t(y)*width_+x]);
                    row[x*3]=p[0];row[x*3+1]=p[1];row[x*3+2]=p[2];}
                std::fwrite(row.data(),1,row.size(),f);
            }
            std::fclose(f);++dumps;
        }
    }
    SDL_ClearError();
    if(SDL_UpdateTexture(c.target,nullptr,c.frame.data(),int(width_)*4)<0||
       SDL_RenderClear(renderer_)<0||SDL_RenderCopy(renderer_,c.target,nullptr,nullptr)<0){error=SDL_GetError();return false;}
    SDL_RenderPresent(renderer_);
    if(*SDL_GetError()){error=SDL_GetError();return false;}
    return true;
}
}
