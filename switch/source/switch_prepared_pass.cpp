// Port: prepared native draws on the Switch device (switch_prepared_pass.hpp).
#ifdef __SWITCH__
#include "switch_d3d9.hpp"
#include "switch_prepared_pass.hpp"
#include "render/compatibility_census.hpp"
#include "enhancements/tweaks.hpp"
#include <algorithm>
#include <cstring>

namespace outrun::switch_runtime {
namespace d3d9=platform::d3d9;
namespace {
// switch_d3d9.cpp: object kinds and the compatibility uniform layout (kept identical there).
constexpr std::uint32_t KindBuffer=1u,KindVs=3u,KindPs=4u,KindTexture=5u;
constexpr std::uint32_t UboVsConstOffset=0,UboVsProgramOffset=0x1000,UboVsFixOffset=0x1100,UboPsConstOffset=0x1200,
    UboPsProgramOffset=0x1300,UboPsFixedOffset=0x1500;
}

SwitchPreparedRaster switch_prepare_raster(const std::array<std::uint32_t,256>& r,unsigned diag_mode){
    SwitchPreparedRaster out;
    auto& rs=out.raster;dkRasterizerStateDefaults(&rs);
    rs.frontFace=DkFrontFace_CW;   // D3D9 winding (apply_render_states)
    rs.polygonModeFront=rs.polygonModeBack=r[d3d9::RS_FILLMODE]==2u?DkPolygonMode_Line:DkPolygonMode_Fill;
    const auto cull=r[d3d9::RS_CULLMODE];
    rs.cullMode=cull==d3d9::CULL_CCW?DkFace_Back:cull==d3d9::CULL_CW?DkFace_Front:DkFace_None;
    if(diag_mode>=5u)rs.cullMode=DkFace_None;
    out.depth_bias=d3d9::f(r[d3d9::RS_DEPTHBIAS]);out.slope_bias=d3d9::f(r[d3d9::RS_SLOPESCALEDEPTHBIAS]);
    out.bias=out.depth_bias!=0.f||out.slope_bias!=0.f;
    rs.depthBiasEnableMask=out.bias?DkPolygonFlag_All:0;
    auto& ds=out.depth;dkDepthStencilStateDefaults(&ds);
    ds.depthTestEnable=r[d3d9::RS_ZENABLE]!=0;ds.depthWriteEnable=r[d3d9::RS_ZWRITEENABLE]!=0;
    ds.depthCompareOp=DkCompareOp(std::clamp<std::uint32_t>(r[d3d9::RS_ZFUNC],1,8));
    ds.stencilTestEnable=r[52]!=0;
    const auto sop=[](std::uint32_t o){return DkStencilOp(std::clamp<std::uint32_t>(o,1,8));};
    ds.stencilFrontFailOp=ds.stencilBackFailOp=sop(r[53]);
    ds.stencilFrontDepthFailOp=ds.stencilBackDepthFailOp=sop(r[54]);
    ds.stencilFrontPassOp=ds.stencilBackPassOp=sop(r[55]);
    ds.stencilFrontCompareOp=ds.stencilBackCompareOp=DkCompareOp(std::clamp<std::uint32_t>(r[56],1,8));
    if(r[185]){
        ds.stencilBackFailOp=sop(r[186]);ds.stencilBackDepthFailOp=sop(r[187]);ds.stencilBackPassOp=sop(r[188]);
        ds.stencilBackCompareOp=DkCompareOp(std::clamp<std::uint32_t>(r[189],1,8));
    }
    if(diag_mode>=4u)ds.depthTestEnable=false;
    out.stencil=ds.stencilTestEnable;
    out.stencil_write=std::uint8_t(r[59]);out.stencil_reference=std::uint8_t(r[57]);out.stencil_read=std::uint8_t(r[58]);
    dkColorStateDefaults(&out.colour);dkColorStateSetBlendEnable(&out.colour,0,r[d3d9::RS_ALPHABLENDENABLE]!=0u);
    dkColorWriteStateDefaults(&out.write);dkColorWriteStateSetMask(&out.write,0,r[d3d9::RS_COLORWRITEENABLE]&0xfu);
    const auto k=r[193];
    out.blend_constant={float((k>>16)&255u)/255.f,float((k>>8)&255u)/255.f,float(k&255u)/255.f,float(k>>24)/255.f};
    auto factor=[](std::uint32_t f){return f>=1&&f<=11?DkBlendFactor(f):f==14u?DkBlendFactor_ConstColor:f==15u?DkBlendFactor_InvConstColor:DkBlendFactor_One;};
    auto op=[](std::uint32_t o){return o>=1&&o<=5?DkBlendOp(o):DkBlendOp_Add;};
    dkBlendStateDefaults(&out.blend);
    dkBlendStateSetFactors(&out.blend,factor(r[d3d9::RS_SRCBLEND]),factor(r[d3d9::RS_DESTBLEND]),factor(r[d3d9::RS_SRCBLEND]),factor(r[d3d9::RS_DESTBLEND]));
    dkBlendStateSetOps(&out.blend,op(r[d3d9::RS_BLENDOP]),op(r[d3d9::RS_BLENDOP]));
    return out;
}

bool SwitchUniformArena::initialize(DkDevice device,unsigned slots){
    destroy();
    DkMemBlockMaker m;dkMemBlockMakerDefaults(&m,device,std::uint32_t(slots)*SlotBytes);
    m.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
    block_=dkMemBlockCreate(&m);slots_=block_?slots:0u;return block_!=nullptr;
}
void SwitchUniformArena::destroy(){if(block_){dkMemBlockDestroy(block_);block_=nullptr;}slots_=0;}
bool SwitchUniformArena::allocate(std::uint32_t size,std::uint32_t alignment,std::uint8_t*& cpu,DkGpuAddr& gpu)noexcept{
    if(!block_||!alignment)return false;
    const std::uint32_t at=(used_+alignment-1u)&~(alignment-1u);
    if(at>SlotBytes||size>SlotBytes-at)return false;
    const std::uint32_t base=slot_*SlotBytes+at;
    cpu=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(block_))+base;gpu=dkMemBlockGetGpuAddr(block_)+base;
    used_=at+size;return true;
}

