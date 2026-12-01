#include "d3d12_upscaler.hpp"
#include "system/port_fault.hpp"
#ifdef OR2_D3D12_FFX
#include "d3d12_ffx.hpp"
#endif
#ifdef OR2_D3D12_DLSS
#include "d3d12_dlss.hpp"
#endif
#include <cstdlib>
#include <stdexcept>
namespace outrun::render::d3d12 {
namespace {
// Development: OR2_D3D12_TEMPORAL_TEST=1 offers a stand-in for FSR 3.1 that
// scales the jittered colour to the output (the temporal targets, jitter and
// history run as with a real upscaler); =2 shows the motion (red / green,
// 16 render pixels = full) and the reactivity (blue) instead.
constexpr const char* TestShader=R"(
Texture2D colour:register(t0);Texture2D motion:register(t1);Texture2D reactive:register(t2);SamplerState smp:register(s0);
cbuffer Mode:register(b0){float4 mode;};
void vs_main(uint id:SV_VertexID,out float4 p:SV_Position,out float2 uv:TEXCOORD0){uv=float2(float((id<<1)&2),float(id&2));p=float4(uv*float2(2.0,-2.0)+float2(-1.0,1.0),0.0,1.0);}
float4 ps_main(float4 p:SV_Position,float2 uv:TEXCOORD0):SV_Target{
    if(mode.x<1.5)return colour.SampleLevel(smp,uv,0);
    float2 m=motion.SampleLevel(smp,uv,0).xy;return float4(saturate(abs(m)/16.0),reactive.SampleLevel(smp,uv,0).x,1.0);}
)";
unsigned test_mode(){const char* v=env("TEMPORAL_TEST");return v?unsigned(std::strtoul(v,nullptr,10)):0u;}
class TestUpscaler final:public Upscaler {
public:
    bool configure(enhancements::Resolution,enhancements::Resolution,std::string& error)override{
        try{
            auto& g=Graphics::get();
            vs_=compile(TestShader,"vs_main","vs_5_0");ps_=compile(TestShader,"ps_main","ps_5_0");
            D3D12_GRAPHICS_PIPELINE_STATE_DESC d{};d.pRootSignature=g.root();
            d.VS={vs_->GetBufferPointer(),vs_->GetBufferSize()};d.PS={ps_->GetBufferPointer(),ps_->GetBufferSize()};
            auto& t=d.BlendState.RenderTarget[0];t.RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;t.LogicOp=D3D12_LOGIC_OP_NOOP;
            t.SrcBlend=t.SrcBlendAlpha=D3D12_BLEND_ONE;t.DestBlend=t.DestBlendAlpha=D3D12_BLEND_ZERO;t.BlendOp=t.BlendOpAlpha=D3D12_BLEND_OP_ADD;
            d.SampleMask=~0u;d.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;d.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;d.RasterizerState.DepthClipEnable=TRUE;
            d.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;d.NumRenderTargets=1;d.RTVFormats[0]=DXGI_FORMAT_R8G8B8A8_UNORM;d.SampleDesc.Count=1;
            pipeline_=g.pipeline("temporal/test",d);return true;
        }catch(const std::exception& e){OR2_PORT_FAULT();error=e.what();return false;}
    }
    bool dispatch(const enhancements::FsrPreparedFrame&,const enhancements::FsrSettings&,const UpscalerInputs& in,std::string& error)override{
        try{
            auto& g=Graphics::get();
            if(!rtv_||output_!=in.output){
                rtv_=std::make_unique<View>();rtv_->pool=&g.rtv_pool;rtv_->slot=g.rtv_pool.allocate();
                g.device()->CreateRenderTargetView(in.output->resource.Get(),nullptr,rtv_->handle());output_=in.output;}
            const D3D12_CPU_DESCRIPTOR_HANDLE srvs[3]{in.colour->srv_handle(),in.motion->srv_handle(),in.reactive->srv_handle()};
            const auto table=g.views(srvs,3);
            const float mode[4]{float(test_mode()),0,0,0};const auto constants=g.constants(mode,sizeof mode);
            g.transition(*in.output,~0u,D3D12_RESOURCE_STATE_RENDER_TARGET);
            auto* l=g.list();const auto rtv=rtv_->handle();l->OMSetRenderTargets(1,&rtv,FALSE,nullptr);
            const D3D12_VIEWPORT vp{0,0,float(in.output->width),float(in.output->height),0,1};l->RSSetViewports(1,&vp);
            const D3D12_RECT all{0,0,LONG(in.output->width),LONG(in.output->height)};l->RSSetScissorRects(1,&all);
            l->SetPipelineState(pipeline_);
            for(unsigned p=VsC0;p<=PsC3;++p)l->SetGraphicsRootConstantBufferView(p,p==PsC0?constants:g.zero_constants());
            l->SetGraphicsRootDescriptorTable(RootViews,table);l->SetGraphicsRootDescriptorTable(RootSamplers,g.sampler_linear());
            l->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);l->DrawInstanced(3,1,0,0);
            g.transition(*in.output,~0u,D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
            return true;
        }catch(const std::exception& e){OR2_PORT_FAULT();error=e.what();return false;}
    }
private:
    ComPtr<ID3DBlob> vs_,ps_;ID3D12PipelineState* pipeline_{};
    std::unique_ptr<View> rtv_;const Image* output_{};
};
}
bool upscaler_available(enhancements::FsrVersion version){
    if(version==enhancements::FsrVersion::Fsr31&&test_mode())return true;
#ifdef OR2_D3D12_FFX
    if(ffx_available(version))return true;
#endif
#ifdef OR2_D3D12_DLSS
    if(version==enhancements::FsrVersion::Dlss&&dlss_available())return true;
#endif
    return false;
}
std::unique_ptr<Upscaler> make_upscaler(enhancements::FsrVersion version,std::string& error){
    if(version==enhancements::FsrVersion::Fsr31&&test_mode())return std::make_unique<TestUpscaler>();
#ifdef OR2_D3D12_FFX
    if(ffx_available(version))return make_ffx_upscaler(version,error);
#endif
#ifdef OR2_D3D12_DLSS
    if(version==enhancements::FsrVersion::Dlss)return make_dlss_upscaler(enhancements::FsrQuality::Quality,error);   // follows the settings' quality
#endif
    error="no Direct3D 12 upscaler for this version";return nullptr;
}
}
