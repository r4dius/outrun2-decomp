#include "d3d12_display.hpp"
#include "system/port_fault.hpp"
#include "platform/pc_dds.hpp"
#include <cstring>
#include <stdexcept>
namespace outrun::render {
using namespace d3d12;
namespace {
constexpr const char* Shader=R"HLSL(
struct VsIn{float2 p:POSITION;float4 c:COLOR0;float2 uv:TEXCOORD0;};
struct Varying{float4 p:SV_Position;float4 c:COLOR0;float2 uv:TEXCOORD0;};
Texture2D image:register(t0);SamplerState smp:register(s0);
Varying vs_main(VsIn v){Varying o;o.p=float4(v.p,0,1);o.c=v.c;o.uv=v.uv;return o;}
float4 ps_main(Varying v):SV_Target{return image.Sample(smp,v.uv)*v.c;}
)HLSL";
struct QuadVertex {float p[2],c[4],uv[2];};
}
bool D3D12Display::open(unsigned w,unsigned h,std::string& error){
    try{
        width_=w;height_=h;auto& g=Graphics::get();g.follow_window();   // a new swap chain after a live API switch
        vertex_=compile(Shader,"vs_main","vs_5_0");pixel_=compile(Shader,"ps_main","ps_5_0");
        static const D3D12_INPUT_ELEMENT_DESC elements[]{
            {"POSITION",0,DXGI_FORMAT_R32G32_FLOAT,0,0,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,8,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,24,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0}};
        D3D12_GRAPHICS_PIPELINE_STATE_DESC d{};d.pRootSignature=g.root();
        d.VS={vertex_->GetBufferPointer(),vertex_->GetBufferSize()};d.PS={pixel_->GetBufferPointer(),pixel_->GetBufferSize()};
        auto& t=d.BlendState.RenderTarget[0];t.SrcBlend=D3D12_BLEND_SRC_ALPHA;t.DestBlend=D3D12_BLEND_INV_SRC_ALPHA;t.BlendOp=D3D12_BLEND_OP_ADD;
        t.SrcBlendAlpha=D3D12_BLEND_ONE;t.DestBlendAlpha=D3D12_BLEND_INV_SRC_ALPHA;t.BlendOpAlpha=D3D12_BLEND_OP_ADD;t.LogicOp=D3D12_LOGIC_OP_NOOP;
        t.RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;
        d.SampleMask=~0u;d.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;d.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;d.RasterizerState.DepthClipEnable=TRUE;
        d.InputLayout={elements,3};d.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        d.NumRenderTargets=1;d.RTVFormats[0]=DXGI_FORMAT_R8G8B8A8_UNORM;d.SampleDesc.Count=1;
        // Built when the display opens (launch, or a live API switch in the menus): warm-ups, not late.
        const bool warming=g.warming();g.set_warming(true);
        t.BlendEnable=FALSE;opaque_=g.pipeline("display/opaque",d);
        t.BlendEnable=TRUE;blend_=g.pipeline("display/blend",d);
        g.set_warming(warming);
        return true;
    }catch(const std::exception& e){OR2_PORT_FAULT();error=e.what();return false;}
}
void D3D12Display::set_state(bool opaque){
    auto& g=Graphics::get();
    if(state_generation_==g.generation()&&state_opaque_==opaque)return;
    auto* l=g.list();
    if(state_generation_!=g.generation()){
        const auto rtv=g.output_rtv();l->OMSetRenderTargets(1,&rtv,FALSE,nullptr);
        l->RSSetViewports(1,&viewport_);
        const D3D12_RECT all{0,0,LONG(g.output_width()),LONG(g.output_height())};l->RSSetScissorRects(1,&all);
        l->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        for(unsigned p=VsC0;p<=PsC3;++p)l->SetGraphicsRootConstantBufferView(p,g.zero_constants());
        l->SetGraphicsRootDescriptorTable(RootSamplers,g.sampler_linear());
    }
    l->SetPipelineState(opaque?opaque_:blend_);
    state_generation_=g.generation();state_opaque_=opaque;
}
void D3D12Display::clear(){
    auto& g=Graphics::get();g.follow_window();g.begin_output();
    const float black[4]{0,0,0,1};g.list()->ClearRenderTargetView(g.output_rtv(),black,0,nullptr);
    // The composed frame keeps its aspect: black bars on a window of another shape.
    float vw=float(g.output_width()),vh=float(g.output_height());
    if(width_&&height_){const float a=float(width_)/float(height_);if(vw>vh*a)vw=vh*a;else vh=vw/a;}
    viewport_={(float(g.output_width())-vw)*0.5f,(float(g.output_height())-vh)*0.5f,vw,vh,0,1};
    state_generation_=~0u;set_state(false);
}
D3D12Display::Image* D3D12Display::upload(const void* key,const std::uint8_t* pixels,unsigned w,unsigned h,bool update){
    if(!pixels||!w||!h)throw std::runtime_error("invalid display texture");
    auto& g=Graphics::get();auto& i=images_[key];
    if(!i||i->width!=w||i->height!=h){
        D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;d.Width=w;d.Height=h;d.DepthOrArraySize=1;d.MipLevels=1;
        d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;d.SampleDesc.Count=1;
        i=g.texture(d,D3D12_RESOURCE_STATE_COPY_DEST);update=true;
    }
    if(update)g.upload_texture(*i,0,pixels,std::size_t(w)*4,w,h);
    return i.get();
}
D3D12Display::Image* D3D12Display::texels(const void* key,platform::MeshPreviewTextureFormat f,unsigned w,unsigned h,const std::vector<std::uint8_t>& bytes){
    if(auto it=images_.find(key);it!=images_.end())return it->second.get();
    platform::PcDdsTexture t{};t.width=w;t.height=h;t.levels=1;
    t.format=f==platform::MeshPreviewTextureFormat::bc1?platform::PcDdsTexture::Format::bc1:
        f==platform::MeshPreviewTextureFormat::bc2?platform::PcDdsTexture::Format::bc2:
        f==platform::MeshPreviewTextureFormat::bc3?platform::PcDdsTexture::Format::bc3:platform::PcDdsTexture::Format::rgba8;
    t.faces.resize(1);t.faces[0].push_back({w,h,bytes});const auto rgba=platform::pc_dds_rgba(t,0,0);
    if(rgba.size()!=std::size_t(w)*h*4)throw std::runtime_error("display DDS size mismatch");return upload(key,rgba.data(),w,h,false);
}
void D3D12Display::quad(const std::array<platform::MeshPreviewVertex,4>& q,Image* image,unsigned,unsigned){
    auto& g=Graphics::get();
    const auto srv=image->srv_handle();const auto table=g.views(&srv,1);   // first: it may submit the open list
    g.transition(*image,~0u,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    set_state(state_opaque_);
    QuadVertex vertices[6];const unsigned order[]{0,1,2,2,3,0};
    for(unsigned k=0;k<6;++k){const auto& v=q[order[k]];vertices[k]={{v.position[0],v.position[1]},{v.color[0],v.color[1],v.color[2],v.color[3]},{v.uv[0],v.uv[1]}};}
    auto u=g.upload(sizeof vertices,16);std::memcpy(u.cpu,vertices,sizeof vertices);
    const D3D12_VERTEX_BUFFER_VIEW vb{u.gpu,UINT(sizeof vertices),UINT(sizeof(QuadVertex))};
    auto* l=g.list();l->IASetVertexBuffers(0,1,&vb);l->SetGraphicsRootDescriptorTable(RootViews,table);l->DrawInstanced(6,1,0,0);
}
void D3D12Display::rectangle(Image* texture,int x,int y,int w,int h){
    std::array<platform::MeshPreviewVertex,4> q{};
    const float px[]{float(x),float(x+w),float(x+w),float(x)},py[]{float(y),float(y),float(y+h),float(y+h)};
    for(unsigned k=0;k<4;++k){q[k].position={2*px[k]/width_-1,1-2*py[k]/height_,0};q[k].color={1,1,1,1};q[k].uv={k==1||k==2?1.f:0.f,k>=2?1.f:0.f};}
    quad(q,texture,unsigned(w),unsigned(h));
}
void D3D12Display::rgba(const void* key,const std::uint8_t* bytes,unsigned w,unsigned h,int x,int y,int ow,int oh){rectangle(upload(key,bytes,w,h,true),x,y,ow,oh);}
void D3D12Display::pc_frame(Image* texture,int x,int y,int w,int h){
    // The PC device drew into its own target: draw it opaque, then back to blending.
    set_state(true);rectangle(texture,x,y,w,h);set_state(false);
}
bool D3D12Display::present(std::string& error){
    try{return present_paced(error);}catch(const std::exception& e){OR2_PORT_FAULT();error=e.what();return false;}
}
}
