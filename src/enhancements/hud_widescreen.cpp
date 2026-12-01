#include "enhancements/hud_widescreen.hpp"
#include "platform/pc_screen.hpp"
#include <cmath>
#include <cstring>

namespace outrun::enhancements {
namespace {
HudSides g_sides{HudSides::Off};
bool g_full_width{},g_goal_hud{},g_end_screens{};
thread_local unsigned g_layer_context{};   // one TLS lookup for both recorded/replayed flags
bool g_fade_seen{},g_fade_carry{};   // the white fade of TO MENU, which goes on into the frontend (32)
unsigned g_carry_frames{};            // frontend frames carried: the fade lasts ~20, the title's own full-height pieces never stop
constexpr unsigned FadeCarryFrames=32;
// Thirds of the 640-unit layer: a part left of the first or right of the
// second belongs to that side of the screen.
constexpr float LeftThird=213.0f,RightThird=426.0f;
}
// g_pc_view_half_width is the half width of the scene in PC units at 480
// lines: 320 at 4:3, 426.67 at 16:9 (game_host).
float hud_side(){const float s=platform::g_pc_view_half_width-320.0f;return s>0.5f?s:0.0f;}
HudSides hud_sides(){return g_sides;}
HudSidesScope::HudSidesScope(HudSides s):saved_(g_sides){g_sides=s;}
HudSidesScope::~HudSidesScope(){g_sides=saved_;}
bool hud_announcement_clip(std::uint32_t token){
    if(!hud_full_width()||(token>>16)!=0x2bu)return false;
    const auto scene=token&0xffffu;
    return (scene>=0x40u&&scene<=0x42u)||scene==0x4du||(scene>=0x4fu&&scene<=0x51u)||scene==0x5bu;
}
bool hud_clip_authored_quad(const std::array<std::uint8_t,64>& matrix,std::array<float,4>& xy,std::array<float,4>& uv){
    float m[16];std::memcpy(m,matrix.data(),64);
    const float epsilon=(std::fabs(m[0])+std::fabs(m[5]))*1.e-6f;
    if(std::fabs(m[1])>epsilon||std::fabs(m[4])>epsilon||m[3]!=0.f||m[7]!=0.f||!std::isfinite(m[0])||!std::isfinite(m[5])||!std::isfinite(m[12])||!std::isfinite(m[13]))return true;
    if(m[0]==0.f||m[5]==0.f)return false;
    const float ax=-m[12]/m[0],bx=(640.f-m[12])/m[0],ay=-m[13]/m[5],by=(480.f-m[13])/m[5];
    const std::array<float,4> clipped{std::fmax(xy[0],std::fmin(ax,bx)),std::fmax(xy[1],std::fmin(ay,by)),
        std::fmin(xy[2],std::fmax(ax,bx)),std::fmin(xy[3],std::fmax(ay,by))};
    if(clipped[0]>=clipped[2]||clipped[1]>=clipped[3])return false;
    if(clipped==xy)return true;
    const auto old=uv;
    for(unsigned k=0;k<4;++k){const unsigned axis=k&1u;const float span=xy[axis+2]-xy[axis];
        if(span!=0.f)uv[k]=old[axis]+(old[axis+2]-old[axis])*(clipped[k]-xy[axis])/span;}
    xy=clipped;return true;
}
HudSides hud_group(float x){
    if(g_sides!=HudSides::Edges)return g_sides;
    return x<LeftThird?HudSides::Left:x>=RightThird?HudSides::Right:HudSides::Off;
}
float hud_shift(HudSides mode,float x){
    const float side=hud_side();
    if(side==0.0f||mode==HudSides::Off)return 0.0f;
    if(mode==HudSides::Left||(mode==HudSides::Edges&&x<LeftThird))return -side;
    if(mode==HudSides::Right||(mode==HudSides::Edges&&x>=RightThird))return side;
    return 0.0f;
}
float hud_moved(HudSides mode,float x){const float d=hud_shift(mode,x);return d==0.0f?x:x+d;}
float hud_ui_x(float x){return g_sides==HudSides::Left||g_sides==HudSides::Right?hud_moved(g_sides,x):x;}
std::int32_t hud_shift_int(HudSides mode,std::int32_t x){return std::int32_t(std::lround(hud_shift(mode,float(x))));}
void hud_shift_matrix(HudSides mode,std::array<std::uint8_t,64>& m){
    float x;std::memcpy(&x,m.data()+48,4);
    const float d=hud_shift(mode,x);
    if(d==0.0f)return;
    x+=d;std::memcpy(m.data()+48,&x,4);
}
float hud_projected_x(float centre_x){
    if(hud_side()==0.0f)return centre_x;
    return centre_x*(platform::g_pc_view_half_width/320.0f);
}
float hud_fine(std::int32_t rounded,float exact){return hud_side()==0.0f?float(rounded):exact;}
bool hud_race_scene(){return g_full_width;}
bool hud_full_width(){return (g_full_width||g_goal_hud||g_end_screens)&&hud_side()!=0.0f;}
void set_hud_full_width(bool on){g_full_width=on;}
void set_hud_goal_mode(std::uint32_t mode){g_goal_hud=mode==19u||mode==33u;}
bool hud_end_screen_mode(std::uint32_t mode){
    if(mode==27u||mode==28u){g_carry_frames=0;return true;}
    return mode==32u&&g_fade_carry;
}
void set_hud_end_screen(bool on){
    // The previous frame's flush: a full-height quad (the fade) on an end screen carries the
    // full width into the frontend until a frame without it.
    ++g_carry_frames;
    g_fade_carry=g_end_screens&&g_fade_seen&&g_carry_frames<FadeCarryFrames;g_fade_seen=false;
    g_end_screens=on;
}
float hud_fill_scale(){
    const float side=hud_side();
    return g_end_screens&&side!=0.0f?(320.0f+side)/320.0f:1.0f;
}
bool hud_covers_layer(float left,float right,float top,float bottom){
    return left<=0.5f&&right>=639.5f&&top<=0.5f&&bottom>=479.5f;
}
float hud_fill_x(float x,float scale){return scale==1.0f?x:(x-320.0f)*scale+320.0f;}
bool hud_fill_matrix(const float (&x)[4],const float (&y)[4],float (&m)[16],float scale){
    if(scale==1.0f)return false;
    float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f;
    for(unsigned v=0;v<4;++v){
        const float sx=x[v]*m[0]+y[v]*m[4]+m[12],sy=x[v]*m[1]+y[v]*m[5]+m[13];
        x0=std::fmin(x0,sx);x1=std::fmax(x1,sx);y0=std::fmin(y0,sy);y1=std::fmax(y1,sy);
    }
    // A full-height piece inside the 640 units (the fade's 512 + 128 tiles) or over all of them
    // (mode 27's white veil: a 62-unit square scaled to -52..692).
    const bool inside=x0>=-0.5f&&x1<=640.5f,over=x0<=0.5f&&x1>=639.5f;
    if(!(y0<=0.5f&&y1>=479.5f&&(inside||over)))return false;
    g_fade_seen=true;
    m[0]*=scale;m[4]*=scale;m[8]*=scale;m[12]=m[12]*scale+320.0f*(1.0f-scale);
    return true;
}
bool hud_fill_quad(float (&x)[4],const float (&y)[4],float scale){
    if(scale==1.0f)return false;
    float x0=x[0],x1=x[0],y0=y[0],y1=y[0];
    for(unsigned v=1;v<4;++v){x0=std::fmin(x0,x[v]);x1=std::fmax(x1,x[v]);y0=std::fmin(y0,y[v]);y1=std::fmax(y1,y[v]);}
    if(!hud_covers_layer(x0,x1,y0,y1))return false;
    for(auto& v:x)v=hud_fill_x(v,scale);
    return true;
}
bool hud_fill_image(float& x,float& scale_x,float width,float y,float scale_y,float height,float scale){
    if(scale==1.0f||!hud_covers_layer(x,x+width*std::fabs(scale_x),y,y+height*std::fabs(scale_y)))return false;
    x=hud_fill_x(x,scale);scale_x*=scale;
    return true;
}
bool ui_layer_flush(){return (g_layer_context&1u)!=0;}
bool ui_layer_full_frame(){return (g_layer_context&2u)!=0;}
unsigned ui_layer_context(){return g_layer_context;}
UiLayerFlushScope::UiLayerFlushScope(bool active,bool full_frame):saved_(g_layer_context){g_layer_context=unsigned(active)|(unsigned(full_frame)<<1);}
UiLayerFlushScope::~UiLayerFlushScope(){g_layer_context=saved_;}
}
