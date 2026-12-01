#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
namespace outrun::vita_runtime {
// SceAudioOut BGM port at 48 kHz stereo, fed from a ring by its own thread.
class VitaAudio {
public:
    VitaAudio()=default;
    ~VitaAudio();
    VitaAudio(const VitaAudio&)=delete;
    VitaAudio& operator=(const VitaAudio&)=delete;
    bool open(std::string& error);
    bool submit(const std::vector<std::int16_t>& pcm,std::string& error);
    void close();
    std::uint64_t submitted_frames()const{return submitted_;}
    // Stereo frames in the ring plus the grain the port is playing.
    std::size_t queued_frames()const;
private:
    void* impl_{};
    std::uint64_t submitted_{};
};
}
