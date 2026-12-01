#include "platform/race_diagnostics.hpp"
#include <cstdio>
#include <stdexcept>
using namespace outrun::platform;
int main(){try{
    RaceDiagnostics history;RaceDiagnosticSample s;
    s.mode=16;s.owner_flags=1;s.updates=1;s.grip=1;s.analog={127,255,0};
    history.note(s);
    for(unsigned i=1;i<4096;++i){s.frame=i;s.tick=i;s.analog[0]=i%256;history.note(s);}
    if(history.samples()!=4096||history.events()!=1)throw std::runtime_error("steady inputs generated diagnostic events");
    s.drift_timer=40;s.analog[1]=0;s.analog[2]=255;history.note(s);
    if(history.event(1).reason!=RaceDiagnostics::DriftArmed||history.event(1).before.analog[1]!=255||history.event(1).after.analog[2]!=255)
        throw std::runtime_error("drift transition lost its pedal context");
    s.stage=3;s.clears=1;history.note(s);
    if(history.event(2).reason!=(RaceDiagnostics::Course|RaceDiagnostics::Checkpoint))throw std::runtime_error("checkpoint context missing");
    s.mode=18;history.note(s);s.mode=16;history.note(s);
    if(history.event(3).reason!=RaceDiagnostics::Begin)throw std::runtime_error("pause resume must not compare unrelated ticks");
    for(unsigned i=0;i<256;++i){s.frame=5000+i;s.stage=100+i;history.note(s);}
    if(history.event(RaceDiagnostics::EventCapacity-1).after.frame!=5255||history.event(0).after.frame!=5192)
        throw std::runtime_error("event ring lost chronological order");
    const auto before=history.samples();s.updates=0;history.note(s);
    if(history.samples()!=before)throw std::runtime_error("display-only frames must not replace simulation history");
    s.updates=1;s.body_angles[1]=0x601;history.note(s);
    if(history.event(RaceDiagnostics::EventCapacity-1).reason!=RaceDiagnostics::SlipOnset)
        throw std::runtime_error("slip onset must be recorded even without a pedal edge");
    const auto report=history.report();
    if(report.find("retained=64")==std::string::npos||report.find("frame=5255")==std::string::npos)throw std::runtime_error("report incomplete");
    std::printf("Race diagnostics: steady frames, drift, checkpoint, pause and bounded ring passed (%zu bytes)\n",sizeof history);
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Race diagnostics: %s\n",e.what());return 1;}}
