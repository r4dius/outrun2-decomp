#pragma once
// The PC glare (bloom) of the 6th frame layer: 414C00..416060.
//   414CE0 (device init 417855): the four 640x480 A8R8G8B8 render targets
//     8A8C14 / 8A8C10 / 8A8C68 / 8A8C6C (414C00), the pixel shaders 8A8C70
//     (bright pass, 622348), 8A8C64 (blur, 622428), 8A8C0C (composite, 6224B4)
//     and 8A8C60 (6224D0, created but not drawn), the composite quad 744990
//     scaled by the screen 740C94 / 740C98; 8A8C5C = 1.
//   414DF0 (device release 417ECA): 414C80 (the targets) and the shaders.
//   414E50 (layer 6): the back buffer copied into 8A8C14 when the glare event
//     (397) runs and the record has passes (8A8C40).
//   414F00 (layer 6, same gate): the bright pass 4152E0 into 8A8C10 (copied to
//     8A8C68), the [8A8C40] - 1 blur passes 415630 between 8A8C68 / 8A8C6C, the
//     additive composite 415ED0 of the last target over the frame.
// Everything runs only with [95AF09] set: the byte 1 of the DX/WINDOWED value
// of outrun2006.ini (40E4D0 stores it as the dword 95AF08); nothing else in
// the EXE writes it. The record 8A8C18..8A8C5B is the 4160F0 glow record.
#include "platform/pc_render_flush.hpp"
#include <array>
#include <cstdint>
#include <string>
namespace outrun::platform {
// outrun2006.ini as 40E4D0 reads it (".\outrun2006.ini"): "KEY = value" tokens
// separated by spaces, tabs and line ends; parsing stops at the first key
// without "=" and a value. Unset keys keep the EXE defaults.
struct PcConfigIni {
    bool read{};                            // the file opened (40E4D0 returned 1 when complete)
    bool complete{};
    std::int32_t adapter_95af00{};          // DX/ADAPTER
    float width_740c8c{},height_740c90{};   // DX/RES/WIDTH / HEIGHT (atof)
    bool width_set{},height_set{};
    std::int32_t fog_740c88{};bool fog_set{};// DX/FOG
    std::int32_t antialiasing_95af04{};     // DX/ANTIALIASING
    std::int32_t language_740ca0{1};        // LANGUAGE (0..5, else 0); .data 1 when the ini has none
    bool language_set{};                    // the ini has a LANGUAGE
    std::uint32_t windowed_95af08{};        // DX/WINDOWED (atoi, dword)
    std::uint8_t glare_95af09()const{return std::uint8_t(windowed_95af08>>8);}
};
// 40E4D0 on a file's text (the tokens of 4303F0 / 4304B0, atoi 5813B6, atof 5813BB).
PcConfigIni pc_config_parse_40e4d0(const std::string& text);
// The process-wide copy: 418080 reads ".\outrun2006.ini", the installation folder (the
// retail data root here); pc_config_ini() is empty until pc_config_ini_load.
const PcConfigIni& pc_config_ini();
const PcConfigIni& pc_config_ini_load(const std::string& folder);
// Port setting: the language [740CA0] chosen in the platform's settings (0..5).
void pc_config_set_language(std::int32_t language);
// [740C88] (.data 1: table fog, the D3D pixel fog of 40D870's density modes) or DX/FOG.
inline std::uint8_t pc_pixel_fog_740c88(){const auto& c=pc_config_ini();return c.fog_set?std::uint8_t(c.fog_740c88):std::uint8_t(1);}
struct PcGlareInputs {
    float screen_740c94{1.f},screen_740c98{1.f};
    float width_740c8c{640.f};              // DX/RES/WIDTH (the blur offsets are texels of it)
    std::uint8_t glare_95af09{};
    std::uint8_t event_flags_79fcd5{};      // event 397 flags
};
// The quad 744990 (4 FVF 0x444 vertices of 0x34 bytes, EXE .data) and the
// 8606F0 render-state shadow live in the renderer globals.
void glare_create_targets_414c00(PcFlushContext&,const PcGlareInputs&);
void glare_release_targets_414c80(PcFlushContext&,const PcGlareInputs&);
void glare_init_414ce0(PcFlushContext&,const PcGlareInputs&);
void glare_release_414df0(PcFlushContext&,const PcGlareInputs&);
void glare_capture_414e50(PcFlushContext&,const PcGlareInputs&);
void glare_render_414f00(PcFlushContext&,const PcGlareInputs&,std::uint32_t layer_7d25f0);
}
