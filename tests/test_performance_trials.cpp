#include "platform/pc_reflection_schedule.hpp"
#include "platform/pc_vehicle_lod_policy.hpp"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <initializer_list>
using namespace outrun::platform;
namespace {unsigned checks;void check(bool ok){++checks;if(!ok){std::fprintf(stderr,"FAIL: performance trial policy\n");std::exit(1);}}}
int main(){
    for(unsigned cap:{0u,1u,2u,6u}){
        PcReflectionSchedule schedule;unsigned face=0;
        for(unsigned frame=0;frame<600;++frame){
            const unsigned requested=frame%13u==0?0u:3u;
            const auto count=schedule.count(17,requested,cap);
            if(frame<3u||!cap)check(count==requested);
            else check(count<=requested&&count<=cap);
            for(unsigned n=0;n<count;++n){schedule.rendered(face);face=(face+1u)%6u;}
        }
        check(schedule.count(18,3,1)==3); // a new cube must initialize all six faces
        schedule.rendered(0);schedule.rendered(0);schedule.rendered(9);
        check(schedule.count(18,3,1)==3);
        schedule.reset();check(schedule.count(18,3,1)==3); // handle reuse after explicit release
    }
    for(int lod=-2;lod<7;++lod)for(bool force:{false,true})for(bool detail:{false,true})for(bool available:{false,true}){
        const int baseline=force&&detail?0:lod;
        for(float depth:{-1000.f,-120.f,-80.f,-1.f,0.f,100.f,std::numeric_limits<float>::quiet_NaN()}){
            check(performance_vehicle_lod(lod,force,detail,available,depth,0.f)==baseline);
            const auto value=performance_vehicle_lod(lod,force,detail,available,depth,80.f);
            if(!force||!detail)check(value==lod);
            else if(depth>=-80.f||!(depth==depth)||!available||lod<0||lod>4)check(value==0);
            else check(value==lod);
        }
    }
    std::printf("Performance policies: %u checks; cube initialization/rotation/reset and near/far/missing vehicle LODs\n",checks);
}
