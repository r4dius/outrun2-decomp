#include "runtime/game_host.hpp"
#include "runtime/frame_profile.hpp"
#include <chrono>
#include <memory>
#include <cstdio>
#include <stdexcept>
using namespace outrun::runtime;
int main(){
    auto host=std::make_unique<GameHost>();
    // Exercise the native spawner path, where AudioThread::thread is empty.
    host->spawn_audio_thread=[](std::function<void()> body){
        auto thread=std::make_shared<std::thread>(std::move(body));
        return [thread]{thread->join();};
    };
    frame_profile().active=true;
    auto& audio=audio_thread();audio.start(*host);audio_main_release();
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(2);
    while(audio.pumps<3&&std::chrono::steady_clock::now()<deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    audio.stop();
    const auto key=profile_key(ProfileRenderer,0,ProfAudio);
    if(audio.pumps<3||frame_profile().buckets.count(key))throw std::runtime_error("Native mixer touched main-thread counters");
    pump_audio(*host);
    if(frame_profile().buckets[key].calls!=1)throw std::runtime_error("Main-thread pump lost its measurement");
    std::puts("Audio profiler: native-spawned mixer excluded; main-thread pump retained");
}
