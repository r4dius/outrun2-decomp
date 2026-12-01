#include "enhancements/boot_logos.hpp"
#include "enhancements/texture_packs.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/settings_rows.hpp"
#include "platform/native_runtime.hpp"
#include "platform/pc_sprite_2d.hpp"
#include "platform/sprite_2d_runtime.hpp"
#include <algorithm>
#include <cstring>

namespace outrun::enhancements {
namespace {
constexpr std::uint32_t SplashToken=0x470000u;   // 445555's sprite of bank 0x47
}
void boot_logos_boot(platform::NativeRuntimeContext&,const std::string& options_path){
    (void)tweaks_write_missing(options_path);   // every tweak key listed (off ones commented); a read-only folder only loses the list
    tweaks_load(options_path);   // the options.ini enhancements read at boot (tweaks.hpp), skip_logos with them
    texture_packs_use_launch_folder();
    // Keep saved choices for the next launch. The active choices require their data.
    tweaks_disable_unavailable_arcade();
    (void)engine_volume();       // Options > Audio > VEHICLE VOLUME (settings_rows.hpp)
}
std::vector<float> splash_logo_ends(const std::vector<std::uint8_t>& a,std::uint32_t token){
    const std::uint32_t bank=token>>16,index=token&0xffffu,base=platform::PcSpraniAnimationBase(bank);
    auto u32=[&](std::uint32_t addr,std::uint32_t& v){if(addr<base||addr-base+4>a.size())return false;std::memcpy(&v,a.data()+(addr-base),4);return true;};
    auto i16=[&](std::uint32_t addr,std::int16_t& v){if(addr<base||addr-base+2>a.size())return false;std::memcpy(&v,a.data()+(addr-base),2);return true;};
    std::uint32_t scene{},count{},comps{};
    if(!u32(base+index*4u,scene)||!u32(scene,count)||!u32(scene+4u,comps)||!count)return {};
    const std::uint32_t root=comps+(count-1u)*0x24u;   // pc_sprani_scene_root (48BD20)
    std::uint32_t layers{},n{};
    if(!u32(root+0x1cu,n)||!u32(root+0x20u,layers)||n>256u)return {};
    std::vector<float> ends;float hi=0.0f;
    for(std::uint32_t k=0;k<n;++k){
        const std::uint32_t l=layers+k*0x4cu;std::int16_t first{},last{};
        if(!i16(l,first)||!i16(l+2u,last)||l+0x48u<base||l+0x48u-base>=a.size())return {};
        if(!(a[l+0x48u-base]&2u))continue;   // 48BCB0: drawn only with flag 2
        ends.push_back(float(last));hi=std::max(hi,float(last));
    }
    std::sort(ends.begin(),ends.end());
    std::vector<float> out;
    for(const float e:ends)if(e<hi&&(out.empty()||e-out.back()>=30.0f))out.push_back(e);
    return out;
}
namespace {
// The splash sprite while it plays (status 1), else nullptr.
platform::FrontendSprite* running_splash(platform::NativeRuntimeContext& c){
    auto& f=c.event_function36;
    if(!f.global_mode_6319a1)return nullptr;   // no splash (skipped, or the first entry is over)
    auto* sprite=f.frontend_sprites.get_mutable(f.loader_stage12_state.optional_resource_631b38);
    return sprite&&sprite->allocated&&sprite->token==SplashToken&&sprite->status==1u?sprite:nullptr;
}
}
namespace {
// The press that skipped a logo this frame: the splash counts as on screen for it, so the
// frontend does not queue it as well (it would skip the intro movie that follows the last logo).
bool g_press_taken{};
}
bool boot_splash_on_screen(platform::NativeRuntimeContext& c){return g_press_taken||running_splash(c)!=nullptr;}
void boot_logos_frame(platform::NativeRuntimeContext& c,std::uint64_t pressed){
    g_press_taken=false;
    if(!pressed||!tweak_on(Tweak::SkipLogos))return;
    auto* sprite=running_splash(c);
    if(!sprite)return;
    g_press_taken=true;
    // The next logo's first frame; past the last logo, its natural end (427F70, mode 1: the
    // last frame, status 3), which stage 12 (4456EA) releases.
    const auto& bank=platform::native_sprite2d(c).state.banks[SplashToken>>16];
    for(const float end:splash_logo_ends(bank.animation,SplashToken))
        if(end>sprite->frame+0.5f){sprite->frame=end;return;}
    sprite->frame=std::max(sprite->first,sprite->last);sprite->status=3u;
}
}
