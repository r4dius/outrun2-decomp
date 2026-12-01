//42F620 retains the descriptor opened in state0; later filename arguments are ignored.
#include "platform/pc_sound.hpp"
#include "system/exe_image.hpp"
#include "enhancements/settings_rows.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
using outrun::platform::PcSound;
namespace {
unsigned checks{};
void req(bool v,const char* message){++checks;if(!v)throw std::runtime_error(message);}
void bank(std::vector<std::uint8_t>& bytes){bytes.assign(8,0);std::fill_n(bytes.begin(),4,0xff);}
std::unique_ptr<PcSound> sound(){auto s=std::make_unique<PcSound>();s->ready=true;s->voice_set_427db0(0,true,2,0);return s;}
void begin(PcSound& s,unsigned arg=0x8200u){req(s.request_427700(arg)==1,"request must start busy");req(s.request_427700(arg)==1,"initial bank open must remain busy");}
bool english(const std::string& s){return s.rfind("ENGLISHC_",0)==0;}
bool french(const std::string& s){return s.rfind("FRENCH_",0)==0;}
}
int main(){try{
 req(outrun::platform::exe_image_autoload(),"sound bank tables require the configured OR2_EXE image");
 // Synchronous data still belongs to the name accepted by the initial open.
 {
  auto s=sound();std::vector<std::string> names;s->read_file=[&](const std::string& name,std::vector<std::uint8_t>& bytes,std::string&){names.push_back(name);bank(bytes);return true;};begin(*s);s->voice_set_427db0(1,true,2,0);
  req(s->request_427700(0x8200)==1,"read/parse completion must remain busy for this call");req(names.size()==1&&english(names[0]),"language change replaced the in-flight bank filename");req(s->request_427700(0x8200)==0,"bank must complete after parsing");req(s->stats.loads==1&&s->errors.empty(),"existing bank read failed");const auto calls=names.size();req(s->request_427700(0x8200)==0&&names.size()==calls,"cached bank unexpectedly reloaded after a language change");
 }
 // The selected file survives multiple pending polls and language changes.
 {
  auto s=sound();std::vector<std::string> names;unsigned polls{};s->poll_file=[&](const std::string& name,std::vector<std::uint8_t>& bytes,std::string&)->int{names.push_back(name);if(++polls<3)return 0;bank(bytes);return 1;};begin(*s);
  for(unsigned language:{1u,2u,4u}){s->voice_set_427db0(language,true,2,0);req(s->request_427700(0x8200)==1,"pending or just-parsed bank must stay busy");}
  req(names.size()==3&&std::all_of(names.begin(),names.end(),english),"pending polls changed the original file identity");req(s->request_427700(0x8200)==0&&s->stats.loads==1,"async bank did not complete exactly once");
 }
 // A fallback read must use the same file as its failed asynchronous attempt.
 {
  auto s=sound();std::vector<std::string> polled,read;s->poll_file=[&](const std::string& name,std::vector<std::uint8_t>&,std::string&){polled.push_back(name);return -1;};s->read_file=[&](const std::string& name,std::vector<std::uint8_t>& bytes,std::string&){read.push_back(name);bank(bytes);return true;};begin(*s);s->voice_set_427db0(0,false,2,0);req(s->request_427700(0x8200)==1,"fallback parse must remain busy");req(polled.size()==1&&read==polled&&english(read[0]),"voice-set change redirected an in-flight fallback read");req(s->request_427700(0x8200)==0,"fallback bank did not complete");
 }
 // Releasing a pending slot permits a fresh file identity on its next open.
 {
  auto s=sound();std::vector<std::string> names;s->poll_file=[&](const std::string& name,std::vector<std::uint8_t>& bytes,std::string&){names.push_back(name);if(english(name))return 0;bank(bytes);return 1;};begin(*s);req(s->request_427700(0x8200)==1,"first pending poll must stay busy");s->unload_4278d0(2);s->voice_set_427db0(1,true,2,0);req(s->request_427700(0x8200)==1,"released slot must open a new bank");req(s->request_427700(0x8200)==1,"new bank parse must remain busy");req(s->request_427700(0x8200)==0,"new bank did not complete");req(names.size()==2&&english(names[0])&&french(names[1]),"released slot retained its old pending file");
 }
 // Distinct slots retain their own initial names while requests interleave.
 {
  auto s=sound();std::vector<std::string> names;s->poll_file=[&](const std::string& name,std::vector<std::uint8_t>& bytes,std::string&){names.push_back(name);bank(bytes);return 1;};begin(*s);s->voice_set_427db0(1,true,2,0);req(s->request_427700(0x8300)==1,"second slot did not open");s->voice_set_427db0(2,true,2,0);req(s->request_427700(0x8200)==1,"first interleaved slot did not parse");req(s->request_427700(0x8300)==1,"second interleaved slot did not parse");req(names.size()==2&&english(names[0])&&french(names[1]),"bank file identity leaked between slots");req(s->stats.loads==2,"interleaved banks were not loaded exactly once");
 }
 // A completed/released slot also accepts a new name on a later lifecycle.
 {
  auto s=sound();std::vector<std::string> names;s->read_file=[&](const std::string& name,std::vector<std::uint8_t>& bytes,std::string&){names.push_back(name);bank(bytes);return true;};begin(*s);req(s->request_427700(0x8200)==1&&s->request_427700(0x8200)==0,"initial lifecycle did not complete");s->unload_4278d0(2);s->voice_set_427db0(1,true,2,0);begin(*s);req(s->request_427700(0x8200)==1&&s->request_427700(0x8200)==0,"second lifecycle did not complete");req(names.size()==2&&english(names[0])&&french(names[1]),"completed slot reused a released file identity");
 }
#if OR2_ENHANCEMENTS
 // Keep the retail voice definitions and use uniform PCM to isolate mixer gain.
 for(unsigned channel:{0u,1u,3u,4u,10u}){
  auto s=sound();
  const auto definition=channel==3u?outrun::platform::exe_image_u32(0x623efcu):channel==1u?0x201u:0x200u;
  std::vector<unsigned> samples;
  for(unsigned row=0;row<25;++row){
   const unsigned address=0x74d2f0u+row*20u;
   if(outrun::platform::exe_image_u32(address)!=definition)continue;
   const unsigned count=outrun::platform::exe_image_u32(address+8),layers=outrun::platform::exe_image_u32(address+16);
   for(unsigned i=0;i<count;++i){
    const auto id=outrun::platform::exe_image_u32(layers+i*0xccu);
    if(id<PcSound::Ids&&std::find(samples.begin(),samples.end(),id)==samples.end())samples.push_back(id);
   }
  }
  req(!samples.empty(),"Retail definition supplies ICS sample IDs");
  s->read_file=[&samples](const std::string&,std::vector<std::uint8_t>& bytes,std::string&){
   auto word=[&](std::uint32_t value){for(unsigned i=0;i<4;++i)bytes.push_back(std::uint8_t(value>>(8*i)));};
   for(unsigned id:samples){word(id);word(16);for(unsigned i=0;i<8;++i){bytes.push_back(0xd0);bytes.push_back(7);}}
   word(~0u);word(0);return true;
  };
  constexpr unsigned IcsSlot=0x0500u;
  begin(*s,IcsSlot);
  req(s->request_427700(IcsSlot)==1&&s->request_427700(IcsSlot)==0,"Load test PCM in the ICS slot");
  s->ics_42eff0(channel,definition,0xa5000000u);
  s->ics_42eff0(channel,127,0xa5100000u);
  double base[2]{};
  for(unsigned x=1;x<=512&&base[0]==0.0&&base[1]==0.0;++x){
   s->ics_42eff0(channel,x,0xa6000000u);
   for(unsigned tick=0;tick<4;++tick)s->tick_42f330();
   s->mix_add(base,1);
  }
  req(base[0]>0.0||base[1]>0.0,"Each tested channel must produce audible PCM");
  for(const auto& [level,gain]:{std::pair{0,0.0},std::pair{8,1.0},std::pair{9,1.5},std::pair{10,2.0}}){
   outrun::enhancements::set_engine_volume(level);
   s->vehicle_gain=outrun::enhancements::engine_volume_gain();
   req(s->vehicle_gain==gain,"Vehicle Volume uses the expected amplitude");
   double mix[2]{};
   s->mix_add(mix,1);
   const auto expected=channel<2u||channel==3u?gain:1.0;
   req(std::abs(mix[0]-base[0]*expected)<1e-8&&std::abs(mix[1]-base[1]*expected)<1e-8,
       "Vehicle Volume applies only to the player's engine and skid channels");
   // Identical short pumps must reuse their gains without changing samples.
   double repeated[32]{};s->mix_add(repeated,16);
   for(unsigned f=0;f<16;++f)
    req(std::abs(repeated[f*2]-mix[0])<1e-8&&std::abs(repeated[f*2+1]-mix[1])<1e-8,
        "Cached stereo gains preserve every sample across repeated mixer pumps");
  }
 }
#endif
 std::printf("Sound bank ownership: %u checks; language/voice changes, pending polls, fallback, release, independent slots and reload\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Sound bank ownership: %s\n",e.what());return 1;}}
