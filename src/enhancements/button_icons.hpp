#pragma once
// Port enhancement button_icons (not in the PC game): the frontend windows' key icons (the ETC
// bank 0x2C, texture 10: scenes 0x135..0x13D, PC keys Tab, Right, Left, F2, F1, Esc, Enter, Down,
// Up) show the platform's pad buttons instead. One PNG per button in
// <launch folder>/enhancements/buttons/<family>/<button>.png (family ps, xbox, switch or vita), else
// the built-in artwork. Per button, prefer the user's PNG, then the project's custom PNG in
// assets/enhancements/buttons/custom. Missing artwork keeps the game's original image.
// Vita uses the project's PlayStation artwork for its shared face buttons.
// HD packs can provide their own complete pad artwork.
// The results (GAME 0x2B texture 1), congratulations (0x42 texture 1) and frontend Tab
// (0x44 texture 126) have separate copies, patched too, including language and HD atlas variants.
// When the bank's XST is loaded (sprite_2d_runtime.cpp ensure_bank), each icon that has a PNG is redrawn
// into that texture's crop of the icon (DXT5 blocks re-encoded), so every renderer draws it with
// the game's own 2D path, at the original place, size and timing. An icon without a PNG keeps its
// keyboard key; the PC (family None) is unchanged. A PNG of any
// size is fitted into the icon's crop (28x28, Tab 42x28) keeping its aspect.
// The key -> pad button table follows the menus' key table 61E678 and game_host's keyboard_pad:
// Enter A, Esc B, F1 / F2 the left / top face buttons (game_host gives them the help bar's F1 / F2 items), Tab ZR, the arrows the D-pad. Confirm / back keep the platform's
// convention (Cross / Circle on PlayStation, independent of race controls).
// The Vita has no R2: Tab keeps its key there. PS4 and PS5 share the ps set (their glyphs differ
// only on Options / Share / Create, which no window icon shows).
// options.ini button_icons=auto|ps|xbox|switch|vita|off (auto: the build's platform; the PC keeps
// its keys until a pad family is detected there).
#include "enhancements/config.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace outrun::enhancements {
enum class ButtonFamily : std::uint8_t { None, PlayStation, Xbox, Switch, Vita };
// The window key icons: token low 16 bits, their crop in texture 10 (left, top, right, bottom in
// upright texture pixels, from ani_SPRANI_ETC_CVT) and the PC key they picture.
struct WindowKeyIcon { std::uint16_t scene; std::array<std::uint16_t,4> crop; const char* key; };
constexpr std::size_t WindowKeyIconCount=9;
constexpr std::uint32_t ButtonIconBank=0x2c,ButtonIconTexture=10;
const std::array<WindowKeyIcon,WindowKeyIconCount>& window_key_icons();
// The PNG name (without .png) of the button that does the key's job on the family's pad; nullptr
// for an unknown scene or ButtonFamily::None.
const char* button_icon_name(ButtonFamily,std::uint16_t scene);
const char* button_family_dir(ButtonFamily);   // "ps", "xbox", "switch", "vita"; nullptr for None
// "auto", "ps", "xbox", "switch", "vita", "off" (case-insensitive); false for anything else.
bool parse_button_icons(const std::string& value,int& out);   // -1 auto, else ButtonFamily
ButtonFamily button_family_default();   // the build's platform (PS4 / PS5, Xbox, Switch, Vita), else None

// A decoded PNG (8-bit RGBA, rows top-down). Gray, gray+alpha, RGB, RGBA and palette images at 8
// bits per channel, not interlaced; false otherwise.
struct RgbaImage { std::uint32_t width{},height{}; std::vector<std::uint8_t> pixels; };
bool decode_png(const std::uint8_t* data,std::size_t size,RgbaImage& out);
// DXT5 (BC3) blocks: decode one block to 16 RGBA pixels, encode 16 RGBA pixels to a block.
void dxt5_decode_block(const std::uint8_t* block,std::uint8_t rgba[64]);
void dxt5_encode_block(const std::uint8_t rgba[64],std::uint8_t* block);
// DXT1 (BC1) blocks; alpha below 128 is cut (one-bit alpha).
void dxt1_decode_block(const std::uint8_t* block,std::uint8_t rgba[64]);
void dxt1_encode_block(const std::uint8_t rgba[64],std::uint8_t* block);
// Draws `image` into the upright crop of a bottom-up DXT5 or DXT1 image (dds = the DDS file: 'DDS ' +
// 124 bytes + level 0), fitted with its aspect kept, transparent around it. False (nothing changed)
// when the DDS is not a valid DXT5 / DXT1 mip chain holding the crop. Every mip is patched.
bool dxt5_draw_icon(std::vector<std::uint8_t>& dds,const std::array<std::uint16_t,4>& crop,const RgbaImage& image);
// A built-in PNG: family directory name ("ps" ...), button name, bytes.
struct EmbeddedButtonIcon { const char* family; const char* name; const unsigned char* data; std::size_t size; };
// Optional caller-supplied artwork and the project's embedded custom set.
struct ButtonIconSets {
    const EmbeddedButtonIcon* icons{};
    std::size_t count{};
    bool custom{};
};
ButtonIconSets button_icon_sets_built_in();
// A replaced image: sprite bank, texture, upright crop, and its button: a window key icon's scene
// (button_icon_name) or a fixed name.
// `light`: the icon sits on a light background (car select's CHANGE CLASS): a white glyph is darkened.
// `dy`: the sprite moved down that many 640x480 units, so the pad button sits vertically centred
// on its text (the PC key tile it replaces had its key drawn low, r4dius 2026-11-04).
struct ButtonImageTarget { std::uint32_t bank; std::uint32_t texture; std::array<std::uint16_t,4> crop; std::uint16_t scene; const char* name; bool light{}; float dy{}; };
const std::vector<ButtonImageTarget>& button_image_targets();
const char* button_target_name(ButtonFamily,const ButtonImageTarget&);   // the PNG name a target shows on the family's pad
// Patch one atlas (including an HD pack replacement). Crop coordinates use the original atlas
// dimensions; replacement dimensions and all mip levels are handled without changing its layout.
unsigned button_icons_patch_texture_dir(std::uint32_t bank,std::uint32_t texture,std::uint32_t language,
    std::vector<std::uint8_t>& dds,std::uint32_t original_width,std::uint32_t original_height,ButtonFamily family,
    const std::string& dir,const ButtonIconSets& sets);
