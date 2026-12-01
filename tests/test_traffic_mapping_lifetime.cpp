#include "platform/native_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/race_ghosts_runtime.hpp"
#include "platform/race_hud_runtime.hpp"
#include "platform/glue_serial.hpp"
#include "platform/structural_cpu_trials.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
using namespace outrun::platform;
namespace {
unsigned checks{};
void require(bool ok,const char* text){++checks;if(!ok)throw std::runtime_error(text);}
std::unique_ptr<NativeRuntimeContext> context(){
    auto c=std::make_unique<NativeRuntimeContext>();c->game_mode.game_variant=5;c->event_state.current_slot=400;
    native_race_hud(*c).sprite_projection_initialized=true;return c;
}
void dispatch(NativeRuntimeContext& c){
    std::array<unsigned char,128> bytes{};outrun::driving::PcMatrixStack matrices{{bytes.data(),bytes.size()},0,0,2};
    GlueEventDispatch entry;
    require(native_race_traffic_object_invoke(c,0x4aef50,matrices)&&!native_race_traffic(c).objects_latched,
            "real course-object dispatch fails after source mutation");
}
void retained(NativeRuntimeContext& c){
    dispatch(c);const auto hits=g_race_mapping_revision_hits;dispatch(c);
    if(g_race_mapping_revision_fast)require(g_race_mapping_revision_hits==hits+1,"stable source must exercise actual mapping reuse");
}
void view(NativeRuntimeContext& c,unsigned base,const std::vector<unsigned char>& source){
    const auto& m=native_race_traffic(c).memory;
    require(m.at(base,1)==source.data(),"reused mapping retains a stale allocation");
}
void replace(std::vector<unsigned char>& data){auto next=data;next.reserve(data.capacity()+4096);next[0]^=0x5a;data.swap(next);}
CourseWorldRuntime collision_world(unsigned last){
    constexpr unsigned count=2,base=0x20040;
    const std::array<unsigned,8> sections{base,base+2,base+4,base+132,base+228,base+230,base+234,base+266};
    std::vector<unsigned char> raw(4+sections[7]+count*4);
    const auto put=[&](unsigned offset,unsigned value){for(unsigned i=0;i<4;++i)raw[offset+i]=static_cast<unsigned char>(value>>(i*8));};
    put(0,unsigned(raw.size()-4));std::memcpy(raw.data()+4,"COLI0200",8);put(12,count);put(16,count);put(20,64);
    for(unsigned i=0;i<8;++i)put(24+i*4,sections[i]);raw[4+sections[5]+2]=static_cast<unsigned char>(last);
    CourseWorldRuntime world;std::string error;
    require(world.admit_lane(0,raw.data(),raw.size(),{},&error)&&world.set_transform(0,course_world_identity_transform(),&error),"synthetic collision source/transform rejected");return world;
}
template<class Change,class Check>void mutation(NativeRuntimeContext& c,Change&& change,Check&& check){
    retained(c);const auto hits=g_race_mapping_revision_hits;change();dispatch(c);
    if(g_race_mapping_revision_fast)require(g_race_mapping_revision_hits==hits,"source mutation incorrectly reuses its old map");check();retained(c);
}
void run(bool fast){
    g_race_mapping_revision_fast=fast;auto c=context();auto& t=native_race_traffic(*c);
    // Both the region-list reference and revision path must honor lifetime.
    // These accesses compare addresses before reading; stale freed storage is
    // never dereferenced even if the old implementation is under test.
    mutation(*c,[&]{c->race_ghosts=std::make_shared<NativeGhostRuntime>();},[&]{
        require(t.memory.at(PcRecordState::InlineBase,4)==c->race_ghosts->records.inline_records.data(),"new inline record owner is missing");});
    mutation(*c,[&]{c->race_ghosts=std::make_shared<NativeGhostRuntime>();},[&]{
        require(t.memory.at(PcRecordState::InlineBase,4)==c->race_ghosts->records.inline_records.data(),"replacement inline owner is stale");});
    mutation(*c,[&]{c->race_ghosts->fault=1;},[&]{require(!t.memory.mapped(PcRecordState::InlineBase,4),"faulted inline owner remains mapped");});
    mutation(*c,[&]{c->race_ghosts->fault=0;},[&]{require(t.memory.at(PcRecordState::InlineBase,4)==c->race_ghosts->records.inline_records.data(),"healed inline owner is missing");});
    mutation(*c,[&]{c->race_ghosts.reset();},[&]{require(!t.memory.mapped(PcRecordState::InlineBase,4),"released inline owner remains mapped");});
    // The traffic block has deliberate road/request overlays. Probe one of
    // its uncovered cells rather than asserting ownership of an overlay.
    mutation(*c,[&]{replace(t.state.block);},[&]{require(t.memory.at(0x802f00,4)==t.state.block.data()+0x2500,"traffic block allocation is stale");});
    mutation(*c,[&]{replace(t.state.appear);},[&]{view(*c,PcTrafficState::AppearBase,t.state.appear);});
    mutation(*c,[&]{replace(t.state.stack);},[&]{view(*c,TrafficStackBase,t.state.stack);});
    mutation(*c,[&]{replace(t.events_799b30);},[&]{view(*c,0x799b30,t.events_799b30);});
    mutation(*c,[&]{replace(t.wall_850ba0);},[&]{view(*c,0x850ba0,t.wall_850ba0);});
    auto& cell=t.requests_cells.front();cell.second.reserve(cell.second.size()+128);retained(*c);
    const auto* allocation=cell.second.data();
    mutation(*c,[&]{cell.second.resize(cell.second.size()+64);},[&]{
        require(cell.second.data()==allocation,"size-only fixture unexpectedly moved");view(*c,cell.first,cell.second);
        require(t.memory.at(cell.first+unsigned(cell.second.size()-1),1)==cell.second.data()+cell.second.size()-1,"same-allocation extent is stale");});
    mutation(*c,[&]{replace(c->race.manager.car_works_7815a0);},[&]{view(*c,NativeRaceManager::CarWorkBase,c->race.manager.car_works_7815a0);});
    mutation(*c,[&]{auto replacement=std::make_shared<NativeRaceHudRuntime>();replacement->sprite_projection_initialized=true;c->race_hud=std::move(replacement);},[&]{
        require(t.memory.at(0x842800,4)==c->race_hud->navi.g842800.data(),"replacement HUD owner is stale");});
    mutation(*c,[&]{replace(c->race.robots.state.block);},[&]{view(*c,PcRaceRobotState::BlockBase,c->race.robots.state.block);});
    mutation(*c,[&]{replace(c->race.robots.state.works);},[&]{view(*c,PcRaceRobotState::WorkBase,c->race.robots.state.works);});
    mutation(*c,[&]{replace(c->race.robots.state.data);},[&]{view(*c,PcRaceRobotState::DataBase,c->race.robots.state.data);});
    std::array<unsigned char,4> extra{};
    mutation(*c,[&]{native_race_area(*c).memory.map(0x123400,extra.data(),extra.size());},[&]{
        require(t.memory.at(0x123400,4)==extra.data(),"AREA layout mutation is stale");});
    auto other=context();dispatch(*other);dispatch(*c);
    require(t.memory.at(0x802f00,4)==t.state.block.data()+0x2500,"other runtime contaminates resumed owner");
    dispatch(*other);other.reset();dispatch(*c);
    require(t.memory.at(0x802f00,4)==t.state.block.data()+0x2500,"destroyed runtime contaminates resumed owner");
    retained(*c);
    // Layout validation cannot detect stale copied values. More than eight
    // visits also prevents its occasional full-map build from masking this.
    for(unsigned word=1;word<=16;++word){
        c->start_mode.manager_state_7f94c0=word+0x100;
        auto& rt=c->game_mode.course_runtime;rt.force_mode_7f95a8=word+0x200;
        rt.goal_word_7f95ac=word+0x300;rt.goal_word_7f95b0=word+0x400;
        dispatch(*c);
        require(c->start_mode.manager_state_7f94c0==word+0x100&&rt.force_mode_7f95a8==word+0x200,"reused dispatch changes manager/forced-mode values");
        require(rt.goal_word_7f95ac==word+0x300&&rt.goal_word_7f95b0==word+0x400,"reused dispatch writes stale goal words back into the owning context");
    }
    auto& world=c->start_mode.scene_owner_course_world;world=collision_world(0);
    const auto replacement=collision_world(1);
    mutation(*c,[&]{world=replacement;},[&]{
        require(t.memory.at(0x64000000,8)==world.lane(0).primary_ranges.data(),"copied world retains stale derived ranges");});
    const auto revision=world.generation();world=replacement;
    require(world.generation()>revision,"same-generation copy does not advance owner-local world revision");
    retained(*c);auto moved=collision_world(0);const auto before_move=world.generation();
    mutation(*c,[&]{world=std::move(moved);},[&]{
        require(world.generation()>before_move&&!moved.lane_loaded(0),"move does not advance destination revision or detach source");
        require(t.memory.at(0x64000000,4)==world.lane(0).primary_ranges.data(),"moved world retains stale derived ranges");});
    mutation(*c,[&]{auto matrix=course_world_identity_transform();matrix[12]=17;require(world.set_transform(0,matrix),"replacement collision transform rejected");},[&]{
        require(t.memory.at(0x64000000,4)==world.lane(0).primary_ranges.data(),"world transform replacement corrupts mapped range ownership");});
    mutation(*c,[&]{world.reset();},[&]{require(!t.memory.mapped(0x64000000,4),"released collision world retains mapped derived ranges");});
    // Unknown dynamically mapped Race Attack storage keeps complete mapping.
    c->game_mode.game_variant=9;dispatch(*c);const auto hits=g_race_mapping_revision_hits;dispatch(*c);
    require(g_race_mapping_revision_hits==hits,"Race Attack reuses unkeyed external state");
}
}
int main(){try{run(false);run(true);std::printf("Traffic mapping lifetime: %u checks, live owner/vector/extent mutations and cross-owner returns in both mapping modes\n",checks);return 0;}
catch(const std::exception& e){std::fprintf(stderr,"Traffic mapping lifetime FAIL: %s\n",e.what());return 1;}}
