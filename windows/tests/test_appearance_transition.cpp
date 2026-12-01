// Real GPU readback: continuity, reversals, state preservation and idle cost.
#include "render/d3d11/d3d11_d3d9.hpp"
#include "platform/pc_appearance_transition.hpp"
#if OR2_WINDOWS_VULKAN
#include "render/vulkan/vk_d3d9.hpp"
#endif
#include <cstdio>
#include <stdexcept>
#include <vector>
using Microsoft::WRL::ComPtr;
using namespace outrun::platform;
static void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
template<class Gpu,class Read>void exercise(Gpu& gpu,Read read){
    gpu.set_ui_rect(true,true);gpu.set_msaa(4);
    PcAppearanceTransition fade;const auto start=PcAppearanceTransition::Clock::time_point{};
    auto frame=[&](unsigned colour,int ms){
        gpu.begin_frame();gpu.clear(7,colour,1,0);gpu.finish_scene();
        const auto rs=gpu.render;const auto st=gpu.stage;const auto ss=gpu.sampler;const auto tx=gpu.textures;const auto pipe=gpu.pipeline_bindings();
        unsigned viewport[6];gpu.get_viewport(viewport);
        fade.scene_complete(gpu,96,54,start+std::chrono::milliseconds(ms));
        unsigned after[6];gpu.get_viewport(after);
        require(rs==gpu.render&&st==gpu.stage&&ss==gpu.sampler&&tx==gpu.textures,"Transition preserves all render/texture/sampler state");
        const auto p=gpu.pipeline_bindings();require(!std::memcmp(viewport,after,sizeof after)&&!std::memcmp(&pipe,&p,sizeof p),"Transition preserves viewport and pipeline");
        gpu.end_frame();return read();
    };
    auto pixel=[&](const std::vector<unsigned char>& v,unsigned r,unsigned g,unsigned b){
        // Include corners and the diagonal shared by the full-screen strip.
        for(unsigned y=0;y<54;++y)for(unsigned x=0;x<96;++x){const auto* p=v.data()+(y*96+x)*4;
            require(std::abs(int(p[0])-int(r))<=2&&std::abs(int(p[1])-int(g))<=2&&std::abs(int(p[2])-int(b))<=2,"Expected continuous full-width fade color");}
    };
    fade.begin_mode(16);pixel(frame(0xffff0000,0),255,0,0);
    require(!fade.prepare(),"Ready asset swap waits for the pre-UI scene snapshot");pixel(frame(0xffff0000,1),255,0,0);
    require(fade.prepare(),"Captured old scene permits replacement");fade.changed();
    pixel(frame(0xff0000ff,2),255,0,0);pixel(frame(0xff0000ff,62),128,0,127);
    require(!fade.prepare(),"Rapid reversal captures current composite first");
    const auto before=frame(0xff0000ff,80);
    require(fade.prepare(),"Rapid reversal becomes ready");fade.changed();
    const auto after=frame(0xff00ff00,81);
    for(unsigned i=0;i<before.size();++i)if(i%4!=3)require(std::abs(int(before[i])-int(after[i]))<=1,"Reversal starts from the visible mixed image without a jump");
    pixel(frame(0xff00ff00,201),0,255,0);require(!fade.work_pending(),"Fade ends after 120 ms independently of simulation ticks");
    pixel(frame(0xff00ff00,220),0,255,0);
    require(!fade.prepare(),"Next change requests another capture");frame(0xff00ff00,221);
    require(fade.prepare(),"New capture ready");fade.changed();fade.begin_mode(19);
    pixel(frame(0xffffff00,222),255,255,0);require(!fade.work_pending(),"Changing game mode cancels stale scene snapshots");
    fade.release(gpu);require(gpu.errors.empty(),"No adapter errors");
}
class IdleDevice:public PcSoftD3D9Device{
public:
    IdleDevice():PcSoftD3D9Device(96,54){}
    unsigned calls{};
    unsigned create_texture(unsigned w,unsigned h,unsigned l,unsigned u,unsigned f,unsigned p)override{
        ++calls;return PcSoftD3D9Device::create_texture(w,h,l,u,f,p);}
    void stretch_rect(unsigned s,const std::int32_t* sr,unsigned t,const std::int32_t* tr,unsigned f)override{
        ++calls;PcSoftD3D9Device::stretch_rect(s,sr,t,tr,f);}
    void draw_primitive_up(unsigned t,unsigned n,const void* v,unsigned s)override{
        ++calls;PcSoftD3D9Device::draw_primitive_up(t,n,v,s);}
};
int main(){try{
    {
        IdleDevice idle;PcAppearanceTransition fade;
        for(unsigned i=0;i<100;++i)fade.scene_complete(idle,96,54,PcAppearanceTransition::Clock::now());
        require(idle.calls==0,"Idle transition submits no allocation, copy or draw");
        require(!fade.prepare(),"Capture requested");fade.scene_complete(idle,96,54,PcAppearanceTransition::Clock::now());
        require(fade.prepare(),"Capture ready");fade.changed();const auto now=PcAppearanceTransition::Clock::now();
        fade.scene_complete(idle,96,54,now);fade.scene_complete(idle,96,54,now+std::chrono::seconds(1));
        const auto calls=idle.calls;fade.scene_complete(idle,96,54,now+std::chrono::seconds(2));
        require(idle.calls==calls,"Completed transition has no continuing GPU work");fade.release(idle);
    }
    {
        ComPtr<ID3D11Device> device;ComPtr<ID3D11DeviceContext> context;
        require(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context)),"Create WARP device");
        outrun::render::D3D11D3D9Device gpu(device.Get(),context.Get(),96,54);
        exercise(gpu,[&]{
            ComPtr<ID3D11Resource> resource;gpu.back_texture()->GetResource(&resource);ComPtr<ID3D11Texture2D> image;resource.As(&image);
            D3D11_TEXTURE2D_DESC desc{};image->GetDesc(&desc);desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
            ComPtr<ID3D11Texture2D> copy;require(SUCCEEDED(device->CreateTexture2D(&desc,nullptr,&copy)),"Create readback");context->CopyResource(copy.Get(),image.Get());
            D3D11_MAPPED_SUBRESOURCE m{};require(SUCCEEDED(context->Map(copy.Get(),0,D3D11_MAP_READ,0,&m)),"Map readback");
            std::vector<unsigned char> out(96*54*4);for(unsigned y=0;y<54;++y)std::memcpy(out.data()+y*96*4,static_cast<unsigned char*>(m.pData)+y*m.RowPitch,96*4);
            context->Unmap(copy.Get(),0);return out;
        });
        std::puts("D3D11 appearance transition: colors, widescreen, MSAA4, reversal and state checks passed");
    }
#if OR2_WINDOWS_VULKAN
    {
        outrun::render::vulkan::Context context(96,54,false);
        outrun::render::VulkanD3D9Device gpu(context,96,54,false);
        exercise(gpu,[&]{return context.readback(gpu.back_texture());});
        std::puts("Vulkan appearance transition: colors, widescreen, MSAA4, reversal and state checks passed");
    }
#endif
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
