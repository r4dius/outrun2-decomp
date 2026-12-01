#include "enhancements/gameplay_debug_overlay.hpp"
#include "runtime/host_platform.hpp"
#include "platform/gameplay_diagnostics.hpp"
// Options > Settings enhancement rows (port addition): the shared video
// settings helpers and the row steps, with and without a platform backend.
#include "enhancements/settings_rows.hpp"
#include "enhancements/language.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/vibration.hpp"
#include "enhancements/vibration_calc.hpp"
#include "enhancements/dualsense_haptics.hpp"
#include "enhancements/hud_toggle.hpp"
#include "enhancements/camera_views.hpp"
#include "enhancements/view_editor.hpp"
#include "enhancements/ui_text.hpp"
#include "enhancements/pad_layout.hpp"
#include "enhancements/cd_switcher.hpp"
#include "enhancements/button_icons.hpp"
#include "enhancements/texture_packs.hpp"
#include "enhancements/arcade_models.hpp"
#include <zlib.h>
#include <cctype>
#include <map>
#include "enhancements/enhancements_menu.hpp"
#include <chrono>
#include <thread>
#include "enhancements/fireworks.hpp"
#include "enhancements/node_lists.hpp"
#include "enhancements/draw_distance.hpp"
#include <map>
#include <iterator>
#include "enhancements/music_wav.hpp"
#include "enhancements/music_flac.hpp"
#include "enhancements/sky_glow.hpp"
#include "enhancements/draw_sort.hpp"
#include "enhancements/camera_znear.hpp"
#include <memory>
#include "platform/native_runtime.hpp"
#include "enhancements/boot_logos.hpp"
#include "platform/pc_sprite_2d.hpp"
#include "platform/sprite_2d_runtime.hpp"
#include "enhancements/video.hpp"
#include "enhancements/gpu_backend.hpp"
#include "enhancements/frame_rate.hpp"
#include "enhancements/hud_widescreen.hpp"
#include "platform/pc_screen.hpp"
#include <cmath>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include "platform/runtime_platform.hpp"
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace en=outrun::enhancements;
namespace {
unsigned checks=0;
void check(bool ok,const char* message){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}

struct FakeBackend final : en::VideoBackend {
    en::VideoSettings s{false,{640,480},en::Antialiasing::Off};
    unsigned applied{};
    bool widescreen_available()const override{return true;}
    std::vector<std::uint32_t> heights()const override{return {480,720};}
    std::vector<en::Antialiasing> antialiasing_modes()const override{return {en::Antialiasing::Off,en::Antialiasing::Fxaa};}
    en::VideoSettings current()const override{return s;}
    void apply(const en::VideoSettings& v)override{s=v;++applied;}
};
// The Switch's rows: no MSAA 4x, the handheld GPU clock.
struct HandheldBackend final : en::VideoBackend {
    en::VideoSettings s{false,{960,720},en::Antialiasing::Msaa4x};
    bool widescreen_available()const override{return true;}
    std::vector<std::uint32_t> heights()const override{return {360,720};}
    std::vector<en::Antialiasing> antialiasing_modes()const override{return {en::Antialiasing::Off,en::Antialiasing::Fxaa,en::Antialiasing::Msaa2x};}
    std::vector<std::uint32_t> handheld_gpu_clocks()const override{return {0,384};}
    en::VideoSettings current()const override{return s;}
    void apply(const en::VideoSettings& v)override{s=v;}
};
}

