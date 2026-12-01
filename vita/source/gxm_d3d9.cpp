#include "vita_root.hpp"   // R18s
#include "gxm_d3d9.hpp"
#include "gxm_display.hpp"
#include "gl_display.hpp"
#include "platform/glow_capture.hpp"
#include "platform/pc_dds.hpp"
#include "enhancements/hud_widescreen.hpp"
#include "system/perf.hpp"
#include <psp2/kernel/processmgr.h>
#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstdlib>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
namespace outrun::vita_runtime {
using namespace platform::d3d9;
using platform::pc_shader::V4;
namespace {
struct DrawTimer {
    std::uint64_t* us;std::uint64_t* count;unsigned kind;std::uint64_t begin;
    DrawTimer(std::uint64_t* u,std::uint64_t* c,unsigned k):us(u),count(c),kind(k),begin(g_vita_debug?sceKernelGetProcessTimeWide():0){}
    ~DrawTimer(){if(g_vita_debug&&kind<4u){us[kind]+=sceKernelGetProcessTimeWide()-begin;++count[kind];}}
};
constexpr std::uint32_t KTexture=5u,KSurface=6u;   // pc_soft_d3d9.cpp object kinds
// The device's CPU time per frame, sampled: one draw call in 16 is timed (two clock reads), the
// sum scaled by 16, so the measure costs next to nothing on the console.
std::uint64_t g_sampled_us=0;unsigned g_sample_tick=0;
bool g_sampling=false;
struct DrawSample {
    std::uint64_t begin;bool outer;
    DrawSample():begin((g_vita_debug||g_vita_timing_log)&&!g_sampling&&(++g_sample_tick&15u)==0u?sceKernelGetProcessTimeWide():0),outer(begin!=0){if(outer)g_sampling=true;}
    ~DrawSample(){if(outer){g_sampled_us+=(sceKernelGetProcessTimeWide()-begin)*16u;g_sampling=false;}}
};
// Parts of a sampled draw (the same draws): 0 prepare, 1 programs, 2 uniforms, 3 textures, 4 sceGxmDraw,
// 5 user-pointer draws, 6 draw_native before prepare, 7 buffer lookups.
std::uint64_t g_part_us[8]{};
struct PartSample {
    unsigned part;std::uint64_t begin;
    explicit PartSample(unsigned p):part(p),begin(g_sampling?sceKernelGetProcessTimeWide():0){}
    ~PartSample(){if(begin)g_part_us[part]+=(sceKernelGetProcessTimeWide()-begin)*16u;}
    void next(unsigned p){if(begin){const auto now=sceKernelGetProcessTimeWide();g_part_us[part]+=(now-begin)*16u;begin=now;}part=p;}
};
SceGxmDepthFunc depth_func(std::uint32_t f){
    switch(f){case 1:return SCE_GXM_DEPTH_FUNC_NEVER;case 2:return SCE_GXM_DEPTH_FUNC_LESS;case 3:return SCE_GXM_DEPTH_FUNC_EQUAL;
        case 4:return SCE_GXM_DEPTH_FUNC_LESS_EQUAL;case 5:return SCE_GXM_DEPTH_FUNC_GREATER;case 6:return SCE_GXM_DEPTH_FUNC_NOT_EQUAL;
        case 7:return SCE_GXM_DEPTH_FUNC_GREATER_EQUAL;default:return SCE_GXM_DEPTH_FUNC_ALWAYS;}
}
SceGxmStencilFunc stencil_func(std::uint32_t f){
    switch(f){case 1:return SCE_GXM_STENCIL_FUNC_NEVER;case 2:return SCE_GXM_STENCIL_FUNC_LESS;case 3:return SCE_GXM_STENCIL_FUNC_EQUAL;
        case 4:return SCE_GXM_STENCIL_FUNC_LESS_EQUAL;case 5:return SCE_GXM_STENCIL_FUNC_GREATER;case 6:return SCE_GXM_STENCIL_FUNC_NOT_EQUAL;
        case 7:return SCE_GXM_STENCIL_FUNC_GREATER_EQUAL;default:return SCE_GXM_STENCIL_FUNC_ALWAYS;}
}
SceGxmStencilOp stencil_op(std::uint32_t o){
    switch(o){case 2:return SCE_GXM_STENCIL_OP_ZERO;case 3:return SCE_GXM_STENCIL_OP_REPLACE;case 4:return SCE_GXM_STENCIL_OP_INCR;
        case 5:return SCE_GXM_STENCIL_OP_DECR;case 6:return SCE_GXM_STENCIL_OP_INVERT;case 7:return SCE_GXM_STENCIL_OP_INCR_WRAP;
        case 8:return SCE_GXM_STENCIL_OP_DECR_WRAP;default:return SCE_GXM_STENCIL_OP_KEEP;}
}
unsigned blend_factor(std::uint32_t b){
    switch(b){case 1:return SCE_GXM_BLEND_FACTOR_ZERO;case 2:return SCE_GXM_BLEND_FACTOR_ONE;case 3:return SCE_GXM_BLEND_FACTOR_SRC_COLOR;
        case 4:return SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;case 5:return SCE_GXM_BLEND_FACTOR_SRC_ALPHA;case 6:return SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        case 7:return SCE_GXM_BLEND_FACTOR_DST_ALPHA;case 8:return SCE_GXM_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;case 9:return SCE_GXM_BLEND_FACTOR_DST_COLOR;
        case 10:return SCE_GXM_BLEND_FACTOR_ONE_MINUS_DST_COLOR;case 11:return SCE_GXM_BLEND_FACTOR_SRC_ALPHA_SATURATE;default:return SCE_GXM_BLEND_FACTOR_ONE;}
}
unsigned blend_func(std::uint32_t o){
    switch(o){case 2:return SCE_GXM_BLEND_FUNC_SUBTRACT;case 3:return SCE_GXM_BLEND_FUNC_REVERSE_SUBTRACT;case 4:return SCE_GXM_BLEND_FUNC_MIN;
        case 5:return SCE_GXM_BLEND_FUNC_MAX;default:return SCE_GXM_BLEND_FUNC_ADD;}
}
SceGxmTextureAddrMode address(std::uint32_t m){
    switch(m){case 2:return SCE_GXM_TEXTURE_ADDR_MIRROR;case 3:case 4:case 5:return SCE_GXM_TEXTURE_ADDR_CLAMP;default:return SCE_GXM_TEXTURE_ADDR_REPEAT;}
}
float unit(float x){return x<0.f?0.f:x>1.f?1.f:x;}
V4 unit(const V4& v){return {unit(v.x),unit(v.y),unit(v.z),unit(v.w)};}
std::uint32_t pack(const V4& c){
    auto b=[](float x){return std::uint32_t(unit(x)*255.f+.5f);};
    return b(c.x)|(b(c.y)<<8)|(b(c.z)<<16)|(b(c.w)<<24);
}
int resource(const SceGxmProgram* gxp,const std::string& name){
    const auto* p=gxm::parameter(gxp,name.c_str());return p?int(sceGxmProgramParameterGetResourceIndex(p)):-1;
}
std::uint64_t hash_words(const void* data,std::size_t bytes,std::uint64_t h=1469598103934665603ull){
    const auto* b=static_cast<const std::uint8_t*>(data);for(std::size_t i=0;i<bytes;++i){h^=b[i];h*=1099511628211ull;}return h;
}
const char* const ClearVertex="void main(float2 a_position,uniform float depth,out float4 o_pos : POSITION){o_pos=float4(a_position,depth,1.0);}\n";
const char* const ClearFragment="float4 main(uniform float4 colour) : COLOR {return colour;}\n";
const char* const CopyVertex="void main(float2 a_position,float2 a_uv,out float4 o_pos : POSITION,out float2 o_uv : TEXCOORD0){o_pos=float4(a_position,0.5,1.0);o_uv=a_uv;}\n";
const char* const CopyFragment="uniform sampler2D image;\nfloat4 main(float2 v_uv : TEXCOORD0) : COLOR {return tex2D(image,v_uv);}\n";
}
GxmD3D9Device::GxmD3D9Device(unsigned w,unsigned h):VitaD3D9Device(w,h){
    sequence_=static_cast<std::uint16_t*>(gxm::allocate(65536u*2u,16,false));
    if(!sequence_)throw std::runtime_error("Vita GXM: out of memory (index sequence)");
    for(unsigned i=0;i<65536u;++i)sequence_[i]=std::uint16_t(i);
    quad_indices_=static_cast<std::uint16_t*>(gxm::allocate(16,16,false));
    if(!quad_indices_)throw std::runtime_error("Vita GXM: out of memory");
    const std::uint16_t order[6]{0,1,2,2,3,0};std::memcpy(quad_indices_,order,sizeof order);
    make_utilities();
    resize_back_buffer(w,h);
}
GxmD3D9Device::~GxmD3D9Device(){
    gxm::finish();
#if OR2_VITA_OPT
    psp_.reset();
#endif
    for(auto& [h,t]:textures_){gxm::free_image(t.image);for(auto& f:t.faces)gxm::free_image(f);}
    for(auto& [k,s]:targets_)gxm::free_surface(s);
    gxm::free_surface(back_);gxm::free_image(back_image_);
    for(auto& [k,b]:buffers_)gxm::release_later(b.data);
}
#if OR2_VITA_OPT
void GxmD3D9Device::draw_psp_stage(const std::vector<platform::psp::Submission>& batch){
    flush();bind_target(true);apply_state();
    // Direct calls replace GXM state only. The D3D shadow state still belongs to the PC scene.
    // Clear the device cache even if a native shader/texture fails midway through submission.
    struct Restore {GxmD3D9Device& d;~Restore(){d.invalidate_state();}} restore{*this};
    if(!psp_)psp_=std::make_unique<GxmPspRenderer>();
    psp_->draw(batch,soft_viewport_.w,soft_viewport_.h,clip_bias());
    for(const auto& s:batch)for(auto id:s.model->objects.at(s.object).meshes.at(s.mesh).draws[s.pass]){
        const auto& draw=s.model->draws[id];++submitted_draws;++native_draws;
        triangles_drawn+=draw.primitive==3?draw.vertices/3:draw.vertices-2;
    }
}
#endif
void GxmD3D9Device::patch_utility(Utility& u,const char* vs,const char* fs,bool uv){
    std::string error;
        if(!gxm::program(vs,false,u.vertex,error)||!gxm::program(fs,true,u.fragment,error))throw std::runtime_error("Vita GXM utility program: "+error);
        SceGxmVertexAttribute a[2]{};unsigned n=0;
        a[n++]={0,0,SCE_GXM_ATTRIBUTE_FORMAT_F32,2,std::uint16_t(resource(u.vertex.gxp,"a_position"))};
        if(uv)a[n++]={0,8,SCE_GXM_ATTRIBUTE_FORMAT_F32,2,std::uint16_t(resource(u.vertex.gxp,"a_uv"))};
        const SceGxmVertexStream s{std::uint16_t(uv?16:8),SCE_GXM_INDEX_SOURCE_INDEX_16BIT};
        if(sceGxmShaderPatcherCreateVertexProgram(gxm::patcher(),u.vertex.id,a,n,&s,1,&u.vp)<0)throw std::runtime_error("Vita GXM utility vertex program");
        // fp[0]: every channel written; fp[1]: none (a depth/stencil-only clear).
        SceGxmBlendInfo none{};none.colorMask=SCE_GXM_COLOR_MASK_NONE;
        if(sceGxmShaderPatcherCreateFragmentProgram(gxm::patcher(),u.fragment.id,SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,nullptr,u.vertex.gxp,&u.fp[0])<0||
           sceGxmShaderPatcherCreateFragmentProgram(gxm::patcher(),u.fragment.id,SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,&none,u.vertex.gxp,&u.fp[1])<0)
            throw std::runtime_error("Vita GXM utility fragment program");
        u.depth=gxm::parameter(u.vertex.gxp,"depth");u.colour=gxm::parameter(u.fragment.gxp,"colour");u.sampler=resource(u.fragment.gxp,"image");
}
void GxmD3D9Device::make_utilities(){
    patch_utility(clear_,ClearVertex,ClearFragment,false);
    patch_utility(copy_,CopyVertex,CopyFragment,true);
}
void GxmD3D9Device::resize_back_buffer(unsigned w,unsigned h){
    vita_trace("gxm device back buffer");
    if(back_image_.data&&back_.width==w&&back_.height==h)return;
    if(back_image_.data){gxm::free_surface(back_);gxm::free_image(back_image_);}
    if(!gxm::make_linear_image(back_image_,w,h,nullptr)||!gxm::make_surface(back_,back_image_.data,w,h,true))
        throw std::runtime_error("Vita GXM: out of video memory (back buffer)");
    back_handle_=gxm::texture_handle(&back_image_.texture,back_handle_);
    invalidate_state();
}
std::uint32_t GxmD3D9Device::create_texture_from_file(const platform::PcTextureFileRequest& q){
    Object o;o.kind=KTexture;std::string error;
    if(!platform::pc_texture_file_parse(q,o.texture,error)){errors.push_back(error);return 0;}   // R102: parsed ahead when it was
    for(const auto& f:o.texture.faces)for(const auto& l:f)texture_bytes+=l.data.size();
    Texture t;t.cube=o.texture.cube;t.width=o.texture.width;t.height=o.texture.height;
    if(!gxm::make_dds_image(t.image,o.texture)){char m[96];std::snprintf(m,sizeof m,"Vita GXM texture %ux%u: out of memory",t.width,t.height);errors.push_back(m);return 0;}
    // The GPU copy is the only one kept (the level sizes stay for GetLevelDesc).
    for(auto& f:o.texture.faces)for(auto& l:f)std::vector<std::uint8_t>().swap(l.data);
    o.rgba.resize(o.texture.faces.size());
    const auto handle=add_object(std::move(o));   // R18x: the shared handle counter (or the relay's reserved handle)
    textures_[handle]=t;return handle;
}
// Render-target textures (created empty) get their linear image when first drawn to or sampled.
GxmD3D9Device::Texture* GxmD3D9Device::texture(std::uint32_t handle){
    if(!handle)return nullptr;
    if(auto it=textures_.find(handle);it!=textures_.end())return &it->second;
    auto* o=object(handle);if(!o||o->kind!=KTexture||o->texture.faces.empty())return nullptr;
    Texture t;t.cube=o->texture.cube;t.width=o->texture.width;t.height=o->texture.height;
    auto data=[&](unsigned f)->const std::uint8_t*{return f<o->rgba.size()&&!o->rgba[f].empty()&&!o->rgba[f][0].empty()?o->rgba[f][0].data():nullptr;};
    if(t.cube&&o->texture.faces.size()==6u){   // the reflection cube: drawn to, six 2D faces (as the vitaGL device)
        t.split=true;
        for(unsigned f=0;f<6;++f){const auto& level=o->texture.faces[f][0];
            if(!gxm::make_linear_image(t.faces[f],level.width,level.height,data(f)))throw std::runtime_error("Vita GXM: out of video memory (cube face)");}
        return &(textures_[handle]=t);
    }
    const auto& level=o->texture.faces[0][0];
    if(!gxm::make_linear_image(t.image,level.width,level.height,data(0)))throw std::runtime_error("Vita GXM: out of video memory (render target)");
    return &(textures_[handle]=t);
}
void GxmD3D9Device::release(std::uint32_t handle){
    if(!object(handle))return;
    ++state_serial_;
    const auto kind=object(handle)->kind;
    PcSoftD3D9Device::release(handle);if(object(handle))return;
    if(kind==1u)if(auto it=buffers_.find(handle);it!=buffers_.end()){gxm::release_later(it->second.data);buffers_.erase(it);}
    if(kind==KTexture){
        for(auto it=targets_.begin();it!=targets_.end();)
            if(std::uint32_t(it->first>>16)==handle){gxm::free_surface(it->second);it=targets_.erase(it);invalidate_state();}
            else ++it;
        if(auto it=textures_.find(handle);it!=textures_.end()){gxm::free_image(it->second.image);for(auto& f:it->second.faces)gxm::free_image(f);textures_.erase(it);}
    }
}
void GxmD3D9Device::unlock_rect(std::uint32_t handle){
    auto* s=object(handle);const auto parent=s&&s->kind==KSurface?s->parent:0;PcSoftD3D9Device::unlock_rect(handle);
    if(!parent)return;auto* t=texture(parent);s=object(handle);auto* p=object(parent);if(!t||!s||!p||s->level)return;
    const auto& rgba=p->rgba[s->face][s->level];if(rgba.empty())return;
    auto& image=t->split?t->faces[s->face]:t->image;
    if(!image.linear)return;
    const std::uint64_t key=(std::uint64_t(parent)<<16)|(s->face<<8);
    if(targets_.count(key)){   // a render target: its surface points at the texels, written in place
        auto* out=static_cast<std::uint8_t*>(image.data);
        for(unsigned y=0;y<s->height&&y<image.height;++y)std::memcpy(out+std::size_t(y)*image.stride()*4u,rgba.data()+std::size_t(y)*s->width*4u,std::size_t(std::min(s->width,image.width))*4u);
        return;
    }
    // A new block each time (the title movie updates its texture every frame; the GPU may still read the last one).
    gxm::update_linear_image(image,rgba.data(),s->width,s->height);
}
void GxmD3D9Device::set_render_target(std::uint32_t index,std::uint32_t surface){
    if(surface!=colour_target_){flush();++state_serial_;}
    PcSoftD3D9Device::set_render_target(index,surface);
}
void GxmD3D9Device::set_depth_stencil_surface(std::uint32_t surface){
    if(surface!=depth_target_){flush();++state_serial_;}
    PcSoftD3D9Device::set_depth_stencil_surface(surface);
}
bool GxmD3D9Device::ui_draw()const{return ui_rect_&&(layer_2d_||enhancements::ui_layer_flush())&&colour_target_==BackBuffer;}
float GxmD3D9Device::ui_side()const{
    if(!ui_full_||!ui_draw()||soft_viewport_.x!=0||soft_viewport_.w!=float(back_width_)||!back_.height)return 0;
    const float s=(float(back_.width)*float(back_height_)/float(back_.height)-float(back_width_))*0.5f;
    return s>0?s:0;
}
gxm::Surface* GxmD3D9Device::surface_of_target(std::uint32_t target){
    if(target==BackBuffer)return &back_;
    auto* s=object(target);if(!s||!s->parent)throw std::runtime_error("Vita GXM: invalid colour surface");
    const std::uint64_t key=(std::uint64_t(s->parent)<<16)|(s->face<<8)|s->level;
    if(auto it=targets_.find(key);it!=targets_.end())return &it->second;
    auto* t=texture(s->parent);if(!t)throw std::runtime_error("Vita GXM: render target without texture");
    auto& image=t->split?t->faces[s->face]:t->image;
    if(!image.linear||s->level)throw std::runtime_error("Vita GXM: render target texture is not linear");
    auto& surface=targets_[key];
    if(!gxm::make_surface(surface,image.data,image.width,image.height,true))throw std::runtime_error("Vita GXM: out of video memory (render target depth)");
    return &surface;
}
void GxmD3D9Device::bind_target(bool draw){
    auto* surface=surface_of_target(colour_target_);
    if(gxm::bind(surface))invalidate_state();
    // D3D9 viewport in target pixels; the back buffer may be larger than the PC's 640x480.
    const bool back=colour_target_==BackBuffer;
    float sx=back?float(back_.width)/float(back_width_):1.f,sy=back?float(back_.height)/float(back_height_):1.f,ox=0.f;
    // 16:9: a 2D layer draw keeps the PC's 4:3 in the middle, or spans the width for the race HUD.
    if(draw&&back&&ui_draw()&&batch_rhw_){const float w4=float(back_.height)*4.f/3.f;ox=std::floor((float(back_.width)-w4)*0.5f);sx=w4/float(back_width_);}
    int x=int(std::lround(ox+soft_viewport_.x*sx)),y=int(std::lround(soft_viewport_.y*sy));
    int w=int(std::lround(soft_viewport_.w*sx)),h=int(std::lround(soft_viewport_.h*sy));
    if(draw&&batch_rhw_&&ui_side()>0){x=0;w=int(back_.width);}   // the whole width: PC units [-side, 640 + side]
    std::int32_t zn,zf;std::memcpy(&zn,&soft_viewport_.min_z,4);std::memcpy(&zf,&soft_viewport_.max_z,4);
    const std::array<std::int32_t,6> viewport{x,y,w,h,zn,zf};
    if(applied_viewport_valid_&&viewport==applied_viewport_)return;
    applied_viewport_=viewport;applied_viewport_valid_=true;
    auto* c=gxm::context();
    // The vertex programs negate y: clip y -1 (D3D9's top) lands on row y, the first stored row.
    sceGxmSetViewport(c,float(x)+float(w)*0.5f,float(w)*0.5f,float(y)+float(h)*0.5f,float(h)*0.5f,
        soft_viewport_.min_z,soft_viewport_.max_z-soft_viewport_.min_z);
    const int x0=std::max(0,x),y0=std::max(0,y),x1=std::min(int(surface->width),x+w)-1,y1=std::min(int(surface->height),y+h)-1;
    if(x1>=x0&&y1>=y0)sceGxmSetRegionClip(c,SCE_GXM_REGION_CLIP_OUTSIDE,unsigned(x0),unsigned(y0),unsigned(x1),unsigned(y1));
}
void GxmD3D9Device::clear(std::uint32_t flags,std::uint32_t colour,float z,std::uint32_t stencil){
    DrawSample sample;
    flush();
    if(count_only)return;
    bind_target();
    const bool c=(flags&1u)!=0u,d=(flags&2u)&&depth_target_,s=(flags&4u)&&depth_target_;
    if(!c&&!d&&!s)return;
    if(g_vita_debug==10u&&(frame_index_%150u==0u||((flags&2u)&&z!=1.f))){char t[140];std::snprintf(t,sizeof t,"clear flags=%x colour=%08x z=%.2f target=%x depth=%x vpz=%.2f..%.2f",flags,colour,z,colour_target_,depth_target_,soft_viewport_.min_z,soft_viewport_.max_z);vita_trace(t);}
    auto* ctx=gxm::context();
    // D3D9 clears to z itself, whatever the viewport's MinZ / MaxZ: depth range 0..1 for this quad.
    const auto& v=applied_viewport_;
    sceGxmSetViewport(ctx,float(v[0])+float(v[2])*0.5f,float(v[2])*0.5f,float(v[1])+float(v[3])*0.5f,float(v[3])*0.5f,0.f,1.f);
    sceGxmSetCullMode(ctx,SCE_GXM_CULL_NONE);sceGxmSetTwoSidedEnable(ctx,SCE_GXM_TWO_SIDED_DISABLED);
    sceGxmSetFrontDepthFunc(ctx,SCE_GXM_DEPTH_FUNC_ALWAYS);sceGxmSetFrontDepthWriteEnable(ctx,d?SCE_GXM_DEPTH_WRITE_ENABLED:SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetFrontDepthBias(ctx,0,0);
    const auto op=s?SCE_GXM_STENCIL_OP_REPLACE:SCE_GXM_STENCIL_OP_KEEP;
    sceGxmSetFrontStencilFunc(ctx,SCE_GXM_STENCIL_FUNC_ALWAYS,op,op,op,0xff,s?0xff:0);sceGxmSetFrontStencilRef(ctx,stencil&255u);
    sceGxmSetVertexProgram(ctx,clear_.vp);sceGxmSetFragmentProgram(ctx,clear_.fp[c?0:1]);
    void* ub=nullptr;
    sceGxmReserveVertexDefaultUniformBuffer(ctx,&ub);if(clear_.depth)sceGxmSetUniformDataF(ub,clear_.depth,0,1,&z);
    sceGxmReserveFragmentDefaultUniformBuffer(ctx,&ub);
    const float rgba[4]{float((colour>>16)&255)/255.f,float((colour>>8)&255)/255.f,float(colour&255)/255.f,float(colour>>24)/255.f};
    if(clear_.colour)sceGxmSetUniformDataF(ub,clear_.colour,0,4,rgba);
    auto* p=static_cast<float*>(gxm::temp(8*sizeof(float)));if(!p)return;
    const float q[8]{-1,-1,1,-1,1,1,-1,1};std::memcpy(p,q,sizeof q);
    sceGxmSetVertexStream(ctx,0,p);
    sceGxmDraw(ctx,SCE_GXM_PRIMITIVE_TRIANGLES,SCE_GXM_INDEX_FORMAT_U16,quad_indices_,6);
    const auto viewport=applied_viewport_;invalidate_state();
    applied_viewport_=viewport;applied_viewport_valid_=false;
}
void GxmD3D9Device::stretch_rect(std::uint32_t src,const std::int32_t* src_rect,std::uint32_t dst,const std::int32_t* dst_rect,std::uint32_t filter){
    if(src==dst)return;
    if(src_rect||dst_rect){errors.push_back("StretchRect: rectangles are not supported");return;}
    flush();
    const SceGxmTexture* source=nullptr;
    if(src==BackBuffer)source=&back_image_.texture;
    else if(auto* s=object(src);s&&s->parent)if(auto* t=texture(s->parent))source=sampled(*t,s->face);
    gxm::Surface* target=nullptr;
    try{target=surface_of_target(dst);}catch(...){}
    if(!source||!target){errors.push_back("StretchRect: not a colour surface");return;}
    gxm::bind(target);invalidate_state();
    auto* ctx=gxm::context();
    sceGxmSetViewport(ctx,float(target->width)*0.5f,float(target->width)*0.5f,float(target->height)*0.5f,-float(target->height)*0.5f,0.5f,0.5f);
    sceGxmSetRegionClip(ctx,SCE_GXM_REGION_CLIP_OUTSIDE,0,0,target->width-1u,target->height-1u);
    sceGxmSetCullMode(ctx,SCE_GXM_CULL_NONE);sceGxmSetTwoSidedEnable(ctx,SCE_GXM_TWO_SIDED_DISABLED);
    sceGxmSetFrontDepthFunc(ctx,SCE_GXM_DEPTH_FUNC_ALWAYS);sceGxmSetFrontDepthWriteEnable(ctx,SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetFrontDepthBias(ctx,0,0);
    sceGxmSetFrontStencilFunc(ctx,SCE_GXM_STENCIL_FUNC_ALWAYS,SCE_GXM_STENCIL_OP_KEEP,SCE_GXM_STENCIL_OP_KEEP,SCE_GXM_STENCIL_OP_KEEP,0,0);
    sceGxmSetVertexProgram(ctx,copy_.vp);sceGxmSetFragmentProgram(ctx,copy_.fp[0]);
    const bool arcade=filter==platform::ArcadeGlowFilter;
    SceGxmTexture t=*source;const auto f=filter==2u||arcade?SCE_GXM_TEXTURE_FILTER_LINEAR:SCE_GXM_TEXTURE_FILTER_POINT;
    sceGxmTextureSetMinFilter(&t,f);sceGxmTextureSetMagFilter(&t,f);
    sceGxmTextureSetUAddrMode(&t,SCE_GXM_TEXTURE_ADDR_CLAMP);sceGxmTextureSetVAddrMode(&t,SCE_GXM_TEXTURE_ADDR_CLAMP);
    sceGxmSetFragmentTexture(ctx,unsigned(copy_.sampler),&t);
    auto* p=static_cast<float*>(gxm::temp(16*sizeof(float)));if(!p)return;
    const auto uv=arcade?platform::ArcadeGlowReduce:platform::GlowSampleRect{0,0,1,1};
    const float u1=uv.x+uv.width,v1=uv.y+uv.height;
    const float q[16]{-1,1,uv.x,uv.y, 1,1,u1,uv.y, 1,-1,u1,v1, -1,-1,uv.x,v1};std::memcpy(p,q,sizeof q);
    sceGxmSetVertexStream(ctx,0,p);
    sceGxmDraw(ctx,SCE_GXM_PRIMITIVE_TRIANGLES,SCE_GXM_INDEX_FORMAT_U16,quad_indices_,6);
    invalidate_state();
}
void GxmD3D9Device::query_issue(std::uint32_t handle,std::uint32_t flags){
    if(handle<QueryBase||handle-QueryBase>=queries_.size()||handle-QueryBase>=gxm::MaxQueries)return;
    flush();
    if(count_only)return;
    bind_target();
    if(flags&2u){if(active_query_&&active_query_!=handle){gxm::query_end();query_fence_[active_query_]=gxm::fence_value();}
        gxm::query_begin(handle-QueryBase);active_query_=handle;query_fence_.erase(handle);}
    if((flags&1u)&&active_query_==handle){gxm::query_end();query_fence_[handle]=gxm::fence_value();active_query_=0;}
}
std::uint32_t GxmD3D9Device::query_get_data(std::uint32_t handle,std::uint32_t& samples){
    samples=0;if(handle<QueryBase||handle-QueryBase>=queries_.size())return 1;
    if(active_query_==handle)return 1;
    auto it=query_fence_.find(handle);if(it==query_fence_.end())return 0;   // never issued: complete, 0 samples
    if(!gxm::fence_done(it->second))return 1;
    samples=gxm::query_result(handle-QueryBase);return 0;
}
void GxmD3D9Device::begin_frame(){layer_2d_=false;batch_.clear();invalidate_state();++frame_index_;}
void GxmD3D9Device::end_frame(){
    flush();
    if(g_vita_debug&&frame_index_%60u==0u){
        char t[240];std::snprintf(t,sizeof t,"draw cpu per frame: gpu-vs %.2fms/%llu cpu-vs %.2fms/%llu up %.2fms/%llu points %.2fms/%llu",
            double(draw_us_[0])/60000.,(unsigned long long)(draw_count_[0]/60u),double(draw_us_[1])/60000.,(unsigned long long)(draw_count_[1]/60u),
            double(draw_us_[2])/60000.,(unsigned long long)(draw_count_[2]/60u),double(draw_us_[3])/60000.,(unsigned long long)(draw_count_[3]/60u));
        vita_trace(t);for(unsigned k=0;k<4u;++k)draw_us_[k]=draw_count_[k]=0;}
    if((g_vita_debug||g_vita_timing_log)&&frame_index_%300u==0u){char t[260];std::snprintf(t,sizeof t,"device draw calls (sampled): %.2f ms per frame; prepare %.2f programs %.2f uniforms %.2f textures %.2f draw %.2f up %.2f native-rest %.2f buffers %.2f",
        double(g_sampled_us)/300000.,double(g_part_us[0])/300000.,double(g_part_us[1])/300000.,double(g_part_us[2])/300000.,double(g_part_us[3])/300000.,double(g_part_us[4])/300000.,double(g_part_us[5])/300000.,double(g_part_us[6])/300000.,double(g_part_us[7])/300000.);
        vita_trace(t);g_sampled_us=0;for(auto& v:g_part_us)v=0;}
    if((g_vita_debug||g_vita_timing_log)&&frame_index_%300u==0u){char t[160];std::snprintf(t,sizeof t,"buffer uploads per frame: %.1f (%.1f new blocks), %.1f KB",
        double(uploads_)/300.,double(uploads_new_)/300.,double(upload_bytes_)/300./1024.);vita_trace(t);upload_bytes_=uploads_=uploads_new_=0;}
    // Any diagnostic mode: the PC picture every 300 frames to ux0:app/ORUN20060/vita-frame-N.ppm (10 at most).
    static unsigned frames=0;
    if(g_vita_debug&&++frames%300u==0u&&frames<=3000u){
        gxm::finish();invalidate_state();
        char name[96];std::snprintf(name,sizeof name,"%s/vita-frame-%u.ppm",vita_root(),frames/300u);
        if(std::FILE* f=std::fopen(name,"wb")){
            std::fprintf(f,"P6\n%u %u\n255\n",back_image_.width,back_image_.height);
            const auto* pixels=static_cast<const std::uint8_t*>(back_image_.data);
            std::vector<std::uint8_t> row(std::size_t(back_image_.width)*3u);
            for(unsigned y=0;y<back_image_.height;++y){const auto* r=pixels+std::size_t(y)*back_image_.stride()*4u;
                for(unsigned x=0;x<back_image_.width;++x){row[x*3]=r[x*4];row[x*3+1]=r[x*4+1];row[x*3+2]=r[x*4+2];}
                std::fwrite(row.data(),1,row.size(),f);}
            std::fclose(f);}
        vita_trace(name);
    }
}
// Transformed vertices to triangles in D3D9 clip space (pretransformed XYZRHW pixels too), with the
// D3D9 half-pixel offset, as the Vulkan device does.
void GxmD3D9Device::raster(const Vertex* vertices,unsigned count){
    if(count<3)return;batch_rhw_=pretransformed_;
    const float side=pretransformed_?ui_side():0.f;
    auto push=[&](const Vertex& source){auto v=source;
        if(pretransformed_){const float w=1.f/v.pos[3];v.pos[0]=(2*(v.pos[0]+.5f-(soft_viewport_.x-side))/(soft_viewport_.w+2*side)-1)*w;
            v.pos[1]=(1-2*(v.pos[1]+.5f-soft_viewport_.y)/soft_viewport_.h)*w;v.pos[2]*=w;v.pos[3]=w;}
        else{v.pos[0]+=v.pos[3]/soft_viewport_.w;v.pos[1]-=v.pos[3]/soft_viewport_.h;}
        batch_.push_back(v);};
    for(unsigned i=1;i+1<count;++i){push(vertices[0]);push(vertices[i]);push(vertices[i+1]);++triangles_drawn;}
}
void GxmD3D9Device::clipped_triangle(const Vertex& a,const Vertex& b,const Vertex& c){
    auto inside=[](const Vertex& v){return v.pos[2]>=0.f&&v.pos[3]-v.pos[2]>=0.f&&v.pos[3]>1e-6f;};
    if(inside(a)&&inside(b)&&inside(c)){const Vertex vertices[]{a,b,c};raster(vertices,3);return;}
    Vertex first[8],second[8];first[0]=a;first[1]=b;first[2]=c;
    auto* polygon=first;auto* output=second;unsigned count=3;
    auto lerp=[](const Vertex& p,const Vertex& q,float t){Vertex r;
        for(unsigned i=0;i<4;++i)r.pos[i]=p.pos[i]+(q.pos[i]-p.pos[i])*t;
        for(unsigned i=0;i<2;++i)r.d[i]=platform::pc_shader::lrp(platform::pc_shader::v4(t),q.d[i],p.d[i]);
        for(unsigned i=0;i<8;++i)r.t[i]=platform::pc_shader::lrp(platform::pc_shader::v4(t),q.t[i],p.t[i]);
        r.fog=p.fog+(q.fog-p.fog)*t;return r;};
    for(unsigned plane=0;plane<2;++plane){
        unsigned written=0;
        for(unsigned i=0;i<count;++i){const auto& p=polygon[i];const auto& q=polygon[(i+1)%count];
            const float dp=plane==0?p.pos[2]:p.pos[3]-p.pos[2],dq=plane==0?q.pos[2]:q.pos[3]-q.pos[2];
            if(dp>=0.f)output[written++]=p;
            if((dp>=0.f)!=(dq>=0.f))output[written++]=lerp(p,q,dp/(dp-dq));
        }
        count=written;std::swap(polygon,output);if(count<3)return;
    }
    for(unsigned i=0;i<count;++i)if(!(polygon[i].pos[3]>1e-6f))return;
    raster(polygon,count);
}
std::uint32_t GxmD3D9Device::draw_indexed_primitive(std::uint32_t type,std::int32_t base,std::uint32_t min,std::uint32_t vertices,std::uint32_t start,std::uint32_t count){
    DrawSample sample;
    DrawTimer timer(draw_us_,draw_count_,4u);
    batch_.clear();
    ++native_rejects[8];
    auto* ib=object(indices);if(!ib){++native_rejects[9];return 1;}
    const std::size_t total=type==5?std::size_t(count)+2:type==4?std::size_t(count)*3:0;
    if(!total||(std::size_t(start)+total)*2>ib->bytes.size()){++native_rejects[10];return 1;}
    if(hash_draws)hash_draw(1,{type,std::uint32_t(base),min,vertices,start,count});
    if(count_only||!count){++native_rejects[11];return 0;}
    auto* decl=object(declaration);auto* vs=object(vertex_shader);if(!decl||!vs||vs->kind!=3){++native_rejects[0];return 1;}
    timer.kind=0u;if(draw_native(type,base,start,count))return 0;
    timer.kind=1u;
    struct Input {const std::vector<std::uint8_t>* bytes{};std::size_t offset{};std::uint32_t stride{},type{},registers{};};
    std::vector<Input> inputs;
    for(const auto& e:decl->elements){
        if(e.stream==platform::PcDeclEndStream)break;
        const auto& stream=streams.at(e.stream);auto* buffer=object(stream.buffer);if(!buffer)return 1;
        std::uint32_t registers=0;
        for(const auto& input:vs->program.inputs)if(input.usage==e.usage&&input.usage_index==e.usage_index){if(input.reg>=16)return 1;registers|=1u<<input.reg;}
        inputs.push_back({&buffer->bytes,std::size_t(stream.offset)+e.offset,stream.stride,e.type,registers});
    }
    static std::array<V4,256> constants;
    for(unsigned i=0;i<256;++i)constants[i]={vs_constants[i][0],vs_constants[i][1],vs_constants[i][2],vs_constants[i][3]};
    if(indexed_vertices_.empty()){indexed_vertices_.resize(65536);vertex_epochs_.resize(65536);}
    if(++vertex_epoch_==0){std::fill(vertex_epochs_.begin(),vertex_epochs_.end(),0);vertex_epoch_=1;}
    auto index=[&](std::size_t k){std::uint16_t i;std::memcpy(&i,ib->bytes.data()+k*2,2);return i;};
    auto shade=[&](std::uint16_t i,Vertex& out){
        platform::pc_shader::VsState state;state.C=constants.data();for(auto& v:state.V)v={0,0,0,1};
        const auto address=std::int64_t(base)+i;if(address<0)return false;
        for(const auto& binding:inputs){
            const auto at=std::uint64_t(address)*binding.stride+binding.offset;
            const unsigned need=binding.type<=3?4u*(binding.type+1):4u;
            if(at>binding.bytes->size()||need>binding.bytes->size()-at)return false;
            if(!binding.registers)continue;
            const auto* data=binding.bytes->data()+std::size_t(at);V4 value{0,0,0,1};
            if(binding.type<=3)std::memcpy(&value,data,need);
            else if(binding.type==4)value={data[2]/255.f,data[1]/255.f,data[0]/255.f,data[3]/255.f};
            else if(binding.type==5)value={float(data[0]),float(data[1]),float(data[2]),float(data[3])};
            for(unsigned mask=binding.registers;mask;mask&=mask-1)state.V[unsigned(__builtin_ctz(mask))]=value;
        }
        platform::pc_shader_run_vs(vs->program,state);std::memcpy(out.pos,&state.oPos,16);
        out.d[0]=unit(state.oD[0]);out.d[1]=unit(state.oD[1]);
        for(unsigned k=0;k<8;++k)out.t[k]=state.oT[k];
        out.fog=unit(state.oFog.x);return true;};
    auto vertex=[&](std::uint16_t i)->const Vertex*{
        if(vertex_epochs_[i]!=vertex_epoch_){
            if(!shade(i,indexed_vertices_[i]))return nullptr;
            vertex_epochs_[i]=vertex_epoch_;
        }return &indexed_vertices_[i];};
    batch_.reserve(std::size_t(count)*3);
    OR2_PERF_ZONE("vita CPU vertex shader (indexed)");
    for(std::uint32_t p=0;p<count;++p){
        const auto at=std::size_t(start)+(type==5?p:std::size_t(p)*3);
        auto a=index(at),b=index(at+1),c=index(at+2);if(type==5&&(p&1))std::swap(a,b);
        const auto* va=vertex(a);const auto* vb=vertex(b);const auto* vc=vertex(c);
        if(!va||!vb||!vc)return 1;
        pretransformed_=false;clipped_triangle(*va,*vb,*vc);
    }
    flush();return 0;
}
void GxmD3D9Device::draw_primitive_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    DrawSample sample;PartSample up_part(5);
    // The D3DX sprite and the point path set and restore states directly (not through the setters).
    ++state_serial_;bump_serial_=true;
    DrawTimer timer(draw_us_,draw_count_,type==1u?3u:2u);
    batch_.clear();
    if(type==1){
        // Point sprites (particles 41A6F0 / 41AE40): quads, as the Vulkan device draws them.
        if(!data||!count||count_only)return;
        if(fvf_!=0x42||stride<16||vertex_shader){errors.push_back("Vita point sprite: unsupported vertex layout");return;}
        const auto wvp=transform_wvp();
        auto transform=[](const float* v,const std::array<float,16>& m){std::array<float,4> out{};
            for(unsigned k=0;k<4;++k)out[k]=v[0]*m[k]+v[1]*m[4+k]+v[2]*m[8+k]+v[3]*m[12+k];return out;};
        const float minimum=f(render[155]),maximum=render[166]?f(render[166]):64.f;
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
            if(!std::isfinite(size))continue;
            size=std::clamp(size,minimum,maximum);
            const float dx=size*clip[3]/soft_viewport_.w,dy=size*clip[3]/soft_viewport_.h;
            Vertex q[4]{};
            for(unsigned k=0;k<4;++k){auto& v=q[k];std::copy(clip.begin(),clip.end(),v.pos);
                v.pos[0]+=(k&1)?dx:-dx;v.pos[1]+=(k&2)?-dy:dy;
                v.d[0]={float((colour>>16)&255)/255.f,float((colour>>8)&255)/255.f,float(colour&255)/255.f,float(colour>>24)/255.f};v.fog=1;
                for(auto& uv:v.t)uv=render[156]?V4{float(k&1),float((k>>1)&1),0,1}:V4{0,0,0,1};}
            const Vertex a[]{q[0],q[1],q[2]},b[]{q[2],q[1],q[3]};raster(a,3);raster(b,3);
        }
        const auto cull=render[RS_CULLMODE];render[RS_CULLMODE]=CULL_NONE;
        try{flush();}catch(...){render[RS_CULLMODE]=cull;throw;}
        render[RS_CULLMODE]=cull;return;
    }
    if(!hash_draws&&data&&count&&!count_only&&targets_consistent()){
        if(draw_native_up(type,count,data,stride)){timer.kind=0u;return;}
        if(g_vita_debug!=29u&&draw_ffp_up(type,count,data,stride)){timer.kind=0u;return;}   // 29: diagnostic, the CPU path
        if(up_offscreen(type,count,data,stride))return;
    }
    {OR2_PERF_ZONE("vita CPU vertices (user pointer)");PcSoftD3D9Device::draw_primitive_up(type,count,data,stride);}
    flush();
}
void GxmD3D9Device::apply_state(){
    const std::array<std::uint32_t,26> words{render[RS_CULLMODE],depth_target_!=0u,render[RS_ZENABLE],render[RS_ZFUNC],render[RS_ZWRITEENABLE],
        render[RS_STENCILENABLE],render[53],render[54],render[55],render[56],render[57],render[58],render[59],
        render[RS_DEPTHBIAS],render[RS_SLOPESCALEDEPTHBIAS],g_vita_debug,0,0,0,0,0,0,0,0,0,0};
    if(applied_state_valid_&&words==applied_state_)return;
    applied_state_=words;applied_state_valid_=true;
    auto* c=gxm::context();
    if(g_vita_debug==4u||g_vita_debug==5u){sceGxmSetCullMode(c,SCE_GXM_CULL_NONE);sceGxmSetFrontDepthFunc(c,SCE_GXM_DEPTH_FUNC_ALWAYS);
        sceGxmSetFrontDepthWriteEnable(c,SCE_GXM_DEPTH_WRITE_DISABLED);
        sceGxmSetFrontStencilFunc(c,SCE_GXM_STENCIL_FUNC_ALWAYS,SCE_GXM_STENCIL_OP_KEEP,SCE_GXM_STENCIL_OP_KEEP,SCE_GXM_STENCIL_OP_KEEP,0,0);
        sceGxmSetFrontDepthBias(c,0,0);return;}
    // The screen-space winding is D3D9's (y negated in the vertex programs, the viewport flips it back).
    const auto cull=render[RS_CULLMODE];
    sceGxmSetCullMode(c,cull==CULL_NONE?SCE_GXM_CULL_NONE:cull==CULL_CW?SCE_GXM_CULL_CW:SCE_GXM_CULL_CCW);
    sceGxmSetTwoSidedEnable(c,SCE_GXM_TWO_SIDED_DISABLED);
    const bool depth=depth_target_!=0u&&render[RS_ZENABLE]!=0u&&g_vita_debug!=13u;
    sceGxmSetFrontDepthFunc(c,depth?depth_func(render[RS_ZFUNC]):SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(c,depth&&render[RS_ZWRITEENABLE]?SCE_GXM_DEPTH_WRITE_ENABLED:SCE_GXM_DEPTH_WRITE_DISABLED);
    if(render[RS_STENCILENABLE]&&depth_target_){
        sceGxmSetFrontStencilFunc(c,stencil_func(render[56]),stencil_op(render[53]),stencil_op(render[54]),stencil_op(render[55]),
            std::uint8_t(render[58]&255u),std::uint8_t(render[59]&255u));
        sceGxmSetFrontStencilRef(c,render[57]&255u);
    }else sceGxmSetFrontStencilFunc(c,SCE_GXM_STENCIL_FUNC_ALWAYS,SCE_GXM_STENCIL_OP_KEEP,SCE_GXM_STENCIL_OP_KEEP,SCE_GXM_STENCIL_OP_KEEP,0,0);
    // D3DRS_DEPTHBIAS is added to z by the vertex programs (clip_bias); the slope-scaled bias here.
    sceGxmSetFrontDepthBias(c,int(f(render[RS_SLOPESCALEDEPTHBIAS])),0);
}
std::uint32_t GxmD3D9Device::blend_key()const{
    std::uint32_t mask=render[RS_COLORWRITEENABLE]&15u;
    if(!render[RS_ALPHABLENDENABLE])return mask<<28;
    auto src=render[RS_SRCBLEND],dst=render[RS_DESTBLEND];
    if(src==12u){src=5u;dst=6u;}else if(src==13u){src=6u;dst=5u;}
    auto srca=src,dsta=dst,opa=render[RS_BLENDOP];
    if(render[RS_SEPARATEALPHABLENDENABLE]){srca=render[RS_SRCBLENDALPHA];dsta=render[RS_DESTBLENDALPHA];opa=render[RS_BLENDOPALPHA];}
    return (mask<<28)|1u|(blend_factor(src)<<1)|(blend_factor(dst)<<5)|(blend_factor(srca)<<9)|(blend_factor(dsta)<<13)|
        (blend_func(render[RS_BLENDOP])<<17)|(blend_func(opa)<<20);
}
const GxmD3D9Device::Program& GxmD3D9Device::program(const FragmentKey& key,const VertexKey* native){
    auto& w=key_words_;w.clear();
    if(native){w.push_back(1u);w.push_back(native->inputs);w.push_back(native->colours);w.push_back(std::uint32_t(native->blobs.size()));
        for(auto b:native->blobs)w.push_back(std::uint32_t(b));}
    else w.push_back(0u);
    w.push_back(key.kind);w.push_back(key.alpha_func);w.push_back(key.fog_mode);w.push_back(key.fog_depth_w);w.push_back(key.split_cube);
    if(key.kind==0){w.push_back(key.stage_count);w.push_back(key.specular_add);
        for(unsigned i=0;i<key.stage_count;++i){const auto& t=key.stages[i];
            w.push_back(t.colour_op);w.push_back(t.colour_arg[0]);w.push_back(t.colour_arg[1]);w.push_back(t.colour_arg[2]);
            w.push_back(t.alpha_op);w.push_back(t.alpha_arg[0]);w.push_back(t.alpha_arg[1]);w.push_back(t.alpha_arg[2]);
            w.push_back(t.result);w.push_back(t.coord);w.push_back(t.texture);}}
    else{w.push_back(key.texture_2d);w.push_back(key.texture_cube);w.push_back(std::uint32_t(key.blobs.size()));
        for(auto b:key.blobs)w.push_back(std::uint32_t(b));}
    std::uint64_t hash=1469598103934665603ull;for(auto v:w){hash^=v;hash*=1099511628211ull;}
    auto& bucket=fast_programs_[hash];
    for(const auto& e:bucket)if(e.words==w)return *e.program;
    const auto text=(native?native->text():std::string("cpu"))+"#"+key.text();
    if(auto it=programs_.find(text);it!=programs_.end()){bucket.push_back({w,&it->second});return it->second;}
    const auto varyings=key.varyings();
    Program p;
    const bool ffp=native&&native->blobs.size()==1u&&native->blobs[0]==FfpVertexBlob;
    p.rhw=ffp&&(native->inputs&4u);
    const auto vs_text=ffp?vertex_ffp_cg(native->inputs,varyings):native?vertex_native_cg(*native,varyings):vertex_cg(varyings);
    auto vs=vertex_shaders_.find(vs_text);
    if(vs==vertex_shaders_.end()){gxm::Program compiled;
        if(!gxm::program(vs_text,false,compiled,last_shader_error))throw std::runtime_error("Vita GXM vertex program: "+last_shader_error);
        vs=vertex_shaders_.emplace(vs_text,compiled).first;}
    p.vertex=vs->second;
    // The vertex constants the blobs read (all literal C[n]): only that range is copied per draw.
    // Copied as runs of consecutive registers (the blobs read C[0..7] and C[64..74], not all between).
    if(native){bool used[NativeVertexConstants]{};bool all=false;
        for(std::size_t at=vs_text.find("C[");at!=std::string::npos;at=vs_text.find("C[",at+2)){
            if(at>0&&(std::isalnum(static_cast<unsigned char>(vs_text[at-1]))||vs_text[at-1]=='_'))continue;
            const char* q=vs_text.c_str()+at+2;if(!std::isdigit(static_cast<unsigned char>(*q))){all=true;break;}
            const unsigned n=unsigned(std::strtoul(q,nullptr,10));if(n<NativeVertexConstants)used[n]=true;}
        p.constant_runs.clear();p.constants_count=0;
        for(unsigned r=0;r<NativeVertexConstants;){
            if(!all&&!used[r]){++r;continue;}
            unsigned e=r;while(e+1<NativeVertexConstants&&(all||used[e+1]||(e+2<NativeVertexConstants&&used[e+2])))++e;   // a one-register gap is copied too
            p.constant_runs.push_back({std::uint8_t(r),std::uint8_t(e-r+1)});p.constants_count+=e-r+1;r=e+1;}}
    vita_trace(native?"gxm program native":"gxm program cpu");
    const auto fs_text=fragment_cg(key,varyings);
    auto fs=fragment_shaders_.find(fs_text);
    if(fs==fragment_shaders_.end()){gxm::Program compiled;
        if(!gxm::program(fs_text,true,compiled,last_shader_error))throw std::runtime_error("Vita GXM pixel program: "+last_shader_error);
        fs=fragment_shaders_.emplace(fs_text,compiled).first;}
    p.fragment=fs->second;
    static const char* const names[12]{"a_pos","a_d0","a_d1","a_t0","a_t1","a_t2","a_t3","a_t4","a_t5","a_t6","a_t7","a_fog"};
    if(native)for(unsigned r=0;r<16;++r)p.inputs[r]=resource(p.vertex.gxp,"a_v"+std::to_string(r));
    else for(unsigned i=0;i<12;++i)p.attributes[i]=resource(p.vertex.gxp,names[i]);
    const auto* vg=p.vertex.gxp;const auto* fg=p.fragment.gxp;
    p.constants=gxm::parameter(vg,"C");p.clip_fix=gxm::parameter(vg,"clip_fix");
    auto at=[](const SceGxmProgramParameter* q){return q?int(sceGxmProgramParameterGetResourceIndex(q))*4:-1;};
    p.fog_colour=gxm::parameter(fg,"fog_colour");p.fog_params=gxm::parameter(fg,"fog_params");p.alpha_ref=gxm::parameter(fg,"alpha_ref");
    p.tfactor=gxm::parameter(fg,"tfactor");p.pc=gxm::parameter(fg,"PC");p.bump=gxm::parameter(fg,"bump");p.lum=gxm::parameter(fg,"lum");
    for(unsigned s=0;s<4;++s)p.konst[s]=gxm::parameter(fg,("konst"+std::to_string(s)).c_str());
    for(unsigned s=0;s<6;++s){
        int r=resource(fg,key.kind==0?"tex"+std::to_string(s):"tex2d"+std::to_string(s));
        if(r<0)r=resource(fg,key.kind==0?"cube"+std::to_string(s):"texcube"+std::to_string(s));
        p.samplers[s]=r;
    }
    for(unsigned s=0;s<6;++s)if(key.split_cube&(1u<<s)){p.split_stage=int(s);
        for(unsigned f=0;f<6;++f)p.face_samplers[f]=resource(fg,"cf"+std::to_string(s)+"_"+std::to_string(f));}
    p.at_constants=at(p.constants);p.at_clip_fix=at(p.clip_fix);p.at_wvp=at(gxm::parameter(vg,"W"));p.at_fog_colour=at(p.fog_colour);p.at_fog_params=at(p.fog_params);
    p.at_alpha_ref=at(p.alpha_ref);p.at_tfactor=at(p.tfactor);p.at_pc=at(p.pc);p.at_bump=at(p.bump);p.at_lum=at(p.lum);
    for(unsigned s=0;s<4;++s)p.at_konst[s]=at(p.konst[s]);
    p.varyings=varyings;
    p.vertex_uniforms=sceGxmProgramGetDefaultUniformBufferSize(vg)>0;p.fragment_uniforms=sceGxmProgramGetDefaultUniformBufferSize(fg)>0;
    ++compiled_programs;
    auto& stored=programs_[text]=p;bucket.push_back({w,&stored});
    record_program_key(hash,w);   // R18k
    return stored;
}
// ---- R18k: every program built before a race --------------------------------------------------
namespace {
const std::string& program_keys_path(){static const std::string p=std::string(vita_root())+"/cache/gxm_cache/program_keys.bin";return p;}   // R18t: cache/
const char* const BundledProgramKeysPath="app0:gxm_program_keys.bin";
std::uint64_t key_hash(const std::vector<std::uint32_t>& w){std::uint64_t h=1469598103934665603ull;for(auto v:w){h^=v;h*=1099511628211ull;}return h;}
// The key words of GxmD3D9Device::program (its order) back into the keys.
bool keys_from_words(const std::vector<std::uint32_t>& w,FragmentKey& f,VertexKey& v,bool& native){
    std::size_t i=0;auto get=[&](std::uint32_t& x){if(i>=w.size())return false;x=w[i++];return true;};
    std::uint32_t t=0,n=0,x=0;
    if(!get(t))return false;native=t!=0u;
    if(native){if(!get(v.inputs)||!get(v.colours)||!get(n)||n>64u)return false;v.blobs.clear();for(std::uint32_t k=0;k<n;++k){if(!get(x))return false;v.blobs.push_back(std::int32_t(x));}}
    if(!get(f.kind)||!get(f.alpha_func)||!get(f.fog_mode)||!get(t)||!get(f.split_cube))return false;f.fog_depth_w=t!=0u;
    if(f.kind==0u){
        if(!get(f.stage_count)||f.stage_count>4u||!get(t))return false;f.specular_add=t!=0u;
        for(std::uint32_t s=0;s<f.stage_count;++s){auto& st=f.stages[s];
            if(!get(st.colour_op)||!get(st.colour_arg[0])||!get(st.colour_arg[1])||!get(st.colour_arg[2])||!get(st.alpha_op)||!get(st.alpha_arg[0])||
               !get(st.alpha_arg[1])||!get(st.alpha_arg[2])||!get(st.result)||!get(st.coord)||!get(x))return false;
            st.texture=std::uint8_t(x);}
    }else{
        if(!get(f.texture_2d)||!get(f.texture_cube)||!get(n)||n>64u)return false;f.blobs.clear();
        for(std::uint32_t k=0;k<n;++k){if(!get(x))return false;f.blobs.push_back(std::int32_t(x));}
    }
    return i==w.size();
}
void read_keys(const char* path,std::vector<std::vector<std::uint32_t>>& out){
    std::FILE* f=std::fopen(path,"rb");if(!f)return;
    std::uint32_t n=0;
    while(std::fread(&n,4,1,f)==1){
        if(!n||n>1024u)break;
        std::vector<std::uint32_t> w(n);if(std::fread(w.data(),4,n,f)!=n)break;
        out.push_back(std::move(w));
    }
    std::fclose(f);
}
}
void GxmD3D9Device::record_program_key(std::uint64_t hash,const std::vector<std::uint32_t>& words){
    if(listed_keys_.count(hash))return;
    listed_keys_[hash]=true;
    if(std::FILE* f=std::fopen(program_keys_path().c_str(),"ab")){const std::uint32_t n=std::uint32_t(words.size());std::fwrite(&n,4,1,f);std::fwrite(words.data(),4,n,f);std::fclose(f);}
}
std::size_t GxmD3D9Device::prewarm_programs(unsigned budget_us){
    if(!prewarm_loaded_){
        prewarm_loaded_=true;
        std::vector<std::vector<std::uint32_t>> keys;read_keys(BundledProgramKeysPath,keys);
        std::vector<std::vector<std::uint32_t>> own;read_keys(program_keys_path().c_str(),own);
        for(auto& w:own){listed_keys_[key_hash(w)]=true;keys.push_back(std::move(w));}
        for(auto& w:keys){const auto h=key_hash(w);if(fast_programs_.count(h))continue;prewarm_queue_.push_back(std::move(w));}
        char t[96];std::snprintf(t,sizeof t,"gxm programs to build before a race: %u",unsigned(prewarm_queue_.size()));vita_trace(t);
    }
    const auto start=std::chrono::steady_clock::now();
    while(!prewarm_queue_.empty()){
        auto w=std::move(prewarm_queue_.back());prewarm_queue_.pop_back();
        FragmentKey f;VertexKey v;bool native=false;
        if(keys_from_words(w,f,v,native)){
            try{(void)program(f,native?&v:nullptr);}catch(const std::exception& e){vita_trace((std::string("gxm program from the key list failed: ")+e.what()).c_str());}
        }
        if(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count()>=budget_us)break;
    }
    if(prewarm_queue_.empty()){static bool traced=false;if(!traced){traced=true;vita_trace("gxm programs: all listed programs built");}}
    return prewarm_queue_.size();
}
// The target, pipeline state and program of a draw (its GXM programs are set by submit).
const GxmD3D9Device::Program& GxmD3D9Device::prepare(const VertexKey* native,std::uint64_t vertex_id){
    OR2_PERF_ZONE("vita prepare (state, program, uniforms)");
    PartSample prepare_part(0);
    if(bump_serial_){bump_serial_=false;++state_serial_;}
    bind_target(true);   // may start a scene (invalidate_state)
    // Nothing changed since the last draw (same state serial, same vertex program inputs, the pipeline
    // state still set in this scene): its program, textures and fragment key as they are.
    if(vertex_id&&prepared_&&prepared_serial_==state_serial_&&prepared_vertex_==vertex_id&&applied_state_valid_&&g_vita_debug==0u)return *prepared_;
    {OR2_PERF_ZONE("vita bind_target + apply_state");apply_state();}
    for(unsigned s=0;s<6;++s)stage_textures_[s]=textures[s]?texture(textures[s]):nullptr;   // one lookup per stage and draw
    {auto blobs=std::move(fragment_key_.blobs);blobs.clear();fragment_key_=FragmentKey{};fragment_key_.blobs=std::move(blobs);}
    auto& key=fragment_key_;
    auto* ps=object(pixel_shader);
    if(ps&&ps->kind==4){
        key.kind=ps->program.version==0xffff0101u?1u:2u;
        for(auto b:ps->program.blobs)key.blobs.push_back(std::int32_t(b));
        for(unsigned s=0;s<6;++s){auto* t=stage_textures_[s];if(!t)continue;if(t->cube)key.texture_cube|=1u<<s;else key.texture_2d|=1u<<s;
            if(t->split&&!key.split_cube)key.split_cube=1u<<s;}
    }else{
        key.kind=0;
        for(unsigned s=0;s<4;++s){const auto& t=stage[s];if(t[1]<=1u)break;
            auto& st=key.stages[s];st.colour_op=t[1];st.colour_arg[0]=t[2];st.colour_arg[1]=t[3];st.colour_arg[2]=t[26];
            st.alpha_op=t[4];st.alpha_arg[0]=t[5];st.alpha_arg[1]=t[6];st.alpha_arg[2]=t[27];st.result=t[28];st.coord=t[11]&3u;
            if(auto* tx=stage_textures_[s]){st.texture=tx->cube?2:1;if(tx->split&&!key.split_cube)key.split_cube=1u<<s;}
            key.stage_count=s+1;}
        key.specular_add=render[RS_SPECULARENABLE]!=0u;
    }
    key.alpha_func=render[RS_ALPHATESTENABLE]&&g_vita_debug!=4u&&g_vita_debug!=12u?render[RS_ALPHAFUNC]:8u;
    if(render[RS_FOGENABLE]){key.fog_mode=render[RS_FOGTABLEMODE]?render[RS_FOGTABLEMODE]:4u;key.fog_depth_w=true;}
    OR2_PERF_ZONE("vita program lookup");
    const auto& p=program(key,native);
    prepared_=&p;prepared_serial_=state_serial_;prepared_vertex_=vertex_id;
    return p;
}
void GxmD3D9Device::submit(const Program& p,const SceGxmVertexAttribute* attributes,unsigned attribute_count,const SceGxmVertexStream* streams_,unsigned stream_count){
    OR2_PERF_ZONE("vita uniforms + textures");
    auto* c=gxm::context();
    // The patched programs: per vertex layout (formats, offsets, strides) and per blend state.
    PartSample programs_part(1);
    SceGxmVertexProgram* vertex_program=nullptr;
    const unsigned counts=attribute_count|(stream_count<<8);
    if(layout_program_==&p&&layout_counts_==counts&&attribute_count<=16u&&stream_count<=4u&&
       std::memcmp(layout_attributes_,attributes,sizeof(SceGxmVertexAttribute)*attribute_count)==0&&
       std::memcmp(layout_streams_,streams_,sizeof(SceGxmVertexStream)*stream_count)==0)vertex_program=layout_vp_;
    else{
        // FNV-1a over 32-bit words (attributes are 8 bytes, streams 4).
        std::uint64_t layout=1469598103934665603ull^attribute_count^(std::uint64_t(stream_count)<<8);
        {const auto* w=reinterpret_cast<const std::uint32_t*>(attributes);for(unsigned i=0;i<attribute_count*2u;++i){layout^=w[i];layout*=1099511628211ull;}
         w=reinterpret_cast<const std::uint32_t*>(streams_);for(unsigned i=0;i<stream_count;++i){layout^=w[i];layout*=1099511628211ull;}}
        auto vp=p.layouts.find(layout);
        if(vp==p.layouts.end()){SceGxmVertexProgram* created=nullptr;
            if(int r=sceGxmShaderPatcherCreateVertexProgram(gxm::patcher(),p.vertex.id,attributes,attribute_count,streams_,stream_count,&created);r<0){
                char t[80];std::snprintf(t,sizeof t,"sceGxmShaderPatcherCreateVertexProgram failed (%08x)",unsigned(r));throw std::runtime_error(t);}
            vp=p.layouts.emplace(layout,created).first;}
        vertex_program=vp->second;
        if(attribute_count<=16u&&stream_count<=4u){layout_program_=&p;layout_counts_=counts;layout_vp_=vertex_program;
            std::memcpy(layout_attributes_,attributes,sizeof(SceGxmVertexAttribute)*attribute_count);
            std::memcpy(layout_streams_,streams_,sizeof(SceGxmVertexStream)*stream_count);}
    }
    const auto blend=blend_key();
    auto fp=p.blends.find(blend);
    if(fp==p.blends.end()){
        SceGxmBlendInfo info{};const bool any=blend!=(15u<<28);
        info.colorMask=std::uint8_t(((blend>>28)&1u?SCE_GXM_COLOR_MASK_R:0)|((blend>>28)&2u?SCE_GXM_COLOR_MASK_G:0)|
            ((blend>>28)&4u?SCE_GXM_COLOR_MASK_B:0)|((blend>>28)&8u?SCE_GXM_COLOR_MASK_A:0));
        if(blend&1u){info.colorSrc=(blend>>1)&15u;info.colorDst=(blend>>5)&15u;info.alphaSrc=(blend>>9)&15u;info.alphaDst=(blend>>13)&15u;
            info.colorFunc=(blend>>17)&7u;info.alphaFunc=(blend>>20)&7u;}
        else{info.colorFunc=SCE_GXM_BLEND_FUNC_NONE;info.alphaFunc=SCE_GXM_BLEND_FUNC_NONE;
            info.colorSrc=info.alphaSrc=SCE_GXM_BLEND_FACTOR_ONE;info.colorDst=info.alphaDst=SCE_GXM_BLEND_FACTOR_ZERO;}
        SceGxmFragmentProgram* created=nullptr;
        if(int r=sceGxmShaderPatcherCreateFragmentProgram(gxm::patcher(),p.fragment.id,SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,
                any?&info:nullptr,p.vertex.gxp,&created);r<0){
            char t[80];std::snprintf(t,sizeof t,"sceGxmShaderPatcherCreateFragmentProgram failed (%08x)",unsigned(r));throw std::runtime_error(t);}
        fp=p.blends.emplace(blend,created).first;}
    if(applied_vertex_!=vertex_program){sceGxmSetVertexProgram(c,vertex_program);applied_vertex_=vertex_program;}
    if(applied_fragment_!=fp->second){sceGxmSetFragmentProgram(c,fp->second);applied_fragment_=fp->second;}
    programs_part.next(2);
    // Uniforms: a fresh default buffer each draw (the GXM ring), every value the programs read, written
    // at the parameters' offsets (resource index x 4 bytes, as vitaGL does) without sceGxmSetUniformDataF.
    if(p.vertex_uniforms){void* r=nullptr;sceGxmReserveVertexDefaultUniformBuffer(c,&r);auto* b=static_cast<std::uint8_t*>(r);
        if(p.at_constants>=0)for(const auto& run:p.constant_runs)std::memcpy(b+p.at_constants+run.first*16u,&vs_constants[run.first][0],run.second*16u);
        // z 1 with Z off: the vertices at the far plane.
        if(p.at_wvp>=0){
            if(p.rhw){
                const float side=ui_side(),width=soft_viewport_.w+2.f*side;
                float m[16]{};m[0]=2.f/width;m[5]=-2.f/soft_viewport_.h;m[10]=m[15]=1.f;
                m[12]=2.f*(.5f-(soft_viewport_.x-side))/width-1.f;
                m[13]=1.f-2.f*(.5f-soft_viewport_.y)/soft_viewport_.h;
                std::memcpy(b+p.at_wvp,m,64);
            }else{const auto m=transform_wvp();std::memcpy(b+p.at_wvp,m.data(),64);}
        }
        if(p.at_clip_fix>=0){const float v[4]{1.f/soft_viewport_.w,1.f/soft_viewport_.h,depth_target_&&render[RS_ZENABLE]?0.f:1.f,clip_bias()};std::memcpy(b+p.at_clip_fix,v,16);}}
    if(p.fragment_uniforms){void* r=nullptr;sceGxmReserveFragmentDefaultUniformBuffer(c,&r);auto* b=static_cast<std::uint8_t*>(r);
        auto colour=[](std::uint32_t v,float out[4]){out[0]=float((v>>16)&255)/255.f;out[1]=float((v>>8)&255)/255.f;out[2]=float(v&255)/255.f;out[3]=float(v>>24)/255.f;};
        if(p.at_fog_colour>=0){float v[4];colour(render[RS_FOGCOLOR],v);v[3]=f(render[RS_FOGEND]);std::memcpy(b+p.at_fog_colour,v,16);}
        if(p.at_fog_params>=0){const float v[4]{float(fragment_key_.fog_mode),f(render[RS_FOGSTART]),f(render[RS_FOGDENSITY]),1.f};std::memcpy(b+p.at_fog_params,v,16);}
        if(p.at_alpha_ref>=0){const float v=float(render[RS_ALPHAREF]&255);std::memcpy(b+p.at_alpha_ref,&v,4);}
        if(p.at_tfactor>=0){float v[4];colour(render[RS_TEXTUREFACTOR],v);std::memcpy(b+p.at_tfactor,v,16);}
        for(unsigned s=0;s<4;++s)if(p.at_konst[s]>=0){float v[4];colour(stage[s][32],v);std::memcpy(b+p.at_konst[s],v,16);}
        if(p.at_pc>=0)std::memcpy(b+p.at_pc,&ps_constants[0][0],128);
        if(p.at_bump>=0){float v[4][4];for(unsigned s=0;s<4;++s)for(unsigned k=0;k<4;++k)v[s][k]=f(stage[s][7+k]);std::memcpy(b+p.at_bump,v,64);}
        if(p.at_lum>=0){float v[2][4];for(unsigned s=0;s<4;++s){v[s>>1][(s&1)*2]=f(stage[s][22]);v[s>>1][(s&1)*2+1]=f(stage[s][23]);}std::memcpy(b+p.at_lum,v,32);}
    }
    programs_part.next(3);
    // Textures with the stage's sampler state (D3DSAMP_*), set on a copy of the texture control words.
    for(unsigned s=0;s<6;++s){
        if(p.samplers[s]<0)continue;
        auto* t=stage_textures_[s];if(!t)continue;
        const auto& st=sampler[s];
        // The configured copy: rebuilt when the stage's sampler state or the image changes.
        const std::uint32_t key=(st[SAMP_ADDRESSU]&15u)|((st[SAMP_ADDRESSV]&15u)<<4)|((st[SAMP_MAGFILTER]&15u)<<8)|((st[SAMP_MINFILTER]&15u)<<12)|((st[SAMP_MIPFILTER]&15u)<<16);
        auto& cf=t->configured;const void* data=t->split?t->faces[0].data:t->image.data;
        if(cf.key!=key||cf.data!=data||g_vita_debug){
            SceGxmTexture tex=*sampled(*t,0);
        if(g_vita_debug&&t->image.linear&&!t->split){static unsigned traced=0;if(traced<30){++traced;char m[200];
            std::snprintf(m,sizeof m,"rt sampled %ux%u stage %u kind %u blobs %u addr %u/%u filter %u/%u/%u target %x blend %u fvf %x",t->width,t->height,s,fragment_key_.kind,unsigned(fragment_key_.blobs.size()),
                st[SAMP_ADDRESSU],st[SAMP_ADDRESSV],st[SAMP_MAGFILTER],st[SAMP_MINFILTER],st[SAMP_MIPFILTER],colour_target_,render[RS_ALPHABLENDENABLE],fvf_);vita_trace(m);}
            if(g_vita_debug==26u){static gxm::Image grey;if(!grey.data){const std::uint8_t g4[4]{128,128,128,255};gxm::make_linear_image(grey,1,1,g4);}tex=grey.texture;}}   // 26: render targets sampled as grey
        sceGxmTextureSetUAddrMode(&tex,address(st[SAMP_ADDRESSU]));sceGxmTextureSetVAddrMode(&tex,address(st[SAMP_ADDRESSV]));
        sceGxmTextureSetMagFilter(&tex,st[SAMP_MAGFILTER]>=2u?SCE_GXM_TEXTURE_FILTER_LINEAR:SCE_GXM_TEXTURE_FILTER_POINT);
        sceGxmTextureSetMinFilter(&tex,st[SAMP_MINFILTER]>=2u?SCE_GXM_TEXTURE_FILTER_LINEAR:SCE_GXM_TEXTURE_FILTER_POINT);
        if(t->image.levels>1)sceGxmTextureSetMipFilter(&tex,st[SAMP_MIPFILTER]>=2u?SCE_GXM_TEXTURE_MIP_FILTER_ENABLED:SCE_GXM_TEXTURE_MIP_FILTER_DISABLED);
            cf.texture=tex;cf.key=key;cf.data=data;}
        const unsigned index=unsigned(p.samplers[s]);
        if(index<16u&&applied_textures_[index]==&cf&&applied_texture_keys_[index]==key)continue;
        sceGxmSetFragmentTexture(c,index,&cf.texture);
        if(index<16u){applied_textures_[index]=&cf;applied_texture_keys_[index]=key;}
    }
    if(p.split_stage>=0)if(auto* t=stage_textures_[p.split_stage])if(t->split)
        for(unsigned f=0;f<6;++f)if(p.face_samplers[f]>=0){SceGxmTexture tex=t->faces[f].texture;
            sceGxmTextureSetMinFilter(&tex,SCE_GXM_TEXTURE_FILTER_LINEAR);sceGxmTextureSetMagFilter(&tex,SCE_GXM_TEXTURE_FILTER_LINEAR);
            sceGxmTextureSetUAddrMode(&tex,SCE_GXM_TEXTURE_ADDR_CLAMP);sceGxmTextureSetVAddrMode(&tex,SCE_GXM_TEXTURE_ADDR_CLAMP);
            sceGxmSetFragmentTexture(c,unsigned(p.face_samplers[f]),&tex);
            if(unsigned(p.face_samplers[f])<16u)applied_textures_[p.face_samplers[f]]=nullptr;}
}
// Draws without an index buffer: the 0..65535 sequence, in chunks of whole triangles for lists.
void GxmD3D9Device::draw_sequential(SceGxmPrimitiveType type,std::size_t vertices){
    auto* c=gxm::context();
    if(vertices<=65535u){sceGxmDraw(c,type,SCE_GXM_INDEX_FORMAT_U16,sequence_,unsigned(vertices));return;}
    if(type!=SCE_GXM_PRIMITIVE_TRIANGLES){errors.push_back("Vita GXM: strip or fan of more than 65535 vertices");return;}
    // Long lists: the caller's stream 0 moved per chunk (draw_chunks).
}
void GxmD3D9Device::flush(){
    OR2_PERF_ZONE("vita flush (CPU-path batch)");
    if(batch_.empty()||count_only||(g_vita_debug==14u&&batch_rhw_)||(g_vita_debug==18u&&!batch_rhw_)||(g_vita_debug==16u&&(render[RS_COLORWRITEENABLE]&15u)==0u)||skipped()){batch_.clear();return;}
    // D3DBLEND_BLENDFACTOR / INVBLENDFACTOR as the destination factor (the glare blur): sceGxm has no
    // constant blend colour, so the batch is drawn twice, first outputting the factor colour with the
    // blend (ZERO, SRC_COLOR) (dst *= factor), then with the destination factor ONE.
    const auto dest=render[RS_DESTBLEND];
    if(render[RS_ALPHABLENDENABLE]&&(dest==14u||dest==15u)&&!blend_factor_pass_){
        auto factor=render[193];if(dest==15u)factor=~factor;
        const auto saved_render=render;const auto saved_stage=stage;const auto saved_shader=pixel_shader;
        const auto vertices=batch_;
        pixel_shader=0;render[RS_SRCBLEND]=1u;render[RS_DESTBLEND]=3u;render[RS_SEPARATEALPHABLENDENABLE]=0;render[RS_BLENDOP]=1u;
        render[RS_ALPHATESTENABLE]=0;render[RS_FOGENABLE]=0;render[RS_TEXTUREFACTOR]=factor;
        stage[0][1]=2u;stage[0][2]=3u;stage[0][4]=2u;stage[0][5]=3u;stage[1][1]=1u;stage[1][4]=1u;
        blend_factor_pass_=true;flush();blend_factor_pass_=false;
        render=saved_render;stage=saved_stage;pixel_shader=saved_shader;
        batch_=vertices;render[RS_DESTBLEND]=2u;
        flush();
        render[RS_DESTBLEND]=dest;return;
    }
    const auto& p=prepare(nullptr);
    // The vertices packed with only the attributes this program reads.
    const auto varyings=p.varyings;
    std::size_t stride=16+4;const std::size_t d1_at=stride;if(varyings&VarySpecular)stride+=4;
    std::size_t t_at[8]{};for(unsigned i=0;i<8;++i)if(varyings&(1u<<i)){t_at[i]=stride;stride+=16;}
    const std::size_t fog_at=stride;if(varyings&VaryFog)stride+=4;
    auto* packed=static_cast<std::uint8_t*>(gxm::temp(batch_.size()*stride));
    if(!packed){batch_.clear();errors.push_back("Vita GXM: out of memory (vertices)");return;}
    // Z off: the vertices go at the far plane (as the vitaGL device; the real GPU ignores z there, as D3D9 does).
    const bool far_z=!(depth_target_&&render[RS_ZENABLE])&&!(varyings&VaryDepth);
    const float bias=clip_bias();
    for(std::size_t k=0;k<batch_.size();++k){
        const auto& v=batch_[k];auto* o=packed+k*stride;
        std::memcpy(o,v.pos,16);const auto d0=pack(v.d[0]);std::memcpy(o+16,&d0,4);
        if(far_z){const float z=v.pos[3]*0.99999f;std::memcpy(o+8,&z,4);}
        else if(bias!=0.f){const float z=v.pos[2]+bias*v.pos[3];std::memcpy(o+8,&z,4);}
        if(varyings&VarySpecular){const auto d1=pack(v.d[1]);std::memcpy(o+d1_at,&d1,4);}
        for(unsigned i=0;i<8;++i)if(varyings&(1u<<i))std::memcpy(o+t_at[i],&v.t[i],16);
        if(varyings&VaryFog)std::memcpy(o+fog_at,&v.fog,4);
    }
    SceGxmVertexAttribute attributes[12];unsigned n=0;
    auto attribute=[&](unsigned which,unsigned format,unsigned size,std::size_t at){
        const int r=p.attributes[which];if(r<0)return;
        attributes[n++]={0,std::uint16_t(at),std::uint8_t(format),std::uint8_t(size),std::uint16_t(r)};};
    attribute(0,SCE_GXM_ATTRIBUTE_FORMAT_F32,4,0);attribute(1,SCE_GXM_ATTRIBUTE_FORMAT_U8N,4,16);
    if(varyings&VarySpecular)attribute(2,SCE_GXM_ATTRIBUTE_FORMAT_U8N,4,d1_at);
    for(unsigned i=0;i<8;++i)if(varyings&(1u<<i))attribute(3+i,SCE_GXM_ATTRIBUTE_FORMAT_F32,4,t_at[i]);
    if(varyings&VaryFog)attribute(11,SCE_GXM_ATTRIBUTE_FORMAT_F32,1,fog_at);
    const SceGxmVertexStream stream{std::uint16_t(stride),SCE_GXM_INDEX_SOURCE_INDEX_16BIT};
    submit(p,attributes,n,&stream,1);
    auto* c=gxm::context();
    {OR2_PERF_ZONE("vita glDrawArrays");
     for(std::size_t first=0;first<batch_.size();first+=65535u){   // whole triangles per chunk (65535 = 3 x 21845)
         sceGxmSetVertexStream(c,0,packed+first*stride);
         draw_sequential(SCE_GXM_PRIMITIVE_TRIANGLES,std::min<std::size_t>(65535u,batch_.size()-first));}}
    ++submitted_draws;batch_.clear();batch_rhw_=false;
}
// A D3D9 vertex or index buffer on the GPU. After a lock, only the locked range is copied: in place
// when the GPU no longer reads the copy (or the lock said NOOVERWRITE), else into a new block
// (DISCARD: the rest is undefined, so the locked range is all that is copied; otherwise the whole buffer).
std::uint8_t* GxmD3D9Device::lock(std::uint32_t handle,std::uint32_t offset,std::uint32_t size,std::uint32_t flags){
    auto* r=PcSoftD3D9Device::lock(handle,offset,size,flags);
    if(r){auto& b=buffers_[handle];const auto* o=object(handle);
        const std::size_t from=offset,to=size?std::size_t(offset)+size:o->bytes.size();
        if(!b.dirty||b.from>=b.to){b.from=from;b.to=to;b.lock_flags=flags;}
        else{b.from=std::min(b.from,from);b.to=std::max(b.to,to);b.lock_flags&=flags;}
        b.dirty=true;}
    return r;
}
const void* GxmD3D9Device::gpu_buffer(std::uint32_t handle){
    auto* o=object(handle);if(!o||o->bytes.empty())return nullptr;
    auto& b=buffers_[handle];
    if(b.dirty||!b.data){
        const std::size_t size=o->bytes.size();
        std::size_t from=0,to=size;
        if(b.data&&b.size==size&&b.from<b.to&&b.to<=size){from=b.from;to=b.to;}
        const bool busy=b.data&&!gxm::fence_done(b.fence);
        constexpr std::uint32_t Discard=0x2000u,NoOverwrite=0x1000u;
        if(!b.data||b.size!=size||(busy&&!(b.lock_flags&NoOverwrite))){
            void* fresh=gxm::allocate(size,16,false);if(!fresh)return nullptr;
            // A new block: the whole buffer, unless DISCARD left only the locked range defined.
            if(!(b.data&&b.size==size&&(b.lock_flags&Discard))){from=0;to=size;}
            gxm::release_later(b.data);b.data=fresh;b.size=size;++uploads_new_;
        }
        std::memcpy(static_cast<std::uint8_t*>(b.data)+from,o->bytes.data()+from,to-from);
        upload_bytes_+=to-from;++uploads_;
        b.dirty=false;b.from=b.to=0;b.lock_flags=0;
    }
    b.fence=gxm::fence_value();   // read by the open scene
    return b.data;
}
void GxmD3D9Device::unlock(std::uint32_t handle){
    if(auto it=buffers_.find(handle);it!=buffers_.end())it->second.dirty=true;
}
bool GxmD3D9Device::draw_native_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    if(!g_vita_native_vertices||g_vita_debug==8u||(type!=4&&type!=5&&type!=6))return false;
    const std::uint32_t fvf=fvf_;
    if((fvf&0x400eu)!=0x002u)return false;   // untransformed XYZ positions only
    auto* vs=object(vertex_shader);if(!vs||vs->kind!=3||vs->program.blobs.size()>32)return false;
    // The FVF layout as PcSoftD3D9Device::draw_primitive_up reads it: position, [normal], [point size],
    // [diffuse], [specular], texture sets; the shader inputs by usage (POSITION 0, NORMAL 3, COLOR 10, TEXCOORD 5).
    struct Element {std::uint8_t usage,index;unsigned type,offset;};
    Element elements[12];unsigned ne=0;elements[ne++]={0,0,2u,0u};unsigned off=12;
    if(fvf&0x010u){elements[ne++]={3,0,2u,off};off+=12;}
    if(fvf&0x020u)off+=4;
    if(fvf&0x040u){elements[ne++]={10,0,4u,off};off+=4;}
    if(fvf&0x080u){elements[ne++]={10,1,4u,off};off+=4;}
    const unsigned sets=std::min(8u,(fvf>>8)&0xfu);
    for(unsigned k=0;k<sets;++k){const unsigned f=(fvf>>(16+2*k))&3u;const unsigned n=f==0?2:f==1?3:f==2?4:1;
        elements[ne++]={5,std::uint8_t(k),n-1u,off};off+=4u*n;}
    if(stride<off||stride>0xffffu)return false;
    const std::size_t total=type==4?std::size_t(count)*3:std::size_t(count)+2;
    if(total>65535u)return false;
    auto& key=vertex_key_;key.blobs.clear();key.inputs=key.colours=0;
    for(auto b:vs->program.blobs)key.blobs.push_back(std::int32_t(b));
    struct Attribute {unsigned reg,type,offset;};
    Attribute found[16];unsigned na=0;
    for(unsigned i=0;i<ne;++i){const auto& e=elements[i];for(const auto& input:vs->program.inputs)if(input.usage==e.usage&&input.usage_index==e.index){
        if(input.reg>=16)return false;
        key.inputs|=1u<<input.reg;if(e.type==4)key.colours|=1u<<input.reg;
        if(na<16u)found[na++]={input.reg,e.type,e.offset};
    }}
    flush();
    if((g_vita_debug==16u&&(render[RS_COLORWRITEENABLE]&15u)==0u)||skipped())return true;
    const auto& p=prepare(&key);
    void* copy=gxm::temp(total*stride);if(!copy)return false;
    std::memcpy(copy,data,total*stride);
    SceGxmVertexAttribute attributes[16];unsigned n=0;
    for(unsigned i=0;i<na;++i){const auto& a=found[i];const int r=p.inputs[a.reg];if(r<0)continue;
        attributes[n++]=a.type<=3?SceGxmVertexAttribute{0,std::uint16_t(a.offset),SCE_GXM_ATTRIBUTE_FORMAT_F32,std::uint8_t(a.type+1),std::uint16_t(r)}
                                 :SceGxmVertexAttribute{0,std::uint16_t(a.offset),SCE_GXM_ATTRIBUTE_FORMAT_U8N,4,std::uint16_t(r)};}
    const SceGxmVertexStream stream{std::uint16_t(stride),SCE_GXM_INDEX_SOURCE_INDEX_16BIT};
    submit(p,attributes,n,&stream,1);
    sceGxmSetVertexStream(gxm::context(),0,copy);
    draw_sequential(type==4?SCE_GXM_PRIMITIVE_TRIANGLES:type==5?SCE_GXM_PRIMITIVE_TRIANGLE_STRIP:SCE_GXM_PRIMITIVE_TRIANGLE_FAN,total);
    ++submitted_draws;++native_draws;triangles_drawn+=count;
    return true;
}
bool GxmD3D9Device::draw_ffp_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    if(!g_vita_native_vertices||g_vita_debug==8u||(type!=4&&type!=5&&type!=6))return false;
    const std::uint32_t fvf=fvf_;
    const auto position=fvf&0x400eu;const bool rhw=position==0x004u;
    if((position!=0x002u&&!rhw)||stride>0xffffu)return false;
    if(auto* vs=object(vertex_shader);vs&&vs->kind==3)return false;   // a vertex shader: draw_native_up
    // The FVF layout: position, [normal], [point size], [diffuse], [specular], texture sets.
    unsigned off=rhw?16u:12u;if(fvf&0x010u)off+=12;if(fvf&0x020u)off+=4;
    const unsigned diffuse_at=off;if(fvf&0x040u)off+=4;
    const unsigned specular_at=off;if(fvf&0x080u)off+=4;
    const unsigned sets=std::min(8u,(fvf>>8)&0xfu);unsigned tex_at[8]{},tex_n[8]{};
    for(unsigned k=0;k<sets;++k){const unsigned f=(fvf>>(16+2*k))&3u;tex_n[k]=f==0?2:f==1?3:f==2?4:1;tex_at[k]=off;off+=4u*tex_n[k];}
    if(stride<off)return false;
    const std::size_t total=type==4?std::size_t(count)*3:std::size_t(count)+2;
    if(total>65535u)return false;
    auto& key=vertex_key_;key.blobs.clear();key.blobs.push_back(FfpVertexBlob);
    key.inputs=fvf&(0x0c4u|0x0f00u|0xffff0000u);key.colours=0;   // position kind distinguishes XYZRHW from XYZ
    flush();
    if((g_vita_debug==16u&&(render[RS_COLORWRITEENABLE]&15u)==0u)||skipped())return true;
    batch_rhw_=rhw;pretransformed_=rhw;
    const auto& p=prepare(&key,(2ull<<62)|fvf);
    void* copy=gxm::temp(total*stride);if(!copy)return false;
    std::memcpy(copy,data,total*stride);
    SceGxmVertexAttribute attributes[11];unsigned n=0;
    auto attribute=[&](unsigned reg,unsigned format,unsigned size,unsigned at){
        const int r=p.inputs[reg];if(r<0)return;
        attributes[n++]={0,std::uint16_t(at),std::uint8_t(format),std::uint8_t(size),std::uint16_t(r)};};
    attribute(0,SCE_GXM_ATTRIBUTE_FORMAT_F32,rhw?4u:3u,0);
    if(fvf&0x040u)attribute(1,SCE_GXM_ATTRIBUTE_FORMAT_U8N,4,diffuse_at);
    if(fvf&0x080u)attribute(2,SCE_GXM_ATTRIBUTE_FORMAT_U8N,4,specular_at);
    for(unsigned k=0;k<sets;++k)attribute(3+k,SCE_GXM_ATTRIBUTE_FORMAT_F32,tex_n[k],tex_at[k]);
    const SceGxmVertexStream stream{std::uint16_t(stride),SCE_GXM_INDEX_SOURCE_INDEX_16BIT};
    submit(p,attributes,n,&stream,1);
    sceGxmSetVertexStream(gxm::context(),0,copy);
    draw_sequential(type==4?SCE_GXM_PRIMITIVE_TRIANGLES:type==5?SCE_GXM_PRIMITIVE_TRIANGLE_STRIP:SCE_GXM_PRIMITIVE_TRIANGLE_FAN,total);
    ++submitted_draws;++native_draws;triangles_drawn+=count;
    return true;
}
bool GxmD3D9Device::up_offscreen(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    if((type!=4&&type!=5&&type!=6)||(fvf_&0x400eu)!=0x002u||stride<12)return false;
    if(auto* vs=object(vertex_shader);vs&&vs->kind==3)return false;
    const auto m=transform_wvp();
    const std::size_t total=type==4?std::size_t(count)*3:std::size_t(count)+2;
    const auto* bytes=static_cast<const std::uint8_t*>(data);
    unsigned outside=63u;
    for(std::size_t i=0;i<total&&outside;++i){
        float v[3];std::memcpy(v,bytes+i*stride,12);
        float c[4];for(unsigned k=0;k<4;++k)c[k]=v[0]*m[k]+v[1]*m[4+k]+v[2]*m[8+k]+m[12+k];
        unsigned o=0;
        if(c[0]<-c[3])o|=1u;if(c[0]>c[3])o|=2u;if(c[1]<-c[3])o|=4u;if(c[1]>c[3])o|=8u;if(c[2]<0)o|=16u;if(c[2]>c[3])o|=32u;
        outside&=o;
    }
    return outside!=0u;
}
// DrawIndexedPrimitive with the D3D9 vertex shader on the GPU: each D3D stream a GXM stream pointing
// at its buffer + offset + base vertex x stride (no 64 KB attribute-offset limit, no range copies).
bool GxmD3D9Device::draw_native(std::uint32_t type,std::int32_t base,std::uint32_t start,std::uint32_t count){
    OR2_PERF_ZONE("vita draw_native (GPU vertex shader)");
    PartSample native_part(6);
    if(!g_vita_native_vertices||g_vita_debug==8u||!count||(type!=4&&type!=5))return false;
    auto* ib=object(indices);auto* decl=object(declaration);auto* vs=object(vertex_shader);
    const std::size_t total=type==5?std::size_t(count)+2:std::size_t(count)*3;
    if(!ib||!decl||!vs||vs->kind!=3||vs->program.blobs.size()>32||(std::size_t(start)+total)*2>ib->bytes.size()){++native_rejects[1];return false;}
    auto& key=vertex_key_;key.blobs.clear();key.inputs=key.colours=0;
    for(auto b:vs->program.blobs)key.blobs.push_back(std::int32_t(b));
    struct Attribute {unsigned reg,stream,type,offset;};
    Attribute found[16];unsigned na=0;
    std::uint32_t used_streams=0;
    for(const auto& e:decl->elements){
        if(e.stream==platform::PcDeclEndStream)break;
        if(e.type>5||e.stream>=streams.size()||e.offset>0xffffu){++native_rejects[3];return false;}
        const auto& stream=streams[e.stream];auto* buffer=object(stream.buffer);if(!buffer){++native_rejects[4];return false;}
        for(const auto& input:vs->program.inputs)if(input.usage==e.usage&&input.usage_index==e.usage_index){
            if(input.reg>=16){++native_rejects[6];return false;}
            key.inputs|=1u<<input.reg;if(e.type==4)key.colours|=1u<<input.reg;
            if(na<16u){found[na++]={input.reg,e.stream,e.type,e.offset};used_streams|=1u<<e.stream;}
        }
    }
    // GXM has 4 vertex streams; D3D streams map to them in order.
    if(__builtin_popcount(used_streams)>int(SCE_GXM_MAX_VERTEX_STREAMS)){++native_rejects[7];return false;}
    unsigned gxm_stream[16]{};unsigned stream_count=0;std::uint32_t stream_of[SCE_GXM_MAX_VERTEX_STREAMS]{};
    for(unsigned s=0;s<16;++s)if(used_streams&(1u<<s)){gxm_stream[s]=stream_count;stream_of[stream_count]=s;++stream_count;}
    for(unsigned i=0;i<stream_count;++i)if(streams[stream_of[i]].stride>0xffffu){++native_rejects[7];return false;}
    flush();
    if((g_vita_debug==16u&&(render[RS_COLORWRITEENABLE]&15u)==0u)||skipped())return true;
    native_part.next(7);
    const void* index_data=gpu_buffer(indices);if(!index_data){++native_rejects[9];return false;}
    const void* stream_data[SCE_GXM_MAX_VERTEX_STREAMS]{};
    for(unsigned i=0;i<stream_count;++i){const auto& s=streams[stream_of[i]];
        const auto* b=static_cast<const std::uint8_t*>(gpu_buffer(s.buffer));if(!b){++native_rejects[4];return false;}
        stream_data[i]=b+std::int64_t(s.offset)+std::int64_t(base)*std::int64_t(s.stride);}
    native_part.next(6);
    const auto& p=prepare(&key,(1ull<<62)|(std::uint64_t(vertex_shader)<<31)|declaration);
    SceGxmVertexAttribute attributes[16];unsigned n=0;
    for(unsigned i=0;i<na;++i){const auto& a=found[i];const int r=p.inputs[a.reg];if(r<0)continue;
        const auto gs=std::uint16_t(gxm_stream[a.stream]);
        attributes[n++]=a.type<=3?SceGxmVertexAttribute{gs,std::uint16_t(a.offset),SCE_GXM_ATTRIBUTE_FORMAT_F32,std::uint8_t(a.type+1),std::uint16_t(r)}
            :SceGxmVertexAttribute{gs,std::uint16_t(a.offset),std::uint8_t(a.type==4?SCE_GXM_ATTRIBUTE_FORMAT_U8N:SCE_GXM_ATTRIBUTE_FORMAT_U8),4,std::uint16_t(r)};}
    SceGxmVertexStream gxm_streams[SCE_GXM_MAX_VERTEX_STREAMS];
    for(unsigned i=0;i<stream_count;++i)gxm_streams[i]={std::uint16_t(streams[stream_of[i]].stride),SCE_GXM_INDEX_SOURCE_INDEX_16BIT};
    submit(p,attributes,n,gxm_streams,stream_count);
    auto* c=gxm::context();
    for(unsigned i=0;i<stream_count;++i)sceGxmSetVertexStream(c,i,stream_data[i]);
    if(native_draws<20)vita_trace("gxm draw native");
    OR2_PERF_ZONE("vita glDrawElements");
    PartSample draw_part(4);
    sceGxmDraw(c,type==5?SCE_GXM_PRIMITIVE_TRIANGLE_STRIP:SCE_GXM_PRIMITIVE_TRIANGLES,SCE_GXM_INDEX_FORMAT_U16,
        static_cast<const std::uint8_t*>(index_data)+std::size_t(start)*2u,unsigned(total));
    ++submitted_draws;++native_draws;triangles_drawn+=count;
    return true;
}
}
