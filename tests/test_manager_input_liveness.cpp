// Differential route inputs and native owner accessors: unused world state is
// never prepared, while full state bytes, service order and exceptions remain.
#include "support/manager_service_guard.hpp"
#include "platform/native_runtime.hpp"
#include "platform/race_manager_runtime.hpp"
#include "platform/race_area_runtime.hpp"
#include "system/runtime_attribution.hpp"
#include "system/cpu_input_liveness.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
using namespace outrun::platform;
namespace {
unsigned checks{},cases{},prepared{};
void need(bool ok,const char* text){++checks;if(!ok)throw std::runtime_error(text);}
struct Services final:manager_input_fixture::GuardServices {
    unsigned gates{},saved{},packed{0x0ac53917};std::vector<unsigned> calls;
    std::uint8_t pc_4957f0()override{calls.push_back(0x4957f0);return gates&1;}
    std::uint8_t pc_48b310()override{calls.push_back(0x48b310);return (gates>>1)&1;}
    std::uint8_t pc_495490()override{calls.push_back(0x495490);return (gates>>2)&1;}
    void pc_456d20(unsigned route)override{calls.push_back(0x456d20);saved=route;}
    unsigned pc_456d10()override{calls.push_back(0x456d10);return packed;}
};
struct Branches {int a{},b{};unsigned calls{};bool fail{};};
void resolve(void* context,RaceManagerWorld& w){auto& in=*static_cast<Branches*>(context);++in.calls;
    if(in.fail)throw std::runtime_error("reached route input");w.course_2c=in.a;w.course_30=in.b;}
void pure_routes(){
    for(unsigned gates=0;gates<8;++gates)for(unsigned route=0;route<4;++route)
    for(int a:{-1,0,27})for(int b:{-1,0,31})for(int variant:{0,4})for(int level:{-1,0,13,14}){
        ++cases;RaceManagerState eager{},lazy{};std::memset(&eager,0x5a,sizeof eager);
        eager.put32(0x7d39a0u+unsigned(level)*4u,route);lazy=eager;
        RaceManagerWorld reference{},deferred{};reference.variant_780258=deferred.variant_780258=variant;
        reference.course_2c=a;reference.course_30=b;
        Branches inputs{a,b};deferred.resolve_route_branches=resolve;deferred.route_branches_context=&inputs;
        Services before,after;before.gates=after.gates=gates;
        const auto x=race_get_route_451350(eager,reference,before,level);
        const auto y=race_get_route_451350(lazy,deferred,after,level);
        need(x==y,"lazy route changes EAX");
        need(std::memcmp(&eager,&lazy,sizeof eager)==0,"lazy route changes complete manager bytes");
        need(before.calls==after.calls&&before.saved==after.saved,"lazy route changes reached service order or route save");
        need(inputs.calls==unsigned(gates!=0&&route==2),"route branches prepared outside their original consumer");
        prepared+=inputs.calls;
    }
    for(unsigned gates:{0u,1u})for(unsigned route:{0u,2u}){
        RaceManagerState state{};state.route_7d39a0[0]=route;const auto prior=state;
        RaceManagerWorld w{};Branches inputs{0,-1,0,true};w.resolve_route_branches=resolve;w.route_branches_context=&inputs;
        Services services;services.gates=gates;bool threw=false;
        try{(void)race_get_route_451350(state,w,services,0);}catch(const std::runtime_error& e){threw=std::string(e.what())=="reached route input";}
        need(threw==bool(gates&&route==2),"unconsumed throwing input changes route behavior");
        need(inputs.calls==unsigned(threw)&&std::memcmp(&state,&prior,sizeof state)==0,"input exception changes earlier manager bytes");
        need(services.calls==std::vector<unsigned>(gates?std::initializer_list<unsigned>{0x4957f0}:std::initializer_list<unsigned>{0x4957f0,0x48b310,0x495490}),"input exception loses gate prefix");
    }
    RaceManagerState state{};RaceManagerWorld w{};Branches inputs{0,0};w.resolve_route_branches=resolve;w.route_branches_context=&inputs;
    Services services;services.gates=1;bool threw=false;
    try{(void)race_get_route_451350(state,w,services,-10000);}catch(const std::out_of_range&){threw=true;}
    need(threw&&!inputs.calls&&services.calls==std::vector<unsigned>{0x4957f0},"invalid state address must fail before branch resolution");
}
void unchanged(const NativeRuntimeContext& c,const RaceManagerState& state,const std::array<unsigned char,0x78>& selected,
               int cache_key,int cache_value,unsigned calls){
    need(std::memcmp(&c.race.manager.state,&state,sizeof state)==0,"read-only getter changes manager bytes");
    need(c.game_mode.course_runtime.selected_7d30a8==selected,"read-only getter changes selected-owner bytes");
    need(c.game_mode.course_runtime.stage_key_635f2c==cache_key&&c.game_mode.course_runtime.stage_value_635f30==cache_value,"read-only getter changes stage caches");
    need(c.race.manager.accessor_calls==calls,"getter accessor count changes");
    need(!c.race_area,"service-only accessor constructs an unused AREA owner");
}
void native_accessors(){
    runtime_attribution_set(true);
    for(unsigned preset:{0u,1u,2u,3u,99u})for(unsigned variant:{0u,1u,2u,5u,9u})for(unsigned mode:{16u,18u,32u}){
        auto c=std::make_unique<NativeRuntimeContext>();c->start_mode.course_preset=preset;c->game_mode.game_variant=variant;c->mode_state.current=mode;
        c->game_mode.start_countdown=0x4321;c->start_mode.frontend_prepare.game_flag_780260=0xe7;
        auto& rt=c->game_mode.course_runtime;rt.stage_key_635f2c=71;rt.stage_value_635f30=93;
        for(unsigned k=0;k<14;++k)c->race.manager.state.route_7d39a0[k]=k&1;
        const auto state=c->race.manager.state;const auto selected=rt.selected_7d30a8;
        unsigned calls=0;
        for(unsigned pc:{0x450320u,0x450750u,0x450780u,0x45a2b0u,0x43f860u,0x49b2d0u}){
            unsigned args[2]{14,0};if(pc==0x45a2b0){args[0]=5;c->race.car_world.commrace_7de418[0x7df118u-0x7de418u+5]=0xa7;}
            unsigned actual=0xbadbeef;need(native_race_manager_call(*c,pc,args,1,actual,false),"native accessor not handled");++calls;
            unsigned expected{};
            if(pc==0x450320){if(preset==2||preset==3){for(unsigned k=0;k<14;++k)expected|=(k&1)<<k;}else expected=10;}
            else if(pc==0x450750)expected=(preset==2||preset==3)?1:0;
            else if(pc==0x450780)expected=(preset==2||preset==3)?14:4;
            else if(pc==0x45a2b0)expected=mode==16?0:0xa7;
            else if(pc==0x43f860)expected=0xe7;
            else expected=0x4321;
            need(actual==expected,"native accessor changes defined EAX");unchanged(*c,state,selected,71,93,calls);
        }
        unsigned actual=0x12345678;bool threw=false;
        try{(void)native_race_manager_call(*c,0x450750,nullptr,0,actual,false);}catch(const std::out_of_range& e){threw=std::string(e.what()).find("missing argument")!=std::string::npos;}
        need(threw&&actual==0x12345678&&!c->race_area,"missing consumed argument loses original exception/output contract");
        need(!native_race_manager_call(*c,0x123456,nullptr,0,actual,false)&&actual==0x12345678,"unknown accessor accepted or changes EAX");
    }
    auto c=std::make_unique<NativeRuntimeContext>();c->game_mode.game_variant=4;unsigned actual=0x12345678,arg=0;bool threw=false;
    try{(void)native_race_manager_call(*c,0x45a2b0,&arg,1,actual,false);}catch(const std::exception& e){threw=std::string(e.what()).find("CommRace save without the matrix stack")!=std::string::npos;}
    need(threw&&actual==0x12345678&&!c->race_area&&c->race.manager.missing.at(0x45a2b0)==1,"network rank loses required service refusal");
}
void native_routes(){
    for(unsigned gates=0;gates<8;++gates)for(unsigned route=0;route<4;++route){
        auto c=std::make_unique<NativeRuntimeContext>();c->start_mode.selection_active_836374=(gates&1)!=0;c->start_mode.flag_830394=(gates>>1)&1;c->race.car_world.gate_8361b4=(gates>>2)&1;
        c->race.manager.state.route_7d39a0[0]=route;unsigned arg=0,actual=~0u;
        need(native_race_manager_call(*c,0x451350,&arg,1,actual,false)&&actual==route,"native route changes the stored choice");
        need(bool(c->race_area)==bool(gates&&route==2),"native route prepares unused AREA/branch input");
    }
    auto c=std::make_unique<NativeRuntimeContext>();unsigned args[2]{3,0x12345678},actual=~0u;
    need(native_race_manager_call(*c,0x451140,args,2,actual,false)&&actual==0&&c->race.manager.state.route_7d39a0[3]==0x12345678&&!c->race_area,"route store builds unused control world");
    auto& area=native_race_area_memory(*c,nullptr,true);area.put32(0x7d3188,0x7d30a8);
    outrun::driving::Bytes selected(c->game_mode.course_runtime.selected_7d30a8.data(),0x78);selected.put32(0x2c,~0u);selected.put32(0x30,7);
    c->start_mode.selection_active_836374=true;c->race.manager.state.route_7d39a0[0]=2;args[0]=0;
    need(native_race_manager_call(*c,0x451350,args,1,actual,true)&&actual==1,"consumed native branch data does not choose the available branch");
    area.put32(0x7d3188,0x12340000);c->race.manager.state.route_7d39a0[0]=0;
    need(native_race_manager_call(*c,0x451350,args,1,actual,true)&&actual==0,"unused invalid course pointer was accessed");
    c->race.manager.state.route_7d39a0[0]=2;const auto prior=c->race.manager.state;bool threw=false;
    try{(void)native_race_manager_call(*c,0x451350,args,1,actual,true);}catch(const PcRaceUnmapped& e){threw=e.address==0x1234002c;}
    need(threw&&std::memcmp(&prior,&c->race.manager.state,sizeof prior)==0,"consumed native invalid course pointer loses exact fault/prefix state");
    area.put32(0x7d33c4,0);area.put32(0x7d2df4,0x7d30a8);selected.put32(0,0xf1234567);args[0]=123;
    need(native_race_manager_call(*c,0x44dc50,args,1,actual,true)&&actual==0xf1234567,"AREA-only stage getter incorrectly needs a player/control world");
}
void native_target_and_time(){
    for(unsigned id=0;id<=32;++id){
        auto c=std::make_unique<NativeRuntimeContext>();c->event_state.slots[8].work_token=0x7804b0;
        const auto valid=id>=8&&id<32;unsigned expected=0xfedc0000u|id;
        if(valid){auto* bytes=id==8?c->event_function36.car_select.car_799d18.data():c->race.manager.car_works_7815a0.data()+std::size_t(id-9)*NativeRaceManager::CarWorkStride;
            outrun::driving::Bytes work(bytes,NativeRaceManager::CarWorkStride);work.put32(0x68,expected);work.put16(0x64,std::uint16_t(0x8100|id));}
        for(unsigned pc:{0x450380u,0x4503a0u}){
            unsigned actual=0x12345678;bool threw=false;const auto before=c->race.manager.state;
            try{need(native_race_manager_call(*c,pc,&id,1,actual,false),"target getter not handled");}catch(const std::out_of_range& e){threw=std::string(e.what())=="race manager event work not provided";}
            need(threw==!valid,"target getter accepts an unowned event index");
            need(actual==(valid?(pc==0x450380?expected:0x8100u|id):0x12345678u),"target getter changes exact stage/unsigned-position EAX");
            need(!c->race_area&&std::memcmp(&before,&c->race.manager.state,sizeof before)==0,"target-only getter constructs AREA or changes manager bytes");
        }
    }
    auto c=std::make_unique<NativeRuntimeContext>();c->event_state.slots[8].work_token=0x7804b0;c->event_state.slots[31].flags=2;
    unsigned id=8,actual=~0u;need(native_race_manager_call(*c,0x450380,&id,1,actual,false),"unrelated unowned event invalidates the consumed player work");
    id=31;bool threw=false;
    try{(void)native_race_manager_call(*c,0x450380,&id,1,actual,false);}catch(const std::exception& e){threw=std::string(e.what()).find("has no native owner")!=std::string::npos;}
    need(threw&&c->race.manager.missing.at(0x799b38u+31*0x3c)==1&&!c->race_area,"target owner fault is lost");
    c->event_state.slots[31].flags=0;c->race.manager.car_works_7815a0.clear();id=9;threw=false;
    try{(void)native_race_manager_call(*c,0x4503a0,&id,1,actual,false);}catch(const std::out_of_range& e){threw=std::string(e.what())=="race manager event work outside owner storage";}
    need(threw&&!c->race_area,"target getter follows storage outside the live owner");
    for(unsigned preset:{0u,2u,3u,99u})for(unsigned request:{0u,1u})for(unsigned code:{0u,59u,60u,61u,0xffffffffu}){
        auto owner=std::make_unique<NativeRuntimeContext>();owner->start_mode.course_preset=preset;owner->start_mode.frontend_prepare.output_code_656234=code;
        auto& state=owner->race.manager.state;state.put32(0x7d3698,0xf1234567);state.put32(0x7d3738,0xe2345678);
        const auto before=state;const bool road=request&&std::int32_t(code)<60;
        unsigned result=0x12345678;bool fault=false;
        try{need(native_race_manager_call(*owner,0x451180,&request,1,result,false),"time getter not handled");}catch(const std::runtime_error& e){fault=std::string(e.what()).find("event 8 work token")!=std::string::npos;}
        need(fault==road&&bool(owner->race_area)==road,"time getter prepares unused player/AREA or misses a consumed owner fault");
        need(result==(road?0x12345678u:((preset==2||preset==3)?0xe2345678u:0xf1234567u)),"time getter changes defined EAX");
        need(std::memcmp(&before,&state,sizeof before)==0,"time getter changes manager bytes");
        if(!road)need(owner->race.manager.routed.count(0x48b350)==request,"time getter changes reached 48B350 service count");
    }
    c=std::make_unique<NativeRuntimeContext>();c->event_state.slots[8].work_token=0x7804b0;c->start_mode.frontend_prepare.output_code_656234=0;unsigned request=1;threw=false;
    try{(void)native_race_manager_call(*c,0x451180,&request,1,actual,false);}catch(const std::exception& e){threw=std::string(e.what()).find("no matrix stack for 43E3B0")!=std::string::npos;}
    need(threw&&c->race.manager.routed.at(0x48b350)==1&&c->race.manager.missing.at(0x4a4440)==1,"consumed road-progress service loses matrix refusal/order");
}
void native_stage_cache(){
    for(unsigned preset:{0u,2u,3u,99u})for(unsigned level=0;level<5;++level)for(unsigned branch:{0u,1u}){
        auto c=std::make_unique<NativeRuntimeContext>();c->start_mode.course_preset=preset;
        auto& rt=c->game_mode.course_runtime;rt.stage_key_635f2c=20;rt.stage_value_635f30=int(level);
        unsigned args[2]{20,branch},actual=0x12345678;const auto before=c->race.manager.state;
        need(native_race_manager_call(*c,0x450250,args,2,actual,false),"stage-only getter not handled");
        const auto expected=preset==2||preset==3?21u:level==0?1u+branch:level<=3?21u+level+branch:~0u;
        need(actual==expected&&!c->race_area,"cached/SP stage getter changes EAX or prepares unused AREA");
        need(rt.stage_key_635f2c==20&&rt.stage_value_635f30==int(level)&&std::memcmp(&before,&c->race.manager.state,sizeof before)==0,"cached stage getter changes exact cached/manager state");
    }
    auto c=std::make_unique<NativeRuntimeContext>();auto& area=native_race_area_memory(*c,nullptr,true);
    std::array<unsigned char,0x78> record{};outrun::driving::Bytes bytes(record.data(),record.size());bytes.put32(4,20);bytes.put32(8,2);
    area.map(0x12344000,record.data(),record.size());area.put32(0x7d33c4,1);area.put32(0x7d33bc,0x12344000);area.put32(0x7d3188,0x12349900);
    unsigned args[2]{20,1},actual=~0u;auto& rt=c->game_mode.course_runtime;
    need(native_race_manager_call(*c,0x450250,args,2,actual,true)&&actual==24&&rt.stage_key_635f2c==20&&rt.stage_value_635f30==2,"stage-only miss does not resolve/cache its actual record");
    area.put32(0x7d33bc,0x12345000);
    need(native_race_manager_call(*c,0x450250,args,2,actual,true)&&actual==24,"stage cache hit touches an invalid record table");
    args[0]=21;actual=0x12345678;bool threw=false;
    try{(void)native_race_manager_call(*c,0x450250,args,2,actual,true);}catch(const PcRaceUnmapped& e){threw=e.address==0x12345000;}
    need(threw&&actual==0x12345678&&rt.stage_key_635f2c==20&&rt.stage_value_635f30==2,"stage miss loses exact fault/output/cache prefix");
    area.put32(0x7d33c4,0);
    need(native_race_manager_call(*c,0x450250,args,2,actual,true)&&actual==2&&rt.stage_key_635f2c==21&&rt.stage_value_635f30==0,"empty stage domain must update only its consumed cache");
}
struct ReferenceResult {
    bool handled{};unsigned eax{0x12345678},calls{};std::string error;std::vector<unsigned char> bytes;
    std::map<unsigned,unsigned> routed,missing;
};
ReferenceResult reference_call(bool lazy,unsigned pc,unsigned variant){
    need(cpu_inputs_set_lazy(lazy),"host cannot select manager input reference");
    auto c=std::make_unique<NativeRuntimeContext>();c->event_state.slots[8].work_token=0x7804b0;
    c->game_mode.game_variant=variant==4?4:0;c->start_mode.course_preset=variant&3;c->game_mode.start_countdown=123;
    c->mode_state.current=variant&1?16:18;c->start_mode.frontend_prepare.output_code_656234=variant==5?0:60;
    c->start_mode.selection_active_836374=(variant&1)!=0;c->race.manager.state.route_7d39a0[0]=variant&1?2:0;
    c->race.manager.state.put32(0x7d3698,123456);c->race.manager.state.put32(0x7d3738,654321);
    auto& area=native_race_area_memory(*c,nullptr,true);
    std::array<unsigned char,0x80> descriptor{};std::array<unsigned char,0x78> record{};
    outrun::driving::Bytes desc(descriptor.data(),descriptor.size()),rec(record.data(),record.size());desc.put32(0,73);rec.put32(4,20);rec.put32(8,2);rec.put32(0x14,0x12348000);
    area.map(0x12344000,record.data(),record.size());area.map(0x12348000,descriptor.data(),descriptor.size());
    area.put32(0x7d33c4,1);area.put32(0x7d33bc,0x12344000);area.put32(0x7d2df4,0x12348000);area.put32(0x7d3188,0x7d30a8);
    outrun::driving::Bytes selected(c->game_mode.course_runtime.selected_7d30a8.data(),0x78);
    selected.put32(0x14,0x12348000);selected.put32(0x2c,~0u);selected.put32(0x30,7);
    unsigned args[2]{0,1},argc=variant==6?0:2;
    if(pc==0x450380||pc==0x4503a0)args[0]=variant==5?32:8;
    if(pc==0x450250)args[0]=20;
    if(pc==0x450750)args[0]=14;
    if(pc==0x451180)args[0]=variant>=3?1:0;
    ReferenceResult result;const auto before=g_cpu_input_reference_worlds.load();
    try{result.handled=native_race_manager_call(*c,pc,args,argc,result.eax,true);}catch(const std::exception& e){result.error=e.what();}
    need(g_cpu_input_reference_worlds.load()==before+unsigned(!lazy&&pc!=0x123456),"reference/fast path prepared the wrong number of actual full Worlds");
    const auto append=[&](const void* p,std::size_t count){const auto* data=static_cast<const unsigned char*>(p);result.bytes.insert(result.bytes.end(),data,data+count);};
    const auto& manager=c->race.manager;const auto& rt=c->game_mode.course_runtime;
    append(&manager.state,sizeof manager.state);append(manager.car_works_7815a0.data(),manager.car_works_7815a0.size());
    append(c->event_function36.car_select.car_799d18.data(),c->event_function36.car_select.car_799d18.size());
    append(c->race.car_world.commrace_7de418.data(),c->race.car_world.commrace_7de418.size());
    append(rt.selected_7d30a8.data(),rt.selected_7d30a8.size());append(&rt.stage_key_635f2c,sizeof rt.stage_key_635f2c);append(&rt.stage_value_635f30,sizeof rt.stage_value_635f30);
    append(&manager.flag_84490c,sizeof manager.flag_84490c);append(c->vehicle_creation.object.data(),c->vehicle_creation.object.size());
    result.routed=manager.routed;result.missing=manager.missing;result.calls=manager.accessor_calls;return result;
}
void native_reference(){
    for(unsigned pc:{0x450320u,0x450380u,0x4503a0u,0x450750u,0x450780u,0x451350u,0x451140u,0x45a2b0u,0x44dc50u,0x43f860u,0x49b2d0u,0x451180u,0x450250u,0x123456u})for(unsigned variant=0;variant<7;++variant){
        const auto eager=reference_call(false,pc,variant),lazy=reference_call(true,pc,variant);
        need(eager.handled==lazy.handled&&eager.eax==lazy.eax&&eager.error==lazy.error,"same-binary reference changes completion/EAX/exception");
        need(eager.bytes==lazy.bytes,"same-binary reference changes complete owned bytes/cache/queue");
        need(eager.routed==lazy.routed&&eager.missing==lazy.missing&&eager.calls==lazy.calls,"same-binary reference changes actual service/refusal/accessor counters");
    }
    need(cpu_inputs_set_lazy(false),"host cannot request eager manager inputs");
    for(unsigned mode:{0u,7u,13u,32u}){
        auto c=std::make_unique<NativeRuntimeContext>();c->mode_state.current=mode;c->game_mode.start_countdown=321;
        const auto before=g_cpu_input_reference_worlds.load();unsigned result=~0u;
        need(native_race_manager_call(*c,0x49b2d0,nullptr,0,result,false)&&result==321&&!c->race_area,
            "eager input request prepares menu/non-race World or invalidates its getter");
        need(g_cpu_input_reference_worlds.load()==before,"eager full-World reference runs outside gameplay modes");
    }
    cpu_inputs_set_lazy(true);
}
}
int main(){try{cpu_inputs_set_lazy(true);pure_routes();native_accessors();native_routes();native_target_and_time();native_stage_cache();native_reference();runtime_attribution_set(false);
    std::printf("Manager input liveness: %u checks; %u differential route cases, %u reached branch preparations; native service/route/state/fault contracts preserved\n",checks,cases,prepared);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Manager input liveness FAIL: %s\n",e.what());return 1;}}
