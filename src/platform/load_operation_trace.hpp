#pragma once
#include "platform/performance_trials.hpp"
#include "system/perf.hpp"
namespace outrun::platform {
struct LoadTraceContext {
    unsigned frame{~0u},mode{~0u},resource{},texture{~0u};
};
inline thread_local LoadTraceContext g_load_trace_context;
inline LoadTraceContext load_trace_context(){return g_load_trace_context;}
class LoadTraceScope {
    LoadTraceContext saved_{};bool active_{};
public:
    explicit LoadTraceScope(LoadTraceContext context):active_(g_loading_trace.load(std::memory_order_relaxed)){
        if(active_){saved_=g_load_trace_context;g_load_trace_context=context;}
    }
    ~LoadTraceScope(){if(active_)g_load_trace_context=saved_;}
    LoadTraceScope(const LoadTraceScope&)=delete;
    LoadTraceScope& operator=(const LoadTraceScope&)=delete;
};
// Opt-in timing. Frame/mode identify the requesting context, including when
// copied to a decode/upload job; unknown contexts retain unsigned -1.
class LoadOperationTrace {
    const char* label_;const char* path_;
    std::uint64_t start_{};
    unsigned resource_,phase_,object_,group_,material_,texture_,frame_{~0u},mode_{~0u};
public:
    LoadOperationTrace(const char* label,unsigned resource=0,unsigned phase=0,unsigned object=0,
                       unsigned group=0,unsigned material=0,unsigned texture=~0u,const char* path=nullptr)
        :label_(label),path_(path),resource_(resource),phase_(phase),object_(object),group_(group),material_(material),texture_(texture){
        if(g_loading_trace.load(std::memory_order_relaxed)){
            const auto context=load_trace_context();frame_=context.frame;mode_=context.mode;
            if(!resource_)resource_=context.resource;if(texture_==~0u)texture_=context.texture;start_=pc_perf_now();
        }
    }
    ~LoadOperationTrace(){
        if(!start_)return;
        const double ms=double(pc_perf_now()-start_)*1000./double(pc_perf_freq());
        if(ms>=1.)std::printf("[load operation] %s resource=%x phase=%u object=%u group=%u material=%u texture=%u elapsed=%.3f ms frame=%u mode=%x%s%s\n",
            label_,resource_,phase_,object_,group_,material_,texture_,ms,frame_,mode_,path_?" path=":"",path_?path_:"");
    }
};
}
