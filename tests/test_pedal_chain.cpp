// Follow the production input path, including DirectInput aggregation before
// 453BB0. Sweeping steering with held throttle must not arm RearGripCtrl.
#include "input/dual_sense.hpp"
#include "platform/native_runtime.hpp"
#include "platform/pc_input_devices.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/pad_layout.hpp"
#include <cstring>
#include <cstdio>
#include <memory>
#include <stdexcept>
using namespace outrun;
int main(){try{
 unsigned checks=0;
 auto owner=std::make_unique<platform::NativeRuntimeContext>();auto& c=*owner;
 c.mode_state.current=16;c.game_mode.game_variant=5;
 if(!platform::native_pc_input_create_403de0(c))throw std::runtime_error("input devices failed to initialize");
 platform::native_pc_input_profile_4040f0(c);
 ps5::DualSenseInput adapter;ps5::PadSample pad;pad.connected=true;pad.r2=255;
 std::array<std::uint8_t,0x1100> event{},work{};
 driving::Bytes e(event.data(),event.size()),w(work.data(),work.size()),p(nullptr,0);
 // RearGripCtrl parameters extend beyond a car event.
 std::array<std::uint8_t,0x2000> parameter_storage{};p=driving::Bytes(parameter_storage.data(),parameter_storage.size());
 e.put32(0x1f4,200);e.put16(0x4e,0x2000);
 for(bool bypass:{false,true})for(bool face:{false,true}){
  enhancements::set_tweak(enhancements::Tweak::SteeringCurveBypass,bypass);
  pad.buttons=face?ps5::Cross:0;pad.r2=face?0:255;
  for(unsigned frame=0;frame<1024;++frame){
   pad.left_x=frame%256;auto sample=adapter.update(pad,16);
   platform::native_pc_input_set_pad(c,sample.pc_pad);platform::PcInputDevice device{};
   if(!platform::native_pc_input_update_406fa0(c,device))throw std::runtime_error("real PC input aggregation failed");
   const auto* record=platform::native_pc_input_record(c);
   const bool keyboard=driving::Bytes(const_cast<std::uint8_t*>(record),0x1d4).u32(0x1d0)==0;
   platform::race_input_update_453bb0(c,device,keyboard);
   const auto& analog=c.race.car_world.analog_7d6810;
   if(analog.current[1]!=255||analog.current[2]!=0){
    std::fprintf(stderr,"pedals at steer=%u keyboard=%d bypass=%d face=%d: accel=%d brake=%d previous=%d/%d\n",pad.left_x,keyboard,bypass,face,analog.current[1],analog.current[2],analog.previous[1],analog.previous[2]);
    throw std::runtime_error("steering must not change held accelerator or inactive brake");
   }
   e.put16(0x202,std::uint16_t(analog.current[0]*256));
   driving::rear_grip_ctrl(e,w,p,{analog.current[1],analog.current[2],analog.previous[1],analog.previous[2]});
   if(e.i8(0xd36)!=0)throw std::runtime_error("steady throttle with steering falsely armed the drift timer");
   ++checks;
  }
 }
 // The factory profile binds the raw face buttons and keeps partial trigger travel.
 auto check_pad=[&](const platform::PcDirectInputPad& input,unsigned accel,unsigned brake,unsigned bits){
  platform::native_pc_input_set_pad(c,input);
  platform::PcInputDevice device{};
  if(!platform::native_pc_input_update_406fa0(c,device)||
     device.axes_94[0x0d]!=accel||device.axes_94[0x0c]!=brake||
     (device.buttons_04&0x301eu)!=bits)
   throw std::runtime_error("pad profile produced the wrong actions");
 };
 platform::PcDirectInputPad raw{};
 raw.axes[platform::PcPadRightTriggerAxis]=platform::pc_pad_trigger_axis(96);
 raw.axes[platform::PcPadLeftTriggerAxis]=platform::pc_pad_trigger_axis(80);
 check_pad(raw,96,80,0x3000);
 raw.buttons[0]=0x80;raw.buttons[2]=0x80;
 check_pad(raw,255,255,0x3000);
 raw={};raw.buttons[1]=raw.buttons[3]=0x80;
 check_pad(raw,0,0,0x18);
 raw={};raw.buttons[4]=raw.buttons[5]=0x80;
 check_pad(raw,0,0,0x6);
 raw={};raw.race_keyboard_buttons=0x2010;
 check_pad(raw,255,0,0x2010);
 enhancements::pad_layout_set_nintendo(true);
 if(!platform::native_pc_input_profile_4040f0(c))throw std::runtime_error("Switch defaults failed to load");
 raw={};raw.buttons[1]=0x80;
 check_pad(raw,255,0,0x2000);
 raw={};raw.buttons[3]=0x80;
 check_pad(raw,0,255,0x1000);
 raw={};raw.buttons[0]=raw.buttons[2]=0x80;
 check_pad(raw,0,0,0x18);
 enhancements::pad_layout_set_nintendo(false);
 if(!platform::native_pc_input_profile_4040f0(c))throw std::runtime_error("pad defaults failed to reload");

 // Positive control through the same production chain: a real brake edge
 // while throttle is released must arm the timer, so the test cannot pass
 // merely because the controller or RearGripCtrl was disconnected.
 pad.buttons=0;pad.r2=0;pad.l2=255;pad.left_x=255;e.put8(0xd36,0);
 auto sample=adapter.update(pad,16);platform::native_pc_input_set_pad(c,sample.pc_pad);
 platform::PcInputDevice device{};
 if(!platform::native_pc_input_update_406fa0(c,device))throw std::runtime_error("positive control input failed");
 const auto* record=platform::native_pc_input_record(c);
 const bool keyboard=driving::Bytes(const_cast<std::uint8_t*>(record),0x1d4).u32(0x1d0)==0;
 platform::race_input_update_453bb0(c,device,keyboard);
 const auto& analog=c.race.car_world.analog_7d6810;
 driving::rear_grip_ctrl(e,w,p,{analog.current[1],analog.current[2],analog.previous[1],analog.previous[2]});
 if(analog.current[1]!=0||analog.current[2]<=10||e.i8(0xd36)<=0)
  throw std::runtime_error("real braking did not arm the drift timer in the positive control");
 // A saved profile can swap the face buttons and disable either trigger.
 auto& common=c.event_function36.frontend_profiles.common;
 auto* saved=common.data()+(0x7c211cu-0x7b17f8u);
 saved[0]=1;
 std::memcpy(saved+4,"OR2006SWITCHPAD1",16);
 const std::uint32_t saved_axes[]{8,8,8,0,4,1,3};
 const std::uint32_t saved_buttons[]{5,4,1,3,7,9,0,2,12,13,14,15,7,6,8,9};
 std::memcpy(saved+0x14,saved_axes,sizeof saved_axes);
 std::memcpy(saved+0x30,saved_buttons,sizeof saved_buttons);
 if(!platform::native_pc_input_profile_4040f0(c))throw std::runtime_error("saved pad profile failed to load");
 raw={};raw.buttons[0]=0x80;raw.axes[platform::PcPadRightTriggerAxis]=32767;
 check_pad(raw,0,255,0x1000);
 raw={};raw.buttons[2]=0x80;
 check_pad(raw,255,0,0x2000);
 enhancements::set_tweak(enhancements::Tweak::SteeringCurveBypass,false);
 std::printf("Full pedal/steering chain: %u frames passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Pedal chain: %s\n",e.what());return 1;}}