// HD frames field by field (HdVibration has padding after its cue byte: memcmp would read it).
bool same_hd(const en::HdVibration& x,const en::HdVibration& y){
    auto f=[](const en::HdVibrationFrame& p,const en::HdVibrationFrame& q){
        return p.amp_low==q.amp_low&&p.freq_low==q.freq_low&&p.amp_high==q.amp_high&&p.freq_high==q.freq_high;};
    return f(x.left,y.left)&&f(x.right,y.right)&&x.cue==y.cue;
}
int main(){
    // texture_packs: OutRun2006Tweaks' names (XXH32 of the DDS, original size), lookup without case
    {const std::uint8_t abc[]{'a','b','c'};
     check(en::xxh32(nullptr,0)==0x02CC5D05u&&en::xxh32(abc,3)==0x32D153FFu,"xxh32 reference values");
     check(en::texture_pack_name(0x1F77CB88u,128,128)=="1F77CB88_128x128.dds","pack file name");
     std::vector<std::uint8_t> dds(160,0);std::memcpy(dds.data(),"DDS ",4);
     const std::uint32_t h=64,w=128;std::memcpy(dds.data()+12,&h,4);std::memcpy(dds.data()+16,&w,4);
     const auto name=en::texture_pack_name(en::xxh32(dds.data(),dds.size()),w,h);
     const auto dir=std::filesystem::temp_directory_path()/"test_enhancements_packs";
     // a pack DDS of w x h texels: its pixel format (flags, FourCC, bits, masks) and texels
     const auto pack_dds=[](std::uint32_t pw,std::uint32_t ph,std::uint32_t flags,const char* four,std::uint32_t bits,
                            std::array<std::uint32_t,4> masks,const std::vector<std::uint8_t>& texels){
         std::string f(128,'\0');std::memcpy(f.data(),"DDS ",4);
         const std::uint32_t head[]{124,0x100f,ph,pw};std::memcpy(f.data()+4,head,sizeof head);
         const std::uint32_t pf[]{32,flags,0,bits};std::memcpy(f.data()+76,pf,sizeof pf);
         if(four)std::memcpy(f.data()+84,four,4);
         std::memcpy(f.data()+92,masks.data(),16);
         return f+std::string(texels.begin(),texels.end());};
     const auto put=[](const std::filesystem::path& p,const std::string& s){std::ofstream f(p,std::ios::binary);f<<s;};
     std::filesystem::remove_all(dir);std::filesystem::create_directories(dir/"textures"/"load"/"SPR_TEST_EXST");
     // A8B8G8R8 (the HD GUI Pack's): made A8R8G8B8, R and B exchanged
     put(dir/"textures"/"load"/"SPR_TEST_EXST"/("3_"+name),pack_dds(1,1,0x41,nullptr,32,{0xffu,0xff00u,0xff0000u,0xff000000u},{1,2,3,4}));
     en::texture_packs_set_root(dir.string());
     check(en::texture_packs_file_count()==1,"packs: one file listed");
     auto hit=en::texture_pack_find("spr_test_Exst",3,dds.data(),dds.size(),nullptr);
     check(hit&&hit->dds.size()==132,"packs: the <xst>/<index>_ file, names without case");
     check(hit&&hit->dds[92]==0u&&hit->dds[94]==0xffu&&hit->dds[128]==3u&&hit->dds[129]==2u&&hit->dds[130]==1u&&hit->dds[131]==4u,
           "packs: an A8B8G8R8 file made A8R8G8B8");
     check(!en::texture_pack_find("spr_test_Exst",4,dds.data(),dds.size(),nullptr)&&!en::texture_pack_find("spr_other",3,dds.data(),dds.size(),nullptr),
           "packs: another index or file: none");
     // arcade_textures: textures/arcade found by name after textures/load, only with the tweak on
     std::vector<std::uint8_t> dds2=dds;dds2[150]=1;
     const auto name2=en::texture_pack_name(en::xxh32(dds2.data(),dds2.size()),w,h);
     std::filesystem::create_directories(dir/"textures"/"arcade"/"cs_CS_TEST_pmt");
     put(dir/"textures"/"arcade"/"cs_CS_TEST_pmt"/name2,pack_dds(2,1,0x41,nullptr,32,{0xff0000u,0xff00u,0xffu,0xff000000u},{9,9,9,9,8,8,8,8}));
     put(dir/"textures"/"arcade"/"cs_CS_TEST_pmt"/name,pack_dds(4,4,4,"DXT1",0,{0,0,0,0},std::vector<std::uint8_t>(8,7)));
     en::texture_packs_set_root((dir/"none").string());en::texture_packs_set_root(dir.string());
     check(en::tweak_on(en::Tweak::ArcadeTextures)&&std::string(en::tweak_key(en::Tweak::ArcadeTextures))=="arcade_textures","arcade_textures: on by default");
     check(en::texture_packs_file_count()==3,"arcade: its files counted with the tweak on");
     hit=en::texture_pack_find_any(dds2.data(),dds2.size());
     check(hit&&hit->dds.size()==136&&hit->dds[128]==9u,"arcade: a 3D texture from textures/arcade");
     hit=en::texture_pack_find_any(dds.data(),dds.size());
     check(hit&&hit->dds.size()==132,"arcade: textures/load wins over the arcade pack");
     // the Steam game's pc/textures/load when the launch folder has none; a format no reader takes: skipped
     {const auto other=std::filesystem::temp_directory_path()/"test_enhancements_packs_pc";
      std::filesystem::remove_all(other);std::filesystem::create_directories(other/"pc"/"textures"/"load");
      put(other/"pc"/"textures"/"load"/name,pack_dds(1,1,4,"DX10",0,{0,0,0,0},[]{std::vector<std::uint8_t> v(20+16,0);v[0]=98;return v;}()));
      put(other/"pc"/"textures"/"load"/name2,pack_dds(1,1,0x40,nullptr,16,{0xf800u,0x7e0u,0x1fu,0},{0x00,0xf8}));
      en::texture_packs_set_root(other.string());
      check(!en::texture_pack_find_any(dds.data(),dds.size()),"packs: an unreadable format (BC7) skipped, the original kept");
      hit=en::texture_pack_find_any(dds2.data(),dds2.size());
      check(hit&&hit->dds.size()==132&&hit->dds[130]==255u&&hit->dds[128]==0u,"packs: pc/textures/load, an R5G6B5 file made A8R8G8B8");
      std::filesystem::remove_all(other);en::texture_packs_set_root(dir.string());}
     en::set_tweak(en::Tweak::ArcadeTextures,false);
     check(!en::texture_pack_find_any(dds2.data(),dds2.size())&&en::texture_packs_file_count()==1,"arcade off: the PC's texture");
     en::set_tweak(en::Tweak::ArcadeTextures,true);
     {int index=-1;const auto v=en::enhancements_choices(en::EnhancementsRow::Textures,index);
      const auto g=en::enhancements_rows(en::EnhancementsPage::Graphics,false);
      check(v==std::vector<std::string>{"PC","Arcade"}&&index==1&&std::find(g.begin(),g.end(),en::EnhancementsRow::Textures)!=g.end(),
            "arcade_textures: TEXTURES PC / Arcade in GRAPHICS");}
     check(en::arcade_texture_dds((dir/"none").string(),0x005D31A6u,128,32).empty()&&en::arcade_texture_dds(dir.string(),1u,1,1).empty(),
           "arcade files: none without the files or a table entry");
     en::texture_packs_set_root((dir/"none").string());std::filesystem::remove_all(dir);}
    // arcade files read on the fly against the DDS pack made by arcade_pack.py from the same files
    // (local check, Sega data: OR2_ARCADE_DATA = Jennifer/data, OR2_ARCADE_PACK = textures/arcade)
    if(const char* data=std::getenv("OR2_ARCADE_DATA"),*pack=std::getenv("OR2_ARCADE_PACK");data&&pack){
        unsigned n=0,same=0;
        for(const auto& it:std::filesystem::recursive_directory_iterator(pack)){
            if(!it.is_regular_file())continue;
            const auto name=it.path().filename().string();unsigned hash=0,w=0,h=0;
            if(std::sscanf(name.c_str(),"%X_%ux%u.dds",&hash,&w,&h)!=3)continue;
            std::ifstream f(it.path(),std::ios::binary);const std::vector<std::uint8_t> want((std::istreambuf_iterator<char>(f)),{});
            ++n;if(en::arcade_texture_dds(data,hash,w,h)==want)++same;else std::printf("arcade differs: %s\n",name.c_str());
        }
        std::printf("arcade files: %u of %u textures as the pack\n",same,n);
        check(n>0&&same==n,"arcade files: every texture as the pack");
    }
    // arcade models converted on the fly against tools/arcade/arcade_models_all.py's files (local check,
    // Sega data: OR2_ARCADE_DATA = Jennifer/data, OR2_ARCADE_MODELS = its output, lower-case PC paths,
    // OR2_PC_GAME = the PC game folder for the merged files)
    if(const char* data=std::getenv("OR2_ARCADE_DATA"),*models=std::getenv("OR2_ARCADE_MODELS");data&&models){
        unsigned n=0,same=0;
        std::map<std::string,std::string> pc_files;   // lower-case relative path -> the PC file
        if(const char* game=std::getenv("OR2_PC_GAME"))
            for(const auto& it:std::filesystem::recursive_directory_iterator(game))if(it.is_regular_file()){
                auto rel=std::filesystem::relative(it.path(),game).generic_string();
                for(auto& c:rel)c=char(std::tolower(static_cast<unsigned char>(c)));
                pc_files[rel]=it.path().string();}
        for(const auto& it:std::filesystem::recursive_directory_iterator(models)){
            if(!it.is_regular_file())continue;
            std::ifstream f(it.path(),std::ios::binary);const std::vector<std::uint8_t> sz((std::istreambuf_iterator<char>(f)),{});
            std::vector<std::uint8_t> want(256u*1024u*1024u);uLongf wn=uLongf(want.size());
            if(uncompress(want.data(),&wn,sz.data(),uLong(sz.size()))!=Z_OK)continue;
            want.resize(wn);
            std::vector<std::uint8_t> got;++n;
            const auto rel=std::filesystem::relative(it.path(),models).generic_string();
            const auto pc=pc_files.find(rel);
            if(en::arcade_model_file(data,rel,pc==pc_files.end()?std::string():pc->second,got)&&got==want)++same;
            else{
                std::size_t at=0;while(at<got.size()&&at<want.size()&&got[at]==want[at])++at;
                std::printf("arcade model differs: %s (%zu vs %zu bytes, first at 0x%zx)\n",it.path().filename().string().c_str(),got.size(),want.size(),at);
            }
        }
        std::printf("arcade models: %u of %u files as tools/arcade\n",same,n);
        check(n>0&&same==n,"arcade models: every file as tools/arcade");
        // the PC cars with the arcade lighting: OR2_ARCADE_PC_LIGHTING = arcade_models_all.py --pc-lighting's output
        if(const char* pcl=std::getenv("OR2_ARCADE_PC_LIGHTING")){
            unsigned m=0,good=0,tabled=0,table_good=0;
            for(const auto& it:std::filesystem::recursive_directory_iterator(pcl)){
                if(!it.is_regular_file())continue;
                std::ifstream f(it.path(),std::ios::binary);const std::vector<std::uint8_t> sz((std::istreambuf_iterator<char>(f)),{});
                std::vector<std::uint8_t> want(64u*1024u*1024u);uLongf wn=uLongf(want.size());
                if(uncompress(want.data(),&wn,sz.data(),uLong(sz.size()))!=Z_OK)continue;
                want.resize(wn);++m;
                const auto rel=std::filesystem::relative(it.path(),pcl).generic_string();
                const auto pc=pc_files.find(rel);std::vector<std::uint8_t> got;
                if(pc!=pc_files.end()&&en::arcade_pc_lighting_file(data,rel,pc->second,got)&&got==want)++good;
                else std::printf("PC car lighting differs: %s (%zu vs %zu bytes)\n",rel.c_str(),got.size(),want.size());
                // the built-in table (car_lighting_table.inc): the same file without the arcade data
                if(std::vector<std::uint8_t> table;pc!=pc_files.end()&&en::car_lighting_builtin_file(rel,pc->second,table)){
                    ++tabled;if(table==want)++table_good;else std::printf("built-in car lighting differs: %s\n",rel.c_str());
                }
            }
            std::printf("PC car lighting: %u of %u files as tools/arcade, built-in table %u of %u\n",good,m,table_good,tabled);
            check(m>0&&good==m,"PC car lighting: every file as tools/arcade");
            check(tabled==m&&table_good==tabled,"PC car lighting: the built-in table gives every file");
        }
    }
    check(en::resolution_label({1920,1080})=="1920x1080","label is the size");
    check(en::resolution_at(1080,true)==en::Resolution{1920,1080}&&en::resolution_at(1080,false)==en::Resolution{1440,1080},"width follows the aspect");
    check(en::resolution_at(480,true)==en::Resolution{854,480}&&en::resolution_at(504,true)==en::Resolution{896,504},"16:9 widths rounded to even");
    en::Antialiasing a{};
    check(en::parse_antialiasing("4",a)&&a==en::Antialiasing::Msaa4x,"legacy MSAA value");
    check(en::parse_antialiasing("fxaa",a)&&a==en::Antialiasing::Fxaa,"FXAA value");
    check(!en::parse_antialiasing("bogus",a),"unknown AA value refused");
    en::Resolution r{};
    check(en::parse_resolution("1920x1080",r)&&r==en::Resolution{1920,1080},"resolution value");
    check(!en::parse_resolution("1920",r)&&!en::parse_resolution("10x10",r),"bad resolution refused");
    check(en::nearest_height({480,720,1080},1000)==1080&&en::nearest_height({},700)==700,"nearest height");

    const std::string path="test_enhancements_options.ini";
    {std::ofstream f(path,std::ios::binary);f<<"# comment\nreflections=1\nwidescreen=0\n";}
    check(en::write_options(path,{{"widescreen","1"},{"antialiasing","fxaa"}}),"options written");
    {std::ifstream f(path,std::ios::binary);std::stringstream t;t<<f.rdbuf();
     check(t.str()=="# comment\nreflections=1\nwidescreen=1\nantialiasing=fxaa\n","options rewritten in place, missing key appended");}
    std::remove(path.c_str());

    // Without a backend (or before the Settings screen listed its rows) a step does nothing.
    unsigned sounds=0;const auto sound=[&]{++sounds;return true;};
    check(en::settings_step(0,true,sound)&&sounds==0,"no backend: no added row");
    FakeBackend backend;en::set_video_backend(&backend);
    check(en::settings_step(0,true,sound)&&sounds==0&&backend.applied==0,"rows exist only once the Settings screen listed them");
    en::set_video_backend(nullptr);
    // 16:9 HUD (hud_widescreen): nothing moves at 4:3; at 16:9 the side parts move out by 106.67 PC units.
    {
        namespace pf=outrun::platform;
        pf::g_pc_view_half_width=320.0f;
        en::HudSidesScope edges(en::HudSides::Edges);
        check(en::hud_side()==0.0f&&en::hud_shift(en::HudSides::Edges,10.0f)==0.0f&&en::hud_projected_x(-100.0f)==-100.0f,"4:3 HUD unchanged");
        std::array<std::uint8_t,64> m{};float x=12.5f;std::memcpy(m.data()+48,&x,4);const auto before=m;
        en::hud_shift_matrix(en::HudSides::Edges,m);check(m==before,"4:3 sprite part unchanged");
        pf::g_pc_view_half_width=480.0f*16.0f/9.0f*0.5f;
        const float side=en::hud_side();
        check(std::fabs(side-106.6667f)<0.01f,"16:9 side");
        check(en::hud_shift(en::HudSides::Edges,100.0f)==-side&&en::hud_shift(en::HudSides::Edges,320.0f)==0.0f&&en::hud_shift(en::HudSides::Edges,500.0f)==side,"edges by thirds");
        check(en::hud_group(100.0f)==en::HudSides::Left&&en::hud_group(320.0f)==en::HudSides::Off&&en::hud_group(460.0f)==en::HudSides::Right,"a number moves as one");
        check(en::hud_shift(en::HudSides::Right,300.0f)==side&&en::hud_shift(en::HudSides::Off,10.0f)==0.0f,"forced and off placements");
        check(std::fabs(en::hud_projected_x(-240.0f)+320.0f)<0.01f,"projected marks follow the Hor+ scene");
        en::hud_shift_matrix(en::HudSides::Edges,m);std::memcpy(&x,m.data()+48,4);check(std::fabs(x-(12.5f-side))<0.001f,"sprite part moved left");
        {en::HudSidesScope off(en::HudSides::Off);check(en::hud_sides()==en::HudSides::Off,"nested scope");}
        check(en::hud_sides()==en::HudSides::Edges,"scope restored");
        en::set_hud_full_width(true);check(en::hud_full_width(),"full width in a 16:9 race");
        pf::g_pc_view_half_width=320.0f;check(!en::hud_full_width(),"never at 4:3");en::set_hud_full_width(false);
    }
    // 21:9 / 32:9 (WideAspect): widths, options, the ASPECT RATIO row, the wider HUD side.
    {
        en::VideoSettings v{true,{1920,1080},en::Antialiasing::Off};
        check(en::resolution_at(1080,v)==en::Resolution{1920,1080}&&en::aspect_label(v)==std::string("16:9"),"16:9 by default");
        v.wide=en::WideAspect::R21x9;check(en::resolution_at(1080,v)==en::Resolution{2560,1080}&&en::resolution_at(720,v)==en::Resolution{1708,720},"21:9 is 64:27, even widths");
        v.wide=en::WideAspect::R32x9;check(en::resolution_at(1080,v)==en::Resolution{3840,1080}&&en::resolution_at(2160,v)==en::Resolution{7680,2160},"32:9 widths");
        v.widescreen=false;check(en::resolution_at(1080,v)==en::Resolution{1440,1080}&&en::aspect_label(v)==std::string("4:3"),"4:3 ignores the wide shape");
        check(en::parse_aspect("21:9",v)&&v.widescreen&&v.wide==en::WideAspect::R21x9,"aspect=21:9");
        check(en::parse_aspect("4:3",v)&&!v.widescreen&&!en::parse_aspect("5:4",v),"aspect=4:3, unknown refused");
        {en::VideoSettings a{},b{},c{};
         check(en::GpuVideoBackend::parse_option("widescreen","0",a)&&!a.widescreen,"widescreen=0 alone is 4:3");
         en::GpuVideoBackend::parse_option("widescreen","0",b);en::GpuVideoBackend::parse_option("aspect","16:9",b);
         en::GpuVideoBackend::parse_option("aspect","4:3",c);en::GpuVideoBackend::parse_option("widescreen","1",c);
         check(b.widescreen&&!c.widescreen,"an explicit aspect wins in either order");}
        {// GRAPHICS API (PC ports): listed from two APIs, the launch one without "(Restart)".
         en::GpuVideoBackend gpu("",en::VideoSettings{});
         const auto none=en::settings_options(gpu);
         check(std::find(none.begin(),none.end(),en::SettingsOption::GraphicsApi)==none.end(),"no API row without APIs");
         gpu.set_graphics_apis({{"vulkan","Vulkan"},{"d3d11","Direct3D 11"}},0);
         const auto options=en::settings_options(gpu);
         check(std::find(options.begin(),options.end(),en::SettingsOption::GraphicsApi)!=options.end(),"API row with two APIs");
         int index=-1;const auto c=en::settings_choices(gpu,gpu.current(),en::SettingsOption::GraphicsApi,index);
         check(c.size()==2&&index==0&&c[0]=="Vulkan"&&c[1]=="Direct3D 11 (Restart)","API choices");
         auto s=gpu.current();check(en::settings_change(gpu,s,en::SettingsOption::GraphicsApi,true)&&s.api==1&&gpu.needs_restart(s),"API change needs a restart");}
        struct Wide final : en::VideoBackend {
            en::VideoSettings s{false,{640,480},en::Antialiasing::Off};
            bool widescreen_available()const override{return true;}
            float output_aspect()const override{return 4.f;}   // an output as wide as 32:9 (true widths)
            std::vector<std::uint32_t> heights()const override{return {480,720};}
            std::vector<en::Antialiasing> antialiasing_modes()const override{return {en::Antialiasing::Off};}
            en::VideoSettings current()const override{return s;}
            void apply(const en::VideoSettings& n)override{s=n;}
        } wide;
        int index=-1;auto c=en::settings_choices(wide,wide.s,en::SettingsOption::Aspect,index);
        check(c.size()==4&&c[0]=="4:3 Original"&&c[2]=="21:9 Ultra Wide"&&c[3]=="32:9 Ultra Wide+"&&index==0,"aspect row lists the platform's shapes");
        auto e=wide.s;e.resolution={960,720};
        check(en::settings_change(wide,e,en::SettingsOption::Aspect,true)&&en::settings_change(wide,e,en::SettingsOption::Aspect,true),"two steps right");
        check(e.widescreen&&e.wide==en::WideAspect::R21x9&&e.resolution==en::Resolution{1708,720},"21:9 at the same height");
        c=en::settings_choices(wide,e,en::SettingsOption::Resolution,index);check(c.size()==2&&c[0]=="1138x480"&&index==1,"resolutions in the shape");
        FakeBackend narrow;c=en::settings_choices(narrow,narrow.s,en::SettingsOption::Aspect,index);check(c.size()==4&&c[3]=="32:9 Ultra Wide+","every shape on every platform");
        en::set_video_backend(&wide);wide.s=e;
        check(en::wide_screen_width(480.f)==480.f*64.f/27.f,"host screen width in the backend's shape");
        en::set_video_backend(nullptr);check(en::wide_screen_width(480.f)==480.f*16.f/9.f,"16:9 without a backend");
        namespace pf=outrun::platform;pf::g_pc_view_half_width=480.f*64.f/27.f*0.5f;
        check(std::fabs(en::hud_side()-248.889f)<0.01f&&std::fabs(en::hud_projected_x(-240.f)+426.667f)<0.01f,"21:9 side and projected marks");
        pf::g_pc_view_half_width=320.0f;
        check(!en::ui_layer_flush(),"no early flush");
        {en::UiLayerFlushScope a;{en::UiLayerFlushScope b;}check(en::ui_layer_flush(),"nested flush scope");}
        check(!en::ui_layer_flush(),"flush scope restored");
    }
    // Letterbox: a shape wider than the output keeps the output size, rendered width x width / aspect.
    {
        en::VideoSettings v{true,{1920,1080},en::Antialiasing::Off};v.wide=en::WideAspect::R21x9;
        const float tv=16.f/9.f;
        check(en::resolution_at(1080,v,tv)==en::Resolution{1920,1080}&&en::render_size({1920,1080},v)==en::Resolution{1920,810},"21:9 on a 16:9 output");
        v.wide=en::WideAspect::R32x9;check(en::resolution_at(1080,v,tv)==en::Resolution{1920,1080}&&en::render_size({1920,1080},v)==en::Resolution{1920,540},"32:9 on a 16:9 output");
        check(en::resolution_at(1080,v,64.f/27.f)==en::Resolution{2560,1080}&&en::render_size({2560,1080},v)==en::Resolution{2560,720},"32:9 on a 21:9 monitor");
        check(en::resolution_at(1080,v,4.f)==en::Resolution{3840,1080}&&en::render_size({3840,1080},v)==en::Resolution{3840,1080},"32:9 on a 32:9 monitor");
        v.widescreen=false;check(en::render_size({1440,1080},v)==en::Resolution{1440,1080},"4:3 unchanged");
        v.widescreen=true;v.wide=en::WideAspect::R16x9;check(en::render_size({854,480},v)==en::Resolution{854,480},"16:9 unchanged");
        auto same=[](en::FrameLayout l,std::uint32_t fw,int x,int y,int w,int h){return l.frame_width==fw&&l.x==x&&l.y==y&&l.width==w&&l.height==h;};
        check(same(en::frame_layout(1440,1080,false,tv,1280,720),1280,160,0,960,720),"4:3 frame");
        check(same(en::frame_layout(1920,1080,true,tv,1280,720),1280,0,0,1280,720)&&same(en::frame_layout(0,0,true,tv,1280,720),1280,0,0,1280,720),"16:9 frame");
        check(same(en::frame_layout(1920,810,true,tv,1280,720),1280,0,90,1280,540),"21:9 letterboxed");
        check(same(en::frame_layout(1920,540,true,tv,1280,720),1280,0,180,1280,360),"32:9 letterboxed");
        check(same(en::frame_layout(2560,1080,true,64.f/27.f,1280,720),1706,0,0,1706,720),"21:9 on an ultrawide output");
        check(same(en::frame_layout(2560,720,true,64.f/27.f,1280,720),1706,0,120,1706,480),"32:9 letterboxed on a 21:9 output");
    }
    // LANGUAGE (language.hpp): outrun2006.ini in 40E4D0's "KEY = value" form, the row, the live call.
    {
        check(en::language_ini_text("LANGUAGE = 0\r\n",3)=="LANGUAGE = 3\r\n","value replaced, spacing kept");
        check(en::language_ini_text("DX/FOG = 1\nLANGUAGE\t=\t1\nDX/WINDOWED = 257\n",4)=="DX/FOG = 1\nLANGUAGE\t=\t4\nDX/WINDOWED = 257\n","other keys kept");
        check(en::language_ini_text("DX/FOG = 1",2)=="DX/FOG = 1\r\nLANGUAGE = 2\r\n"&&en::language_ini_text("",1)=="LANGUAGE = 1\r\n","missing key appended");
        check(en::language_ini_text("XLANGUAGE = 1\nLANGUAGE = 0\n",2)=="XLANGUAGE = 1\nLANGUAGE = 2\n","whole key only");
        check(!en::language_available()&&!en::language_step(true),"no row without a target");
        const std::string ini="test_enhancements_outrun2006.ini";
        {std::ofstream f(ini,std::ios::binary);f<<"LANGUAGE = 0\r\n";}
        std::uint32_t applied=99;en::set_language_target(ini,0,[&](std::uint32_t l){applied=l;});
        int index=-1;auto c=en::language_choices(index);
        check(c.size()==5&&c[1]=="French"&&c[4]=="Spanish"&&index==0,"five shipped languages");
        // ui_text: the added rows in the five languages, in the fonts' character table
        check(en::ui_text("RESOLUTION",0)=="RESOLUTION"&&en::ui_text("RESOLUTION",1)=="R\xa9SOLUTION"&&en::ui_text("RESOLUTION",2)=="AUFL\xb3SUNG"
              &&en::ui_text("RESOLUTION",3)=="RISOLUZIONE"&&en::ui_text("RESOLUTION",4)=="RESOLUCI\xb1N","ui_text: a label, accents in the game's table");
        check(en::ui_text("Off",1)=="Non"&&en::ui_text("On",2)=="An"&&en::ui_text("On",3)=="S\x92"&&en::ui_text("Off",4)=="No","ui_text: on / off are the game's words");
        check(en::ui_text("French",0)=="Fran\xa0""ais"&&en::ui_text("Spanish",2)=="Espa\xcc""ol","ui_text: language names in their own language");
        check(en::ui_text("Down 4",3)=="Gi\x9a 4"&&en::ui_text("Up 10",1)=="Haut 10"&&en::ui_text("1280x720",2)=="1280x720"&&en::ui_text("FXAA",4)=="FXAA",
              "ui_text: angle words with their number, other text kept");
        check(en::ui_text("CANCEL",9)=="CANCEL"&&en::ui_text("HEIGHT")=="HEIGHT","ui_text: English for an unknown language and the selected English");
        // button_icons: the window keys' pad buttons, the PNG / DXT5 path and the keyboard fallback
        {using F=en::ButtonFamily;
         auto name=[](F f,std::uint16_t s){const char* n=en::button_icon_name(f,s);return std::string(n?n:"-");};
         check(name(F::PlayStation,0x13b)=="cross"&&name(F::PlayStation,0x13a)=="circle"&&name(F::Xbox,0x13b)=="a"&&name(F::Xbox,0x13a)=="b"
               &&name(F::Switch,0x13b)=="a"&&name(F::Switch,0x13a)=="b","button_icons: Enter confirm, Esc back (Cross / Circle, A / B)");
         check(name(F::PlayStation,0x139)=="square"&&name(F::Xbox,0x138)=="y"&&name(F::Switch,0x139)=="y"&&name(F::Switch,0x138)=="x"&&name(F::Switch,0x135)=="zr"&&name(F::Switch,0x13d)=="dpad_up"
               &&name(F::Xbox,0x137)=="dpad_left","button_icons: F1 / F2 the left / top face buttons, Tab ZR, the arrows the D-pad");
         check(name(F::Vita,0x13b)=="cross"&&name(F::Vita,0x138)=="triangle"&&name(F::Vita,0x135)=="-"&&std::string(en::button_family_dir(F::Vita))=="vita",
               "button_icons: the Vita, Cross confirms, F2 Triangle, no R2 for Tab");
         check(name(F::None,0x13b)=="-"&&name(F::PlayStation,0x134)=="-"&&name(F::PlayStation,0x13e)=="-","button_icons: no button for None or another scene");
         int f=7;check(en::parse_button_icons("PS",f)&&f==int(F::PlayStation)&&en::parse_button_icons(" auto",f)&&f==-1&&en::parse_button_icons("off",f)&&f==0
               &&en::parse_button_icons("switch",f)&&f==int(F::Switch)&&en::parse_button_icons("Vita",f)&&f==int(F::Vita)&&!en::parse_button_icons("snes",f),"button_icons: option values");
         std::uint8_t px[64],block[16],back[64];for(int i=0;i<16;++i){px[i*4]=10;px[i*4+1]=200;px[i*4+2]=30;px[i*4+3]=255;}
         en::dxt5_encode_block(px,block);en::dxt5_decode_block(block,back);
         bool near=true;for(int i=0;i<64;++i)near&=std::abs(int(back[i])-int(px[i]))<=8;check(near,"button_icons: DXT5 block round trip");
         static const std::uint8_t RedPng[]{0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,0x49,0x48,0x44,0x52,0x00,0x00,0x00,0x04,0x00,0x00,0x00,0x04,
             0x08,0x06,0x00,0x00,0x00,0xa9,0xf1,0x9e,0x7e,0x00,0x00,0x00,0x15,0x49,0x44,0x41,0x54,0x78,0x9c,0x63,0xfc,0xcf,0xc0,0xf0,0x9f,0x01,0x09,0x30,
             0x21,0x73,0x88,0x13,0x00,0x00,0x83,0xd1,0x02,0x06,0x04,0xbc,0x24,0x47,0x00,0x00,0x00,0x00,0x49,0x45,0x4e,0x44,0xae,0x42,0x60,0x82};
         en::RgbaImage img;check(en::decode_png(RedPng,sizeof RedPng,img)&&img.width==4&&img.height==4&&img.pixels[0]==255&&img.pixels[1]==0&&img.pixels[63]==255,
               "button_icons: PNG decode (4x4 RGBA)");
         check(!en::decode_png(RedPng,20,img),"button_icons: a cut PNG is refused");
         // An ETC-like XST: 11 entries, texture 10 a 128x128 DXT5 DDS filled with blue.
         auto put=[](std::vector<std::uint8_t>& v,std::size_t at,std::uint32_t x){for(int k=0;k<4;++k)v[at+k]=std::uint8_t(x>>(8*k));};
         const std::uint32_t meta=0x20+11*0x14,dds=128+32*32*16;
         std::vector<std::uint8_t> xst(8+meta+dds,0);put(xst,0,meta);put(xst,4,dds);
         put(xst,8+4,0x14);put(xst,8+8,11);const std::size_t e=8+0x20+10*0x14;put(xst,e+4,0);xst[e+0xd]=1;put(xst,e+0x10,dds);
         const std::size_t d0=8+meta;std::memcpy(xst.data()+d0,"DDS ",4);put(xst,d0+4,124);put(xst,d0+12,128);put(xst,d0+16,128);std::memcpy(xst.data()+d0+84,"DXT5",4);
         std::uint8_t blue[64];for(int i=0;i<16;++i){blue[i*4]=0;blue[i*4+1]=0;blue[i*4+2]=255;blue[i*4+3]=255;}
         std::uint8_t blue_block[16];en::dxt5_encode_block(blue,blue_block);
         for(std::size_t b=0;b<32*32;++b)std::memcpy(xst.data()+d0+128+b*16,blue_block,16);
         const auto original=xst;
         const auto dir=std::filesystem::temp_directory_path()/"test_enhancements_buttons";
         std::filesystem::remove_all(dir);std::filesystem::create_directories(dir);
         const en::ButtonIconSets none{};
         check(en::button_icons_patch_xst_dir(xst,F::PlayStation,dir.string(),none)==0&&xst==original,"button_icons: no PNG, the keyboard icons stay");
         {std::ofstream png(dir/"cross.png",std::ios::binary);png.write(reinterpret_cast<const char*>(RedPng),sizeof RedPng);}
         check(en::button_icons_patch_xst_dir(xst,F::PlayStation,dir.string(),none)==1,"button_icons: Enter redrawn from cross.png");
         // Enter's crop (84,72)-(112,100) upright = DDS rows 28..55: block (21,7) red, its neighbours blue.
         auto pixel=[&](unsigned bx,unsigned by,const std::vector<std::uint8_t>* in=nullptr){std::uint8_t p[64];
             en::dxt5_decode_block((in?*in:xst).data()+d0+128+(by*32+bx)*16,p);const int k=(bx==21&&by==7)?20:(bx==27&&by==13)?40:0;   // inside the crop's 1-pixel border
             return std::array<int,4>{p[k],p[k+1],p[k+2],p[k+3]};};
         check(pixel(21,7)==std::array<int,4>{255,0,0,255}&&pixel(27,13)==std::array<int,4>{255,0,0,255},"button_icons: the crop holds the PNG");
         check(pixel(28,7)==std::array<int,4>{0,0,255,255}&&pixel(20,7)==std::array<int,4>{0,0,255,255}&&pixel(21,6)==std::array<int,4>{0,0,255,255}
               &&pixel(21,14)==std::array<int,4>{0,0,255,255},"button_icons: outside the crop unchanged");
         auto other=original;check(en::button_icons_patch_xst_dir(other,F::Xbox,dir.string(),none)==0&&other==original,"button_icons: another family's PNGs are not used");
         // Only the project's face/trigger artwork is embedded. D-pad keys keep their source pixels.
         const auto custom=en::button_icon_sets_built_in();
         check(custom.custom&&custom.icons==nullptr&&custom.count==0,"button_icons: built-in artwork contains no extracted fallback set");
         for(auto [fam,n]:{std::pair{F::PlayStation,5u},std::pair{F::Xbox,5u},std::pair{F::Switch,5u},std::pair{F::Vita,4u}}){
             auto x=original;check(en::button_icons_patch_xst_dir(x,fam,"",custom)==n&&x!=original,"button_icons: custom artwork covers each mapped face/trigger");
             check(pixel(20,2,&x)==std::array<int,4>{0,0,255,255},"button_icons: missing artwork does not resurrect removed glyphs");}
         {auto x=original;check(en::button_icons_patch_xst_dir(x,F::None,"",custom)==0&&x==original,"button_icons: None keeps the keyboard icons");}
         {auto x=original;check(en::button_icons_patch_xst_dir(x,F::PlayStation,dir.string(),custom)==5u&&pixel(21,7,&x)==std::array<int,4>{255,0,0,255},
               "button_icons: the folder's PNG wins over the built-in one");}
         static const en::EmbeddedButtonIcon Supplied[]{{"ps","cross",RedPng,sizeof RedPng},{"ps","circle",RedPng,sizeof RedPng}};
         const en::ButtonIconSets supplied{Supplied,2,false};
         {auto x=original;check(en::button_icons_patch_xst_dir(x,F::PlayStation,"",supplied)==2&&pixel(21,7,&x)==std::array<int,4>{255,0,0,255}
               &&pixel(0,0,&x)==std::array<int,4>{0,0,255,255},"button_icons: caller-supplied artwork patches only its own glyphs");}
         // DXT1: an opaque block round trip, and a cut (transparent) pixel stays cut
         {std::uint8_t q[64],blk[8],out[64];for(int i=0;i<16;++i){q[i*4]=200;q[i*4+1]=40;q[i*4+2]=40;q[i*4+3]=i==5?0:255;}
          en::dxt1_encode_block(q,blk);en::dxt1_decode_block(blk,out);bool ok=out[5*4+3]==0;
          for(int i=0;i<16;++i)if(i!=5)ok&=out[i*4+3]==255&&std::abs(int(out[i*4])-200)<=8&&std::abs(int(out[i*4+1])-40)<=8;
          check(ok,"button_icons: DXT1 block with a cut pixel");}
         {std::size_t windows=0,others=0;for(const auto& t:en::button_image_targets())(t.bank==0x2cu&&t.texture==10u?windows:others)++;
          check(windows==9&&others==6,"button_icons: only window keys and the six result/frontend button copies");}
         {auto x=original;check(en::button_icons_patch_xst_dir(x,F::Xbox,"",supplied)==0&&x==original,"button_icons: supplied artwork cannot leak into another family");}
         // End-of-race prompts use GAME, not ETC: every action must have a platform tile.
         struct Prompt {unsigned bank,texture,w,h;std::array<std::uint16_t,4> crop;unsigned scene;};
         const Prompt prompts[]{
             {0x2b,1,1024,1024,{833,217,861,245},0x13a},
             {0x2b,1,1024,1024,{861,217,889,245},0x13b},
             {0x2b,1,1024,1024,{996,40,1024,68},0x139},
             {0x42,1,512,512,{425,230,453,258},0x13b},
             {0x42,1,512,512,{453,230,481,258},0x13b},
             {0x44,126,1024,512,{664,156,706,184},0x135}};
         auto atlas=[&](unsigned w,unsigned h,unsigned levels,bool uncompressed=false){
             std::size_t size=128;unsigned mw=w,mh=h;
             for(unsigned n=0;n<levels;++n){size+=uncompressed?std::size_t(mw)*mh*4:((mw+3)/4)*((mh+3)/4)*16;mw=std::max(1u,mw/2);mh=std::max(1u,mh/2);}
             std::vector<std::uint8_t> d(size,0);std::memcpy(d.data(),"DDS ",4);put(d,4,124);put(d,12,h);put(d,16,w);put(d,28,levels);std::memcpy(d.data()+84,"DXT5",4);
             if(uncompressed){
                 put(d,80,0x41);put(d,84,0);put(d,88,32);put(d,92,0xff0000);put(d,96,0xff00);put(d,100,0xff);put(d,104,0xff000000);
                 for(std::size_t at=128;at<size;at+=4){d[at]=255;d[at+3]=255;}
             }else for(std::size_t at=128;at<size;at+=16)std::memcpy(d.data()+at,blue_block,16);
             return d;};
         auto texel=[](const std::vector<std::uint8_t>& d,unsigned w,unsigned h,unsigned x,unsigned y,std::size_t at=128){
             const unsigned row=h-1-y;
             if(!std::memcmp(d.data()+84,"\0\0\0\0",4)){const auto* p=d.data()+at+(std::size_t(row)*w+x)*4;return std::array<int,4>{p[2],p[1],p[0],p[3]};}
             std::uint8_t rgba[64];en::dxt5_decode_block(d.data()+at+(std::size_t(row/4)*((w+3)/4)+x/4)*16,rgba);
             const auto i=((row%4)*4+x%4)*4;return std::array<int,4>{rgba[i],rgba[i+1],rgba[i+2],rgba[i+3]};};
         for(const auto family:{F::PlayStation,F::Xbox,F::Switch,F::Vita})for(unsigned language=0;language<5;++language)for(const auto& prompt:prompts){
             bool registered=false;for(const auto& target:en::button_image_targets())registered|=target.bank==prompt.bank&&target.texture==prompt.texture&&target.scene==prompt.scene&&target.crop==prompt.crop;
             check(registered,"button_icons: results/confirmation/Tab sprite crops are registered");
             const en::ButtonImageTarget as_target{prompt.bank,prompt.texture,prompt.crop,std::uint16_t(prompt.scene),nullptr,false};
             const char* action=en::button_target_name(family,as_target);
             std::vector<en::EmbeddedButtonIcon> icons;
             for(unsigned key:{0x13au,0x13bu,0x139u,0x135u})if(const char* name=en::button_icon_name(family,std::uint16_t(key)))icons.push_back({en::button_family_dir(family),name,RedPng,sizeof RedPng});
             if(action)icons.push_back({en::button_family_dir(family),action,RedPng,sizeof RedPng});
             const en::ButtonIconSets red{icons.data(),icons.size(),false};
             // Native and 2x-HD atlases, including lower mips; other graphics keep their pixels.
             for(unsigned scale:{1u,2u})for(const bool uncompressed:{false,true}){
                 auto d=atlas(prompt.w*scale,prompt.h*scale,2,uncompressed);const auto before=d;
                 const auto done=en::button_icons_patch_texture_dir(prompt.bank,prompt.texture,language,d,prompt.w,prompt.h,family,"",red);
                 const unsigned x=(prompt.crop[0]+prompt.crop[2])/2*scale,y=(prompt.crop[1]+prompt.crop[3])/2*scale;
                 const std::size_t next=128+(uncompressed?std::size_t(prompt.w*scale)*(prompt.h*scale)*4:std::size_t(prompt.w*scale/4)*(prompt.h*scale/4)*16);
                 if(action){check(done>0&&texel(d,prompt.w*scale,prompt.h*scale,x,y)==std::array<int,4>{255,0,0,255},"button_icons: end/menu platform glyph replaces the PC key, native and HD");
                     check(texel(d,prompt.w*scale/2,prompt.h*scale/2,x/2,y/2,next)==std::array<int,4>{255,0,0,255},"button_icons: lower mips cannot restore a PC glyph");}
                 else check(d==before,"button_icons: Vita Tab has no hardware mapping and keeps its fallback");
                 check(texel(d,prompt.w*scale,prompt.h*scale,0,0)==std::array<int,4>{0,0,255,255},"button_icons: unrelated atlas pixels unchanged");
                 auto none=before;check(en::button_icons_patch_texture_dir(prompt.bank,prompt.texture,language,none,prompt.w,prompt.h,F::None,"",red)==0&&none==before,"button_icons: PC keyboard family preserves atlas exactly");
             }
         }
         {auto d=atlas(128,128,2);d.pop_back();const auto before=d;
          check(!en::dxt5_draw_icon(d,{84,72,112,100},img)&&d==before,"button_icons: truncated mip chains stay unmodified");}
         std::filesystem::remove_all(dir);}
        {const auto saved=en::button_icons_option();
         for(const auto family:{en::ButtonFamily::PlayStation,en::ButtonFamily::Xbox,en::ButtonFamily::Switch}){
             en::set_button_icons_option(int(family));
             for(const auto& target:en::button_image_targets())if(target.bank!=en::ButtonIconBank){
                 std::vector<std::uint8_t> dds;check(en::button_icons_prompt_hd(target,dds),"result prompts retain full project artwork");
                 if(dds.size()>=128){std::uint32_t w{},h{};std::memcpy(&w,dds.data()+16,4);std::memcpy(&h,dds.data()+12,4);
                     check(w==4u*(target.crop[2]-target.crop[0])&&h==4u*(target.crop[3]-target.crop[1])&&dds.size()==128u+w*h*4u,"result glyphs use the menu's 4x uncompressed resolution without enlarging the whole atlas");}
             }
         }
         en::set_button_icons_option(int(en::ButtonFamily::PlayStation));
         const auto& target=en::button_image_targets()[en::WindowKeyIconCount];
         en::button_icons_note_bank(target.bank,{0,987});en::button_icons_note_prompt(987,target,988);
         check(en::button_icon_prompt_texture(987,833,217,860,245,512)==988&&en::button_icon_prompt_texture(987,833,267,860,295,512)==988,"standalone result glyph matches upright and bottom-up cropped image paths");
         check(!en::button_icon_prompt_texture(987,0,0,1024,512,512),"unrelated atlas draws retain their original texture");
         en::button_icons_note_bank(target.bank,{});check(!en::button_icon_prompt_texture(987,833,217,861,245,512),"bank reload drops released prompt textures");
         en::set_button_icons_option(saved);}
        // FRAME RATE from the PC screen: the usual rates up to the refresh, the refresh, SCREEN
        {using V=std::vector<std::uint32_t>;
         check(en::frame_rates_for_refresh(0.0)==V{60,120}&&en::frame_rates_for_refresh(59.94)==V{60}
               &&en::frame_rates_for_refresh(143.98)==V{60,120,144}&&en::frame_rates_for_refresh(240.0)==V{60,120,144,165,180,200,240},
               "frame rates: unknown 60 / 120, a 60 Hz screen 60, 143.98 Hz as 144, 240 Hz the usual rates up to it");
         {const auto r=en::frame_rates_for_refresh(1000.0);check(r.back()==1000u&&std::count(r.begin(),r.end(),1000u)==1&&std::count(r.begin(),r.end(),720u)==1,
               "frame rates: no cap, 1000 Hz listed once");}
         en::VideoSettings start{false,{640,480},en::Antialiasing::Off};start.frame_rate=240;
         en::GpuVideoBackend video("",start);
         video.set_frame_rates_for_screen([]{return 144.0;},[](std::uint32_t){});
         const auto rates=video.frame_rates();
         check(rates.back()==en::FrameRateScreen&&rates[rates.size()-2]==144u&&video.current().frame_rate==144u,
               "frame rates: SCREEN last; a saved 240 on a 144 Hz screen falls back to 144");
         auto s=video.current();s.frame_rate=en::FrameRateScreen;video.apply(s);
         check(video.effective_rate(video.current())==144u&&en::display_rate()==144u,"frame rates: SCREEN shows at the screen's refresh");
         en::VideoSettings parsed{};check(en::GpuVideoBackend::parse_option("framerate","screen",parsed)&&parsed.frame_rate==en::FrameRateScreen
               &&en::GpuVideoBackend::parse_option("framerate","1000",parsed)&&parsed.frame_rate==1000u&&!en::GpuVideoBackend::parse_option("framerate","30",parsed),
               "frame rates: options.ini framerate=screen / any rate from 60");
         {en::GpuVideoBackend pc("",start);std::uint32_t paced=0;
          pc.set_frame_rates_for_screen([]{return 144.0;},[&paced](std::uint32_t fps){paced=fps;},true);
          auto u=pc.current();u.frame_rate=en::FrameRateUnlimited;pc.apply(u);
          en::VideoSettings p{};
          check(pc.frame_rates().back()==en::FrameRateUnlimited&&pc.current().frame_rate==en::FrameRateUnlimited&&paced==en::FrameRateUnlimitedPace
                &&en::GpuVideoBackend::parse_option("framerate","unlimited",p)&&p.frame_rate==en::FrameRateUnlimited,
                "frame rates: UNLIMITED after SCREEN on a PC, paced without a limit, options.ini framerate=unlimited");
          en::GpuVideoBackend capped("",start);capped.set_frame_rates_for_screen([]{return 144.0;},[](std::uint32_t){});
          auto c=capped.current();c.frame_rate=en::FrameRateUnlimited;capped.apply(c);
          check(capped.current().frame_rate==144u,"frame rates: UNLIMITED where the port does not offer it falls back to the screen's top rate");}
         {// ASPECT RATIO Screen and 16:10 (PC ports).
          using W=en::WideAspect;const std::vector<W> pc{W::R16x10,W::R16x9,W::R21x9,W::R32x9};
          auto shape=[&](float a){en::VideoSettings v{};en::screen_shape(v,a,pc);return v;};
          const auto s1610=shape(1.6f),s169=shape(16.f/9.f),s219=shape(3440.f/1440.f),s329=shape(32.f/9.f),s43=shape(4.f/3.f),s54=shape(1.25f);
          check(s1610.widescreen&&s1610.wide==W::R16x10&&s169.wide==W::R16x9&&s219.wide==W::R21x9&&s329.wide==W::R32x9&&!s43.widescreen&&!s54.widescreen&&s1610.aspect_screen,
                "aspect: Screen picks 16:10 / 16:9 / 21:9 / 32:9 / 4:3 from the screen's shape");
          en::VideoSettings v{};v.widescreen=true;v.wide=W::R16x10;
          const auto r=en::resolution_at(1080,v,16.f/9.f);const auto l=en::frame_layout(r.width,r.height,true,16.f/9.f,1280,720);
          en::VideoSettings p{};
          check(r.width==1728&&r.height==1080&&l.frame_width==1152&&l.x==0&&l.width==1152&&l.height==720
                &&en::parse_aspect("screen",p)&&p.aspect_screen&&en::parse_aspect("16:10",p)&&!p.aspect_screen&&p.wide==W::R16x10
                &&std::string(en::aspect_name(true,W::R16x10))=="16:10 Wide",
                "aspect: 16:10 renders 1728x1080 at 1080p in a 1152-wide frame (bars only on a wider screen), aspect=screen / 16:10");
          en::GpuVideoBackend pcb("",start);pcb.set_wide_aspects(pc);
          auto s=pcb.current();s.aspect_screen=true;pcb.apply(s);pcb.set_output_aspect(1.6f);
          check(pcb.current().widescreen&&pcb.current().wide==W::R16x10&&pcb.screen_aspect()==1.6f&&std::string(en::aspect_label(pcb.current()))=="screen",
                "aspect: Screen kept until the port gives its screen, then follows it");}
         {// DISPLAY MODE (PC ports): offered with a push, applied at once, the hotkeys reported back.
          en::GpuVideoBackend pc("",start);std::vector<bool> shown;
          const auto before=en::settings_options(pc);
          check(!pc.display_mode_available()&&std::count(before.begin(),before.end(),en::SettingsOption::DisplayMode)==0,
                "display mode: no row without the port's push");
          pc.set_display_mode([&shown](bool on){shown.push_back(on);});
          const auto rows=en::settings_options(pc);
          auto s=pc.current();const bool loaded=s.fullscreen;s.fullscreen=false;pc.apply(s);
          pc.display_mode_changed(true);
          en::VideoSettings p{};
          check(loaded&&shown==std::vector<bool>{true,false}&&!rows.empty()&&rows.front()==en::SettingsOption::DisplayMode&&pc.current().fullscreen
                &&en::GpuVideoBackend::parse_option("display","window",p)&&!p.fullscreen&&en::GpuVideoBackend::parse_option("display","fullscreen",p)&&p.fullscreen,
                "display mode: full screen by default, first row, applied once per change, F11 reported, display=window|fullscreen");}
         en::GpuVideoBackend console("",start);console.set_frame_rates({60,120},[](std::uint32_t){});
         check(console.current().frame_rate==60u&&console.frame_rates()==V{60,120},"frame rates: a console keeps its fixed list (240 read: 60, as before)");
         en::set_display_rate(60);}
        // ENHANCEMENTS menu: pages, values, navigation, live apply and options.ini
        {using P=en::EnhancementsPage;using R=en::EnhancementsRow;
         const char* op="test_enh_menu.ini";{std::ofstream f(op,std::ios::binary);f<<"# keep\n";}
         en::tweaks_load(op);en::enhancements_menu_reset();
         check(!en::tweak_on(en::Tweak::UnlockAllCars)&&!en::tweak_on(en::Tweak::UnlockAllCourses),"unlock menu: both defaults are Off");
         check(std::string(en::enhancements_row_label(R::UnlockCars))=="I WANT ALL CARS"&&std::string(en::enhancements_row_label(R::UnlockCourses))=="I WANT ALL COURSES","unlock menu: requested labels");
         for(auto row:{R::UnlockCars,R::UnlockCourses}){
             const auto rows=en::enhancements_rows(P::Game,false);
             check(std::find(rows.begin(),rows.end(),row)!=rows.end(),"unlock menu: listed on Game page");
             check(en::enhancements_step(row,true),"unlock menu: turn On");
             int selected=-1;en::enhancements_choices(row,selected);check(selected==1,"unlock menu: On selected");
             check(en::enhancements_step(row,false),"unlock menu: turn Off");
         }
         const bool sky_glow_before=en::tweak_on(en::Tweak::SkyGlow);
         const bool models_before=en::tweak_on(en::Tweak::ArcadeModels);
         const auto glow_quality_before=en::glow_quality();
         const auto draw_distance_before=en::tweak_draw_distance();
         const auto button_icons_before=en::button_icons_option();
         for(auto page:{P::Root,P::Graphics,P::Camera,P::Game,P::Fixes,P::Controls,P::Audio}){
             const auto rows=en::enhancements_rows(page,false);
             check(!rows.empty()&&std::find(rows.begin(),rows.end(),R::Back)==rows.end()&&std::find(rows.begin(),rows.end(),R::Reset)==rows.end()&&rows.size()<=16,"menu: no BACK / RESET rows (the window's buttons), the value labels fit");
             for(auto r:rows){
                 check(*en::enhancements_row_label(r)!=0,"menu: every row has a label");
                 int index=-1;const auto v=en::enhancements_choices(r,index);
                 const bool action_row=r==R::Game||r==R::Camera||r==R::Graphics||r==R::Fixes||r==R::Back||r==R::EditView||r==R::Reset;
                 check(action_row?v.empty():(!v.empty()&&index>=0&&index<int(v.size())),"menu: value rows have values, action rows none");
             }
         }
         const auto graphics=en::enhancements_rows(P::Graphics,false);
         const std::vector<R> graphics_start{R::HdPack,R::Textures,R::Models,R::ArcadeHud,R::CarLighting,
                                             R::SkyGlow,R::SunStyle,R::XboxLighting};
         check(graphics.size()>=graphics_start.size()&&std::equal(graphics_start.begin(),graphics_start.end(),graphics.begin()),
               "menu: all Arcade graphics options are grouped immediately before Xbox Lighting");
         check(std::string(en::enhancements_row_label(R::SkyGlow))=="SKY GLOW"&&
               std::string(en::enhancements_row_label(R::SunStyle))=="SUN STYLE","menu: Arcade glow and sun labels");
         for(const bool arcade_models:{false,true}){
             en::set_tweak(en::Tweak::ArcadeModels,arcade_models);
             en::set_glow_quality(en::GlowQuality::High);
             int quality_index=-1;
             check(en::enhancements_choices(R::GlowQuality,quality_index)==std::vector<std::string>{"Low","Medium","High"}&&quality_index==2,
                   "menu: common bloom quality defaults to High in either model profile");
             check(!en::enhancements_step(R::GlowQuality,true)&&en::glow_quality()==en::GlowQuality::High,
                   "menu: Very High remains hidden beyond the High endpoint");
             en::set_glow_quality(en::GlowQuality::VeryHigh);
             en::write_options(op,{{"glow_quality","very_high"}});
             en::tweaks_load(op);
             check(en::glow_quality()==en::GlowQuality::VeryHigh,"Hidden bloom diagnostic remains available in options.ini");
             check(en::enhancements_choices(R::GlowQuality,quality_index)==std::vector<std::string>{"Low","Medium","High"}&&quality_index==2,
                   "menu: a diagnostic setting never exposes the hidden Very High choice");
             check(en::enhancements_step(R::GlowQuality,false)&&
                   en::glow_quality()==en::GlowQuality::Medium,"menu: the intermediate bloom level follows High");
             en::tweaks_load(op);
             check(en::glow_quality()==en::GlowQuality::Medium,"menu: Medium persists as a distinct setting");
             check(en::enhancements_step(R::GlowQuality,false)&&
                   en::glow_quality()==en::GlowQuality::Low,"menu: Low is common to PC and arcade models");
             en::set_tweak(en::Tweak::SkyGlow,true);en::set_sky_glow_fast(true);
             int index=-1;const auto choices=en::enhancements_choices(R::SkyGlow,index);
             check(index==1&&choices==std::vector<std::string>{"PC","Arcade"},"menu: Sky Glow offers PC and Arcade profiles");
             check(en::enhancements_step(R::SkyGlow,false)&&!en::tweak_on(en::Tweak::SkyGlow)&&
                   !en::sky_glow_fast()&&!en::enhancements_step(R::SkyGlow,false),"menu: glow Off clears the legacy Fast preset");
             check(en::enhancements_step(R::SkyGlow,true)&&en::tweak_on(en::Tweak::SkyGlow)&&
                   !en::sky_glow_fast()&&!en::enhancements_step(R::SkyGlow,true),"menu: glow On uses the standard preset");
             check(en::glow_quality()==en::GlowQuality::Low,"menu: toggling bloom does not reset its selected quality");
         }
         en::tweaks_reset({"glow_quality"});
         check(en::glow_quality()==en::GlowQuality::High,"menu: bloom quality resets to the requested High default");
         en::set_glow_quality(glow_quality_before);
         const bool xbox_before=en::tweak_default(en::Tweak::XboxLighting);
         en::set_tweak(en::Tweak::ArcadeModels,false);
         en::set_tweak(en::Tweak::XboxLighting,true);
         en::set_tweak(en::Tweak::ArcadeModels,true);
         {int index=-1;
          check(!en::tweak_on(en::Tweak::XboxLighting)&&en::enhancements_row_unavailable(R::XboxLighting)&&
                en::enhancements_choices(R::XboxLighting,index)==std::vector<std::string>{"Arcade"}&&index==0&&
                !en::enhancements_step(R::XboxLighting,true),"menu: Arcade Models suppresses Xbox Lighting");}
         en::set_tweak(en::Tweak::ArcadeModels,false);
         check(en::tweak_on(en::Tweak::XboxLighting)&&!en::enhancements_row_unavailable(R::XboxLighting),
               "menu: PC Models restores the Xbox Lighting preference");
         for(const bool xbox:{false,true}){
             en::set_tweak(en::Tweak::XboxLighting,xbox);
             int index=-1;
             check(en::enhancements_choices(R::XboxLighting,index)==std::vector<std::string>{"PC","Xbox"}&&index==int(xbox),
                   "menu: PC models expose the saved PC / Xbox lighting preference");
         }
         int resident_owner{};
         en::set_arcade_models_rendering_override(&resident_owner,1);
         {int index=-1;check(en::enhancements_choices(R::XboxLighting,index)==std::vector<std::string>{"PC","Xbox"}&&index==1&&
                            !en::tweak_on(en::Tweak::XboxLighting),
                            "menu: pending PC model switch shows the saved Xbox choice while rendering stays Arcade");}
         en::set_arcade_models_rendering_override(&resident_owner,-1);
         en::set_tweak(en::Tweak::XboxLighting,xbox_before);
         en::set_tweak(en::Tweak::ArcadeModels,models_before);
         en::set_draw_distance_level(en::DrawDistanceLevel::Off);
         check(en::tweak_draw_distance()==0u&&!en::tweak_on(en::Tweak::DisableStageCulling)&&!en::tweak_on(en::Tweak::DisableVehicleLods),"menu: DRAW DISTANCE Off = the PC");
         check(en::enhancements_step(R::DrawDistance,true)&&en::draw_distance_level()==en::DrawDistanceLevel::Normal&&en::tweak_draw_distance()==16u
               &&!en::tweak_on(en::Tweak::DisableStageCulling),"menu: DRAW DISTANCE Normal: 16 sections only");
         check(en::enhancements_step(R::DrawDistance,true)&&en::tweak_on(en::Tweak::DisableStageCulling)&&en::tweak_on(en::Tweak::DisableVehicleLods)
               &&en::tweak_draw_distance()==16u&&en::draw_distance_level()==en::DrawDistanceLevel::Near,"menu: DRAW DISTANCE Near: 16 sections, no culling");
         check(en::enhancements_step(R::DrawDistance,true)&&en::tweak_on(en::Tweak::DisableStageCulling)&&en::tweak_draw_distance()==128u
               &&en::draw_distance_level()==en::DrawDistanceLevel::Medium,"menu: DRAW DISTANCE Medium: 128 sections, no culling");
         check(en::enhancements_step(R::DrawDistance,true)&&en::tweak_draw_distance()==256u&&en::draw_distance_level()==en::DrawDistanceLevel::Far,
               "menu: DRAW DISTANCE Far: 256 sections");
         check(en::enhancements_step(R::DrawDistance,true)&&en::tweak_draw_distance()==512u&&en::draw_distance_level()==en::DrawDistanceLevel::VeryFar,
               "menu: DRAW DISTANCE Very Far: 512 sections");
         check(en::enhancements_step(R::DrawDistance,true)&&en::tweak_draw_distance()==1024u&&!en::enhancements_step(R::DrawDistance,true),
               "menu: DRAW DISTANCE Max, no wrap");
         {const bool on=en::tweak_on(en::Tweak::TrafficShadows);const auto range=en::tweak_traffic_shadow_distance();
          en::set_tweak(en::Tweak::TrafficShadows,false);int index=-1;
          check(en::enhancements_choices(R::TrafficShadows,index)==std::vector<std::string>{"Off","Low","Medium","High"}&&index==0,
                "menu: traffic shadows offer Off and three ranges");
          for(const auto metres:{60u,90u,120u})
              check(en::enhancements_step(R::TrafficShadows,true)&&en::tweak_on(en::Tweak::TrafficShadows)&&en::tweak_traffic_shadow_distance()==metres,
                    "menu: traffic shadow range applies and saves");
          check(!en::enhancements_step(R::TrafficShadows,true),"menu: traffic shadow range does not wrap");
          en::set_tweak_traffic_shadow_distance(60u);en::set_tweak(en::Tweak::TrafficShadows,false);en::tweaks_load(op);
          check(en::tweak_on(en::Tweak::TrafficShadows)&&en::tweak_traffic_shadow_distance()==120u,"menu: traffic shadow range survives options reload");
          for(unsigned i=0;i<3;++i)check(en::enhancements_step(R::TrafficShadows,false),"menu: traffic shadows can step back to Off");
          check(!en::tweak_on(en::Tweak::TrafficShadows)&&!en::enhancements_step(R::TrafficShadows,false),"menu: Off stops directional traffic shadows");
          en::tweaks_reset({"traffic_shadows","traffic_shadow_distance"});
          check(en::tweak_on(en::Tweak::TrafficShadows)&&en::tweak_traffic_shadow_distance()==90u,"menu: traffic shadows reset to enabled Medium");
          en::set_tweak_traffic_shadow_distance(range);en::set_tweak(en::Tweak::TrafficShadows,on);}
         {int i=-1;const auto dz=en::enhancements_choices(R::CustomDeadZone,i);
          check(dz.size()==13&&dz.front()=="Off (20%)"&&dz[2]=="5%"&&dz[6]=="30%"&&dz[1]=="0%"&&dz.back()=="90%"&&dz[std::size_t(i)]=="10%",
               "menu: CUSTOM DEAD ZONE Off (20%) then 0..90%, 10% by default");}
         {int i=-1;const auto faces=en::enhancements_choices(R::ReflectionFaces,i);
          check(faces.size()==7&&faces.front()=="Auto (Original)"&&faces[4]=="4"&&faces[5]=="5"&&faces.back()=="6"&&i==6,"menu: REFLECTION FACES Auto (Original), 1..6; all 6 by default");
          check(en::enhancements_step(R::ReflectionFaces,false)&&en::enhancements_step(R::ReflectionFaces,false)&&std::fabs(en::tweak_reflection_rate()-4.f/6.f)<1e-6f,"menu: REFLECTION FACES 4 = rate 4/6");
          unsigned drawn=0;for(int f=0;f<6;++f)drawn+=en::tweak_reflection_faces(2u);
          check(drawn==24u,"menu: REFLECTION FACES 4: 4 faces a frame");
          const auto sizes=en::enhancements_choices(R::ReflectionSize,i);
          check(sizes.size()==5&&sizes.front()=="128 (Original)"&&sizes[std::size_t(i)]=="1024","menu: REFLECTION SIZE 128..2048, 1024 by default");
          (void)en::tweak_reflection_size_take_change();
          check(en::enhancements_step(R::ReflectionSize,false)&&en::tweak_reflection_size()==512u&&en::tweak_reflection_size_take_change()
                &&!en::tweak_reflection_size_take_change(),"menu: REFLECTION SIZE 512, the cube rebuilt once");
          en::set_tweak_reflection_size(1024u);(void)en::tweak_reflection_size_take_change();en::set_tweak_reflection_rate(1.f);}
         check(en::enhancements_step(R::CustomDeadZone,true)&&std::fabs(en::tweak_steering_dead_zone(0.5f)-0.15f)<1e-4f
               &&en::enhancements_step(R::CustomDeadZone,false)&&en::enhancements_step(R::CustomDeadZone,false)&&en::enhancements_step(R::CustomDeadZone,false)
               &&en::enhancements_step(R::CustomDeadZone,false)&&en::tweak_steering_dead_zone(0.5f)==0.5f&&!en::enhancements_step(R::CustomDeadZone,false),
               "menu: DEAD ZONE steps by 5% up to 20%, Off = the game's own, no wrap");
         en::set_tweak_steering_dead_zone(0.1f);
         en::set_button_icons_option(-1);(void)en::button_icons_take_reload();
         check(en::enhancements_step(R::ButtonIcons,true)&&en::button_icons_option()==int(en::ButtonFamily::PlayStation)&&en::button_icons_take_reload()
               &&!en::button_icons_take_reload(),"menu: BUTTON ICONS sets the family and asks one reload");
         {std::ifstream f(op,std::ios::binary);const std::string t((std::istreambuf_iterator<char>(f)),{});
          check(t.find("# keep")!=std::string::npos&&t.find("sky_glow=1")!=std::string::npos&&t.find("button_icons=ps")!=std::string::npos,"menu: values saved to options.ini");}
         auto sound=[]{return true;};
         en::enhancements_menu_start();check(en::enhancements_menu_state()==en::EnhancementsMenuState::Build&&en::enhancements_menu_page()==P::Root,"menu: opens on its groups");
         en::enhancements_menu_set_state(en::EnhancementsMenuState::Open);
         check(en::enhancements_menu_action(0,0,sound).value_or(false)&&en::enhancements_menu_page()==P::Graphics&&en::enhancements_menu_state()==en::EnhancementsMenuState::Build,
               "menu: confirm on GRAPHICS opens its page");
         en::enhancements_menu_set_state(en::EnhancementsMenuState::Open);
         check(!en::enhancements_menu_action(0,2,sound).has_value(),"menu: up / down stay the list's");
         check(en::enhancements_menu_action(0,1,sound).value_or(false)&&en::enhancements_menu_page()==P::Root&&en::enhancements_menu_selection()==0,
               "menu: Back returns to the groups on GRAPHICS");
         {const auto root=en::enhancements_rows(P::Root,false);
          check(root==std::vector<R>{R::Graphics,R::Camera,R::Game,R::Fixes},"menu: GRAPHICS, CAMERA, GAME, FIXES");
          const auto race_root=en::enhancements_rows(P::Root,true);
          check(std::find(race_root.begin(),race_root.end(),R::Diagnostics)==race_root.end(),"debug inspector is separate from the enhancements menu");
          check(en::enhancements_rows(P::Diagnostics,false).empty(),"diagnostics cannot expose menu suppression outside a race");
#if OR2_GAMEPLAY_DIAGNOSTICS
          using namespace outrun::runtime;
          namespace gd=outrun::platform::gameplay_diag;
          int minimum_index=-1;
          check(en::enhancements_choices(R::DiagSurfaceMin,minimum_index)==std::vector<std::string>{"4","8","16"}&&minimum_index==0,
                "surface minimum exposes exactly four/eight/sixteen records");
          check(!en::enhancements_step(R::DiagSurfaceMin,false),"surface minimum does not wrap below four");
          for(const unsigned minimum:{8u,16u}){
              const auto before=outrun::platform::g_surface_min_records;
              check(en::enhancements_step(R::DiagSurfaceMin,true)&&outrun::platform::g_surface_min_records==before&&gd::pending(),
                    "surface minimum inspector step preserves in-flight batch selection");
              gd::frame_begin(16,minimum);check(outrun::platform::g_surface_min_records==minimum,"surface minimum inspector step applies after fence");
          }
          check(!en::enhancements_step(R::DiagSurfaceMin,true),"surface minimum does not wrap above sixteen");
          for(const unsigned minimum:{8u,4u}){
              check(en::enhancements_step(R::DiagSurfaceMin,false),"surface minimum inspector steps back toward default");
              gd::frame_begin(16,minimum);check(outrun::platform::g_surface_min_records==minimum,"surface minimum restores after fence");
          }
          en::gameplay_debug_show(false);
          check(!outrun::platform::g_prepared_original_recipes,"original draw replay starts Off");
          check(en::enhancements_step(R::DiagPreparedRecipes,true)&&!outrun::platform::g_prepared_original_recipes&&gd::pending(),
                "original draw replay waits for the owner fence before changing");
          gd::frame_begin(16,17);check(outrun::platform::g_prepared_original_recipes,"original draw replay applies after the fence");
          check(en::enhancements_step(R::DiagPreparedRecipes,false)&&outrun::platform::g_prepared_original_recipes,
                "original draw replay removal also waits for the owner fence");
          gd::frame_begin(16,18);check(!outrun::platform::g_prepared_original_recipes,"original draw replay returns Off after the fence");
          gd::prepared_recipes_request=-1;
          check(en::gameplay_debug_input(32,PadMinus|PadY,PadY)==0&&!en::gameplay_debug_visible(),"debug popup is race-only");
          check(en::gameplay_debug_input(16,PadMinus,PadMinus)==PadMinus,"Minus waits for a potential debug chord");
          en::gameplay_debug_input(16,0,0);
          check(en::gameplay_debug_take_info_toggle()&&!en::gameplay_debug_take_info_toggle(),"A single Minus release toggles info exactly once");
          check(en::gameplay_debug_input(16,PadMinus|PadY,PadY)==(PadMinus|PadY|PadUp|PadDown|PadLeft|PadRight)&&en::gameplay_debug_visible(),"debug popup opens with its chord without a pause window");
          check(en::gameplay_debug_rows().size()>=20,"debug popup keeps resource facts above a taller control page");
          check(std::any_of(en::gameplay_debug_rows().begin(),en::gameplay_debug_rows().end(),[](const auto& row){return row.first=="NODE/REJECT Disabled";}),"popup does not label disabled work observations as zero work");
          check(en::enhancements_step(R::DiagCounters,true)&&outrun::platform::gameplay_diag::work_counters,"popup can explicitly request work observations");
          check(en::enhancements_step(R::DiagCounters,false)&&!outrun::platform::gameplay_diag::work_counters,"popup restores the quiet counter baseline");
          check(en::gameplay_debug_input(16,PadRight,PadRight)==(PadUp|PadDown|PadLeft|PadRight),"visible popup consumes direct D-pad input without Minus");
          check(en::gameplay_debug_input(16,PadRight,0)==(PadUp|PadDown|PadLeft|PadRight),"held navigation remains owned by the popup");
          check(!outrun::platform::gameplay_diag::wanted(outrun::platform::gameplay_diag::Feature::GpuDraws),"popup preset disables GPU draws live");
          en::gameplay_debug_input(16,PadMinus|PadA,PadA);
          check(outrun::platform::gameplay_diag::requested==0,"popup reset restores every work group");
          bool pause_ui_selected=false,surface_minimum_visible=false;
          for(unsigned i=0;i<32&&!pause_ui_selected;++i){
              const auto& rows=en::gameplay_debug_rows();
              surface_minimum_visible=surface_minimum_visible||std::any_of(rows.begin(),rows.end(),[](const auto& row){return row.first.find("MIN SURFACE RECORDS  4")!=std::string::npos;});
              pause_ui_selected=std::any_of(rows.begin(),rows.end(),[](const auto& row){return row.first.rfind("> PAUSE UI  ",0)==0;});
              if(!pause_ui_selected)en::gameplay_debug_input(16,PadDown,PadDown);
          }
          check(pause_ui_selected,"popup exposes its pause-window control through D-pad navigation");
          check(surface_minimum_visible,"baseline inspector exposes the minimum-record choice during navigation");
          en::gameplay_debug_input(16,PadLeft,PadLeft);
          check(!outrun::platform::gameplay_diag::control_ui,"popup can hide the native pause window over a fixed race view");
          en::gameplay_debug_input(16,PadMinus|PadA,PadA);
          en::gameplay_debug_input(16,PadMinus|PadB,PadB);
          check(!en::gameplay_debug_visible(),"popup closes independently of pause");
          check(en::gameplay_debug_input(16,PadRight,PadRight)==0,"closed popup gives D-pad ownership back to gameplay");
          const auto updates=en::enhancements_rows(P::DiagnosticUpdates,true);
          check(updates.size()==8&&updates.front()==R::DiagSimulation,"diagnostic update controls fit the native window");
          check(en::enhancements_step(R::DiagWorld,false)&&!outrun::platform::gameplay_diag::wanted(outrun::platform::gameplay_diag::Feature::World),"diagnostic row changes volatile work mask");
          check(en::enhancements_step(R::DiagWorld,true)&&outrun::platform::gameplay_diag::wanted(outrun::platform::gameplay_diag::Feature::World),"diagnostic row restores work without saving an option");
#endif
          const auto cam=en::enhancements_rows(P::Camera,true);
          check(cam.size()>=3&&cam[0]==R::SmoothViews&&cam[1]==R::CustomView&&cam[2]==R::EditView,"menu: CAMERA starts SMOOTH VIEWS, CUSTOM VIEW, EDIT CUSTOM VIEW");
          const auto game=en::enhancements_rows(P::Game,false);
          check(std::find(game.begin(),game.end(),R::Holly2)!=game.end()&&std::find(game.begin(),game.end(),R::NoTimer)!=game.end(),"menu: GAME has HOLLY 2, NO TIMER");
          const auto fixes=en::enhancements_rows(P::Fixes,true);
          check(std::find(fixes.begin(),fixes.end(),R::WaterBackdropFix)!=fixes.end()&&en::tweak_default(en::Tweak::WaterBackdropFix),
                "menu: WATER BACKDROP FIX is available in pause and defaults to On");
          check(en::enhancements_step(R::WaterBackdropFix,false)&&!en::tweak_on(en::Tweak::WaterBackdropFix),
                "menu: WATER BACKDROP FIX can be turned off");
          en::tweaks_reset(en::enhancements_page_keys(P::Fixes));
          check(en::tweak_on(en::Tweak::WaterBackdropFix),"menu: FIXES reset restores WATER BACKDROP FIX");
          const auto audio=en::enhancements_rows(P::Audio,false);
          check(audio==std::vector<R>{R::CustomMusic,R::CdSwitcher,R::CdTitle,R::CdShuffle},"menu: the AUDIO window's rows");
          const auto keys=en::enhancements_page_keys(P::Audio);
          check(std::find(keys.begin(),keys.end(),"cd_switcher_shuffle")!=keys.end(),"menu: AUDIO RESET keys");}
         en::enhancements_menu_set_state(en::EnhancementsMenuState::Open);
         const auto root_rows=en::enhancements_rows(P::Root,false);
         check(std::find(root_rows.begin(),root_rows.end(),R::Back)==root_rows.end(),"menu: BACK is the window's button, not a row");
         check(en::enhancements_menu_action(0,1,sound).value_or(false)&&en::enhancements_menu_state()==en::EnhancementsMenuState::Restore,
               "menu: Back on the groups returns to SETTINGS");
         en::enhancements_menu_reset();en::enhancements_menu_start_direct();en::enhancements_menu_set_state(en::EnhancementsMenuState::Open);
         check(en::enhancements_menu_action(0,1,sound).value_or(false)&&en::enhancements_menu_state()==en::EnhancementsMenuState::Closed
               &&en::enhancements_menu_take_leave()&&!en::enhancements_menu_take_leave(),"menu: opened from the Options list, BACK leaves to that list");
         en::enhancements_menu_reset();
         // RESET (the window's L1 / F1 button, action 6): a group's rows back to their defaults after a second press; other actions disarm it
         en::enhancements_menu_reset();en::enhancements_menu_start();en::enhancements_menu_set_state(en::EnhancementsMenuState::Open);
         (void)en::enhancements_menu_action(0,0,sound);en::enhancements_menu_set_state(en::EnhancementsMenuState::Open);   // GRAPHICS
         const auto g=en::enhancements_rows(P::Graphics,false);
         check(std::find(g.begin(),g.end(),R::Reset)==g.end()&&std::find(g.begin(),g.end(),R::Back)==g.end(),"RESET / BACK: the window's buttons, not rows");
         en::set_tweak(en::Tweak::SkyGlow,false);en::set_tweak_draw_distance(64);
         check(en::enhancements_menu_action(0,6,sound).value_or(false)&&en::enhancements_reset_armed()&&!en::tweak_on(en::Tweak::SkyGlow),
               "RESET: the first press only arms it");
         check(en::enhancements_menu_action(0,12,sound)==std::nullopt&&en::enhancements_reset_armed(),"RESET: 48F5F0's 12 after the press keeps it armed");
         (void)en::enhancements_menu_action(0,3,sound);check(!en::enhancements_reset_armed(),"RESET: another action disarms it");
         check(en::reset_button_action(6)&&en::reset_button_action(9)&&!en::reset_button_action(8)&&!en::reset_button_action(0),"RESET button: Triangle / Xbox Y (action 9) and F1");
         en::pad_layout_set_nintendo(true);check(en::reset_button_action(9)&&!en::reset_button_action(8),"RESET button: Switch X, the top face button (action 9 by place)");en::pad_layout_set_nintendo(false);
         check(en::enhancements_menu_action(0,9,sound).value_or(false)&&en::enhancements_reset_armed(),"RESET: Triangle arms it");(void)en::enhancements_menu_action(0,3,sound);
         check(std::string(en::button_icon_name(en::ButtonFamily::PlayStation,0x138))=="triangle"&&std::string(en::button_icon_name(en::ButtonFamily::Xbox,0x138))=="y"
               &&std::string(en::button_icon_name(en::ButtonFamily::Switch,0x138))=="x"&&!en::button_icon_name(en::ButtonFamily::None,0x138),"RESET button icons");
         (void)en::enhancements_menu_action(0,6,sound);(void)en::enhancements_menu_action(0,6,sound);
         check(en::tweak_on(en::Tweak::SkyGlow)==en::tweak_default(en::Tweak::SkyGlow)&&en::tweak_draw_distance()==256u&&en::draw_distance_level()==en::DrawDistanceLevel::Far,"RESET: graphics defaults to High draw distance");
         {std::ifstream f(op,std::ios::binary);const std::string t((std::istreambuf_iterator<char>(f)),{});
          check(t.find("sky_glow=1")!=std::string::npos,"RESET: saved to options.ini");}
         check(en::settings_confirm_option(en::SettingsOption::Reset)&&!en::settings_take_original_reset()&&
               en::settings_confirm_option(en::SettingsOption::Reset)&&en::settings_take_original_reset()&&!en::settings_take_original_reset(),
               "SETTINGS RESET: armed, then the original rows' defaults once");
         check(std::string(en::enhancements_row_label(R::Camera))=="CAMERA"&&std::string(en::enhancements_row_label(R::EditView))=="EDIT CUSTOM VIEW"
               &&std::string(en::EnhancementsMenuName)=="ENHANCEMENTS","labels: CAMERA, EDIT CUSTOM VIEW, the menu name");
         en::enhancements_menu_reset();en::set_tweak(en::Tweak::SkyGlow,sky_glow_before);
         en::set_tweak_draw_distance(draw_distance_before);en::set_button_icons_option(button_icons_before);
         (void)en::button_icons_take_reload();std::remove(op);}
        check(!en::language_step(false)&&applied==99,"no wrap at ENGLISH");
        check(en::language_step(true)&&applied==1&&en::language_selected()==1,"FRENCH applied live");
        {std::ifstream f(ini,std::ios::binary);std::stringstream t;t<<f.rdbuf();check(t.str()=="LANGUAGE = 1\r\n","saved for the next launch");}
        en::set_tweak(en::Tweak::CustomView,false);   // camera editing lives in ENHANCEMENTS (tested below)
        FakeBackend backend;const auto rows=en::settings_options(backend);
        check(rows.size()>=3&&rows.back()==en::SettingsOption::LogFile&&rows[rows.size()-2]==en::SettingsOption::Language&&std::find(rows.begin(),rows.end(),en::SettingsOption::Reset)==rows.end()&&std::find(rows.begin(),rows.end(),en::SettingsOption::Enhancements)==rows.end(),"LANGUAGE then LOG FILE last (RESET is the window's L1 button); ENHANCEMENTS is an Options / pause entry, not a SETTINGS row");
        c=en::settings_choices(backend,backend.s,en::SettingsOption::Language,index);check(index==1&&c[1]=="French","row value");
        check(en::SettingsAccess::window_extra(false)==0.f,"8 rows fit the original window");
        en::set_language_target(ini,7,[](std::uint32_t){});check(en::language_selected()==0,"unshipped language shown as ENGLISH");
        en::set_language_target(ini,1,{});check(!en::language_available()&&!en::language_step(true),"no row without the host's call");
        en::clear_language_target();std::remove(ini.c_str());
        en::set_tweak(en::Tweak::CustomView,true);
    }
    // HANDHELD GPU (the Switch) and an AA list without MSAA 4x.
    {
        HandheldBackend sw;const auto rows=en::settings_options(sw);
        auto at=[&](en::SettingsOption o){return std::find(rows.begin(),rows.end(),o);};
        check(at(en::SettingsOption::HandheldGpu)!=rows.end()&&at(en::SettingsOption::HandheldGpu)>at(en::SettingsOption::Antialiasing),"HANDHELD GPU row after the AA row");
        FakeBackend pc;const auto pc_rows=en::settings_options(pc);
        check(std::find(pc_rows.begin(),pc_rows.end(),en::SettingsOption::HandheldGpu)==pc_rows.end(),"no HANDHELD GPU row elsewhere");
        int index=-1;auto c=en::settings_choices(sw,sw.s,en::SettingsOption::HandheldGpu,index);
        check(c.size()==2&&c[0]=="Normal"&&c[1]=="384 MHz"&&index==0,"HANDHELD GPU values");
        auto e=sw.s;check(en::settings_change(sw,e,en::SettingsOption::HandheldGpu,true)&&e.gpu_handheld_mhz==384u&&!en::settings_change(sw,e,en::SettingsOption::HandheldGpu,true),"384 MHz, no wrap");
        c=en::settings_choices(sw,sw.s,en::SettingsOption::Antialiasing,index);
        check(c.size()==4&&std::find(c.begin(),c.end(),"MSAA 4x")==c.end()&&c[std::size_t(index)]==(en::transparency_aa()==en::TransparencyAa::Sample?"MSAA 2x + Supersampling":"MSAA 2x"),"no MSAA 4x; msaa4 shows as supported MSAA 2x variant");
        check(en::supported_antialiasing({en::Antialiasing::Off,en::Antialiasing::Fxaa},en::Antialiasing::Msaa4x)==en::Antialiasing::Off&&
              en::supported_antialiasing({en::Antialiasing::Off,en::Antialiasing::Msaa4x},en::Antialiasing::Msaa4x)==en::Antialiasing::Msaa4x,"supported AA kept, else Off");
        // Frontend: four original rows plus ASPECT, RESOLUTION, AA, TEXTURE FILTER, HANDHELD GPU, LOG FILE.
        en::set_video_backend(&sw);
        check(en::SettingsAccess::window_extra(false)==32.f&&en::SettingsAccess::window_extra(true)==0.f,"Combined AA row sizes the windows (RESET is a window button, ENHANCEMENTS an Options entry)");
        const std::string ini="test_enhancements_switch.ini";{std::ofstream f(ini,std::ios::binary);f<<"LANGUAGE = 0\r\n";}
        en::set_language_target(ini,0,[](std::uint32_t){});
        check(en::SettingsAccess::window_extra(false)==48.f&&en::SettingsAccess::window_extra(true)==16.f,"Switch plus LANGUAGE window heights");
        en::clear_language_target();std::remove(ini.c_str());en::set_video_backend(nullptr);
    }
    // skip_logos (boot_logos.hpp, tweaks.hpp): a new press skips the boot logo on screen, no Settings row.
    {
        check(en::tweak_on(en::Tweak::SkipLogos)&&std::string(en::tweak_key(en::Tweak::SkipLogos))=="skip_logos","skip_logos on by default");
        check(en::is_tweak_option("skip_logos","always")&&en::is_tweak_option("skip_logos","off")&&!en::is_tweak_option("skip_logos","yes"),"the former row's values read");
        // The splash scene as ani_SPRANI_SPLASH_CVT holds it (offline check: work/enhancements/splash_starts.cpp):
        // background 0..792, an overlay 166..792, SEGA 0..264, Sumo 264..528, Ferrari 528..792.
        const std::uint32_t base=outrun::platform::PcSpraniAnimationBase(0x47u);
        std::vector<std::uint8_t> anim(0x400);
        auto put32=[&](std::uint32_t at,std::uint32_t v){std::memcpy(anim.data()+at,&v,4);};
        auto put16=[&](std::uint32_t at,std::int16_t v){std::memcpy(anim.data()+at,&v,2);};
        put32(0,base+0x10);put32(0x10,1);put32(0x14,base+0x20);   // scene 0: one component at +0x20 (the root)
        const std::int16_t spans[][2]{{166,792},{528,792},{264,528},{0,264},{0,264},{0,792}};
        put32(0x20+0x1c,6);put32(0x20+0x20,base+0x80);
        for(std::uint32_t k=0;k<6;++k){put16(0x80+k*0x4c,spans[k][0]);put16(0x80+k*0x4c+2,spans[k][1]);anim[0x80+k*0x4c+0x48]=3;}
        const auto ends=en::splash_logo_ends(anim,0x470000u);
        check(ends.size()==2&&ends[0]==264.f&&ends[1]==528.f,"logo ends 264, 528");
        auto context=std::make_unique<outrun::platform::NativeRuntimeContext>();auto& f=context->event_function36;
        outrun::platform::native_sprite2d(*context).state.banks[0x47].animation=anim;
        const std::uint32_t h=5u;auto* sp=f.frontend_sprites.get_mutable(h);   // 445555's splash instance
        sp->allocated=true;sp->token=0x470000u;sp->mode=1u;sp->status=1u;sp->first=0.f;sp->last=792.f;sp->frame=10.f;
        f.loader_stage12_state.optional_resource_631b38=h;
        en::boot_logos_frame(*context,0);check(sp->frame==10.f&&sp->status==1u,"no press: SEGA plays");
        en::boot_logos_frame(*context,1);check(sp->frame==264.f&&sp->status==1u,"a press: Sumo next");
        en::boot_logos_frame(*context,1);check(sp->frame==528.f&&sp->status==1u,"another: Ferrari");
        en::boot_logos_frame(*context,1);check(sp->status==3u&&sp->frame==792.f,"after the last: the splash ends");
        sp->status=1u;sp->frame=10.f;en::set_tweak(en::Tweak::SkipLogos,false);
        en::boot_logos_frame(*context,1);check(sp->frame==10.f,"skip_logos=0: the PC ignores the press");
        check(en::boot_splash_on_screen(*context),"skip_logos=0: the splash still counts as on screen (no press kept)");
        en::set_tweak(en::Tweak::SkipLogos,true);
        sp->status=3u;check(!en::boot_splash_on_screen(*context),"splash over: presses are kept again (title movie skip)");
        sp->status=1u;f.global_mode_6319a1=0u;check(!en::boot_splash_on_screen(*context),"no splash entry: not on screen");
        f.global_mode_6319a1=1u;check(en::boot_splash_on_screen(*context),"splash playing");
    }
    // Tweaks (tweaks.hpp): one options.ini key each, on by default, 0 = the PC's behaviour.
    {
        namespace pf=outrun::platform;
        check(en::tweak_on(en::Tweak::ScreenEdgeCullFix)&&std::string(en::tweak_key(en::Tweak::ScreenEdgeCullFix))=="screen_edge_cull_fix","screen_edge_cull_fix on by default");
        check(en::is_tweak_option("screen_edge_cull_fix","0")&&!en::is_tweak_option("screen_edge_cull_fix","maybe")&&!en::is_tweak_option("nope","1"),"tweak keys parsed as 0/1");
        pf::g_pc_view_half_width=320.0f;check(en::tweak_cull_half_width()==320.0f,"4:3: the 640-unit screen");
        pf::g_pc_view_half_width=480.f*16.f/9.f*0.5f;check(en::tweak_cull_half_width()==pf::g_pc_view_half_width,"16:9: the Hor+ view's edges");
        const std::string ini="test_enhancements_tweaks.ini";
        {std::ofstream f(ini,std::ios::binary);f<<"widescreen=1\r\nscreen_edge_cull_fix = 0\r\n";}
        en::tweaks_load(ini);check(!en::tweak_on(en::Tweak::ScreenEdgeCullFix)&&en::tweak_cull_half_width()==320.0f,"0: the original 4:3 cull");
        {std::ofstream f(ini,std::ios::binary);f<<"widescreen=1\n";}
        en::tweaks_load(ini);check(!en::tweak_on(en::Tweak::ScreenEdgeCullFix),"a missing key keeps the current value");
        {const bool culling=en::tweak_on(en::Tweak::DisableStageCulling),lods=en::tweak_on(en::Tweak::DisableVehicleLods);const unsigned n=en::tweak_draw_distance();
         {std::ofstream f(ini,std::ios::binary);f<<"disable_stage_culling=0\ndisable_vehicle_lods=0\ndraw_distance=256\n";}
         en::tweaks_load(ini);check(en::tweak_draw_distance()==16u&&en::draw_distance_level()==en::DrawDistanceLevel::Normal,"draw_distance=256 with the culling (the former Far 256): Normal");
         {std::ofstream f(ini,std::ios::binary);f<<"disable_stage_culling=1\ndisable_vehicle_lods=1\ndraw_distance=64\n";}
         en::tweaks_load(ini);check(en::tweak_draw_distance()==64u&&en::draw_distance_level()==en::DrawDistanceLevel::Medium,"draw_distance=64 without the culling (the former PlayStation default): Medium");
         for(const auto sections:{256u,512u}){
             {std::ofstream f(ini,std::ios::binary);f<<"draw_distance="<<sections<<"\n";}
             en::tweaks_load(ini);check(en::tweak_draw_distance()==sections&&en::draw_distance_level()==(sections==256u?en::DrawDistanceLevel::Far:en::DrawDistanceLevel::VeryFar),
                   "saved intermediate draw distances are recognized");}
         {std::ofstream f(ini,std::ios::binary);f<<"disable_stage_culling=1\ndisable_vehicle_lods=1\ndraw_distance=1024\n";}
         en::tweaks_load(ini);check(en::tweak_draw_distance()==1024u&&en::draw_distance_level()==en::DrawDistanceLevel::Max,"draw_distance=1024 without the culling: Max");
         en::set_tweak(en::Tweak::DisableStageCulling,culling);en::set_tweak(en::Tweak::DisableVehicleLods,lods);en::set_tweak_draw_distance(n);}
        {const bool on=en::tweak_on(en::Tweak::TrafficShadows);const auto range=en::tweak_traffic_shadow_distance();
         en::set_tweak_traffic_shadow_distance(60u);
         {std::ofstream f(ini,std::ios::binary);f<<"traffic_shadows=1\n";}
         en::tweaks_load(ini);check(en::tweak_on(en::Tweak::TrafficShadows)&&en::tweak_traffic_shadow_distance()==60u,"legacy traffic_shadows=1 retains the near range");
         for(const auto metres:{60u,90u,120u})check(en::is_tweak_option("traffic_shadow_distance",std::to_string(metres)),"valid traffic shadow range parsed");
         for(const auto invalid:{"0","-60","nan","100000","90.0","121"})check(!en::is_tweak_option("traffic_shadow_distance",invalid),"invalid traffic shadow range rejected");
         en::set_tweak_traffic_shadow_distance(120u);en::set_tweak_traffic_shadow_distance(0u);
         check(en::tweak_traffic_shadow_distance()==120u,"invalid shadow setter preserves the selected range");
         en::set_tweak_traffic_shadow_distance(range);en::set_tweak(en::Tweak::TrafficShadows,on);}
        check(en::transparency_aa_default()==en::TransparencyAa::Sample&&en::transparency_aa()==en::TransparencyAa::Sample&&en::is_tweak_option("transparency_supersampling","coverage")&&!en::is_tweak_option("transparency_supersampling","2"),"transparency_supersampling: per sample by default");
        {std::ofstream f(ini,std::ios::binary);f<<"transparency_supersampling=coverage\n";}
        en::tweaks_load(ini);check(en::transparency_aa()==en::TransparencyAa::Sample,"coverage (the former alpha-to-coverage choice): supersampling");
        // lens_flare_path_fix: on by default, 0 = 44A630's common/ read only
        check(en::tweak_on(en::Tweak::LensFlarePathFix)&&std::string(en::tweak_key(en::Tweak::LensFlarePathFix))=="lens_flare_path_fix","lens_flare_path_fix on by default");
        {std::ofstream f(ini,std::ios::binary);f<<"lens_flare_path_fix=0\n";}
        en::tweaks_load(ini);check(!en::tweak_on(en::Tweak::LensFlarePathFix),"lens_flare_path_fix=0: the original path");
        en::set_tweak(en::Tweak::LensFlarePathFix,true);
        // sky_glow: the glare switch (95AF09) on when the ini leaves it off; 0 = the ini's value
        check(en::tweak_on(en::Tweak::SkyGlow)&&en::tweak_windowed_95af08(0)==0x100u&&en::tweak_windowed_95af08(1)==0x101u,"sky_glow: glare on by default");
        check(en::tweak_windowed_95af08(0x201u)==0x201u,"sky_glow: an ini glare value kept");
        en::set_tweak(en::Tweak::SkyGlow,false);check(en::tweak_windowed_95af08(0)==0u&&en::tweak_windowed_95af08(1)==1u,"sky_glow=0: the ini alone");
        en::set_tweak(en::Tweak::SkyGlow,true);
        // car_base_shadow: on by default (the call's alpha as is), a decimal scales it, 0 = no draw
        {auto bits=[](float v){std::uint32_t u;std::memcpy(&u,&v,4);return u;};
         check(en::tweak_on(en::Tweak::CarBaseShadow)&&en::car_base_shadow_value(1.f)==bits(1.f)&&en::car_base_shadow_value(0.25f)==bits(0.25f),"car_base_shadow on by default");
         {std::ofstream f(ini,std::ios::binary);f<<"car_base_shadow=0.5\n";}
         en::tweaks_load(ini);check(en::tweak_on(en::Tweak::CarBaseShadow)&&en::car_base_shadow_value(1.f)==bits(0.5f),"car_base_shadow=0.5: alpha halved");
         check(en::is_tweak_option("car_base_shadow","0.5")&&en::is_tweak_option("car_base_shadow","1")&&!en::is_tweak_option("car_base_shadow","2")&&!en::is_tweak_option("car_base_shadow","-1"),"car_base_shadow values");
         {std::ofstream f(ini,std::ios::binary);f<<"car_base_shadow=0\n";}
         en::tweaks_load(ini);check(!en::tweak_on(en::Tweak::CarBaseShadow)&&en::car_base_shadow_value(1.f)==0u,"car_base_shadow=0: no shadow draw (the PC)");
         en::set_tweak(en::Tweak::CarBaseShadow,true);en::set_car_base_shadow_scale(1.f);}
        // particle_rendering_fix: on by default, 0 = 418CF0 as the PC
        check(en::tweak_on(en::Tweak::ParticleRenderingFix)&&std::string(en::tweak_key(en::Tweak::ParticleRenderingFix))=="particle_rendering_fix","particle_rendering_fix on by default");
        {std::ofstream f(ini,std::ios::binary);f<<"particle_rendering_fix=0\n";}
        en::tweaks_load(ini);check(!en::tweak_on(en::Tweak::ParticleRenderingFix),"particle_rendering_fix=0: the PC");
        en::set_tweak(en::Tweak::ParticleRenderingFix,true);
        // double_side_shading_fix: 73F04C / 73F050 linked as 73F044 / 73F048; 0 = the PC's fragments
        check(en::tweak_on(en::Tweak::DoubleSideShadingFix)&&en::tweak_light_fragment(2)==0u&&en::tweak_light_fragment(3)==1u&&en::tweak_light_fragment(1)==1u&&en::tweak_light_fragment(4)==4u,"double_side_shading_fix on by default");
        {std::ofstream f(ini,std::ios::binary);f<<"double_side_shading_fix=0\n";}
        en::tweaks_load(ini);check(en::tweak_light_fragment(2)==2u&&en::tweak_light_fragment(3)==3u,"double_side_shading_fix=0: the PC's fragments");
        en::set_tweak(en::Tweak::DoubleSideShadingFix,true);
        // hi_def_characters: the detailed character sets and the \Media\ GH00 files; 0 = the PC's
        check(en::tweak_on(en::Tweak::HiDefCharacters)&&en::tweak_chrset(11,true)==12u&&en::tweak_chrset(9,true)==9u&&en::tweak_chrset(5,true)==5u,"hi_def_characters: driver Alberto only");
        en::set_tweak(en::Tweak::RestoreJpClarissa,false);   // the USA sets alone
        check(en::tweak_chrset(9,false)==10u&&en::tweak_chrset(5,false)==7u&&en::tweak_chrset(6,false)==8u&&en::tweak_chrset(11,false)==11u&&en::tweak_chrset(8,false)==8u&&en::tweak_chrset(18,false)==18u,"hi_def_characters: passengers");
        check(en::tweak_chr_file("\\chr\\CHR_DR_GH00.bin")=="\\Media\\CHR_DR_GH00.bin"&&en::tweak_chr_file("\\chr\\CHR_DR_GH00_USA.bin")=="\\Media\\CHR_DR_GH00_USA.bin"&&en::tweak_chr_file("\\chr\\CHR_DR_L00.bin").empty(),"hi_def_characters: Media GH00 files");
        en::set_tweak(en::Tweak::RestoreJpClarissa,true);
        {std::ofstream f(ini,std::ios::binary);f<<"hi_def_characters=0\n";}
        en::tweaks_load(ini);check(en::tweak_chrset(11,true)==11u&&en::tweak_chrset(9,false)==9u&&en::tweak_chr_file("\\chr\\CHR_DR_GH00.bin").empty(),"hi_def_characters=0: the PC's sets");
        en::set_tweak(en::Tweak::HiDefCharacters,true);
        // restore_jp_clarissa: the JP passenger sets (then the detailed ones) and the ending's GAL
        check(en::tweak_on(en::Tweak::RestoreJpClarissa)&&en::tweak_chrset(6,false)==7u&&en::tweak_chrset(8,false)==7u&&en::tweak_chrset(6,true)==6u,"restore_jp_clarissa + hi_def: GH00");
        en::set_tweak(en::Tweak::HiDefCharacters,false);check(en::tweak_chrset(6,false)==5u&&en::tweak_chrset(8,false)==7u&&en::tweak_chrset(9,false)==9u,"restore_jp_clarissa alone: G00 / GH00");
        check(en::tweak_ending_character(1,0xcf)==0xceu&&en::tweak_ending_character(2,0xcf)==0xcfu&&en::tweak_ending_character(0,0xcd)==0xcdu,"ending GAL set");
        {std::ofstream f(ini,std::ios::binary);f<<"restore_jp_clarissa=0\n";}
        en::tweaks_load(ini);check(en::tweak_chrset(6,false)==6u&&en::tweak_ending_character(1,0xcf)==0xcfu,"restore_jp_clarissa=0: the USA Clarissa");
        en::set_tweak(en::Tweak::RestoreJpClarissa,true);en::set_tweak(en::Tweak::HiDefCharacters,true);
        // vibration: scaled by vibration_strength, sent on change and every 30th call, stopped; 0 = never
        {std::vector<std::pair<float,float>> sent;en::set_vibration_output([&](float l,float h){sent.push_back({l,h});});
         check(en::tweak_on(en::Tweak::Vibration)&&en::tweak_vibration_strength()==100u,"vibration on at 100% by default");
         en::vibration_set(0.5f,0.25f);en::vibration_set(0.5f,0.25f);
         check(sent.size()==1&&sent[0].first==0.5f&&sent[0].second==0.25f,"sent once while unchanged");
         for(unsigned k=0;k<en::VibrationRefreshCalls;++k)en::vibration_set(0.5f,0.25f);
         check(sent.size()==2,"refreshed while running");
         en::vibration_stop();check(sent.size()==3&&sent[2].first==0.f&&sent[2].second==0.f,"stopped");
         en::vibration_stop();check(sent.size()==3,"stop once");
         {std::ofstream f(ini,std::ios::binary);f<<"vibration_strength=50\n";}
         en::tweaks_load(ini);en::vibration_set(1.f,2.f);check(sent.size()==4&&sent[3].first==0.5f&&sent[3].second==0.5f,"strength 50%, clamped");
         check(en::is_tweak_option("vibration_strength","0")&&!en::is_tweak_option("vibration_strength","101")&&en::is_tweak_option("vibration","0"),"vibration keys");
         {std::ofstream f(ini,std::ios::binary);f<<"vibration=0\n";}
         en::tweaks_load(ini);en::vibration_set(1.f,1.f);check(sent.size()==5&&sent[4].first==0.f,"vibration=0: motors stopped");
         en::vibration_set(1.f,1.f);check(sent.size()==5,"vibration=0: nothing sent");
         en::set_tweak(en::Tweak::Vibration,true);en::set_tweak_vibration_strength(100);
         // vibration_tick: off outside the race (pause), off when the game stops sending (race end),
         // the race's next values start them again
         sent.clear();en::vibration_set(0.5f,0.5f);en::vibration_tick(true);check(sent.size()==1,"tick: running while the game sends");
         en::vibration_tick(false);check(sent.size()==2&&sent[1].first==0.f,"tick: the pause stops the motors");
         en::vibration_set(0.5f,0.5f);check(sent.size()==3&&sent[2].first==0.5f,"tick: back in the race, they resume");
         for(unsigned k=0;k<en::VibrationIdleTicks;++k)en::vibration_tick(true);
         check(sent.size()==4&&sent[3].first==0.f,"tick: no values for a few frames (race end), stopped");
         // VIBRATION On: a short pulse, then off
         en::set_tweak(en::Tweak::Vibration,false);sent.clear();
         check(en::vibration_step(true)&&sent.size()==1&&sent[0].first>0.f,"VIBRATION On: a pulse at once");
         for(unsigned k=0;k+1<en::VibrationPulseTicks;++k)en::vibration_tick(false);
         check(sent.size()==1,"pulse: held its frames");en::vibration_tick(false);check(sent.size()==2&&sent[1].first==0.f,"pulse: then off");
         en::set_vibration_output({});}
        // vibration_calc: the Xbox CalcVibrationValues (114C60); expected values from the Xbox code
        {std::uint32_t rough=0;
         check(en::vibration_surface(2,0,0xb,rough)==0.72999996f&&rough==1u,"surface: type 2 on stage 0xB shakes");
         rough=0;check(en::vibration_surface(2,1,0xb,rough)==0.25f&&rough==0u&&en::vibration_surface(0x400000,0,0x12,rough)==0.25f
             &&en::vibration_surface(0x400000,0,5,rough)==0.89999998f&&en::vibration_surface(1,0,0,rough)==0.f
             &&en::vibration_surface(0x80,0,0,rough)==0.85000002f&&en::vibration_surface(0x123,0,0,rough)==0.31f&&rough==0u,"surface table");
         std::vector<std::uint8_t> car(0xdd8);
         auto putf=[&](std::size_t o,float v){std::memcpy(car.data()+o,&v,4);};
         auto put=[&](std::size_t o,std::uint32_t v){std::memcpy(car.data()+o,&v,4);};
         auto base=[&](float speed,std::uint32_t ground){std::fill(car.begin(),car.end(),std::uint8_t(0));putf(0x1c4,speed);
             for(std::size_t w=0;w<4;++w)put(0x24c+4*w,ground);putf(0x268,0.5f);putf(0x264,-0.5f);};
         std::uint32_t stage=0;
         en::VibrationGame g{car.data(),car.size(),[&]{return stage;},[](std::uint32_t,float&){return false;}};
         en::VibrationCalcState st{};
         base(0.5f,4);put(8,0x80);auto m=en::vibration_calc(st,g);
         check(m.left==0.75f&&m.right==0.f&&st.hold==15u,"vibration_calc: impact");
         base(0.5f,4);m=en::vibration_calc(st,g);check(m.left==0.75f&&st.hold==14u,"vibration_calc: impact held");
         st={};stage=0xb;base(0.96f,2);m=en::vibration_calc(st,g);
         check(m.left==0x1.61e4ep-6f&&m.right==0.f&&st.hold==2u,"vibration_calc: rough ground");
         st={};base(0.5f,4);const std::int16_t rev=3000;std::memcpy(car.data()+0xd34,&rev,2);m=en::vibration_calc(st,g);
         check(m.left==0x1.eb851ep-7f&&m.right==0x1.c28f5cp-5f&&st.hold==2u,"vibration_calc: engine");
         st={};base(0.5f,4);putf(0x268,0.f);m=en::vibration_calc(st,g);
         check(m.left==0x1.b43958p-4f&&m.right==0x1.22d0e6p-5f&&st.hold==10u,"vibration_calc: bump");
         st={};base(0.f,4);put(8,0x80);m=en::vibration_calc(st,g);
         std::uint32_t f8=0;std::memcpy(&f8,car.data()+8,4);
         check(m.left==0.f&&m.right==0.f&&f8==0x80u,"vibration_calc: standstill");
         std::vector<std::pair<float,float>> sent;en::set_vibration_output([&](float l,float h){sent.push_back({l,h});});
         base(0.5f,4);put(8,0x80);en::vibration_game_frame(g);
         check(sent.size()==1&&sent[0].first==0.75f,"vibration on: the game frame drives the motors");
         en::set_tweak(en::Tweak::Vibration,false);base(0.5f,4);put(8,0x80);en::vibration_game_frame(g);
         std::memcpy(&f8,car.data()+8,4);
         check(sent.size()==1&&f8==0x80u,"vibration=0: no calculation, nothing sent");
         en::set_tweak(en::Tweak::Vibration,true);en::vibration_stop();en::set_vibration_output({});
         // the cue of each branch, the motors unchanged
         st={};base(0.5f,4);put(8,0x80);check(en::vibration_calc(st,g).cue==en::VibrationCue::Impact,"cue: impact");
         base(0.5f,4);check(en::vibration_calc(st,g).cue==en::VibrationCue::Impact,"cue: held with its value");
         st={};stage=0xb;base(0.96f,2);check(en::vibration_calc(st,g).cue==en::VibrationCue::Rough,"cue: rough ground");
         st={};stage=0;base(0.5f,4);std::memcpy(car.data()+0xd34,&rev,2);check(en::vibration_calc(st,g).cue==en::VibrationCue::Engine,"cue: engine");
         st={};base(0.5f,4);putf(0x268,0.f);check(en::vibration_calc(st,g).cue==en::VibrationCue::Bump,"cue: bump");
         st={};base(0.f,4);check(en::vibration_calc(st,g).cue==en::VibrationCue::None,"cue: standstill");}
        // HD vibration: pure frames per side, sent instead of the speeds when a pad registers them
        {using en::VibrationCue;
         const auto z=en::hd_vibration_frames(0.f,0.f,VibrationCue::Impact);
         check(z.left.amp_low==0.f&&z.left.amp_high==0.f&&z.right.amp_low==0.f&&z.right.amp_high==0.f
             &&z.left.freq_low==160.f&&z.left.freq_high==320.f&&z.right.freq_low==160.f&&z.right.freq_high==320.f,"hd: rest at the bases");
         const auto a=en::hd_vibration_frames(0.75f,0.25f,VibrationCue::None);
         check(a.left.amp_low==0.75f&&a.left.amp_high==0.75f*0.4f&&a.right.amp_high==0.25f&&a.right.amp_low==0.25f*0.4f,"hd: large motor low band left, small high band right");
         check(a.left.freq_low>160.f&&a.right.freq_low<160.f&&a.left.freq_high>a.right.freq_high,"hd: the pitch rises with the intensity");
         const auto b=en::hd_vibration_frames(0.75f,0.25f,VibrationCue::None);
         check(same_hd(a,b),"hd: deterministic");
         const auto imp=en::hd_vibration_frames(0.5f,0.5f,VibrationCue::Impact),rgh=en::hd_vibration_frames(0.5f,0.5f,VibrationCue::Rough),
             eng=en::hd_vibration_frames(0.5f,0.25f,VibrationCue::Engine);
         check(imp.left.freq_low<eng.left.freq_low&&rgh.right.freq_high>imp.right.freq_high&&imp.left.amp_low==rgh.left.amp_low,"hd: cues move the frequencies, not the amplitudes");
         const auto hi=en::hd_vibration_frames(5.f,5.f,VibrationCue::Contact);
         {const auto t=[](float l,float h,VibrationCue c){return en::hd_trigger_rumble(en::hd_vibration_frames(l,h,c));};
          const auto im=t(0.75f,0.2f,VibrationCue::Impact),gr=t(0.2f,0.3f,VibrationCue::Rough),ge=t(0.2f,0.f,VibrationCue::Gear),
              dr=t(0.4f,0.f,VibrationCue::Drift),en_=t(0.5f,0.5f,VibrationCue::Engine),st=t(0.f,0.f,VibrationCue::None);
          check(im.left==0.75f&&im.right==0.75f&&gr.right>gr.left&&ge.left==0.f&&ge.right>=0.4f&&dr.left>0.f&&dr.right==0.f
              &&en_.left==0.f&&en_.right==0.f&&st.left==0.f&&st.right==0.f,"hd: impulse triggers per cue, none for the engine");}
         check(hi.left.amp_low==1.f&&hi.right.freq_high<=1252.f&&hi.left.freq_low>=41.f&&hi.left.freq_low<=626.f,"hd: clamped to the HD Rumble ranges");
         std::vector<std::pair<float,float>> sent;std::vector<en::HdVibration> hd;
         en::set_vibration_output([&](float l,float h){sent.push_back({l,h});});
         en::vibration_set(0.5f,0.25f,VibrationCue::Engine);check(sent.size()==1&&sent[0].first==0.5f,"no HD output: the speeds");
         en::vibration_set(0.5f,0.25f,VibrationCue::Bump);check(sent.size()==1,"no HD output: the cue alone sends nothing");
         en::vibration_stop();sent.clear();
         en::set_hd_vibration_output([&](const en::HdVibration& v){hd.push_back(v);});
         en::vibration_set(0.5f,0.25f,VibrationCue::Engine);
         check(sent.empty()&&hd.size()==1&&same_hd(hd[0],eng),"HD output: the frames");
         en::vibration_set(0.5f,0.25f,VibrationCue::Bump);check(hd.size()==2&&hd[1].left.freq_low<hd[0].left.freq_low,"HD: a new cue is sent");
         for(unsigned k=0;k<en::VibrationRefreshCalls;++k)en::vibration_set(0.5f,0.25f,VibrationCue::Bump);
         check(hd.size()==3,"HD: refreshed while running");
         en::vibration_stop();check(hd.size()==4&&hd[3].left.amp_low==0.f&&hd[3].right.amp_high==0.f&&sent.empty(),"HD: stopped");
         bool present=false;en::set_hd_vibration_output([&](const en::HdVibration& v){hd.push_back(v);},[&]{return present;});
         en::vibration_set(0.5f,0.25f,VibrationCue::Engine);
         check(hd.size()==4&&sent.size()==1&&sent[0].first==0.5f&&sent[0].second==0.25f,"HD pad absent: the motor speeds");
         en::vibration_stop();present=true;en::vibration_set(0.5f,0.25f,VibrationCue::Engine);
         check(hd.size()==5&&sent.size()==2&&en::hd_vibration_supported(),"HD pad present: the frames");
         en::vibration_stop();
         // VIBRATION row: Off / On (HD by itself on an HD pad), saved to options.ini
         {const char* op="test_enh_vibration_row.ini";{std::ofstream f(op,std::ios::binary);f<<"# keep\nvibration=1\n";}
          en::tweaks_load(op);int index=-1;
          auto choices=en::vibration_choices(index);
          check(en::vibration_row_available()&&choices==std::vector<std::string>{"Off","On"}&&index==1,"row: On by default");
          {const auto c=en::enhancements_rows(en::EnhancementsPage::Controls,false);
           using R=en::EnhancementsRow;
           check(c.size()>=4&&c[0]==R::CustomDeadZone&&c[1]==R::DirectSteering&&c[2]==R::Vibration&&c[3]==R::VibrationLevel,
                 "CONTROLS: steering rows precede vibration");}
          {FakeBackend pc;bool listed=false;for(auto o:en::settings_options(pc))listed|=o==en::SettingsOption::Vibration;check(!listed,"no VIBRATION row in SETTINGS any more");}
          check(!en::vibration_step(true)&&en::vibration_step(false)&&!en::tweak_on(en::Tweak::Vibration)&&!en::vibration_step(false),"row: Off, no wrap");
          {std::ifstream f(op,std::ios::binary);const std::string t((std::istreambuf_iterator<char>(f)),{});
           check(t.find("# keep")!=std::string::npos&&t.find("\nvibration=0")!=std::string::npos,"row: saved");}
          check(en::vibration_step(true)&&en::tweak_on(en::Tweak::Vibration),"row: back On");
          en::set_hd_vibration_output({});
          en::set_vibration_output({});check(!en::vibration_row_available(),"row: no pad output, no row");
          std::remove(op);}
         en::set_tweak(en::Tweak::Vibration,true);en::set_hd_vibration_output({});en::set_vibration_output({});}
        // The game clock (QueryPerformanceCounter of 417890): a frame gap above 100 ms (a port stall)
        // counts as one 1/60 s tick, shorter gaps as they are.
        {static std::uint64_t now=1000u;outrun::platform::NativeRuntimePlatform p{};
         p.ticks=[](void*){return now;};p.frequency=[](void*){return std::uint64_t(6000u);};
         p.sleep_ns=[](void*,std::uint64_t){};p.main_loop=[](void*){return true;};
         const auto q=[&]{return outrun::platform::runtime_platform_clock_query(p,0x5960fcu);};
         check(q()==1000,"clock: first read");now+=300u;check(q()==1300,"clock: 50 ms as is");
         now+=1200u;check(q()==1400,"clock: a 200 ms stall is one tick");now+=100u;check(q()==1500,"clock: then runs on");}
        // hud_toggle: a press during a race fades the HUD out over 18 frames, a second one back in;
        // outside a race the 2D layer is untouched; a new race shows it again
        {en::hud_toggle_reset();
         check(en::tweak_on(en::Tweak::HudToggle)&&en::hud_alpha()==1.f&&en::hud_faded_colour(0x80ffffffu)==0x80ffffffu,"hud: shown by default");
         en::hud_toggle_frame(false,true);en::hud_toggle_frame(false,false);check(en::hud_alpha()==1.f,"hud: the key does nothing outside a race");
         en::hud_toggle_frame(true,false);en::hud_toggle_frame(true,true);
         check(en::hud_alpha()<1.f&&en::hud_alpha()>0.9f,"hud: the fade starts");
         for(unsigned k=0;k<en::HudFadeFrames;++k)en::hud_toggle_frame(true,true);
         check(en::hud_alpha()==0.f&&en::hud_faded_colour(0xff123456u)==0x00123456u,"hud: held key, one toggle; hidden after 0.3 s");
         en::hud_toggle_frame(true,false);for(unsigned k=0;k<en::HudFadeFrames/2;++k)en::hud_toggle_frame(true,false);
         check(en::hud_alpha()==0.f,"hud: stays hidden");
         en::hud_toggle_frame(true,true);for(unsigned k=0;k<en::HudFadeFrames/2-1;++k)en::hud_toggle_frame(true,true);
         const auto half=en::hud_faded_colour(0xff000000u)>>24;check(half>=120u&&half<=136u,"hud: half way back in");
         en::hud_toggle_frame(true,true);en::hud_toggle_frame(true,false);en::hud_toggle_frame(true,true);   // hide again
         en::hud_toggle_frame(false,false,false,true);check(en::hud_alpha()==1.f,"hud: the pause menu is drawn");
         en::hud_toggle_display(false);check(en::hud_alpha()<1.f,"hud: the frame leaving the pause keeps it hidden");
         en::hud_toggle_frame(true,false);check(en::hud_alpha()<1.f,"hud: still hidden after the pause");
         en::hud_toggle_frame(false,false);check(en::hud_alpha()==1.f,"hud: untouched outside the race");
         en::hud_toggle_frame(true,false);check(en::hud_alpha()==1.f,"hud: a new race shows it");
         en::set_tweak(en::Tweak::HudToggle,false);en::hud_toggle_frame(true,true);en::hud_toggle_frame(true,false);en::hud_toggle_frame(true,true);
         check(en::hud_alpha()==1.f,"hud_toggle=0: no key");
         en::set_tweak(en::Tweak::HudToggle,true);en::hud_toggle_reset();
         en::hud_toggle_frame(true,false,true);en::hud_toggle_frame(true,false,true);check(en::hud_alpha()<1.f,"hud: the pad button toggles");
         en::hud_toggle_reset();en::hud_toggle_set_pad(false);en::hud_toggle_frame(true,false,false);en::hud_toggle_frame(true,false,true);
         check(en::hud_alpha()==1.f,"hud: no pad button where the platform uses it (Switch R3)");
         en::hud_toggle_reset();}
        // camera views: the cycle 2 -> 1 -> 0 -> 4 -> 3 -> TV -> CUSTOM -> 2, crash views first,
        // CUSTOM's eye / FOV, the rows and keys
        {namespace dv=outrun::driving;auto& cv=en::g_camera_views;
         std::vector<std::uint8_t> cam(0x400),car(0x100);dv::Bytes c(cam.data(),cam.size()),k(car.data(),car.size());
         auto at=[&](float z){k.putf(0x14,10.f);k.putf(0x18,1.f);k.putf(0x1c,z);};
         auto ground=[](dv::CourseProbe& p){p.y=0.5f;};
         en::camera_views_reset();check(!cv.extra_views&&!cv.tv&&cv.custom_on,"CUSTOM VIEW on by default, the far / high / TV views off");
         {c.put8(0x34a,0);std::vector<int> d;
          for(int n=0;n<2;++n){const auto before=c.i8(0x34a);c.put8(0x34a,before==0?2:before-1);en::camera_views_step(c,before,true);d.push_back(int(cv.extra)*100+c.i8(0x34a));}
          check(d==std::vector<int>{400+4,2},"default cycle: 0 -> CUSTOM (view 4 under it) -> 2");en::camera_views_reset();}
         en::set_tweak(en::Tweak::ExtraViews,true);en::set_tweak(en::Tweak::TvCamera,true);   // the optional views
         c.put8(0x34a,1);en::camera_views_step(c,2,true);check(cv.extra==en::ExtraView::None&&c.i8(0x34a)==1,"2 -> 1 is the game's");
         std::vector<int> cycle;
         for(int n=0;n<5;++n){const auto before=c.i8(0x34a);c.put8(0x34a,before==0?2:before-1);   // the game's step (484A40)
             en::camera_views_step(c,before,true);cycle.push_back(int(cv.extra)*100+c.i8(0x34a));}
         check(cycle==std::vector<int>{0,100+4,200+3,300+0,400+4},"cycle: 1 -> 0, far (4), high (3), TV (view 0 under it), CUSTOM (view 4 under it)");
         c.put8(0x34a,3);en::camera_views_step(c,4,true);check(cv.extra==en::ExtraView::None&&c.i8(0x34a)==2,"CUSTOM -> the game's 2");
         // TV
         cv.extra=en::ExtraView::Tv;cv.anchored=false;c.put8(0x34a,0);
         at(0.f);en::camera_views_tv(c,k,ground);at(1.f);en::camera_views_tv(c,k,ground);at(2.f);en::camera_views_tv(c,k,ground);
         check(c.f32(0x100)>32.f&&std::fabs(c.f32(0xfc)-3.0f)<0.01f&&c.f32(0x104)==10.f&&c.f32(0x10c)==2.f,"TV: the eye ahead on the ground, looking at the car");
         const float fov=c.f32(0xa4),eye_z=c.f32(0x100);
         check(fov>16.f*0.0174f&&fov<55.f*0.0175f&&c.f32(0xac)==fov,"TV: FOV from the distance");
         at(eye_z+20.f);en::camera_views_tv(c,k,ground);check(c.f32(0x100)>eye_z+20.f,"TV: passed, a new point ahead");
         c.put16(0x340,30);c.putf(0x100,-1.f);en::camera_views_tv(c,k,ground);check(c.f32(0x100)==-1.f,"TV: a crash view runs, the game's camera");
         c.put16(0x340,0);
         // CUSTOM VIEW
         cv.extra=en::ExtraView::Custom;cv.custom={3.f,8.f,10.f,60.f};
         std::array<std::uint8_t,0x34> table{};dv::Bytes te(table.data(),table.size());te.putf(0x24,1.2f);te.putf(0x2c,-1.f);
         auto e=en::camera_views_entry(c,te,4);
         check(e.data()!=te.data()&&std::fabs(e.f32(0x24)-60.f*0.0174532924f)<1e-6f&&te.f32(0x24)==1.2f,"CUSTOM: its FOV on a private copy of view 4's entry");
         en::camera_views_custom_eye(c,e,4);
         check(e.f32(4)==3.f&&e.f32(8)==8.f-1.f&&std::fabs(e.f32(0x10)-(3.f-std::tan(10.f*0.0174532924f)*8.f))<1e-5f&&e.f32(0x14)==0.f,"CUSTOM: eye height / distance (+2C trim), target pitched down");
         check(en::camera_views_entry(c,te,3).data()==te.data(),"other views keep the table");
         c.put16(0x344,5);check(en::camera_views_entry(c,te,4).data()==te.data(),"CUSTOM: crash views first");c.put16(0x344,0);
         c.put8(0x34a,2);check(en::camera_views_frame_view(c)==2,"the view in use");
         cv.editing=true;cv.extra=en::ExtraView::Custom;check(en::camera_views_frame_view(c)==4,"editor open: CUSTOM VIEW shown");
         c.put16(0x340,3);check(en::camera_views_frame_view(c)==2,"editor open: a crash view first");c.put16(0x340,0);
         cv.editing=false;cv.show_custom=true;en::camera_views_step(c,2,false);
         check(c.i8(0x34a)==4&&!cv.show_custom,"SAVE: the race goes on in CUSTOM VIEW");
         cv.extra=en::ExtraView::None;c.put8(0x34a,2);
         {std::uint8_t d=0;
          check(en::parse_key_name("b",d)&&d==0x30&&en::parse_key_name("q",d)&&d==0x10&&en::parse_key_name("m",d)&&d==0x32
              &&en::parse_key_name("1",d)&&d==0x02&&en::parse_key_name("f10",d)&&d==0x44&&en::parse_key_name("none",d)&&d==0
              &&!en::parse_key_name("shift",d)&&!en::parse_key_name("f13",d),"key names and scan codes");
          check(!en::is_tweak_option("look_back","1")&&!en::is_tweak_option("look_back_pad","right"),"no look-back keys");}
         check(!en::is_tweak_option("race_pad_layout","1")&&!en::is_tweak_option("pad_accelerate","bottom"),
               "retired race pad overrides are no longer options");
         // rows and keys
         {std::ofstream f(ini,std::ios::binary);}
         en::tweaks_load(ini);
         int index=-1;cv.custom={2.f,5.5f,0.f,80.f};
         auto h=en::custom_view_choices(en::CustomViewRow::Height,index);check(h[std::size_t(index)]=="2.00 m","row: height");
         auto p=en::custom_view_choices(en::CustomViewRow::Pitch,index);check(p[std::size_t(index)]=="Level"&&p.front()=="Up 10"&&p.back()=="Down 30","row: angle in words");
         check(en::custom_view_step(en::CustomViewRow::Fov,true)&&cv.custom.fov==85.f,"row: FOV +5");
         FakeBackend pc;
         {const auto front=en::settings_options(pc);check(std::find(front.begin(),front.end(),en::SettingsOption::CustomView)==front.end()
               &&!front.empty()&&std::find(front.begin(),front.end(),en::SettingsOption::Reset)==front.end()&&std::find(front.begin(),front.end(),en::SettingsOption::Enhancements)==front.end(),
               "SETTINGS: no RESET (a window button), ENHANCEMENTS or CUSTOM VIEW row");}
         en::set_tweak(en::Tweak::CustomView,true);
         {const auto cam=en::enhancements_rows(en::EnhancementsPage::Camera,false);
          check(std::find(cam.begin(),cam.end(),en::EnhancementsRow::EditView)==cam.end(),"EDIT VIEW not in the title's CAMERA page");}
         en::set_hud_full_width(true);   // the race (modes 16 / 18): the pause shows them
         {const auto cam=en::enhancements_rows(en::EnhancementsPage::Camera,true);
          check(std::count(cam.begin(),cam.end(),en::EnhancementsRow::EditView)==1,"EDIT VIEW in the race pause's CAMERA page");}
         const auto rows=en::settings_options(pc);
         const auto row=std::size_t(std::find(rows.begin(),rows.end(),en::SettingsOption::Enhancements)-rows.begin());   // absent: rows.size()
         check(row==rows.size()&&std::find(rows.begin(),rows.end(),en::SettingsOption::Reset)==rows.end(),"the race pause's SETTINGS: no RESET row, no ENHANCEMENTS");
         {int i=-1;auto set=en::settings_choices(pc,pc.s,en::SettingsOption::CustomView,i);check(set.size()==1&&set[0]=="Edit"&&i==0,"CUSTOM VIEW: Edit");
          auto e=pc.s;check(!en::settings_change(pc,e,en::SettingsOption::CustomView,true),"CUSTOM VIEW is not stepped");
          check(!en::settings_confirm(row)&&!en::settings_confirm_option(en::SettingsOption::Vibration)&&!en::view_editor_active(),
              "confirm: nothing before the screen listed its rows, nothing on another row");
          cv.custom.fov=80.f;cv.extra=en::ExtraView::None;
          check(en::settings_confirm_option(en::SettingsOption::CustomView)&&en::view_editor_active()&&cv.extra==en::ExtraView::Custom,"confirm opens the editor on CUSTOM VIEW");
          check(en::view_editor_menu()==en::ViewEditorMenu::Build&&en::hud_alpha()==1.f,"editor: the SETTINGS window becomes it (built at its next display), 2D shown");
          en::view_editor_set_menu(en::ViewEditorMenu::Open);   // as SettingsAccess::editor does
          check(std::string(en::view_editor_label(0))=="HEIGHT"&&std::string(en::view_editor_label(3))=="FOV"&&std::string(en::view_editor_label(4))=="SAVE"
              &&std::string(en::view_editor_label(5))=="CANCEL","rows: HEIGHT DISTANCE ANGLE FOV SAVE CANCEL");
          unsigned sounds=0;const auto sound=[&]{++sounds;return true;};
          check(en::view_editor_action(3,5,sound)==std::optional<bool>(true)&&cv.custom.fov==85.f&&sounds==1,"FOV row, right: FOV +5, the step sound");
          const float h0=cv.custom.height;
          check(en::view_editor_action(0,5,sound)&&cv.custom.height>h0&&en::view_editor_action(0,3,sound)&&cv.custom.height==h0,"HEIGHT row: right / left");
          check(!en::view_editor_action(1,2,sound)&&!en::view_editor_action(1,4,sound),"actions 2 / 4: the list's own");
          check(en::view_editor_action(3,1,sound)&&!en::view_editor_active()&&cv.custom.fov==80.f&&cv.extra==en::ExtraView::None
              &&en::view_editor_menu()==en::ViewEditorMenu::Restore,"Back (Circle): values and view restored, SETTINGS back");
          en::view_editor_set_menu(en::ViewEditorMenu::Closed);
          check(en::settings_confirm_option(en::SettingsOption::CustomView),"reopened");en::view_editor_set_menu(en::ViewEditorMenu::Open);
          check(en::view_editor_action(1,1,sound)&&!en::view_editor_active()&&en::view_editor_menu()==en::ViewEditorMenu::Restore,"back: as CANCEL");
          check(en::settings_confirm_option(en::SettingsOption::CustomView),"reopened");en::view_editor_set_menu(en::ViewEditorMenu::Open);
          const float d0=cv.custom.distance;(void)en::view_editor_action(1,5,sound);
          check(en::view_editor_action(1,0,sound)&&!en::view_editor_active()&&cv.custom.distance>d0&&cv.extra==en::ExtraView::Custom,"confirm (Cross) on any row: SAVE, kept on CUSTOM VIEW");
          {std::ifstream f(ini,std::ios::binary);std::stringstream t;t<<f.rdbuf();check(t.str().find("custom_view_distance=")!=std::string::npos,"SAVE: written to options.ini");}
          en::view_editor_set_menu(en::ViewEditorMenu::Closed);cv.extra=en::ExtraView::None;
          cv.edit_row=0;}
         en::set_hud_full_width(false);
         {std::ofstream f(ini,std::ios::binary);f<<"custom_view_height=4.5\ncustom_view_fov=200\n";}
         en::tweaks_load(ini);check(cv.custom.height==4.5f&&cv.custom.fov==80.f,"keys: height read, an out-of-range FOV refused");
         check(en::is_tweak_option("custom_view_pitch","-10")&&!en::is_tweak_option("custom_view_pitch","40"),"custom_view_pitch range");
         for(auto t:{en::Tweak::ExtraViews,en::Tweak::TvCamera,en::Tweak::CustomView})en::set_tweak(t,false);
         check(!cv.extra_views&&!cv.tv&&!cv.custom_on,"keys at 0: the PC's three views");
         en::set_tweak(en::Tweak::CustomView,true);
         en::set_tweak(en::Tweak::ExtraViews,false);en::set_tweak(en::Tweak::TvCamera,false);
         cv.custom={};en::camera_views_reset();}
        {const float saved=outrun::platform::g_pc_view_half_width;
         en::set_hud_full_width(false);en::set_hud_end_screen(false);
         for(const auto mode:{19u,33u}){
             outrun::platform::g_pc_view_half_width=426.6667f;en::set_hud_goal_mode(mode);
             check(en::hud_full_width()&&!en::hud_race_scene()&&en::hud_fill_scale()==1.f,"goal score remains visible without stretching result panels or enabling race-only rendering");
             outrun::platform::g_pc_view_half_width=320.f;check(!en::hud_full_width(),"goal HUD preserves the 4:3 canvas");
         }
         en::set_hud_goal_mode(32);outrun::platform::g_pc_view_half_width=426.6667f;
         check(!en::hud_full_width(),"return to menus restores authored clipping");
         outrun::platform::g_pc_view_half_width=saved;}
        // GAME OVER / TO MENU (modes 27 / 28) in wide: full-width 2D, full-layer records stretched; 4:3 untouched
        {const float saved=outrun::platform::g_pc_view_half_width;
         check(en::hud_end_screen_mode(27)&&en::hud_end_screen_mode(28)&&!en::hud_end_screen_mode(16)&&!en::hud_end_screen_mode(25),"end screens: 27 and 28");
         outrun::platform::g_pc_view_half_width=320.f;en::set_hud_end_screen(true);
         check(!en::hud_full_width()&&en::hud_fill_scale()==1.f&&en::hud_fill_x(0.f,en::hud_fill_scale())==0.f,"4:3: nothing changes");
         outrun::platform::g_pc_view_half_width=1280.f*480.f/720.f*0.5f;   // 16:9: 426.67
         const float k=en::hud_fill_scale();
         check(en::hud_full_width()&&std::fabs(k-426.6667f/320.f)<1e-4f&&std::fabs(en::hud_fill_x(0.f,k)+106.6667f)<1e-3f&&std::fabs(en::hud_fill_x(640.f,k)-746.6667f)<1e-3f
             &&en::hud_fill_x(320.f,k)==320.f,"16:9: the 640 units stretched to the full width around the centre");
         {float qx[4]{0.f,640.f,640.f,0.f};const float qy[4]{0.f,0.f,480.f,480.f};float sx=1.f,ix=0.f;
          check(en::hud_fill_quad(qx,qy,k)&&std::fabs(qx[0]+106.6667f)<1e-3f&&std::fabs(qx[1]-746.6667f)<1e-3f,"a full-layer quad (the fade) fills the width");
          float hx[4]{100.f,540.f,540.f,100.f};check(!en::hud_fill_quad(hx,qy,k)&&hx[0]==100.f,"a smaller quad is left alone");
          check(en::hud_fill_image(ix,sx,640.f,0.f,1.f,480.f,k)&&std::fabs(sx-k)<1e-6f&&std::fabs(ix+106.6667f)<1e-3f,"a full-layer image fills the width");
          float q1[4]{0.f,640.f,640.f,0.f};check(!en::hud_fill_quad(q1,qy,1.f)&&q1[1]==640.f,"scale 1: untouched");}
         {const float tx[4]{0.f,0.f,512.f,512.f},ty[4]{0.f,480.f,0.f,480.f},bx[4]{0.f,0.f,128.f,128.f};
          float a1[16]{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1},a2[16]{1,0,0,0, 0,1,0,0, 0,0,1,0, 512,0,0,1};
          en::set_hud_end_screen(true);
          check(en::hud_fill_matrix(tx,ty,a1,k)&&en::hud_fill_matrix(bx,ty,a2,k),"the fade's 512 + 128 tiles are stretched");
          check(std::fabs(a1[12]+106.6667f)<1e-3f&&std::fabs(512.f*a1[0]+a1[12]-(128.f*a2[0]+a2[12])+128.f*a2[0])<1e-2f
              &&std::fabs(128.f*a2[0]+a2[12]-746.6667f)<1e-2f,"the tiles stay joined and fill -106.7 .. 746.7");
          float small[16]{1,0,0,0, 0,1,0,0, 0,0,1,0, 200,100,0,1};const float sy[4]{0.f,60.f,0.f,60.f};
          check(!en::hud_fill_matrix(bx,sy,small,k)&&small[12]==200.f,"the banner (not full height) is left alone");
          {const float vx[4]{0.f,0.f,62.f,62.f},vy[4]{0.f,62.f,0.f,62.f};float veil[16]{12,0,0,0, 0,10,0,0, 0,0,1,0, -52,-70,0,1};
           check(en::hud_fill_matrix(vx,vy,veil,k)&&veil[12]<=-106.6f&&62.f*veil[0]+veil[12]>=746.6f,"mode 27's white veil (-52..692) covers the wide screen");}
          en::set_hud_end_screen(false);check(en::hud_end_screen_mode(32),"the fade carries the full width into the frontend");
          en::set_hud_end_screen(true);en::set_hud_end_screen(false);check(!en::hud_end_screen_mode(32),"a frame without the fade ends it");
          // The title's own full-height pieces (its background) must not keep the carry forever.
          for(int f=0;f<4;++f){float m[16]{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};en::set_hud_end_screen(en::hud_end_screen_mode(28));(void)en::hud_fill_matrix(tx,ty,m,k);}   // TO MENU, the fade starting
          unsigned carried=0;
          for(unsigned f=0;f<60;++f){float m[16]{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
              const bool on=en::hud_end_screen_mode(32);carried+=on?1u:0u;
              en::set_hud_end_screen(on);if(on)(void)en::hud_fill_matrix(tx,ty,m,k);}
          check(carried>=20u&&carried<32u&&!en::hud_end_screen_mode(32),"the carry lasts the fade (~20 frames), not the title");}
         check(en::hud_covers_layer(0.f,640.f,0.f,480.f)&&!en::hud_covers_layer(100.f,540.f,0.f,480.f)&&!en::hud_covers_layer(0.f,640.f,100.f,380.f),"only full-layer records");
         en::set_hud_end_screen(false);check(!en::hud_full_width()&&en::hud_fill_scale()==1.f&&!en::hud_race_scene(),"other screens: the 4:3 clip, race marker untouched");
         outrun::platform::g_pc_view_half_width=saved;}
        // cd_switcher: next / previous unlocked track, wrapping; 0..6 always, the rest by the 5C9AB0 bits
        {std::array<std::uint8_t,0x100> lic{};
         auto un=[&](int t){return en::cd_switcher_unlocked(lic.data(),lic.size(),t);};
         check(un(0)&&un(6)&&!un(7)&&!un(27)&&!un(28)&&!un(-1),"cd: 0..6 always, the others locked on a new license");
         check(en::cd_switcher_step(0,true,un)==1&&en::cd_switcher_step(6,true,un)==0&&en::cd_switcher_step(0,false,un)==6,"cd: wraps over the unlocked tracks");
         lic[0x28+172/8]|=std::uint8_t(1u<<(172%8));   // track 7's bit
         check(un(7)&&en::cd_switcher_step(6,true,un)==7&&en::cd_switcher_step(0,false,un)==7,"cd: an unlocked track joins the cycle");
         check(en::cd_switcher_step(3,true,[](int){return false;})==3,"cd: nothing else unlocked, the track stays");
         {int order[en::CdSwitcherTracks];for(int i=0;i<en::CdSwitcherTracks;++i)order[i]=(i*5)%en::CdSwitcherTracks;   // 0,5,10,..
          check(en::cd_switcher_step(0,true,nullptr,order)==5&&en::cd_switcher_step(5,false,nullptr,order)==0&&en::cd_switcher_step(0,false,nullptr,order)==23,
                "cd_switcher_shuffle: steps follow the order, wrapping");
          check(en::cd_switcher_step(0,true,un,order)==5&&en::cd_switcher_step(5,true,un,order)==2,"cd_switcher_shuffle: locked tracks skipped");}
         check(std::string(en::cd_switcher_track_title(13))=="Rush a Difficulty (1989)"&&!en::cd_switcher_track_title(28),"cd_switcher_title names");
         {std::string t;std::uint32_t argb;check(!en::cd_switcher_title(t,argb),"cd_switcher_title: nothing before a change");}
         en::CdSwitcherPad pad{};check(en::parse_cd_switcher_pad("dpad_up",pad)&&pad==en::CdSwitcherPad::DpadUp&&!en::parse_cd_switcher_pad("a",pad),"cd_switcher_pad names");
         check(en::cd_switcher_keys().next==0x2d&&en::cd_switcher_keys().prev==0x2c&&en::tweak_on(en::Tweak::CdSwitcher),"cd: X / Z by default, on");
         check(en::is_tweak_option("cd_switcher_next_key","n")&&!en::is_tweak_option("cd_switcher_pad","r3"),"cd keys");
         // allow_horn: on by default, a CONTROLS row
         {check(en::tweak_on(en::Tweak::AllowHorn)&&std::string(en::tweak_key(en::Tweak::AllowHorn))=="allow_horn","allow_horn: on by default");
          const auto c=en::enhancements_rows(en::EnhancementsPage::Controls,false);
          check(std::find(c.begin(),c.end(),en::EnhancementsRow::Horn)!=c.end(),"allow_horn: HORN row in CONTROLS");}
         // smooth_view_blend: the blend weight eased (ends kept), the PC's straight weight when off
         {check(en::tweak_on(en::Tweak::SmoothViewBlend)&&en::camera_views_blend_weight(1.f)==1.f&&en::camera_views_blend_weight(0.f)==0.f
                &&en::camera_views_blend_weight(0.5f)==0.5f&&en::camera_views_blend_weight(0.1f)<0.05f&&en::camera_views_blend_weight(0.9f)>0.95f,"smooth_view_blend: eased");
          en::set_tweak(en::Tweak::SmoothViewBlend,false);
          check(en::camera_views_blend_weight(0.1f)==0.1f,"smooth_view_blend off: the PC's weight");
          en::set_tweak(en::Tweak::SmoothViewBlend,true);
          const auto f=en::enhancements_rows(en::EnhancementsPage::Camera,false);
          check(std::find(f.begin(),f.end(),en::EnhancementsRow::SmoothViews)!=f.end(),"smooth_view_blend: SMOOTH VIEWS row in CAMERA");}}
        // launcher_display: outrun2006.ini's display (the OR2_ENHANCEMENTS=OFF start settings)
        {std::filesystem::create_directories("test_enh_launcher");
         {std::ofstream f("test_enh_launcher/outrun2006.ini",std::ios::binary);f<<"DX/ADAPTER = 0\r\nDX/RES/WIDTH = 1024\r\nDX/RES/HEIGHT = 768\r\nDX/ANTIALIASING = 2\r\nDX/WINDOWED = 257\r\n";}
         const auto d=en::launcher_display("test_enh_launcher");
         check(d.read&&d.windowed&&!d.video.widescreen&&d.video.resolution==en::resolution_at(768,false)&&d.video.antialiasing==en::Antialiasing::Msaa4x&&d.video.frame_rate==60,"launcher: 4:3 768, MSAA, windowed");
         {std::ofstream f("test_enh_launcher/outrun2006.ini",std::ios::binary);f<<"DX/ANTIALIASING = 0\r\nDX/WINDOWED = 0\r\n";}
         const auto e=en::launcher_display("test_enh_launcher");
         check(e.read&&!e.windowed&&e.video.resolution.height==480&&e.video.antialiasing==en::Antialiasing::Off,"launcher: defaults 640x480, full screen, no AA");
         check(!en::launcher_display("test_enh_launcher_none").read,"launcher: no ini");
         std::filesystem::remove_all("test_enh_launcher");}
        // DualSense HD haptics: the Bluetooth 0x32 report, the actuator signal, the stream
        {namespace ds=en::dualsense;
         const std::uint8_t digits[]{'1','2','3','4','5','6','7','8','9'};
         check(ds::crc32_with_seed(digits[0],digits+1,8)==0xcbf43926u,"dualsense: CRC-32 as zlib (the seed is the first byte)");
         std::int8_t samples[2*ds::HapticsFramesPerReport];for(int i=0;i<2*ds::HapticsFramesPerReport;++i)samples[i]=std::int8_t(i-32);
         std::uint8_t r[ds::HapticsReportSize];ds::build_haptics_report(samples,7,0x13,r);
         std::uint32_t crc=0;std::memcpy(&crc,r+ds::HapticsReportSize-4,4);
         check(r[0]==0x32&&r[1]==0x30&&r[2]==0x91&&r[3]==7&&r[4]==0xfe&&r[9]==0xff&&r[10]==7&&r[11]==0x92&&r[12]==64
             &&std::memcmp(r+13,samples,64)==0&&r[77]==0&&r[137]==0&&crc==ds::crc32_with_seed(0xa2,r,ds::HapticsReportSize-4),"dualsense: report 0x32 layout and CRC");
         ds::Synth a,b;float fa[64],fb[64];
         check(a.silent(),"synth: silent at rest");
         a.set(en::hd_vibration_frames(0.6f,0.f,en::VibrationCue::Bump));b.set(en::hd_vibration_frames(0.6f,0.f,en::VibrationCue::Bump));
         a.render(fa,32,3000);b.render(fb,32,3000);
         bool left=false,right_quiet=true,bounded=true;
         for(int i=0;i<32;++i){left|=std::fabs(fa[2*i])>0.01f;right_quiet&=std::fabs(fa[2*i+1])<1e-6f;bounded&=std::fabs(fa[2*i])<=1.f;}
         check(std::memcmp(fa,fb,sizeof fa)==0&&left&&right_quiet&&bounded&&!a.silent(),"synth: the large motor on the left actuator, deterministic, bounded");
         a.set({});a.render(fa,32,3000);check(a.silent()&&std::fabs(fa[62])<0.05f,"synth: ramps down to silence");
         struct Sent{std::vector<std::vector<std::uint8_t>> reports;std::mutex m;};auto sent=std::make_shared<Sent>();
         ds::Haptics h([sent]{ds::Link l;l.bluetooth=true;l.write=[sent](const std::uint8_t* d,std::size_t n){std::lock_guard<std::mutex> g(sent->m);sent->reports.emplace_back(d,d+n);return true;};return l;});
         h.start();for(int k=0;k<100&&!h.present();++k)std::this_thread::sleep_for(std::chrono::milliseconds(10));
         check(h.present(),"haptics: linked");
         h.set(en::hd_vibration_frames(0.5f,0.5f,en::VibrationCue::Engine));
         std::this_thread::sleep_for(std::chrono::milliseconds(120));h.stop();
         std::size_t n=0;bool ok=true;{std::lock_guard<std::mutex> g(sent->m);n=sent->reports.size();
             for(std::size_t i=0;i<n;++i){const auto& rep=sent->reports[i];std::uint32_t c=0;std::memcpy(&c,rep.data()+138,4);
                 ok&=rep.size()==ds::HapticsReportSize&&rep[0]==0x32&&rep[10]==std::uint8_t(i)&&c==ds::crc32_with_seed(0xa2,rep.data(),138);}}
         check(n>=4&&n<=40&&ok&&!h.present(),"haptics: ~94 reports / s, counted, stopped");
         float quad[4*16];std::fill(std::begin(quad),std::end(quad),0.25f);
         ds::Haptics u([]{return ds::Link{};});u.set(en::hd_vibration_frames(0.5f,0.5f,en::VibrationCue::None));u.usb_audio_fill(quad,16,48000);
         bool keep=true,moved=false;for(int i=0;i<16;++i){keep&=quad[4*i]==0.25f&&quad[4*i+1]==0.25f;moved|=quad[4*i+2]!=0.25f;}
         check(keep&&moved,"usb: channels 3 and 4 only");}
        // DLSS in the shared AA list (shown only when a port registers it: test_fsr_settings)
        {en::Antialiasing aa{};check(en::parse_antialiasing("dlss",aa)&&aa==en::Antialiasing::Dlss&&std::string(en::antialiasing_key(aa))=="dlss"
            &&std::string(en::antialiasing_label(aa))=="DLSS","antialiasing=dlss");}
        // node_lists: an enhancement's list under an address above any stage data, FFFF appended
        {const std::uint16_t three[]={7,8,9};const auto a=en::node_list_add(three,3);
         const auto* l=en::node_list_find(a);
         check(en::is_node_list_address(a)&&!en::is_node_list_address(0x7fffffffu)&&l&&*l==std::vector<std::uint16_t>{7,8,9,0xffff},"node list stored");
         for(std::size_t k=0;k<en::NodeListRingSize;++k)(void)en::node_list_add(three,3);
         check(!en::node_list_find(a)&&!en::node_list_find(0x1000u),"node list replaced after a ring of later lists");}
        // draw_distance: the next sections' lists merged, each node once, the excluded ones only from the car's section
        {check(en::tweak_draw_distance()==256u&&en::is_tweak_option("draw_distance","0")&&en::is_tweak_option("draw_distance","1024")
             &&!en::is_tweak_option("draw_distance","1025")&&!en::is_tweak_option("draw_distance","-1"),"draw_distance High (256) by default, 0..1024");
         check(en::draw_distance_excluded(0,1,0xd)&&en::draw_distance_excluded(65,1,0x27)&&!en::draw_distance_excluded(0,1,0xc)&&!en::draw_distance_excluded(1,1,0xd),"exclusion table");
         // part: section offsets at +0 (4 sections), lists after them
         std::map<std::uint32_t,std::uint32_t> mem32;std::map<std::uint32_t,std::uint16_t> mem16;
         const std::uint32_t part=0x1000;
         const std::vector<std::vector<std::uint16_t>> lists{{1,2,0xd},{2,3,0xd,0xe},{4,0xf},{5}};
         std::uint32_t at=0x40;
         for(std::size_t k=0;k<lists.size();++k){mem32[part+std::uint32_t(k)*4]=at;for(auto n:lists[k]){mem16[part+at]=n;at+=2;}mem16[part+at]=0xffff;at+=2;}
         en::DrawDistanceReader rd{[&](std::uint32_t a){return mem32[a];},[&](std::uint32_t a){return mem16[a];}};
         auto nodes=[&](std::uint32_t stage,std::uint32_t section,std::uint32_t count){return *en::node_list_find(en::draw_distance_nodes(0,stage,1,part,section,count,rd));};
         en::set_tweak_draw_distance(2);
         check(nodes(0,0,4)==std::vector<std::uint16_t>{1,2,0xd,3,4,0xffff},"merged: own section whole, 0xD again and 0xE / 0xF excluded later");
         check(nodes(1,0,4)==std::vector<std::uint16_t>{1,2,0xd,3,0xe,4,0xf,0xffff},"no exclusions on another stage");
         check(nodes(0,1,3)==std::vector<std::uint16_t>{2,3,0xd,0xe,0xffff},"stops before the stage's last section");
         en::set_tweak_draw_distance(1024);check(nodes(1,2,4)==std::vector<std::uint16_t>{4,0xf,0xffff},"far: up to the last section only");
         en::set_tweak_draw_distance(1024);}
        // LASV's arcade node numbers differ from the PC LOD table. Keep legitimate own-section
        // geometry, filter only the extra sections, and do not reuse the other model set's cache.
        {check(en::draw_distance_excluded(18,1,31)&&!en::draw_distance_excluded(18,1,30),"LASV PC tunnel exclusion unchanged");
         check(en::draw_distance_excluded(18,1,30,true)&&!en::draw_distance_excluded(18,1,31,true),"LASV arcade tunnel counterpart");
         check(en::draw_distance_excluded(18,3,82,true)&&!en::draw_distance_excluded(18,3,78,true)&&en::draw_distance_excluded(18,3,4,true),"LASV arcade roof and facade");
         const std::uint32_t part=0x11000u;std::map<std::uint32_t,std::uint32_t> offs;std::map<std::uint32_t,std::uint16_t> words;
         const std::vector<std::vector<std::uint16_t>> lists{{7},{30,31},{4,78,80,82},{}};std::uint32_t at=32;
         for(std::size_t k=0;k<lists.size();++k){offs[part+std::uint32_t(k)*4]=at;for(auto x:lists[k]){words[part+at]=x;at+=2;}words[part+at]=0xffff;at+=2;}
         en::DrawDistanceReader rd{[&](std::uint32_t a){return offs.at(a);},[&](std::uint32_t a){return words.at(a);}};
         auto read=[&](unsigned object,unsigned section){return *en::node_list_find(en::draw_distance_nodes(0,18,object,part,section,4,rd));};
         en::set_tweak_draw_distance(1024);
         const auto pc=read(1,0);rd.arcade_models=true;const auto arc=read(1,0);
         check(std::find(pc.begin(),pc.end(),30)!=pc.end()&&std::find(pc.begin(),pc.end(),31)==pc.end(),"PC merged lists use PC numbers");
         check(std::find(arc.begin(),arc.end(),30)==arc.end()&&std::find(arc.begin(),arc.end(),31)!=arc.end(),"arcade merged lists use arcade numbers without cache leakage");
         check(read(3,0)==std::vector<std::uint16_t>{7,30,78,0xffff},"arcade MAX filters only its mapped roof/facade entries");
         check(read(3,2)==std::vector<std::uint16_t>{4,78,80,82,0xffff},"roof and facade remain available in their own section");
         rd.arcade_models=false;check(read(1,0)==pc,"switching back retains the PC cache and exclusions");}
        // options.ini lists every tweak: active lines for those on by default, commented ones for the others
        {const char* op="test_enh_options_list.ini";std::remove(op);
         auto read=[&]{std::ifstream f(op,std::ios::binary);return std::string((std::istreambuf_iterator<char>(f)),{});};
         auto count=[](const std::string& t,const std::string& w){std::size_t n=0,p=0;while((p=t.find(w,p))!=std::string::npos){++n;p+=w.size();}return n;};
         check(en::tweaks_write_missing(op),"generate options.ini");
         const auto full=read();
         check(full.find("\nskip_logos=1\n")!=std::string::npos&&full.find("\n# menu_selection_wrap=1\n")!=std::string::npos
             &&full.find("\nfireworks_fix=1\n")!=std::string::npos&&full.find("\ndraw_distance=256\n")!=std::string::npos
             &&full.find("\ntraffic_shadows=1\n")!=std::string::npos&&full.find("\ntraffic_shadow_distance=90\n")!=std::string::npos
             &&full.find("\nvibration_strength=100\n")!=std::string::npos&&full.find("\nsteering_dead_zone=0.1\n")!=std::string::npos
             &&count(full,"# ---- Port enhancements")==1,"generated: on keys active, menu_selection_wrap commented, one header");
         for(std::size_t t=0;t<std::size_t(en::Tweak::Count);++t)
             check(count(full,std::string("\n")+en::tweak_key(en::Tweak(t))+"=")+count(full,std::string("\n# ")+en::tweak_key(en::Tweak(t))+"=")==1,"every tweak key listed once");
         check(full.find("# Menus wrap from the last entry")!=std::string::npos,"a help line above each key");
         check(en::tweaks_write_missing(op)&&read()==full,"nothing appended twice");
         // the game's own writes (SETTINGS) keep the comments and the commented lines
         check(en::write_options(op,{{"resolution","1920x1080"},{"skip_logos","1"}}),"settings write");
         const auto after=read();
         check(count(after,"# menu_selection_wrap=1")==1&&count(after,"# Menus wrap")==1&&count(after,"\nskip_logos=1\n")==1
             &&after.find("resolution=1920x1080")!=std::string::npos,"round trip keeps comments, commented lines, one key each");
         // uncommenting turns it on; a file missing some keys gets only those
         {std::string t=after;t.replace(t.find("# menu_selection_wrap=1"),23,"menu_selection_wrap=1");std::ofstream f(op,std::ios::binary);f<<t;}
         en::tweaks_load(op);check(en::tweak_on(en::Tweak::MenuSelectionWrap),"uncommented line = enabled");
         check(en::tweaks_write_missing(op)&&count(read(),"menu_selection_wrap=1")==1,"an uncommented key is not added again");
         en::set_tweak(en::Tweak::MenuSelectionWrap,false);
         {std::ofstream f(op,std::ios::binary);f<<"# my notes\nwidescreen=1\r\nfireworks_fix=0\r\n";}
         check(en::tweaks_write_missing(op),"append to an older file");
         const auto old_file=read();
         check(old_file.rfind("# my notes\nwidescreen=1\r\nfireworks_fix=0\r\n",0)==0&&count(old_file,"fireworks_fix=")==1
             &&old_file.find("\r\nskip_logos=1\r\n")!=std::string::npos,"user lines kept, own value kept, missing keys appended (CRLF kept)");
         en::tweaks_load(op);check(!en::tweak_on(en::Tweak::FireworksFix),"the user's 0 wins");
         en::set_tweak(en::Tweak::FireworksFix,true);std::remove(op);}
        // fireworks_fix: on by default, object 1A000A with its FFFF-terminated node list
        check(en::tweak_on(en::Tweak::FireworksFix)&&en::is_tweak_option("fireworks_fix","0"),"fireworks_fix on by default");
        check(std::size(en::FireworksNodes)==19u&&en::FireworksNodes[18]==0xffffu&&en::FireworksObject==0x1a000au,"fireworks: object 1A000A, 18 nodes");
        // the PC bug fixes: on by default, each key 0 = the PC
        for(const auto t:{en::Tweak::FileLoadSliceFix,en::Tweak::PegasusClopFix,en::Tweak::RightBunkiAnimFix})check(en::tweak_on(t),"bug fix on by default");
        {std::ofstream f(ini,std::ios::binary);f<<"file_load_slice_fix=0\npegasus_clop_fix=0\nright_bunki_anim_fix=0\n";}
        en::tweaks_load(ini);check(!en::tweak_on(en::Tweak::FileLoadSliceFix)&&!en::tweak_on(en::Tweak::PegasusClopFix)&&!en::tweak_on(en::Tweak::RightBunkiAnimFix),"bug fixes 0: the PC");
        for(const auto t:{en::Tweak::FileLoadSliceFix,en::Tweak::PegasusClopFix,en::Tweak::RightBunkiAnimFix})en::set_tweak(t,true);
        // z_precision_fix: the race / goal camera's near plane; 0.1 (+BC) outside them or with the key at 0
        check(en::camera_znear(0.1f,0,0.f)==0.1f,"znear: no race camera, +BC");
        {en::CameraZnearScope race(false,3);
         check(en::camera_znear(0.1f,0,0.f)==1.0f&&en::camera_znear(0.1f,2,0.f)==1.0f,"znear: behind / bumper views 1.0");
         check(en::camera_znear(0.1f,0,0.5f)==0.1f&&en::camera_znear(0.1f,1,0.f)==0.25f,"znear: switching 0.1, in-car 0.25");}
        {en::CameraZnearScope race(false,7);check(en::camera_znear(0.1f,1,0.f)==0.2f,"znear: car kind 7 in-car 0.2");}
        {en::CameraZnearScope goal(true,3);check(en::camera_znear(0.1f,0,0.f)==1.0f&&en::camera_znear(0.1f,1,0.f)==0.1f,"znear: goal");}
        {std::ofstream f(ini,std::ios::binary);f<<"z_precision_fix=0\n";}
        en::tweaks_load(ini);{en::CameraZnearScope race(false,3);check(en::camera_znear(0.1f,0,0.f)==0.1f,"z_precision_fix=0: +BC");}
        en::set_tweak(en::Tweak::ZPrecisionFix,true);
        // anisotropic_filtering: 16 by default off the Switch, 0 = the PC, 1 or > 16 refused
        check(en::tweak_anisotropy()==16u,"anisotropic_filtering 16 by default");
        check(en::is_tweak_option("anisotropic_filtering","8")&&en::is_tweak_option("anisotropic_filtering","0")&&!en::is_tweak_option("anisotropic_filtering","1")&&!en::is_tweak_option("anisotropic_filtering","32"),"anisotropic_filtering values");
        {std::ofstream f(ini,std::ios::binary);f<<"anisotropic_filtering=0\n";}
        en::tweaks_load(ini);check(en::tweak_anisotropy()==0u,"anisotropic_filtering=0: the PC");
        en::set_tweak_anisotropy(16);en::set_tweak_reflection_size(1024);en::set_tweak_reflection_rate(1.f);en::set_tweak_steering_dead_zone(0.1f);
        // reflection_resolution / reflection_update_rate: 1024 and every face each frame by default
        check(en::tweak_reflection_size()==1024u&&en::tweak_reflection_faces(3)==6u&&en::tweak_reflection_faces(2)==6u,"reflections 1024, 6 faces");
        en::set_tweak_reflection_rate(0.25f);check(en::tweak_reflection_faces(3)==1u&&en::tweak_reflection_faces(3)==2u&&en::tweak_reflection_faces(3)==1u,"rate 0.25: 1.5 faces a frame");
        check(en::is_tweak_option("reflection_resolution","512")&&!en::is_tweak_option("reflection_resolution","8")&&en::is_tweak_option("reflection_update_rate","0.5")&&!en::is_tweak_option("reflection_update_rate","2"),"reflection values");
        {std::ofstream f(ini,std::ios::binary);f<<"reflection_resolution=0\nreflection_update_rate=0\n";}
        en::tweaks_load(ini);check(en::tweak_reflection_size()==128u&&en::tweak_reflection_faces(3)==3u&&en::tweak_reflection_faces(2)==2u,"reflections 0: the PC");
        en::set_tweak_reflection_size(1024);en::set_tweak_reflection_rate(1.f);en::set_tweak_steering_dead_zone(0.1f);
        check(en::tweak_on(en::Tweak::StableDrawSort)&&std::string(en::tweak_key(en::Tweak::StableDrawSort))=="stable_draw_sort","stable_draw_sort on by default");
        // steering_dead_zone / steering_curve_bypass: 0.1 and the curve bypassed by default
        check(en::tweak_steering_dead_zone(0.2f)==0.1f&&en::tweak_steering_dead_zone(0.0078125f)==0.1f&&en::tweak_on(en::Tweak::SteeringCurveBypass),"steering defaults");
        check(en::is_tweak_option("steering_dead_zone","off")&&en::is_tweak_option("steering_dead_zone","0")&&!en::is_tweak_option("steering_dead_zone","1.5"),"steering_dead_zone values");
        {std::ofstream f(ini,std::ios::binary);f<<"steering_dead_zone=off\nsteering_curve_bypass=0\n";}
        en::tweaks_load(ini);check(en::tweak_steering_dead_zone(0.2f)==0.2f&&!en::tweak_on(en::Tweak::SteeringCurveBypass),"steering off: the PC");
        en::set_tweak_steering_dead_zone(0.1f);en::set_tweak(en::Tweak::SteeringCurveBypass,true);
        // random_highway_anim_sets: one of four sets per fork, the same for the same fork
        {bool seen[4]{};for(std::uint32_t a=0;a<64;++a){const auto v=en::tweak_highway_anim_set(1,a,a*3+7);check(v<4u&&v==en::tweak_highway_anim_set(1,a,a*3+7),"set in 0..3, deterministic");seen[v]=true;}
         check(seen[0]&&seen[1]&&seen[2]&&seen[3],"every set reached");
         en::set_tweak(en::Tweak::RandomHighwayAnimSets,false);check(en::tweak_highway_anim_set(2,5,9)==2u,"random_highway_anim_sets=0: the mode");
         en::set_tweak(en::Tweak::RandomHighwayAnimSets,true);}
        check(en::tweak_on(en::Tweak::DisableStageCulling)&&en::tweak_on(en::Tweak::DisableVehicleLods),"draw distance tweaks on by default off the Switch");
        // music_wav: the .flac/.wav names, WAVE parsing and decoding to stereo 16-bit
        {const auto names=en::music_custom_names("14_Rush_a_Difficulty_1989.ogg");
         check(names.size()==2u&&names[0]=="14_Rush_a_Difficulty_1989.flac"&&names[1]=="14_Rush_a_Difficulty_1989.wav"&&en::music_custom_names("MENU.pak").empty(),"music_wav names");
         std::vector<std::uint8_t> w;auto put32=[&](std::uint32_t v){for(int k=0;k<4;++k)w.push_back(std::uint8_t(v>>(8*k)));};
         auto put16=[&](std::uint32_t v){w.push_back(std::uint8_t(v));w.push_back(std::uint8_t(v>>8));};
         w.insert(w.end(),{'R','I','F','F'});put32(36+8);w.insert(w.end(),{'W','A','V','E','f','m','t',' '});
         put32(16);put16(1);put16(2);put32(44100);put32(44100*4);put16(4);put16(16);w.insert(w.end(),{'d','a','t','a'});put32(8);
         put16(1000);put16(0xffffu&std::uint32_t(-2000));put16(3);put16(4);
         en::WavInfo info;check(en::music_wav_parse(w,info)&&info.rate==44100u&&info.channels==2u&&info.size==8u,"music_wav parse");
         std::vector<std::int16_t> pcm;const auto at=en::music_wav_decode(w,info,0,16,pcm);
         check(at==8u&&pcm.size()==4u&&pcm[0]==1000&&pcm[1]==-2000&&pcm[3]==4,"music_wav decode");
         w[20]=2;check(!en::music_wav_parse(w,info),"music_wav: ADPCM refused");
         en::set_tweak(en::Tweak::MusicWav,false);check(en::music_custom_names("x.ogg").empty(),"music_wav=0: the Ogg");en::set_tweak(en::Tweak::MusicWav,true);}
        // music_flac: STREAMINFO and one mid/side frame of 4 samples (mid FIXED order 2 + Rice, side VERBATIM)
        {std::vector<std::uint8_t> f;std::uint64_t acc=0;int n=0;
         auto put=[&](std::uint64_t v,int bits){for(int i=bits-1;i>=0;--i){acc=acc<<1|((v>>i)&1u);if(++n==8){f.push_back(std::uint8_t(acc));acc=0;n=0;}}};
         f.insert(f.end(),{'f','L','a','C'});put(0x80,8);put(34,24);put(4,16);put(4,16);put(0,24);put(0,24);
         put(44100,20);put(1,3);put(15,5);put(4,36);for(int i=0;i<16;++i)put(0,8);
         put(0x3ffe,14);put(0,2);put(6,4);put(0,4);put(10,4);put(4,3);put(0,1);put(0,8);put(3,8);put(0,8);
         put(0,1);put(10,6);put(0,1);put(95,16);put(205,16);                       // mid: warm-up 95, 205
         put(0,2);put(0,4);put(5,4);put(0b01,2);put(17,5);put(0b001,3);put(6,5);   // residuals -25 (49), 35 (70), k=5 (4 bits)
         put(0,1);put(1,6);put(0,1);for(const int v:{10,-10,20,-20})put(std::uint32_t(v)&0x1ffffu,17);   // side, 17 bits
         while(n)put(0,1);put(0,16);
         en::FlacInfo info;check(en::music_flac_parse(f,info)&&info.rate==44100u&&info.channels==2u&&info.bits==16u&&info.samples==4u,"music_flac parse");
         std::vector<std::int16_t> pcm;const auto at=en::music_flac_decode(f,info,info.first,pcm);
         const std::vector<std::int16_t> want{100,90,200,210,300,280,400,420};
         check(at==f.size()&&pcm==want,"music_flac decode (FIXED, VERBATIM, mid/side)");
         std::vector<std::uint8_t> junk(f.begin(),f.begin()+std::ptrdiff_t(info.first));junk.insert(junk.end(),{0x12,0xff,0x34});
         junk.insert(junk.end(),f.begin()+std::ptrdiff_t(info.first),f.end());en::FlacInfo j;pcm.clear();
         check(en::music_flac_parse(junk,j)&&en::music_flac_decode(junk,j,j.first,pcm)==junk.size()&&pcm==want,"music_flac: the next frame after junk");
         f[0]='x';check(!en::music_flac_parse(f,info),"music_flac: not fLaC");}
        // sky_glow helpers: exposure op, fragment, alpha reference, clear colour, quads
        {check(en::sky_glow_exposure_op(0x10101230u,0x4c00u)&&!en::sky_glow_exposure_op(0x10101230u,0xc0u)&&!en::sky_glow_exposure_op(0x1c301010u,0x4c00u),"sky_glow exposure op");
         std::vector<std::uint32_t> f11,f14;en::sky_glow_exposure_fragment(f11,false);en::sky_glow_exposure_fragment(f14,true);
         check(f11==std::vector<std::uint32_t>{5u,0x80080000u,0x80ff0000u,0xa0ff0007u}&&f14[1]==0x80080004u&&f14[2]==0x80ff0004u,"sky_glow fragment");
         check(en::sky_glow_alpha_ref(false,200)==1u&&en::sky_glow_alpha_ref(true,200)==100u&&en::sky_glow_alpha_ref(true,1)==1u,"sky_glow alpha reference");
         check(en::sky_glow_clear_colour(0xff112233u,1.f)==((63u<<24)|0x112233u)&&en::sky_glow_clear_colour(0x112233u,10.f)>>24==255u,"sky_glow clear alpha");
         std::vector<std::uint8_t> q(0x70);en::sky_glow_quad(q,0x1c,0x3c,0x54,0x58);float x;std::memcpy(&x,q.data()+0x54,4);check(x==160.f,"sky_glow quad");}
        // Retained key/index storage retains exact tie, infinity and NaN ordering.
        {
            std::vector<std::uint32_t> order,reference;
            std::vector<float> keys;std::uint32_t random=0x12345678;
            for(unsigned size=0;size<513;++size){
                order.resize(size);keys.resize(size);
                for(unsigned k=0;k<size;++k){random=random*1664525u+1013904223u;order[k]=k;
                    keys[k]=random%19==0?NAN:random%23==0?INFINITY:random%29==0?-INFINITY:float(random%31);}
                std::reverse(order.begin(),order.end());reference=order;
                std::stable_sort(reference.begin(),reference.end(),[&](unsigned a,unsigned b){return (std::isnan(keys[a])?INFINITY:keys[a])<(std::isnan(keys[b])?INFINITY:keys[b]);});
                en::stable_draw_order_reuse(order,keys);
                check(order==reference,"Reusable alpha sort preserves original stable order");
            }
            const auto capacity=order.capacity()+keys.capacity();
            en::stable_draw_order_reuse(order,keys);
            check(order.capacity()+keys.capacity()==capacity,"Repeated alpha flush reuses sort allocations");
        }
        if(std::getenv("OR2_BENCH_DRAW_SORT")){
            std::uint32_t random=16729;volatile std::uint32_t checksum=0;
            for(unsigned size:{32u,256u,2048u}){
                std::vector<float> keys(size);std::vector<unsigned> order(size);
                for(auto& k:keys){random=random*1664525u+1013904223u;k=float(random%300);}
                auto bench=[&](bool cached){const auto start=std::chrono::steady_clock::now();
                    for(unsigned run=0;run<5000;++run){for(unsigned k=0;k<size;++k)order[k]=k;
                        if(cached)en::stable_draw_order_reuse(order,keys);
                        else en::stable_draw_order(order,keys);
                        checksum=checksum+order[0];}
                    return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();};
                const auto old=bench(false),cached=bench(true);
                std::printf("Alpha sort %u entries, 5000 flushes: allocated %.3f ms, reused %.3f ms\n",size,old,cached);
            }
            std::printf("Sort benchmark checksum: %u\n",unsigned(checksum));
        }
        // stable_draw_sort: ascending, ties in queue order, NaN last
        {std::vector<std::uint32_t> o{0,1,2,3,4};en::stable_draw_order(o,{3.f,1.f,NAN,1.f,0.f});check((o==std::vector<std::uint32_t>{4,1,3,0,2}),"stable draw order");}
        check(!en::tweak_on(en::Tweak::MenuSelectionWrap)&&std::string(en::tweak_key(en::Tweak::MenuSelectionWrap))=="menu_selection_wrap","menu_selection_wrap off by default");
        // tweaks_all_off (the oracle): every key off
        en::tweaks_all_off();check(!en::g_camera_views.tv&&!en::g_camera_views.custom_on,"tweaks_all_off: no camera views (the oracle)");{bool any=false;for(unsigned k=0;k<unsigned(en::Tweak::Count);++k)any|=en::tweak_on(en::Tweak(k));check(!any,"tweaks_all_off");}
        check(en::tweak_anisotropy()==0u,"tweaks_all_off: no anisotropy");
        for(unsigned k=0;k<unsigned(en::Tweak::Count);++k)en::set_tweak(en::Tweak(k),true);
        en::set_tweak_anisotropy(16);en::set_tweak_reflection_size(1024);en::set_tweak_reflection_rate(1.f);en::set_tweak_steering_dead_zone(0.1f);
        // online_server / protect_login_data (network): on by default, off / 0 = the original
        check(en::online_server()=="clarissa.port0.org","online_server: the community server by default");
        check(en::tweak_on(en::Tweak::ProtectLoginData)&&std::string(en::tweak_key(en::Tweak::ProtectLoginData))=="protect_login_data","protect_login_data on by default");
        check(en::is_tweak_option("online_server","off")&&en::is_tweak_option("online_server","my.server-2.net")&&!en::is_tweak_option("online_server","bad host"),"online_server values");
        {std::ofstream f(ini,std::ios::binary);f<<"online_server=off\r\nprotect_login_data=0\r\n";}
        en::tweaks_load(ini);check(en::online_server().empty()&&!en::tweak_on(en::Tweak::ProtectLoginData),"off / 0: the original names and plain storage");
        en::set_online_server(en::OnlineServerDefault);en::set_tweak(en::Tweak::ProtectLoginData,true);
        {std::ofstream f(ini,std::ios::binary);f<<"transparency_supersampling=0\n";}
        en::tweaks_load(ini);check(en::transparency_aa()==en::TransparencyAa::Off&&std::string(en::transparency_aa_key(en::TransparencyAa::Off))=="0","0: one alpha test per pixel");
        // One AA selector maps both MSAA strengths to the existing saved keys.
        en::GpuVideoBackend msaa(ini,{true,{1920,1080},en::Antialiasing::Msaa4x});
        const auto rows=en::settings_options(msaa);
        check(std::count(rows.begin(),rows.end(),en::SettingsOption::Antialiasing)==1,"One AA selector for ordinary and supersampled modes");
        auto edit=msaa.current();int choice=-1;
        auto values=en::settings_choices(msaa,edit,en::SettingsOption::Antialiasing,choice);
        check(values==std::vector<std::string>{"Off","FXAA","MSAA 2x","MSAA 2x + Supersampling","MSAA 4x","MSAA 4x + Supersampling"}&&choice==4,"Both MSAA strengths expose separate supersampling choices");
        check(en::settings_change(msaa,edit,en::SettingsOption::Antialiasing,true)&&en::transparency_aa()==en::TransparencyAa::Sample&&edit.antialiasing==en::Antialiasing::Msaa4x,"MSAA 4x enables supersampling without changing sample count");
        msaa.apply(edit);
        {std::ifstream f(ini,std::ios::binary);std::stringstream text;text<<f.rdbuf();check(text.str().find("transparency_supersampling=1")!=std::string::npos&&text.str().find("antialiasing=msaa4")!=std::string::npos,"Combined choice saves the existing two keys");}
        en::tweaks_load(ini);en::VideoSettings loaded{};
        {std::ifstream f(ini);std::string line;while(std::getline(f,line)){const auto at=line.find('=');if(at!=std::string::npos)en::GpuVideoBackend::parse_option(line.substr(0,at),line.substr(at+1),loaded);}}
        en::GpuVideoBackend reloaded(ini,loaded);
        values=en::settings_choices(reloaded,reloaded.current(),en::SettingsOption::Antialiasing,choice);
        check(choice==5,"Reload restores the combined MSAA and supersampling choice");
        for(int expected=4;expected>=0;--expected){
            check(en::settings_change(msaa,edit,en::SettingsOption::Antialiasing,false),"Step left through every AA variant");
            en::settings_choices(msaa,edit,en::SettingsOption::Antialiasing,choice);
            check(choice==expected,"AA variants are adjacent in both directions");
            if(expected>=2)check((en::transparency_aa()==en::TransparencyAa::Sample)==(expected==3),"Changing MSAA variants sets supersampling explicitly");
        }
        check(!en::settings_change(msaa,edit,en::SettingsOption::Antialiasing,false),"AA selector stops at Off");
        for(int expected=1;expected<=5;++expected){
            check(en::settings_change(msaa,edit,en::SettingsOption::Antialiasing,true),"Step right through every AA variant");
            en::settings_choices(msaa,edit,en::SettingsOption::Antialiasing,choice);check(choice==expected,"AA selection advances one variant at a time");
        }
        check(!en::settings_change(msaa,edit,en::SettingsOption::Antialiasing,true),"AA selector stops at MSAA 4x plus supersampling");
        edit.antialiasing=en::Antialiasing::Fsr31;values=en::settings_choices(msaa,edit,en::SettingsOption::Antialiasing,choice);
        check(values==std::vector<std::string>{"FSR 3.1"}&&!en::settings_change(msaa,edit,en::SettingsOption::Antialiasing,true),"Upscaling still owns AA while active");
        edit.antialiasing=en::Antialiasing::Msaa2x;msaa.set_transparency_sample_available(false);
        values=en::settings_choices(msaa,edit,en::SettingsOption::Antialiasing,choice);
        check(values==std::vector<std::string>{"Off","FXAA","MSAA 2x","MSAA 4x"}&&choice==2,"Unsupported supersampling variants are omitted");
        check(en::settings_change(msaa,edit,en::SettingsOption::Antialiasing,true)&&edit.antialiasing==en::Antialiasing::Msaa4x&&en::transparency_aa()==en::TransparencyAa::Off,"Ordinary MSAA remains selectable without supersampling support");
        msaa.set_msaa_available(false,true);const auto supported_msaa=msaa.antialiasing_modes();
        check(std::find(supported_msaa.begin(),supported_msaa.end(),en::Antialiasing::Msaa2x)==supported_msaa.end()&&
              std::find(supported_msaa.begin(),supported_msaa.end(),en::Antialiasing::Msaa4x)!=supported_msaa.end(),"MSAA capability distinguishes 2X from 4X");
        FakeBackend no_msaa;values=en::settings_choices(no_msaa,no_msaa.s,en::SettingsOption::Antialiasing,choice);
        check(values==std::vector<std::string>{"Off","FXAA"},"No MSAA support: no supersampling variants");
        en::set_transparency_aa(en::TransparencyAa::Sample);
        en::set_tweak(en::Tweak::ScreenEdgeCullFix,true);pf::g_pc_view_half_width=320.0f;std::remove(ini.c_str());
    }
    {
        using R=en::EnhancementsRow;
        const bool style=en::arcade_sun_style(),models=en::tweak_on(en::Tweak::ArcadeModels);
        const char* ini="test_arcade_sun.ini";
        int resident_owner{};
        for(const bool arcade_models:{false,true})for(const bool previous_request:{false,true})
        for(const bool resident_models:{false,true})for(const bool models_first:{false,true}){
            en::set_tweak(en::Tweak::ArcadeModels,previous_request);
            en::set_arcade_models_rendering_override(&resident_owner,resident_models);
            {std::ofstream f(ini);
                if(models_first)f<<"arcade_models="<<arcade_models<<"\nsun_style=auto\n";
                else f<<"sun_style=auto\narcade_models="<<arcade_models<<'\n';}
            en::tweaks_load(ini);
            check(en::arcade_sun_style()==arcade_models,"Legacy Auto migrates using the saved Models choice");
            check(en::tweak_on(en::Tweak::ArcadeModels)==arcade_models,"Loading publishes the saved Models request to worker readers");
            check(en::rendering_arcade_models()==resident_models,"Loading preferences retains the independent resident Models profile");
            en::set_tweak(en::Tweak::ArcadeModels,!arcade_models);
            check(en::arcade_sun_style()==arcade_models,"Changing Models keeps the migrated sun profile");
            check(en::tweak_on(en::Tweak::ArcadeModels)==!arcade_models&&en::rendering_arcade_models()==resident_models,
                  "Changing requested Models preserves the resident profile until commit");
            std::ifstream f(ini,std::ios::binary);
            const std::string options((std::istreambuf_iterator<char>(f)),{});
            check(options.find(arcade_models?"sun_style=1\n":"sun_style=0\n")!=std::string::npos,
                  "The legacy sun setting is saved as an explicit toggle");
            en::set_arcade_models_rendering_override(&resident_owner,-1);
        }
        int index=-1;const auto choices=en::enhancements_choices(R::SunStyle,index);
        check(index==1&&choices==std::vector<std::string>{"PC","Arcade"},"Sun Style offers PC and Arcade profiles");
        check(en::enhancements_step(R::SunStyle,false)&&!en::arcade_sun_style()&&
              !en::enhancements_step(R::SunStyle,false),"Arcade Sun Style turns off");
        check(en::enhancements_step(R::SunStyle,true)&&en::arcade_sun_style()&&
              !en::enhancements_step(R::SunStyle,true),"Arcade Sun Style turns on");
        check(en::is_tweak_option("sun_style","0")&&en::is_tweak_option("sun_style","1")&&
              en::is_tweak_option("sun_style","auto")&&en::is_tweak_option("sun_style","pc")&&
              en::is_tweak_option("sun_style","arcade")&&!en::is_tweak_option("sun_style","3"),"Sun style validates saved options");
        std::remove(ini);en::tweaks_load("");
        en::set_arcade_sun_style(style);en::set_tweak(en::Tweak::ArcadeModels,models);
    }
    std::printf("enhancements: %u checks passed\n",checks);
    return 0;
}
