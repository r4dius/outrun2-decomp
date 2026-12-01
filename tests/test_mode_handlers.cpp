// Mode table callbacks the native dispatcher answers itself (START 13, GAME 16), checked against
// the EXE's code: 44B7A0, memset 8367C0 and 4EFB50(0) in START_Init 49DB20, 4249F0(0x82) in GAME_Init
// 499D90, 428600 in GAME_Exit 499E50, and START's 4962A0 / 4962D0 on the selected record [83637C].
// Each was missing, a counter or a different lookup before 2026-10-18.
#include "platform/native_runtime.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/frontend_profiles.hpp"
#include "platform/pc_sound.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/extra_vehicle.hpp"
#include "platform/frontend_vehicle_data.hpp"
#include <filesystem>
#include <fstream>
#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <vector>
using namespace outrun::platform;
namespace {
unsigned checks{};
void require(bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);}
std::uint8_t& final_stage(NativeRuntimeContext& c){return native_race_area(c).area.block[0x7d33d0u-PcRaceAreaState::BlockBase];}
void descriptors(NativeRuntimeContext& c){
    c.mode_descriptors[13u]={0u,0x0049db20u,0x0049dd40u,0x00499d80u};
    c.mode_descriptors[16u]={0u,0x00499d90u,0x0049c840u,0x00499e50u};
    c.mode_descriptors[18u]={0u,0x0049a650u,0x0049c980u,0x0049a050u};
    c.mode_descriptors[20u]={0u,0x0049a1e0u,0x0049a280u,0x0049d1e0u};
}
// The dispatcher's next tick enters `to` from `from` (its init, then its control).
void enter(NativeRuntimeContext& c,std::uint32_t from,std::uint32_t to){
    c.mode_state.current=from;c.mode_state.requested=to;c.mode_state.transition_pending=1u;
    (void)native_runtime_mode_control(c,{});
}
}
int main(){
    try{
        // 49DB25: START_Init calls 44B7A0 ([7D33D0] = 0). The flag is set by 44B7B0 and the goal
        // code on a stage without a fork; a race started after one kept it at 1.
        {NativeRuntimeContext c{};descriptors(c);
         final_stage(c)=1u;
         enter(c,32u,13u);
         require(c.mode_state.current==13u,"the dispatcher entered START");
         require(final_stage(c)==0u,"START_Init 44B7A0 clears the final-stage flag [7D33D0]");}

        // 49DCBD: memset(8367C0, 0, 0x2C); 49DC78: 4EFB50(0): [84CE68] clear -> 4EF800's default row
        // in 84BD08 and [84CE68] = 1, set -> 84BD08 kept as it is.
        {NativeRuntimeContext c{};descriptors(c);auto& s=c.start_mode;
         s.scene_owner_models_8367c0[3]=1u;s.scene_owner_table68.fill(0xaau);s.scene_owner_table68_ready=false;
         enter(c,32u,13u);
         bool models_clear=true;for(const auto v:s.scene_owner_models_8367c0)models_clear=models_clear&&v==0u;
         require(models_clear,"START_Init clears the robot model flags 8367C0");
         const auto& t=s.scene_owner_table68;
         require(s.scene_owner_table68_ready&&t[0]==0u&&t[1]==0u&&t[2]==3u&&t[3]==5u&&t[4]==0x14u&&t[5]==0x0fu&&t[9]==5u&&
                 t[10]==0x50u&&t[11]==0u&&t[12]==0xffu&&t[13]==0xffu&&t[14]==0xaau,
                 "START_Init 4EFB50(0) writes 4EF800's 14 bytes into 84BD08 when [84CE68] is clear");
         NativeRuntimeContext k{};descriptors(k);
         k.start_mode.scene_owner_table68.fill(0x55u);k.start_mode.scene_owner_table68_ready=true;k.start_mode.scene_owner_table68_token=0x5d0000u;
         k.start_mode.scene_owner_table6c.fill(0x66u);k.start_mode.scene_owner_table6c_ready=true;
         enter(k,32u,13u);
         require(k.start_mode.scene_owner_table68_ready&&k.start_mode.scene_owner_table68[0]==0x55u&&k.start_mode.scene_owner_table68_token==0x5d0000u,
                 "START_Init keeps 84BD08 while [84CE68] is set");
         require(k.start_mode.scene_owner_table6c_ready&&k.start_mode.scene_owner_table6c[0]==0x66u,
                 "START_Init does not touch 84BF60 / [84CE6C] (only 4EF850 clears it)");}

        // 4962A0 / 4962D0 test the record [83637C] 4965A0 selected, not the current 67E6A4 / 67E6A8
        // (495A60 moves the sub key on to the next race of a chain at the race end).
        {NativeRuntimeContext c{};RaceAssetPack races;
         races.race_count=2u;races.races_offset=8u;races.bytes.assign(8u+2u*0x44u,0u);
         auto put=[&](std::size_t at,std::uint32_t v){for(unsigned b=0;b<4;++b)races.bytes[at+b]=std::uint8_t(v>>(8*b));};
         put(8u,1u);put(8u+4u,0u);put(8u+0x20u,4u);                     // key 1 sub 0: type 4
         put(8u+0x44u,1u);put(8u+0x44u+4u,1u);put(8u+0x44u+0x20u,6u);   // key 1 sub 1: type 6
         c.start_mode.scene_owner_race_assets=&races;c.start_mode.selection_active_836374=true;
         c.mission.manager.record_83637c=0;c.start_mode.scene_owner_race_key=1u;c.start_mode.scene_owner_race_sub_key=1u;
         std::uint32_t a{},d{};
         require(native_start_owned_call(c,0x4962a0u,nullptr,0u,a)&&native_start_owned_call(c,0x4962d0u,nullptr,0u,d)&&a==1u&&d==0u,
                 "4962A0 / 4962D0 answer the type of the selected record (index 0: type 4)");
         c.mission.manager.record_83637c=-1;
         require(native_start_owned_call(c,0x4962a0u,nullptr,0u,a)&&a==0u,"no selected record ([83637C] = 0): 4962A0 = 0");}

        // 499E0D: GAME_Init plays 4249F0(0x82) unless [780258] is 6 or 4, whatever the previous mode.
        for(const std::uint32_t variant:{1u,2u,5u,6u,7u,4u})for(const std::uint32_t from:{13u,18u}){
            NativeRuntimeContext c{};descriptors(c);
            std::vector<std::uint32_t> played;
            c.race.sound.effect=[&played](std::uint32_t id){played.push_back(id);return true;};
            c.game_mode.game_variant=variant;
            enter(c,from,16u);
            const bool expected=variant!=6u&&variant!=4u;
            require(c.mode_state.current==16u,"the dispatcher entered GAME");
            require((played.size()==1u&&played[0]==0x82u)==expected&&(expected||played.empty()),
                    "GAME_Init 499D90 plays the sound effect 0x82 outside variants 4 and 6");
        }

        // 499E50: GAME_Exit runs 428600 (every SPRANI instance freed) when the next mode is not
        // 17 / 18, [780258] not 3 / 4 and the start countdown [8367BC] <= 0.
        for(const std::int16_t countdown:{std::int16_t(0),std::int16_t(5)})for(const std::uint32_t variant:{1u,3u}){
            NativeRuntimeContext c{};descriptors(c);
            c.game_mode.game_variant=variant;c.game_mode.active=true;c.game_mode.start_countdown=countdown;
            c.event_function36.frontend_sprites.get_mutable(5u)->allocated=true;
            c.race.manager.state.over_state_7d38f0=2u;          // 450240 = 2: GAME control requests mode 0x14
            c.mode_state.current=16u;c.mode_state.transition_pending=0u;
            (void)native_runtime_mode_control(c,{});
            require(c.mode_state.requested==0x14u&&c.game_mode.exit_calls==1u,"GAME control requested mode 20 and GAME_Exit ran");
            const bool cleared=countdown==0&&variant!=3u;        // 5: the control tick leaves 4
            require(c.event_function36.frontend_sprites.get(5u)->allocated==!cleared,
                    "GAME_Exit 499E50 frees the SPRANI pool on its condition only");
        }
        // 42EFA0 / 42EE10: the effects master from the options' level (v * 0.1 * 128 truncated),
        // the 42EF70 duck of the C2C photo and 42EFC0 giving the level back.
        {
            PcSound s;
            s.master_volume_42efa0(128u);require(s.master_957be4==65,"42EFA0(128): master 65, the boot value");
            s.master_volume_42efa0(64u);require(s.master_957be4==33,"42EFA0(64): master 33");
            s.master_volume_42efa0(0u);require(s.master_957be4==1,"42EFA0(0): master 1 (42F1A0 then plays nothing)");
            s.master_volume_42efa0(128u);s.duck_42ef70();
            require(s.master_957be4==33&&s.duck_95b23c&&s.duck_level_95a448==64,"42EF70: master 65 >> 1 + 1, 64 kept");
            s.duck_42ef70();require(s.master_957be4==33&&s.duck_level_95a448==64,"42EF70 ducks once");
            s.master_volume_42efa0(102u);require(s.master_957be4==25&&s.duck_level_95a448==51,"42EE10 while ducked: level kept, master halved");
            s.unduck_42efc0();require(s.master_957be4==52&&!s.duck_95b23c,"42EFC0: the kept level + 1");
            s.unduck_42efc0();require(s.master_957be4==52,"42EFC0 without a duck does nothing");
        }
        // unlock_all_cars / unlock_all_courses (port tweaks): the active license sees the Showroom
        // bits in memory only; the saved license and the bank keep the real ones.
        {
            namespace en=outrun::enhancements;
            FrontendProfiles guest;frontend_license_reset_4471a0(guest.active,123);
            const auto untouched=guest.active;
            unsigned original_available=0;for(unsigned car=0;car<30;++car)original_available+=vehicle_unlocked_4c8f90(guest.active,car);
            require(original_available==2,"Fresh guest profile starts with only two original cars unlocked");
            en::set_tweak(en::Tweak::UnlockAllCars,false);en::set_tweak(en::Tweak::UnlockAllCourses,true);
            frontend_profiles_refresh_test_unlocks(guest);
            require(!guest.active_loaded&&guest.unlock_overlay&&(guest.active[0x28+0xcb/8]&(1u<<(0xcb%8))),"Guest mode: course option unlocks the 15-course gate without a saved license");
            require(guest.active[0x28]==untouched[0x28],"Guest course option does not unlock cars");
            en::set_tweak(en::Tweak::UnlockAllCars,true);frontend_profiles_refresh_test_unlocks(guest);
            for(unsigned car=0;car<30;++car)require(vehicle_unlocked_4c8f90(guest.active,car),"Guest car option unlocks every original car");
            en::set_tweak(en::Tweak::UnlockAllCars,false);en::set_tweak(en::Tweak::UnlockAllCourses,false);frontend_profiles_refresh_test_unlocks(guest);
            require(guest.active==untouched,"Guest options Off restore the fresh profile exactly");
            FrontendProfiles p{};p.licenses[1][0x28]=0x05;p.licenses[1][0x28+0xb0/8]=0x01;   // cars 0, 2 and music 0xB0 bought
            en::set_tweak(en::Tweak::UnlockAllCars,true);en::set_tweak(en::Tweak::UnlockAllCourses,true);
            require(frontend_profiles_select_448520(p,1)&&p.unlock_overlay,"test unlocks applied on select");
            require(p.active[0x28]==0xff&&p.active[0x28+0x89/8]==0xff&&(p.active[0x28+0xc1/8]&2u),"cars, colours and courses unlocked in memory");
            require(p.active[0x28+0xb0/8]==0x01,"music bits untouched");
            p.active[0x24]=0x42;   // progress made meanwhile is saved
            const auto saved=frontend_profiles_saved_license_416420(p);
            require(saved[0x28]==0x05&&saved[0x28+0x89/8]==0&&saved[0x28+0xc1/8]==0&&saved[0x28+0xb0/8]==0x01&&saved[0x24]==0x42,
                    "the saved license keeps the real unlocks and the new progress");
            frontend_profiles_sync_active(p);require(p.licenses[1][0x28]==0x05,"the bank keeps the real unlocks");
            en::set_tweak(en::Tweak::UnlockAllCars,false);en::set_tweak(en::Tweak::UnlockAllCourses,false);
            require(frontend_profiles_saved_license_416420(p)[0x28]==0x05,"changing options before refresh cannot save temporary unlocks");
            frontend_profiles_refresh_test_unlocks(p);
            require(!p.unlock_overlay&&p.active[0x28]==0x05&&p.active[0x24]==0x42,"live Off restores real unlocks and preserves progress");
            en::set_tweak(en::Tweak::UnlockAllCourses,true);frontend_profiles_refresh_test_unlocks(p);
            require(p.active[0x28]==0x05&&(p.active[0x28+0xc1/8]&2u),"live courses unlock leaves cars alone");
            const auto live=p.active;frontend_profiles_refresh_test_unlocks(p);
            require(p.active==live&&frontend_profiles_saved_license_416420(p)[0x28+0xc1/8]==0,"live refresh is idempotent and temporary");
            en::set_tweak(en::Tweak::UnlockAllCourses,false);frontend_profiles_refresh_test_unlocks(p);
            require(frontend_profiles_select_448520(p,1)&&!p.unlock_overlay&&p.active[0x28]==0x05,"options off: the real unlocks");
        }
        {
            namespace fs=std::filesystem;
            const auto fixture=fs::temp_directory_path()/("or2-extra-path-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
            require(fs::create_directory(fixture),"Own unique asset path fixture");
            struct Cleanup {fs::path path;~Cleanup(){fs::remove_all(path);}} cleanup{fixture};
            const auto first=fixture/"first",second=fixture/"relocated";
            fs::create_directories(first/"extra");fs::create_directories(first/"pc"/"extra");
            {std::ofstream f(first/ScudF40Path);f<<"optional";}
            RetailAssetStore store;store.root=(first/"pc").generic_string();store.optional_asset_root=first.generic_string();
            require(fs::path(retail_asset_path(store,ScudF40Path))==first/ScudF40Path,"Extra archive beside application wins over pc directory");
            RetailAssetStore copy=store;require(copy.optional_asset_root==store.optional_asset_root,"Copied stores preserve explicit optional root");
            fs::rename(first,second);store.root=(second/"pc").generic_string();store.optional_asset_root=second.generic_string();
            require(fs::path(retail_asset_path(store,ScudF40Path))==second/ScudF40Path,"Relocated extra archive uses its new explicit root");
            require(fs::path(retail_asset_path(store,"Cars/stock.sz"))==second/"pc/Cars/stock.sz","Optional root does not redirect stock assets");
            fs::remove(second/ScudF40Path);{std::ofstream f(second/"pc"/ScudF40Path);f<<"legacy";}
            require(fs::path(retail_asset_path(store,ScudF40Path))==second/"pc"/ScudF40Path,"Existing data-root extra archive remains supported");
        }
        std::printf("mode_handlers: %u checks passed\n",checks);
        return 0;
    }catch(const std::exception& e){std::fprintf(stderr,"FAILED: %s\n",e.what());return 1;}
}
