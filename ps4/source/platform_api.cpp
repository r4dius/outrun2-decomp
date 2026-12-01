// PS4 platform layer (OpenOrbis): DualShock 4 through scePad, SDL for audio
// (and video in the CPU build), the Vulkan surface, the application home and
// the game folder. The rest of the title is the PS5 port's application
// (ps5/source), built against this file.
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "system/cache_folder.hpp"   // <game folder>/cache/
#include "platform_api.hpp"
#include "platform/retail_asset_store.hpp"
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>
#include "enhancements/config.hpp"
#include "enhancements/login_protect.hpp"
#include "enhancements/arcade_models.hpp"
#include "title_folder.hpp"
#include "platform/game_folder.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <thread>
#ifdef OR2_PS4_VULKAN
#include "render/vulkan/vk_context.hpp"
// The static RADV ICD's only door (there is no loader on the console): the
// shared back end resolves every entry point through vkGetInstanceProcAddr.
extern "C" PFN_vkVoidFunction vk_icdGetInstanceProcAddr(VkInstance,const char*);
extern "C" VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance instance,const char* name){
    return vk_icdGetInstanceProcAddr(instance,name);}
#endif
namespace {
bool initialized=false,running=true;
std::string retail_root;
int pad_handle=-1;bool pad_owned=false;
const char* env(const char* name){const auto* p=std::getenv(name);return p&&*p?p:nullptr;}
void read_pad(outrun::ps5::PadSample& sample){
    using namespace outrun::ps5;
    sample=PadSample{};
    if(pad_handle<0){
        OrbisUserServiceLoginUserIdList users{};
        if(sceUserServiceGetLoginUserIdList(&users)!=0)return;
        for(int user:users.userId)if(user!=-1){
            pad_handle=scePadOpen(user,0,0,nullptr);
            if(pad_handle>=0){pad_owned=true;break;}
            pad_handle=scePadGetHandle(user,0,0);pad_owned=false;
            if(pad_handle>=0)break;
        }
    }
    if(pad_handle<0)return;
    OrbisPadData data{};
    if(scePadReadState(pad_handle,&data)!=0||!data.connected){
        if(pad_owned)scePadClose(pad_handle);pad_handle=-1;pad_owned=false;return;
    }
    sample.connected=true;
    sample.left_x=data.leftStick.x;sample.left_y=data.leftStick.y;
    sample.right_x=data.rightStick.x;sample.right_y=data.rightStick.y;
    sample.l2=data.analogButtons.l2;sample.r2=data.analogButtons.r2;
    // The touch pad takes the PS5 Share role (performance overlay).
    const struct {std::uint32_t raw,logical;} mapping[]{
        {ORBIS_PAD_BUTTON_CROSS,Cross},{ORBIS_PAD_BUTTON_CIRCLE,Circle},{ORBIS_PAD_BUTTON_SQUARE,Square},{ORBIS_PAD_BUTTON_TRIANGLE,Triangle},
        {ORBIS_PAD_BUTTON_OPTIONS,Options},{ORBIS_PAD_BUTTON_L1,L1},{ORBIS_PAD_BUTTON_R1,R1},{ORBIS_PAD_BUTTON_L2,L2},{ORBIS_PAD_BUTTON_R2,R2},
        {ORBIS_PAD_BUTTON_UP,Up},{ORBIS_PAD_BUTTON_DOWN,Down},{ORBIS_PAD_BUTTON_LEFT,Left},{ORBIS_PAD_BUTTON_RIGHT,Right},
        {ORBIS_PAD_BUTTON_L3,StickL},{ORBIS_PAD_BUTTON_R3,StickR},{ORBIS_PAD_BUTTON_TOUCH_PAD,Share}};
    for(auto m:mapping)if(data.buttons&m.raw)sample.buttons|=m.logical;
}
}
bool application_initialize(std::string& error){
    SDL_SetMainReady();
#ifdef OR2_PS4_VULKAN
    // RADV's VideoOut WSI owns the screen: a headless surface, presented by
    // the driver at the 1920x1080 output, 60 Hz.
    if(SDL_Init(SDL_INIT_AUDIO|SDL_INIT_EVENTS)<0){error=SDL_GetError();return false;}
    outrun::render::vulkan::Context::Window window;
    window.instance_extensions={VK_KHR_SURFACE_EXTENSION_NAME,VK_EXT_HEADLESS_SURFACE_EXTENSION_NAME};
    window.create_surface=[](VkInstance instance){
        const auto create=reinterpret_cast<PFN_vkCreateHeadlessSurfaceEXT>(vkGetInstanceProcAddr(instance,"vkCreateHeadlessSurfaceEXT"));
        if(!create)throw std::runtime_error("RADV has no VK_EXT_headless_surface");
        VkHeadlessSurfaceCreateInfoEXT info{VK_STRUCTURE_TYPE_HEADLESS_SURFACE_CREATE_INFO_EXT};VkSurfaceKHR surface{};
        if(create(instance,&info,nullptr,&surface)!=VK_SUCCESS)throw std::runtime_error("vkCreateHeadlessSurfaceEXT failed");
        return surface;};
    window.drawable_size=[](int& width,int& height){width=1920;height=1080;};
    window.refresh_hz=[]{return 60u;};
    outrun::render::vulkan::Context::set_window(std::move(window));
#else
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_EVENTS)<0){error=SDL_GetError();return false;}
#endif
    initialized=true;running=true;
    // SDL may already own UserService; the login query in read_pad is the readiness check.
    const int users_rc=sceUserServiceInitialize(nullptr);const int pad_rc=scePadInit();
    // protect_login_data: the saved online passwords' key is bound to this
    // console's OpenPSID (the random key file alone when it cannot be read).
