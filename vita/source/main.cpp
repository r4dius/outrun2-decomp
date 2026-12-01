#include "system/log_file.hpp"   // R18t: the single log, LOG FILE
#include "platform/vita_actor_pack.hpp"
#include "video_settings.hpp"
// PS Vita entry: the vitaGL renderer, SceAudioOut, SceCtrl (through the shared
// DualSense-layout adapter) around the shared game host (src/runtime/game_host);
// same flow as the other ports: the game folder, the player options and the
// result log.
#include "setup_display.hpp"
#include "system/exe_image.hpp"
#include "system/setup_screen.hpp"
#include "runtime/game_host.hpp"
#include "platform/pc_scene_renderer.hpp"
#include "platform_api.hpp"
#include "input/runtime_adapter.hpp"
#include "platform/frontend_preview_pack.hpp"
#include "platform/pc_screen.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/race_manager.hpp"
#include "system/network_bsd.hpp"
#include "enhancements/performance_overlay.hpp"
#include "enhancements/video.hpp"
#include "pack_http.hpp"
#include "renderer.hpp"
#include "gl_display.hpp"
#include "gl_d3d9.hpp"
#include "audio.hpp"
#include "vita_sampler.hpp"
#include "movie_clock.hpp"
#include "frame_profile.hpp"
#include "asset_trace_format.hpp"
#include <psp2/kernel/processmgr.h>
#include <psp2/power.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/cpu.h>
#include <psp2/io/stat.h>
#include <pthread.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#if defined(OR2_VITA_OPT)
#include "platform/render_worker.hpp"
#include "platform/vita_audio_diagnostic.hpp"
#include "platform/vita_audio_options.hpp"
#include "platform/vita_asset_trace.hpp"
#endif
#include <stdexcept>
#include <string>

// Main thread stack and the heap the game takes from newlib (vitaGL's pools are separate).
extern "C" { __attribute__((used)) unsigned int sceUserMainThreadStackSize=4*1024*1024; __attribute__((used)) int _newlib_heap_size_user=256*1024*1024; }   // used: kept by LTO

