#pragma once
#include "platform/music_stream.hpp"
#include <functional>
#include <memory>

namespace outrun::platform {
// One background BGM reader/decoder. Requests only carry immutable values;
// neither the game state nor the mixer is touched by the worker. Callers
// serialize request/cancel/poll with the mixer, as they do MusicStream.
class MusicLoadQueue {
public:
    using Reader=std::function<bool(std::vector<std::uint8_t>&,std::string&)>;
    using Spawn=std::function<std::function<void()>(std::function<void()>)>;
    enum class Result { Pending, Started, Failed };
    MusicLoadQueue();
    ~MusicLoadQueue();
    MusicLoadQueue(const MusicLoadQueue&)=delete;
    MusicLoadQueue& operator=(const MusicLoadQueue&)=delete;
    // Set before the first request on platforms with their own thread API.
    Spawn spawn;
    bool request(unsigned track,bool loop,Reader,std::string& error);
    // Stops immediately; a completed or in-flight earlier request cannot restart it.
    // File buffers and decoders are retired on the worker, outside the audio lock.
    void cancel(MusicStream&);
    Result poll(MusicStream&,unsigned& track,std::string& error);
    // At shutdown only, outside the mixer lock. The queue can be reused later.
    void shutdown();
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
