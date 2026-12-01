#include "platform/gameplay_diagnostics.hpp"
#include "platform/pc_scene_services_fwd.hpp"
#include "platform/draw_workload_census.hpp"
// Nintendo Switch entry: libnx startup (console, SD card, pad, clocks,
// sockets), the deko3d renderer and audio output behind the shared game host
// (src/runtime/game_host.hpp), the player options and the result log.
#include "enhancements/arcade_models.hpp"   // arcade_set_worker_setup
#include "platform/pc_render_cpu_cache.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "platform/vehicle_model_draw.hpp"
#include "platform/performance_trials.hpp"
#include "system/dev_hooks.hpp"
#include "system/log_file.hpp"   // the single log, LOG FILE
#include "platform/render_worker.hpp"
#include "platform/render_capture.hpp"
#include "switch_async_log.hpp"
#include "switch_startup_trace.hpp"
#if !OR2_NATIVE_SCENE_SERVICES
#include "render/d3d9_command_batch.hpp"
#include "render/d3d9_state_packet.hpp"
#include "render/d3d9_compact_packets.hpp"
#endif
#include "render/d3d9_state_coalescer.hpp"
#include "render/d3d9_uniform_batch.hpp"
#include "pack_http.hpp"
#include <utility>
#include <atomic>
#include <algorithm>
#include <initializer_list>
#include <map>
#include "enhancements/vibration.hpp"
#include "enhancements/texture_packs.hpp"
#include "enhancements/hud_toggle.hpp"
#include "enhancements/pad_layout.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/sky_glow.hpp"
#include "enhancements/login_protect.hpp"
#if __has_include(<deko3d.h>)
#include "switch_render_options.hpp"
#include "switch_texture_format.hpp"
#include "render/typed_policy.hpp"
#define OR2_HAVE_SWITCH_RENDERER 1
#endif
#include "runtime/game_host.hpp"
#include "platform/bulk_fallback.hpp"
#include "platform/game_folder.hpp"
#include "platform/race_translated.hpp"
#include <memory>
#include <switch.h>
#include <unistd.h>   // chdir
#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)   // console live log only
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <unistd.h>
#endif
#include "driving/pc_driving.hpp"
#include "platform/embedded_exe_data.hpp"
#include "platform/frontend_preview_pack.hpp"
#include "platform/native_race_effects.hpp"   // scn-efc
#include "platform/sprite_2d_runtime.hpp"
#include "platform/race_hud_runtime.hpp"
#include "platform/pc_screen.hpp"
#include "enhancements/frame_rate.hpp"
#include "enhancements/performance_overlay.hpp"
#include "platform/race_ghosts_runtime.hpp"   // Time Attack ghosts
#include "platform/race_end_runtime.hpp"      // race end modes 19..35
#include "platform/race_course_passes.hpp"
#include "platform/pc_input_devices.hpp"
#include "system/title_movie.hpp"
#include "system/setup_screen.hpp"
#include "system/files.hpp"
// The first-launch screen draws into a libnx framebuffer (real console build only).
#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)&&__has_include(<deko3d.h>)
#define OR2_SETUP_FRAMEBUFFER 1
#endif
#include "platform/menu_audio.hpp"
#include "platform/pc_vehicle_control.hpp"
#include "platform/vehicle_pose_filter.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/race_manager.hpp"
#include "switch_clock.hpp"
#include "switch_network.hpp"
#include "switch_renderer.hpp"
#include "enhancements_switch.hpp"
#include "switch_audio.hpp"
#include "frame_profile.hpp"
#include "movie_clock.hpp"
#include <array>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstdint>
#include <string>

