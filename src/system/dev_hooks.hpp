#pragma once
// Development hooks of the port (not original code): switches the host
// runners turn on (runtime/game_host.cpp reads them from the environment of
// host_nro / macOS); everything is off in a release build, where the game
// code below behaves as if the hooks did not exist.
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
namespace outrun::platform {
struct DevHooks {
    bool log_faults{};          // caught faults of ported / translated code go to stderr
    bool fixed_clock{};         // OR2_HOST_FIXEDCLOCK: wall-clock budgets advance 1 ms per call (lockstep runs)
    bool trace_glyphs{};        // OR2_HOST_GLYPHS: the 49E4B0 frontend glyph list every frame
    bool experimental_menu_font{}; // Workshop only; releases retain the original lettering.
    bool original_menu_font{}; // Workshop reference capture: original lettering.
    bool menu_capture_context{}; // Host-only menu workshop capture, never a game option.
    std::uint32_t menu_background_scene{};
    std::string menu_capture_instances;
    std::string menu_capture_widgets;
    std::optional<std::uint32_t> force_variant;   // OR2_HOST_VARIANT: the race variant [780258] START takes (modes without a menu path)
};
inline DevHooks& dev_hooks(){static DevHooks h;return h;}
// Environment switches that change behaviour (A/B checks, forced flips) are read only in the host
// runners and the OR2_DEV_HOST_HOOKS check builds: a shipped build never takes them. Trace-only
// prints may stay everywhere.
#if defined(OR2_HOST_NRO)||defined(OR2_MAC_HOST)||defined(OR2_DEV_HOST_HOOKS)
inline constexpr bool DevSwitches=true;
#else
inline constexpr bool DevSwitches=false;
#endif
// A release build (the shipped runtime: no x86 translations, or the Switch's RELEASE=1) that is not a
// development build (replays, host hooks, the host runners): debug options are compiled out.
// OR2_ENV_ON: a development / trace environment switch, false in a release build, elsewhere read once
// per use site (std::getenv takes a lock and scans the whole environment on Windows, too slow for code
// that runs per object or per draw).
#if (defined(OR2_NO_TRANSLATIONS)||defined(OR2_SWITCH_RELEASE))&&!defined(OR2_DEV_REPLAY)&&!defined(OR2_DEV_HOST_HOOKS)&&!defined(OR2_HOST_NRO)&&!defined(OR2_MAC_HOST)
inline constexpr bool ReleaseBuild=true;
#define OR2_ENV_ON(name) false
#define OR2_ENV_COUNT(name) 0u
#else
inline constexpr bool ReleaseBuild=false;
#define OR2_ENV_ON(name) ([]{static const bool on=std::getenv(name)!=nullptr;return on;}())
// OR2_ENV_COUNT: a development count (0 when unset), read once per use site; 0 in a release build.
#define OR2_ENV_COUNT(name) ([]{static const unsigned n=[]{const char* v=std::getenv(name);return v?unsigned(std::strtoul(v,nullptr,10)):0u;}();return n;}())
#endif
// One line on stderr when log_faults is on.
inline void dev_log(const char* format,...){
    if(!dev_hooks().log_faults)return;
    std::va_list args;va_start(args,format);std::vfprintf(stderr,format,args);va_end(args);
    std::fputc(10,stderr);
}
}
