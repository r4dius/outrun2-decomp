// Retained production owners across all 9 race variants, pause/resume and
// RESTART. This is a lifecycle/binding test, not a complete simulated race.
// Minimal course records and sound submission are external fixtures.
#include "platform/native_runtime.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/race_manager_runtime.hpp"
#include "enhancements/frame_rate.hpp"
#include "driving/pc_wrecker.hpp"
#include "system/exe_image.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
using namespace outrun;
namespace {
unsigned checks,previous_variant,next_variant;
void require(bool yes,const char* why){
    ++checks;if(!yes){std::fprintf(stderr,"variant %u -> %u: %s\n",previous_variant,next_variant,why);throw std::runtime_error(why);}
}
void observe(void*,unsigned,unsigned,platform::NativeModePhase){}
const platform::NativeModeServices services{nullptr,observe};
void enter(platform::NativeRuntimeContext& c,unsigned predecessor,unsigned mode){
    c.mode_state.current=predecessor;
    require(platform::native_runtime_request_mode(c,mode),"valid mode request");
    require(platform::native_runtime_mode_control(c,services),"real dispatcher handled init and control");
    require(c.mode_state.current==mode&&c.mode_state.previous==predecessor,"dispatcher commits predecessor and current mode");
    require(c.mode_state.transition_pending==0,"unexpected immediate transition");
}
void modes(){
    auto owner=std::make_unique<platform::NativeRuntimeContext>();auto& c=*owner;
    c.mode_descriptors[16]={0,0x499d90,0x49c840,0x499e50};
    c.mode_descriptors[18]={0,0x49a650,0x49c980,0x49a050};
    unsigned effects=0;c.race.sound.effect=[&](unsigned id){require(id==0x82,"GAME sound command");++effects;return true;};
    std::array<std::uint8_t,128> arena{};
    driving::PcMatrixStack matrices{driving::Bytes(arena.data(),arena.size()),0,0,2};
    // This same context is never reconstructed between variant pairs.
    for(previous_variant=1;previous_variant<=9;++previous_variant)for(next_variant=1;next_variant<=9;++next_variant){
        c.game_mode.game_variant=previous_variant;
        auto& racers=c.mission.racers;racers.count_80fb04=1;racers.racers_80fb00.assign(platform::RacerRecordBytes,0);
        racers.config_80fb0c=0x1234;racers.special_80fb28=7;c.start_mode.scene_owner_special_driver_80fb28=7;
        c.race.car_world.gate_80fb14=1;c.race.manager.initialized=true;
        // The complete real destroy callback, including its nested 47DC00.
        require(platform::native_race_manager_invoke(c,0x44fe10,matrices,nullptr),"manager destroy handled");
        require(racers.count_80fb04==0&&racers.racers_80fb00.empty(),"previous racers survive into the next variant");
        require(!c.race.car_world.gate_80fb14&&!racers.config_80fb0c&&!racers.special_80fb28&&!c.start_mode.scene_owner_special_driver_80fb28,"stale race configuration");
        c.game_mode.game_variant=next_variant;
        auto& route=c.game_mode.course_runtime;
        std::vector<std::uint8_t> records(2*0x78,0);
        for(unsigned i=0;i<records.size();++i)records[i]=std::uint8_t(i+previous_variant*11+next_variant);
        route.records_7d33bc=records.data();route.records_bytes=records.size();route.active_count_7d33c4=2;
        c.game_mode.start_countdown=0;c.game_mode.timeout_countdown=0;
        c.race.manager.state.over_state_7d38f0=0;
        for(unsigned repeat=0;repeat<3;++repeat){
            const auto before=records;const auto loads=c.game_mode.course_load_calls;
            const auto n=effects;
            enter(c,repeat?15:13,16);
            require(c.game_mode.course_load_calls==loads,"START/RESTART incorrectly reloads diagnostic course");
            require(route.records_7d33bc==records.data()&&route.active_count_7d33c4==2&&records==before,"route replaced by GAME entry");
            require(effects-n==unsigned(next_variant!=4&&next_variant!=6),"GAME entry sound predicate");
            const auto* saved=route.records_7d33bc;
            auto* sprite=c.event_function36.frontend_sprites.get_mutable(5);sprite->allocated=true;
            enter(c,16,18);enter(c,18,16);
            require(route.records_7d33bc==saved&&records==before,"pause/resume modifies route records");
            require(sprite->allocated,"pause/resume frees the HUD sprite pool");
            for(auto& slot:c.event_state.slots)slot.flags|=0x10;
            const auto resumes=c.game_mode.event_resume_calls;
            enter(c,15,16);
            require(c.game_mode.event_resume_calls==resumes+9,"RESTART must resume all nine event ranges");
            require((c.event_state.slots[8].flags&0x10)==0&&(c.event_state.slots[0x17f].flags&0x10)==0,"RESTART retains suspended gameplay events");
            require(route.records_7d33bc==saved&&records==before,"RESTART destroys established route");
        }
        route.records_7d33bc=nullptr;route.records_bytes=0;route.active_count_7d33c4=0;
    }
}
void render_purity(){
    // Check the entire car work, not only its position. Extra displays must
    // leave every physics byte unchanged, including the collision point D28.
    std::array<std::uint8_t,0x1100> bytes{};
    driving::Bytes car(bytes.data(),bytes.size());
    for(unsigned rate:{120u,144u,240u})for(unsigned flags:{0u,0x00800000u,0x80000000u})for(unsigned scene:{0u,6u,15u}){
        enhancements::set_display_rate(rate);enhancements::display_before_tick();
        bytes.fill(0);car.put32(4,flags);car.putf(0xd24,.5f);
        for(unsigned k=0;k<3;++k){car.putf(0x14+4*k,float(k+10));car.putf(0x16c+4*k,float(k));car.putf(0x2d8+4*k,.1f*k);car.putf(0x1040+4*k,.2f*k);}
        driving::PcDispMatrixContext display{enhancements::display_matrices(),1.f,std::uint8_t(scene)};
        driving::pc_calc_disp_matrix(car,display);const auto tick=bytes;
        enhancements::display_note_car(car,[]{return enhancements::display_blend();},std::uint8_t(scene));
        for(unsigned frame=0;frame<17;++frame){
            enhancements::display_after_ticks(float(frame%7)/6.f,frame==0?1:0);
            for(unsigned i=0;i<bytes.size();++i)if(i<0xb0||i>=0xf0)require(bytes[i]==tick[i],"display changed a simulation byte outside the display matrix");
        }
        enhancements::display_before_tick();require(bytes==tick,"next tick does not restore exact complete car state");
    }
    enhancements::set_display_rate(60);
}
}
int main(){try{
    require(platform::exe_image_autoload(),"owned reference tables required");modes();render_purity();
    std::printf("All-variant retained sequences and display purity: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"game sequences: %s\n",e.what());return 1;}}
