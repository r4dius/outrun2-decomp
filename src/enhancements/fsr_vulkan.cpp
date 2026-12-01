#ifdef OR2_FSR_VULKAN
#include "enhancements/fsr_vulkan.hpp"
#include "ffx_vk_dispatch.hpp"
#include <FidelityFX/host/ffx_fsr3upscaler.h>
#include <FidelityFX/host/backends/vk/ffx_vk.h>
#include <array>
#include <cstddef>
#include <cmath>
#include <vector>

namespace outrun::enhancements {
namespace {
bool result(FfxErrorCode code,const char* operation,std::string& error){
    if(code==FFX_OK)return true;
    error=std::string(operation)+": AMD error "+std::to_string(int(code));return false;
}
FfxResource resource(const FsrVulkanImage& image,const wchar_t* name,bool output=false){
    if(!image.image)return {};
    VkImageCreateInfo description{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    description.imageType=VK_IMAGE_TYPE_2D;description.format=image.format;
    description.extent={image.size.width,image.size.height,1};description.mipLevels=1;description.arrayLayers=1;
    description.samples=VK_SAMPLE_COUNT_1_BIT;description.usage=output?VK_IMAGE_USAGE_STORAGE_BIT:VK_IMAGE_USAGE_SAMPLED_BIT;
    return ffxGetResourceVK(reinterpret_cast<void*>(image.image),ffxGetImageResourceDescriptionVK(image.image,description),name,
        output?FFX_RESOURCE_STATE_UNORDERED_ACCESS:FFX_RESOURCE_STATE_COMPUTE_READ);
}
bool matches(const FsrVulkanImage& image,Resolution size){return image.image&&image.size==size&&image.format!=VK_FORMAT_UNDEFINED;}
}
struct Fsr31Vulkan::Impl {
    explicit Impl(FsrVulkanDevice d):device(d){}
    FsrVulkanDevice device;
    VkDeviceContext vk{};
    FfxInterface backend{};
    FfxFsr3UpscalerContext context{};
    struct alignas(64) ScratchBlock { std::byte bytes[64]; };
    std::vector<ScratchBlock> scratch;
    std::array<FfxResourceInternal,3> shared{};
    FfxUInt32 shared_context{};
    unsigned shared_count{};
    bool created{},shared_created{};
    Resolution max_render{},output{};
    ~Impl(){
        if(created)ffxFsr3UpscalerContextDestroy(&context);
        for(unsigned i=0;i<shared_count;++i)backend.fpDestroyResource(&backend,shared[i],shared_context);
        if(shared_created)backend.fpDestroyBackendContext(&backend,shared_context);
    }
};
Fsr31Vulkan::Fsr31Vulkan(FsrVulkanDevice device):impl_(std::make_unique<Impl>(device)){}
Fsr31Vulkan::~Fsr31Vulkan()=default;
bool Fsr31Vulkan::configure(Resolution render,Resolution output,std::string& error){
    error.clear();
#ifdef __FreeBSD__
    static const bool names_checked=[](){
        wchar_t source[64]{},copied[64]{};or2_ffx::copy(source,64,L"r_input_color");
        std::size_t (*volatile length)(const wchar_t*)=std::wcslen;
        wchar_t* (*volatile copy)(wchar_t*,const wchar_t*,std::size_t)=std::wmemcpy;
        int (*volatile compare)(const wchar_t*,const wchar_t*)=std::wcscmp;
        copy(copied,source,14);
        std::fprintf(stderr,"[fsr] wchar=%u CRT length=%u/13 copy=%s compare=%d\n",
            unsigned(sizeof(wchar_t)),unsigned(length(source)),or2_ffx::compare(source,copied)==0?"ok":"incompatible",compare(source,L"r_input_depth"));
        return true;
    }();(void)names_checked;
#endif
    if(!impl_->device.device||!impl_->device.physical||!impl_->device.get_device_proc){error="Missing FSR Vulkan device";return false;}
    FsrFrameInfo info;info.render=render;info.output=output;info.motion_vectors_valid=true;
    FsrPreparedFrame frame;FsrTemporal validation;
    if(!validation.prepare(info,frame,error))return false;
    if(impl_->created&&render==impl_->max_render&&output==impl_->output)return true;
    if(!or2_ffx_vk::initialize(impl_->device.instance,impl_->device.device,impl_->device.get_instance_proc,impl_->device.get_device_proc)){error="Missing FSR Vulkan instance/device dispatch";return false;}
    auto next=std::make_unique<Impl>(impl_->device);
    next->vk={next->device.device,next->device.physical,next->device.get_device_proc,next->device.pipeline_cache};
    const auto bytes=ffxGetScratchMemorySizeVK(next->device.physical,2);
    next->scratch.resize((bytes+sizeof(Impl::ScratchBlock)-1)/sizeof(Impl::ScratchBlock));
    if(!result(ffxGetInterfaceVK(&next->backend,ffxGetDeviceVK(&next->vk),next->scratch.data(),bytes,2),"Initialize FSR Vulkan interface",error))return false;
    FfxFsr3UpscalerContextDescription description{};
    description.flags=FFX_FSR3UPSCALER_ENABLE_AUTO_EXPOSURE;
    description.maxRenderSize={render.width,render.height};description.maxUpscaleSize={output.width,output.height};
    description.backendInterface=next->backend;
    if(!result(ffxFsr3UpscalerContextCreate(&next->context,&description),"Create FSR 3.1 context",error))return false;
    next->created=true;
    if(!result(next->backend.fpCreateBackendContext(&next->backend,FFX_EFFECT_FSR3UPSCALER,nullptr,&next->shared_context),"Create FSR shared context",error))return false;
    next->shared_created=true;
    FfxFsr3UpscalerSharedResourceDescriptions resources{};
    if(!result(ffxFsr3UpscalerGetSharedResourceDescriptions(&next->context,&resources),"Describe FSR shared resources",error))return false;
    const FfxCreateResourceDescription descriptions[]{resources.dilatedDepth,resources.dilatedMotionVectors,resources.reconstructedPrevNearestDepth};
    for(unsigned i=0;i<3;++i){
        if(!result(next->backend.fpCreateResource(&next->backend,&descriptions[i],next->shared_context,&next->shared[i]),"Allocate FSR shared resource",error))return false;
        ++next->shared_count;
    }
    next->max_render=render;next->output=output;impl_=std::move(next);return true;
}
bool Fsr31Vulkan::dispatch(VkCommandBuffer command,const FsrPreparedFrame& frame,const FsrSettings& settings,const FsrVulkanInputs& in,std::string& error){
    error.clear();
    if(settings.version!=FsrVersion::Fsr31){error="This adapter implements FSR 3.1; FSR 4 INT8 is not yet a runtime backend";return false;}
    if(!impl_->created||!command){error="FSR Vulkan context/command buffer is not ready";return false;}
    FsrTemporal validation;FsrPreparedFrame checked;
    if(!validation.prepare(frame.info,checked,error))return false;
    const auto& f=frame.info;
    if(f.render.width>impl_->max_render.width||f.render.height>impl_->max_render.height||f.output!=impl_->output||
       !matches(in.colour,f.render)||!matches(in.depth,f.render)||!matches(in.motion,f.render)||!matches(in.output,f.output)||
       (in.reactive.image&&!matches(in.reactive,f.render))||(in.transparency.image&&!matches(in.transparency,f.render))){error="FSR image dimensions do not match the configured frame";return false;}
    if((in.depth.format!=VK_FORMAT_R32_SFLOAT&&in.depth.format!=VK_FORMAT_R32G32_SFLOAT)||(in.motion.format!=VK_FORMAT_R16G16_SFLOAT&&in.motion.format!=VK_FORMAT_R32G32_SFLOAT)||
       in.colour.format!=VK_FORMAT_R8G8B8A8_UNORM||in.output.format!=VK_FORMAT_R8G8B8A8_UNORM){error="Initial FSR profile requires RGBA8 colour, R32F/RG32F depth and RG16F/RG32F motion";return false;}
    if(!std::isfinite(settings.sharpness)||settings.sharpness<0||settings.sharpness>1||
       !std::isfinite(frame.jitter.x)||!std::isfinite(frame.jitter.y)||std::abs(frame.jitter.x)>.5f||std::abs(frame.jitter.y)>.5f){error="Invalid FSR jitter/sharpness";return false;}
    FfxFsr3UpscalerDispatchDescription d{};
    d.commandList=ffxGetCommandListVK(command);
    d.color=resource(in.colour,L"OutRun-FSR-colour");d.depth=resource(in.depth,L"OutRun-FSR-depth");
    d.motionVectors=resource(in.motion,L"OutRun-FSR-motion");d.output=resource(in.output,L"OutRun-FSR-output",true);
    d.reactive=resource(in.reactive,L"OutRun-FSR-reactive");d.transparencyAndComposition=resource(in.transparency,L"OutRun-FSR-transparency");
    d.dilatedDepth=impl_->backend.fpGetResource(&impl_->backend,impl_->shared[0]);
    d.dilatedMotionVectors=impl_->backend.fpGetResource(&impl_->backend,impl_->shared[1]);
    d.reconstructedPrevNearestDepth=impl_->backend.fpGetResource(&impl_->backend,impl_->shared[2]);
    d.jitterOffset={frame.jitter.x,frame.jitter.y};d.motionVectorScale={1.f,1.f};
    d.renderSize={f.render.width,f.render.height};d.upscaleSize={f.output.width,f.output.height};
    d.enableSharpening=settings.sharpening;d.sharpness=settings.sharpness;d.frameTimeDelta=f.delta_ms;
    d.preExposure=f.pre_exposure;d.reset=frame.reset;d.cameraNear=f.camera_near;d.cameraFar=f.camera_far;
    d.cameraFovAngleVertical=f.vertical_fov;d.viewSpaceToMetersFactor=f.world_to_meters;
    return result(ffxFsr3UpscalerContextDispatch(&impl_->context,&d),"Dispatch FSR 3.1",error);
}
}
#endif // OR2_FSR_VULKAN: ports that glob enhancements need no Vulkan SDK.
