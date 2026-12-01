#include "system/port_fault.hpp"
#ifdef OR2_FSR_FRAMEGEN
#include "enhancements/frame_generation_vulkan.hpp"
#include "ffx_vk_dispatch.hpp"
#include <FidelityFX/host/ffx_frameinterpolation.h>
#include <FidelityFX/host/ffx_opticalflow.h>
#ifdef OR2_FSR_DEBUG_RESOURCES
#include "ffx_frameinterpolation_private.h"
#endif
#include <FidelityFX/host/backends/vk/ffx_vk.h>
#include <cstddef>
#include <vector>
#include <stdexcept>
#include <chrono>
#include <cstdio>
namespace outrun::enhancements {
namespace {
void check(FfxErrorCode code,const char* what){if(code!=FFX_OK)throw std::runtime_error(std::string(what)+": AMD error "+std::to_string(int(code)));}
FfxResource image(const FsrVulkanImage& i,const wchar_t* name,bool output=false){
    VkImageCreateInfo d{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};d.imageType=VK_IMAGE_TYPE_2D;d.format=i.format;
    d.extent={i.size.width,i.size.height,1};d.mipLevels=d.arrayLayers=1;d.samples=VK_SAMPLE_COUNT_1_BIT;
    d.usage=output?VK_IMAGE_USAGE_STORAGE_BIT:VK_IMAGE_USAGE_SAMPLED_BIT;
    return ffxGetResourceVK(reinterpret_cast<void*>(i.image),ffxGetImageResourceDescriptionVK(i.image,d),name,
        output?FFX_RESOURCE_STATE_UNORDERED_ACCESS:FFX_RESOURCE_STATE_COMPUTE_READ);
}
}
struct FrameGenerationVulkan::Impl {
    explicit Impl(FsrVulkanDevice d):device(d){}
    FsrVulkanDevice device;VkDeviceContext vk{};FfxInterface backend{};
    FfxFrameInterpolationContext interpolation{};FfxOpticalflowContext flow{};
    struct alignas(64) Block {std::byte data[64];};std::vector<Block> scratch;
    std::array<FfxResourceInternal,5> resources{};unsigned resource_count{};FfxUInt32 shared_id{};
    bool interpolation_created{},flow_created{},shared_created{},history{};
    Resolution render{},output{};std::uint64_t sequence{};
    ~Impl(){
        if(interpolation_created)ffxFrameInterpolationContextDestroy(&interpolation);
        if(flow_created)ffxOpticalflowContextDestroy(&flow);
        for(unsigned i=0;i<resource_count;++i)backend.fpDestroyResource(&backend,resources[i],shared_id);
        if(shared_created)backend.fpDestroyBackendContext(&backend,shared_id);
    }
    FfxResource shared(unsigned i){return backend.fpGetResource(&backend,resources[i]);}
};
FrameGenerationVulkan::FrameGenerationVulkan(FsrVulkanDevice d):impl_(std::make_unique<Impl>(d)){}
FrameGenerationVulkan::~FrameGenerationVulkan()=default;
#ifdef OR2_FSR_DEBUG_RESOURCES
std::array<FrameGenerationVulkan::DebugImage,8> FrameGenerationVulkan::debug_images()const{
    auto& n=*impl_;auto& context=*reinterpret_cast<FfxFrameInterpolationContext_Private*>(&n.interpolation);
    const FfxResourceInternal resources[]{n.resources[0],n.resources[1],n.resources[2],context.srvResources[14],
        context.srvResources[15],context.srvResources[16],context.srvResources[3],context.srvResources[13]};
    const char* names[]{"dilated-depth","dilated-motion","previous-depth","disocclusion","game-field-x","game-field-y","previous-source","interpolated-depth"};
    std::array<DebugImage,8> result{};
    for(unsigned i=0;i<result.size();++i){const auto r=n.backend.fpGetResource(&n.backend,resources[i]);
        VkFormat format=VK_FORMAT_UNDEFINED;
        switch(r.description.format){
        case FFX_SURFACE_FORMAT_R32_FLOAT:format=VK_FORMAT_R32_SFLOAT;break;
        case FFX_SURFACE_FORMAT_R32G32_FLOAT:format=VK_FORMAT_R32G32_SFLOAT;break;
        case FFX_SURFACE_FORMAT_R32_UINT:format=VK_FORMAT_R32_UINT;break;
        case FFX_SURFACE_FORMAT_R16G16_FLOAT:format=VK_FORMAT_R16G16_SFLOAT;break;
        case FFX_SURFACE_FORMAT_R8G8_UNORM:format=VK_FORMAT_R8G8_UNORM;break;
        case FFX_SURFACE_FORMAT_R8G8B8A8_UNORM:format=VK_FORMAT_R8G8B8A8_UNORM;break;
        default:throw std::runtime_error("Unknown FG debug image format");}
        const auto layout=r.state==FFX_RESOURCE_STATE_UNORDERED_ACCESS?VK_IMAGE_LAYOUT_GENERAL:
            r.state==FFX_RESOURCE_STATE_COPY_DEST?VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
            r.state==FFX_RESOURCE_STATE_COPY_SRC?VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        result[i]={{reinterpret_cast<VkImage>(r.resource),format,{r.description.width,r.description.height}},layout,names[i]};
    }
    return result;
}
#endif
bool FrameGenerationVulkan::configure(Resolution render,Resolution output,std::string& error){
    error.clear();try{
        if(impl_->interpolation_created&&impl_->render==render&&impl_->output==output){impl_->history=false;return true;}
        const auto started=std::chrono::steady_clock::now();auto n=std::make_unique<Impl>(impl_->device);
        if(!or2_ffx_vk::initialize(n->device.instance,n->device.device,n->device.get_instance_proc,n->device.get_device_proc))throw std::runtime_error("FG Vulkan dispatch unavailable");
        n->vk={n->device.device,n->device.physical,n->device.get_device_proc,n->device.pipeline_cache};
        const auto bytes=ffxGetScratchMemorySizeVK(n->device.physical,3);n->scratch.resize((bytes+63)/64);
        check(ffxGetInterfaceVK(&n->backend,ffxGetDeviceVK(&n->vk),n->scratch.data(),bytes,3),"FG backend");
        FfxFrameInterpolationContextDescription d{};d.maxRenderSize={render.width,render.height};d.displaySize={output.width,output.height};
        d.backBufferFormat=d.previousInterpolationSourceFormat=FFX_SURFACE_FORMAT_R8G8B8A8_UNORM;d.backendInterface=n->backend;
        check(ffxFrameInterpolationContextCreate(&n->interpolation,&d),"FG interpolation context");n->interpolation_created=true;
        FfxOpticalflowContextDescription of{};of.resolution=d.displaySize;of.backendInterface=n->backend;
        check(ffxOpticalflowContextCreate(&n->flow,&of),"FG optical flow context");n->flow_created=true;
        check(n->backend.fpCreateBackendContext(&n->backend,FFX_EFFECT_FRAMEINTERPOLATION,nullptr,&n->shared_id),"FG shared context");n->shared_created=true;
        FfxFrameInterpolationSharedResourceDescriptions fi{};FfxOpticalflowSharedResourceDescriptions optical{};
        check(ffxFrameInterpolationGetSharedResourceDescriptions(&n->interpolation,&fi),"FG resource descriptions");
        // The analytical shaders retain current/previous Z for moving 3D
        // surfaces. Upscaling still reads the unchanged current-Z channel.
        fi.dilatedDepth.resourceDescription.format=FFX_SURFACE_FORMAT_R32G32_FLOAT;
        check(ffxOpticalflowGetSharedResourceDescriptions(&n->flow,&optical),"Optical flow resource descriptions");
        const FfxCreateResourceDescription resources[]{fi.dilatedDepth,fi.dilatedMotionVectors,fi.reconstructedPrevNearestDepth,optical.opticalFlowVector,optical.opticalFlowSCD};
        for(const auto& r:resources){check(n->backend.fpCreateResource(&n->backend,&r,n->shared_id,&n->resources[n->resource_count]),"FG shared resource");++n->resource_count;}
        n->render=render;n->output=output;impl_=std::move(n);
        std::fprintf(stdout,"[frame-generation] configured %ux%u in %.3f ms\n",output.width,output.height,
                     std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count());return true;
    }catch(const std::exception& e){OR2_PORT_FAULT();error=e.what();return false;}
}
bool FrameGenerationVulkan::dispatch(VkCommandBuffer command,const FsrPreparedFrame& frame,const FsrVulkanInputs& in,
                                     const FrameGenerationCamera& camera,bool& has_midpoint,std::string& error){
    error.clear();has_midpoint=false;try{
        auto& n=*impl_;const auto& f=frame.info;
        if(!n.interpolation_created||!command||f.render!=n.render||f.output!=n.output||in.colour.size!=f.output||in.output.size!=f.output)
            throw std::runtime_error("FG dimensions or command buffer are invalid");
        if(in.colour.format!=VK_FORMAT_R8G8B8A8_UNORM||in.output.format!=VK_FORMAT_R8G8B8A8_UNORM||in.depth.size!=f.render||in.motion.size!=f.render||in.depth.format!=VK_FORMAT_R32G32_SFLOAT)
            throw std::runtime_error("FG requires SDR RGBA8 colour and matching depth/motion");
        const bool reset=frame.reset||!n.history;const auto id=n.sequence++;
        FfxFrameInterpolationPrepareDescription prepare{};prepare.commandList=ffxGetCommandListVK(command);
        prepare.renderSize={f.render.width,f.render.height};prepare.jitterOffset={frame.jitter.x,frame.jitter.y};prepare.motionVectorScale={1,1};
        prepare.frameTimeDelta=f.delta_ms;prepare.cameraNear=f.camera_near;prepare.cameraFar=f.camera_far;
        prepare.cameraFovAngleVertical=f.vertical_fov;prepare.viewSpaceToMetersFactor=f.world_to_meters;prepare.frameID=id;
        prepare.depth=image(in.depth,L"OutRun-FG-depth");prepare.motionVectors=image(in.motion,L"OutRun-FG-motion");
        prepare.dilatedDepth=n.shared(0);prepare.dilatedMotionVectors=n.shared(1);prepare.reconstructedPrevDepth=n.shared(2);
        for(unsigned i=0;i<3;++i){prepare.cameraPosition[i]=camera.position[i];prepare.cameraUp[i]=camera.up[i];
            prepare.cameraRight[i]=camera.right[i];prepare.cameraForward[i]=camera.forward[i];}
        check(ffxFrameInterpolationPrepare(&n.interpolation,&prepare),"FG prepare");
        FfxOpticalflowDispatchDescription optical{};optical.commandList=prepare.commandList;optical.color=image(in.colour,L"OutRun-FG-colour");
        optical.opticalFlowVector=n.shared(3);optical.opticalFlowSCD=n.shared(4);optical.reset=reset;
        optical.backbufferTransferFunction=FFX_BACKBUFFER_TRANSFER_FUNCTION_SRGB;optical.minMaxLuminance={0,1};
        check(ffxOpticalflowContextDispatch(&n.flow,&optical),"FG optical flow");
        FfxFrameInterpolationDispatchDescription d{};d.commandList=prepare.commandList;d.displaySize={f.output.width,f.output.height};d.renderSize=prepare.renderSize;
        d.currentBackBuffer=d.currentBackBuffer_HUDLess=optical.color;d.output=image(in.output,L"OutRun-FG-output",true);
        d.interpolationRect={0,0,int(f.output.width),int(f.output.height)};d.opticalFlowVector=optical.opticalFlowVector;d.opticalFlowSceneChangeDetection=optical.opticalFlowSCD;
        const auto flow=n.backend.fpGetResourceDescription(&n.backend,n.resources[3]);d.opticalFlowBufferSize={flow.width,flow.height};
        d.opticalFlowScale={1.f/f.output.width,1.f/f.output.height};d.opticalFlowBlockSize=8;
        d.cameraNear=f.camera_near;d.cameraFar=f.camera_far;d.cameraFovAngleVertical=f.vertical_fov;d.viewSpaceToMetersFactor=f.world_to_meters;
        d.frameTimeDelta=f.delta_ms;d.reset=reset;d.backBufferTransferFunction=FFX_BACKBUFFER_TRANSFER_FUNCTION_SRGB;d.minMaxLuminance[1]=1;d.frameID=id;
        d.dilatedDepth=prepare.dilatedDepth;d.dilatedMotionVectors=prepare.dilatedMotionVectors;d.reconstructedPrevDepth=prepare.reconstructedPrevDepth;
        check(ffxFrameInterpolationDispatch(&n.interpolation,&d),"FG interpolate");has_midpoint=!reset;n.history=true;return true;
    }catch(const std::exception& e){OR2_PORT_FAULT();impl_->history=false;error=e.what();return false;}
}
}
#endif