#if OR2_ENHANCEMENTS
    std::uint8_t psid[16]{};
    if(sceKernelGetOpenPsIdForSystem(psid)==0){
        std::string id;char hex[3];
        for(auto b:psid){std::snprintf(hex,sizeof hex,"%02x",b);id+=hex;}
        outrun::platform::login_protect_set_device_id(id);
    }
#endif
    std::fprintf(stdout,"PS4 input init: UserService=%08x Pad=%08x\n",unsigned(users_rc),unsigned(pad_rc));
    return true;
}
void application_shutdown(){
    if(pad_owned&&pad_handle>=0)scePadClose(pad_handle);pad_handle=-1;pad_owned=false;
    if(initialized)SDL_Quit();initialized=false;running=false;
}
bool application_running(){return running;}
void platform_sleep_ns(s64 ns){if(ns>0)std::this_thread::sleep_for(std::chrono::nanoseconds(ns));else std::this_thread::yield();}
// The title's one folder (title_folder.hpp: /app0 for a folder install, else
// /data/OutRun2006), laid out as platform/game_folder.hpp: what the game writes
// at its root (options.ini, savegame/, outrun2006.log, crash.txt), the Steam
// game in pc/, the arcade files in arcade/, what the port prepares in cache/.
// The title never reads or writes above it. Older installs: the Steam game at
// the root, then assets/game in it, when pc/ has none.
namespace fs=std::filesystem;
std::string application_home(int argc,char** argv){
    const auto& title=outrun::ps4_runtime::title_directory();
    std::string home=env("OR2_PS4_HOME")?env("OR2_PS4_HOME"):title;
    if(env("OR2_GAME_ROOT"))retail_root=env("OR2_GAME_ROOT");
    for(int i=1;i<argc;++i){const std::string a=argv[i]?argv[i]:"";
        if(a.rfind("--home=",0)==0)home=a.substr(7);
        if(a.rfind("--data=",0)==0)retail_root=a.substr(7);}
    if(retail_root.empty())retail_root=outrun::platform::game_data_folder(title,{title+"/assets/game"});
    std::error_code ec;
    fs::create_directories(home+"/cache/radv",ec);
    if(ec)throw std::runtime_error("cannot create the PS4 cache folder: "+ec.message());
#ifdef OR2_PS4_VULKAN
    // The Vulkan pipeline cache and RADV's shader cache in cache/: the
    // pipelines built once are loaded and warmed at launch, not in a race.
    setenv("OR2_VK_CACHE",(home+"/cache/vulkan-pipelines.cache").c_str(),1);
    setenv("MESA_SHADER_CACHE_DIR",(home+"/cache/radv").c_str(),1);
#endif
    // The player's arcade files: arcade/, else assets/arcade (older layout).
    outrun::enhancements::arcade_set_extra_folder(fs::is_directory(title+"/arcade",ec)?title+"/arcade":title+"/assets/arcade");
    std::fprintf(stdout,"PS4 folder: %s, game: %s\n",home.c_str(),retail_root.empty()?"(not found)":retail_root.c_str());
    return home;
}
std::string application_retail_root(){return retail_root;}
// stdout goes to the loader / klog; there is no text console.
void consoleInit(void*){std::setvbuf(stdout,nullptr,_IOLBF,0);}void consoleUpdate(void*){std::fflush(stdout);}void consoleExit(void*){std::fflush(stdout);}
void padConfigureInput(int,u64){}void padInitializeDefault(PadState* p){*p=PadState{};}
void padUpdate(PadState* p){
    SDL_Event event;while(SDL_PollEvent(&event))if(event.type==SDL_QUIT)running=false;
    read_pad(p->sample);
    const auto held=p->sample.connected?p->sample.buttons:0u;p->down=held&~p->previous;p->up=p->previous&~held;p->previous=held;
}
bool padIsConnected(const PadState* p){return p->sample.connected;}
u64 padGetButtons(const PadState* p){return p->sample.buttons;}u64 padGetButtonsDown(const PadState* p){return p->down;}u64 padGetButtonsUp(const PadState* p){return p->up;}
HidAnalogStickState padGetStickPos(const PadState* p,unsigned stick){
    const auto x=stick?p->sample.right_x:p->sample.left_x,y=stick?p->sample.right_y:p->sample.left_y;
    return {(int(x)-128)*256,-(int(y)-128)*256};
}