namespace {
namespace rt=outrun::runtime;
using rt::result_printf;using rt::write_failure_log;using rt::open_result_log;
std::atomic<int> g_remote_traversal{-1};
std::atomic<bool> g_remote_ui_status{false};
std::atomic<int> g_remote_audit{-1};
unsigned g_audit_mode=0;
// The shared pad layout is the libnx one.
static_assert(rt::PadA==HidNpadButton_A&&rt::PadB==HidNpadButton_B&&rt::PadX==HidNpadButton_X&&rt::PadY==HidNpadButton_Y&&
              rt::PadStickL==HidNpadButton_StickL&&rt::PadStickR==HidNpadButton_StickR&&rt::PadL==HidNpadButton_L&&rt::PadR==HidNpadButton_R&&
              rt::PadZL==HidNpadButton_ZL&&rt::PadZR==HidNpadButton_ZR&&rt::PadPlus==HidNpadButton_Plus&&rt::PadMinus==HidNpadButton_Minus&&
              rt::PadLeft==HidNpadButton_Left&&rt::PadUp==HidNpadButton_Up&&rt::PadRight==HidNpadButton_Right&&rt::PadDown==HidNpadButton_Down,
              "PadButton follows HidNpadButton");

// The deko3d renderer as the game host's presenter.
class SwitchPresenter final : public rt::Presenter {
public:
    explicit SwitchPresenter(outrun::switch_runtime::SwitchRenderer& r):r_(r){}
    bool set_start_loading_scene(std::uint32_t scene)override{return outrun::switch_runtime::switch_renderer_set_start_loading_scene(r_,scene);}
    bool set_start_loading_visible(bool v)override{return outrun::switch_runtime::switch_renderer_set_start_loading_visible(r_,v);}
    bool set_frontend_visible(bool v)override{return outrun::switch_runtime::switch_renderer_set_frontend_visible(r_,v);}
    bool set_frontend_glyphs(const std::vector<outrun::platform::FrontendGlyph>& g)override{return outrun::switch_runtime::switch_renderer_set_frontend_glyphs(r_,g);}
    bool set_frontend_images(const std::vector<outrun::platform::FrontendListImage>& i)override{return outrun::switch_runtime::switch_renderer_set_frontend_images(r_,i);}
    bool set_frontend_icons(const std::vector<outrun::platform::FrontendWindowIcon>& i)override{return outrun::switch_runtime::switch_renderer_set_frontend_icons(r_,i);}
    bool set_frontend_token(std::uint32_t t)override{return outrun::switch_runtime::switch_renderer_set_frontend_token(r_,t);}
    bool set_frontend_overlay(std::uint32_t t,float f)override{return outrun::switch_runtime::switch_renderer_set_frontend_overlay(r_,t,f);}
    bool set_frontend_game_backdrop(bool v)override{return outrun::switch_runtime::switch_renderer_set_frontend_game_backdrop(r_,v);}
    bool set_movie_frame(const std::uint8_t* rgba,std::uint32_t w,std::uint32_t h)override{return outrun::switch_runtime::switch_renderer_set_movie_frame(r_,rgba,w,h);}
    bool set_pc_scene(std::function<void()> scene)override{return outrun::switch_runtime::switch_renderer_set_pc_scene(r_,std::move(scene));}
    bool draw()override{return outrun::switch_runtime::switch_renderer_draw(r_);}
    bool frontend_animation_complete()const override{return outrun::switch_runtime::switch_renderer_stats(r_).frontend_animation_complete;}
    void scene_to_frame()override{outrun::switch_runtime::switch_renderer_scene_to_frame(r_);}
    void cycle_pc_diagnostic()override{outrun::switch_runtime::switch_renderer_cycle_pc_diag(r_);}
    void disable_pc_specialised_shaders()override{outrun::switch_runtime::switch_renderer_disable_pc_spec();}
private:
    outrun::switch_runtime::SwitchRenderer& r_;
};
// audout as the game host's audio output.
class SwitchAudioOutput final : public rt::AudioOutput {
public:
    bool open(std::string& e)override{return audio_.open(e);}
    bool submit(const std::vector<std::int16_t>& pcm,std::string& e)override{return audio_.submit(pcm,e);}
    void close()override{audio_.close();}
    std::uint64_t submitted_frames()const override{return audio_.submitted_frames();}
    std::size_t queued_frames()const override{return audio_.queued_frames();}
private:
    outrun::switch_runtime::SwitchAudio audio_;
};

// Player options: options.ini in the launch folder (written with the defaults
// on first run). Every graphics/performance choice that the PC game does not
// have is optional and off by default except the PC's own car reflections.
//   reflections=1          car reflection cube (414340), as on PC
//   widescreen=0           start in 4:3; change aspect in the video settings
//   aspect=21:9            4:3, 16:9, 21:9 or 32:9 (the last two letterboxed in the 16:9 frame)
//   antialiasing=off       3D scene antialiasing: off, msaa2 or fxaa (0 / 2 = the PC's DX/ANTIALIASING; msaa4 / 4 read as msaa2)
//   handheld_scale=100     3D render resolution in handheld, percent (50..100)
//   docked_scale=100       same, docked
//   (widescreen, antialiasing and the scales are also set in Options > Settings)
//   gpu_handheld_mhz=384   handheld profile; legacy 0 uses 384; explicit 307 / 460 remain ini overrides
//   gpu_docked_mhz=0       0 = system clock; 307, 384, 460 or 768
//   cpu_mhz=0              0 = system clock; 1020, 1224 or 1785
//   pc_input=1             race controls through the PC DirectInput layer (406FA0,
//                          remappable in Options > Controls > Configuration); 0 = the
//                          earlier direct Switch mapping
struct Options {
    bool reflections{true},widescreen{false},pc_input{true};outrun::enhancements::Antialiasing aa{};
    outrun::enhancements::WideAspect wide{};bool aspect_set{};   // aspect=21:9 / 32:9 (letterboxed); aspect= wins over widescreen=
    unsigned handheld_scale{100},docked_scale{100},gpu_handheld{outrun::switch_runtime::DefaultHandheldGpuMhz},gpu_docked{0},cpu{0};
} g_options;
const char* const OptionsDefault=
    "# OutRun 2006 NX options (edit and restart)\n"
    "reflections=1\nwidescreen=0\nantialiasing=0\nhandheld_scale=100\ndocked_scale=100\n"
    "# clocks in MHz; handheld defaults to 384, other 0 values use the system default\ngpu_handheld_mhz=384\ngpu_docked_mhz=0\ncpu_mhz=0\n";
unsigned pick(unsigned v,std::initializer_list<unsigned> allowed){for(auto a:allowed)if(v==a)return v;return 0u;}
void load_options(){
#if !OR2_ENHANCEMENTS
    // The original game (OR2_ENHANCEMENTS=OFF): no options.ini; the console display at 4:3.
    g_options.widescreen=false;g_options.gpu_handheld=0;return;
#endif
    const std::string path=rt::home()+"/options.ini";
    std::FILE* f=std::fopen(path.c_str(),"rb");
    if(!f){if(std::FILE* w=std::fopen(path.c_str(),"wb")){std::fputs(OptionsDefault,w);std::fclose(w);}return;}
    char line[256];
    while(std::fgets(line,sizeof line,f)){
        std::string l(line);while(!l.empty()&&(l.back()==10||l.back()==13||l.back()==32))l.pop_back();
        const auto eq=l.find('=');if(l.empty()||l[0]=='#'||eq==std::string::npos)continue;
        const std::string k=l.substr(0,eq);const unsigned v=unsigned(std::strtoul(l.c_str()+eq+1,nullptr,10));
        if(k=="reflections")g_options.reflections=v!=0;
        else if(k=="widescreen"){if(!g_options.aspect_set)g_options.widescreen=v!=0;}   // an aspect= key wins in any order
        else if(k=="aspect"){outrun::enhancements::VideoSettings a;if(outrun::enhancements::parse_aspect(l.substr(eq+1),a)){g_options.widescreen=a.widescreen;g_options.wide=a.wide;g_options.aspect_set=true;}}
        else if(k=="antialiasing")outrun::enhancements::parse_antialiasing(l.substr(eq+1),g_options.aa);
        else if(k=="handheld_scale")g_options.handheld_scale=std::clamp(v,50u,100u);
        else if(k=="docked_scale")g_options.docked_scale=std::clamp(v,50u,100u);
        else if(k=="gpu_handheld_mhz")g_options.gpu_handheld=outrun::switch_runtime::configured_handheld_gpu(v);
        else if(k=="gpu_docked_mhz")g_options.gpu_docked=pick(v,{307,384,460,768});
#ifdef OR2_HAVE_SWITCH_RENDERER
        else if(k=="state_cache")outrun::switch_runtime::g_pc_state_cache=v!=0;   // device state caches (bisect / safety)
        else if(k=="car_shadows")outrun::platform::g_pc_car_shadows=v!=0;   // car stencil shadow volumes (bisect)
        else if(k=="decompress_textures")outrun::switch_runtime::g_pc_decompress_bc=v!=0;   // BC textures uploaded as RGBA8 (bisect)
        else if(k=="render_thread")outrun::switch_runtime::g_render_thread=v!=0;   // D3D9 encoding on core 1 (bisect / safety)
        else if(k=="pipelined_present")outrun::switch_runtime::g_pipelined_present=v!=0;   // race frame end + present on core 1 (bisect / safety)
        else if(k=="render_worker")outrun::switch_runtime::g_render_worker=v!=0;   // PC renderer traversal on core 2 (development A/B)
        else if(k=="gpu_phases")outrun::switch_runtime::g_gpu_phases=v!=0;   // GPU time per frame phase in the live log (development)
        else if(k=="specialised_shaders"&&v==0)outrun::switch_runtime::switch_renderer_disable_pc_spec();   // uber shaders only (bisect)
#endif
        else if(k=="cpu_mhz")g_options.cpu=pick(v,{1020,1224,1785});
        else if(k=="pc_input")g_options.pc_input=v!=0;
    }
    std::fclose(f);
    if(!g_options.reflections)rt::cube_disabled()=true;
    outrun::switch_runtime::g_widescreen=g_options.widescreen;outrun::switch_runtime::g_wide_aspect=g_options.wide;
    if(g_options.aa==outrun::enhancements::Antialiasing::Msaa4x)g_options.aa=outrun::enhancements::Antialiasing::Msaa2x;   // no MSAA 4x on the Switch
    outrun::switch_runtime::g_msaa_samples=g_options.aa==outrun::enhancements::Antialiasing::Msaa2x?2u:0u;
    outrun::switch_runtime::g_aa_mode=unsigned(g_options.aa);   // 0 off, 1 / 2 MSAA 2x / 4x, 3 FXAA
}
// Save both native performance profiles before applying any user clock override.
// Reapply the destination profile on dock/undock: a zero clock means system,
// not "leave the previous mode's override active".
struct Clocks {
    bool open{},docked{},known{},apm_open{};unsigned confirmation{};
    ClkrstSession gpu{},cpu{};u32 gpu0{},cpu0{},profiles[2]{},performance_mode{~0u};
    bool init(){
        if(open)return true;
        if(!hosversionAtLeast(8,0,0)||R_FAILED(clkrstInitialize()))return false;
        if(R_FAILED(clkrstOpenSession(&gpu,PcvModuleId_GPU,3))){clkrstExit();return false;}
        if(R_FAILED(clkrstOpenSession(&cpu,PcvModuleId_CpuBus,3))){clkrstCloseSession(&gpu);clkrstExit();return false;}
        clkrstGetClockRate(&gpu,&gpu0);clkrstGetClockRate(&cpu,&cpu0);open=true;
        apm_open=R_SUCCEEDED(apmInitialize());
        if(apm_open)for(unsigned i=0;i<2;++i){
            if(R_FAILED(apmGetPerformanceConfiguration(ApmPerformanceMode(i),&profiles[i])))profiles[i]=0;
        }
        return true;
    }
    bool system_profile(bool mode){
        if(!apm_open||!profiles[mode?1:0])return false;
        const Result rc=apmSetPerformanceConfiguration(mode?ApmPerformanceMode_Boost:ApmPerformanceMode_Normal,profiles[mode?1:0]);
        if(R_FAILED(rc))std::printf("[clocks] system profile failed: %08x\n",unsigned(rc));
        return R_SUCCEEDED(rc);
    }
    void apply(bool now_docked,bool force=false){
        // Operation-mode and performance-mode notifications need not arrive in
        // the same frame. The later performance change must reapply overrides.
        const u32 now_performance=u32(appletGetPerformanceMode());
        if(known&&now_docked==docked&&now_performance==performance_mode&&!force){
            if(confirmation&&!--confirmation){
                u32 g{},c{};read(g,c);
                std::printf("[clocks settled] %s CPU=%u GPU=%u MHz\n",docked?"docked":"handheld",c/1000000u,g/1000000u);
            }
            return;
        }
        if(!init())return;
        const bool restore=known;
        known=true;docked=now_docked;performance_mode=now_performance;confirmation=30;
        if(restore)system_profile(docked);
        const unsigned g=docked?g_options.gpu_docked:g_options.gpu_handheld;
        const u32 hz=g==307?307200000u:g==460?460800000u:g*1000000u;
        if(g)clkrstSetClockRate(&gpu,hz);
        if(g_options.cpu)clkrstSetClockRate(&cpu,g_options.cpu*1000000u);
        u32 actual_gpu{},actual_cpu{};
        read(actual_gpu,actual_cpu);
        std::printf("[clocks] %s CPU=%u GPU=%u MHz requested=%u/%u profiles=%08x/%08x\n",
            docked?"docked":"handheld",actual_cpu/1000000u,actual_gpu/1000000u,
            g_options.cpu,g,profiles[0],profiles[1]);
    }
    bool read(u32& g,u32& c){
        return init()&&R_SUCCEEDED(clkrstGetClockRate(&gpu,&g))&&R_SUCCEEDED(clkrstGetClockRate(&cpu,&c));
    }
    void restore(){
        if(!open)return;
        // The current native profile may differ from the one active at launch.
        if(!system_profile(appletGetOperationMode()==AppletOperationMode_Console)){
            clkrstSetClockRate(&gpu,gpu0);clkrstSetClockRate(&cpu,cpu0);
        }
        clkrstCloseSession(&gpu);clkrstCloseSession(&cpu);clkrstExit();open=false;
        if(apm_open){apmExit();apm_open=false;}
    }
} g_clocks;
void restore_clocks(){g_clocks.restore();}
// Controller vibration (enhancements/vibration.hpp): the handheld Joy-Con pair and player 1's
// pad (Pro Controller or Joy-Con pair), HD Rumble: the left actuator plays the large motor's
// frame, the right one the small motor's, two bands each (hd_vibration_frames). send (the
// motor speeds: large at 160 Hz, small at 320 Hz on both) is the fallback without HD frames.
struct Vibration {
    bool ready{};HidVibrationDeviceHandle handheld[2]{},full[2]{},dual[2]{};
    void init(){
        if(ready)return;
        ready=true;
        // two handles per style: [0] the left actuator, [1] the right one
        hidInitializeVibrationDevices(handheld,2,HidNpadIdType_Handheld,HidNpadStyleTag_NpadHandheld);
        hidInitializeVibrationDevices(full,2,HidNpadIdType_No1,HidNpadStyleTag_NpadFullKey);
        hidInitializeVibrationDevices(dual,2,HidNpadIdType_No1,HidNpadStyleTag_NpadJoyDual);
    }
    void send_values(const HidVibrationValue (&v)[2]){
        rt::ProfileScope prof(rt::profile_key(rt::ProfileRenderer,0,rt::ProfVibration));   // (timed: the stutter log's "vibration")
        hidSendVibrationValues(handheld,v,2);hidSendVibrationValues(full,v,2);hidSendVibrationValues(dual,v,2);
    }
    void send(float low,float high){
        init();
        HidVibrationValue v[2];
        for(auto& e:v){e.amp_low=low;e.freq_low=160.f;e.amp_high=high;e.freq_high=320.f;}
        send_values(v);
    }
    void send_hd(const outrun::enhancements::HdVibration& hd){
        init();
        auto value=[](const outrun::enhancements::HdVibrationFrame& f){
            HidVibrationValue e;e.amp_low=f.amp_low;e.freq_low=f.freq_low;e.amp_high=f.amp_high;e.freq_high=f.freq_high;return e;};
        const HidVibrationValue v[2]{value(hd.left),value(hd.right)};
        send_values(v);
    }
} g_vibration;
void stop_vibration(){outrun::enhancements::vibration_stop();outrun::enhancements::set_hd_vibration_output({});outrun::enhancements::set_vibration_output({});}
#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)
// The helper threads on .bss stacks still running at a player's exit (the render worker, the asset
// reader). threadCreate maps such a stack into the stack region, which locks its .bss pages until
// threadClose: hbl then cannot unmap the NRO's .data/.bss and breaks (2347-0026, 2026-11-03).
// Stopped and closed before _Exit; the audio and music threads are joined by their own stop.
Thread* g_render_worker_thread=nullptr;
Thread* g_asset_reader_thread=nullptr;
Thread* g_live_log_thread=nullptr;
// Exit diagnosis (the Homebrew loader's 2001-0106 after a replay's exit, 2026-11-21): the .bss-stack
// threads still open when the game leaves (their stack mirror keeps the image mapped).
std::atomic<int> g_music_threads_open{0},g_audio_threads_open{0};
std::atomic<bool> g_live_log_stop{false};
bool g_setsys_open=false;   // set:sys, open from the start to the exit (main)
void close_bss_stack_threads(){
    outrun::enhancements::performance_core_sampling_shutdown();
    if(g_live_log_thread){g_live_log_stop.store(true,std::memory_order_release);threadWaitForExit(g_live_log_thread);threadClose(g_live_log_thread);g_live_log_thread=nullptr;}
    if(g_render_worker_thread){outrun::platform::render_worker_stop();threadWaitForExit(g_render_worker_thread);threadClose(g_render_worker_thread);g_render_worker_thread=nullptr;}
    // Always: it also joins the read-ahead worker (a std::thread), which runs without the background
    // reader too (a replay's synchronous loads). Left waiting, it kept the image in use and the Homebrew
    // loader failed to unmap it after the exit (2001-0106, 2026-11-21).
    outrun::platform::retail_asset_background_stop();
    if(g_asset_reader_thread){threadWaitForExit(g_asset_reader_thread);threadClose(g_asset_reader_thread);g_asset_reader_thread=nullptr;}
}
#endif
// Per frame: operation mode -> render scale and clock profile.
unsigned g_scale_override=0;   // left stick click: 100 / 90 / ... / 50 %, 0 = options.ini
void apply_performance_options(){
    const bool docked=appletGetOperationMode()==AppletOperationMode_Console;
    unsigned scale=g_scale_override?g_scale_override:docked?g_options.docked_scale:g_options.handheld_scale;
    outrun::switch_runtime::g_render_scale_percent=scale;
    g_clocks.apply(docked);
}
// Performance overlay (Minus) and the toast shown after a video setting
// changes (LS / RS): text drawn by the 2D flush (pc_screen.hpp).
struct Overlay {
    bool on{};std::uint64_t last{},sum_dt{},sum_wait{},sum_gpu_ns{};double sum_cpu_ms{};unsigned n{},toast_frames{};
    unsigned reports{};std::string stats,toast;
} g_overlay;
struct FxaaTuningPanel {bool open{},previous_overlay{};unsigned selected{};double gpu_ms{},cpu_ms{};} g_fxaa_tuning;
const char* aa_name(unsigned m){
    if(m!=3u)return m==1u?"MSAA2x":m==2u?"MSAA4x":"noAA";
    if(outrun::switch_runtime::g_post_aa_mode==1u)return "SMAA 1x";
    if(outrun::switch_runtime::g_post_aa_mode==2u)return "CMAA2";
    return outrun::switch_runtime::g_fxaa_quality_preset==2u?"FXAA Console":
        outrun::switch_runtime::g_fxaa_quality_preset==1u?"FXAA Tight":
        outrun::switch_runtime::g_fxaa_quality_preset==10u?"FXAA Q10":
        outrun::switch_runtime::g_fxaa_quality_preset==12u?"FXAA Q12":
        outrun::platform::g_fxaa_early_exit?"FXAA Early":"FXAA Original";
}
std::string video_settings(){
    char t[96];std::snprintf(t,sizeof t,"%s %ux%u %u%% %s %s",appletGetOperationMode()==AppletOperationMode_Console?"Dock":"Handheld",
        outrun::switch_runtime::g_scene_render_width,outrun::switch_runtime::g_scene_render_height,outrun::switch_runtime::g_render_scale_percent,
        aa_name(outrun::switch_runtime::g_aa_mode),outrun::switch_runtime::g_widescreen?"16:9":"4:3");return t;}
void overlay_frame(const rt::GameHost& s,const outrun::switch_runtime::SwitchRenderer* renderer){
    auto& o=g_overlay;
    if(const int result=outrun::platform::take_render_capture_result()){
        o.toast=result>0?"Capture saved in captures":"Capture failed";o.toast_frames=120;
    }
    const bool core_probe=OR2_ENV_ON("OR2_CORE_SAMPLER_PROBE");
    outrun::enhancements::performance_core_sampling(o.on||g_audit_mode!=0u||core_probe);
    const std::uint64_t now=OR2_PROFILE_TICK(),freq=OR2_PROFILE_FREQ();
    const auto wait=rt::frame_wait_ticks();rt::frame_wait_ticks()=0;
    if(o.last&&now>o.last){
        const double history_frame=double(now-o.last)*1000.0/double(freq);
        const double history_wait=double(std::min(wait,now-o.last))*1000.0/double(freq);
        if(rt::g_quit_if_slow_frames){   // switch_flags.txt quit_if_slow=N (unattended test runs)
            static unsigned slow=0;slow=history_frame>150.0?slow+1u:0u;
            if(slow>=rt::g_quit_if_slow_frames&&!rt::g_quit_slow_requested){
                rt::g_quit_slow_requested=true;std::printf("[switch flags] quit_if_slow: %u frames over 150 ms in a row, quitting\n",slow);}
        }
        o.sum_cpu_ms+=outrun::enhancements::performance_overlay_sample(history_frame,history_frame-history_wait,
            renderer?double(outrun::switch_runtime::switch_renderer_stats(*renderer).last_gpu_ns)/1e6:0.0,history_wait,outrun::enhancements::display_rate());
        o.sum_dt+=now-o.last;o.sum_wait+=std::min(wait,now-o.last);++o.n;
        if(renderer)o.sum_gpu_ns+=outrun::switch_runtime::switch_renderer_stats(*renderer).last_gpu_ns;
    }
    o.last=now;
    if(o.n>=20u){
        const double frame_ms=double(o.sum_dt)*1000.0/double(freq)/o.n;
        const double cpu_ms=o.sum_cpu_ms/o.n;
        const double gpu_ms=double(o.sum_gpu_ns)/1e6/o.n;
        g_fxaa_tuning.gpu_ms=gpu_ms;g_fxaa_tuning.cpu_ms=cpu_ms;
        u32 gpu_hz{},cpu_hz{};const bool clocks=g_clocks.read(gpu_hz,cpu_hz);
        char t[512];
        std::snprintf(t,sizeof t,"FPS %.1f %.1fms\nCPU %.1fms %.0f%%\nGPU %.1fms %.0f%%\n",
            frame_ms>0?1000.0/frame_ms:0.0,frame_ms,cpu_ms,frame_ms>0?cpu_ms*100.0/frame_ms:0.0,gpu_ms,frame_ms>0?gpu_ms*100.0/frame_ms:0.0);
        o.stats=t;
        if(clocks&&gpu_hz&&cpu_hz){std::snprintf(t,sizeof t,"CLK %u/%u MHz\n",unsigned(cpu_hz/1000000u),unsigned(gpu_hz/1000000u));o.stats+=t;}
        std::snprintf(t,sizeof t,"SND %ums skip %llu\n",unsigned((s.audio_output?s.audio_output->queued_frames():0u)/48u),(unsigned long long)s.audio_drops);
        o.stats+=t;
        if(rt::frame_profile_hitches()&&++o.reports%15u==0u){
            std::printf("[performance] %s CPU-thread=%.2f GPU=%.2f frame=%.2f ms clocks=%u/%u MHz\n",
                appletGetOperationMode()==AppletOperationMode_Console?"docked":"handheld",cpu_ms,gpu_ms,frame_ms,cpu_hz/1000000u,gpu_hz/1000000u);
            const auto cores=outrun::enhancements::performance_history().summary();
            std::printf("[performance cores] valid-mask=%u busy=%.1f/%.1f/%.1f; latest existing polled samples\n",
                cores.core_mask,cores.core_percent[0],cores.core_percent[1],cores.core_percent[2]);
            const auto low=s.audio_queue_low.exchange(~0u,std::memory_order_relaxed);
            std::printf("[performance audio] queue-min=%.1f ms empty-pumps=%llu latency-cap-drops=%llu\n",
                low==~0u?-1.0:double(low)/48.0,(unsigned long long)s.audio_queue_empty.exchange(0,std::memory_order_relaxed),(unsigned long long)s.audio_drops);
        }
        if(g_fxaa_tuning.open){
            static unsigned windows=0;
            if(++windows%15u==0u)std::printf("[AA timing] mode=%s fxaa-subpix=%.2f fxaa-edge=%.4f fxaa-dark=%.4f GPU=%.3f CPU=%.3f frame=%.3f ms render=%ux%u scale=%u clocks=%u/%u MHz\n",
                aa_name(outrun::switch_runtime::g_aa_mode),double(outrun::switch_runtime::g_fxaa_quality_subpix),
                double(outrun::switch_runtime::g_fxaa_edge_threshold),double(outrun::switch_runtime::g_fxaa_dark_threshold),gpu_ms,cpu_ms,frame_ms,
                outrun::switch_runtime::g_scene_render_width,outrun::switch_runtime::g_scene_render_height,outrun::switch_runtime::g_render_scale_percent,
                cpu_hz/1000000u,gpu_hz/1000000u);
        }
        o.sum_dt=o.sum_wait=o.sum_gpu_ns=0;o.sum_cpu_ms=0;o.n=0;

    }
    std::string text;
    if(g_fxaa_tuning.open){
        namespace sw=outrun::switch_runtime;
        char value[64]{},panel[256]{};
        switch(g_fxaa_tuning.selected){
        case 0:std::snprintf(value,sizeof value,"Preset: %s",aa_name(sw::g_aa_mode));break;
        case 1:
            if(sw::g_post_aa_mode)std::snprintf(value,sizeof value,"Subpixel: FXAA only");
            else if(sw::g_fxaa_quality_preset>=10u)std::snprintf(value,sizeof value,"Subpixel: %.2f",double(sw::g_fxaa_quality_subpix));
            else std::snprintf(value,sizeof value,"Subpixel: Quality only");
            break;
        case 2:if(sw::g_post_aa_mode)std::snprintf(value,sizeof value,"Contrast: FXAA only");else std::snprintf(value,sizeof value,"Edge contrast: %.4f",double(sw::g_fxaa_edge_threshold));break;
        case 3:if(sw::g_post_aa_mode)std::snprintf(value,sizeof value,"Dark cutoff: FXAA only");else std::snprintf(value,sizeof value,"Dark cutoff: %.4f",double(sw::g_fxaa_dark_threshold));break;
        }
        // Four text rows reuse the compact overlay's existing font and batches.
        // Its normal graph/history layout is untouched.
        std::snprintf(panel,sizeof panel,"%s TUNING\nGPU %.2fms CPU %.2fms\n<> %s ^v\nD-pad edit  X reset  B close",
            aa_name(sw::g_aa_mode),g_fxaa_tuning.gpu_ms,g_fxaa_tuning.cpu_ms,value);
        if(g_fxaa_tuning.gpu_ms<=0.0)std::snprintf(panel,sizeof panel,"%s TUNING\nGPU timing pending\n<> %s ^v\nD-pad edit  X reset  B close",aa_name(sw::g_aa_mode),value);
        text=panel;
    }
    else if(o.on)text=o.stats+video_settings();
    else if(o.toast_frames){--o.toast_frames;text=o.toast;}
    outrun::platform::g_pc_overlay_text=text;
}
void toast(const std::string& t){g_overlay.toast=t;g_overlay.toast_frames=120;}
// Handle the tuning panel before game input mapping, consuming only its keys.
// Pause the race first for a fixed view; Plus and driving controls remain free.
std::uint64_t fxaa_tuning_input(outrun::switch_runtime::SwitchRenderer* renderer,std::uint64_t held,std::uint64_t down){
    namespace sw=outrun::switch_runtime;
    constexpr std::uint64_t chord=HidNpadButton_ZL|HidNpadButton_Minus;
    const bool toggle=(held&chord)==chord&&(down&chord)!=0u;
    if(!toggle&&!g_fxaa_tuning.open)return 0u;
    constexpr std::uint64_t consumed=chord|HidNpadButton_Left|HidNpadButton_Right|HidNpadButton_Up|HidNpadButton_Down|
        HidNpadButton_X|HidNpadButton_B|HidNpadButton_StickL|HidNpadButton_StickR;
    if(toggle){
        if(!g_fxaa_tuning.open){g_fxaa_tuning.previous_overlay=g_overlay.on;g_overlay.on=true;g_fxaa_tuning.open=true;}
        else{g_fxaa_tuning.open=false;g_overlay.on=g_fxaa_tuning.previous_overlay;}
        return consumed;
    }
    if(down&HidNpadButton_B){g_fxaa_tuning.open=false;g_overlay.on=g_fxaa_tuning.previous_overlay;return consumed;}
    if(down&HidNpadButton_Left)g_fxaa_tuning.selected=(g_fxaa_tuning.selected+3u)%4u;
    else if(down&HidNpadButton_Right)g_fxaa_tuning.selected=(g_fxaa_tuning.selected+1u)%4u;
    const int direction=(down&HidNpadButton_Up)?1:(down&HidNpadButton_Down)?-1:0;
    if(direction||(down&HidNpadButton_X)){
        unsigned preset=sw::g_fxaa_quality_preset;
        unsigned post=sw::g_post_aa_mode;
        bool fxaa=sw::g_aa_mode==3u;
        float subpix=sw::g_fxaa_quality_subpix,edge=sw::g_fxaa_edge_threshold,dark=sw::g_fxaa_dark_threshold;
        auto step=[direction](float current,const auto& choices){
            unsigned closest=0;float distance=std::abs(current-choices[0]);
            for(unsigned i=1;i<choices.size();++i)if(const float d=std::abs(current-choices[i]);d<distance){closest=i;distance=d;}
            return choices[std::clamp(int(closest)+direction,0,int(choices.size())-1)];
        };
        if(down&HidNpadButton_X){preset=post=0;subpix=0.5f;edge=0.125f;dark=0.0312f;fxaa=true;}
        else switch(g_fxaa_tuning.selected){
        case 0:{
            constexpr unsigned presets[]{0u,0u,2u,10u,12u,0u,0u},posts[]{0u,0u,0u,0u,0u,1u,2u};
            const int index=!fxaa?0:post==2u?6:post==1u?5:preset==12u?4:preset==10u?3:preset==2u?2:1;
            const int next=std::clamp(index+direction,0,6);preset=presets[next];post=posts[next];fxaa=next!=0;break;
        }
        case 1:if(post)return consumed;if(preset>=10u)subpix=step(subpix,std::array<float,5>{0.f,0.25f,0.5f,0.75f,1.f});break;
        case 2:if(post)return consumed;edge=step(edge,std::array<float,5>{0.063f,0.125f,0.166f,0.25f,0.333f});break;
        case 3:if(post)return consumed;dark=step(dark,std::array<float,5>{0.0078f,0.0156f,0.0312f,0.0625f,0.0833f});break;
        }
        if(renderer&&(post?sw::switch_renderer_set_post_aa(*renderer,post):sw::switch_renderer_set_fxaa_quality(*renderer,preset,subpix,edge,dark))){
            sw::g_aa_mode=fxaa?3u:0u;if(!preset)outrun::platform::g_fxaa_early_exit=true;
            g_overlay.last=g_overlay.sum_dt=g_overlay.sum_wait=g_overlay.sum_gpu_ns=0;g_overlay.sum_cpu_ms=0;g_overlay.n=0;
            g_fxaa_tuning.gpu_ms=g_fxaa_tuning.cpu_ms=0;
        }else std::printf("[AA trial] selection rejected; requested shaders unavailable\n");
    }
    return consumed;
}
// Switch platform shortcuts: Minus overlay, Minus + X capture,
// LS render scale, RS antialiasing, ZL + RS toggles FXAA Early/Console.
// Y belongs to the game's camera controls;
// aspect changes are owned by the video settings.
void platform_keys(rt::GameHost& s,outrun::switch_runtime::SwitchRenderer* renderer,std::uint64_t held,std::uint64_t down){
#if OR2_GAMEPLAY_DIAGNOSTICS
    constexpr std::uint64_t recovery=HidNpadButton_Minus|HidNpadButton_StickL|HidNpadButton_StickR;
    if((held&recovery)==recovery&&(down&recovery)){
        outrun::platform::gameplay_diag::preset(0);g_overlay.on=true;
        std::printf("[gameplay diagnostic] recovery chord: All on and control UI restored\n");return;
    }
    // Reserve Minus + sticks for recovery; do not alter scale/AA while the
    // chord is being assembled across input samples.
    if((held&HidNpadButton_Minus)&&(down&(HidNpadButton_StickL|HidNpadButton_StickR)))return;
#endif

    if((held&HidNpadButton_ZL)&&(down&HidNpadButton_StickR)&&!(held&HidNpadButton_Minus)){
        const auto current=outrun::switch_runtime::g_fxaa_quality_preset;
        const unsigned next=current==2u?0u:2u;
        if(renderer&&outrun::switch_runtime::switch_renderer_set_fxaa_quality(*renderer,next,outrun::switch_runtime::g_fxaa_quality_subpix,
            outrun::switch_runtime::g_fxaa_edge_threshold,outrun::switch_runtime::g_fxaa_dark_threshold)){
            outrun::switch_runtime::g_aa_mode=3u;
            if(!next)outrun::platform::g_fxaa_early_exit=true;
            toast(video_settings());
        }else toast("FXAA trial unavailable");
        down&=~std::uint64_t(HidNpadButton_StickR);
    }
    const bool capture=((held&HidNpadButton_Minus)&&(down&HidNpadButton_X))||((held&HidNpadButton_X)&&(down&HidNpadButton_Minus));
    if(capture){outrun::platform::request_render_capture();toast("Capturing frame");}
    else if((down&HidNpadButton_Minus)!=0u)g_overlay.on=!g_overlay.on;
#ifdef OR2_HAVE_SWITCH_RENDERER
    if((down&HidNpadButton_Y)!=0u&&(held&HidNpadButton_X)!=0u){   // X + Y: particle shader mode (measurement)
        auto& m=outrun::switch_runtime::g_pc_particle_mode;m=(m+1u)%3u;
        char t[32];std::snprintf(t,sizeof t,"particle mode %u",m);toast(t);down&=~std::uint64_t(HidNpadButton_Y);
    }
#endif
    if((down&HidNpadButton_StickL)!=0u){   // LS: render scale 100 -> 90 -> ... -> 50 -> 100 %
        const unsigned cur=outrun::switch_runtime::g_render_scale_percent;
        g_scale_override=cur<=50u?100u:std::max(50u,(cur-1u)/10u*10u);
        outrun::switch_runtime::g_render_scale_percent=g_scale_override;toast(video_settings());
    }
    if((down&HidNpadButton_StickR)!=0u){   // RS: antialiasing off -> FXAA -> MSAA 2x (g_aa_mode 0, 3, 1); no MSAA 4x on the Switch
        auto& m=outrun::switch_runtime::g_aa_mode;constexpr unsigned next[outrun::switch_runtime::AaModeCount]{3u,0u,0u,1u};
        m=m<outrun::switch_runtime::AaModeCount?next[m]:0u;
        if(m==3u&&renderer&&!outrun::switch_runtime::switch_renderer_stats(*renderer).fxaa_available)m=1u;
        toast(video_settings());
    }
    s.widescreen=outrun::switch_runtime::g_widescreen;
}

bool find_retail_root(outrun::platform::RetailAssetStore& store,std::string& used,std::string& error){
    // The Steam game in pc/ beside the NRO, or beside it in older installs (platform/game_folder.hpp).
    used=outrun::platform::game_data_folder(rt::home());
    if(used.empty()){error="OutRun 2006 game files not found in "+rt::home()+"/pc";return false;}
    return outrun::platform::retail_asset_store_open(store,used,&error);
}

#if defined(OR2_SETUP_FRAMEBUFFER)
// First-launch screen: the setup pixels go to a plain framebuffer while the
// text console is closed; close() gives the console back.
struct SetupDisplay {
    Framebuffer fb{};bool open=false;
    void show(const outrun::platform::SetupScreen& screen){
        if(!open){
            if(R_FAILED(framebufferCreate(&fb,nwindowGetDefault(),screen.width(),screen.height(),PIXEL_FORMAT_RGBA_8888,2)))return;
            framebufferMakeLinear(&fb);open=true;
        }
        u32 stride=0;auto* out=static_cast<std::uint8_t*>(framebufferBegin(&fb,&stride));
        for(int y=0;y<screen.height();++y)std::memcpy(out+std::size_t(y)*stride,screen.pixels()+std::size_t(y)*screen.width(),std::size_t(screen.width())*4u);
        framebufferEnd(&fb);
    }
    void close(){if(open){framebufferClose(&fb);open=false;}}
};
#endif

void wait_for_plus(PadState& pad){
    bool released=false;
    while(appletMainLoop()){
        padUpdate(&pad);
        const auto held=padGetButtons(&pad);
        if((held&HidNpadButton_Plus)==0u)released=true;
        if(released&&(padGetButtonsDown(&pad)&HidNpadButton_Plus)!=0u)break;
        consoleUpdate(nullptr);
        svcSleepThread(10000000ll);
    }
}
}

