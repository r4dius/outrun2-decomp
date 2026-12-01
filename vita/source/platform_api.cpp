#include "platform/game_folder.hpp"   // R18t: pc/, the older places
// PS Vita platform layer: SceCtrl in the shared DualSense layout (Cross and
// Circle are the pedals, L / R the gears, as dual_sense.cpp maps them), the
// game folder and the CPU / GPU clocks.
#include "platform_api.hpp"
#include "platform/retail_asset_store.hpp"
#include <psp2/ctrl.h>
#include <psp2/io/stat.h>
#include <psp2/io/dirent.h>   // R18t: the older SaveGame copied once
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>
#include <psp2/apputil.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
namespace {
bool running=true;
std::string retail_root;
unsigned input_frame=0;
const char* env(const char* name){const auto* p=std::getenv(name);return p&&*p?p:nullptr;}
void read_pad(outrun::ps5::PadSample& sample){
    using namespace outrun::ps5;
    sample=PadSample{};
    SceCtrlData ctrl{};
    if(sceCtrlPeekBufferPositive(0,&ctrl,1)<0){sample.left_x=sample.left_y=sample.right_x=sample.right_y=128;return;}
    sample.connected=true;
    sample.left_x=ctrl.lx;sample.left_y=ctrl.ly;sample.right_x=ctrl.rx;sample.right_y=ctrl.ry;
    const struct {unsigned raw;std::uint32_t logical;} mapping[]{
        {SCE_CTRL_CROSS,Cross},{SCE_CTRL_CIRCLE,Circle},{SCE_CTRL_SQUARE,Square},{SCE_CTRL_TRIANGLE,Triangle},
        {SCE_CTRL_START,Options},{SCE_CTRL_SELECT,Share},{SCE_CTRL_LTRIGGER,L1},{SCE_CTRL_RTRIGGER,R1},
        {SCE_CTRL_LEFT,Left},{SCE_CTRL_RIGHT,Right},{SCE_CTRL_UP,Up},{SCE_CTRL_DOWN,Down}};
    for(auto m:mapping)if(ctrl.buttons&m.raw)sample.buttons|=m.logical;
    if(sample.buttons&R2)sample.r2=255;if(sample.buttons&L2)sample.l2=255;
}
bool is_directory(const std::string& path){SceIoStat st{};return sceIoGetstat(path.c_str(),&st)>=0&&SCE_S_ISDIR(st.st_mode);}
bool writable(const std::string& folder){
    const auto probe=folder+"/.or2-write-test";
    std::FILE* f=std::fopen(probe.c_str(),"wb");if(!f)return false;std::fclose(f);std::remove(probe.c_str());return true;
}
}
bool application_initialize(std::string&){
    // The game's CPU and GPU budget: the clocks homebrew may use (444 / 222 MHz).
    scePowerSetArmClockFrequency(444);scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);scePowerSetGpuXbarClockFrequency(166);
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE);
    SceAppUtilInitParam init{};SceAppUtilBootParam boot{};sceAppUtilInit(&init,&boot);
    running=true;return true;
}
void application_shutdown(){sceAppUtilShutdown();running=false;}
bool application_running(){return running;}
void platform_sleep_ns(s64 ns){sceKernelDelayThread(ns>1000?SceUInt(ns/1000):0u);}
// The game folder is the home, as on the other ports: the original data is read
// there and the cache, saves, options and logs are written there. It is the
// application's own folder ux0:app/ORUN20060 (the Steam folder's files copied
// next to eboot.bin); an install made before R18o in ux0:data/outrun2 is used
// when the application folder has no game (vita_root.hpp). The game reads and
// writes nothing outside the folder it uses.
const char* vita_root(){return VitaGameRoot;}   // R18t: the game folder (vita_root.hpp)
namespace {
// R18t: a file copied once (the older install's options.ini, its saves): nothing is overwritten.
void copy_once(const std::string& from,const std::string& to){
    if(std::FILE* t=std::fopen(to.c_str(),"rb")){std::fclose(t);return;}
    std::FILE* f=std::fopen(from.c_str(),"rb");if(!f)return;
    std::FILE* t=std::fopen(to.c_str(),"wb");
    if(t){char b[16384];std::size_t n;while((n=std::fread(b,1,sizeof b,f))>0)std::fwrite(b,1,n,t);std::fclose(t);}
    std::fclose(f);
}
}
std::string application_home(int,char**){
    // R18t: the shared layout (platform/game_folder.hpp): the Steam game in pc/, else at the root,
    // else in the older ux0:data/outrun2; what the game writes stays at the root.
    const std::string home=VitaGameRoot;
    retail_root=outrun::platform::game_data_folder(home,{VitaLegacyRoot});
    if(const auto* root=env("OR2_GAME_ROOT"))retail_root=root;
    if(retail_root.empty()||!is_directory(retail_root))
        throw std::runtime_error("OutRun 2006 game not found: copy the Steam game folder (with OR2006C2C.EXE) to "+home+"/pc");
    if(!writable(home))throw std::runtime_error("the game folder is read-only: "+home);
    const auto saves=home+"/savegame";   // the folder's names ignore case: an older SaveGame/ is this one
    if(!is_directory(saves)&&sceIoMkdir(saves.c_str(),0777)<0)throw std::runtime_error("cannot create "+saves);
    if(retail_root==VitaLegacyRoot){   // an older install: its options and saves taken once
        copy_once(std::string(VitaLegacyRoot)+"/options.ini",home+"/options.ini");
        const std::string old=std::string(VitaLegacyRoot)+"/SaveGame";
        const SceUID d=sceIoDopen(old.c_str());
        if(d>=0){SceIoDirent e{};while(sceIoDread(d,&e)>0)if(!SCE_S_ISDIR(e.d_stat.st_mode))copy_once(old+"/"+e.d_name,saves+"/"+e.d_name);sceIoDclose(d);}
    }
    sceIoMkdir((home+"/cache").c_str(),0777);
    return home;
}
std::string application_retail_root(){return retail_root;}
void consoleInit(void*){}void consoleUpdate(void*){std::fflush(stdout);}void consoleExit(void*){std::fflush(stdout);}
void padConfigureInput(int,u64){}void padInitializeDefault(PadState* p){*p=PadState{};}
void padUpdate(PadState* p){
    read_pad(p->sample);++input_frame;
    // L + R + Start leaves the game (dual_sense.cpp's exit chord); the system's
    // PS button suspends it as for any application.
    const auto held=p->sample.connected?p->sample.buttons:0u;p->down=held&~p->previous;p->up=p->previous&~held;p->previous=held;
}
bool padIsConnected(const PadState* p){return p->sample.connected;}
u64 padGetButtons(const PadState* p){return p->sample.buttons;}u64 padGetButtonsDown(const PadState* p){return p->down;}u64 padGetButtonsUp(const PadState* p){return p->up;}
HidAnalogStickState padGetStickPos(const PadState* p,unsigned stick){
    const auto x=stick?p->sample.right_x:p->sample.left_x,y=stick?p->sample.right_y:p->sample.left_y;
    return {(int(x)-128)*256,-(int(y)-128)*256};
}
