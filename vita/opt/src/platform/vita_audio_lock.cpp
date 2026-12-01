#include "platform/vita_audio_lock.hpp"
#include <chrono>

namespace outrun::platform {
thread_local bool t_vita_audio_mixer=false;
VitaAudioLockStats& vita_audio_lock_stats(){static VitaAudioLockStats s;return s;}
std::uint64_t vita_audio_lock_now_us(){
    return std::uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}
}