// The text console (black screen) only for the error screens (2026-11-02: no black screen at a
// normal start); the first-launch setup has its own framebuffer screen.
bool g_console_open=false;
void open_console(){if(!g_console_open){consoleInit(nullptr);g_console_open=true;}}
void close_console(){if(g_console_open){consoleExit(nullptr);g_console_open=false;}}
int main(int argc,char** argv){
#ifdef OR2_SWITCH_TEST_AUTOPLAY
    // Local console benchmarks only; never enabled in distributed NROs.
    setenv("OR2_LOG_FILE","0",1); // Keep nxlink/live telemetry instead of the SD writer hook.
    for(int i=1;i<argc;++i){
        if(std::strncmp(argv[i],"--test-script=",14)==0){auto& a=rt::autoplay();a.loaded=a.on=true;a.script=argv[i]+14;}
        if(std::strncmp(argv[i],"--test-frames=",14)==0)rt::autoplay().frames=unsigned(std::strtoul(argv[i]+14,nullptr,10));
    }
#endif
#if !defined(OUTRUN_SWITCH_STUB)
    rt::profile_clock()={armGetSystemTick,armGetSystemTickFreq()};
#endif   // host runs: the real steady clock (the stub's tick is a frame counter), so the stutter log times real work
    // An uncaught exception or abort: crash.txt in the launch folder names it and the
    // last scene display / leaf (the result log is only written at a normal exit).
    std::set_terminate([]{
        std::string what="unknown (not a std::exception)";
        try{if(auto e=std::current_exception())std::rethrow_exception(e);else what="std::terminate without an exception";}
        catch(const std::exception& e){what=e.what();}catch(...){}
        if(std::FILE* f=std::fopen((rt::home()+"/crash.txt").c_str(),"wb")){
            const auto& c=rt::crash_breadcrumbs();
            std::fprintf(f,"terminate: %s\nlast scene stage: %s %x\nmode=%u\n",what.c_str(),c.stage?c.stage:"-",unsigned(c.value),unsigned(c.mode));
            std::fclose(f);}
        std::abort();});
#if defined(__SWITCH__)
    // No nxlink stdio (2026-11-02): started by the netloader without -s, nxlinkStdio() still
    // connected to the PC and the launch waited on that connection; with -s every frame's stutter
    // line went over Wi-Fi and the game crawled. The console's logs go to LOG FILE.
    bool nxlink_stdio=false;
    // Live log (development, any launch): TCP port 28771 on the console; a PC that
    // connects (nc <switch-ip> 28771; 28280 is the netloader port) receives stdout/stderr from then on and the
    // race frame profile every 300 race frames. The newest connection wins.
#if !defined(OUTRUN_SWITCH_STUB)
    if(!nxlink_stdio&&R_SUCCEEDED(socketInitializeDefault())){
        nxlink_stdio=true;   // socketExit at the end
        // libnx thread (std::thread::detach is not implemented here: ENOSYS -> terminate).
        static Thread live_log;
        auto body=+[](void*){
            const int server=socket(AF_INET,SOCK_STREAM,0);if(server<0)return;
            sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(28771);a.sin_addr.s_addr=INADDR_ANY;
            if(bind(server,reinterpret_cast<sockaddr*>(&a),sizeof a)<0||listen(server,1)<0){close(server);return;}
            fcntl(server,F_SETFL,fcntl(server,F_GETFL,0)|O_NONBLOCK);
            int current=-1;char command[128]{};unsigned used=0;
            while(!g_live_log_stop.load(std::memory_order_acquire)){
                const int client=accept(server,nullptr,nullptr);
                if(client>=0){
                std::fflush(stdout);std::fflush(stderr);
                fcntl(client,F_SETFL,fcntl(client,F_GETFL,0)|O_NONBLOCK);   // a slow reader drops lines, never stalls the game
                outrun::switch_runtime::switch_async_log_live_socket(client);
                current=client; // The async logger owns and closes the socket.
                rt::frame_profile_live()=true;
                std::printf("OutRunSwitch live log connected\n");std::fflush(stdout);
                used=0;
                }
                if(current>=0){char input[64];const int n=recv(current,input,sizeof input,MSG_DONTWAIT);
                    for(int i=0;i<n;++i){const char ch=input[i];if(ch=='\n'){
                        command[used]=0;if(std::strcmp(command,"capture")==0){outrun::platform::request_render_capture();std::printf("[capture] requested remotely\n");}
                        else if(std::strcmp(command,"capture final")==0)g_remote_audit.store(91,std::memory_order_release);
                        else if(std::strcmp(command,"traversal on")==0)g_remote_traversal.store(1,std::memory_order_release);
                        else if(std::strcmp(command,"traversal off")==0)g_remote_traversal.store(0,std::memory_order_release);
                        else if(std::strcmp(command,"ui-status")==0)g_remote_ui_status.store(true,std::memory_order_release);
                        else if(outrun::platform::gameplay_diag::command(command)){}
                        else if(std::strcmp(command,"audit off")==0)g_remote_audit.store(0,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu")==0)g_remote_audit.store(1,std::memory_order_release);
                        else if(std::strcmp(command,"audit gpu")==0)g_remote_audit.store(2,std::memory_order_release);
                        else if(std::strcmp(command,"audit both")==0)g_remote_audit.store(3,std::memory_order_release);
                        else if(std::strcmp(command,"audit status")==0)g_remote_audit.store(4,std::memory_order_release);
#if OR2_GAMEPLAY_DIAGNOSTICS
                        else if(std::strcmp(command,"audit sky-alpha original")==0)g_remote_audit.store(93,std::memory_order_release);
                        else if(std::strcmp(command,"audit sky-alpha sampled")==0)g_remote_audit.store(94,std::memory_order_release);
                        else if(std::strcmp(command,"audit colour-alternatives original")==0)g_remote_audit.store(95,std::memory_order_release);
                        else if(std::strcmp(command,"audit colour-alternatives reuse")==0)g_remote_audit.store(96,std::memory_order_release);
                        else if(std::strcmp(command,"audit disabled-surface-dispatch original")==0)g_remote_audit.store(97,std::memory_order_release);
                        else if(std::strcmp(command,"audit disabled-surface-dispatch reuse")==0)g_remote_audit.store(98,std::memory_order_release);
                        else if(std::strcmp(command,"audit pixel-view original")==0)g_remote_audit.store(99,std::memory_order_release);
                        else if(std::strcmp(command,"audit pixel-view reuse")==0)g_remote_audit.store(100,std::memory_order_release);
                        else if(std::strcmp(command,"audit prepared-recipe original")==0)g_remote_audit.store(101,std::memory_order_release);
                        else if(std::strcmp(command,"audit prepared-recipe reuse")==0)g_remote_audit.store(102,std::memory_order_release);
                        else if(std::strcmp(command,"audit world-depth original")==0)g_remote_audit.store(103,std::memory_order_release);
                        else if(std::strcmp(command,"audit world-depth early")==0)g_remote_audit.store(104,std::memory_order_release);
                        else if(std::strcmp(command,"audit flat-nodes original")==0)g_remote_audit.store(105,std::memory_order_release);
                        else if(std::strcmp(command,"audit flat-nodes prepared")==0)g_remote_audit.store(106,std::memory_order_release);
                        else if(std::strcmp(command,"audit material-control original")==0)g_remote_audit.store(107,std::memory_order_release);
                        else if(std::strcmp(command,"audit material-control direct")==0)g_remote_audit.store(108,std::memory_order_release);
                        else if(std::strcmp(command,"audit identity-centres original")==0)g_remote_audit.store(109,std::memory_order_release);
                        else if(std::strcmp(command,"audit identity-centres direct")==0)g_remote_audit.store(110,std::memory_order_release);
                        else if(std::strcmp(command,"audit native-light original")==0)g_remote_audit.store(111,std::memory_order_release);
                        else if(std::strcmp(command,"audit native-light direct")==0)g_remote_audit.store(112,std::memory_order_release);
                        else if(std::strcmp(command,"audit pixel-uniforms original")==0)g_remote_audit.store(113,std::memory_order_release);
                        else if(std::strcmp(command,"audit pixel-uniforms used")==0)g_remote_audit.store(114,std::memory_order_release);
#endif
                        else if(std::strcmp(command,"audit shadows off")==0)g_remote_audit.store(5,std::memory_order_release);
                        else if(std::strcmp(command,"audit shadows on")==0)g_remote_audit.store(6,std::memory_order_release);
                        else if(std::strcmp(command,"audit ffp legacy")==0)g_remote_audit.store(7,std::memory_order_release);
                        else if(std::strcmp(command,"audit ffp early")==0)g_remote_audit.store(8,std::memory_order_release);
                        else if(std::strcmp(command,"audit bloom copies")==0)g_remote_audit.store(9,std::memory_order_release);
                        else if(std::strcmp(command,"audit bloom fused")==0)g_remote_audit.store(10,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu legacy")==0)g_remote_audit.store(11,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu fast")==0)g_remote_audit.store(12,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu state legacy")==0)g_remote_audit.store(13,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu state fast")==0)g_remote_audit.store(14,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu batch legacy")==0)g_remote_audit.store(15,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu batch fast")==0)g_remote_audit.store(16,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu publish eager")==0)g_remote_audit.store(17,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu publish grouped")==0)g_remote_audit.store(18,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu cache legacy")==0)g_remote_audit.store(19,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu cache fast")==0)g_remote_audit.store(20,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu lights legacy")==0)g_remote_audit.store(21,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu lights fast")==0)g_remote_audit.store(22,std::memory_order_release);
                        else if(std::strcmp(command,"audit load bounds whole")==0)g_remote_audit.store(23,std::memory_order_release);
                        else if(std::strcmp(command,"audit load bounds sliced")==0)g_remote_audit.store(24,std::memory_order_release);
                        else if(std::strcmp(command,"audit vehicles original")==0)g_remote_audit.store(27,std::memory_order_release);
                        else if(std::strcmp(command,"audit vehicles near80")==0)g_remote_audit.store(28,std::memory_order_release);
                        else if(std::strcmp(command,"audit vehicles near120")==0)g_remote_audit.store(29,std::memory_order_release);
                        else if(std::strcmp(command,"audit reflections original")==0)g_remote_audit.store(30,std::memory_order_release);
                        else if(std::strcmp(command,"audit reflections two")==0)g_remote_audit.store(31,std::memory_order_release);
                        else if(std::strcmp(command,"audit reflections one")==0)g_remote_audit.store(32,std::memory_order_release);
                        else if(std::strcmp(command,"audit idle original")==0)g_remote_audit.store(33,std::memory_order_release);
                        else if(std::strcmp(command,"audit idle bounded")==0)g_remote_audit.store(34,std::memory_order_release);
                        else if(std::strcmp(command,"audit idle sleep")==0)g_remote_audit.store(35,std::memory_order_release);
                        else if(std::strcmp(command,"audit ffp hot off")==0)g_remote_audit.store(36,std::memory_order_release);
                        else if(std::strcmp(command,"audit ffp hot on")==0)g_remote_audit.store(37,std::memory_order_release);
                        else if(std::strcmp(command,"audit clears original")==0)g_remote_audit.store(38,std::memory_order_release);
                        else if(std::strcmp(command,"audit clears reuse")==0)g_remote_audit.store(39,std::memory_order_release);
                        else if(std::strcmp(command,"audit load trace off")==0)g_remote_audit.store(40,std::memory_order_release);
                        else if(std::strcmp(command,"audit load trace on")==0)g_remote_audit.store(41,std::memory_order_release);
                        else if(std::strcmp(command,"audit trials off")==0)g_remote_audit.store(42,std::memory_order_release);
                        else if(std::strcmp(command,"audit trials on")==0)g_remote_audit.store(43,std::memory_order_release);
                        else if(std::strcmp(command,"audit fxaa original")==0)g_remote_audit.store(44,std::memory_order_release);
                        else if(std::strcmp(command,"audit fxaa early")==0)g_remote_audit.store(45,std::memory_order_release);
                        else if(std::strcmp(command,"audit fxaa quality10")==0)g_remote_audit.store(83,std::memory_order_release);
                        else if(std::strcmp(command,"audit fxaa quality12")==0)g_remote_audit.store(84,std::memory_order_release);
                        else if(std::strcmp(command,"audit fxaa tight")==0)g_remote_audit.store(90,std::memory_order_release);
                        else if(std::strcmp(command,"audit fxaa console")==0)g_remote_audit.store(92,std::memory_order_release);
                        else if(std::strcmp(command,"audit fxaa subpix50")==0)g_remote_audit.store(85,std::memory_order_release);
                        else if(std::strcmp(command,"audit fxaa subpix75")==0)g_remote_audit.store(86,std::memory_order_release);
                        else if(std::strcmp(command,"audit fxaa off")==0)g_remote_audit.store(87,std::memory_order_release);
                        else if(std::strcmp(command,"audit aa smaa")==0)g_remote_audit.store(88,std::memory_order_release);
                        else if(std::strcmp(command,"audit aa cmaa2")==0)g_remote_audit.store(89,std::memory_order_release);
                        else if(std::strcmp(command,"audit inflate fresh")==0)g_remote_audit.store(46,std::memory_order_release);
                        else if(std::strcmp(command,"audit inflate reuse")==0)g_remote_audit.store(47,std::memory_order_release);
                        else if(std::strcmp(command,"audit pixel cache reference")==0)g_remote_audit.store(48,std::memory_order_release);
                        else if(std::strcmp(command,"audit pixel cache indexed")==0)g_remote_audit.store(49,std::memory_order_release);
                        else if(std::strcmp(command,"audit targets original")==0)g_remote_audit.store(50,std::memory_order_release);
                        else if(std::strcmp(command,"audit targets shared")==0)g_remote_audit.store(51,std::memory_order_release);
                        else if(std::strcmp(command,"audit pixel-alpha legacy")==0)g_remote_audit.store(52,std::memory_order_release);
                        else if(std::strcmp(command,"audit pixel-alpha early")==0)g_remote_audit.store(53,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu context legacy")==0)g_remote_audit.store(54,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu context fast")==0)g_remote_audit.store(55,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu matrices legacy")==0)g_remote_audit.store(56,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu matrices fast")==0)g_remote_audit.store(57,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu colours legacy")==0)g_remote_audit.store(58,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu colours fast")==0)g_remote_audit.store(59,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu programs legacy")==0)g_remote_audit.store(60,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu programs fast")==0)g_remote_audit.store(61,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu layers legacy")==0)g_remote_audit.store(62,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu layers fast")==0)g_remote_audit.store(63,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu shapes legacy")==0)g_remote_audit.store(64,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu shapes fast")==0)g_remote_audit.store(65,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu packets legacy")==0)g_remote_audit.store(66,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu packets compact")==0)g_remote_audit.store(67,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu mapping legacy")==0)g_remote_audit.store(68,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu mapping revision")==0)g_remote_audit.store(69,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu coalesce off")==0)g_remote_audit.store(70,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu coalesce on")==0)g_remote_audit.store(71,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu order original")==0)g_remote_audit.store(72,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu order material")==0)g_remote_audit.store(73,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu prepared off")==0)g_remote_audit.store(74,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu prepared on")==0)g_remote_audit.store(75,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu uniforms direct")==0)g_remote_audit.store(76,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu uniforms batched")==0)g_remote_audit.store(77,std::memory_order_release);
                        else if(std::strcmp(command,"audit world capture")==0)g_remote_audit.store(78,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu nodes off")==0)g_remote_audit.store(79,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu nodes on")==0)g_remote_audit.store(80,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu materials ordered off")==0)g_remote_audit.store(81,std::memory_order_release);
                        else if(std::strcmp(command,"audit cpu materials ordered on")==0)g_remote_audit.store(82,std::memory_order_release);
                        used=0;
                    }else if(ch!='\r'&&used<sizeof(command)-1)command[used++]=ch;}
                }
                svcSleepThread(50000000ll);
            }
            outrun::switch_runtime::switch_async_log_live_socket(-1);close(server);
        };
        if(R_SUCCEEDED(threadCreate(&live_log,body,nullptr,nullptr,0x10000,0x2c,-2))){
            if(R_SUCCEEDED(threadStart(&live_log)))g_live_log_thread=&live_log;
            else threadClose(&live_log);
        }
    }
#endif
#endif
    // LAN layer sockets (the socket service is up on the Switch from here).
    outrun::platform::native_network_set_platform(outrun::switch_runtime::switch_network_platform());
#if !defined(OUTRUN_SWITCH_STUB)
    outrun::switch_runtime::pack_http_install();   // DOWNLOAD PACK (enhancements/pack_download.hpp)
#endif
    std::printf("OutRunSwitch r155 - authored frontend/title ownership\n\n");
    std::printf("A/+ confirm original frontend; X/Y shortcuts disabled; L+R+Plus exits.\n\n");

    // Mount before options can start background pack discovery. Reuse libnx's
    // existing SD mount rather than opening another filesystem session.
    const bool sd_already_mounted=fsdevGetDeviceFileSystem("sdmc")!=nullptr;
    const Result sd_rc=sd_already_mounted?0:fsdevMountSdmc();
    const bool sd_mount_owned=!sd_already_mounted&&R_SUCCEEDED(sd_rc);
    const bool sd_available=sd_already_mounted||sd_mount_owned;
    const Result romfs_rc=romfsInit();
    const bool romfs_mounted=R_SUCCEEDED(romfs_rc);
    const auto release_filesystems=[&]{
        outrun::enhancements::texture_packs_shutdown();
#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)
        close_bss_stack_threads();
        // Sessions the game opened on demand, closed: left open in the loader's process they made its next start abort.
        outrun::switch_runtime::pack_http_shutdown();outrun::switch_runtime::switch_network_shutdown();
#endif
        std::fflush(nullptr);outrun::switch_runtime::switch_async_log_stop();
#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)
        if(g_setsys_open){setsysExit();g_setsys_open=false;}
#endif
        if(romfs_mounted)romfsExit();
        if(sd_mount_owned)fsdevUnmountDevice("sdmc");
    };
    rt::set_home(argc,argv);
    outrun::switch_runtime::g_startup_trace_path=rt::home()+"/startup-trace.txt";outrun::switch_runtime::g_startup_trace_frames=0;
    outrun::switch_runtime::startup_mark("start");
    {   // Development: the threads this process already has before the game starts any (a loader thread
        // left running by the launcher would show here), and each one's entry state.
        u64 limit_handle=0;
        if(R_SUCCEEDED(svcGetInfo(&limit_handle,InfoType_ResourceLimit,INVALID_HANDLE,0))&&limit_handle){
            s64 threads=0,sessions=0,events=0;
            svcGetResourceLimitCurrentValue(&threads,Handle(limit_handle),LimitableResource_Threads);
            svcGetResourceLimitCurrentValue(&sessions,Handle(limit_handle),LimitableResource_Sessions);
            svcGetResourceLimitCurrentValue(&events,Handle(limit_handle),LimitableResource_Events);
            outrun::switch_runtime::startup_mark("pool threads at start",unsigned(threads));
            outrun::switch_runtime::startup_mark("pool sessions at start",unsigned(sessions));
            outrun::switch_runtime::startup_mark("pool events at start",unsigned(events));
            svcCloseHandle(Handle(limit_handle));
        }else outrun::switch_runtime::startup_mark("resource limit unavailable");
    }
    // A single asynchronous sink owns the SD file and optionally mirrors bytes
    // to a nonblocking live socket. Attaching/detaching a PC never replaces the
    // SD handle or redirects the process's standard descriptors.
    const bool log_requested=outrun::platform::log_file_requested(rt::home());
    const bool log_started=outrun::switch_runtime::switch_async_log_start(
        log_requested?rt::home()+"/"+outrun::platform::LogFileName:std::string{});
    outrun::platform::log_file_on()=log_requested&&log_started;
    if(!log_started)std::fprintf(stderr,"[log] Cannot start asynchronous log output\n");
#ifdef OR2_HAVE_SWITCH_RENDERER
    // Guarded FFP state specialisation and flat-region FXAA early exit retain
    // their original paths for same-binary comparison. Individual native trials
    // on33201891 measured1.22ms and0.60ms GPU savings; combined cost is unmeasured.
    outrun::switch_runtime::g_pc_ffp_hot=true;
    outrun::platform::g_fxaa_early_exit=true;
