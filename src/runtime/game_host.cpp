#include "platform/scud_f40_startup.hpp"
#include "platform/pc_scene_services.hpp"
#include "enhancements/gameplay_debug_overlay.hpp"
#include "platform/gameplay_diagnostics.hpp"
#include "platform/render_capture.hpp"   // g_capture_every_frames (race_replay.hpp)
#include "enhancements/performance_overlay.hpp"
#include "enhancements/frame_rate.hpp"
#include "platform/goal_render_trace.hpp"
#include "platform/pc_model_lighting_trace.hpp"
#include "platform/draw_workload_census.hpp"
#include "platform/game_folder.hpp"   // pc/, arcade/, cache/, savegame/
#if !OR2_NATIVE_SCENE_SERVICES
#include "platform/render_worker_device.hpp"
#endif
#include "platform/pc_render_cpu_cache.hpp"
#include "platform/performance_trials.hpp"
#include "platform/structural_cpu_trials.hpp"
#if !OR2_NATIVE_SCENE_SERVICES
#include "render/d3d9_command_batch.hpp"
#endif
#include "system/port_fault.hpp"
#include "system/race_load_guard.hpp"
#include "system/fault_log.hpp"
#include "system/log_file.hpp"
#include "system/exe_image.hpp"
#include "enhancements/music_wav.hpp"
#include "enhancements/texture_packs.hpp"   // HD PACK: texture_packs_poll
#include "enhancements/pack_download.hpp"   // DOWNLOAD PACK: pack_download_poll
#include "enhancements/hud_widescreen.hpp"
#include "enhancements/video.hpp"
#include "enhancements/language.hpp"
#include "enhancements/boot_logos.hpp"
#include "enhancements/hud_toggle.hpp"
#include "enhancements/vibration.hpp"   // vibration_tick
#include "enhancements/tweaks.hpp"
#include "enhancements/camera_views.hpp"
#include "enhancements/cd_switcher.hpp"
#include "enhancements/button_icons.hpp"
#include "enhancements/view_editor.hpp"
#include "enhancements/pad_layout.hpp"
#include "enhancements/settings_rows.hpp"   // the windows' RESET button (Triangle / Y / X, F1)
#include "platform/pc_network.hpp"
#include "enhancements/online_extras.hpp"
#include "enhancements/login_protect.hpp"
#include "driving/service_hole.hpp"
#include "driving/pc_x87_golden.hpp"
#include "driving/pc_x87.hpp"
#include "driving/pc_d3dx.hpp"
#include "runtime/game_host.hpp"
#include "platform/course_world_runtime.hpp"
#include "platform/bulk_fallback.hpp"
#include "driving/pc_driving.hpp"
#include "driving/pc_wall_rebound.hpp"   // allow_horn: the race SE queue (424940)
#include "platform/embedded_exe_data.hpp"
#include "platform/frontend_preview_pack.hpp"
#include "platform/native_race_effects.hpp"   // scn-efc
#include "platform/sprite_2d_runtime.hpp"
#include "platform/race_hud_runtime.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/frontend_ui_resources.hpp"
#include "platform/pc_screen.hpp"   // race AREA/SKY (events 390/391)
#include "platform/port_bench.hpp"
#include "platform/race_ghosts_runtime.hpp"   // Time Attack ghosts
#include "platform/race_end_runtime.hpp"      // race end modes 19..35
#include "platform/blocking_work.hpp"         // the mixer runs during synchronous loads
#include "platform/race_traffic_runtime.hpp"  // the C2C request manager (event 0x190)
#include "platform/race_course_passes.hpp"
#include "platform/pc_input_devices.hpp"     // 40BD80 / 40BE70 course passes
#include "platform/race_manager.hpp"
#include "platform/pc_vehicle_control.hpp"
#include "platform/vehicle_pose_filter.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/render_worker.hpp"
#include <algorithm>
#include <array>
#include <cerrno>
#include <cmath>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <set>
#include <utility>
#include "system/files.hpp"
#include "system/dev_hooks.hpp"
#ifdef _WIN32
#include <filesystem>
#endif
#include <cctype>

// Development hooks and traces of the host runners (Linux host_nro, macOS); OR2_DEV_HOST_HOOKS: a
// private check build of another platform (never a release).
#if defined(OR2_HOST_NRO)||defined(OR2_MAC_HOST)||defined(OR2_DEV_HOST_HOOKS)
#define OR2_HOST_HOOKS 1
#endif
#if defined(OR2_HOST_NRO)
#include <switch.h>   // tests/support/switch_host: armGetSystemTick_frame_override (OR2_HOST_RATE)
#endif

namespace outrun::runtime {
namespace pf=outrun::platform;
ProductNames& product(){static ProductNames n;return n;}

namespace {
std::string parent_dir(std::string path){
    while(!path.empty()&&(path.back()=='/'||path.back()=='\\'))path.pop_back();
    const auto pos=path.find_last_of("/\\");return pos==std::string::npos?std::string{}:path.substr(0,pos);
}
}
void set_home(int argc,char** argv){
    if(argc>0&&argv&&argv[0]){const auto exe=parent_dir(argv[0]);if(!exe.empty())home()=exe;}
    // nxlink --args "home=sdmc:/switch/outrun2": the data folder when the NRO was sent elsewhere.
    for(int i=1;i<argc;++i)if(argv[i]&&std::string(argv[i]).rfind("home=",0)==0)home()=std::string(argv[i]).substr(5);
}
CrashBreadcrumbs& crash_breadcrumbs(){static CrashBreadcrumbs c;return c;}
bool& cube_disabled(){static bool off=std::getenv("OR2_NOCUBE")!=nullptr;return off;}

// ---------------------------------------------------------------- autoplay
Autoplay& autoplay(){static Autoplay a;return a;}
std::uint64_t Autoplay::buttons(const std::string& n){
    static const struct{const char* n;std::uint64_t b;} names[]{{"A",PadA},{"B",PadB},{"X",PadX},{"Y",PadY},
        {"L",PadL},{"R",PadR},{"ZL",PadZL},{"ZR",PadZR},{"PLUS",PadPlus},
        {"MINUS",PadMinus},{"LS",PadStickL},{"RS",PadStickR},{"LEFT",PadLeft},{"UP",PadUp},{"RIGHT",PadRight},{"DOWN",PadDown}};
    std::uint64_t m=0;std::size_t p=0;
    while(p<=n.size()){const auto e=n.find('+',p);const auto t=n.substr(p,e==std::string::npos?std::string::npos:e-p);
        for(const auto& x:names)if(t==x.n)m|=x.b;if(e==std::string::npos)break;p=e+1;}
    return m;
}
std::uint64_t Autoplay::at(unsigned f)const{
    std::uint64_t m=0;std::size_t p=0;
    while(p<script.size()){
        auto e=script.find(',',p);if(e==std::string::npos)e=script.size();
        const auto item=script.substr(p,e-p);const auto c=item.find(':');
        if(c!=std::string::npos){const auto r=item.substr(0,c);const auto d=r.find('-');
            const unsigned a=unsigned(std::strtoul(r.c_str(),nullptr,10)),b=d==std::string::npos?a:unsigned(std::strtoul(r.c_str()+d+1,nullptr,10));
            if(f>=a&&f<=b)m|=buttons(item.substr(c+1));}
        p=e+1;}
    return m;
}
void Autoplay::load(){
    loaded=true;std::FILE* f=std::fopen((home()+"/autoplay.txt").c_str(),"rb");if(!f)return;
    char line[4096];
    while(std::fgets(line,sizeof line,f)){std::string l(line);while(!l.empty()&&(l.back()==10||l.back()==13||l.back()==32))l.pop_back();
        if(l.rfind("script=",0)==0)script+=(script.empty()?"":",")+l.substr(7);
        else if(l.rfind("nospec=1",0)==0)no_specialised_shaders=true;
        else if(l.rfind("nocube=1",0)==0)cube_disabled()=true;
        else if(l.rfind("trace=1",0)==0)trace=std::fopen((home()+"/trace.txt").c_str(),"wb");
        else if(l.rfind("frames=",0)==0)frames=unsigned(std::strtoul(l.c_str()+7,nullptr,10));
        else if(l.rfind("diag=",0)==0){diag_frame=unsigned(std::strtoul(l.c_str()+5,nullptr,10));const auto c=l.find(':');if(c!=std::string::npos)diag_mode=unsigned(std::strtoul(l.c_str()+c+1,nullptr,10));}}
    std::fclose(f);on=true;
}
void ensure_autoplay(GameHost& s){
    auto& a=autoplay();if(a.loaded)return;
    a.load();
    if(a.no_specialised_shaders&&s.presenter)s.presenter->disable_pc_specialised_shaders();
}
// ---------------------------------------------------------------- input replay
#include "runtime/race_replay.inc"
void trace_mark(const char* tag){auto& a=autoplay();if(a.trace){std::fprintf(a.trace," %s",tag);std::fputc(10,a.trace);std::fflush(a.trace);}}

namespace {
bool read_music_file(pf::RetailAssetStore&,const char*,const std::vector<std::string>&,
                     std::vector<std::uint8_t>&,std::string&);
}
// ---------------------------------------------------------------- audio
namespace { bool g_audio_main_held=false;std::atomic<std::thread::id> g_audio_main_thread{};thread_local bool g_audio_mixer_thread=false; }
std::recursive_mutex& audio_mutex(){static std::recursive_mutex m;return m;}
void audio_main_acquire(){if(!g_audio_main_held){
    ProfileScope prof(profile_key(ProfileRenderer,0,ProfAudioLock));
    audio_mutex().lock();g_audio_main_held=true;g_audio_main_thread=std::this_thread::get_id();
}}
void audio_main_release(){if(g_audio_main_held){g_audio_main_held=false;audio_mutex().unlock();}}
namespace {
// pf::BlockingWork on the game thread (a synchronous asset read / inflate): its frame-long hold of the
// audio lock is let go meanwhile, so the mixer keeps the sound going through a long load frame.
thread_local unsigned g_blocking_depth=0;thread_local bool g_blocking_released=false;
void blocking_enter(){
    if(g_blocking_depth++!=0u)return;
    g_blocking_released=std::this_thread::get_id()==g_audio_main_thread.load()&&g_audio_main_held;   // the game thread only
#if defined(OR2_HOST_HOOKS)
    if(static const bool off=std::getenv("OR2_HOST_NO_BLOCKING_YIELD")!=nullptr;off)g_blocking_released=false;   // A/B check
#endif
    if(g_blocking_released)audio_main_release();
}
void blocking_leave(){
    if(--g_blocking_depth!=0u)return;
    if(g_blocking_released){g_blocking_released=false;audio_main_acquire();}
}
const bool g_blocking_hooks=[]{pf::blocking_work_hooks()={blocking_enter,blocking_leave};return true;}();
}
AudioThread& audio_thread(){static AudioThread t;return t;}
void AudioThread::start(GameHost& s){
    if(run)return;
    run=true;failed=false;audio_main_acquire();
    auto body=[this,&s]{
        g_audio_mixer_thread=true;
        outrun::driving::x87_platform_fp_mode();   // FZ / DN off on this thread (pc_x87.hpp)
        if(s.audio_thread_setup)s.audio_thread_setup();
        while(run){
#if defined(__SWITCH__)
            enhancements::performance_core_poll();
#endif
            {std::lock_guard<std::recursive_mutex> lock(audio_mutex());
             OR2_PERF_ZONE("audio mixer worker");
             if(run&&s.audio_open&&!failed&&!pump_audio(s))failed=true;
#if defined(OR2_HOST_HOOKS)
             // Host check OR2_HOST_AUDIOGAP=ms: mixer pumps that came later than that (the lock held by the game thread).
             if(static const char* gap=std::getenv("OR2_HOST_AUDIOGAP");gap){
                 static auto last=std::chrono::steady_clock::now();const auto now=std::chrono::steady_clock::now();
                 const double ms=std::chrono::duration<double,std::milli>(now-last).count();last=now;
                 if(ms>std::atof(gap))std::fprintf(stderr,"audiogap frame=%u %.1f ms\n",unsigned(s.game_frames),ms);}
#endif
            }
            ++pumps;
            std::this_thread::sleep_for(std::chrono::milliseconds(s.audio_pump_ms));
        }
        g_audio_mixer_thread=false;
    };
    if(s.spawn_audio_thread)join=s.spawn_audio_thread(body);else thread=std::thread(body);
}
void AudioThread::stop(){
    if(!run)return;
    const bool held=g_audio_main_held;audio_main_release();
    run=false;if(join){join();join=nullptr;}else if(thread.joinable())thread.join();
    if(held)audio_main_acquire();
}
bool pump_audio(GameHost& s){
    const pf::gameplay_diag::CpuScope diagnostic_audio(pf::gameplay_diag::Feature::Audio);
    std::lock_guard<std::recursive_mutex> audio_lock(audio_mutex());
    // The frame profile is main-thread only (its map is not shared): the mixer
    // thread's own time is not part of the game frame.
    std::optional<ProfileScope> prof;
    // Native thread spawners use join callbacks, not AudioThread::thread.
    // Identify the mixer at its entry so it never writes main-only counters.
    if(!g_audio_mixer_thread)
        prof.emplace(profile_key(ProfileRenderer,0,ProfAudio));
    if(!s.audio_open||!s.audio_output)return false;
    if(s.runtime)s.runtime->pc_sound.vehicle_gain=enhancements::engine_volume_gain();   // Options > Audio > VEHICLE VOLUME
    unsigned track=0;std::string music_error;
    const auto prepared=s.menu_audio.poll_music(track,music_error);
    if(prepared==pf::MusicLoadQueue::Result::Started){++s.music_starts;s.music_track=track;s.music_error.clear();}
    else if(prepared==pf::MusicLoadQueue::Result::Failed){++s.music_failures;s.music_error=std::move(music_error);}
    if(!s.audio_clock_started){s.audio_clock=std::chrono::steady_clock::now();s.audio_clock_started=true;}
    const auto elapsed=std::chrono::steady_clock::now()-s.audio_clock;
    auto target=std::uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count())*48u/1000u;
    bool frame_clock=s.audio_frame_clock;
#if defined(OR2_HOST_HOOKS)
    // Host listening checks ($OR2_HOST_PCM): 800 frames per game frame (60 Hz), not the wall clock.
    static const bool pcm_check=std::getenv("OR2_HOST_PCM")!=nullptr;
    frame_clock=frame_clock||pcm_check;
#endif
    if(frame_clock)target=std::max<std::uint64_t>(s.menu_audio.stats.mixed_frames,s.game_frames*800u);
    target-=std::min(target,s.audio_dropped);
    const auto generated=s.menu_audio.stats.mixed_frames;
    if(target<generated){s.movie_error="audio clock moved backwards";return false;}
    // Latency cap: the output plays at the wall-clock rate, so every stall (a
    // 200 ms load hitch) would otherwise stay queued for good and delay every
    // later sound. Time beyond ~100 ms of queued output is skipped, not mixed.
    constexpr std::uint64_t MaxQueuedFrames=4800u;
    auto need=target-generated;const auto queued=std::uint64_t(s.audio_output->queued_frames());
    if(need){   // low-water mark before this pump's mix (report only)
        const auto q=std::uint32_t(std::min<std::uint64_t>(queued,~0u));
        if(q<s.audio_queue_low.load(std::memory_order_relaxed))s.audio_queue_low.store(q,std::memory_order_relaxed);
        if(!q)s.audio_queue_empty.fetch_add(1,std::memory_order_relaxed);
    }
    if(queued+need>MaxQueuedFrames){
        const auto drop=std::min<std::uint64_t>(need,queued+need-MaxQueuedFrames);
        s.audio_dropped+=drop;need-=drop;++s.audio_drops;
        s.menu_audio.skip_movie(std::size_t(drop));   // the movie's sound skips the same time (in step with its pictures)
    }
    if(pf::gameplay_diag::disabled(pf::gameplay_diag::Feature::Audio)){
        s.mixed_pcm.assign(std::size_t(need)*2u,0);s.menu_audio.stats.mixed_frames+=need;
        return s.audio_output->submit(s.mixed_pcm,s.movie_error);
    }
    if(!s.menu_audio.mix(std::size_t(need),s.mixed_pcm,s.movie_error))return false;
    return s.audio_output->submit(s.mixed_pcm,s.movie_error);
}
namespace {
bool menu_effect(void* user,unsigned id){
    auto& s=*static_cast<GameHost*>(user);
    std::lock_guard<std::recursive_mutex> audio_lock(audio_mutex());
    // Drain elapsed time before starting a voice: input events must not be
    // retroactively mixed into samples belonging to the preceding frame.
    if(!pump_audio(s)){s.render_failed=true;return false;}
    if(s.runtime&&s.runtime->pc_sound.mapped(id)){s.runtime->pc_sound.effect_42f0d0(id);return true;}
    if(s.menu_audio.command(id,s.movie_error))return true;
    // Outside the frontend (race / race end modes) 4249F0 (42F0D0) also
    // plays the race SE banks, which the native audio does not load yet:
    // counted and reported, the mode continues.
    if(s.runtime&&s.runtime->mode_state.current!=32u&&s.movie_error.find("bank other than MENU.pak")!=std::string::npos){
        ++s.race_effects_unplayed[id&0x7ffu];s.movie_error.clear();return false;}
    s.render_failed=true;return false;
}
// 401000 (channel, track, loop): one stream (95B24C); a new request closes
// the previous one. The volume 95B240 is .bss 0 (> -10000: always started).
bool menu_music_play(void* user,unsigned,unsigned track,unsigned loop){
    auto& s=*static_cast<GameHost*>(user);
    std::lock_guard<std::recursive_mutex> audio_lock(audio_mutex());
    if(s.audio_open&&!pump_audio(s)){s.render_failed=true;return false;}   // mix the elapsed time with the old stream
    const char* name=pf::music_track_name_771ad8(track);
    if(!name||!s.retail){
        s.menu_audio.stop_music();
        ++s.music_failures;s.music_error=!name?"music: track "+std::to_string(track)+" outside 771AD8":"music: retail store unavailable";return false;
    }
    // Snapshot the root and enhancement on the game thread. The reader owns
    // its store/counters; no game state is accessed by the background thread.
    const std::string root=s.retail->root,track_name=name;
    const std::vector<std::string> custom=enhancements::music_custom_names(name);
#if defined(OR2_HOST_HOOKS)
    if(!std::getenv("OR2_HOST_ASYNC_MUSIC")){
        s.menu_audio.stop_music();std::vector<std::uint8_t> bytes;
        if(read_music_file(*s.retail,name,custom,bytes,s.music_error)&&s.menu_audio.play_music(std::move(bytes),loop!=0u,s.music_error)){
            ++s.music_starts;s.music_track=track;return true;}
        ++s.music_failures;return false;
    }
#endif
    if(s.menu_audio.request_music(track,loop!=0u,[root,track_name,custom](auto& bytes,auto& error){
        pf::RetailAssetStore store{};store.root=root;
        return read_music_file(store,track_name.c_str(),custom,bytes,error);
    },s.music_error))return true;
    ++s.music_failures;return false;
}
bool menu_music_stop(void* user,unsigned){
    auto& s=*static_cast<GameHost*>(user);
    std::lock_guard<std::recursive_mutex> audio_lock(audio_mutex());
    if(s.audio_open&&!pump_audio(s)){s.render_failed=true;return false;}
    if(s.menu_audio.music().playing())++s.music_stops;
    s.menu_audio.stop_music();return true;
}
// Options > Audio: 42EFA0 (SE master, integer level) and 42FC90 (BGM, float bits).
bool menu_volume(void* user,unsigned pc,unsigned arg){
    auto& s=*static_cast<GameHost*>(user);
    std::lock_guard<std::recursive_mutex> audio_lock(audio_mutex());
    if(s.audio_open&&!pump_audio(s)){s.render_failed=true;return false;}   // mix the elapsed time at the old level
    if(pc==0x42efa0u&&s.runtime){s.runtime->pc_sound.master_volume_42efa0(arg);s.menu_audio.master_changed_42ee10();return true;}
    if(pc==0x42fc90u){float level;std::memcpy(&level,&arg,4);s.menu_audio.music_volume_42fc90(level);return true;}
    return false;
}
bool menu_platform(void* user,unsigned pc,const unsigned* args,std::size_t count,unsigned& result){
    if(pc!=0x4249f0||count!=1||!args)return false;
    result=0;return menu_effect(user,args[0]);
}
}
// Retail file names differ in case from the 771AD8 table (Beach_wave.ogg,
// or2ed1.ogg ...): exact name first, then a case-insensitive match in Sound/.
namespace {
bool read_music_file(pf::RetailAssetStore& store,const char* name,const std::vector<std::string>& custom,
                     std::vector<std::uint8_t>& bytes,std::string& error){
    for(const auto& c:custom){   // Port: music_wav, Sound/<name>.flac then .wav
        std::string ignored;
        if(pf::retail_asset_read_relative(store,"Sound/"+c,bytes,512u*1024u*1024u,&ignored)){error.clear();return true;}
    }
    if(pf::retail_asset_read_relative(store,std::string("Sound/")+name,bytes,64u*1024u*1024u,&error)){error.clear();return true;}
    const auto dir=pf::retail_asset_path(store,"Sound");
    std::vector<std::string> names;
#ifdef _WIN32
    std::error_code ec;
    for(const auto& e:std::filesystem::directory_iterator(dir,ec))names.push_back(e.path().filename().string());
    if(ec){error="Sound folder missing";return false;}
#else
    bool opened=false;names=pf::directory_names(dir,&opened);
    if(!opened){error="Sound folder missing";return false;}
#endif
    std::string found;
    for(const auto& n:names){
        const char* a=n.c_str();const char* b=name;
        while(*a&&*b&&std::tolower((unsigned char)*a)==std::tolower((unsigned char)*b)){++a;++b;}
        if(!*a&&!*b){found=n;break;}
    }
    if(found.empty()){error=std::string("Sound/")+name+" missing";return false;}
    return pf::retail_asset_read_relative(store,"Sound/"+found,bytes,64u*1024u*1024u,&error);
}
}
bool read_sound_file(GameHost& s,const char* name,std::vector<std::uint8_t>& bytes,std::string& error){
    return s.retail&&read_music_file(*s.retail,name,enhancements::music_custom_names(name),bytes,error);
}