namespace {
namespace rt=outrun::runtime;
using rt::result_printf;using rt::write_failure_log;using rt::open_result_log;
namespace vr=outrun::vita_runtime;

bool asset_switch(const char* name){
    const auto path=rt::home()+"/"+name;
    std::FILE* f=std::fopen(path.c_str(),"rb");if(!f)return false;
    char enabled{};const auto n=std::fread(&enabled,1,1,f);std::fclose(f);return n==1&&enabled=='1';
}
#if OR2_VITA_OPT
std::FILE* asset_trace_file{};
void asset_io_trace(const char* event,const char* path,std::size_t bytes){
    // This dedicated unbuffered stream has its own FILE lock; data reads use
    // different streams. It also follows the same path handling as the flags.
    char line[640];const int n=vr::asset_trace_format(line,sizeof line,
        static_cast<unsigned long long>(sceKernelGetProcessTimeWide()),
        unsigned(sceKernelGetThreadId()),event,unsigned(bytes),path);
    if(n>0&&asset_trace_file)std::fwrite(line,1,std::min<std::size_t>(std::size_t(n),sizeof line-1),asset_trace_file);
}
#endif

class VitaPresenter final : public rt::Presenter {
public:
    explicit VitaPresenter(vr::VitaRenderer& r,rt::GameHost& host):r_(r),host_(host){}
    bool set_start_loading_scene(std::uint32_t scene)override{return vr::vita_renderer_set_start_loading_scene(r_,scene);}
    bool set_start_loading_visible(bool v)override{return vr::vita_renderer_set_start_loading_visible(r_,v);}
    bool set_frontend_visible(bool v)override{return vr::vita_renderer_set_frontend_visible(r_,v);}
    bool set_frontend_glyphs(const std::vector<outrun::platform::FrontendGlyph>& g)override{return vr::vita_renderer_set_frontend_glyphs(r_,g);}
    bool set_frontend_images(const std::vector<outrun::platform::FrontendListImage>& i)override{return vr::vita_renderer_set_frontend_images(r_,i);}
    bool set_frontend_icons(const std::vector<outrun::platform::FrontendWindowIcon>& i)override{return vr::vita_renderer_set_frontend_icons(r_,i);}
    bool set_frontend_token(std::uint32_t t)override{return vr::vita_renderer_set_frontend_token(r_,t);}
    bool set_frontend_overlay(std::uint32_t t,float f)override{return vr::vita_renderer_set_frontend_overlay(r_,t,f);}
    bool set_frontend_game_backdrop(bool v)override{return vr::vita_renderer_set_frontend_game_backdrop(r_,v);}
    bool set_movie_frame(const std::uint8_t* rgba,std::uint32_t w,std::uint32_t h)override{return vr::vita_renderer_set_movie_frame(r_,rgba,w,h);}
    bool set_pc_scene(std::function<void()> scene)override{return vr::vita_renderer_set_pc_scene(r_,std::move(scene));}
    bool draw()override{vr::vita_renderer_set_metrics_race(r_,host_.runtime&&host_.runtime->mode_state.current==16u&&!host_.runtime->start_mode.game_flag_780248);return vr::vita_renderer_draw(r_);}
    bool frontend_animation_complete()const override{return vr::vita_renderer_stats(r_).frontend_animation_complete;}
    void scene_to_frame()override{vr::vita_renderer_scene_to_frame(r_);}
    void cycle_pc_diagnostic()override{}
    void disable_pc_specialised_shaders()override{}
private:
    vr::VitaRenderer& r_;rt::GameHost& host_;
};
class VitaAudioOutput final : public rt::AudioOutput {
public:
    bool open(std::string& e)override{return audio_.open(e);}
    bool submit(const std::vector<std::int16_t>& pcm,std::string& e)override{return audio_.submit(pcm,e);}
    void close()override{audio_.close();}
    std::uint64_t submitted_frames()const override{return audio_.submitted_frames();}
    std::size_t queued_frames()const override{return audio_.queued_frames();}
private:
    vr::VitaAudio audio_;
};
// Vita buttons (DualSense layout) <-> the shared pad layout.
constexpr std::pair<u64,std::uint64_t> PadMap[]{{Button_A,rt::PadA},{Button_B,rt::PadB},{Button_X,rt::PadX},{Button_Y,rt::PadY},
    {Button_L,rt::PadL},{Button_R,rt::PadR},{Button_ZL,rt::PadZL},{Button_ZR,rt::PadZR},{Button_Plus,rt::PadPlus},{Button_Minus,rt::PadMinus},
    {Button_StickL,rt::PadStickL},{Button_StickR,rt::PadStickR},{Button_Left,rt::PadLeft},{Button_Up,rt::PadUp},{Button_Right,rt::PadRight},{Button_Down,rt::PadDown}};
std::uint64_t to_pad(u64 b){std::uint64_t m=0;for(const auto& [ds,pad]:PadMap)if(b&ds)m|=pad;return m;}
u64 to_dualsense(std::uint64_t b){u64 m=0;for(const auto& [ds,pad]:PadMap)if(b&pad)m|=ds;return m;}
u64 dualsense_mapped(){u64 m=0;for(const auto& e:PadMap)m|=e.first;return m;}

// Vita options (options.ini in the game folder):
//   reflections=1    the car reflection cube (414340), as on PC
//   resolution=WxH   the 3D resolution (Options > Settings): 360, 480 or 544 lines (default 544: 960x544 in 16:9, the screen)
//   framerate=60     frames shown per second (Options > Settings): 30 or 60 (default)
//   widescreen=1     16:9 (Hor+, Options > Settings, default); 0: the PC's 4:3
//   render_thread=1  the game's D3D9 calls replayed on core 2 (sceGxm); 0: all on the main thread
//   cpu_clock=444    444 (default): CPU 444 MHz, bus 222, GPU 222, GPU crossbar 166 (the system API's highest); 333: the system's clocks
struct Options {outrun::enhancements::Antialiasing aa{outrun::enhancements::Antialiasing::Off};bool reflections{true},widescreen{true};std::uint32_t height{544},frame_rate{60},cpu_clock{444};} g_options;
// The enhancements (tweaks) that cost GPU or CPU time start off on the Vita (r4dius 2026-10-14: turn
// them on later one by one); the original game's effects (the reflection cube, at 128 with one face a
// frame) and the car shadow stay. sky_glow also hides the player car and the flagman here for now.
const char* const OptionsDefault=
    "# OutRun 2006 PS Vita options (edit and restart)\n"
    "reflections=1\n"
    "resolution=960x544\n"
    "framerate=60\n"
    "antialiasing=off\n"
    "cpu_clock=444\n"
    "render_thread=1\n"
    "sky_glow=0\n"
    "screen_edge_cull_fix=0\n"
    "car_base_shadow=1\n"
    "hi_def_characters=0\n"
    "disable_stage_culling=0\n"
    "disable_vehicle_lods=0\n"
    "draw_distance=0\n"
    "anisotropic_filtering=0\n"
    "reflection_resolution=0\n"
    "reflection_update_rate=0.16667\n"
    "transparency_supersampling=0\n";
void load_options(){
#if !OR2_ENHANCEMENTS
    // The original game (OR2_ENHANCEMENTS=OFF): no options.ini; the handheld display (640x480 at 30 fps).
    return;
#endif
    const std::string path=rt::home()+"/options.ini";
    std::FILE* f=std::fopen(path.c_str(),"rb");
    if(!f){if(std::FILE* w=std::fopen(path.c_str(),"wb")){std::fputs(OptionsDefault,w);std::fclose(w);}return;}
    char line[256];
    while(std::fgets(line,sizeof line,f)){
        std::string l(line);while(!l.empty()&&(l.back()==10||l.back()==13||l.back()==32))l.pop_back();
        const auto eq=l.find('=');if(l.empty()||l[0]=='#'||eq==std::string::npos)continue;
        const std::string k=l.substr(0,eq),v=l.substr(eq+1);
        if(k=="reflections")g_options.reflections=std::strtoul(v.c_str(),nullptr,10)!=0;
        else if(k=="resolution"){const auto x=v.find('x');if(x!=std::string::npos)g_options.height=unsigned(std::strtoul(v.c_str()+x+1,nullptr,10));}
        else if(k=="antialiasing"){if(!outrun::enhancements::parse_antialiasing(v,g_options.aa))g_options.aa=outrun::enhancements::Antialiasing::Off;}
        else if(k=="framerate")g_options.frame_rate=unsigned(std::strtoul(v.c_str(),nullptr,10));
        else if(k=="widescreen")g_options.widescreen=std::strtoul(v.c_str(),nullptr,10)!=0;
        else if(k=="cpu_clock")g_options.cpu_clock=unsigned(std::strtoul(v.c_str(),nullptr,10));
        else if(k=="render_thread")vr::g_render_thread=std::strtoul(v.c_str(),nullptr,10)!=0;
        else std::fprintf(stdout,"Vita options: unsupported key %s\n",k.c_str());
    }
    std::fclose(f);
    if(!g_options.reflections)rt::cube_disabled()=true;
}
// The performance overlay (SELECT), drawn by the native 2D flush (pc_screen.hpp).
struct Overlay {unsigned mode{};bool on{};   // R18h mode: 0 off, 1 FPS only, 2 full panel
   std::uint64_t last{},sum_dt{},sum_wait{},sum_record_ns{},sum_present_ns{};unsigned n{};std::string stats;} g_overlay;
void overlay_frame(const rt::GameHost& s,const vr::VitaRenderer* renderer){
    auto& o=g_overlay;
    if(!o.on){
        // Hidden diagnostics do no clock reads, history sampling or text formatting.
        o.last=o.sum_dt=o.sum_wait=o.sum_record_ns=o.sum_present_ns=0;o.n=0;
        rt::frame_wait_ticks()=0;outrun::platform::g_pc_overlay_text.clear();return;
    }
    const std::uint64_t now=OR2_PROFILE_TICK(),freq=OR2_PROFILE_FREQ();
    if(o.mode==1u){   // R18h: the frame rate alone (one text line, no graph, no history)
        rt::frame_wait_ticks()=0;
        if(o.last&&now>o.last){o.sum_dt+=now-o.last;++o.n;}
        o.last=now;
        if(o.n>=20u){char t[32];const double frame_ms=double(o.sum_dt)*1000.0/double(freq)/o.n;
            std::snprintf(t,sizeof t,"FPS %.1f",frame_ms>0?1000.0/frame_ms:0.0);o.stats=t;o.sum_dt=0;o.n=0;}
        outrun::platform::g_pc_overlay_text=o.stats;return;
    }
    const auto wait=rt::frame_wait_ticks();rt::frame_wait_ticks()=0;
    if(o.last&&now>o.last){
        const double frame=double(now-o.last)*1000.0/double(freq),waited=double(std::min(wait,now-o.last))*1000.0/double(freq);
        outrun::enhancements::performance_overlay_sample(frame,frame-waited,0.0,waited,vr::display_frame_rate());
        o.sum_dt+=now-o.last;o.sum_wait+=std::min(wait,now-o.last);++o.n;
        if(renderer){const auto stats=vr::vita_renderer_stats(*renderer);o.sum_record_ns+=stats.last_record_ns;o.sum_present_ns+=stats.last_present_ns;}
    }
    o.last=now;
    if(o.n>=20u){
        const double frame_ms=double(o.sum_dt)*1000.0/double(freq)/o.n,cpu_ms=double(o.sum_dt-o.sum_wait)*1000.0/double(freq)/o.n;
        char t[256];
        std::snprintf(t,sizeof t,"FPS %.1f %.1fms\nCPU %.1fms\nDRAW %.1fms SWAP %.1fms\nSND %ums skip %llu\n",
            frame_ms>0?1000.0/frame_ms:0.0,frame_ms,cpu_ms,double(o.sum_record_ns)/1e6/o.n,double(o.sum_present_ns)/1e6/o.n,
            unsigned((s.audio_output?s.audio_output->queued_frames():0u)/48u),(unsigned long long)s.audio_drops);
        o.stats=t;o.sum_dt=o.sum_wait=o.sum_record_ns=o.sum_present_ns=0;o.n=0;
        // With the overlay on, its figures in the trace too (emulator runs, where captures can fail).
        if(vr::g_vita_debug||vr::g_vita_timing_log){std::string line="overlay "+o.stats;for(auto& c:line)if(c=='\n')c=' ';vr::vita_trace(line.c_str());}
    }
    outrun::platform::g_pc_overlay_text=o.on?o.stats:std::string();
}
// A failure before the game shows anything: the reason on the setup screen until START.
void report_failure(PadState& pad,const char* what,const std::string& error){
    std::fprintf(stderr,"%s\n%s\n",what,error.c_str());std::fflush(stdout);std::fflush(stderr);
    vr::SetupDisplay display;outrun::platform::SetupScreen screen;
    std::vector<std::string> lines;std::size_t at=0;
    while(at<error.size()){auto end=error.find('\n',at);if(end==std::string::npos)end=error.size();lines.push_back(error.substr(at,end-at));at=end+1;}
    lines.push_back("");lines.push_back("Press START to exit.");
    screen.set_error(what,lines);
    for(unsigned frame=0;application_running();++frame){
        screen.render(frame/60.0);display.show(screen);
        padUpdate(&pad);if(padGetButtonsDown(&pad)&(Button_Plus|Button_A|Button_B))break;
    }
}
void wait_for_exit_key(PadState& pad){
    std::fflush(stdout);std::fflush(stderr);
    while(application_running()){padUpdate(&pad);if(padGetButtonsDown(&pad)&(Button_Plus|Button_A|Button_B))break;platform_sleep_ns(16000000ll);}
}
}

