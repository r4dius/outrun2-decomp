#include "switch_post_aa.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <limits>
#include "../shaders/third_party/AreaTex.h"
#include "../shaders/third_party/SearchTex.h"

namespace outrun::switch_runtime {
namespace {
constexpr std::uint32_t SamplerOffset=0x400,UniformOffset=0x500,UploadOffset=0x1000;
std::uint32_t align(std::uint32_t n,std::uint32_t a){return (n+a-1u)&~(a-1u);}
void barrier(DkCmdBuf cmd){dkCmdBufBarrier(cmd,DkBarrier_Full,DkInvalidateFlags_Image|DkInvalidateFlags_L2Cache);}
void bind_target(DkCmdBuf cmd,const DkImage& image,const DkImageRect& rect){
    DkImageView view;dkImageViewDefaults(&view,&image);const DkImageView* targets[]{&view};
    dkCmdBufBindRenderTargets(cmd,targets,1,nullptr);
    const DkViewport viewport{float(rect.x),float(rect.y),float(rect.width),float(rect.height),0.f,1.f};
    const DkScissor scissor{rect.x,rect.y,rect.width,rect.height};
    dkCmdBufSetViewports(cmd,0,&viewport,1);dkCmdBufSetScissors(cmd,0,&scissor,1);
}
void graphics_state(DkCmdBuf cmd){
    DkRasterizerState raster;dkRasterizerStateDefaults(&raster);raster.cullMode=DkFace_None;dkCmdBufBindRasterizerState(cmd,&raster);
    DkColorState colour;dkColorStateDefaults(&colour);dkCmdBufBindColorState(cmd,&colour);
    DkColorWriteState write;dkColorWriteStateDefaults(&write);dkCmdBufBindColorWriteState(cmd,&write);
    DkDepthStencilState depth;dkDepthStencilStateDefaults(&depth);depth.depthTestEnable=false;depth.depthWriteEnable=false;depth.stencilTestEnable=false;
    dkCmdBufBindDepthStencilState(cmd,&depth);
    dkCmdBufBindVtxAttribState(cmd,nullptr,0);dkCmdBufBindVtxBufferState(cmd,nullptr,0);
}
}

void SwitchPostAa::release(DkQueue queue){
    // A failed allocation can leave dimensions/mode without either block.
    // Always invalidate logical reuse state, including that empty failure case.
    if((images||data)&&queue)dkQueueWaitIdle(queue);
    if(mode==2u&&data){
        const auto* cpu=static_cast<const std::uint32_t*>(dkMemBlockGetCpuAddr(data));
        const auto overflow=cpu[control_offset/4u+13u];
        std::printf("[AA] CMAA2 list-overflow=%u (%s)\n",overflow,overflow?"comparison invalid":"no dropped items");
    }
    if(images)dkMemBlockDestroy(images);
    if(data)dkMemBlockDestroy(data);
    images=data=nullptr;mode=width=height=data_bytes=image_bytes=0;lookup_upload_pending=false;
    candidate_offset=location_offset=item_offset=control_offset=indirect_offset=0;
    candidate_bytes=location_bytes=item_bytes=0;
}

bool SwitchPostAa::prepare(DkDevice device,DkQueue queue,unsigned selected,unsigned w,unsigned h){
    if(selected==mode&&(!selected||(w==width&&h==height)))return true;
    release(queue);
    if(!selected)return true;
    if(selected>2u||!(available&(1u<<(selected-1u)))||!w||!h)return false;
    mode=selected;width=w;height=h;
    DkImageLayout layouts[5]{};DkImage* targets[5]{};unsigned count=0;
    std::uint32_t offsets[5]{};
    auto image=[&](DkImage& target,DkImageFormat format,unsigned iw,unsigned ih,std::uint32_t usage){
        DkImageLayoutMaker maker;dkImageLayoutMakerDefaults(&maker,device);
        maker.format=format;maker.flags=usage;maker.dimensions[0]=iw;maker.dimensions[1]=ih;
        dkImageLayoutInitialize(&layouts[count],&maker);
        image_bytes=align(image_bytes,dkImageLayoutGetAlignment(&layouts[count]));offsets[count]=image_bytes;
        image_bytes+=static_cast<std::uint32_t>(dkImageLayoutGetSize(&layouts[count]));targets[count++]=&target;
    };
    image(scene,DkImageFormat_RGBA8_Unorm,w,h,DkImageFlags_UsageRender|DkImageFlags_Usage2DEngine|DkImageFlags_UsageLoadStore);
    if(mode==1u){
        image(edges,DkImageFormat_RG8_Unorm,w,h,DkImageFlags_UsageRender);
        image(weights,DkImageFormat_RGBA8_Unorm,w,h,DkImageFlags_UsageRender);
        image(area,DkImageFormat_RG8_Unorm,AREATEX_WIDTH,AREATEX_HEIGHT,DkImageFlags_Usage2DEngine);
        image(search,DkImageFormat_R8_Unorm,SEARCHTEX_WIDTH,SEARCHTEX_HEIGHT,DkImageFlags_Usage2DEngine);
        data_bytes=UploadOffset+align(AREATEX_SIZE,256)+SEARCHTEX_SIZE;
    }else{
        image(edges,DkImageFormat_R8_Uint,(w+1u)/2u,h,DkImageFlags_UsageLoadStore);
        image(heads,DkImageFormat_R32_Uint,(w+1u)/2u,(h+1u)/2u,DkImageFlags_UsageLoadStore);
        // Full-capacity reference allocation, including the dispatch fringe.
        // Avoid the upstream sample's probabilistic quarter-capacity lists.
        const std::uint64_t pixels=std::uint64_t((w+27u)/28u*28u)*((h+27u)/28u*28u);
        if(pixels>std::numeric_limits<std::uint32_t>::max()/16u){release(queue);return false;}
        candidate_bytes=static_cast<std::uint32_t>(pixels*4u);
        item_bytes=static_cast<std::uint32_t>(pixels*8u);
        location_bytes=((w+1u)/2u)*((h+1u)/2u)*4u;
        candidate_offset=UploadOffset;location_offset=align(candidate_offset+candidate_bytes,256);
        item_offset=align(location_offset+location_bytes,256);control_offset=align(item_offset+item_bytes,256);
        indirect_offset=control_offset+256;data_bytes=indirect_offset+256;
    }
    image_bytes=align(image_bytes,DK_MEMBLOCK_ALIGNMENT);data_bytes=align(data_bytes,DK_MEMBLOCK_ALIGNMENT);
    DkMemBlockMaker maker;dkMemBlockMakerDefaults(&maker,device,image_bytes);maker.flags=DkMemBlockFlags_GpuCached|DkMemBlockFlags_Image;
    images=dkMemBlockCreate(&maker);
    dkMemBlockMakerDefaults(&maker,device,data_bytes);maker.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
    data=dkMemBlockCreate(&maker);
    if(!images||!data){release(queue);return false;}
    for(unsigned i=0;i<count;++i)dkImageInitialize(targets[i],&layouts[i],images,offsets[i]);
    auto* cpu=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(data));std::memset(cpu,0,UploadOffset);
    auto descriptor=[&](unsigned slot,const DkImage& target,bool storage=false){
        DkImageView view;dkImageViewDefaults(&view,&target);DkImageDescriptor desc;dkImageDescriptorInitialize(&desc,&view,storage,false);
        std::memcpy(cpu+slot*sizeof(desc),&desc,sizeof(desc));
    };
    descriptor(0,scene);
    if(mode==1u){
        descriptor(1,edges);descriptor(2,area);descriptor(3,search);descriptor(4,weights);
        std::memcpy(cpu+UploadOffset,areaTexBytes,AREATEX_SIZE);
        std::memcpy(cpu+UploadOffset+align(AREATEX_SIZE,256),searchTexBytes,SEARCHTEX_SIZE);lookup_upload_pending=true;
    }else{
        descriptor(5,scene,true);descriptor(6,edges,true);descriptor(7,heads,true);
        std::memset(cpu+control_offset,0,64);
    }
    DkSampler sampler;dkSamplerDefaults(&sampler);sampler.minFilter=DkFilter_Linear;sampler.magFilter=DkFilter_Linear;
    sampler.wrapMode[0]=sampler.wrapMode[1]=DkWrapMode_ClampToEdge;
    DkSamplerDescriptor desc;dkSamplerDescriptorInitialize(&desc,&sampler);std::memcpy(cpu+SamplerOffset,&desc,sizeof(desc));
    std::printf("[AA] %s %ux%u: image=%u data=%u bytes; allocation excluded from steady timing\n",mode==1u?"SMAA1x Medium":"CMAA2 Medium",w,h,image_bytes,data_bytes);
    return true;
}

