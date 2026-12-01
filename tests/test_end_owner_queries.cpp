#include "system/runtime_attribution.hpp"
// Exact EAX/AL contracts through the real END owner dispatch. Controlled
// getter inputs do not qualify a course selection or an attract/goal lifecycle.
#include "support/end_owner_queries_fixture.hpp"
#include "system/exe_image.hpp"
#include "enhancements/tweaks.hpp"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace outrun;
namespace {
unsigned checks;
void require(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
void run_case(unsigned pc,unsigned variant) {
    end_query_fixture::Fixture fixture(variant);
    auto& owner=*fixture.owner;
    const auto selected=owner.game_mode.course_runtime.selected_7d30a8;
    const auto boot=platform::native_race_end(owner).state.boot_83dae0;
    const auto stats=platform::native_race_end(owner).state.stats_7d6720;
    const auto book=platform::native_race_end(owner).state.bookkeeping;
    const auto tables=platform::native_race_end(owner).state.sp_tables;
    const auto commrace=owner.race.car_world.commrace_7de418;
    const bool network_present=owner.start_mode.network_manager_7df34c_present;
    const auto network_ready=owner.start_mode.network_mode_7df108;
    const auto queue=owner.vehicle_creation.object;
    const bool selected_ready=owner.game_mode.course_runtime.selected_copy_active;
    unsigned result=0;bool completed=false,records_mapped=false,inline_mapped=false;
    const bool ok=platform::native_race_end_context_run(owner,[&](platform::PcRaceContext& context){
        records_mapped=context.m.mapped(0x80fb48,4);inline_mapped=context.m.mapped(0x83db70,4);
        platform::PcRaceCall call{};call.pc=pc;call.eax=end_query_fixture::Seeds[variant];call.ecx=0x13579bdf;
        result=context.service(call);completed=true;
    });
    const auto& state=platform::native_race_end(owner);
    require(owner.game_mode.course_runtime.selected_7d30a8==selected,"complete selected-owner input unchanged");
    require(state.state.boot_83dae0==boot,"complete96byte boot owner and sentinels unchanged");
    require(state.state.stats_7d6720==stats,"complete68byte stats owner and sentinels unchanged");
    require(state.state.bookkeeping==book&&state.state.sp_tables==tables,"complete book and tables unchanged");
    require(owner.race.car_world.commrace_7de418==commrace,"complete8192byte CommRace and sentinels unchanged");
    require(owner.start_mode.network_manager_7df34c_present==network_present&&owner.start_mode.network_mode_7df108==network_ready,"no network lifecycle transition");
    require(owner.vehicle_creation.object==queue,"complete1248byte queue unchanged");
    require(owner.game_mode.course_runtime.selected_copy_active==selected_ready,"no course readiness transition");
    require(!records_mapped&&!inline_mapped,"no records or inline memory added");
    require(state.routed.at(pc)==1,"one END owner dispatch without recursion");
    if(fixture.positive(pc)) {
        if(!ok||!completed)throw std::runtime_error(state.error);
        require(state.fault==0,"successful query does not latch");
        require(result==fixture.expected(pc),"defined fullEAX or lowAL preserving highEAX");
    } else {
        require(!ok&&!completed&&state.fault==pc,"other PC remains refused at its exact entry");
    }
}
}
int main(int argc,char**argv){try{
    outrun::platform::runtime_attribution_set(true);
    const char* path=argc>1?argv[1]:std::getenv("OR2_EXE");require(path&&*path,"owned executable path required");
    std::ifstream input(path,std::ios::binary);std::vector<unsigned char> pe(std::istreambuf_iterator<char>(input),{}),image;std::string error;
    require(platform::exe_image_map_pe(pe,image,&error)&&platform::exe_image_verify(image,&error),"owned executable image");platform::exe_image_install(std::move(image));
    for(unsigned i=0;i<unsigned(enhancements::Tweak::Count);++i)enhancements::set_tweak(enhancements::Tweak(i),false);enhancements::set_tweak_anisotropy(0);
    unsigned failures=0,cases=0;
    for(unsigned pc:end_query_fixture::PCs)for(unsigned variant=0;variant<5;++variant){++cases;try{run_case(pc,variant);}catch(const std::exception& e){++failures;std::cerr<<"PC "<<std::hex<<pc<<std::dec<<" variant "<<variant<<": "<<e.what()<<'\n';}}
    std::cout<<"END owner queries: "<<checks<<" checks; "<<cases<<" cases; "<<failures<<" failures\n";return failures?1:0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