int main(int argc,char** argv){
    std::string backend_error;
    if(!application_initialize(backend_error)){std::fprintf(stderr,"Vita platform: %s\n",backend_error.c_str());return 1;}
    outrun::platform::native_network_set_platform(outrun::platform::pc_network_bsd_platform());
    outrun::vita_runtime::pack_http_install();   // DOWNLOAD PACK (enhancements/pack_download.hpp)
    consoleInit(nullptr);
    rt::product()={"OutRun2006-Vita","OutRun2006-Vita.log"};
    PadState pad{};padConfigureInput(1,PadStandard);padInitializeDefault(&pad);
    // The shader compiler and the screen first: every later failure is shown on it.
    {std::string error;if(!vr::vita_graphics_initialize(error)){std::fprintf(stderr,"%s: %s\n",vr::graphics_backend_name(),error.c_str());sceKernelExitProcess(1);return 1;}}
    std::set_terminate([]{
        std::string what="unknown (not a std::exception)";
        try{if(auto e=std::current_exception())std::rethrow_exception(e);else what="std::terminate without an exception";}
        catch(const std::exception& e){what=e.what();}catch(...){}
        if(std::FILE* f=std::fopen((rt::home()+"/crash.txt").c_str(),"wb")){
            const auto& c=rt::crash_breadcrumbs();
            std::fprintf(f,"terminate: %s\nlast scene stage: %s %x\nmode=%u\n",what.c_str(),c.stage?c.stage:"-",unsigned(c.value),unsigned(c.mode));
            std::fclose(f);}
        std::abort();});

    // The game folder holds the logs, saves, options and the EXE image cache.
    try{rt::home()=application_home(argc,argv);}catch(const std::exception& e){
        report_failure(pad,"OutRun 2006 game data not found.",e.what());sceKernelExitProcess(1);return 1;}
    // R18t: the console output into outrun2006.log when LOG FILE is on (system/log_file.hpp), else nowhere.
    outrun::platform::log_file_open(rt::home());
    load_options();
    vr::vita_trace("options loaded");
#if OR2_VITA_OPT
    outrun::platform::vita_bgm_disabled()=asset_switch("vita-no-bgm.txt");
    vr::vita_trace(outrun::platform::vita_bgm_disabled()?"r17: streamed OGG/BGM disabled before loading/decoding; PCM sounds active":"r17: streamed BGM enabled");
#endif
    // The clocks (cpu_clock=444 / 333): with 444, the CPU, bus and GPU at the highest the system API
    // offers (ARM 444, bus 222, GPU 222, GPU crossbar 166); 333: the system's own clocks.
    {char t[120];std::snprintf(t,sizeof t,"clocks before: arm %d bus %d gpu %d xbar %d",scePowerGetArmClockFrequency(),
        scePowerGetBusClockFrequency(),scePowerGetGpuClockFrequency(),scePowerGetGpuXbarClockFrequency());vr::vita_trace(t);
     if(g_options.cpu_clock!=333u){scePowerSetArmClockFrequency(444);scePowerSetBusClockFrequency(222);
        scePowerSetGpuClockFrequency(222);scePowerSetGpuXbarClockFrequency(166);}
     std::snprintf(t,sizeof t,"clocks now: arm %d bus %d gpu %d xbar %d",scePowerGetArmClockFrequency(),
        scePowerGetBusClockFrequency(),scePowerGetGpuClockFrequency(),scePowerGetGpuXbarClockFrequency());vr::vita_trace(t);}
    rt::GameHost diag{};
    VitaAudioOutput audio;
    diag.audio_output=&audio;
    diag.save_directory=rt::home()+"/savegame";   // R18t (platform/game_folder.hpp)
    outrun::ps5::DualSenseInput input_adapter;
    outrun::ps5::RuntimeAdapter lifecycle;
    vr::MovieClock movie_clock;
    vr::VitaRenderer renderer{};
    vr::VitaRenderer* active_renderer=nullptr;
    static unsigned trace_frames=0;   // diagnostic modes: every frame traced for a while after a movie (re)start
    diag.movie_clock_reset=[&movie_clock]{movie_clock.reset(std::chrono::steady_clock::now());if(vr::g_vita_debug){vr::vita_trace("movie (re)opened");trace_frames=90;}};
    diag.movie_clock_read=[&movie_clock](bool& paused){paused=movie_clock.advance(std::chrono::steady_clock::now());return movie_clock.elapsed();};
    // The title and attract movies are decoded (Bink, then the RGBA conversion) ahead on core 1:
    // the main thread only takes the newest due frame. A pthread (its std::mutex and
    // std::condition_variable are pthread ones) with a 256 KB stack, moved to core 1 from inside.
    outrun::platform::TitleMovie::background_spawn()=[](std::function<void()> body)->std::function<void()>{
        static std::function<void()> run;run=std::move(body);
        pthread_attr_t attr;pthread_attr_init(&attr);pthread_attr_setstacksize(&attr,0x40000);
        static pthread_t thread;
        const int rc=pthread_create(&thread,&attr,[](void*)->void*{
            sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(),SCE_KERNEL_CPU_MASK_USER_1);run();return nullptr;},nullptr);
        pthread_attr_destroy(&attr);
        if(rc!=0)throw std::runtime_error("cannot start the movie decoder thread");
        return []{pthread_join(thread,nullptr);};};
    diag.read_keys=[](std::array<std::uint8_t,256>& keys){keys.fill(0);};
    diag.read_pad=[&pad]{
        padUpdate(&pad);
        rt::PadSnapshot p;
        p.held=to_pad(padGetButtons(&pad));p.down=to_pad(padGetButtonsDown(&pad));p.up=to_pad(padGetButtonsUp(&pad));
        const auto l=padGetStickPos(&pad,0u),r=padGetStickPos(&pad,1u);
        p.left={l.x,l.y};p.right={r.x,r.y};p.connected=padIsConnected(&pad);
        return p;};
    // Profile mode (vita-profile.txt in the game folder): every 300 race frames, the time per event,
    // display and renderer bucket and the port's timing zones (system/perf.hpp) to the stdout file.
    // "zones" in the file also times the renderer's zones; without it they are off (their clock reads
    // cost about 2 ms a race frame), as in normal play.
    // "sample-only" captures 30 seconds from race entry, with event timers,
    // zone clocks and periodic timing reports disabled. "sample" retains
    // event timing for explicit combined diagnostics.
    static bool zones=false,sample=false,sample_only=false;
    static const bool profile=[]{std::FILE* f=std::fopen((rt::home()+"/vita-profile.txt").c_str(),"rb");if(!f)return false;
        char b[64]{};const auto n=std::fread(b,1,sizeof b-1,f);std::fclose(f);const std::string text(b,n);
        sample_only=text.find("sample-only")!=std::string::npos;
        zones=!sample_only&&text.find("zones")!=std::string::npos;sample=text.find("sample")!=std::string::npos;return !sample_only;}();
    if(sample&&!sample_only)vr::sampler_start(rt::home()+"/vita-sampler.txt");
    rt::frame_profile_renderer_zones()=zones;
    rt::frame_profile_enabled()=profile;   // no clock reads per event callback in normal play
    vr::g_vita_timing_log=profile;
    diag.frame_presented=[&diag,&active_renderer]{
        overlay_frame(diag,active_renderer);
        static bool captured=false;
        if(sample_only&&!captured&&diag.runtime&&diag.runtime->mode_state.current==16u&&active_renderer&&vr::vita_renderer_active_race(*active_renderer)){
            captured=true;vr::sampler_start(rt::home()+"/vita-sampler.txt");
        }
        if(profile){auto& w=rt::frame_profile_window();
            static std::uint64_t reported=~0ull;
            if(w.frames==299u&&reported!=rt::frame_profile().frames){reported=rt::frame_profile().frames;rt::frame_profile_report(stdout,w,24);outrun::platform::pc_perf_report(stdout,w.frames,true);std::fflush(stdout);}}
        if(trace_frames){--trace_frames;char t[64];std::snprintf(t,sizeof t,"presented, movie decoded=%llu",(unsigned long long)diag.movie_decoded_total);vr::vita_trace(t);}
        static unsigned n=0;
        if(++n%120u==0u&&n<=3600u&&(vr::g_vita_debug||vr::g_vita_timing_log)){char t[200];std::snprintf(t,sizeof t,"title movie decoded=%llu path=%s error=%s mode=%u",
            (unsigned long long)diag.movie_decoded_total,diag.movie_path.c_str(),diag.movie_error.c_str(),diag.runtime?unsigned(diag.runtime->mode_state.current):0u);vr::vita_trace(t);}
        // Diagnostic: the frontend faults (a missing service stops a menu's 3D part).
        if(vr::g_vita_debug&&diag.runtime){static std::uint32_t ui=0,cs=0;const auto& s=diag.runtime->event_function36;
            if(s.frontend_ui_missing_pc!=ui||s.car_select.fault!=cs){ui=s.frontend_ui_missing_pc;cs=s.car_select.fault;
                char t[96];std::snprintf(t,sizeof t,"frontend fault ui=%08X car_select=%08X",unsigned(ui),unsigned(cs));vr::vita_trace(t);}}};
    diag.platform_keys=[&diag](std::uint64_t,std::uint64_t down){
        diag.widescreen=vr::g_widescreen;   // 16:9 from Options > Settings: the camera widens (Hor+)
        if((down&rt::PadMinus)!=0u){g_overlay.mode=(g_overlay.mode+1u)%3u;g_overlay.on=g_overlay.mode!=0u;   // R18h: off, FPS, panel
            g_overlay.last=g_overlay.sum_dt=g_overlay.sum_wait=g_overlay.sum_record_ns=g_overlay.sum_present_ns=0;g_overlay.n=0;g_overlay.stats.clear();}};
    diag.map_input=[&diag,&pad,&input_adapter,&lifecycle](std::uint64_t held,std::uint64_t,const rt::PadSnapshot&,outrun::platform::NativeInputState& out){
        pad.sample.buttons=std::uint32_t((pad.sample.buttons&~dualsense_mapped())|to_dualsense(held));
        out=input_adapter.update(pad.sample,diag.runtime?diag.runtime->mode_state.current:0u);
        out.exit_requested|=diag.render_failed||!application_running()||(diag.runtime&&outrun::platform::native_runtime_quit_requested(*diag.runtime));
        if(out.exit_requested)lifecycle.stop();};
    diag.sample_status=[](const outrun::platform::NativeInputState&,std::uint64_t,std::uint64_t,std::uint64_t){};
    // Cores (the three the system gives applications): the game and its renderer on core 0, the
    // audio mixer on core 1 (it mixes while the main thread renders), the SceAudioOut feeder on
    // core 2 (audio.cpp). Unpinned, the scheduler could put the mixer on the main thread's core.
    {const auto self=sceKernelGetThreadId();const int before=sceKernelGetThreadCpuAffinityMask(self);
     sceKernelChangeThreadCpuAffinityMask(self,SCE_KERNEL_CPU_MASK_USER_0);
     char t[96];std::snprintf(t,sizeof t,"main thread affinity %x -> %x",unsigned(before),unsigned(sceKernelGetThreadCpuAffinityMask(self)));vr::vita_trace(t);}
    // The CPU render worker owns core 1; mix audio on core 2 with the GXM relay.
    diag.audio_thread_setup=[]{sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(),SCE_KERNEL_CPU_MASK_USER_2);vr::sampler_register_audio_thread();};

    std::string error,retail_root=application_retail_root();
