#pragma once
#include "system/dev_hooks.hpp"
#include <cstdint>

namespace outrun::platform::pc_compatibility_draw_trace {
#if OR2_GAMEPLAY_DIAGNOSTICS
struct Event {
    const char* origin{"outside"};
    std::uint32_t layer{~0u};
    const char* refusal{"none"};
};

inline thread_local Event current;

class Scope {
    Event previous_;
    bool enabled_;
public:
    Scope(bool enabled,const char* origin,const std::uint32_t* layer):enabled_(enabled){
        if(!enabled_)return;
        previous_=current;
        current={origin,layer?*layer:~0u};
    }
    ~Scope(){if(enabled_)current=previous_;}
    void declined()const{if(enabled_)current.origin="typed-refused";}
    Scope(const Scope&)=delete;
    Scope& operator=(const Scope&)=delete;
};

inline bool enabled(){return OR2_ENV_ON("OR2_TYPED_COMPAT_ORIGIN");}
#endif
}
