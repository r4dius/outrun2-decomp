#include "switch_native_frame_effects.hpp"

#ifdef __SWITCH__
#include "switch_native_frame_bindings.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

namespace outrun::switch_runtime {
namespace {
constexpr std::uint32_t HalfWidth=960u,HalfHeight=540u;
constexpr unsigned SceneColour=0u,SceneDepth=1u,SmokeColour=2u,Images=3u;
constexpr unsigned SamplerOffset=Images*sizeof(DkImageDescriptor);
constexpr unsigned UniformOffset=DK_UNIFORM_BUF_ALIGNMENT;
constexpr unsigned SourceBytes=UniformOffset+DK_UNIFORM_BUF_ALIGNMENT;
constexpr unsigned SourcesPerSlot=2u;
static_assert(SamplerOffset%DK_SAMPLER_DESCRIPTOR_ALIGNMENT==0u);
static_assert(SourceBytes%DK_IMAGE_DESCRIPTOR_ALIGNMENT==0u);
static_assert(SamplerOffset+sizeof(DkSamplerDescriptor)<=UniformOffset);

std::uint64_t align_up(std::uint64_t value,std::uint64_t alignment){
    return (value+alignment-1u)&~(alignment-1u);
}

void viewport(DkCmdBuf cmd,unsigned x,unsigned y,unsigned w,unsigned h){
    const DkViewport vp{float(x),float(y),float(w),float(h),0.f,1.f};
    const DkScissor sc{x,y,w,h};
    dkCmdBufSetViewports(cmd,0,&vp,1);
    dkCmdBufSetScissors(cmd,0,&sc,1);
}

void triangle_state(DkCmdBuf cmd,bool depth_copy,bool blend){
    DkRasterizerState rs;dkRasterizerStateDefaults(&rs);
    rs.cullMode=DkFace_None;
    dkCmdBufBindRasterizerState(cmd,&rs);
    DkDepthStencilState ds;dkDepthStencilStateDefaults(&ds);
    ds.depthTestEnable=depth_copy;
    ds.depthWriteEnable=depth_copy;
    ds.depthCompareOp=DkCompareOp_Always;
    dkCmdBufBindDepthStencilState(cmd,&ds);
    DkColorState cs;dkColorStateDefaults(&cs);
    dkColorStateSetBlendEnable(&cs,0,blend);
    dkCmdBufBindColorState(cmd,&cs);
    DkColorWriteState ws;dkColorWriteStateDefaults(&ws);
    dkColorWriteStateSetMask(&ws,0,depth_copy?0u:DkColorMask_RGBA);
    dkCmdBufBindColorWriteState(cmd,&ws);
    dkCmdBufBindVtxAttribState(cmd,nullptr,0);
}

void draw_triangle(DkCmdBuf cmd,const DkShader& vertex,const DkShader& fragment){
    const DkShader* shaders[]{&vertex,&fragment};
    dkCmdBufBindShaders(cmd,DkStageFlag_GraphicsMask,shaders,2);
    dkCmdBufDraw(cmd,DkPrimitive_Triangles,3,1,0,0);
}

void bind_targets(const SwitchTypedFrame::Context& frame,const DkImage* colour,const DkImage* depth){
    DkImageView cv,dv;
    dkImageViewDefaults(&cv,colour);
    if(depth)dkImageViewDefaults(&dv,depth);
    const DkImageView* colours[]{&cv};
    if(frame.bindings)frame.bindings->bind_targets(frame.cmd,&cv,depth?&dv:nullptr);
    else dkCmdBufBindRenderTargets(frame.cmd,colours,1u,depth?&dv:nullptr);
    DkMultisampleState samples;dkMultisampleStateDefaults(&samples);
    dkCmdBufBindMultisampleState(frame.cmd,&samples);
}

void set_descriptor(DkImageDescriptor& descriptor,const DkImage* image){
    if(!image)return;
    DkImageView view;dkImageViewDefaults(&view,image);
    dkImageDescriptorInitialize(&descriptor,&view,false,false);
}
}

bool SwitchNativeFrameEffects::initialize(DkDevice device,std::string& error){
    device_=device;
    struct ShaderInput { const char* path; DkShader* shader; bool optional; };
    const ShaderInput inputs[]{
        {"romfs:/shaders/pc_particle_comp_vsh.dksh",&triangle_,false},
        {"romfs:/shaders/pc_particle_comp_fsh.dksh",&smoke_composite_,false},
        {"romfs:/shaders/pc_particle_depth_fsh.dksh",&smoke_depth_,false},
        {"romfs:/shaders/pc_glow_capture_fsh.dksh",&glow_capture_,true},
    };
    std::vector<std::uint8_t> bytes;
    std::array<std::uint32_t,4> offsets{};
    std::array<bool,4> loaded{};
    for(unsigned i=0;i<offsets.size();++i){
        const auto& input=inputs[i];
        auto* file=std::fopen(input.path,"rb");
        if(!file&&input.optional)continue;
        if(!file){error=std::string("cannot open shader: ")+input.path;return false;}
        std::fseek(file,0,SEEK_END);
        const auto size=std::ftell(file);
        std::rewind(file);
        if(size<=0){std::fclose(file);error=std::string("invalid shader size: ")+input.path;return false;}
        const auto offset=align_up(bytes.size(),DK_SHADER_CODE_ALIGNMENT);
        offsets[i]=std::uint32_t(offset);
        bytes.resize(offset+std::size_t(size));
        const auto read=std::fread(bytes.data()+offset,1u,std::size_t(size),file);
        std::fclose(file);
        if(read!=std::size_t(size)){error=std::string("cannot read shader: ")+input.path;return false;}
        loaded[i]=true;
    }
    DkMemBlockMaker maker;
    const auto code_size=align_up(bytes.size()+DK_SHADER_CODE_UNUSABLE_SIZE,DK_MEMBLOCK_ALIGNMENT);
    dkMemBlockMakerDefaults(&maker,device_,std::uint32_t(code_size));
    maker.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached|DkMemBlockFlags_Code;
    code_=dkMemBlockCreate(&maker);
    if(!code_){error="native frame shader allocation failed";return false;}
    std::memcpy(dkMemBlockGetCpuAddr(code_),bytes.data(),bytes.size());
    for(unsigned i=0;i<offsets.size();++i)if(loaded[i]){
        DkShaderMaker shader;
        dkShaderMakerDefaults(&shader,code_,offsets[i]);
        dkShaderInitialize(inputs[i].shader,&shader);
        if(!dkShaderIsValid(inputs[i].shader)){
            error=std::string("invalid shader: ")+inputs[i].path;
            return false;
        }
    }
    glow_available_=loaded.back();
    constexpr auto data_size=SourceBytes*SourcesPerSlot*SwitchTypedFrame::Slots;
    dkMemBlockMakerDefaults(&maker,device_,std::uint32_t(align_up(data_size,DK_MEMBLOCK_ALIGNMENT)));
    maker.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
    data_=dkMemBlockCreate(&maker);
    if(!data_){error="native frame effect data allocation failed";return false;}
    DkSampler sampler;dkSamplerDefaults(&sampler);
    sampler.minFilter=sampler.magFilter=DkFilter_Linear;
    sampler.wrapMode[0]=sampler.wrapMode[1]=sampler.wrapMode[2]=DkWrapMode_ClampToEdge;
    auto* cpu=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(data_));
    std::memset(cpu,0,data_size);
    for(unsigned i=0;i<SourcesPerSlot*SwitchTypedFrame::Slots;++i)
        dkSamplerDescriptorInitialize(reinterpret_cast<DkSamplerDescriptor*>(cpu+i*SourceBytes+SamplerOffset),&sampler);
    return true;
}

