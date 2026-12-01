#pragma once
#include <exception>

namespace outrun::render {
// Queue hook for NativePassTransport's endpoint. The transport retains ONE
// immutable complete journal token before this callback is queued; no borrowed
// producer arrays or independent Entry/subset packet is ever captured here.
// Relay must outlive drain and every registered publication, as with scene API.
template<class Relay>
class NativePassRelaySchedule {
    Relay& relay_;
    template<class T>static auto drain_native(T& relay,int)->decltype(relay.native_pass_drain(),void()){
        relay.native_pass_drain();
    }
    template<class T>static void drain_native(T& relay,long){relay.drain();}
public:
    explicit NativePassRelaySchedule(Relay& relay)noexcept:relay_(relay){}
    bool submit(void(*execute)(void*),void* packet)noexcept{
        try{relay_.scene_flush();}catch(...){return false;}
        // publish can throw after making the callback visible. It is never
        // safe to report false and replay the original pass after this point.
        try{relay_.enqueue_raw(execute,packet);}catch(...){std::terminate();}
        return true;
    }
    // Accepted callback failures use the relay's ordinary error channel.
    void drain(){drain_native(relay_,0);}
};
}