// ---------------------------------------------------------------- runtime callbacks
namespace {
std::uint32_t startup_call(void* user,std::uint32_t pc,std::uint32_t a0,std::uint32_t,std::uint32_t){
    auto& s=*static_cast<GameHost*>(user);
    ++s.calls;
    if(pc==0x40e470u)return 1u;          // r090 platform-init gate succeeds.
    // 4493D0([740CA0]): the language index [7D2698] (rank suffixes, units, the result voice).
    if(pc==0x4493d0u&&s.runtime){pf::native_race_end(*s.runtime).language_7d2698=a0;return a0;}
    if(pc==0x4177e6u)return s.next_token++; // worker-thread semantic token.
    // 403DE0 (41779B, after the D3D device): DirectInput8Create, the game controllers, then
    // the keyboard device with its key tables (61E678 / 61E6B8): the keyboard works in the menus.
    if(pc==0x403de0u&&s.runtime){(void)pf::native_pc_input_create_403de0(*s.runtime);return 0u;}
    switch(pc){
    // The boot calls of 417740 / 417810 whose state a native owner builds itself (each
    // checked against the EXE; the owner named):
    case 0x49a650u:return 0u;      // ret
    case 0x409bb0u:return 0u;      // matrix stack 89A560 + projection 95D8A0: PcSceneRenderer / PcMatrixStack
    case 0x417779u:return 0u;      // the D3D device (vtable +1D8): the platform renderer
    case 0x4231e0u:return 0u;      // the file request list 955A84 (0x780 bytes): RetailAssetStore
    case 0x42ed00u:return 0u;      // DirectSound 74358C: PcSound / the platform audio
    case 0x4535f0u:return 0u;      // input words 7D6770.. / 7D6790 / 7D6810 = 0: value-initialised native input state
    case 0x453440u:return 0u;      // rankings book [63960C]: PcRaceEndState's constructor (sp_book_init_453440)
    case 0x45acb0u:return 0u;      // network services: pc_network's first tick runs 45ACB0 itself
    case 0x465df0u:return 0u;      // the text file of the language: open_frontend (text_file_465df0)
    case 0x427db0u:return 0u;      // voice set: run again by START (native_runtime 427DB0) before any voice
    case 0x4177f3u:return 0u;      // SetThreadPriority of the 424090 worker: the platform audio thread
    case 0x4487d0u:return 0u;      // resource table 7C2800 (status 7): the native loader's entries
    case 0x429b60u:return 0u;      // 2D sprite lists 956C00..: the native sprite 2D state (pc_sprite_2d)
    case 0x413b30u:return 0u;      // car reflection targets 8A89F0..: pc_car_reflection
    case 0x43f880u:return 0u;      // game globals 780244.. (variant 1, [780274] = 1): NativeGameMode / mode state defaults
    case 0x448ce0u:return 0u;      // layer callbacks 7D2618..: NativeRaceEnd callbacks_7d2620 (zero)
    case 0x44f7d0u:return 0u;      // AREA loader words 7D34A8..7D34C8: the AREA owner's block (race_area_runtime)
    case 0x41784fu:case 0x41786cu:return 0u;   // pixel shaders 623830 / 623E38: PcSceneRenderer (95AF9C / 955A40)
    case 0x414ce0u:return 0u;      // glare render targets 8A8C70..: pc_glare
    case 0x45ae10u:return 0u;      // ADV loader 7F195C.. (state 2, 0xF): PcRaceEndState::adv_7f1958
    case 0x44a630u:return 0u;      // \common\lens_flare_offset.bin into 7D2938: race_course_passes
    case 0x416a40u:return 0u;      // headlight vertex buffer 8A8C84: pc_headlight_pool
    case 0x448730u:return 0u;      // common save 7B17F8 + def_orhiscores.bin: frontend 49E490 (frontend_common_defaults_448730)
    // The shutdown calls (417E80 at the loop's end): each releases a platform object the native
    // owner frees on its own at exit.
    case 0x403fb0u:return 0u;      // input devices 8606D4.. (vtable +8): pc_input_devices state
    case 0x40e3b0u:return 0u;      // DirectSound buffers 95B24C / 42F290: PcSound / the platform audio
    case 0x417713u:case 0x41772cu:return 0u;   // the D3D device 89BD60 / D3D 89BD9C: the platform renderer
    case 0x417e30u:return 0u;      // render targets 95AFCC / 95AFC4..: PcSceneRenderer
    default:break;
    }
    const std::uint32_t args[1]{a0};
    return pf::native_default_call(s.runtime,"startup_call",pc,args,1,0u);
}

std::uint32_t setup_call(void* user,std::uint32_t pc,const std::uint32_t*,std::size_t){
    auto& s=*static_cast<GameHost*>(user);
    ++s.calls;
    if(pc==0x417a6fu||pc==0x417a93u||pc==0x417aebu)return s.next_token++;
    return 0u;
}

// The frontend lists of every owner, for the presenter and the PC 2D renderer.
void frontend_frame(GameHost& s){
    auto& p=*s.presenter;
    const auto& frontend=s.runtime->event_function36;
    std::vector<pf::FrontendGlyph> glyphs;
    std::vector<pf::FrontendListImage> images;
    std::vector<pf::FrontendWindowIcon> icons;
    // Hidden frontend lists are published empty below. Avoid gathering and
    // laying out captions that have no consumer during a race.
    if(s.frontend_visible){
    const auto append=[&](const auto& widgets){
        glyphs.insert(glyphs.end(),widgets.glyphs().begin(),widgets.glyphs().end());
        images.insert(images.end(),widgets.images().begin(),widgets.images().end());
        icons.insert(icons.end(),widgets.icons().begin(),widgets.icons().end());
    };
    const auto append_board=[&](const auto& board){
        glyphs.insert(glyphs.end(),board.glyphs.begin(),board.glyphs.end());
        images.insert(images.end(),board.images.begin(),board.images.end());
    };
    if(frontend.title_widgets)append(*frontend.title_widgets);
    append(frontend.network_widgets);
    if(frontend.license_owners)for(unsigned key:{21u,24u})
        if(const auto* widgets=frontend.license_owners->widgets(key))append(*widgets);
    glyphs.insert(glyphs.end(),frontend.frontend_categories.glyphs.begin(),frontend.frontend_categories.glyphs.end());
    glyphs.insert(glyphs.end(),frontend.frontend_missions.glyphs.begin(),frontend.frontend_missions.glyphs.end());
    glyphs.insert(glyphs.end(),frontend.frontend_requests.glyphs.begin(),frontend.frontend_requests.glyphs.end());
    glyphs.insert(glyphs.end(),frontend.car_select.extra_glyphs.begin(),frontend.car_select.extra_glyphs.end());
    images.insert(images.end(),frontend.car_select.extra_images.begin(),frontend.car_select.extra_images.end());
    append_board(frontend.rankings);
    append_board(frontend.ghost_board);
    append_board(frontend.course_board);
    append_board(frontend.board50);
    append_board(frontend.board48);
    append_board(frontend.showroom);
    icons.insert(icons.end(),frontend.showroom.icons.begin(),frontend.showroom.icons.end());
    // 49E4B0 ends with 442E00 -> 446A50: the help bar captions of the owner's button slots (+0x51C).
    if(frontend.object.size()>=0x51cu+0x68cu)
        (void)pf::frontend_slot_captions_446a50(outrun::driving::Bytes(const_cast<std::uint8_t*>(frontend.object.data())+0x51c,0x68c),
                                                frontend.frontend_fonts,frontend.frontend_text,glyphs);
    }
#if defined(OR2_HOST_HOOKS)
    if(std::getenv("OR2_FE_DUMP")&&s.game_frames%100u==0u){
        std::fprintf(stderr,"fe dump frame %u: glyphs=%zu images=%zu icons=%zu missions=%zu cats=%zu title=%zu visible=%d token=%08x overlay=%08x\n",
            unsigned(s.game_frames),glyphs.size(),images.size(),icons.size(),frontend.frontend_missions.glyphs.size(),
            frontend.frontend_categories.glyphs.size(),frontend.title_widgets?frontend.title_widgets->glyphs().size():0u,
            int(s.frontend_visible),frontend.frontend_menu_token,frontend.frontend_choice_scene_token);
        std::map<std::uint32_t,unsigned> tokens;
        for(const auto& sp:frontend.frontend_sprites.instances())if(sp.allocated)++tokens[sp.token];
        {const auto& e=s.runtime->event_state.slots[405];std::fprintf(stderr,"fe 405: flags %02x scene %x disp %x ctrl %x\n",e.flags,e.display_scene,e.disp_callback,e.ctrl_callback);}
        std::fprintf(stderr,"fe sprites:");
        for(const auto& [t,n]:tokens)std::fprintf(stderr," %x%s",t,n>1?("x"+std::to_string(n)).c_str():"");
        std::fprintf(stderr,"\n");
    }
#endif
    // The same lists go to the PC 2D renderer (queued at the 49E4B0 display).
    if(s.frontend_visible)pf::native_sprite2d_set_frontend(*s.runtime,glyphs,images,icons);
    else pf::native_sprite2d_set_frontend(*s.runtime,{},{},{});
    std::lock_guard<std::recursive_mutex> movie_audio_lock(audio_mutex());
    if(s.movie_generation!=frontend.frontend_movie_generation){
        s.movie_generation=frontend.frontend_movie_generation;
        if(frontend.frontend_movie_request==0||frontend.frontend_movie_request==1){
            // A movie that cannot be opened stays inactive: the error is kept
            // for the log and the frontend continues without it.
            (void)s.title_movie.open(s.movie_path,s.movie_error);
            s.menu_audio.stop_movie();
            s.movie_decoded_total+=s.title_movie.decoded_frames();s.movie_uploaded_frame=~0ull;
            if(s.movie_clock_reset)s.movie_clock_reset();
            else s.movie_clock=std::chrono::steady_clock::now();
        }else{
            s.title_movie.close();
            s.menu_audio.stop_movie();s.movie_pcm.clear();
            if(!p.set_movie_frame(nullptr,0u,0u))s.render_failed=true;
        }
    }
    if(s.title_movie.active()&&!s.render_failed){
        const auto before=s.title_movie.decoded_frames();
        double elapsed;
        if(s.movie_clock_read){bool paused=false;elapsed=s.movie_clock_read(paused);if(paused)s.menu_audio.stop_movie();}
        else elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-s.movie_clock).count();
        if(!s.title_movie.advance(elapsed,s.movie_error))s.render_failed=true;
        s.movie_decoded_total+=s.title_movie.decoded_frames()-before;
        s.title_movie.take_audio(s.movie_pcm);
        if(!s.render_failed&&s.title_movie.has_audio()&&!s.menu_audio.queue_movie(s.movie_pcm,s.movie_error))s.render_failed=true;
    }
    // The movie is drawn by 414A40 (event 0x196) as a quad of the 2D queue, under the frontend
    // sprites ("press START" over the attract movie), not by a platform layer over the frame.
    if(!s.render_failed&&s.title_movie.width()&&s.title_movie.height()&&!s.title_movie.rgba().empty()){
        pf::native_sprite2d_set_movie(*s.runtime,s.title_movie.rgba().data(),s.title_movie.width(),s.title_movie.height(),
                                      s.movie_decoded_total);
        s.movie_uploaded_frame=s.title_movie.decoded_frames();
    }else pf::native_sprite2d_set_movie(*s.runtime,nullptr,0u,0u,0u);
    if(!p.set_frontend_token(frontend.frontend_welcome_scene_token?
                                 frontend.frontend_welcome_scene_token:frontend.frontend_menu_token))s.render_failed=true;
    if(!p.set_frontend_overlay(frontend.frontend_choice_scene_token,frontend.frontend_choice_scene_frame))s.render_failed=true;
    const bool title_visible=frontend.title_widgets&&frontend.title_widgets->visible();
    if(!p.set_frontend_game_backdrop(title_visible))s.render_failed=true;
    const bool visible=(s.runtime->mode_state.current==32u&&!frontend.frontend_menu_committed)||title_visible;
    if(visible!=s.frontend_visible){s.frontend_visible=visible;++s.frontend_view_toggles;
        if(!p.set_frontend_visible(visible))s.render_failed=true;}
}

void apply_pending_language(GameHost&);   // below open_frontend
std::uint32_t current_course(const pf::NativeRuntimeContext& runtime){
    std::uint32_t course=~0u;
    if(runtime.race_area)
        std::memcpy(&course,runtime.race_area->area.block.data()+0x7d2e8cu-pf::PcRaceAreaState::BlockBase,sizeof(course));
    return course;
}

std::uint32_t frame_call(void* user,std::uint32_t pc,const std::uint32_t*,std::size_t){
    auto& s=*static_cast<GameHost*>(user);
    ++s.calls;
    // Stutter log: each host service of the runtime timed ("ev3000:<pc>", 2026-11-21: a 3.5 s
    // unprofiled frame on the race loading screen). Not the frame-start call itself.
    struct ServiceTime{std::uint32_t pc;std::uint64_t t0;
        ~ServiceTime(){if(t0)hitch_frame().add(profile_key(ProfileEvent,3000u,pc),OR2_PROFILE_TICK()-t0);}}
        service_time{pc,pc!=0x449430u&&frame_profile_hitches()?OR2_PROFILE_TICK():0u};
    if(pc==0x449430u)input_replay().frame_begin();   // a replay's game clock: one tick per frame
    if(pc==0x449430u&&s.runtime){
        const auto mode=s.runtime->mode_state.current;crash_breadcrumbs().mode=mode;
        if constexpr(pf::gameplay_diag::Built){
            static const bool configured=[]{
                if(!pf::gameplay_diag::profile_control.load()){
                    pf::gameplay_diag::profile_capabilities=1u;
                    pf::gameplay_diag::profile_selection=frame_profile_renderer_zones()?1u:0u;
                    pf::cpu_attribution::set_enabled(frame_profile_renderer_zones());
                    pf::gameplay_diag::profile_control=[](unsigned selection){
                        pf::cpu_attribution::set_enabled((selection&1u)!=0);
                        ++pf::gameplay_diag::configuration_revision;pf::gameplay_diag::profile_selection=selection;frame_profile_renderer_zones()=(selection&1u)!=0;frame_profile_callback_details()=(selection&1u)!=0;pf::pc_perf_reset();
                    };
                }
                pf::gameplay_diag::host_environment();return true;
            }();(void)configured;
            pf::gameplay_diag::host_frame();
            const unsigned old_generation=pf::gameplay_diag::generation;
            if(pf::gameplay_diag::pending()||pf::gameplay_diag::report_requested.load()||pf::gameplay_diag::mode.load()!=mode||pf::gameplay_diag::paused.load()!=bool(s.runtime->start_mode.game_flag_780248||mode==18u)||mode!=pf::gameplay_diag::mode.load()){
                pf::render_worker_fence();if(s.pc_scene)s.pc_scene->device().diagnostic_drain();
            }
            if(const int recipes=pf::gameplay_diag::prepared_recipes_request.load();recipes>=0&&bool(recipes)!=pf::g_prepared_original_recipes)
                if(s.pc_scene)s.pc_scene->retire_prepared_recipes();
            pf::gameplay_diag::frame_begin(mode,std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()),s.runtime->start_mode.game_flag_780248!=0);
            if(old_generation!=pf::gameplay_diag::generation){
                pf::pc_perf_reset();frame_profile()=FrameProfile{};frame_profile_window()=FrameProfile{};
            }

        }

#if defined(OR2_HOST_NRO)
        // OR2_HOST_RATE (host_hooks): the clock advances 1/hz per displayed frame.
        if(static const char* rate=std::getenv("OR2_HOST_RATE");rate){
            static const std::uint64_t hz=std::max<std::uint64_t>(60u,std::strtoull(rate,nullptr,10));static std::uint64_t frames=0;
            armGetSystemTick_frame_override()=++frames*19200000ull/hz;
        }
#endif
        frame_profile().frame_start(mode==16u||pf::native_race_end_mode_active(mode)||
            (mode==18u&&frame_profile_renderer_zones()),mode); // detailed audit also measures a fixed paused race
        if((mode==16u||mode==18u)&&frame_profile_hitches()){
            const auto& player=s.runtime->event_function36.car_select.car_799d18;
            auto& hitch=hitch_frame();
            hitch.course=current_course(*s.runtime);
            std::memcpy(&hitch.section,player.data()+0x64u,sizeof(hitch.section));
            std::memcpy(&hitch.junction,player.data()+0x5cu,sizeof(hitch.junction));
        }
        pf::race_load_guard_set(mode);   // system/race_load_guard.hpp
        if(mode==13u&&s.pc_scene)pf::native_race_start_banks_ahead(*s.runtime,*s.pc_scene);   // Port: the race's banks installed on its loading screen
        if(mode==32u)pf::native_sprite2d_boot_prefetch(*s.runtime);   // Port (R101): the frontend's 2D banks made ahead
        pf::log_file_tick();             // system/log_file.hpp: the buffered log written out
        if(s.render_worker_ab&&pf::render_worker_request().on&&mode==16u){
            static unsigned race_frames=0;
            if(++race_frames%600u==0u){
                // paused / resumed: the thread stays (render_worker_start / stop would create it again)
                if(pf::render_worker_running()){pf::render_worker_fence_slow();pf::g_render_worker_running=false;std::printf("[render worker] off\n");}
                else if(pf::render_worker_active()||pf::render_worker_request().on){
                    pf::render_worker_view_mirror().valid=false;pf::render_worker_view_mirror().inverse_valid=false;pf::g_render_worker_running=true;std::printf("[render worker] on\n");}
            }
        }
        // OR2_HOST_ASYNC_RACE: background reads in the race only (the console's section loading),
        // synchronous in the menus so a frame-numbered menu script meets the same screens.
        if(static const bool race_async=std::getenv("OR2_HOST_ASYNC_RACE")!=nullptr;race_async)
            pf::retail_asset_set_background_synchronous(mode!=16u);
    }
    // 455C20: MOVSX EAX,byte [7DF10A], the live LAN player count.
    if(pc==0x455c20u)return std::uint32_t(std::int32_t(std::int8_t(pf::native_network_u8(0x7df10au))));
    // 417C7B calls 42F330 (the ICS sound tick) once per game tick, between 453BB0 and 455130:
    // not once per displayed frame (a catch-up frame runs 2 ticks, a frame above 60 Hz may run 0).
    if(pc==0x42f330u){
        std::lock_guard<std::recursive_mutex> audio_lock(audio_mutex());
        if(s.runtime)pf::native_sound_tick_42f330(*s.runtime);
        return 0u;
    }
    if(pc!=0x449050u||!s.presenter)return 0u;
#if OR2_GAMEPLAY_DIAGNOSTICS
    if(s.runtime&&OR2_ENV_ON("OR2_SWITCH_FRAME_PACING"))
        hitch_frame().simulation_ticks=s.runtime->frame_state.updates_95af48;
#endif
#if defined(OR2_HOST_HOOKS)
    // Host check OR2_HOST_SLOWFRAMES=ms: the frames whose game work (between two presents) took longer
    // (loading hitches that starve the audio mixer, which waits for the main thread's lock).
    if(const char* slow=std::getenv("OR2_HOST_SLOWFRAMES");slow&&s.runtime){
        static auto last=std::chrono::steady_clock::now();const auto now=std::chrono::steady_clock::now();
        const double ms=std::chrono::duration<double,std::milli>(now-last).count();last=now;
        if(ms>std::atof(slow))std::fprintf(stderr,"slowframe %llu mode=%u %.1f ms\n",(unsigned long long)s.game_frames,unsigned(s.runtime->mode_state.current),ms);
    }
#endif
#if defined(OR2_HOST_HOOKS)
    // Host check OR2_HOST_CARB0=1: the player car's display matrix +B0 translation and the frame's
    // sub-tick blend at each displayed frame of a race / pause (120 Hz interpolation checks).
    if(s.runtime&&std::getenv("OR2_HOST_CARB0")&&(s.runtime->mode_state.current==16u||s.runtime->mode_state.current==18u)){
        const auto& car=s.runtime->event_function36.car_select.car_799d18;float x,y,z;
        std::memcpy(&x,car.data()+0xb0+0x30,4);std::memcpy(&y,car.data()+0xb0+0x34,4);std::memcpy(&z,car.data()+0xb0+0x38,4);
        std::fprintf(stderr,"carb0 %u mode=%u ticks=%u blend=%.4f pause=%u frame95af0c=%u pos=%.4f %.4f %.4f\n",s.game_frames,unsigned(s.runtime->mode_state.current),
            enhancements::display_ticks(),enhancements::display_blend(),unsigned(s.runtime->start_mode.game_flag_780248),unsigned(s.runtime->frame_state.frame_counter_95af0c),x,y,z);
    }
