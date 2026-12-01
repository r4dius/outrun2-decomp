#pragma once
// The PS Vita sampling profiler (vita_sampler.cpp): "sample" in vita-profile.txt.
#include <string>
namespace outrun::vita_runtime {
// Starts the sampler thread and registers the calling (main) thread; reports go to `path`.
void sampler_start(const std::string& path,unsigned interval_us=2000,unsigned duration_us=30000000);
// Registers the calling thread as the render thread (vita_d3d9_relay.cpp).
void sampler_register_render_thread();
void sampler_register_audio_thread();
}