// Redraws, in the inflated XST of `bank` (language 0..4: E F G I S), each target's image: the
// folder's <dir>/<button>.png (an empty dir: none), then the project's custom artwork, then the
// caller-supplied artwork. Returns the number of images replaced (0: the XST is unchanged).
unsigned button_icons_patch_bank(std::uint32_t bank,std::uint32_t language,std::vector<std::uint8_t>& xst,ButtonFamily family,
                                 const std::string& dir,const ButtonIconSets& sets);
// The ETC bank's window key targets.
unsigned button_icons_patch_xst_dir(std::vector<std::uint8_t>& xst,ButtonFamily family,const std::string& dir,const ButtonIconSets& sets);

#if OR2_ENHANCEMENTS
// The family in use: options.ini's button_icons, else button_family_default().
ButtonFamily button_family();
void set_button_icons_option(int value);   // -1 auto, else ButtonFamily (tweaks_load)
int button_icons_option();
// A changed family (the ENHANCEMENTS menu): the game host reloads the sprite banks once.
void button_icons_request_reload();
bool button_icons_take_reload();   // true once after a request
// The hook (sprite_2d_runtime.cpp ensure_bank): for bank 0x2C, the PNGs of
// <folder of options.ini>/enhancements/buttons/<family>/, read at each load of the bank (boot and
// language changes).
unsigned button_icons_patch_xst(std::uint32_t bank,std::uint32_t language,std::vector<std::uint8_t>& xst);
// Uncompressed 4x window atlas built from its patched retail DDS and the full-size PNGs.
bool button_icons_window_hd(const std::uint8_t* source,std::size_t size,std::vector<std::uint8_t>& out);
// Standalone 4x glyphs for prompts in large atlases: retain their original geometry
// without allocating a 4x copy of the entire GAME / CONGRATS atlas.
bool button_icons_prompt_hd(const ButtonImageTarget&,std::vector<std::uint8_t>& dds);
void button_icons_note_prompt(std::uint32_t source,const ButtonImageTarget&,std::uint32_t replacement);
// Match a complete authored tile, in upright or bottom-up original texels.
std::uint32_t button_icon_prompt_texture(std::uint32_t source,float u0,float v0,float u1,float v1,float height);
// Apply the platform glyphs after an HD atlas is selected, so it cannot restore PC keys.
unsigned button_icons_patch_texture(std::uint32_t bank,std::uint32_t texture,std::uint32_t language,
    std::vector<std::uint8_t>& dds,std::uint32_t original_width,std::uint32_t original_height);
// The device textures of a loaded sprite bank (sprite_2d_runtime.cpp), for button_icon_quad_dy.
void button_icons_note_bank(std::uint32_t bank,const std::vector<std::uint32_t>& textures);
// The vertical offset (640x480 units) of a sprite drawing texture `texture` over the texel
// rectangle [u0,u1] x [v0,v1] (texels of the original atlas): a target's dy while pad buttons
// are shown, else 0.
// `height`: the atlas' texel height; the sprite paths give their rows bottom-up (DDS order), the
// crops are upright, so a rectangle matches a crop either way (r4dius 2026-11-06: only Square moved).
float button_icon_quad_dy(std::uint32_t texture,float u0,float v0,float u1,float v1,float height=0.f);
#else
// The original game: the PC's keyboard icons.
inline ButtonFamily button_family(){return ButtonFamily::None;}
inline void set_button_icons_option(int){}
inline int button_icons_option(){return 0;}
inline void button_icons_request_reload(){}
inline bool button_icons_take_reload(){return false;}
inline unsigned button_icons_patch_xst(std::uint32_t,std::uint32_t,std::vector<std::uint8_t>&){return 0;}
inline bool button_icons_window_hd(const std::uint8_t*,std::size_t,std::vector<std::uint8_t>&){return false;}
inline bool button_icons_prompt_hd(const ButtonImageTarget&,std::vector<std::uint8_t>&){return false;}
inline void button_icons_note_prompt(std::uint32_t,const ButtonImageTarget&,std::uint32_t){}
inline std::uint32_t button_icon_prompt_texture(std::uint32_t,float,float,float,float,float){return 0;}
inline unsigned button_icons_patch_texture(std::uint32_t,std::uint32_t,std::uint32_t,std::vector<std::uint8_t>&,std::uint32_t,std::uint32_t){return 0;}
inline void button_icons_note_bank(std::uint32_t,const std::vector<std::uint32_t>&){}
inline float button_icon_quad_dy(std::uint32_t,float,float,float,float,float=0.f){return 0.f;}
#endif
}