#endif
    if(s.runtime)enhancements::hud_toggle_display(s.runtime->mode_state.current==18u);   // hud_toggle: the mode of the frame drawn now
    apply_pending_language(s);                 // a settings change, between two frames
    auto& p=*s.presenter;
    auto& mixer=audio_thread();
    // Publish the frame clock while the main thread still owns the audio
    // state. Reacquiring the mixer lock after releasing it only to advance
    // this counter can stall rendering behind a whole audio pump.
    ++s.game_frames;
    audio_main_release();   // the mixer thread runs while the frame is recorded
    if(mixer.failed)s.render_failed=true;
    // No platform loading picture: START's 499CC0 creates the loading sprite of the course
    // preset (2F00xx) and the game's own 2D renderer (428170) draws it in the PC frame, as on
    // the PC. (A presenter overlay used to replace it, always with scene 0.)
    if(!p.set_start_loading_visible(false))s.render_failed=true;
    if(!s.frontend_gate_open&&s.runtime&&s.runtime->event_function36.state2_ui_finalize_calls!=0u){
        s.frontend_gate_open=true;s.frontend_visible=true;
        if(!p.set_frontend_visible(true))s.render_failed=true;
    }
    if(s.frontend_gate_open&&s.runtime)frontend_frame(s);
    // pump_audio protects its own state when no mixer thread is running.
    if(!mixer.run&&!s.render_failed&&!pump_audio(s))s.render_failed=true;
    trace_mark("pc_scene");
    // Widescreen: the PC screen the camera sees becomes wide (its FOV 483C10
    // widens, Hor+); the camera's aspect +B8 (set by 484EE0 at init) follows.
    // In a race (modes 16 / 18) the 2D layer spans the whole width for the HUD
    // at the sides (enhancements/hud_widescreen.hpp); menus keep 4:3.
    enhancements::set_hud_full_width(s.runtime&&(s.runtime->mode_state.current==16u||s.runtime->mode_state.current==18u));
    static const bool legacy_goal_canvas=pf::DevSwitches&&std::getenv("OR2_HOST_LEGACY_GOAL_CANVAS")!=nullptr;
    enhancements::set_hud_goal_mode(s.runtime&&!legacy_goal_canvas?s.runtime->mode_state.current:0u);
    enhancements::set_hud_end_screen(s.runtime&&enhancements::hud_end_screen_mode(s.runtime->mode_state.current));   // GAME OVER / TO MENU: full-width 2D
    // The CUSTOM VIEW editor (view_editor.hpp): the paused race runs no CAMERA event (385), so the
    // race camera gets its update here, each change showing at once.
    if(enhancements::view_editor_active()&&s.pc_scene&&s.runtime)
        (void)s.pc_scene->invoke(0x485fe0u,0,385u,s.runtime->mode_state.current,s.runtime->game_mode.game_variant);
    if(s.pc_scene&&s.runtime){
        const auto* video=enhancements::video_backend();
        const bool wide=video?video->current().widescreen:s.widescreen;
        const float width=wide?enhancements::wide_screen_width(480.f):640.f;   // 16:9, 21:9 or 32:9
        if(s.pc_scene->screen_width()!=width){
            s.pc_scene->set_screen(width,480.f);
            pf::g_pc_view_half_width=width*0.5f;
        }
    }
    if(pf::g_goal_render_trace&&s.runtime){
        const auto& r=*s.runtime;const auto& bytes=r.event_function36.car_select.car_799d18;
        const driving::Bytes car(const_cast<std::uint8_t*>(bytes.data()),bytes.size());
        const auto* area=r.race_area.get();
        const bool have_course=area&&area->memory.mapped(0x7d2e8cu,8);
        const auto stage=have_course?area->memory.u32(0x7d2e8cu):0xffffffffu;
        const auto model=have_course?area->memory.u32(0x7d2e90u):0xffffffffu;
        const auto mode=r.mode_state.current,section=std::uint32_t(std::max(0,int(car.i16(0x64))));
        const auto pause=std::uint32_t(r.start_mode.game_flag_780248||r.event_function36.title_pause_flag_7d2614||mode==18u);
        const bool cape=model==0x1cu&&(mode==19u||((mode==16u||mode==18u)&&section>=550u));
        const bool palm=stage==0u&&model==0xfu&&(mode==16u||mode==18u)&&section>=50u&&section<200u;
        const bool active=pf::g_goal_render_trace->trace_materials?
            have_course&&stage==pf::g_goal_render_trace->selected_stage&&(mode==16u||mode==18u||mode==19u):cape||palm;
        if constexpr(pf::DevSwitches)pf::g_goal_render_capture_active.store(active,std::memory_order_relaxed);
        pf::g_goal_render_trace->begin(active,unsigned(r.completed_frames),mode,r.game_mode.game_variant,
            stage,section,pause,enhancements::display_rate(),r.frame_state.updates_95af48,
            enhancements::tweak_on(enhancements::Tweak::ArcadeModels),enhancements::display_blend(),r.timing_state.accumulator_8a8cd0);
    }
    if(s.pc_scene&&s.runtime&&!p.set_pc_scene([&s]{
           // 82E7D4/82E7D8: event 7 (init 4866D0, control 4874A0, goal 4871A0).
           s.pc_scene->scene_82e7d4=s.runtime->race.camera_override.scene_82e7d4;s.pc_scene->interpolation_override_82e7d8=s.runtime->race.camera_override.override_82e7d8;
           s.pc_scene->camera_preset_819634=s.runtime->event_function36.camera_preset_819634;   // 482E70 (Showroom)
           s.pc_scene->pause_780248=s.runtime->start_mode.game_flag_780248;   // 43F9C0: camera 485FE0, sun passes, 46BD30 read it
           s.pc_scene->frame().device_ready_7d2614=s.runtime->event_function36.title_pause_flag_7d2614;   // [7D2614] (449040: pause 440930 / 4409C0, photo 507950): the 40ED60 gate of 449050 / 449220
           s.pc_scene->request_manager_7f94c0=s.runtime->start_mode.manager_state_7f94c0;   // 55A930(7F9460)
           {   // 43FB40 / 4400C0 globals
               auto& g=s.pc_scene->scene_display();auto& r=*s.runtime;
               g.mode_780258=r.game_mode.game_variant;g.scene_7f2428=r.race.car_world.heart_mode_7f2428;
               g.paused_780248=r.start_mode.game_flag_780248;g.object_7f9460_60=r.start_mode.manager_state_7f94c0;
               // 4AF5A0: bit 2 of the first byte of [79F5EC], the SCN_EFC work of event 387 (44BD50 sets it
               // from the stage record's flag 4); no SCN_EFC work open: no event shadow pass.
               g.shadow_79f5ec=r.event_state.slots[387].work_token==pf::PcSceneEffectsState::WorkBase?r.race_effects.scene.work[0]:std::uint8_t(0);
           }
           ProfileScope prof(profile_key(ProfileRenderer,0,ProfSceneRender));
           const auto& course=s.runtime->game_mode.course_runtime;
           const auto* course_matrix=course.selected_copy_active?&course.matrix_7d2da0:nullptr;
           s.pc_scene->render_frame(s.runtime->event_state,s.runtime->mode_state.current,course_matrix);
           pf::native_race_requests_photo(*s.runtime,*s.pc_scene);   // 4819C0 (417D49): the C2C photo shot, after 449050
       }))s.render_failed=true;
    bool drawn=false;
    {ProfileScope prof(profile_key(ProfileRenderer,0,ProfDrawTotal));
     trace_mark("draw");drawn=!s.render_failed&&p.draw();trace_mark("drawn");}
    if(drawn&&s.frame_presented)s.frame_presented();
#if OR2_GAMEPLAY_DIAGNOSTICS
    if(drawn&&pf::gameplay_diag::report_requested.exchange(false)&&s.pc_scene){
        pf::render_worker_fence();s.pc_scene->diagnostic_report();
        frame_profile_report(stdout);pf::gameplay_diag::last_tick=0; // exclude manual snapshot cost
    }
#endif

    if(!s.render_failed&&!drawn){
        s.render_failed=true;
    }else if(!s.render_failed&&s.runtime&&s.frontend_visible&&s.runtime->mode_state.current==32u){
        // Feed authored SUMO_FE completion back to the original key-22
        // owner on the next tick instead of inventing a one-frame finish.
        s.runtime->event_function36.frontend_authored_animation_ready=p.frontend_animation_complete();
    }
    if(mixer.run)audio_main_acquire();
    return 0u;
}

void cleanup_call(void* user,std::uint32_t,std::uint32_t,std::uint32_t){
    auto& s=*static_cast<GameHost*>(user);
    ++s.calls;
    ++s.cleanup_calls;
}

std::int32_t steering_byte(std::int32_t stick_x){
    return std::clamp(stick_x/256,-128,127);
}

// Map the live footer after either input adapter. Its face and shoulder
// features are separate when both shortcuts are present.
void menu_footer_rules(GameHost& s,platform::NativeInputState& out,std::uint64_t held,std::uint64_t down){
    if(!out.connected||!s.runtime)return;
    const auto mode=s.runtime->mode_state.current;
    const bool reset=enhancements::settings_reset_footer_shown();
    const bool icons=enhancements::button_family()!=enhancements::ButtonFamily::None;
    const bool nintendo=enhancements::pad_layout_nintendo();
    const auto left=nintendo?PadY:PadX;
    const auto top=nintendo?PadX:PadY;
    const auto keyboard=s.keyboard_pad_held;
    auto& features=out.frontend.feature_mask;
    if(reset){
        // Window actions use the top face button and keyboard F1.
        features&=~0x10u;
        if(down&(icons?keyboard&PadL:PadL))features|=0x10u;
        return;
    }
    if(!icons||mode==16u||mode==18u)return;
    if(mode==35u){
        // The C2C result's authored prompt is in the GAME atlas.
        features&=~(0x10u|0x8000u|0x40000u);
        if(down&(left|(keyboard&PadL)))features|=0x10u;
        out.frontend.device_held&=~0x10u;
        auto& buttons=out.pc_device.buttons_04;
        buttons&=~(0x8u|0x10u);
        if(held&(left|(keyboard&PadL)))buttons|=0x8u;
        return;
    }
    std::array<std::uint32_t,4> keys{},texts{};
    if(!pf::native_frontend_help_bar(*s.runtime,keys,texts))return;
    const auto find=[&](std::uint32_t key){return std::find(keys.begin(),keys.end(),key);};
    const auto bind=[&](std::uint64_t face,std::uint64_t shoulder,
                        std::uint32_t face_feature,std::uint32_t shoulder_feature,std::uint32_t other_feature){
        const auto legacy=find(shoulder_feature);
        const auto direct=find(face_feature);
        if(legacy==keys.end()&&direct==keys.end())return;
        if(legacy!=keys.end()&&direct!=keys.end())return;
        features&=~(face_feature|shoulder_feature|other_feature);
        if(down&face)features|=direct!=keys.end()?face_feature:shoulder_feature;
        if(down&keyboard&shoulder)features|=shoulder_feature;
    };
    bind(left,PadL,0x8000u,0x10u,0x40000u);
    bind(top,PadR,0x4000u,0x20u,0u);
}
// Port (button_icons): the OUTRUN2SP selector (mode 10) reads two PC device buttons its footers show
// as face buttons (r4dius 2026-11-06: Square shown for the colour but L1 changed it; Triangle shown
// for OUTRUN2 / OUTRUN2SP did nothing):
//  - 4536C0(0x10), switch bit 0x10 = device bit 0x8 (5A7BC0; the pad's L): car colour, transmission,
//    course marks, shown as the left face button (Square on PlayStation);
//  - 4536F0(0x40000), the configuration's view mask = device bit 0x10 (the game mode screen: w+40 toggles the
//    OUTRUN2 / OUTRUN2SP courses), shown as the top face button (Triangle).
// There the face buttons give those bits and the pad's L / its other face button nothing; the
// keyboard's L / X keys keep them. Every pad adapter (map_pad and the ports' own map_input).
void arcade_selector_rules(GameHost& s,platform::NativeInputState& out,std::uint64_t held){
    if(!out.connected||!s.runtime||s.runtime->mode_state.current!=10u||enhancements::button_family()==enhancements::ButtonFamily::None)return;
    const bool nintendo=enhancements::pad_layout_nintendo();
    const std::uint64_t face_left=nintendo?PadY:PadX,face_top=nintendo?PadX:PadY;
    auto& b=out.pc_device.buttons_04;b&=~(0x8u|0x10u);
    if((held&face_left)||(held&s.keyboard_pad_held&PadL))b|=0x8u;
    if((held&face_top)||(held&s.keyboard_pad_held&PadX))b|=0x10u;
}
void map_pad(GameHost& s,platform::NativeInputState& out,std::uint64_t held,std::uint64_t down,const PadStick& left,const PadStick& right){
    // The menus' left / top face buttons by place (user 2026-10-18): Square / Triangle on
    // PlayStation, X / Y on Xbox, Y / X on Switch (pad_layout_nintendo: the labels swap places).
    const bool nintendo=enhancements::pad_layout_nintendo();
    const std::uint64_t face_left=nintendo?PadY:PadX,face_top=nintendo?PadX:PadY;
    out.left_stick_x=left.x;out.left_stick_y=left.y;
    out.right_stick_x=right.x;out.right_stick_y=right.y;
    out.steering=steering_byte(left.x);
    if((held&PadLeft)!=0u)out.steering=-128;
    if((held&PadRight)!=0u)out.steering=127;
    const bool direct_race=OR2_ENHANCEMENTS&&!s.pc_input_layer&&s.runtime&&s.runtime->mode_state.current==16u;
    const auto accelerate=direct_race&&nintendo?PadB:PadA;
    const auto brake=direct_race?face_left:PadB;
    out.accelerator=(held&(PadZR|accelerate))!=0u?255u:0u;
    out.brake=(held&(PadZL|brake))!=0u?255u:0u;
    out.shift_up=(down&PadR)!=0u;
    out.shift_down=(down&PadL)!=0u;
    out.menu_left=(down&PadLeft)!=0u;
    out.menu_right=(down&PadRight)!=0u;
    out.menu_up=(down&PadUp)!=0u;
    out.menu_down=(down&PadDown)!=0u;
    out.menu_confirm=(down&(PadA|PadPlus))!=0u;
    out.menu_cancel=(down&PadB)!=0u;
    // Platform mapping only; PC 48F4F0 owns the deadzone/repeat and 48F5F0
    // owns simultaneous-key priority. Do not replace these axes with edges.
    const bool in_race=s.runtime&&(s.runtime->mode_state.current==16u||s.runtime->mode_state.current==18u);
    if(out.connected){
        out.frontend.axes={std::int16_t(steering_byte(left.x)),std::int16_t(steering_byte(-left.y)),
                           std::int16_t(steering_byte(right.x)),std::int16_t(steering_byte(-right.y))};
        // Start and A both confirm in 48F5F0, but 4D7300 separately checks
        // feature bit 1 to resume rather than select the highlighted row.
        out.frontend.feature_mask=((down&PadPlus)?1u:0u)|((down&PadA)?4u:0u)|(out.menu_cancel?8u:0u)|
            (out.menu_up?0x400u:0u)|(out.menu_left?0x1000u:0u)|
            (out.menu_down?0x800u:0u)|(out.menu_right?0x2000u:0u)|
            // In the race (modes 16 / 18) L/R are only the gear shifts (PC device bits 0x8 / 0x2):
            // feature 0x10 would reach the owner's selector 0x8000 (445817). + stays feature 1,
            // the start key the race owner state 3 turns into the pause menu (444470, key 0x2C).
            // Port: a window's RESET button (Triangle / Y / X, F1, 48F5F0 action 6) in the pause too.
            (in_race?0u:(((down&PadL)?0x10u:0u)|((down&PadR)?0x20u:0u)))|
            ((down&face_left)?0x8000u:0u)|((down&face_top)?0x4000u:0u)|
            // View change (484A40: feature 0x40000; the PC device view button 0x10): the left face button in the
            // menus, the top one in a race (user 2026-12-01: the left one, Y on the Switch, also brakes there).
            ((down&(in_race?face_top:face_left))?0x40000u:0u);
        // PC device bits 0x1000 / 0x2000 (4536C0, 407930 +8) are buttons of their own, not the
        // D-pad: 0x2000 toggles the car class (4C9290) and the music list (4C9940). They were
        // mapped to Left/Right, so Right also changed the class. ZL / ZR now (not used in menus).
        out.frontend.direction_held=((held&PadUp)?0x400u:0u)|((held&PadDown)?0x800u:0u)|((held&PadLeft)?0x1000u:0u)|((held&PadRight)?0x2000u:0u);
        out.frontend.device_held=((down&PadZL)?0x1000u:0u)|((down&PadZR)?0x2000u:0u)|   // one frame per press (4C9290 toggles on every frame it sees the bit)
            // 4536C0(0x10): the PC device's view button, held: the car colour (4C9290, latched by
            // +15D1) and the music RANDOM button, on the left face button (shown as F1 there).
            ((held&face_left)?0x10u:0u);
    }
    // PC device record for 453BB0 (joystick configuration 5A7B50[0]: steer
    // axis 0x0E, accelerator 0x0D, brake 0x0C, shift up 0x2, shift down 0x8,
    // view 0x10; the pedals are 0..255 axis words, the D-pad the digital
    // steering bits filtered by 453860: 0x80 raises the filter toward +1 =
    // right, the stick's sign, 0x100 lowers it = left).
    {
        pf::PcInputDevice d{};
        if(out.connected){
            d.axes_94[0x0e]=std::int16_t(std::clamp<std::int32_t>(left.x,-32768,32767));
            d.axes_94[0x0d]=std::int16_t(out.accelerator);
            d.axes_94[0x0c]=std::int16_t(out.brake);
            // The race-end prompts (modes 34/35) take the face buttons only: R / L (shift up / down) answered them too.
            const bool race_end=s.runtime&&(s.runtime->mode_state.current==34u||s.runtime->mode_state.current==35u);
            d.buttons_04=((!race_end&&(held&PadR))?0x2u:0u)|((!race_end&&(held&PadL))?0x8u:0u)|((held&PadPlus)?0x1u:0u)|
                ((held&(direct_race?face_top:PadX))?0x10u:0u)|((held&PadRight)?0x80u:0u)|((held&PadLeft)?0x100u:0u);
            // Race-end prompts (modes 34/35: 4536F0 masks 4 and 8 = device
            // bits 0x2 and 0x4): B is device 0x4 (no race role in 5A7B50[0]);
            // A adds 0x2 outside GAME only (0x2 is shift up while racing).
            if(held&(direct_race&&nintendo?PadA:PadB))d.buttons_04|=0x4u;
            if((held&PadA)&&s.runtime&&s.runtime->mode_state.current!=16u)d.buttons_04|=0x2u;
        }
        out.pc_device=d;
    }
    // The pad as the DirectInput joystick of the PC input layer (pc_input_devices.hpp):
    // buttons 0 A, 1 B, 2 X, 3 Y, 4 L, 5 R, 6 Minus, 7 Plus, 8/9 stick clicks,
    // 10 ZL, 11 ZR; POV = D-pad; lX/lY left stick, lRx/lRy right stick (DirectInput
    // Y grows downward).
    out.pc_input_layer=s.pc_input_layer;
    if(out.connected){
        auto& p=out.pc_pad;
        static constexpr std::uint64_t order[12]{PadA,PadB,PadX,PadY,PadL,PadR,PadMinus,PadPlus,PadStickL,PadStickR,PadZL,PadZR};
        for(unsigned k=0;k<12;++k)p.buttons[k]=(held&order[k])?0x80u:0u;
        auto axis=[](std::int32_t v){return std::clamp<std::int32_t>(v,-32768,32767);};
        p.axes[0]=axis(left.x);p.axes[1]=axis(-left.y);p.axes[3]=axis(right.x);p.axes[4]=axis(-right.y);
        if(OR2_ENHANCEMENTS){
            p.axes[pf::PcPadRightTriggerAxis]=(held&PadZR)?32767:0;
            p.axes[pf::PcPadLeftTriggerAxis]=(held&PadZL)?32767:0;
        }
        const bool u=held&PadUp,dn=held&PadDown,l=held&PadLeft,r=held&PadRight;
        p.pov=u?(r?4500u:l?31500u:0u):dn?(r?13500u:l?22500u:18000u):r?9000u:l?27000u:0xffffffffu;
    }
    // Production r155: neither X nor Y may bypass the original owner chain.
    out.menu_preview=false;
    out.menu_start_probe=false;
    out.start=(down&PadPlus)!=0u;
    const auto exit_mask=PadPlus|PadL|PadR;
    out.exit_requested=s.render_failed||pf::g_bench_exit||((held&exit_mask)==exit_mask&&(down&exit_mask)!=0u)||(s.runtime&&pf::native_runtime_quit_requested(*s.runtime));   // the title menu Quit ([8A8CAC])
}

