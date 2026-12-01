#pragma once
// Port enhancements in Options > Settings (not in the PC game): rows after the
// original four of 4D7440 / 4D86F0 / 4D60C0 for the platform's VideoBackend
// (video.hpp): ASPECT RATIO, RESOLUTION, ANTI-ALIASING, TEXTURE FILTER (anisotropic_filtering,
// tweaks.hpp), FRAME RATE and HANDHELD GPU (the
// Switch), each only when the platform offers a choice, then LANGUAGE (language.hpp) once the game host set its target,
// then LOG FILE (system/log_file.hpp: outrun2006.log from the next launch),
// then ENHANCEMENTS, which turns the window into the ENHANCEMENTS menu when confirmed
// (enhancements_menu.hpp: VIBRATION, CUSTOM VIEW and the tweaks are there), then RESET (two
// confirms: the original four rows, TEXTURE FILTER and the video rows back to
// their defaults). Controls and Audio get a RESET too. RESET is the window's left button (L1 /
// F1, 48F5F0 action 6; reset_footer), pressed twice, not a row.
// They use the screen's own list, value font, colour
// and arrows; the labels are list text rows styled like the sprite labels.
// Every value is applied (and saved) as soon as it changes. Without a backend
// the screen is the original one.
#include "enhancements/config.hpp"
#include <cstddef>
#include <functional>
#include "enhancements/video.hpp"
#include "enhancements/enhancements_menu.hpp"

