#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
namespace outrun::platform {
// Optional cold-IO diagnostics. Set before starting the reader; never changed
// while it runs. No per-frame logging or clock reads when unset.
using VitaAssetTrace = void (*)(const char* event, const char* path, std::size_t bytes);
inline VitaAssetTrace vita_asset_trace{};
inline void vita_asset_note(const char* event, const char* path, std::size_t bytes=0){
    if(vita_asset_trace)vita_asset_trace(event,path,bytes);
}
// Coarse resource preparation spans, never per-draw/per-node diagnostics.
struct VitaAssetSpan {
    const char* leave;
    const char* path;
    char detail[40]{};
    bool active;
    VitaAssetSpan(const char* enter,const char* exit,const char* name):leave(exit),path(name),active(vita_asset_trace!=nullptr){
        if(active)vita_asset_note(enter,path);
    }
    VitaAssetSpan(const char* enter,const char* exit,std::uint32_t resource):leave(exit),path(detail),active(vita_asset_trace!=nullptr){
        if(active){std::snprintf(detail,sizeof detail,"bank=%u",unsigned(resource));vita_asset_note(enter,path);}
    }
    ~VitaAssetSpan(){if(active)vita_asset_note(leave,path);}
    VitaAssetSpan(const VitaAssetSpan&)=delete;
    VitaAssetSpan& operator=(const VitaAssetSpan&)=delete;
};
}