#if defined(OR2_HOST_HOOKS)
#if defined(__linux__)
#include <sys/prctl.h>
#endif
// Host test hooks and traces (environment variables of the host runner).
void host_hooks(GameHost& s,std::uint64_t down){
    // Private visual-comparison metadata, sampled at the capture cadence.
    // This lives with the development host hooks, outside shipped game paths.
    static const unsigned capture_every=[]{
        const char* value=std::getenv("OR2_HOST_CAPTURE_EVERY");
        const auto ticks=value?std::strtoul(value,nullptr,10):0ul;
        return ticks>=1ul&&ticks<=60ul?unsigned(ticks):60u;
    }();
    if(s.runtime&&(s.input_samples%capture_every)==0u){
        static std::FILE* capture_meta=[]{const char* p=std::getenv("OR2_HOST_CAPTURE_META");return p?std::fopen(p,"w"):nullptr;}();
        if(capture_meta){
            auto& r=*s.runtime;const auto& car=r.event_function36.car_select.car_799d18;
            float x{},y{},z{};
            std::memcpy(&x,car.data()+0x14u,4);std::memcpy(&y,car.data()+0x18u,4);std::memcpy(&z,car.data()+0x1cu,4);
            std::fprintf(capture_meta,"%u,%u,%u,%.6f,%.6f,%.6f\n",s.input_samples,r.mode_state.current,current_course(r),x,y,z);
            std::fflush(capture_meta);
        }
    }
#if defined(__linux__)
    // Host check OR2_HOST_PTRACER=1: any process may attach gdb (work/audit/gdbsample.sh; Yama scope 1).
    if(static bool once=false;!once){once=true;if(std::getenv("OR2_HOST_PTRACER"))prctl(PR_SET_PTRACER,PR_SET_PTRACER_ANY,0,0,0);}
#endif
    // Host test hook OR2_HOST_EXE_STATE=1: at the first race frame, the FNV-1a of the
    // context's copies of EXE tables (robots .data, particles .data / tire marks), so a
    // test can check that they were taken from an installed image (host_nro_cache_only).
    if(s.runtime&&s.runtime->mode_state.current==16u&&std::getenv("OR2_HOST_EXE_STATE")){
        static bool done=false;
        if(!done){
            done=true;
            auto fnv=[](const std::vector<std::uint8_t>& v){std::uint32_t h=0x811c9dc5u;for(auto b:v){h^=b;h*=0x01000193u;}return h;};
            const auto& r=*s.runtime;
            std::fprintf(stderr,"exe-state robots=%08x particles=%08x tire-marks=%08x\n",
                fnv(r.race.robots.state.data),fnv(r.race_effects.particles.data),fnv(r.race_effects.particles.tire_data));
        }
    }
    // Host test hook OR2_HOST_GOAL=N: the race manager's goal state (450230(1),
    // as its goal line crossing sets it) once the race has run N frames, to
    // exercise modes 19/33 without driving a whole route.
    if(s.runtime&&s.runtime->mode_state.current==16u&&s.input_samples>=OR2_ENV_COUNT("OR2_HOST_GOAL_FROM"))if(const char* g=std::getenv("OR2_HOST_GOAL")){
        if(std::getenv("OR2_HOST_CAPTURE_NATURAL_GOAL"))
            s.runtime->game_mode.course_runtime.force_mode_7f95a8=0u;
        static bool done=false;
        // OR2_HOST_GOAL=N:state:every re-arms for every race (each OutRun stage, to reach the ending).
        if(done&&std::strstr(g,":every")&&s.runtime->race.frames_8367f4<std::strtoul(g,nullptr,10))done=false;
        if(!done&&s.runtime->race.frames_8367f4>=std::strtoul(g,nullptr,10)){
            if(const char* section=std::getenv("OR2_HOST_GOAL_SECTION")){
                auto& area=pf::native_race_area_memory(*s.runtime,nullptr,false);
                const auto car=area.u32(0x799d18u);
                if(car)area.put16(car+0x64u,std::uint16_t(std::strtoul(section,nullptr,0)));
            }
            // OR2_HOST_GOAL=N[:state] (state 1 goal, 2 time over, ...).
            const char* colon=std::strchr(g,':');const std::uint32_t over=colon?std::uint32_t(std::strtoul(colon+1,nullptr,10)):1u;
            done=true;pf::race_set_over_state_450230(s.runtime->race.manager.state,over);
            // C2C championship (variant 5): the goal stage's 46C360(1) too (its record has a next stage and no
            // branch), which the request manager tests (4FC555) to start its goal sequence 4FEA00.
            if(s.runtime->game_mode.game_variant==5u)s.runtime->game_mode.course_runtime.force_mode_7f95a8=1u;
            std::fprintf(stderr,"[%u] host: race goal state set\n",s.input_samples);}
    }
    // Host test hook OR2_HOST_GOAL_COURSE=k: the player's course key ([[799D18]+68], 450380(8))
    // held at k during the goal modes 19 / 33, so the ending 4527F0 (mode 24 init) picks the
    // column of course k (10..14: the five last stages A..E).
    if(s.runtime&&(s.runtime->mode_state.current==19u||s.runtime->mode_state.current==33u))
        if(const char* k=std::getenv("OR2_HOST_GOAL_COURSE")){
            auto& area=pf::native_race_area_memory(*s.runtime,nullptr,false);
            const std::uint32_t car=area.u32(0x799d18u);if(car){
                area.put32(car+0x68u,std::uint32_t(std::strtoul(k,nullptr,0)));
                if(const char* section=std::getenv("OR2_HOST_GOAL_SECTION"))
                    area.put16(car+0x64u,std::uint16_t(std::strtoul(section,nullptr,0)));
            }}
    // Host test hook OR2_HOST_GOAL_SCORE=n: the player's score ([8447DC + id*4], 4B99D0) held at n
    // during the goal modes 19 / 33, so the ranking of the name entry (mode 26) takes a place.
    if(s.runtime&&s.runtime->race_hud&&(s.runtime->mode_state.current==19u||s.runtime->mode_state.current==33u))
        if(const char* k=std::getenv("OR2_HOST_GOAL_SCORE")){
            auto& area=pf::native_race_area_memory(*s.runtime,nullptr,false);
            const std::uint32_t car=area.u32(0x799d18u);const std::uint32_t id=car?area.u32(car):0u;
            auto& g=s.runtime->race_hud->navi.g842800;const std::size_t at=(0x8447dcu-0x842800u)+std::size_t(id)*4u;
            if(id<0x20u&&at+4u<=g.size()){const std::uint32_t v=std::uint32_t(std::strtoul(k,nullptr,0));std::memcpy(g.data()+at,&v,4);}}
    // Host test hook OR2_HOST_LANGUAGE=lang:frame: the settings' language change (set_game_language)
    // once the run reaches `frame`.
    if(s.runtime)if(const char* g=std::getenv("OR2_HOST_LANGUAGE")){
        static bool done=false;const char* colon=std::strchr(g,':');
        const std::uint32_t at=colon?std::uint32_t(std::strtoul(colon+1,nullptr,10)):300u;
        if(!done&&s.input_samples>=at){done=true;set_game_language(s,std::uint32_t(std::strtoul(g,nullptr,10)));
            std::fprintf(stderr,"[%u] host: language %s requested\n",s.input_samples,g);}
    }
    // Host test hook OR2_HOST_OVERLAY=1: a sample of the console performance overlay (main.cpp
    // overlay_frame) to check where it lands over the HUD.
    if(std::getenv("OR2_HOST_OVERLAY"))pf::g_pc_overlay_text="FPS 59.9 16.7ms\nCPU 12.3ms 74%\nGPU 10.1ms 61%\nCLK 1020/768 MHz\nSND 40ms skip 0\n100% noAA 16:9";
    // Host test hook OR2_HOST_UNLOCK=b1,b2,...: licence unlock bits (4474E0: [7C23E0+0x28+b/8] bit b%8)
    // set in the active licence once a profile is loaded (locked menus such as the 15 stage modes).
    if(s.runtime)if(const char* u=std::getenv("OR2_HOST_UNLOCK")){
        auto& lic=s.runtime->event_function36.frontend_profiles.active;
        if(lic.size()>0x60u)for(const char* p=u;*p;){char* e;const auto b=std::strtoul(p,&e,0);if(e==p)break;
            if(0x28u+b/8u<lic.size())lic[0x28u+b/8u]|=std::uint8_t(1u<<(b%8u));p=*e?e+1:e;}
    }
    // Host test hook OR2_HOST_ENTIRETY=1: the active licence as the game's ENTIRETY name code leaves it
    // (447360: every unlock, rank and Coast 2 Coast mission), kept so; sweeps of every mission.
    if(s.runtime&&std::getenv("OR2_HOST_ENTIRETY")){
        auto& lic=s.runtime->event_function36.frontend_profiles.active;
        if(lic.size()>=0x3f2u)pf::frontend_license_unlock_447360(lic);
    }
    if(s.runtime&&std::getenv("OR2_HOST_TRACE_GLOW")){
        const auto& runtime=*s.runtime;
        const auto mode=runtime.mode_state.current;
        if((mode==16u||mode==19u)&&runtime.race_effects.glow_8a8c18){
            static std::array<std::uint32_t,17> previous{};
            std::array<std::uint32_t,17> profile;
            std::memcpy(profile.data(),runtime.race_effects.glow_8a8c18,sizeof(profile));
            if(profile!=previous){
                previous=profile;
                std::uint32_t route{};
                const auto& player=runtime.event_function36.car_select.car_799d18;
                std::memcpy(&route,player.data()+0x5cu,sizeof(route));
                std::fprintf(stderr,"[host glow] sample=%u mode=%u course=%u junction=%u profile=",
                             unsigned(s.input_samples),mode,current_course(runtime),route);
                for(const auto word:profile)std::fprintf(stderr,"%08x,",word);
                std::fputc('\n',stderr);
            }
        }
    }
    // Silent refusals: the frontend/title/START owners record an unported screen
    // key or PC entry in their last_missing fields and stay where they are (the
    // menu freezes without a message). One stderr line per distinct value, so the
    // final check (tools/decomp_final_check.py, "not ported") counts them.
    if(s.runtime){
        const auto& r=*s.runtime;const auto& f=r.event_function36;
        struct Watch{const char* what;std::uint32_t value;};
        const Watch watches[]{
            {"frontend screen key",f.frontend_last_missing_key},{"frontend action",f.frontend_last_missing_action},
            {"frontend ui service",f.frontend_ui_missing_pc},{"title service",f.title_last_missing_service},
            // START: the scene owner's fault (its missing_service field also marks normal async polls)
            {"START service",r.start_mode.last_missing_service},{"START scene fault",r.start_mode.scene_owner_fault}};
        static std::set<std::pair<unsigned,std::uint32_t>> seen;
        for(unsigned i=0;i<std::size(watches);++i){const auto v=watches[i].value;
            if(v!=0u&&v!=~0u&&seen.insert({i,v}).second)
                std::fprintf(stderr,"[%u] [stall] not ported: %s %X (mode %u, the owner waits here)\n",s.input_samples,watches[i].what,v,r.mode_state.current);}
        // Flow: every game mode change, and a stall when nothing the scripts can
        // move (mode, frontend child/depth, title stage, START stages; not the race)
        // changed for OR2_HOST_STALL frames (default 5400; mode 24, the ending and
        // credits, gets 4x). A run that never returns to the frontend shows here.
        static std::uint32_t last_mode=~0u,same=0;static std::uint64_t last_sig=0;static bool stalled=false;
        if(r.mode_state.current!=last_mode){
            std::fprintf(stderr,"[%u] [flow] mode %u -> %u\n",s.input_samples,last_mode,r.mode_state.current);last_mode=r.mode_state.current;}
        const outrun::driving::Bytes owner(const_cast<std::uint8_t*>(f.object.data()),f.object.size());
        std::uint32_t title_stage{};std::memcpy(&title_stage,f.title_owner_object.data()+0x9ac,4);
        std::uint64_t sig=0xcbf29ce484222325ull;
        for(const std::uint64_t v:{std::uint64_t(r.mode_state.current),std::uint64_t(f.state2_selector_child_state),std::uint64_t(owner.u32(0x484)),
                                   std::uint64_t(title_stage),std::uint64_t(r.start_mode.stage),std::uint64_t(r.start_mode.scene_owner_stage),
                                   std::uint64_t(r.game_mode.active)}){sig^=v;sig*=0x100000001b3ull;}
        if(sig!=last_sig||r.mode_state.current==16u){last_sig=sig;same=0;stalled=false;}   // a race (mode 16) runs as long as it is driven
        else if(!stalled){
            static const std::uint32_t limit=[]{const char* e=std::getenv("OR2_HOST_STALL");return e?std::uint32_t(std::strtoul(e,nullptr,10)):5400u;}();
            if(++same>=(r.mode_state.current==24u?limit*4u:limit)){stalled=true;
                std::fprintf(stderr,"[%u] [stall] no progress for %u frames: mode %u child %u depth %u title %u START %u/%u race_frames %u key=%x/%x\n",
                    s.input_samples,same,unsigned(r.mode_state.current),unsigned(f.state2_selector_child_state),owner.u32(0x484),title_stage,unsigned(r.start_mode.stage),
                    unsigned(r.start_mode.scene_owner_stage),unsigned(r.race.frames_8367f4),f.frontend_last_missing_key,f.frontend_last_missing_action);}
        }
    }
    if constexpr(pf::gameplay_diag::Built)if(s.runtime&&s.runtime->mode_state.current==16u){
        static bool captured=false;
        if(!captured)if(const char* frame=std::getenv("OR2_WORLD_CENSUS_AT"))
            if(s.input_samples>=std::strtoul(frame,nullptr,0)){
                captured=pf::draw_census::request(home()+"/draw-workload-census.json");
            }
    }
    // Host test hook OR2_HOST_CAMERA=off:frame (off 94/98/9C): sets the camera word
    // [79F574]+off to 1 once the race has run `frame` frames (485FE0 controllers).
    if(s.runtime&&s.runtime->mode_state.current==16u)if(const char* g=std::getenv("OR2_HOST_CAMERA")){
        static bool done=false;const char* colon=std::strchr(g,':');
        const std::uint32_t off=std::uint32_t(std::strtoul(g,nullptr,16)),at=colon?std::uint32_t(std::strtoul(colon+1,nullptr,10)):60u;
        auto& cam=s.runtime->event_function36.car_select.camera_79fe10;
        if(!done&&s.runtime->race.frames_8367f4>=at&&off+4u<=cam.size()){done=true;cam[off]=1;
            std::fprintf(stderr,"[%u] host: camera +%X = 1\n",s.input_samples,off);}
    }
    // Host test hook OR2_HOST_MODE=mode:frame: requests a game mode once (boot logos,
    // demo route) to exercise mode callbacks no menu reaches.
    if(s.runtime)if(const char* g=std::getenv("OR2_HOST_MODE")){
        static bool done=false;const char* colon=std::strchr(g,':');
        const std::uint32_t want=std::uint32_t(std::strtoul(g,nullptr,10)),at=colon?std::uint32_t(std::strtoul(colon+1,nullptr,10)):300u;
        if(!done&&s.input_samples>=at){done=true;(void)pf::native_runtime_request_mode(*s.runtime,want);
            std::fprintf(stderr,"[%u] host: mode %u requested\n",s.input_samples,want);}
    }
    // Host test hook OR2_HOST_SKIP_ENDING=1: mode 24 (the goal ending, not ported) requests
    // mode 25 at once, to exercise the result / name entry modes after a goal.
    if(s.runtime&&s.runtime->mode_state.current==24u&&std::getenv("OR2_HOST_SKIP_ENDING")){
        static std::uint32_t skips=0;
        if(s.runtime->mode_state.requested!=25u&&pf::native_runtime_request_mode(*s.runtime,25u)&&++skips==1u)
            std::fprintf(stderr,"[%u] host: ending mode 24 skipped to 25\n",s.input_samples);
    }
    // Host test hook OR2_HOST_TIME_HOLD=frames: the race time [7D394C] never drops below
    // `frames`, so an undriven car reaches later stages and forks (route checks).
    if(s.runtime&&s.runtime->mode_state.current==16u)if(const char* g=std::getenv("OR2_HOST_TIME_HOLD")){
        auto& st=s.runtime->race.manager.state;const std::int32_t hold=std::int32_t(std::strtol(g,nullptr,10));
        if(st.time_7d394c<hold)st.time_7d394c=hold;
    }
#if defined(OR2_HOST_NRO)
    // Host test hook OR2_HOST_RATE=hz: the display rate above 60 Hz (enhancements/frame_rate.hpp) and a
    // clock that advances exactly 1/hz per frame, so frames without a game tick happen as on a 120 Hz
    // screen (display-only frames, pause / interpolation checks).
    // OR2_HOST_RATE_FROM=frame: from that host frame on (a race driven at 60 Hz, then shown at hz).
    if(const char* g=std::getenv("OR2_HOST_RATE")){
        static const std::uint32_t hz=std::max<std::uint32_t>(60u,std::uint32_t(std::strtoul(g,nullptr,10)));static bool set=false;
        static const std::uint64_t from=std::getenv("OR2_HOST_RATE_FROM")?std::strtoull(std::getenv("OR2_HOST_RATE_FROM"),nullptr,10):0u;
        if(!set&&s.game_frames>=from){set=true;enhancements::set_display_rate(hz);std::fprintf(stderr,"host: display rate %u Hz, frame clock\n",hz);}
    }
#endif
    // Host test hook OR2_HOST_PAUSEFLAG=1: one line whenever the pause word [780248] (43F9D0) or the
    // event pause depth changes, with the mode (pause / 120 Hz display checks).
    if(s.runtime&&std::getenv("OR2_HOST_PAUSEFLAG")){
        static std::uint32_t last=0xffffffffu;
        const std::uint32_t now=std::uint32_t(s.runtime->start_mode.game_flag_780248)|(s.runtime->event_state.pause_depth<<8);
        if(now!=last){last=now;std::fprintf(stderr,"[%u] host: pause 780248=%u depth=%u mode=%u\n",s.input_samples,
            unsigned(s.runtime->start_mode.game_flag_780248),unsigned(s.runtime->event_state.pause_depth),unsigned(s.runtime->mode_state.current));}
    }
    // Host test hook OR2_HOST_SWAPS=1: one line whenever the count of bank texture slots holding a
    // 406630 replacement (the reflection cube) changes, with the mode (4489F0 restore checks).
    if(s.runtime&&s.runtime->race.robots.renderer&&std::getenv("OR2_HOST_SWAPS")){
        static std::size_t last=~std::size_t(0);const auto now=s.runtime->race.robots.renderer->swapped_originals_406630.size();
        if(now!=last){last=now;std::fprintf(stderr,"[%u] host: 406630 swapped slots=%zu mode=%u\n",s.input_samples,now,unsigned(s.runtime->mode_state.current));}
    }
    // Host test hook OR2_HOST_STATEDUMP=N: `N` frames into every race, the writable regions of the
    // AREA and traffic memories (FNV-1a per region, raw bytes in statedump/ of the run folder) and
    // the course world's lanes, to diff a race reached after other races against a fresh process.
    if(s.runtime&&s.runtime->mode_state.current==16u)if(const char* g=std::getenv("OR2_HOST_STATEDUMP")){
        static std::uint32_t races=0;static bool done=false;static std::uint32_t last_frames=0;
        auto& r=*s.runtime;const std::uint32_t at=std::uint32_t(std::strtoul(g,nullptr,10));
        if(r.race.frames_8367f4<last_frames)done=false;
        last_frames=r.race.frames_8367f4;
        if(!done&&r.race.frames_8367f4>=at){
            done=true;++races;
            (void)pf::make_directory("statedump");
            auto dump=[&](const char* kind,const pf::PcRaceMemory& m){
                for(const auto& g:m.regions()){
                    if(!g.writable||!g.data||!g.size)continue;
                    std::uint32_t h=0x811c9dc5u;for(std::size_t i=0;i<g.size;++i){h^=g.data[i];h*=0x01000193u;}
                    std::fprintf(stderr,"[statedump] race=%u %s base=%08x size=%zx fnv=%08x\n",races,kind,g.base,g.size,h);
                    char name[96];std::snprintf(name,sizeof name,"statedump/r%u_%s_%08x.bin",races,kind,g.base);
                    if(FILE* f=std::fopen(name,"wb")){std::fwrite(g.data,1,g.size,f);std::fclose(f);}
                }
            };
            if(r.race_area)dump("area",pf::native_race_area_memory(r,nullptr,false));
            dump("traffic",pf::native_race_traffic(r).memory);
            const auto& w=r.start_mode.scene_owner_course_world;
            std::fprintf(stderr,"[statedump] race=%u variant=%u course lanes=%d%d%d%d offsets=%d,%d,%d,%d\n",races,unsigned(r.game_mode.game_variant),
                int(w.lane_loaded(0)),int(w.lane_loaded(1)),int(w.lane_loaded(2)),int(w.lane_loaded(3)),
                w.length_offset(0),w.length_offset(1),w.length_offset(2),w.length_offset(3));
            const auto& rt=r.game_mode.course_runtime;
            std::fprintf(stderr,"[statedump] race=%u course records=%p bytes=%zu count=%d selected=%d copy=%d loads=%u ok=%u ta_phase=%u\n",races,
                static_cast<const void*>(rt.records_7d33bc),rt.records_bytes,rt.active_count_7d33c4,rt.selected_index,int(rt.selected_copy_active),
                r.game_mode.course_load_calls,r.game_mode.course_load_success,r.start_mode.ta_phase_83038c);
        }
    }
    // Host test hook OR2_HOST_RETRY=frames[:count]: `frames` into each race (mode 16)
    // request mode 30 (RETRY), `count` times (10), and print the guest heap cursors at
    // every race start: they must stay flat after the first race (PS5 RETRY bug 2026-10-14).
    if(s.runtime)if(const char* g=std::getenv("OR2_HOST_RETRY")){
        static std::uint32_t entered=0,retries=0,last_mode=0;static bool fired=false;
        const char* colon=std::strchr(g,':');
        const std::uint32_t after=std::uint32_t(std::strtoul(g,nullptr,10)),count=colon?std::uint32_t(std::strtoul(colon+1,nullptr,10)):10u;
        auto& r=*s.runtime;const auto mode=r.mode_state.current;
        if(mode==16u&&last_mode!=16u){
            entered=s.input_samples;fired=false;
            const auto& rb=r.race.robots;const auto& t=rb.motion_tables;
            std::fprintf(stderr,"[%u] heaps race=%u robot next=%x blocks=%zu reused=%u | motion next=%x heaps=%zu reused=%u %s | autoscene next=%x files=%zu handles=%zu %s | ghost next=%x live=%zu\n",
                s.input_samples,retries,rb.heap.next,rb.heap.blocks.size(),rb.heap.reused,t.heap_next,t.heaps.size(),t.groups_reused,t.error.c_str(),
                rb.autoscene_file_next,rb.autoscene_files.size(),rb.autoscene_handles.size(),rb.autoscene_error.c_str(),
                r.race_ghosts?r.race_ghosts->next_block:0u,r.race_ghosts?r.race_ghosts->heap.size():std::size_t(0));
        }
        last_mode=mode;
        if(mode==16u&&!fired&&retries<count&&s.input_samples>=entered+after&&pf::native_runtime_request_mode(r,30u)){
            fired=true;++retries;std::fprintf(stderr,"[%u] host: RETRY %u requested\n",s.input_samples,retries);}
    }
    // host_nro trace: one line whenever the frontend/START/GAME position moves.
    if(s.runtime&&(std::getenv("OR2_HOST_TRACE")||frame_profile_live())){   // also over the live log
        const auto& r=*s.runtime;const auto& f=r.event_function36;
        const outrun::driving::Bytes owner(const_cast<std::uint8_t*>(f.object.data()),f.object.size());
        std::uint32_t title_stage{};std::memcpy(&title_stage,f.title_owner_object.data()+0x9ac,4);
        char line[360];std::snprintf(line,sizeof line,"mode=%u child=%u depth=%u welcome=%x start=%u/%u owner=%u missing=%x/%x/%u game=%d/%d ui_missing=%x key=%x/%x cl=%u/%u/%u title=%u/%x",
            r.mode_state.current,f.state2_selector_child_state,owner.u32(0x484),f.frontend_welcome_scene_token,unsigned(r.start_mode.active),
            r.start_mode.stage,r.start_mode.scene_owner_stage,r.start_mode.last_missing_service,r.start_mode.scene_owner_missing_service,r.start_mode.scene_owner_fault,
            int(r.game_mode.active),int(r.game_mode.gameplay_ready),f.frontend_ui_missing_pc,f.frontend_last_missing_key,f.frontend_last_missing_action,r.game_mode.course_load_calls,r.game_mode.course_load_success,r.game_mode.course_loader_phase,
            title_stage,f.title_last_missing_service);
        // Once in GAME: the active events (id/function/callbacks).
        static unsigned game_dump=0;
        if(std::getenv("OR2_HOST_RACERS")&&r.mode_state.current==16u&&game_dump==0u){static bool once=false;if(!once){once=true;
            const auto& rs=r.mission.racers;std::fprintf(stderr,"racers count=%u special=%u cfg=%x:",rs.count_80fb04,rs.special_80fb28,rs.config_80fb0c);
            for(std::uint32_t i=0;i<rs.count_80fb04;++i){const auto* p=rs.racers_80fb00.data()+std::size_t(i)*0xa0u;std::uint32_t a,b;std::memcpy(&a,p+0x54,4);std::memcpy(&b,p+0x5c,4);
                std::fprintf(stderr," [%u %x %x m%u]",i,a,b,p[0x72]);}
            std::fprintf(stderr,"\nmodels 8367C0:");for(unsigned k=0;k<44;++k)if(r.start_mode.scene_owner_models_8367c0[k])std::fprintf(stderr," %u",k);std::fprintf(stderr,"\n");}}
        if((r.mode_state.current==16u||r.mode_state.current==18u)&&(s.input_samples%30u)==0u){
            const auto& cw=r.race.car_world;const auto& car=r.event_function36.car_select.car_799d18;
            float px,py,pz,sp;std::memcpy(&px,car.data()+0x14,4);std::memcpy(&py,car.data()+0x18,4);std::memcpy(&pz,car.data()+0x1c,4);std::memcpy(&sp,car.data()+0x1c4,4);
            std::fprintf(stderr,"[%u] car pos=(%.3f,%.3f,%.3f) speed=%.4f gear=%u rpm=%.1f vol=%d/%d/%d timer=%d err=%x %s\n",s.input_samples,px,py,pz,sp,
                car[0x208]|(car[0x209]<<8),[&]{float v;std::memcpy(&v,car.data()+0x21c,4);return v;}(),cw.analog_7d6810.current[0],cw.analog_7d6810.current[1],cw.analog_7d6810.current[2],
                int(r.game_mode.start_countdown),cw.last_error_pc,cw.last_error.c_str());
            if(std::getenv("OR2_HOST_OWNERDEBUG")){
                const auto& o=r.event_function36.object;std::int8_t depth=std::int8_t(o[0x220]);
                std::uint32_t st,tok,cur;std::memcpy(&st,o.data()+0x218,4);std::memcpy(&tok,o.data()+0x21c,4);std::memcpy(&cur,o.data()+0x488,4);
                std::fprintf(stderr,"   owner state=%u token=%x depth=%d h221=%u h241=%u 518=%d cur488=%x feature=%x\n",st,tok,depth,
                    o[0x221+std::size_t(std::max<int>(depth,0))],o[0x241+std::size_t(std::max<int>(depth,0))],[&]{std::int32_t v;std::memcpy(&v,o.data()+0x518,4);return v;}(),cur,
                    r.event_function36.frontend_input.feature_mask);
                std::fprintf(stderr,"   sel_child=%u sel_result=%u resumes=%u last_missing_action=%x title_stage=%u\n",r.event_function36.state2_selector_child_state,r.event_function36.state2_selector_last_result,r.event_function36.pause_resumes,r.event_function36.frontend_last_missing_action,[&]{std::uint32_t v;std::memcpy(&v,r.event_function36.title_owner_object.data()+0x9ac,4);return v;}());}
            if(std::getenv("OR2_HOST_CARDEBUG")){
                const outrun::driving::Bytes e(const_cast<std::uint8_t*>(car.data()),car.size());
                const outrun::driving::Bytes w(const_cast<std::uint8_t*>(r.event_function36.car_select.body_82e7f0.data()),0x900);
                std::fprintf(stderr,"   e4=%08x e34=%d e38=%d e3c=%d e13=%u dbc=%g e20c=%d e210=%d e48=%d w0=%u w5c=(%g,%g,%g) e20=(%g,%g,%g) e178=%g\n",
                    e.u32(4),e.i32(0x34),e.i32(0x38),e.i32(0x3c),e.u8(0x13),e.f32(0xdbc),e.i32(0x20c),e.i32(0x210),e.i32(0x48),w.u32(0),
                    w.f32(0x5c),w.f32(0x60),w.f32(0x64),e.f32(0x20),e.f32(0x24),e.f32(0x28),e.f32(0x178));
                std::fprintf(stderr,"   e2e=%d e160=%d d4c=%d d4e=%d d50=%d place5c=%08x/%08x/%08x/%08x e68=%08x e27c=%d\n",e.i16(0x2e),e.i16(0x160),e.i16(0xd4c),e.i16(0xd4e),e.i16(0xd50),
                    e.u32(0x5c),e.u32(0x60),e.u32(0x64),e.u32(0x68),e.u32(0x68),e.i32(0x27c));
            }
        }
        if(pf::native_race_end_mode_active(r.mode_state.current)&&(s.input_samples%60u)==0u){
            const auto& o=r.race.camera_override;
            std::fprintf(stderr,"[%u] mode %u %s | override d8=%d scene=%u t=%.1f ec=%u | effects unplayed:",s.input_samples,r.mode_state.current,
                pf::native_race_end_status(r).c_str(),o.override_82e7d8,unsigned(o.scene_82e7d4),o.time_82e7e0,o.steering_82e7ec);
            for(const auto& [id,n]:s.race_effects_unplayed)std::fprintf(stderr," %x x%u",id,n);
            std::fprintf(stderr,"\n");
        }
        // ---- race AREA/SKY trace (OR2_HOST_AREA): begin ----
        if(r.mode_state.current==16u&&std::getenv("OR2_HOST_AREA")&&(s.input_samples%10u)==0u)
            std::fprintf(stderr,"[%u] %s\n",s.input_samples,pf::native_race_area_status(r).c_str());
        // ---- race AREA/SKY trace: end ----
        // ---- race manager trace (OR2_HOST_RACE): begin ----
        if(r.mode_state.current==16u&&std::getenv("OR2_HOST_RACE")&&(s.input_samples%10u)==0u){
            const auto& car=r.event_function36.car_select.car_799d18;float px,py,pz,sp;
            std::memcpy(&px,car.data()+0x14,4);std::memcpy(&py,car.data()+0x18,4);std::memcpy(&pz,car.data()+0x1c,4);std::memcpy(&sp,car.data()+0x1c4,4);
            std::uint32_t e5c,e68;std::int16_t e64;std::memcpy(&e5c,car.data()+0x5c,4);std::memcpy(&e64,car.data()+0x64,2);std::memcpy(&e68,car.data()+0x68,4);
            std::fprintf(stderr,"[%u] race variant=%u preset=%u cd=%d car=(%.3f,%.3f,%.3f) v=%.4f place=%x/%d key=%x 7D2E80=%x 7D2E88=%x | %s\n",s.input_samples,
                r.game_mode.game_variant,r.start_mode.course_preset,int(r.game_mode.start_countdown),px,py,pz,sp,e5c,int(e64),e68,
                r.race.area_state_7d2e80,r.race.area_state_7d2e88,pf::native_race_manager_status(r).c_str());
        }
        // ---- race manager trace: end ----
        // OR2_HOST_POOL=N: every N frames (1 = 100, the old meaning)
        if(const char* pe=std::getenv("OR2_HOST_POOL");pe&&(s.input_samples%std::max(1ul,std::strtoul(pe,nullptr,10)==1ul?100ul:std::strtoul(pe,nullptr,10)))==0u){      // SPRANI pool (event 398 / frontend)
            std::fprintf(stderr,"[%u] mode %u pool:",s.input_samples,r.mode_state.current);
            const auto& in=r.event_function36.frontend_sprites.instances();
            for(std::uint32_t h=0;h<in.size();++h)if(in[h].allocated)std::fprintf(stderr," %u:%08x%s m%u f%.0f",h,in[h].token,in[h].visible?"":"(hidden)",in[h].mode,in[h].frame);
            std::fprintf(stderr,"\n");
        }
        if(r.mode_state.current==16u&&std::getenv("OR2_HOST_SOUND")&&(s.input_samples%60u)==0u)
            std::fprintf(stderr,"[%u] %s\n",s.input_samples,pf::native_race_sound_status(r).c_str());
        if(std::getenv("OR2_HOST_DISPLAY")&&(s.input_samples%60u)==0u){      // events with a given display callback
            const auto want=std::uint32_t(std::strtoul(std::getenv("OR2_HOST_DISPLAY"),nullptr,16));
            for(std::uint32_t id=0;id<r.event_state.slots.size();++id){const auto& e=r.event_state.slots[id];
                if((e.flags&3u)&&e.disp_callback==want)std::fprintf(stderr,"[%u] mode %u event %u/%x f%x (%x,%x,%x,%x) work %x\n",s.input_samples,r.mode_state.current,id,e.function_id,
                    unsigned(e.flags),e.init_callback,e.ctrl_callback,e.disp_callback,e.dest_callback,e.work_token);}
        }
        if((((r.mode_state.current==16u||(r.mode_state.current==13u&&std::getenv("OR2_HOST_START_EVENTS")))&&game_dump<4u&&(s.input_samples%60u)==0u))||(r.mode_state.current==24u&&(s.input_samples%300u)==0u)||(std::getenv("OR2_HOST_ALL_EVENTS")&&std::strstr((std::string(",")+std::getenv("OR2_HOST_ALL_EVENTS")+",").c_str(),(","+std::to_string(s.input_samples)+",").c_str()))){
            ++game_dump;std::fprintf(stderr,"[%u] active events:",s.input_samples);
            for(std::uint32_t id=0;id<r.event_state.slots.size();++id){const auto& e=r.event_state.slots[id];
                if(e.flags&3u)std::fprintf(stderr," %u/%x f%x s%x(%x,%x,%x,%x)",id,e.function_id,unsigned(e.flags),e.display_scene,e.init_callback,e.ctrl_callback,e.disp_callback,e.dest_callback);}
            std::fprintf(stderr,"\n  unhandled callbacks:");
            for(const auto& [k,n]:s.unhandled_callbacks)std::fprintf(stderr," %u/%x x%u",unsigned(k>>32),unsigned(k),n);
            if(s.pc_scene){std::fprintf(stderr,"\n  unported displays:");
                for(const auto& [k,n]:s.pc_scene->unported_displays)std::fprintf(stderr," %x x%u",k,n);
                std::fprintf(stderr,"\n  unported leaves:");
                for(const auto& [k,n]:s.pc_scene->unported_leaves)std::fprintf(stderr," %x x%u",k,n);
                std::fprintf(stderr,"\n  preview car: displays=%u bank_failures=%u preview_inits=%u controls=%u select(46C090)=%u",s.pc_scene->car_displays,s.pc_scene->bank_failures,
                    r.event_function36.car_select.preview_inits,r.event_function36.car_select.preview_controls,s.pc_scene->select_car_draws());
                std::fprintf(stderr,"\n  race car: inits=%u displays=%u car_fault=%x error=%s",r.event_function36.car_select.race_inits,
                    s.pc_scene->race_car_displays,r.event_function36.car_select.fault,s.pc_scene->last_error.c_str());
                std::fprintf(stderr,"\n  car shadows: allocs=%u draws=%u failures=%u unserved=%u error=%s",s.pc_scene->shadow_allocs,s.pc_scene->shadow_draws,
                    s.pc_scene->shadow_failures,r.event_function36.car_select.shadow_unported,s.pc_scene->shadow_error.c_str());
                {const auto& cw=r.race.car_world;const auto& car=r.event_function36.car_select.car_799d18;
                 float px,py,pz,sp;std::memcpy(&px,car.data()+0x14,4);std::memcpy(&py,car.data()+0x18,4);std::memcpy(&pz,car.data()+0x1c,4);std::memcpy(&sp,car.data()+0x1c4,4);
                 std::fprintf(stderr,"\n  player car: frames=%u pos=(%.3f,%.3f,%.3f) speed=%.4f vol=%d/%d/%d error=%x %s missing:",cw.frames,px,py,pz,sp,
                     cw.analog_7d6810.current[0],cw.analog_7d6810.current[1],cw.analog_7d6810.current[2],cw.last_error_pc,cw.last_error.c_str());
                 for(const auto& [k,n]:cw.missing)std::fprintf(stderr," %x x%u",k,n);}
                std::fprintf(stderr,"\n  START resources:");
                for(std::uint32_t k=0;k<r.start_mode.scene_owner_resource_count&&k<r.start_mode.scene_owner_resource_ids.size();++k)
                    std::fprintf(stderr," %x/%u",r.start_mode.scene_owner_resource_ids[k],r.start_mode.scene_owner_resource_modes[k]);
                std::fprintf(stderr,"\n  camera: inits=%u controls=%u unanswered=%u env: inits=%u controls=%u unanswered=%u frames=%u last=%s",
                    s.pc_scene->camera_inits,s.pc_scene->camera_controls,s.pc_scene->camera_unanswered,s.pc_scene->environment_inits,
                    s.pc_scene->environment_controls,s.pc_scene->environment_unanswered,s.pc_scene->frames,s.pc_scene->last_error.c_str());
                {const auto& fx=r.race_effects;                                                     // scn-efc
                 std::fprintf(stderr,"\n  race effects: SCN_EFC inits=%u controls=%u destroys=%u fault=%x %s | PART_EFC inits=%u controls=%u displays=%u dropped=%u fault=%x %s",
                     fx.scene_inits,fx.scene_controls,fx.scene_destroys,fx.scene_fault_pc,fx.scene_fault.c_str(),fx.particle_inits,fx.particle_controls,
                     fx.particle_displays,fx.display_dropped,fx.particles_fault_pc,fx.particles_fault.c_str());}
                if(r.race_ghosts){const auto& g=*r.race_ghosts;   // Time Attack ghosts
                 std::fprintf(stderr,"\n  ghosts: init=%u load=%u files=%u save r/w=%u/%u cars open=%u init=%u ctl=%u destroy=%u disp=%u shadow=%u drawn=%u faults=%u fault=%x %s %s",
                     g.init_calls,g.load_calls,g.file_loads,g.save_reads,g.save_writes,g.cars_opened,g.car_inits,g.car_controls,g.car_destroys,
                     g.displays,g.shadows,g.objects_drawn,g.display_faults,g.fault,g.error.c_str(),g.display_error.c_str());}
                std::fprintf(stderr,"\n  %s",pf::native_race_end_status(r).c_str());
                {const auto& rb=r.race.robots;   // race robots ROB01/ROB03
                 std::fprintf(stderr,"\n  robots: inits=%u controls=%u displays=%u destroys=%u completed=%u skipped=%u faults=%x/%x/%x missing:",
                     rb.inits,rb.controls,rb.displays,rb.destroys,rb.completed,rb.skipped,rb.fault[0],rb.fault[1],rb.fault[2]);
                 std::fprintf(stderr,"\n  autoscene: calls=%u draws=%u skipped=%u fault=%x %s unplayed:",rb.autoscene_calls,rb.autoscene_draws,rb.autoscene_skipped,rb.autoscene_fault,rb.autoscene_error.c_str());
                 for(const auto& [k,n]:rb.autoscene_unplayed)std::fprintf(stderr," %x x%u",k,n);
                 for(const auto& [k,n]:rb.missing)std::fprintf(stderr," %x x%u",k,n);
                 std::fprintf(stderr," unmapped:");for(const auto& [k,n]:rb.unmapped)std::fprintf(stderr," %x x%u",k,n);
                 std::fprintf(stderr," %s",rb.last_error.c_str());for(unsigned q=0;q<8;++q)if(!rb.errors[q].empty())std::fprintf(stderr," [ROB%02u: %s]",q+1u,rb.errors[q].c_str());
                 const auto& db=r.object_db;std::fprintf(stderr,"\n  object db: builds=%u entries=%u lookups=%u misses=%u %s",db.builds,db.count_7d25e0,db.lookups,db.misses,db.error.c_str());
                 std::fprintf(stderr," | chr 488B80: loads=%u files=%u ready=%d fault=%x %s",rb.chr_loads,rb.chr_files,int(rb.chr_ready),rb.chr_fault,rb.chr_error.c_str());std::fprintf(stderr," | motion groups=%u %s",rb.motion_tables.groups_loaded,rb.motion_tables.error.c_str());}}
            std::fprintf(stderr,"\n");
        }
        static std::string last;
        if(last!=line||down){last=line;std::fprintf(stderr,"[%u] %s down=%llx %s | %s\n",s.input_samples,line,(unsigned long long)down,
            r.start_mode.scene_owner_fault_reason.c_str(),r.start_mode.scene_owner_collision_error.c_str());}
    }
}
#else
// Live log (nxlink / TCP): mode changes and, in a race, the car every 30 frames (position, speed,
// gear, steering input, the +4 flags and the +38/+3C/+20C/+210/+5C words) to follow
// collisions and slides from the PC.
void live_log(GameHost& s){
    if(!s.runtime||!frame_profile_live())return;
    const auto& r=*s.runtime;
    static std::uint32_t last_mode=0xffffffffu;
    if(r.mode_state.current!=last_mode){last_mode=r.mode_state.current;
        std::fprintf(stderr,"[%u] mode=%u variant=%u preset=%u\n",s.input_samples,r.mode_state.current,r.game_mode.game_variant,r.start_mode.course_preset);}
    if(r.mode_state.current==16u&&(s.input_samples%30u)==0u){
        const outrun::driving::Bytes e(const_cast<std::uint8_t*>(r.event_function36.car_select.car_799d18.data()),r.event_function36.car_select.car_799d18.size());
        std::fprintf(stderr,"[%u] car pos=(%.2f,%.2f,%.2f) speed=%.3f gear=%u steer=%d e4=%08x e38=%d e3c=%d e20c=%d e210=%d e5c=%08x e48=%d\n",s.input_samples,
            double(e.f32(0x14)),double(e.f32(0x18)),double(e.f32(0x1c)),double(e.f32(0x1c4)),unsigned(std::uint16_t(e.i16(0x208))),int(r.race.car_world.analog_7d6810.current[0]),
            e.u32(4),e.i32(0x38),e.i32(0x3c),e.i32(0x20c),e.i32(0x210),e.u32(0x5c),e.i32(0x48));
    }
}
#endif

