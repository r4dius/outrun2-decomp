#include "menu_runtime.hpp"
#include "menu_profiles_generated.hpp"
#include "platform/frontend_title_widgets.hpp"
#include "settings_rows.hpp"
#include "enhancements_menu.hpp"
#include "tweaks.hpp"
#include "ui_text.hpp"
#include "camera_views.hpp"
#include "view_editor.hpp"
#include "vibration.hpp"
#include "button_icons.hpp"
#include "pack_download.hpp"
#include "texture_packs.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>

#if OR2_ENHANCEMENTS
namespace outrun::enhancements {
using platform::FrontendTitleWidgets;
using driving::Bytes;
using Field=MenuField;
namespace {
std::string slug(std::string_view label){std::string result;for(unsigned char c:label){if(c>='A'&&c<='Z')c+=32;if((c>='a'&&c<='z')||(c>='0'&&c<='9'))result+=char(c);else if(!result.empty()&&result.back()!='-')result+='-';}if(!result.empty()&&result.back()=='-')result.pop_back();return result;}
std::optional<EnhancementsRow> enhancement(std::string_view id){
    static const auto rows=[] {std::vector<std::pair<std::string,EnhancementsRow>> rows;
        for(unsigned i=0;i<=unsigned(EnhancementsRow::SmallObjects);++i){const auto r=EnhancementsRow(i);
            if(r>=EnhancementsRow::PackSlot0&&r<=EnhancementsRow::PackSlot7)continue;
            rows.emplace_back(slug(enhancements_row_label(r)),r);}
        for(auto r:{EnhancementsRow::UnlockCars,EnhancementsRow::UnlockCourses})rows.emplace_back(slug(enhancements_row_label(r)),r);
        // Authored ids kept when a row's label changed (the layouts in assets/enhancements/menu-layouts
        // name the row, not its text): MENU WRAP became MAIN MENU WRAP (2026-11-29) and the Interface
        // page threw "Unbound authored menu entry" as it opened, in a race too.
        rows.emplace_back("menu-wrap",EnhancementsRow::MenuWrap);
        return rows;}();
    for(const auto& item:rows)if(item.first==id)return item.second;return {};
}
std::optional<SettingsOption> video_option(std::string_view id){
    using O=SettingsOption;
    static constexpr std::pair<std::string_view,O> rows[]{{"aspect-ratio",O::Aspect},{"resolution",O::Resolution},{"display-mode",O::DisplayMode},
        {"frame-rate",O::FrameRate},{"graphics-api",O::GraphicsApi},{"anti-aliasing",O::Antialiasing},{"texture-filter",O::Anisotropy},
        {"upscaling",O::Upscaler},{"fsr-processing",O::FsrProcessing},{"fsr-sharpening",O::FsrSharpening},{"frame-generation",O::FrameGeneration},
        {"language",O::Language},{"log-file",O::LogFile}};
    for(auto item:rows)if(item.first==id)return item.second;return {};
}
bool is(std::string_view id,const char* name){return id==name;}
void dirty(Bytes license){license.put8(0x3f4,std::uint8_t(license.u8(0x3f4)|2));}
struct Value {std::vector<std::string> choices;int index{};bool disabled{};};
Value value(const MenuState& state,std::size_t row,Bytes license,const platform::FrontendTextTable& text,bool race){
    Value result;const auto& entry=state.rows[row];const std::string_view id=entry.id;
    if(is(state.menu->id,"custom-view")){
        result.choices=custom_view_choices(CustomViewRow(row),result.index);return result;
    }
    if(is(state.menu->id,"hd-packs")){
        if(is(id,"empty"))return result;
        result.choices=enhancements_choices(EnhancementsRow(state.pack_rows[row]),result.index);return result;
    }
    if(entry.opens[0])return result;
    if(is(id,"vibration")){
        result.choices={"Off","10%","20%","30%","40%","50%","60%","70%","80%","90%","100%"};
        result.index=tweak_on(Tweak::Vibration)?int(tweak_vibration_strength()/10):0;return result;
    }
    if(auto option=video_option(id)){
        if(auto* backend=video_backend())result.choices=settings_choices(*backend,backend->current(),*option,result.index);
        else if(*option==SettingsOption::LogFile){result.choices={"Off","On"};result.index=tweak_on(Tweak::LogFile)?1:0;}
        else{result.choices={"Not Available"};result.disabled=true;}
        return result;
    }
    if(is(id,"camera")||is(id,"speedometer")||is(id,"outrun2sp-difficulty")||is(id,"display-ghost-cars")){
        const unsigned first=is(id,"camera")?3:is(id,"speedometer")?6:is(id,"outrun2sp-difficulty")?8:0x12;
        const unsigned count=is(id,"camera")?3:is(id,"outrun2sp-difficulty")?5:2;
        for(unsigned i=0;i<count;++i){auto* t=text.get(first+i);result.choices.push_back(t?*t:"");}
        result.index=is(id,"camera")?license.i32(0xd8):is(id,"speedometer")?license.i32(0xdc):is(id,"outrun2sp-difficulty")?license.i32(0xe0):license.u8(0xe9);
        if(is(id,"camera")&&custom_view_start_available()){result.choices.push_back("Custom");if(g_camera_views.start_custom)result.index=3;}
        result.disabled=race&&(is(id,"camera")||is(id,"outrun2sp-difficulty"));
    }else if(is(id,"sensitivity")){for(unsigned i=0;i<=10;++i)result.choices.push_back(std::to_string(i));const int level=tweak_steering_sensitivity();result.index=level<0?(std::min(unsigned(license.u8(0xeb)),8u)*10+4)/8:level;}
    else if(is(id,"effects-volume")||is(id,"music-volume")||is(id,"vehicle-volume")){
        for(unsigned i=0;i<=10;++i)result.choices.push_back(std::to_string(i));
        result.index=is(id,"vehicle-volume")?engine_volume():license.i32(is(id,"effects-volume")?0xd4:0xd0);
    }else if(auto r=enhancement(id)){result.choices=enhancements_choices(*r,result.index);result.disabled=enhancements_row_unavailable(*r);}
    else if(!entry.opens[0]&&!is(id,"return-to-game")&&!is(id,"retry")&&!is(id,"quit"))throw std::runtime_error("Unbound authored menu entry: "+std::string(id));
    if(!result.choices.empty())result.index=std::clamp(result.index,0,int(result.choices.size())-1);
    return result;
}
// The ids value() binds (the pages it does not list rows for are left out).
bool value_bound(const MenuDefinition& d,std::string_view id){
    const std::string_view menu=d.id;
    if(std::string_view(d.family)=="dialog")return true;   // drawn by style_dialog (retry / quit confirmations), no value rows
    if(menu=="custom-view"||menu=="hd-packs"||menu=="configuration"||menu=="exit-game")return true;
    for(const char* known:{"return-to-game","retry","quit","vibration","camera","speedometer","outrun2sp-difficulty","display-ghost-cars",
                           "sensitivity","effects-volume","music-volume","vehicle-volume"})if(id==known)return true;
    return video_option(id).has_value()||enhancement(id).has_value();
}
float height(const MenuState& state){const auto& f=state.menu->layout;
    if(!state.menu->auto_fit)return f[Field::Height];
    const float count=std::max(std::min(float(state.rows.size()),f[Field::RowsVisible]),f[Field::MinRows]);
    return std::max(80.f,std::ceil(f[Field::RowsY]+std::max(0.f,count-1)*f[Field::RowsStep]+f[Field::RowsHeight]+f[Field::PaddingBottom]));
}
void clip(std::vector<platform::FrontendGlyph>& glyphs,std::size_t first,float left,float top,float right,float bottom){
    auto at=first;
    for(auto i=first;i<glyphs.size();++i){auto g=glyphs[i];
        if(g.scale_x<=0||g.scale_y<=0)continue;
        if(g.x<left){int trim=int(std::ceil((left-g.x)/g.scale_x));g.left+=trim;g.x+=float(trim)*g.scale_x;}
        if(g.y<top){int trim=int(std::ceil((top-g.y)/g.scale_y));g.top+=trim;g.y+=float(trim)*g.scale_y;}
        if(g.x+float(g.right-g.left)*g.scale_x>right)g.right=g.left+int(std::floor((right-g.x)/g.scale_x));
        if(g.y+float(g.bottom-g.top)*g.scale_y>bottom)g.bottom=g.top+int(std::floor((bottom-g.y)/g.scale_y));
        if(g.right>g.left&&g.bottom>g.top)glyphs[at++]=g;
    }glyphs.resize(at);
}
void reset_video(VideoSettings& s,const VideoSettings& defaults,SettingsOption option){
    using O=SettingsOption;
    switch(option){
    case O::Aspect:s.widescreen=defaults.widescreen;s.wide=defaults.wide;s.aspect_screen=defaults.aspect_screen;break;
    case O::Resolution:s.resolution=defaults.resolution;break;
    case O::DisplayMode:s.fullscreen=defaults.fullscreen;break;
    case O::FrameRate:s.frame_rate=defaults.frame_rate;break;
    case O::Antialiasing:case O::Upscaler:s.antialiasing=defaults.antialiasing;s.fsr=defaults.fsr;break;
    case O::FsrProcessing:s.fsr.quality=defaults.fsr.quality;break;
    case O::FsrSharpening:s.fsr.sharpening=defaults.fsr.sharpening;s.fsr.sharpness=defaults.fsr.sharpness;break;
    case O::FrameGeneration:s.fsr.frame_generation=defaults.fsr.frame_generation;s.fsr.frame_generation_factor=defaults.fsr.frame_generation_factor;break;
    default:break;
    }
}
}

std::vector<std::string> menu_unbound_entries(){
    std::vector<std::string> out;
    for(const auto& p:menu_profiles::Platforms)for(std::size_t m=0;m<p.count;++m){const auto& d=*p.menus[m];
        for(std::size_t r=0;r<d.count;++r){const auto& e=d.entries[r];
            if(e.opens[0]||value_bound(d,e.id))continue;
            out.push_back(std::string(p.id)+"/"+d.id+"/"+e.id);}}
    return out;
}
const MenuPlatform& menu_platform(std::string_view id){
    if(id.empty()){if(auto* name=video_menu_profile())id=name;else{
#if defined(__SWITCH__)
        id="switch-handheld";
#elif defined(OR2_VITA_OPT)
        id="vita-opt";
#elif defined(OR2_VITA)
        id="vita";
#elif defined(__APPLE__)
        id="macos";
#elif defined(OR2_XBOX)
        id="xbox";
#elif defined(__linux__)
        id="linux";
#else
        id="windows";
#endif
    }}
    for(const auto& p:menu_profiles::Platforms)if(p.id==id)return p;
    throw std::runtime_error("Unknown game menu platform: "+std::string(id));
}

bool MenuAccess::open(FrontendTitleWidgets& w,const char* id,bool push){
    if(!w.menu_)w.menu_=std::make_unique<MenuState>();auto& state=*w.menu_;
    state.platform=&menu_platform();const auto* menu=state.platform->find(id);if(!menu)return false;
    if(push&&state.active)state.history.push_back({state.menu,state.selected,state.scroll});
    if(w.list_&&!w.list_->clear_48e440())return false;w.list_.reset();
    state.active=true;state.menu=menu;state.selected=state.scroll=0;state.reset_armed=false;state.rows.clear();state.pack_rows.clear();
    if(is(id,"hd-packs")){
        for(auto row:enhancements_rows(EnhancementsPage::HdPacks,false))if(row!=EnhancementsRow::Back&&row!=EnhancementsRow::Reset){state.rows.push_back({"pack","","",0});state.pack_rows.push_back(unsigned(row));}
    }else for(std::size_t i=0;i<menu->count;++i){const auto& entry=menu->entries[i];
        // Original main-menu-only controls remain absent during a race.
        if(w.globals_.root_state==3&&(is(entry.id,"camera")||is(entry.id,"outrun2sp-difficulty")))continue;
        // EDIT CUSTOM VIEW edits the race's own camera: in the race pause only (r4dius 2026-11-23).
        if(w.globals_.root_state!=3&&is(entry.id,"edit-custom-view"))continue;
        state.rows.push_back(entry);
    }
    if(state.rows.empty())state.rows.push_back({"empty","No packs available","",0});
    w.object_.put32(0x34,0);w.object_.put32(0x9ac,1);
    return window(w);
}
bool MenuAccess::root(FrontendTitleWidgets& w){
    const bool configuration=w.menu_&&w.menu_->configuration_return;
    if(w.menu_){w.menu_->history.clear();w.menu_->configuration_return=false;}
    if(!open(w,configuration?"controls":w.globals_.root_state==3?"pause":"settings",false))return false;
    if(configuration)w.menu_->history.push_back({w.menu_->platform->find("settings"),1,0});
    return true;
}
bool MenuAccess::window(FrontendTitleWidgets& w){
    auto& state=*w.menu_;const auto& f=state.menu->layout;const float h=height(state);
    const bool left=f[Field::LeftVisible]!=0,right=f[Field::RightVisible]!=0;
    const unsigned flags=(left?1u:0u)|(right?2u:0u);
    auto box=w.object_.sub(0x9bc,platform::PcFrontendWindowBytes);
    if(!platform::frontend_window_init_48d0c0(box,w.fonts_,w.text_,w.lines_,"","",std::uint8_t(flags),
        f[Field::X],f[Field::Y],f[Field::Width],h-(flags?32:0),w.layers_.scene_ids[0],0))return false;
    box.put8(0x12a4,0);
    if(left){auto caption=box.sub(0xdec,platform::PcTextWidgetBytes);
        if(!platform::frontend_text_set_48f280(caption,ui_text(state.reset_armed?"CONFIRM?":state.menu->left),9,~0u))return false;
        box.put32(0x127c,is(state.menu->left,"RESET")?12u:5u);
    }
    if(right){auto caption=box.sub(0x960,platform::PcTextWidgetBytes);const auto* back=w.text_.get(0x296);
        if(!platform::frontend_text_set_48f280(caption,back?*back:"BACK",9,~0u))return false;}
    for(auto off:{0xdecu,0x960u}){auto caption=box.sub(off,platform::PcTextWidgetBytes);
        caption.putf(0x38,f[Field::Y]+h+f[Field::FooterY]);caption.putf(0x478,f[Field::FooterScaleX]);caption.putf(0x47c,f[Field::FooterScaleY]);}
    state.drawn_reset_armed=state.reset_armed;state.language=w.language_;return true;
}

std::optional<bool> MenuAccess::control(FrontendTitleWidgets& w,unsigned pc,unsigned& result){
    if(pc==0x4d7440||pc==0x4d7780||pc==0x4d78c0){
        if(!w.menu_)w.menu_=std::make_unique<MenuState>();w.menu_->history.clear();
        w.menu_->configuration_return=false;
        const bool ok=open(w,pc==0x4d7780?"controls":pc==0x4d78c0?"audio":"settings",false);
        w.menu_->history.push_back({w.menu_->platform->find(w.globals_.root_state==3?"pause":"settings"),0,0});result=ok;return ok;
    }
    if(!w.menu_||!w.menu_->active)return {};
    if(pc!=0x4d7300&&pc!=0x4d86f0&&pc!=0x4d8890&&pc!=0x4d89b0)return {};
    auto& state=*w.menu_;const auto previous=state.previous_action;unsigned action{};if(!w.call(0x48f5f0,0,1,action))return false;
    state.previous_action=action;
    if(action==previous){
        if(action<=1||action==6||reset_button_action(action))return true;
        if(action==3||action==5){++state.repeat_ticks;if(state.repeat_ticks<15||(state.repeat_ticks-15)%4)return true;}   // (up / down: the hold repeat below)
    }else state.repeat_ticks=0;
    // Port: a held up / down repeats after 18 frames, every 5 frames, every 3 from 0.8 s, every 2 from
    // 1.55 s. The PC's own stick repeat (48F4F0, every 21 frames) read as too slow and the D-pad, a
    // press only, did not repeat at all (r4dius 2026-11-23).
    {
        const auto& in=w.input_;
        const bool up=(in.direction_held&0x400u)||in.axes[1]<-64,down=(in.direction_held&0x800u)||in.axes[1]>64;
        const unsigned held=down&&!up?4u:up&&!down?2u:12u;
        const bool fresh=held!=state.hold_direction;state.hold_direction=held;
        if((action==2||action==4)&&(fresh||held!=action)){state.hold_ticks=0;state.hold_next=18;}   // a press
        else if(held!=12&&!fresh&&(action==12||action==held)){   // held: the PC's own stick repeat ignored
            action=12;
            if(++state.hold_ticks>=state.hold_next){
                action=held;state.hold_next=state.hold_ticks+(state.hold_ticks<48?5u:state.hold_ticks<93?3u:2u);
            }
        }
    }
    const bool held_repeat=action==state.hold_direction&&state.hold_ticks!=0;
    const auto sound=[&]{unsigned ignored{};return w.service(0x4249f0,w.storage_,0,1,ignored);};
    const auto leave=[&](unsigned target,unsigned flag){state.active=false;w.object_.put32(0x9ac,2);w.object_.put32(0x9b4,target);w.object_.put32(0x9b0,flag);return true;};
    const auto back=[&]{
        if(is(state.menu->id,"custom-view")){if(view_editor_active())view_editor_close(false);view_editor_set_menu(ViewEditorMenu::Closed);}
        if(state.history.empty())return leave(0,2);
        const auto location=state.history.back();state.history.pop_back();
        if(!open(w,location.menu->id,false))return false;state.selected=std::min(location.selected,state.rows.size()-1);state.scroll=location.scroll;
        w.object_.put32(0x34,unsigned(state.selected));return true;
    };
    if(action<=5)state.reset_armed=false;
    if(action==1)return back();
    if(action==2||action==4){
        const int to=int(state.selected)+(action==4?1:-1),count=int(state.rows.size());
        // The settings and pause menus always go round; MAIN MENU WRAP is the main menu's (r4dius
        // 2026-11-23). A held repeat stops at the ends.
        const bool wrap=!held_repeat;
        const auto before=state.selected;
        if(count){state.selected=std::size_t(wrap?(to+count)%count:std::clamp(to,0,count-1));w.object_.put32(0x34,unsigned(state.selected));}
        if(held_repeat&&state.selected==before)return true;
        return sound();
    }
    if(reset_button_action(action)||action==6){
        if(!is(state.menu->left,"RESET"))return true;
        if(!state.reset_armed){state.reset_armed=true;return sound();}state.reset_armed=false;
        std::vector<std::string> keys;auto* backend=video_backend();auto settings=backend?backend->current():VideoSettings{};
        const auto defaults=backend?backend->default_settings():std::optional<VideoSettings>{};
        for(const auto& entry:state.rows){const std::string_view id=entry.id;
            if(auto r=enhancement(id)){const auto own=enhancements_row_keys(*r);keys.insert(keys.end(),own.begin(),own.end());}
            if(auto option=video_option(id)){if(defaults)reset_video(settings,*defaults,*option);
                if(*option==SettingsOption::Anisotropy)keys.push_back("anisotropic_filtering");
                if(*option==SettingsOption::Antialiasing)keys.push_back("transparency_supersampling");
                if(*option==SettingsOption::LogFile)keys.push_back("log_file");}
            if(is(id,"camera")){w.license_.puti(0xd8,2);set_custom_view_start(false);}
            if(is(id,"speedometer"))w.license_.puti(0xdc,0);
            if(is(id,"outrun2sp-difficulty"))w.license_.puti(0xe0,0);
            if(is(id,"display-ghost-cars"))w.license_.put8(0xe9,0);
            if(is(id,"sensitivity")){w.license_.put8(0xeb,4);set_tweak_steering_sensitivity(5);}
            if(is(id,"effects-volume")){w.license_.puti(0xd4,10);if(!w.volume(0x42efa0,128))return false;}
            if(is(id,"music-volume")){w.license_.puti(0xd0,10);unsigned bits{};const float one=1;std::memcpy(&bits,&one,4);if(!w.volume(0x42fc90,bits))return false;}
            if(is(id,"vehicle-volume"))set_engine_volume(EngineVolumeDefault);
        }
        tweaks_reset(keys);if(backend&&defaults)backend->apply(settings);dirty(w.license_);button_icons_request_reload();return sound();
    }
    if(action!=0&&action!=3&&action!=5)return true;
    if(action==0&&(w.globals_.feature_mask&1)&&w.globals_.root_state==3)return leave(0,2);
    if(state.selected>=state.rows.size())return false;
    const auto entry=state.rows[state.selected];const std::string_view id=entry.id;
    if(action==0){
        if(is(id,"return-to-game"))return leave(0,2);
        if(is(id,"retry")||is(id,"quit"))return leave(is(id,"retry")?12:15,1);
        if(is(state.menu->id,"custom-view")){view_editor_close(true);view_editor_set_menu(ViewEditorMenu::Closed);return back();}
        if(is(id,"configuration")){if(!w.config_runner_)return true;state.configuration_return=true;return leave(21,1);}
        if(is(state.menu->id,"hd-packs")){if(is(id,"empty"))return true;return enhancements_activate_pack(EnhancementsRow(state.pack_rows[state.selected]))?sound():true;}
        if(entry.opens[0]){
            if(is(entry.opens,"custom-view")){if(w.globals_.root_state!=3)return true;view_editor_start();if(!view_editor_active())return true;view_editor_set_menu(ViewEditorMenu::Open);}
            return open(w,entry.opens)&&sound();
        }
        return true;
    }
    auto v=value(state,state.selected,w.license_,w.text_,w.globals_.root_state==3);
    if(v.disabled||v.choices.size()<2)return true;
    const bool next=action==5;const int to=v.index+(next?1:-1);if(to<0||to>=int(v.choices.size()))return true;
    bool changed=false;
    if(is(state.menu->id,"custom-view"))changed=view_editor_step(state.selected,next);
    else if(is(id,"vibration")){
        set_tweak(Tweak::Vibration,to!=0);set_tweak_vibration_strength(unsigned(to)*10);
        const auto& path=tweaks_options_path();if(!path.empty())write_options(path,{{"vibration",to?"1":"0"},{"vibration_strength",std::to_string(to*10)}});
        if(to)vibration_pulse();else vibration_stop();changed=true;
    }else if(auto option=video_option(id)){
        if(auto* backend=video_backend()){auto settings=backend->current();changed=settings_change(*backend,settings,*option,next);if(changed)backend->apply(settings);}
    }else if(is(id,"camera")){set_custom_view_start(to==3);w.license_.puti(0xd8,std::min(to,2));changed=true;}
    else if(is(id,"speedometer")){w.license_.puti(0xdc,to);changed=true;}
    else if(is(id,"outrun2sp-difficulty")){w.license_.puti(0xe0,to);changed=true;}
    else if(is(id,"display-ghost-cars")){w.license_.put8(0xe9,std::uint8_t(to));changed=true;}
    else if(is(id,"sensitivity")){set_tweak_steering_sensitivity(to);w.license_.put8(0xeb,std::uint8_t((to*8+5)/10));changed=true;}
    else if(is(id,"vehicle-volume")){set_engine_volume(to);changed=true;}
    else if(is(id,"effects-volume")||is(id,"music-volume")){
        w.license_.puti(is(id,"effects-volume")?0xd4:0xd0,to);const float level=float(to)*.1f;unsigned bits{};std::memcpy(&bits,&level,4);
        if(!w.volume(is(id,"effects-volume")?0x42efa0:0x42fc90,is(id,"effects-volume")?unsigned(level*128):bits))return false;changed=true;
    }else if(auto r=enhancement(id))changed=enhancements_step(*r,next);
    if(changed){dirty(w.license_);return sound();}return true;
}

// A value that cannot change: light grey. The old 9AA0A6 matched the unselected row's 8B9091
// tint and could not be seen (LIGHTING, r4dius 2026-11-23); the normal values are dark (3F474A).
constexpr unsigned DisabledValueColor=0xffd8dcdfu;
bool MenuAccess::display(FrontendTitleWidgets& w){
    auto& state=*w.menu_;
    const auto& profile=menu_platform();if(state.platform!=&profile){
        const auto id=state.menu->id;const auto selected=state.selected;const auto history=state.history;
        if(!open(w,id,false))return false;
        state.history.clear();for(const auto& location:history)if(auto* menu=profile.find(location.menu->id))state.history.push_back({menu,location.selected,location.scroll});
        state.selected=std::min(selected,state.rows.size()-1);
    }
    // Configuration and language changes can recreate native font/widget state.
    // Build only CPU submissions here: no render targets, textures or persistent sprites.
    if(is(state.menu->left,"RESET"))settings_mark_reset_footer();
    if((state.drawn_reset_armed!=state.reset_armed||state.language!=w.language_)&&!window(w))return false;
    w.glyphs_.clear();w.images_.clear();w.icons_.clear();
    const auto& f=state.menu->layout;const float x=f[Field::X],y=f[Field::Y],h=height(state),width=f[Field::Width];
    for(auto off:{0xdecu,0x960u})w.object_.sub(0x9bc+off,platform::PcTextWidgetBytes).putf(0x38,y+h+f[Field::FooterY]);
    platform::FrontendWindowFooterLayout footer;
    footer.text_gap=f[Field::FooterGap];footer.icon_size=f[Field::IconSize];footer.left_icon_x=f[Field::LeftIconX];footer.right_icon_x=f[Field::RightIconX];footer.icon_y=f[Field::IconY];footer.left_text_offset=f[Field::FooterLeftX];footer.right_text_offset=f[Field::FooterRightX];
    if(!platform::frontend_window_display_48c5f0(w.object_.sub(0x9bc,platform::PcFrontendWindowBytes),w.fonts_,w.lines_,w.glyphs_,w.images_,w.icons_,footer))return false;
    const float rx=x+f[Field::RowsX],ry=y+f[Field::RowsY],step=std::max(1.f,f[Field::RowsStep]),bottom=y+h-46;
    const auto visible=std::size_t(std::max(1.f,std::min(f[Field::RowsVisible],1+std::floor((bottom-ry-f[Field::RowsHeight])/step))));
    if(state.selected<state.scroll)state.scroll=state.selected;
    if(state.selected>=state.scroll+visible)state.scroll=state.selected-visible+1;
    state.scroll=std::min(state.scroll,state.rows.size()>visible?state.rows.size()-visible:0);
    const auto print=[&](std::string_view text,float px,float py,float sx,float sy,unsigned color,unsigned alignment,float fit_width=0){
        platform::FrontendTextStyle style;style.scale_x=sx;style.scale_y=sy;style.color=color;style.mode=w.layers_.scene_ids[2];style.flags=alignment;
        const auto first=w.glyphs_.size();if(!platform::frontend_text_draw(w.fonts_.fonts[9],style,{short(px),short(px),short(py)},ui_text(std::string(text)),w.glyphs_))return false;
        if(fit_width>0){float right=px;
            for(auto i=first;i<w.glyphs_.size();++i){const auto& g=w.glyphs_[i];right=std::max(right,g.x+float(g.right-g.left)*g.scale_x);}
            if(right-px>fit_width){const float fit=fit_width/(right-px);for(auto i=first;i<w.glyphs_.size();++i){auto& g=w.glyphs_[i];g.x=px+(g.x-px)*fit;g.scale_x*=fit;}}
        }
        clip(w.glyphs_,first,x+9,y+38,x+width-9,bottom);return true;
    };
    for(std::size_t i=state.scroll;i<state.rows.size()&&i<state.scroll+visible;++i){
        const auto& entry=state.rows[i];const auto v=value(state,i,w.license_,w.text_,w.globals_.root_state==3);const float py=ry+float(i-state.scroll)*step;
        if(py<y+38||py+f[Field::RowsHeight]>bottom)continue;
        const auto color=i==state.selected?0xffffce0au:0xff8b9091u;const float rw=f[Field::RowsWidth],rh=f[Field::RowsHeight];
        w.images_.push_back({0x42d300,0,0x30048,color,int(rx),int(py),0,14,rh,float(w.layers_.scene_ids[1])});
        w.images_.push_back({0x42d300,1,0x30049,color,int(rx+14),int(py),0,rw-28,rh,float(w.layers_.scene_ids[1])});
        w.images_.push_back({0x42d300,0,0x30047,color,int(rx+rw-14),int(py),0,14,rh,float(w.layers_.scene_ids[1])});
        const auto label=is(state.menu->id,"hd-packs")&&!is(entry.id,"empty")?enhancements_row_label(EnhancementsRow(state.pack_rows[i])):entry.label;
        const unsigned label_color=unsigned(f[Field::LabelColor])|0xff000000u,value_color=v.disabled?DisabledValueColor:unsigned(f[Field::ValueColor])|0xff000000u;
        if(!print(label,rx+f[Field::LabelX],py+f[Field::LabelY],f[Field::LabelScaleX],f[Field::LabelScaleY],label_color,1,f[Field::LabelWidth]))return false;
        if(v.choices.empty())continue;
        const float vx=rx+f[Field::ValueX],vy=py+f[Field::ValueY],vw=f[Field::ValueWidth];
        if(entry.kind){
            // Existing gauge animation, with its original native dimensions.
            const float sx=f[Field::SliderScaleX],sy=f[Field::SliderScaleY];
            const float gx=rx+f[Field::SliderX],gy=py+f[Field::SliderY];
            // Native artwork bounds measured by the workbench: audio [13.5,-4.5,122,10], legacy sensitivity [-54.5,-4.5,110,10].
            const float left=entry.kind==1?13.5f:-54.5f,right=entry.kind==1?135.5f:55.5f;
            if(sx>0&&sy>0&&gx+left*sx>=x+9&&gx+right*sx<=x+width-9&&gy-4.5f*sy>=y+38&&gy+5.5f*sy<=bottom)
                w.icons_.push_back({entry.kind==1?0x2c00f8u:0x2c0100u,gx-320,gy-240,int(w.layers_.scene_ids[2]),v.index+(entry.kind==2?1:0),28*sx,sy/sx});
        }else{
            const int align=int(f[Field::ValueAlign]);if(!print(v.choices[std::size_t(v.index)],vx+(align==1?vw*.5f:align==2?vw:0),vy,f[Field::ValueScaleX],f[Field::ValueScaleY],value_color,align==0?1u:align==1?4u:0u))return false;
        }
        if(f[Field::ArrowsVisible]&&!v.disabled)for(unsigned side=0;side<2;++side)if(side?v.index+1<int(v.choices.size()):v.index>0)
            w.images_.push_back({0x42d280,0,0x3004a,~0u,int(vx+(side?vw:0)+f[Field::ArrowsX]),int(vy+f[Field::ArrowsY]),int(side),0,0,float(w.layers_.scene_ids[2])});
    }
    const float sw=std::max(1.f,f[Field::ScrollWidth]),ah=sw*8.f/9.f;
    const float shown=float(std::min(visible,state.rows.size()-state.scroll));
    // Height 0: the down arrow on the last visible row, its bottom 0.5 above the row's bottom, as
    // r4dius set the options windows (scrollbar.height 220.5 for 14 rows of 16): the PC list puts it
    // one row lower, under the last row, which read as too low (2026-11-23).
    const float span=std::max(2*ah,f[Field::ScrollHeight]>0?f[Field::ScrollHeight]:step*std::max(0.f,shown-1)+f[Field::RowsHeight]-2.5f);
    const float ax=rx+f[Field::ScrollX],ay=ry+f[Field::ScrollY];
    const auto scroll_arrow=[&](bool down){const float top=float(int(ay+(down?span-ah:0)));
        if(top<y+38||top+ah>bottom)return;
        if(sw==9)w.images_.push_back({0x42d280,0,0x3004b,~0u,int(ax),int(top),down?2:0,0,0,float(w.layers_.scene_ids[2])});
        else w.images_.push_back({0x42d300,0,0x3004b,~0u,int(ax),int(top+(down?ah:0)),0,sw,down?-ah:ah,float(w.layers_.scene_ids[2])});
    };
    if(state.scroll)scroll_arrow(false);
    if(state.scroll+visible<state.rows.size())scroll_arrow(true);
    w.display_started_=false;return true;
}

bool MenuAccess::style_dialog(FrontendTitleWidgets& w,const char* id,std::string_view body){
    const auto* menu=menu_platform().find(id);if(!menu)return false;const auto& f=menu->layout;
    auto box=w.object_.sub(0x9bc,platform::PcFrontendWindowBytes);
    if(!platform::frontend_window_init_48d0c0(box,w.fonts_,w.text_,w.lines_,"",body,3,f[Field::X],f[Field::Y],f[Field::Width],f[Field::Height]-32,w.layers_.scene_ids[0],0))return false;
    auto text=box.sub(0x4d4,platform::PcTextWidgetBytes);const float x=f[Field::X]+f[Field::BodyX],y=f[Field::Y]+f[Field::BodyY];
    const float width=f[Field::BodyWidth]>0?f[Field::BodyWidth]:f[Field::Width]-28,height=f[Field::BodyHeight]>0?f[Field::BodyHeight]:f[Field::Height]-108;
    if(!platform::frontend_text_box_48f1b0(text,menu->body[0]?menu->body:body,255,{int(x),int(y),int(x+width),int(y+height)},1,9,w.layers_.scene_ids[0],0xff000000,f[Field::BodyScaleX],f[Field::BodyScaleY]))return false;
    text.putf(0x34,x);text.putf(0x38,y);return true;
}
bool MenuAccess::configuration_window(FrontendTitleWidgets& w,std::string_view title,std::string_view body,unsigned flags,unsigned layer,unsigned decoration,float native_bottom){
    const auto* menu=menu_platform().find("configuration");if(!menu)return false;const auto& f=menu->layout;
    // The PC draws the button rows at its own places: the window reaches at least its bottom edge,
    // else the authored height cut the last rows (r4dius 2026-11-23: BUTTONS must fit its rows).
    const float height=std::max(f[Field::Height]-((flags&7)?32:0),native_bottom-f[Field::Y]);
    return platform::frontend_window_init_48d0c0(w.object_.sub(0x9bc,platform::PcFrontendWindowBytes),w.fonts_,w.text_,w.lines_,title,body,std::uint8_t(flags),f[Field::X],f[Field::Y],f[Field::Width],height,layer,std::uint8_t(decoration));
}
}

#endif
