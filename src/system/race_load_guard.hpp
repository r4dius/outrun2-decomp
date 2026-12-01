#pragma once
// Port: race load guard. While a race runs (mode 16, set each frame by the game host), any load,
// decode or conversion done on the game thread at the moment it is needed (a bank forced whole,
// an arcade texture converted on the spot, a 2D bank read and inflated, ...) is a frame spike on
// the consoles (r4dius 2026-11-05: "it needs a generic mechanism"). Each such place reports itself
// here: one "[race_sync_load] <kind> <what> <ms>" line per occurrence on the game thread, so a
// replayed race lists every mechanism left; the fix is to prepare it before the race or on a worker.
#include <atomic>
#include <cstdint>
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>

namespace outrun::platform {
struct RaceLoadGuardState { std::atomic<bool> race{false}; std::atomic<unsigned> mode{0},frame{0}; std::atomic<std::thread::id> game{}; unsigned loads{}; };
inline RaceLoadGuardState& race_load_guard(){static RaceLoadGuardState s;return s;}
// Set by the game host each frame (its own thread is the game thread): on from the race start
// (mode 13, the car shown) to the result screens (19 goal, 34 / 35 results), the pause (18) too.
inline void race_load_guard_set(std::uint32_t mode){
    auto& s=race_load_guard();s.game.store(std::this_thread::get_id(),std::memory_order_relaxed);s.mode.store(mode,std::memory_order_relaxed);s.frame.fetch_add(1,std::memory_order_relaxed);
    s.race.store(mode==13u||mode==16u||mode==18u||mode==19u||mode==34u||mode==35u,std::memory_order_relaxed);}
// The render thread's view (any thread): a race is on.
inline bool race_load_guard_race(){return race_load_guard().race.load(std::memory_order_relaxed);}
inline bool race_load_guard_on(){auto& s=race_load_guard();return s.race.load(std::memory_order_relaxed)&&std::this_thread::get_id()==s.game.load(std::memory_order_relaxed);}
inline void race_sync_load(const char* kind,const std::string& what,double ms){
    if(ms<0.5)return;
    ++race_load_guard().loads;
    std::fprintf(stderr,"[race_sync_load] mode %u frame %u %s %s %.1f ms\n",race_load_guard().mode.load(std::memory_order_relaxed),
        race_load_guard().frame.load(std::memory_order_relaxed),kind,what.c_str(),ms);
}
// Times its scope and reports it when it began on the game thread in a race.
struct RaceSyncLoad {
    const char* kind;std::string what;bool on;std::chrono::steady_clock::time_point start;
    RaceSyncLoad(const char* k,std::string w):kind(k),what(std::move(w)),on(race_load_guard_on()),
        start(on?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{}){}
    ~RaceSyncLoad(){if(on)race_sync_load(kind,what,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());}
};
}