#if OR2_GAMEPLAY_DIAGNOSTICS
    // The prior 45eb24ef stopped-view trial measured a combined 0.413 ms CPU
    // reduction. New structural trials remain separate and disabled.
    outrun::platform::g_render_cpu_shape_fast=true;
    outrun::render::g_relay_compact_packets=true;
    outrun::platform::g_race_mapping_revision_fast=true;
    outrun::platform::g_render_prepared_fast=true;
    // Development A/B without a rebuild: <game folder>/switch_flags.txt, lines "name=0|1" (a missing
    // file changes nothing). For one-launch bisections of a console-only regression.
    if(std::FILE* f=std::fopen((rt::home()+"/switch_flags.txt").c_str(),"rb")){
        char line[128];
        while(std::fgets(line,sizeof line,f)){
            char name[96]{};int value=0;
            // "env OR2_NAME=text": a development switch with a text value (getenv)
            if(char text[96]{};std::sscanf(line," env %95[^= ] = %95[^\r\n]",name,text)==2){
                setenv(name,text,1);std::printf("[switch flags] env %s=%s\n",name,text);continue;}
            if(std::sscanf(line," %95[^= ] = %d",name,&value)!=2)continue;
            const std::string n=name;const bool on=value!=0;bool known=true;
            if(n=="ffp_hot")outrun::switch_runtime::g_pc_ffp_hot=on;
            else if(n=="ffp_early")outrun::switch_runtime::g_pc_ffp_early=on;
            else if(n=="fxaa_early_exit")outrun::platform::g_fxaa_early_exit=on;
            else if(n=="ui_identity_skip")outrun::switch_runtime::g_pc_ui_identity_skip=on;
            else if(n=="dead_uniforms")outrun::switch_runtime::g_pc_dead_uniforms=on;
            else if(n=="state_cache")outrun::switch_runtime::g_pc_state_cache=on;
            else if(n=="cpu_shape_fast")outrun::platform::g_render_cpu_shape_fast=on;
            else if(n=="compact_packets")outrun::render::g_relay_compact_packets=on;
            else if(n=="mapping_fast")outrun::platform::g_race_mapping_revision_fast=on;
            else if(n=="prepared_fast")outrun::platform::g_render_prepared_fast=on;
            else if(n=="bloom_fusion")outrun::platform::g_bloom_fusion_allowed=on;
            else if(n=="glow_one_pass")outrun::platform::g_glow_one_pass_allowed=on;
            else if(n=="scenery_occlusion")outrun::platform::scenery_occlusion::allowed=on;
            else if(n=="sky_alpha_only")outrun::switch_runtime::g_pc_sky_alpha_only=on;
            else if(n=="world_early")outrun::switch_runtime::g_pc_world_early=on;
            else if(n=="capture_every")rt::g_capture_every_frames=unsigned(value);   // screenshots in captures/
            else if(n=="particle_mode")outrun::switch_runtime::g_pc_particle_mode=std::min(2u,unsigned(value));   // 0..2, as the Y-button cycle
            else if(n=="capture_from")rt::g_capture_from_frame=unsigned(value);     // the captures' first input sample
            else if(n=="capture_to")rt::g_capture_to_frame=unsigned(value);         // and last one
            else if(n=="dump_textures")outrun::switch_runtime::g_texture_dump_dir=on?rt::home()+"/captures/textures":std::string();
            else if(n=="loading_trace")outrun::platform::g_loading_trace=on;
            else if(n=="trace_banks")outrun::platform::g_movie_draw_trace_banks=on;
            else if(n=="untextured_2d")outrun::switch_runtime::g_trace_untextured_2d=on;
            else if(n=="decompress_bc")outrun::switch_runtime::g_pc_decompress_bc=on;
            else if(n=="quit_after")rt::g_quit_after_samples=unsigned(value);   // input samples, then the game quits
            else if(n=="quit_if_slow")rt::g_quit_if_slow_frames=unsigned(value);   // consecutive frames over 150 ms, then the game quits
            else if(n=="draw_span")outrun::enhancements::g_draw_distance_span=float(value)/100.0f;   // percent
            else if(n.rfind("OR2_",0)==0){if(on)setenv(name,std::to_string(value).c_str(),1);else unsetenv(name);}   // a development switch (getenv), its value
            else known=false;
            std::printf("[switch flags] %s=%d%s\n",name,value,known?"":" (unknown)");
        }
        std::fclose(f);
    }
#endif
#endif
    outrun::switch_runtime::switch_renderer_capture_directory(rt::home()+"/captures");
    // LOG FILE also gets every race frame over 18 ms with its buckets and the 300-frame race
    // profile (the console spikes, without a live stream). Written by a background thread
    // (switch_async_log.cpp): no SD write on the game threads.
    if(outrun::platform::log_file_on()){
        rt::frame_profile_hitch_log()=true;
        // Logging must not enable GPU instrumentation or change render scheduling.
        // Detailed measurements remain explicit developer options.
    }
    std::printf("[build] Switch %s %s\n",__DATE__,__TIME__);
    // The game never leaves its folder: the NRO's folder is also the working directory, so the
    // original's relative paths (Scripts/SavedHornHonks.txt...) land there, not in hbmenu's
    // sdmc:/switch.
    if(!rt::home().empty()&&chdir(rt::home().c_str())!=0)
        std::printf("cannot enter the game folder %s: relative files stay in the current folder\n",rt::home().c_str());
#if !defined(OUTRUN_SWITCH_STUB)
    // protect_login_data: the key of the online passwords bound to this console (its serial).
    // The set:sys session stays open until the exit (release_filesystems): opened and closed at once,
    // the console's Atmosphère (ams.mitm, which relays set:sys) fell over a few seconds later in about
    // 1 nxlink launch in 10 (fatal std::abort on 0xEC01, SessionClosed beside it; 2026-11-21 trial).
    if(R_SUCCEEDED(setsysInitialize())){
        g_setsys_open=true;
        SetSysSerialNumber serial{};
        if(R_SUCCEEDED(setsysGetSerialNumber(&serial))&&serial.number[0])outrun::platform::login_protect_set_device_id(serial.number);
    }
#endif
    load_options();std::atexit(restore_clocks);
    // LOG FILE retains coarse frame, wait and GPU counters. Per-object timing
    // is expensive on Cortex-A57 and remains opt-in for targeted diagnostics.
    rt::frame_profile_callback_details()=false;
#if OR2_GAMEPLAY_DIAGNOSTICS
    outrun::platform::gameplay_diag::profile_capabilities=3u;
    outrun::platform::gameplay_diag::profile_control=[](unsigned value){g_remote_audit.store(int(value),std::memory_order_release);};
#endif

    if(std::FILE* f=std::fopen((rt::home()+"/options.ini").c_str(),"rb")){
        char line[256];while(std::fgets(line,sizeof line,f))
            if(std::strncmp(line,"profile_cpu=",12)==0)rt::frame_profile_callback_details()=std::strtoul(line+12,nullptr,10)!=0;
        std::fclose(f);
    }
    std::printf("[CPU profiling] object callbacks=%u (profile_cpu=1 enables details)\n",unsigned(rt::frame_profile_callback_details()));
    rt::GameHost diag{};
#if defined(OR2_SWITCH_TEST_AUTOPLAY) && defined(OR2_HAVE_SWITCH_RENDERER)
    for(int i=1;i<argc;++i){
        if(std::strncmp(argv[i],"--test-gpu-phases=",18)==0)
            outrun::switch_runtime::g_gpu_phases=std::strtoul(argv[i]+18,nullptr,10)!=0;
        if(std::strncmp(argv[i],"--test-render-worker=",21)==0)
            outrun::switch_runtime::g_render_worker=std::strtoul(argv[i]+21,nullptr,10)!=0;
        if(std::strncmp(argv[i],"--test-particle-mode=",21)==0)
            outrun::switch_runtime::g_pc_particle_mode=std::min(2u,unsigned(std::strtoul(argv[i]+21,nullptr,10)));
    }
    std::printf("[particle benchmark] mode=%u\n",outrun::switch_runtime::g_pc_particle_mode);
#endif
    SwitchAudioOutput audio;
    diag.audio_output=&audio;
    // The title movie's clock skips the time spent in the HOME menu (the app gets no
    // frames there): resumed, the movie no longer tries to decode the whole pause at once.
    static outrun::switch_runtime::MovieClock movie_clock;
    diag.movie_clock_reset=[]{movie_clock.reset(std::chrono::steady_clock::now());};
    diag.movie_clock_read=[](bool& paused){
        paused=movie_clock.advance(std::chrono::steady_clock::now());
        if(paused)std::printf("Title movie: resumed after a pause (HOME menu)\n");
        return movie_clock.elapsed();};
    diag.widescreen=outrun::switch_runtime::g_widescreen;
    diag.pc_input_layer=g_options.pc_input;
#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)
    {u64 cores=0;const Result result=svcGetInfo(&cores,InfoType_CoreMask,CUR_PROCESS_HANDLE,0);
     std::printf("[CPU cores] allowed mask=%llx result=%x\n",(unsigned long long)cores,unsigned(result));
     if constexpr(outrun::render::typed::native_renderer_required){
         // Pair the game thread on core 0 with native command recording on
         // core 1. The diagnostic override keeps kernel placement for A/B runs.
         const char* pin=std::getenv("OR2_GAME_THREAD_CORE");
         const char* backend=std::getenv("OR2_NATIVE_BACKEND_THREAD");
         const bool threaded=outrun::switch_runtime::g_render_thread&&!(backend&&backend[0]=='0');
         if(threaded&&!(pin&&pin[0]=='-')&&(cores&1u)){
             const Result pinned=svcSetThreadCoreMask(CUR_THREAD_HANDLE,0,1u);
             std::printf("[CPU cores] game thread on core 0: result=%x\n",unsigned(pinned));
         }
     }}
#ifdef OR2_SWITCH_TEST_AUTOPLAY
    std::printf("[particle benchmark] active mode=%u script-bytes=%u frames=%u\n",outrun::switch_runtime::g_pc_particle_mode,unsigned(rt::autoplay().script.size()),rt::autoplay().frames);
#endif
    diag.audio_thread_setup=[]{svcSetThreadCoreMask(threadGetCurHandle(),2,1u<<2);};   // core 2 (the game runs on core 0)
    // 1 ms: the race's sound effects each mixed the time since the mixer's last pump on the game
    // thread (1.3 ms per frame with 4 ms, 11-02); the mixer on core 2 now leaves them ~0.5 ms each.
    diag.audio_pump_ms=1;
#if !defined(OUTRUN_SWITCH_STUB)
    // The mixer thread gets its stack from .bss: a heap block can share pages whose
    // attributes an earlier uncached GPU block changed, and mapping it as a stack fails.
    diag.menu_audio.music_thread_spawn()=[](std::function<void()> body)->std::function<void()>{
        alignas(0x1000) static std::uint8_t stack[0x40000];static Thread thread;static std::function<void()> run;
        run=std::move(body);
        // Core 2 beside the mixer (core 1 carries the render thread at a higher priority).
        // Priority 0x3B, the mixer's: 0x3C is outside the priorities a homebrew process may
        // use (svcCreateThread refused it, so no music ever loaded and the music menu waited).
        Result rc=threadCreate(&thread,[](void*){svcSetThreadCoreMask(threadGetCurHandle(),2,1u<<2);run();},nullptr,stack,sizeof(stack),0x3b,-2);
        if(R_SUCCEEDED(rc))rc=threadStart(&thread);
        if(R_FAILED(rc)){char what[64];std::snprintf(what,sizeof what,"cannot start the music loader thread (%08x)",unsigned(rc));
            throw std::runtime_error(what);}
        ++g_music_threads_open;
        return []{threadWaitForExit(&thread);threadClose(&thread);--g_music_threads_open;};};
    diag.spawn_audio_thread=[](std::function<void()> body)->std::function<void()>{
        alignas(0x1000) static std::uint8_t stack[0x40000];static Thread thread;static std::function<void()> run;
        run=std::move(body);
        int priority=0x3b;
#if defined(OR2_GAMEPLAY_DIAGNOSTICS)
        // Diagnostics A/B: the mixer's priority on core 2 (hex), against the render worker's there.
        if(const char* p=std::getenv("OR2_AUDIO_MIXER_PRIORITY"))priority=int(std::strtoul(p,nullptr,16));
#endif
        if(R_FAILED(threadCreate(&thread,[](void*){run();},nullptr,stack,sizeof(stack),priority,-2))||R_FAILED(threadStart(&thread)))
            throw std::runtime_error("cannot start the audio thread");
        ++g_audio_threads_open;
        return []{threadWaitForExit(&thread);threadClose(&thread);--g_audio_threads_open;};};
#endif
#endif
#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)
    // The background asset reads (448AD0 requests) on core 1, free in a race (the
    // game runs on core 0, the mixer on core 2); a .bss stack, as the mixer's.
    // Created on the default core and moved to core 1 from inside, as the mixer
    // moves itself to core 2. Always on (2026-11-02: the ini-only background_reads=0 left on a
    // console from a bisect read every section's files on the game thread, 140 ms spikes).
    outrun::platform::retail_asset_set_background_synchronous(false);
    outrun::platform::retail_asset_set_background_spawner([](std::function<void()> body){
        alignas(0x1000) static std::uint8_t stack[0x40000];static Thread thread;static std::function<void()> run;
        run=std::move(body);
        if(R_FAILED(threadCreate(&thread,[](void*){svcSetThreadCoreMask(threadGetCurHandle(),1,1u<<1);run();},nullptr,stack,sizeof(stack),0x2c,-2))||
           R_FAILED(threadStart(&thread)))
            throw std::runtime_error("cannot start the asset reader thread");
        g_asset_reader_thread=&thread;});
    // The arcade texture conversion worker (texture_packs.cpp, a std::thread): off the game's
    // core 0, where it ran at the game's priority and stalled the race start while it converted
    // the course's textures (2026-11-02), onto core 1 below the render thread and the reader.
    outrun::enhancements::arcade_set_worker_setup([]{
        svcSetThreadCoreMask(threadGetCurHandle(),1,1u<<1);
        svcSetThreadPriority(threadGetCurHandle(),0x3b);});
#else
    // host runner: the same frames on every run (OR2_HOST_ASYNC_READS=1: the console's background reads)
    outrun::platform::retail_asset_set_background_synchronous(std::getenv("OR2_HOST_ASYNC_READS")==nullptr);
#endif
    PadState pad{};
    bool console_live=false;
    padConfigureInput(1,HidNpadStyleSet_NpadStandard);
#ifndef OR2_SWITCH_TEST_AUTOPLAY
    outrun::enhancements::set_vibration_output([](float low,float high){g_vibration.send(low,high);});
    outrun::enhancements::set_hd_vibration_output([](const outrun::enhancements::HdVibration& v){g_vibration.send_hd(v);});