#if OR2_VITA_OPT
    // R18t: the PSP game in psp/ (else beside the Steam game, the older place).
    const std::string psp_root=[&]{const auto p=rt::home()+"/psp";if(std::FILE* f=std::fopen((p+"/ALL.PSP").c_str(),"rb")){std::fclose(f);return p;}return retail_root;}();
    {std::string message;outrun::platform::psp::configure(psp_root,rt::home(),vr::graphics_backend()==vr::GraphicsBackend::gxm,message);vr::vita_trace(message.c_str());}
    {namespace pf=outrun::platform;pf::vita_audio_options_configure(psp_root,rt::home()+"/options.ini");
     char t[160];std::snprintf(t,sizeof t,"r18c audio=%s music=%s psp_music=%s",pf::vita_audio_mode_key(pf::vita_audio_mode()),
         pf::vita_music_source_key(pf::vita_music_source()),pf::vita_psp_music_available(0)?"ALL.PSP":"unavailable");vr::vita_trace(t);}
#endif
    outrun::platform::RetailAssetStore retail{};
    if(!outrun::platform::retail_asset_store_open(retail,retail_root,&error)){
        write_failure_log(2u,"retail-root",error.c_str());report_failure(pad,"OutRun 2006 game data not found.",error);
        sceKernelExitProcess(2);return 2;
    }
    // The player's OR2006C2C.EXE: its prepared image next to the game data, or
    // the first-launch preparation on its own screen (nothing of the EXE is in this application).
    {vr::SetupDisplay display;
     auto setup=display.platform();
     setup.wait_for_exit=[&pad]{wait_for_exit_key(pad);};
     vr::vita_trace("exe setup");
     const bool ready=outrun::platform::exe_setup_prepare(retail_root,rt::home()+"/cache",setup,&error);   // R18t: cache/
     display.close();
     if(!ready){write_failure_log(18u,"exe-image",error.c_str());sceKernelExitProcess(18);return 18;}}

    // Built after the EXE image is installed: the context copies EXE-owned tables.
    vr::vita_trace("exe ready");
    {std::string message;outrun::platform::vita_actor_configure(retail_root,rt::home(),message);vr::vita_trace(message.c_str());}
    auto context_owner=std::make_unique<outrun::platform::NativeRuntimeContext>();
    auto& context=*context_owner;
    diag.runtime=&context;
    vr::vita_trace("context ready");
    // r4's global async activation blocked the hardware race transition. Keep
    // the established synchronous path until the integration is diagnosed.
    // Explicit files allow an isolated IO trial without replacing the EBOOT.
