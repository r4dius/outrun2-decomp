// macOS platform adapter; uses the portable input mapping from the reference.
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "platform_api.hpp"
#include "enhancements/vibration.hpp"
#include "enhancements/dualsense_sdl.hpp"
#include "mac_paths.hpp"
#include "system/files.hpp"
#include <chrono>
#include <cstdlib>
#include <cstdio>
#include <filesystem>
#include <stdexcept>
#include <thread>
#include <algorithm>
namespace {
bool initialized=false,running=true;
std::string retail,cache;
SDL_GameController* controller=nullptr;
void read_pad(outrun::ps5::PadSample& p){
    using namespace outrun::ps5;
    p=PadSample{};p.connected=true;
    if(controller&&!SDL_GameControllerGetAttached(controller)){SDL_GameControllerClose(controller);controller=nullptr;}
    if(!controller)for(int i=0;i<SDL_NumJoysticks();++i)if(SDL_IsGameController(i)){controller=SDL_GameControllerOpen(i);
        if(controller){std::fprintf(stderr,"[pad] %s, rumble %s\n",SDL_GameControllerName(controller),SDL_GameControllerHasRumble(controller)?"yes":"no");break;}}
    if(controller){
        auto axis=[&](SDL_GameControllerAxis a){const int v=SDL_GameControllerGetAxis(controller,a);return std::uint8_t(v<0?128+v*128/32768:128+v*127/32767);};
        p.left_x=axis(SDL_CONTROLLER_AXIS_LEFTX);p.left_y=axis(SDL_CONTROLLER_AXIS_LEFTY);
        p.right_x=axis(SDL_CONTROLLER_AXIS_RIGHTX);p.right_y=axis(SDL_CONTROLLER_AXIS_RIGHTY);
        p.l2=std::uint8_t(std::max(0,int(SDL_GameControllerGetAxis(controller,SDL_CONTROLLER_AXIS_TRIGGERLEFT)))*255/32767);
        p.r2=std::uint8_t(std::max(0,int(SDL_GameControllerGetAxis(controller,SDL_CONTROLLER_AXIS_TRIGGERRIGHT)))*255/32767);
        const struct {SDL_GameControllerButton key;u64 bit;} bindings[]={
            {SDL_CONTROLLER_BUTTON_A,Cross},{SDL_CONTROLLER_BUTTON_B,Circle},{SDL_CONTROLLER_BUTTON_X,Square},{SDL_CONTROLLER_BUTTON_Y,Triangle},
            {SDL_CONTROLLER_BUTTON_START,Options},{SDL_CONTROLLER_BUTTON_BACK,Share},{SDL_CONTROLLER_BUTTON_LEFTSHOULDER,L1},{SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,R1},
            {SDL_CONTROLLER_BUTTON_DPAD_LEFT,Left},{SDL_CONTROLLER_BUTTON_DPAD_RIGHT,Right},{SDL_CONTROLLER_BUTTON_DPAD_UP,Up},{SDL_CONTROLLER_BUTTON_DPAD_DOWN,Down}};
        for(auto b:bindings)if(SDL_GameControllerGetButton(controller,b.key))p.buttons|=b.bit;
    }
    // The game keys of the keyboard are read by the game itself through the original key
    // tables (read_keyboard below); Escape is the game's pause / back key there.
    if(p.l2>127)p.buttons|=L2;if(p.r2>127)p.buttons|=R2;
}
}
bool overlay_key_pressed(){
    static bool previous=false;
    const bool held=SDL_GetKeyboardState(nullptr)[SDL_SCANCODE_F3]!=0;
    const bool pressed=held&&!previous;previous=held;return pressed;
}
// The keyboard as DirectInput's GetDeviceState gives it to 403800: 256 DIK scan codes
// (extended keys +0x80), bit 7 down, from the SDL scancodes (US positions).
void read_keyboard(std::array<std::uint8_t,256>& out){
    out.fill(0);
    const auto* keys=SDL_GetKeyboardState(nullptr);
    static const struct {SDL_Scancode key;std::uint8_t dik;} map[]{
        {SDL_SCANCODE_ESCAPE,0x01},{SDL_SCANCODE_1,0x02},{SDL_SCANCODE_2,0x03},{SDL_SCANCODE_3,0x04},{SDL_SCANCODE_4,0x05},
        {SDL_SCANCODE_5,0x06},{SDL_SCANCODE_6,0x07},{SDL_SCANCODE_7,0x08},{SDL_SCANCODE_8,0x09},{SDL_SCANCODE_9,0x0a},
        {SDL_SCANCODE_0,0x0b},{SDL_SCANCODE_MINUS,0x0c},{SDL_SCANCODE_EQUALS,0x0d},{SDL_SCANCODE_BACKSPACE,0x0e},{SDL_SCANCODE_TAB,0x0f},
        {SDL_SCANCODE_Q,0x10},{SDL_SCANCODE_W,0x11},{SDL_SCANCODE_E,0x12},{SDL_SCANCODE_R,0x13},{SDL_SCANCODE_T,0x14},
        {SDL_SCANCODE_Y,0x15},{SDL_SCANCODE_U,0x16},{SDL_SCANCODE_I,0x17},{SDL_SCANCODE_O,0x18},{SDL_SCANCODE_P,0x19},
        {SDL_SCANCODE_LEFTBRACKET,0x1a},{SDL_SCANCODE_RIGHTBRACKET,0x1b},{SDL_SCANCODE_RETURN,0x1c},{SDL_SCANCODE_LCTRL,0x1d},
        {SDL_SCANCODE_A,0x1e},{SDL_SCANCODE_S,0x1f},{SDL_SCANCODE_D,0x20},{SDL_SCANCODE_F,0x21},{SDL_SCANCODE_G,0x22},
        {SDL_SCANCODE_H,0x23},{SDL_SCANCODE_J,0x24},{SDL_SCANCODE_K,0x25},{SDL_SCANCODE_L,0x26},{SDL_SCANCODE_SEMICOLON,0x27},
        {SDL_SCANCODE_APOSTROPHE,0x28},{SDL_SCANCODE_GRAVE,0x29},{SDL_SCANCODE_LSHIFT,0x2a},{SDL_SCANCODE_BACKSLASH,0x2b},
        {SDL_SCANCODE_Z,0x2c},{SDL_SCANCODE_X,0x2d},{SDL_SCANCODE_C,0x2e},{SDL_SCANCODE_V,0x2f},{SDL_SCANCODE_B,0x30},
        {SDL_SCANCODE_N,0x31},{SDL_SCANCODE_M,0x32},{SDL_SCANCODE_COMMA,0x33},{SDL_SCANCODE_PERIOD,0x34},{SDL_SCANCODE_SLASH,0x35},
        {SDL_SCANCODE_RSHIFT,0x36},{SDL_SCANCODE_KP_MULTIPLY,0x37},{SDL_SCANCODE_LALT,0x38},{SDL_SCANCODE_SPACE,0x39},
        {SDL_SCANCODE_CAPSLOCK,0x3a},{SDL_SCANCODE_F1,0x3b},{SDL_SCANCODE_F2,0x3c},{SDL_SCANCODE_F3,0x3d},{SDL_SCANCODE_F4,0x3e},
        {SDL_SCANCODE_F5,0x3f},{SDL_SCANCODE_F6,0x40},{SDL_SCANCODE_F7,0x41},{SDL_SCANCODE_F8,0x42},{SDL_SCANCODE_F9,0x43},
        {SDL_SCANCODE_F10,0x44},{SDL_SCANCODE_F11,0x57},{SDL_SCANCODE_F12,0x58},
        {SDL_SCANCODE_KP_7,0x47},{SDL_SCANCODE_KP_8,0x48},{SDL_SCANCODE_KP_9,0x49},{SDL_SCANCODE_KP_MINUS,0x4a},
        {SDL_SCANCODE_KP_4,0x4b},{SDL_SCANCODE_KP_5,0x4c},{SDL_SCANCODE_KP_6,0x4d},{SDL_SCANCODE_KP_PLUS,0x4e},
        {SDL_SCANCODE_KP_1,0x4f},{SDL_SCANCODE_KP_2,0x50},{SDL_SCANCODE_KP_3,0x51},{SDL_SCANCODE_KP_0,0x52},{SDL_SCANCODE_KP_PERIOD,0x53},
        {SDL_SCANCODE_KP_ENTER,0x9c},{SDL_SCANCODE_RCTRL,0x9d},{SDL_SCANCODE_KP_DIVIDE,0xb5},{SDL_SCANCODE_RALT,0xb8},
        {SDL_SCANCODE_HOME,0xc7},{SDL_SCANCODE_UP,0xc8},{SDL_SCANCODE_PAGEUP,0xc9},{SDL_SCANCODE_LEFT,0xcb},{SDL_SCANCODE_RIGHT,0xcd},
        {SDL_SCANCODE_END,0xcf},{SDL_SCANCODE_DOWN,0xd0},{SDL_SCANCODE_PAGEDOWN,0xd1},{SDL_SCANCODE_INSERT,0xd2},{SDL_SCANCODE_DELETE,0xd3}};
    for(const auto& k:map)if(keys[k.key])out[k.dik]=0x80u;
}
bool application_initialize(std::string& error){
    SDL_SetMainReady();
    // SDL leaves the DualSense / DualShock 4 motors off over Bluetooth unless asked
    // (it then switches the pad to its enhanced report mode): vibration needs them.
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5_RUMBLE,"1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS4_RUMBLE,"1");
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_GAMECONTROLLER|SDL_INIT_EVENTS)<0){error=SDL_GetError();return false;}
    initialized=true;running=true;
    outrun::enhancements::set_vibration_output([](float low,float high){   // enhancements/vibration.hpp
        if(controller)SDL_GameControllerRumble(controller,Uint16(low*65535.f),Uint16(high*65535.f),1000);});
    outrun::enhancements::dualsense::sdl_hd_start();   // hd_vibration on a DualSense: its actuators
    return true;
}
void application_shutdown(){outrun::enhancements::dualsense::sdl_hd_stop();outrun::enhancements::vibration_stop();outrun::enhancements::set_vibration_output({});if(controller)SDL_GameControllerClose(controller);controller=nullptr;if(initialized)SDL_Quit();initialized=false;running=false;}
bool application_running(){return running;}
void platform_sleep_ns(s64 ns){if(ns>0)std::this_thread::sleep_for(std::chrono::nanoseconds(ns));else std::this_thread::yield();}
std::string application_home(int argc,char** argv){
    std::string override;
    if(const char* value=std::getenv("OR2_GAME_ROOT"))retail=value;
    for(int i=1;i<argc;++i){const std::string a=argv[i];if(a.rfind("--data=",0)==0)retail=a.substr(7);if(a.rfind("--home=",0)==0)override=a.substr(7);}
    if(override.empty()){
        outrun::mac::Paths paths;std::string error;
        if(!outrun::mac::user_paths(paths,error))throw std::runtime_error(error);
        // The EXE image goes next to the game, as on every platform; this
        // folder only takes it when the game folder is read-only.
        if(retail.empty())throw std::runtime_error("game folder not set");
        cache=paths.saves;
        return paths.saves;
    }
    std::error_code ec;const auto saves=override+"/SaveGame";cache=override;
    std::filesystem::create_directories(saves,ec);if(ec)throw std::runtime_error(ec.message());
    return saves;
}
std::string application_retail_root(){return retail;}
std::string application_cache(){return cache;}
void consoleInit(void*){std::setvbuf(stdout,nullptr,_IOLBF,0);}void consoleUpdate(void*){std::fflush(stdout);}void consoleExit(void*){std::fflush(stdout);}
void padConfigureInput(int,u64){}void padInitializeDefault(PadState* p){*p=PadState{};}
void padUpdate(PadState* p){SDL_Event event;while(SDL_PollEvent(&event))if(event.type==SDL_QUIT)running=false;read_pad(p->sample);const u64 held=p->sample.buttons;p->down=held&~p->previous;p->up=p->previous&~held;p->previous=held;}
bool padIsConnected(const PadState* p){return p->sample.connected;}
u64 padGetButtons(const PadState* p){return p->sample.buttons;}u64 padGetButtonsDown(const PadState* p){return p->down;}u64 padGetButtonsUp(const PadState* p){return p->up;}
HidAnalogStickState padGetStickPos(const PadState* p,unsigned stick){const int x=stick?p->sample.right_x:p->sample.left_x,y=stick?p->sample.right_y:p->sample.left_y;return {(x-128)*256,-(y-128)*256};}