void SwitchPostAa::record(DkCmdBuf cmd,const DkShader& vertex,const DkImage& source,const DkImage& target,
    const DkImageRect& source_rect,const DkImageRect& target_rect){
    const auto gpu=dkMemBlockGetGpuAddr(data);
    DkImageView input,compact;dkImageViewDefaults(&input,&source);dkImageViewDefaults(&compact,&scene);
    const DkImageRect rect{0,0,0,width,height,1};
    barrier(cmd);dkCmdBufBlitImage(cmd,&input,&source_rect,&compact,&rect,DkBlitFlag_FilterNearest,0);barrier(cmd);
    dkCmdBufBindImageDescriptorSet(cmd,gpu,8);dkCmdBufBindSamplerDescriptorSet(cmd,gpu+SamplerOffset,1);
    dkCmdBufBarrier(cmd,DkBarrier_Full,DkInvalidateFlags_Descriptors);
    if(mode==1u){
        if(lookup_upload_pending){
            DkImageView av,sv;dkImageViewDefaults(&av,&area);dkImageViewDefaults(&sv,&search);
            const DkCopyBuf ab{gpu+UploadOffset,AREATEX_PITCH,AREATEX_SIZE};
            const DkCopyBuf sb{gpu+UploadOffset+align(AREATEX_SIZE,256),SEARCHTEX_PITCH,SEARCHTEX_SIZE};
            const DkImageRect ar{0,0,0,AREATEX_WIDTH,AREATEX_HEIGHT,1},sr{0,0,0,SEARCHTEX_WIDTH,SEARCHTEX_HEIGHT,1};
            dkCmdBufCopyBufferToImage(cmd,&ab,&av,&ar,0);dkCmdBufCopyBufferToImage(cmd,&sb,&sv,&sr,0);barrier(cmd);
            lookup_upload_pending=false;
        }
        graphics_state(cmd);
        for(unsigned i=0;i<5;++i)dkCmdBufBindTexture(cmd,DkStage_Fragment,i,dkMakeTextureHandle(i,0));
        for(unsigned pass=0;pass<3;++pass){
            const auto& destination=pass==2?target:pass==1?weights:edges;
            const auto& viewport=pass==2?target_rect:rect;
            bind_target(cmd,destination,viewport);
            if(pass==0)dkCmdBufClearColorFloat(cmd,0,DkColorMask_RGBA,0,0,0,0);
            const DkShader* shaders[]{&vertex,&smaa[pass]};dkCmdBufBindShaders(cmd,DkStageFlag_GraphicsMask,shaders,2);
            const float params[]{1.f/width,1.f/height,float(width),float(height),float(viewport.x),float(viewport.y),float(viewport.width),float(viewport.height)};
            dkCmdBufBindUniformBuffer(cmd,DkStage_Fragment,0,gpu+UniformOffset,DK_UNIFORM_BUF_ALIGNMENT);
            dkCmdBufPushConstants(cmd,gpu+UniformOffset,DK_UNIFORM_BUF_ALIGNMENT,0,sizeof(params),params);
            dkCmdBufDraw(cmd,DkPrimitive_Triangles,3,1,0,0);barrier(cmd);
        }
    }else{
        // Preserve the cumulative overflow word at index 13 until release.
        const std::uint32_t controls[13]{candidate_bytes/4u,location_bytes/4u,item_bytes/8u};
        dkCmdBufPushData(cmd,gpu+control_offset,controls,sizeof(controls));
        dkCmdBufBindTexture(cmd,DkStage_Compute,0,dkMakeTextureHandle(0,0));
        dkCmdBufBindImage(cmd,DkStage_Compute,0,dkMakeImageHandle(5));
        dkCmdBufBindImage(cmd,DkStage_Compute,1,dkMakeImageHandle(6));
        dkCmdBufBindImage(cmd,DkStage_Compute,5,dkMakeImageHandle(7));
        dkCmdBufBindStorageBuffer(cmd,DkStage_Compute,2,gpu+candidate_offset,candidate_bytes);
        dkCmdBufBindStorageBuffer(cmd,DkStage_Compute,3,gpu+location_offset,location_bytes);
        dkCmdBufBindStorageBuffer(cmd,DkStage_Compute,4,gpu+item_offset,item_bytes);
        dkCmdBufBindStorageBuffer(cmd,DkStage_Compute,6,gpu+control_offset,64);
        dkCmdBufBindStorageBuffer(cmd,DkStage_Compute,7,gpu+indirect_offset,16);barrier(cmd);
        auto shader=[&](unsigned i){const DkShader* selected[]{&cmaa[i]};dkCmdBufBindShaders(cmd,DkStageFlag_Compute,selected,1);};
        shader(0);dkCmdBufDispatchCompute(cmd,(width+27u)/28u,(height+27u)/28u,1);barrier(cmd);
        shader(1);dkCmdBufDispatchCompute(cmd,2,1,1);barrier(cmd);
        shader(2);dkCmdBufDispatchComputeIndirect(cmd,gpu+indirect_offset);barrier(cmd);
        shader(1);dkCmdBufDispatchCompute(cmd,1,2,1);barrier(cmd);
        shader(3);dkCmdBufDispatchComputeIndirect(cmd,gpu+indirect_offset);barrier(cmd);
        // Match the existing compositor's opaque alpha, including pixels
        // CMAA2 left untouched. HUD blending follows this pass at output size.
        graphics_state(cmd);bind_target(cmd,target,target_rect);
        const DkShader* shaders[]{&vertex,&copy};dkCmdBufBindShaders(cmd,DkStageFlag_GraphicsMask,shaders,2);
        dkCmdBufBindTexture(cmd,DkStage_Fragment,0,dkMakeTextureHandle(0,0));
        const float params[]{1.f/width,1.f/height,float(width),float(height),float(target_rect.x),float(target_rect.y),float(target_rect.width),float(target_rect.height)};
        dkCmdBufBindUniformBuffer(cmd,DkStage_Fragment,0,gpu+UniformOffset,DK_UNIFORM_BUF_ALIGNMENT);
        dkCmdBufPushConstants(cmd,gpu+UniformOffset,DK_UNIFORM_BUF_ALIGNMENT,0,sizeof(params),params);
        dkCmdBufDraw(cmd,DkPrimitive_Triangles,3,1,0,0);barrier(cmd);
    }
}
}
