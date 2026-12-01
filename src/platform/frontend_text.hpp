#pragma once
#include "driving/pc_driving.hpp"
#include "platform/game_ui_pack.hpp"
#include <string_view>

namespace outrun::platform {
struct FrontendFont {
    std::uint32_t token{};
    std::int16_t width{},height{};
    std::uint32_t first{};
    float spacing_x{},spacing_y{};
    std::vector<std::array<std::int8_t,2>> metrics;
    std::vector<std::int8_t> kerning;
    // Authored port font: independent atlas cells and precise TTF positioning.
    // Empty layout_metrics retains every original font path and integer advance.
    std::int16_t atlas_cell_width{},atlas_cell_height{};
    std::vector<std::array<float,2>> layout_metrics; // drawing offset X, advance
    std::vector<std::array<float,2>> layout_ink;     // visible left/right inside a cell
    std::vector<float> layout_pairs;              // signed advance adjustment
};
struct FrontendFontPack {
    std::array<FrontendFont,10> fonts;
    std::array<GameUiTexture,10> textures;
};
bool parse_frontend_font_pack(const std::uint8_t*,std::size_t,FrontendFontPack&,std::string* error=nullptr);
bool load_frontend_font_pack(const char*,FrontendFontPack&,std::string* error=nullptr);

// 465DF0 compresses UTF-16 code units to their LOW byte, not UTF-8/CP1252.
// Preserve that PC behavior, without rebasing guest pointers or altering input.
class FrontendTextTable {
    std::vector<std::string> strings_;
public:
    bool parse(const std::uint8_t*,std::size_t,std::string* error=nullptr);
    bool load(const char*,std::string* error=nullptr);
    const std::string* get(std::uint32_t index) const;
    std::size_t size() const {return strings_.size();}
};
struct FrontendTextStyle {
    float scale_x{1},scale_y{1};
    std::uint32_t color{~0u},mode{4},flags{1};
    std::int32_t clip_left{},clip_right{640};
};
struct FrontendTextCursor {std::int16_t origin_x{},x{},y{};float fractional_x{};};
// Native 42CFE0 submission, before the platform-specific GPU adapter.
struct FrontendGlyph {
    std::uint32_t token{};
    std::int32_t left{},top{},right{},bottom{};
    float scale_x{1},scale_y{1},x{},y{};
    std::uint32_t color{},mode{};
};
int frontend_text_width_42c480(const FrontendFont&,const FrontendTextStyle&,
                             std::string_view,float space_fraction=0.3f);
void frontend_text_advance_42c610(const FrontendFont&,const FrontendTextStyle&,
                                FrontendTextCursor&,std::uint8_t,std::uint8_t next);
bool frontend_text_glyph_42c860(const FrontendFont&,const FrontendTextStyle&,
                              const FrontendTextCursor&,std::uint8_t,FrontendGlyph&);
// 42CCC0 (in-race text, 4B9200): 42C720 monospace glyph (characters 0..7F
// except TAB/LF/space; source cell from the index, no bearing or clipping;
// the caller checks the font texture 956BA0) then 42C5A0 monospace advance.
bool frontend_text_glyph_42c720(const FrontendFont&,const FrontendTextStyle&,
                              const FrontendTextCursor&,std::uint8_t,FrontendGlyph&);
void frontend_text_advance_42c5a0(const FrontendFont&,const FrontendTextStyle&,
                                FrontendTextCursor&,std::uint8_t);
// 42CDD0 publishes cursor advances as each glyph is processed.
bool frontend_text_draw_advance(const FrontendFont&,FrontendTextStyle,FrontendTextCursor&,
                                std::string_view,std::vector<FrontendGlyph>&);
bool frontend_text_draw(const FrontendFont&,FrontendTextStyle,FrontendTextCursor,
                        std::string_view,std::vector<FrontendGlyph>&);
// Port enhancement (Japanese, work/enhancements/lang/cjk-plan.md): a CJK character is a byte
// pair inside the one-byte strings, lead 0xF0..0xFE (no retail table uses these low bytes) and
// trail 0x01..0xFF, drawn from a separate atlas scaled to the Latin font's height. Without an
// atlas (the five retail languages) the bytes go through the PC paths unchanged.
struct FrontendCjkFont {
    std::uint32_t token{};      // the texture slot of page 0 (page n: token + n)
    std::int16_t cell{};        // square cell size in the atlas, pixels
    unsigned columns{16},rows{16};
    std::vector<std::array<std::int8_t,2>> metrics;   // per code: bearing, advance (atlas pixels)
};
constexpr bool frontend_cjk_lead(std::uint8_t c){return c>=0xf0u&&c<=0xfeu;}
constexpr unsigned frontend_cjk_code(std::uint8_t lead,std::uint8_t trail){return (lead-0xf0u)*255u+(trail-1u);}
void set_frontend_cjk_font(const FrontendCjkFont*);   // null: no CJK
const FrontendCjkFont* frontend_cjk_font();
// text[i] starts a pair the atlas can draw.
bool frontend_cjk_pair(std::string_view text,std::size_t i);
int frontend_cjk_width(const FrontendFont&,const FrontendTextStyle&,unsigned code);
bool frontend_cjk_glyph(const FrontendFont&,const FrontendTextStyle&,const FrontendTextCursor&,unsigned code,FrontendGlyph&);
void frontend_cjk_advance(const FrontendFont&,const FrontendTextStyle&,FrontendTextCursor&,unsigned code);

constexpr std::size_t PcTextWidgetBytes=0x48c;
void frontend_text_init_48e640(driving::Bytes);
// Resolved bounded text, not a guest printf format/pointer. Embedded NUL ends it.
bool frontend_text_set_48f280(driving::Bytes,std::string_view,std::uint32_t font,std::uint32_t color);
std::string frontend_text_value_48eec0(driving::Bytes);
bool frontend_text_setter(std::uint32_t pc,driving::Bytes,const std::uint32_t*,std::size_t);
struct FrontendTextLines {std::array<std::array<char,128>,16> lines{};};
bool frontend_text_split_48ea50(driving::Bytes,std::string_view,FrontendTextLines&);
bool frontend_text_wrap_48eb60(driving::Bytes,const FrontendFont&,FrontendTextLines&);
// Uses the shared PC line scratch state when the widget is not wrapped.
bool frontend_text_height_48ef90(driving::Bytes,const FrontendFontPack&,FrontendTextLines&,int&);
bool frontend_text_box_48f1b0(driving::Bytes,std::string_view,int limit,
    const std::array<int,4>& rect,std::uint8_t enabled,std::uint32_t font,
    std::uint32_t layer,std::uint32_t color,float scale_x,float scale_y);
bool frontend_text_display_48f3c0(driving::Bytes,const FrontendFontPack&,FrontendTextLines&,
                                 std::vector<FrontendGlyph>&);
}
