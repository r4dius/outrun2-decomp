#pragma once
// Switch-local source ownership, NOT public pass payload. Attach/detach are cold
// owner operations; predicates run only on the producer or after its fence.
namespace outrun::switch_runtime {
class SwitchNativePassWriteGuard final {
public:
    using Predicate=bool(*)(void*)noexcept;
private:
    enum class State {Raw,Attached,Poisoned};
    State state_{State::Raw};void* context_{};Predicate ready_{},known_{};
    void poison()noexcept{state_=State::Poisoned;context_=nullptr;ready_=known_=nullptr;}
public:
    void attach(void* context,Predicate ready,Predicate known)noexcept{
        if(!context||!ready||!known||state_==State::Poisoned){poison();return;}
        if(state_==State::Attached){
            if(context_!=context||ready_!=ready||known_!=known)poison();
            return;
        }
        context_=context;ready_=ready;known_=known;state_=State::Attached;
    }
    void detach(void*)noexcept{poison();} // never reinterpret a detached Relay as raw ownership
    bool known()const noexcept{return state_==State::Raw||(state_==State::Attached&&known_(context_));}
    bool ready()const noexcept{return state_==State::Raw||(state_==State::Attached&&known_(context_)&&ready_(context_));}
    bool poisoned()const noexcept{return state_==State::Poisoned;}   // report only (refusal split)
};
}
