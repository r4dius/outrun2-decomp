#include "platform/native_runtime.hpp"
#include "platform/retail_gpu_cache.hpp"
#include "enhancements/enhancements_menu.hpp"
#include "enhancements/menu_runtime.hpp"
#include "enhancements/settings_rows.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/race_input.hpp"
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <stdexcept>
using namespace outrun::platform;
using outrun::driving::Bytes;
namespace en=outrun::enhancements;
static void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
static int run(int argc,char** argv){
    check(argc==2||(argc==3&&std::string(argv[2])=="--unlock-menu"),"Expected owned retail data directory and optional --unlock-menu");std::string error;
    RetailAssetStore assets;check(retail_asset_store_open(assets,argv[1],&error),error.c_str());
    FrontendFontPack fonts;check(build_retail_font_pack(assets,fonts,&error),error.c_str());
    FrontendTextTable text;check(text.load((std::filesystem::path(argv[1])/"Text/English_US.bin").string().c_str(),&error),error.c_str());
    GameUiPack sumo,etc;check(load_retail_sprani(assets,"SUMO_FE",224,sumo,&error),error.c_str());
    check(load_retail_sprani(assets,"ETC",319,etc,&error),error.c_str());
    auto runtime=std::make_unique<NativeRuntimeContext>();auto& state=runtime->event_function36;
    check(state.frontend_sprites.bind(0x44,sumo)&&state.frontend_sprites.bind(0x2c,etc),"Retail sprite timelines");
    FrontendTitleWidgets widgets(state.title_owner_object.data(),state.title_owner_object.size(),Bytes(state.object.data(),state.object.size()),
        state.frontend_sprites,fonts,text,state.frontend_input,state.title_base_global_6591e4);
    widgets.effect(nullptr,[](void*,unsigned){return true;});state.title_widgets=&widgets;
    widgets.volume(nullptr,[](void*,unsigned,unsigned){return true;});
    check(native_runtime_event_function36_invoke(*runtime,0x49e490,405),"Construct actual pause owner");
    runtime->mode_state.current=16;runtime->game_mode.game_variant=1;runtime->input_state.connected=true;
    Bytes root(state.object.data(),state.object.size());root.put32(0x218,3);
    runtime->event_state.slots[405].flags=2;runtime->event_state.slots[405].disp_callback=0x49e4b0;
    auto frame=[&]{check(native_runtime_event_function36_invoke(*runtime,0x49e4a0,405),"Native pause control");
        check(native_runtime_event_function36_display(*runtime),"Native pause display");};
    runtime->input_state.frontend.feature_mask=1;frame();runtime->input_state.frontend.feature_mask=0;
    for(unsigned i=0;i<20;++i)frame();
    Bytes title(state.title_owner_object.data(),state.title_owner_object.size());
    check(widgets.visible()&&widgets.rows()==4&&widgets.current_menu()=="pause","Authored pause has four entries");
    const auto press=[&](unsigned key){runtime->input_state.frontend.feature_mask=key;frame();runtime->input_state.frontend.feature_mask=0;frame();};
    check(!en::tweak_on(en::Tweak::UnlockAllCars)&&!en::tweak_on(en::Tweak::UnlockAllCourses),"Unlock options default to Off");
    en::set_tweak(en::Tweak::UnlockAllCars,false);en::set_tweak(en::Tweak::UnlockAllCourses,false);
    check(en::MenuAccess::open(widgets,"tweaks",false),"Open authored Tweaks page");frame();
    check(widgets.menu_entry_id(0)=="i-want-all-cars"&&widgets.menu_entry_id(1)=="i-want-all-courses","Unlock rows appear in the actual Tweaks page");
    press(0x2000);check(en::tweak_on(en::Tweak::UnlockAllCars),"Cars row applies its live option");
    press(0x1000);check(!en::tweak_on(en::Tweak::UnlockAllCars),"Cars row returns to Off");
    press(0x800);press(0x2000);check(en::tweak_on(en::Tweak::UnlockAllCourses),"Courses row applies its live option");
    press(0x1000);check(!en::tweak_on(en::Tweak::UnlockAllCourses),"Courses row returns to Off");
    if(argc==3){state.title_widgets=nullptr;std::puts("Tweaks unlock menu: both defaults Off; actual rows, values and live toggles passed");return 0;}
    check(en::MenuAccess::open(widgets,"pause",false),"Return to pause after unlock checks");frame();
    press(0x800);press(0x800);check(title.u32(0x34)==2,"Select Settings");
    runtime->input_state.frontend.feature_mask=4;frame();frame();frame();runtime->input_state.frontend.feature_mask=0;frame();
    check(widgets.current_menu()=="settings"&&widgets.rows()==9,"Settings has the nine authored categories");
    check(widgets.menu_entry_id(0)=="gameplay"&&widgets.menu_entry_id(3)=="graphics"&&widgets.menu_entry_id(8)=="fixes","Authored category order");
    auto window=title.sub(0x9bc,PcFrontendWindowBytes);const auto root_height=window.i16(0x38);
    press(0x800);press(0x800);press(0x800);press(4);
    check(widgets.current_menu()=="graphics"&&window.i16(0x38)>root_height,"Graphics has larger authored geometry");
    check(widgets.menu_entry_id(0)=="anti-aliasing"&&widgets.menu_entry_id(1)=="draw-distance"&&widgets.menu_entry_id(10)=="reflection-size","Authored graphics order is used in game");
    for(const auto& image:widgets.images())if(image.token==0x3004d)
        check(image.height==float(window.i16(0x38)-42),"Panel resize animation remains disabled");
    bool scroll_indicator=false;for(const auto& image:widgets.images())if(image.token==0x3004b&&image.frame==2)scroll_indicator=true;
    check(scroll_indicator,"Long graphics page retains its lower scroll indicator at the clipped content edge");
    check(widgets.icons().size()==2,"Footer remains visible");
    press(8);check(widgets.current_menu()=="settings"&&title.u32(0x34)==3,"Back restores category selection");
    press(0x400);press(0x400);press(4);
    check(widgets.current_menu()=="controls"&&widgets.menu_entry_id(4)=="vibration","Controls uses combined vibration row");
    press(0x800);const auto sensitivity=runtime->event_function36.frontend_profiles.active[0xeb];
    press(sensitivity<8?0x2000:0x1000);
    check(runtime->event_function36.frontend_profiles.active[0xeb]!=sensitivity,"Sensitivity edits the live license");
    for(unsigned i=0;i<11;++i)press(0x1000);
    check(en::tweak_steering_sensitivity()==0,"Sensitivity reaches zero");
    for(unsigned i=0;i<10;++i)press(0x2000);
    check(en::tweak_steering_sensitivity()==10&&runtime->event_function36.frontend_profiles.active[0xeb]==8,"Sensitivity reaches ten with a compatible legacy license index");
    bool full_gauge=false;for(const auto& icon:widgets.icons())if(icon.token==0x2c00f8&&icon.frame==10)full_gauge=true;
    check(full_gauge,"Controls uses the audio gauge at its eleventh value");
    press(0x800);press(0x800);press(0x800);
    for(unsigned i=0;i<11;++i)press(0x1000);
    check(!en::tweak_on(en::Tweak::Vibration)&&en::tweak_vibration_strength()==0,"Combined vibration reaches Off");
    press(0x2000);check(en::tweak_on(en::Tweak::Vibration)&&en::tweak_vibration_strength()==10,"First enabled vibration step is 10 percent");
    runtime->input_state.frontend.feature_mask=0x10;frame();frame();frame();runtime->input_state.frontend.feature_mask=0;frame();
    check(en::tweak_vibration_strength()==10,"Holding Reset only arms confirmation");
    press(0x10);check(runtime->event_function36.frontend_profiles.active[0xeb]==4&&en::tweak_steering_sensitivity()==5,"Reset restores only the open category's original fields");
    press(8);
    for(unsigned i=0;i<3;++i)press(0x800);press(4);check(widgets.current_menu()=="audio","Audio category opens");
    const int effects=Bytes(runtime->event_function36.frontend_profiles.active.data(),runtime->event_function36.frontend_profiles.active.size()).i32(0xd4);
    press(effects<10?0x2000:0x1000);
    check(Bytes(runtime->event_function36.frontend_profiles.active.data(),runtime->event_function36.frontend_profiles.active.size()).i32(0xd4)!=effects,"Effects volume changes the live license and invokes the audio service");
    for(const char* name:{"windows","linux","macos","ps5","ps4","switch-docked","switch-handheld","vita","vita-opt","xbox"}){
        en::set_video_backend(nullptr,name);
        const auto& profile=en::menu_platform(name);check(profile.find("settings")->count==9,"All platforms retain authored categories");
        for(std::size_t m=0;m<profile.count;++m)for(std::size_t i=0;i<profile.menus[m]->count;++i){const auto& entry=profile.menus[m]->entries[i];
            check(std::string_view(entry.id)!="handheld-gpu","Retired handheld GPU option stays absent");
            if(std::string_view(name)!="windows"&&std::string_view(name)!="linux"&&std::string_view(name)!="macos")
                check(std::string_view(entry.id)!="upscaling"&&std::string_view(entry.id)!="frame-generation"&&std::string_view(entry.id)!="fsr-processing"&&std::string_view(entry.id)!="fsr-sharpening","No console upscale or frame-generation menu");
        }
        for(const char* page:{"gameplay","controls","display","graphics","audio","interface","online","tweaks","fixes","hd-packs"}){
            check(en::MenuAccess::open(widgets,page,false),"Open each platform category");frame();
            check(!widgets.glyphs().empty()&&!widgets.images().empty(),"Each authored category has bound runtime rows and visible submissions");
        }
    }
    // Each new level drives a distinct input response without indexing outside the retail table.
    PcInputAnalog analog;PcInputDevice device;PcInputConfig config;device.buttons_04=0x80;config.flags=1;
    float previous=0;
    for(int level=0;level<=10;++level){en::set_tweak_steering_sensitivity(level);float filter=0;
        pc_input_analog_453860(analog,filter,device,config,4,16);
        check(level==0||filter>previous,"All eleven sensitivity levels produce distinct steering filter increments");previous=filter;
    }
    en::set_tweak_steering_sensitivity(5);float filter=0;pc_input_analog_453860(analog,filter,device,config,4,16);const float center=filter;
    en::set_tweak_steering_sensitivity(-1);filter=0;pc_input_analog_453860(analog,filter,device,config,4,16);
    check(filter==center,"New center retains exact legacy steering behavior");
    en::set_video_backend(nullptr);
    check(en::MenuAccess::open(widgets,"pause",false),"Return to authored pause");
    press(0x800);press(4);for(unsigned i=0;i<20;++i)frame();
    check(title.u32(0x9ac)==13,"Retry retains the original confirmation lifecycle");
    check(window.f32(0x1280)==117&&window.f32(0x1284)==149&&window.i16(0x36)==406,"Retry uses authored popup geometry");
    press(8);for(unsigned i=0;i<20;++i)frame();
    check(!widgets.visible(),"Cancelling Retry preserves the original return to gameplay");
    check(native_runtime_event_function36_invoke(*runtime,0x49e490,405),"Recreate pause owner after original confirmation exit");root.put32(0x218,3);
    press(1);for(unsigned i=0;i<20;++i)frame();check(widgets.current_menu()=="pause","Reopen authored pause");
    press(0x800);press(0x800);press(0x800);press(4);for(unsigned i=0;i<20;++i)frame();
    check(title.u32(0x9ac)==16,"Quit retains the original confirmation lifecycle");
    press(8);for(unsigned i=0;i<20;++i)frame();
    check(!widgets.visible(),"Cancelling Quit preserves the original return to gameplay");
    check(native_runtime_event_function36_invoke(*runtime,0x49e4c0,405),"Close actual pause owner");
    check(!widgets.visible()&&widgets.glyphs().empty()&&widgets.images().empty()&&widgets.icons().empty(),"Closing clears transient presentation");
    state.title_widgets=nullptr;en::enhancements_menu_reset();
    std::puts("Authored menus: actual pause -> Settings -> Graphics, row order, geometry, disabled animation, platform inventories and teardown passed (host submissions)");
    return 0;
}
int main(int argc,char** argv){try{return run(argc,argv);}catch(const std::exception& error){std::fprintf(stderr,"Authored menu check failed: %s\n",error.what());return 1;}}
