// Original bootstrap evidence:5950F0/5953C0,448730, then4162D0.
#include "platform/native_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include "platform/retail_asset_store.hpp"
#include <array>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
using namespace outrun::platform;
namespace {
unsigned checks{};
void req(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
unsigned word(const PcLicense& p){unsigned r;std::memcpy(&r,p.data()+0x408,4);return r;}
PcLicense keyed(PcLicense p,unsigned v){std::memcpy(p.data()+0x408,&v,4);return p;}
struct Fixture {
 std::filesystem::path root=std::filesystem::temp_directory_path()/("or2-profile-startup-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 std::array<unsigned char,32> scores{};
 Fixture(){std::filesystem::create_directories(root/"Common");std::filesystem::create_directories(root/"SaveGame");for(unsigned i=0;i<scores.size();i++)scores[i]=static_cast<unsigned char>(0xa0+i);std::ofstream f(root/"Common/def_orhiscores.bin",std::ios::binary);f.write(reinterpret_cast<const char*>(scores.data()),scores.size());req(bool(f),"private default-score fixture write");}
 ~Fixture(){std::filesystem::remove_all(root);}
};
}
int main(){try{
 Fixture files;RetailAssetStore store;store.root=files.root.string();
 for(unsigned variant=0;variant<10;variant++){
  auto runtime=std::make_unique<NativeRuntimeContext>();auto& c=*runtime;auto& s=c.event_function36;c.game_mode.game_variant=variant;
  req(s.pc_crt_random_state==3357800067u,"two actual static profile constructors did not consume the shared CRT stream");
  const auto initial=s.frontend_profiles.active;
  req(word(initial)==41u&&initial[0x3f4]==2u,"7C23E0 global profile was not actually constructed");
  req(std::memcmp(initial.data()+0x3fc,"051013153129",12)==0&&initial[0x18]==10u&&initial[0x1dd]==7u&&initial[0x36e]==0x77u,"actual profile defaults and signature missing");
  req(s.profile_84aa08==keyed(initial,18467u),"second separately owned global profile differs from original constructor");
  req(native_runtime_event_function36_invoke(c,0x49e490u,405u),"actual frontend bootstrap failed");
  req(s.frontend_boot_profile_constructed&&s.frontend_profiles_initialized,"boot reconstruction/bank not owned once");
  req(s.frontend_profiles.active==keyed(initial,6334u),"448730 must reconstruct the complete active profile before the bank");
  const std::array<unsigned,4> expected{{26500u,19169u,15724u,11478u}};
  for(unsigned i=0;i<4;i++)req(s.frontend_profiles.licenses[i]==keyed(initial,expected[i]),"4162D0 bank content/order differs after actual prior constructors");
  req(s.pc_crt_random_state==752224798u,"shared CRT state after the seven actual original constructions differs");
  req(s.profile_84aa08==keyed(initial,18467u),"boot active reconstruction modified separate global profile");
  s.frontend_profiles.active[1]=0xa5u;const auto active=s.frontend_profiles.active,other=s.profile_84aa08;const auto bank=s.frontend_profiles.licenses;
  (void)frontend_crt_random_580f40(s.pc_crt_random_state);const auto after_random=s.pc_crt_random_state;
  for(unsigned mode:{0u,13u,16u,18u,27u,32u}){
   c.mode_state.current=mode;req(native_runtime_event_function36_invoke(c,0x49e490u,405u),"frontend reopen in mode context failed");
   req(s.pc_crt_random_state==after_random,"frontend/mode reset repeated process-owned profile construction or reseeded CRT");
   req(s.frontend_profiles.active==active&&s.frontend_profiles.licenses==bank&&s.profile_84aa08==other,"frontend/mode reset replaced complete owned profile contents");
  }
  native_race_racers_destroy_47d970(c);req(s.pc_crt_random_state==after_random,"race teardown changed shared CRT seed");
  auto copy=std::make_unique<NativeEventFunction36State>(s);req(copy->pc_crt_random_state==after_random&&copy->frontend_profiles.active==active&&copy->profile_84aa08==other,"copy/snapshot must retain profile and CRT ownership without construction");
  // The asset store can arrive after boot;416380 must not construct again.
  s.retail_assets=&store;s.frontend_profiles.queried=false;(void)native_welcome_service(c,0x416380u,nullptr,0);
  req(s.frontend_common_defaults_done&&s.pc_crt_random_state==after_random,"late score asset read reconstructed profiles");
  req(std::memcmp(s.frontend_profiles.common.data()+4,files.scores.data(),files.scores.size())==0,"late default high scores were not loaded");
  req(s.frontend_profiles.active==active&&s.frontend_profiles.licenses==bank&&s.profile_84aa08==other,"cold file read or late score load changed constructed profiles");
 }
 // A valid already-loaded common save takes precedence over late defaults.
 auto late=std::make_unique<NativeRuntimeContext>();auto& s=late->event_function36;req(native_runtime_event_function36_invoke(*late,0x49e490u,405u),"late-save bootstrap failed");
 s.frontend_profiles.common.fill(0x6b);s.frontend_profiles.common_loaded=true;s.frontend_profiles.queried=true;const auto saved=s.frontend_profiles.common;const auto random=s.pc_crt_random_state;s.retail_assets=&store;
 (void)native_welcome_service(*late,0x416380u,nullptr,0);req(s.frontend_profiles.common==saved&&s.pc_crt_random_state==random,"late defaults replaced a loaded common save or reconstructed the active profile");
 std::printf("Profile startup: %u checks; real constructors, complete records, ten variant contexts, reopen/teardown/copy and late assets\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Profile startup: %s\n",e.what());return 1;}}
