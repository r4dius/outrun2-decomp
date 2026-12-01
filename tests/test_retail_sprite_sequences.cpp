// Local sweep of the owner's SPRANI GAME/ETC animations, through the queue
// AND its flush, each followed by an ordinary sprite on the same layer.
#include "platform/pc_sprite_2d.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/native_runtime.hpp"
#include "platform/sprite_2d_runtime.hpp"
#include "enhancements/button_icons.hpp"
#include "enhancements/enhancements_menu.hpp"
#include "enhancements/pack_download.hpp"
#include "enhancements/texture_packs.hpp"
#include "enhancements/tweaks.hpp"
#include <zlib.h>
#include <chrono>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <thread>
using namespace outrun;
std::vector<unsigned char> inflate(const std::string& path){
 std::ifstream f(path,std::ios::binary);std::vector<unsigned char> b((std::istreambuf_iterator<char>(f)),{}),o(32<<20);uLongf n=o.size();
 if(b.empty()||uncompress(o.data(),&n,b.data(),b.size())!=Z_OK)throw std::runtime_error(path);o.resize(n);return o;
}
unsigned u32(const unsigned char* p){unsigned v;std::memcpy(&v,p,4);return v;}
float f32(const unsigned char* p){float v;std::memcpy(&v,p,4);return v;}
#if OR2_ENHANCEMENTS
void check_window_buttons(const std::string& root){
 const auto home=std::filesystem::temp_directory_path()/("outrun-window-buttons-"+
     std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 const auto options=home/"options.ini";
 const auto catalog=home/"hd_packs.txt";
 std::filesystem::create_directory(home);
 std::ofstream(catalog)<<"removed-pack = https://example.invalid/pack.zip\n";
 enhancements::pack_download_set_http([](const std::string&,const enhancements::PackHttpSink&,std::string&){return false;});
 enhancements::tweaks_load(options.string());
 enhancements::set_button_icons_option(int(enhancements::ButtonFamily::PlayStation));
 // Arcade replacements count as a pack even with HD PACK Off. Result glyphs
 // must still use their standalone HD textures in that configuration.
 const auto arcade=home/"textures"/"arcade";
 std::filesystem::create_directories(arcade);
 std::vector<unsigned char> glyph;
 const auto target=enhancements::button_image_targets()[enhancements::WindowKeyIconCount];
 if(!enhancements::button_icons_prompt_hd(target,glyph))throw std::runtime_error("Missing built-in result artwork");
 const auto replacement=arcade/"00000000_112x112.dds";
 std::ofstream(replacement,std::ios::binary).write(reinterpret_cast<const char*>(glyph.data()),std::streamsize(glyph.size()));
 enhancements::set_tweak(enhancements::Tweak::ArcadeTextures,true);
 enhancements::texture_packs_select("off");
 enhancements::texture_packs_use_launch_folder();
 for(const char* pack:{"off","removed-pack","load"}){
  if(std::strcmp(pack,"removed-pack")==0)std::ofstream(options)<<"hd_pack=removed-pack\n";
  if(enhancements::texture_packs_selected()!=pack){
   enhancements::texture_packs_select(pack);
   const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(3);
   while(!enhancements::texture_packs_poll()){
    if(std::chrono::steady_clock::now()>deadline)throw std::runtime_error("Pack switch timed out");
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
   }
  }
  if(enhancements::texture_packs_selected()!="off")throw std::runtime_error("Absent HD pack still active");
  if(std::strcmp(pack,"removed-pack")==0){
   std::ifstream f(options);
   std::string line;std::getline(f,line);
   if(line!="hd_pack=off")throw std::runtime_error("Removed HD pack still selected in options.ini");
   const auto rows=enhancements::enhancements_rows(enhancements::EnhancementsPage::HdPacks,false);
   if(rows.size()!=2||enhancements::enhancements_hd_pack_icon(rows[0])!=1||enhancements::enhancements_hd_pack_icon(rows[1])!=2)
    throw std::runtime_error("Expected Off selected and one catalog download");
  }
  platform::RetailAssetStore store;store.root=root;
  auto runtime=std::make_unique<platform::NativeRuntimeContext>();
  runtime->event_function36.retail_assets=&store;
  platform::PcSoftD3D9Device device(64,48);
  platform::native_sprite2d_ensure_bank(*runtime,device,enhancements::ButtonIconBank);
  const auto& textures=platform::native_sprite2d(*runtime).state.banks[enhancements::ButtonIconBank].textures;
  unsigned w=0,h=0,lw=0,lh=0;
  const auto index=enhancements::ButtonIconTexture;
  if(index<textures.size()&&device.texture_level_size(textures[index],0,w,h))
   platform::pc_texture_logical_size(device,textures[index],0,lw,lh);
  std::printf("Window button atlas with %s: %ux%u physical, %ux%u logical\n",pack,w,h,lw,lh);
  if(w!=512||h!=512||lw!=128||lh!=128)throw std::runtime_error("Missing HD window button atlas");
  if(!enhancements::texture_packs_file_count())throw std::runtime_error("Arcade replacement regression setup is inactive");
  platform::native_sprite2d_ensure_bank(*runtime,device,target.bank);
  const auto& result=platform::native_sprite2d(*runtime).state.banks[target.bank].textures;
  const auto hd=enhancements::button_icon_prompt_texture(result.at(target.texture),833,217,861,245,512);
  w=h=0;if(hd)device.texture_level_size(hd,0,w,h);
  std::printf("Result button with arcade data and %s: %ux%u physical\n",pack,w,h);
  if(w!=112||h!=112)throw std::runtime_error("Arcade data disabled the HD result prompts");
 }
 enhancements::pack_download_set_http(nullptr);
 std::filesystem::remove(catalog);
 std::filesystem::remove(options);
 std::filesystem::remove(replacement);
 std::filesystem::remove(arcade);
 std::filesystem::remove(home/"textures");
 std::filesystem::remove(home);
}
#endif
void check_bonus_carousel(const std::string& root){
 platform::PcSprite2dState s;platform::PcSoftD3D9Device d(64,48);platform::FrontendSprites pool;
 std::string error;
 if(!platform::pc_sprite_bank_load_animation(s.banks[0x44],0x44,inflate(root+"/Sprani/ani_SPRANI_SUMO_FE_CVT.sz"),error)||
    !platform::pc_sprite_bank_load_xst(s.banks[0x44],d,inflate(root+"/Sprite/spr_SPRANI_SUMO_FE_CVT_Exst.sz"),error))throw std::runtime_error(error);
 pool.bind_timing(0x44,std::vector<platform::FrontendSpriteTiming>(224,{500,60}));
 std::array<unsigned char,64*64> matrices{};driving::PcMatrixStack stack{driving::Bytes(matrices.data(),matrices.size()),0,0,64};
 for(unsigned count:{6u,8u})for(unsigned selected=0;selected<count;++selected){
  pool.reset();s.cursor_956bf4=s.count_95b220=0;s.heads_956c00.fill(0);s.clear_report();
  const auto h=pool.create(count==6?0x440086:0x44002c,0,0);pool.set_frame(h,count==6?100:160);
  auto* instance=pool.get_mutable(h);instance->course_choices=count;instance->course_choice=selected;
  instance->course_bonus=selected>=count-2;
  platform::pc_sprite_pool_display_428170(s,d,stack,pool);
  std::vector<std::pair<float,bool>> dots;
  for(unsigned n=0;n<s.count_95b220;++n){const auto* node=s.nodes.data()+n*platform::Pc2dNodeBytes;const auto* r=node+0x58;
   if(u32(node+12)==1&&f32(r+0x6c)==14&&f32(r+0x64)==5)
    dots.push_back({f32(r+0x44),u32(r+12)==s.banks[0x44].textures[0]});
  }
  std::sort(dots.begin(),dots.end());
  if(s.missing||s.course_selector||dots.size()!=count)throw std::runtime_error("Extended carousel dot count / renderer scope");
  for(unsigned k=0;k<count;++k)
   if(dots[k].second!=(k==selected)||(k&&std::abs(dots[k].first-dots[k-1].first-16.f)>.01f))
    throw std::runtime_error("Extended carousel selected dot / original spacing");
  // Reusing the same pool slot must restore the ordinary four-choice scene.
  pool.reset();s.cursor_956bf4=s.count_95b220=0;s.heads_956c00.fill(0);
  const auto original=pool.create(0x440086,0,0);pool.set_frame(original,10);
  if(pool.get(original)->course_choices)throw std::runtime_error("Bonus selector state leaked into a reused sprite");
  platform::pc_sprite_pool_display_428170(s,d,stack,pool);
  unsigned original_dots=0;
  for(unsigned n=0;n<s.count_95b220;++n){const auto* node=s.nodes.data()+n*platform::Pc2dNodeBytes;const auto* r=node+0x58;
   if(u32(node+12)==1&&f32(r+0x6c)==14&&f32(r+0x64)==5)++original_dots;
  }
  if(original_dots!=5)throw std::runtime_error("Ordinary carousel artwork changed"); // four grey + one red overlay
 }
 std::printf("Bonus carousel: all 6 OutRun and 8 Time Attack selections, spacing, colors and sprite reuse passed\n");
}
int main(int argc,char** argv){try{
 if(argc!=2)return 2;const std::string root=argv[1];
 for(const auto file:{"/Sprani/ani_SPRANI_GAME_CVT.sz","/Sprite/spr_SPRANI_GAME_CVT_Exst.sz","/Sprani/ani_SPRANI_ETC_CVT.sz","/Sprite/spr_SPRANI_ETC_CVT_Exst.sz"})
  if(!std::ifstream(root+file,std::ios::binary)){std::fprintf(stderr,"SKIP: configure OR2_PC_ASSET_ROOT with the full owned PC game data (%s missing)\n",file);return 77;}
 platform::PcSprite2dState s;platform::PcSoftD3D9Device d(64,48);platform::FrontendSprites pool;
 s.screen_740c94=s.screen_740c98=.1f;s.sprite_95b218=true;
 std::string err;unsigned scenes=0,frames=0,failures=0;std::uint64_t pieces=0;
 for(const auto entry:{std::pair<unsigned,const char*>{0x2b,"GAME"},{0x2c,"ETC"}}){
  const auto name=std::string("SPRANI_")+entry.second+"_CVT";
  if(!platform::pc_sprite_bank_load_animation(s.banks[entry.first],entry.first,inflate(root+"/Sprani/ani_"+name+".sz"),err)||!platform::pc_sprite_bank_load_xst(s.banks[entry.first],d,inflate(root+"/Sprite/spr_"+name+"_Exst.sz"),err))throw std::runtime_error(err);
  auto& a=s.banks[entry.first].animation;std::vector<platform::FrontendSpriteTiming> timings;
  for(unsigned i=0;i*4+4<a.size()&&u32(a.data()+i*4);++i){auto at=platform::pc_sprani_scene_root(s,(entry.first<<16)|i)-platform::PcSpraniAnimationBase(entry.first);short w,h;std::memcpy(&w,a.data()+at,2);std::memcpy(&h,a.data()+at+2,2);timings.push_back({f32(a.data()+at+8),f32(a.data()+at+12),float(w),float(h),f32(a.data()+at+4)});}
  if(!pool.bind_timing(entry.first,timings))throw std::runtime_error("timings");
 }
 platform::PcRenderGlobals globals;platform::PcFlushContext context{d,globals,{},{}};
 std::array<unsigned char,64*64> matrix_bytes{};driving::PcMatrixStack stack{driving::Bytes(matrix_bytes.data(),matrix_bytes.size()),0,0,64};
 for(unsigned bank:{0x2bu,0x2cu}){
  const auto& a=s.banks[bank].animation;
  for(unsigned scene=0;scene*4+4<a.size()&&u32(a.data()+scene*4);++scene){
   ++scenes;auto at=platform::pc_sprani_scene_root(s,(bank<<16)|scene)-platform::PcSpraniAnimationBase(bank);const float last=f32(a.data()+at+8)-1;
   for(unsigned sample=0;sample<9;++sample){
    pool.reset();const auto h=pool.create((bank<<16)|scene,0,0);pool.set_frame(h,int(last*sample/8));pool.create(0x2b000fu,0,0);
    s.cursor_956bf4=s.count_95b220=0;s.heads_956c00.fill(0);s.missing=0;s.fault=0;d.errors.clear();
    platform::pc_sprite_pool_display_428170(s,d,stack,pool);pieces+=s.count_95b220;
    platform::pc_2d_flush_42d710(s,context,d.sprite(),0,1,0);++frames;
    if(s.missing||!d.errors.empty()){
     ++failures;if(failures<16)std::fprintf(stderr,"FAIL bank=%x scene=%x frame=%.0f pc=%x addr=%x error=%s\n",bank,scene,last*sample/8,s.missing,s.fault,d.errors.empty()?"none":d.errors.back().c_str());
    }
   }
  }
 }
 std::printf("Retail sprite sequences: %u scenes, %u frames, %llu queued pieces, %u failures\n",scenes,frames,(unsigned long long)pieces,failures);
 if(!failures)check_bonus_carousel(root);
#if OR2_ENHANCEMENTS
 if(!failures)check_window_buttons(root);
#endif
 return failures?1:0;
}catch(const std::exception& e){std::fprintf(stderr,"Retail sprite exception: %s\n",e.what());return 2;}}