// ---- device: building prepared records (cold, before acceptance) ----
bool SwitchD3D9Device::prepare_vertex(std::uint32_t vs,std::uint32_t declaration_handle,std::uint16_t reads,SwitchPreparedVertex& out){
    auto* shader=object(vs);auto* decl=object(declaration_handle);
    if(!shader||shader->kind!=KindVs||!decl||shader->spec<0)return false;
    out={};out.shader=native_vertex_shader(shader->spec,reads);if(!out.shader)return false;
    for(auto& a:out.attributes){a={};a.isFixed=1;a.size=DkVtxAttribSize_4x32;a.type=DkVtxAttribType_Float;}
    for(const auto& e:decl->elements){
        if(e.stream==platform::PcDeclEndStream)break;
        for(const auto& in:shader->program.inputs){
            if(in.usage!=e.usage||in.usage_index!=e.usage_index||in.reg>=16)continue;
            if(e.stream>1u)return false;   // native course layouts: stream 0, and stream 1 for animated pairs
            auto& a=out.attributes[in.reg];a={};a.bufferId=e.stream;a.offset=e.offset;
            switch(e.type){
            case 0:a.size=DkVtxAttribSize_1x32;a.type=DkVtxAttribType_Float;break;
            case 1:a.size=DkVtxAttribSize_2x32;a.type=DkVtxAttribType_Float;break;
            case 2:a.size=DkVtxAttribSize_3x32;a.type=DkVtxAttribType_Float;break;
            case 3:a.size=DkVtxAttribSize_4x32;a.type=DkVtxAttribType_Float;break;
            case 4:a.size=DkVtxAttribSize_4x8;a.type=DkVtxAttribType_Unorm;a.isBgra=1;break;
            default:a.size=DkVtxAttribSize_4x8;a.type=DkVtxAttribType_Uscaled;break;
            }
            out.streams=std::max<std::uint32_t>(out.streams,e.stream+1u);
        }
    }
    if(!out.streams)out.streams=1u;
    return true;
}
const DkShader* SwitchD3D9Device::prepare_pixel(std::uint32_t ps,std::uint16_t& reads){
    auto* shader=object(ps);reads=AllReads;
    if(!shader||shader->kind!=KindPs||shader->spec<0)return nullptr;
    return spec_pixel_shader(spec_[std::size_t(shader->spec)],&reads,nullptr);
}
bool SwitchD3D9Device::prepare_texture_handles(const std::array<std::uint32_t,4>& textures,
        const std::array<std::array<std::uint32_t,14>,4>& samplers,std::array<DkResHandle,12>& out){
    for(unsigned s=0;s<6;++s){
        auto* t=s<4u?object(textures[s]):nullptr;if(t&&t->kind!=KindTexture)t=nullptr;
        std::uint32_t smp=0;
        if(s<4u){std::array<std::uint32_t,14> words=samplers[s];smp=sampler_lookup(switch_sampler_key(words));}
        out[s]=dkMakeTextureHandle(t&&!t->cube?t->image:dummy2d_,smp);out[6+s]=dkMakeTextureHandle(t&&t->cube?t->image:dummycube_,smp);
    }
    return true;
}
bool SwitchD3D9Device::prepare_buffer(std::uint32_t handle,DkGpuAddr& gpu,std::uint32_t& size){
    auto* b=object(handle);if(!b||b->kind!=KindBuffer||!b->size)return false;
    gpu=b->gpu;size=b->size;return true;
}
bool SwitchD3D9Device::native_uniform(const void* data,std::uint32_t size,DkGpuAddr& gpu)noexcept{
    std::uint8_t* cpu{};if(!native_uniforms_.allocate(size,DK_UNIFORM_BUF_ALIGNMENT,cpu,gpu))return false;
    std::memcpy(cpu,data,size);return true;
}

