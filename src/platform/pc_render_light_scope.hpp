#pragma once
namespace outrun::platform {
// Authorization belongs to this ordinary Scene invocation. Nested photo/menu
// passes clear it and restore the caller on both normal and exceptional exits.
class PcRenderLightContextScope {
    bool& target_;
    bool previous_;
public:
    PcRenderLightContextScope(bool& target,unsigned mode,bool photo,bool worker,bool requested) noexcept
        :target_(target),previous_(target){target_=requested&&!photo&&!worker&&(mode==16u||mode==18u);}
    ~PcRenderLightContextScope(){target_=previous_;}
    PcRenderLightContextScope(const PcRenderLightContextScope&)=delete;
    PcRenderLightContextScope& operator=(const PcRenderLightContextScope&)=delete;
};
}
