#include "switch_up_viewport.hpp"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace {
void check(bool value){if(!value)throw std::runtime_error("RHW viewport trace mismatch");}
struct State {
    std::array<float,6> viewport{};std::array<unsigned,4> scissor{};std::array<float,28> uniform{};
    bool operator==(const State& other)const{return !std::memcmp(this,&other,sizeof *this);}
};
struct Device {
    unsigned frame_x_{},frame_y_{},frame_w_{320},frame_h_{180},output_w_{320},output_h_{180},pc_w_{640},pc_h_{480};
    unsigned ui_x_{40},ui_w_{240},viewport_[6]{0,0,640,480,0,0x3f800000};float ui_offset_{},ui_side_{};
    State live{};unsigned viewport_commands{},fix_writes{};
    float diagnostic_side()const{return (float(output_w_)*480.f/float(output_h_)-640.f)*.5f;}
    void push(const float* data,unsigned count){if(std::memcmp(live.uniform.data(),data,count*4u)){
        std::memcpy(live.uniform.data(),data,count*4u);++fix_writes;}}
    void apply_viewport(){
        const float sx=float(frame_w_)/float(pc_w_),sy=float(frame_h_)/float(pc_h_);
        const float x=float(frame_x_)+float(viewport_[0])*sx,y=float(frame_y_)+float(viewport_[1])*sy;
        const float w=float(viewport_[2])*sx,h=float(viewport_[3])*sy;
        live.viewport={x,y,w,h,0,1};std::memcpy(&live.viewport[4],viewport_+4,8);
        live.scissor={unsigned(x),unsigned(y),unsigned(w),unsigned(h)};viewport_commands+=2;
        const float fix[4]{1.f/w,1.f/h,0.f,0.f};push(fix,4);
    }
    void ffp_draw_setup(){
        std::array<float,28> v{};const float pc_w=float(pc_w_)+2.f*ui_offset_;
        v[0]=2.f/pc_w;v[1]=2.f/float(pc_h_);v[2]=.5f*pc_w/float(frame_w_)+ui_offset_;v[3]=.5f*float(pc_h_)/float(frame_h_);
        const int present[4]{1,0,0,0};std::memcpy(v.data()+4,present,sizeof present);push(v.data(),unsigned(v.size()));
        const float sx=float(frame_w_)/float(pc_w_),sy=float(frame_h_)/float(pc_h_);
        live.viewport={float(frame_x_),float(frame_y_),float(frame_w_),float(frame_h_),0,1};
        live.scissor={unsigned(float(frame_x_)+float(viewport_[0])*sx),unsigned(float(frame_y_)+float(viewport_[1])*sy),unsigned(float(viewport_[2])*sx),unsigned(float(viewport_[3])*sy)};
        if(ui_offset_>0.f){live.scissor[0]=frame_x_;live.scissor[2]=frame_w_;}viewport_commands+=2;
    }
};
struct Result {State draw{},exit{};unsigned commands{},writes{};};
Result run(Device& d,bool on,bool full,bool half,bool deferred,bool early_return){
    const auto original=d;Result result;const auto commands=d.viewport_commands,writes=d.fix_writes;
    {
        outrun::switch_runtime::SwitchUpViewport<Device> scope(d,on,full,deferred&&!half);
        if(!early_return){d.ffp_draw_setup();result.draw=d.live;scope.restore_before_indexed();}
    }
    result.exit=d.live;result.commands=d.viewport_commands-commands;result.writes=d.fix_writes-writes;
    check(d.frame_x_==original.frame_x_&&d.frame_y_==original.frame_y_&&d.frame_w_==original.frame_w_&&d.frame_h_==original.frame_h_);
    check(!std::memcmp(d.viewport_,original.viewport_,sizeof d.viewport_)&&d.ui_offset_==0.f);
    return result;
}
template<class T,std::size_t N> void array(std::ostream& o,const std::array<T,N>& a){o<<'[';for(unsigned i=0;i<N;++i){if(i)o<<',';o<<a[i];}o<<']';}
void state(std::ostream& o,const State& s){o<<"{\"viewport\":";array(o,s.viewport);o<<",\"scissor\":";array(o,s.scissor);
    std::array<unsigned,28> words{};std::memcpy(words.data(),s.uniform.data(),sizeof words);o<<",\"uniform_words\":";array(o,words);o<<'}';}
}
int main(int argc,char** argv){try{
    std::vector<std::pair<Result,Result>> results;unsigned removed=0,cases=0;
    for(bool wide:{false,true})for(bool full:{false,true})for(bool clipped:{false,true})for(bool half:{false,true})for(bool early:{false,true})for(bool enabled:{false,true}){
        Device d;d.ui_side_=wide?d.diagnostic_side():0.f;
        if(clipped){d.viewport_[0]=17;d.viewport_[1]=31;d.viewport_[2]=319;d.viewport_[3]=211;const float range[]{.25f,.75f};std::memcpy(d.viewport_+4,range,8);}
        auto reference=d,candidate=d;
        const auto before=run(reference,enabled,full,half,false,early),after=run(candidate,enabled,full,half,true,early);
        check(before.draw==after.draw&&before.exit==after.exit);
        if(enabled&&!half){check(before.commands-after.commands==(early?2u:4u));removed+=before.commands-after.commands;}
        else check(before.commands==after.commands&&before.writes==after.writes);
        if(!early)results.push_back({before,after});++cases;
    }
    Device reference,candidate;reference.ui_side_=candidate.ui_side_=reference.diagnostic_side();
    for(unsigned i=0;i<128;++i){
        // Repeated identical quads exercise the full byte-shadow memo after
        // each scope restored the programmable fix. Interleave indexed state
        // and vary clipped/UI/full-frame extents without resetting that memo.
        if(i%3==0){reference.apply_viewport();candidate.apply_viewport();}
        const bool full=i%7==0,half=i%11==0,early=i%13==0;
        const auto before=run(reference,true,full,half,false,early),after=run(candidate,true,full,half,true,early);
        check(before.draw==after.draw&&before.exit==after.exit);++cases;
        if(!early)results.push_back({before,after});removed+=before.commands-after.commands;
    }
    if(argc>1){std::ofstream output(argv[1]);output.precision(9);output<<"{\"cases\":[";
        for(unsigned i=0;i<results.size();++i){if(i)output<<',';output<<"{\"reference\":";state(output,results[i].first.draw);output<<",\"candidate\":";state(output,results[i].second.draw);output<<'}';}
        output<<"],\"removed_state_commands\":"<<removed<<"}\n";check(bool(output));}
    std::printf("RHW viewport: %u cases preserve draw/exit state; %u dead state commands removed\n",cases,removed);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