// ---- device: facts for the whole-pass endpoint (switch_native_pass_backend) ----
bool SwitchD3D9Device::native_frame_supported()const noexcept{
    // Per-sample transparency swaps the pixel shader for its sample-shading copy (alpha_samples):
    // not prepared here, so such frames keep the original path; so do diagnostic modes and queries.
    return colour_target_==BackBuffer&&depth_target_==DepthBuffer&&!queries_begun_&&!ui_layer_&&diag_mode==0u&&
        native_uniforms_.ready()&&
        // Requested Sample is a FRAME-domain exclusion. transparency_mode()
        // depends on the OLD logical alpha state before native pass setup.
        (fb_ms_==DkMsMode_1x||enhancements::transparency_aa()!=enhancements::TransparencyAa::Sample);
}
const DkShader* SwitchD3D9Device::native_vertex_shader(std::int32_t spec,std::uint16_t reads)const noexcept{
    if(spec<0||std::size_t(spec)>=spec_.size())return nullptr;
    return native_vs96_?native_vs96_shader(spec,reads):spec_vertex_shader(spec_[std::size_t(spec)],reads);
}
const DkShader* SwitchD3D9Device::native_pixel_shader(std::int32_t spec,std::uint32_t key,std::uint16_t& reads)noexcept{
    reads=AllReads;
    if(spec<0||std::size_t(spec)>=spec_.size())return nullptr;
    const auto& s=spec_[std::size_t(spec)];
    const bool tested=(key&15u)!=0u;   // pixel_state_key: the alpha function only when the test can reject
    if(!s.variants.empty()){
        const auto* v=s.variant(key);
        if(!v&&(key&0x8000u))v=s.variant(key&0xfffu);
        if(v){if(!tested)++early_z_draws_;reads=v->reads;return &v->shader;}
    }
    if(s.has_nd&&!tested){++early_z_draws_;reads=s.reads_nd;return &s.shader_nd;}
    reads=s.reads;return &s.shader;
}
std::uint32_t SwitchD3D9Device::native_material_flags(std::int32_t spec)const noexcept{
    return spec>=0&&std::size_t(spec)<spec_.size()?spec_[std::size_t(spec)].material_flags:~0u;
}
std::uint32_t SwitchD3D9Device::native_sampled_stages(std::int32_t spec)const noexcept{
    return spec>=0&&std::size_t(spec)<spec_.size()?spec_[std::size_t(spec)].sampled:0u;
}
void SwitchD3D9Device::native_pass_viewport(const std::uint32_t v[6])noexcept{
    if(!cmd_)return;
    const float sx=float(frame_w_)/float(pc_w_),sy=float(frame_h_)/float(pc_h_);
    const float x=float(frame_x_)+float(v[0])*sx,y=float(frame_y_)+float(v[1])*sy;
    const float w=float(v[2])*sx,h=float(v[3])*sy;
    const DkViewport vp{x,y,w,h,d3d9::f(v[4]),d3d9::f(v[5])};
    const DkScissor sc{std::uint32_t(x),std::uint32_t(y),std::uint32_t(w),std::uint32_t(h)};
    dkCmdBufSetViewports(cmd_,0,&vp,1);dkCmdBufSetScissors(cmd_,0,&sc,1);
}
// ---- device: emission (render thread, accepted pass only) ----
void SwitchD3D9Device::native_pass_enter()noexcept{
    if(!cmd_)return;
    half_close();invalidate_bound();
    if(descriptors_dirty_)flush_descriptors();
}
void SwitchD3D9Device::native_pass_emit(const SwitchPreparedDraw& d)noexcept{
    if(!cmd_||!d.vertex||!d.raster||!d.pixel)return;
    // prepare_texture_handles may create a sampler AFTER native_pass_enter.
    // Publish descriptor writes before ANY native texture binding can use it.
    if(descriptors_dirty_)flush_descriptors();
    const DkShader* shaders[2]{d.vertex->shader,d.pixel};
    if(!(bound_.shaders&&bound_.shader[0]==shaders[0]&&bound_.shader[1]==shaders[1])){
        dkCmdBufBindShaders(cmd_,DkStageFlag_GraphicsMask,shaders,2);bound_.shaders=true;bound_.shader[0]=shaders[0];bound_.shader[1]=shaders[1];}
    const auto& v=*d.vertex;
    if(!(bound_.vertex&&!std::memcmp(bound_.attribs.data(),v.attributes.data(),sizeof v.attributes))){
        dkCmdBufBindVtxAttribState(cmd_,v.attributes.data(),16);std::memcpy(bound_.attribs.data(),v.attributes.data(),sizeof v.attributes);}
    std::array<DkVtxBufferState,4> bufs{};
    for(std::uint32_t s=0;s<v.streams&&s<2u;++s){
        bufs[s]={d.stride[s],0};
        if(!(bound_.vertex&&bound_.vb[s]==d.vertex_buffer[s]&&bound_.vb_size[s]==d.vertex_size[s])){
            dkCmdBufBindVtxBuffer(cmd_,s,d.vertex_buffer[s],d.vertex_size[s]);bound_.vb[s]=d.vertex_buffer[s];bound_.vb_size[s]=d.vertex_size[s];}
    }
    if(!(bound_.vertex&&bound_.buf_count==v.streams&&!std::memcmp(bound_.bufs.data(),bufs.data(),sizeof(DkVtxBufferState)*v.streams))){
        dkCmdBufBindVtxBufferState(cmd_,bufs.data(),v.streams);std::memcpy(bound_.bufs.data(),bufs.data(),sizeof bufs);bound_.buf_count=v.streams;}
    bound_.vertex=true;
    if(!(bound_.index&&bound_.ib==d.index_buffer)){dkCmdBufBindIdxBuffer(cmd_,DkIdxFormat_Uint16,d.index_buffer);bound_.index=true;bound_.ib=d.index_buffer;}
    // Uniform blocks: this draw's arena addresses (sizes as rebind_frame_resources binds them).
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Vertex,0,d.ubo[VsConst],d.vertex_uniform_bytes);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Vertex,2,d.ubo[VsFix],0x100);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,0,d.ubo[PsConst],0x100);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,1,d.ubo[PsProgram],0x200);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,2,d.ubo[PsFixed],0x100);
    const auto& r=*d.raster;
    dkCmdBufBindRasterizerState(cmd_,&r.raster);if(r.bias)dkCmdBufSetDepthBias(cmd_,r.depth_bias*16777215.f,0.f,r.slope_bias);
    dkCmdBufBindDepthStencilState(cmd_,&r.depth);
    if(r.stencil)dkCmdBufSetStencil(cmd_,DkFace_FrontAndBack,r.stencil_write,r.stencil_reference,r.stencil_read);
    dkCmdBufBindColorState(cmd_,&r.colour);dkCmdBufBindColorWriteState(cmd_,&r.write);
    dkCmdBufSetBlendConst(cmd_,r.blend_constant[0],r.blend_constant[1],r.blend_constant[2],r.blend_constant[3]);
    dkCmdBufBindBlendState(cmd_,0,&r.blend);
    if(!(bound_.textures&&bound_.texture==d.textures)){dkCmdBufBindTextures(cmd_,DkStage_Fragment,0,d.textures.data(),12);bound_.textures=true;bound_.texture=d.textures;}
    dkCmdBufDrawIndexed(cmd_,d.primitive,d.index_count,1,d.first_index,d.base_vertex,0);
    render::compatibility_census::note(render::compatibility_census::PreparedPass);
    ++draws;++native_pass_draws_;
}
void SwitchD3D9Device::native_pass_leave()noexcept{
    if(!cmd_)return;
    // The compatibility uniform buffers and every physical binding come back; the logical arrays
    // were never touched, so the next ordinary draw binds from them as usual.
    invalidate_bound();++pixel_gen_;
    const auto u=dkMemBlockGetGpuAddr(uniforms_);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Vertex,0,u+UboVsConstOffset,0x1100);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Vertex,1,u+UboVsProgramOffset,0x100);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Vertex,2,u+UboVsFixOffset,0x100);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,0,u+UboPsConstOffset,0x100);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,1,u+UboPsProgramOffset,0x200);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,2,u+UboPsFixedOffset,0x100);
    apply_viewport();
}
}
#endif
