// Xbox CalcVibrationValues (0x114C60) and its surface table (0x1149C0), after OutRun2006Tweaks
// v0.6.1 (commit 08e5efb, https://github.com/emoose/OutRun2006Tweaks), Copyright (c) 2023 emoose,
// MIT licence (THIRD_PARTY_NOTICES.md). The labels in the comments are the Xbox code's.
#include "enhancements/vibration_calc.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/vibration.hpp"
#include <cmath>
#include <cstring>

namespace outrun::enhancements {
namespace {
struct Car {
    std::uint8_t* p;std::size_t n;
    std::uint32_t u32(std::size_t o)const{std::uint32_t v=0;if(o+4<=n)std::memcpy(&v,p+o,4);return v;}
    std::int32_t i32(std::size_t o)const{return std::int32_t(u32(o));}
    float f32(std::size_t o)const{float v=0.f;if(o+4<=n)std::memcpy(&v,p+o,4);return v;}
    std::int16_t i16(std::size_t o)const{std::int16_t v=0;if(o+2<=n)std::memcpy(&v,p+o,2);return v;}
    void put32(std::size_t o,std::uint32_t v)const{if(o+4<=n)std::memcpy(p+o,&v,4);}
};
// _ftol2: a 64-bit integer toward zero, of which the code keeps EAX (the low half); NaN and values
// past the 64-bit range give the integer indefinite 0x8000000000000000, so EAX 0.
std::uint32_t ftol(double v){
    if(!(std::fabs(v)<9223372036854775808.0))return 0u;
    return std::uint32_t(std::uint64_t(std::int64_t(std::trunc(v))));
}
}
float vibration_surface(std::uint32_t a1,std::uint32_t a2,std::uint32_t stage,std::uint32_t& rough){
    if(a1>0x400u){
        if(a1>0x100000u){
            switch(a1){
            case 0x200000u:return 0.80000001f;
            case 0x400000u:if(a2||stage==0x12u||stage==0x30u)return 0.25f;return 0.89999998f;
            case 0x800000u:return 0.5f;
            default:return 0.31f;
            }
        }
        if(a1==0x100000u)return 0.70999998f;
        if(a1>0x2000u)return a1==0x8000u?0.40000001f:0.31f;
        if(a1==0x2000u||a1==0x800u||a1==0x1000u)return 0.34999999f;
        return 0.31f;
    }
    if(a1==0x400u)return 0.30000001f;
    if(a1>0x10u){
        if(a1==0x80u)return 0.85000002f;
        if(a1==0x100u)return 0.44999999f;
        return a1==0x200u?0.34999999f:0.31f;
    }
    if(a1==0x10u)return 0.89999998f;
    switch(a1){
    case 1u:return 0.f;
    case 2u:
        if(a2)return 0.25f;
        switch(stage){
        case 0xbu:case 0x29u:rough|=1u;return 0.72999996f;
        case 0xdu:case 0x2bu:rough|=1u;return 0.78999996f;
        case 0xeu:case 0x2cu:rough|=1u;return 0.75999999f;
        default:return 0.25f;
        }
    case 4u:return 0.69999999f;
    case 8u:return 0.85000002f;
    default:return 0.31f;
    }
}
VibrationMotors vibration_calc(VibrationCalcState& st,const VibrationGame& g){
    const Car e{g.car,g.car_size};
    float left=0.f,right=0.f;                       // [esp+C] / [esp+10]
    const float lateral=e.f32(0x1d0);               // [esp+20]
    const float lateral_abs=std::fabs(lateral);     // [esp+1C]
    std::uint32_t pulse=0;                          // EDI: frames the left value holds
    VibrationCue cue=VibrationCue::None;
    const float speed=e.f32(0x1c4);
    std::uint32_t f8=e.u32(8);
    if(f8&0x100u){f8=(f8&~0x100u)|((e.u32(4)>>23)&0x100u);e.put32(8,f8);}
    auto common=[&]{   // loc_114F6B: crash / contact / surface events
        const std::uint32_t f=e.u32(8);
        const bool hit=(f>>6)&1u,bit7=(f&0x80u)!=0;
        if(hit&&!bit7){left+=e.f32(0x178)*0.5f;pulse+=20;cue=VibrationCue::Contact;return;}
        auto impact=[&]{left+=0.75f;pulse+=15;st.hold=0;cue=VibrationCue::Impact;};
        if(!hit&&bit7){impact();return;}
        // loc_115029
        bool check_skid=false;
        if(e.f32(0x1dc)==0.f)check_skid=true;
        else if(e.f32(0x2dc)==0.f){impact();return;}
        else check_skid=true;
        if(check_skid&&0.f>e.f32(0x1e4)&&e.f32(0x1e0)>=0.f){impact();return;}
        // loc_115080
        const std::uint32_t f4=e.u32(4);
        if(f4&0x20000u){
            if(f&0x800u){right+=speed;cue=VibrationCue::Contact;return;}
            left+=0.75f;pulse+=ftol(double(lateral_abs)*10.0);if(pulse>20u)pulse=20u;st.hold=0;cue=VibrationCue::Impact;return;
        }
        if(f4&0x10000u){
            if(f&0x1000u){right+=speed*0.5f;cue=VibrationCue::Contact;return;}
            float other=0.f;
            if(!g.event_speed||!g.event_speed(e.u32(0xdd4),other))return;
            pulse+=ftol(std::fabs((other-speed)*25.f));
            if(pulse>20u)pulse=20u;else if(pulse==0u)return;
            left+=0.75f;st.hold=0;cue=VibrationCue::Impact;return;
        }
        if(f&0x2000u){left+=speed*0.5f;pulse=2;cue=VibrationCue::Contact;return;}
        if(pulse!=0u)return;
        if(e.u32(0x208)!=e.u32(0x1d8)){left+=0.2f;pulse=1;cue=VibrationCue::Gear;return;}   // gear change
        if(lateral_abs>0.0018f&&((lateral>=0.f&&0.f>e.f32(0x1d4))||(0.f>lateral&&e.f32(0x1d4)>=0.f))){
            left+=speed*0.25f;pulse=2;cue=VibrationCue::Drift;return;  // drift direction change
        }
        if(lateral>0.f){
            if(0.33f>speed&&lateral>0.001f){left+=0.3f;pulse=10;cue=VibrationCue::Drift;}
            return;
        }
        if(-0.002f>lateral){
            if(-0.004f>lateral&&e.i32(0x38)>0){left+=speed*0.2f;pulse=2;}
            else{left+=0.2f;pulse=2;}
            cue=VibrationCue::Drift;
        }
    };
    if(!(speed>0.f)){
        e.put32(8,e.u32(8)&0xfffffebfu);
        common();
    }else if(e.u32(8)&0x40u){
        left=e.f32(0x178)*0.5f;pulse=20;cue=VibrationCue::Contact;
        common();
    }else{
        // loc_114D14: the ground under the four wheels
        const std::int32_t engine=std::abs(std::int32_t(e.i16(0xd34)))-0x7d0;
        std::uint32_t rough=0;bool stage_known=false;std::uint32_t stage=0;
        auto surface=[&](std::uint32_t ground){
            const std::uint32_t a2=e.u32(0x5c);
            if(!stage_known&&!a2&&(ground==2u||ground==0x400000u)&&g.stage_unique){stage=g.stage_unique();stage_known=true;}
            return vibration_surface(ground,a2,stage,rough);
        };
        float m=surface(e.u32(0x24c));
        for(std::size_t w:{0x250u,0x254u,0x258u}){const float r=surface(e.u32(w));if(r>m)m=r;}
        const float base=m*speed;
        const float small=base*0.1f;
        right=small;
        if(small>0.f)cue=VibrationCue::Surface;
        bool done=false;
        float dip=0.f;bool bump=false;
        if(0.1f>e.f32(0x268)&&m>0.3f){dip=0.1f-e.f32(0x268);bump=true;}
        else if(e.f32(0x264)>-0.1f&&m>0.3f){dip=e.f32(0x264)+0.1f;bump=true;}
        if(bump){                                                     // loc_114E54: a bump under the car
            if(dip>2.f)dip=2.f;
            right=dip*speed*0.01f+small;left=right*3.f;pulse=10;done=true;cue=VibrationCue::Bump;
        }else if(m>0.7f){                                             // loc_114E96: rough ground
            cue=VibrationCue::Rough;
            if(rough){
                if(speed>0.95f){left=(m-0.7f)*speed*0.75f;pulse=2;}
                right=(m-0.7f)*small*5.f;
            }else{left=base*0.3f;right=small*0.75f;pulse=10;done=true;}
        }
        if(!done){                                                    // loc_114F25: the engine
            const std::int16_t rev=std::int16_t(engine);
            if(rev>0){
                const float r=float(rev)*0.00001f;
                right+=r*2.f;left+=r*1.5f;pulse=2;if(cue!=VibrationCue::Rough)cue=VibrationCue::Engine;
            }else if(e.u32(4)&0x8000000u){
                const float r=speed*0.1f;
                if(r>0.1f){right+=r;left+=r;pulse=2;if(cue!=VibrationCue::Rough)cue=VibrationCue::Engine;}
            }else if(e.u32(8)&0x100u)right*=speed*10.f+1.f;
            else{right=0.f;if(cue==VibrationCue::Surface)cue=VibrationCue::None;}
        }
        common();
    }
    // loc_1150E1: the motors
    if(0.01f>speed){
        if(0.001f>speed||++st.slow_frames>600){st.left=st.right=0.f;st.cue=VibrationCue::None;return {0.f,0.f,VibrationCue::None};}
    }else st.slow_frames=0;
    if(right>0.5f)right=0.5f;
    st.right=right>0.75f?0.75f:right;
    if(left>0.75f)left=0.75f;
    if(st.hold!=0u){--st.hold;if(!(left>st.left))return {st.left,st.right,st.cue};}
    st.left=left;st.cue=cue;
    st.hold=pulse>25u?25u:pulse;
    return {st.left,st.right,cue};
}
namespace {
VibrationCalcState& game_state(){static VibrationCalcState s;return s;}
}
void vibration_game_frame(const VibrationGame& g){
    if(!tweak_on(Tweak::Vibration))return;
    const auto m=vibration_calc(game_state(),g);
    vibration_set(m.left,m.right,m.cue);
}
}
