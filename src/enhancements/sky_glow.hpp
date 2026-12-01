#pragma once
// Port enhancement sky_glow (tweaks.hpp): the console's sky / track glow on the PC renderer. The
// hooks (sky-glow.patch) sit in 40B200 / 40AF80 / 408F56 (pc_render_flush), 40EC70
// (pc_frame_render), 414C00 / 414E50 / 415630 (pc_glare) and 95AF09 (pc_scene_renderer); these
// are the values they use. With the key at 0 nothing here is called.
#include "enhancements/config.hpp"
#include <cstdint>
#include <vector>

namespace outrun::enhancements {
bool sky_glow_on();
// The scenery writes its exposure alpha (the mask the glare's bright pass reads) whenever a glow is
// drawn: the console's (sky_glow) or the PC's own glare (BLOOM PC). The PC links an empty exposure
// fragment, so its glare alone takes the whole image as bright.
bool glow_exposure_on();
// 40B200: the HDR exposure alpha op (alpha table entry 0, key 0x10101230 / 0x4C00) whose EXE
// fragment is empty (61ED30 ps_1_1, 61F184 ps_1_4).
bool sky_glow_exposure_op(std::uint32_t op,std::uint32_t arg);
// PC/Tweaks multiplies alpha by c7.a; arcade selects c7.a only at alpha >= 0.5.
// r4 in ps_1_4; c7.a is the exposure, 40B4B0 stage 4. Both are generated
// port blobs (tools/generate_pc_shaders.py PORT_BLOBS).
void sky_glow_exposure_fragment(std::vector<std::uint32_t>& out,bool ps14,bool arcade=false);
// 40AF80 (40B023 / 40B038: 0x80): 1, or half the material exposure (410F4F, 1..255) for a
// shader that writes it, the console step's cut at half alpha.
std::uint32_t sky_glow_alpha_ref(bool writes_exposure,std::uint32_t exposure);
// 40EC70: the clear colour's alpha = the sky exposure 0.25 x glow param 0 (8A8C18), the fixed
// point of the blend D3D9 applies to alpha.
std::uint32_t sky_glow_clear_colour(std::uint32_t colour,float glow_param0);
// 414C00: common bloom quality. Low retains Lindbergh's 200 x 120 grid,
// Medium doubles Low to 400 x 240 with the same single reduction. High uses
// quarter resolution, Very High uses half resolution. The targets
// retain a 200 x 120 floor. High is the default, as current PC/Tweaks in HD.
constexpr std::uint32_t SkyGlowWidth=160,SkyGlowHeight=120;
struct SkyGlowTarget {std::uint32_t width{SkyGlowWidth},height{SkyGlowHeight};};
enum class GlowQuality : std::uint8_t;
SkyGlowTarget sky_glow_target_for_extent(std::uint32_t width,std::uint32_t height,GlowQuality);
SkyGlowTarget sky_glow_target();
// The intermediate for the two-step High / Very High reduction. Low uses
// the original single reduction. This changes sampling, not lighting rules.
SkyGlowTarget sky_glow_reduce(const SkyGlowTarget& target);
// A resolution or quality change requires fresh targets, including a quality
// change that happens to retain the same dimensions at a small output size.
bool sky_glow_target_stale();
// 6236B0 (bright pass) / 623720 (blur) quads: their far corner's x / y (byte offsets) set to
// the glow target size.
void sky_glow_quad(std::vector<std::uint8_t>& quad,std::uint32_t x1,std::uint32_t y2,std::uint32_t x3,std::uint32_t y3);
// 415630: the width the blur offsets are divided by (640: the console's proportion).
constexpr float SkyGlowBlurWidth=640.f;
#if !OR2_ENHANCEMENTS
// The original game: the PC's glare only.
inline bool sky_glow_on(){return false;}
inline bool glow_exposure_on(){return false;}
inline SkyGlowTarget sky_glow_target(){return {};}
inline SkyGlowTarget sky_glow_target_for_extent(std::uint32_t,std::uint32_t,GlowQuality){return {};}
inline SkyGlowTarget sky_glow_reduce(const SkyGlowTarget& t){return {t.width*2u,t.height*2u};}
inline bool sky_glow_target_stale(){return false;}
inline bool sky_glow_exposure_op(std::uint32_t,std::uint32_t){return false;}
inline void sky_glow_exposure_fragment(std::vector<std::uint32_t>&,bool,bool=false){}
inline std::uint32_t sky_glow_alpha_ref(bool,std::uint32_t){return 0x80u;}
inline std::uint32_t sky_glow_clear_colour(std::uint32_t colour,float){return colour;}
inline void sky_glow_quad(std::vector<std::uint8_t>&,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t){}
#endif
}
