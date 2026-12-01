#pragma once
// Port diagnostics: bounded RAM only during play. Serialization is requested
// after the frame loop, never from a tick or a renderer worker. Observed state
// changes are evidence for a comparison, not assertions of invalid physics.
#include <array>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <sstream>
#include <string>
namespace outrun::platform {
struct RaceDiagnosticSample {
    std::uint32_t frame{},tick{},updates{},mode{},variant{},owner_flags{};
    std::uint32_t stage{},section{},place{},area{},clears{},manager_flags{};
    std::array<std::uint32_t,3> car_flags{};
    std::array<std::int32_t,3> analog{},previous_analog{};
    std::int32_t drift_timer{},steer{},slip{},speed{};
    float grip{},speed_float{},slip_assist{};
    std::uint32_t assist_gate{},wheel_flags{};
    std::array<std::int16_t,3> body_angles{}; // +D44 / +D46 / +D48
    std::array<float,3> body_velocity{};
    std::array<float,3> position{},previous_position{},velocity{},display_position{},eye{},target{};
    std::array<std::int16_t,3> angles{};
    std::uint8_t camera_view{};
    std::uint8_t pause_780248{};   // the pause word after the frame's ticks
    float blend{1.f};              // the display blend the frame was drawn with (frame_rate.hpp)
};
class RaceDiagnostics {
public:
    enum Reason : unsigned { Begin=1, Course=2, DriftArmed=4, GripReduced=8, Checkpoint=16, SlipOnset=32 };
    struct Event { unsigned reason{}; RaceDiagnosticSample before{},after{}; };
    static constexpr std::size_t RecentCapacity=120,EventCapacity=64;
    // The last pause exit, every displayed frame: the last PauseTail frames of the pause
    // (mode 18) and the first ResumeCapacity race frames after it. The car's display
    // position against the camera eye shows a camera that lags the resumed car.
    static constexpr std::size_t PauseTail=24,ResumeCapacity=48;
    void note(const RaceDiagnosticSample& sample) noexcept {
        note_resume(sample);
        // Keep the last race across menus and pause; compare only consecutive
        // GAME samples from the same run. No interpolation-only frame needed.
        if(sample.mode!=16u||(sample.owner_flags&1u)==0u){active_=false;return;}
        if(!sample.updates)return;
        unsigned reason=0;
        if(!active_)reason=Begin;
        else {
            if(sample.stage!=last_.stage||sample.place!=last_.place||sample.area!=last_.area)reason|=Course;
            if(sample.drift_timer>last_.drift_timer)reason|=DriftArmed;
            if(sample.grip<0.999f&&last_.grip>=0.999f)reason|=GripReduced;
            if(sample.clears!=last_.clears)reason|=Checkpoint;
            const auto magnitude=[](std::int16_t x){return x<0?-int(x):int(x);};
            if(magnitude(sample.body_angles[1])>=0x600&&magnitude(last_.body_angles[1])<0x600)reason|=SlipOnset;
        }
        if(reason){events_[event_count_%EventCapacity]={reason,active_?last_:sample,sample};++event_count_;}
        recent_[sample_count_%RecentCapacity]=sample;++sample_count_;
        last_=sample;active_=true;
    }
    std::uint64_t samples() const noexcept{return sample_count_;}
    std::uint64_t events() const noexcept{return event_count_;}
    const Event& event(std::size_t retained_index) const noexcept {
        const auto start=event_count_>EventCapacity?event_count_-EventCapacity:0;
        return events_[(start+retained_index)%EventCapacity];
    }
    std::string report() const {
        std::ostringstream o;
        o<<"Race history (observations; no per-frame disk writes): samples="<<sample_count_
         <<" events="<<event_count_<<" retained="<<(event_count_<EventCapacity?event_count_:EventCapacity)<<'\n';
        auto write=[&](const char* prefix,const RaceDiagnosticSample& s){
            o<<prefix<<" frame="<<s.frame<<" tick="<<s.tick<<" updates="<<s.updates<<" mode="<<s.mode<<" variant="<<s.variant
             <<" stage="<<std::hex<<s.stage<<" section="<<s.section<<" place="<<s.place<<std::dec<<" area="<<s.area<<" clears="<<s.clears
             <<" manager="<<std::hex<<s.manager_flags<<" flags="<<s.car_flags[0]<<','<<s.car_flags[1]<<','<<s.car_flags[2]<<std::dec
             <<" analog="<<s.analog[0]<<','<<s.analog[1]<<','<<s.analog[2]
             <<" previous="<<s.previous_analog[0]<<','<<s.previous_analog[1]<<','<<s.previous_analog[2]
             <<" drift="<<s.drift_timer<<" grip="<<s.grip<<" steer="<<s.steer<<" slip="<<s.slip<<" speed="<<s.speed<<'/'<<s.speed_float;
            auto vec=[&](const char* name,const auto& v){o<<' '<<name<<'='<<v[0]<<','<<v[1]<<','<<v[2];};
            vec("position",s.position);vec("previous_position",s.previous_position);vec("velocity",s.velocity);
            vec("display",s.display_position);vec("angles",s.angles);vec("eye",s.eye);vec("target",s.target);
            o<<" assist="<<s.assist_gate<<'/'<<s.slip_assist<<" wheel_flags="<<s.wheel_flags
             <<" body_angles="<<s.body_angles[0]<<','<<s.body_angles[1]<<','<<s.body_angles[2]
             <<" body_velocity="<<s.body_velocity[0]<<','<<s.body_velocity[1]<<','<<s.body_velocity[2]
             <<" camera="<<unsigned(s.camera_view)<<'\n';
        };
        const auto n=event_count_<EventCapacity?event_count_:EventCapacity;
        for(std::size_t i=0;i<n;++i){const auto& e=event(i);o<<" event="<<i<<" reason="<<e.reason<<'\n';write(" before",e.before);write(" after",e.after);}
        const auto start=sample_count_>RecentCapacity?sample_count_-RecentCapacity:0;
        for(auto i=start;i<sample_count_;++i)write(" recent",recent_[i%RecentCapacity]);
        if(resume_count_){
            o<<"Last pause exit (car display - eye distance per drawn frame):\n";
            for(std::size_t i=0;i<resume_count_;++i){
                const auto& s=resume_[i];
                const float dx=s.display_position[0]-s.eye[0],dy=s.display_position[1]-s.eye[1],dz=s.display_position[2]-s.eye[2];
                o<<" resume frame="<<s.frame<<" mode="<<s.mode<<" updates="<<s.updates<<" pause="<<unsigned(s.pause_780248)
                 <<" blend="<<s.blend<<" distance="<<std::sqrt(dx*dx+dy*dy+dz*dz);
                auto vec=[&](const char* name,const auto& v){o<<' '<<name<<'='<<v[0]<<','<<v[1]<<','<<v[2];};
                vec("position",s.position);vec("display",s.display_position);vec("eye",s.eye);vec("target",s.target);
                o<<" camera="<<unsigned(s.camera_view)<<'\n';
            }
        }
        return o.str();
    }
private:
    void note_resume(const RaceDiagnosticSample& sample) noexcept {
        if(sample.mode==18u){
            tail_[tail_count_%PauseTail]=sample;++tail_count_;resume_left_=0;in_pause_=true;return;
        }
        if(sample.mode==16u&&in_pause_){   // the first race frame after a pause: a new trace
            in_pause_=false;resume_count_=0;resume_left_=ResumeCapacity;
            const auto n=tail_count_<PauseTail?tail_count_:PauseTail;
            for(auto i=tail_count_-n;i<tail_count_;++i)resume_[resume_count_++]=tail_[i%PauseTail];
            tail_count_=0;
        }
        if(sample.mode!=16u){in_pause_=false;resume_left_=0;tail_count_=0;return;}
        if(resume_left_){resume_[resume_count_++]=sample;--resume_left_;}
    }
    std::array<RaceDiagnosticSample,PauseTail> tail_{};
    std::array<RaceDiagnosticSample,PauseTail+ResumeCapacity> resume_{};
    std::size_t tail_count_{},resume_count_{},resume_left_{};
    bool in_pause_{};
    std::array<RaceDiagnosticSample,RecentCapacity> recent_{};
    std::array<Event,EventCapacity> events_{};
    RaceDiagnosticSample last_{};
    std::uint64_t sample_count_{},event_count_{};
    bool active_{};
};
}
