// Shared Heart Attack panel anchoring and transient announcement viewport regression.
// No GPU, sound device, or game loop is started.
#include "platform/race_traffic.hpp"
#include "platform/race_hud_navi.hpp"
#include "platform/race_hud_runtime.hpp"
#include "platform/race_end_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/native_runtime.hpp"
#include "platform/pc_screen.hpp"
#include "platform/pc_sprite_2d.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "enhancements/hud_widescreen.hpp"
#include <array>
#include <map>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <cmath>
#include <memory>
#include <filesystem>
#include <zlib.h>
using namespace outrun;
namespace {
unsigned checks{},failures{};
void check(bool ok,const char* what){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",what);}}
struct Fixture {
 platform::PcRaceMemory m;std::array<unsigned char,64*64> stack_bytes{};driving::PcMatrixStack stack{driving::Bytes(stack_bytes.data(),stack_bytes.size()),0,0,64};platform::NaviPubGlobals globals;
 std::array<unsigned char,0x1000> a{},b{},k{},g{},camglobal{},camera{};
 std::array<unsigned char,0x2000> car{};std::array<unsigned char,platform::TrafficStackSize> scratch{};
 std::map<unsigned,std::array<float,16>> sprites;unsigned next=20;
 Fixture(){
  globals.map(m);m.map(0x5a9000,a.data(),a.size());m.map(0x5b0000,b.data(),b.size());m.map(0x628000,k.data(),k.size());
  m.map(0x799000,g.data(),g.size());m.map(0x79f000,camglobal.data(),camglobal.size());m.map(0x900000,car.data(),car.size());m.map(0x910000,camera.data(),camera.size());m.map(platform::TrafficStackBase,scratch.data(),scratch.size());
  m.put32(0x799d18,0x900000);m.put32(0x79f574,0x910000);
  for(auto p:{std::pair<unsigned,float>{0x62806c,1.f},{0x628138,5.f},{0x6281d4,64.f},{0x628088,1.f},{0x5b0068,.2f},{0x5b02a4,176.f},{0x5b029c,160.f},{0x5b02a0,80.f},{0x5b02b8,160.f},{0x5b02b4,.01f},{0x5b02ac,1.f},{0x5b02b0,1.f}})m.putf(p.first,p.second);
  m.put32(0x7f8b54,1);m.put32(0x7f8b58,2);m.put32(0x7f8b50,10);m.put32(0x7f8b4c,1);m.put16(0x7f8b5e,0xffff);m.putf(0x7f8b6c,176.f);m.putf(0x7f8b70,80.f);
  m.put32(0x7f19f8,1);m.put32(0x7f1a08,1);m.put32(0x7f1a1c,3);m.put32(0x7f1a24,1);m.put32(0x7f1a38,4);m.put32(0x7f8c70,1);m.putf(0x7f8bd0,10.f);m.putf(0x7f8bd4,4.f);
 }
 void run(unsigned pc){platform::PcRaceContext ctx{m,stack,[&](const platform::PcRaceCall& c){
  switch(c.pc){
  case 0x4287b0:{auto& mat=sprites[c.args[0]];for(unsigned i=0;i<16;++i)mat[i]=m.f32(c.args[1]+4*i);return 0u;}
  case 0x428320:case 0x428460:return next++;
  case 0x428880:return 1u;
  case 0x4285a0:case 0x428800:case 0x428940:case 0x428770:case 0x424940:return 0u;
  default:throw std::runtime_error("unexpected HUD test service");
  }},nullptr};platform::traffic_control_part(ctx,pc,0,0);}
 void bob(unsigned phase){m.put16(0x7f8bb4,10);m.put16(0x7f8bb8,phase);m.put16(0x7f8bba,1);run(0x460ad0);run(0x45fb80);}
};
float f32(const unsigned char* p){float f;std::memcpy(&f,p,4);return f;}
std::vector<unsigned char> inflate_file(const std::string& name){
 std::ifstream in(name,std::ios::binary);std::vector<unsigned char> packed((std::istreambuf_iterator<char>(in)),{}),bytes(32*1024*1024);uLongf n=bytes.size();
 if(uncompress(bytes.data(),&n,packed.data(),packed.size())!=Z_OK)throw std::runtime_error("retail .sz inflate failed: "+name);bytes.resize(n);return bytes;
}
}
int main(int argc,char** argv){try{
 {
  auto runtime=std::make_unique<platform::NativeRuntimeContext>();
  platform::native_race_hud(*runtime).sprite_projection_initialized=true;
  platform::PcRaceMemory memory;
  platform::native_race_hud_map_heart(*runtime,memory);
  runtime->race.manager.flag_84490c=1;
  check(memory.u8(0x84490c)==1,"Checkpoint announcement reads the race manager's live signal");
  memory.put8(0x84490c,0);
  check(runtime->race.manager.flag_84490c==0,"NAVI consumes the shared announcement signal");
  runtime->race.manager.flag_84490c=1;
  check(memory.u8(0x84490c)==1,"A later checkpoint re-arms the same announcement signal");
  std::array<unsigned char,64> mode{};
  memory.map(0x780240,mode.data(),mode.size());memory.put32(0x780258,1);memory.put32(0x780278,1);
  platform::FrontendSprites pool;pool.bind_timing(0x2c,std::vector<platform::FrontendSpriteTiming>(319,{241,60}));
  platform::NaviPubServices services;services.m=&memory;services.sprites=&pool;
  check(platform::navi_checkpoint_banner_4b9630(services),"Checkpoint arms the original banner timer");
  check(runtime->race.manager.flag_84490c==0&&memory.i16(0x8447f4)==180,"Checkpoint signal is consumed once");
  check(platform::navi_checkpoint_banner_4b9630(services),"Next display creates the original Extend Time scene");
  const auto count=[&]{return std::count_if(pool.instances().begin(),pool.instances().end(),[](const auto& s){return s.allocated&&s.token==0x2c00b2;});};
  check(count()==1,"Extend Time creates exactly one animation instance");
  for(unsigned i=0;i<10;++i)check(platform::navi_checkpoint_banner_4b9630(services),"Checkpoint banner advances");
  check(count()==1,"Additional displays never duplicate the banner");
  const auto timer=memory.i16(0x8447f4);memory.put8(0x780248,1);
  check(platform::navi_checkpoint_banner_4b9630(services)&&memory.i16(0x8447f4)==timer,"Pause preserves banner timing");
  memory.put8(0x780248,0);memory.put32(0x780278,0);
  check(platform::navi_checkpoint_banner_4b9630(services)&&memory.i16(0x8447f4)==timer,"120 Hz display-only frame preserves banner timing");
 }
 {
  auto runtime=std::make_unique<platform::NativeRuntimeContext>();
  auto& hud=platform::native_race_hud(*runtime);hud.sprite_projection_initialized=true;
  platform::PcRaceMemory display;platform::native_race_hud_map_heart(*runtime,display);
  display.put32(0x8447f8,1);
  check(platform::native_race_end_context_run(*runtime,[&](platform::PcRaceContext& context){
   platform::PcRaceCall call{};call.pc=0x4b8e20;context.service(call);
  }),"Race-end HUD visibility service completes");
  check(display.u32(0x8447f8)==0,"Race-end visibility immediately reaches the live HUD");
  for(unsigned enabled:{0u,1u}){
   check(platform::native_race_end_context_run(*runtime,[&](platform::PcRaceContext& context){
    platform::PcRaceCall call{};call.pc=0x4b8e30;call.argc=1;call.args[0]=enabled;context.service(call);
   }),"Race-end score visibility service completes");
   check(display.u32(0x8446ec)==enabled,"Score visibility has no detached HUD copy");
  }
  hud.gad.put32(0x836650,~0u);
  check(platform::native_race_end_context_run(*runtime,[&](platform::PcRaceContext& context){
   check(context.m.i32(0x836650)==-1,"TIME OVER display reads the GAD owner's live handle");
   context.m.put32(0x836650,123);
  }),"Race-end announcement memory completes");
  check(hud.gad.u32(0x836650)==123,"TIME OVER handle writes return to the same GAD owner");
  runtime->game_mode.game_variant=1;runtime->mode_state.current=16;
  runtime->event_state.slots[8].work_token=0x7804b0;
  driving::Bytes car(runtime->event_function36.car_select.car_799d18.data(),runtime->event_function36.car_select.car_799d18.size());
  car.put32(0,8);car.put32(0x68,0);
  runtime->game_mode.course_runtime.stage_key_635f2c=0;runtime->game_mode.course_runtime.stage_value_635f30=1;
  platform::native_race_area_memory(*runtime,nullptr,true);
  std::array<unsigned char,64*16> matrices{};
  driving::PcMatrixStack stack{driving::Bytes(matrices.data(),matrices.size()),0,0,16};
  check(platform::native_race_score(*runtime,stack,0x4f2b20,60),"Actual stage bonus producer completes through the traffic owner");
  check(display.u32(0x8447fc)>0,"Stage bonus score immediately reaches the HUD's score table");
  check(display.u32(0x8444cc)==4&&display.i32(0x8444d4)>0,"Stage bonus queues a live HUD message without a detached copy");
 }
 {Fixture f;std::array<unsigned char,0x230> pairs{};std::array<unsigned char,4> rotation{};
  f.m.map(0x800af8,pairs.data(),pairs.size());f.m.map(0x804384,rotation.data(),rotation.size());
  for(unsigned i=0;i<10;++i){f.m.put32(0x800af8+i*0x38,0x19a);f.m.put32(0x800afc+i*0x38,0x19a);}
  for(unsigned i=0;i<2;++i){const unsigned p=0x800af8+i*0x38;
   f.m.put32(p,9+i*2);f.m.put32(p+4,10+i*2);f.m.putf(p+8,float(i*20));f.m.putf(p+0x14,float(i*20+10));f.m.putf(p+0x2c,10.f);}
  const auto depth=f.stack.depth;
  for(unsigned state:{9u,3u,11u,9u}){
   f.m.put32(0x7f2428,state);std::vector<platform::PcVehicleDrawCall> draws;
   platform::PcRaceContext ctx{f.m,f.stack,[&](const platform::PcRaceCall& c){
    if(c.pc==0x45c440u)return state;throw std::runtime_error("unexpected pair display service");},&draws};
   platform::traffic_control_part(ctx,0x46ed20,0,0);
   unsigned ropes=0,hearts=0;for(const auto& draw:draws)if(draw.pc==0x405360u){ropes+=draw.args[0]==0x570038u;hearts+=draw.args[0]==0x57002fu;}
   check(ropes==(state==9?2u:0u)&&hearts==ropes,"Cut the line: exactly one rope and heart per live pair, only during its request");
   check(f.stack.depth==depth,"Heart Attack model display restores the matrix stack between requests");
  }
 }
 enhancements::set_hud_full_width(true);
 Fixture base;platform::g_pc_view_half_width=320.f;base.run(0x460ad0);
 Fixture wide;platform::g_pc_view_half_width=426.6666667f;wide.run(0x460ad0);
 check(std::fabs((wide.sprites[2][12]-base.sprites[2][12])-enhancements::hud_side())<.001f,"initial bubble has one wide margin");
 for(unsigned phase=0;phase<10;++phase){
  platform::g_pc_view_half_width=320.f;base.bob(phase);
  for(float half:{426.6666667f,568.8888889f,853.3333333f,320.f}){
   platform::g_pc_view_half_width=half;wide.bob(phase);const auto side=enhancements::hud_side();
   check(std::fabs((wide.sprites[2][12]-base.sprites[2][12])-side)<.002f,"bubble bob adds the screen margin once, including live aspect changes");
   check(std::fabs(wide.sprites[1][12]-wide.sprites[2][12])<.001f,"frame and mission icon remain joined");
   check(std::fabs(wide.sprites[4][12]-wide.sprites[2][12]-10.f)<.002f,"heart arc stays centred around the mission icon");
   check(wide.sprites[3][12]==base.sprites[3][12],"car-projected heart anchor does not inherit panel spacing");
   check(wide.m.f32(0x7f8bbc)==base.m.f32(0x7f8bbc),"logical heart anchor stays independent of screen aspect");
  }
 }
 platform::g_pc_view_half_width=426.6666667f;
 check(enhancements::hud_announcement_clip(0x2b0040)&&!enhancements::hud_announcement_clip(0x2c0030)&&!enhancements::hud_announcement_clip(0x2b0020),"only transient centred announcements keep their authored viewport");
 std::array<unsigned char,64> matrix{};float id[16]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};std::memcpy(matrix.data(),id,64);
 std::array<float,4> rect{600,200,700,240},uv{0,1,1,0};
 check(enhancements::hud_clip_authored_quad(matrix,rect,uv)&&rect[2]==640.f&&std::fabs(uv[2]-.4f)<.0001f,"partial off-canvas banner clips geometry and UV together");
 rect={650,200,700,240};uv={0,1,1,0};check(!enhancements::hud_clip_authored_quad(matrix,rect,uv),"hidden animation copies outside the authored canvas stay hidden");
 if(argc>=2){
  platform::PcSoftD3D9Device device(640,480);platform::PcSprite2dState state;std::string error;
  check(platform::pc_sprite_bank_load_animation(state.banks[0x2b],0x2b,inflate_file(std::string(argv[1])+"/Sprani/ani_SPRANI_GAME_CVT.sz"),error),"retail announcement animations load");
  check(platform::pc_sprite_bank_load_xst(state.banks[0x2b],device,inflate_file(std::string(argv[1])+"/Sprite/spr_SPRANI_GAME_CVT_Exst.sz"),error),"retail announcement textures load");
  platform::FrontendSprites pool;pool.bind_timing(0x2b,std::vector<platform::FrontendSpriteTiming>(128,{240,60}));std::array<unsigned char,64*64> stack_bytes{};driving::PcMatrixStack stack{driving::Bytes(stack_bytes.data(),stack_bytes.size()),0,0,64};
  unsigned trimmed=0;
  for(unsigned scene:{0x40u,0x41u,0x42u,0x4du,0x4fu,0x50u,0x51u,0x5bu})for(unsigned frame=0;frame<180;frame+=3){
   pool.reset();const auto h=pool.create(0x2b0000u|scene,0,0);pool.set_frame(h,float(frame));
   state.cursor_956bf4=state.count_95b220=0;state.heads_956c00.fill(0);platform::pc_sprite_pool_display_428170(state,device,stack,pool);
   check(!state.missing,"retail transient sprite executes its actual pool path");
   for(unsigned n=0;n<state.count_95b220;++n){const auto* p=state.nodes.data()+n*platform::Pc2dNodeBytes+0x58;float m[16];std::memcpy(m,p+0x14,64);if(m[1]!=0||m[4]!=0)continue;
    for(unsigned v=0;v<4;++v){const float x=f32(p+0x54+v*12)*m[0]+m[12],y=f32(p+0x58+v*12)*m[5]+m[13];
     check(x>=-.01f&&x<=640.01f&&y>=-.01f&&y<=480.01f,"retail Special Request pieces remain inside their authored viewport");}
   }
   trimmed+=state.count_95b220;
  }
  std::printf("retail announcement frames: 480, queued pieces %u\n",trimmed);
  check(platform::pc_sprite_bank_load_animation(state.banks[0x2c],0x2c,inflate_file(std::string(argv[1])+"/Sprani/ani_SPRANI_ETC_CVT.sz"),error),"retail Extend Time animation loads");
  check(platform::pc_sprite_bank_load_xst(state.banks[0x2c],device,inflate_file(std::string(argv[1])+"/Sprite/spr_SPRANI_ETC_CVT_Exst.sz"),error),"retail Extend Time artwork loads");
  pool.reset();pool.bind_timing(0x2c,std::vector<platform::FrontendSpriteTiming>(319,{241,60}));
  const auto banner=pool.create(0x2c00b2,6,3,0,240,true);
  platform::PcRenderGlobals globals;platform::PcFlushContext flush{device,globals,{},{}};
  state.sprite_95b218=true;state.screen_740c94=state.screen_740c98=1.f;
  unsigned visible=0,hidden=0,transitions=0;bool previous=false;
  for(unsigned frame=0;frame<180;frame+=3){
   pool.set_frame(banner,frame);device.clear(0xff203040u,1.f);
   state.cursor_956bf4=state.count_95b220=0;state.heads_956c00.fill(0);
   platform::pc_sprite_pool_display_428170(state,device,stack,pool);
   platform::pc_2d_flush_42d710(state,flush,device.sprite(),0,21,0);
   check(!state.missing&&device.errors.empty(),"Extend Time renders through the native sprite pipeline");
   bool ink=false;const auto& rgba=device.rgba();
   for(unsigned y=120;y<200&&!ink;++y)for(unsigned x=150;x<500;++x){const auto p=(y*640+x)*4;ink|=rgba[p]!=0x20||rgba[p+1]!=0x30||rgba[p+2]!=0x40;}
   if(frame&&ink!=previous)++transitions;previous=ink;
   if(ink)++visible;else ++hidden;
   if(argc==3&&((ink&&visible==1)||(!ink&&hidden==1))){
    std::filesystem::create_directories(argv[2]);
    check(device.write_png((std::filesystem::path(argv[2])/(ink?"extend-time-visible.png":"extend-time-hidden.png")).string()),"Export checkpoint banner inspection image");
   }
  }
  check(visible>0&&hidden>0,"Original Extend Time artwork alternates visible and hidden frames");
  check(transitions>=4,"Extend Time flashes repeatedly, rather than only entering and leaving the screen");
  std::printf("Extend Time: %u visible samples, %u hidden samples, %u visibility transitions\n",visible,hidden,transitions);
 }
 enhancements::set_hud_full_width(false);platform::g_pc_view_half_width=320.f;
 std::printf("HUD mission: %u checks, %u failures\n",checks,failures);return failures?1:0;
}catch(const std::exception& e){std::fprintf(stderr,"HUD mission exception: %s\n",e.what());return 2;}}
