#pragma once
// Shared port diagnostics; no changes to the game's text widgets or sprite queue.
#include "platform/pc_scene_services_fwd.hpp"
#include "enhancements/config.hpp"
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
namespace outrun::platform { struct FrontendFont; }
namespace outrun::render::typed { struct SpriteSubmission; }
namespace outrun::enhancements {
inline constexpr unsigned PerformanceMaxCores=8;
struct PerformanceSample {
    float frame_ms{},cpu_ms{},gpu_ms{},wait_ms{};
    std::array<float,PerformanceMaxCores> core_percent{};
    unsigned core_mask{},core_count{};
};
struct PerformanceGraphColumn {
    float cpu_ms{},gpu_ms{}; unsigned samples{};
    std::array<float,PerformanceMaxCores> core_percent{};
    unsigned core_mask{};
};
struct PerformanceSummary {
    float fps{},frame_ms{},cpu_ms{},gpu_ms{},wait_ms{},cpu_peak{},gpu_peak{},budget_ms{};
    unsigned samples{},overruns{}; float duration_ms{};
    std::array<float,PerformanceMaxCores> core_percent{};
    unsigned core_mask{},core_count{};
};
class PerformanceHistory {
public:
    static constexpr unsigned Capacity=2400,GraphColumns=120;
    static constexpr float WindowMs=10000.f;
    void sample(PerformanceSample,unsigned render_rate);
    PerformanceSummary summary()const;
    PerformanceSample at(unsigned chronological_index)const;
    std::array<PerformanceGraphColumn,GraphColumns> graph_columns()const;
    float budget_ms()const{return 1000.f/float(rate_);}
    float duration_ms()const{return duration_;}
    unsigned size()const{return count_;}
private:
    std::array<PerformanceSample,Capacity> samples_{};
    unsigned next_{},count_{},rate_{60};
    float duration_{};
    // Completed time buckets never change. Only their position advances.
    std::array<PerformanceGraphColumn,GraphColumns> graph_{};
    PerformanceGraphColumn graph_pending_{};
    double graph_time_{};
    std::uint64_t graph_bucket_{};
    unsigned graph_next_{},graph_count_{};
};
PerformanceHistory& performance_history();
// Called once per real rendered frame using the port's existing measurements.
// Where the platform has a thread CPU clock (performance_thread_cpu_ms) the
// frame's CPU time is the calling thread's own; returns the CPU time used.
double performance_overlay_sample(double frame_ms,double cpu_ms,double gpu_ms,double wait_ms,unsigned render_rate);
// The calling thread's CPU time since its previous call, in milliseconds, or
// a negative value without a thread clock (Windows / Xbox: QueryThreadCycleTime).
// Time blocked in a driver (vertical sync, a GPU-bound frame) is not CPU time,
// where the frame minus the measured waits counts it.
double performance_thread_cpu_ms();
// Actual busy time of the current CPU core (including other scheduled work).
// Switch's native path samples each allowed game core from a low-priority
// worker while the panel or audit is active. Other paths can poll their own core.
void performance_core_poll();
void performance_core_sampling(bool enabled);
void performance_core_sampling_shutdown();
struct PerformanceVertex {float x,y,z,rhw;std::uint32_t colour;float u,v;};
struct PerformanceOverlayGeometry {
    std::vector<PerformanceVertex> solid,text;
    std::shared_ptr<const render::typed::SpriteSubmission> native_batch;
    std::uint64_t native_atlas_revision{};
    std::uint32_t native_atlas_source{};
    std::string key;
    float height{},width{},graph_y{},scale_x{},scale_y{},origin_x{};
    const platform::FrontendFont* font{};
    unsigned texture_width{},texture_height{},text_frames{};
    bool graph{};
    unsigned graph_frames{},core_count{};
};
// Existing font atlas, borrowed for this draw. Two batches regardless of glyph count.
void draw_performance_overlay(platform::PcSceneServices&,const platform::FrontendFont&,
    std::uint32_t font_texture,std::string_view,float screen_scale_x,float screen_scale_y,
    PerformanceOverlayGeometry&);
// A text panel of coloured rows at (left, top), width wide (640x480 units), glyphs at scale; a byte
// 0x01 in a row toggles the highlight colour: online_extras.
void draw_text_panel(platform::PcSceneServices&,const platform::FrontendFont&,std::uint32_t font_texture,
    const std::vector<std::pair<std::string,std::uint32_t>>& rows,float left,float top,float width,float scale,std::uint32_t highlight,
    float screen_scale_x,float screen_scale_y,PerformanceOverlayGeometry&,bool compact=false);
#if !OR2_ENHANCEMENTS
// The original game: no performance overlay.
inline void PerformanceHistory::sample(PerformanceSample,unsigned){}
inline PerformanceSummary PerformanceHistory::summary()const{return {};}
inline PerformanceSample PerformanceHistory::at(unsigned)const{return {};}
inline std::array<PerformanceGraphColumn,PerformanceHistory::GraphColumns> PerformanceHistory::graph_columns()const{return {};}
inline PerformanceHistory& performance_history(){static PerformanceHistory h;return h;}
inline double performance_overlay_sample(double,double cpu_ms,double,double,unsigned){return cpu_ms;}
inline double performance_thread_cpu_ms(){return -1.0;}
inline void performance_core_poll(){}
inline void performance_core_sampling(bool){}
inline void performance_core_sampling_shutdown(){}
inline void draw_performance_overlay(platform::PcSceneServices&,const platform::FrontendFont&,std::uint32_t,std::string_view,float,float,
    PerformanceOverlayGeometry&){}
inline void draw_text_panel(platform::PcSceneServices&,const platform::FrontendFont&,std::uint32_t,const std::vector<std::pair<std::string,std::uint32_t>>&,
    float,float,float,float,std::uint32_t,float,float,PerformanceOverlayGeometry&,bool){}
#endif
}
