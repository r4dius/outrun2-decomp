#include "render/d3d11/fxaa_hlsl.hpp"
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <cstdio>
#include <cstring>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
#include <utility>
using Microsoft::WRL::ComPtr;
namespace {
void ok(HRESULT result){if(FAILED(result))throw std::runtime_error("FXAA GPU operation failed: "+std::to_string(unsigned(result)));}
ComPtr<ID3DBlob> compile(const std::string& source,const char* entry,const char* target){
    ComPtr<ID3DBlob> code,error;const auto result=D3DCompile(source.data(),source.size(),"fxaa-test",nullptr,nullptr,entry,target,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&error);
    if(FAILED(result)&&error)std::fprintf(stderr,"%s\n",static_cast<const char*>(error->GetBufferPointer()));ok(result);return code;
}
}
int main(){try{
    ComPtr<ID3D11Device> device;ComPtr<ID3D11DeviceContext> context;
    auto result=D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context);
    if(FAILED(result))ok(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context));
    const auto vs=compile(outrun::render::hlsl::fxaa,"vs_main","vs_4_1");
    ComPtr<ID3D11VertexShader> vertex;ok(device->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&vertex));
    ComPtr<ID3D11PixelShader> pixels[2];
    for(unsigned mode=0;mode<2;++mode){const auto ps=compile(std::string(mode?"#define OR2_FXAA_EARLY_EXIT 1\n":"")+outrun::render::hlsl::fxaa,"ps_main","ps_4_1");
        ok(device->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,&pixels[mode]));}
    D3D11_SAMPLER_DESC sampler_description{};sampler_description.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampler_description.AddressU=sampler_description.AddressV=sampler_description.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;sampler_description.MaxLOD=D3D11_FLOAT32_MAX;
    ComPtr<ID3D11SamplerState> sampler;ok(device->CreateSamplerState(&sampler_description,&sampler));
    D3D11_RASTERIZER_DESC raster_description{};raster_description.FillMode=D3D11_FILL_SOLID;raster_description.CullMode=D3D11_CULL_NONE;raster_description.DepthClipEnable=TRUE;
    ComPtr<ID3D11RasterizerState> raster;ok(device->CreateRasterizerState(&raster_description,&raster));
    context->RSSetState(raster.Get());context->VSSetShader(vertex.Get(),nullptr,0);context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    D3D11_DEPTH_STENCIL_DESC depth_description{};ComPtr<ID3D11DepthStencilState> depth;
    ok(device->CreateDepthStencilState(&depth_description,&depth));context->OMSetDepthStencilState(depth.Get(),0);
    D3D11_BLEND_DESC blend_description{};blend_description.RenderTarget[0].RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
    ComPtr<ID3D11BlendState> blend;ok(device->CreateBlendState(&blend_description,&blend));context->OMSetBlendState(blend.Get(),nullptr,~0u);
    auto* sampler_pointer=sampler.Get();context->PSSetSamplers(0,1,&sampler_pointer);
    std::mt19937 random(0xfaa123u);std::uint64_t compared=0;
    for(const auto extent:{std::pair<unsigned,unsigned>{128,96},{37,23}})for(unsigned pattern=0;pattern<12;++pattern){
        const auto width=extent.first,height=extent.second;std::vector<unsigned char> input(std::size_t(width)*height*4);
        for(unsigned y=0;y<height;++y)for(unsigned x=0;x<width;++x){
            const auto at=(std::size_t(y)*width+x)*4;
            for(unsigned channel=0;channel<4;++channel){unsigned value=0;
                if(pattern==0)value=17u+channel*23u;
                else if(pattern==1)value=100u+(x+y)%3u;
                else if(pattern==2)value=((x/3u+y/3u)&1u)?255u:0u;
                else if(pattern==3)value=x==width/2u?255u:0u;
                else if(pattern==4)value=y==height/2u?255u:0u;
                else if(pattern==5)value=(x+y)%7u==0u?255u:0u;
                else if(pattern==6)value=unsigned(random()%12u)+120u;
                else if(pattern==7)value=x*255u/width;
                else if(pattern==8)value=y*255u/height;
                else value=unsigned(random()%256u);
                input[at+channel]=static_cast<unsigned char>(value);
            }
        }
        D3D11_TEXTURE2D_DESC description{};description.Width=width;description.Height=height;description.MipLevels=description.ArraySize=1;
        description.Format=DXGI_FORMAT_R8G8B8A8_UNORM;description.SampleDesc.Count=1;description.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data{input.data(),width*4u,0};ComPtr<ID3D11Texture2D> source;ok(device->CreateTexture2D(&description,&data,&source));
        ComPtr<ID3D11ShaderResourceView> view;ok(device->CreateShaderResourceView(source.Get(),nullptr,&view));auto* view_pointer=view.Get();context->PSSetShaderResources(0,1,&view_pointer);
        description.BindFlags=D3D11_BIND_RENDER_TARGET;ComPtr<ID3D11Texture2D> target;ok(device->CreateTexture2D(&description,nullptr,&target));
        ComPtr<ID3D11RenderTargetView> output;ok(device->CreateRenderTargetView(target.Get(),nullptr,&output));auto* output_pointer=output.Get();context->OMSetRenderTargets(1,&output_pointer,nullptr);
        description.BindFlags=0;description.Usage=D3D11_USAGE_STAGING;description.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Texture2D> staging;ok(device->CreateTexture2D(&description,nullptr,&staging));
        const D3D11_VIEWPORT viewport{0,0,float(width),float(height),0,1};context->RSSetViewports(1,&viewport);
        std::vector<unsigned char> reference(input.size());
        for(unsigned mode=0;mode<2;++mode){
            const float sentinel[]{.25f,.75f,.125f,.625f};context->ClearRenderTargetView(output.Get(),sentinel);
            context->PSSetShader(pixels[mode].Get(),nullptr,0);context->Draw(3,0);context->CopyResource(staging.Get(),target.Get());
            D3D11_MAPPED_SUBRESOURCE mapped{};ok(context->Map(staging.Get(),0,D3D11_MAP_READ,0,&mapped));
            for(unsigned y=0;y<height;++y){const auto* row=static_cast<const unsigned char*>(mapped.pData)+std::size_t(y)*mapped.RowPitch;
                auto* expected=reference.data()+std::size_t(y)*width*4u;
                if(!mode)std::memcpy(expected,row,width*4u);
                else if(std::memcmp(expected,row,width*4u)){context->Unmap(staging.Get(),0);throw std::runtime_error("FXAA early exit changed GPU output pixels in pattern "+std::to_string(pattern));}
            }
            context->Unmap(staging.Get(),0);
        }
        if(pattern==0&&reference!=input)throw std::runtime_error("FXAA reference did not write the expected constant image");
        compared+=std::uint64_t(width)*height;
        ID3D11ShaderResourceView* none=nullptr;context->PSSetShaderResources(0,1,&none);context->OMSetRenderTargets(0,nullptr,nullptr);
    }
    std::printf("FXAA GPU: %llu pixel RGBA values match exactly across flat, low-contrast, edge and random images\n",(unsigned long long)compared);
    return 0;
}catch(const std::exception& error){std::fprintf(stderr,"FAIL: %s\n",error.what());return 1;}}
