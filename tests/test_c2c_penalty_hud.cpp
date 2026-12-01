// Exercise the C2C counter and actual UI resource services, rather than mock
// coordinates: a lost-score alert belongs to the bottom-right passenger panel.
#include "platform/race_requests.hpp"
#include "platform/frontend_ui_resources.hpp"
#include "platform/pc_screen.hpp"
#include "enhancements/hud_widescreen.hpp"
#include <array>
#include <cmath>
#include <cstdio>
#include <stdexcept>
using namespace outrun;
namespace {
unsigned checks{},failures{};
void check(bool ok,const char* text){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",text);}}
}
int main(){try{
 enhancements::set_hud_full_width(true);
 for(float half:{320.f,426.6666667f,568.8888889f,853.3333333f,320.f}){
  platform::g_pc_view_half_width=half;
  platform::PcRaceMemory memory;std::array<unsigned char,0x7800> manager{};memory.map(0x7f9460,manager.data(),manager.size());
  std::array<unsigned char,64*16> matrices{};driving::PcMatrixStack stack{driving::Bytes(matrices.data(),matrices.size()),0,0,16};
  platform::FrontendSprites pool;pool.bind_timing(0x2b,std::vector<platform::FrontendSpriteTiming>(128,{240,60}));platform::FrontendUiResources ui{pool};
  const auto resource=0x7f9460u+0x6188u;unsigned result{};
  check(ui.call(0x465160,memory.bytes(resource,0xa0),nullptr,0,result),"Penalty UI resource initializes");
  platform::PcRaceContext context{memory,stack,[&](const platform::PcRaceCall& call){
   if(call.pc==0x424940)return 0u;
   unsigned result{};if(!ui.call(call.pc,memory.bytes(call.ecx,0xa0),call.args.data(),call.pc==0x465860?11u:call.argc,result))throw std::runtime_error("unexpected penalty UI service");return result;
  },nullptr};
  memory.put32(0x7f9460+0x5804,30);memory.put32(0x7f9460+0x5800,100);memory.put32(0x7f9460+0x3a24,100);
  platform::PcRaceCall call{};call.pc=0x4fee30;call.ecx=0x7f9460;
  check(platform::race_requests_native(context,call,result),"Actual C2C score counter executes");
  const auto* sprite=pool.get(memory.u32(resource+8));
  check(sprite&&sprite->allocated&&sprite->token==0x2b000e,"A score loss creates its broken-heart alert");
  if(sprite){
   check(std::fabs(sprite->matrix[12]-(150.f+enhancements::hud_side()))<.001f,"Broken-heart alert follows the right passenger panel at every aspect ratio");
   check(sprite->matrix[13]==180.f,"Penalty alert retains the authored vertical placement");
  }
  check(enhancements::hud_sides()==enhancements::HudSides::Off,"Panel scope does not leak to the projected car heart");
 }
 enhancements::set_hud_full_width(false);platform::g_pc_view_half_width=320;
 std::printf("C2C penalty HUD: %u checks, %u failures\n",checks,failures);return failures?1:0;
}catch(const std::exception& e){std::fprintf(stderr,"C2C penalty exception: %s\n",e.what());return 2;}}
