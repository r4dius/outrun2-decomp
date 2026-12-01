#pragma once
// Vita (vita/opt): the audio mutex taken per sound call instead of held by the game thread for the
// whole simulation. game_host.cpp (port) used to keep audio_mutex() locked during every 60 Hz tick
// and release it only while the frame was recorded, so the mixer thread could only mix inside that
// window and the game thread paid the rest when it took the lock back (R17: 18.1% of main-thread
// samples in "audio state lock"). Now every entry point that touches the shared audio state (PcSound
// methods, MenuAudio calls, pump_audio) locks for its own duration, and the mixer runs alongside the
// simulation. VitaAudioLock also counts the game thread's waits for the frame metrics.
#include <atomic>
#include <cstdint>
#include <mutex>

namespace outrun::runtime { std::recursive_mutex& audio_mutex(); }
namespace outrun::platform {
struct VitaAudioLockStats {
    std::atomic<std::uint64_t> waits{},wait_us{};   // acquisitions that had to wait, and how long (non-mixer threads)
};
VitaAudioLockStats& vita_audio_lock_stats();
extern thread_local bool t_vita_audio_mixer;       // set on the mixer thread: its waits are not counted
std::uint64_t vita_audio_lock_now_us();
class VitaAudioLock {
public:
    VitaAudioLock(){
        auto& m=runtime::audio_mutex();
        if(m.try_lock())return;
        const auto t0=vita_audio_lock_now_us();
        m.lock();
        if(!t_vita_audio_mixer){auto& s=vita_audio_lock_stats();s.waits.fetch_add(1,std::memory_order_relaxed);
            s.wait_us.fetch_add(vita_audio_lock_now_us()-t0,std::memory_order_relaxed);}
    }
    ~VitaAudioLock(){runtime::audio_mutex().unlock();}
    VitaAudioLock(const VitaAudioLock&)=delete;VitaAudioLock& operator=(const VitaAudioLock&)=delete;
};
}