// The record bits of the keyboard (407070) as the pad buttons the game reads for them:
// 0x1 start (+), 0x2 A (in the race the device's shift up, R), 0x4 B (no race role), 0x8 /
// 0x10 L / R (in the race shift down, L, and the view, X), the directions, 0x1000 / 0x2000
// ZL / ZR (the pedals; in menus the device's 0x1000 / 0x2000 buttons). 0x200 / 0x400 / 0x800
// and the Home / End bits have no pad button the game reads.
std::uint64_t keyboard_pad(std::uint32_t bits,bool race){
    std::uint64_t p=0;
    if(bits&0x1u)p|=PadPlus;
    if(bits&0x2u)p|=race?PadR:PadA;
    if((bits&0x4u)&&!race)p|=PadB;
    if(bits&0x8u)p|=PadL;
    if(bits&0x10u)p|=race?PadX:PadR;
    if(bits&0x40u)p|=PadUp;
    if(bits&0x20u)p|=PadDown;
    if(bits&0x100u)p|=PadLeft;
    if(bits&0x80u)p|=PadRight;
    if(bits&0x1000u)p|=PadZL;
    if(bits&0x2000u)p|=PadZR;
    return p;
}
void input_sample(void* user,pf::NativeInputState& out){
    auto& s=*static_cast<GameHost*>(user);
    PadSnapshot raw{};
    if(s.read_pad){ProfileScope prof(profile_key(ProfileRenderer,0,ProfPadRead));raw=s.read_pad();}   // (timed: the stutter log's "pad")
    PadSnapshot pad=input_replay().sample(s,raw);   // race_replay.hpp (development builds)
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
    if(OR2_ENV_COUNT("OR2_TYPED_LIGHT_FRAME")||OR2_ENV_COUNT("OR2_TYPED_ORIGIN_KEY")||
       OR2_ENV_COUNT("OR2_TYPED_ORIGIN_KEY_SECOND")||OR2_ENV_ON("OR2_TYPED_GPU_SOURCE_TAG")||
       OR2_ENV_ON("OR2_TYPED_COURSE_LAYOUT_CENSUS")||OR2_ENV_ON("OR2_TYPED_ORIGIN_ALL")||
       OR2_ENV_COUNT("OR2_TYPED_LAYER8_SOURCE_SAMPLE")){
        const auto& replay=input_replay();
        unsigned sample=replay.active()?unsigned(replay.frames):0u;
#if defined(OR2_DEV_HOST_HOOKS)
        if(!sample&&OR2_ENV_ON("OR2_HOST_TRACE_MODEL_ORIGINS"))sample=unsigned(s.input_samples);
#endif
        pf::model_lighting_trace::replay_sample.store(sample,std::memory_order_relaxed);
    }
#endif
    // An exit request belongs to the host lifetime, not only this input sample.
    // Catch-up can sample again before input_continue runs; action remapping
    // must not consume the raw exit chord either.
    const auto exit_mask=PadPlus|PadL|PadR;
    const bool exit_requested=s.input.exit_requested||s.render_failed||input_replay().exit_requested()||
        ((pad.held&exit_mask)==exit_mask&&(pad.down&exit_mask)!=0u)||
        (s.runtime&&pf::native_runtime_quit_requested(*s.runtime))||
        (g_quit_after_samples&&++s.quit_after_count>=g_quit_after_samples)||g_quit_slow_requested;
    // The replay's files are closed before the host leaves: the Switch exit (_Exit, no destructors)
    // after a replay's end crashed in the Homebrew loader with them still open (2026-11-21).
    if(exit_requested&&input_replay().active())input_replay().close();
    ensure_autoplay(s);
    // The frontend's quit (the title's back / Esc message, yes): the main loop's exit [8A8CAC].
    {static bool said=false;if(s.runtime&&!said&&pf::native_runtime_quit_requested(*s.runtime)){said=true;std::fprintf(stderr,"[game] quit requested ([8A8CAC] = 1)\n");}}
    auto& ap=autoplay();
    std::uint64_t held=pad.held,down=pad.down;
    if(ap.on){
        const unsigned f=++ap.frame;
        std::uint64_t h=ap.at(f),prev=f>1?ap.at(f-1):0;
        if(ap.frames&&f>=ap.frames){h=PadL|PadR|PadPlus;prev=f>ap.frames?h:0;}
        held|=h;down|=h&~prev;
        if(ap.trace&&s.runtime){const auto& r=*s.runtime;
            std::fprintf(ap.trace,"f=%u mode=%u child=%u start=%u/%u game=%d\n",f,r.mode_state.current,r.event_function36.state2_selector_child_state,
                unsigned(r.start_mode.active),r.start_mode.stage,int(r.game_mode.active));std::fflush(ap.trace);}
        if(f==ap.diag_frame&&s.presenter)for(unsigned k=0;k<ap.diag_mode;++k)s.presenter->cycle_pc_diagnostic();
    }
    std::uint64_t pad_held=held,pad_down=down;   // before synthesizing the menu's keyboard buttons
    const bool driving=OR2_ENHANCEMENTS&&s.runtime&&s.runtime->mode_state.current==16u;
    const bool separate_keyboard=driving&&s.pc_input_layer&&bool(s.read_keys);
    std::uint32_t race_keyboard_buttons=0;
    // The PC keyboard through the original key tables (menus 61E678: Enter select, Esc back,
    // Space start; the race 61E6B8: Esc start = pause, Up / Down the pedals, W / E the gears).
    std::uint64_t keyboard=0;bool hud_key=false;
    if(s.read_keys&&s.runtime){
        std::array<std::uint8_t,256> keys{};s.read_keys(keys);
        hud_key=(keys[0x44]&0x80u)!=0u;                               // F10 (DIK 0x44): hud_toggle
        const auto mode=s.runtime->mode_state.current;
        const auto keys_held=pf::native_pc_keyboard_buttons(*s.runtime,keys.data(),mode);
        keyboard=keyboard_pad(keys_held,mode==16u);
        if(separate_keyboard){
            // Keep the existing keyboard actions, independent of the gamepad's physical bindings.
            race_keyboard_buttons=keys_held&0x31f3u;
            if(keyboard&PadL)race_keyboard_buttons|=0x4u;
        }
        held|=keyboard;down|=keyboard&~s.keyboard_pad_held;
    }
    s.keyboard_pad_held=keyboard;
    std::uint64_t debug_consumed=0;
    if constexpr(pf::gameplay_diag::Built){
        debug_consumed=enhancements::gameplay_debug_input(s.runtime?s.runtime->mode_state.current:0u,held,down);
        held&=~debug_consumed;down&=~debug_consumed;pad_held&=~debug_consumed;pad_down&=~debug_consumed;
        pad.held&=~debug_consumed;pad.down&=~debug_consumed;
    }

    // online_chat (online_extras.hpp): L (the Y key on the keyboard) opens the chat box in the online screens
    // (mode 32, signed in): with the button icons their FRIENDS / LICENSE items take the left / top
    // face buttons there and L / R are free (user 2026-10-18: L / R only once the four face buttons
    // are taken). While it is open it takes the pad and the keyboard and the game gets no input.
    if(s.runtime){
        const bool online=s.runtime->mode_state.current==32u&&pf::native_network_u8(0x7d68bcu)!=0u;
        const bool l_free=enhancements::button_family()!=enhancements::ButtonFamily::None;
        const enhancements::OnlineChatPad cp{l_free&&(pad_down&PadL)!=0u,(pad_down&PadUp)!=0u,(pad_down&PadDown)!=0u,(pad_down&PadLeft)!=0u,
            (pad_down&PadRight)!=0u,(pad_down&PadA)!=0u,(pad_down&PadB)!=0u,(pad_down&PadPlus)!=0u};
        std::array<std::uint8_t,256> keys{};if(s.read_keys)s.read_keys(keys);
        if(enhancements::online_chat_input(online,cp,s.read_keys?keys.data():nullptr)){held=0;down=0;keyboard=0;}
    }
    out.connected=pad.connected||keyboard!=0u;
    out.raw_buttons_held=held;
    out.raw_buttons_down=down;
    if(s.runtime)enhancements::boot_logos_frame(*s.runtime,down);   // skip_logos: a new press skips the boot logo on screen
    if(s.runtime)enhancements::vibration_tick(s.runtime->mode_state.current==16u);   // vibration: off outside the driving race (pause, race end)
    if(s.runtime)enhancements::hud_toggle_frame(s.runtime->mode_state.current==16u,hud_key,(pad.held&PadLeft)!=0u,s.runtime->mode_state.current==18u);   // hud_toggle: F10 / the pad's D-pad left
    if(static const bool trace=std::getenv("OR2_HUD_TRACE")!=nullptr;trace&&s.runtime&&(s.input_samples%60u)==0u)   // Port diagnostic: the HUD toggle
        std::fprintf(stderr,"[hud] frame %u mode %u left %d alpha %.2f\n",s.input_samples,s.runtime->mode_state.current,int((pad.held&PadLeft)!=0u),enhancements::hud_alpha());
    if constexpr(pf::gameplay_diag::Built){if(enhancements::gameplay_debug_take_info_toggle()&&s.platform_keys)s.platform_keys(0,PadMinus);}
    if(s.platform_keys)s.platform_keys(held|((debug_consumed&PadMinus)?PadMinus:0u),down);
    out.raw_buttons_up=pad.up;
    // The right-stick look in a race (camera_views.hpp camera_views_orbit).
    {const bool race=s.runtime&&s.runtime->mode_state.current==16u;
     enhancements::camera_views_orbit_input(race?pad.right.x:0,race?pad.right.y:0);}
    // cd_switcher (cd_switcher.hpp): the next / previous track keys (a key the game's keyboard mapping
    // uses in the race keeps its action) and the pad's D-pad up / down, in a race.
    if(s.runtime&&enhancements::tweak_on(enhancements::Tweak::CdSwitcher)){
        const auto& k=enhancements::cd_switcher_keys();
        bool next=false,prev=false;
        if(s.runtime->mode_state.current==16u){
            if(s.read_keys){
                std::array<std::uint8_t,256> keys{};s.read_keys(keys);
                auto free=[&](std::uint8_t dik){std::array<std::uint8_t,256> probe{};probe[dik]=0x80u;
                    return pf::native_pc_keyboard_buttons(*s.runtime,probe.data(),16u)==0u;};
                next=k.next&&(keys[k.next]&0x80u)&&free(k.next);
                prev=k.prev&&(keys[k.prev]&0x80u)&&free(k.prev);
            }
            if(k.pad==enhancements::CdSwitcherPad::DpadUp&&(pad.held&PadUp)!=0u)next=true;
            if(k.pad==enhancements::CdSwitcherPad::DpadUp&&(pad.held&PadDown)!=0u)prev=true;   // D-pad down: the previous track
        }
        enhancements::cd_switcher_frame(*s.runtime,next,prev);
    }
    // allow_horn (OutRun2006Tweaks AllowHorn): the horn button (switch 0x10) honks in any race, not
    // only in the "Honk the Horn!" requests; their voice 0x1BC, looped while held (0x9BC as
    // 509010 plays it), stopped on release (0x81BC) or when the race leaves mode 16.
    if(s.runtime){
        static bool honking=false,horn_armed=false;
        auto& c=*s.runtime;auto& w=c.race.car_world;
        // A button still held from the pause menu (A on RETURN TO GAME) does not honk: the horn waits for
        // its release after the race resumes (user 2026-12-01).
        const bool horn_bit=(w.switch_7d6770.held&0x10u)!=0u;
        if(c.mode_state.current!=16u)horn_armed=false;else if(!horn_bit)horn_armed=true;
        const bool held_horn=enhancements::tweak_on(enhancements::Tweak::AllowHorn)&&c.mode_state.current==16u&&
            horn_armed&&horn_bit;
        // Port diagnostic: OR2_HORN_TRACE, the race switch bits and the pad each time they change.
        if(static const bool trace=std::getenv("OR2_HORN_TRACE")!=nullptr;trace&&c.mode_state.current==16u){
            static std::uint32_t last=~0u;static std::uint64_t last_pad=~0ull;
            if(w.switch_7d6770.held!=last||held!=last_pad){last=w.switch_7d6770.held;last_pad=held;
                std::fprintf(stderr,"[horn] frame %u switch %08x pad %llx horn %d\n",s.input_samples,last,(unsigned long long)held,int(held_horn));}
        }
        if(held_horn||honking){
            driving::PcSoundQueue q{driving::Bytes(w.sound_entries_9563e8.data(),w.sound_entries_9563e8.size()),
                driving::Bytes(w.sound_state.data(),w.sound_state.size()),std::uint8_t(c.event_state.slots[383].flags)};
            if(held_horn)driving::pc_enqueue_sound(q,0x9bcu);
            else driving::pc_enqueue_sound(q,0x81bcu);
            honking=held_horn;
        }
    }
    auto controller_held=separate_keyboard?pad_held:held;
    auto controller_down=separate_keyboard?pad_down:down;
    // While driving, the D-pad's horizontal directions belong to HUD toggle
    // and its free counterpart. Keyboard steering and menu navigation stay available.
    if(driving){
        const auto reserved=(PadLeft|PadRight)&~(separate_keyboard?0u:keyboard);
        controller_held&=~reserved;controller_down&=~reserved;
    }
    if(s.map_input)s.map_input(controller_held,controller_down,pad,out);
    else map_pad(s,out,controller_held,controller_down,pad.left,pad.right);
#if defined(OR2_HOST_HOOKS)
    // Complete-route reproduction: real steering input at a fork, without
    // replacing the course, advancing the car, or forcing the goal state.
    if(OR2_ENV_ON("OR2_HOST_FORK_RIGHT")&&driving&&s.runtime->game_mode.game_variant<=1u){
        const auto& bytes=s.runtime->event_function36.car_select.car_799d18;
        const driving::Bytes car(const_cast<std::uint8_t*>(bytes.data()),bytes.size());
        if(car.u32(0x5c)!=0u&&car.i16(0x64)<100){out.steering=40;out.pc_pad.axes[0]=10240;}
    }
#endif
    if(separate_keyboard){
        out.connected|=keyboard!=0;
        out.pc_input_layer|=keyboard!=0;
        out.pc_pad.race_keyboard_buttons=race_keyboard_buttons;
        // The pause owner consumes the frontend Start edge.
        if(down&keyboard&PadPlus){out.frontend.feature_mask|=1u;out.start=true;}
    }
    menu_footer_rules(s,out,held,down);
    arcade_selector_rules(s,out,held);
    out.exit_requested=out.exit_requested||exit_requested;
    // Every frame (the configuration screen polls the pad outside 453BB0 too).
    if(s.runtime&&out.pc_input_layer)pf::native_pc_input_set_pad(*s.runtime,out.pc_pad);
#if defined(OR2_HOST_HOOKS)
    host_hooks(s,down);
    if(static const bool capture=std::getenv("OR2_HOST_CAPTURE_STAGE")!=nullptr&&
        std::getenv("OR2_HOST_CAPTURE_KEEP_ENDING")==nullptr;capture&&s.runtime){
        const auto& r=*s.runtime;std::uint32_t junction=0;
        if(r.mode_state.current==16u)std::memcpy(&junction,r.event_function36.car_select.car_799d18.data()+0x5cu,4);
        if(junction!=0u||r.mode_state.current==19u||r.mode_state.current==33u){
            std::fprintf(stderr,"[capture] circuit complete: %s frame=%u\n",junction?"junction":"goal",s.input_samples);
            out.exit_requested=true;
        }
    }
#else
    live_log(s);
#endif
    input_replay().after_sample(s);
    s.input=out;
    s.seen_buttons|=held|down;
    ++s.input_samples;
    if(s.sample_status)s.sample_status(out,held,down,pad.up);
}