#if OR2_VITA_OPT
    const bool io_trace_requested=asset_switch("vita-io-debug.txt");
    if(io_trace_requested){
        asset_trace_file=std::fopen((rt::home()+"/vita-io-trace.txt").c_str(),"wb");
        if(asset_trace_file){std::setvbuf(asset_trace_file,nullptr,_IONBF,0);outrun::platform::vita_asset_trace=asset_io_trace;}
    }
    {char t[96];std::snprintf(t,sizeof t,"r17 IO trace: requested=%u opened=%u",unsigned(io_trace_requested),unsigned(asset_trace_file!=nullptr));vr::vita_trace(t);}
#endif
    outrun::platform::retail_asset_set_background_spawner([](std::function<void()> body){
        auto run=std::make_unique<std::function<void()>>(std::move(body));
        pthread_attr_t attr;pthread_attr_init(&attr);pthread_attr_setstacksize(&attr,0x80000);
        pthread_t thread;
        const int rc=pthread_create(&thread,&attr,[](void* p)->void*{
            std::unique_ptr<std::function<void()>> job(static_cast<std::function<void()>*>(p));
            sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(),SCE_KERNEL_CPU_MASK_USER_1);
            (*job)();return nullptr;
        },run.get());
        pthread_attr_destroy(&attr);
        if(rc!=0)throw std::runtime_error("cannot start the asset reader thread");
        run.release();pthread_detach(thread);
    });
    const bool async_assets=asset_switch("vita-async-assets.txt");
    outrun::platform::retail_asset_set_background_synchronous(!async_assets);
    vr::vita_trace(async_assets?"r17: experimental async asset reads; bank budget 1.5 ms":"r17: queued particle state scopes; aligned race capture; audio core 2; fused FXAA");
    rt::GameData data;
    {std::uint32_t code=0;const char* phase=nullptr;
     const auto status=[](const std::string& line){std::printf("%s",line.c_str());};
     if(!rt::load_game_data(context,retail,retail_root,data,status,code,phase,error)){
        write_failure_log(code,phase,error.c_str());report_failure(pad,"The game data could not be loaded.",error);
        sceKernelExitProcess(int(code));return int(code);
     }}
    vr::vita_trace("game data loaded");
    rt::RuntimeBinding binding;
    binding.platform=outrun::ps5::make_runtime_platform(lifecycle);
    if(!rt::bind_runtime(diag,context,binding)){write_failure_log(6u,"mode-request");sceKernelExitProcess(6);return 6;}
    vr::VitaVideoBackend video(rt::home()+"/options.ini",g_options.height,g_options.frame_rate,g_options.widescreen,g_options.aa,vr::graphics_backend()==vr::GraphicsBackend::gxm);
    vr::set_display_frame_rate(video.current().frame_rate);
    if(!vr::vita_renderer_initialize(renderer,nullptr,error,&data.start_loading,nullptr,nullptr,nullptr)){
        write_failure_log(5u,"renderer",error.c_str());report_failure(pad,"The renderer could not start.",error);
        sceKernelExitProcess(5);return 5;
    }
    if(!rt::bind_frontend_timing(context.event_function36.frontend_sprites,data)||
       !vr::vita_renderer_attach_frontend_sprites(renderer,context.event_function36.frontend_sprites)){
        write_failure_log(5u,"frontend-instances","Invalid authored SUMO_FE timing");
        vr::vita_renderer_shutdown(renderer);sceKernelExitProcess(5);return 5;
    }
    vr::vita_trace("renderer ready");
    if(asset_switch("vita-frame-stats.txt"))vr::vita_renderer_capture_metrics(renderer,rt::home()+"/vita-frame-metrics.txt");
    VitaPresenter presenter(renderer,diag);
    diag.presenter=&presenter;active_renderer=&renderer;
    vr::vita_trace("presenter set");
    video.attach([&renderer](const outrun::enhancements::VideoSettings& s){vr::set_display_frame_rate(s.frame_rate);vr::vita_renderer_set_video(renderer,s.resolution.width,s.resolution.height,s.widescreen,s.antialiasing==outrun::enhancements::Antialiasing::Fxaa);});
