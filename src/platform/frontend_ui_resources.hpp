#pragma once
#include "platform/frontend_sprites.hpp"
#include "driving/pc_common_control.hpp"
#include "platform/frontend_text.hpp"
#include <vector>
namespace outrun::platform {
bool frontend_help_caption_hidden(std::uint32_t caption);
// Reusable native leaves for welcome/owner/license UI resources. No singleton
// handles and no synthetic ready result. Unsupported services are observable.
struct FrontendUiResources {
    FrontendSprites& sprites;
    std::uint32_t missing_pc{};
    std::uint32_t pause_domain{};
    float motion_step{}; // explicit 449E30 milliseconds * PC float 0.001
    void* effect_user{};
    bool (*effect_4249f0)(void*,std::uint32_t){};
    // 4656B0's follow pointer (+9C set, +98 = a guest address): its 3 floats into +40..+48. Unset:
    // a resource that follows something is refused (the frontend screens never set it).
    void* follow_user{};
    bool (*follow)(void*,std::uint32_t address,float out[3]){};
    // Port: hide_online_text, the embedded block of the 446CF0 call in progress (its captions) and
    // a hidden SIGN IN slot whose 465970 finalize is skipped too.
    const std::uint8_t* slots_embedded{};
    bool slot_hidden{};
    bool input_feedback(driving::Bytes root,std::uint32_t key,std::int32_t argument);
    bool call(std::uint32_t pc,driving::Bytes resource,const std::uint32_t* args,
              std::size_t count,std::uint32_t& result);
    driving::PcUiNotifyServices notify();
    driving::PcUiResourceCommitServices465970 commit();
    driving::PcUiResourceTickServices4659f0 ticks();
    driving::PcEmbeddedSlotsServices446cf0 embedded_slots();
    bool commands(std::uint32_t pc,driving::Bytes embedded,const std::uint32_t* args,
                  std::size_t count,driving::PcUiNotifyGlobals&,std::uint32_t& result);
    std::uint32_t sprite_call(std::uint32_t pc,const std::uint32_t* args,std::size_t count);
    bool finalize(driving::Bytes resource);
};
// 446A50 / 446510: the captions of the four button slots (owner +0x51C, the
// help bar labels next to the button icons: SELECT, BACK, LICENSE...), font 9,
// mode 0xE, white, left-aligned for slots 0..1 and right-aligned for 2..3 at
// the 59DC84 / 59DC88 / 59DCA4 positions. False when the font, a caption
// string or the position table is missing.
bool frontend_slot_captions_446a50(driving::Bytes embedded,const FrontendFontPack* fonts,
                                   const FrontendTextTable* table,std::vector<FrontendGlyph>& glyphs);
}