namespace outrun::platform { class FrontendTitleWidgets; }
namespace outrun::enhancements {
enum class SettingsOption { Aspect, Resolution, Upscaler, FsrProcessing, FsrSharpening, Antialiasing, Anisotropy, FrameRate, FrameGeneration, GraphicsApi, Language, HandheldGpu, Vibration, CustomView, Enhancements, Reset, DisplayMode, LogFile };
// Shared menu model: inactive dependencies/read-only values have one choice
// and never apply a hidden change when the player presses left/right.
std::vector<SettingsOption> settings_options(const VideoBackend&);
std::vector<std::string> settings_choices(const VideoBackend&,const VideoSettings&,SettingsOption,int& index);
bool settings_change(const VideoBackend&,VideoSettings&,SettingsOption,bool next);
// LANGUAGE applied: the SETTINGS window is built again in the new language (labels, title, BACK).
#if OR2_ENHANCEMENTS
void settings_rows_relabel();
#else
inline void settings_rows_relabel(){}
#endif
struct SettingsAccess {
    // End of 4D7440: the added list rows and their value labels.
    static bool init(platform::FrontendTitleWidgets&);
    // End of 4D60C0: the added rows' values and arrows, from display row `row` on.
    static bool display(platform::FrontendTitleWidgets&,int row);
    // Start of 4D7440's window: the height added below the original 200 units, a row per
    // row beyond the eight it holds (the original four, or two in the race pause, + ours).
    static float window_extra(bool race);
    // Start of 4D60C0: the CUSTOM VIEW editor's or the ENHANCEMENTS menu's window. Its list,
    // window and value labels are built (and the SETTINGS ones put back after it) here; true
    // when it drew its rows (the screen's own rows are then not drawn). `ok`: false on a failed
    // widget call.
    static bool editor(platform::FrontendTitleWidgets&,bool& ok);
private:
    static bool editor_build(platform::FrontendTitleWidgets&);
    static bool editor_values(platform::FrontendTitleWidgets&);
    static bool editor_restore(platform::FrontendTitleWidgets&);
    // The rows a change showed or hid (dependent rows, settings_visible): the list again, the changed row selected.
    static bool rebuild(platform::FrontendTitleWidgets&);
    static bool menu_build(platform::FrontendTitleWidgets&);
    static bool menu_values(platform::FrontendTitleWidgets&);
public:
    // SETTINGS, Controls, Audio and the ENHANCEMENTS pages: the window's left button text, RESET
    // or "CONFIRM?" while `target` is armed (each display; it also lets L1 reach the pause menus).
    static bool reset_footer(platform::FrontendTitleWidgets&,ResetTarget);
    // Options > Audio: a text row styled like the sprite labels (the VEHICLE VOLUME row).
    static bool label_row(platform::FrontendTitleWidgets&,const char* text);
    // The game's CONTROLS / AUDIO windows (enhancements_menu.hpp pages Controls / Audio): the page's
    // rows after the window's own `first` rows (fixed until the window opens again), the height they
    // add to the window, and each display their values and arrows.
    static bool extra_init(platform::FrontendTitleWidgets&,EnhancementsPage,int first);
    static bool extra_display(platform::FrontendTitleWidgets&,int first);
    static float extra_height(EnhancementsPage);
};
// Left / Right on the `row`th added row of a CONTROLS / AUDIO window; `sound` when it moved.
bool extra_step(std::size_t row,bool next,const std::function<bool()>& sound);
// The window's RESET confirmed: the page's options.ini keys back to their defaults.
void extra_reset(EnhancementsPage);
// Every Options window (SETTINGS, AUDIO, ENHANCEMENTS, the CUSTOM VIEW editor) is this much wider
// on each side: the label column fits OUTRUN2SP DIFFICULTY (user 2026-10-19); labels move left and
// values right by it. The four SETTINGS rows and the AUDIO ones are then text rows (OptionLabels).
constexpr float OptionsWiden=OR2_ENHANCEMENTS?13.f:0.f;
constexpr bool OptionTextLabels=OR2_ENHANCEMENTS!=0;
// SETTINGS' four rows (sprites 0x0F..0x12) as text: CAMERA, SPEEDOMETER, OUTRUN2SP DIFFICULTY, DISPLAY GHOST CARS.
const char* settings_original_label(unsigned row);
// Options > Audio > VEHICLE VOLUME: the player's engine and tire skid.
// 8 uses the original amplitude, 10 doubles it and 0 silences those voices.
// The saved options.ini key is engine_volume.
constexpr int EngineVolumeDefault=8,EngineVolumeMax=10;   // 8 by default (r4dius 2026-10-20)
constexpr bool AudioEngineRow=OR2_ENHANCEMENTS!=0;
int engine_volume();             // read from options.ini at the first call (the game thread)
void set_engine_volume(int);     // saved at once
float engine_volume_gain();      // amplitude multiplier, readable from any thread
// A RESET button was shown in the last frames: Triangle / Y / X, F1 are menu keys then, also in the race pause.
// Called once a frame (game_host's input).
bool settings_reset_footer_shown();
void settings_mark_reset_footer();
// SETTINGS' RESET button (Triangle / Y / X, F1) pressed: armed on the first press, the defaults on the second.
bool settings_reset_press();
// 4D86F0 Left / Right on an added row (`row` 0 = the first added row); `sound`
// is 4249F0(1), played when the value moved.
bool settings_step(std::size_t row,bool next,const std::function<bool()>& sound);
// The platform changed what the backend offers after a step (a GRAPHICS API switch runs
// between two frames, then offers that API's upscalers): the rows follow it.
void settings_backend_changed();
// 4D86F0 confirm (Cross) on an added row: true when the row took it (ENHANCEMENTS opens its menu).
bool settings_confirm(std::size_t row);
bool settings_confirm_option(SettingsOption);   // the same on an option (tests)
// SETTINGS > RESET confirmed twice: the original four rows go back to the game's defaults too
// (4471A0: +D8 2, +DC 0, +E0 0, +E9 0); true once after that reset (the screen's control resets them).
bool settings_take_original_reset();
#if !OR2_ENHANCEMENTS
// The original game: Options > Settings has only its own rows.
inline std::vector<SettingsOption> settings_options(const VideoBackend&){return {};}
inline std::vector<std::string> settings_choices(const VideoBackend&,const VideoSettings&,SettingsOption,int& index){index=0;return {};}
inline bool settings_change(const VideoBackend&,VideoSettings&,SettingsOption,bool){return false;}
inline bool SettingsAccess::init(platform::FrontendTitleWidgets&){return true;}
inline bool SettingsAccess::display(platform::FrontendTitleWidgets&,int){return true;}
inline float SettingsAccess::window_extra(bool){return 0.0f;}
inline bool SettingsAccess::editor(platform::FrontendTitleWidgets&,bool& ok){ok=true;return false;}
inline bool settings_step(std::size_t,bool,const std::function<bool()>&){return true;}
inline bool settings_confirm(std::size_t){return false;}
inline bool settings_confirm_option(SettingsOption){return false;}
inline bool settings_take_original_reset(){return false;}
inline bool SettingsAccess::reset_footer(platform::FrontendTitleWidgets&,ResetTarget){return true;}
inline bool settings_reset_footer_shown(){return false;}
inline bool settings_reset_press(){return false;}
inline bool SettingsAccess::label_row(platform::FrontendTitleWidgets&,const char*){return true;}
inline bool SettingsAccess::extra_init(platform::FrontendTitleWidgets&,EnhancementsPage,int){return true;}
inline bool SettingsAccess::extra_display(platform::FrontendTitleWidgets&,int){return true;}
inline float SettingsAccess::extra_height(EnhancementsPage){return 0.f;}
inline bool extra_step(std::size_t,bool,const std::function<bool()>&){return true;}
inline void extra_reset(EnhancementsPage){}
inline const char* settings_original_label(unsigned){return "";}
inline int engine_volume(){return EngineVolumeDefault;}
inline void set_engine_volume(int){}
inline float engine_volume_gain(){return 1.f;}
#endif
}
