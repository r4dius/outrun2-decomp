#include "platform/native_runtime.hpp"
#include "platform/frontend_rankings.hpp"
#include "platform/frontend_text.hpp"
#include "platform/retail_gpu_cache.hpp"
#include <cstdio>
#include <cstring>
#include <memory>
#include <filesystem>
#include <stdexcept>
#include <vector>
// C16 online regression: 51E140's frame selection for an online row (a9 set, record 65F0C0 +
// (short)a7 * 0x40). The original (jump table 51EC48) takes kinds 1 / 4 from 51C710(7, 48FA00(+8
// course, (mode & E0) == 80, a11, a10, record +2C)), kind 2 from the same band, kinds 0 / 3 / 5 / 6 / 7
// from 51C710(6, record +0 - 1); only offline rows use a1. The native used a1 for every row, so the
// key 36 online board (4CA5E0: kind 1, a1 = the line) labelled its rows GOAL A..E / 15 COURSE where
// the original shows the course class of each row (paired run C16-online o3 / n5: GOAL A x 6 for
// rows whose course +28 is 0).
using namespace outrun;
static unsigned checks;
static void require(bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);}
int main(int argc,char** argv){try{
 require(argc==3,"font pack / retail data and text table arguments");platform::FrontendFontPack fonts;
 if(std::filesystem::is_directory(argv[1])){platform::RetailAssetStore store;store.root=argv[1];require(platform::build_retail_font_pack(store,fonts),"retail fonts");}
 else require(platform::load_frontend_font_pack(argv[1],fonts),"retail fonts");
 platform::FrontendTextTable text;require(text.load(argv[2]),"retail English text");
 auto c=std::make_unique<platform::NativeRuntimeContext>();auto& state=c->event_function36;state.runtime=c.get();
 require(state.frontend_sprites.bind_timing(0x44,std::vector<platform::FrontendSpriteTiming>(224,{60,60})),"bank 44 timing fixture");
 platform::FrontendUiResources ui{state.frontend_sprites};
 platform::FrontendRankingServices svc{ui,driving::Bytes(state.object.data(),state.object.size()),state.frontend_ui_globals,
     state.frontend_profiles.active,state.frontend_profiles.common,state.frontend_input,state.title_base_global_6591e4,
     state.ranking_globals,&fonts,&text,state.frontend_choice_timer};
 auto& records=state.frontend_records.records;svc.records_65f0c0=records.data();
 std::vector<std::uint8_t> list(0x26ea4);driving::Bytes L(list.data(),list.size());
 require(platform::frontend_rankings_list_construct_51e080(L,svc),"51E080 list");
 // mode bits (root +20C): OutRun (0x20)
 std::uint32_t mode=0x20;std::memcpy(state.object.data()+0x20c,&mode,4);
 auto put=[&](int slot,unsigned off,std::uint32_t v){std::memcpy(records.data()+std::size_t(slot)*0x40+off,&v,4);};
 // six online rows: rank +0 = i + 1, id +14, course +28 = 0 / 3 / 7 / 0xF / 0x10 / 2, rank +2C
 const std::uint32_t course[6]{0,3,7,0xf,0x10,2};
 for(int i=0;i<6;++i){put(i,0,std::uint32_t(i+1));put(i,0x14,0x1000u+unsigned(i));put(i,0x28,course[i]);put(i,0x2c,std::uint32_t(i));
     std::memcpy(records.data()+std::size_t(i)*0x40+4,"C16ROW",7);}
 const int expect_class[6]{0,2,3,4,5,1};   // 48FA00 without by_index: the course class
 for(int i=0;i<6;++i){
  const std::array<std::int32_t,12> a{1,i,0,0,0,0,1,i,0,1,1,6};   // 4CA5E0's kind 1 online row
  require(platform::frontend_rankings_list_add_51e140(L,a,svc),"51E140 kind 1 online row");
  std::int32_t frame;std::memcpy(&frame,list.data()+0x30+std::size_t(i)*0x144c+0x40,4);
  require(frame==0x72+expect_class[i],"kind 1 online frame = 51C710(7, 48FA00 class of the course)");
 }
 // Time Attack (mode 0x80) with a10: 51E8DE rewrites the label from 48FA00(course, 1, a11, 0, record +2C)
 // (the band index of the course, not the rank: GOAL D for course 3 on every row, run C16-online o5),
 // +5C from table 51EC68 and +58 = 51C710(5, 0). Rows with a ghost id (+30 / +34) outside it get the icon.
 auto frame=[&](int k,int v){bool ok{};const int r=platform::frontend_rankings_frame_51c710(k,v,svc,ok);require(ok,"51C710 valid");return r;};
 std::vector<std::uint8_t> list2(0x26ea4);driving::Bytes L2(list2.data(),list2.size());
 require(platform::frontend_rankings_list_construct_51e080(L2,svc),"51E080 list 2");
 mode=0x80;std::memcpy(state.object.data()+0x20c,&mode,4);
 for(int i=0;i<6;++i){put(i,0x28,3);put(i,0x30,0x2000u+unsigned(i));put(i,0x34,0);}
 for(int i=0;i<6;++i){
  const std::array<std::int32_t,12> a{1,i,0,0,0,0,1,i,0,1,1,6};   // 4CE340's kind 1 online row
  require(platform::frontend_rankings_list_add_51e140(L2,a,svc),"51E140 Time Attack online row");
  auto f=[&](unsigned off){std::int32_t v;std::memcpy(&v,list2.data()+0x30+std::size_t(i)*0x144c+off,4);return v;};
  require(f(0x40)==frame(7,3),"TA label = 51C710(7, band of course 3)");
  require(f(0x5c)==frame(9,7),"TA +5C = 51C710(9, 7) (band 3, mode & 3 = 0)");
  require(f(0x58)==frame(5,0),"TA +58 = 51C710(5, 0)");
 }
 // OutRun mode (0x20): +58 = 51C710(5, ghost id present), +5C = 51C710(9, course)
 std::vector<std::uint8_t> list3(0x26ea4);driving::Bytes L3(list3.data(),list3.size());
 require(platform::frontend_rankings_list_construct_51e080(L3,svc),"51E080 list 3");
 mode=0x20;std::memcpy(state.object.data()+0x20c,&mode,4);
 for(int i=0;i<2;++i){
  put(i,0x30,i?0x2000u:0u);
  const std::array<std::int32_t,12> a{1,i,0,0,0,0,1,i,0,1,1,6};
  require(platform::frontend_rankings_list_add_51e140(L3,a,svc),"51E140 OutRun online row");
  auto f=[&](unsigned off){std::int32_t v;std::memcpy(&v,list3.data()+0x30+std::size_t(i)*0x144c+off,4);return v;};
  require(f(0x58)==frame(5,i?1:0),"+58 = 51C710(5, record +30 / +34 present)");
  require(f(0x5c)==frame(9,3),"+5C = 51C710(9, course)");
 }
 std::printf("rankings online row frames: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"rankings online row frames regression: %s\n",e.what());return 1;}}
