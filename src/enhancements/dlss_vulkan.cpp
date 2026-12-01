#ifdef OR2_DLSS_VULKAN
#include "enhancements/dlss_vulkan.hpp"
#include <nvsdk_ngx_vk.h>
#include <nvsdk_ngx_helpers_vk.h>
#include <nvsdk_ngx_helpers_dlssg_vk.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#include <climits>
#endif
namespace outrun::enhancements {
namespace {
// The project's NGX identity (NVSDK_NGX_ENGINE_TYPE_CUSTOM with a project GUID), as the Direct3D 12 adapter.
constexpr const char* ProjectId="5a0d2a3e-1c7b-4f63-9d5e-0b2a6c4f8e11";
// The program's folder: nvngx_dlss.dll / libnvidia-ngx-dlss.so ships next to it.
std::wstring program_folder(){
#if defined(_WIN32)
    wchar_t path[MAX_PATH]{};const DWORD n=GetModuleFileNameW(nullptr,path,MAX_PATH);
    std::wstring s(path,n);
#else
    char path[PATH_MAX]{};const auto n=readlink("/proc/self/exe",path,sizeof path-1);
    const std::string narrow(path,n>0?std::size_t(n):0);std::wstring s(narrow.begin(),narrow.end());
#endif
    const auto slash=s.find_last_of(L"\\/");return slash==std::wstring::npos?L".":s.substr(0,slash);
}
struct Ngx {bool initialised{},available{};unsigned generation_max{};VkDevice device{};};
Ngx& ngx(const FsrVulkanDevice& d){
    static Ngx n;
    if(n.initialised||n.device)return n;
    n.device=d.device;
    if(std::getenv("OR2_NO_DLSS"))return n;   // development: NGX left uninitialised (A/B checks)
    static const std::wstring folder=program_folder();
    static const wchar_t* paths[]{folder.c_str()};
    NVSDK_NGX_FeatureCommonInfo info{};info.PathListInfo.Path=paths;info.PathListInfo.Length=1;
    auto r=NVSDK_NGX_VULKAN_Init_with_ProjectID(ProjectId,NVSDK_NGX_ENGINE_TYPE_CUSTOM,"1.0",folder.c_str(),d.instance,d.physical,d.device,
        d.get_instance_proc,d.get_device_proc,&info);
    if(NVSDK_NGX_FAILED(r)){std::fprintf(stdout,"[dlss] Vulkan: NGX unavailable (0x%08x)\n",unsigned(r));return n;}
    n.initialised=true;
    NVSDK_NGX_Parameter* capabilities=nullptr;int available=0,driver=0;
    if(NVSDK_NGX_SUCCEED(NVSDK_NGX_VULKAN_GetCapabilityParameters(&capabilities))&&capabilities){
        capabilities->Get(NVSDK_NGX_Parameter_SuperSampling_Available,&available);
        capabilities->Get(NVSDK_NGX_Parameter_SuperSampling_NeedsUpdatedDriver,&driver);
        NVSDK_NGX_VULKAN_DestroyParameters(capabilities);}
    n.available=available!=0;
    std::fprintf(stdout,"[dlss] Vulkan: super sampling %s%s\n",n.available?"available":"unavailable",driver?" (driver update needed)":"");
    // Frame Generation: nvngx_dlssg next to the program, an RTX 40 or later (multi frame: RTX 50).
    if(NVSDK_NGX_SUCCEED(NVSDK_NGX_VULKAN_GetCapabilityParameters(&capabilities))&&capabilities){
        int generation=0,old_driver=0;unsigned frames=0;
        capabilities->Get(NVSDK_NGX_Parameter_FrameGeneration_Available,&generation);
        capabilities->Get(NVSDK_NGX_Parameter_FrameGeneration_NeedsUpdatedDriver,&old_driver);
        if(NVSDK_NGX_FAILED(capabilities->Get(NVSDK_NGX_DLSSG_Parameter_MultiFrameCountMax,&frames))||frames<1)frames=1;
        NVSDK_NGX_VULKAN_DestroyParameters(capabilities);
        n.generation_max=generation&&!old_driver?std::min(1u+frames,4u):0u;
        std::fprintf(stdout,"[dlss] Vulkan: frame generation %s (up to %ux)%s\n",n.generation_max?"available":"unavailable",n.generation_max,old_driver?" (driver update needed)":"");
    }
    return n;
}
NVSDK_NGX_PerfQuality_Value quality(FsrQuality q){
    switch(q){case FsrQuality::NativeAA:return NVSDK_NGX_PerfQuality_Value_DLAA;case FsrQuality::Quality:return NVSDK_NGX_PerfQuality_Value_MaxQuality;
    case FsrQuality::Balanced:return NVSDK_NGX_PerfQuality_Value_Balanced;case FsrQuality::Performance:return NVSDK_NGX_PerfQuality_Value_MaxPerf;
    default:return NVSDK_NGX_PerfQuality_Value_UltraPerformance;}
}
}
struct DlssVulkan::Impl {
    FsrVulkanDevice device;
    NVSDK_NGX_Handle* handle{};NVSDK_NGX_Parameter* parameters{};
    Resolution render{},output{};FsrQuality quality_mode{FsrQuality::Quality};
    PFN_vkCreateImageView create_view{};PFN_vkDestroyImageView destroy_view{};
    struct CachedView {VkImage image{};VkImageView view{};};
    CachedView views[5]{};
    ~Impl(){
        if(handle)NVSDK_NGX_VULKAN_ReleaseFeature(handle);
        if(parameters)NVSDK_NGX_VULKAN_DestroyParameters(parameters);
        for(auto& v:views)if(v.view)destroy_view(device.device,v.view,nullptr);
    }
    // NGX takes image views; one per input slot, rebuilt when the image changes.
    NVSDK_NGX_Resource_VK resource(unsigned slot,const FsrVulkanImage& image,bool write){
        auto& v=views[slot];
        if(v.image!=image.image){
            if(v.view)destroy_view(device.device,v.view,nullptr);
            VkImageViewCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};info.image=image.image;info.viewType=VK_IMAGE_VIEW_TYPE_2D;info.format=image.format;
            info.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
            v.view=VK_NULL_HANDLE;v.image=image.image;
            if(create_view(device.device,&info,nullptr,&v.view)!=VK_SUCCESS){v.image=VK_NULL_HANDLE;v.view=VK_NULL_HANDLE;}
        }
        return NVSDK_NGX_Create_ImageView_Resource_VK(v.view,image.image,{VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1},image.format,image.size.width,image.size.height,write);
    }
};
DlssVulkan::DlssVulkan(FsrVulkanDevice d):impl_(std::make_unique<Impl>()){
    impl_->device=d;
    impl_->create_view=reinterpret_cast<PFN_vkCreateImageView>(d.get_device_proc(d.device,"vkCreateImageView"));
    impl_->destroy_view=reinterpret_cast<PFN_vkDestroyImageView>(d.get_device_proc(d.device,"vkDestroyImageView"));
}
DlssVulkan::~DlssVulkan()=default;
bool DlssVulkan::available(const FsrVulkanDevice& d){return d.device&&ngx(d).available;}
bool DlssVulkan::configure(Resolution render,Resolution output,FsrQuality q,std::string& error){
    auto& i=*impl_;
    if(!available(i.device)){error="DLSS is unavailable on this Vulkan device";return false;}
    if(i.handle){NVSDK_NGX_VULKAN_ReleaseFeature(i.handle);i.handle=nullptr;}
    if(!i.parameters&&NVSDK_NGX_FAILED(NVSDK_NGX_VULKAN_GetCapabilityParameters(&i.parameters))){error="DLSS parameters unavailable";return false;}
    i.render=render;i.output=output;i.quality_mode=q;return true;   // the feature is created on the first dispatch's command buffer
}
bool DlssVulkan::prepare(VkCommandBuffer command,FsrQuality wanted,std::string& error){
    auto& i=*impl_;
    if(!i.parameters||!command){error="DLSS is not configured";return false;}
    if(i.handle&&wanted==i.quality_mode)return true;
    if(i.handle){NVSDK_NGX_VULKAN_ReleaseFeature(i.handle);i.handle=nullptr;}
    i.quality_mode=wanted;
    NVSDK_NGX_DLSS_Create_Params c{};
    c.Feature.InWidth=i.render.width;c.Feature.InHeight=i.render.height;c.Feature.InTargetWidth=i.output.width;c.Feature.InTargetHeight=i.output.height;
    c.Feature.InPerfQualityValue=quality(i.quality_mode);
    c.InFeatureCreateFlags=NVSDK_NGX_DLSS_Feature_Flags_MVLowRes|NVSDK_NGX_DLSS_Feature_Flags_AutoExposure;
    const auto r=NGX_VULKAN_CREATE_DLSS_EXT1(i.device.device,command,1,1,&i.handle,i.parameters,&c);
    if(NVSDK_NGX_FAILED(r)){i.handle=nullptr;error="DLSS feature creation failed (0x"+std::to_string(unsigned(r))+")";return false;}
    return true;
}
bool DlssVulkan::dispatch(VkCommandBuffer command,const FsrPreparedFrame& frame,const FsrSettings& settings,const FsrVulkanInputs& in,std::string& error){
    auto& i=*impl_;const auto& f=frame.info;
    if(!i.parameters||!command){error="DLSS is not configured";return false;}
    if(!i.handle||settings.quality!=i.quality_mode){
        if(i.handle){NVSDK_NGX_VULKAN_ReleaseFeature(i.handle);i.handle=nullptr;}
        i.quality_mode=settings.quality;
        NVSDK_NGX_DLSS_Create_Params c{};
        c.Feature.InWidth=i.render.width;c.Feature.InHeight=i.render.height;c.Feature.InTargetWidth=i.output.width;c.Feature.InTargetHeight=i.output.height;
        c.Feature.InPerfQualityValue=quality(i.quality_mode);
        c.InFeatureCreateFlags=NVSDK_NGX_DLSS_Feature_Flags_MVLowRes|NVSDK_NGX_DLSS_Feature_Flags_AutoExposure;
        const auto r=NGX_VULKAN_CREATE_DLSS_EXT1(i.device.device,command,1,1,&i.handle,i.parameters,&c);
        if(NVSDK_NGX_FAILED(r)){i.handle=nullptr;error="DLSS feature creation failed (0x"+std::to_string(unsigned(r))+")";return false;}
    }
    auto colour=i.resource(0,in.colour,false),output=i.resource(1,in.output,true),depth=i.resource(2,in.depth,false),motion=i.resource(3,in.motion,false);
    NVSDK_NGX_VK_DLSS_Eval_Params e{};
    e.Feature.pInColor=&colour;e.Feature.pInOutput=&output;e.pInDepth=&depth;e.pInMotionVectors=&motion;
    // Motion in render pixels (current to previous) and the projection jitter in render pixels.
    e.InJitterOffsetX=frame.jitter.x;e.InJitterOffsetY=frame.jitter.y;e.InMVScaleX=e.InMVScaleY=1.f;
    e.InRenderSubrectDimensions={f.render.width,f.render.height};e.InReset=frame.reset?1:0;
    e.InPreExposure=f.pre_exposure;e.InExposureScale=1.f;e.InFrameTimeDeltaInMsec=f.delta_ms;
    const auto r=NGX_VULKAN_EVALUATE_DLSS_EXT(command,i.handle,i.parameters,&e);
    if(NVSDK_NGX_FAILED(r)){error="DLSS evaluate failed (0x"+std::to_string(unsigned(r))+")";return false;}
    return true;
}
// ---- Frame Generation ----
namespace {
using Matrix=std::array<float,16>;   // row-major, row vectors (D3D): v' = v * M
Matrix multiply(const Matrix& a,const Matrix& b){
    Matrix r{};for(int i=0;i<4;++i)for(int j=0;j<4;++j){float s=0;for(int k=0;k<4;++k)s+=a[i*4+k]*b[k*4+j];r[i*4+j]=s;}return r;}
Matrix inverse(const Matrix& m){   // Gauss-Jordan; a singular matrix gives the identity
    double a[4][8];for(int i=0;i<4;++i)for(int j=0;j<8;++j)a[i][j]=j<4?m[i*4+j]:(j-4==i?1.0:0.0);
    for(int c=0;c<4;++c){int p=c;for(int r=c+1;r<4;++r)if(std::fabs(a[r][c])>std::fabs(a[p][c]))p=r;
        if(std::fabs(a[p][c])<1e-12){Matrix id{};id[0]=id[5]=id[10]=id[15]=1.f;return id;}
        if(p!=c)for(int j=0;j<8;++j)std::swap(a[p][j],a[c][j]);
        const double d=a[c][c];for(int j=0;j<8;++j)a[c][j]/=d;
        for(int r=0;r<4;++r)if(r!=c){const double f=a[r][c];for(int j=0;j<8;++j)a[r][j]-=f*a[c][j];}}
    Matrix r{};for(int i=0;i<4;++i)for(int j=0;j<4;++j)r[i*4+j]=float(a[i][j+4]);return r;}
// The D3D perspective (left-handed, depth 0..1) of the camera, without jitter.
Matrix projection(const DlssGenerationCamera& c){
    const float y=1.f/std::tan(c.vertical_fov*.5f),x=y/std::max(1e-3f,c.aspect),q=c.far_z/(c.far_z-c.near_z);
    Matrix p{};p[0]=x;p[5]=y;p[10]=q;p[11]=1.f;p[14]=-q*c.near_z;return p;}
void copy(float (&out)[4][4],const Matrix& m){for(int i=0;i<4;++i)for(int j=0;j<4;++j)out[i][j]=m[i*4+j];}
}
struct DlssFrameGenerationVulkan::Impl {
    FsrVulkanDevice device;
    NVSDK_NGX_Handle* handle{};NVSDK_NGX_Parameter* parameters{};
    Resolution render{},output{};VkFormat backbuffer{VK_FORMAT_R8G8B8A8_UNORM};
    PFN_vkCreateImageView create_view{};PFN_vkDestroyImageView destroy_view{};
    struct CachedView {VkImage image{};VkImageView view{};};
    CachedView views[8]{};
    DlssGenerationCamera previous{};bool has_previous{};
    ~Impl(){
        if(handle)NVSDK_NGX_VULKAN_ReleaseFeature(handle);
        if(parameters)NVSDK_NGX_VULKAN_DestroyParameters(parameters);
        for(auto& v:views)if(v.view)destroy_view(device.device,v.view,nullptr);
    }
    NVSDK_NGX_Resource_VK resource(unsigned slot,const FsrVulkanImage& image,bool write){
        auto& v=views[slot];
        if(v.image!=image.image){
            if(v.view)destroy_view(device.device,v.view,nullptr);
            VkImageViewCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};info.image=image.image;info.viewType=VK_IMAGE_VIEW_TYPE_2D;info.format=image.format;
            info.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
            v.view=VK_NULL_HANDLE;v.image=image.image;
            if(create_view(device.device,&info,nullptr,&v.view)!=VK_SUCCESS){v.image=VK_NULL_HANDLE;v.view=VK_NULL_HANDLE;}
        }
        return NVSDK_NGX_Create_ImageView_Resource_VK(v.view,image.image,{VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1},image.format,image.size.width,image.size.height,write);
    }
};
DlssFrameGenerationVulkan::DlssFrameGenerationVulkan(FsrVulkanDevice d):impl_(std::make_unique<Impl>()){
    impl_->device=d;
    impl_->create_view=reinterpret_cast<PFN_vkCreateImageView>(d.get_device_proc(d.device,"vkCreateImageView"));
    impl_->destroy_view=reinterpret_cast<PFN_vkDestroyImageView>(d.get_device_proc(d.device,"vkDestroyImageView"));
}
DlssFrameGenerationVulkan::~DlssFrameGenerationVulkan()=default;
unsigned DlssFrameGenerationVulkan::max_factor(const FsrVulkanDevice& d){return d.device?ngx(d).generation_max:0u;}
bool DlssFrameGenerationVulkan::configure(Resolution render,Resolution output,VkFormat backbuffer,std::string& error){
    auto& i=*impl_;
    if(!max_factor(i.device)){error="DLSS Frame Generation is unavailable on this Vulkan device";return false;}
    if(i.handle){NVSDK_NGX_VULKAN_ReleaseFeature(i.handle);i.handle=nullptr;}
    if(!i.parameters&&NVSDK_NGX_FAILED(NVSDK_NGX_VULKAN_GetCapabilityParameters(&i.parameters))){error="DLSS Frame Generation parameters unavailable";return false;}
    i.render=render;i.output=output;i.backbuffer=backbuffer;i.has_previous=false;return true;   // created on the first dispatch's command buffer
}
bool DlssFrameGenerationVulkan::prepare(VkCommandBuffer command,std::string& error){
    auto& i=*impl_;
    if(!i.parameters||!command){error="DLSS Frame Generation is not configured";return false;}
    if(i.handle)return true;
    NVSDK_NGX_DLSSG_Create_Params c{};c.Width=i.output.width;c.Height=i.output.height;c.NativeBackbufferFormat=unsigned(i.backbuffer);
    c.RenderWidth=i.render.width;c.RenderHeight=i.render.height;c.DynamicResolutionScaling=false;
    const auto r=NGX_VK_CREATE_DLSSG(command,1,1,&i.handle,i.parameters,&c);
    if(NVSDK_NGX_FAILED(r)){i.handle=nullptr;error="DLSS Frame Generation feature creation failed (0x"+std::to_string(unsigned(r))+")";return false;}
    return true;
}
bool DlssFrameGenerationVulkan::dispatch(VkCommandBuffer command,const FsrPreparedFrame& frame,const DlssGenerationCamera& camera,const FsrVulkanImage& scene,
                                         const FsrVulkanImage& depth,const FsrVulkanImage& motion,const FsrVulkanImage& output,
                                         unsigned factor,unsigned index,std::string& error){
    auto& i=*impl_;
    if(!i.parameters||!command){error="DLSS Frame Generation is not configured";return false;}
    if(!i.handle){
        NVSDK_NGX_DLSSG_Create_Params c{};c.Width=i.output.width;c.Height=i.output.height;c.NativeBackbufferFormat=unsigned(i.backbuffer);
        c.RenderWidth=i.render.width;c.RenderHeight=i.render.height;c.DynamicResolutionScaling=false;
        const auto r=NGX_VK_CREATE_DLSSG(command,1,1,&i.handle,i.parameters,&c);
        if(NVSDK_NGX_FAILED(r)){i.handle=nullptr;error="DLSS Frame Generation feature creation failed (0x"+std::to_string(unsigned(r))+")";return false;}
    }
    auto back=i.resource(0,scene,false),z=i.resource(1,depth,false),mv=i.resource(2,motion,false),out=i.resource(3+(index-1)%5,output,true);
    NVSDK_NGX_VK_DLSSG_Eval_Params e{};e.pBackbuffer=&back;e.pDepth=&z;e.pMVecs=&mv;e.pOutputInterpFrame=&out;
    NVSDK_NGX_DLSSG_Opt_Eval_Params o{};
    o.multiFrameCount=factor-1;o.multiFrameIndex=index;
    // Matrices without jitter; clip to previous clip through the world (row vectors: clip * inverse(VP) * VP').
    const auto proj=projection(camera),view_clip=multiply(camera.view,proj);
    const auto& before=i.has_previous?i.previous:camera;
    const auto prev_clip=multiply(before.view,projection(before));
    const auto to_prev=multiply(inverse(view_clip),prev_clip);
    copy(o.cameraViewToClip,proj);copy(o.clipToCameraView,inverse(proj));
    Matrix identity{};identity[0]=identity[5]=identity[10]=identity[15]=1.f;copy(o.clipToLensClip,identity);
    copy(o.clipToPrevClip,to_prev);copy(o.prevClipToClip,inverse(to_prev));
    o.jitterOffset[0]=frame.jitter.x;o.jitterOffset[1]=frame.jitter.y;
    // Motion in render pixels, current to previous: normalised by the render size.
    o.mvecScale[0]=1.f/float(std::max(1u,i.render.width));o.mvecScale[1]=1.f/float(std::max(1u,i.render.height));
    const auto& v=camera.view;
    for(int k=0;k<3;++k){o.cameraRight[k]=v[k*4];o.cameraUp[k]=v[k*4+1];o.cameraFwd[k]=v[k*4+2];
        o.cameraPos[k]=-(v[12]*v[k*4]+v[13]*v[k*4+1]+v[14]*v[k*4+2]);}
    o.cameraNear=camera.near_z;o.cameraFar=camera.far_z;o.cameraFOV=camera.vertical_fov;o.cameraAspectRatio=camera.aspect;
    o.colorBuffersHDR=false;o.depthInverted=false;o.cameraMotionIncluded=true;o.reset=frame.reset||!i.has_previous;
    o.notRenderingGameFrames=false;o.orthoProjection=false;o.motionVectorsDilated=false;o.menuDetectionEnabled=false;
    o.mvecsSubrectSize={i.render.width,i.render.height};o.depthSubrectSize={i.render.width,i.render.height};
    o.backbufferSubrectSize={i.output.width,i.output.height};o.outputInterpSubrectSize={i.output.width,i.output.height};
    const auto r=NGX_VK_EVALUATE_DLSSG(command,i.handle,i.parameters,&e,&o);
    if(NVSDK_NGX_FAILED(r)){error="DLSS Frame Generation evaluate failed (0x"+std::to_string(unsigned(r))+")";return false;}
    return true;
}
void DlssFrameGenerationVulkan::next_frame(const DlssGenerationCamera& camera){impl_->previous=camera;impl_->has_previous=true;}
}
#endif // OR2_DLSS_VULKAN: built with the DLSS SDK only.