#endif
    std::atexit(stop_vibration);
    // The HUD toggle's pad button is the D-pad left (R3 cycles the anti-aliasing here, 2026-10-06).
    outrun::enhancements::pad_layout_set_nintendo(true);   // A on the right, B at the bottom: the race layout by place, the editor help names
    padInitializeDefault(&pad);
    outrun::switch_runtime::SwitchRenderer renderer{};
    outrun::switch_runtime::SwitchRenderer* active_renderer=nullptr;   // set once initialized
    diag.read_pad=[&pad,&active_renderer]{
        apply_performance_options();
        padUpdate(&pad);
        rt::PadSnapshot p;
        p.held=padGetButtons(&pad);p.down=padGetButtonsDown(&pad);p.up=padGetButtonsUp(&pad);
        const auto consumed=fxaa_tuning_input(active_renderer,p.held,p.down);
        p.held&=~consumed;p.down&=~consumed;p.up&=~consumed;
        const auto l=padGetStickPos(&pad,0u),r=padGetStickPos(&pad,1u);
        p.left={l.x,l.y};p.right={r.x,r.y};
        p.connected=padIsConnected(&pad);
        return p;};
    diag.frame_presented=[&diag,&active_renderer]{
#if OR2_GAMEPLAY_DIAGNOSTICS && defined(OR2_HAVE_SWITCH_RENDERER)
        namespace gd=outrun::platform::gameplay_diag;
        gd::world_depth_supported.store(!outrun::render::typed::native_renderer_required&&active_renderer&&
            outrun::switch_runtime::switch_renderer_scene_services(*active_renderer)!=nullptr);
        if(const int requested=gd::world_depth_request.exchange(-1);requested>=0&&active_renderer){
            if(outrun::switch_runtime::switch_renderer_synchronize(*active_renderer)){
                outrun::platform::render_worker_fence();
                outrun::switch_runtime::g_pc_world_early=requested!=0;
                gd::world_depth_applied.store(requested!=0);
            }else diag.render_failed=true;
        }
#endif
        overlay_frame(diag,active_renderer);
        if(const int request=g_remote_audit.exchange(-1,std::memory_order_acq_rel);request>=0){
            namespace en=outrun::enhancements;
            if(active_renderer&&!outrun::switch_runtime::switch_renderer_synchronize(*active_renderer))diag.render_failed=true;
            else{
                if(request<=3){
                    g_audit_mode=unsigned(request);
#if OR2_GAMEPLAY_DIAGNOSTICS
                    ++outrun::platform::gameplay_diag::configuration_revision;
                    outrun::platform::gameplay_diag::profile_selection=unsigned(request);
                    outrun::platform::cpu_attribution::set_enabled((request&1)!=0);
                    rt::frame_profile_callback_details()=(request&1)!=0;
                    if(diag.pc_scene)diag.pc_scene->profile=(request&1)?+[](std::uint32_t kind,std::uint32_t pc,std::uint64_t ns){
                        rt::frame_profile().add(rt::profile_key(rt::ProfileDisplay,kind?0xffffu:0xfffeu,pc),ns*OR2_PROFILE_FREQ()/1000000000u);
                    }:nullptr;
#endif

                    rt::frame_profile_renderer_zones()=(request&1)!=0;
                    rt::frame_profile_report_top()=(request&1)?48u:14u;
#ifdef OR2_HAVE_SWITCH_RENDERER
                    outrun::switch_runtime::g_gpu_phases=(request&2)!=0;
#endif
                    outrun::platform::pc_perf_reset();
                }else if(request==5||request==6)en::set_tweak(en::Tweak::TrafficShadows,request==6);
#if OR2_GAMEPLAY_DIAGNOSTICS
                else if(request==95||request==96){
                    outrun::platform::render_worker_fence();
                    outrun::platform::g_render_colour_alt_fast=request==96;
                }
                else if(request==97||request==98){
                    outrun::platform::render_worker_fence();
                    outrun::platform::g_surface_disabled_dispatch_fast=request==98;
                }
                else if(request==99||request==100){
                    outrun::platform::render_worker_fence();
                    outrun::platform::g_render_pixel_view_fast=request==100;
                }
                else if(request==101||request==102){
                    outrun::platform::render_worker_fence();
                    if(outrun::platform::g_prepared_original_recipes!=(request==102)&&diag.pc_scene)diag.pc_scene->retire_prepared_recipes();
                    outrun::platform::gameplay_diag::prepared_recipes_request.store(-1);
                    outrun::platform::g_prepared_original_recipes=request==102;
                    ++outrun::platform::gameplay_diag::configuration_revision;
                }
                else if(request==105||request==106){
                    outrun::platform::render_worker_fence();
                    outrun::platform::gameplay_diag::flat_nodes_request.store(-1);
                    outrun::platform::g_flat_node_preparation=request==106;
                    ++outrun::platform::gameplay_diag::configuration_revision;
                }
                else if(request==107||request==108){
                    outrun::platform::render_worker_fence();
                    outrun::platform::gameplay_diag::material_control_request.store(-1);
                    outrun::platform::g_static_material_control=request==108;
                    ++outrun::platform::gameplay_diag::configuration_revision;
                }
                else if(request==109||request==110){
                    outrun::platform::render_worker_fence();
                    outrun::platform::gameplay_diag::identity_centres_request.store(-1);
                    outrun::platform::g_identity_world_centres=request==110;
                    ++outrun::platform::gameplay_diag::configuration_revision;
                }
                else if(request==111||request==112){
                    outrun::platform::render_worker_fence();
                    outrun::platform::gameplay_diag::native_light_request.store(-1);
                    outrun::platform::g_render_light_native=request==112;
                    ++outrun::platform::gameplay_diag::configuration_revision;
                }
                else if(request==113||request==114){
                    outrun::platform::render_worker_fence();
                    outrun::platform::gameplay_diag::pixel_uniforms_request.store(-1);
                    outrun::platform::g_pixel_uniform_usage=request==114;
                    ++outrun::platform::gameplay_diag::configuration_revision;
                }
#endif
#ifdef OR2_HAVE_SWITCH_RENDERER
                else if(request==7||request==8)outrun::switch_runtime::g_pc_ffp_early=request==8;
                else if(request==9||request==10)outrun::switch_runtime::g_glow_fused_capture=request==10;
                else if(request==52||request==53)outrun::switch_runtime::g_pc_pixel_alpha_early=request==53;
#if OR2_GAMEPLAY_DIAGNOSTICS
                else if(request==93||request==94)outrun::switch_runtime::g_pc_sky_alpha_only=request==94;
                else if(request==103||request==104){
                    outrun::platform::render_worker_fence();
                    outrun::platform::gameplay_diag::world_depth_request.store(-1);
                    outrun::switch_runtime::g_pc_world_early=request==104;
                    outrun::platform::gameplay_diag::world_depth_applied.store(request==104);
                    ++outrun::platform::gameplay_diag::configuration_revision;
                }
#endif
                else if(request==54||request==55)outrun::render::g_relay_context_fast=request==55;
                else if(request==56||request==57)outrun::platform::g_vehicle_matrix_copy_fast=request==57;
                else if(request==58||request==59)outrun::platform::g_render_cpu_colour_fast=request==59;
                else if(request==60||request==61)outrun::platform::g_render_cpu_program_fast=request==61;
                else if(request==62||request==63)outrun::platform::g_render_cpu_layers_fast=request==63;
                else if(request==64||request==65)outrun::platform::g_render_cpu_shape_fast=request==65;
                else if(request==66||request==67){outrun::render::g_relay_compact_packets=request==67;outrun::render::g_relay_coalesce_states=false;}
                else if(request==68||request==69)outrun::platform::g_race_mapping_revision_fast=request==69;
                else if(request==70||request==71){outrun::render::g_relay_coalesce_states=request==71;if(request==71)outrun::render::g_relay_compact_packets=true;}
                else if(request==72||request==73)outrun::platform::g_render_opaque_sort=request==73;
                else if(request==74||request==75)outrun::platform::g_render_prepared_fast=request==75;
#if !OR2_NATIVE_SCENE_SERVICES
                else if(request==76||request==77)outrun::render::g_relay_defer_constants=request==77;
#endif
                else if(request==79||request==80)outrun::platform::g_node_matrix_reuse=request==80;
                else if(request==81||request==82){outrun::platform::render_worker_fence();outrun::platform::g_ordered_material_programs=request==82;}
                else if(request==78){
                    const bool armed=outrun::platform::draw_census::request(rt::home()+"/draw-workload-census.json");
                    std::printf("[draw census] request=%u; next serial gameplay frame, no rendering work disabled\n",unsigned(armed));
                }
#endif
                else if(request==11||request==12){
                    outrun::platform::g_render_cpu_fast=request==12;
                    outrun::platform::g_pixel_block_index=request==12;
                    outrun::platform::g_render_cpu_state_fast=request==12;
                    outrun::platform::g_render_cpu_light_fast=false;
#if !OR2_NATIVE_SCENE_SERVICES
                    outrun::render::g_relay_batch_reuse=request==12;
                    outrun::render::g_relay_grouped_publish=false;
#endif
                }else if(request==13||request==14)outrun::platform::g_render_cpu_state_fast=request==14;
#if !OR2_NATIVE_SCENE_SERVICES
                else if(request==15||request==16)outrun::render::g_relay_batch_reuse=request==16;
                else if(request==17||request==18)outrun::render::g_relay_grouped_publish=request==18;
#endif
                else if(request==19||request==20)outrun::platform::g_render_cpu_fast=request==20;
                else if(request==21||request==22)outrun::platform::g_render_cpu_light_fast=request==22;
                else if(request==91){
                    if(!active_renderer||!outrun::switch_runtime::switch_renderer_request_final_capture(*active_renderer))
                        std::printf("[capture] final-output request rejected\n");
                }
                else if(request==88||request==89){
                    if(active_renderer&&outrun::switch_runtime::switch_renderer_set_post_aa(*active_renderer,unsigned(request-87)))outrun::switch_runtime::g_aa_mode=3u;
                    else std::printf("[AA trial] selection rejected; requested shaders unavailable\n");
                    toast(video_settings());
                }
                else if((request>=83&&request<=87)||request==90||request==92){
                    const unsigned preset=request==92?2u:request==90?1u:request==83?10u:request==84?12u:outrun::switch_runtime::g_fxaa_quality_preset;
                    const float subpix=request==85?0.5f:request==86?0.75f:outrun::switch_runtime::g_fxaa_quality_subpix;
                    if(request==87)outrun::switch_runtime::g_aa_mode=0u;
                    else if(active_renderer&&outrun::switch_runtime::switch_renderer_set_fxaa_quality(*active_renderer,preset,subpix,
                        outrun::switch_runtime::g_fxaa_edge_threshold,outrun::switch_runtime::g_fxaa_dark_threshold)){
                        if(request==83||request==84||request==90||request==92)outrun::switch_runtime::g_aa_mode=3u;
                    }else std::printf("[FXAA trial] request rejected; variant unavailable or settings invalid\n");
                    toast(video_settings());
                }
                else if(request>=23&&request<=51){
                    namespace pf=outrun::platform;
                    if(request==23||request==24)pf::g_pmt_bounds_sliced=request==24;
                    else if(request>=27&&request<=29)pf::g_vehicle_detail_distance=request==27?0.f:request==28?80.f:120.f;
                    else if(request>=30&&request<=32)pf::g_reflection_face_budget=request==30?0u:request==31?2u:1u;
                    else if(request>=33&&request<=35)pf::g_relay_idle_policy.store(unsigned(request-33));
                    else if(request==38||request==39)pf::g_relay_coalesce_clear=request==39;
                    else if(request==40||request==41)pf::g_loading_trace.store(request==41);
                    else if(request==44||request==45){
                        if(active_renderer&&outrun::switch_runtime::switch_renderer_set_fxaa_quality(*active_renderer,0u,outrun::switch_runtime::g_fxaa_quality_subpix)){
                            pf::g_fxaa_early_exit=request==45;
                            outrun::switch_runtime::g_aa_mode=3u;
                        }
                    }
                    else if(request==46||request==47)pf::g_inflate_reuse.store(request==47);
                    else if(request==48||request==49)pf::g_pixel_block_index=request==49;
                    else if(request==50||request==51)pf::g_glare_target_reuse=request==51;
                    else if(request==42||request==43){
                        if(active_renderer)outrun::switch_runtime::switch_renderer_set_fxaa_quality(*active_renderer,0u,outrun::switch_runtime::g_fxaa_quality_subpix);
                        const bool on=request==43;
                        pf::g_pmt_bounds_sliced=on;
                        pf::g_vehicle_detail_distance=on?80.f:0.f;pf::g_reflection_face_budget=on?2u:0u;
                        pf::g_relay_idle_policy.store(on?1u:0u);pf::g_relay_coalesce_clear=on;pf::g_loading_trace.store(false);
                        pf::g_fxaa_early_exit=on;pf::g_inflate_reuse.store(on);
                    }
#ifdef OR2_HAVE_SWITCH_RENDERER
                    if(request==36||request==37||request==42||request==43)
                        outrun::switch_runtime::g_pc_ffp_hot=request==37||request==43;
#endif
                }
                unsigned hot=0;
#ifdef OR2_HAVE_SWITCH_RENDERER
                hot=unsigned(outrun::switch_runtime::g_pc_ffp_hot);
                std::printf("[audit pixel alpha] early=%u\n",unsigned(outrun::switch_runtime::g_pc_pixel_alpha_early));
#if OR2_GAMEPLAY_DIAGNOSTICS
                std::printf("[audit world depth] enabled=%u; exact-program companion acceptance is reported separately\n",unsigned(outrun::switch_runtime::g_pc_world_early));
                if(active_renderer)std::printf("%s\n",outrun::switch_runtime::switch_renderer_world_early_diagnostics(*active_renderer).c_str());
                std::printf("[audit sky alpha] sampled-only=%u; all draws and texture-alpha sampling retained\n",unsigned(outrun::switch_runtime::g_pc_sky_alpha_only));
#endif
#endif
                std::printf("[audit trials] bounds-sliced=%u vehicle-detail=%.0f reflection-budget=%u idle=%u ffp-hot=%u clear-reuse=%u load-trace=%u\n",
                    unsigned(outrun::platform::g_pmt_bounds_sliced),outrun::platform::g_vehicle_detail_distance,
                    outrun::platform::g_reflection_face_budget,outrun::platform::g_relay_idle_policy.load(),hot,unsigned(outrun::platform::g_relay_coalesce_clear),unsigned(outrun::platform::g_loading_trace.load()));
                std::printf("[audit CPU deep] pixel-index=%u shared-bright=%u\n",unsigned(outrun::platform::g_pixel_block_index),unsigned(outrun::platform::g_glare_target_reuse));
                std::printf("[audit CPU context] fast=%u\n",unsigned(outrun::render::g_relay_context_fast));
                std::printf("[audit CPU matrices] fast=%u\n",unsigned(outrun::platform::g_vehicle_matrix_copy_fast));
                std::printf("[audit CPU materials] colours=%u programs=%u layers=%u\n",unsigned(outrun::platform::g_render_cpu_colour_fast),unsigned(outrun::platform::g_render_cpu_program_fast),unsigned(outrun::platform::g_render_cpu_layers_fast));
                std::printf("[audit colour alternatives] enabled=%u\n",unsigned(outrun::platform::g_render_colour_alt_fast));
                std::printf("[audit disabled surface dispatch] enabled=%u\n",unsigned(outrun::platform::g_surface_disabled_dispatch_fast));
                std::printf("[audit pixel view] enabled=%u\n",unsigned(outrun::platform::g_render_pixel_view_fast));
                std::printf("[audit prepared recipe] enabled=%u\n",unsigned(outrun::platform::g_prepared_original_recipes));
                const auto shape_stats=diag.pc_scene?diag.pc_scene->globals().pixel_shapes.stats:outrun::platform::PcPixelShapeCache::Stats{};
                std::printf("[audit CPU submission] shapes=%u compact=%u shape-hits=%llu shape-misses=%llu shape-fallbacks=%llu\n",unsigned(outrun::platform::g_render_cpu_shape_fast),unsigned(outrun::render::g_relay_compact_packets),
                    (unsigned long long)shape_stats.hits,(unsigned long long)shape_stats.misses,(unsigned long long)shape_stats.fallbacks);
                std::printf("[audit CPU structural] mapping=%u mapping-hits=%llu coalesce=%u\n",unsigned(outrun::platform::g_race_mapping_revision_fast),(unsigned long long)outrun::platform::g_race_mapping_revision_hits,unsigned(outrun::render::g_relay_coalesce_states));
#if !OR2_NATIVE_SCENE_SERVICES
                std::printf("[audit CPU uniforms] batched=%u\n",unsigned(outrun::render::g_relay_defer_constants));
#endif
                std::printf("[audit CPU nodes] reuse=%u\n",unsigned(outrun::platform::g_node_matrix_reuse));
                outrun::platform::render_worker_fence();
                std::printf("[audit CPU ordered] enabled=%u replays=%llu checks=%llu runs=%llu rejected=%llu\n",unsigned(outrun::platform::g_ordered_material_programs),
                    (unsigned long long)outrun::platform::g_ordered_material_replays,(unsigned long long)outrun::platform::g_ordered_material_checks,
                    (unsigned long long)outrun::platform::g_ordered_material_runs,(unsigned long long)outrun::platform::g_ordered_material_rejections);
                std::printf("[audit CPU dispatch] prepared=%u dispatch-hits=%llu declaration-hits=%llu order=%u reordered=%llu\n",unsigned(outrun::platform::g_render_prepared_fast),(unsigned long long)outrun::platform::g_render_prepared_dispatch_hits,(unsigned long long)outrun::platform::g_render_prepared_declaration_hits,unsigned(outrun::platform::g_render_opaque_sort),(unsigned long long)outrun::platform::g_render_opaque_reordered);
                std::printf("[audit display] widescreen=%u ratio=%.6f render=%ux%u\n",unsigned(outrun::switch_runtime::g_widescreen),
                    double(outrun::switch_runtime::g_widescreen?en::wide_ratio(outrun::switch_runtime::g_wide_aspect):4.f/3.f),
                    outrun::switch_runtime::g_scene_render_width,outrun::switch_runtime::g_scene_render_height);
                std::printf("[audit trials] fxaa-early=%u inflate-reuse=%u\n",unsigned(outrun::platform::g_fxaa_early_exit),unsigned(outrun::platform::g_inflate_reuse.load()));
                const auto aa_stats=active_renderer?outrun::switch_runtime::switch_renderer_stats(*active_renderer):outrun::switch_runtime::SwitchRendererStats{};
                std::printf("[audit AA] post-mode=%u available-mask=%u working-bytes=%u\n",outrun::switch_runtime::g_post_aa_mode,aa_stats.post_aa_available,aa_stats.post_aa_bytes);
                std::printf("[audit FXAA] mode=%s preset=%u subpix=%.2f edge=%.4f dark=%.4f available-mask=%u\n",aa_name(outrun::switch_runtime::g_aa_mode),
                    outrun::switch_runtime::g_fxaa_quality_preset,double(outrun::switch_runtime::g_fxaa_quality_subpix),
                    double(outrun::switch_runtime::g_fxaa_edge_threshold),double(outrun::switch_runtime::g_fxaa_dark_threshold),aa_stats.fxaa_quality_available);
                const auto cores=en::performance_history().summary();
                std::printf("[audit] cpu-fast=%u state-fast=%u light-fast=%u callback-details=%u\n",unsigned(outrun::platform::g_render_cpu_fast),unsigned(outrun::platform::g_render_cpu_state_fast),unsigned(outrun::platform::g_render_cpu_light_fast),unsigned(rt::frame_profile_callback_details()));
#if !OR2_NATIVE_SCENE_SERVICES
                std::printf("[audit] batch-reuse=%u grouped-publish=%u\n",unsigned(outrun::render::g_relay_batch_reuse),unsigned(outrun::render::g_relay_grouped_publish));
#endif
                std::printf("[audit] mode=%u model=%s textures=%s bloom=%u distance=%u culling=%u vehicle-lod=%u shadows=%u/%um reflection=%upx/%.2f scale=%u aa=%u traversal=%u cores=%.1f/%.1f/%.1f\n",
                    g_audit_mode,en::tweak_on(en::Tweak::ArcadeModels)?"arcade":"PC",en::tweak_on(en::Tweak::ArcadeTextures)?"arcade":"PC",
                    unsigned(en::glow_quality()),en::tweak_draw_distance(),unsigned(!en::tweak_on(en::Tweak::DisableStageCulling)),
                    unsigned(!en::tweak_on(en::Tweak::DisableVehicleLods)),unsigned(en::tweak_on(en::Tweak::TrafficShadows)),en::tweak_traffic_shadow_distance(),
                    en::tweak_reflection_size(),en::tweak_reflection_rate(),outrun::switch_runtime::g_render_scale_percent,outrun::switch_runtime::g_aa_mode,
                    unsigned(outrun::platform::render_worker_running()),cores.core_percent[0],cores.core_percent[1],cores.core_percent[2]);
#ifdef OR2_HAVE_SWITCH_RENDERER
                std::printf("[audit] ffp-early=%u bloom-capture=%s\n",unsigned(outrun::switch_runtime::g_pc_ffp_early),
                    outrun::switch_runtime::g_glow_fused_capture?"fused":"two-blit");
#endif
            }
        }
        if(const int requested=g_remote_traversal.exchange(-1,std::memory_order_acq_rel);requested>=0){
            if(outrun::platform::render_worker_request().on){
                // Same normal binary and scene for A/B: drain before changing
                // the producer, retaining the allocated worker and its stack.
                outrun::platform::render_worker_fence_slow();
                auto& mirror=outrun::platform::render_worker_view_mirror();mirror.valid=false;mirror.inverse_valid=false;
                outrun::platform::g_render_worker_running.store(requested!=0,std::memory_order_release);
                std::printf("[render worker] traversal=%u\n",unsigned(requested!=0));
            }else std::printf("[render worker] traversal unavailable in this launch\n");
        }
        if(g_remote_ui_status.exchange(false,std::memory_order_acq_rel)&&diag.runtime){
            outrun::platform::render_worker_fence();
            const auto& context=*diag.runtime;const auto& frontend=context.event_function36;
            std::printf("[ui-status] mode=%u welcome-token=%x resource=%x controls=%u\n",context.mode_state.current,
                frontend.frontend_welcome_scene_token,frontend.frontend_welcome_resource,frontend.frontend_welcome_control_calls);
            for(const auto& sprite:frontend.frontend_sprites.instances())if(sprite.allocated&&sprite.token==0x4400d8u)
                std::printf("[ui-status] prompt visible=%u frame=%.2f range=%.2f..%.2f status=%u\n",
                    unsigned(sprite.visible),sprite.frame,sprite.first,sprite.last,sprite.status);
            std::printf("[ui-status] %s\n",outrun::platform::native_sprite2d_status(context).c_str());
        }
    };
    diag.platform_keys=[&diag,&active_renderer](std::uint64_t held,std::uint64_t down){platform_keys(diag,active_renderer,held,down);};
    // Options > Settings enhancement rows: 16:9, 3D resolution, antialiasing and the handheld GPU clock, applied live.
    outrun::switch_runtime::SwitchVideoBackend video({rt::home()+"/options.ini",&g_options.handheld_scale,&g_options.docked_scale,&g_scale_override,
        []{return appletGetOperationMode()==AppletOperationMode_Console;},
        [&active_renderer]{return !active_renderer||outrun::switch_runtime::switch_renderer_stats(*active_renderer).fxaa_available!=0u;},
        &g_options.gpu_handheld});
    outrun::enhancements::set_video_backend(&video);
    diag.sample_status=[&diag,&console_live](const outrun::platform::NativeInputState& out,std::uint64_t held,std::uint64_t down,std::uint64_t up){
        if(console_live&&((diag.input_samples&0xffu)==1u||down!=0u||up!=0u)){
            std::printf("\x1b[6;1Hinput samples=%u connected=%u                         \n",diag.input_samples,unsigned(out.connected));
            std::printf("steer=%4d accel=%3u brake=%3u shift=%c/%c             \n",out.steering,out.accelerator,out.brake,out.shift_down?'D':'-',out.shift_up?'U':'-');
            std::printf("held=%016llx  (L+R+Plus exits)                          \n",(unsigned long long)held);
            consoleUpdate(nullptr);
        }};

    std::string error,retail_root;
    outrun::platform::RetailAssetStore retail{};
    if(!sd_available||!find_retail_root(retail,retail_root,error)){
        write_failure_log(2u,"retail-root",error.c_str());
        outrun::enhancements::texture_packs_shutdown();
        open_console();
        std::printf("Original OutRun 2006 data tree not found.\n\n");
        std::printf("Put OutRun2006-NX.nro in the game folder, next to Scripts/, Stage/, CARS/, Sprite/, OCP/\n");
        std::printf("(started from: %s).\n\nLast error: %s\n",rt::home().c_str(),error.c_str());
        consoleUpdate(nullptr);wait_for_plus(pad);
        release_filesystems();close_console();return 2;
    }

    // The player's OR2006C2C.EXE: its prepared image, or the first-launch
    // preparation with its own screen (nothing of the EXE is in this NRO).
    {outrun::platform::SetupPlatform setup;
#if defined(OR2_SETUP_FRAMEBUFFER)
     SetupDisplay display;
     setup.present=[&display](const outrun::platform::SetupScreen& screen){display.show(screen);};
     setup.keep_running=[]{return appletMainLoop();};
     setup.wait_for_exit=[&pad]{
        bool released=false;
        while(appletMainLoop()){
            padUpdate(&pad);
            if((padGetButtons(&pad)&HidNpadButton_Plus)==0u)released=true;
            if(released&&(padGetButtonsDown(&pad)&HidNpadButton_Plus)!=0u)break;
            svcSleepThread(10000000ll);
        }};
     setup.exit_hint="Press + to exit.";
#endif
     // Port: the arcade texture worker on core 2 (the game runs on core 0, the renderer on core 1;
     // core 2 has only the audio), at the lowest priority.
#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)
     outrun::enhancements::arcade_set_worker_setup([]{svcSetThreadCoreMask(threadGetCurHandle(),2,1u<<2);svcSetThreadPriority(threadGetCurHandle(),0x3f);});
#endif
     const bool ready=outrun::platform::exe_setup_prepare(retail_root,rt::home()+"/cache",setup,&error);   // cache/OR2006C2C.cache
#if defined(OR2_SETUP_FRAMEBUFFER)
     display.close();
#endif
     if(!ready){
        open_console();
        std::printf("OR2006C2C.EXE: %s\n",error.c_str());
        write_failure_log(18u,"exe-image",error.c_str());consoleUpdate(nullptr);
        release_filesystems();close_console();return 18;
     }}

    // The runtime context copies EXE tables when it is built: only once the image is installed.
    outrun::platform::NativeRuntimeContext context{};
    diag.runtime=&context;

    outrun::switch_runtime::startup_mark("runtime bound, game data begin");
    rt::GameData data;
    {std::uint32_t code=0;const char* phase=nullptr;
     if(!rt::load_game_data(context,retail,retail_root,data,[](const std::string& line){std::printf("%s",line.c_str());if(g_console_open)consoleUpdate(nullptr);},code,phase,error)){
        write_failure_log(code,phase,error.c_str());
        outrun::enhancements::texture_packs_shutdown();
        open_console();
        std::printf("OutRunSwitch: the game data could not be loaded (%s).\n\n%s\n\nPress + to exit.\n",phase?phase:"-",error.c_str());
        consoleUpdate(nullptr);wait_for_plus(pad);
        release_filesystems();close_console();return int(code);
     }}
        const auto& course_assets=data.course_assets;
    const auto& course_collision=data.course_collision;const auto& driving_data=data.driving_data;
    const std::string& metadata_path=data.metadata_path;const std::string& loader_assets_path=data.loader_assets_path;
    const std::string& course_assets_path=data.course_assets_path;const std::string& stage17_assets_path=data.stage17_assets_path;
    const std::string& race_assets_path=data.race_assets_path;const std::string& race_assignment_path=data.race_assignment_path;
    const std::string& world_source_path=data.world_source_path;const std::string& course_collision_path=data.course_collision_path;
    const std::string& driving_data_path=data.driving_data_path;

    rt::RuntimeBinding binding;
    binding.platform=outrun::switch_runtime::make_switch_runtime_platform();
    auto& native_platform=binding.platform;auto& native_input=binding.input;
    if(!rt::bind_runtime(diag,context,binding)){
        write_failure_log(6u,"mode-request");
        release_filesystems();
        close_console();
        return 6;
    }

    std::printf("metadata: %s\n",metadata_path.c_str());
    std::printf("course collision: %s\nloader assets: %s\ncourse assets: %s\nstage17 assets: %s\ndriving data: %s\n",course_collision_path.c_str(),loader_assets_path.c_str(),course_assets_path.c_str(),stage17_assets_path.c_str(),driving_data_path.c_str());
    outrun::switch_runtime::startup_mark("game data loaded, renderer begin");
    std::printf("Initializing deko3d frontend.\n");close_console();console_live=false;
    const bool renderer_started=outrun::switch_runtime::switch_renderer_initialize(renderer,nullptr,error,&data.start_loading,nullptr,nullptr,nullptr);
     if(!renderer_started&&error.empty())error="renderer";
    if(!renderer_started){
        write_failure_log(5u,"renderer",error.c_str());
        outrun::enhancements::texture_packs_shutdown();
        open_console();console_live=true;std::printf("OutRunSwitch r155 renderer initialization failed.\n\n%s\n\nPress + to exit.\n",error.c_str());write_failure_log(5u,"renderer",error.c_str());consoleUpdate(nullptr);wait_for_plus(pad);
        release_filesystems();
        close_console();
        return 5;
    }
    if(!rt::bind_frontend_timing(context.event_function36.frontend_sprites,data)||
       !outrun::switch_runtime::switch_renderer_attach_frontend_sprites(renderer,context.event_function36.frontend_sprites)){
        write_failure_log(5u,"frontend-instances","Invalid authored SUMO_FE timing");
        outrun::switch_runtime::switch_renderer_shutdown(renderer);
        release_filesystems();
        return 5;
    }
    SwitchPresenter presenter(renderer);
    diag.presenter=&presenter;active_renderer=&renderer;
    // The render worker (platform/render_worker.hpp): the PC renderer's traversal (405830, 408C80,
    // the matrices) on core 2 in front of the D3D9 relay of core 1; options.ini render_worker=1.
