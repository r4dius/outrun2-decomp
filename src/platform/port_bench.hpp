#pragma once
// Development benches (switch/Makefile GLOW_BENCH=1, never in a release): A/B switches of the
// port's optimisations and a normal exit when the bench is done. Both stay false otherwise.
namespace outrun::platform {
// The port's glow / lighting optimisations off (the bright pass copy, every vertex constant
// set widens the upload range), for before / after numbers in one run.
inline bool g_bench_legacy=false;
// The bench finished: the game exits as with L+R+Plus (game_host exit_requested).
inline bool g_bench_exit=false;
}
