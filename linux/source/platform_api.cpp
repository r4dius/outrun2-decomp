// Linux platform layer: the SDL2 game window (Vulkan surface, Alt+Enter / F11
// full screen), keyboard and game controllers in the shared DualSense layout,
// and the game folder.
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "platform/game_folder.hpp"   // pc/, arcade/, cache/, savegame/
#include <SDL_vulkan.h>
#include "platform_api.hpp"
#include "enhancements/video.hpp"
#include "enhancements/settings_rows.hpp"
#include "enhancements/vibration.hpp"
#include "enhancements/dualsense_sdl.hpp"
#include "platform/retail_asset_store.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <thread>
#include <unistd.h>
namespace {
bool initialized=false,running=true;
std::string retail_root;
unsigned input_frame=0;
SDL_GameController* controller=nullptr;
SDL_Window* window=nullptr;
const char* env(const char* name){const auto* p=std::getenv(name);return p&&*p?p:nullptr;}
u64 parse_buttons(const std::string& text){
    const struct {const char* name;u64 bit;} buttons[]{
        {"A",Button_A},{"B",Button_B},{"X",Button_X},{"Y",Button_Y},
        {"L",Button_L},{"R",Button_R},{"ZL",Button_ZL},{"ZR",Button_ZR},
        {"PLUS",Button_Plus},{"MINUS",Button_Minus},{"LS",Button_StickL},{"RS",Button_StickR},
        {"LEFT",Button_Left},{"RIGHT",Button_Right},{"UP",Button_Up},{"DOWN",Button_Down}};
    u64 value=0;std::size_t p=0;
    while(p<text.size()){auto e=text.find('+',p);if(e==std::string::npos)e=text.size();const auto name=text.substr(p,e-p);
        for(auto b:buttons)if(name==b.name)value|=b.bit;p=e+1;}
    return value;
}
// Development checks: OR2_HOST_SCRIPT / OR2_HOST_HOLD = "frame[-last]:BUTTON[+BUTTON],..."
// press buttons on given input frames; OR2_HOST_FRAMES=N quits after N frames.
u64 script_buttons(const char* name,unsigned frame){
    const auto* value=env(name);if(!value)return 0;const std::string text(value);std::size_t p=0;u64 bits=0;
    while(p<text.size()){auto e=text.find(',',p);if(e==std::string::npos)e=text.size();auto item=text.substr(p,e-p);auto c=item.find(':');
        if(c!=std::string::npos){auto range=item.substr(0,c);auto dash=range.find('-');const auto a=std::strtoul(range.c_str(),nullptr,10);
            const auto b=dash==std::string::npos?a:std::strtoul(range.c_str()+dash+1,nullptr,10);
            if(frame>=a&&frame<=b)bits|=parse_buttons(item.substr(c+1));}p=e+1;}
    return bits;
}
void read_pad(outrun::ps5::PadSample& sample){
    using namespace outrun::ps5;
    sample=PadSample{};
    sample.left_x=sample.left_y=sample.right_x=sample.right_y=128;
    const bool focused=window&&(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS);
    if(controller&&!SDL_GameControllerGetAttached(controller)){SDL_GameControllerClose(controller);controller=nullptr;}
    if(!controller)for(int i=0;i<SDL_NumJoysticks();++i)if(SDL_IsGameController(i)){controller=SDL_GameControllerOpen(i);
        if(controller){std::fprintf(stderr,"[pad] %s, rumble %s\n",SDL_GameControllerName(controller),SDL_GameControllerHasRumble(controller)?"yes":"no");break;}}
    if(controller&&focused){
        sample.connected=true;
        auto axis=[&](SDL_GameControllerAxis a){const int v=SDL_GameControllerGetAxis(controller,a);
            return std::uint8_t(v<0?128+v*128/32768:128+v*127/32767);};
        sample.left_x=axis(SDL_CONTROLLER_AXIS_LEFTX);sample.left_y=axis(SDL_CONTROLLER_AXIS_LEFTY);
        sample.right_x=axis(SDL_CONTROLLER_AXIS_RIGHTX);sample.right_y=axis(SDL_CONTROLLER_AXIS_RIGHTY);
        sample.l2=std::uint8_t(std::max(0,int(SDL_GameControllerGetAxis(controller,SDL_CONTROLLER_AXIS_TRIGGERLEFT)))*255/32767);
        sample.r2=std::uint8_t(std::max(0,int(SDL_GameControllerGetAxis(controller,SDL_CONTROLLER_AXIS_TRIGGERRIGHT)))*255/32767);
        const struct {SDL_GameControllerButton raw;std::uint32_t logical;} mapping[]{
            {SDL_CONTROLLER_BUTTON_A,Cross},{SDL_CONTROLLER_BUTTON_B,Circle},{SDL_CONTROLLER_BUTTON_X,Square},{SDL_CONTROLLER_BUTTON_Y,Triangle},
            {SDL_CONTROLLER_BUTTON_START,Options},{SDL_CONTROLLER_BUTTON_BACK,Share},{SDL_CONTROLLER_BUTTON_LEFTSHOULDER,L1},{SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,R1},
            {SDL_CONTROLLER_BUTTON_DPAD_LEFT,Left},{SDL_CONTROLLER_BUTTON_DPAD_RIGHT,Right},{SDL_CONTROLLER_BUTTON_DPAD_UP,Up},{SDL_CONTROLLER_BUTTON_DPAD_DOWN,Down},
            {SDL_CONTROLLER_BUTTON_LEFTSTICK,StickL},{SDL_CONTROLLER_BUTTON_RIGHTSTICK,StickR}};
        for(auto m:mapping)if(SDL_GameControllerGetButton(controller,m.raw))sample.buttons|=m.logical;
    }
    // Keyboard: the same keys as the macOS and Windows ports.
    // The game keys of the keyboard are read by the game itself through the original key
    // tables (read_keyboard below). F3, which neither key table uses, is the port's overlay switch (Share = Minus).
    if(focused&&SDL_GetKeyboardState(nullptr)[SDL_SCANCODE_F3]){sample.buttons|=Share;sample.connected=true;}
    if(env("OR2_HOST_SCRIPT")||env("OR2_HOST_HOLD")||env("OR2_HOST_FRAMES")){
        sample.connected=true;sample.buttons|=std::uint32_t(script_buttons("OR2_HOST_SCRIPT",input_frame)|script_buttons("OR2_HOST_HOLD",input_frame));
        if(const auto* last=env("OR2_HOST_FRAMES"))if(input_frame>=std::strtoul(last,nullptr,10))running=false;
        if(sample.buttons&R2)sample.r2=255;if(sample.buttons&L2)sample.l2=255;
    }
    if(sample.l2>127)sample.buttons|=L2;if(sample.r2>127)sample.buttons|=R2;
}
}
// The keyboard as DirectInput's GetDeviceState gives it to 403800: 256 DIK scan codes
// (extended keys +0x80), bit 7 down, from the SDL scancodes (US positions). Alt+Enter is
// the full-screen switch, not a game key.
void read_keyboard(std::array<std::uint8_t,256>& out){
    out.fill(0);
    if(!(window&&(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)))return;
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
    if(SDL_GetModState()&KMOD_ALT)out[0x1c]=0;
}
namespace {
bool writable(const std::string& folder){
    const auto probe=folder+"/.or2-write-test";
    std::FILE* f=std::fopen(probe.c_str(),"wb");if(!f)return false;std::fclose(f);std::remove(probe.c_str());return true;
}
std::string executable_folder(){
    std::error_code ec;const auto path=std::filesystem::read_symlink("/proc/self/exe",ec);
    return ec?std::string():path.parent_path().string();
}
}
bool application_initialize(std::string& error){
    SDL_SetMainReady();
    // SDL leaves the DualSense / DualShock 4 motors off over Bluetooth unless asked
    // (it then switches the pad to its enhanced report mode): vibration needs them.
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5_RUMBLE,"1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS4_RUMBLE,"1");
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_EVENTS|SDL_INIT_GAMECONTROLLER)<0){error=SDL_GetError();return false;}
    initialized=true;running=true;
    outrun::enhancements::set_vibration_output([](float low,float high){   // enhancements/vibration.hpp
        if(controller)SDL_GameControllerRumble(controller,Uint16(low*65535.f),Uint16(high*65535.f),1000);});
    outrun::enhancements::dualsense::sdl_hd_start();   // hd_vibration on a DualSense: its actuators
    return true;
}
void application_shutdown(){
    outrun::enhancements::dualsense::sdl_hd_stop();
    outrun::enhancements::vibration_stop();outrun::enhancements::set_vibration_output({});
    if(controller)SDL_GameControllerClose(controller);controller=nullptr;
    if(window)SDL_DestroyWindow(window);window=nullptr;
    if(initialized)SDL_Quit();initialized=false;running=false;
}
void* application_window(){
    if(window)return window;
    window=SDL_CreateWindow("OutRun 2006: Coast 2 Coast",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1280,720,
                            SDL_WINDOW_VULKAN|SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI|SDL_WINDOW_SHOWN);
    if(!window)throw std::runtime_error(std::string("SDL_CreateWindow: ")+SDL_GetError());
    SDL_SetWindowMinimumSize(window,320,180);
    return window;
}
outrun::render::vulkan::Context::Window application_vulkan_window(){
    auto* window=static_cast<SDL_Window*>(application_window());
    outrun::render::vulkan::Context::Window w;
    unsigned n=0;if(!SDL_Vulkan_GetInstanceExtensions(window,&n,nullptr))throw std::runtime_error(SDL_GetError());
    w.instance_extensions.resize(n);if(!SDL_Vulkan_GetInstanceExtensions(window,&n,w.instance_extensions.data()))throw std::runtime_error(SDL_GetError());
    w.create_surface=[window](VkInstance instance){VkSurfaceKHR surface{};
        if(!SDL_Vulkan_CreateSurface(window,instance,&surface))throw std::runtime_error(std::string("SDL_Vulkan_CreateSurface: ")+SDL_GetError());return surface;};
    w.drawable_size=[window](int& width,int& height){SDL_Vulkan_GetDrawableSize(window,&width,&height);};
    w.refresh_hz=[window]{SDL_DisplayMode mode{};const int display=SDL_GetWindowDisplayIndex(window);
        return SDL_GetCurrentDisplayMode(display<0?0:display,&mode)==0&&mode.refresh_rate>1?unsigned(mode.refresh_rate):60u;};
    return w;
}
void application_set_fullscreen(bool on){
    SDL_SetWindowFullscreen(static_cast<SDL_Window*>(application_window()),on?SDL_WINDOW_FULLSCREEN_DESKTOP:0);
    SDL_ShowCursor(on?SDL_DISABLE:SDL_ENABLE);
}
bool application_running(){return running;}
void platform_sleep_ns(s64 ns){if(ns>0)std::this_thread::sleep_for(std::chrono::nanoseconds(ns));else std::this_thread::yield();}
// The executable's folder is the home, and the game never reads or writes
// outside it: the original data is read there and the cache, saves, options
// and logs are written there, as the PC executable does in its installation
// folder. No other folder (current directory, parent, ~/.config, /tmp) is used.
// (platform/game_folder.hpp: the Steam game in pc/, or beside the executable in older installs;
// options, savegame/, cache/ and the log in the executable's folder.)
std::string application_home(int,char**){
    const auto home=executable_folder();
    retail_root=outrun::platform::game_data_folder(home);
    if(retail_root.empty())throw std::runtime_error("OutRun 2006 game files not found: copy your Steam game folder's contents into the pc folder next to the executable");
    if(!writable(home))throw std::runtime_error("the game folder is read-only: "+home);
    (void)outrun::platform::save_folder(home);
    return home;
}
std::string application_retail_root(){return retail_root;}
void consoleInit(void*){std::setvbuf(stdout,nullptr,_IOLBF,0);}void consoleUpdate(void*){std::fflush(stdout);}void consoleExit(void*){std::fflush(stdout);}
void padConfigureInput(int,u64){}void padInitializeDefault(PadState* p){*p=PadState{};}
void padUpdate(PadState* p){
    SDL_Event event;
    while(SDL_PollEvent(&event)){
        if(event.type==SDL_QUIT)running=false;
        else if(event.type==SDL_KEYDOWN&&!event.key.repeat&&window&&
                ((event.key.keysym.sym==SDLK_RETURN&&(event.key.keysym.mod&KMOD_ALT))||event.key.keysym.sym==SDLK_F11))
        {   const bool on=!(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN_DESKTOP);application_set_fullscreen(on);
            // DISPLAY MODE follows (saved, and its row shows the new value).
            if(auto* b=outrun::enhancements::video_backend()){b->display_mode_changed(on);outrun::enhancements::settings_backend_changed();}
        }
    }
    // Development: OR2_LINUX_WINDOW_TEST="frame:WxH|full|window,..." resizes or
    // switches the window on given input frames (swapchain recreation checks).
    if(const char* test=env("OR2_LINUX_WINDOW_TEST");test&&window){
        const std::string text(test);std::size_t at=0;
        while(at<text.size()){auto end=text.find(',',at);if(end==std::string::npos)end=text.size();const auto item=text.substr(at,end-at);at=end+1;
            const auto colon=item.find(':');if(colon==std::string::npos||std::strtoul(item.c_str(),nullptr,10)!=input_frame)continue;
            const auto what=item.substr(colon+1);
            if(what=="full")application_set_fullscreen(true);
            else if(what=="window")application_set_fullscreen(false);
            else if(const auto x=what.find('x');x!=std::string::npos)SDL_SetWindowSize(window,std::atoi(what.c_str()),std::atoi(what.c_str()+x+1));
            std::fprintf(stdout,"[window-test] frame %u: %s\n",input_frame,what.c_str());}
    }
    read_pad(p->sample);++input_frame;
    const auto held=p->sample.connected?p->sample.buttons:0u;p->down=held&~p->previous;p->up=p->previous&~held;p->previous=held;
}
bool padIsConnected(const PadState* p){return p->sample.connected;}
u64 padGetButtons(const PadState* p){return p->sample.buttons;}u64 padGetButtonsDown(const PadState* p){return p->down;}u64 padGetButtonsUp(const PadState* p){return p->up;}
HidAnalogStickState padGetStickPos(const PadState* p,unsigned stick){
    const auto x=stick?p->sample.right_x:p->sample.left_x,y=stick?p->sample.right_y:p->sample.left_y;
    return {(int(x)-128)*256,-(int(y)-128)*256};
}
