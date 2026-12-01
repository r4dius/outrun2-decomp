// NVIDIA DLSS super resolution on the Direct3D 12 device (NGX, the DLSS SDK
// fetched by tools/fetch_dlss_sdk.py, NVIDIA RTX SDKs licence): the temporal
// targets reconstructed by nvngx_dlss.dll, which ships next to the program.
// Offered only where NGX reports super sampling (NVIDIA RTX GPUs).
#ifdef OR2_D3D12_DLSS
#include "d3d12_dlss.hpp"
#include <nvsdk_ngx.h>
#include <nvsdk_ngx_helpers.h>
#include <cstdio>
#include <cstdlib>
#include <string>
namespace outrun::render::d3d12 {
namespace {
// The project's NGX identity (NVSDK_NGX_ENGINE_TYPE_CUSTOM with a project GUID).
constexpr const char* ProjectId="5a0d2a3e-1c7b-4f63-9d5e-0b2a6c4f8e11";
struct Ngx {bool initialised{},available{};NVSDK_NGX_Parameter* capabilities{};};
std::wstring program_folder(){
    wchar_t path[MAX_PATH]{};const DWORD n=GetModuleFileNameW(nullptr,path,MAX_PATH);
    std::wstring s(path,n);const auto slash=s.find_last_of(L"\\/");return slash==std::wstring::npos?L".":s.substr(0,slash);
}
Ngx& ngx(){
    static Ngx n=[]{
        Ngx n;auto* device=Graphics::get().device();
        if(std::getenv("OR2_NO_DLSS"))return n;   // development: NGX left uninitialised (A/B checks)
        static const std::wstring folder=program_folder();
        static const wchar_t* paths[]{folder.c_str()};
        NVSDK_NGX_FeatureCommonInfo info{};info.PathListInfo.Path=paths;info.PathListInfo.Length=1;
        auto r=NVSDK_NGX_D3D12_Init_with_ProjectID(ProjectId,NVSDK_NGX_ENGINE_TYPE_CUSTOM,"1.0",folder.c_str(),device,&info);
        if(NVSDK_NGX_FAILED(r)){std::fprintf(stdout,"[dlss] Direct3D 12: NGX unavailable (0x%08x)\n",unsigned(r));return n;}
        n.initialised=true;
        r=NVSDK_NGX_D3D12_GetCapabilityParameters(&n.capabilities);
        int available=0,driver=0;
        if(NVSDK_NGX_SUCCEED(r)&&n.capabilities){
            n.capabilities->Get(NVSDK_NGX_Parameter_SuperSampling_Available,&available);
            n.capabilities->Get(NVSDK_NGX_Parameter_SuperSampling_NeedsUpdatedDriver,&driver);}
        n.available=available!=0;
        std::fprintf(stdout,"[dlss] Direct3D 12: super sampling %s%s\n",n.available?"available":"unavailable",driver?" (driver update needed)":"");
        return n;
    }();
    return n;
}
NVSDK_NGX_PerfQuality_Value quality(enhancements::FsrQuality q){
    using enhancements::FsrQuality;
    switch(q){case FsrQuality::NativeAA:return NVSDK_NGX_PerfQuality_Value_DLAA;case FsrQuality::Quality:return NVSDK_NGX_PerfQuality_Value_MaxQuality;
    case FsrQuality::Balanced:return NVSDK_NGX_PerfQuality_Value_Balanced;case FsrQuality::Performance:return NVSDK_NGX_PerfQuality_Value_MaxPerf;
    default:return NVSDK_NGX_PerfQuality_Value_UltraPerformance;}
}
class DlssUpscaler final:public Upscaler {
public:
    explicit DlssUpscaler(enhancements::FsrQuality q):quality_(q){}
    ~DlssUpscaler()override{release();}
    bool configure(enhancements::Resolution render,enhancements::Resolution output,std::string& error)override{
        release();render_=render;output_=output;return create(error);
    }
    bool prepare(const enhancements::FsrSettings& settings,std::string& error)override{
        if(settings.quality==quality_&&handle_)return true;
        quality_=settings.quality;release();return create(error);
    }
    bool dispatch(const enhancements::FsrPreparedFrame& frame,const enhancements::FsrSettings& settings,const UpscalerInputs& in,std::string& error)override{
        auto& g=Graphics::get();const auto& f=frame.info;
        if(settings.quality!=quality_){quality_=settings.quality;release();if(!create(error))return false;}
        for(auto* image:{in.colour,in.depth,in.motion})g.transition(*image,~0u,D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
        g.transition(*in.output,~0u,D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        NVSDK_NGX_D3D12_DLSS_Eval_Params e{};
        e.Feature.pInColor=in.colour->resource.Get();e.Feature.pInOutput=in.output->resource.Get();
        e.pInDepth=in.depth->resource.Get();e.pInMotionVectors=in.motion->resource.Get();
        // Motion in render pixels (current to previous) and the projection jitter in render pixels.
        e.InJitterOffsetX=frame.jitter.x;e.InJitterOffsetY=frame.jitter.y;e.InMVScaleX=e.InMVScaleY=1.f;
        e.InRenderSubrectDimensions={f.render.width,f.render.height};e.InReset=frame.reset?1:0;
        e.InPreExposure=f.pre_exposure;e.InExposureScale=1.f;e.InFrameTimeDeltaInMsec=f.delta_ms;
        const auto r=NGX_D3D12_EVALUATE_DLSS_EXT(g.list(),handle_,parameters_,&e);
        if(NVSDK_NGX_FAILED(r)){error="DLSS evaluate failed (0x"+std::to_string(unsigned(r))+")";return false;}
        return true;
    }
private:
    bool create(std::string& error){
        auto& g=Graphics::get();
        if(NVSDK_NGX_FAILED(NVSDK_NGX_D3D12_GetCapabilityParameters(&parameters_))){error="DLSS parameters unavailable";return false;}
        NVSDK_NGX_DLSS_Create_Params c{};
        c.Feature.InWidth=render_.width;c.Feature.InHeight=render_.height;c.Feature.InTargetWidth=output_.width;c.Feature.InTargetHeight=output_.height;
        c.Feature.InPerfQualityValue=quality(quality_);
        c.InFeatureCreateFlags=NVSDK_NGX_DLSS_Feature_Flags_MVLowRes|NVSDK_NGX_DLSS_Feature_Flags_AutoExposure;
        const auto r=NGX_D3D12_CREATE_DLSS_EXT(g.list(),1,1,&handle_,parameters_,&c);
        g.restore_state();
        if(NVSDK_NGX_FAILED(r)){handle_=nullptr;error="DLSS feature creation failed (0x"+std::to_string(unsigned(r))+")";return false;}
        return true;
    }
    void release(){
        if(handle_||parameters_)Graphics::get().flush_wait();   // the GPU may still use the feature
        if(handle_){NVSDK_NGX_D3D12_ReleaseFeature(handle_);handle_=nullptr;}
        if(parameters_){NVSDK_NGX_D3D12_DestroyParameters(parameters_);parameters_=nullptr;}
    }
    enhancements::FsrQuality quality_;enhancements::Resolution render_{},output_{};
    NVSDK_NGX_Handle* handle_{};NVSDK_NGX_Parameter* parameters_{};
};
}
bool dlss_available(){return ngx().available;}
std::unique_ptr<Upscaler> make_dlss_upscaler(enhancements::FsrQuality quality,std::string& error){
    if(!dlss_available()){error="DLSS is unavailable on this adapter";return nullptr;}
    return std::make_unique<DlssUpscaler>(quality);
}
}
#endif