void event_invoke(void* user,std::uint32_t callback,std::uint32_t work,std::uint32_t event_id){
    auto& s=*static_cast<GameHost*>(user);
    ++s.event_callbacks;s.last_event=event_id;s.last_callback=callback;
    if(autoplay().trace){char t[32];std::snprintf(t,sizeof t,"e%u:%x",unsigned(event_id),unsigned(callback));trace_mark(t);}
    bool diagnostic_lifecycle=true;
    if constexpr(pf::gameplay_diag::Built){
        if(s.runtime&&event_id<s.runtime->event_state.slots.size()){
            const auto& slot=s.runtime->event_state.slots[event_id];
            diagnostic_lifecycle=callback!=slot.ctrl_callback||callback==slot.init_callback||callback==slot.dest_callback;
            if(pf::gameplay_diag::skip_control(event_id,!diagnostic_lifecycle))return;
        }
    }
    const pf::gameplay_diag::CpuScope diagnostic_cpu(pf::gameplay_diag::control_feature(event_id),diagnostic_lifecycle||pf::gameplay_diag::protected_control(event_id));
    ProfileScope prof(profile_key(ProfileEvent,event_id,callback));
    if(event_id==405u&&callback==0x49e490u)++s.event_405_init;
    if(event_id==405u&&callback==0x49e4a0u)++s.event_405_ctrl;
    if(event_id==406u&&callback==0x414940u)++s.event_406_init;
    if(event_id==406u&&callback==0x414980u)++s.event_406_ctrl;
    if(event_id==406u&&callback==0x414bb0u)++s.event_406_dest;
    if(s.runtime&&pf::native_mission_event_invoke(*s.runtime,callback))return;
    if(s.runtime&&pf::native_race_end_event_invoke(*s.runtime,callback))return;   // event 0x188 result screens
#if defined(OR2_HOST_HOOKS)
    try{
#endif
    if(s.pc_scene&&s.runtime){
        auto& scene=*s.pc_scene;
        const pf::NativeEnvironmentHook environment=[&scene](outrun::driving::Bytes v,outrun::driving::Bytes c,
            const std::function<void(outrun::driving::PcEnvironmentFrame&,const outrun::driving::CourseCollisionTables&,
                                     outrun::driving::PcEnvironmentBlendContext&)>& fn){scene.with_environment(v,c,fn);};
        // ---- race sound (events 383 SOUND / 360 COMM_TRANS): begin ----
        if(pf::native_sprite2d_event(*s.runtime,callback))++s.pc_scene_callbacks;   // event 398 in GAME
        else if(pf::native_race_hud_event_invoke(*s.runtime,callback,work,event_id,scene.matrices(),&scene))++s.pc_scene_callbacks; // HUD 389/388
        else if(pf::native_race_sound_invoke(*s.runtime,callback,&scene))++s.pc_scene_callbacks;
        else
        // ---- race sound: end ----
        // ---- race manager (event 359: 450790/4515B0/44FE10): begin ----
        if(pf::native_race_manager_invoke(*s.runtime,callback,scene.matrices(),&scene))++s.pc_scene_callbacks;
        else
        // ---- race manager: end ----
        // ---- race AREA/SKY (events 390/391): begin ----
        if(pf::native_race_area_event_invoke(*s.runtime,callback,work,event_id,scene.matrices(),&scene))++s.pc_scene_callbacks;
        else
        // ---- race AREA/SKY: end ----
        if(pf::native_car_event_invoke(*s.runtime,callback,environment,scene.matrices()))++s.pc_scene_callbacks;
        else if(scene.invoke(callback,0,event_id,s.runtime->mode_state.current,s.runtime->game_mode.game_variant))++s.pc_scene_callbacks;
        else if(pf::native_race_requests_event(*s.runtime,callback,work,scene.matrices()))++s.pc_scene_callbacks;   // event 0x190 (variant 5)
        else if(pf::native_bulk_event_invoke(*s.runtime,callback,work,scene.matrices()))++s.pc_scene_callbacks;   // translated original
#if defined(OR2_HOST_HOOKS)
        // Callbacks whose work the native platform does instead (not missing code): 398 sound loop
        // 427F70, 405 title owner 49E490/49E4A0 (445BE0), 406 Win32 message pump 414940/414980/414BB0.
        else if(!(callback==0x427f70u||callback==0x49e490u||callback==0x49e4a0u||callback==0x414940u||callback==0x414980u||callback==0x414bb0u))
            ++s.unhandled_callbacks[(std::uint64_t(event_id)<<32)|callback];
#endif
    }
#if defined(OR2_HOST_HOOKS)
    }catch(const std::exception& e){std::fprintf(stderr,"event %u callback %x threw: %s\n",event_id,callback,e.what());throw;}
#endif
}

void mode_invoke(void* user,std::uint32_t callback,std::uint32_t,pf::NativeModePhase phase){
    auto& s=*static_cast<GameHost*>(user);
    ++s.mode_callbacks;
    if(phase==pf::NativeModePhase::Init)++s.mode_init;
    else if(phase==pf::NativeModePhase::Control)++s.mode_ctrl;
    else ++s.mode_exit;
    s.last_callback=callback;
}

bool start_ready(void* user,std::uint32_t pc_entry){
    auto& s=*static_cast<GameHost*>(user);
    return s.runtime&&pf::native_start_owned_resource_ready(*s.runtime,pc_entry);
}

bool start_call(void* user,std::uint32_t pc_entry,const std::uint32_t* args,std::size_t count,std::uint32_t& result){
    auto& s=*static_cast<GameHost*>(user);
    return s.runtime&&pf::native_start_owned_call(*s.runtime,pc_entry,args,count,result);
}

bool input_continue(void* user,std::uint32_t frames){
    const auto& state=*static_cast<GameHost*>(user);
    // Plus is a frontend/START input. Only the advertised L+R+Plus chord
    // exits the native runtime (development benches: g_quit_after_samples frames, race_replay.hpp).
    if(g_quit_after_samples&&frames>=g_quit_after_samples)return false;
    if(g_capture_every_frames&&frames&&frames%g_capture_every_frames==0u&&frames>=g_capture_from_frame&&
       (!g_capture_to_frame||frames<=g_capture_to_frame))pf::request_render_capture();
    return !state.render_failed&&!state.input.exit_requested;
}
}

