#pragma once
// Port enhancements (not in the PC game): display options a platform can offer
// beyond the original 640x480 4:3 screen. The game code never reads these; the
// platform layer applies them and extra rows of Options > Settings
// (settings_rows.hpp) edit them. Each platform registers one VideoBackend
// listing only what its renderer really supports.
#include "enhancements/config.hpp"
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "enhancements/fsr_types.hpp"

namespace outrun::enhancements {
enum class TransparencyAa : std::uint8_t;
enum class Antialiasing : std::uint8_t { Off, Msaa2x, Msaa4x, Fxaa, Fsr31, Fsr4Int8, Dlss, MetalFx };

// Selected scene output resolution, in pixels. FSR quality derives a smaller
// internal scene size; Native AA and the 2D layer use the selected size.
struct Resolution {
    std::uint32_t width{},height{};
    bool operator==(const Resolution& o)const{return width==o.width&&height==o.height;}
    bool operator!=(const Resolution& o)const{return !(*this==o);}
};

// The wide screen shapes (Hor+) a platform can offer besides the PC's 4:3:
// 16:9, 21:9 (64:27, as 2560x1080) and 32:9.
// R16x10 is narrower than 16:9 (PC 16:10 screens); appended so the older values keep their numbers.
enum class WideAspect : std::uint8_t { R16x9, R21x9, R32x9, R16x10 };

// The resolution of a height in an aspect: 4:3 or 16:9 width (even).
Resolution resolution_at(std::uint32_t height,bool widescreen);

struct VideoSettings {
    bool widescreen{};          // 16:9 (Hor+) instead of the PC's 4:3
    Resolution resolution{};    // resolution_at(one of VideoBackend::heights(), widescreen)
    Antialiasing antialiasing{Antialiasing::Off};
    std::uint32_t frame_rate{60};   // frames shown per second (frame_rate.hpp); the game ticks at 60 Hz
    FsrSettings fsr{FsrVersion::Off,FsrQuality::NativeAA,true,0.2f}; // AA chooses the version; Native AA preserves output size.
    WideAspect wide{WideAspect::R16x9};   // the shape when `widescreen` (last: the ports' aggregate initialisers)
    // options.ini had an aspect= key: it decides widescreen, whatever the order
    // of a widescreen= key (an older file has widescreen= only).
    bool aspect_set{};
    std::uint8_t api{};   // GRAPHICS API: index in VideoBackend::graphics_apis(), used from the next launch
    std::uint32_t gpu_handheld_mhz{};   // HANDHELD GPU: one of VideoBackend::handheld_gpu_clocks(), 0 = the system clock
    bool fullscreen{true};   // DISPLAY MODE (PC ports): borderless full screen, else a window
    // ASPECT RATIO Screen (PC ports): widescreen / wide follow the screen's shape (screen_shape),
    // saved as aspect=screen; set_aspect clears it.
    bool aspect_screen{};
};
// The shape for a screen of `screen_aspect` (width / height) among the wide shapes offered:
// 4:3 below 1.45, else the wide shape nearest to the screen (Hor+, no bars when it is listed).
void screen_shape(VideoSettings&,float screen_aspect,const std::vector<WideAspect>& wide);
// Width / height of the selected screen: 4/3, 16/9, 64/27 or 32/9.
float aspect_ratio(const VideoSettings&);
float wide_ratio(WideAspect);
// The resolution of a height in the selected aspect (even width), as the output
// shows it: an aspect wider than `output_aspect` (0: no limit) keeps the output's
// shape, 1920x1080 on a 16:9 screen, and the picture is letterboxed inside it.
Resolution resolution_at(std::uint32_t height,const VideoSettings&,float output_aspect=0.f);
// The back buffer the scene renders into for that output resolution: the output
// size, or for a wider aspect its full width and width / aspect lines (1920x810
// for 21:9, 1920x540 for 32:9 on 1920x1080).
Resolution render_size(const Resolution& output,const VideoSettings&);
// Where the platform puts the back buffer in its composed frame (frame_width x
// frame_height, 1280x720 on the ports): 4:3 centred, 16:9 full; wider than 16:9
// the frame takes the picture's width when the output is that wide (a real
// ultrawide screen), else the picture keeps the frame's width, centred between
// black bars top and bottom.
struct FrameLayout {std::uint32_t frame_width{};std::int32_t x{},y{},width{},height{};};
FrameLayout frame_layout(std::uint32_t back_width,std::uint32_t back_height,bool widescreen,float output_aspect,
                         std::uint32_t frame_width,std::uint32_t frame_height);
// "4:3", "16:10", "16:9", "21:9", "32:9" ("screen" with aspect_screen); options.ini key aspect= takes the same values.
const char* aspect_label(const VideoSettings&);
const char* wide_label(WideAspect);
// The ASPECT RATIO row's names, in the game's value style ("Km/h", "Very Easy"):
// "4:3 Original", "16:9 Wide", "21:9 Ultra Wide", "32:9 Ultra Wide+".
const char* aspect_name(bool widescreen,WideAspect);
bool parse_aspect(const std::string&,VideoSettings&);

// FRAME RATE's SCREEN value (frame_rate 0, "screen" in options.ini): the monitor's own refresh.
constexpr std::uint32_t FrameRateScreen=0;
// FRAME RATE's UNLIMITED value (PC ports, "unlimited" in options.ini): no vertical sync and
// no frame limit; presented as fast as the machine draws (paced at FrameRateUnlimitedPace).
constexpr std::uint32_t FrameRateUnlimited=0xffffffffu;
constexpr std::uint32_t FrameRateUnlimitedPace=2000u;
class VideoBackend {
public:
    virtual ~VideoBackend()=default;
    virtual const char* menu_profile()const{return nullptr;}
    // false: the platform shows the PC's 4:3 screen only (no aspect row).
    virtual bool widescreen_available()const=0;
    // The wide shapes offered with widescreen: all of them; an output narrower
    // than the shape shows it letterboxed (output_aspect).
    virtual std::vector<WideAspect> wide_aspects()const{return {WideAspect::R16x9,WideAspect::R21x9,WideAspect::R32x9};}
    // The widest shape the output shows without bars: 16:9 for TVs and fixed
    // swap chains; a PC reports its monitor's.
    virtual float output_aspect()const{return 16.f/9.f;}
    // The screen's own shape for ASPECT RATIO Screen (PC ports); 0: no Screen value.
    virtual float screen_aspect()const{return 0.f;}
    // 3D resolution heights, smallest first (the width follows the aspect); fewer than two: no row.
    virtual std::vector<std::uint32_t> heights()const=0;
    // Supported modes in menu order (Off, FXAA, MSAA 2x, MSAA 4x); fewer than two: no row.
    virtual std::vector<Antialiasing> antialiasing_modes()const=0;
    // Alpha-tested texture edges under MSAA. An adapter may omit unsupported modes.
    virtual std::vector<TransparencyAa> transparency_aa_modes()const;
    // Frames per second offered, smallest first (60, 120); fewer than two: no row.
    virtual std::vector<std::uint32_t> frame_rates()const{return {};}
    virtual std::vector<FsrVersion> fsr_versions()const{return {};}
    virtual bool frame_generation_available()const{return false;}
    // DLSS Frame Generation: the largest factor the device generates (0: none, 2, 3 or 4).
    virtual unsigned dlss_generation_max()const{return 0;}
    // The FSR 4 offered is AMD's own (FP8, Radeon RX 9000 through AMD's DLLs), not the INT8
    // model the port runs: UPSCALING names it "FSR 4".
    virtual bool fsr4_native()const{return false;}
    // The graphics APIs a PC port can start with (display names, the launch one
    // first in settings order); fewer than two: no row. A change applies at the next launch.
    virtual std::vector<std::string> graphics_apis()const{return {};}
    virtual std::uint8_t launch_api()const{return 0;}
    // True when the port changes the graphics API while the game runs (Windows): no "(Restart)".
    virtual bool graphics_api_live()const{return false;}
    // DISPLAY MODE (PC ports): Window / Full Screen, applied at once; the port's own keys
    // (Alt+Enter, F11) report their switch with display_mode_changed.
    virtual bool display_mode_available()const{return false;}
    virtual void display_mode_changed(bool fullscreen){(void)fullscreen;}
    // GPU clocks in MHz offered in handheld mode (0 = the system's, first); fewer than two: no
    // HANDHELD GPU row. The Switch only.
    virtual std::vector<std::uint32_t> handheld_gpu_clocks()const{return {};}
    virtual VideoSettings current()const=0;
    // Applies (live when the platform can, else at the next launch) and saves.
    virtual void apply(const VideoSettings&)=0;
    // Shown under the options when a change only takes effect after a restart.
    virtual bool needs_restart(const VideoSettings&)const{return false;}
    // The platform's own settings (no options.ini), for SETTINGS > RESET; none: the video rows stay.
    virtual std::optional<VideoSettings> default_settings()const{return std::nullopt;}
};

void set_video_backend(VideoBackend*,const char* menu_profile=nullptr);
const char* video_menu_profile();
VideoBackend* video_backend();
// The width of a wide screen `height` tall in the current backend's shape
// (16:9 without one): the PC screen the game host gives the Hor+ camera.
// height * 16 / 9 in that order, the value 16:9 always had.
float wide_screen_width(float height);
// The current backend's output_aspect (16/9 without one).
float output_aspect();

std::string resolution_label(const Resolution&);   // "1920x1080"
const char* antialiasing_label(Antialiasing);
// options.ini values: off / msaa2 / msaa4 / fxaa (the older 0 / 2 / 4 too).
const char* antialiasing_key(Antialiasing);
bool parse_antialiasing(const std::string&,Antialiasing&);
bool parse_resolution(const std::string&,Resolution&);   // "1920x1080"
std::string resolution_key(const Resolution&);
// The mode of `modes` shown for `want`: itself when listed, else the strongest listed MSAA not
// above it (MSAA 4x -> 2x where 4x is not offered), else the first mode (Off).
Antialiasing supported_antialiasing(const std::vector<Antialiasing>& modes,Antialiasing want);
// The HANDHELD GPU value: "Normal" for 0, "384 MHz".
std::string gpu_clock_label(std::uint32_t mhz);
// The height of `list` nearest to `want` (`want` if the list is empty).
std::uint32_t nearest_height(const std::vector<std::uint32_t>& list,std::uint32_t want);

// Rewrites `key=value` lines of an options.ini in place (comments and other
// keys kept, missing keys appended). False when the file cannot be written.
bool write_options(const std::string& path,const std::vector<std::pair<std::string,std::string>>& values);
// The display the PC's launcher wrote to outrun2006.ini, as 418080 / 40E4D0 use it: the start
// settings of an OR2_ENHANCEMENTS=OFF build, which reads no options.ini.
//   DX/RES/HEIGHT    the picture's height (480 without the key); 4:3 (the width follows)
//   DX/ANTIALIASING  0 no multisampling; else 40EB21 asks D3D9 for NONMASKABLE multisampling
//                    at that quality level: 1 here is MSAA 2x, 2 and more MSAA 4x
//   DX/WINDOWED      byte 0: windowed (0: full screen)
struct LauncherDisplay { VideoSettings video;bool windowed{};bool read{}; };
LauncherDisplay launcher_display(const std::string& retail_folder);
}
