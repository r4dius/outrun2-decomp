#include "platform/diagnostic_wireframe.hpp"
#include "platform/gameplay_diagnostics.hpp"
#include "d3d12_d3d9.hpp"
#include "platform/glow_capture.hpp"
#include "system/port_fault.hpp"
#include "pc_hlsl_shaders.hpp"
#include "render/d3d11/fxaa_hlsl.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/fsr_motion.hpp"
#include "render/hlsl_cache.hpp"
#include "system/dev_hooks.hpp"
#include <algorithm>
#include <memory>
#include <cfloat>
#include <chrono>
#include <unordered_map>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
namespace outrun::render {
using namespace platform::d3d9;
using namespace d3d12;
namespace {
constexpr unsigned KTexture=5,KSurface=6;
constexpr DXGI_FORMAT ColourFormat=DXGI_FORMAT_R8G8B8A8_UNORM,DepthFormat=DXGI_FORMAT_D24_UNORM_S8_UINT;
// D3D9 and D3D12 share the numbering of comparison functions, stencil
// operations, blend factors 1..11 and 14 / 15 (BLENDFACTOR, the glare blur),
// blend operations and address modes (as D3D11).
D3D12_COMPARISON_FUNC comparison(unsigned f){return D3D12_COMPARISON_FUNC(std::clamp(f,1u,8u));}
D3D12_STENCIL_OP stencil_op(unsigned v){return D3D12_STENCIL_OP(v>=1&&v<=8?v:1u);}
D3D12_BLEND blend_factor(unsigned v){return v==0?D3D12_BLEND_ONE:v==14u||v==15u?D3D12_BLEND(v):D3D12_BLEND(std::min(v,11u));}
D3D12_BLEND alpha_factor(unsigned v){
    switch(blend_factor(v)){case D3D12_BLEND_SRC_COLOR:return D3D12_BLEND_SRC_ALPHA;case D3D12_BLEND_INV_SRC_COLOR:return D3D12_BLEND_INV_SRC_ALPHA;
    case D3D12_BLEND_DEST_COLOR:return D3D12_BLEND_DEST_ALPHA;case D3D12_BLEND_INV_DEST_COLOR:return D3D12_BLEND_INV_DEST_ALPHA;default:return blend_factor(v);}
}
D3D12_BLEND_OP blend_op(unsigned v){return D3D12_BLEND_OP(v>=1&&v<=5?v:1u);}
D3D12_TEXTURE_ADDRESS_MODE address(unsigned v){return D3D12_TEXTURE_ADDRESS_MODE(v>=1&&v<=5?v:1u);}
template<class T> void append(std::string& key,const T& d){key.append(reinterpret_cast<const char*>(&d),sizeof d);}
// Specialise the recovered vertex instruction sequence (the P words), as the D3D11 device.
std::string vertex_source(const platform::PcShaderProgram& program,bool temporal){
    std::string source=temporal?hlsl::vs_native_fsr:hlsl::vs_native;
    const std::string declaration=temporal?"float4 C[512];float4 P[4];":"float4 C[256];float4 P[4];";
    const auto at=source.find(declaration);if(at==std::string::npos)throw std::runtime_error("VS constant layout mismatch");
    source.replace(at,declaration.size(),temporal?"float4 C[512];float4 unused_P[4];":"float4 C[256];float4 unused_P[4];");
    std::string fixed="static const float4 P[4]={";
    for(unsigned row=0;row<4;++row){if(row)fixed+=",";fixed+="float4(";
        for(unsigned col=0;col<4;++col){if(col)fixed+=",";const auto k=row*4+col;fixed+=k<program.blobs.size()?std::to_string(program.blobs[k]):"-1";}fixed+=")";}
    fixed+="};\n";
    source.insert(source.find("cbuffer VsConstants"),fixed);
    return source;
}
// The recovered pixel instruction sequence fixed in the shader, leaving material, constants
// and textures dynamic (as the D3D11 and PS5 GL devices do).
std::string pixel_source(unsigned kind,const platform::PcShaderProgram& program,bool sample,bool temporal){
    if(program.blobs.size()>16)throw std::runtime_error("PS program exceeds 16 blobs");
    std::string source=kind==1?(temporal?hlsl::ps11_fsr:sample?hlsl::ps11_ss:hlsl::ps11):(temporal?hlsl::ps14_fsr:sample?hlsl::ps14_ss:hlsl::ps14);
    const std::string declaration="int4 program[4];int4 info;";
    const auto at=source.find(declaration);if(at==std::string::npos)throw std::runtime_error("PS constant layout mismatch");
    source.replace(at,declaration.size(),"int4 unused_program[4];int4 unused_info;");
    const auto insert=source.find('\n',source.find("cbuffer PsProgram"))+1;
    std::string fixed="static const int4 program[4]={";
    for(unsigned row=0;row<4;++row){if(row)fixed+=",";fixed+="int4(";
        for(unsigned col=0;col<4;++col){if(col)fixed+=",";const auto k=row*4+col;fixed+=k<program.blobs.size()?std::to_string(program.blobs[k]):"-1";}fixed+=")";}
    fixed+="};static const int4 info=int4("+std::to_string(program.blobs.size())+",0,0,0);\n";
    source.insert(insert,fixed);
    return source;
}
void colour(std::uint32_t c,float* out){out[0]=float((c>>16)&255)/255;out[1]=float((c>>8)&255)/255;out[2]=float(c&255)/255;out[3]=float(c>>24)/255;}
constexpr const char* BlitShader=R"(
Texture2D image:register(t0);SamplerState smp:register(s0);
void vs_main(uint id:SV_VertexID,out float4 p:SV_Position,out float2 uv:TEXCOORD0){uv=float2(float((id<<1)&2),float(id&2));p=float4(uv*float2(2.0,-2.0)+float2(-1.0,1.0),0.0,1.0);}
float4 ps_main(float4 p:SV_Position,float2 uv:TEXCOORD0):SV_Target{return image.SampleLevel(smp,uv,0);}
)";
D3D12_RESOURCE_DESC texture_desc(unsigned w,unsigned h,unsigned levels,unsigned layers,DXGI_FORMAT format,unsigned samples,D3D12_RESOURCE_FLAGS flags){
    D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;d.Width=w;d.Height=h;d.DepthOrArraySize=UINT16(layers);d.MipLevels=UINT16(levels);
    d.Format=format;d.SampleDesc.Count=samples;d.Flags=flags;return d;
}
std::unique_ptr<View> make_view(DescriptorPool& pool){auto v=std::make_unique<View>();v->pool=&pool;v->slot=pool.allocate();return v;}
std::unique_ptr<View> colour_rtv(Image& image,const D3D12_RENDER_TARGET_VIEW_DESC* desc){
    auto& g=Graphics::get();auto v=make_view(g.rtv_pool);g.device()->CreateRenderTargetView(image.resource.Get(),desc,v->handle());return v;
}
std::unique_ptr<View> depth_dsv(Image& image){
    auto& g=Graphics::get();auto v=make_view(g.dsv_pool);g.device()->CreateDepthStencilView(image.resource.Get(),nullptr,v->handle());return v;
}
// The CPU vertex path's layout (PcSoftD3D9Device::Vertex): position, two colours, eight texture coordinates and fog.
const D3D12_INPUT_ELEMENT_DESC* ffp_elements(){
    static D3D12_INPUT_ELEMENT_DESC e[12]{};
    if(!e[0].SemanticName)for(unsigned a=0;a<12;++a){
        e[a].SemanticName=a==0?"POSITION":a<3?"COLOR":"TEXCOORD";e[a].SemanticIndex=a==0?0:a<3?a-1:a-3;
        e[a].Format=a==11?DXGI_FORMAT_R32_FLOAT:DXGI_FORMAT_R32G32B32A32_FLOAT;e[a].AlignedByteOffset=UINT(a*4*sizeof(float));
        e[a].InputSlotClass=D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;}
    return e;
}
}
D3D12D3D9Device::D3D12D3D9Device(unsigned w,unsigned h):PcSoftD3D9Device(w,h,RasterStorage::Gpu){
    static_assert(offsetof(Vertex,fog)==11*4*sizeof(float),"vertex layout");
    vertex_=compile(hlsl::ffp,"vs_main","vs_5_0");ffp_=compile(hlsl::ffp,"ps_main","ps_5_0");
    try{ffp_ss_=compile(hlsl::ffp_ss,"ps_main","ps_5_0");ss_ready_=true;}   // transparency_supersampling
    catch(const std::exception& e){OR2_PORT_FAULT();std::fprintf(stderr,"[transparency] per-sample shaders unavailable (%s): transparency_supersampling off\n",e.what());}
    fxaa_vertex_=compile(hlsl::fxaa,"vs_main","vs_5_0");fxaa_pixel_=compile(hlsl::fxaa,"ps_main","ps_5_0");
    blit_vertex_=compile(BlitShader,"vs_main","vs_5_0");blit_pixel_=compile(BlitShader,"ps_main","ps_5_0");
    {auto& g=Graphics::get();g.set_warming(true);fullscreen_pipeline(fxaa_vertex_,fxaa_pixel_,"fxaa");fullscreen_pipeline(blit_vertex_,blit_pixel_,"blit");g.set_warming(false);}
    allocate_back(w,h);
    // The (0,0,0,1) a D3D9 vertex program reads from an input no stream feeds.
    const float unit[4]{0,0,0,1};
    default_input_=Graphics::get().buffer(unit,sizeof unit,D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
}
D3D12D3D9Device::~D3D12D3D9Device(){}
void D3D12D3D9Device::allocate_back(unsigned w,unsigned h){
    if(!w||!h||w>16384||h>16384)throw std::runtime_error("invalid GPU back buffer size");
    auto& g=Graphics::get();
    msaa_rtv_.reset();msaa_dsv_.reset();msaa_colour_.reset();msaa_depth_.reset();msaa_samples_=0;fxaa_copy_.reset();
    D3D12_CLEAR_VALUE cc{};cc.Format=ColourFormat;cc.Color[3]=1;
    back_colour_=g.texture(texture_desc(w,h,1,1,ColourFormat,1,D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET),D3D12_RESOURCE_STATE_RENDER_TARGET,&cc);
    back_rtv_=colour_rtv(*back_colour_,nullptr);
    D3D12_CLEAR_VALUE dc{};dc.Format=DepthFormat;dc.DepthStencil={1.f,0};
    back_depth_=g.texture(texture_desc(w,h,1,1,DepthFormat,1,D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL|D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE),
                          D3D12_RESOURCE_STATE_DEPTH_WRITE,&dc,false);
    back_dsv_=depth_dsv(*back_depth_);
    back_w_=w;back_h_=h;
}
void D3D12D3D9Device::resize_back_buffer(unsigned w,unsigned h){if(w!=back_w_||h!=back_h_)allocate_back(w,h);}
void D3D12D3D9Device::ensure_msaa(){
    if(msaa_samples_==msaa_&&msaa_rtv_)return;
    auto& g=Graphics::get();
    D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS q{ColourFormat,msaa_,D3D12_MULTISAMPLE_QUALITY_LEVELS_FLAG_NONE,0};
    check(g.device()->CheckFeatureSupport(D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS,&q,sizeof q),"CheckFeatureSupport(MSAA)");
    if(!q.NumQualityLevels)throw std::runtime_error("GPU lacks this MSAA sample count");
    D3D12_CLEAR_VALUE cc{};cc.Format=ColourFormat;cc.Color[3]=1;
    msaa_colour_=g.texture(texture_desc(back_w_,back_h_,1,1,ColourFormat,msaa_,D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET),D3D12_RESOURCE_STATE_RENDER_TARGET,&cc,false);
    msaa_rtv_=colour_rtv(*msaa_colour_,nullptr);
    D3D12_CLEAR_VALUE dc{};dc.Format=DepthFormat;dc.DepthStencil={1.f,0};
    msaa_depth_=g.texture(texture_desc(back_w_,back_h_,1,1,DepthFormat,msaa_,D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL|D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE),
                          D3D12_RESOURCE_STATE_DEPTH_WRITE,&dc,false);
    msaa_dsv_=depth_dsv(*msaa_depth_);
    msaa_samples_=msaa_;
}
float D3D12D3D9Device::diagnostic_side()const{
    if(!back_h_)return 0.f;
    const float side=(float(back_w_)*float(back_height_)/float(back_h_)-float(back_width_))*.5f;return side>0.f?side:0.f;
}
float D3D12D3D9Device::ui_side()const{
    if(enhancements::ui_layer_full_frame())return diagnostic_side();
    if(!ui_full_||!ui_draw()||soft_viewport_.x!=0||soft_viewport_.w!=float(back_width_)||!back_h_)return 0;
    const float s=(float(back_w_)*float(back_height_)/float(back_h_)-float(back_width_))*0.5f;
    return s>0?s:0;
}
void D3D12D3D9Device::fullscreen(const Blob& vs,const Blob& ps,const char* name,Image& source,D3D12_CPU_DESCRIPTOR_HANDLE rtv,Image& dst,unsigned dst_sub,unsigned w,unsigned h,bool linear,bool arcade_glow){
    auto& g=Graphics::get();auto* l=g.list();
    const auto srv=source.srv_handle();const auto table=g.views(&srv,1);
    g.transition(source,~0u,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);g.transition(dst,dst_sub,D3D12_RESOURCE_STATE_RENDER_TARGET);
    l->OMSetRenderTargets(1,&rtv,FALSE,nullptr);
    D3D12_VIEWPORT vp{0,0,float(w),float(h),0,1};
    if(arcade_glow){
        const auto uv=platform::ArcadeGlowReduce;
        vp.Width/=uv.width;vp.Height/=uv.height;
        vp.TopLeftX=-uv.x*vp.Width;vp.TopLeftY=-uv.y*vp.Height;
    }
    l->RSSetViewports(1,&vp);
    const D3D12_RECT all{0,0,LONG(w),LONG(h)};l->RSSetScissorRects(1,&all);
    l->SetPipelineState(fullscreen_pipeline(vs,ps,name));
    for(unsigned p=VsC0;p<=PsC3;++p)l->SetGraphicsRootConstantBufferView(p,g.zero_constants());
    l->SetGraphicsRootDescriptorTable(RootViews,table);l->SetGraphicsRootDescriptorTable(RootSamplers,linear?g.sampler_linear():g.sampler_point());
    l->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);l->DrawInstanced(3,1,0,0);
    invalidate_bound();
}
// The pipeline of a full-screen pass (blit: the glare copies of StretchRect; fxaa), also built
// once when the device starts, so the first glare frame of a race builds none.
ID3D12PipelineState* D3D12D3D9Device::fullscreen_pipeline(const Blob& vs,const Blob& ps,const char* name){
    auto& g=Graphics::get();
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d{};d.pRootSignature=g.root();
    d.VS={vs->GetBufferPointer(),vs->GetBufferSize()};d.PS={ps->GetBufferPointer(),ps->GetBufferSize()};
    d.BlendState.RenderTarget[0].RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;d.BlendState.RenderTarget[0].LogicOp=D3D12_LOGIC_OP_NOOP;
    d.BlendState.RenderTarget[0].SrcBlend=d.BlendState.RenderTarget[0].SrcBlendAlpha=D3D12_BLEND_ONE;
    d.BlendState.RenderTarget[0].DestBlend=d.BlendState.RenderTarget[0].DestBlendAlpha=D3D12_BLEND_ZERO;
    d.BlendState.RenderTarget[0].BlendOp=d.BlendState.RenderTarget[0].BlendOpAlpha=D3D12_BLEND_OP_ADD;
    d.SampleMask=~0u;d.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;d.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;d.RasterizerState.DepthClipEnable=TRUE;
    d.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;d.NumRenderTargets=1;d.RTVFormats[0]=ColourFormat;d.SampleDesc.Count=1;
    return g.pipeline(std::string("device/")+name,d);
}
#include "d3d12_temporal.inc"
void D3D12D3D9Device::finish_scene(){
    invalidate_bound();   // resolves, FXAA, the upscalers record their own state
    if(colour_target_==BackBuffer)layer_2d_=true;   // the 2D layer (42D710): the 4:3 / full-width UI placement from here
    if(scene_finished_||count_only||colour_target_!=BackBuffer)return;
    auto& g=Graphics::get();auto* l=g.list();
    if(temporal_&&temporal_->active){scene_finished_=true;finish_temporal();return;}   // the upscaled scene in the back buffer
    if(msaa_live_){   // resolve into the back buffer, whose depth/stencil is cleared for the 2D layer
        msaa_live_=false;scene_finished_=true;
        g.transition(*msaa_colour_,~0u,D3D12_RESOURCE_STATE_RESOLVE_SOURCE);g.transition(*back_colour_,~0u,D3D12_RESOURCE_STATE_RESOLVE_DEST);
        l->ResolveSubresource(back_colour_->resource.Get(),0,msaa_colour_->resource.Get(),0,ColourFormat);
        g.transition(*back_depth_,~0u,D3D12_RESOURCE_STATE_DEPTH_WRITE);
        l->ClearDepthStencilView(back_dsv_->handle(),D3D12_CLEAR_FLAG_DEPTH|D3D12_CLEAR_FLAG_STENCIL,1.f,0,0,nullptr);
        ++msaa_resolves;return;
    }
    if(!fxaa_)return;
    scene_finished_=true;
    if(!fxaa_copy_)fxaa_copy_=g.texture(texture_desc(back_w_,back_h_,1,1,ColourFormat,1,D3D12_RESOURCE_FLAG_NONE),D3D12_RESOURCE_STATE_COPY_DEST);
    g.transition(*back_colour_,~0u,D3D12_RESOURCE_STATE_COPY_SOURCE);g.transition(*fxaa_copy_,~0u,D3D12_RESOURCE_STATE_COPY_DEST);
    l->CopyResource(fxaa_copy_->resource.Get(),back_colour_->resource.Get());
    fullscreen(fxaa_vertex_,fxaa_pixel_,"fxaa",*fxaa_copy_,back_rtv_->handle(),*back_colour_,0,back_w_,back_h_,true);
    ++fxaa_passes;
}
void D3D12D3D9Device::stretch_rect(std::uint32_t src,const std::int32_t* src_rect,std::uint32_t dst,const std::int32_t* dst_rect,std::uint32_t filter){
    if(count_only||src==dst)return;
    if(src_rect||dst_rect){errors.push_back("StretchRect: rectangles are not supported");return;}
    auto& g=Graphics::get();
    Image* in=nullptr;
    if(src==BackBuffer){
        // The scene as drawn so far: the temporal colour, or the multisampled
        // image resolved into the back buffer (finish_scene resolves it again).
        if(temporal_live())in=temporal_->colour.get();
        else{
            if(msaa_live_){g.transition(*msaa_colour_,~0u,D3D12_RESOURCE_STATE_RESOLVE_SOURCE);g.transition(*back_colour_,~0u,D3D12_RESOURCE_STATE_RESOLVE_DEST);
                g.list()->ResolveSubresource(back_colour_->resource.Get(),0,msaa_colour_->resource.Get(),0,ColourFormat);}
            in=back_colour_.get();
        }
    }else{
        auto* s=object(src);auto* t=s&&s->kind==KSurface&&s->parent?texture(s->parent):nullptr;
        if(!t||t->image->cube||s->level||s->face){errors.push_back("StretchRect: unsupported source surface");return;}
        in=t->image.get();
    }
    unsigned w=back_w_,h=back_h_;
    if(dst!=BackBuffer){auto* s=object(dst);if(!s||s->kind!=KSurface||!s->parent){errors.push_back("StretchRect: not a colour surface");return;}w=s->width;h=s->height;}
    Image* out=back_colour_.get();D3D12_CPU_DESCRIPTOR_HANDLE rtv=back_rtv_->handle();unsigned sub=0;
    if(dst!=BackBuffer){
        const auto saved=colour_target_;const bool msaa=msaa_live_;
        colour_target_=dst;msaa_live_=false;Target t;
        try{t=target();}catch(...){colour_target_=saved;msaa_live_=msaa;throw;}
        colour_target_=saved;msaa_live_=msaa;out=t.colour[0];rtv=t.rtv[0];sub=t.colour_sub;
    }
    const bool arcade=filter==platform::ArcadeGlowFilter;
    fullscreen(blit_vertex_,blit_pixel_,"blit",*in,rtv,*out,sub,w,h,filter==2u||arcade,arcade);
}
void D3D12D3D9Device::query_issue(std::uint32_t handle,std::uint32_t flags){
    PcSoftD3D9Device::query_issue(handle,flags);   // the handle's bookkeeping
    if(count_only)return;
    flush();   // the draws so far belong before BEGIN / END
    auto& g=d3d12::Graphics::get();auto& q=game_queries_[handle];
    if(flags&2u){if(q.active)g.game_query_end(q.q);q.q=g.game_query_begin();q.active=true;q.issued=true;q.ready=false;}   // D3DISSUE_BEGIN
    if((flags&1u)&&q.active){g.game_query_end(q.q);q.active=false;}                                                    // D3DISSUE_END
}
std::uint32_t D3D12D3D9Device::query_get_data(std::uint32_t handle,std::uint32_t& samples){
    if(count_only)return PcSoftD3D9Device::query_get_data(handle,samples);
    samples=0;
    const auto it=game_queries_.find(handle);
    if(it==game_queries_.end()||!it->second.issued)return PcSoftD3D9Device::query_get_data(handle,samples);   // never issued: done, 0
    auto& q=it->second;
    if(q.active)return 1u;
    if(!q.ready){
        std::uint64_t passed=0;
        // Port (development, OR2_HOST_FIXEDCLOCK lockstep runs): the answer at the first poll (the
        // draws so far submitted and waited for), so the result does not depend on the GPU's timing.
        if(platform::dev_hooks().fixed_clock&&d3d12::Graphics::get().game_query_read(q.q,passed)==d3d12::Graphics::QueryRead::Pending)
            d3d12::Graphics::get().flush_wait();
        switch(d3d12::Graphics::get().game_query_read(q.q,passed)){
        case d3d12::Graphics::QueryRead::Pending:return 1u;   // S_FALSE while in flight
        case d3d12::Graphics::QueryRead::Ready:q.result=std::uint32_t(std::min<std::uint64_t>(passed,0xffffffffu));break;
        case d3d12::Graphics::QueryRead::Lost:q.result=0;break;   // no slot this frame, or read too late
        }
        q.ready=true;
    }
    samples=q.result;return 0u;
}
double D3D12D3D9Device::occlusion_sample_density(){
    if(count_only||colour_target_!=BackBuffer||!back_width_||!back_height_)return 1.0;
    return double(back_w_)*back_h_*(msaa_live_?msaa_:1u)/(double(back_width_)*back_height_);
}
void D3D12D3D9Device::begin_frame(){
    invalidate_bound();   // the display composed the last frame on the same list
    scene_finished_=false;layer_2d_=false;
    if(!count_only)begin_temporal();
    msaa_live_=msaa_>1&&!count_only&&!(temporal_&&temporal_->active);
    if(msaa_live_)ensure_msaa();
    gpu_frame_=!count_only;
    if(gpu_frame_)Graphics::get().begin_gpu_frame();
}
void D3D12D3D9Device::end_frame(){
    // No 2D layer this frame: the multisampled or temporal scene still goes to the back buffer.
    if(msaa_live_||(temporal_&&temporal_->active&&!scene_finished_)){const auto saved=colour_target_;colour_target_=BackBuffer;finish_scene();colour_target_=saved;}
    auto& g=Graphics::get();
    if(gpu_frame_){g.end_gpu_frame();gpu_frame_=false;}
    pixels_shaded+=g.take_pixels();
    // Development: OR2_D3D12_DRAW_STATS=1 logs the draws of every 60th frame.
    static const bool stats=env("DRAW_STATS")!=nullptr;static unsigned frame=0;
    if(stats&&(frame++%60u)==0u)std::fprintf(stdout,"D3D12 frame %u: draws=%u vertices=%u native=%u temporal=%u viewport=%.0fx%.0f\n",
        frame,frame_draws_,frame_vertices_,native_draws,temporal_frames,soft_viewport_.w,soft_viewport_.h);
    frame_draws_=frame_vertices_=0;
}
void D3D12D3D9Device::check_generation(){
    const auto generation=Graphics::get().generation();
    if(bound_.generation!=generation){bound_=Bound{};bound_.generation=generation;}
}
D3D12_GPU_VIRTUAL_ADDRESS D3D12D3D9Device::constants(ConstantMemo& m,const void* data,std::size_t bytes,std::size_t reserve){
    auto& g=Graphics::get();
    if(m.generation==g.generation()&&m.bytes.size()==bytes&&std::memcmp(m.bytes.data(),data,bytes)==0)return m.va;
    m.va=reserve?g.constants(data,bytes,reserve):g.constants(data,bytes);
    m.bytes.assign(static_cast<const std::uint8_t*>(data),static_cast<const std::uint8_t*>(data)+bytes);m.generation=g.generation();
    return m.va;
}
// The game creates its shaders while a course loads: their HLSL starts compiling in the
// background now (render/hlsl_cache), plain and temporal, so the first draw does not wait.
// Port (R98): behind the relay, later in the frame's margin (make_shader_resident).
std::uint32_t D3D12D3D9Device::create_vertex_shader(const std::uint32_t* tokens){
    const auto h=PcSoftD3D9Device::create_vertex_shader(tokens);
    if(!shader_prefetch_later)(void)make_shader_resident(h);
    return h;
}
std::uint32_t D3D12D3D9Device::create_pixel_shader(const std::uint32_t* tokens){
    const auto h=PcSoftD3D9Device::create_pixel_shader(tokens);
    if(!shader_prefetch_later)(void)make_shader_resident(h);
    return h;
}
bool D3D12D3D9Device::make_shader_resident(std::uint32_t h){
    const auto* o=object(h);if(!o||o->program.blobs.size()>16)return false;
    if(o->kind==3){
        for(const bool temporal:{false,true})
            try{hlsl_cache::prefetch(vertex_source(o->program,temporal),"pc_shader","vs_native","vs_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3);}catch(const std::exception&){OR2_PORT_FAULT();}
        return true;
    }
    if(o->kind!=4)return false;
    const unsigned kind=o->program.version==0xffff0101u?1:2;
    for(const bool temporal:{false,true})
        try{hlsl_cache::prefetch(pixel_source(kind,o->program,false,temporal),"pc_shader","ps_main","ps_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3);}catch(const std::exception&){OR2_PORT_FAULT();}
    return true;
}
// Port: shader catalogue (pc_soft_d3d9.hpp): a created program of the list queued at launch with
// every variant its draws may use (temporal scene, transparency-supersampling pixel variant).
void D3D12D3D9Device::catalogue_prepare_program(std::uint32_t h){
    const auto* o=object(h);if(!o||o->program.blobs.size()>16)return;
    for(const bool temporal:{false,true}){
        if(o->kind==3)hlsl_cache::prefetch(vertex_source(o->program,temporal),"pc_shader","vs_native","vs_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3);
        else if(o->kind==4){const unsigned kind=o->program.version==0xffff0101u?1:2;
            for(const bool sample:{false,true})hlsl_cache::prefetch(pixel_source(kind,o->program,sample,temporal),"pc_shader","ps_main","ps_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3);}
    }
}
namespace {
// Graphics::prepare keys: this device's handles (one device at a time; a new one starts over).
std::uint64_t prepare_key(const void* device,std::uint32_t handle){return (std::uint64_t(reinterpret_cast<std::uintptr_t>(device))<<24)^handle;}
}
namespace {
bool rgba_textures(){static const bool on=env("RGBA_TEXTURES")!=nullptr;return on;}
DXGI_FORMAT block_format(platform::PcDdsTexture::Format f){
    using F=platform::PcDdsTexture::Format;
    return f==F::bc1?DXGI_FORMAT_BC1_UNORM:f==F::bc2?DXGI_FORMAT_BC2_UNORM:f==F::bc3?DXGI_FORMAT_BC3_UNORM:DXGI_FORMAT_UNKNOWN;
}
}
// Port: file textures in BC1..BC3 go to the GPU as their blocks, as on the PC's D3D9 device: no RGBA8
// copy decoded on the CPU and four (BC2 / 3) or eight (BC1) times less memory (the Vulkan device's
// keep_compressed). The top level in whole blocks. CPU paths that read the texels make the copy then
// (ensure_rgba). OR2_D3D12_RGBA_TEXTURES=1: the RGBA8 copies as before (A/B).
bool D3D12D3D9Device::keep_compressed(const platform::PcDdsTexture& t)const{
    if(rgba_textures()||count_only||hash_draws||block_format(t.format)==DXGI_FORMAT_UNKNOWN)return false;
    return t.width&&t.height&&t.width%4u==0u&&t.height%4u==0u;
}
D3D12_RESOURCE_DESC D3D12D3D9Device::texture_resource_desc(const Object& o)const{
    const unsigned levels=std::max(1u,o.texture.levels);const auto& top=o.texture.faces[0][0];
    if(o.rgba.empty()&&keep_compressed(o.texture))   // the file's blocks: sampled only
        return texture_desc(top.width,top.height,levels,o.texture.cube?6:1,block_format(o.texture.format),1,D3D12_RESOURCE_FLAG_NONE);
    return texture_desc(top.width,top.height,levels,o.texture.cube?6:1,ColourFormat,1,D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET);
}
std::uint32_t D3D12D3D9Device::create_texture_from_file(const platform::PcTextureFileRequest& request){
    const auto h=PcSoftD3D9Device::create_texture_from_file(request);
    if(const auto* o=object(h);o&&o->kind==KTexture&&!count_only&&!o->texture.faces.empty()&&!o->texture.faces[0].empty())
        Graphics::get().prepare(prepare_key(this,h),texture_resource_desc(*o),D3D12_RESOURCE_STATE_COPY_DEST);
    return h;
}
// Textures created empty (render targets, the cube, CPU-written ones): their resource made ahead by the
// preparing thread too, so their first bind does not create it.
std::uint32_t D3D12D3D9Device::create_texture(std::uint32_t w,std::uint32_t h,std::uint32_t levels,std::uint32_t usage,std::uint32_t format,std::uint32_t pool){
    const auto t=PcSoftD3D9Device::create_texture(w,h,levels,usage,format,pool);
    if(const auto* o=object(t);o&&o->kind==KTexture&&!count_only&&!o->texture.faces.empty()&&!o->texture.faces[0].empty())
        Graphics::get().prepare(prepare_key(this,t),texture_resource_desc(*o),D3D12_RESOURCE_STATE_COPY_DEST);
    return t;
}
std::uint32_t D3D12D3D9Device::create_cube_texture(std::uint32_t edge,std::uint32_t levels,std::uint32_t usage,std::uint32_t format,std::uint32_t pool){
    const auto t=PcSoftD3D9Device::create_cube_texture(edge,levels,usage,format,pool);
    if(const auto* o=object(t);o&&o->kind==KTexture&&!count_only&&!o->texture.faces.empty()&&!o->texture.faces[0].empty())
        Graphics::get().prepare(prepare_key(this,t),texture_resource_desc(*o),D3D12_RESOURCE_STATE_COPY_DEST);
    return t;
}
std::uint32_t D3D12D3D9Device::create_vertex_buffer(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e){
    const auto h=PcSoftD3D9Device::create_vertex_buffer(a,b,c,e);
    if(const auto* o=object(h);o&&!o->bytes.empty()&&!count_only)Graphics::get().prepare(prepare_key(this,h),Graphics::buffer_resource_desc(o->bytes.size()),D3D12_RESOURCE_STATE_COPY_DEST);
    return h;
}
std::uint32_t D3D12D3D9Device::create_index_buffer(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e){
    const auto h=PcSoftD3D9Device::create_index_buffer(a,b,c,e);
    if(const auto* o=object(h);o&&!o->bytes.empty()&&!count_only)Graphics::get().prepare(prepare_key(this,h),Graphics::buffer_resource_desc(o->bytes.size()),D3D12_RESOURCE_STATE_COPY_DEST);
    return h;
}
bool D3D12D3D9Device::texture_resident_ready(std::uint32_t handle){return !Graphics::get().prepare_pending(prepare_key(this,handle));}
bool D3D12D3D9Device::make_texture_resident(std::uint32_t handle){
    const auto* o=object(handle);
    if(!o||o->kind!=KTexture||count_only||o->texture.faces.empty()||o->texture.faces[0].empty()||o->texture.faces[0][0].data.empty())return false;
    return texture(handle)!=nullptr;
}
D3D12D3D9Device::Texture* D3D12D3D9Device::texture(std::uint32_t handle){
    auto* o=object(handle);if(!o||o->kind!=KTexture)return nullptr;
    if(auto it=textures_.find(handle);it!=textures_.end())return &it->second;
    auto& g=Graphics::get();
    if(o->rgba.empty()&&!keep_compressed(o->texture))ensure_rgba(o);
    const bool cube=o->texture.cube;const unsigned levels=std::max(1u,o->texture.levels);
    Texture t{};t.compressed=o->rgba.empty();
    const auto desc=texture_resource_desc(*o);
    t.image=g.texture(desc,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,true,cube,g.prepared(prepare_key(this,handle),desc));
    if(t.compressed){
        const std::size_t block=o->texture.format==platform::PcDdsTexture::Format::bc1?8u:16u;
        for(unsigned face=0;face<o->texture.faces.size();++face)for(unsigned level=0;level<o->texture.faces[face].size()&&level<levels;++level){
            const auto& l=o->texture.faces[face][level];if(l.data.empty())continue;
            g.upload_blocks(*t.image,level+face*levels,l.data.data(),std::max(1u,(l.width+3u)/4u)*block);
        }
    }else for(unsigned face=0;face<o->rgba.size();++face)for(unsigned level=0;level<o->rgba[face].size()&&level<levels;++level){
        const auto& rgba=o->rgba[face][level];if(rgba.empty())continue;
        const auto& f=o->texture.faces[face][level];
        g.upload_texture(*t.image,level+face*levels,rgba.data(),std::size_t(f.width)*4,f.width,f.height);
    }
    // Port: a file texture's RGBA8 copy is not kept once on the GPU (its file levels stay; ensure_rgba
    // makes it again for a CPU path), unless a CPU path wrote it (written_textures_).
    if(!t.compressed&&!rgba_textures()&&!o->texture.faces.empty()&&!o->texture.faces[0].empty()&&!o->texture.faces[0][0].data.empty()&&!written_textures_.count(handle))
        std::vector<std::vector<std::vector<std::uint8_t>>>().swap(o->rgba);
    return &(textures_[handle]=std::move(t));
}
D3D12D3D9Device::Texture* D3D12D3D9Device::uncompressed(std::uint32_t handle){
    auto* t=texture(handle);if(!t||!t->compressed)return t;
    written_textures_.insert(handle);
    textures_.erase(handle);   // ~Image retires the resource: the GPU may still read it this frame
    for(auto it=colour_views_.begin();it!=colour_views_.end();)it=std::uint32_t(it->first>>32)==handle?colour_views_.erase(it):std::next(it);
    bound_.table_inputs=false;bound_.inputs=false;   // the bound tables may name the image just retired
    ensure_rgba(object(handle));
    return texture(handle);
}
D3D12D3D9Device::Target D3D12D3D9Device::target(){
    Target t;
    if(colour_target_==BackBuffer){
        if(temporal_live()){   // the temporal scene: colour, motion, depth and reactivity at the render size
            auto& T=*temporal_;t.count=4;
            Image* images[4]{T.colour.get(),T.motion.get(),T.linear_depth.get(),T.reactive.get()};
            for(unsigned k=0;k<4;++k){t.rtv[k]=T.rtv[k]->handle();t.colour[k]=images[k];}
            t.width=T.render.width;t.height=T.render.height;
            if(depth_target_==DepthBuffer){t.dsv=T.dsv->handle();t.depth=T.depth.get();t.has_depth=true;}
            else if(depth_target_)throw std::runtime_error("temporal scene with a separate depth surface");
            return t;
        }
        if(msaa_live_){t.rtv[0]=msaa_rtv_->handle();t.colour[0]=msaa_colour_.get();t.samples=msaa_;}   // the multisampled scene (port enhancement)
        else{t.rtv[0]=back_rtv_->handle();t.colour[0]=back_colour_.get();}
        t.width=back_w_;t.height=back_h_;
    }else{
        auto* s=object(colour_target_);if(!s||!s->parent)throw std::runtime_error("invalid GPU colour surface");
        auto* tex=uncompressed(s->parent);if(!tex)throw std::runtime_error("GPU surface has no parent");   // a BC image cannot be a target
        const std::uint64_t k=std::uint64_t(s->parent)<<32|std::uint64_t(s->face)<<16|s->level;
        auto& v=colour_views_[k];
        if(!v){D3D12_RENDER_TARGET_VIEW_DESC d{};d.Format=ColourFormat;
            if(tex->image->cube){d.ViewDimension=D3D12_RTV_DIMENSION_TEXTURE2DARRAY;d.Texture2DArray.MipSlice=s->level;d.Texture2DArray.FirstArraySlice=s->face;d.Texture2DArray.ArraySize=1;}
            else{d.ViewDimension=D3D12_RTV_DIMENSION_TEXTURE2D;d.Texture2D.MipSlice=s->level;}
            v=colour_rtv(*tex->image,&d);}
        t.rtv[0]=v->handle();t.colour[0]=tex->image.get();t.colour_sub=s->level+s->face*tex->image->levels;
    }
    const auto handle=depth_target_;
    if(handle==DepthBuffer){
        if(colour_target_==BackBuffer&&msaa_live_){t.dsv=msaa_dsv_->handle();t.depth=msaa_depth_.get();}
        else{t.dsv=back_dsv_->handle();t.depth=back_depth_.get();}
        t.has_depth=true;
    }else if(handle){
        auto& d=depth_views_[handle];
        if(!d.image){
            auto* o=object(handle);if(!o||o->kind!=KSurface||o->parent){depth_views_.erase(handle);throw std::runtime_error("invalid GPU depth surface");}
            D3D12_CLEAR_VALUE dc{};dc.Format=DepthFormat;dc.DepthStencil={1.f,0};
            d.image=Graphics::get().texture(texture_desc(o->width,o->height,1,1,DepthFormat,1,D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL|D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE),
                                            D3D12_RESOURCE_STATE_DEPTH_WRITE,&dc,false);
            d.dsv=depth_dsv(*d.image);
        }
        t.dsv=d.dsv->handle();t.depth=d.image.get();t.has_depth=true;
    }
    if(colour_target_==BackBuffer&&msaa_live_&&handle&&handle!=DepthBuffer)throw std::runtime_error("MSAA scene with a separate depth surface");
    return t;
}
void D3D12D3D9Device::bind_target(const Target& t){
    auto& g=Graphics::get();
    for(unsigned k=0;k<t.count;++k)g.transition(*t.colour[k],k?0:t.colour_sub,D3D12_RESOURCE_STATE_RENDER_TARGET);
    if(t.has_depth)g.transition(*t.depth,0,D3D12_RESOURCE_STATE_DEPTH_WRITE);
    check_generation();
    if(bound_.targets&&bound_.rtv_count==t.count&&std::memcmp(bound_.rtv,t.rtv,sizeof(t.rtv[0])*t.count)==0&&bound_.dsv_bound==t.has_depth&&
       (!t.has_depth||bound_.dsv.ptr==t.dsv.ptr))return;
    g.list()->OMSetRenderTargets(t.count,t.rtv,FALSE,t.has_depth?&t.dsv:nullptr);
    std::memcpy(bound_.rtv,t.rtv,sizeof(t.rtv[0])*t.count);bound_.rtv_count=t.count;bound_.dsv=t.dsv;bound_.dsv_bound=t.has_depth;bound_.targets=true;
}
void D3D12D3D9Device::release(std::uint32_t handle){
    PcSoftD3D9Device::release(handle);if(object(handle))return;
    Graphics::get().forget_prepared(prepare_key(this,handle));
    textures_.erase(handle);depth_views_.erase(handle);geometry_.erase(handle);written_textures_.erase(handle);
    shader_programs_.erase(handle);shader_programs_ss_.erase(handle);shader_programs_temporal_.erase(handle);
    vs_by_handle_.erase(std::uint64_t(handle)<<1);vs_by_handle_.erase(std::uint64_t(handle)<<1|1u);bound_.table_inputs=false;
    for(auto it=colour_views_.begin();it!=colour_views_.end();)it=std::uint32_t(it->first>>32)==handle?colour_views_.erase(it):std::next(it);
}
void D3D12D3D9Device::unlock_rect(std::uint32_t handle){
    auto* s=object(handle);const auto parent=s?s->parent:0;PcSoftD3D9Device::unlock_rect(handle);
    if(!parent||!textures_.count(parent))return;
    if(textures_.at(parent).compressed){(void)uncompressed(parent);return;}   // made again from the written RGBA8 texels
    written_textures_.insert(parent);
    s=object(handle);auto* p=object(parent);auto& t=textures_.at(parent);
    Graphics::get().upload_texture(*t.image,s->level+s->face*t.image->levels,p->rgba[s->face][s->level].data(),std::size_t(s->width)*4,s->width,s->height);
}
void D3D12D3D9Device::clear(std::uint32_t flags,std::uint32_t c,float z,std::uint32_t stencil){
    if(count_only)return;
    const auto t=target();bind_target(t);auto* l=Graphics::get().list();
    if(flags&1){float rgba[4];colour(c,rgba);l->ClearRenderTargetView(t.rtv[0],rgba,0,nullptr);
        // A colour clear starts a new scene image: its motion, depth and reactivity too
        // (a depth/stencil clear between game layers keeps them, as the Vulkan device).
        for(unsigned k=1;k<t.count;++k){const float v[4]{k==2?z:0.f,0,0,0};l->ClearRenderTargetView(t.rtv[k],v,0,nullptr);}}
    if(t.has_depth&&(flags&6))
        l->ClearDepthStencilView(t.dsv,D3D12_CLEAR_FLAGS((flags&2?D3D12_CLEAR_FLAG_DEPTH:0)|(flags&4?D3D12_CLEAR_FLAG_STENCIL:0)),z,UINT8(stencil),0,nullptr);
}
void D3D12D3D9Device::raster(const Vertex* vertices,unsigned count){
    if(count<3)return;
    batch_rhw_=pretransformed_;
    const float side=pretransformed_?ui_side():0.f;
    auto push=[&](const Vertex& source){batch_.push_back(source);auto& v=batch_.back();   // adjusted in place: one copy
        if(pretransformed_){const float w=1.f/v.pos[3];v.pos[0]=(2*(v.pos[0]+.5f-(soft_viewport_.x-side))/(soft_viewport_.w+2*side)-1)*w;
            v.pos[1]=(1-2*(v.pos[1]+.5f-soft_viewport_.y)/soft_viewport_.h)*w;v.pos[2]=v.pos[2]*w;v.pos[3]=w;}
        else{v.pos[0]+=v.pos[3]/soft_viewport_.w;v.pos[1]-=v.pos[3]/soft_viewport_.h;}};
    for(unsigned k=1;k+1<count;++k){push(vertices[0]);push(vertices[k]);push(vertices[k+1]);++triangles_drawn;}
}
std::uint32_t D3D12D3D9Device::draw_indexed_primitive(std::uint32_t type,std::int32_t base,std::uint32_t min,std::uint32_t vertices,std::uint32_t start,std::uint32_t count){
    const platform::gameplay_diag::DrawScope diagnostic_draw(count);if(!diagnostic_draw){return 0u;}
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
void D3D12D3D9Device::draw_primitive_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    const platform::gameplay_diag::DrawScope diagnostic_draw(count);if(!diagnostic_draw){return;}
    diagnostic_draw_bindings();
    if(outrun::platform::diagnostic_wire_draw(*this,colour_target_==BackBuffer&&(fvf_&0x400eu)==0x002u&&type>=4u,
        [&]{draw_primitive_up(type,count,data,stride);}))return;

    catalogue_hook(2,type,stride);   // Port: shader catalogue: sweep record / warm before the first draw (pc_soft_d3d9.hpp)
    hlsl_cache::set_playing(!replaying_&&warmed_key_!=0);   // after the warm-up: a compile here is logged
    batch_.clear();
    if(type!=1){PcSoftD3D9Device::draw_primitive_up(type,count,data,stride);flush();return;}
    prepare_points(count,data,stride);
    // Point sprites are independent of triangle winding.
    const auto cull=render[RS_CULLMODE];render[RS_CULLMODE]=CULL_NONE;
    try{flush();}catch(...){render[RS_CULLMODE]=cull;throw;}
    render[RS_CULLMODE]=cull;
}
// The same expansion as the D3D11, Vulkan and Metal devices: XYZ + D3DCOLOR
// points (FVF 0x42) become clip-space quads.
void D3D12D3D9Device::prepare_points(std::uint32_t count,const void* data,std::uint32_t stride){
    if(!data||!count)return;
    if(hash_draws){hash_draw(2,{1,count,stride});const auto* b=static_cast<const std::uint8_t*>(data);
        for(std::size_t i=0;i+4<=std::size_t(count)*stride;i+=4){std::uint32_t v;std::memcpy(&v,b+i,4);draw_hash=(draw_hash^v)*0x100000001b3ull;}}
    if(count_only)return;
    if(fvf_!=0x42||stride<16||vertex_shader){errors.push_back("Direct3D 12 point sprite: unsupported vertex layout");return;}
    if(!targets_consistent()){errors.push_back("draw with the depth surface smaller than the render target");return;}
    const auto wvp=transform_wvp();
    auto transform=[](const float* v,const std::array<float,16>& m){std::array<float,4> out{};
        for(unsigned k=0;k<4;++k)out[k]=v[0]*m[k]+v[1]*m[4+k]+v[2]*m[8+k]+v[3]*m[12+k];return out;};
    const float minimum=f(render[155]),maximum=render[166]?f(render[166]):64.f;
    if(!std::isfinite(minimum)||!std::isfinite(maximum)||minimum<0||maximum<minimum){errors.push_back("Direct3D 12 point sprite: invalid size limits");return;}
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
        if(!std::isfinite(size)){errors.push_back("Direct3D 12 point sprite: invalid size");return;}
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
void D3D12D3D9Device::apply_state(D3D12_GRAPHICS_PIPELINE_STATE_DESC& d,std::string& key,const Target& tg){
    auto& g=Graphics::get();auto* l=g.list();
    // The logical PC target stretched to the back buffer's (or the temporal
    // scene's) pixels; with the UI rectangle, pretransformed (2D) draws keep a centred 4:3 area.
    const bool back=colour_target_==BackBuffer;const double bw=back?tg.width:0,bh=back?tg.height:0;
    double sx=back?bw/back_width_:1,sy=back?bh/back_height_:1,ox=0;
    if(back&&ui_draw()&&batch_rhw_){const double w=bh*4/3;ox=std::floor((bw-w)/2);sx=w/back_width_;}
    const bool full=batch_rhw_&&ui_side()>0;   // the whole width: PC units [-side, 640 + side]
    const float vx=full?0.f:float(ox+soft_viewport_.x*sx),vy=float(soft_viewport_.y*sy),vw=full?float(bw):float(soft_viewport_.w*sx),vh=float(soft_viewport_.h*sy);
    check_generation();
    const D3D12_VIEWPORT vp{vx,vy,vw,vh,soft_viewport_.min_z,soft_viewport_.max_z};
    const D3D12_RECT scissor{LONG(std::lround(vx)),LONG(std::lround(vy)),LONG(std::lround(vx+vw)),LONG(std::lround(vy+vh))};
    if(!bound_.viewport||std::memcmp(&vp,&bound_.vp,sizeof vp)!=0||std::memcmp(&scissor,&bound_.scissor,sizeof scissor)!=0){
        l->RSSetViewports(1,&vp);l->RSSetScissorRects(1,&scissor);bound_.vp=vp;bound_.scissor=scissor;bound_.viewport=true;}
    auto& r=d.RasterizerState;r.FillMode=render[RS_FILLMODE]==2?D3D12_FILL_MODE_WIREFRAME:D3D12_FILL_MODE_SOLID;r.FrontCounterClockwise=FALSE;r.DepthClipEnable=TRUE;
    r.MultisampleEnable=back&&msaa_live_?TRUE:FALSE;
    r.CullMode=render[RS_CULLMODE]==CULL_NONE?D3D12_CULL_MODE_NONE:render[RS_CULLMODE]==CULL_CCW?D3D12_CULL_MODE_BACK:D3D12_CULL_MODE_FRONT;
    const float bias=f(render[RS_DEPTHBIAS]),slope=f(render[RS_SLOPESCALEDEPTHBIAS]);r.DepthBias=INT(bias*16777215.f);r.SlopeScaledDepthBias=slope;
    auto& ds=d.DepthStencilState;
    if(tg.has_depth){   // a pipeline without a depth view cannot test depth or stencil
        ds.DepthEnable=render[RS_ZENABLE]!=0;ds.DepthWriteMask=render[RS_ZWRITEENABLE]?D3D12_DEPTH_WRITE_MASK_ALL:D3D12_DEPTH_WRITE_MASK_ZERO;
        ds.DepthFunc=comparison(render[RS_ZFUNC]);ds.StencilEnable=render[52]!=0;ds.StencilReadMask=UINT8(render[58]);ds.StencilWriteMask=UINT8(render[59]);
        ds.FrontFace={stencil_op(render[53]),stencil_op(render[54]),stencil_op(render[55]),comparison(render[56])};ds.BackFace=ds.FrontFace;
    }else{ds.DepthFunc=D3D12_COMPARISON_FUNC_ALWAYS;ds.FrontFace=ds.BackFace={D3D12_STENCIL_OP_KEEP,D3D12_STENCIL_OP_KEEP,D3D12_STENCIL_OP_KEEP,D3D12_COMPARISON_FUNC_ALWAYS};}
    if(!bound_.stencil||bound_.stencil_ref!=(render[57]&255)){l->OMSetStencilRef(render[57]&255);bound_.stencil_ref=render[57]&255;bound_.stencil=true;}
    auto& t=d.BlendState.RenderTarget[0];const bool separate=render[RS_SEPARATEALPHABLENDENABLE]!=0;
    t.BlendEnable=render[RS_ALPHABLENDENABLE]!=0;t.SrcBlend=blend_factor(render[RS_SRCBLEND]);t.DestBlend=blend_factor(render[RS_DESTBLEND]);t.BlendOp=blend_op(render[RS_BLENDOP]);
    t.SrcBlendAlpha=alpha_factor(render[separate?RS_SRCBLENDALPHA:RS_SRCBLEND]);t.DestBlendAlpha=alpha_factor(render[separate?RS_DESTBLENDALPHA:RS_DESTBLEND]);
    t.BlendOpAlpha=blend_op(render[separate?RS_BLENDOPALPHA:RS_BLENDOP]);t.RenderTargetWriteMask=UINT8(render[RS_COLORWRITEENABLE]&15);t.LogicOp=D3D12_LOGIC_OP_NOOP;
    if(tg.count==4){
        // The temporal targets describe the visible colour surface, as the Vulkan
        // device: motion and depth follow opaque, depth-writing or alpha-blended
        // draws (an alpha material's opaque pixels replace the background's
        // metadata by their coverage, the shaders' output alpha); reactivity
        // takes the maximum of composited transparency.
        d.BlendState.IndependentBlendEnable=TRUE;
        const bool opaque_overwrite=!t.BlendEnable||(render[RS_SRCBLEND]==2&&render[RS_DESTBLEND]==1&&render[RS_BLENDOP]==1);
        const bool alpha_blend=t.BlendEnable&&(render[RS_SRCBLEND]==5||render[RS_SRCBLEND]==2)&&render[RS_DESTBLEND]==6&&render[RS_BLENDOP]==1;
        const bool visible=(render[RS_COLORWRITEENABLE]&7)!=0;
        for(unsigned k=1;k<4;++k){auto& a=d.BlendState.RenderTarget[k];a.LogicOp=D3D12_LOGIC_OP_NOOP;
            a.RenderTargetWriteMask=k==3?(visible?D3D12_COLOR_WRITE_ENABLE_RED:0):
                visible&&(render[RS_ZWRITEENABLE]||opaque_overwrite||alpha_blend)?D3D12_COLOR_WRITE_ENABLE_ALL:0;
            a.BlendEnable=alpha_blend||(k==3&&!opaque_overwrite);
            a.BlendOp=a.BlendOpAlpha=alpha_blend||k!=3?D3D12_BLEND_OP_ADD:D3D12_BLEND_OP_MAX;
            a.SrcBlend=alpha_blend?D3D12_BLEND_SRC_ALPHA:D3D12_BLEND_ONE;a.DestBlend=alpha_blend?D3D12_BLEND_INV_SRC_ALPHA:D3D12_BLEND_ONE;
            // MAX ignores the factors, which must still be ONE in Direct3D 12.
            if(a.BlendOp==D3D12_BLEND_OP_MAX)a.SrcBlend=a.DestBlend=D3D12_BLEND_ONE;
            a.SrcBlendAlpha=D3D12_BLEND_ONE;a.DestBlendAlpha=a.BlendOpAlpha==D3D12_BLEND_OP_MAX?D3D12_BLEND_ONE:D3D12_BLEND_ZERO;}
    }
    float factor[4];colour(render[193],factor);
    if(!bound_.blend_factor||std::memcmp(factor,bound_.factor,sizeof factor)!=0){l->OMSetBlendFactor(factor);std::memcpy(bound_.factor,factor,sizeof factor);bound_.blend_factor=true;}
    d.pRootSignature=g.root();d.SampleMask=~0u;d.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    d.NumRenderTargets=tg.count;d.RTVFormats[0]=ColourFormat;
    if(tg.count==4){d.RTVFormats[1]=DXGI_FORMAT_R32G32_FLOAT;d.RTVFormats[2]=DXGI_FORMAT_R32_FLOAT;d.RTVFormats[3]=DXGI_FORMAT_R8_UNORM;}
    d.DSVFormat=tg.has_depth?DepthFormat:DXGI_FORMAT_UNKNOWN;d.SampleDesc.Count=tg.samples;
    append(key,d.RasterizerState);append(key,d.DepthStencilState);append(key,d.BlendState);append(key,d.DSVFormat);append(key,d.SampleDesc);append(key,tg.count);
}
void D3D12D3D9Device::bind_textures(D3D12_GPU_DESCRIPTOR_HANDLE& views,D3D12_GPU_DESCRIPTOR_HANDLE& samplers){
    auto& g=Graphics::get();
    check_generation();
    static_assert(sizeof(bound_.in_sampler)==6*sizeof(sampler[0]),"bind_textures sampler inputs");
    if(bound_.inputs&&bound_.table_inputs&&bound_.in_target==colour_target_&&std::memcmp(bound_.in_textures,textures.data(),sizeof bound_.in_textures)==0&&
       std::memcmp(bound_.in_sampler.data(),sampler.data(),sizeof bound_.in_sampler)==0){
        views=bound_.table_views;samplers=bound_.table_samplers;
        for(auto* image:bound_.in_images)if(image)g.transition(*image,~0u,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        return;
    }
    auto remember=[&](Image* const* images){
        std::memcpy(bound_.in_textures,textures.data(),sizeof bound_.in_textures);bound_.in_target=colour_target_;
        std::memcpy(bound_.in_sampler.data(),sampler.data(),sizeof bound_.in_sampler);std::copy(images,images+6,bound_.in_images);bound_.inputs=true;};
    // The texture the draw renders into is not sampled (D3D11 unbinds it the same way).
    std::uint32_t rendered=0;
    if(colour_target_!=BackBuffer)if(auto* s=object(colour_target_))rendered=s->parent;
    D3D12_CPU_DESCRIPTOR_HANDLE srvs[12];std::array<D3D12_SAMPLER_DESC,6> descs{};Image* bound[6]{};
    for(unsigned s=0;s<6;++s){auto* o=object(textures[s]);auto* t=textures[s]==rendered?nullptr:texture(textures[s]);
        bound[s]=t?t->image.get():nullptr;
        srvs[s]=t&&!t->image->cube?t->image->srv_handle():g.dummy_srv(false);srvs[6+s]=t&&t->image->cube?t->image->srv_handle():g.dummy_srv(true);
        const auto& p=sampler[s];const bool linear=p[SAMP_MINFILTER]!=1,mag=p[SAMP_MAGFILTER]!=1;const auto mip=p[SAMP_MIPFILTER];
        auto& d=descs[s];
        d.Filter=D3D12_FILTER((linear?D3D12_FILTER_MIN_LINEAR_MAG_MIP_POINT:0)|(mag?D3D12_FILTER_MIN_POINT_MAG_LINEAR_MIP_POINT:0)|(mip==2?D3D12_FILTER_MIN_MAG_POINT_MIP_LINEAR:0));
        d.AddressU=address(p[SAMP_ADDRESSU]);d.AddressV=address(p[SAMP_ADDRESSV]);d.AddressW=address(p[SAMP_ADDRESSW]);
        const float bias=f(p[SAMP_MIPMAPLODBIAS]);d.MipLODBias=bias==bias?std::clamp(bias,-16.f,15.99f):0.f;d.MaxAnisotropy=1;d.ComparisonFunc=D3D12_COMPARISON_FUNC_NEVER;colour(p[SAMP_BORDERCOLOR],d.BorderColor);
        // Port: anisotropic_filtering (enhancements/tweaks.hpp): D3DTEXF_ANISOTROPIC with D3DSAMP_MAXANISOTROPY.
        if(p[SAMP_MINFILTER]==3u&&p[SAMP_MAXANISOTROPY]>1u){d.Filter=D3D12_FILTER_ANISOTROPIC;d.MaxAnisotropy=std::min(p[SAMP_MAXANISOTROPY],16u);}
        d.MinLOD=o&&o->kind==KTexture?float(std::min(p[SAMP_MAXMIPLEVEL],std::max(1u,o->texture.levels)-1)):0.f;d.MaxLOD=sampler_base_mip(mip,p[SAMP_MIPMAPLODBIAS])?d.MinLOD:FLT_MAX;
    }
    check_generation();
    if(bound_.table_inputs&&std::memcmp(srvs,bound_.srvs,sizeof srvs)==0&&std::memcmp(descs.data(),bound_.descs.data(),sizeof descs)==0){
        views=bound_.table_views;samplers=bound_.table_samplers;
        for(auto* image:bound)if(image)g.transition(*image,~0u,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        remember(bound);return;
    }
    // Either allocation may submit the open list (and recycle the other's slots): retry once then.
    for(unsigned attempt=0;attempt<2;++attempt){
        const auto generation=g.generation();
        samplers=g.samplers(descs);views=g.views(srvs,12);
        if(g.generation()==generation)break;
    }
    for(auto* image:bound)if(image)g.transition(*image,~0u,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    check_generation();
    std::memcpy(bound_.srvs,srvs,sizeof srvs);bound_.descs=descs;bound_.table_views=views;bound_.table_samplers=samplers;bound_.table_inputs=true;
    remember(bound);
}
unsigned D3D12D3D9Device::transparency_mode()const{
    const auto t=enhancements::transparency_aa();
    if(t==enhancements::TransparencyAa::Off||colour_target_!=BackBuffer||!msaa_live_)return 0;
    const auto af=render[RS_ALPHAFUNC];
    if(!render[RS_ALPHATESTENABLE]||af==8u||(af==7u&&(render[RS_ALPHAREF]&255u)==0u))return 0;
    const auto* ps=object(pixel_shader);
    const auto mode=enhancements::material_transparency_aa(t,ps&&ps->program.exposure_alpha,ss_ready_);
    return mode==enhancements::TransparencyAa::Sample?1u:0u;
}
const D3D12D3D9Device::Blob& D3D12D3D9Device::pixel_program(unsigned kind,const platform::PcShaderProgram* program,bool sample,bool temporal){
    auto& cache=temporal?shader_programs_temporal_:sample?shader_programs_ss_:shader_programs_;
    if(auto found=cache.find(pixel_shader);found!=cache.end())return found->second;
    // Specialize the recovered instruction sequence, leaving material,
    // constants and textures dynamic (as the D3D11 and PS5 GL devices do).
    return cache[pixel_shader]=compile(pixel_source(kind,*program,sample,temporal),"ps_main","ps_5_0");
}
const D3D12D3D9Device::Blob& D3D12D3D9Device::bind_pixel(bool temporal,bool prior){
    auto& g=Graphics::get();
    auto* ps=object(pixel_shader);const unsigned kind=ps&&ps->kind==4?(ps->program.version==0xffff0101u?1:2):0;
    const unsigned tsaa=transparency_mode();
    const Blob& code=kind?pixel_program(kind,&ps->program,tsaa==1u,temporal):temporal?ffp_temporal_:tsaa==1u?ffp_ss_:ffp_;
    ps_constants_[0]=constants(ps_memo_[0],ps_constants.data(),8*4*sizeof(float));
    if(kind){struct {std::int32_t program[16],info[4],kinds[8];float bump[8][4],lum[2][4];} p{};
        std::fill(std::begin(p.program),std::end(p.program),-1);
        for(unsigned k=0;k<ps->program.blobs.size();++k)p.program[k]=int(ps->program.blobs[k]);p.info[0]=int(ps->program.blobs.size());
        for(unsigned s=0;s<8;++s){auto* t=object(textures[s]);p.kinds[s]=t&&t->kind==KTexture&&t->texture.cube?1:0;for(unsigned k=0;k<4;++k)p.bump[s][k]=f(stage[s][7+k]);}
        for(unsigned s=0;s<4;++s){p.lum[s>>1][(s&1)*2]=f(stage[s][22]);p.lum[s>>1][(s&1)*2+1]=f(stage[s][23]);}
        ps_constants_[1]=constants(ps_memo_[1],&p,sizeof p,512);
    }else{struct {std::int32_t op[4][4],arg[4][4],misc[4][4];float konst[4][4],tfactor[4];std::int32_t flags[4];} p{};
        for(unsigned s=0;s<4;++s){const auto& t=stage[s];p.op[s][0]=int(t[1]);p.op[s][1]=int(t[2]);p.op[s][2]=int(t[3]);p.op[s][3]=int(t[4]);
            p.arg[s][0]=int(t[5]);p.arg[s][1]=int(t[6]);p.arg[s][2]=int(t[26]);p.arg[s][3]=int(t[27]);auto* tx=object(textures[s]);
            p.misc[s][0]=int(t[28]);p.misc[s][1]=int(t[11]&3);p.misc[s][2]=tx&&tx->kind==KTexture&&!tx->texture.cube;p.misc[s][3]=tx&&tx->kind==KTexture&&tx->texture.cube;
            colour(t[32],p.konst[s]);}
        colour(render[RS_TEXTUREFACTOR],p.tfactor);p.flags[0]=render[RS_SPECULARENABLE]!=0;
        ps_constants_[1]=constants(ps_memo_[1],&p,sizeof p,512);
    }
    float fixed[12]{};colour(render[RS_FOGCOLOR],fixed);fixed[3]=f(render[RS_FOGEND]);
    if(render[RS_FOGENABLE])fixed[4]=render[RS_FOGTABLEMODE]?float(render[RS_FOGTABLEMODE]):4.f;
    fixed[5]=f(render[RS_FOGSTART]);fixed[6]=f(render[RS_FOGDENSITY]);fixed[7]=1;fixed[8]=render[RS_ALPHATESTENABLE]&&tsaa!=2u?1.f:0.f;fixed[9]=float(render[RS_ALPHAREF]&255);fixed[10]=float(render[RS_ALPHAFUNC]);
    ps_constants_[2]=constants(ps_memo_[2],fixed,sizeof fixed);
    ps_constants_[3]=temporal?g.constants(temporal_meta(prior).data(),16):g.zero_constants();
    return code;
}
void D3D12D3D9Device::bind_draw(D3D12_GRAPHICS_PIPELINE_STATE_DESC& d,const std::string& key,const D3D12_GPU_VIRTUAL_ADDRESS* vs,
                                D3D12_GPU_DESCRIPTOR_HANDLE views,D3D12_GPU_DESCRIPTOR_HANDLE samplers){
    auto& g=Graphics::get();auto* l=g.list();check_generation();
    g.set_warming(replaying_);g.set_playing(!replaying_&&warmed_key_!=0);   // the draw catalogue's replay builds its pipelines as a warm-up
    if(replaying_&&Graphics::pipelines_ahead()){g.pipeline_ahead(key,d);bound_.pso=nullptr;bound_.pso_key.clear();}   // R103: made on a pipeline thread
    else if(!bound_.pso||bound_.pso_key!=key){auto* pso=g.pipeline(key,d);check_generation();
        if(bound_.pso!=pso){l->SetPipelineState(pso);bound_.pso=pso;}bound_.pso_key=key;}
    for(unsigned k=0;k<8;++k){const auto va=k<4?vs[k]:ps_constants_[k-4];const UINT slot=k<4?VsC0+k:PsC0+(k-4);
        if(!bound_.cbv_valid[k]||bound_.cbv[k]!=va){l->SetGraphicsRootConstantBufferView(slot,va);bound_.cbv[k]=va;bound_.cbv_valid[k]=true;}}
    if(!bound_.tables||bound_.views.ptr!=views.ptr){l->SetGraphicsRootDescriptorTable(RootViews,views);bound_.views=views;}
    if(!bound_.tables||bound_.samplers.ptr!=samplers.ptr){l->SetGraphicsRootDescriptorTable(RootSamplers,samplers);bound_.samplers=samplers;}
    bound_.tables=true;
}
void D3D12D3D9Device::flush(){
    if(batch_.empty()||count_only)return;
    auto& g=Graphics::get();
    D3D12_GPU_DESCRIPTOR_HANDLE views,samplers;bind_textures(views,samplers);
    const auto t=target();bind_target(t);const bool temporal=t.count==4;
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d{};std::string key="ffp";apply_state(d,key,t);
    const Blob& ps=bind_pixel(temporal,false);append(key,ps.id);   // by bytecode, never by address (Blob)
    const Blob& vs=temporal?vertex_temporal_:vertex_;append(key,vs.id);
    d.VS={vs->GetBufferPointer(),vs->GetBufferSize()};d.PS={ps->GetBufferPointer(),ps->GetBufferSize()};d.InputLayout={ffp_elements(),12};
    const std::size_t bytes=batch_.size()*sizeof(Vertex);auto u=g.upload(bytes,16);std::memcpy(u.cpu,batch_.data(),bytes);
    const D3D12_VERTEX_BUFFER_VIEW vb{u.gpu,UINT(bytes),UINT(sizeof(Vertex))};
    const auto zero=g.zero_constants();
    const D3D12_GPU_VIRTUAL_ADDRESS vsc[4]{zero,temporal?g.constants(temporal_vertex(false).data(),32):zero,zero,zero};
    bind_draw(d,key,vsc,views,samplers);
    auto* l=g.list();
    if(bound_.topology!=int(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST)){l->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);bound_.topology=int(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);}
    l->IASetVertexBuffers(0,1,&vb);bound_.vb_count=0;   // slot 0 now holds the batch
    if(replaying_){batch_.clear();batch_rhw_=false;return;}   // catalogue warm-up: the pipeline only, nothing drawn or counted
    l->DrawInstanced(UINT(batch_.size()),1,0,0);
    ++frame_draws_;frame_vertices_+=unsigned(batch_.size());batch_.clear();batch_rhw_=false;
}
D3D12D3D9Device::Image* D3D12D3D9Device::geometry(std::uint32_t handle){
    if(auto it=geometry_.find(handle);it!=geometry_.end())return it->second.get();
    auto* o=object(handle);if(!o||o->bytes.empty())return nullptr;
    auto& g=Graphics::get();
    std::shared_ptr<Image> image=g.buffer(o->bytes.data(),o->bytes.size(),D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER|D3D12_RESOURCE_STATE_INDEX_BUFFER,
                                          g.prepared(prepare_key(this,handle),Graphics::buffer_resource_desc(o->bytes.size())));
    return (geometry_[handle]=std::move(image)).get();
}
const D3D12D3D9Device::Blob& D3D12D3D9Device::vertex_program(const platform::PcShaderProgram& program,bool temporal){
    const std::uint64_t by_handle=std::uint64_t(vertex_shader)<<1|(temporal?1u:0u);
    if(auto it=vs_by_handle_.find(by_handle);it!=vs_by_handle_.end()){if(!*it->second)throw std::runtime_error("D3D12 vertex program cache: null blob by handle");return *it->second;}
    std::string words=temporal?"temporal:":"";for(auto b:program.blobs)words+=std::to_string(b)+",";
    auto it=vertex_programs_.find(words);
    if(it==vertex_programs_.end())it=vertex_programs_.emplace(words,compile(vertex_source(program,temporal),"vs_native","vs_5_0")).first;
    if(!it->second)throw std::runtime_error("D3D12 vertex program cache: null blob from compile");
    vs_by_handle_[by_handle]=std::addressof(it->second);   // std::map nodes keep their address (ComPtr's & releases it)
    return it->second;
}
bool D3D12D3D9Device::draw_native(std::uint32_t type,std::int32_t base,std::uint32_t start,std::uint32_t count){
    static const bool cpu=env("CPU_VERTEX")!=nullptr;
    if(cpu||!count||(type!=4&&type!=5)||!targets_consistent())return false;
    auto* ib=object(indices);auto* decl=object(declaration);auto* vs=object(vertex_shader);
    const std::size_t total=type==5?std::size_t(count)+2:std::size_t(count)*3;
    if(!ib||!decl||!vs||vs->kind!=3||vs->program.blobs.size()>16||(std::size_t(start)+total)*2>ib->bytes.size())return false;
    auto& g=Graphics::get();
    constexpr DXGI_FORMAT formats[]{DXGI_FORMAT_R32_FLOAT,DXGI_FORMAT_R32G32_FLOAT,DXGI_FORMAT_R32G32B32_FLOAT,DXGI_FORMAT_R32G32B32A32_FLOAT,
        DXGI_FORMAT_R8G8B8A8_UNORM,DXGI_FORMAT_R8G8B8A8_UNORM};   // D3DCOLOR / UBYTE4: swizzled / scaled in vs_native (input_fix)
    // ATTR0..15 the draw's streams; the temporal variant reads its previous frame from ATTR16..31 (slots 5..8).
    D3D12_INPUT_ELEMENT_DESC elements[32];bool fed[16]{};std::int32_t input_fix[4]{};
    // The streams' buffers by handle: shared references only for the temporal history (temporal_record).
    D3D12_VERTEX_BUFFER_VIEW buffers[9]{};std::array<std::uint32_t,4> stream_handles{},stream_offsets{},stream_strides{};
    for(const auto& e:decl->elements){
        if(e.stream==platform::PcDeclEndStream)break;
        if(e.type>5||e.stream>=4)return false;
        const auto& stream=streams[e.stream];
        for(const auto& input:vs->program.inputs)if(input.usage==e.usage&&input.usage_index==e.usage_index){
            if(input.reg>=16)return false;
            if(!buffers[e.stream].BufferLocation){auto* b=geometry(stream.buffer);if(!b||stream.offset>=b->width)return false;
                buffers[e.stream]={b->resource->GetGPUVirtualAddress()+stream.offset,UINT(b->width-stream.offset),stream.stride};
                stream_handles[e.stream]=stream.buffer;stream_offsets[e.stream]=stream.offset;stream_strides[e.stream]=stream.stride;}
            elements[input.reg]={"ATTR",input.reg,formats[e.type],e.stream,e.offset,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0};fed[input.reg]=true;
            if(e.type==4)input_fix[0]|=1<<input.reg;
            if(e.type==5)input_fix[1]|=1<<input.reg;
        }
    }
    for(unsigned r=0;r<16;++r)if(!fed[r])elements[r]={"ATTR",r,DXGI_FORMAT_R32G32B32A32_FLOAT,4,0,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0};
    buffers[4]={default_input_->resource->GetGPUVirtualAddress(),16,0};
    auto* index=geometry(indices);if(!index)return false;
    auto& layout_key=layout_key_;layout_key.clear();
    for(unsigned r=0;r<16;++r){const auto& e=elements[r];const std::uint32_t v[4]{std::uint32_t(e.Format),e.InputSlot,e.AlignedByteOffset,e.SemanticIndex};layout_key.append(reinterpret_cast<const char*>(v),sizeof v);}
    pretransformed_=false;batch_rhw_=false;
    D3D12_GPU_DESCRIPTOR_HANDLE views,samplers;bind_textures(views,samplers);
    const auto t=target();bind_target(t);const bool temporal=t.count==4;
    unsigned element_count=16;bool prior=false;
    D3D12_GPU_VIRTUAL_ADDRESS vsc[4]{};const auto zero=g.zero_constants();
    if(temporal){
        // The same draw in the previous frame (its constants and streams), for the motion target.
        auto& signature=signature_;signature.assign(layout_key);append(signature,stream_strides);for(auto b:vs->program.blobs)append(signature,b);
        const auto* previous=temporal_previous(index,signature,start,count,base);prior=previous!=nullptr;
        for(unsigned i=0;i<4;++i){buffers[5+i]=buffers[i];
            if(previous&&previous->streams[i]){const auto& p=*previous;
                buffers[5+i]={p.streams[i]->resource->GetGPUVirtualAddress()+p.offsets[i],UINT(p.streams[i]->width-p.offsets[i]),p.strides[i]};}}
        for(unsigned r=0;r<16;++r){elements[16+r]=elements[r];elements[16+r].SemanticIndex=16+r;
            if(elements[r].InputSlot<4)elements[16+r].InputSlot=elements[r].InputSlot+5;}
        element_count=32;
        // c0..c255 this frame, c256..c511 the same draw last frame, c512..c515 zero: written
        // straight into the upload memory (no 8 KB staging copy per draw).
        {constexpr std::size_t half=256*16,bytes=516*16,size=(bytes+255)&~std::size_t(255);
         auto u=g.upload(size,256);
         std::memcpy(u.cpu,vs_constants.data(),half);
         std::memcpy(u.cpu+half,previous?static_cast<const void*>(previous->constants.data()):static_cast<const void*>(vs_constants.data()),half);
         std::memset(u.cpu+2*half,0,size-2*half);
         vsc[0]=u.gpu;}
        vsc[1]=g.constants(temporal_vertex(prior).data(),32);
        if(!replaying_){   // the warm-up leaves the motion history alone
            std::array<std::shared_ptr<Image>,4> stream_images{};
            for(unsigned i=0;i<4;++i)if(buffers[i].BufferLocation)stream_images[i]=geometry_.at(stream_handles[i]);
            temporal_record(index,signature,start,count,base,stream_images,stream_offsets,stream_strides);
        }
    }else{
        // The vertex constants again when the game changed one since (the state's dirty range, as the
        // Switch device) or the upload memory turned over: no 4 KB comparison and copy per draw.
        if(vs_memo_.generation!=g.generation()||vs_dirty_hi>vs_dirty_lo){
            vs_memo_.va=g.constants(vs_constants.data(),256*16,260*16);vs_memo_.generation=g.generation();vs_dirty_lo=256u;vs_dirty_hi=0u;}
        vsc[0]=vs_memo_.va;vsc[1]=zero;}
    const Blob& shader=vertex_program(vs->program,temporal);
    if(temporal)layout_key+="temporal";
    auto& layout=native_layouts_[layout_key];
    if(layout.empty())layout.assign(elements,elements+element_count);
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d{};auto& key=pso_key_;key.assign("native");apply_state(d,key,t);
    const Blob& ps=bind_pixel(temporal,prior);append(key,ps.id);append(key,shader.id);key+=layout_key;   // by bytecode, never by address (Blob)
    if(!shader||!ps){char t[96];std::snprintf(t,sizeof t,"D3D12 native draw without a %s shader (vs %u ps %u)",shader?"pixel":"vertex",vertex_shader,pixel_shader);throw std::runtime_error(t);}
    d.VS={shader->GetBufferPointer(),shader->GetBufferSize()};d.PS={ps->GetBufferPointer(),ps->GetBufferSize()};d.InputLayout={layout.data(),UINT(layout.size())};
    // D3D9 pixel centres as raster(): x + w/width, y - w/height (clip_fix in vs_native); the input fix.
    const float fix[4]{1.f/soft_viewport_.w,1.f/soft_viewport_.h,0,0};
    vsc[2]=constants(fix_memo_,fix,sizeof fix);vsc[3]=constants(input_fix_memo_,input_fix,sizeof input_fix);
    bind_draw(d,key,vsc,views,samplers);
    auto* l=g.list();
    const D3D12_INDEX_BUFFER_VIEW ibv{index->resource->GetGPUVirtualAddress(),index->width,DXGI_FORMAT_R16_UINT};
    const unsigned vb_count=temporal?9:5;
    if(bound_.vb_count!=vb_count||std::memcmp(buffers,bound_.vb,sizeof(buffers[0])*vb_count)!=0){
        l->IASetVertexBuffers(0,vb_count,buffers);std::memcpy(bound_.vb,buffers,sizeof(buffers[0])*vb_count);bound_.vb_count=vb_count;}
    if(!bound_.ib_valid||std::memcmp(&ibv,&bound_.ib,sizeof ibv)!=0){l->IASetIndexBuffer(&ibv);bound_.ib=ibv;bound_.ib_valid=true;}
    const int topology=int(type==5?D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP:D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    if(bound_.topology!=topology){l->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY(topology));bound_.topology=topology;}
    if(replaying_)return true;   // catalogue warm-up: the pipeline only, nothing drawn or counted
    l->DrawIndexedInstanced(UINT(total),1,start,base,0);
    ++frame_draws_;frame_vertices_+=unsigned(total);++native_draws;triangles_drawn+=count;
    return true;
}
// Port: shader catalogue. Each back-buffer entry is replayed in every scene variant the
// anti-aliasing options can give (no MSAA, MSAA 2x and 4x where the GPU has them, each with
// transparency supersampling off and on), in the upscaled scene while an upscaler runs, and in the
// 2D layer after the scene: switching anti-aliasing in the menus then builds nothing (r4dius
// 2026-10-20). Only an upscaler change warms again. The multisampled variants draw into small
// targets of the warm's own: the frame's targets stay as they are.
std::uint64_t D3D12D3D9Device::warm_key()const{
    return 1u+std::uint64_t(fsr_requested_.version)*256u;
}
bool D3D12D3D9Device::msaa_available(unsigned samples){
    D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS q{ColourFormat,samples,D3D12_MULTISAMPLE_QUALITY_LEVELS_FLAG_NONE,0};
    return SUCCEEDED(Graphics::get().device()->CheckFeatureSupport(D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS,&q,sizeof q))&&q.NumQualityLevels>0;
}
void D3D12D3D9Device::swap_msaa(WarmTarget& t){
    std::swap(msaa_colour_,t.colour);std::swap(msaa_depth_,t.depth);std::swap(msaa_rtv_,t.rtv);std::swap(msaa_dsv_,t.dsv);
}
unsigned D3D12D3D9Device::catalogue_back_modes(){
    warm_scenes_.clear();
    if(temporal_&&temporal_->active)warm_scenes_.push_back({0u,0u});   // the upscaled scene
    else for(const unsigned n:{1u,2u,4u}){
        if(n>1&&!msaa_available(n))continue;
        warm_scenes_.push_back({n,std::uint8_t(enhancements::TransparencyAa::Off)});
        if(n>1&&ss_ready_)warm_scenes_.push_back({n,std::uint8_t(enhancements::TransparencyAa::Sample)});
    }
    return unsigned(warm_scenes_.size())+1u;   // + the 2D layer
}
void D3D12D3D9Device::catalogue_back_mode(int mode){
    // The frame's own MSAA targets are moved aside while a warm target stands in.
    const auto restore_frame_targets=[&]{
        if(warm_swapped_){
            swap_msaa(warm_targets_[msaa_samples_]);   // the warm target back to its slot
            swap_msaa(saved_msaa_target_);msaa_samples_=saved_msaa_samples_;msaa_=saved_msaa_;warm_swapped_=false;}};
    if(mode<0){
        if(back_saved_){restore_frame_targets();msaa_live_=saved_msaa_live_;layer_2d_=saved_layer_2d_;scene_finished_=saved_scene_finished_;
            enhancements::set_transparency_aa(enhancements::TransparencyAa(saved_transparency_));back_saved_=false;}
        return;}
    if(!back_saved_){saved_msaa_live_=msaa_live_;saved_layer_2d_=layer_2d_;saved_scene_finished_=scene_finished_;
        saved_msaa_=msaa_;saved_msaa_samples_=msaa_samples_;saved_transparency_=std::uint8_t(enhancements::transparency_aa());back_saved_=true;}
    restore_frame_targets();
    if(std::size_t(mode)>=warm_scenes_.size()){layer_2d_=true;scene_finished_=true;msaa_live_=false;return;}   // the 2D layer
    const auto& w=warm_scenes_[std::size_t(mode)];
    layer_2d_=false;scene_finished_=false;
    enhancements::set_transparency_aa(enhancements::TransparencyAa(w.transparency));
    if(w.samples<=1){msaa_live_=false;return;}   // no MSAA (or the upscaled scene)
    auto& t=warm_targets_[w.samples];
    if(!t.colour){
        auto& g=Graphics::get();
        D3D12_CLEAR_VALUE cc{};cc.Format=ColourFormat;cc.Color[3]=1;
        t.colour=g.texture(texture_desc(16,16,1,1,ColourFormat,w.samples,D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET),D3D12_RESOURCE_STATE_RENDER_TARGET,&cc,false);
        t.rtv=colour_rtv(*t.colour,nullptr);
        D3D12_CLEAR_VALUE dc{};dc.Format=DepthFormat;dc.DepthStencil={1.f,0};
        t.depth=g.texture(texture_desc(16,16,1,1,DepthFormat,w.samples,D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL|D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE),
                          D3D12_RESOURCE_STATE_DEPTH_WRITE,&dc,false);
        t.dsv=depth_dsv(*t.depth);
    }
    swap_msaa(saved_msaa_target_);   // the frame's targets aside
    swap_msaa(t);                    // the warm's in place
    msaa_=w.samples;msaa_samples_=w.samples;msaa_live_=true;warm_swapped_=true;
}
}