#if defined(OR2_HOST_NRO)
    if(std::getenv("OR2_RENDER_WORKER"))outrun::platform::render_worker_request().on=true;   // host check: drawhash worker on / off
#elif defined(OR2_HAVE_SWITCH_RENDERER) && defined(OR2_SWITCH_TRAVERSAL_WORKER)
    if(outrun::switch_runtime::g_render_worker){
        auto& w=outrun::platform::render_worker_request();w.on=true;
        // Core 2 beside the mixer, above it (0x2C). At the mixer's 0x3B the worker shared its turns with the
        // mixer and the music loader: the game waited for it (24 race frames over 20 ms against 7 without the
        // worker, race-3 2026-11-24). At 0x2C: 5-6 such frames, core 0 1.5-1.7 ms lighter per frame on two
        // courses, and the audio output queue never below 50 ms in the race (diag-tw13 [performance audio]).
        w.spawn=[](void (*entry)(void*),void* arg){
            alignas(0x1000) static std::uint8_t stack[0x40000];static Thread thread;static void (*e)(void*);static void* a;e=entry;a=arg;
            int priority=0x2c;
#if defined(OR2_GAMEPLAY_DIAGNOSTICS)
            // Diagnostics A/B: the worker's priority on core 2 (hex; the mixer and the music loader use 0x3B; default 0x2C).
            if(const char* p=std::getenv("OR2_RENDER_WORKER_PRIORITY"))priority=int(std::strtoul(p,nullptr,16));
            std::printf("[render scheduling] traversal worker priority 0x%x\n",unsigned(priority));
#endif
            if(R_FAILED(threadCreate(&thread,[](void*){svcSetThreadCoreMask(threadGetCurHandle(),2,1u<<2);e(a);},nullptr,stack,sizeof(stack),priority,-2))||
               R_FAILED(threadStart(&thread)))throw std::runtime_error("cannot start the render worker");
            g_render_worker_thread=&thread;};
    }
#elif defined(OR2_HAVE_SWITCH_RENDERER)
    if(outrun::switch_runtime::g_render_worker)
        std::printf("[render scheduling] stored core-2 traversal request ignored: experimental build required\n");
    outrun::switch_runtime::g_render_worker=false;
    outrun::enhancements::set_tweak(outrun::enhancements::Tweak::RenderWorker,false);
#endif
    if(auto* scene_services=outrun::switch_runtime::switch_renderer_scene_services(renderer)){
        rt::attach_pc_scene(diag,context,retail,*scene_services);
        std::printf("[render scheduling] traversal-worker=%u relay=%u\n",unsigned(outrun::platform::render_worker_running()),
#if defined(OR2_HOST_NRO)
            0u);   // host: no relay thread
#else
            unsigned(!outrun::render::typed::native_renderer_required&&outrun::switch_runtime::g_render_thread));
#endif
        outrun::switch_runtime::switch_renderer_set_pc_sprites(renderer,true);
        outrun::switch_runtime::switch_renderer_set_pc_text(renderer,true);
    }
    rt::FrontendSession fe;
    {const char* phase=nullptr;
     if(!rt::open_frontend(diag,context,retail,&data.fonts,fe,phase,error)){
        const bool text=std::string(phase)=="frontend-text";
        write_failure_log(text?5u:6u,phase,error.c_str());
        outrun::switch_runtime::switch_renderer_shutdown(renderer);diag.presenter=nullptr;active_renderer=nullptr;
        release_filesystems();return text?5:6;
     }}
    auto& license_owners=*fe.license_owners;
    (void)outrun::switch_runtime::switch_renderer_set_frontend_visible(renderer,false);
    const auto rc=outrun::platform::run_native_runtime(context,binding.services);
    rt::close_frontend(diag,context,fe);
#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)
    // A player's exit (B, then OK): back to the Homebrew Menu at once. The diagnostic
    // report below reads race state the runtime has already torn down (the quit crashed
    // while printing it) and is only for development runs (autoplay.txt). No static
    // destructors either: helper threads still wait inside objects they would free.
