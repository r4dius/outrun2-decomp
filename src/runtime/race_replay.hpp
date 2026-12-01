#pragma once
// Port development tool (not original code): race replays, so that a run can be recorded once and
// played again unattended (checks, benches, captures) on any port. Only in development builds
// (OR2_DEV_REPLAY: CMake -DOR2_DEV_REPLAY=ON, the Switch NROs but RELEASE=1, the host runners);
// a shipped build never reads the configuration below.
//
// Configuration: replay.txt in the game folder (consoles have no environment), or on PC the
// environment variable OR2_REPLAY, which wins. Items, one per line or separated by commas:
//   record | play            the mode; "record:FILE" / "play:FILE" name the file too (a recording
//                            never replaces a file: FILE-2, FILE-3... instead)
//   file=FILE                the replay, relative to the game folder (default replay.or2r)
//   stop=race                record: stop and quit when the first race ends (race end modes)
//   exit=0                   play: the real pad takes over at the end instead of quitting
//   check=N                  frames between two state checkpoints (default 60)
// The older form (first line record / play, second line the file name) still works.
//
// While a replay records or plays, the run is made repeatable: the game clock advances exactly
// one 60 Hz tick per frame (whatever the display rate or the machine's speed), the background
// loads are synchronous, the wall-clock budgets advance a fixed 1 ms per call
// (dev_hooks().fixed_clock), the title movie follows the frames, and the game uses its own copy
// of the savegame (<game folder>/cache/replay/savegame): the copy taken when recording, stored
// in the file, is put back before playing. The player's savegame/ is never written.
//
// The file (little-endian): "OR2R", version, then sections (tag, size, bytes): INFO (text), OPTS
// (options.ini at recording), SAVE (the savegame files), FRMS (to the end: one record per input
// frame, the pad and the keyboard keys down, a state checkpoint every N frames and at each mode
// change, an end record). Playing compares each checkpoint (mode, race frames, CRT random state,
// FNV-1a of the player's car) and logs the first frames that differ.
//
// Log: FILE.record.log / FILE.play.log next to the replay (and stderr): settings, mode changes,
// race start and end (race time), options.ini differences, desyncs, and a last line
//   replay-result mode=play frames=N checkpoints=N mismatches=N first_mismatch=F status=OK|DESYNC|SHORT
#include "runtime/host_platform.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>
namespace outrun::platform { struct NativeRuntimePlatform; }
namespace outrun::runtime {
struct GameHost;
struct InputReplay {
    enum class Mode { Off, Record, Play } mode{Mode::Off};
    struct Frame { PadSnapshot pad; std::vector<std::uint8_t> keys; };      // keys: DIK codes down
    struct Checkpoint { std::uint32_t mode{},race_frames{},hash{}; };
    bool loaded{},header_written{},save_taken{},stop_at_race{},exit_at_end{true},finished{},exit_flag{};
    bool async_loads{};   // loads=async: background reads from the race start (the menus stay synchronous: same race start)
    unsigned check_every{60u};
    // diag=FRAME:COMMAND;FRAME:COMMAND (diagnostic builds): gameplay diagnostic commands applied at those
    // replay frames, so A/B runs of one replay differ only by them (console benches without the pad).
    std::vector<std::pair<std::uint64_t,std::string>> diag_script;std::size_t diag_next{};
    std::string path,log_path;
    std::FILE* file{};   // record: the replay being written
    std::FILE* log{};
    std::uint64_t frames{};   // input frames recorded / played
    // Play: the whole file.
    std::string recorded_options;
    std::vector<std::pair<std::string,std::vector<std::uint8_t>>> recorded_save;
    std::vector<Frame> inputs;
    std::map<std::uint64_t,Checkpoint> checkpoints;
    std::uint64_t checked{},mismatches{},first_mismatch{~0ull};
    bool had_end{};
    // The keyboard of the frame (the game host reads it several times per frame).
    std::function<void(std::array<std::uint8_t,256>&)> live_keys;
    std::array<std::uint8_t,256> keys{};
    bool keys_bound{};
    // The game clock: one 60 Hz tick per frame.
    std::uint64_t clock_frame{},clock_reads{},movie_start{};
    std::uint32_t last_mode{~0u};
    bool in_race{},race_ended{};

    void load();                         // the configuration, once (bind_runtime)
    bool active()const{return mode!=Mode::Off;}
    void bind(GameHost&,platform::NativeRuntimePlatform&);   // clock, loads, movie clock
    void frame_begin(){++clock_frame;clock_reads=0;}         // 449430: a new frame
    // The savegame folder of this run: `normal`, or the replay's own copy.
    std::string save_directory(const std::string& normal);
    PadSnapshot sample(GameHost&,const PadSnapshot& live);   // the pad (and keys) the game gets
    void after_sample(GameHost&);                            // checkpoints, mode log, stop
    bool exit_requested()const{return exit_flag;}
    void close();
    void say(const char* format,...);
};
InputReplay& input_replay();
// Development (console benches without a pad): the host quits after this many input samples (0: never).
inline unsigned g_quit_after_samples=0;
// Development (unattended console runs): the host quits after this many consecutive frames over 150 ms
// (0: never), so a broken test build does not run for an hour at a few fps. Set by the platform's frame loop.
inline unsigned g_quit_if_slow_frames=0;
inline bool g_quit_slow_requested=false;
// Development: a screenshot every this many frames (render_capture.hpp; 0: none).
inline unsigned g_capture_every_frames=0;
// Development: the screenshots only from / until these input samples (0: no bound).
inline unsigned g_capture_from_frame=0,g_capture_to_frame=0;
}
