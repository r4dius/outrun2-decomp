#pragma once
// A counter bumped at every entry of the game into the port glue (each event callback dispatch,
// frame-loop call, mode callback; native_runtime.cpp). An owner that rebuilds its PC memory before
// each call (race_traffic_runtime.cpp) keeps it from the previous call when only the previous
// dispatch ran since (the traffic cars and course objects run back to back).
#include <cstdint>

namespace outrun::platform {
inline std::uint32_t& glue_serial(){static std::uint32_t s=0;return s;}
inline std::uint32_t& event_dispatch_depth(){static std::uint32_t d=0;return d;}   // inside an event callback dispatch
struct GlueEventDispatch {   // one event callback dispatch: the serial bumped, the depth while it runs
    GlueEventDispatch(){++glue_serial();++event_dispatch_depth();}
    ~GlueEventDispatch(){--event_dispatch_depth();}
    GlueEventDispatch(const GlueEventDispatch&)=delete;GlueEventDispatch& operator=(const GlueEventDispatch&)=delete;
};
}
