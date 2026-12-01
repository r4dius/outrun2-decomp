#include "platform_api.hpp"
#include "platform/game_folder.hpp"   // pc/, arcade/, cache/, savegame/
#include "enhancements/vibration.hpp"
#include "enhancements/dualsense_win32.hpp"
#include "native_window.hpp"
#include "dualsense_input.hpp"
#include "platform/retail_asset_store.hpp"
#include <windows.h>
#include <xinput.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Gaming.Input.h>
#pragma comment(lib,"windowsapp.lib")
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>
namespace {
bool running=true;
std::string retail_root;
DWORD pad_user=XUSER_MAX_COUNT;   // the XInput user read_pad read last (its motors vibrate)
outrun::windows_runtime::DualSenseHidInput dualsense_pad;   // a DualSense without Steam Input (no XInput pad); stops at exit
// XInput thumb (-32768..32767, y up) to the DualSense byte (0..255, 128 centre, y down).
std::uint8_t axis(int v,bool invert){if(invert)v=-v-1;return std::uint8_t(std::clamp(v<0?128+v*128/32768:128+v*127/32767,0,255));}
// The first connected XInput pad, then the keyboard, in the shared DualSense
// layout (src/input/dual_sense.hpp). Same keys as the macOS port.
void read_pad(outrun::ps5::PadSample& sample){
    using namespace outrun::ps5;
    sample=PadSample{};
    sample.left_x=sample.left_y=sample.right_x=sample.right_y=128;
    if(!outrun::windows_runtime::window_active())return;   // (scripted checks: script_pad)
    for(DWORD user=0;user<XUSER_MAX_COUNT;++user){
        XINPUT_STATE s{};if(XInputGetState(user,&s)!=ERROR_SUCCESS)continue;
        const auto& g=s.Gamepad;sample.connected=true;pad_user=user;
        sample.left_x=axis(g.sThumbLX,false);sample.left_y=axis(g.sThumbLY,true);
        sample.right_x=axis(g.sThumbRX,false);sample.right_y=axis(g.sThumbRY,true);
        sample.l2=g.bLeftTrigger;sample.r2=g.bRightTrigger;
        const struct {WORD raw;std::uint32_t logical;} mapping[]{
            {XINPUT_GAMEPAD_A,Cross},{XINPUT_GAMEPAD_B,Circle},{XINPUT_GAMEPAD_X,Square},{XINPUT_GAMEPAD_Y,Triangle},
            {XINPUT_GAMEPAD_START,Options},{XINPUT_GAMEPAD_BACK,Share},{XINPUT_GAMEPAD_LEFT_SHOULDER,L1},{XINPUT_GAMEPAD_RIGHT_SHOULDER,R1},
            {XINPUT_GAMEPAD_DPAD_LEFT,Left},{XINPUT_GAMEPAD_DPAD_RIGHT,Right},{XINPUT_GAMEPAD_DPAD_UP,Up},{XINPUT_GAMEPAD_DPAD_DOWN,Down},
            {XINPUT_GAMEPAD_LEFT_THUMB,StickL},{XINPUT_GAMEPAD_RIGHT_THUMB,StickR}};
        for(auto m:mapping)if(g.wButtons&m.raw)sample.buttons|=m.logical;
        break;
    }
    if(!sample.connected&&dualsense_pad.read(sample))pad_user=XUSER_MAX_COUNT;
    // The game keys of the keyboard are read by the game itself through the original key
    // tables (read_keyboard below). F3, which neither key table uses, is the port's overlay switch (Share = Minus).
    if(GetAsyncKeyState(VK_F3)&0x8000){sample.buttons|=Share;sample.connected=true;}
    if(sample.l2>127)sample.buttons|=L2;if(sample.r2>127)sample.buttons|=R2;
}
// Development checks (as the PS5 host build): OR2_HOST_SCRIPT / OR2_HOST_HOLD
// = "frame[-last]:BUTTON[+BUTTON],..." press buttons on given input frames,
// OR2_HOST_FRAMES=N quits after N frames. Nothing is read without them. RSL / RSR / RSU / RSD push
// the right stick fully left / right / up / down, LSL / LSR the left stick (steering) left / right
// (script-only bits, never a button).
unsigned input_frame=0;
constexpr std::uint32_t ScriptLsl=1u<<26,ScriptLsr=1u<<27,ScriptRsl=1u<<28,ScriptRsr=1u<<29,ScriptRsu=1u<<30,ScriptRsd=1u<<31;
const char* env(const char* name){const auto* p=std::getenv(name);return p&&*p?p:nullptr;}
std::uint32_t parse_buttons(const std::string& text){
    using namespace outrun::ps5;
    const struct {const char* name;std::uint32_t bit;} buttons[]{
        {"A",Cross},{"B",Circle},{"X",Square},{"Y",Triangle},{"L",L1},{"R",R1},{"ZL",L2},{"ZR",R2},
        {"PLUS",Options},{"MINUS",Share},{"LS",StickL},{"RS",StickR},{"LEFT",Left},{"RIGHT",Right},{"UP",Up},{"DOWN",Down},
        {"RSL",ScriptRsl},{"RSR",ScriptRsr},{"RSU",ScriptRsu},{"RSD",ScriptRsd},{"LSL",ScriptLsl},{"LSR",ScriptLsr}};
    std::uint32_t value=0;std::size_t p=0;
    while(p<text.size()){auto e=text.find('+',p);if(e==std::string::npos)e=text.size();const auto name=text.substr(p,e-p);
        for(auto b:buttons)if(name==b.name)value|=b.bit;p=e+1;}
    return value;
}
std::uint32_t script_buttons(const char* name,unsigned frame){
    const auto* value=env(name);if(!value)return 0;const std::string text(value);std::size_t p=0;std::uint32_t bits=0;
    while(p<text.size()){auto e=text.find(',',p);if(e==std::string::npos)e=text.size();auto item=text.substr(p,e-p);auto c=item.find(':');
        if(c!=std::string::npos){auto range=item.substr(0,c);auto dash=range.find('-');const auto a=std::strtoul(range.c_str(),nullptr,10);
            const auto b=dash==std::string::npos?a:std::strtoul(range.c_str()+dash+1,nullptr,10);
            if(frame>=a&&frame<=b)bits|=parse_buttons(item.substr(c+1));}p=e+1;}
    return bits;
}
void script_pad(outrun::ps5::PadSample& sample){
    using namespace outrun::ps5;
    const unsigned frame=input_frame++;
    if(!env("OR2_HOST_SCRIPT")&&!env("OR2_HOST_HOLD")&&!env("OR2_HOST_FRAMES"))return;
    sample.connected=true;sample.buttons|=script_buttons("OR2_HOST_SCRIPT",frame)|script_buttons("OR2_HOST_HOLD",frame);
    if(sample.buttons&ScriptRsl)sample.right_x=0;if(sample.buttons&ScriptRsr)sample.right_x=255;
    if(sample.buttons&ScriptRsu)sample.right_y=0;if(sample.buttons&ScriptRsd)sample.right_y=255;
    if(sample.buttons&ScriptLsl)sample.left_x=0;if(sample.buttons&ScriptLsr)sample.left_x=255;
    sample.buttons&=~(ScriptLsl|ScriptLsr|ScriptRsl|ScriptRsr|ScriptRsu|ScriptRsd);
    if(sample.buttons&R2)sample.r2=255;if(sample.buttons&L2)sample.l2=255;
    if(const auto* last=env("OR2_HOST_FRAMES"))if(frame>=std::strtoul(last,nullptr,10))running=false;
}
}
// The keyboard as DirectInput's GetDeviceState gives it to 403800: 256 DIK scan codes
// (extended keys +0x80), bit 7 down. Alt+Enter is the full-screen switch, not a game key.
void read_keyboard(std::array<std::uint8_t,256>& keys){
    keys.fill(0);
    if(outrun::windows_runtime::window_active()){
        for(unsigned dik=1;dik<256u;++dik){
            const UINT vk=MapVirtualKeyA((dik&0x7fu)|((dik&0x80u)?0xe000u:0u),MAPVK_VSC_TO_VK_EX);
            if(vk&&(GetAsyncKeyState(int(vk))&0x8000))keys[dik]=0x80u;
        }
        if(GetAsyncKeyState(VK_MENU)&0x8000)keys[0x1c]=0;
    }
    // Development: OR2_HOST_KEYS="frame[-last]:DIK[+DIK],..." (hex scan codes, 1c = Enter)
    // presses keys on given keyboard reads, for scripted checks of the keyboard path.
    static unsigned read=0;const unsigned frame=read++;
    if(const char* script=env("OR2_HOST_KEYS")){const std::string text(script);std::size_t at=0;
        while(at<text.size()){auto end=text.find(',',at);if(end==std::string::npos)end=text.size();const auto item=text.substr(at,end-at);at=end+1;
            const auto colon=item.find(':');if(colon==std::string::npos)continue;
            const auto range=item.substr(0,colon);const auto dash=range.find('-');
            const auto first=std::strtoul(range.c_str(),nullptr,10),last=dash==std::string::npos?first:std::strtoul(range.c_str()+dash+1,nullptr,10);
            if(frame<first||frame>last)continue;
            for(std::size_t p=colon+1;p<item.size();){auto plus=item.find('+',p);if(plus==std::string::npos)plus=item.size();
                keys[std::strtoul(item.substr(p,plus-p).c_str(),nullptr,16)&0xffu]=0x80u;p=plus+1;}}}
}
namespace {
// Windows.Gaming.Input for the vibration of Xbox One / Series pads: the impulse triggers XInput
// cannot reach (enhancements::hd_trigger_rumble, as the Xbox port) with the same motor speeds.
// The pad list is read once a second; without a WGI pad (or without the window's focus) the
// XInput motors stay in use. A linked DualSense keeps its HID haptics first.
struct WgiVibration {
    std::mutex mutex;std::condition_variable wake;std::thread worker;
    std::atomic<bool> available{false};bool running{},pending{};
    outrun::enhancements::HdVibration latest{};
    ~WgiVibration(){stop();}
    void start(){
        if(worker.joinable())return;
        {std::lock_guard<std::mutex> lock(mutex);running=true;pending=false;}
        worker=std::thread([this]{loop();});
    }
    void stop(){
        {std::lock_guard<std::mutex> lock(mutex);running=false;}
        wake.notify_one();if(worker.joinable())worker.join();available=false;
    }
    bool present(){return available.load(std::memory_order_acquire)&&outrun::windows_runtime::window_active();}
    void send(const outrun::enhancements::HdVibration& hd){
        {std::lock_guard<std::mutex> lock(mutex);latest=hd;pending=true;}
        wake.notify_one();
    }
    void loop(){
        // R104: activation, enumeration, vibration and COM release all belong to this worker.
        // The game thread only reads availability or replaces one pending motor command.
        try{winrt::init_apartment(winrt::apartment_type::multi_threaded);}catch(...){return;}
        {
            winrt::Windows::Gaming::Input::Gamepad pad{nullptr};
            auto next=std::chrono::steady_clock::now();
            bool first=true;
            for(;;){
                outrun::enhancements::HdVibration hd{};bool send_now=false;
                {std::unique_lock<std::mutex> lock(mutex);
                    wake.wait_until(lock,next,[this]{return !running||pending;});
                    if(!running)break;
                    send_now=pending;pending=false;hd=latest;
                }
                const auto now=std::chrono::steady_clock::now();
                if(now>=next){
                    const auto begin=now;
                    try{const auto pads=winrt::Windows::Gaming::Input::Gamepad::Gamepads();pad=pads.Size()?pads.GetAt(0):nullptr;}catch(...){pad=nullptr;}
                    available.store(pad!=nullptr,std::memory_order_release);
                    next=std::chrono::steady_clock::now()+std::chrono::seconds(1);
                    if(first&&std::getenv("OR2_WGI_TRACE"))std::fprintf(stdout,"[wgi] activation/enumeration on worker %lu in %.3f ms; pad %u\n",
                        GetCurrentThreadId(),std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count(),unsigned(pad!=nullptr));
                    first=false;
                }
                if(send_now&&pad){
                    const auto t=outrun::enhancements::hd_trigger_rumble(hd);
                    winrt::Windows::Gaming::Input::GamepadVibration v{};
                    v.LeftMotor=hd.left.amp_low;v.RightMotor=hd.right.amp_high;v.LeftTrigger=t.left;v.RightTrigger=t.right;
                    try{pad.Vibration(v);}catch(...){pad=nullptr;available=false;}
                }
            }
            if(pad)try{pad.Vibration(winrt::Windows::Gaming::Input::GamepadVibration{});}catch(...){}
            available=false;
        }   // release the WinRT pad before its apartment
        winrt::uninit_apartment();
    }
} wgi_vibration;
bool writable(const std::string& folder){
    const auto probe=folder+"/.or2-write-test";
    std::FILE* f=std::fopen(probe.c_str(),"wb");if(!f)return false;std::fclose(f);std::remove(probe.c_str());return true;
}
}
bool application_initialize(std::string&){
    running=true;
    wgi_vibration.start();
    outrun::enhancements::set_vibration_output([](float low,float high){   // enhancements/vibration.hpp
        if(pad_user>=XUSER_MAX_COUNT)return;
        XINPUT_VIBRATION v{WORD(low*65535.f),WORD(high*65535.f)};XInputSetState(pad_user,&v);});
    // HD frames: a linked DualSense's actuators, else a WGI pad's motors + impulse triggers, else XInput.
    outrun::enhancements::dualsense::win32_hd_start([](const outrun::enhancements::HdVibration& v){wgi_vibration.send(v);},
                                                    []{return wgi_vibration.present();});
    return true;
}
void application_shutdown(){outrun::enhancements::dualsense::win32_hd_stop();wgi_vibration.stop();outrun::enhancements::vibration_stop();outrun::enhancements::set_vibration_output({});running=false;}
bool application_running(){return running;}
void platform_sleep_ns(s64 ns){if(ns>0)std::this_thread::sleep_for(std::chrono::nanoseconds(ns));else std::this_thread::yield();}
// The executable's folder is the home, and the game never reads or writes
// outside it (platform/game_folder.hpp): the Steam game is read from its pc/
// folder (or, for older installs, beside the executable) and the options,
// savegame/, cache/ and log are written there. No other folder (current
// directory, parent, %APPDATA%) is used.
std::string application_home(int,char**){
    const auto home=outrun::windows_runtime::launch_folder();
    retail_root=outrun::platform::game_data_folder(home);
    if(retail_root.empty())throw std::runtime_error("OutRun 2006 game files not found: copy your Steam game folder's contents into the pc folder next to the executable");
    if(!writable(home))throw std::runtime_error("the game folder is read-only: "+home);
    (void)outrun::platform::save_folder(home);
    return home;
}
std::string application_retail_root(){return retail_root;}
// stdout goes to runtime.log in the game folder (window_win32.cpp); no text console.
void consoleInit(void*){}void consoleUpdate(void*){std::fflush(stdout);}void consoleExit(void*){std::fflush(stdout);}
void padConfigureInput(int,u64){}void padInitializeDefault(PadState* p){*p=PadState{};}
void padUpdate(PadState* p){
    if(!outrun::windows_runtime::pump_window_events())running=false;
    // Development: OR2_WINDOWS_WINDOW_TEST="frame:WxH|full|window,..." resizes or
    // switches the window on given input frames (swap chain resize checks).
    if(const char* test=env("OR2_WINDOWS_WINDOW_TEST")){
        const std::string text(test);std::size_t at=0;
        while(at<text.size()){auto end=text.find(',',at);if(end==std::string::npos)end=text.size();const auto item=text.substr(at,end-at);at=end+1;
            const auto colon=item.find(':');if(colon==std::string::npos||std::strtoul(item.c_str(),nullptr,10)!=input_frame)continue;
            const auto what=item.substr(colon+1);
            if(what=="full")outrun::windows_runtime::set_fullscreen(true);
            else if(what=="window")outrun::windows_runtime::set_fullscreen(false);
            else if(const auto x=what.find('x');x!=std::string::npos){
                RECT r{0,0,std::atoi(what.c_str()),std::atoi(what.c_str()+x+1)};AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
                SetWindowPos(static_cast<HWND>(outrun::windows_runtime::native_window().hwnd),nullptr,0,0,r.right-r.left,r.bottom-r.top,SWP_NOMOVE|SWP_NOZORDER);}
            std::fprintf(stdout,"[window-test] frame %u: %s\n",input_frame,what.c_str());}
    }
    read_pad(p->sample);script_pad(p->sample);
    const auto held=p->sample.connected?p->sample.buttons:0u;p->down=held&~p->previous;p->up=p->previous&~held;p->previous=held;
}
bool padIsConnected(const PadState* p){return p->sample.connected;}
u64 padGetButtons(const PadState* p){return p->sample.buttons;}u64 padGetButtonsDown(const PadState* p){return p->down;}u64 padGetButtonsUp(const PadState* p){return p->up;}
HidAnalogStickState padGetStickPos(const PadState* p,unsigned stick){
    const auto x=stick?p->sample.right_x:p->sample.left_x,y=stick?p->sample.right_y:p->sample.left_y;
    return {(int(x)-128)*256,-(int(y)-128)*256};
}
