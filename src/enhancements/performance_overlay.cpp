#include "enhancements/performance_overlay.hpp"
#include "enhancements/fsr_motion.hpp"
#include "enhancements/hud_widescreen.hpp"
#include "platform/frontend_text.hpp"
#include "platform/pc_scene_services.hpp"
#include "platform/pc_render_viewport.hpp"
#include "platform/pc_typed_2d.hpp"
#include "render/typed_policy.hpp"
#include "system/dev_hooks.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <sstream>
#if defined(__SWITCH__) && !defined(OUTRUN_SWITCH_STUB)
#include <switch.h>
#endif
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <intrin.h>
#endif
namespace outrun::enhancements {
namespace {
std::atomic<bool> core_sampling{false};
#if defined(__SWITCH__) && !defined(OUTRUN_SWITCH_STUB)
struct CoreCounter {std::atomic<float> busy{-1.f};std::atomic<std::uint64_t> tick{0};};
std::array<CoreCounter,3> core_counters;
struct CoreBaseline {std::uint64_t time{},idle{};};

void sample_core(unsigned core,std::uint64_t now,CoreBaseline& baseline){
    u64 idle=0;
    if(R_FAILED(svcGetInfo(&idle,InfoType_IdleTickCount,INVALID_HANDLE,TickCountInfo_Total))||
       svcGetCurrentProcessorNumber()!=core)return;
    if(baseline.time&&now>baseline.time&&idle>=baseline.idle){
        const float busy=std::clamp(100.f*(1.f-float(idle-baseline.idle)/float(now-baseline.time)),0.f,100.f);
        core_counters[core].busy.store(busy,std::memory_order_relaxed);
        core_counters[core].tick.store(now,std::memory_order_release);
    }
    baseline={now,idle};
}

// Idle ticks describe only the caller's core. Only this low-priority sampler
// changes affinity, leaving game, render and audio scheduling to the port.
Thread core_sampler{};
UEvent core_sampler_wake{};
std::atomic<bool> core_sampler_running{false},core_sampler_stop{false};
unsigned core_sampler_mask{};

void core_sampler_loop(void*){
    std::array<CoreBaseline,core_counters.size()> baselines{};
#if OR2_GAMEPLAY_DIAGNOSTICS
    unsigned reported_affinity_failures=0;
#endif
    while(!core_sampler_stop.load(std::memory_order_acquire)){
        if(!core_sampling.load(std::memory_order_acquire)){
            baselines={};
            waitSingle(waiterForUEvent(&core_sampler_wake),UINT64_MAX);
            continue;
        }
        for(unsigned core=0;core<baselines.size();++core){
            const unsigned mask=1u<<core;
            if(!(core_sampler_mask&mask))continue;
            const Result result=svcSetThreadCoreMask(threadGetCurHandle(),core,mask);
            const unsigned actual=svcGetCurrentProcessorNumber();
            if(R_SUCCEEDED(result)&&actual==core){
                sample_core(core,armGetSystemTick(),baselines[core]);
                continue;
            }
#if OR2_GAMEPLAY_DIAGNOSTICS
            if(!(reported_affinity_failures&mask)){
                reported_affinity_failures|=mask;
                std::fprintf(stderr,"[performance cores] sampler requested core=%u actual=%u result=0x%x\n",
                    core,actual,result);
            }
#endif
        }
        waitSingle(waiterForUEvent(&core_sampler_wake),250'000'000ull);
    }
}

void start_core_sampler(){
    u64 allowed=0;
    const Result allowed_result=svcGetInfo(&allowed,InfoType_CoreMask,CUR_PROCESS_HANDLE,0);
    if(R_FAILED(allowed_result)){
        std::fprintf(stderr,"[performance cores] sampler core mask unavailable: 0x%x\n",allowed_result);
        return;
    }
    core_sampler_mask=unsigned(allowed)&((1u<<core_counters.size())-1u);
    if(!core_sampler_mask)return;
    const int first=__builtin_ctz(core_sampler_mask);
    ueventCreate(&core_sampler_wake,true);
    core_sampler_stop.store(false,std::memory_order_relaxed);
    // Horizon reserves 0x3f for preemptible threads on core 3. Use the
    // preemptible priority for the three game cores.
    const Result create_result=threadCreate(&core_sampler,core_sampler_loop,nullptr,nullptr,0x4000,0x3b,first);
    if(R_FAILED(create_result)){
        std::fprintf(stderr,"[performance cores] sampler thread creation failed: 0x%x\n",create_result);
        return;
    }
    const Result start_result=threadStart(&core_sampler);
    if(R_FAILED(start_result)){
        threadClose(&core_sampler);
        std::fprintf(stderr,"[performance cores] sampler thread start failed: 0x%x\n",start_result);
        return;
    }
#if OR2_GAMEPLAY_DIAGNOSTICS
    std::printf("[performance cores] sampler active on mask=%u\n",core_sampler_mask);
#endif
    core_sampler_running.store(true,std::memory_order_release);
}
#endif
}
void performance_core_sampling(bool on){
#if defined(__SWITCH__) && !defined(OUTRUN_SWITCH_STUB)
    if constexpr(render::typed::native_renderer_required){
        if(core_sampling.load(std::memory_order_relaxed)==on)return;
        core_sampling.store(on,std::memory_order_release);
        if(on&&!core_sampler_running.load(std::memory_order_acquire))start_core_sampler();
        else if(core_sampler_running.load(std::memory_order_acquire))ueventSignal(&core_sampler_wake);
        return;
    }
#endif
    core_sampling.store(on,std::memory_order_relaxed);
}
void performance_core_sampling_shutdown(){
#if defined(__SWITCH__) && !defined(OUTRUN_SWITCH_STUB)
    core_sampling.store(false,std::memory_order_release);
    if(!core_sampler_running.exchange(false,std::memory_order_acq_rel))return;
    core_sampler_stop.store(true,std::memory_order_release);
    ueventSignal(&core_sampler_wake);
    threadWaitForExit(&core_sampler);
    threadClose(&core_sampler);
#endif
}
void performance_core_poll(){
#if defined(__SWITCH__) && !defined(OUTRUN_SWITCH_STUB)
    if(!core_sampling.load(std::memory_order_relaxed)||core_sampler_running.load(std::memory_order_acquire))return;
    thread_local std::uint64_t last_attempt=0;
    thread_local std::array<CoreBaseline,core_counters.size()> baselines{};
    const auto now=armGetSystemTick(),frequency=armGetSystemTickFreq();
    if(last_attempt&&now-last_attempt<frequency/10u)return;
    last_attempt=now;
    const int core=svcGetCurrentProcessorNumber();
    if(core<0||unsigned(core)>=core_counters.size())return;
    sample_core(unsigned(core),now,baselines[unsigned(core)]);
#endif
}

void PerformanceHistory::sample(PerformanceSample s,unsigned rate){
    if(!std::isfinite(s.frame_ms)||s.frame_ms<=0.f||!std::isfinite(s.cpu_ms)||!std::isfinite(s.gpu_ms)||!std::isfinite(s.wait_ms))return;
    rate=std::max(1u,rate);
    if(rate!=rate_){
        next_=count_=0;duration_=0.f;rate_=rate;
        graph_={};graph_pending_={};graph_time_=0;graph_bucket_=0;graph_next_=graph_count_=0;
    }
    s.core_count=std::min(s.core_count,PerformanceMaxCores);
    s.core_mask&=(1u<<s.core_count)-1u;
    for(unsigned i=0;i<s.core_count;++i){
        if(!std::isfinite(s.core_percent[i]))s.core_mask&=~(1u<<i);
        else s.core_percent[i]=std::clamp(s.core_percent[i],0.f,100.f);
    }
    s.cpu_ms=std::clamp(s.cpu_ms,0.f,s.frame_ms);s.gpu_ms=std::max(0.f,s.gpu_ms);s.wait_ms=std::clamp(s.wait_ms,0.f,s.frame_ms);
    constexpr double bucket_ms=double(WindowMs)/GraphColumns;
    graph_time_+=double(s.frame_ms);
    const auto bucket=std::uint64_t(graph_time_/bucket_ms);
    if(bucket>graph_bucket_){
        const auto elapsed=bucket-graph_bucket_;
        if(elapsed>GraphColumns){graph_={};graph_next_=graph_count_=0;graph_pending_={};}
        for(std::uint64_t i=0;i<std::min<std::uint64_t>(elapsed,GraphColumns);++i){
            graph_[graph_next_]=graph_pending_;graph_pending_={};
            graph_next_=(graph_next_+1u)%GraphColumns;graph_count_=std::min(GraphColumns,graph_count_+1u);
        }
        graph_bucket_=bucket;
    }
    auto& column=graph_pending_;
    column.cpu_ms=std::max(column.cpu_ms,s.cpu_ms);column.gpu_ms=std::max(column.gpu_ms,s.gpu_ms);++column.samples;
    for(unsigned core=0;core<s.core_count;++core)if(s.core_mask&(1u<<core)){
        column.core_percent[core]=std::max(column.core_percent[core],s.core_percent[core]);column.core_mask|=1u<<core;
    }
    if(count_==Capacity)duration_-=at(0).frame_ms;
    samples_[next_]=s;next_=(next_+1u)%Capacity;count_=std::min(count_+1u,Capacity);duration_+=s.frame_ms;
    // Keep a duration rather than a frame count, including during slow frames.
    while(count_>1u&&duration_>WindowMs){duration_-=at(0).frame_ms;--count_;}
}
PerformanceSample PerformanceHistory::at(unsigned i)const{
    return i<count_?samples_[(next_+Capacity-count_+i)%Capacity]:PerformanceSample{};
}
std::array<PerformanceGraphColumn,PerformanceHistory::GraphColumns> PerformanceHistory::graph_columns()const{
    std::array<PerformanceGraphColumn,GraphColumns> columns{};
    for(unsigned i=0;i<graph_count_;++i)
        columns[GraphColumns-graph_count_+i]=graph_[(graph_next_+GraphColumns-graph_count_+i)%GraphColumns];
    return columns;
}
PerformanceSummary PerformanceHistory::summary()const{
    PerformanceSummary r;r.samples=count_;r.budget_ms=budget_ms();r.duration_ms=duration_;
    // The text averages the last 20 frames; peaks and overrun count span the graph.
    for(unsigned i=0;i<count_;++i){const auto s=at(i);
        r.cpu_peak=std::max(r.cpu_peak,s.cpu_ms);r.gpu_peak=std::max(r.gpu_peak,s.gpu_ms);
        if(s.cpu_ms>r.budget_ms||s.gpu_ms>r.budget_ms)++r.overruns;
        if(i+20u>=count_){r.frame_ms+=s.frame_ms;r.cpu_ms+=s.cpu_ms;r.gpu_ms+=s.gpu_ms;r.wait_ms+=s.wait_ms;}}
    if(count_){const auto latest=at(count_-1u);r.core_count=latest.core_count;r.core_mask=latest.core_mask;r.core_percent=latest.core_percent;}
    if(count_){const float n=float(std::min(20u,count_));r.frame_ms/=n;r.cpu_ms/=n;r.gpu_ms/=n;r.wait_ms/=n;r.fps=1000.f/r.frame_ms;}
    return r;
}
PerformanceHistory& performance_history(){static PerformanceHistory h;return h;}
double performance_overlay_sample(double frame,double cpu,double gpu,double wait,unsigned rate){
    const double thread=performance_thread_cpu_ms();
    if(thread>=0&&frame>0){cpu=std::min(frame,thread);wait=frame-cpu;}
    PerformanceSample sample{float(frame),float(cpu),float(gpu),float(wait)};
#if defined(__SWITCH__) && !defined(OUTRUN_SWITCH_STUB)
    performance_core_poll();sample.core_count=3;
    const auto now=armGetSystemTick(),stale=armGetSystemTickFreq()/2u;
    for(unsigned i=0;i<sample.core_count;++i){const auto tick=core_counters[i].tick.load(std::memory_order_acquire);
        if(tick&&now>=tick&&now-tick<stale){sample.core_percent[i]=core_counters[i].busy.load(std::memory_order_relaxed);sample.core_mask|=1u<<i;}}
#endif
    performance_history().sample(sample,rate);
    return cpu;
}
double performance_thread_cpu_ms(){
#if defined(__SWITCH__) && !defined(OUTRUN_SWITCH_STUB)
    // Scheduled thread time excludes acquire/fence/vsync waits. Kernel ticks
    // use the system counter frequency, independently of the CPU clock profile.
    thread_local std::uint64_t last=0;
    u64 ticks=0;
    const auto type=hosversionAtLeast(13,0,0)?InfoType_ThreadTickCount:InfoType_ThreadTickCountDeprecated;
    if(R_FAILED(svcGetInfo(&ticks,type,CUR_THREAD_HANDLE,TickCountInfo_Total)))return -1;
    const auto previous=last;last=ticks;
    return previous&&ticks>=previous?double(ticks-previous)*1000.0/double(armGetSystemTickFreq()):-1;
#elif defined(_WIN32)&&(defined(_M_X64)||defined(_M_IX86)||defined(__x86_64__)||defined(__i386__))
    // Thread cycles count at the time-stamp counter's rate, calibrated against
    // the performance counter since the first call (no calibration stall).
    static LARGE_INTEGER qpc0{},frequency{};static std::uint64_t tsc0{},last{};static bool started{};
    ULONG64 cycles=0;if(!QueryThreadCycleTime(GetCurrentThread(),&cycles))return -1;
    LARGE_INTEGER now{};QueryPerformanceCounter(&now);const std::uint64_t tsc=__rdtsc();
    if(!started){started=true;QueryPerformanceFrequency(&frequency);qpc0=now;tsc0=tsc;last=cycles;return -1;}
    const double seconds=double(now.QuadPart-qpc0.QuadPart)/double(frequency.QuadPart);
    if(seconds<0.25){last=cycles;return -1;}   // the rate is not known yet
    const double per_ms=double(tsc-tsc0)/seconds/1000.0;
    const double ms=per_ms>0?double(cycles-last)/per_ms:-1;last=cycles;return ms;
#else
    return -1;
#endif
}
namespace {
constexpr std::uint32_t White=0xffeef3f9,Muted=0xff93a5ba,Cpu=0xffffc15c,Gpu=0xff51d6e8,Red=0xffff6779;
constexpr float Margin=2.f,Padding=1.f,Left=Margin,Top=Margin,Width=150.f,FontScale=6.5f/16.f,LineHeight=6.f,TrackHeight=20.f,GraphGap=1.f;
constexpr std::array<std::uint32_t,PerformanceMaxCores> CoreColours{Cpu,0xff91de8c,0xffc5a1ff,0xff72a8ff,0xffe6a4c2,0xffd9d36f,0xff7fe2c7,0xffc2cbd7};
struct Row {std::string text;std::uint32_t colour;};
void quad(std::vector<PerformanceVertex>& out,float x,float y,float w,float h,std::uint32_t c,float sx,float sy,float u=0,float v=0,float uw=0,float vh=0){
    const PerformanceVertex a{x*sx-.5f,y*sy-.5f,0,1,c,u,v},b{(x+w)*sx-.5f,y*sy-.5f,0,1,c,u+uw,v},
        d{x*sx-.5f,(y+h)*sy-.5f,0,1,c,u,v+vh},e{(x+w)*sx-.5f,(y+h)*sy-.5f,0,1,c,u+uw,v+vh};
    out.insert(out.end(),{a,b,d,d,b,e});
}
void line(std::vector<PerformanceVertex>& out,float x,float y,float xx,float yy,std::uint32_t c,float sx,float sy){
    const float dx=xx-x,dy=yy-y,len=std::sqrt(dx*dx+dy*dy);
    if(len<1e-5f)return;
    const float ox=-dy/len*.38f,oy=dx/len*.38f;
    const PerformanceVertex a{(x+ox)*sx-.5f,(y+oy)*sy-.5f,0,1,c,0,0},b{(xx+ox)*sx-.5f,(yy+oy)*sy-.5f,0,1,c,0,0},
        d{(x-ox)*sx-.5f,(y-oy)*sy-.5f,0,1,c,0,0},e{(xx-ox)*sx-.5f,(yy-oy)*sy-.5f,0,1,c,0,0};
    out.insert(out.end(),{a,b,d,d,b,e});
}
std::vector<Row> rows(std::string_view raw,bool graph){
    std::vector<Row> r;char t[128];
    if(!graph){std::istringstream in{std::string(raw)};std::string row;
        while(std::getline(in,row)&&r.size()<4u)if(!row.empty())r.push_back({row,White});return r;}
    const auto s=performance_history().summary();
    std::snprintf(t,sizeof t,"%.1f FPS   %.2f ms",s.fps,s.frame_ms);r.push_back({t,White});
    std::snprintf(t,sizeof t,"CPU %.2f ms  GPU %.2f ms",s.cpu_ms,s.gpu_ms);r.push_back({t,White});
    std::string clocks,video;std::istringstream in{std::string(raw)};std::string row;
    while(std::getline(in,row)){
        if(row.rfind("CLK ",0)==0)clocks=row.substr(4);
        else if(row.rfind("Dock ",0)==0||row.rfind("Handheld ",0)==0||row.rfind("Vulkan ",0)==0||row.rfind("Direct",0)==0||row.rfind("Metal ",0)==0)video=row;
    }
    r.push_back({clocks.empty()?"CPU / GPU frame time":("CLK "+clocks),Muted});
    if(video.empty()){std::snprintf(t,sizeof t,"Budget %.2f ms | 10 s",s.budget_ms);video=t;}
    r.push_back({video,Muted}); // Exactly four text rows; no debug lines can resize the panel.
    return r;
}
void glyphs(PerformanceOverlayGeometry& out,const platform::FrontendFont& font,const Row& row,float y,float x=Left+Padding){
    const bool authored=!font.layout_metrics.empty();
    const float cellw=float(font.atlas_cell_width?font.atlas_cell_width:font.width);
    const float cellh=float(font.atlas_cell_height?font.atlas_cell_height:font.height);
    for(const unsigned char ch:row.text){
        if(ch<font.first||ch>=128u)continue;
        const unsigned index=ch-font.first;
        float bearing=0,ink=float(font.width),advance=float(font.width)+font.spacing_x;
        if(index<font.metrics.size()&&font.metrics[index][1]>0){bearing=float(font.metrics[index][0]);ink=float(font.metrics[index][1]);advance=ink+font.spacing_x;}
        if(authored&&index<font.layout_metrics.size()){bearing=font.layout_metrics[index][0];advance=font.layout_metrics[index][1];ink=cellw;}
        if(ch==' '&&!authored)advance=float(font.width)*.45f;
        if(x+ink*FontScale>Left+Width-Padding)break;
        if(ch!=' '){const float tx=float((index&15u))*cellw+(authored?0.f:bearing),ty=float(((index>>4u)&15u))*cellh;
            quad(out.text,x+(authored?bearing*FontScale:0.f),y,ink*FontScale,cellh*FontScale,row.colour,out.scale_x,out.scale_y,
                tx/float(out.texture_width),1.f-ty/float(out.texture_height),ink/float(out.texture_width),-cellh/float(out.texture_height));}
        // Scale the spacing too: the original monospace helper leaves it unscaled.
        x+=std::max(1.f,advance*FontScale);
    }
}
// Save exactly the state touched by the two batches. No RTTI, resources or GPU waits.
class DrawStates {
    platform::PcSceneServices& d;
    platform::PcD3D9PipelineBindings bindings;
    std::uint32_t texture;
    static constexpr unsigned RsCount=17,TssCount=11,SampCount=7;
    const std::array<std::pair<unsigned,unsigned>,RsCount> rs{{{7,0},{14,0},{15,0},{22,1},{27,1},{19,5},{20,6},{171,1},{206,0},{28,0},{52,0},{174,0},{168,15},{8,3},{137,0},{23,8},{24,0}}};
    const std::array<std::pair<unsigned,unsigned>,TssCount> tss{{{1,4},{2,2},{3,0},{4,4},{5,2},{6,0},{11,0},{24,0},{28,1},{33,1},{34,1}}};
    const std::array<std::pair<unsigned,unsigned>,SampCount> samp{{{1,3},{2,3},{3,3},{5,2},{6,2},{7,0},{10,1}}};
    std::array<std::uint32_t,RsCount> old_rs{};std::array<std::uint32_t,TssCount> old_tss{};std::array<std::uint32_t,SampCount> old_samp{};
public:
    explicit DrawStates(platform::PcSceneServices& device):d(device),bindings(d.pipeline_bindings()),texture(d.get_texture(0)){
        // SetShader releases the device's reference. Keep borrowed bindings alive
        // until they have been restored, including objects owned only by the device.
        if(bindings.vertex_shader)d.add_ref(bindings.vertex_shader);if(bindings.pixel_shader)d.add_ref(bindings.pixel_shader);if(bindings.declaration)d.add_ref(bindings.declaration);
        for(unsigned i=0;i<RsCount;++i){old_rs[i]=d.get_render_state(rs[i].first);d.set_render_state(rs[i].first,rs[i].second);}
        for(unsigned i=0;i<TssCount;++i){const auto [id,value]=tss[i];old_tss[i]=d.get_texture_stage_state(id/32,id%32);d.set_texture_stage_state(id/32,id%32,value);}
        for(unsigned i=0;i<SampCount;++i){old_samp[i]=d.get_sampler_state(0,samp[i].first);d.set_sampler_state(0,samp[i].first,samp[i].second);}
        d.set_vertex_shader(0);d.set_pixel_shader(0);d.set_fvf(0x144);
    }
    ~DrawStates(){
        d.set_texture(0,texture);if(texture)d.release(texture);
        d.set_vertex_declaration(bindings.declaration);d.set_fvf(bindings.fvf);d.set_vertex_shader(bindings.vertex_shader);d.set_pixel_shader(bindings.pixel_shader);
        if(bindings.vertex_shader)d.release(bindings.vertex_shader);if(bindings.pixel_shader)d.release(bindings.pixel_shader);if(bindings.declaration)d.release(bindings.declaration);
        for(unsigned i=0;i<RsCount;++i)d.set_render_state(rs[i].first,old_rs[i]);
        for(unsigned i=0;i<TssCount;++i)d.set_texture_stage_state(tss[i].first/32,tss[i].first%32,old_tss[i]);
        for(unsigned i=0;i<SampCount;++i)d.set_sampler_state(0,samp[i].first,old_samp[i]);
    }
};

namespace typed=render::typed;
struct PanelMaterials {
    typed::Resources* owner{};
    std::uint32_t generation{};
    typed::MaterialHandle solid,text;
};

const PanelMaterials& panel_materials(typed::Resources& resources,typed::TargetHandle target){
    static PanelMaterials materials;
    if(materials.owner==&resources&&materials.generation==target.generation)return materials;
    if(materials.owner)platform::typed_2d::textures().invalidate();
    materials={};
    materials.owner=&resources;
    materials.generation=target.generation;

    typed::MaterialDesc material;
    material.program=typed::ProgramKind::Shadow;
    material.model_function.vertex={typed::AuthoredVertexFamily::Fixed,2};
    auto& layout=material.layout;
    layout.count=2;
    layout.strides[0]=sizeof(render::NativeSpriteVertex);
    layout.elements[0]={typed::VertexSemantic::ScreenPosition,typed::VertexComponent::Float,0,0,4,0};
    layout.elements[1]={typed::VertexSemantic::Colour,typed::VertexComponent::ColourBgra8,0,0,4,16};
    material.uv_count=0;
    auto& raster=material.raster;
    raster.depth_test=raster.depth_write=false;
    raster.cull=typed::Cull::None;
    raster.blend=true;
    raster.source_blend=typed::BlendFactor::SourceAlpha;
    raster.destination_blend=typed::BlendFactor::InverseSourceAlpha;
    materials.solid=resources.create_material(material);

    // The text atlas uses the existing screen texture times diffuse program.
    material.program=typed::ProgramKind::Particles;
    material.model_function.vertex.function=platform::typed_particles::EffectScreenCascade;
    auto& pixel=material.model_function.pixel;
    pixel.count=pixel.texture_mask=pixel.fixed_function=1;
    pixel.instructions[0]={4,0x01000002,4,0x00000002,0};
    layout.count=3;
    layout.elements[2]={typed::VertexSemantic::TexCoord,typed::VertexComponent::Float,0,0,2,20};
    material.uv_count=1;
    auto& sampler=material.samplers[0];
    sampler.u=sampler.v=sampler.w=typed::Address::ClampEdge;
    sampler.mip=typed::MipFilter::None;
    materials.text=resources.create_material(material);
    return materials;
}

bool draw_native_panel(platform::PcSceneServices& d,std::uint32_t texture,PerformanceOverlayGeometry& out,
                       bool full_frame,bool performance_panel){
#if defined(__SWITCH__)
    const bool native_default=performance_panel;
#else
    (void)performance_panel;
    constexpr bool native_default=false;
#endif
    static const bool typed_overlay=render::typed::family_requested("OR2_TYPED_OVERLAY");
    if((!native_default&&!typed_overlay)||
       (!render::typed::native_renderer_required&&OR2_ENV_ON("OR2_TYPED_OVERLAY_REFERENCE"))||fsr_capture_active())return false;
    auto& backend=typed::backend();
    auto* frame=backend.frame.load(std::memory_order_acquire);
    auto* resources=backend.resources.load(std::memory_order_acquire);
    if(!frame||!resources||(!typed::native_renderer_required&&!backend.texture_import.retain))return false;
    const auto target=resources->back_buffer();
    const auto& materials=panel_materials(*resources,target);
    if(!materials.solid.valid()||(!out.text.empty()&&!materials.text.valid()))return false;

    auto& textures=platform::typed_2d::textures();
    const auto revision=textures.revision();
    if(out.native_batch){
        if(out.native_batch->draws.front().material.generation!=materials.solid.generation||
           out.native_atlas_source!=texture||out.native_atlas_revision!=revision)
            out.native_batch.reset();
    }
    if(!out.native_batch){
        typed::TextureHandle atlas;
        if(!out.text.empty()){
            atlas=textures.find(texture);
            if(!atlas.valid())return false;
        }
        auto batch=std::make_shared<typed::SpriteSubmission>();
        batch->family=typed::Family::Overlay;
        batch->vertices.reserve(out.solid.size()+out.text.size());
        const auto append=[&](const std::vector<PerformanceVertex>& vertices,typed::MaterialHandle material,typed::TextureHandle image){
            if(vertices.empty())return;
            typed::SpriteDraw draw;
            draw.material=material;
            draw.bindings.textures[0]=image;
            draw.topology=typed::Topology::Triangles;
            draw.first_vertex=std::uint32_t(batch->vertices.size());
            draw.vertex_count=std::uint32_t(vertices.size());
            draw.uv_count=image.valid()?1:0;
            for(const auto& vertex:vertices){
                render::NativeSpriteVertex native;
                native.position={vertex.x,vertex.y,vertex.z,vertex.rhw};
                native.colour=vertex.colour;
                native.uv[0]={vertex.u,vertex.v};
                batch->vertices.push_back(native);
            }
            batch->draws.push_back(draw);
        };
        append(out.solid,materials.solid,{});
        append(out.text,materials.text,atlas);
        out.native_atlas_source=texture;
        out.native_atlas_revision=revision;
        out.native_batch=std::move(batch);
    }

    typed::PassDesc pass;
    pass.colour.target=pass.depth.target=target;
    pass.ui_layer=true;
    pass.ui_full_frame=full_frame;
    pass.viewport=platform::pc_render_viewport(d).rect;
    if(!frame->begin_pass(pass,{}))return false;
    // Submit both batches together, so a rejection leaves no partially drawn panel.
    const auto result=frame->submit_sprites(out.native_batch);
    const auto ended=frame->end_pass();
    if(!result||!ended)return false;
    if(OR2_ENV_ON("OR2_TYPED_OVERLAY_CENSUS")){
        static unsigned submissions=0;
        if(++submissions==1u||submissions%300u==0u)
            std::fprintf(stderr,"[typed overlay] submissions=%u draws=%zu full-frame=%d\n",
                         submissions,out.native_batch->draws.size(),int(full_frame));
    }
    return true;
}

void draw_panel(platform::PcSceneServices& d,std::uint32_t texture,PerformanceOverlayGeometry& out,
                bool full_frame,bool performance_panel){
    if(draw_native_panel(d,texture,out,full_frame,performance_panel))return;
    if constexpr(render::typed::native_renderer_required)return;
    UiLayerFlushScope ui(true,full_frame);
    DrawStates states(d);
    d.set_texture(0,0);
    d.set_texture_stage_state(0,1,3);
    d.set_texture_stage_state(0,4,3);
    d.draw_primitive_up(4,std::uint32_t(out.solid.size()/3u),out.solid.data(),sizeof(PerformanceVertex));
    if(!out.text.empty()){
        d.set_texture(0,texture);
        d.set_texture_stage_state(0,1,4);
        d.set_texture_stage_state(0,4,4);
        d.draw_primitive_up(4,std::uint32_t(out.text.size()/3u),out.text.data(),sizeof(PerformanceVertex));
    }
}
}
void draw_performance_overlay(platform::PcSceneServices& d,const platform::FrontendFont& font,std::uint32_t texture,
    std::string_view raw,float sx,float sy,PerformanceOverlayGeometry& out){
    if(raw.empty()||!texture||font.width<=0||font.height<=0)return;
    std::uint32_t tw=0,th=0;if(!platform::pc_texture_logical_size(d,texture,0,tw,th)||!tw||!th)return;
    const bool graph=raw.find("FPS ")!=std::string_view::npos&&raw.find("CPU ")!=std::string_view::npos;
    const float origin_x=-d.diagnostic_side();
    const auto& history=performance_history();
    const unsigned cores=graph&&history.size()?history.at(history.size()-1u).core_count:0u;
    const float line_height=LineHeight;
    // Legend slots stay fixed when a core becomes unavailable.
    const unsigned legend_rows=cores>4u?2u:1u;
    const unsigned legend_columns=std::max(1u,std::min(cores,4u));
    const bool refresh_text=(graph&&++out.text_frames>=20u)||out.key!=raw||out.font!=&font||out.scale_x!=sx||out.scale_y!=sy||
        out.texture_width!=tw||out.texture_height!=th||out.core_count!=cores||out.origin_x!=origin_x;
    if(refresh_text){
        const auto summary=history.summary();
        out.text_frames=0;out.graph_frames=~0u;out.key=raw;out.font=&font;out.scale_x=sx;out.scale_y=sy;
        out.texture_width=tw;out.texture_height=th;out.graph=graph;out.core_count=cores;out.origin_x=origin_x;
        out.text.clear();out.text.reserve(8192);out.solid.reserve(16384);
        const auto text_rows=rows(raw,graph);
        float y=Top+Padding;for(const auto& row:text_rows){glyphs(out,font,row,y);y+=line_height;}
        out.graph_y=y+float(legend_rows)*line_height;
        out.height=graph?out.graph_y-Top+TrackHeight+GraphGap+line_height+TrackHeight+Padding:y-Top+Padding;
        out.width=Width;
        if(graph){
            char label[40];
            if(cores){
                for(unsigned core=0;core<cores;++core){
                    if(summary.core_mask&(1u<<core))std::snprintf(label,sizeof label,"C%u %.0f%%",core,summary.core_percent[core]);
                    else std::snprintf(label,sizeof label,"C%u --",core);
                    glyphs(out,font,{label,CoreColours[core]},y+float(core/legend_columns)*line_height,
                        Left+Padding+float(core%legend_columns)*(Width-2.f*Padding)/float(legend_columns));
                }
            }else{
                std::snprintf(label,sizeof label,"CPU %.0f%%",summary.cpu_ms*100.f/summary.budget_ms);
                glyphs(out,font,{label,Cpu},y);
            }
            std::snprintf(label,sizeof label,"GPU %.0f%%",summary.gpu_ms*100.f/summary.budget_ms);
            glyphs(out,font,{label,Gpu},out.graph_y+TrackHeight+GraphGap);
        }
    }
    if(refresh_text)for(auto& vertex:out.text)vertex.x+=origin_x;
    // Graph geometry refreshes at 10 Hz; drawing reuses two batches every frame.
    // Preserve each column's peak, so an isolated hitch remains visible for 10 s.
    const auto refresh_frames=std::max(1u,unsigned(std::round(100.f/performance_history().budget_ms())));
    if(refresh_text||++out.graph_frames>=refresh_frames||!graph){
        out.native_batch.reset();
        out.graph_frames=0;out.solid.clear();quad(out.solid,Left,Top,Width,out.height,0xd9101926,sx,sy);
        if(graph){
            const auto columns=performance_history().graph_columns();const float budget=performance_history().budget_ms();
            const float gx=Left+Padding,gw=Width-2.f*Padding,step=gw/float(PerformanceHistory::GraphColumns-1u);
            for(unsigned track=0;track<2u;++track){
                const bool gpu=track==1u;
                const float gy=out.graph_y+(gpu?TrackHeight+GraphGap+line_height:0.f);
                quad(out.solid,gx,gy,gw,TrackHeight,0xff080f18,sx,sy);
                quad(out.solid,gx,gy,gw,.5f,0xff687385,sx,sy);
                quad(out.solid,gx,gy+TrackHeight*.5f,gw,.4f,0xff263447,sx,sy);
                const unsigned curves=gpu||!cores?1u:cores;
                const auto ypos=[&](float percent){return gy+TrackHeight-std::clamp(percent/100.f,0.f,1.f)*TrackHeight;};
                for(unsigned core=0;core<curves;++core){
                    const auto colour=gpu?Gpu:cores?CoreColours[core]:Cpu;
                    const auto value=[&](const PerformanceGraphColumn& c){return gpu?c.gpu_ms*100.f/budget:cores?c.core_percent[core]:c.cpu_ms*100.f/budget;};
                    const auto valid=[&](const PerformanceGraphColumn& c){return c.samples&&(gpu||!cores||(c.core_mask&(1u<<core)));};
                    for(unsigned i=0;i<columns.size();++i){const auto& v=columns[i];if(!valid(v))continue;const float x=gx+float(i)*step;
                        if(value(v)>100.f)quad(out.solid,x,gy,std::max(.5f,step),1.5f,Red,sx,sy);
                        if(i&&valid(columns[i-1]))line(out.solid,x-step,ypos(value(columns[i-1])),x,ypos(value(v)),colour,sx,sy);
                    }
                }
            }
        }
        for(auto& vertex:out.solid)vertex.x+=origin_x;
    }
    draw_panel(d,texture,out,true,true);
}
// A text panel (online_extras' chat and notices): rows from the top at (left, top), in the
// 640x480 frame like the overlay above, on a dark backing; the same two batches. scale: the glyphs'
// size (the overlay's 0.48); a byte 0x01 in a row switches to highlight and back.
void draw_text_panel(platform::PcSceneServices& d,const platform::FrontendFont& font,std::uint32_t texture,
    const std::vector<std::pair<std::string,std::uint32_t>>& rows,float left,float top,float width,float scale,std::uint32_t highlight,
    float sx,float sy,PerformanceOverlayGeometry& out,bool compact){
    if(rows.empty()||!texture||font.width<=0||font.height<=0)return;
    std::uint32_t tw=0,th=0;if(!platform::pc_texture_logical_size(d,texture,0,tw,th)||!tw||!th)return;
    char layout_key[128];std::snprintf(layout_key,sizeof layout_key,"%g,%g,%g,%g,%u:",double(left),double(top),double(width),double(scale),unsigned(compact));
    std::string key=layout_key;for(const auto& [t,c]:rows){key+=t;key+=char(c&0xffu);key+='\n';}
    const float padding=compact?1.f:4.f,horizontal=compact?1.f:6.f;
    const float line_height=compact?8.f:float(font.height)*scale+2.f;
    if(out.key!=key||out.font!=&font||out.scale_x!=sx||out.scale_y!=sy||out.texture_width!=tw||out.texture_height!=th){
        out.native_batch.reset();
        out.key=key;out.font=&font;out.scale_x=sx;out.scale_y=sy;out.texture_width=tw;out.texture_height=th;out.graph=false;
        out.text.clear();
        float y=top+padding;
        for(const auto& [text,colour]:rows){
            float x=left+horizontal;bool lit=false;
            for(const unsigned char ch:text){
                if(ch==1u){lit=!lit;continue;}
                if(ch<font.first||ch>=128u)continue;
                const unsigned index=ch-font.first;
                float bearing=0,ink=float(font.width),advance=float(font.width)+font.spacing_x;
                if(index<font.metrics.size()&&font.metrics[index][1]>0){bearing=float(font.metrics[index][0]);ink=float(font.metrics[index][1]);advance=ink+font.spacing_x;}
                if(ch==' ')advance=float(font.width)*.45f;
                if(x+ink*scale>left+width-horizontal)break;
                if(ch!=' '){const float tx=float((index&15u)*font.width)+bearing,ty=float(((index>>4u)&15u)*font.height);
                    quad(out.text,x,y,ink*scale,float(font.height)*scale,lit?highlight:colour,sx,sy,
                        tx/float(tw),1.f-ty/float(th),ink/float(tw),-float(font.height)/float(th));}
                x+=std::max(1.f,advance*scale);
            }
            y+=line_height;
        }
        out.height=y-top+padding;out.width=width;
        out.solid.clear();
        quad(out.solid,left,top,width,out.height,compact?0xd9101926:0xb0172233,sx,sy);
    }
    draw_panel(d,texture,out,compact,false);
}
}
