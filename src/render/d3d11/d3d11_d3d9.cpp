#include "platform/diagnostic_wireframe.hpp"
#include "platform/gameplay_diagnostics.hpp"
#include "d3d11_d3d9.hpp"
#include "platform/glow_capture.hpp"
#include "system/port_fault.hpp"
#include "d3d11_display.hpp"
#include "pc_hlsl_shaders.hpp"
#include "fxaa_hlsl.hpp"
#include "surface_hlsl.hpp"
#include "platform/pc_surface_batch_family.hpp"
#include "platform/pc_surface_batch_indices.hpp"
#include "platform/pc_dds_alpha_provenance.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "platform/performance_trials.hpp"
#include "render/hlsl_cache.hpp"
#include "render/hlsl_alpha.hpp"
#include "system/dev_hooks.hpp"
#include "enhancements/tweaks.hpp"
#include <cmath>
#include <d3dcompiler.h>
#include <algorithm>
#include <cfloat>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <thread>
namespace outrun::render {
using namespace platform::d3d9;
namespace {
constexpr unsigned KTexture=5,KSurface=6;
void check(HRESULT hr,const char* what){if(FAILED(hr))throw std::runtime_error(std::string(what)+" failed (HRESULT "+std::to_string(unsigned(hr))+")");}
ComPtr<ID3DBlob> compile(const std::string& source,const char* entry,const char* target){
    return hlsl_cache::compile(source,"pc_shader",entry,target,D3DCOMPILE_OPTIMIZATION_LEVEL3);   // compiled once, kept on disk
}
// Specialise the recovered instruction sequence (the P words): the uber shader
// with every program compiles for minutes, one program in milliseconds.
std::string vertex_source(const platform::PcShaderProgram& program){
    std::string source=hlsl::vs_native;
    const std::string declaration="float4 C[256];float4 P[4];";
    const auto at=source.find(declaration);if(at==std::string::npos)throw std::runtime_error("VS constant layout mismatch");
    source.replace(at,declaration.size(),"float4 C[256];float4 unused_P[4];");
    std::string fixed="static const float4 P[4]={";
    for(unsigned row=0;row<4;++row){if(row)fixed+=",";fixed+="float4(";
        for(unsigned col=0;col<4;++col){if(col)fixed+=",";const auto k=row*4+col;fixed+=k<program.blobs.size()?std::to_string(program.blobs[k]):"-1";}fixed+=")";}
    fixed+="};\n";
    source.insert(source.find("cbuffer VsConstants"),fixed);
    return source;
}
// The recovered pixel instruction sequence fixed in the shader, leaving material,
// constants and textures dynamic (as the PS5 GL device does).
std::string pixel_source(unsigned kind,const platform::PcShaderProgram& program,bool sample,unsigned alpha=AlphaGeneric){
    if(program.blobs.size()>16)throw std::runtime_error("PS program exceeds 16 blobs");
    std::string source=kind==1?(sample?hlsl::ps11_ss:hlsl::ps11):(sample?hlsl::ps14_ss:hlsl::ps14);
    const std::string declaration="int4 program[4];int4 info;";
    const auto at=source.find(declaration);if(at==std::string::npos)throw std::runtime_error("PS constant layout mismatch");
    source.replace(at,declaration.size(),"int4 unused_program[4];int4 unused_info;");
    const auto insert=source.find('\n',source.find("cbuffer PsProgram"))+1;
    std::string fixed="static const int4 program[4]={";
    for(unsigned row=0;row<4;++row){if(row)fixed+=",";fixed+="int4(";
        for(unsigned col=0;col<4;++col){if(col)fixed+=",";const auto k=row*4+col;fixed+=k<program.blobs.size()?std::to_string(program.blobs[k]):"-1";}fixed+=")";}
    fixed+="};static const int4 info=int4("+std::to_string(program.blobs.size())+",0,0,0);\n";
    source.insert(insert,fixed);
    return state_variant_source(std::move(source),alpha);   // render/hlsl_alpha.hpp
}
// The pixel variant of a draw state (render/hlsl_alpha.hpp): the alpha test, fog mode and cube
// stages; OR2_HLSL_STATE_VARIANTS=0 keeps the alpha test only (an A/B).
unsigned pixel_variant(unsigned alpha,unsigned fog,unsigned cubes){
    static const bool state=[]{const char* v=std::getenv("OR2_HLSL_STATE_VARIANTS");return !v||*v!='0';}();
    return state?state_variant_key(alpha,fog,cubes):alpha;
}
// D3D9 and D3D11 share the numbering of comparison functions, stencil
// operations, blend factors 1..11, blend operations and address modes.
D3D11_COMPARISON_FUNC comparison(unsigned f){return D3D11_COMPARISON_FUNC(std::clamp(f,1u,8u));}
D3D11_STENCIL_OP stencil_op(unsigned v){return D3D11_STENCIL_OP(v>=1&&v<=8?v:1u);}
// D3DBLEND 1..11 and BLENDFACTOR / INVBLENDFACTOR (14 / 15, the glare blur) have the
// same values in D3D11; the colour is D3DRS_BLENDFACTOR (193), set with the blend state.
D3D11_BLEND blend_factor(unsigned v){return v==0?D3D11_BLEND_ONE:v==14u||v==15u?D3D11_BLEND(v):D3D11_BLEND(std::min(v,11u));}
// StretchRect: the source over the whole target (full-screen triangle, no vertex buffer).
constexpr const char* BlitShader=R"(
Texture2D image:register(t0);SamplerState smp:register(s0);
void vs_main(uint id:SV_VertexID,out float4 p:SV_Position,out float2 uv:TEXCOORD0){uv=float2(float((id<<1)&2),float(id&2));p=float4(uv*float2(2.0,-2.0)+float2(-1.0,1.0),0.0,1.0);}
float4 ps_main(float4 p:SV_Position,float2 uv:TEXCOORD0):SV_Target{return image.SampleLevel(smp,uv,0);}
)";
// The alpha channel only takes alpha factors; colour factors read the alpha.
D3D11_BLEND alpha_factor(unsigned v){
    switch(blend_factor(v)){case D3D11_BLEND_SRC_COLOR:return D3D11_BLEND_SRC_ALPHA;case D3D11_BLEND_INV_SRC_COLOR:return D3D11_BLEND_INV_SRC_ALPHA;
    case D3D11_BLEND_DEST_COLOR:return D3D11_BLEND_DEST_ALPHA;case D3D11_BLEND_INV_DEST_COLOR:return D3D11_BLEND_INV_DEST_ALPHA;default:return blend_factor(v);}
}
D3D11_BLEND_OP blend_op(unsigned v){return D3D11_BLEND_OP(v>=1&&v<=5?v:1u);}
D3D11_TEXTURE_ADDRESS_MODE address(unsigned v){return D3D11_TEXTURE_ADDRESS_MODE(v>=1&&v<=5?v:1u);}
void colour(std::uint32_t c,float* out){out[0]=float((c>>16)&255)/255;out[1]=float((c>>8)&255)/255;out[2]=float(c&255)/255;out[3]=float(c>>24)/255;}
}
D3D11D3D9Device::D3D11D3D9Device(ID3D11Device* device,ID3D11DeviceContext* context,unsigned w,unsigned h)
    :PcSoftD3D9Device(w,h,RasterStorage::Gpu),device_(device),context_(context){
    if constexpr(platform::gameplay_diag::Built){
        const auto* capture=std::getenv("OR2_SURFACE_STATE_TRACE");
        diagnostic_alpha_capture_=capture&&std::strcmp(capture,"all")==0;
    }
    const auto vs=compile(hlsl::ffp,"vs_main","vs_4_1");
    check(device_->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&vertex_),"CreateVertexShader");
    const auto ps=compile(hlsl::ffp,"ps_main","ps_4_1");
    check(device_->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,&ffp_),"CreatePixelShader");
    try{const auto ss=compile(hlsl::ffp_ss,"ps_main","ps_4_1");   // transparency_supersampling
        ss_ready_=SUCCEEDED(device_->CreatePixelShader(ss->GetBufferPointer(),ss->GetBufferSize(),nullptr,&ffp_ss_));}
    catch(const std::exception& e){OR2_PORT_FAULT();std::fprintf(stderr,"[transparency] per-sample shaders unavailable (%s): transparency_supersampling off\n",e.what());}
    D3D11_INPUT_ELEMENT_DESC elements[12]{};
    const char* names[3]{"POSITION","COLOR","TEXCOORD"};
    for(unsigned a=0;a<12;++a){auto& e=elements[a];e.SemanticName=a==0?names[0]:a<3?names[1]:names[2];
        e.SemanticIndex=a==0?0:a<3?a-1:a-3;e.Format=a==11?DXGI_FORMAT_R32_FLOAT:DXGI_FORMAT_R32G32B32A32_FLOAT;
        e.AlignedByteOffset=UINT(a*4*sizeof(float));e.InputSlotClass=D3D11_INPUT_PER_VERTEX_DATA;}
    static_assert(offsetof(Vertex,fog)==11*4*sizeof(float),"vertex layout");
    check(device_->CreateInputLayout(elements,12,vs->GetBufferPointer(),vs->GetBufferSize(),&layout_),"CreateInputLayout");
    const UINT sizes[3]{8*16,512,48};
    for(unsigned k=0;k<3;++k){D3D11_BUFFER_DESC d{};d.ByteWidth=sizes[k];d.Usage=D3D11_USAGE_DYNAMIC;d.BindFlags=D3D11_BIND_CONSTANT_BUFFER;d.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        check(device_->CreateBuffer(&d,nullptr,&ubo_[k]),"CreateBuffer(constants)");}
    allocate_back(w,h);
    {   const auto fvs=compile(hlsl::fxaa,"vs_main","vs_4_1"),fps=compile(hlsl::fxaa,"ps_main","ps_4_1");
        check(device_->CreateVertexShader(fvs->GetBufferPointer(),fvs->GetBufferSize(),nullptr,&fxaa_vertex_),"CreateVertexShader(FXAA)");
        check(device_->CreatePixelShader(fps->GetBufferPointer(),fps->GetBufferSize(),nullptr,&fxaa_pixel_),"CreatePixelShader(FXAA)");
        const auto early=compile(std::string("#define OR2_FXAA_EARLY_EXIT 1\n")+hlsl::fxaa,"ps_main","ps_4_1");
        check(device_->CreatePixelShader(early->GetBufferPointer(),early->GetBufferSize(),nullptr,&fxaa_pixel_early_),"CreatePixelShader(FXAA early)");
        D3D11_SAMPLER_DESC sd{};sd.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;sd.MaxLOD=D3D11_FLOAT32_MAX;
        check(device_->CreateSamplerState(&sd,&fxaa_sampler_),"CreateSamplerState(FXAA)");
        D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
        check(device_->CreateRasterizerState(&rd,&fxaa_rasterizer_),"CreateRasterizerState(FXAA)");
        D3D11_DEPTH_STENCIL_DESC dd{};check(device_->CreateDepthStencilState(&dd,&fxaa_depth_),"CreateDepthStencilState(FXAA)");
        D3D11_BLEND_DESC bd{};bd.RenderTarget[0].RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;check(device_->CreateBlendState(&bd,&fxaa_blend_),"CreateBlendState(FXAA)");
        const std::string blit=BlitShader;const auto bvs=compile(blit,"vs_main","vs_4_1"),bps=compile(blit,"ps_main","ps_4_1");
        check(device_->CreateVertexShader(bvs->GetBufferPointer(),bvs->GetBufferSize(),nullptr,&blit_vertex_),"CreateVertexShader(blit)");
        check(device_->CreatePixelShader(bps->GetBufferPointer(),bps->GetBufferSize(),nullptr,&blit_pixel_),"CreatePixelShader(blit)");
        sd.Filter=D3D11_FILTER_MIN_MAG_MIP_POINT;check(device_->CreateSamplerState(&sd,&blit_point_),"CreateSamplerState(blit)");
    }
    D3D11_TEXTURE2D_DESC t{};t.MipLevels=1;t.ArraySize=1;t.SampleDesc.Count=1;t.Usage=D3D11_USAGE_DEFAULT;
    const std::uint32_t black[6]{};D3D11_SUBRESOURCE_DATA init[6];for(auto& i:init){i.pSysMem=black;i.SysMemPitch=4;i.SysMemSlicePitch=4;}
    t.Width=t.Height=1;t.Format=DXGI_FORMAT_R8G8B8A8_UNORM;t.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    check(device_->CreateTexture2D(&t,init,&dummy2d_),"CreateTexture2D(dummy)");
    check(device_->CreateShaderResourceView(dummy2d_.Get(),nullptr,&dummy2d_srv_),"CreateShaderResourceView(dummy)");
    t.ArraySize=6;t.MiscFlags=D3D11_RESOURCE_MISC_TEXTURECUBE;
    check(device_->CreateTexture2D(&t,init,&dummycube_),"CreateTexture2D(dummy cube)");
    check(device_->CreateShaderResourceView(dummycube_.Get(),nullptr,&dummycube_srv_),"CreateShaderResourceView(dummy cube)");
    for(auto& f:frame_queries_){
        D3D11_QUERY_DESC q{};q.Query=D3D11_QUERY_OCCLUSION;check(device_->CreateQuery(&q,&f.occlusion),"CreateQuery(occlusion)");
        q.Query=D3D11_QUERY_TIMESTAMP_DISJOINT;check(device_->CreateQuery(&q,&f.disjoint),"CreateQuery(disjoint)");
        q.Query=D3D11_QUERY_TIMESTAMP;check(device_->CreateQuery(&q,&f.begin),"CreateQuery(timestamp)");check(device_->CreateQuery(&q,&f.end),"CreateQuery(timestamp)");
    }
    // GPU vertex path: C[256] + the P words (specialised away, kept for the layout), clip fix, input fix,
    // and the (0,0,0,1) a D3D9 vertex program reads from an input no stream feeds.
    const UINT vs_sizes[3]{260*16,16,16};ComPtr<ID3D11Buffer>* vs_buffers[3]{&vs_constants_,&vs_fix_,&vs_input_fix_};
    for(unsigned k=0;k<3;++k){D3D11_BUFFER_DESC d{};d.ByteWidth=vs_sizes[k];d.Usage=D3D11_USAGE_DYNAMIC;d.BindFlags=D3D11_BIND_CONSTANT_BUFFER;d.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        check(device_->CreateBuffer(&d,nullptr,vs_buffers[k]->GetAddressOf()),"CreateBuffer(vertex constants)");}
    {const float unit[4]{0,0,0,1};D3D11_BUFFER_DESC d{};d.ByteWidth=16;d.Usage=D3D11_USAGE_IMMUTABLE;d.BindFlags=D3D11_BIND_VERTEX_BUFFER;
        const D3D11_SUBRESOURCE_DATA init{unit,0,0};check(device_->CreateBuffer(&d,&init,&default_input_),"CreateBuffer(default input)");}
}
double D3D11D3D9Device::occlusion_sample_density(){
    if(count_only||colour_target_!=BackBuffer)return 1.0;
    return double(back_w_)*back_h_*(msaa_live_?msaa_:1u)/(double(back_width_)*back_height_);
}
void D3D11D3D9Device::query_issue(std::uint32_t handle,std::uint32_t flags){
    PcSoftD3D9Device::query_issue(handle,flags);   // the handle's bookkeeping
    if(count_only)return;
    auto& q=game_queries_[handle];
    if(!q.query){const D3D11_QUERY_DESC desc{D3D11_QUERY_OCCLUSION,0};if(FAILED(device_->CreateQuery(&desc,&q.query)))return;}
    if(flags&2u){if(q.active)context_->End(q.query.Get());context_->Begin(q.query.Get());q.active=true;}   // D3DISSUE_BEGIN
    if((flags&1u)&&q.active){context_->End(q.query.Get());q.active=false;}                               // D3DISSUE_END
}
std::uint32_t D3D11D3D9Device::query_get_data(std::uint32_t handle,std::uint32_t& samples){
    if(count_only)return PcSoftD3D9Device::query_get_data(handle,samples);
    samples=0;
    const auto it=game_queries_.find(handle);
    if(it==game_queries_.end()||!it->second.query)return PcSoftD3D9Device::query_get_data(handle,samples);   // never issued: done, 0
    if(it->second.active)return 1u;
    UINT64 passed=0;   // S_FALSE while in flight, as D3D9's GetData without D3DGETDATA_FLUSH
    // Port (development, OR2_HOST_FIXEDCLOCK lockstep runs): the answer at the first poll, so the
    // frame that sees the sun's occlusion does not depend on the GPU's timing.
    bool synchronous_reference=platform::dev_hooks().fixed_clock;
#if defined(OR2_DEV_HOST_HOOKS)
    // CPU profiles keep deterministic game ticks without charging the
    // reference capture's deliberate GPU flush/wait to sun calculation.
    static const bool async_profile=std::getenv("OR2_HOST_ASYNC_QUERIES")!=nullptr;
    if(async_profile)synchronous_reference=false;
#endif
    if(synchronous_reference){while(context_->GetData(it->second.query.Get(),&passed,sizeof passed,0)==S_FALSE){}}
    else if(context_->GetData(it->second.query.Get(),&passed,sizeof passed,D3D11_ASYNC_GETDATA_DONOTFLUSH)!=S_OK)return 1u;
    samples=std::uint32_t(std::min<UINT64>(passed,0xffffffffu));
    return 0u;
}
D3D11D3D9Device::~D3D11D3D9Device(){
    if(query_live_){auto& f=frame_queries_[frame_query_];context_->End(f.occlusion.Get());context_->End(f.disjoint.Get());}
    surface_frame_end();
    if(surface_ready_){
        // Teardown only. Unlock/Release and ordinary frames never wait here.
        context_->Flush();
        for(auto& slot:surface_frames_)if(slot.pending){BOOL done{};
            while(context_->GetData(slot.complete.Get(),&done,sizeof done,0)==S_FALSE)std::this_thread::yield();
        }
    }
}
void D3D11D3D9Device::collect_frame_query(FrameQuery& f){
    if(!f.pending)return;
    UINT64 passed=0;D3D11_QUERY_DATA_TIMESTAMP_DISJOINT disjoint{};UINT64 t0=0,t1=0;
    constexpr UINT nowait=D3D11_ASYNC_GETDATA_DONOTFLUSH;
    if(context_->GetData(f.occlusion.Get(),&passed,sizeof passed,nowait)!=S_OK||context_->GetData(f.disjoint.Get(),&disjoint,sizeof disjoint,nowait)!=S_OK||
       context_->GetData(f.begin.Get(),&t0,sizeof t0,nowait)!=S_OK||context_->GetData(f.end.Get(),&t1,sizeof t1,nowait)!=S_OK)return;   // still in flight: next time
    f.pending=false;pixels_shaded+=passed;
    if(!disjoint.Disjoint&&disjoint.Frequency&&t1>=t0)gpu_ns_=std::uint64_t(double(t1-t0)*1e9/double(disjoint.Frequency));
}
void D3D11D3D9Device::allocate_back(unsigned w,unsigned h){
    if(!w||!h||w>16384||h>16384)throw std::runtime_error("invalid GPU back buffer size");
    surface_index_cache_.clear();
    back_srv_.Reset();back_rtv_.Reset();back_dsv_.Reset();back_colour_tex_.Reset();back_depth_tex_.Reset();
    msaa_rtv_.Reset();msaa_dsv_.Reset();msaa_colour_tex_.Reset();msaa_depth_tex_.Reset();msaa_samples_=0;
    fxaa_copy_srv_.Reset();fxaa_copy_tex_.Reset();
    D3D11_TEXTURE2D_DESC t{};t.Width=w;t.Height=h;t.MipLevels=1;t.ArraySize=1;t.Format=DXGI_FORMAT_R8G8B8A8_UNORM;t.SampleDesc.Count=1;
    t.Usage=D3D11_USAGE_DEFAULT;t.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
    check(device_->CreateTexture2D(&t,nullptr,&back_colour_tex_),"CreateTexture2D(back)");
    check(device_->CreateRenderTargetView(back_colour_tex_.Get(),nullptr,&back_rtv_),"CreateRenderTargetView(back)");
    check(device_->CreateShaderResourceView(back_colour_tex_.Get(),nullptr,&back_srv_),"CreateShaderResourceView(back)");
    t.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;t.BindFlags=D3D11_BIND_DEPTH_STENCIL;
    check(device_->CreateTexture2D(&t,nullptr,&back_depth_tex_),"CreateTexture2D(depth)");
    check(device_->CreateDepthStencilView(back_depth_tex_.Get(),nullptr,&back_dsv_),"CreateDepthStencilView(back)");
    back_w_=w;back_h_=h;
}
void D3D11D3D9Device::resize_back_buffer(unsigned w,unsigned h){if(w!=back_w_||h!=back_h_)allocate_back(w,h);}
void D3D11D3D9Device::ensure_msaa(){
    if(msaa_samples_==msaa_&&msaa_rtv_)return;
    UINT quality=0;check(device_->CheckMultisampleQualityLevels(DXGI_FORMAT_R8G8B8A8_UNORM,msaa_,&quality),"CheckMultisampleQualityLevels");
    if(!quality)throw std::runtime_error("GPU lacks this MSAA sample count");
    msaa_rtv_.Reset();msaa_dsv_.Reset();msaa_colour_tex_.Reset();msaa_depth_tex_.Reset();
    D3D11_TEXTURE2D_DESC t{};t.Width=back_w_;t.Height=back_h_;t.MipLevels=1;t.ArraySize=1;t.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    t.SampleDesc.Count=msaa_;t.Usage=D3D11_USAGE_DEFAULT;t.BindFlags=D3D11_BIND_RENDER_TARGET;
    check(device_->CreateTexture2D(&t,nullptr,&msaa_colour_tex_),"CreateTexture2D(MSAA)");
    check(device_->CreateRenderTargetView(msaa_colour_tex_.Get(),nullptr,&msaa_rtv_),"CreateRenderTargetView(MSAA)");
    t.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;t.BindFlags=D3D11_BIND_DEPTH_STENCIL;
    check(device_->CreateTexture2D(&t,nullptr,&msaa_depth_tex_),"CreateTexture2D(MSAA depth)");
    check(device_->CreateDepthStencilView(msaa_depth_tex_.Get(),nullptr,&msaa_dsv_),"CreateDepthStencilView(MSAA)");
    msaa_samples_=msaa_;
}
float D3D11D3D9Device::diagnostic_side()const{
    if(!back_h_)return 0.f;
    const float side=(float(back_w_)*float(back_height_)/float(back_h_)-float(back_width_))*.5f;return side>0.f?side:0.f;
}
float D3D11D3D9Device::ui_side()const{
    if(enhancements::ui_layer_full_frame())return diagnostic_side();
    if(!ui_full_||!ui_draw()||soft_viewport_.x!=0||soft_viewport_.w!=float(back_width_)||!back_h_)return 0;
    const float s=(float(back_w_)*float(back_height_)/float(back_h_)-float(back_width_))*0.5f;
    return s>0?s:0;
}
void D3D11D3D9Device::finish_scene(){
    invalidate_bound();
    if(colour_target_==BackBuffer)layer_2d_=true;   // the 2D layer (42D710): the 4:3 / full-width UI placement from here
    if(scene_finished_||count_only||colour_target_!=BackBuffer)return;
    if(platform::gameplay_diag::disabled(platform::gameplay_diag::Feature::Composite)||platform::gameplay_diag::disabled(platform::gameplay_diag::Feature::Render)){
        scene_finished_=true;msaa_live_=false;const float black[4]{};context_->ClearRenderTargetView(back_rtv_.Get(),black);
        context_->ClearDepthStencilView(back_dsv_.Get(),D3D11_CLEAR_DEPTH|D3D11_CLEAR_STENCIL,1.f,0);return;
    }

    if(msaa_live_){   // resolve into the back buffer, whose depth/stencil is cleared for the 2D layer
        msaa_live_=false;scene_finished_=true;
        context_->ResolveSubresource(back_colour_tex_.Get(),0,msaa_colour_tex_.Get(),0,DXGI_FORMAT_R8G8B8A8_UNORM);
        context_->ClearDepthStencilView(back_dsv_.Get(),D3D11_CLEAR_DEPTH|D3D11_CLEAR_STENCIL,1.f,0);
        ++msaa_resolves;return;
    }
    if(!fxaa_)return;
    scene_finished_=true;
    if(!fxaa_copy_tex_){
        D3D11_TEXTURE2D_DESC t{};back_colour_tex_->GetDesc(&t);t.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        check(device_->CreateTexture2D(&t,nullptr,&fxaa_copy_tex_),"CreateTexture2D(FXAA)");
        check(device_->CreateShaderResourceView(fxaa_copy_tex_.Get(),nullptr,&fxaa_copy_srv_),"CreateShaderResourceView(FXAA)");
    }
    ID3D11ShaderResourceView* none[12]{};context_->PSSetShaderResources(0,12,none);
    context_->CopyResource(fxaa_copy_tex_.Get(),back_colour_tex_.Get());
    ID3D11RenderTargetView* rtv=back_rtv_.Get();context_->OMSetRenderTargets(1,&rtv,nullptr);
    const D3D11_VIEWPORT vp{0,0,float(back_w_),float(back_h_),0,1};context_->RSSetViewports(1,&vp);
    context_->RSSetState(fxaa_rasterizer_.Get());context_->OMSetDepthStencilState(fxaa_depth_.Get(),0);context_->OMSetBlendState(fxaa_blend_.Get(),nullptr,0xffffffffu);
    context_->IASetInputLayout(nullptr);context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context_->VSSetShader(fxaa_vertex_.Get(),nullptr,0);context_->PSSetShader(platform::g_fxaa_early_exit?fxaa_pixel_early_.Get():fxaa_pixel_.Get(),nullptr,0);
    ID3D11ShaderResourceView* srv=fxaa_copy_srv_.Get();context_->PSSetShaderResources(0,1,&srv);
    ID3D11SamplerState* sampler=fxaa_sampler_.Get();context_->PSSetSamplers(0,1,&sampler);
    context_->Draw(3,0);
    ++fxaa_passes;
}
void D3D11D3D9Device::stretch_rect(std::uint32_t src,const std::int32_t* src_rect,std::uint32_t dst,const std::int32_t* dst_rect,std::uint32_t filter){
    if(count_only||src==dst)return;
    if(src_rect||dst_rect){errors.push_back("StretchRect: rectangles are not supported");return;}
    ID3D11ShaderResourceView* in=nullptr;
    if(src==BackBuffer){
        // A multisampled scene is resolved first (finish_scene resolves it again at the end).
        if(msaa_live_)context_->ResolveSubresource(back_colour_tex_.Get(),0,msaa_colour_tex_.Get(),0,DXGI_FORMAT_R8G8B8A8_UNORM);
        in=back_srv_.Get();
    }else{
        auto* s=object(src);auto* t=s&&s->kind==KSurface&&s->parent?texture(s->parent):nullptr;
        if(!t||t->cube||s->level||s->face){errors.push_back("StretchRect: unsupported source surface");return;}
        in=t->srv.Get();
    }
    unsigned w=back_w_,h=back_h_;
    if(dst!=BackBuffer){auto* s=object(dst);if(!s||s->kind!=KSurface||!s->parent){errors.push_back("StretchRect: not a colour surface");return;}w=s->width;h=s->height;}
    const auto target=colour_target_;const bool msaa=msaa_live_;
    colour_target_=dst;msaa_live_=false;ID3D11RenderTargetView* rtv=nullptr;
    try{rtv=colour_view();}catch(...){colour_target_=target;msaa_live_=msaa;throw;}
    colour_target_=target;msaa_live_=msaa;
    ID3D11ShaderResourceView* none[12]{};context_->PSSetShaderResources(0,12,none);
    context_->OMSetRenderTargets(1,&rtv,nullptr);
    const bool arcade=filter==platform::ArcadeGlowFilter;
    D3D11_VIEWPORT vp{0,0,float(w),float(h),0,1};
    if(arcade){
        const auto uv=platform::ArcadeGlowReduce;
        vp.Width/=uv.width;vp.Height/=uv.height;
        vp.TopLeftX=-uv.x*vp.Width;vp.TopLeftY=-uv.y*vp.Height;
    }
    context_->RSSetViewports(1,&vp);
    context_->RSSetState(fxaa_rasterizer_.Get());context_->OMSetDepthStencilState(fxaa_depth_.Get(),0);context_->OMSetBlendState(fxaa_blend_.Get(),nullptr,0xffffffffu);
    context_->IASetInputLayout(nullptr);context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context_->VSSetShader(blit_vertex_.Get(),nullptr,0);context_->PSSetShader(blit_pixel_.Get(),nullptr,0);
    context_->PSSetShaderResources(0,1,&in);
    ID3D11SamplerState* smp=filter==2u||arcade?fxaa_sampler_.Get():blit_point_.Get();context_->PSSetSamplers(0,1,&smp);
    context_->Draw(3,0);
    context_->PSSetShaderResources(0,12,none);
    invalidate_bound();
}
void D3D11D3D9Device::begin_frame(){
    invalidate_bound();   // the display composed the last frame on the same context
    if(surface_ready_)surface_frame_begin();
    scene_finished_=false;layer_2d_=false;msaa_live_=msaa_>1&&!count_only;
    if(msaa_live_)ensure_msaa();
    if(!count_only){
        // The oldest slot is reused: read it if the GPU is done (it almost always is), else drop it.
        auto& f=frame_queries_[frame_query_];collect_frame_query(f);f.pending=false;
        query_=f.occlusion.Get();context_->Begin(f.disjoint.Get());context_->End(f.begin.Get());context_->Begin(query_);query_live_=true;
    }
}
void D3D11D3D9Device::end_frame(){
    surface_frame_end();
    if(msaa_live_){const auto target=colour_target_;colour_target_=BackBuffer;finish_scene();colour_target_=target;}   // no 2D layer this frame
    if(!query_live_)return;
    auto& f=frame_queries_[frame_query_];context_->End(f.occlusion.Get());context_->End(f.end.Get());context_->End(f.disjoint.Get());
    query_live_=false;f.pending=true;frame_query_=(frame_query_+1u)%FrameQueries;
    // No CPU wait for the GPU here: the slots of earlier frames are read when available.
    for(auto& older:frame_queries_)collect_frame_query(older);
    const UINT64 passed=0;
    // Development: OR2_D3D11_DRAW_STATS=1 logs the draws of every 60th frame.
    static const bool stats=d3d11_env("DRAW_STATS")!=nullptr;static unsigned frame=0;
    if(stats&&(frame++%60u)==0u)std::fprintf(stdout,"D3D11 frame %u: draws=%u vertices=%u pixels=%llu viewport=%.0fx%.0f\n",
        frame,frame_draws_,frame_vertices_,(unsigned long long)passed,soft_viewport_.w,soft_viewport_.h);
    if(stats&&surface_ready_&&frame%60u==1u)std::printf("[surface batch DX] cumulative batches=%llu originals=%llu rejections=%llu native=%u\n",
        (unsigned long long)surface_batch_draws,(unsigned long long)surface_batch_originals,(unsigned long long)surface_batch_rejections,
        unsigned(platform::g_surface_batches_native.load(std::memory_order_relaxed)));
    frame_draws_=frame_vertices_=0;
}
namespace {
bool rgba_textures(){static const bool on=d3d11_env("RGBA_TEXTURES")!=nullptr;return on;}
DXGI_FORMAT block_format(platform::PcDdsTexture::Format f){
    using F=platform::PcDdsTexture::Format;
    return f==F::bc1?DXGI_FORMAT_BC1_UNORM:f==F::bc2?DXGI_FORMAT_BC2_UNORM:f==F::bc3?DXGI_FORMAT_BC3_UNORM:DXGI_FORMAT_UNKNOWN;
}
}
// Port: file textures in BC1..BC3 go to the GPU as their blocks, as on the PC's D3D9 device: no RGBA8
// copy decoded on the CPU and four (BC2 / 3) or eight (BC1) times less memory (the Vulkan device's
// keep_compressed). D3D11 needs the top level in whole blocks. CPU paths that read the texels make
// the copy then (ensure_rgba). OR2_D3D11_RGBA_TEXTURES=1: the RGBA8 copies as before (A/B).
bool D3D11D3D9Device::keep_compressed(const platform::PcDdsTexture& t)const{
    if(rgba_textures()||count_only||hash_draws||block_format(t.format)==DXGI_FORMAT_UNKNOWN)return false;
    return t.width&&t.height&&t.width%4u==0u&&t.height%4u==0u;
}
bool D3D11D3D9Device::make_texture_resident(std::uint32_t handle){
    const auto* o=object(handle);
    if(!o||o->kind!=KTexture||count_only||o->texture.faces.empty()||o->texture.faces[0].empty()||o->texture.faces[0][0].data.empty())return false;
    return texture(handle)!=nullptr;
}
std::uint32_t D3D11D3D9Device::create_texture_from_file(const platform::PcTextureFileRequest& request){
    const auto handle=PcSoftD3D9Device::create_texture_from_file(request);
    if(diagnostic_alpha_capture_&&handle)diagnostic_alpha_[handle]={object(handle)};
    return handle;
}
platform::DiagnosticTextureAlpha D3D11D3D9Device::diagnostic_texture_alpha(std::uint32_t handle){
    if(!diagnostic_alpha_capture_)return {};
    // Before the first draw/clear, a newly selected target may not have an RTV
    // history yet. Sampling a current target is never certified as immutable.
    for(const auto target:{colour_target_,depth_target_}){
        const auto* surface=object(target);
        if(target==handle||(surface&&surface->parent==handle))return {};
    }
    const auto record=diagnostic_alpha_.find(handle);
    if(record==diagnostic_alpha_.end()||record->second.tainted)return {};
    const auto* source=object(handle);const auto resident=textures_.find(handle);
    if(!source||source!=record->second.owner||source->kind!=KTexture||resident==textures_.end()||
       source->texture.faces.empty()||source->texture.faces[0].empty()||source->texture.faces[0][0].data.empty()||
       resident->second.cube!=source->texture.cube||resident->second.levels!=source->texture.levels||written_textures_.count(handle))return {};
    // An RTV outlives its temporary D3D9 surface wrapper. A BC->RGBA conversion
    // erases RTVs but first permanently records written_textures_. Together
    // they cover clears, draws and StretchRect destinations without GPU reads.
    const auto view=colour_views_.lower_bound(std::uint64_t(handle)<<32);
    if(view!=colour_views_.end()&&std::uint32_t(view->first>>32)==handle)return {};
    D3D11_TEXTURE2D_DESC description{};resident->second.texture->GetDesc(&description);
    if(description.Width!=source->texture.width||description.Height!=source->texture.height||
       description.MipLevels!=source->texture.levels||description.ArraySize!=(source->texture.cube?6u:1u))return {};
    auto& proof=record->second;
    if(!proof.computed){proof.result=platform::pc_dds_alpha_provenance(source->texture,handle);proof.computed=true;}
    return proof.result;
}
D3D11D3D9Device::Texture* D3D11D3D9Device::texture(std::uint32_t handle){
    auto* o=object(handle);if(!o||o->kind!=KTexture)return nullptr;
    if(auto it=textures_.find(handle);it!=textures_.end())return &it->second;
    if(o->rgba.empty()&&!keep_compressed(o->texture))ensure_rgba(o);
    Texture t{};t.cube=o->texture.cube;t.levels=std::max(1u,o->texture.levels);t.compressed=o->rgba.empty();
    const auto& top=o->texture.faces[0][0];
    D3D11_TEXTURE2D_DESC d{};d.Width=top.width;d.Height=top.height;d.MipLevels=t.levels;d.ArraySize=t.cube?6:1;
    d.Format=t.compressed?block_format(o->texture.format):DXGI_FORMAT_R8G8B8A8_UNORM;
    d.SampleDesc.Count=1;d.Usage=D3D11_USAGE_DEFAULT;d.MiscFlags=t.cube?D3D11_RESOURCE_MISC_TEXTURECUBE:0;
    d.BindFlags=t.compressed?D3D11_BIND_SHADER_RESOURCE:D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
    check(device_->CreateTexture2D(&d,nullptr,&t.texture),"CreateTexture2D");
    if(t.compressed){
        const unsigned block=o->texture.format==platform::PcDdsTexture::Format::bc1?8u:16u;
        for(unsigned face=0;face<o->texture.faces.size();++face)for(unsigned level=0;level<o->texture.faces[face].size()&&level<t.levels;++level){
            const auto& l=o->texture.faces[face][level];if(l.data.empty())continue;
            context_->UpdateSubresource(t.texture.Get(),D3D11CalcSubresource(level,face,t.levels),nullptr,l.data.data(),std::max(1u,(l.width+3u)/4u)*block,0);
        }
    }else for(unsigned face=0;face<o->rgba.size();++face)for(unsigned level=0;level<o->rgba[face].size()&&level<t.levels;++level){
        const auto& rgba=o->rgba[face][level];if(rgba.empty())continue;
        context_->UpdateSubresource(t.texture.Get(),D3D11CalcSubresource(level,face,t.levels),nullptr,rgba.data(),o->texture.faces[face][level].width*4,0);
    }
    check(device_->CreateShaderResourceView(t.texture.Get(),nullptr,&t.srv),"CreateShaderResourceView");
    // Port: a file texture's RGBA8 copy is not kept once on the GPU (its file levels stay; ensure_rgba
    // makes it again for a CPU path), unless a CPU path wrote it (written_textures_).
    if(!t.compressed&&!rgba_textures()&&!o->texture.faces.empty()&&!o->texture.faces[0].empty()&&!o->texture.faces[0][0].data.empty()&&!written_textures_.count(handle))
        std::vector<std::vector<std::vector<std::uint8_t>>>().swap(o->rgba);
    return &(textures_[handle]=std::move(t));
}
D3D11D3D9Device::Texture* D3D11D3D9Device::uncompressed(std::uint32_t handle){
    auto* t=texture(handle);if(!t||!t->compressed)return t;
    written_textures_.insert(handle);
    textures_.erase(handle);
    for(auto it=colour_views_.begin();it!=colour_views_.end();)it=std::uint32_t(it->first>>32)==handle?colour_views_.erase(it):std::next(it);
    bound_.textures=false;   // the bound views may name the image just released
    ensure_rgba(object(handle));
    return texture(handle);
}
ID3D11RenderTargetView* D3D11D3D9Device::colour_view(){
    if(colour_target_==BackBuffer)return msaa_live_?msaa_rtv_.Get():back_rtv_.Get();   // the multisampled scene (port enhancement)
    auto* s=object(colour_target_);if(!s||!s->parent)throw std::runtime_error("invalid GPU colour surface");
    auto* t=uncompressed(s->parent);if(!t)throw std::runtime_error("GPU surface has no parent");   // a BC image cannot be a target
    const std::uint64_t k=std::uint64_t(s->parent)<<32|std::uint64_t(s->face)<<16|s->level;
    if(auto it=colour_views_.find(k);it!=colour_views_.end())return it->second.Get();
    D3D11_RENDER_TARGET_VIEW_DESC d{};d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    if(t->cube){d.ViewDimension=D3D11_RTV_DIMENSION_TEXTURE2DARRAY;d.Texture2DArray.MipSlice=s->level;d.Texture2DArray.FirstArraySlice=s->face;d.Texture2DArray.ArraySize=1;}
    else{d.ViewDimension=D3D11_RTV_DIMENSION_TEXTURE2D;d.Texture2D.MipSlice=s->level;}
    ComPtr<ID3D11RenderTargetView> view;check(device_->CreateRenderTargetView(t->texture.Get(),&d,&view),"CreateRenderTargetView");
    return (colour_views_[k]=view).Get();
}
ID3D11DepthStencilView* D3D11D3D9Device::depth_view(std::uint32_t handle){
    if(handle==DepthBuffer)return colour_target_==BackBuffer&&msaa_live_?msaa_dsv_.Get():back_dsv_.Get();if(!handle)return nullptr;
    if(auto it=depth_views_.find(handle);it!=depth_views_.end())return it->second.Get();
    auto* o=object(handle);if(!o||o->kind!=KSurface||o->parent)throw std::runtime_error("invalid GPU depth surface");
    D3D11_TEXTURE2D_DESC d{};d.Width=o->width;d.Height=o->height;d.MipLevels=1;d.ArraySize=1;d.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;
    d.SampleDesc.Count=1;d.Usage=D3D11_USAGE_DEFAULT;d.BindFlags=D3D11_BIND_DEPTH_STENCIL;
    ComPtr<ID3D11Texture2D> tex;check(device_->CreateTexture2D(&d,nullptr,&tex),"CreateTexture2D(depth surface)");
    ComPtr<ID3D11DepthStencilView> view;check(device_->CreateDepthStencilView(tex.Get(),nullptr,&view),"CreateDepthStencilView");
    return (depth_views_[handle]=view).Get();
}
void D3D11D3D9Device::bind_target(){
    if(colour_target_==BackBuffer&&msaa_live_&&depth_target_&&depth_target_!=DepthBuffer)throw std::runtime_error("MSAA scene with a separate depth surface");
    ID3D11RenderTargetView* rtv=colour_view();ID3D11DepthStencilView* dsv=depth_view(depth_target_);
    if(bound_.targets&&bound_.rtv==rtv&&bound_.dsv==dsv)return;
    // A texture bound for sampling cannot be the target at the same time.
    ID3D11ShaderResourceView* none[12]{};context_->PSSetShaderResources(0,12,none);
    context_->OMSetRenderTargets(1,&rtv,dsv);
    bound_.rtv=rtv;bound_.dsv=dsv;bound_.targets=true;
    for(auto& v:bound_.srv)v=nullptr;bound_.textures=true;
}
// The game creates its shaders while a course loads: their HLSL starts compiling in the
// background now (render/hlsl_cache), so the first draw does not wait for D3DCompile.
// Port (R98): behind the relay, later in the frame's margin (make_shader_resident).
std::uint32_t D3D11D3D9Device::create_vertex_shader(const std::uint32_t* tokens){
    const auto h=PcSoftD3D9Device::create_vertex_shader(tokens);
    if(!shader_prefetch_later)(void)make_shader_resident(h);
    return h;
}
std::uint32_t D3D11D3D9Device::create_pixel_shader(const std::uint32_t* tokens){
    const auto h=PcSoftD3D9Device::create_pixel_shader(tokens);
    if(!shader_prefetch_later)(void)make_shader_resident(h);
    return h;
}
bool D3D11D3D9Device::make_shader_resident(std::uint32_t h){
    const auto* o=object(h);if(!o||o->program.blobs.size()>16)return false;
    if(o->kind==3){
        try{hlsl_cache::prefetch(vertex_source(o->program),"pc_shader","vs_native","vs_4_1",D3DCOMPILE_OPTIMIZATION_LEVEL3);}catch(const std::exception&){OR2_PORT_FAULT();}
        return true;
    }
    if(o->kind!=4)return false;
    const unsigned kind=o->program.version==0xffff0101u?1:2;
    try{for(const unsigned alpha:{pixel_variant(AlphaOff,0,0),pixel_variant(7u,0,0)})hlsl_cache::prefetch(pixel_source(kind,o->program,false,alpha),"pc_shader","ps_main","ps_4_1",D3DCOMPILE_OPTIMIZATION_LEVEL3);}catch(const std::exception&){OR2_PORT_FAULT();}
    return true;
}
// Port: shader catalogue (pc_soft_d3d9.hpp): a created program of the list queued at launch with
// every variant its draws may use (the transparency-supersampling pixel variant included).
void D3D11D3D9Device::catalogue_prepare_program(std::uint32_t h){
    const auto* o=object(h);if(!o||o->program.blobs.size()>16)return;
    if(o->kind==3)hlsl_cache::prefetch(vertex_source(o->program),"pc_shader","vs_native","vs_4_1",D3DCOMPILE_OPTIMIZATION_LEVEL3);
    else if(o->kind==4){const unsigned kind=o->program.version==0xffff0101u?1:2;
        for(const unsigned alpha:{pixel_variant(AlphaOff,0,0),pixel_variant(7u,0,0)})hlsl_cache::prefetch(pixel_source(kind,o->program,false,alpha),"pc_shader","ps_main","ps_4_1",D3DCOMPILE_OPTIMIZATION_LEVEL3);
        hlsl_cache::prefetch(pixel_source(kind,o->program,true),"pc_shader","ps_main","ps_4_1",D3DCOMPILE_OPTIMIZATION_LEVEL3);}
}
void D3D11D3D9Device::release(std::uint32_t handle){
    if(const auto* source=object(handle);source&&source->kind==1u&&source->refs==1u)surface_index_cache_.invalidate(handle);
    PcSoftD3D9Device::release(handle);if(object(handle))return;
    if(diagnostic_alpha_capture_)diagnostic_alpha_.erase(handle);
    textures_.erase(handle);depth_views_.erase(handle);shader_programs_ss_.erase(handle);sampled_.erase(handle);geometry_.erase(handle);written_textures_.erase(handle);
    surface_geometry_.erase(handle); // In-flight event slots retain the old GPU views.
    shader_programs_.erase(shader_programs_.lower_bound(std::uint64_t(handle)<<16),shader_programs_.lower_bound(std::uint64_t(handle+1u)<<16));
    vs_by_handle_.erase(handle);last_layout_key_.clear();last_layout_=nullptr;
    for(auto it=colour_views_.begin();it!=colour_views_.end();)it=std::uint32_t(it->first>>32)==handle?colour_views_.erase(it):std::next(it);
}
std::uint8_t* D3D11D3D9Device::lock(std::uint32_t handle,std::uint32_t offset,std::uint32_t bytes,std::uint32_t flags){
    auto* result=PcSoftD3D9Device::lock(handle,offset,bytes,flags);
    if(result)surface_index_cache_.invalidate(handle);
    return result;
}
void D3D11D3D9Device::unlock_rect(std::uint32_t handle){
    auto* s=object(handle);const auto parent=s?s->parent:0;
    // A CPU write before first residency also invalidates the original DDS.
    if(diagnostic_alpha_capture_&&parent)if(const auto it=diagnostic_alpha_.find(parent);it!=diagnostic_alpha_.end())it->second.tainted=true;
    PcSoftD3D9Device::unlock_rect(handle);
    if(!parent||!textures_.count(parent))return;
    if(textures_.at(parent).compressed){(void)uncompressed(parent);return;}   // made again from the written RGBA8 texels
    written_textures_.insert(parent);
    s=object(handle);auto* p=object(parent);auto& t=textures_.at(parent);
    context_->UpdateSubresource(t.texture.Get(),D3D11CalcSubresource(s->level,s->face,t.levels),nullptr,p->rgba[s->face][s->level].data(),s->width*4,0);
}
void D3D11D3D9Device::clear(std::uint32_t flags,std::uint32_t c,float z,std::uint32_t stencil){
    if(count_only)return;bind_target();
    if(flags&1){float rgba[4];colour(c,rgba);context_->ClearRenderTargetView(colour_view(),rgba);}
    if(auto* dsv=depth_view(depth_target_);dsv&&(flags&6))
        context_->ClearDepthStencilView(dsv,(flags&2?D3D11_CLEAR_DEPTH:0)|(flags&4?D3D11_CLEAR_STENCIL:0),z,UINT8(stencil));
}
void D3D11D3D9Device::raster(const Vertex* vertices,unsigned count){
    if(count<3)return;
    batch_rhw_=pretransformed_;
    const float side=pretransformed_?ui_side():0.f;
    auto push=[&](const Vertex& source){batch_.push_back(source);auto& v=batch_.back();   // adjusted in place: one copy
        if(pretransformed_){const float w=1.f/v.pos[3];v.pos[0]=(2*(v.pos[0]+.5f-(soft_viewport_.x-side))/(soft_viewport_.w+2*side)-1)*w;
            v.pos[1]=(1-2*(v.pos[1]+.5f-soft_viewport_.y)/soft_viewport_.h)*w;v.pos[2]=v.pos[2]*w;v.pos[3]=w;}
        else{v.pos[0]+=v.pos[3]/soft_viewport_.w;v.pos[1]-=v.pos[3]/soft_viewport_.h;}};
    for(unsigned k=1;k+1<count;++k){push(vertices[0]);push(vertices[k]);push(vertices[k+1]);++triangles_drawn;}
}
std::uint32_t D3D11D3D9Device::draw_indexed_primitive(std::uint32_t type,std::int32_t base,std::uint32_t min,std::uint32_t vertices,std::uint32_t start,std::uint32_t count){
    const outrun::platform::gameplay_diag::DrawScope diagnostic_draw(count);if(!diagnostic_draw){return 0u;}
    diagnostic_draw_bindings();
    std::uint32_t wire_result=0;
    if(outrun::platform::diagnostic_wire_draw(*this,colour_target_==BackBuffer&&vertex_shader!=0&&type>=4u,
        [&]{wire_result=draw_indexed_primitive(type,base,min,vertices,start,count);}))return wire_result;


    catalogue_hook(1,type,0);   // Port: shader catalogue: sweep record / warm before the first draw (pc_soft_d3d9.hpp)
    hlsl_cache::set_playing(!replaying_&&warmed_key_!=0);   // after the warm-up: a compile here is logged
    batch_.clear();
    if(!count_only&&draw_native(type,base,start,count)){
        note_dip_state(count);if(hash_draws)hash_draw(1,{type,std::uint32_t(base),min,vertices,start,count});return 0;}
    const auto result=PcSoftD3D9Device::draw_indexed_primitive(type,base,min,vertices,start,count);flush();return result;
}
void D3D11D3D9Device::draw_primitive_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    const outrun::platform::gameplay_diag::DrawScope diagnostic_draw(count);if(!diagnostic_draw){return;}
    diagnostic_draw_bindings();
    if(outrun::platform::diagnostic_wire_draw(*this,colour_target_==BackBuffer&&(fvf_&0x400eu)==0x002u&&type>=4u,
        [&]{draw_primitive_up(type,count,data,stride);}))return;


    catalogue_hook(2,type,stride);   // Port: shader catalogue: sweep record / warm before the first draw (pc_soft_d3d9.hpp)
    hlsl_cache::set_playing(!replaying_&&warmed_key_!=0);   // after the warm-up: a compile here is logged
    batch_.clear();
    if(type!=1){
        if(!count_only&&draw_up_native(type,count,data,stride)){   // the draw hash as the CPU path folds it (count_only: hash, no raster)
            if(hash_draws){count_only=true;PcSoftD3D9Device::draw_primitive_up(type,count,data,stride);count_only=false;}return;}
        PcSoftD3D9Device::draw_primitive_up(type,count,data,stride);flush();return;}
    prepare_points(count,data,stride);
    // Point sprites are independent of triangle winding.
    const auto cull=render[RS_CULLMODE];render[RS_CULLMODE]=CULL_NONE;
    try{flush();}catch(...){render[RS_CULLMODE]=cull;throw;}
    render[RS_CULLMODE]=cull;
}
// Same expansion as the PS5 Vulkan and macOS Metal devices: XYZ + D3DCOLOR
// points (FVF 0x42) become clip-space quads, so the pixel path keeps the
// material, alpha test, blending and depth state.
void D3D11D3D9Device::prepare_points(std::uint32_t count,const void* data,std::uint32_t stride){
    if(!data||!count)return;
    if(hash_draws){hash_draw(2,{1,count,stride});const auto* b=static_cast<const std::uint8_t*>(data);
        for(std::size_t i=0;i+4<=std::size_t(count)*stride;i+=4){std::uint32_t v;std::memcpy(&v,b+i,4);draw_hash=(draw_hash^v)*0x100000001b3ull;}}
    if(count_only)return;
    if(fvf_!=0x42||stride<16||vertex_shader){errors.push_back("Direct3D 11 point sprite: unsupported vertex layout");return;}
    if(!targets_consistent()){errors.push_back("draw with the depth surface smaller than the render target");return;}
    const auto wvp=transform_wvp();
    auto transform=[](const float* v,const std::array<float,16>& m){std::array<float,4> out{};
        for(unsigned k=0;k<4;++k)out[k]=v[0]*m[k]+v[1]*m[4+k]+v[2]*m[8+k]+v[3]*m[12+k];return out;};
    const float minimum=f(render[155]),maximum=render[166]?f(render[166]):64.f;
    if(!std::isfinite(minimum)||!std::isfinite(maximum)||minimum<0||maximum<minimum){errors.push_back("Direct3D 11 point sprite: invalid size limits");return;}
    const auto* bytes=static_cast<const std::uint8_t*>(data);pretransformed_=false;
    for(unsigned i=0;i<count;++i){
        float xyz[4]{0,0,0,1};std::uint32_t colour;
        std::memcpy(xyz,bytes+std::size_t(i)*stride,12);std::memcpy(&colour,bytes+std::size_t(i)*stride+12,4);
        const auto clip=transform(xyz,wvp);
        if(!(clip[3]>0)||clip[2]<0||clip[2]>clip[3]||std::abs(clip[0])>clip[3]||std::abs(clip[1])>clip[3])continue;
        float size=render[154]?f(render[154]):1.f;
        if(render[157]){const auto world=transform(xyz,transform_world);const auto eye=transform(world.data(),transform_view);
            const float distance=std::sqrt(eye[0]*eye[0]+eye[1]*eye[1]+eye[2]*eye[2]);
            const float denominator=f(render[158])+f(render[159])*distance+f(render[160])*distance*distance;
            size=denominator>0?soft_viewport_.h*size/std::sqrt(denominator):maximum;}
        if(!std::isfinite(size)){errors.push_back("Direct3D 11 point sprite: invalid size");return;}
        size=std::clamp(size,minimum,maximum);
        const float dx=size*clip[3]/soft_viewport_.w,dy=size*clip[3]/soft_viewport_.h;
        Vertex q[4]{};
        for(unsigned k=0;k<4;++k){auto& v=q[k];std::copy(clip.begin(),clip.end(),v.pos);
            v.pos[0]+=(k&1)?dx:-dx;v.pos[1]+=(k&2)?-dy:dy;
            v.d[0]={float((colour>>16)&255)/255.f,float((colour>>8)&255)/255.f,float(colour&255)/255.f,float(colour>>24)/255.f};v.fog=1;
            for(auto& uv:v.t)uv=render[156]?platform::pc_shader::V4{float(k&1),float((k>>1)&1),0,1}:platform::pc_shader::V4{0,0,0,1};}
        const Vertex a[]{q[0],q[1],q[2]},b[]{q[2],q[1],q[3]};raster(a,3);raster(b,3);
    }
}
void D3D11D3D9Device::uniform(unsigned slot,const void* data,std::size_t bytes){
    auto& last=uploaded_[slot];
    if(last.size()==bytes&&std::memcmp(last.data(),data,bytes)==0)return;
    D3D11_MAPPED_SUBRESOURCE m{};check(context_->Map(ubo_[slot].Get(),0,D3D11_MAP_WRITE_DISCARD,0,&m),"Map(constants)");
    std::memcpy(m.pData,data,bytes);context_->Unmap(ubo_[slot].Get(),0);
    // Commit only a completed upload. A recoverable Map failure must not make
    // fallback drawing believe that absent bytes are already resident.
    last.assign(static_cast<const std::uint8_t*>(data),static_cast<const std::uint8_t*>(data)+bytes);
}
template<bool Record> void D3D11D3D9Device::apply_state_impl(){
    // The logical PC target stretched to the back buffer's pixels; with the UI
    // rectangle, pretransformed (2D) draws keep a centred 4:3 area.
    const bool back=colour_target_==BackBuffer;
    double sx=back?double(back_w_)/back_width_:1,sy=back?double(back_h_)/back_height_:1,ox=0;
    if(back&&ui_draw()&&batch_rhw_){const double w=double(back_h_)*4/3;ox=std::floor((back_w_-w)/2);sx=w/back_width_;}
    const bool full=batch_rhw_&&ui_side()>0;   // the whole width: PC units [-side, 640 + side]
    const float vx=full?0.f:float(ox+soft_viewport_.x*sx),vy=float(soft_viewport_.y*sy),vw=full?float(back_w_):float(soft_viewport_.w*sx),vh=float(soft_viewport_.h*sy);
    const D3D11_VIEWPORT vp{vx,vy,vw,vh,soft_viewport_.min_z,soft_viewport_.max_z};
    const D3D11_RECT scissor{LONG(std::lround(vx)),LONG(std::lround(vy)),LONG(std::lround(vx+vw)),LONG(std::lround(vy+vh))};
    if constexpr(Record)if(!bound_.viewport||std::memcmp(&vp,&bound_.vp,sizeof vp)!=0||std::memcmp(&scissor,&bound_.scissor,sizeof scissor)!=0){
        context_->RSSetViewports(1,&vp);context_->RSSetScissorRects(1,&scissor);bound_.vp=vp;bound_.scissor=scissor;bound_.viewport=true;}
    D3D11_RASTERIZER_DESC r{};r.FillMode=render[RS_FILLMODE]==2?D3D11_FILL_WIREFRAME:D3D11_FILL_SOLID;r.FrontCounterClockwise=FALSE;r.DepthClipEnable=TRUE;r.ScissorEnable=TRUE;
    r.MultisampleEnable=back&&msaa_live_?TRUE:FALSE;
    r.CullMode=render[RS_CULLMODE]==CULL_NONE?D3D11_CULL_NONE:render[RS_CULLMODE]==CULL_CCW?D3D11_CULL_BACK:D3D11_CULL_FRONT;
    const float bias=f(render[RS_DEPTHBIAS]),slope=f(render[RS_SLOPESCALEDEPTHBIAS]);r.DepthBias=INT(bias*16777215.f);r.SlopeScaledDepthBias=slope;
    if(!bound_.rs||std::memcmp(&r,&bound_.rs_desc,sizeof r)!=0){
        auto& rs=rasterizer_states_[{r}];if(!rs)check(device_->CreateRasterizerState(&r,&rs),"CreateRasterizerState");
        if constexpr(Record){context_->RSSetState(rs.Get());bound_.rs=rs.Get();bound_.rs_desc=r;}}
    D3D11_DEPTH_STENCIL_DESC d{};d.DepthEnable=render[RS_ZENABLE]!=0;d.DepthWriteMask=render[RS_ZWRITEENABLE]?D3D11_DEPTH_WRITE_MASK_ALL:D3D11_DEPTH_WRITE_MASK_ZERO;
    d.DepthFunc=comparison(render[RS_ZFUNC]);d.StencilEnable=render[52]!=0;d.StencilReadMask=UINT8(render[58]);d.StencilWriteMask=UINT8(render[59]);
    d.FrontFace={stencil_op(render[53]),stencil_op(render[54]),stencil_op(render[55]),comparison(render[56])};d.BackFace=d.FrontFace;
    if(!bound_.ds||std::memcmp(&d,&bound_.ds_desc,sizeof d)!=0||bound_.stencil_ref!=(render[57]&255)){
        auto& ds=depth_states_[{d}];if(!ds)check(device_->CreateDepthStencilState(&d,&ds),"CreateDepthStencilState");
        if constexpr(Record){context_->OMSetDepthStencilState(ds.Get(),render[57]&255);bound_.ds=ds.Get();bound_.ds_desc=d;bound_.stencil_ref=render[57]&255;}}
    D3D11_BLEND_DESC b{};auto& t=b.RenderTarget[0];const bool separate=render[RS_SEPARATEALPHABLENDENABLE]!=0;
    t.BlendEnable=render[RS_ALPHABLENDENABLE]!=0;t.SrcBlend=blend_factor(render[RS_SRCBLEND]);t.DestBlend=blend_factor(render[RS_DESTBLEND]);t.BlendOp=blend_op(render[RS_BLENDOP]);
    t.SrcBlendAlpha=alpha_factor(render[separate?RS_SRCBLENDALPHA:RS_SRCBLEND]);t.DestBlendAlpha=alpha_factor(render[separate?RS_DESTBLENDALPHA:RS_DESTBLEND]);
    t.BlendOpAlpha=blend_op(render[separate?RS_BLENDOPALPHA:RS_BLENDOP]);t.RenderTargetWriteMask=UINT8(render[RS_COLORWRITEENABLE]&15);
    float factor[4];colour(render[193],factor);
    if(!bound_.bs||std::memcmp(&b,&bound_.bs_desc,sizeof b)!=0||std::memcmp(factor,bound_.factor,sizeof factor)!=0){
        auto& bs=blend_states_[{b}];if(!bs)check(device_->CreateBlendState(&b,&bs),"CreateBlendState");
        if constexpr(Record){context_->OMSetBlendState(bs.Get(),factor,0xffffffffu);bound_.bs=bs.Get();bound_.bs_desc=b;std::memcpy(bound_.factor,factor,sizeof factor);}}
}
void D3D11D3D9Device::apply_state(){apply_state_impl<true>();}
void D3D11D3D9Device::bind_textures(){
    ID3D11ShaderResourceView* views[12];ID3D11SamplerState* samplers[6];
    for(unsigned s=0;s<6;++s){auto* o=object(textures[s]);auto* t=texture(textures[s]);
        views[s]=t&&!t->cube?t->srv.Get():dummy2d_srv_.Get();views[6+s]=t&&t->cube?t->srv.Get():dummycube_srv_.Get();
        const auto& p=sampler[s];const bool linear=p[SAMP_MINFILTER]!=1,mag=p[SAMP_MAGFILTER]!=1;const auto mip=p[SAMP_MIPFILTER];
        D3D11_SAMPLER_DESC d{};
        d.Filter=D3D11_FILTER((linear?D3D11_FILTER_MIN_LINEAR_MAG_MIP_POINT:0)|(mag?D3D11_FILTER_MIN_POINT_MAG_LINEAR_MIP_POINT:0)|(mip==2?D3D11_FILTER_MIN_MAG_POINT_MIP_LINEAR:0));
        d.AddressU=address(p[SAMP_ADDRESSU]);d.AddressV=address(p[SAMP_ADDRESSV]);d.AddressW=address(p[SAMP_ADDRESSW]);
        // D3D11 refuses a bias outside [-16, 15.99]; NaN also clamps sampling to the base mip below.
        const float bias=f(p[SAMP_MIPMAPLODBIAS]);d.MipLODBias=bias==bias?std::clamp(bias,-16.f,15.99f):0.f;d.MaxAnisotropy=1;d.ComparisonFunc=D3D11_COMPARISON_NEVER;colour(p[SAMP_BORDERCOLOR],d.BorderColor);
        // Port: anisotropic_filtering (enhancements/tweaks.hpp): D3DTEXF_ANISOTROPIC with D3DSAMP_MAXANISOTROPY.
        if(p[SAMP_MINFILTER]==3u&&p[SAMP_MAXANISOTROPY]>1u){d.Filter=D3D11_FILTER_ANISOTROPIC;d.MaxAnisotropy=std::min(p[SAMP_MAXANISOTROPY],16u);}
        d.MinLOD=o&&o->kind==KTexture?float(std::min(p[SAMP_MAXMIPLEVEL],std::max(1u,o->texture.levels)-1)):0.f;d.MaxLOD=sampler_base_mip(mip,p[SAMP_MIPMAPLODBIAS])?d.MinLOD:FLT_MAX;
        if(bound_.smp_desc_valid[s]&&std::memcmp(&d,&bound_.smp_desc[s],sizeof d)==0&&bound_.smp[s])samplers[s]=bound_.smp[s];
        else{auto& ss=sampler_states_[{d}];if(!ss)check(device_->CreateSamplerState(&d,&ss),"CreateSamplerState");samplers[s]=ss.Get();
            bound_.smp_desc[s]=d;bound_.smp_desc_valid[s]=true;}
    }
    if(!bound_.textures||std::memcmp(views,bound_.srv,sizeof views)!=0){context_->PSSetShaderResources(0,12,views);std::memcpy(bound_.srv,views,sizeof views);bound_.textures=true;}
    if(std::memcmp(samplers,bound_.smp,sizeof samplers)!=0){context_->PSSetSamplers(0,6,samplers);std::memcpy(bound_.smp,samplers,sizeof samplers);}
}
unsigned D3D11D3D9Device::transparency_mode()const{
    const auto t=enhancements::transparency_aa();
    if(t==enhancements::TransparencyAa::Off||colour_target_!=BackBuffer||!msaa_live_)return 0;
    const auto af=render[RS_ALPHAFUNC];
    if(!render[RS_ALPHATESTENABLE]||af==8u||(af==7u&&(render[RS_ALPHAREF]&255u)==0u))return 0;
    const auto* ps=object(pixel_shader);
    const auto mode=enhancements::material_transparency_aa(t,ps&&ps->program.exposure_alpha,ss_ready_);
    return mode==enhancements::TransparencyAa::Sample?1u:0u;
}
ID3D11PixelShader* D3D11D3D9Device::pixel_program(unsigned kind,const platform::PcShaderProgram* program,bool sample,unsigned alpha){
    // Specialize the recovered instruction sequence, leaving material,
    // constants and textures dynamic (as the PS5 GL device does); the alpha test, fog mode and
    // stage kinds fixed per draw state (render/hlsl_alpha.hpp; the per-sample programs keep the
    // generic one).
    if(sample){
        auto found=shader_programs_ss_.find(pixel_shader);if(found!=shader_programs_ss_.end())return found->second.Get();
        const auto code=compile(pixel_source(kind,*program,true),"ps_main","ps_4_1");ComPtr<ID3D11PixelShader> shader;
        check(device_->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&shader),"CreatePixelShader");
        return (shader_programs_ss_[pixel_shader]=shader).Get();
    }
    const std::uint64_t key=std::uint64_t(pixel_shader)<<16|alpha;
    auto found=shader_programs_.find(key);if(found!=shader_programs_.end())return found->second.Get();
    const auto code=compile(pixel_source(kind,*program,false,alpha),"ps_main","ps_4_1");ComPtr<ID3D11PixelShader> shader;
    check(device_->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&shader),"CreatePixelShader");
    return (shader_programs_[key]=shader).Get();
}
unsigned D3D11D3D9Device::sampled_mask(unsigned kind,const platform::PcShaderProgram& program){
    if(auto it=sampled_.find(pixel_shader);it!=sampled_.end())return it->second;
    return sampled_[pixel_shader]=sampled_stages(std::string(kind==1?hlsl::ps11:hlsl::ps14),program.blobs);
}
ID3D11PixelShader* D3D11D3D9Device::ffp_program(unsigned alpha){
    if(alpha==AlphaGeneric)return ffp_.Get();
    auto& s=ffp_variants_[alpha];
    if(!s){const auto code=compile(state_variant_source(hlsl::ffp,alpha),"ps_main","ps_4_1");
        check(device_->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&s),"CreatePixelShader");}
    return s.Get();
}
void D3D11D3D9Device::bind_pixel(){
    auto* ps=object(pixel_shader);const unsigned kind=ps&&ps->kind==4?(ps->program.version==0xffff0101u?1:2):0;
    const unsigned tsaa=transparency_mode();
    // The state variant: what fixed[] and the program words below hold (alpha test, fog mode, cube stages).
    const unsigned fog=render[RS_FOGENABLE]?(render[RS_FOGTABLEMODE]?render[RS_FOGTABLEMODE]:4u):0u;unsigned cubes=0;
    if(kind){const unsigned used=sampled_mask(kind,ps->program);for(unsigned s=0;s<6;++s){auto* t=object(textures[s]);if(used>>s&1u&&t&&t->kind==KTexture&&t->texture.cube)cubes|=1u<<s;}}
    const unsigned alpha=pixel_variant(alpha_variant_key(render[RS_ALPHATESTENABLE]&&tsaa!=2u,render[RS_ALPHAFUNC]),fog,cubes);   // as fixed[8] / fixed[10] below
    ID3D11PixelShader* shader=kind?pixel_program(kind,&ps->program,tsaa==1u,alpha):tsaa==1u?ffp_ss_.Get():ffp_program(alpha);
    if(bound_.ps!=shader){context_->PSSetShader(shader,nullptr,0);bound_.ps=shader;}
    uniform(0,ps_constants.data(),8*4*sizeof(float));
    if(kind){struct {std::int32_t program[16],info[4],kinds[8];float bump[8][4],lum[2][4];} p{};
        std::fill(std::begin(p.program),std::end(p.program),-1);
        for(unsigned k=0;k<ps->program.blobs.size();++k)p.program[k]=int(ps->program.blobs[k]);p.info[0]=int(ps->program.blobs.size());
        for(unsigned s=0;s<8;++s){auto* t=object(textures[s]);p.kinds[s]=t&&t->kind==KTexture&&t->texture.cube?1:0;for(unsigned k=0;k<4;++k)p.bump[s][k]=f(stage[s][7+k]);}
        for(unsigned s=0;s<4;++s){p.lum[s>>1][(s&1)*2]=f(stage[s][22]);p.lum[s>>1][(s&1)*2+1]=f(stage[s][23]);}uniform(1,&p,sizeof p);
    }else{struct {std::int32_t op[4][4],arg[4][4],misc[4][4];float konst[4][4],tfactor[4];std::int32_t flags[4];} p{};
        for(unsigned s=0;s<4;++s){const auto& t=stage[s];p.op[s][0]=int(t[1]);p.op[s][1]=int(t[2]);p.op[s][2]=int(t[3]);p.op[s][3]=int(t[4]);
            p.arg[s][0]=int(t[5]);p.arg[s][1]=int(t[6]);p.arg[s][2]=int(t[26]);p.arg[s][3]=int(t[27]);auto* tx=object(textures[s]);
            p.misc[s][0]=int(t[28]);p.misc[s][1]=int(t[11]&3);p.misc[s][2]=tx&&tx->kind==KTexture&&!tx->texture.cube;p.misc[s][3]=tx&&tx->kind==KTexture&&tx->texture.cube;
            colour(t[32],p.konst[s]);}
        colour(render[RS_TEXTUREFACTOR],p.tfactor);p.flags[0]=render[RS_SPECULARENABLE]!=0;uniform(1,&p,sizeof p);}
    float fixed[12]{};colour(render[RS_FOGCOLOR],fixed);fixed[3]=f(render[RS_FOGEND]);
    if(render[RS_FOGENABLE])fixed[4]=render[RS_FOGTABLEMODE]?float(render[RS_FOGTABLEMODE]):4.f;
    fixed[5]=f(render[RS_FOGSTART]);fixed[6]=f(render[RS_FOGDENSITY]);fixed[7]=1;fixed[8]=render[RS_ALPHATESTENABLE]&&tsaa!=2u?1.f:0.f;fixed[9]=float(render[RS_ALPHAREF]&255);fixed[10]=float(render[RS_ALPHAFUNC]);uniform(2,fixed,sizeof fixed);
    if(!bound_.ps_buffers){ID3D11Buffer* constants[3]{ubo_[0].Get(),ubo_[1].Get(),ubo_[2].Get()};context_->PSSetConstantBuffers(0,3,constants);bound_.ps_buffers=true;}
}
void D3D11D3D9Device::flush(){
    if(batch_.empty()||count_only)return;bind_target();apply_state();bind_textures();bind_pixel();
    const std::size_t bytes=batch_.size()*sizeof(Vertex);
    if(bytes>vbo_bytes_){vbo_bytes_=std::max<std::size_t>(bytes,std::size_t(1)<<20);vbo_.Reset();
        D3D11_BUFFER_DESC d{};d.ByteWidth=UINT(vbo_bytes_);d.Usage=D3D11_USAGE_DYNAMIC;d.BindFlags=D3D11_BIND_VERTEX_BUFFER;d.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        check(device_->CreateBuffer(&d,nullptr,&vbo_),"CreateBuffer(vertices)");}
    D3D11_MAPPED_SUBRESOURCE m{};check(context_->Map(vbo_.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&m),"Map(vertices)");std::memcpy(m.pData,batch_.data(),bytes);context_->Unmap(vbo_.Get(),0);
    const UINT stride=sizeof(Vertex),offset=0;ID3D11Buffer* vb=vbo_.Get();context_->IASetVertexBuffers(0,1,&vb,&stride,&offset);
    if(bound_.layout!=layout_.Get()){context_->IASetInputLayout(layout_.Get());bound_.layout=layout_.Get();}
    if(bound_.topology!=int(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST)){context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);bound_.topology=int(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);}
    if(bound_.vs!=vertex_.Get()){context_->VSSetShader(vertex_.Get(),nullptr,0);bound_.vs=vertex_.Get();}
    bound_.streams=false;   // slot 0 now holds the batch buffer
    if(replaying_){batch_.clear();batch_rhw_=false;return;}   // catalogue warm-up: the shaders only, nothing drawn or counted
    context_->Draw(UINT(batch_.size()),0);++frame_draws_;frame_vertices_+=unsigned(batch_.size());batch_.clear();batch_rhw_=false;
}
bool D3D11D3D9Device::surface_prepare(){
    if(surface_ready_)return true;
    if(surface_failed_)return false;
    const auto vs=compile(surface_hlsl::vertex,"vs_surface","vs_4_1");
    const auto ps=compile(surface_hlsl::pixel,"ps_main","ps_4_1");
    const auto nd=compile(surface_hlsl::pixel_nd,"ps_main","ps_4_1");
    check(device_->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&surface_vs_),"surface vertex shader");
    check(device_->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,&surface_ps_),"surface pixel shader");
    check(device_->CreatePixelShader(nd->GetBufferPointer(),nd->GetBufferSize(),nullptr,&surface_nd_),"surface no-discard shader");
    D3D11_BUFFER_DESC buffer{};buffer.ByteWidth=1u<<20;buffer.Usage=D3D11_USAGE_DYNAMIC;buffer.BindFlags=D3D11_BIND_INDEX_BUFFER;buffer.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    check(device_->CreateBuffer(&buffer,nullptr,&surface_indices_),"surface indices");
    buffer.ByteWidth=platform::PcSurfaceBatch::MaxRecords*sizeof(platform::PcSurfaceRecord);buffer.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    check(device_->CreateBuffer(&buffer,nullptr,&surface_records_),"surface records");
    D3D11_SHADER_RESOURCE_VIEW_DESC view{};view.Format=DXGI_FORMAT_R32_UINT;view.ViewDimension=D3D11_SRV_DIMENSION_BUFFER;view.Buffer.NumElements=buffer.ByteWidth/4u;
    check(device_->CreateShaderResourceView(surface_records_.Get(),&view,&surface_record_view_),"surface records view");
    buffer.ByteWidth=0x1100u;buffer.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    check(device_->CreateBuffer(&buffer,nullptr,&surface_shared_),"surface shared constants");
    const D3D11_QUERY_DESC query{D3D11_QUERY_EVENT,0};
    for(auto& frame:surface_frames_)check(device_->CreateQuery(&query,&frame.complete),"surface frame event");
    surface_ready_=true;return true;
}
bool D3D11D3D9Device::surface_frame_begin(){
    if(surface_open_)return true;
    for(auto& frame:surface_frames_){
        if(frame.pending){BOOL complete{};const auto hr=context_->GetData(frame.complete.Get(),&complete,sizeof complete,D3D11_ASYNC_GETDATA_DONOTFLUSH);
            if(hr==S_OK&&complete){frame.refs.clear();frame.pending=false;}}
    }
    for(unsigned i=0;i<surface_frames_.size();++i)if(!surface_frames_[i].pending){surface_frame_=i;surface_open_=true;return true;}
    return false; // Bounded ownership: use original draws while all slots are busy.
}
void D3D11D3D9Device::surface_frame_end(){
    if(!surface_open_)return;
    auto& frame=surface_frames_[surface_frame_];
    if(!frame.refs.empty()){
        // These bindings are private to the surface VS. Drop context ownership
        // once per frame; event-held views still retain every queued source.
        ID3D11ShaderResourceView* none[5]{};context_->VSSetShaderResources(0,5,none);
        context_->End(frame.complete.Get());frame.pending=true;
    }
    surface_open_=false;
}
ID3D11ShaderResourceView* D3D11D3D9Device::surface_source(std::uint32_t handle,std::uint32_t offset,std::uint32_t bytes){
    auto* source=object(handle);if(!source||source->kind!=1u||source->bytes.empty())return nullptr;
    auto& cached=surface_geometry_[handle];
    if(!cached.buffer){D3D11_BUFFER_DESC desc{};desc.ByteWidth=UINT(source->bytes.size());desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        const D3D11_SUBRESOURCE_DATA initial{source->bytes.data(),0,0};check(device_->CreateBuffer(&desc,&initial,&cached.buffer),"surface source buffer");}
    const auto key=std::uint64_t(offset)<<32|bytes;auto& view=cached.views[key];
    if(!view){D3D11_SHADER_RESOURCE_VIEW_DESC desc{};desc.Format=DXGI_FORMAT_R32_UINT;desc.ViewDimension=D3D11_SRV_DIMENSION_BUFFER;
        desc.Buffer.FirstElement=offset/4u;desc.Buffer.NumElements=bytes/4u;check(device_->CreateShaderResourceView(cached.buffer.Get(),&desc,&view),"surface source view");}
    return view.Get();
}
bool D3D11D3D9Device::try_draw_surface_batch(const platform::PcSurfaceBatch& packet){
    using namespace platform;
    if(!g_surface_batches_native.load(std::memory_order_relaxed))return false;
    auto reject=[&]{++surface_batch_rejections;return false;};
    if(surface_failed_||count_only||hash_draws||replaying_||!batch_.empty()||layer_2d_||colour_target_!=BackBuffer||depth_target_!=DepthBuffer||
       active_queries_||transparency_mode()!=0u||render[RS_FILLMODE]!=3u||render[RS_SHADEMODE]!=2u||render[RS_STENCILENABLE]||
       soft_viewport_.w<=0.f||soft_viewport_.h<=0.f||!targets_consistent())return reject();
    if(!gameplay_diag::surface_batch_diagnostics_allowed())return reject();
    if(vertex_shader!=packet.vertex_shader||pixel_shader!=packet.pixel_shader||declaration!=packet.declaration||indices!=packet.index_buffer)return reject();
    auto* vertex=object(vertex_shader);auto* pixel=object(pixel_shader);auto* decl=object(declaration);auto* ib=object(indices);
    if(!vertex||vertex->kind!=3u||!pixel||pixel->kind!=4u||!decl||decl->kind!=2u||!ib||ib->kind!=1u||ib->bytes.size()>~0u||
       !pc_surface_batch_family_supported(vertex->program,pixel->program,decl->elements)||std::uint64_t(packet.index_count)*4u>(1u<<20))return reject();
    bool indices_valid{};
    if(g_surface_index_cache.load(std::memory_order_relaxed)){
        const auto hits=surface_index_cache_.stats().hits,checks=surface_index_cache_.stats().full_checks;
        indices_valid=surface_index_cache_.validate(packet,ib->bytes.data(),std::uint32_t(ib->bytes.size()),adopt_epoch_,!ib->buffer_locked);
        const auto hit_delta=surface_index_cache_.stats().hits-hits,check_delta=surface_index_cache_.stats().full_checks-checks;
        if(hit_delta)g_surface_index_cache_hits.fetch_add(hit_delta,std::memory_order_relaxed);
        if(check_delta)g_surface_index_cache_checks.fetch_add(check_delta,std::memory_order_relaxed);
    }else indices_valid=pc_surface_batch_indices_match(packet,ib->bytes.data(),std::uint32_t(ib->bytes.size()));
    if(!indices_valid)return reject();
    const auto& last=packet.records[packet.record_count-1u];const unsigned last_frames[]{last.frame0,last.frame1};
    for(unsigned stream=0;stream<2;++stream){const auto frame=last_frames[stream];
        if(streams[stream].buffer!=packet.vertex_buffers[frame]||streams[stream].offset!=packet.vertex_offsets[frame]||streams[stream].stride!=packet.stride)return reject();}
    if(textures[0]!=packet.textures[last.material]||sampler[0]!=packet.samplers[last.material]||
       std::memcmp(vs_constants[7].data(),last.blend.data(),16u)||std::memcmp(vs_constants[37].data(),last.light_direction.data(),16u)||
       std::memcmp(vs_constants[64].data(),last.wvp.data(),64u))return reject();
    for(unsigned i=0;i<4;++i){auto* source=object(packet.vertex_buffers[i]);
        if(!source||source->kind!=1u||!source->refs||(source->bytes.size()&3u)||source->bytes.size()>~0u||
           std::uint64_t(packet.vertex_offsets[i])+packet.vertex_bytes>source->bytes.size())return reject();}
    for(auto handle:packet.textures){const auto* source=object(handle);if(!source||source->kind!=KTexture||!source->refs||source->texture.cube)return reject();}
    ID3D11ShaderResourceView* views[5]{};ID3D11ShaderResourceView* images[2]{};ID3D11SamplerState* samplers[2]{};
    constexpr const auto& shared_registers=SurfaceSharedVertexRegisters;
    std::array<std::array<float,4>,7> shared{};
    for(unsigned i=0;i<shared.size();++i)shared[i]=vs_constants[shared_registers[i]];
    const bool upload_shared=!surface_shared_valid_||std::memcmp(shared.data(),surface_shared_words_.data(),sizeof shared)!=0;
    const float fix[4]{1.f/soft_viewport_.w,1.f/soft_viewport_.h,0,0};
    const bool upload_fix=!fix_valid_||std::memcmp(fix_uploaded_.data(),fix,sizeof fix)!=0;
    try{
        if(!surface_prepare()||!surface_frame_begin())return reject();
        for(unsigned i=0;i<4;++i){views[i]=surface_source(packet.vertex_buffers[i],packet.vertex_offsets[i],packet.vertex_bytes);if(!views[i])return reject();}
        views[4]=surface_record_view_.Get();
        for(unsigned i=0;i<2;++i){const auto* image=texture(packet.textures[i]);if(!image||image->cube)return reject();images[i]=image->srv.Get();
            const auto& p=packet.samplers[i];D3D11_SAMPLER_DESC d{};
            d.Filter=D3D11_FILTER((p[SAMP_MINFILTER]!=1?D3D11_FILTER_MIN_LINEAR_MAG_MIP_POINT:0)|(p[SAMP_MAGFILTER]!=1?D3D11_FILTER_MIN_POINT_MAG_LINEAR_MIP_POINT:0)|(p[SAMP_MIPFILTER]==2?D3D11_FILTER_MIN_MAG_POINT_MIP_LINEAR:0));
            d.AddressU=address(p[SAMP_ADDRESSU]);d.AddressV=address(p[SAMP_ADDRESSV]);d.AddressW=address(p[SAMP_ADDRESSW]);
            const float bias=f(p[SAMP_MIPMAPLODBIAS]);d.MipLODBias=bias==bias?std::clamp(bias,-16.f,15.99f):0.f;d.MaxAnisotropy=1;d.ComparisonFunc=D3D11_COMPARISON_NEVER;colour(p[SAMP_BORDERCOLOR],d.BorderColor);
            if(p[SAMP_MINFILTER]==3u&&p[SAMP_MAXANISOTROPY]>1u){d.Filter=D3D11_FILTER_ANISOTROPIC;d.MaxAnisotropy=std::min(p[SAMP_MAXANISOTROPY],16u);}
            d.MinLOD=float(std::min(p[SAMP_MAXMIPLEVEL],std::max(1u,image->levels)-1u));d.MaxLOD=sampler_base_mip(p[SAMP_MIPFILTER],p[SAMP_MIPMAPLODBIAS])?d.MinLOD:FLT_MAX;
            auto& state=sampler_states_[{d}];if(!state)check(device_->CreateSamplerState(&d,&state),"surface sampler");samplers[i]=state.Get();
        }
        auto& refs=surface_frames_[surface_frame_].refs;refs.reserve(refs.size()+6u);
        auto upload=[&](ID3D11Buffer* buffer,const void* source,std::size_t bytes){D3D11_MAPPED_SUBRESOURCE mapped{};
            check(context_->Map(buffer,0,D3D11_MAP_WRITE_DISCARD,0,&mapped),"surface upload");std::memcpy(mapped.pData,source,bytes);context_->Unmap(buffer,0);};
        // DISCARD renames backing storage; queued draws retain their old spans.
        upload(surface_indices_.Get(),packet.encoded_indices,std::size_t(packet.index_count)*4u);
        upload(surface_records_.Get(),packet.records,std::size_t(packet.record_count)*sizeof(PcSurfaceRecord));
        if(upload_shared){D3D11_MAPPED_SUBRESOURCE mapped{};check(context_->Map(surface_shared_.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped),"surface shared constants");
            // The generated family reads exactly these registers. All other
            // bytes may be undefined in this private renamed block; the legacy
            // buffer and its pending dirty span are preserved independently.
            for(unsigned i=0;i<shared.size();++i)std::memcpy(static_cast<std::uint8_t*>(mapped.pData)+shared_registers[i]*16u,shared[i].data(),16u);
            context_->Unmap(surface_shared_.Get(),0);}
        if(upload_fix)upload(vs_fix_.Get(),fix,sizeof fix);
        float fixed[12]{};colour(render[RS_FOGCOLOR],fixed);fixed[3]=f(render[RS_FOGEND]);
        if(render[RS_FOGENABLE])fixed[4]=render[RS_FOGTABLEMODE]?float(render[RS_FOGTABLEMODE]):4.f;
        fixed[5]=f(render[RS_FOGSTART]);fixed[6]=f(render[RS_FOGDENSITY]);fixed[7]=1.f;
        fixed[8]=render[RS_ALPHATESTENABLE]?1.f:0.f;fixed[9]=float(render[RS_ALPHAREF]&255u);fixed[10]=float(render[RS_ALPHAFUNC]);
        uniform(2,fixed,sizeof fixed); // The exact family reads only this PS block.
        apply_state_impl<false>(); // Create any needed state objects, recording nothing.
        auto keep=[&](ID3D11ShaderResourceView* view){if(std::none_of(refs.begin(),refs.end(),[&](const auto& ref){return ref.Get()==view;}))refs.emplace_back(view);};
        for(unsigned i=0;i<4;++i)keep(views[i]);
        for(auto* image:images)keep(image);
    }catch(const std::exception& error){surface_failed_=true;std::fprintf(stderr,"[surface batch DX] unavailable: %s; original draws retained\n",error.what());return reject();}
    if constexpr(gameplay_diag::Built)if(!gameplay_diag::replay_depth)
        for(unsigned i=0;i<packet.record_count;++i){const gameplay_diag::DrawScope draw(packet.ranges[i].primitives);if(!draw)return reject();}
    // Every recoverable allocation/validation failure is above this boundary.
    // The logical D3D9 mirror stays LAST; only actual GPU bindings change.
    if(upload_shared){surface_shared_words_=shared;surface_shared_valid_=true;}
    if(upload_fix){std::memcpy(fix_uploaded_.data(),fix,sizeof fix);fix_valid_=true;}
    pretransformed_=false;batch_rhw_=false;bind_target();apply_state();
    ID3D11Buffer* constants[]{surface_shared_.Get(),nullptr,vs_fix_.Get()};context_->VSSetConstantBuffers(0,3,constants);
    context_->VSSetShader(surface_vs_.Get(),nullptr,0);
    ID3D11Buffer* pixel_fixed=ubo_[2].Get();context_->PSSetConstantBuffers(2,1,&pixel_fixed);
    const bool tested=alpha_variant_key(render[RS_ALPHATESTENABLE]!=0u,render[RS_ALPHAFUNC])!=AlphaOff;
    context_->PSSetShader(tested?surface_ps_.Get():surface_nd_.Get(),nullptr,0);
    context_->VSSetShaderResources(0,5,views);context_->PSSetShaderResources(0,2,images);context_->PSSetSamplers(0,2,samplers);
    context_->IASetInputLayout(nullptr);context_->IASetIndexBuffer(surface_indices_.Get(),DXGI_FORMAT_R32_UINT,0);context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    // R32 strip-cut is 0xffffffff, exactly the packet's explicit boundaries.
    context_->DrawIndexed(packet.index_count,0,0);invalidate_bound();++frame_draws_;frame_vertices_+=packet.index_count;++native_draws;
    ++surface_batch_draws;surface_batch_originals+=packet.record_count;
    g_surface_batches_native_runs.fetch_add(1,std::memory_order_relaxed);
    for(unsigned i=0;i<packet.record_count;++i)triangles_drawn+=packet.ranges[i].primitives;
    return true;
}
ID3D11Buffer* D3D11D3D9Device::geometry(std::uint32_t handle,UINT bind){
    if(auto it=geometry_.find(handle);it!=geometry_.end())return it->second.Get();
    auto* o=object(handle);if(!o||o->bytes.empty())return nullptr;
    D3D11_BUFFER_DESC d{};d.ByteWidth=UINT((o->bytes.size()+3)&~std::size_t(3));d.Usage=D3D11_USAGE_DEFAULT;d.BindFlags=bind;
    std::vector<std::uint8_t> padded(o->bytes);padded.resize(d.ByteWidth);
    const D3D11_SUBRESOURCE_DATA init{padded.data(),0,0};ComPtr<ID3D11Buffer> buffer;check(device_->CreateBuffer(&d,&init,&buffer),"CreateBuffer(geometry)");
    return (geometry_[handle]=buffer).Get();
}
ID3D11VertexShader* D3D11D3D9Device::vertex_program(const platform::PcShaderProgram& program,ComPtr<ID3DBlob>* signature){
    std::string words;for(auto b:program.blobs)words+=std::to_string(b)+",";
    if(auto it=vertex_programs_.find(words);it!=vertex_programs_.end())return it->second.Get();
    const auto code=compile(vertex_source(program),"vs_native","vs_4_1");ComPtr<ID3D11VertexShader> shader;
    check(device_->CreateVertexShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&shader),"CreateVertexShader(native)");
    if(signature)*signature=code;
    return (vertex_programs_[words]=shader).Get();
}
bool D3D11D3D9Device::draw_native(std::uint32_t type,std::int32_t base,std::uint32_t start,std::uint32_t count){
    static const bool cpu=d3d11_env("CPU_VERTEX")!=nullptr;
    if(cpu||!count||(type!=4&&type!=5)||!targets_consistent())return false;
    auto* ib=object(indices);auto* decl=object(declaration);auto* vs=object(vertex_shader);
    const std::size_t total=type==5?std::size_t(count)+2:std::size_t(count)*3;
    if(!ib||!decl||!vs||vs->kind!=3||vs->program.blobs.size()>16||(std::size_t(start)+total)*2>ib->bytes.size())return false;
    // The declaration's elements on the vertex program's input registers.
    constexpr DXGI_FORMAT formats[]{DXGI_FORMAT_R32_FLOAT,DXGI_FORMAT_R32G32_FLOAT,DXGI_FORMAT_R32G32B32_FLOAT,DXGI_FORMAT_R32G32B32A32_FLOAT,
        DXGI_FORMAT_R8G8B8A8_UNORM,DXGI_FORMAT_R8G8B8A8_UNORM};   // D3DCOLOR / UBYTE4: swizzled / scaled in vs_native (input_fix)
    D3D11_INPUT_ELEMENT_DESC elements[16];bool fed[16]{};std::int32_t input_fix[4]{};
    ID3D11Buffer* buffers[5]{};UINT strides[5]{},offsets[5]{};
    for(const auto& e:decl->elements){
        if(e.stream==platform::PcDeclEndStream)break;
        if(e.type>5||e.stream>=4)return false;
        const auto& stream=streams[e.stream];
        for(const auto& input:vs->program.inputs)if(input.usage==e.usage&&input.usage_index==e.usage_index){
            if(input.reg>=16)return false;
            if(!buffers[e.stream]){buffers[e.stream]=geometry(stream.buffer,D3D11_BIND_VERTEX_BUFFER);if(!buffers[e.stream])return false;
                strides[e.stream]=stream.stride;offsets[e.stream]=stream.offset;}
            elements[input.reg]={"ATTR",input.reg,formats[e.type],e.stream,e.offset,D3D11_INPUT_PER_VERTEX_DATA,0};fed[input.reg]=true;
            if(e.type==4)input_fix[0]|=1<<input.reg;
            if(e.type==5)input_fix[1]|=1<<input.reg;
        }
    }
    ID3D11Buffer* index=geometry(indices,D3D11_BIND_INDEX_BUFFER);if(!index)return false;
    if(!submit_native(type,base,start,total,elements,fed,input_fix,buffers,strides,offsets,index,vs->program))return false;
    if(!replaying_)triangles_drawn+=count;
    return true;
}
// DrawPrimitiveUP with an XYZ FVF and a recovered vertex program (the car's stencil shadow
// volumes 421A90): the vertices go to a dynamic vertex buffer and vs_native runs them on the GPU,
// instead of the CPU vertex program of PcSoftD3D9Device::draw_primitive_up. FVF inputs as there:
// POSITION 0, NORMAL 0, COLOR 0 / 1 (D3DCOLOR), TEXCOORD n.
bool D3D11D3D9Device::draw_up_native(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    static const bool cpu=d3d11_env("CPU_VERTEX")!=nullptr||d3d11_env("CPU_UP")!=nullptr;   // OR2_D3D11_CPU_UP: this path only
    const std::uint32_t fvf=fvf_;
    if(cpu||!count||!data||(type!=4&&type!=5)||!targets_consistent()||(fvf&0x400eu)!=0x002u||(fvf&0x020u))return false;
    auto* vs=object(vertex_shader);
    if(!vs||vs->kind!=3||vs->program.blobs.size()>16)return false;
    const std::size_t total=type==5?std::size_t(count)+2:std::size_t(count)*3;
    D3D11_INPUT_ELEMENT_DESC elements[16];bool fed[16]{};std::int32_t input_fix[4]{};
    UINT off=12;
    auto feed=[&](std::uint8_t usage,std::uint8_t index,DXGI_FORMAT format,UINT at,bool colour){
        for(const auto& input:vs->program.inputs)if(input.usage==usage&&input.usage_index==index&&input.reg<16){
            elements[input.reg]={"ATTR",input.reg,format,0,at,D3D11_INPUT_PER_VERTEX_DATA,0};fed[input.reg]=true;
            if(colour)input_fix[0]|=1<<input.reg;}};
    feed(0,0,DXGI_FORMAT_R32G32B32_FLOAT,0,false);
    if(fvf&0x010u){feed(3,0,DXGI_FORMAT_R32G32B32_FLOAT,off,false);off+=12;}
    if(fvf&0x040u){feed(10,0,DXGI_FORMAT_R8G8B8A8_UNORM,off,true);off+=4;}
    if(fvf&0x080u){feed(10,1,DXGI_FORMAT_R8G8B8A8_UNORM,off,true);off+=4;}
    static constexpr DXGI_FORMAT tex_formats[4]{DXGI_FORMAT_R32G32_FLOAT,DXGI_FORMAT_R32G32B32_FLOAT,DXGI_FORMAT_R32G32B32A32_FLOAT,DXGI_FORMAT_R32_FLOAT};
    const unsigned sets=std::min(8u,(fvf>>8)&0xfu);
    for(unsigned k=0;k<sets;++k){const unsigned f=(fvf>>(16+2*k))&3u;feed(5,std::uint8_t(k),tex_formats[f],off,false);off+=4u*(f==0?2:f==1?3:f==2?4:1);}
    if(stride<off)return false;
    const std::size_t bytes=total*stride;
    if(bytes>up_vbo_bytes_){up_vbo_bytes_=std::max<std::size_t>(bytes,std::size_t(1)<<20);up_vbo_.Reset();
        D3D11_BUFFER_DESC d{};d.ByteWidth=UINT(up_vbo_bytes_);d.Usage=D3D11_USAGE_DYNAMIC;d.BindFlags=D3D11_BIND_VERTEX_BUFFER;d.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        check(device_->CreateBuffer(&d,nullptr,&up_vbo_),"CreateBuffer(UP vertices)");bound_.streams=false;}
    D3D11_MAPPED_SUBRESOURCE m{};check(context_->Map(up_vbo_.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&m),"Map(UP vertices)");
    std::memcpy(m.pData,data,bytes);context_->Unmap(up_vbo_.Get(),0);
    ID3D11Buffer* buffers[5]{up_vbo_.Get()};UINT strides[5]{stride},offsets[5]{};
    if(!submit_native(type,0,0,total,elements,fed,input_fix,buffers,strides,offsets,nullptr,vs->program))return false;
    if(!replaying_)triangles_drawn+=count;
    return true;
}
// The rest of a GPU-vertex draw: unfed inputs read the default (0,0,0,1) buffer, the program's
// vertex shader and input layout, the D3D9 state, the constants; indexed when `index` is set.
bool D3D11D3D9Device::submit_native(std::uint32_t type,std::int32_t base,std::uint32_t start,std::size_t total,
    D3D11_INPUT_ELEMENT_DESC* elements,const bool* fed,const std::int32_t* input_fix,ID3D11Buffer** buffers,UINT* strides,UINT* offsets,
    ID3D11Buffer* index,const platform::PcShaderProgram& program){
    for(unsigned r=0;r<16;++r)if(!fed[r])elements[r]={"ATTR",r,DXGI_FORMAT_R32G32B32A32_FLOAT,4,0,D3D11_INPUT_PER_VERTEX_DATA,0};
    buffers[4]=default_input_.Get();strides[4]=0;
    ID3D11VertexShader* shader;
    if(auto it=vs_by_handle_.find(vertex_shader);it!=vs_by_handle_.end()&&native_signature_)shader=it->second;
    else{
        ComPtr<ID3DBlob> code;shader=vertex_program(program,native_signature_?nullptr:&code);
        if(!native_signature_){
            if(!code)return false;   // compiled before without its bytecode kept (cannot happen: the first program keeps it)
            native_signature_=code;
        }
        vs_by_handle_[vertex_shader]=shader;
    }
    layout_key_.clear();
    for(unsigned r=0;r<16;++r){const auto& e=elements[r];const std::uint32_t v[4]{std::uint32_t(e.Format),e.InputSlot,e.AlignedByteOffset,e.SemanticIndex};layout_key_.append(reinterpret_cast<const char*>(v),sizeof v);}
    ID3D11InputLayout* layout=last_layout_;
    if(!layout||layout_key_!=last_layout_key_){
        auto& l=native_layouts_[layout_key_];
        if(!l)check(device_->CreateInputLayout(elements,16,native_signature_->GetBufferPointer(),native_signature_->GetBufferSize(),&l),"CreateInputLayout(native)");
        layout=last_layout_=l.Get();last_layout_key_=layout_key_;
    }
    pretransformed_=false;batch_rhw_=false;
    bind_target();apply_state();bind_textures();bind_pixel();
    auto upload=[&](ID3D11Buffer* buffer,const void* data,std::size_t bytes,std::uint8_t* last,bool& valid,const char* what){
        if(valid&&std::memcmp(last,data,bytes)==0)return;
        D3D11_MAPPED_SUBRESOURCE m{};check(context_->Map(buffer,0,D3D11_MAP_WRITE_DISCARD,0,&m),what);
        std::memcpy(m.pData,data,bytes);context_->Unmap(buffer,0);std::memcpy(last,data,bytes);valid=true;};
    // The vertex constants when the game changed one since the last upload (the state's dirty range,
    // registers whose value changed, as the Switch device's push): no 4 KB comparison and copy per draw.
    if(!vs_uploaded_valid_||vs_dirty_hi>vs_dirty_lo){
        D3D11_MAPPED_SUBRESOURCE m{};check(context_->Map(vs_constants_.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&m),"Map(vertex constants)");
        std::memcpy(m.pData,vs_constants.data(),256*16);context_->Unmap(vs_constants_.Get(),0);
        vs_uploaded_valid_=true;vs_dirty_lo=256u;vs_dirty_hi=0u;}
    // D3D9 pixel centres, as raster(): x + w/width, y - w/height (clip_fix in vs_native).
    const float fix[4]{1.f/soft_viewport_.w,1.f/soft_viewport_.h,0,0};
    upload(vs_fix_.Get(),fix,16,fix_uploaded_.data(),fix_valid_,"Map(clip fix)");
    upload(vs_input_fix_.Get(),input_fix,16,input_fix_uploaded_.data(),input_fix_valid_,"Map(input fix)");   // 4 ints
    if(!bound_.vs_buffers){ID3D11Buffer* vs_buffers[4]{vs_constants_.Get(),nullptr,vs_fix_.Get(),vs_input_fix_.Get()};context_->VSSetConstantBuffers(0,4,vs_buffers);bound_.vs_buffers=true;}
    if(bound_.layout!=layout){context_->IASetInputLayout(layout);bound_.layout=layout;}
    if(!bound_.streams||std::memcmp(buffers,bound_.vb,sizeof bound_.vb)!=0||std::memcmp(strides,bound_.strides,sizeof bound_.strides)!=0||std::memcmp(offsets,bound_.offsets,sizeof bound_.offsets)!=0){
        context_->IASetVertexBuffers(0,5,buffers,strides,offsets);
        std::memcpy(bound_.vb,buffers,sizeof bound_.vb);std::memcpy(bound_.strides,strides,sizeof bound_.strides);std::memcpy(bound_.offsets,offsets,sizeof bound_.offsets);bound_.streams=true;}
    if(index&&bound_.ib!=index){context_->IASetIndexBuffer(index,DXGI_FORMAT_R16_UINT,0);bound_.ib=index;}
    const int topology=int(type==5?D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP:D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    if(bound_.topology!=topology){context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY(topology));bound_.topology=topology;}
    if(bound_.vs!=shader){context_->VSSetShader(shader,nullptr,0);bound_.vs=shader;}
    if(replaying_)return true;   // catalogue warm-up: the shaders and layout only, nothing drawn or counted
    if(index)context_->DrawIndexed(UINT(total),start,base);else context_->Draw(UINT(total),0);
    ++frame_draws_;frame_vertices_+=unsigned(total);++native_draws;
    return true;
}
}