bool bind_runtime(GameHost& host,pf::NativeRuntimeContext& context,RuntimeBinding& b){
    if constexpr(pf::DevSwitches){
        pf::g_prepared_original_recipes=OR2_ENV_ON("OR2_PREPARED_ORIGINAL_RECIPES");
        pf::g_flat_node_preparation=OR2_ENV_ON("OR2_FLAT_NODE_PREPARATION");
        pf::g_static_material_control=OR2_ENV_ON("OR2_STATIC_MATERIAL_CONTROL");
        pf::g_identity_world_centres=OR2_ENV_ON("OR2_IDENTITY_WORLD_CENTRES");
        pf::g_render_light_native=OR2_ENV_ON("OR2_RENDER_LIGHT_NATIVE");
        pf::g_pixel_uniform_usage=OR2_ENV_ON("OR2_PIXEL_UNIFORM_USAGE");
        pf::g_render_cpu_fast=!OR2_ENV_ON("OR2_RENDER_CPU_REFERENCE");
        pf::g_render_cpu_state_fast=pf::g_render_cpu_fast&&!OR2_ENV_ON("OR2_RENDER_CPU_STATE_REFERENCE");
        pf::g_render_cpu_light_fast=pf::g_render_cpu_fast&&OR2_ENV_ON("OR2_RENDER_CPU_LIGHT_CACHE")&&!OR2_ENV_ON("OR2_RENDER_CPU_LIGHT_REFERENCE");
#if OR2_NATIVE_SCENE_SERVICES
        constexpr bool batch_reuse=false,grouped_publish=false;
#else
        const bool batch_reuse=render::g_relay_batch_reuse=pf::g_render_cpu_fast&&!OR2_ENV_ON("OR2_RELAY_BATCH_REFERENCE");
        const bool grouped_publish=render::g_relay_grouped_publish=OR2_ENV_ON("OR2_RELAY_GROUPED_PUBLISH");
#endif
        pf::g_pmt_bounds_sliced=OR2_ENV_ON("OR2_BOUNDS_SLICE");
        pf::g_glare_target_reuse=!OR2_ENV_ON("OR2_GLARE_TARGET_REFERENCE");
        pf::g_pixel_block_index=!OR2_ENV_ON("OR2_PIXEL_BLOCK_REFERENCE")&&!OR2_ENV_ON("OR2_RENDER_CPU_REFERENCE");
        pf::g_relay_coalesce_clear=OR2_ENV_ON("OR2_RELAY_CLEAR_REUSE");
        pf::g_fxaa_early_exit=OR2_ENV_ON("OR2_FXAA_EARLY_EXIT");
        pf::g_inflate_reuse.store(OR2_ENV_ON("OR2_INFLATE_REUSE"));
        pf::g_loading_trace.store(OR2_ENV_ON("OR2_LOADING_TRACE"));
        // The value the diagnostic command "diag vehicle-lod" set stays across runtime bindings.
        if(const auto* value=std::getenv("OR2_VEHICLE_DETAIL_DISTANCE")){
            const float distance=std::strtof(value,nullptr);
            if(std::isfinite(distance)&&distance>0.f&&distance<=10000.f)pf::g_vehicle_detail_distance=distance;
        }
        pf::g_reflection_face_budget=0;
        if(const auto* value=std::getenv("OR2_REFLECTION_FACE_BUDGET")){
            const auto budget=unsigned(std::strtoul(value,nullptr,10));if(budget==1u||budget==2u)pf::g_reflection_face_budget=budget;
        }
        unsigned idle=0;if(const auto* value=std::getenv("OR2_RELAY_IDLE_POLICY")){idle=unsigned(std::strtoul(value,nullptr,10));if(idle>2u)idle=0;}
        pf::g_relay_idle_policy.store(idle);
        std::printf("[audit CPU deep] pixel-index=%u shared-bright=%u\n",unsigned(pf::g_pixel_block_index),unsigned(pf::g_glare_target_reuse));
        std::printf("[audit trials] fxaa-early=%u inflate-reuse=%u\n",unsigned(pf::g_fxaa_early_exit),unsigned(pf::g_inflate_reuse.load()));
        std::printf("[render CPU] fast=%u state=%u lights=%u batch=%u grouped=%u\n",unsigned(pf::g_render_cpu_fast),unsigned(pf::g_render_cpu_state_fast),unsigned(pf::g_render_cpu_light_fast),unsigned(batch_reuse),unsigned(grouped_publish));
        std::printf("[performance trials] bounds-sliced=%u vehicle-detail=%.0f reflection-faces=%u idle=%u clears=%u load-trace=%u\n",
            unsigned(pf::g_pmt_bounds_sliced),pf::g_vehicle_detail_distance,pf::g_reflection_face_budget,idle,unsigned(pf::g_relay_coalesce_clear),unsigned(pf::g_loading_trace.load()));
    }
    // D3DX29 selects its SSE bodies on the original PC. Keep that arithmetic
    // profile across all ports, including ARM hosts with different estimates.
    driving::pc_d3dx_select_cpu_profile(driving::PcD3dxCpuProfile::ReferenceSse);
    host.runtime=&context;
#if !defined(OR2_HOST_HOOKS)
    pf::fault_log_to_console(pf::log_file_on());   // system/fault_log.hpp: the faults a player's game survives, into the single log
#endif
    // The device's x87 self-check (pc_x87_golden.cpp): OR2_X87_GOLDEN, or a file x87_golden in the
    // launch folder (consoles have no environment). Off by default.
    {std::FILE* f=std::fopen((home()+"/x87_golden").c_str(),"rb");const bool file=f!=nullptr;if(f)std::fclose(f);
     if(std::getenv("OR2_X87_GOLDEN")||file)
         std::fprintf(stderr,"[x87] %s\n",outrun::driving::x87_golden_summary(outrun::driving::x87_golden_check()).c_str());}
    // The options.ini enhancements (enhancements/tweaks.hpp), skip_logos with them (a press skips the
    // boot logo on screen, boot_logos.hpp). On the host runner OR2_HOST_SPLASH (below) still decides first.
    enhancements::boot_logos_boot(context,home()+"/options.ini");
    pf::native_network_set_online_server(enhancements::online_server());   // online_server (tweaks.hpp): the Demonware names' replacement
    // Host test hook: OR2_ONLINE_SERVER replaces it (automated runs point at a local host, so no
    // account is ever created on the real server by a scripted run).
    if(const char* host=std::getenv("OR2_ONLINE_SERVER"))pf::native_network_set_online_server(host);
    pf::login_protect_set_enabled(enhancements::tweak_on(enhancements::Tweak::ProtectLoginData));   // protect_login_data: common.dat's remembered passwords
#if defined(OR2_HOST_HOOKS)
    {auto& h=pf::dev_hooks();
#if defined(OR2_HOST_NRO)
     h.log_faults=true;
     // Every caught port fault, per source line, at exit (system/port_fault.hpp).
     {static bool once=false;if(!once){once=true;std::atexit([]{pf::port_fault_summary(stderr);});}}
     // The host runner's frame scripts start at the welcome screen: the 792-frame SPLASH of
     // the first frontend entry ([6319A1] = 1, 445555) is skipped unless OR2_HOST_SPLASH=1.
     if(!std::getenv("OR2_HOST_SPLASH"))context.event_function36.global_mode_6319a1=0u;
#endif
     h.fixed_clock=std::getenv("OR2_HOST_FIXEDCLOCK")!=nullptr;
     if constexpr(pf::DevSwitches)if(const char* path=std::getenv("OR2_GOAL_DIAGNOSTICS"))pf::configure_goal_render_trace(path);
     if constexpr(pf::DevSwitches)if(const char* path=std::getenv("OR2_RENDER_DIAGNOSTICS")){
         pf::configure_goal_render_trace(path);pf::g_goal_render_trace->trace_materials=true;
         const char* stage=std::getenv("OR2_RENDER_STAGE");pf::g_goal_render_trace->selected_stage=stage?std::uint32_t(std::strtoul(stage,nullptr,0)):0u;
         if(const char* from=std::getenv("OR2_RENDER_FROM"))pf::g_goal_render_trace->first_frame=std::uint32_t(std::strtoul(from,nullptr,0));
         if(const char* to=std::getenv("OR2_RENDER_TO"))pf::g_goal_render_trace->last_frame=std::uint32_t(std::strtoul(to,nullptr,0));
     }
     // Lockstep runs load the PMT banks and background reads synchronously (step_banks(0)):
     // the budgeted loading follows the wall clock, so the draw order would differ between runs.
     if(h.fixed_clock&&!std::getenv("OR2_HOST_BUDGETED_BANKS"))pf::retail_asset_set_background_synchronous(true);   // OR2_HOST_BUDGETED_BANKS: keep the budget (timing check)
     h.trace_glyphs=std::getenv("OR2_HOST_GLYPHS")!=nullptr;
     h.original_menu_font=std::getenv("OR2_HOST_ORIGINAL_MENU_FONT")!=nullptr;
     h.experimental_menu_font=std::getenv("OR2_HOST_CUSTOM_MENU_FONT")!=nullptr;
     if(const char* v=std::getenv("OR2_HOST_VARIANT"))h.force_variant=std::uint32_t(std::strtoul(v,nullptr,0));
     if(std::getenv("OR2_HOST_LIVE"))frame_profile_live()=true;}  // live log reports (window profile, stutter log)
#endif
    if(!b.platform.ticks)b.platform=pf::make_system_runtime_platform();
    input_replay().load();input_replay().bind(host,b.platform);   // a replay's own game clock (race_replay.hpp)
    b.input=pf::NativeRuntimeInput{&host,input_sample};
    // Opaque nonzero system tokens keep the already-validated ownership paths
    // active without pretending that the renderer/audio/input objects exist yet.
    context.primary_system_token=0x1001u;
    context.secondary_system_token=0x1002u;
    context.platform_init_state.window_token=0x2001u;
    context.platform_init_state.resource_token_740ca0=std::uint32_t(pf::pc_config_ini().language_740ca0);   // [740CA0] LANGUAGE
    context.loop_setup_state.object_95b218=0x3001u;
    context.loop_setup_state.mode_78026c=0x10u;
    auto& services=b.services;
    services.startup={&host,startup_call};
    services.platform_init={&host,startup_call};
    services.use_native_platform_init=true;
    services.use_native_frame_loop=true;
    services.loop.setup={&host,setup_call};
    services.loop.frame={&host,frame_call,nullptr,nullptr,nullptr};
    services.loop.cleanup={&host,cleanup_call};
    services.loop.user=&host;
    services.loop.continue_running=input_continue;
    services.loop.platform=&b.platform;
    services.loop.input=&b.input;
    services.loop.event={&host,event_invoke,nullptr};
    services.loop.mode={&host,mode_invoke,start_ready,start_call};
    services.loop.use_native_event_control=true;
    services.loop.use_native_mode_control=true;
    // Diagnostic transition through the real mode-table entry SUMO_FE (32).
    // Its init callback is the sole static xref that resets the event36 owner.
    return pf::native_runtime_request_mode(context,32u);
}

// ---------------------------------------------------------------- game data
bool load_game_data(pf::NativeRuntimeContext& context,pf::RetailAssetStore& retail,const std::string& retail_root,GameData& d,
                    const std::function<void(const std::string&)>& status,std::uint32_t& code,const char*& phase,std::string& error){
    retail.optional_asset_root=home();
    {std::string message;pf::prepare_scud_f40_archive(retail,message);if(!message.empty())status(message+"\n");}
    const auto fail=[&](std::uint32_t c,const char* p){code=c;phase=p;return false;};
    d.metadata_path="OR2006C2C.EXE/event+mode tables";
    if(!pf::parse_event_metadata(pf::EmbeddedEventMetadata,pf::EmbeddedEventMetadataSize,context,&error))return fail(3u,"embedded-metadata");

    if(!pf::build_retail_start_loading(retail,d.start_loading,&error)||
       !pf::build_retail_font_pack(retail,d.fonts,&error)||
       !pf::load_retail_sprani(retail,"SUMO_FE",224u,d.sumo_fe_timeline,&error)||
       !pf::load_retail_sprani(retail,"ETC",319u,d.etc_timeline,&error)){
        status("Frontend data failed: "+error+"\n");
        return fail(4u,"frontend-data");
    }

    if(!pf::native_runtime_attach_retail_assets(context,retail)){
        error="retail loader core resources are incomplete";return fail(7u,"retail-loader");}
    d.loader_assets_path="retail:"+retail_root;

    {std::vector<std::uint8_t> csc,pack;
    if(!pf::retail_asset_read_relative(retail,"Scripts/bin/csc_data_cvt.bin",csc,pf::CourseCvtBlobBytes,&error)||
       !pf::build_course_asset_pack(csc,pack,&error)||
       !pf::parse_course_asset_pack(pack.data(),pack.size(),d.course_assets,&error)||
       d.course_assets.course_blob.size()!=pf::CourseCvtBlobBytes||
       !pf::native_runtime_attach_course_assets(context,d.course_assets))return fail(9u,"retail-course");}
    d.course_assets_path="OR2006C2C.EXE descriptors + "+pf::retail_asset_path(retail,"Scripts/bin/csc_data_cvt.bin");

    if(!pf::parse_stage17_asset_pack(pf::EmbeddedStage17Assets,pf::EmbeddedStage17AssetsSize,d.stage17_assets,&error)||
       !pf::native_runtime_attach_stage17_assets(context,d.stage17_assets))return fail(15u,"embedded-stage17");
    d.stage17_assets_path="OR2006C2C.EXE/stage17";

    d.race_assets_path=pf::retail_asset_path(retail,"Scripts/bin/Races.bin");
    d.race_assignment_path=pf::retail_asset_path(retail,"Scripts/bin/RaceAssignment.bin");
    if(!pf::load_race_asset_pack_file(d.race_assets_path.c_str(),d.race_assets,&error)||
       !pf::load_race_assignment_pack_file(d.race_assignment_path.c_str(),d.race_assignment,&error)||
       !pf::native_runtime_attach_race_assets(context,d.race_assets)||
       !pf::native_runtime_attach_race_assignment(context,d.race_assignment))return fail(16u,"retail-races");

    if(!pf::build_beac_world_source_from_retail(retail,d.course_assets,d.world_source,&error)||
       !pf::native_runtime_attach_world_source(context,d.world_source))return fail(17u,"retail-beac-world");
    d.world_source_path=retail_root+"/Stage/BEAC/*.sz";

    d.course_collision_path=pf::retail_asset_path(retail,"Stage/BEAC/coli_CS_BEAC_bin.sz");
    const auto* collision_bytes=pf::world_source_bytes(d.world_source,d.world_source.entries[0]);
    if(!collision_bytes||!pf::parse_pc_coli0200(collision_bytes,d.world_source.entries[0].size,d.course_collision,&error)||
       !d.course_world.admit_lane(0u,d.course_collision.pc_coli0200.data(),d.course_collision.pc_coli0200.size(),{},&error)||
       !d.course_world.set_transform(0u,pf::course_world_identity_transform(),&error))return fail(10u,"retail-course-collision");

    if(!pf::parse_driving_data_pack(pf::EmbeddedDrivingData,pf::EmbeddedDrivingDataSize,d.driving_data,&error)||
       !pf::native_runtime_attach_gameplay_assets(context,d.course_world,d.driving_data))return fail(12u,"embedded-driving");
    d.driving_data_path="OR2006C2C.EXE/driving tables";
    return true;
}

