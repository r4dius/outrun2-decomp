#pragma once
#include "platform/pc_native_material.hpp"
#include <cstdio>

namespace outrun::platform {
struct PcNativeCoursePublication {
    native_course_api::Transport* transport{};
    native_course_api::Registration registration;
    std::shared_ptr<const PcNativeCourseBank> source;
    ~PcNativeCoursePublication(){
        if(!transport)return;
        try{transport->retire(registration.owner);}
        catch(...){std::fprintf(stderr,"[native course] publication retirement failed\n");}
    }
};
enum class PcNativeCourseRefusal : unsigned {
    Scene, Materials, Buffers, Pass, GoalTrace, Census, Worker, Fsr, Surface, Ordered, OrderedValidation, StaticMaterials, Recipes, LazyConstants, Layers, Perf, Runtime, Cpu, Occlusion, Diagnostics, SkyGlow, PmtSkip, Mirror, Capabilities, Depth, Stencil, Fill, PixelMode, FixedMode, Dirty, Bound0, Bound1, Bound2, Bound3, Stage3Colour, Stage3Alpha, CubeSampler, CubeFog, SamplerDirty, Selection, Transport, Target, PublishNull, Admission, ActiveScratch, Capacity, Allocation, Count
};
inline constexpr std::array<const char*,unsigned(PcNativeCourseRefusal::Count)> PcNativeCourseRefusalNames{
    "scene", "materials", "buffers", "pass", "goal_trace", "census", "worker", "fsr", "surface", "ordered", "ordered_validate", "static_materials", "recipes", "lazy_constants", "layers", "perf", "runtime", "cpu_profile", "occlusion", "diagnostics", "sky_glow", "pmt_skip", "mirror", "capabilities", "depth", "stencil", "fill", "pixel_mode", "fixed_mode", "pixel_dirty", "bound0", "bound1", "bound2", "bound3", "stage3_colour", "stage3_alpha", "cube_sampler", "cube_fog", "sampler_dirty", "selection", "transport", "target", "publish_null", "admission", "active_scratch", "capacity", "allocation"
};
struct PcNativeCourseExecutionStats {
    std::array<std::uint64_t,unsigned(PcNativeCourseRefusal::Count)> rejected{};
    std::uint64_t publications{},publication_failures{},batches{},instances{},draws{},fallbacks{},refusals{};
    std::uint64_t captured_calls{},captured_registers{},handoff_calls{};
};
inline PcNativeCourseExecutionStats& pc_native_course_execution_stats(){static PcNativeCourseExecutionStats s;return s;}
inline void pc_native_course_execution_report(std::FILE* out,bool enabled){
    const auto& s=pc_native_course_execution_stats();
    std::fprintf(out,"[native course] enabled=%u publications=%llu publication_failures=%llu batches=%llu instances=%llu draws=%llu fallbacks=%llu refusals=%llu captured_calls=%llu captured_registers=%llu handoff_calls=%llu\n",
        unsigned(enabled),(unsigned long long)s.publications,(unsigned long long)s.publication_failures,(unsigned long long)s.batches,
        (unsigned long long)s.instances,(unsigned long long)s.draws,(unsigned long long)s.fallbacks,(unsigned long long)s.refusals,
        (unsigned long long)s.captured_calls,(unsigned long long)s.captured_registers,(unsigned long long)s.handoff_calls);
    // Bounded lines keep the network/SD report readable without truncating a
    // long attribution line. Counts name the first blocking condition.
    if(enabled&&s.refusals)for(unsigned first=0;first<s.rejected.size();first+=8u){
        std::fprintf(out,"[native course refusals]");
        for(unsigned k=first;k<std::min(first+8u,unsigned(s.rejected.size()));++k)
            std::fprintf(out," %s=%llu",PcNativeCourseRefusalNames[k],(unsigned long long)s.rejected[k]);
        std::fputc('\n',out);
    }
}
}