void SwitchNativeFrameEffects::shutdown(){
    if(smoke_memory_)dkMemBlockDestroy(smoke_memory_);
    if(data_)dkMemBlockDestroy(data_);
    if(code_)dkMemBlockDestroy(code_);
    smoke_memory_=data_=code_=nullptr;
    smoke_uniform_=0;
    invalidate_sources();
}

void SwitchNativeFrameEffects::invalidate_sources(){
    sources_={};
}

bool SwitchNativeFrameEffects::create_smoke_images(){
    if(smoke_memory_)return true;
    DkImageLayoutMaker maker;
    dkImageLayoutMakerDefaults(&maker,device_);
    // The half image with hardware colour compression, as the scene (race-3 same binary: GPU -0.06 ms, record CPU
    // -0.10 ms). Diagnostic A/B: OR2_SMOKE_COMPRESSION=0.
#if OR2_GAMEPLAY_DIAGNOSTICS
    static const bool compress=[]{const char* e=std::getenv("OR2_SMOKE_COMPRESSION");return !(e&&e[0]=='0');}();
#else
    constexpr bool compress=true;
#endif
    maker.flags=DkImageFlags_UsageRender|(compress?DkImageFlags_HwCompression:0u);
    maker.format=DkImageFormat_RGBA8_Unorm;
    maker.dimensions[0]=HalfWidth;
    maker.dimensions[1]=HalfHeight;
    DkImageLayout colour_layout,depth_layout;
    dkImageLayoutInitialize(&colour_layout,&maker);
    maker.format=DkImageFormat_Z24S8;
    maker.flags|=DkImageFlags_HwCompression;
    dkImageLayoutInitialize(&depth_layout,&maker);
    const auto depth_offset=align_up(dkImageLayoutGetSize(&colour_layout),dkImageLayoutGetAlignment(&depth_layout));
    const auto size=align_up(depth_offset+dkImageLayoutGetSize(&depth_layout),DK_MEMBLOCK_ALIGNMENT);
    DkMemBlockMaker mem;
    dkMemBlockMakerDefaults(&mem,device_,std::uint32_t(size));
    mem.flags=DkMemBlockFlags_GpuCached|DkMemBlockFlags_Image;
    smoke_memory_=dkMemBlockCreate(&mem);
    if(!smoke_memory_)return false;
    dkImageInitialize(&smoke_colour_,&colour_layout,smoke_memory_,0);
    dkImageInitialize(&smoke_depth_image_,&depth_layout,smoke_memory_,std::uint32_t(depth_offset));
    return true;
}

