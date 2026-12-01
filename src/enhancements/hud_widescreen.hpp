#pragma once
// Port enhancement (not in the PC game): the race HUD in 16:9, in the manner of
// OutRun Online Arcade (OutRun2006Tweaks UIScalingMode=1). The 3D scene is Hor+
// (its 640 PC units span the whole width) while the 2D layer keeps the PC's
// 4:3 placement, centred. In a race the platform devices then extend the 2D
// layer to the full width, the PC units [-side, 640 + side], and the HUD parts
// near the screen sides move out by `side`; 2D marks placed over 3D points
// (rank markers, hearts) follow the Hor+ projection. At 4:3 `side` is 0 and
// nothing here changes a value.
#include "enhancements/config.hpp"
#include <array>
#include <cstdint>

namespace outrun::enhancements {
enum class HudSides : std::uint8_t {
    Off,      // as on the PC (menus, marks over 3D points)
    Edges,    // a part left of x 213 moves left by side(), right of 426 moves right
    Left,     // always left
    Right,    // always right
};
#if OR2_ENHANCEMENTS
// PC units added on each side of the 640-unit 2D layer: 0 at 4:3, 106.67 at 16:9.
float hud_side();

// How the HUD draws made now are placed (NaviPub_Disp and its parts).
HudSides hud_sides();
// Sets the placement for its lifetime (nested scopes restore the outer one).
class HudSidesScope {
public:
    explicit HudSidesScope(HudSides);
    ~HudSidesScope();
    HudSidesScope(const HudSidesScope&)=delete;
    HudSidesScope& operator=(const HudSidesScope&)=delete;
private:
    HudSides saved_;
};
// Full-screen transient GAME banners contain animation pieces outside their authored viewport.
// Those pieces must stay clipped when the rest of the gameplay HUD expands to widescreen.
bool hud_announcement_clip(std::uint32_t token);
// Clip an axis-aligned footage quad (local xy rect, UV rect) through its final PC-space matrix.
// False: fully outside. Rotated/perspective quads keep their original geometry.
bool hud_clip_authored_quad(const std::array<std::uint8_t,64>& matrix,std::array<float,4>& xy,std::array<float,4>& uv);
// The placement of a group (a number, a text) starting at PC x `x`: under
// Edges, the side of that x for all its parts; other placements unchanged.
HudSides hud_group(float x);
// The x shift of a HUD part at PC x `x` under `mode` (0 at 4:3 or Off).
float hud_shift(HudSides mode,float x);
std::int32_t hud_shift_int(HudSides mode,std::int32_t x);   // rounded to whole PC units
// `x` moved by hud_shift (the same value, bits included, when nothing moves).
float hud_moved(HudSides mode,float x);
// A UI resource x (465860 / 4653C0, from the screen centre) moved under a
// forced Left / Right placement only (Edges thirds do not apply to it).
float hud_ui_x(float x);
// A sprite part's matrix (D3D row-major, x translation at [12]) moved by hud_shift.
void hud_shift_matrix(HudSides mode,std::array<std::uint8_t,64>& matrix);

// A 3D point projected by the camera (449940, x from the screen centre, PC
// units of the Hor+ scene) as an x of the 2D layer: scaled by the width ratio.
float hud_projected_x(float centre_x);

// A position the PC rounds to whole 640x480 units (4BAD20 rank markers): the
// exact one in 16:9, where a unit spans several pixels; the rounded one at 4:3.
float hud_fine(std::int32_t rounded,float exact);

// The devices extend the 2D layer to the full width only during a race (menus
// keep the 4:3 clipping: their slide-ins start outside the 640 units).
bool hud_full_width();
// Race scene marker, independent of whether the selected aspect is wide.
bool hud_race_scene();
void set_hud_full_width(bool);
// Goal presentation and results retain the race score at the wide screen edge,
// without marking the results as an active race or stretching their central panels.
void set_hud_goal_mode(std::uint32_t mode);
// GAME OVER (mode 27) and TO MENU (mode 28, its spin and white fade) after a race: the 2D layer
// keeps the full width there too, so the zooming GAME OVER banner is not cut at the 4:3 edges.
// The game host sets it from the mode (hud_end_screen_mode); hud_race_scene() is unchanged.
bool hud_end_screen_mode(std::uint32_t mode);
void set_hud_end_screen(bool);
// On those screens in a wide aspect: the scale that stretches a 2D record covering the whole
// 640x480 layer (the white fade) to the full width, around the screen centre; 1 elsewhere and
// at 4:3.
float hud_fill_scale();
bool hud_covers_layer(float left,float right,float top,float bottom);   // in PC units
float hud_fill_x(float x,float scale);
// A 2D quad drawn through a matrix (local vertices, D3D row-major matrix): a full-height piece
// inside the 640 units (the fade's 512 + 128 tiles) or over all of them (mode 27's white veil,
// QUIT and GAME OVER) has its matrix stretched around the centre,
// so the pieces stay joined and fill the width. Seeing one keeps the full width going into the
// frontend (mode 32) while the TO MENU fade lasts.
bool hud_fill_matrix(const float (&x)[4],const float (&y)[4],float (&m)[16],float scale);
// A pretransformed quad (4 vertex x / y): stretched in place when it covers the layer.
bool hud_fill_quad(float (&x)[4],const float (&y)[4],float scale);
// An image record: its x, x scale, source width, y, y scale and source height; x and the x
// scale stretched when it covers the layer.
bool hud_fill_image(float& x,float& scale_x,float width,float y,float scale_y,float height,float scale);
// A 2D layer the game flushes before its scene ends (4C50A0: during the
// frontend transition the 2D layers under the 3D car preview are drawn first).
// Inside the scope the devices give pretransformed draws the 2D layer's 4:3 /
// full-width placement without ending the scene (no early MSAA / FSR resolve);
// pretransformed draws of the 3D scene outside it (fades, glare) keep the
// scene's full width.
bool ui_layer_flush();
bool ui_layer_full_frame();
unsigned ui_layer_context();
class UiLayerFlushScope {
public:
    explicit UiLayerFlushScope(bool active=true,bool full_frame=false);
    ~UiLayerFlushScope();
    UiLayerFlushScope(const UiLayerFlushScope&)=delete;
    UiLayerFlushScope& operator=(const UiLayerFlushScope&)=delete;
private:
    unsigned saved_;
};
#else
// The original game: the PC's 4:3 HUD, nothing moves.
inline float hud_side(){return 0.0f;}
inline HudSides hud_sides(){return HudSides::Off;}
class HudSidesScope {
public:
    explicit HudSidesScope(HudSides){}
    HudSidesScope(const HudSidesScope&)=delete;
    HudSidesScope& operator=(const HudSidesScope&)=delete;
};
inline bool hud_announcement_clip(std::uint32_t){return false;}
inline bool hud_clip_authored_quad(const std::array<std::uint8_t,64>&,std::array<float,4>&,std::array<float,4>&){return true;}
inline HudSides hud_group(float){return HudSides::Off;}
inline float hud_shift(HudSides,float){return 0.0f;}
inline std::int32_t hud_shift_int(HudSides,std::int32_t){return 0;}
inline float hud_moved(HudSides,float x){return x;}
inline float hud_ui_x(float x){return x;}
inline void hud_shift_matrix(HudSides,std::array<std::uint8_t,64>&){}
inline float hud_projected_x(float centre_x){return centre_x;}
inline float hud_fine(std::int32_t rounded,float){return float(rounded);}
inline bool hud_full_width(){return false;}
inline bool hud_race_scene(){return false;}
inline void set_hud_full_width(bool){}
inline void set_hud_goal_mode(std::uint32_t){}
inline bool hud_end_screen_mode(std::uint32_t){return false;}
inline void set_hud_end_screen(bool){}
inline float hud_fill_scale(){return 1.0f;}
inline bool hud_covers_layer(float,float,float,float){return false;}
inline float hud_fill_x(float x,float){return x;}
inline bool hud_fill_matrix(const float (&)[4],const float (&)[4],float (&)[16],float){return false;}
inline bool hud_fill_quad(float (&)[4],const float (&)[4],float){return false;}
inline bool hud_fill_image(float&,float&,float,float,float,float,float){return false;}
// The car-select early 2D flush (4C50A0) still tells the renderer it runs.
inline thread_local unsigned g_ui_layer_context{};
inline bool ui_layer_flush(){return (g_ui_layer_context&1u)!=0;}
inline bool ui_layer_full_frame(){return (g_ui_layer_context&2u)!=0;}
inline unsigned ui_layer_context(){return g_ui_layer_context;}
class UiLayerFlushScope {
public:
    explicit UiLayerFlushScope(bool active=true,bool full_frame=false):saved_(g_ui_layer_context){g_ui_layer_context=unsigned(active)|(unsigned(full_frame)<<1);}
    ~UiLayerFlushScope(){g_ui_layer_context=saved_;}
    UiLayerFlushScope(const UiLayerFlushScope&)=delete;
    UiLayerFlushScope& operator=(const UiLayerFlushScope&)=delete;
private:
    unsigned saved_;
};
#endif
}
