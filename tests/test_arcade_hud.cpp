// Compatible arcade HUD atlases, live switching, immutable workers, HD-pack priority.
#include "enhancements/texture_packs.hpp"
#include "enhancements/enhancements_menu.hpp"
#include "enhancements/boot_logos.hpp"
#include "enhancements/arcade_models.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/pc_sprite_2d.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/native_runtime.hpp"
#include "platform/sprite_2d_runtime.hpp"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <cstdio>
#include <chrono>
#include <cstring>
#include <stdexcept>
using namespace outrun;
static unsigned checks;
static void check(bool ok,const char* text){++checks;if(!ok)throw std::runtime_error(text);}
int main(int argc,char** argv){try{
    check(argc==4,"Provide PC root, arcade root, and isolated test folder");
    namespace fs=std::filesystem;namespace en=enhancements;
    const fs::path root=fs::absolute(argv[3])/std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());check(!fs::exists(root),"Fixture folder must not already exist");fs::create_directories(root/"textures/load");
    std::ifstream file(std::string(argv[1])+"/Sprite/spr_font_xst.sz",std::ios::binary);
    std::vector<std::uint8_t> compressed{std::istreambuf_iterator<char>(file),{}},raw,dds;
    check(platform::retail_asset_inflate_sz(compressed,raw),"Read genuine PC font atlas");
    platform::pc_xst_textures(raw,[&](unsigned index,std::size_t at,std::size_t size){if(index==4u)dds.assign(raw.begin()+at,raw.begin()+at+size);});
    check(!dds.empty(),"The tested original atlas exists");
    en::tweaks_load((root/"options.ini").string());
    en::arcade_set_first_folder(argv[2]);en::set_tweak(en::Tweak::ArcadeHud,false);en::texture_packs_select("load");en::texture_packs_set_root(root.string());
    const auto hud=en::EnhancementsRow::ArcadeHud;
    int index=-1;
    check(en::arcade_hud_available()&&!en::enhancements_row_unavailable(hud)&&
          en::enhancements_choices(hud,index)==std::vector<std::string>{"Off","On"}&&index==0,
          "Arcade HUD offers On/Off when compatible assets are present");
    const auto off=en::texture_pack_snapshot();check(!en::texture_pack_find(off,"spr_font_xst",4,dds.data(),dds.size(),nullptr),"Off keeps PC when no HD pack exists");
    platform::RetailAssetStore store;store.root=argv[1];
    auto runtime=std::make_unique<platform::NativeRuntimeContext>();
    runtime->event_function36.retail_assets=&store;
    struct Device:platform::PcSoftD3D9Device{
        Device():PcSoftD3D9Device(64,48){}
        using PcSoftD3D9Device::object;
    } device;
    const auto bank_pixels=[&](unsigned bank,unsigned index,unsigned width,unsigned height){
        platform::native_sprite2d_ensure_bank(*runtime,device,bank);
        const auto& textures=platform::native_sprite2d(*runtime).state.banks[bank].textures;
        const auto* object=textures.size()>index?device.object(textures[index]):nullptr;
        check(object&&object->texture.width==width&&object->texture.height==height,"Runtime loaded the expected atlas");
        return platform::pc_dds_rgba(object->texture,0,0);
    };
    const auto font_pixels=[&]{return bank_pixels(0,4,512,256);};
    const auto timer_pixels=[&]{return bank_pixels(0x2c,3,512,512);};
    const auto pc_pixels=font_pixels(),pc_timer=timer_pixels();
    check(!pc_pixels.empty(),"PC font has decoded pixels");
    check(en::enhancements_step(hud,true)&&en::texture_packs_poll(),"Live HUD switch requests 2D reload");
    platform::native_sprite2d_reload_language(*runtime,device);
    auto hit=en::texture_pack_find("spr_font_xst",4,dds.data(),dds.size(),nullptr);
    check(hit&&hit->path.find("spr_font_xst.gz")!=std::string::npos,"On reads the verified arcade atlas");
    check(hit->dds.size()==128u+512u*256u*4u,"The arcade font is uncompressed at the original UV dimensions");
    const auto arcade_pixels=font_pixels();
    check(!arcade_pixels.empty()&&arcade_pixels!=pc_pixels,"Runtime bank uses different pixels with Arcade HUD on");
    const auto arcade_timer=timer_pixels();
    check(arcade_timer!=pc_timer,"The timer DDS in the live ETC bank is replaced");
    // The cabinet timer scene C0 splits the ten digits across two atlas pages.
    std::ifstream etc(std::string(argv[2])+"/spr_sprani_etc_cvt_xst.gz",std::ios::binary);
    const std::vector<std::uint8_t> gzip{std::istreambuf_iterator<char>(etc),{}};
    const auto cabinet=en::arcade_xmt_member(gzip,nullptr);
    std::uint32_t xpr_at{};
    check(cabinet.size()>=12,"Read the genuine cabinet ETC bank");
    std::memcpy(&xpr_at,cabinet.data()+4,4);
    check(xpr_at<cabinet.size(),"Cabinet ETC bank contains a texture bundle");
    std::vector<std::uint8_t> wrapped(32,0);
    std::memcpy(wrapped.data()+4,cabinet.data()+8,4);
    wrapped.insert(wrapped.end(),cabinet.begin()+xpr_at,cabinet.end());
    const auto first=en::arcade_xpr_dds(wrapped,7),second_digits=en::arcade_xpr_dds(wrapped,8);
    check(first.size()>=128+512*512*4&&second_digits.size()>=128+512*128*4,"Both source pages are uncompressed BGRA");
    constexpr unsigned dst_x[]{174,116,58,470,412,354,296,238,180,122};
    constexpr unsigned src_x[]{239,179,119,59,499,439,379,179,119,59};
    constexpr unsigned src_y[]{1,1,1,1,431,431,435,451,451,451};
    for(unsigned digit=0;digit<10;++digit){
        const auto& page=digit<4?second_digits:first;
        const unsigned page_h=digit<4?128:512,dx=dst_x[digit]-58,dy=digit<3?388:452;
        bool exact=true;
        for(unsigned y=0;y<60;++y)for(unsigned x=0;x<58;++x){
            const auto* s=page.data()+128+((page_h-src_y[digit]-60+y)*512+src_x[digit]-58+x)*4;
            const auto* d=arcade_timer.data()+((512-dy-60+y)*512+dx+x)*4;
            exact&=s[0]==d[2]&&s[1]==d[1]&&s[2]==d[0]&&s[3]==d[3];
        }
        check(exact,"Runtime timer rectangle matches the exact Lindbergh texels");
    }
    for(const auto bank:std::vector<std::pair<std::string,unsigned>>{{"ETC",6},{"GAME",5}}){
        std::ifstream xst(std::string(argv[1])+"/Sprite/spr_SPRANI_"+bank.first+"_CVT_Exst.sz",std::ios::binary);
        const std::vector<std::uint8_t> packed{std::istreambuf_iterator<char>(xst),{}};
        std::vector<std::uint8_t> original;
        check(platform::retail_asset_inflate_sz(packed,original),"Read the original HUD bank");
        unsigned changed=0;
        platform::pc_xst_textures(original,[&](unsigned i,std::size_t at,std::size_t n){
            if(en::texture_pack_find("spr_sprani_"+bank.first+"_cvt_exst",i,original.data()+at,n,nullptr))++changed;
        });
        check(changed==bank.second,"Every reviewed remapped atlas loads and unmatched atlases stay PC");
    }
    check(!en::texture_pack_find(off,"spr_font_xst",4,dds.data(),dds.size(),nullptr),"An in-flight worker retains its captured Off choice");
    const auto old=en::texture_pack_snapshot();
    check(en::enhancements_step(hud,false)&&en::texture_packs_poll(),"Off reloads live banks too");
    platform::native_sprite2d_reload_language(*runtime,device);
    check(font_pixels()==pc_pixels&&timer_pixels()==pc_timer,"Runtime restores PC font and timer pixels with Arcade HUD off");
    check(en::texture_pack_find(old,"spr_font_xst",4,dds.data(),dds.size(),nullptr).has_value(),"An in-flight worker retains its captured On choice");
    check(!en::texture_pack_find("spr_font_xst",4,dds.data(),dds.size(),nullptr),"The new snapshot keeps PC");
    const auto name=en::texture_pack_name(en::xxh32(dds.data(),dds.size()),512,256);
    {std::ofstream hd(root/"textures/load"/name,std::ios::binary);hd.write(reinterpret_cast<const char*>(dds.data()),dds.size());}
    en::set_tweak(en::Tweak::ArcadeHud,true);
    const auto second=root/"second";fs::create_directories(second/"textures/load");fs::copy_file(root/"textures/load"/name,second/"textures/load"/name);
    en::texture_packs_set_root(second.string());hit=en::texture_pack_find("spr_font_xst",4,dds.data(),dds.size(),nullptr);
    check(hit&&hit->dds==dds&&hit->path.find("textures/load")!=std::string::npos,"A real HD-pack hit has priority over the arcade HUD");
    auto unknown=dds;unknown[128]^=1;check(!en::texture_pack_find("spr_font_xst",4,unknown.data(),unknown.size(),nullptr),"Unverified layouts/hashes are kept PC");
    en::arcade_set_first_folder("");en::texture_packs_set_root((root/"empty").string());
    check(!en::arcade_hud_available()&&en::enhancements_row_unavailable(hud)&&
          en::enhancements_choices(hud,index)==std::vector<std::string>{"Not Available"}&&index==0&&
          !en::enhancements_step(hud,false),"Arcade HUD is disabled without files even with a saved On choice");
    check(!en::texture_pack_find("spr_font_xst",4,dds.data(),dds.size(),nullptr),"Without arcade files HUD uses PC");
    const auto empty=root/"empty";
    fs::create_directory(empty);
    const auto options=empty/"options.ini";
    {std::ofstream f(options);f<<"arcade_textures=1\narcade_models=1\narcade_hud=1\n";}
    en::boot_logos_boot(*runtime,options.string());
    using T=en::Tweak;using R=en::EnhancementsRow;
    check(!en::tweak_on(T::ArcadeTextures)&&!en::tweak_on(T::ArcadeModels)&&!en::tweak_on(T::ArcadeHud),
          "A normal boot disables all three file-backed Arcade choices when their files are missing");
    check(en::enhancements_row_unavailable(R::Textures)&&en::enhancements_row_unavailable(R::Models)&&
          en::enhancements_row_unavailable(hud),"File-backed Arcade rows are all greyed out");
    check(!en::enhancements_row_unavailable(R::CarLighting)&&!en::enhancements_row_unavailable(R::SkyGlow)&&
          !en::enhancements_row_unavailable(R::SunStyle),"Built-in lighting, glow and sun remain available");
    std::ifstream settings(options);
    const std::string saved((std::istreambuf_iterator<char>(settings)),{});
    check(saved.find("arcade_textures=1\narcade_models=1\narcade_hud=1\n")!=std::string::npos,
          "Unavailable Arcade options preserve the saved preference for a later launch");
    en::tweaks_reset({"arcade_textures","arcade_models","arcade_hud"});
    check(!en::tweak_on(T::ArcadeTextures)&&!en::tweak_on(T::ArcadeModels)&&!en::tweak_on(T::ArcadeHud),
          "Graphics Reset does not activate unavailable Arcade choices");
    // Retain the small isolated fixture, including read-ahead order metadata.
    std::printf("arcade_hud: %u checks; genuine atlas, live immutable choices and HD priority\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