// ---------------------------------------------------------------- PC scene
void attach_pc_scene(GameHost& host,pf::NativeRuntimeContext& context,pf::RetailAssetStore& retail,pf::PcSceneServices& device){
    pf::pc_config_ini_load(retail.root);   // 418080: 40E4D0(".\outrun2006.ini") before the device
    // Port: no LANGUAGE in the ini, the system's language when the port gives one (else the PC's default).
    if(const auto language=enhancements::language_default();language&&!pf::pc_config_ini().language_set)
        pf::pc_config_set_language(std::int32_t(*language));
    // [740CA0] from the ini's LANGUAGE (bind_runtime ran before the ini was read): 4493D0
    // stores it into [7D2698] when the platform init runs.
    context.platform_init_state.resource_token_740ca0=std::uint32_t(pf::pc_config_ini().language_740ca0);
    // Port (platform/render_worker.hpp): the PC renderer's commands on another core when the port asks.
#if OR2_NATIVE_SCENE_SERVICES
    host.pc_scene=std::make_unique<pf::PcSceneRenderer>(device);
#else
    const auto& worker=pf::render_worker_request();
    static std::unique_ptr<pf::RenderWorkerDevice> worker_device;
    if(pf::RenderWorkerAvailable&&worker.on&&!worker_device){
        worker_device=std::make_unique<pf::RenderWorkerDevice>(device);pf::render_worker_start(worker.spawn);
    }
    host.pc_scene=std::make_unique<pf::PcSceneRenderer>(worker_device?static_cast<pf::PcSceneServices&>(*worker_device):device);
#endif
    auto& scene=*host.pc_scene;auto& shared=context.event_function36.car_select;
    scene.bind_sun_lists(&shared.sun_lists_7d26a8);
    scene.vehicle_visual_model=[&context](outrun::driving::Bytes car){return context.vehicle_creation.visual_model(car);};
    scene.bind_select_table(&shared.select_table_844a08);
    scene.bind_course_environment(&context.start_mode.scene_owner_environment,&context.start_mode.scene_owner_course_world,&context.start_mode.environment_flags_7d28b0,&context.start_mode.environment_phase_7d28c8,&context.start_mode.fog_enabled_7d3a10);
    scene.transition_record_44c610=[&context](std::array<std::uint8_t,4>& r){return pf::native_race_area_transition_44c610(context,r);};
    scene.clear_colour_89bd5c=&shared.clear_colour_89bd5c;
    scene.vehicle_camera=[&shared](outrun::driving::Bytes& v,outrun::driving::Bytes& c){
        v=outrun::driving::Bytes(shared.car_799d18.data(),shared.car_799d18.size());
        c=outrun::driving::Bytes(shared.camera_79fe10.data(),shared.camera_79fe10.size());return true;};
    // Event 7 may change before CAMERA control and before a high-rate
    // replay. Read the same live override as the cars, not last present.
    scene.interpolation_override_source=[&context]{return context.race.camera_override.override_82e7d8;};
    scene.pause_source=[&context]{return std::uint8_t(context.start_mode.game_flag_780248);};   // 485FE0 reads [780248] live
    scene.timer_49b2d0=[&context]{return std::uint16_t(context.game_mode.start_countdown);};
    scene.demo_round_49eed0=[&context]{   // [83DAF4]: the race end boot block 83DAE0 + 0x14
        std::uint32_t round=0;if(context.race_end)std::memcpy(&round,context.race_end->state.boot_83dae0.data()+0x14,4);return round;};
    // Car stencil shadows (422550 / 422740): on (host 2026-10-01: the darkening lands
    // under and left of the car, 2.7k pixels); OR2_SHADOW_OFF (host) turns them off.
    scene.shadow_draw_enabled=std::getenv("OR2_SHADOW_OFF")==nullptr&&pf::g_pc_car_shadows;
    if(std::getenv("OR2_KEEP_UNREAD_VOLUMES"))pf::g_pc_skip_unread_shadow_volumes=false;   // draw-hash comparison with the EXE order
    shared.shadow_service=[&scene](std::uint32_t pc,outrun::driving::Bytes car){return pc==0x46ba20u?scene.shadow_alloc(car):scene.shadow_free(car);};
    ensure_autoplay(host);
    if(autoplay().trace)scene.trace=[](const char* stage,std::uint32_t v){auto& c=crash_breadcrumbs();c.stage=stage;c.value=v;char t[48];std::snprintf(t,sizeof t,"%s:%x",stage,unsigned(v));trace_mark(t);};
    else if(std::getenv("OR2_HOST_DISPLAY_TRACE"))   // host check: the display callbacks between the OR2_HOST_DRAWHASH_DUMP lines
        scene.trace=[](const char* stage,std::uint32_t v){auto& c=crash_breadcrumbs();c.stage=stage;c.value=v;std::fprintf(stderr,"dd %s %x\n",stage,unsigned(v));};
    else scene.trace=[](const char* stage,std::uint32_t v){auto& c=crash_breadcrumbs();c.stage=stage;c.value=v;};   // crash.txt breadcrumb
    context.camera_reset_4857c0=[&scene]{scene.camera_reset_4857c0();};   // pause Retry/Quit (4D7B80 / 4D6630)
    scene.race_camera_inputs=[&context,&scene](outrun::driving::PcRaceCameraInputs& in){
        in.timer_8367bc=std::uint16_t(context.game_mode.start_countdown);
        // 7C24B8 = active license +D8 (the license block lives at 7C23E0): the camera
        // view chosen in the options, 2 (chase) from the 4471A0 constructor.
        in.byte_7c24b8=context.event_function36.frontend_profiles.active[0xd8];
        in.network_7f9460_60=context.start_mode.manager_state_7f94c0;   // 55A930(7F9460): the C2C request manager state (variant 5)
        in.crt_random_580f40=&context.event_function36.pc_crt_random_state;
        // 49EED0 = [83DAF4] (attract step).
        if(context.race_end)std::memcpy(&in.demo_round_83daf4,context.race_end->state.boot_83dae0.data()+0x14,4);
        // 4B6F40: the demo camera record [7F1958] + [842860] * 0x44 (45AE30). No code of the EXE
        // starts the ADV loader 45AE40: 45AE10 (boot), 45AEF0 and 45AF40 leave [7F1960] = 2 and
        // [7F196C] = 0xF and nothing else writes them, so 45AEC0 (from 44FBA0) never requests an
        // adv_*_bin.sz and [7F1958] stays 0: the record stays empty. The word is the race end
        // owner's copy of the block; a non-zero one would need that loader's memory.
        if(context.race_end){std::uint32_t record_7f1958{};std::memcpy(&record_7f1958,context.race_end->state.adv_7f1958.data(),4);
            if(record_7f1958)outrun::driving::service_hole("4B6F40","the ADV demo record [7F1958] memory");}
        auto& course=context.game_mode.course_runtime;
        in.area_matrix_7d2da0=outrun::driving::Bytes(course.matrix_7d2da0.data(),64);
        in.area_matrix_7d3190=outrun::driving::Bytes(course.matrix_7d3190.data(),64);
        in.steering_82e7ec=context.race.camera_override.steering_82e7ec;   // 487310: event 7 (4874A0 = the 486EF0 result)
        in.feature_mask_7d6778=context.event_function36.frontend_input.feature_mask;
        in.byte_780270=context.event_function36.title_game_state_780270;
        in.ground_43eb60=[&context,&scene](outrun::driving::CourseProbe& p){
            const auto tables=context.start_mode.scene_owner_course_world.tables();
            outrun::driving::CourseWorldQuery q{tables,scene.matrices(),context.event_function36.car_select.race_prediction};
            outrun::driving::get_y_position_prog(q,0x100u,p);};
        return true;};
    scene.robot_display=[&context,&scene](std::uint32_t callback,std::uint32_t work){ProfileScope prof(profile_key(ProfileDisplay,0,callback));   // race robots ROB01/ROB03
        return pf::native_race_robots_display(context,callback,work,scene.matrices());};
    scene.ghost_display=[&context,&scene](std::uint32_t callback,std::uint32_t work){ProfileScope prof(profile_key(ProfileDisplay,0,callback));   // Time Attack ghost cars
        return pf::native_ghost_car_display(context,scene,callback,work)||pf::native_race_objects_display(context,scene,callback,work);};   // + course objects (OSO)
    // 43FB40 (C2C requests): [work+0xD10] of the car events 9..31 (car works 7815A0, 0x10F0 each) and of
    // the player's car (event 8, the 49F3E0 vehicle).
    scene.car_work_d10=[&context,&scene](std::uint32_t work,std::uint32_t& kind){
        const auto& works=context.race.manager.car_works_7815a0;constexpr std::uint32_t Base=0x7815a0u,Size=0x10f0u;
        if(work>=Base&&work<Base+23u*Size&&(work-Base)%Size==0u&&std::size_t(work-Base)+0xd14u<=works.size()){
            std::memcpy(&kind,works.data()+(work-Base)+0xd10u,4);return true;}
        outrun::driving::Bytes vehicle(nullptr,0),camera(nullptr,0);
        if(!scene.vehicle_camera||!scene.vehicle_camera(vehicle,camera)||vehicle.size()<0xd14u)return false;
        kind=vehicle.u32(0xd10u);return true;};
    context.race.robots.renderer=&scene;
    scene.autoscene_work_799ca0=context.race.robots.autoscene_work.data();   // 4493E0 / 4B5FD0
    scene.body_view=[&shared](outrun::driving::Bytes& b){
        b=outrun::driving::Bytes(shared.body_82e7f0.data(),shared.body_82e7f0.size());return true;};
    // ---- race AREA/SKY display (44F120 / 4521C0): begin ----
    scene.race_area_display=[&context,&scene](std::uint32_t callback,std::uint32_t work,std::uint32_t event){ProfileScope prof(profile_key(ProfileDisplay,event,callback));
        return pf::native_race_area_display(context,scene,callback,work,event)||pf::native_race_end_scene_display(context,scene,callback);};
    // ---- race AREA/SKY display: end ----
    // ---- race manager display 44FE00 (event 359): begin ----
    scene.race_manager_display=[&context,&scene](std::uint32_t callback){ProfileScope prof(profile_key(ProfileDisplay,0,callback));
        return pf::native_race_manager_display(context,callback)||
            (callback==0x46c210u&&pf::native_race_requests_display(context,scene));};   // event 0x190: the C2C request manager (481810)
    // ---- race manager display: end ----
    // PC 2D sprite renderer: pool display 428170 and the 42D710 flush leaf;
    // the platform's frontend then keeps only its glyph, image and icon layers.
    scene.sprite2d_display=[&context,&scene](std::uint32_t cb){ProfileScope prof(profile_key(ProfileDisplay,0,cb));
        return pf::native_sprite2d_display(context,scene,cb)||pf::native_race_hud_display(context,scene,cb,0u,0u);};
    // Frame leaves: 42D710 (2D flush) and 414340 (the car reflection cube; autoplay
    // nocube=1 / OR2_NOCUBE leave it unported, as before its port).
    pf::native_car_reflection_init(scene);
    // 416AA0 (headlight pool): resource bank 3 texture 9, loaded on first use like the 2D banks.
    scene.headlight_texture=[&context,&scene]()->std::uint32_t{
        pf::native_sprite2d_ensure_bank(context,scene.flush_context().device,3u);
        const auto& b=pf::native_sprite2d(context).state.banks[3];
        return b.state==2u&&b.textures.size()>9u?b.textures[9]:0u;};
    scene.leaf_hook=[&context,&scene,&host](std::uint32_t pc,std::uint32_t a){
        const pf::gameplay_diag::UiScope diagnostic_menu(pc==0x42d710u&&(context.mode_state.current==18u||context.start_mode.game_flag_780248!=0));
        if(pc==0x42d710u&&host.presenter){
            host.presenter->scene_to_frame();   // 2D layer at full resolution
            scene.appearance_scene_complete();
        }
        if(pc==0x4bfa20u||pc==0x49a650u)return pf::native_race_end_layer_invoke(context,pc);   // 448FD0 layer callbacks
        if(pf::native_course_pass_leaf(context,scene,pc,a))return true;                // 40BD80 / 40BE70 course passes
        if(pc==0x4c50a0u){
            // 4C50A0 (frontend, layer 8): while the transition byte 84A9FD is set, the
            // 2D layers below [68A670] are flushed before the 3D car preview draws.
            const auto& t=context.event_function36.loader_stage12_state.transition_globals;
            if(t.active){
                // This early flush is a 2D layer too: the menu's 4:3 placement in
                // 16:9, while the scene goes on (enhancements/hud_widescreen.hpp).
                enhancements::UiLayerFlushScope layer;
                (void)pf::native_sprite2d_leaf(context,scene,0x42d710u,t.token);
            }
            return true;}
        if(pc==0x414340u){
            if(cube_disabled())return false;
            ProfileScope prof(profile_key(ProfileDisplay,0,pc));
            return pf::native_car_reflection_leaf(context,scene);}
        return pf::native_sprite2d_leaf(context,scene,pc,a);};
    scene.layer_callback=[&context](std::uint32_t layer){return pf::native_race_end_layer_callback(context,layer);};
    scene.mode_84a318=[&context]{return pf::native_race_end_84a318(context);};
    scene.course_effects=[&context](std::uint32_t& work,std::uint32_t& flags){
        work=pf::native_course_pass_work(context);flags=pf::native_course_pass_flags(context);};
    if(frame_profile_callback_details())scene.profile=[](std::uint32_t kind,std::uint32_t pc,std::uint64_t ns){
        frame_profile().add(profile_key(ProfileDisplay,kind?0xffffu:0xfffeu,pc),ns*OR2_PROFILE_FREQ()/1000000000u);};
    // scn-efc: SCN_EFC/PART_EFC read the environment light table; PART_EFC displays through the renderer.
    context.race_effects.lights_899b98=scene.environment().lights_899b98.data();
    context.race_effects.glow_8a8c18=reinterpret_cast<std::uint8_t*>(&scene.globals().w(0x8a8c18));  // 4160F0 glow record (renderer-owned)
    scene.external_display=[&context,&scene](std::uint32_t cb){return pf::native_race_effects_display(context,cb,scene);};
    // Race sound (event 383) audio layer: 95B248 = the audio device is open;
    // 42F0D0 -> the native sample banks (a race SE outside MENU.pak is
    // refused and counted, not a failure); 427630 stops the effect voices.
    context.race.sound.audio_ready=[&host]{return host.audio_open;};
    context.race.sound.effect=[&host,&context](std::uint32_t id){
        if(!pump_audio(host)){host.render_failed=true;return false;}
        context.pc_sound.effect_42f0d0(id);return context.pc_sound.mapped(id);};
    context.race.sound.stop_all=[&host]{host.menu_audio.stop_effects();};
    context.race_effects.bank=[&scene,&retail](std::uint32_t id)->pf::PcPmtResources*{
        if(!scene.bank_loaded(id)){                                    // the START loader requests 0x57 in mode 8
            const auto* record=pf::retail_asset_lookup(retail,id,8u);std::vector<std::uint8_t> pmt;std::string e;
            if(!record||!pf::retail_asset_lookup_inflated(retail,id,8u,pmt,true)||!scene.load_bank(id,std::move(pmt),e))return nullptr;}   // Port: inflated ahead
        return scene.bank_resources(id);};
    // Port (enhancements/arcade_models.hpp): MODELS changed in a race, a resident bank read again
    // through its 633558 path (the arcade conversion follows the tweak in the store's readers).
    scene.bank_reread=[&retail](std::uint32_t id,std::string& relative,std::vector<std::uint8_t>& pmt){
        if(id>=0x223u||!platform::exe_image_loaded())return false;
        const auto* p=platform::exe_image_bytes(0x633558u+id*4u,4);if(!p)return false;
        std::uint32_t va;std::memcpy(&va,p,4);if(!va)return false;
        std::string path;
        for(std::uint32_t k=0;k<260u;++k){const auto* c=platform::exe_image_bytes(va+k,1);if(!c||!*c)break;path+=char(*c);}
        while(!path.empty()&&(path.front()=='\\'||path.front()=='/'))path.erase(path.begin());
        for(auto& c:path)if(c=='\\')c='/';
        if(path.empty())return false;
        relative=path;
        // a store of its own: a MODELS switch in a race reads on a thread of its own (pc_scene_renderer.cpp)
        pf::RetailAssetStore own{};own.root=retail.root;
        return pf::retail_asset_read_relative_inflated(own,path,pmt);};
    scene.model_files=[&retail]{return pf::retail_asset_model_files(retail);};
    scene.model_file_read=[root=retail.root](pf::RetailModelFile& f){pf::retail_asset_read_model_file(root,f);};
    scene.model_files_install=[&retail,&context](std::vector<pf::RetailModelFile>& files){
        pf::retail_asset_replace_model_files(retail,files);
        // The race's course section lists (geometry lanes, cs_*_bin slots) take their files' new
        // bytes, before the AREA display of this frame.
        return pf::native_race_area_model_lists_refresh(context);};
    scene.bank_source=[&retail](std::uint32_t id,std::vector<std::uint8_t>& pmt){
        return pf::retail_asset_lookup_inflated(retail,id,id==0xbbu||id==0xbau?2u:11u,pmt);};   // Port: inflated ahead (retail_asset_store.hpp)
    // Port (R101): the boot's 2D banks (the splash first) read from here, before the first frame, on every port
    pf::native_sprite2d_boot_prefetch(context);
}

// ---------------------------------------------------------------- frontend
bool bind_frontend_timing(pf::FrontendSprites& sprites,const GameData& d){
    return sprites.bind(0x44u,d.sumo_fe_timeline)&&sprites.bind(0x2cu,d.etc_timeline);
}
// 465DF0: the text file of the language [740CA0] (64B91C: \text\english_us.bin, french,
// german, italian, spanish, english), the retail names' case. LANGUAGE = 0 in the
// installed outrun2006.ini (English US); index 5's english.bin is not shipped.
const char* text_file_465df0(std::uint32_t language){
    static constexpr const char* TextFiles[6]{"Text/English_US.bin","Text/French.bin","Text/German.bin",
                                              "Text/Italian.bin","Text/Spanish.bin","Text/English.bin"};
    return TextFiles[language<6u?language:0u];
}
// Port setting: [740CA0] for 4493D0 / 465DF0, applied before the next 449050 frame.
void set_game_language(GameHost& host,std::uint32_t language){host.pending_language=language<5u?language:0u;}
namespace {
void apply_pending_language(GameHost& s){
    // button_icons changed in the ENHANCEMENTS menu: the sprite banks reload with the new family.
    if(enhancements::button_icons_take_reload()&&s.runtime&&s.pc_scene)pf::native_sprite2d_reload_language(*s.runtime,s.pc_scene->device());
    // HD PACK changed and listed: the 2D banks reload from the new pack at their next use (texture_packs.hpp).
    if(enhancements::texture_packs_poll()&&s.runtime&&s.pc_scene)pf::native_sprite2d_reload_language(*s.runtime,s.pc_scene->device());
    enhancements::pack_download_poll();   // a downloaded pack: in HD PACK's list (pack_download.hpp)
    if(s.pending_language==~0u||!s.runtime)return;
    const std::uint32_t language=s.pending_language;s.pending_language=~0u;
    pf::pc_config_set_language(std::int32_t(language));
    s.runtime->platform_init_state.resource_token_740ca0=language;
    pf::native_race_end(*s.runtime).language_7d2698=language;     // 4493D0
    enhancements::language_switched(language);                    // the added rows' text (ui_text.hpp)
    if(s.frontend_text&&s.retail){
        std::string error;const auto path=pf::retail_asset_path(*s.retail,text_file_465df0(language));
        if(!s.frontend_text->load(path.c_str(),&error))std::fprintf(stderr,"language %u: %s\n",language,error.c_str());
    }
    if(s.pc_scene)pf::native_sprite2d_reload_language(*s.runtime,s.pc_scene->device());
    enhancements::settings_rows_relabel();   // the open SETTINGS window in the new language too
}
}
bool open_frontend(GameHost& host,pf::NativeRuntimeContext& context,pf::RetailAssetStore& retail,const pf::FrontendFontPack* fonts,
                   FrontendSession& fe,const char*& phase,std::string& error){
    const auto text_path=pf::retail_asset_path(retail,text_file_465df0(std::uint32_t(pf::pc_config_ini().language_740ca0)));
    if(!fonts||!fe.text.load(text_path.c_str(),&error)){
        if(error.empty())error="Missing frontend fonts";
        phase="frontend-text";return false;
    }
    auto& state=context.event_function36;
    state.frontend_fonts=fonts;state.frontend_text=&fe.text;host.frontend_text=&fe.text;
    // Options > Settings LANGUAGE (enhancements/language.hpp): saved to outrun2006.ini, applied at the next frame.
    enhancements::set_language_target(retail.root+"/outrun2006.ini",std::uint32_t(pf::pc_config_ini().language_740ca0),
        [&host](std::uint32_t language){set_game_language(host,language);});
    fe.title_widgets=std::make_unique<pf::FrontendTitleWidgets>(state.title_owner_object.data(),state.title_owner_object.size(),
        outrun::driving::Bytes(state.object.data(),state.object.size()),state.frontend_sprites,
        *fonts,fe.text,state.frontend_input,state.title_base_global_6591e4);
    state.title_widgets=fe.title_widgets.get();
    fe.license_owners=std::make_unique<pf::FrontendLicenseOwners>(context,*fonts,fe.text);
    state.license_owners=fe.license_owners.get();
    state.frontend_save_directory=host.save_directory.empty()?pf::save_folder(home()):host.save_directory;   // savegame/ (platform/game_folder.hpp)
    state.frontend_save_directory=input_replay().save_directory(state.frontend_save_directory);   // a replay's own copy (race_replay.hpp)
    (void)pf::make_directory(state.frontend_save_directory);
    fe.license_owners->persistence(state.frontend_save_directory);
    if(!host.menu_audio.load_file(pf::retail_asset_path(retail,"Sound/MENU.pak"),error)||
       !host.menu_audio.load_frontend_file(pf::retail_asset_path(retail,"Sound/FE.PAK"),error)||
       !host.audio_output||!host.audio_output->open(error)){
        state.title_widgets=nullptr;state.license_owners=nullptr;
        phase="menu-audio";return false;
    }
    // Bootstrap may read large retail assets before the first serviced frame.
    // Start the PCM timeline on that frame, not before those startup reads.
    host.audio_open=true;host.audio_clock_started=false;host.audio_dropped=0;audio_thread().start(host);
    // PC sound driver (95B248 set by 42EBF0, slots emptied by 424600).
    // 427700 / 42F620: one shared asynchronous open result, then a read through
    // the accepted descriptor. No static filename map or captured host lifetime.
    auto bank_files=std::make_shared<pf::RetailFileOpener>(retail);
    context.pc_sound.read_file={};context.pc_sound.poll_file={};
    context.pc_sound.open_file=[bank_files](const std::string& name,pf::OpenedReadFile& file,std::string& e){
        return bank_files->poll_open("Sound/"+name,file,e);};
    context.pc_sound.ready=true;context.pc_sound.boot_424600();host.menu_audio.bind_driver(&context.pc_sound);
    fe.title_widgets->effect(&host,menu_effect);fe.title_widgets->volume(&host,menu_volume);fe.license_owners->platform(&host,menu_platform);
    state.frontend_effect_user=&host;state.frontend_effect=menu_effect;
    host.retail=&retail;state.music_user=&host;state.music_play=menu_music_play;state.music_stop=menu_music_stop;
    // OutRun2SP button: 4165C0 rankings.dat / 4F3CC0 ranking tables (race_end_runtime).
    state.frontend_choice_service_user=&context;
    state.frontend_choice_service=[](void* u,unsigned pc){
        return pf::native_sp_rankings_service(*static_cast<pf::NativeRuntimeContext*>(u),pc);};
    host.movie_path=pf::retail_asset_path(retail,"mv/TitleScreen.bik");
    return true;
}

void close_frontend(GameHost& host,pf::NativeRuntimeContext& context,FrontendSession& fe){
    // The model reload can still request arcade textures. Join it while the
    // asset services are live, including when the platform exits with _Exit.
    if(host.pc_scene)host.pc_scene->stop_model_switch();
    pf::native_sprite2d_shutdown_prefetch();
    auto& state=context.event_function36;
    if(fe.title_widgets)fe.title_widgets->reset();state.title_widgets=nullptr;
    if(fe.license_owners)fe.license_owners->reset();state.license_owners=nullptr;
    state.frontend_effect=nullptr;state.frontend_effect_user=nullptr;
    state.music_play=nullptr;state.music_stop=nullptr;state.music_user=nullptr;host.menu_audio.stop_music();
    state.frontend_choice_service=nullptr;state.frontend_choice_service_user=nullptr;
    host.menu_audio.bind_driver(nullptr);context.pc_sound.ready=false;
    audio_thread().stop();audio_main_release();host.menu_audio.close_music_loader();
    context.pc_sound.close_bank_files();
    input_replay().close();
    if(host.audio_output)host.audio_output->close();
    host.audio_open=false;host.title_movie.close();
    enhancements::online_extras_shutdown();   // online_extras' worker stopped (port forwards removed) before the platform goes
}

std::string pc_scene_summary(const GameHost& host){
    std::string summary;
    if(!host.pc_scene)return summary;
    const auto& p=*host.pc_scene;
    summary="init_gaps="+std::to_string(p.renderer_init_gaps)+" frames="+std::to_string(p.frames)+" env_init="+std::to_string(p.environment_inits)+
        " env_control="+std::to_string(p.environment_controls)+" env_unanswered="+std::to_string(p.environment_unanswered)+
        " alpha_flushes="+std::to_string(p.alpha_flushes)+" headlight_draws="+std::to_string(p.headlight_draws())+" texture_swaps="+std::to_string(p.texture_swaps)+"/deferred "+std::to_string(p.texture_swaps_deferred)+"/pending "+std::to_string(p.pending_swaps_406630.size())+"/failed "+std::to_string(p.texture_swap_failures)+" unported_displays=";
    for(const auto& [cb,n]:p.unported_displays){char b[32];std::snprintf(b,sizeof b,"%x:%u,",cb,n);summary+=b;}
    summary+=" displays_2d(calls/nodes)=";
    for(const auto& [cb,n]:p.display_2d){char b[48];std::snprintf(b,sizeof b,"%x:%llu/%llu,",cb,(unsigned long long)n[0],(unsigned long long)n[1]);summary+=b;}
    summary+=" unported_leaves=";
    for(const auto& [pc,n]:p.unported_leaves){char b[32];std::snprintf(b,sizeof b,"%x:%u,",pc,n);summary+=b;}
    if(!p.environment_error_first.empty())summary+=" env_error_first=\""+p.environment_error_first+"\" env_error_last=\""+p.environment_error_last+"\"";
    if(!p.last_error.empty())summary+=" last="+p.last_error;
    if(host.runtime)summary+="\n"+host.runtime->race_diagnostics.report();
    return summary;
}

// ---------------------------------------------------------------- result log
std::FILE* open_result_log(const char*& used_path,int& last_error){
    static std::string path;
    path=home()+"/"+product().log_file;
    used_path=nullptr;last_error=0;errno=0;
    // The report also goes to stdout (result_printf), which is the single log when LOG FILE is on
    // (system/log_file.hpp): a file of its own only for test runs (OR2_RESULT_LOG).
    if(!std::getenv("OR2_RESULT_LOG"))return nullptr;
    if(std::FILE* log=std::fopen(path.c_str(),"wb")){used_path=path.c_str();return log;}
    last_error=errno;
    return nullptr;
}

void result_printf(std::FILE* log,const char* format,...){
    std::va_list console_args,file_args;
    va_start(console_args,format);
    va_copy(file_args,console_args);
    std::vprintf(format,console_args);
    if(log)std::vfprintf(log,format,file_args);
    va_end(file_args);
    va_end(console_args);
}

void write_failure_log(std::uint32_t code,const char* phase,const char* detail){
    const char* used_path=nullptr;int last_error=0;
    std::FILE* log=open_result_log(used_path,last_error);
    if(!log){   // the single log (stderr) when LOG FILE is on, else nowhere
        std::fprintf(stderr,"[error] start failed: phase=%s code=%u%s%s\n",phase?phase:"unknown",code,detail&&*detail?" detail=":"",detail&&*detail?detail:"");
        return;}
    std::fprintf(log,"%s - authored frontend/title ownership\n\n",product().title.c_str());
    std::fprintf(log,"verdict=FAIL\nphase=%s\ncode=%u\n",phase?phase:"unknown",code);
    std::fprintf(log,"log_path=%s\n",used_path);
    if(detail&&detail[0]!='\0')std::fprintf(log,"detail=%s\n",detail);
    std::fflush(log);
    std::fclose(log);
}
}
