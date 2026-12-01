#include "platform_api.hpp"
#include "platform/game_folder.hpp"   // pc/, arcade/, cache/, savegame/
#include "enhancements/vibration.hpp"
#include "native_window.hpp"
#include "platform/retail_asset_store.hpp"
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Gaming.Input.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <thread>
namespace {
namespace wgi=winrt::Windows::Gaming::Input;
bool running=true;
std::string retail_root;
// -1..1 (y up) to the DualSense byte (0..255, 128 centre, y down).
std::uint8_t axis(double v,bool invert){v=std::clamp(invert?-v:v,-1.0,1.0);return std::uint8_t(std::clamp<long>(std::lround(128.0+v*(v<0?128.0:127.0)),0,255));}
// The first connected gamepad, in the shared DualSense layout (src/input/dual_sense.hpp).
void read_pad(outrun::ps5::PadSample& sample){
    using namespace outrun::ps5;
    sample=PadSample{};
    const auto pads=wgi::Gamepad::Gamepads();
    if(pads.Size()==0)return;
    const auto r=pads.GetAt(0).GetCurrentReading();
    sample.connected=true;
    sample.left_x=axis(r.LeftThumbstickX,false);sample.left_y=axis(r.LeftThumbstickY,true);
    sample.right_x=axis(r.RightThumbstickX,false);sample.right_y=axis(r.RightThumbstickY,true);
    sample.l2=std::uint8_t(std::lround(std::clamp(r.LeftTrigger,0.0,1.0)*255));sample.r2=std::uint8_t(std::lround(std::clamp(r.RightTrigger,0.0,1.0)*255));
    using B=wgi::GamepadButtons;
    const struct {B raw;std::uint32_t logical;} mapping[]{
        {B::A,Cross},{B::B,Circle},{B::X,Square},{B::Y,Triangle},{B::Menu,Options},{B::View,Share},
        {B::LeftShoulder,L1},{B::RightShoulder,R1},{B::DPadLeft,Left},{B::DPadRight,Right},{B::DPadUp,Up},{B::DPadDown,Down},
        {B::LeftThumbstick,StickL},{B::RightThumbstick,StickR}};
    for(auto m:mapping)if((r.Buttons&m.raw)==m.raw)sample.buttons|=m.logical;
    if(sample.l2>127)sample.buttons|=L2;if(sample.r2>127)sample.buttons|=R2;
}
bool writable(const std::string& folder){
    const auto probe=folder+"/.or2-write-test";
    std::FILE* f=std::fopen(probe.c_str(),"wb");if(!f)return false;std::fclose(f);std::remove(probe.c_str());return true;
}
}
bool application_initialize(std::string&){
    running=true;
    outrun::enhancements::set_vibration_output([](float low,float high){   // enhancements/vibration.hpp
        const auto pads=wgi::Gamepad::Gamepads();if(pads.Size()==0)return;
        wgi::GamepadVibration v{};v.LeftMotor=low;v.RightMotor=high;pads.GetAt(0).Vibration(v);});
    // HD frames: the same motor speeds plus the impulse triggers (One / Series pads) from the
    // frame's cue: impacts, gravel, scrapes, gear changes (enhancements::hd_trigger_rumble).
    outrun::enhancements::set_hd_vibration_output([](const outrun::enhancements::HdVibration& hd){
        const auto pads=wgi::Gamepad::Gamepads();if(pads.Size()==0)return;
        const auto t=outrun::enhancements::hd_trigger_rumble(hd);
        wgi::GamepadVibration v{};v.LeftMotor=hd.left.amp_low;v.RightMotor=hd.right.amp_high;v.LeftTrigger=t.left;v.RightTrigger=t.right;
        pads.GetAt(0).Vibration(v);});
    return true;
}
void application_shutdown(){outrun::enhancements::vibration_stop();outrun::enhancements::set_hd_vibration_output({});outrun::enhancements::set_vibration_output({});running=false;}
bool application_running(){return running;}
void platform_sleep_ns(s64 ns){if(ns>0)std::this_thread::sleep_for(std::chrono::nanoseconds(ns));else std::this_thread::yield();}
// The game folder is the home: the original data is read there and the
// cache, saves, options and logs are written there, as the PC executable
// does in its installation folder. PC build: the executable's folder (it is
// copied into the Steam game folder). Xbox: the package folder is read-only, so
// the application's own writable folder, LocalState\OutRun2006. The game never
// reads or writes outside it (no other drive, no parent folder).
std::string application_home(int,char**){
    const auto local=outrun::xbox_runtime::local_state_folder();   // empty on the PC test build
    const std::string folder=local.empty()?outrun::xbox_runtime::launch_folder():local+"/OutRun2006";
    // The Steam game in pc/ (or at the folder's root in older installs; platform/game_folder.hpp).
    retail_root=outrun::platform::game_data_folder(folder);
    if(retail_root.empty())throw std::runtime_error("OutRun 2006 game files not found in "+folder+"/pc");
    if(!writable(folder))throw std::runtime_error("the game folder is read-only: "+folder);
    (void)outrun::platform::save_folder(folder);
    return folder;
}
std::string application_retail_root(){return retail_root;}
// stdout goes to runtime.log in the game folder (window_*.cpp); no text console.
void consoleInit(void*){}void consoleUpdate(void*){std::fflush(stdout);}void consoleExit(void*){std::fflush(stdout);}
void padConfigureInput(int,u64){}void padInitializeDefault(PadState* p){*p=PadState{};}
void padUpdate(PadState* p){
    if(!outrun::xbox_runtime::pump_window_events())running=false;
    read_pad(p->sample);
    const auto held=p->sample.connected?p->sample.buttons:0u;p->down=held&~p->previous;p->up=p->previous&~held;p->previous=held;
}
bool padIsConnected(const PadState* p){return p->sample.connected;}
u64 padGetButtons(const PadState* p){return p->sample.buttons;}u64 padGetButtonsDown(const PadState* p){return p->down;}u64 padGetButtonsUp(const PadState* p){return p->up;}
HidAnalogStickState padGetStickPos(const PadState* p,unsigned stick){
    const auto x=stick?p->sample.right_x:p->sample.left_x,y=stick?p->sample.right_y:p->sample.left_y;
    return {(int(x)-128)*256,-(int(y)-128)*256};
}
