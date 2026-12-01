#pragma once
// The VideoBackend of the GPU renderers that draw the PC scene into a back
// buffer of any size (macOS Metal, PS5 OpenGL, Xbox Direct3D 11): 16:9,
// resolutions by height (480 .. 2160, the width follows the aspect), FXAA and
// MSAA 2x / 4x, applied live through `push` and saved to options.ini.
#include "enhancements/config.hpp"
#include "enhancements/video.hpp"
#include <functional>
#include <string>

namespace outrun::enhancements {
// FRAME RATE on a PC screen: 60, the usual rates up to the screen's refresh (120, 144, 165, 180,
// 200, 240, 280, 300, 360, 480, 500, 540, 600, 720, 1000, ...) and the refresh itself (rounded:
// 143.98 -> 144); 60 / 120 when the refresh is unknown. No upper cap.
std::vector<std::uint32_t> frame_rates_for_refresh(double refresh_hz);
class GpuVideoBackend final : public VideoBackend {
public:
    // The renderer call: back buffer size (render_size: letterboxed shapes are
    // shorter than the output), widescreen, MSAA samples (1, 2 or 4), FXAA.
    using Push=std::function<void(std::uint32_t width,std::uint32_t height,bool widescreen,unsigned msaa,bool fxaa)>;
    // options.ini path, rewritten on every change; the settings loaded from it.
    GpuVideoBackend(std::string options_path,const VideoSettings& start);
    // Frame rates the platform's display can show (60 only by default) and
    // the platform call that paces its presentation to one of them. With a
    // call the FRAME RATE row applies at once; without, at the next launch.
    using RatePush=std::function<void(std::uint32_t frames_per_second)>;
    void set_frame_rates(std::vector<std::uint32_t> rates,RatePush pace={});
    // PC ports: the rates from the screen's refresh (frame_rates_for_refresh), plus SCREEN
    // (FrameRateScreen), which follows `refresh` (the window's monitor, in Hz; 0 when unknown:
    // 60 / 120 as before), and UNLIMITED (FrameRateUnlimited) last when the port presents
    // without vertical sync. One line per port in place of set_frame_rates.
    using RefreshQuery=std::function<double()>;
    void set_frame_rates_for_screen(RefreshQuery refresh,RatePush pace,bool unlimited=false);
    // The rate a setting shows at: SCREEN's current refresh, UNLIMITED's pace, else its own.
    std::uint32_t effective_rate(const VideoSettings&)const;
    // The renderer once initialized (an empty function detaches it): the
    // settings are applied to it from then on.
    void attach(Push);
    using FsrPush=std::function<void(const FsrSettings&)>;
    // Advertise only working adapters. Switching AA selects exactly one
    // reconstruction/AA path; FSR never runs together with MSAA or FXAA.
    void set_fsr_versions(std::vector<FsrVersion>,FsrPush);
    void set_frame_generation_available(bool);
    // DLSS Frame Generation (FRAME GENERATION with UPSCALING DLSS): the largest factor, 0 for none.
    void set_dlss_generation(unsigned max_factor);
    unsigned dlss_generation_max()const override{return dlss_generation_max_;}
    void set_fsr4_native(bool on){fsr4_native_=on;}
    bool fsr4_native()const override{return fsr4_native_;}
    void set_msaa_available(bool x2,bool x4);
    void set_transparency_sample_available(bool available){transparency_sample_=available;}
    std::vector<TransparencyAa> transparency_aa_modes()const override;
    // The port's built-in settings, before options.ini (SETTINGS > RESET).
    void set_default_settings(const VideoSettings& s){defaults_=s;}
    std::optional<VideoSettings> default_settings()const override{return defaults_;}
    // GRAPHICS API (PC ports): options.ini keys and display names of the APIs this
    // machine can use, and the one this launch runs; saved as api=<key>.
    // With `switch_api` the row applies live: called with the chosen index, true when that
    // API now runs (the port may switch later, between frames, and call set_graphics_apis again).
    using ApiPush=std::function<bool(std::uint8_t index)>;
    void set_graphics_apis(std::vector<std::pair<std::string,std::string>> key_names,std::uint8_t launch,ApiPush switch_api={});
    std::vector<std::string> graphics_apis()const override;
    std::uint8_t launch_api()const override{return launch_api_;}
    bool graphics_api_live()const override{return static_cast<bool>(switch_api_);}
    // DISPLAY MODE (PC ports): the call that puts the window in borderless full screen or
    // back (called at once with the loaded setting); saved as display=fullscreen / window.
    using DisplayPush=std::function<void(bool fullscreen)>;
    void set_display_mode(DisplayPush);
    bool display_mode_available()const override{return static_cast<bool>(display_push_);}
    void display_mode_changed(bool fullscreen)override;
    bool frame_generation_available()const override{return frame_generation_;}
    bool widescreen_available()const override{return OR2_ENHANCEMENTS!=0;}   // the original game: 4:3 only
    // The wide shapes offered (all by default).
    void set_wide_aspects(std::vector<WideAspect>);
    std::vector<WideAspect> wide_aspects()const override{return wide_aspects_;}
    // The output's widest shape without bars (16:9 by default; a PC port passes its
    // monitor's): wider aspects keep the output size and render letterboxed.
    void set_output_aspect(float);
    float output_aspect()const override{return output_aspect_;}
    // ASPECT RATIO Screen: the screen's own shape (set_output_aspect's value, 16:10 kept).
    float screen_aspect()const override{return screen_aspect_;}
    std::vector<std::uint32_t> heights()const override{return {480,720,900,1080,1440,1800,2160};}
    std::vector<Antialiasing> antialiasing_modes()const override;
    std::vector<FsrVersion> fsr_versions()const override{return fsr_versions_;}
    std::vector<std::uint32_t> frame_rates()const override{return rates_;}
    VideoSettings current()const override{return settings_;}
    void apply(const VideoSettings&)override;
    bool needs_restart(const VideoSettings& s)const override{return (!pace_&&effective_rate(s)!=start_rate_)||(!apis_.empty()&&!switch_api_&&s.api!=launch_api_);}
    VideoSettings supported(VideoSettings)const;   // a loaded setting made valid
    // options.ini keys: widescreen=0/1, aspect=4:3/16:9/21:9/32:9, resolution=WxH, antialiasing=off/msaa2/msaa4/fxaa/fsr3.1/metalfx, framerate=60/120, fsr_quality and sharpening.
    static bool parse_option(const std::string& key,const std::string& value,VideoSettings&);
private:
    void push()const;
    std::string path_;
    VideoSettings settings_;
    std::optional<VideoSettings> defaults_;
    std::vector<std::uint32_t> rates_{60};
    RefreshQuery screen_;
    std::vector<WideAspect> wide_aspects_{WideAspect::R16x9,WideAspect::R21x9,WideAspect::R32x9};
    float output_aspect_{16.f/9.f},screen_aspect_{};
    std::uint32_t start_rate_{60},saved_rate_{60};   // the rate of this launch; the one loaded from options.ini
    Push push_;
    RatePush pace_;
    std::vector<FsrVersion> fsr_versions_;
    FsrPush fsr_push_;
    bool frame_generation_{},saved_generation_{};
    unsigned dlss_generation_max_{};bool fsr4_native_{};
    bool transparency_sample_{true},msaa2_{true},msaa4_{true};
    std::vector<std::pair<std::string,std::string>> apis_;std::uint8_t launch_api_{};ApiPush switch_api_;
    DisplayPush display_push_;bool shown_fullscreen_{};
    Antialiasing loaded_aa_{Antialiasing::Off};
    WideAspect loaded_wide_{WideAspect::R16x9};   // options.ini's shape, kept until the platform lists it
};
}
