#include "fxaa_shader.hpp"
#include "gxm_display.hpp"
#include "gl_display.hpp"
#include "system/perf.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>
namespace outrun::vita_runtime {
namespace gxm {
namespace {std::vector<const SceGxmTexture*> g_handles;}
unsigned texture_handle(const SceGxmTexture* texture,unsigned reuse){
    if(reuse&&reuse<=g_handles.size()){g_handles[reuse-1]=texture;return reuse;}
    g_handles.push_back(texture);return unsigned(g_handles.size());
}
const SceGxmTexture* texture_of(unsigned handle){return handle&&handle<=g_handles.size()?g_handles[handle-1]:nullptr;}
}
namespace {
const char* const DisplayVertex=
    "void main(float2 a_position,float4 a_colour,float2 a_uv,out float4 o_pos : POSITION,out float4 o_colour : COLOR0,out float2 o_uv : TEXCOORD0){\n"
    "    o_pos=float4(a_position,0.5,1.0);o_colour=a_colour;o_uv=a_uv;}\n";
const char* const DisplayFragment=
    "uniform sampler2D image;\n"
    "float4 main(float4 v_colour : COLOR0,float2 v_uv : TEXCOORD0) : COLOR {return tex2D(image,v_uv)*v_colour;}\n";
struct DisplayVertexData {float position[2],colour[4],uv[2];};
}
GxmDisplay::~GxmDisplay(){
    for(auto& [k,i]:images_)gxm::free_image(i.first);
    gxm::free_image(white_);
}
bool GxmDisplay::open(unsigned w,unsigned h,std::string& error){
    vita_trace("gxm display open");
    if(!gxm::initialize(error))return false;
    width_=w;height_=h;
    if(!gxm::program(DisplayVertex,false,vertex_,error)||!gxm::program(DisplayFragment,true,fragment_,error))return false;
    const auto* position=gxm::parameter(vertex_.gxp,"a_position");const auto* colour=gxm::parameter(vertex_.gxp,"a_colour");const auto* uv=gxm::parameter(vertex_.gxp,"a_uv");
    if(!position||!colour||!uv){error="display vertex program inputs";return false;}
    SceGxmVertexAttribute attributes[3]{};
    attributes[0]={0,0,SCE_GXM_ATTRIBUTE_FORMAT_F32,2,std::uint16_t(sceGxmProgramParameterGetResourceIndex(position))};
    attributes[1]={0,8,SCE_GXM_ATTRIBUTE_FORMAT_F32,4,std::uint16_t(sceGxmProgramParameterGetResourceIndex(colour))};
    attributes[2]={0,24,SCE_GXM_ATTRIBUTE_FORMAT_F32,2,std::uint16_t(sceGxmProgramParameterGetResourceIndex(uv))};
    SceGxmVertexStream stream{sizeof(DisplayVertexData),SCE_GXM_INDEX_SOURCE_INDEX_16BIT};
    if(sceGxmShaderPatcherCreateVertexProgram(gxm::patcher(),vertex_.id,attributes,3,&stream,1,&vertex_program_)<0){error="display vertex program";return false;}
    SceGxmBlendInfo blend{};blend.colorMask=SCE_GXM_COLOR_MASK_ALL;blend.colorFunc=SCE_GXM_BLEND_FUNC_ADD;blend.alphaFunc=SCE_GXM_BLEND_FUNC_ADD;
    blend.colorSrc=SCE_GXM_BLEND_FACTOR_SRC_ALPHA;blend.colorDst=SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blend.alphaSrc=SCE_GXM_BLEND_FACTOR_ONE;blend.alphaDst=SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    if(sceGxmShaderPatcherCreateFragmentProgram(gxm::patcher(),fragment_.id,SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,nullptr,vertex_.gxp,&opaque_)<0||
       sceGxmShaderPatcherCreateFragmentProgram(gxm::patcher(),fragment_.id,SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,&blend,vertex_.gxp,&blended_)<0){
        error="display fragment programs";return false;}
    if(const auto* image=gxm::parameter(fragment_.gxp,"image"))sampler_=sceGxmProgramParameterGetResourceIndex(image);
    indices_=static_cast<std::uint16_t*>(gxm::allocate(16,16,false));
    if(!indices_){error="display indices: out of memory";return false;}
    const std::uint16_t order[6]{0,1,2,2,3,0};std::memcpy(indices_,order,sizeof order);
    const std::uint8_t white[4]{255,255,255,255};
    if(!gxm::make_linear_image(white_,1,1,white)){error="display image: out of memory";return false;}
    white_handle_=gxm::texture_handle(&white_.texture);
    vita_trace("gxm display ready");
    return true;
}
// Fuse the filter with the existing final PC-frame quad. No intermediate
// colour image, extra scene or swap; this path is also independent of 42D710.
bool GxmDisplay::set_fxaa(bool on){
    if(on&&!fxaa_program_){
        if(fxaa_failed_)return false;
        std::string error;
        if(!gxm::program(FxaaFragment,true,fxaa_fragment_,error)){
            fxaa_failed_=true;vita_trace("FXAA presentation shader failed");return false;}
        const auto* image=gxm::parameter(fxaa_fragment_.gxp,"image");
        fxaa_texel_=gxm::parameter(fxaa_fragment_.gxp,"texel");
        if(!image||!fxaa_texel_||sceGxmShaderPatcherCreateFragmentProgram(gxm::patcher(),fxaa_fragment_.id,
            SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,nullptr,vertex_.gxp,&fxaa_program_)<0){
            fxaa_failed_=true;fxaa_program_=nullptr;vita_trace("FXAA presentation program unavailable");return false;}
        fxaa_sampler_=sceGxmProgramParameterGetResourceIndex(image);
    }
    if(on!=fxaa_enabled_){vita_trace(on?"FXAA presentation enabled":"FXAA presentation disabled");fxaa_traced_=false;}
    fxaa_enabled_=on;return true;
}
// The display scene of this frame and its fixed state (2D: no depth, no stencil, no culling).
void GxmDisplay::begin(){
    if(!gxm::bind(&gxm::display_surface()))return;
    auto* c=gxm::context();
    sceGxmSetCullMode(c,SCE_GXM_CULL_NONE);
    sceGxmSetFrontDepthFunc(c,SCE_GXM_DEPTH_FUNC_ALWAYS);sceGxmSetBackDepthFunc(c,SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(c,SCE_GXM_DEPTH_WRITE_DISABLED);sceGxmSetBackDepthWriteEnable(c,SCE_GXM_DEPTH_WRITE_DISABLED);
    sceGxmSetFrontStencilFunc(c,SCE_GXM_STENCIL_FUNC_ALWAYS,SCE_GXM_STENCIL_OP_KEEP,SCE_GXM_STENCIL_OP_KEEP,SCE_GXM_STENCIL_OP_KEEP,0,0);
    sceGxmSetBackStencilFunc(c,SCE_GXM_STENCIL_FUNC_ALWAYS,SCE_GXM_STENCIL_OP_KEEP,SCE_GXM_STENCIL_OP_KEEP,SCE_GXM_STENCIL_OP_KEEP,0,0);
    sceGxmSetFrontDepthBias(c,0,0);sceGxmSetBackDepthBias(c,0,0);
    sceGxmSetTwoSidedEnable(c,SCE_GXM_TWO_SIDED_DISABLED);
    sceGxmSetRegionClip(c,SCE_GXM_REGION_CLIP_OUTSIDE,0,0,ScreenWidth-1u,ScreenHeight-1u);
}
void GxmDisplay::clear(){
    begin();
    std::array<platform::MeshPreviewVertex,4> q{};const float px[]{-1,1,1,-1},py[]{1,1,-1,-1};
    const float red=g_vita_debug==1u?1.f:0.f;
    for(unsigned k=0;k<4;++k){q[k].position={px[k],py[k],0};q[k].color={red,0,0,1};}
    const auto w=width_,h=height_;width_=height_=0;   // the whole screen, not the logical frame
    draw(q,white_handle_,false,false);
    width_=w;height_=h;
}
unsigned GxmDisplay::texels(const void* key,platform::MeshPreviewTextureFormat format,unsigned w,unsigned h,const std::vector<std::uint8_t>& bytes){
    if(auto it=images_.find(key);it!=images_.end())return it->second.second;
    platform::PcDdsTexture t{};t.width=w;t.height=h;t.levels=1;
    t.format=format==platform::MeshPreviewTextureFormat::bc1?platform::PcDdsTexture::Format::bc1:
        format==platform::MeshPreviewTextureFormat::bc2?platform::PcDdsTexture::Format::bc2:
        format==platform::MeshPreviewTextureFormat::bc3?platform::PcDdsTexture::Format::bc3:platform::PcDdsTexture::Format::rgba8;
    t.faces.resize(1);t.faces[0].push_back({w,h,bytes});
    auto& e=images_[key];
    if(!gxm::make_dds_image(e.first,t))throw std::runtime_error("Vita display image: out of video memory");
    e.second=gxm::texture_handle(&e.first.texture);
    return e.second;
}
void GxmDisplay::draw(const std::array<platform::MeshPreviewVertex,4>& q,unsigned texture,bool blend,bool flip_v,bool post){
    begin();
    auto* c=gxm::context();
    // The logical frame keeps its aspect on the screen (bars on the long side).
    float vw=float(ScreenWidth),vh=float(ScreenHeight);
    if(width_&&height_){const float a=float(width_)/float(height_);if(vw>vh*a)vw=vh*a;else vh=vw/a;}
    const float vx=std::floor((float(ScreenWidth)-vw)*0.5f),vy=std::floor((float(ScreenHeight)-vh)*0.5f);
    sceGxmSetViewport(c,vx+vw*0.5f,vw*0.5f,vy+vh*0.5f,-vh*0.5f,0.5f,0.5f);
    auto* v=static_cast<DisplayVertexData*>(gxm::temp(sizeof(DisplayVertexData)*4u));if(!v)return;
    for(unsigned k=0;k<4;++k){v[k].position[0]=q[k].position[0];v[k].position[1]=q[k].position[1];
        for(unsigned i=0;i<4;++i)v[k].colour[i]=q[k].color[i];v[k].uv[0]=q[k].uv[0];v[k].uv[1]=flip_v?1.f-q[k].uv[1]:q[k].uv[1];}
    const auto* source=gxm::texture_of(texture);if(!source)return;
    SceGxmTexture t=*source;
    sceGxmTextureSetMinFilter(&t,SCE_GXM_TEXTURE_FILTER_LINEAR);sceGxmTextureSetMagFilter(&t,SCE_GXM_TEXTURE_FILTER_LINEAR);
    sceGxmTextureSetUAddrMode(&t,SCE_GXM_TEXTURE_ADDR_CLAMP);sceGxmTextureSetVAddrMode(&t,SCE_GXM_TEXTURE_ADDR_CLAMP);
    const bool filter=post&&fxaa_enabled_;
    sceGxmSetVertexProgram(c,vertex_program_);sceGxmSetFragmentProgram(c,filter?fxaa_program_:(blend?blended_:opaque_));
    sceGxmSetFragmentTexture(c,filter?fxaa_sampler_:sampler_,&t);
    if(filter){
        void* uniform=nullptr;sceGxmReserveFragmentDefaultUniformBuffer(c,&uniform);
        if(!uniform)throw std::runtime_error("Vita FXAA: no presentation uniform buffer");
        const unsigned w=sceGxmTextureGetWidth(source),h=sceGxmTextureGetHeight(source);
        const float texel[2]{1.f/float(w),1.f/float(h)};
        if(sceGxmSetUniformDataF(uniform,fxaa_texel_,0,2,texel)<0)throw std::runtime_error("Vita FXAA: texel uniform rejected");
        if(!fxaa_traced_){char t[100];std::snprintf(t,sizeof t,"FXAA presentation pass: source=%ux%u sampler=%u",w,h,fxaa_sampler_);vita_trace(t);fxaa_traced_=true;}
    }
    sceGxmSetVertexStream(c,0,v);
    if(sceGxmDraw(c,SCE_GXM_PRIMITIVE_TRIANGLES,SCE_GXM_INDEX_FORMAT_U16,indices_,6)<0)
        throw std::runtime_error("Vita display: quad submission failed");
}
void GxmDisplay::quad(const std::array<platform::MeshPreviewVertex,4>& q,unsigned texture,unsigned,unsigned){draw(q,texture,true,false);}
void GxmDisplay::rectangle(unsigned texture,int x,int y,int w,int h,bool blend,bool flip_v,bool post){
    std::array<platform::MeshPreviewVertex,4> q{};const float px[]{float(x),float(x+w),float(x+w),float(x)},py[]{float(y),float(y),float(y+h),float(y+h)};
    for(unsigned k=0;k<4;++k){q[k].position={2*px[k]/float(width_)-1,1-2*py[k]/float(height_),0};q[k].color={1,1,1,1};q[k].uv={k==1||k==2?1.f:0.f,k>=2?1.f:0.f};}
    draw(q,texture,blend,flip_v,post);
}
void GxmDisplay::rgba(const void* key,const std::uint8_t* rgba,unsigned w,unsigned h,int x,int y,int ow,int oh){
    if(!rgba||!w||!h)throw std::runtime_error("Invalid Vita display image");
    auto it=images_.find(key);
    if(it==images_.end()){auto& e=images_[key];
        if(!gxm::make_linear_image(e.first,w,h,rgba))throw std::runtime_error("Vita display image: out of video memory");
        e.second=gxm::texture_handle(&e.first.texture);it=images_.find(key);}
    else gxm::update_linear_image(it->second.first,rgba,w,h);   // a new block: the GPU may still show the last one
    rectangle(it->second.second,x,y,ow,oh,true,false);
}
void GxmDisplay::pc_frame(unsigned texture,int x,int y,int w,int h){
    // The whole logical frame (16:9): the whole screen, so a 960x544 picture is shown pixel for pixel.
    if(x==0&&y==0&&w==int(width_)&&h==int(height_)){const auto fw=width_,fh=height_;width_=height_=0;
        std::array<platform::MeshPreviewVertex,4> q{};const float px[]{-1,1,1,-1},py[]{1,1,-1,-1};
        for(unsigned k=0;k<4;++k){q[k].position={px[k],py[k],0};q[k].color={1,1,1,1};q[k].uv={k==1||k==2?1.f:0.f,k>=2?1.f:0.f};}
        draw(q,texture,false,false,true);width_=fw;height_=fh;return;}
    rectangle(texture,x,y,w,h,false,false,true);}
bool GxmDisplay::present(std::string&){
    OR2_PERF_ZONE("vita display present (GPU / vsync wait)");
    begin();   // a frame with nothing drawn still flips
    gxm::present(display_frame_rate()==60u?1u:2u);
    return true;
}
}