DkGpuAddr SwitchNativeFrameEffects::bind_source(const SwitchTypedFrame::Context& c){
    // The presenting fence protects a slot across frames. Within a frame the
    // scene and output images can differ, so their descriptors must coexist.
    auto& slot=sources_[c.slot];
    const auto matches=[&](const Source& source){return source.colour==c.colour&&source.depth==c.depth;};
    auto source=std::find_if(slot.begin(),slot.end(),matches);
    if(source==slot.end())source=std::find_if(slot.begin(),slot.end(),[&](const Source& entry){
        return entry.serial!=c.serial;
    });
    if(source==slot.end())return 0;
    const auto offset=(c.slot*SourcesPerSlot+std::uint32_t(source-slot.begin()))*SourceBytes;
    const auto gpu=dkMemBlockGetGpuAddr(data_)+offset;
    auto* cpu=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(data_))+offset;
    auto* desc=reinterpret_cast<DkImageDescriptor*>(cpu);
    bool changed=false;
    if(!matches(*source)){
        set_descriptor(desc[SceneColour],c.colour);
        set_descriptor(desc[SceneDepth],c.depth);
        source->colour=c.colour;
        source->depth=c.depth;
        changed=true;
    }
    if(smoke_memory_&&!source->smoke){
        set_descriptor(desc[SmokeColour],&smoke_colour_);
        source->smoke=true;
        changed=true;
    }
    source->serial=c.serial;
    bind_frame_descriptors(c.bindings,c.cmd,gpu,Images,gpu+SamplerOffset,1u);
    if(changed)dkCmdBufBarrier(c.cmd,DkBarrier_None,DkInvalidateFlags_Descriptors|DkInvalidateFlags_L2Cache);
    return gpu+UniformOffset;
}

bool SwitchNativeFrameEffects::capture(const SwitchTypedFrame::Context& c,const DkImage* destination,
                                       std::uint32_t width,std::uint32_t height,std::uint32_t mw,std::uint32_t mh,
                                       const float* region){
    close_smoke(c);
    if(!glow_available_||!c.colour||!destination||!width||!height||c.ms!=DkMsMode_1x||(!region&&(!mw||!mh)))return false;
    const auto uniform=bind_source(c);
    if(!uniform)return false;
    std::array<float,12> p{};
    if(region){
        p[0]=float(c.w)*region[2]/float(width);
        p[1]=float(c.h)*region[3]/float(height);
        p[4]=float(c.x)+float(c.w)*region[0];
        p[5]=float(c.y)+float(c.h)*region[1];
        p[10]=1.f;
    }else{
        p[0]=float(c.w)/float(mw);p[1]=float(c.h)/float(mh);
        p[2]=float(mw)/float(width);p[3]=float(mh)/float(height);
        p[4]=float(c.x);p[5]=float(c.y);
        p[8]=float(mw-1u);p[9]=float(mh-1u);
    }
    const auto cmd=c.cmd;
    dkCmdBufBarrier(cmd,DkBarrier_Full,DkInvalidateFlags_Image|DkInvalidateFlags_L2Cache);
    bind_targets(c,destination,nullptr);
    viewport(cmd,0,0,width,height);
    triangle_state(cmd,false,false);
    dkCmdBufPushConstants(cmd,uniform,DK_UNIFORM_BUF_ALIGNMENT,0,sizeof(p),p.data());
    dkCmdBufBindUniformBuffer(cmd,DkStage_Fragment,3,uniform,DK_UNIFORM_BUF_ALIGNMENT);
    dkCmdBufBindTexture(cmd,DkStage_Fragment,0,dkMakeTextureHandle(SceneColour,0));
    draw_triangle(cmd,triangle_,glow_capture_);
    dkCmdBufBarrier(cmd,DkBarrier_Full,DkInvalidateFlags_Image|DkInvalidateFlags_L2Cache);
    return true;
}