#ifdef OR2_SWITCH_TEST_AUTOPLAY
    if(true){ // The bounded benchmark also uses the safe player-exit path.
#else
    if(!rt::autoplay().on){
#endif
        outrun::switch_runtime::startup_mark("exit: texture packs");
        outrun::enhancements::texture_packs_shutdown();
        outrun::switch_runtime::startup_mark("exit: helper threads");
        close_bss_stack_threads();   // before the renderer and the file systems they use go
        outrun::switch_runtime::startup_mark("exit: renderer");
        outrun::switch_runtime::switch_renderer_shutdown(renderer);diag.presenter=nullptr;active_renderer=nullptr;
        outrun::switch_runtime::startup_mark("exit: renderer done");
        {std::uint64_t ids[64];s32 n=0;svcGetThreadList(&n,ids,64,INVALID_HANDLE);
         std::printf("[exit] threads=%d music-open=%d audio-open=%d reader=%u live-log=%u render-worker=%u\n",int(n),g_music_threads_open.load(),
             g_audio_threads_open.load(),unsigned(g_asset_reader_thread!=nullptr),unsigned(g_live_log_thread!=nullptr),unsigned(g_render_worker_thread!=nullptr));}
        outrun::switch_runtime::startup_mark("exit: log writer");
        std::fflush(nullptr);outrun::switch_runtime::switch_async_log_stop();
        outrun::switch_runtime::startup_mark("exit: file systems");
        release_filesystems();
        restore_clocks();stop_vibration();
        {u64 h=0;if(R_SUCCEEDED(svcGetInfo(&h,InfoType_ResourceLimit,INVALID_HANDLE,0))&&h){s64 t=0,s=0;svcGetResourceLimitCurrentValue(&t,Handle(h),LimitableResource_Threads);svcGetResourceLimitCurrentValue(&s,Handle(h),LimitableResource_Sessions);outrun::switch_runtime::startup_mark("pool threads at exit",unsigned(t));outrun::switch_runtime::startup_mark("pool sessions at exit",unsigned(s));svcCloseHandle(Handle(h));}}
        outrun::switch_runtime::startup_mark("exit");
        if(nxlink_stdio)socketExit();
        std::_Exit(rc==0u?0:3);
    }
#endif
    const auto renderer_stats=outrun::switch_runtime::switch_renderer_stats(renderer);
    const auto pc_scene_error=outrun::switch_runtime::switch_renderer_pc_error(renderer);
    const std::string pc_scene_summary=rt::pc_scene_summary(diag);
#if defined(OR2_HOST_NRO)
    if(std::getenv("OR2_HOST_AREA"))std::fprintf(stderr,"race area report:\n%s",outrun::platform::native_race_area_report(context).c_str()); // race AREA/SKY
    if(std::getenv("OR2_HOST_RACE"))std::fprintf(stderr,"race manager report:\n%s",outrun::platform::native_race_manager_report(context).c_str()); // race manager (event 359)
#endif
    diag.pc_scene.reset();
    const outrun::driving::Bytes event36_object(context.event_function36.object.data(),context.event_function36.object.size());
    const auto event36_owner_state=event36_object.u32(0x218u);
    const auto event36_loader_stage=event36_object.u32(0x0000u);
    const auto stage12_list_count=event36_object.u32(0x0484u);
    const auto stage12_first_handle=event36_object.u32(0x0284u);
    const auto state2_gate_handle=event36_object.u32(0x0488u);
    outrun::switch_runtime::switch_renderer_shutdown(renderer);diag.presenter=nullptr;active_renderer=nullptr;
    // A player's exit (B, then OK) goes straight back to the Homebrew Menu: the result report
    // is only written to OutRunSwitch.log. The text screen (and its wait for L+R+Plus) is kept
    // for development runs (autoplay.txt). The console's framebuffer is not allocated again at
    // exit for players: the game's heap may no longer have room for it.
    const bool report_screen=rt::autoplay().on;
    if(report_screen){open_console();console_live=true;}
    const auto& ev405=context.event_state.slots[405];
    const auto& frontend=context.event_function36;
    const bool state2_children=frontend.state2_frames>0u&&
        frontend.state2_transition_ticks==frontend.state2_frames&&
        frontend.state2_ui_state_ticks==frontend.state2_frames&&
        frontend.state2_ui_ticks==frontend.state2_frames&&
        frontend.state2_embedded_ticks==frontend.state2_frames&&
        frontend.state2_gate_ticks==frontend.state2_frames&&
        frontend.state2_runtime_transition_ticks==frontend.state2_frames&&
        frontend.state2_queue_ticks==frontend.state2_frames&&
        frontend.state2_shutdown_ticks==frontend.state2_frames;
    const bool frontend_token_valid=(renderer_stats.frontend_token>>16u)==0x44u&&
        (renderer_stats.frontend_token&0xffffu)<224u;
    const bool frontend_rendered=renderer_stats.frontend_textures==129u&&
        renderer_stats.frontend_scenes==224u&&frontend_token_valid&&
        renderer_stats.frontend_scene_width==outrun::platform::FrontendPreviewSceneWidth&&
        renderer_stats.frontend_scene_height==outrun::platform::FrontendPreviewSceneHeight&&
        renderer_stats.frontend_frames>0u&&
        diag.frontend_gate_open&&
        renderer_stats.frontend_frames+renderer_stats.loading_frames+
            renderer_stats.unowned_frames==renderer_stats.frames;
    const bool game_transition_passed=context.mode_state.current==16u&&
        context.mode_state.previous==32u&&context.mode_state.transition_pending==0u&&
        context.mode_state.init_callbacks==2u&&
        context.mode_state.control_callbacks==renderer_stats.frames&&
        context.mode_state.exit_callbacks==1u&&
        context.mode_state.sumo_fe_reset_calls==1u&&
        context.mode_state.sumo_fe_event_setup_calls==1u&&
        context.mode_state.sumo_fe_event_close_calls==1u&&
        context.mode_state.sumo_fe_game_requests==1u&&
        context.mode_state.sumo_fe_owner_command_polls>0u&&
        context.mode_state.sumo_fe_last_owner_command==16u&&
        event36_object.u32(0x21cu)==0xffffffffu&&
        context.game_mode.active&&context.game_mode.init_calls==1u&&
        context.game_mode.control_calls>0u&&context.game_mode.exit_calls==0u&&
        context.game_mode.previous_mode==32u&&
        context.game_mode.empty_440d90_calls==1u&&
        context.game_mode.global_effect_calls==1u&&
        context.game_mode.global_effect_last==0x82u&&
        context.game_mode.timing_reset_calls==1u&&
        context.game_mode.owner_command_polls==context.game_mode.control_calls&&
        context.game_mode.menu_state_polls==context.game_mode.control_calls&&
        diag.event_406_init==1u&&diag.event_406_ctrl>0u&&diag.event_406_dest==1u&&
        context.event_state.slots[406].flags==0u;
    const bool course_runtime_passed=context.game_mode.course_load_calls==1u&&
        context.game_mode.course_load_success==1u&&
        context.game_mode.course_read_calls==1u&&
        context.game_mode.course_bytes==outrun::platform::CourseCvtBlobBytes&&
        context.game_mode.course_provider_loaded&&
        context.game_mode.course_loader_phase==3u&&
        context.game_mode.course_load.force_sync_7d2d8c==1u&&
        context.game_mode.course_runtime.active_count_7d33c4==outrun::platform::CourseCvtRecordCount&&
        context.game_mode.course_runtime.max_depth_7d33c0==4&&
        context.game_mode.course_runtime.selected_index==0&&
        context.game_mode.course_runtime.selected_copy_active&&
        context.game_mode.course_matrix_ready;
    const bool course_collision_passed=course_collision.quads.size()==5597u&&
        course_collision.pc_coli0200.size()==835204u&&
        context.game_mode.gameplay_ground_queries>=context.game_mode.control_calls*4u&&
        context.game_mode.gameplay_ground_hits>0u&&
        context.game_mode.gameplay_ground_hits+context.game_mode.gameplay_ground_rejects==context.game_mode.gameplay_ground_queries&&
        context.game_mode.gameplay_sweep_poses>=context.game_mode.control_calls&&
        context.game_mode.gameplay_pose_filter.initialized&&context.game_mode.gameplay_pose_filter.updates>0u&&
        context.game_mode.gameplay_pose_filter.max_applied_angle<=0.01801f&&
        context.game_mode.gameplay_pose_filter.max_applied_height<=0.02501f;
    const outrun::driving::Bytes pc_vehicle_event(
        context.game_mode.gameplay_vehicle.event.data(),context.game_mode.gameplay_vehicle.event.size());
    const bool pc_vehicle_passed=context.game_mode.gameplay_vehicle.initialized&&
        context.game_mode.gameplay_vehicle.retail_driving_data&&
        context.game_mode.gameplay_vehicle.retail_car_id==outrun::platform::DrivingPackV1LegacyCarId&&
        context.game_mode.gameplay_vehicle.retail_parameter_column==outrun::platform::DrivingPackV1LegacyColumn&&
        context.game_mode.gameplay_vehicle.frames==context.game_mode.gameplay_frames&&
        context.game_mode.gameplay_frames==context.game_mode.control_calls&&
        context.game_mode.gameplay_vehicle.operation_input_calls==context.game_mode.gameplay_vehicle.frames&&
        context.game_mode.gameplay_vehicle.steering_calls==context.game_mode.gameplay_vehicle.frames&&
        context.game_mode.gameplay_vehicle.transmission_calls==context.game_mode.gameplay_vehicle.frames&&
        context.game_mode.gameplay_vehicle.engine_torque_calls==context.game_mode.gameplay_vehicle.frames&&
        context.game_mode.gameplay_vehicle.brake_pressure_calls==context.game_mode.gameplay_vehicle.frames&&
        context.game_mode.gameplay_vehicle.suspension_force_calls==context.game_mode.gameplay_vehicle.frames&&
        context.game_mode.gameplay_vehicle.tire_load_calls==context.game_mode.gameplay_vehicle.frames&&
        context.game_mode.gameplay_vehicle.driving_control_calls==context.game_mode.gameplay_vehicle.frames&&
        context.game_mode.gameplay_vehicle.road_mu_calls==context.game_mode.gameplay_vehicle.frames&&
        context.game_mode.gameplay_vehicle.road_contact_frames==context.game_mode.gameplay_vehicle.frames&&
        context.game_mode.gameplay_vehicle.road_contact_wheel_hits>=context.game_mode.gameplay_vehicle.frames*3u&&
        context.game_mode.gameplay_vehicle.wheel_angle_updates==context.game_mode.gameplay_vehicle.frames*4u&&
        context.game_mode.gameplay_vehicle.steering_full_lock>900u&&
        context.game_mode.gameplay_vehicle.steering_full_lock<1400u&&
        context.game_mode.gameplay_vehicle_output.steering_full_lock==context.game_mode.gameplay_vehicle.steering_full_lock&&
        pc_vehicle_event.u32(0x2b4u)==0xdead0001u&&
        std::isfinite(context.game_mode.gameplay_steering_normalized)&&
        std::isfinite(context.game_mode.gameplay_yaw_step)&&
        std::fabs(context.game_mode.gameplay_steering_normalized)<=1.0f&&
        std::isfinite(context.game_mode.gameplay_vehicle_output.engine_rpm)&&
        std::isfinite(context.game_mode.gameplay_vehicle_output.drive_torque)&&
        std::isfinite(context.game_mode.gameplay_vehicle_output.brake_pressure)&&
        context.game_mode.gameplay_vehicle_output.full_driving_control&&
        (context.game_mode.gameplay_vehicle_output.road_contact_mask&0x0fu)!=0u&&
        context.game_mode.gameplay_vehicle_output.gear>=1u&&context.game_mode.gameplay_vehicle_output.gear<=6u;
    const auto asset_bytes=[&](std::uint32_t id,std::uint32_t mode){
        std::string ignored;
        const auto* asset=outrun::platform::retail_asset_lookup(retail,id,mode,&ignored);
        return asset?asset->bytes.size():std::size_t{0};
    };
    const auto expected_loader_bytes=asset_bytes(0xbau,2u)+asset_bytes(0xbbu,2u);
    const auto expected_shared_bytes=asset_bytes(0x2cu,8u)+asset_bytes(0x33u,8u)+asset_bytes(0x48u,8u);
    const auto expected_frontend_bytes=asset_bytes(0x44u,9u);
    constexpr std::array<std::uint32_t,10> meter_ids{{
        0x23u,0x24u,0x25u,0x26u,0x27u,0x28u,0x29u,0x2au,0x30u,0x31u}};
    std::uint32_t meter_archive_count=0u;
    std::size_t meter_archive_bytes=0u;
    for(const auto id:meter_ids){
        const auto bytes=asset_bytes(id,8u);
        if(bytes!=0u){++meter_archive_count;meter_archive_bytes+=bytes;}
    }
    const auto optional_effect_bytes=asset_bytes(0x3cu,9u);
    const bool scene_resource_pack_complete=meter_archive_count==meter_ids.size()&&
        optional_effect_bytes!=0u;
    const bool loader_bytes_match=expected_loader_bytes!=0u&&expected_shared_bytes!=0u&&
        expected_frontend_bytes!=0u&&context.event_function36.loader_ready_bytes==expected_loader_bytes&&
        context.event_function36.shared_ready_bytes==expected_shared_bytes&&
        context.event_function36.frontend_ready_bytes==expected_frontend_bytes;
const bool core_passed=loader_bytes_match&&rc==0u&&ev405.function_id==36u&&ev405.ctrl_callback==0x49e4a0u&&renderer_stats.frames>=4u&&course_collision_passed&&pc_vehicle_passed&&frontend_rendered&&game_transition_passed&&course_runtime_passed&&context.event_function36.init_calls==1u&&context.event_function36.control_calls==renderer_stats.frames&&context.event_function36.display_calls==renderer_stats.frames&&event36_owner_state==2u&&event36_loader_stage==14u&&context.event_function36.loader_begin_calls==1u&&context.event_function36.loader_request_calls==2u&&context.event_function36.loader_ready_count==2u&&context.event_function36.loader_ready_bytes==expected_loader_bytes&&context.event_function36.loader_stage4_passes==1u&&context.event_function36.loader_resource_pending==0u&&context.event_function36.shared_loader.stage_83db18==6u&&context.event_function36.shared_loader_calls==1u&&context.event_function36.shared_last_result==1u&&context.event_function36.shared_resource_requests==3u&&context.event_function36.shared_last_resource==0x48u&&context.event_function36.shared_last_mode==8u&&context.event_function36.shared_ready_count==3u&&context.event_function36.shared_ready_bytes==expected_shared_bytes&&context.event_function36.shared_resource_pending==0u&&context.event_function36.shared_release_calls==3u&&context.event_function36.shared_table_reset_calls==1u&&context.event_function36.shared_finalize_calls==1u&&context.event_function36.frontend_resource_requests==1u&&context.event_function36.frontend_ready_count==1u&&context.event_function36.frontend_ready_bytes==expected_frontend_bytes&&context.event_function36.frontend_resource_pending==0u&&context.event_function36.frontend_release_calls==1u&&context.event_function36.select_table_open_calls==1u&&context.event_function36.select_table_read_calls==1u&&context.event_function36.select_table_close_calls==1u&&context.event_function36.select_table_bytes==outrun::platform::LoaderAssetSelectTableBytes&&context.event_function36.frontend_init_calls==2u&&context.event_function36.frontend_async_polls==1u&&context.event_function36.frontend_bulk_polls==1u&&context.event_function36.frontend_bulk_requests==outrun::platform::LoaderAssetFrontendScriptCount&&context.event_function36.frontend_bulk_ready_count==outrun::platform::LoaderAssetFrontendScriptCount&&context.event_function36.frontend_bulk_ready_bytes==outrun::platform::LoaderAssetFrontendScriptBytes&&context.event_function36.frontend_bulk_pending==0u&&context.event_function36.frontend_bulk_format_calls==60u&&context.event_function36.frontend_bulk_bind_calls==4u&&context.event_function36.frontend_bulk_last_lane==63u&&context.event_function36.loader_stage12_passes==1u&&context.event_function36.loader_stage12_body_calls==1u&&context.event_function36.loader_stage14_passes==1u&&stage12_list_count>=1u&&stage12_first_handle!=0u&&stage12_first_handle==context.event_function36.stage12_last_handle&&context.event_function36.stage12_global_init_calls==1u&&context.event_function36.stage12_embedded_init_calls==1u&&context.event_function36.stage12_embedded_reset_calls==1u&&context.event_function36.stage12_dispatch_calls==1u&&context.event_function36.stage12_factory_allocate_calls==1u&&context.event_function36.stage12_factory_construct_calls==1u&&context.event_function36.stage12_ready_checks>=1u&&context.event_function36.stage12_transition_init_calls==1u&&context.event_function36.stage12_scene_init_calls==1u&&context.event_function36.stage12_manager_reset_calls==1u&&context.event_function36.stage12_audio_calls==0u&&context.event_function36.stage12_optional_calls==0u&&state2_children&&frontend.state2_ui_invalid_calls==0u&&frontend.frontend_handle_count>=1u&&frontend.frontend_welcome_control_calls>0u&&frontend.state2_selector_calls==frontend.state2_frames&&!diag.render_failed;
    const char* result_log_path=nullptr;int result_log_error=0;
    std::FILE* result_log=open_result_log(result_log_path,result_log_error);
    const bool passed=core_passed&&scene_resource_pack_complete&&result_log!=nullptr;
    const bool start_attempted=context.start_mode.original_route_requests!=0u;
    const bool start_probe=start_attempted&&context.start_mode.init_calls!=0u&&
        context.start_mode.stage==5u&&
        context.start_mode.scene_owner_stage==61u&&
        context.start_mode.scene_owner_sprite_requests==1u&&
        context.start_mode.scene_owner_sprite_bytes==asset_bytes(0x2bu,8u)&&
        context.start_mode.scene_owner_missing_service==0x004b00d0u&&
        renderer_stats.loading_scenes==9u&&renderer_stats.loading_textures==5u&&
        renderer_stats.loading_draws==171u&&renderer_stats.loading_frames>0u&&
        rc==0u&&!diag.render_failed&&result_log!=nullptr;
    const bool menu_partial=!start_attempted&&context.mode_state.current==32u&&
        rc==0u&&renderer_stats.frontend_frames>0u&&
        frontend.state2_frames>0u&&frontend.frontend_welcome_control_calls>0u&&
        frontend.state2_ui_open_calls>0u&&
        frontend.state2_ui_valid_calls==frontend.state2_ui_open_calls&&
        !diag.render_failed&&result_log!=nullptr;
    outrun::platform::translated_count_dump();   // OR2_TR_COUNT, before the long report
    result_printf(result_log,"OutRunSwitch r155 - original welcome and frontend stack integration\n\n");
    result_printf(result_log,"verdict=%s\n",
        start_probe||menu_partial||passed?"PARTIAL":"FAIL");
    result_printf(result_log,"checks: collision=%u pc_vehicle=%u frontend=%u game_transition=%u course_runtime=%u loader_bytes=%u log=%u\n",
        unsigned(course_collision_passed),unsigned(pc_vehicle_passed),
        unsigned(frontend_rendered),unsigned(game_transition_passed),
        unsigned(course_runtime_passed),unsigned(loader_bytes_match),
        unsigned(result_log!=nullptr));
    result_printf(result_log,"scope=%s; retail assets/cache verified, natural frontend/title route remains fail-closed\n",
                  start_attempted?"source-backed START probe":"asset/bootstrap/render diagnostic");
    result_printf(result_log,"START loading: %zu bytes built in memory\n",data.start_loading.size());
    result_printf(result_log,"scene-owner archives: meters=%u/10 bytes=%u optional_effect_3C/9=%u pack_complete=%u\n",
        meter_archive_count,unsigned(meter_archive_bytes),unsigned(optional_effect_bytes),
        unsigned(scene_resource_pack_complete));
    result_printf(result_log,"controls: A=PC frontend confirm, B=cancel, D-pad=navigate, X=race view, +=PC confirm/START, L+R+Plus=exit\n");
    result_printf(result_log,"route: START_probe=%u X/Y_bypasses=disabled; original menu controller=partial\n",
        context.start_mode.original_route_requests);
    result_printf(result_log,"welcome controls=%u scene=%08x choice=%08x frame=%.1f stack push=%u pop=%u missing_key=%u missing_action=%08x\n",
        frontend.frontend_welcome_control_calls,frontend.frontend_welcome_scene_token,
        frontend.frontend_choice_scene_token,double(frontend.frontend_choice_scene_frame),
        frontend.frontend_stack_pushes,frontend.frontend_stack_pops,
        frontend.frontend_last_missing_key,frontend.frontend_last_missing_action);
    result_printf(result_log,"frontend overlay token=%08x draws=%u frames=%u\n",
        renderer_stats.frontend_overlay_token,renderer_stats.frontend_overlay_draws,
        renderer_stats.frontend_overlay_frames);
    result_printf(result_log,"title movie request=%d decoded=%llu displayed=%u boot_clear=%u error=%s\n",
        frontend.frontend_movie_request,(unsigned long long)diag.movie_decoded_total,
        renderer_stats.movie_frames,renderer_stats.unowned_frames,diag.movie_error.c_str());
    outrun::switch_runtime::frame_profile_report(result_log);
    result_printf(result_log,"shared audio submitted=%llu stereo frames at 48000 Hz latency_cap_drops=%llu dropped_frames=%llu mixer_thread_pumps=%llu\n",
        (unsigned long long)audio.submitted_frames(),(unsigned long long)diag.audio_drops,(unsigned long long)diag.audio_dropped,(unsigned long long)rt::audio_thread().pumps.load());
    result_printf(result_log,"MENU PCM commands=%llu starts=%llu saturated=%llu stops=%llu mixed=%llu movie=%llu\n",
        (unsigned long long)diag.menu_audio.stats.commands,(unsigned long long)diag.menu_audio.stats.starts,
        (unsigned long long)diag.menu_audio.stats.saturated,(unsigned long long)diag.menu_audio.stats.stops,
        (unsigned long long)diag.menu_audio.stats.mixed_frames,(unsigned long long)diag.menu_audio.stats.movie_frames);
    result_printf(result_log,"%s\n",context.pc_sound.status().c_str());
    result_printf(result_log,"%s\n",outrun::platform::native_race_traffic_status(context).c_str());
    {const auto& g=outrun::platform::native_race_ghosts(context);
        result_printf(result_log,"car displays (ghost/traffic 4AE5F0/4ADAC0) displays=%u shadows=%u objects=%u faults=%u error=%s\n",g.displays,g.shadows,g.objects_drawn,g.display_faults,g.display_error.c_str());}
    result_printf(result_log,"music decoder=%u requests=%u stops=%u started=%u failed=%u last_track=%u frames=%llu loops=%llu rate=%u error=%s mix_error=%s\n",
        unsigned(outrun::platform::MusicStream::decoder_available()),frontend.music_play_requests,frontend.music_stop_requests,
        diag.music_starts,diag.music_failures,diag.music_track,(unsigned long long)diag.menu_audio.music().stats.frames,
        (unsigned long long)diag.menu_audio.music().stats.loops,diag.menu_audio.music().stats.rate,diag.music_error.c_str(),diag.menu_audio.music_error().c_str());
    result_printf(result_log,"PC profiles queried=%u loaded=%u invalid=%u selected=%u active=%u next_key=%u\n",
        unsigned(frontend.frontend_profiles.queried),frontend.frontend_profiles.loaded_count,
        frontend.frontend_profiles.invalid_files,frontend.frontend_profiles.selected,
        unsigned(frontend.frontend_profiles.active_loaded),
        outrun::platform::frontend_profiles_next_key(frontend.frontend_profiles));
    result_printf(result_log,"START requested=%u init=%u ctrl=%u stage=%u resource=%02x/2 ready=%u bytes=%u course=%u/%u events=%u race=%u route=%u countdown=%d game_requests=%u missing=%08x waits=%u\n",
                  context.start_mode.original_route_requests,context.start_mode.init_calls,
                  context.start_mode.control_calls,context.start_mode.stage,
                  context.start_mode.resource_id,context.start_mode.resource_ready,
                  context.start_mode.resource_bytes,
                  context.start_mode.course_load_success,context.start_mode.course_load_attempts,
                  context.start_mode.event_open_count,context.start_mode.race_event_count,
                  context.start_mode.stage60_route,context.start_mode.mode_countdown_780250,
                  context.start_mode.game_requests,context.start_mode.last_missing_service,
                  context.start_mode.gate_waits);
    result_printf(result_log,"START scene owner 49BA80 calls=%u stage=%u sprite 2B/8 requests=%u bytes=%u next service=%08x\n",
        context.start_mode.scene_owner_calls,context.start_mode.scene_owner_stage,
        context.start_mode.scene_owner_sprite_requests,
        context.start_mode.scene_owner_sprite_bytes,
        context.start_mode.scene_owner_missing_service);
    result_printf(result_log,"START scene audio reset=%u channels_active=%u command=%u phase=%u scheduler_passes=%u sound_checks=%u stage22_requests=%u\n",
        context.start_mode.scene_owner_audio_resets,
        context.start_mode.scene_owner_audio_channels_active,
        context.start_mode.scene_owner_audio_command,
        context.start_mode.scene_owner_audio_phase,
        context.start_mode.scene_owner_scheduler_passes,
        context.start_mode.scene_owner_sound_checks,
        context.start_mode.scene_owner_stage22_requests);
    result_printf(result_log,"START scene resources requests=%u bytes=%u releases=%u selected_meter=%02x/8 scene_state=%u known=%u marker=%d\n",
        context.start_mode.scene_owner_resource_count,
        context.start_mode.scene_owner_resource_bytes,
        context.start_mode.scene_owner_release_count,
        context.start_mode.scene_owner_meter_id,
        context.start_mode.scene_state_8421c0,
        context.start_mode.scene_state_8421c0_known?1u:0u,
        context.start_mode.scene_owner_course_marker);
    result_printf(result_log,"START world descriptor=%u ids=%03x/%03x/%03x ready=%u stage51_requests=%u\n",
        context.start_mode.scene_owner_world_descriptor_index,
        context.start_mode.scene_owner_world_ids[0],
        context.start_mode.scene_owner_world_ids[1],
        context.start_mode.scene_owner_world_ids[2],
        context.start_mode.scene_owner_world_ids_ready?1u:0u,
        context.start_mode.scene_owner_stage51_requests);
    result_printf(result_log,"START world source=%u collision state=%u requests=%u bytes=%u reset=%u env=%u/%u bytes=%u\n",
        world_source_path.empty()?0u:1u,
        context.start_mode.scene_owner_collision_state,
        context.start_mode.scene_owner_collision_requests,
        context.start_mode.scene_owner_collision_bytes,
        context.start_mode.scene_owner_world_reset_count,
        context.start_mode.scene_owner_environment_ready,
        context.start_mode.scene_owner_environment_requests,
        context.start_mode.scene_owner_environment_bytes);
    const auto& environment=context.start_mode.scene_owner_environment;
    result_printf(result_log,"START native environment inputs=%u initialized=%u fixups=%u phase=%u spline=%u active=%u error=%s\n",
        environment.inputs_ready()?1u:0u,environment.initialized()?1u:0u,
        context.start_mode.scene_owner_environment_fixups,
        context.start_mode.environment_phase_7d28c8,
        environment.layout().spline_records,environment.layout().spline_active,
        context.start_mode.scene_owner_environment_error.empty()?"none":
            context.start_mode.scene_owner_environment_error.c_str());
    result_printf(result_log,"PC renderer device=%s callbacks=%u %s\n",
        pc_scene_error.empty()?"ok":pc_scene_error.c_str(),diag.pc_scene_callbacks,pc_scene_summary.c_str());
    result_printf(result_log,"%s\n",outrun::platform::native_race_sound_status(context).c_str());
    result_printf(result_log,"%s\n",outrun::platform::native_sprite2d_status(context).c_str());
    result_printf(result_log,"%s",outrun::platform::native_race_hud_report(context).c_str());
    result_printf(result_log,"START geometry allocations=%u/%u bytes=%u states=%u/%u resets=%u error=%s\n",
        context.start_mode.scene_owner_course_object_ready,
        context.start_mode.scene_owner_course_object_requests,
        context.start_mode.scene_owner_course_object_bytes,
        context.start_mode.scene_owner_course_object_states[0],
        context.start_mode.scene_owner_course_object_states[1],
        context.start_mode.scene_owner_course_objects_reset_count,
        context.start_mode.scene_owner_course_object_error.empty()?"none":
            context.start_mode.scene_owner_course_object_error.c_str());
    const auto& selected_world=context.start_mode.scene_owner_course_world;
    const bool selected_root=selected_world.lane_loaded(0u);
    const auto selected_layout=selected_root?selected_world.lane(0u).pc_layout:
        outrun::platform::CourseCollisionLayout{};
    result_printf(result_log,"START native collision root=%u query_ready=%u polygons=%u primary=%u lengths=%u error=%s\n",
        selected_root?1u:0u,selected_world.query_ready()?1u:0u,
        selected_layout.polygon_count,selected_layout.primary_polygon_count,
        selected_layout.primary_length_count,
        context.start_mode.scene_owner_collision_error.empty()?"none":
            context.start_mode.scene_owner_collision_error.c_str());
    result_printf(result_log,"START race mapping=%u/%u key=%u/%u known=%u record=%u course_records=%u\n",
        race_assets_path.empty()?0u:1u,race_assignment_path.empty()?0u:1u,
        context.start_mode.scene_owner_race_key,
        context.start_mode.scene_owner_race_sub_key,
        context.start_mode.scene_owner_race_key_known?1u:0u,
        context.start_mode.scene_owner_race_record_index,
        context.start_mode.scene_owner_race_course_count);
    result_printf(result_log,"SUMO_FE source=224 scenes; full-screen static first-frame pack=124 scenes/2428 draws/82 textures\n");
    result_printf(result_log,"metadata: %s\ncourse collision: %s\nSTART loading: %s\nloader assets: %s\ncourse assets: %s\nstage17 assets: %s\ndriving data: %s\n",metadata_path.c_str(),course_collision_path.c_str(),"in memory",loader_assets_path.c_str(),course_assets_path.c_str(),stage17_assets_path.c_str(),driving_data_path.c_str());
    result_printf(result_log,"race routes: %s\nrace assignment: %s\n",
        race_assets_path.empty()?"unavailable":race_assets_path.c_str(),
        race_assignment_path.empty()?"unavailable":race_assignment_path.c_str());
    result_printf(result_log,"world source: %s\n",
        world_source_path.empty()?"unavailable":world_source_path.c_str());
    result_printf(result_log,"START loading authored scenes=%u textures=%u draws=%u GPU frames=%u selected=%u (static first frame; canvas-clipped, vertical DDS)\n",
        renderer_stats.loading_scenes,renderer_stats.loading_textures,
        renderer_stats.loading_draws,renderer_stats.loading_frames,
        0u);
    result_printf(result_log,"asset byte verification=%u loader=%u/%u shared=%u/%u frontend=%u/%u\n",
        unsigned(loader_bytes_match),context.event_function36.loader_ready_bytes,
        unsigned(expected_loader_bytes),context.event_function36.shared_ready_bytes,
        unsigned(expected_shared_bytes),context.event_function36.frontend_ready_bytes,
        unsigned(expected_frontend_bytes));
    result_printf(result_log,"runtime rc=%u frames=%u calls=%u cleanup=%u\n",rc,context.completed_frames,diag.calls,diag.cleanup_calls);
    result_printf(result_log,"event405 function=%u ctrl=%08x flags=%u\n",ev405.function_id,ev405.ctrl_callback,unsigned(ev405.flags));
    result_printf(result_log,"events=%u event405 init=%u ctrl=%u last=%u/%08x\n",diag.event_callbacks,diag.event_405_init,diag.event_405_ctrl,diag.last_event,diag.last_callback);
    result_printf(result_log,"event406 movie function51 init=%u ctrl=%u dest=%u flags=%u\n",
        diag.event_406_init,diag.event_406_ctrl,diag.event_406_dest,
        unsigned(context.event_state.slots[406].flags));
    result_printf(result_log,"input polls=%u seen=%016llx\n",native_input.sample_calls,(unsigned long long)diag.seen_buttons);
    result_printf(result_log,"deko3d frames=%u failed=%u\n",renderer_stats.frames,unsigned(diag.render_failed));
    result_printf(result_log,"frontend scene token=%08x size=%ux%u textures=%u scenes=%u draws=%u frames=%u\n",
        renderer_stats.frontend_token,renderer_stats.frontend_scene_width,
        renderer_stats.frontend_scene_height,renderer_stats.frontend_textures,
        renderer_stats.frontend_scenes,renderer_stats.frontend_draws,renderer_stats.frontend_frames);
    result_printf(result_log,"authored frontend animation updates=%u frame=%.1f last=%.1f complete=%u START updates=%u frame=%.1f\n",
        renderer_stats.frontend_animation_updates,
        renderer_stats.frontend_animation_frame,
        renderer_stats.frontend_animation_last_frame,
        renderer_stats.frontend_animation_complete,
        renderer_stats.loading_animation_updates,
        renderer_stats.loading_animation_frame);
    result_printf(result_log,"frontend PC sprite instances=%u draws=%u frames=%u missing_ui=%08x\n",
        renderer_stats.frontend_instances,renderer_stats.frontend_instance_draws,
        renderer_stats.frontend_instance_frames,context.event_function36.frontend_ui_missing_pc);
    result_printf(result_log,"diagnostic frontend view transitions=%u visible=%u gate=%u scene_changes=%u\n",
        diag.frontend_view_toggles,
        unsigned(diag.frontend_visible),unsigned(diag.frontend_gate_open),
        renderer_stats.frontend_scene_changes);
    result_printf(result_log,"frontend owner index=%u token=%08x diagnostic_navigation=%u PC_confirm=%u preview=%u cancel=%u committed=%u\n",
        frontend.frontend_menu_index,frontend.frontend_menu_token,
        frontend.frontend_menu_navigation,frontend.frontend_menu_confirms,
        frontend.frontend_menu_preview_requests,
        frontend.frontend_menu_cancels,unsigned(frontend.frontend_menu_committed));
    result_printf(result_log,"course camera eye=%.2f/%.2f/%.2f speed=%.3f yaw=%.3f\n",
        context.game_mode.gameplay_camera_eye[0],
        context.game_mode.gameplay_camera_eye[1],context.game_mode.gameplay_camera_eye[2],
        context.game_mode.gameplay_speed,context.game_mode.gameplay_yaw);
    result_printf(result_log,"vehicle position=%.2f/%.2f/%.2f normal=%.3f/%.3f/%.3f spin=%d\n",
        context.game_mode.gameplay_position[0],context.game_mode.gameplay_position[1],context.game_mode.gameplay_position[2],
        context.game_mode.gameplay_ground_normal[0],context.game_mode.gameplay_ground_normal[1],context.game_mode.gameplay_ground_normal[2],
        static_cast<int>(context.game_mode.gameplay_vehicle_output.wheels[0].spin));
    result_printf(result_log,"pc vehicle frames=%u input=%u steer=%u transmission=%u wheel_angles=%u gear=%u angle=%d\n",
        context.game_mode.gameplay_vehicle.frames,context.game_mode.gameplay_vehicle.operation_input_calls,
        context.game_mode.gameplay_vehicle.steering_calls,context.game_mode.gameplay_vehicle.transmission_calls,
        context.game_mode.gameplay_vehicle.wheel_angle_updates,context.game_mode.gameplay_vehicle_output.gear,
        static_cast<int>(context.game_mode.gameplay_vehicle_output.steering_angle));
    result_printf(result_log,"pc steering full_lock=%u normalized=%.4f yaw_step=%.6f peak=%.4f/%.6f\n",
        static_cast<unsigned>(context.game_mode.gameplay_vehicle.steering_full_lock),
        context.game_mode.gameplay_steering_normalized,context.game_mode.gameplay_yaw_step,
        context.game_mode.gameplay_steering_peak,context.game_mode.gameplay_yaw_step_peak);
    result_printf(result_log,"pc vehicle shifts up=%u down=%u changes=%u collision_halts=%u event_ptr=%08x\n",
        context.game_mode.gameplay_vehicle.shift_up_requests,context.game_mode.gameplay_vehicle.shift_down_requests,
        context.game_mode.gameplay_vehicle.gear_changes,context.game_mode.gameplay_vehicle.rejected_motion,
        pc_vehicle_event.u32(0x2b4u));
    result_printf(result_log,"retail driving car=%u column=%u params=%u torque_tables=%u/%u brake_samples=%u\n",
        context.game_mode.gameplay_vehicle.retail_car_id,context.game_mode.gameplay_vehicle.retail_parameter_column,
        static_cast<unsigned>(driving_data.parameter_arena.size()),
        static_cast<unsigned>(driving_data.torque_tables[0].size()),
        static_cast<unsigned>(driving_data.torque_tables[1].size()),
        static_cast<unsigned>(driving_data.brake_table.size()/4u));
    result_printf(result_log,"retail drivetrain torque_calls=%u brake_calls=%u rpm=%.3f torque=%.3f pressure=%.6f\n",
        context.game_mode.gameplay_vehicle.engine_torque_calls,context.game_mode.gameplay_vehicle.brake_pressure_calls,
        context.game_mode.gameplay_vehicle_output.engine_rpm,context.game_mode.gameplay_vehicle_output.drive_torque,
        context.game_mode.gameplay_vehicle_output.brake_pressure);
    const outrun::driving::Bytes retail_parameters(
        context.game_mode.gameplay_vehicle.parameters.data(),context.game_mode.gameplay_vehicle.parameters.size());
    result_printf(result_log,"retail tach idle=%.1f redline=%.1f ceiling=%.1f rpm\n",
        retail_parameters.f32(0x15f8u)*9.5492965855f,
        retail_parameters.f32(0x1644u)*9.5492965855f,
        retail_parameters.f32(0x1690u)*9.5492965855f);
    result_printf(result_log,"four-wheel contacts frames=%u hits=%u mask=%x suspension=%u tire_load=%u driving_control=%u\n",
        context.game_mode.gameplay_vehicle.road_contact_frames,context.game_mode.gameplay_vehicle.road_contact_wheel_hits,
        context.game_mode.gameplay_vehicle_output.road_contact_mask,context.game_mode.gameplay_vehicle.suspension_force_calls,
        context.game_mode.gameplay_vehicle.tire_load_calls,context.game_mode.gameplay_vehicle.driving_control_calls);
    result_printf(result_log,"wheel forces=%.3f/%.3f/%.3f/%.3f loads=%.3f/%.3f/%.3f/%.3f\n",
        context.game_mode.gameplay_vehicle_output.suspension_forces[0],context.game_mode.gameplay_vehicle_output.suspension_forces[1],
        context.game_mode.gameplay_vehicle_output.suspension_forces[2],context.game_mode.gameplay_vehicle_output.suspension_forces[3],
        context.game_mode.gameplay_vehicle_output.tire_loads[0],context.game_mode.gameplay_vehicle_output.tire_loads[1],
        context.game_mode.gameplay_vehicle_output.tire_loads[2],context.game_mode.gameplay_vehicle_output.tire_loads[3]);
    result_printf(result_log,"road surfaces=%x/%x/%x/%x mu=%.3f/%.3f/%.3f/%.3f calls=%u\n",
        context.game_mode.gameplay_vehicle_output.road_surfaces[0],context.game_mode.gameplay_vehicle_output.road_surfaces[1],
        context.game_mode.gameplay_vehicle_output.road_surfaces[2],context.game_mode.gameplay_vehicle_output.road_surfaces[3],
        context.game_mode.gameplay_vehicle_output.road_mu[0],context.game_mode.gameplay_vehicle_output.road_mu[1],
        context.game_mode.gameplay_vehicle_output.road_mu[2],context.game_mode.gameplay_vehicle_output.road_mu[3],
        context.game_mode.gameplay_vehicle.road_mu_calls);
    result_printf(result_log,"original COLI0200 bytes=%u grid=65536 kinds=%u polygons=%u query=GetYPositionSplChk\n",
        static_cast<unsigned>(course_collision.pc_coli0200.size()),
        static_cast<unsigned>(course_collision.quads.size()),
        static_cast<unsigned>(course_collision.quads.size()));
    result_printf(result_log,"course collision quads=%u queries=%u hits=%u rejects=%u last=%u ground=%.2f chase=%.2f\n",
        static_cast<unsigned>(course_collision.quads.size()),context.game_mode.gameplay_ground_queries,
        context.game_mode.gameplay_ground_hits,context.game_mode.gameplay_ground_rejects,context.game_mode.gameplay_last_quad,
        context.game_mode.gameplay_position[1]-0.02f,context.game_mode.gameplay_chase_height);
    result_printf(result_log,"swept contacts poses=%u pose_filter=%u limited=%u/%u angle=%.5f/%.5f height_step=%.5f\n",
        context.game_mode.gameplay_sweep_poses,context.game_mode.gameplay_pose_filter.updates,
        context.game_mode.gameplay_pose_filter.normal_limited,context.game_mode.gameplay_pose_filter.height_limited,
        context.game_mode.gameplay_pose_filter.max_target_angle,context.game_mode.gameplay_pose_filter.max_applied_angle,
        context.game_mode.gameplay_pose_filter.max_applied_height);
    result_printf(result_log,"native ev36 init=%u ctrl=%u disp=%u destroy=%u\n",
        context.event_function36.init_calls,context.event_function36.control_calls,
        context.event_function36.display_calls,context.event_function36.destroy_calls);
    result_printf(result_log,"mode lifecycle current=%u previous=%u init=%u ctrl=%u exit=%u callbacks=%u\n",
        context.mode_state.current,context.mode_state.previous,
        context.mode_state.init_callbacks,context.mode_state.control_callbacks,
        context.mode_state.exit_callbacks,diag.mode_callbacks);
    result_printf(result_log,"mode32 reset=%u event406 setup=%u close=%u game_requests=%u\n",
        context.mode_state.sumo_fe_reset_calls,
        context.mode_state.sumo_fe_event_setup_calls,
        context.mode_state.sumo_fe_event_close_calls,
        context.mode_state.sumo_fe_game_requests);
    result_printf(result_log,"mode32 PC owner command polls=%u last=%08x mailbox=%08x (producer still diagnostic)\n",
        context.mode_state.sumo_fe_owner_command_polls,
        context.mode_state.sumo_fe_last_owner_command,event36_object.u32(0x21cu));
    result_printf(result_log,"game16 active=%u init=%u ctrl=%u exit=%u previous=%u\n",
        unsigned(context.game_mode.active),context.game_mode.init_calls,
        context.game_mode.control_calls,context.game_mode.exit_calls,
        context.game_mode.previous_mode);
    result_printf(result_log,"game16 resume=%u/%u empty440d90=%u effect=%u/%x timing_reset=%u polls=%u/%u\n",
        context.game_mode.event_resume_calls,context.game_mode.event_resume_slots,
        context.game_mode.empty_440d90_calls,context.game_mode.global_effect_calls,
        context.game_mode.global_effect_last,context.game_mode.timing_reset_calls,
        context.game_mode.owner_command_polls,context.game_mode.menu_state_polls);
    result_printf(result_log,"game16 PC owner command last=%08x\n",
        context.game_mode.last_owner_command);
    result_printf(result_log,"course load=%u success=%u reads=%u bytes=%u provider=%u phase=%u sync=%u\n",
        context.game_mode.course_load_calls,context.game_mode.course_load_success,
        context.game_mode.course_read_calls,context.game_mode.course_bytes,
        unsigned(context.game_mode.course_provider_loaded),context.game_mode.course_loader_phase,
        context.game_mode.course_load.force_sync_7d2d8c);
    result_printf(result_log,"course descriptors=%u/%u records=%d depth=%d selected=%d copy=%u matrix=%u\n",
        static_cast<unsigned>(course_assets.descriptors.primary_count),
        static_cast<unsigned>(course_assets.descriptors.secondary_count),
        context.game_mode.course_runtime.active_count_7d33c4,
        context.game_mode.course_runtime.max_depth_7d33c0,
        context.game_mode.course_runtime.selected_index,
        unsigned(context.game_mode.course_runtime.selected_copy_active),
        unsigned(context.game_mode.course_matrix_ready));
    result_printf(result_log,"ev36 owner state=%u loader stage=%u\n",event36_owner_state,event36_loader_stage);
    result_printf(result_log,"loader begin=%u requests=%u last=%x/%u\n",
        context.event_function36.loader_begin_calls,
        context.event_function36.loader_request_calls,
        context.event_function36.loader_last_request,
        context.event_function36.loader_last_request_mode);
    result_printf(result_log,"loader ready=%u bytes=%u gate=%u pending=%u\n",
        context.event_function36.loader_ready_count,
        context.event_function36.loader_ready_bytes,
        context.event_function36.loader_stage4_passes,
        context.event_function36.loader_resource_pending);
    result_printf(result_log,"shared loader stage=%u calls=%u requests=%u last=%x/%u\n",
        context.event_function36.shared_loader.stage_83db18,
        context.event_function36.shared_loader_calls,
        context.event_function36.shared_resource_requests,
        context.event_function36.shared_last_resource,
        context.event_function36.shared_last_mode);
    result_printf(result_log,"shared ready=%u bytes=%u pending=%u release=%u reset=%u final=%u\n",
        context.event_function36.shared_ready_count,
        context.event_function36.shared_ready_bytes,
        context.event_function36.shared_resource_pending,
        context.event_function36.shared_release_calls,
        context.event_function36.shared_table_reset_calls,
        context.event_function36.shared_finalize_calls);
    result_printf(result_log,"frontend request=%u ready=%u bytes=%u pending=%u release=%u\n",
        context.event_function36.frontend_resource_requests,
        context.event_function36.frontend_ready_count,
        context.event_function36.frontend_ready_bytes,
        context.event_function36.frontend_resource_pending,
        context.event_function36.frontend_release_calls);
    result_printf(result_log,"select table open=%u read=%u close=%u bytes=%u\n",
        context.event_function36.select_table_open_calls,
        context.event_function36.select_table_read_calls,
        context.event_function36.select_table_close_calls,
        context.event_function36.select_table_bytes);
    result_printf(result_log,"frontend init=%u async=%u bulk=%u stage12=%u\n",
        context.event_function36.frontend_init_calls,
        context.event_function36.frontend_async_polls,
        context.event_function36.frontend_bulk_polls,
        context.event_function36.loader_stage12_passes);
    result_printf(result_log,"frontend scripts requests=%u ready=%u bytes=%u pending=%u last=%u\n",
        context.event_function36.frontend_bulk_requests,
        context.event_function36.frontend_bulk_ready_count,
        context.event_function36.frontend_bulk_ready_bytes,
        context.event_function36.frontend_bulk_pending,
        context.event_function36.frontend_bulk_last_lane);
    result_printf(result_log,"frontend scripts format=%u binds=%u\n",
        context.event_function36.frontend_bulk_format_calls,
        context.event_function36.frontend_bulk_bind_calls);
    result_printf(result_log,"rankings menu selector=%08x modes=%u/%08x board48=%u/%08x board50=%u/%08x\n",frontend.ranking_selector_fault,
        unsigned(frontend.mode_board.constructed),frontend.mode_board.fault,unsigned(frontend.board48.constructed),frontend.board48.fault,
        unsigned(frontend.board50.constructed),frontend.board50.fault);
    {const auto& sr=frontend.showroom;const outrun::driving::Bytes o(const_cast<std::uint8_t*>(sr.object.data()),sr.object.size());
     result_printf(result_log,"showroom constructed=%u fault=%08x state=%u item_base=%d rows=%u glyphs=%u\n",
        unsigned(sr.constructed),sr.fault,o.u32(0x37c),o.i32(0xbe0),unsigned(sr.list?sr.list->size():0u),unsigned(sr.glyphs.size()));}
    result_printf(result_log,"frontend course records=%u/%u/%u/%u script_missing=%08x\n",
        frontend.frontend_course_tables[0].count,frontend.frontend_course_tables[1].count,
        frontend.frontend_course_tables[2].count,frontend.frontend_course_tables[3].count,
        frontend.frontend_bulk_missing_pc);
    result_printf(result_log,"license bank initialized=%u files=%u invalid=%u selected=%u active=%u save_path=%s\n",
        unsigned(frontend.frontend_profiles_initialized),frontend.frontend_profiles.loaded_count,
        frontend.frontend_profiles.invalid_files,frontend.frontend_profiles.selected,
        unsigned(frontend.frontend_profiles.active_loaded),frontend.frontend_save_directory.c_str());
    result_printf(result_log,"license owners key21=%u key24=%u shared_missing=%08x (effect provider pending)\n",
        outrun::driving::Bytes(license_owners.storage(21),license_owners.size(21)).u32(0x38),
        outrun::driving::Bytes(license_owners.storage(24),license_owners.size(24)).u32(0x38),
        frontend.frontend_ui_missing_pc);
    result_printf(result_log,"license persistence saves=%u deletes=%u error=%d\n",
        license_owners.save_calls(),license_owners.delete_calls(),license_owners.persistence_error());
    result_printf(result_log,"stage12 body calls=%u stage14=%u list=%u handle=%08x\n",
        context.event_function36.loader_stage12_body_calls,
        context.event_function36.loader_stage14_passes,
        stage12_list_count,stage12_first_handle);
    result_printf(result_log,"stage12 init global=%u embedded=%u/%u dispatch=%u factory=%u/%u ready=%u\n",
        context.event_function36.stage12_global_init_calls,
        context.event_function36.stage12_embedded_init_calls,
        context.event_function36.stage12_embedded_reset_calls,
        context.event_function36.stage12_dispatch_calls,
        context.event_function36.stage12_factory_allocate_calls,
        context.event_function36.stage12_factory_construct_calls,
        context.event_function36.stage12_ready_checks);
    result_printf(result_log,"stage12 final transition=%u scene=%u manager=%u audio=%u optional=%u\n",
        context.event_function36.stage12_transition_init_calls,
        context.event_function36.stage12_scene_init_calls,
        context.event_function36.stage12_manager_reset_calls,
        context.event_function36.stage12_audio_calls,
        context.event_function36.stage12_optional_calls);
    result_printf(result_log,"state2 frames=%u transition=%u ui_state=%u ui_tick=%u embedded=%u\n",
        frontend.state2_frames,frontend.state2_transition_ticks,
        frontend.state2_ui_state_ticks,frontend.state2_ui_ticks,
        frontend.state2_embedded_ticks);
    result_printf(result_log,"state2 gate=%u runtime_transition=%u queue=%u shutdown=%u selector polls=%u action=%u child_state=%u\n",
        frontend.state2_gate_ticks,frontend.state2_runtime_transition_ticks,
        frontend.state2_queue_ticks,frontend.state2_shutdown_ticks,
        frontend.state2_selector_calls,frontend.state2_selector_last_result,
        frontend.state2_selector_child_state);
    result_printf(result_log,"PC frontend key22 ctrl=%u owner_actions=%u key1_open=%u key2_open=%u gate_anim_pending=%u handle_count=%u\n",
        frontend.frontend_gate_control_calls,frontend.frontend_gate_owner_actions,
        frontend.frontend_first_menu_opens,frontend.frontend_second_menu_opens,
        frontend.frontend_gate_animation_pending,
        static_cast<unsigned>(frontend.frontend_handle_count));
    result_printf(result_log,"title key44 gate=%u construct=%u init=%u ctrl=%u controller=%u initial_ui=%u stage=%u entries=%u texts=%03x/%03x next_missing=%08x feature_mask=%08x\n",
        frontend.title_gate_ticks,frontend.title_construct_calls,frontend.title_init_calls,
        frontend.title_control_calls,frontend.title_controller_ticks,
        frontend.title_initial_ui_calls,
        (std::uint32_t(frontend.title_owner_object[0x9acu])|
         (std::uint32_t(frontend.title_owner_object[0x9adu])<<8u)|
         (std::uint32_t(frontend.title_owner_object[0x9aeu])<<16u)|
         (std::uint32_t(frontend.title_owner_object[0x9afu])<<24u)),
        static_cast<unsigned>(frontend.title_initial_ui.entry_count),
        frontend.title_initial_ui.text_ids[0],frontend.title_initial_ui.text_ids[1],
        frontend.title_last_missing_service,frontend.title_player0_feature_mask);
    result_printf(result_log,"state2 ui4447d0=%u valid=%u invalid=%u key=%u token=%08x\n",
        frontend.state2_ui_open_calls,frontend.state2_ui_valid_calls,
        frontend.state2_ui_invalid_calls,frontend.state2_ui_open_last_key,
        frontend.state2_ui_last_token);
    result_printf(result_log,"state2 ui465860=%u create=%u/%u property=%u final=%u release=%u resource=%08x\n",
        frontend.state2_ui_configure_calls,frontend.state2_ui_create3_calls,
        frontend.state2_ui_create5_calls,frontend.state2_ui_property_calls,
        frontend.state2_ui_finalize_calls,frontend.state2_ui_release_calls,
        frontend.state2_ui_resource_handle);
    result_printf(result_log,"state2 handles=%u active=%08x factory22=%u/%u/%u\n",
        static_cast<unsigned>(frontend.frontend_handle_count),state2_gate_handle,
        frontend.state2_callback_dispatch_calls,frontend.state2_factory_allocate_calls,
        frontend.state2_factory_construct_calls);
    result_printf(result_log,"state2 ready=%u quiet transition=%u configure=%u action=%u\n",
        frontend.state2_ready_checks,frontend.state2_transition_activations,
        frontend.state2_gate_configure_calls,frontend.state2_gate_action_calls);
    result_printf(result_log,"platform waits=%u polls=%u freq=%llu\n",native_platform.wait_calls,native_platform.poll_calls,(unsigned long long)native_platform.cached_frequency);
#if defined(OR2_HOST_NRO)
    {std::string u;for(const auto& [k,n]:diag.unhandled_callbacks){char b[48];std::snprintf(b,sizeof b," %u/%x x%u",unsigned(k>>32),unsigned(k),n);u+=b;}
     result_printf(result_log,"unhandled event callbacks:%s\n",u.c_str());
     std::string b2;for(const auto& [pc,n]:outrun::platform::bulk_stats().calls){char b[48];std::snprintf(b,sizeof b," %x x%u",pc,n);b2+=b;}
     result_printf(result_log,"bulk translated calls:%s\n",b2.c_str());}
#endif
    result_printf(result_log,"\nOriginal welcome and license owners/persistence are connected; effect audio and subsequent menu handlers remain incomplete. START/race are not certified playable. Missing controllers are logged, never replaced with a diagnostic drive.\n");
    if(result_log)
        result_printf(result_log,"result log: %s (written, mount_rc=%08x device=%u)\n",
            result_log_path,unsigned(sd_rc),unsigned(sd_available));
    else
        result_printf(nullptr,"result log: unavailable (mount_rc=%08x device=%u errno=%d)\n",
            unsigned(sd_rc),unsigned(sd_available),result_log_error);
    if(report_screen)result_printf(result_log,"Use L+R+Plus to exit.\n");
    if(result_log){std::fflush(result_log);std::fclose(result_log);}
    if(report_screen){consoleUpdate(nullptr);wait_for_plus(pad);}

#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)
    close_bss_stack_threads();   // before the file systems the reader uses go (see its definition)
#endif
    release_filesystems();
    if(report_screen)close_console();
#if defined(__SWITCH__)
    if(nxlink_stdio)socketExit();
#endif
    const int exit_code=start_probe||menu_partial||passed?0:3;
#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)
    // A player's exit leaves without the C++ static destructors: helper threads (asset
    // reader, arcade prefetch, live log) still wait inside objects those destructors free,
    // and quitting crashed after the game had finished. Files are flushed and the clocks
    // and vibration restored first; _Exit still closes the libnx services.
    if(!report_screen){
        std::fflush(nullptr);outrun::switch_runtime::switch_async_log_stop();
        restore_clocks();stop_vibration();
        std::_Exit(exit_code);
    }
#endif
    return exit_code;
}
