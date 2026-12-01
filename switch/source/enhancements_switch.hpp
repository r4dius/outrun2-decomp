#pragma once
// Enhancement rows of Options > Settings on the Switch (src/enhancements/):
// 16:9, the 3D render resolution and switch_renderer antialiasing, applied live.
// Output is 720p handheld / 1080p docked;
// handheld_scale and docked_scale select 50..100% scene resolution independently.
#include <optional>
#include "enhancements/video.hpp"
#include <functional>
#include <string>

namespace outrun::switch_runtime {
inline constexpr unsigned DefaultHandheldGpuMhz=384u;
inline unsigned configured_handheld_gpu(unsigned value){return value==307u||value==384u||value==460u?value:DefaultHandheldGpuMhz;}
class SwitchVideoBackend final : public enhancements::VideoBackend {
public:
    const char* menu_profile()const override{return hooks_.docked&&hooks_.docked()?"switch-docked":"switch-handheld";}
    struct Hooks {
        std::string options_path;           // options.ini, rewritten on every change
        unsigned* handheld_scale{};         // options.ini percents, read each frame by the caller
        unsigned* docked_scale{};
        unsigned* scale_override{};         // the LS hotkey's override, cleared by a menu choice
        std::function<bool()> docked;       // current operation mode
        std::function<bool()> fxaa_ready;   // the FXAA pass could be built
        unsigned* gpu_handheld{};           // Read-only configured handheld profile; not a menu setting.
    };
    explicit SwitchVideoBackend(Hooks hooks):hooks_(std::move(hooks)){}
    bool widescreen_available()const override{return true;}
    unsigned frame_height()const;
    std::vector<std::uint32_t> heights()const override;
    std::vector<enhancements::Antialiasing> antialiasing_modes()const override;
    std::vector<std::uint32_t> handheld_gpu_clocks()const override;
    enhancements::VideoSettings current()const override;
    void apply(const enhancements::VideoSettings&)override;
    std::optional<enhancements::VideoSettings> default_settings()const override;   // SETTINGS > RESET
private:
    Hooks hooks_;
};
}