bool SwitchNativeFrameEffects::open_smoke(const SwitchTypedFrame::Context& c,bool depth_test,const DkScissor* box,
                                          std::uint32_t& width,std::uint32_t& height){
    if(!c.colour||!c.depth||c.ms!=DkMsMode_1x||c.w<2u||c.h<2u||c.w>HalfWidth*2u||c.h>HalfHeight*2u)return false;
    close_smoke(c);
    if(!create_smoke_images())return false;
    const auto uniform=bind_source(c);
    if(!uniform)return false;
    width=(c.w+1u)/2u;
    height=(c.h+1u)/2u;
    smoke_uniform_=uniform;
    // The box, clamped to the frame rectangle; its half-image rectangle covers every half texel it touches.
    smoke_box_set_=box!=nullptr;
    DkScissor half_box{0,0,width,height};
    if(box){
        const auto l=std::max(box->x,c.x),t=std::max(box->y,c.y);
        const auto r=std::min(box->x+box->width,c.x+c.w),b=std::min(box->y+box->height,c.y+c.h);
        smoke_box_=r>l&&b>t?DkScissor{l,t,r-l,b-t}:DkScissor{c.x,c.y,0u,0u};
        if(smoke_box_.width&&smoke_box_.height){
            const auto hl=(smoke_box_.x-c.x)/2u,ht=(smoke_box_.y-c.y)/2u;
            const auto hr=std::min(width,(smoke_box_.x+smoke_box_.width-c.x+1u)/2u),hb=std::min(height,(smoke_box_.y+smoke_box_.height-c.y+1u)/2u);
            half_box={hl,ht,hr-hl,hb-ht};
        }else half_box={0,0,0,0};
    }
    const std::array<float,12> p{float(c.x),float(c.y),0.f,0.f,
        float(c.x),float(c.y),float(width)/float(c.w*HalfWidth),float(height)/float(c.h*HalfHeight),
        float(c.x),float(c.y),float(c.w)/float(width),float(c.h)/float(height)};
    const auto cmd=c.cmd;
    dkCmdBufBarrier(cmd,DkBarrier_Fragments,DkInvalidateFlags_Image);
    bind_targets(c,&smoke_colour_,&smoke_depth_image_);
    const DkScissor full{0,0,HalfWidth,HalfHeight};
    dkCmdBufSetScissors(cmd,0,&full,1);
    dkCmdBufClearColorFloat(cmd,0,DkColorMask_RGBA,0.f,0.f,0.f,1.f);
    dkCmdBufPushConstants(cmd,uniform,DK_UNIFORM_BUF_ALIGNMENT,0,sizeof(p),p.data());
    if(depth_test){
        viewport(cmd,0,0,width,height);
        if(half_box.width&&half_box.height){
            dkCmdBufSetScissors(cmd,0,&half_box,1);
            triangle_state(cmd,true,false);
            dkCmdBufBindUniformBuffer(cmd,DkStage_Fragment,3,uniform,DK_UNIFORM_BUF_ALIGNMENT);
            dkCmdBufBindTexture(cmd,DkStage_Fragment,12,dkMakeTextureHandle(SceneDepth,0));
            draw_triangle(cmd,triangle_,smoke_depth_);
        }
    }
    return true;
}

void SwitchNativeFrameEffects::close_smoke(const SwitchTypedFrame::Context& c){
    if(!smoke_uniform_)return;
    const auto uniform=std::exchange(smoke_uniform_,0u);
    const auto gpu=uniform-UniformOffset;
    const auto cmd=c.cmd;
    dkCmdBufBarrier(cmd,DkBarrier_Fragments,DkInvalidateFlags_Image);
    bind_targets(c,c.colour,c.depth);
    viewport(cmd,c.x,c.y,c.w,c.h);
    if(smoke_box_set_){
        smoke_box_set_=false;
        if(!smoke_box_.width||!smoke_box_.height)return;   // nothing drawn on screen: the scene is unchanged
        dkCmdBufSetScissors(cmd,0,&smoke_box_,1);
    }
    triangle_state(cmd,false,true);
    DkBlendState blend;dkBlendStateDefaults(&blend);
    dkBlendStateSetFactors(&blend,DkBlendFactor_One,DkBlendFactor_SrcAlpha,DkBlendFactor_Zero,DkBlendFactor_One);
    dkBlendStateSetOps(&blend,DkBlendOp_Add,DkBlendOp_Add);
    dkCmdBufBindBlendState(cmd,0,&blend);
    dkCmdBufBindUniformBuffer(cmd,DkStage_Fragment,3,uniform,DK_UNIFORM_BUF_ALIGNMENT);
    bind_frame_descriptors(c.bindings,cmd,gpu,Images,gpu+SamplerOffset,1u);
    dkCmdBufBindTexture(cmd,DkStage_Fragment,0,dkMakeTextureHandle(SmokeColour,0));
    draw_triangle(cmd,triangle_,smoke_composite_);
}

}
#endif
