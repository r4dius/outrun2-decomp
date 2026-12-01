#pragma once
// Port: account for actual pipeline creation, including jobs claimed at their first draw.
// A queued catalogue entry alone does not prove that compilation finished before racing.
#include "system/dev_hooks.hpp"
#include "system/race_load_guard.hpp"

namespace outrun::render {
struct PipelineWorkTrace {
    const char* api;
    const char* owner;
    unsigned mode,frame;
    bool race,trace;
    std::chrono::steady_clock::time_point begin;
    PipelineWorkTrace(const char* a,const char* o):api(a),owner(o),
        mode(platform::race_load_guard().mode.load(std::memory_order_relaxed)),
        frame(platform::race_load_guard().frame.load(std::memory_order_relaxed)),
        race(platform::race_load_guard_race()),trace(OR2_ENV_ON("OR2_PSO_AHEAD_TRACE")),
        begin(trace?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{}){}
    void finish(bool loaded=false)const{
        const auto& guard=platform::race_load_guard();
        const auto end_mode=guard.mode.load(std::memory_order_relaxed),end_frame=guard.frame.load(std::memory_order_relaxed);
        if(!loaded&&(race||platform::race_load_guard_race()))
            std::fprintf(stdout,"[shaders] %s pipeline creation during play (%s, mode %u frame %u -> mode %u frame %u)\n",
                api,owner,mode,frame,end_mode,end_frame);
        if(trace)std::fprintf(stdout,"[pso-work] %s %s mode %u frame %u -> mode %u frame %u %s %.3f ms\n",
            api,owner,mode,frame,end_mode,end_frame,loaded?"loaded":"created",
            std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count());
    }
};
}