#if defined(OR2_VITA_OPT)
    outrun::enhancements::set_video_backend(&video,"vita-opt");
#else
    outrun::enhancements::set_video_backend(&video,"vita");
#endif
#if defined(OR2_VITA_OPT)
    {   // vita/opt render worker: the PC renderer's commands on core 1
        auto& w=outrun::platform::render_worker_request();
        w.on=true;   // started here; GRAPHICS > RENDER CORE (render_worker) stops / restarts it live (renderer_present.inc)
        w.spawn=[](void (*entry)(void*),void* arg){
            static void (*e)(void*)=nullptr;static void* a=nullptr;e=entry;a=arg;
            pthread_attr_t attr;pthread_attr_init(&attr);pthread_attr_setstacksize(&attr,0x40000);
            static pthread_t thread;
            pthread_create(&thread,&attr,[](void*)->void*{
                sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(),SCE_KERNEL_CPU_MASK_USER_1);e(a);return nullptr;},nullptr);
            pthread_attr_destroy(&attr);};
    }
#endif
    if(auto* pc_device=vr::vita_renderer_pc_device(renderer)){
        vr::vita_trace("attach pc scene");
        rt::attach_pc_scene(diag,context,retail,*pc_device);
        vr::vita_trace("pc scene attached");
        vr::vita_renderer_set_pc_sprites(renderer,true);
        vr::vita_renderer_set_pc_text(renderer,true);
    }
    vr::vita_trace("open frontend");
    rt::FrontendSession fe;
    {const char* phase=nullptr;
     if(!rt::open_frontend(diag,context,retail,&data.fonts,fe,phase,error)){
        const bool text=std::string(phase)=="frontend-text";
        write_failure_log(text?5u:6u,phase,error.c_str());
        outrun::enhancements::set_video_backend(nullptr);video.attach({});vr::vita_renderer_shutdown(renderer);diag.presenter=nullptr;active_renderer=nullptr;
        report_failure(pad,"The frontend could not start.",error);
        sceKernelExitProcess(text?5:6);return text?5:6;
     }}
    vr::vita_trace("frontend open, runtime starts");
    (void)vr::vita_renderer_set_frontend_visible(renderer,false);
    const auto rc=outrun::platform::run_native_runtime(context,binding.services);
    vr::vita_trace("runtime ended");
    rt::close_frontend(diag,context,fe);
    const auto stats=vr::vita_renderer_stats(renderer);
    const auto pc_error=vr::vita_renderer_pc_error(renderer);
    const std::string pc_scene_summary=rt::pc_scene_summary(diag);
    diag.pc_scene.reset();
    outrun::enhancements::set_video_backend(nullptr);video.attach({});vr::vita_renderer_shutdown(renderer);diag.presenter=nullptr;active_renderer=nullptr;
    const char* result_log_path=nullptr;int result_log_error=0;
    std::FILE* result_log=open_result_log(result_log_path,result_log_error);
    result_printf(result_log,"OutRun2006-Vita\n\nruntime rc=%u frames=%u mode=%u renderer frames=%u failed=%u\n",
        rc,context.completed_frames,context.mode_state.current,stats.frames,unsigned(diag.render_failed));
    result_printf(result_log,"PC renderer device=%s callbacks=%u %s\n",pc_error.empty()?"ok":pc_error.c_str(),diag.pc_scene_callbacks,pc_scene_summary.c_str());
    vr::frame_profile_report(result_log);
    result_printf(result_log,"shared audio submitted=%llu stereo frames at 48000 Hz drops=%llu\n",
        (unsigned long long)audio.submitted_frames(),(unsigned long long)diag.audio_drops);
    if(result_log){std::fflush(result_log);std::fclose(result_log);}
    if(diag.render_failed&&!pc_error.empty())report_failure(pad,"The renderer stopped.",pc_error);
    application_shutdown();
    sceKernelExitProcess(rc==0u&&!diag.render_failed?0:3);
    return 0;
}
