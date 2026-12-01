// Exercise the actual D3D11 adapter, not only shader compilation. An internal
// texture-alpha edge must gain sample coverage while opaque texels stay opaque.
#include "render/d3d11/d3d11_d3d9.hpp"
#include "enhancements/tweaks.hpp"
#include <cstdio>
#include <stdexcept>
#include <vector>
using Microsoft::WRL::ComPtr;
using namespace outrun::platform;
using namespace outrun::platform::d3d9;
static void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
int main(){try{
    ComPtr<ID3D11Device> device;ComPtr<ID3D11DeviceContext> context;
    const D3D_FEATURE_LEVEL levels[]{D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_1};
    require(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,levels,2,D3D11_SDK_VERSION,&device,nullptr,&context)),"Create WARP device");
    outrun::render::D3D11D3D9Device gpu(device.Get(),context.Get(),64,48);
    require(gpu.transparency_sample_available(),"Supersampling capability must reflect successful shader creation");
    require(gpu.msaa_available(2)&&gpu.msaa_available(4),"WARP offers the tested color/depth sample counts");
    gpu.set_render_state(RS_CULLMODE,CULL_NONE);gpu.set_render_state(RS_LIGHTING,0);
    gpu.set_render_state(RS_ZENABLE,0);gpu.set_render_state(RS_ZWRITEENABLE,0);
    gpu.set_render_state(RS_ALPHATESTENABLE,1);gpu.set_render_state(RS_ALPHAFUNC,CMP_GREATER);gpu.set_render_state(RS_ALPHAREF,128);
    gpu.set_texture_stage_state(0,1,2);gpu.set_texture_stage_state(0,2,2);
    gpu.set_texture_stage_state(0,4,2);gpu.set_texture_stage_state(0,5,2);
    gpu.set_sampler_state(0,SAMP_MINFILTER,2);gpu.set_sampler_state(0,SAMP_MAGFILTER,2);
    gpu.set_sampler_state(0,SAMP_ADDRESSU,3);gpu.set_sampler_state(0,SAMP_ADDRESSV,3);
    const auto texture=gpu.create_texture(2,1,1,0,21,0),surface=gpu.get_surface_level(texture,0);
    unsigned pitch{};auto* memory=gpu.lock_rect(surface,pitch);require(memory&&pitch>=8,"Lock alpha texture");
    const unsigned char texels[]{255,255,255,0,255,255,255,255};std::memcpy(memory,texels,sizeof texels);
    gpu.unlock_rect(surface);gpu.set_texture(0,texture);
    struct Vertex {float x,y,z;unsigned colour;float u,v;};
    const Vertex quad[]{{-.81f,-.79f,.5f,~0u,0,.5f},{.87f,-.79f,.5f,~0u,1,.5f},
                        {-.81f,.85f,.5f,~0u,.04f,.5f},{.87f,.85f,.5f,~0u,1.04f,.5f}};
    for(unsigned samples:{2u,4u})for(auto mode:{outrun::enhancements::TransparencyAa::Off,outrun::enhancements::TransparencyAa::Sample}){
        gpu.set_msaa(samples);outrun::enhancements::set_transparency_aa(mode);gpu.begin_frame();gpu.clear(7,0xff000000,1,0);
        gpu.set_fvf(0x142);gpu.draw_primitive_up(5,2,quad,sizeof(Vertex));gpu.end_frame();
        ComPtr<ID3D11Resource> resource;gpu.back_texture()->GetResource(&resource);ComPtr<ID3D11Texture2D> image;resource.As(&image);
        D3D11_TEXTURE2D_DESC desc{};image->GetDesc(&desc);desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Texture2D> readback;require(SUCCEEDED(device->CreateTexture2D(&desc,nullptr,&readback)),"Create readback");context->CopyResource(readback.Get(),image.Get());
        D3D11_MAPPED_SUBRESOURCE mapped{};require(SUCCEEDED(context->Map(readback.Get(),0,D3D11_MAP_READ,0,&mapped)),"Map readback");
        const auto pixel=[&](unsigned x,unsigned y){return static_cast<const unsigned char*>(mapped.pData)[y*mapped.RowPitch+x*4];};
        unsigned fractional{};for(unsigned y=12;y<36;++y)for(unsigned x=25;x<40;++x)if(pixel(x,y)>0&&pixel(x,y)<255)++fractional;
        const unsigned left=pixel(12,24),right=pixel(54,24);context->Unmap(readback.Get(),0);
        std::printf("D3D11 MSAA%u transparency=%u fractional-alpha-edge-pixels=%u left=%u right=%u\n",samples,unsigned(mode),fractional,left,right);
        require(left==0&&right==255,"Alpha test must preserve transparent and opaque texels");
        require(mode==outrun::enhancements::TransparencyAa::Off?fractional==0:fractional>0,"Supersampling must smooth the internal alpha edge");
    }
    require(gpu.errors.empty(),"D3D11 adapter errors");return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
