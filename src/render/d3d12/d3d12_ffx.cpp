// AMD FSR on the Direct3D 12 device through AMD's signed FidelityFX API
// (amd_fidelityfx_loader_dx12.dll + amd_fidelityfx_upscaler_dx12.dll next to
// the program, MIT): FSR 3.1 on every adapter, FSR 4 where the driver
// provides it (Radeon RX 9000). Loaded at run time; without the DLLs the
// versions are not offered. Built with OR2_D3D12_FFX (tools/fetch_fsr_sources.py --version dx12).
#ifdef OR2_D3D12_FFX
#include "d3d12_ffx.hpp"
#include <ffx_api.h>
#ifndef PLATFORM_WINDOWS
#define PLATFORM_WINDOWS 1   // ffx_api_loader.h: GetProcAddress loading
#endif
#include <ffx_api_loader.h>
#include <dx12/ffx_api_dx12.h>
#include <ffx_upscale.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
namespace outrun::render::d3d12 {
namespace {
struct Library {
    HMODULE module{};ffxFunctions f{};
    // The versions the adapter offers: the newest FSR 3.x and FSR 4.x.
    std::uint64_t fsr31{},fsr4{};std::string fsr31_name,fsr4_name;
    bool loaded{};
};
// The program's folder (the DLLs ship next to it), not the current directory.
std::wstring beside_program(const wchar_t* name){
    wchar_t path[MAX_PATH]{};const DWORD n=GetModuleFileNameW(nullptr,path,MAX_PATH);
    std::wstring s(path,n);const auto slash=s.find_last_of(L"\\/");
    return (slash==std::wstring::npos?std::wstring():s.substr(0,slash+1))+name;
}
Library& library(){
    static Library l=[]{
        Library l;
        l.module=LoadLibraryExW(beside_program(L"amd_fidelityfx_loader_dx12.dll").c_str(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH);
        if(!l.module){std::fprintf(stdout,"[fsr] Direct3D 12: amd_fidelityfx_loader_dx12.dll not found next to the program\n");return l;}
        ffxLoadFunctions(&l.f,l.module);
        if(!l.f.CreateContext||!l.f.Query||!l.f.Dispatch||!l.f.DestroyContext)return l;
        auto* device=Graphics::get().device();
        ffxQueryDescGetVersions q{};q.header.type=FFX_API_QUERY_DESC_TYPE_GET_VERSIONS;q.createDescType=FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;q.device=device;
        std::uint64_t count=0;q.outputCount=&count;
        if(l.f.Query(nullptr,&q.header)!=FFX_API_RETURN_OK||!count)return l;
        std::vector<std::uint64_t> ids(count);std::vector<const char*> names(count);
        q.versionIds=ids.data();q.versionNames=names.data();
        if(l.f.Query(nullptr,&q.header)!=FFX_API_RETURN_OK)return l;
        for(std::uint64_t i=0;i<count;++i){
            const std::string name=names[i]?names[i]:"";
            std::fprintf(stdout,"[fsr] Direct3D 12 provider: %s\n",name.c_str());
            // Names are "<major>.<minor>.<patch>"; the list is newest first.
            if(name.rfind("4.",0)==0&&!l.fsr4){l.fsr4=ids[i];l.fsr4_name=name;}
            if(name.rfind("3.",0)==0&&!l.fsr31){l.fsr31=ids[i];l.fsr31_name=name;}
        }
        l.loaded=true;return l;
    }();
    return l;
}
class FfxUpscaler final:public Upscaler {
public:
    explicit FfxUpscaler(std::uint64_t version):version_(version){}
    ~FfxUpscaler()override{if(context_)library().f.DestroyContext(&context_,nullptr);}
    bool configure(enhancements::Resolution render,enhancements::Resolution output,std::string& error)override{
        auto& l=library();
        if(context_){l.f.DestroyContext(&context_,nullptr);context_=nullptr;}
        ffxCreateContextDescUpscale d{};d.header.type=FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
        d.flags=FFX_UPSCALE_ENABLE_AUTO_EXPOSURE;d.maxRenderSize={render.width,render.height};d.maxUpscaleSize={output.width,output.height};
        ffxCreateBackendDX12Desc backend{};backend.header.type=FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_DX12;backend.device=Graphics::get().device();
        ffxOverrideVersion override{};override.header.type=FFX_API_DESC_TYPE_OVERRIDE_VERSION;override.versionId=version_;
        d.header.pNext=&backend.header;backend.header.pNext=&override.header;
        const auto r=l.f.CreateContext(&context_,&d.header,nullptr);
        if(r!=FFX_API_RETURN_OK){context_=nullptr;error="FidelityFX upscaler context: error "+std::to_string(r);return false;}
        return true;
    }
    bool dispatch(const enhancements::FsrPreparedFrame& frame,const enhancements::FsrSettings& settings,const UpscalerInputs& in,std::string& error)override{
        auto& g=Graphics::get();const auto& f=frame.info;
        for(auto* image:{in.colour,in.depth,in.motion,in.reactive})g.transition(*image,~0u,D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
        g.transition(*in.output,~0u,D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        ffxDispatchDescUpscale d{};d.header.type=FFX_API_DISPATCH_DESC_TYPE_UPSCALE;d.commandList=g.list();
        d.color=ffxApiGetResourceDX12(in.colour->resource.Get());d.depth=ffxApiGetResourceDX12(in.depth->resource.Get());
        d.motionVectors=ffxApiGetResourceDX12(in.motion->resource.Get());d.reactive=ffxApiGetResourceDX12(in.reactive->resource.Get());
        d.output=ffxApiGetResourceDX12(in.output->resource.Get(),FFX_API_RESOURCE_STATE_UNORDERED_ACCESS);
        // Motion in render pixels (current to previous); the jitter in render pixels.
        d.jitterOffset={frame.jitter.x,frame.jitter.y};d.motionVectorScale={1.f,1.f};
        d.renderSize={f.render.width,f.render.height};d.upscaleSize={f.output.width,f.output.height};
        d.enableSharpening=settings.sharpening;d.sharpness=settings.sharpness;d.frameTimeDelta=f.delta_ms;
        d.preExposure=f.pre_exposure;d.reset=frame.reset;d.cameraNear=f.camera_near;d.cameraFar=f.camera_far;
        d.cameraFovAngleVertical=f.vertical_fov;d.viewSpaceToMetersFactor=f.world_to_meters;
        const auto r=library().f.Dispatch(&context_,&d.header);
        if(r!=FFX_API_RETURN_OK){error="FidelityFX upscaler dispatch: error "+std::to_string(r);return false;}
        return true;
    }
private:
    std::uint64_t version_{};ffxContext context_{};
};
}
bool ffx_available(enhancements::FsrVersion version){
    const auto& l=library();
    return l.loaded&&(version==enhancements::FsrVersion::Fsr31?l.fsr31!=0:version==enhancements::FsrVersion::Fsr4Int8&&l.fsr4!=0);
}
std::unique_ptr<Upscaler> make_ffx_upscaler(enhancements::FsrVersion version,std::string& error){
    if(!ffx_available(version)){error="FidelityFX upscaler version unavailable";return nullptr;}
    const auto& l=library();
    std::fprintf(stdout,"[fsr] Direct3D 12: FidelityFX upscaler %s\n",(version==enhancements::FsrVersion::Fsr4Int8?l.fsr4_name:l.fsr31_name).c_str());
    return std::make_unique<FfxUpscaler>(version==enhancements::FsrVersion::Fsr4Int8?l.fsr4:l.fsr31);
}
}
#endif
