#include "frame_metrics.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
using outrun::vita_runtime::FrameMetrics;
unsigned checks{};
void check(bool condition){++checks;if(!condition){std::fprintf(stderr,"frame metrics check %u failed\n",checks);std::exit(1);}}
int main(){
    FrameMetrics m;m.context(960,544,30);check(m.width==960&&m.height==544&&m.rate==30);
    check(!m.sample(1000000,99,77)&&m.count==0);
    check(m.first==1000000&&m.last==1000000);
    check(!m.sample(1033333,20000,10000));check(m.count==1&&m.elapsed==33333);
    check(std::abs(m.fps()-30.)<0.001);check(m.record_us==20000&&m.present_us==10000);
    m.interrupt();check(!m.sample(9000000,1,1)&&m.count==1);
    check(m.first==1000000&&m.last==9000000); // expose gaps without counting them as active intervals
    check(!m.sample(9050000,40000,5000));check(m.elapsed==83333&&m.count==2&&m.over(50000)==0);
    check(!m.sample(9250000,190000,5000));check(m.over(50000)==1&&m.over(100000)==1);
    check(m.percentile(50)==50000&&m.percentile(95)==200000&&m.percentile(100)==200000);
    m.context(960,544,30);check(m.count==3);
    m.context(640,360,30);check(m.count==0&&m.elapsed==0&&m.last==0);
    check(m.first==0); // settings changes start a separate capture window
    m.sample(100,0,0);m.sample(90,0,0);check(m.count==0);
    m.context(640,360,60);check(m.last==0&&m.rate==60);
    std::uint64_t t=1;m.sample(t,0,0);
    for(unsigned i=0;i<900;++i){t+=33334;check(m.sample(t,10000,5000)==(i==899));}
    check(m.done&&m.count==900&&std::abs(m.fps()-29.9994)<0.0001);
    check(!m.sample(t+1000000,0,0)&&m.count==900);
    m=FrameMetrics{};t=1;m.sample(t,0,0);
    for(unsigned i=0;i<FrameMetrics::Capacity;++i){t+=1000;check(m.sample(t,0,0)==(i+1==FrameMetrics::Capacity));}
    check(m.done&&m.count==FrameMetrics::Capacity&&m.percentile(100)==1000);
    m=FrameMetrics{};m.context(960,544,30);
    std::array<std::uint64_t,FrameMetrics::WorkCounters> counters{};
    for(unsigned i=0;i<counters.size();++i)counters[i]=1000u+i;
    m.sample_work(counters,false);m.sample(100,0,0);
    for(auto x:m.work)check(x==0); // initial cumulative values are not race work
    for(auto& x:counters)x+=17;
    m.sample_work(counters,true);m.sample(200,0,0);
    for(auto x:m.work)check(x==17);
    m.interrupt();for(auto& x:counters)x+=9000;
    m.sample_work(counters,false);m.sample(90000,0,0);
    for(auto x:m.work)check(x==17); // menu/gap work excluded
    for(auto& x:counters)x+=23;
    m.sample_work(counters,true);m.sample(90100,0,0);
    for(auto x:m.work)check(x==40);
    m.context(640,360,30);m.sample_work(counters,false);
    for(auto x:m.work)check(x==0); // changed context anchors cumulative counters again
    std::printf("Frame metrics: %u checks passed; FPS, gaps, stalls, percentiles, settings isolation, work deltas and bounded capture\n",checks);
}
