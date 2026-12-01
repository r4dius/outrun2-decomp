#pragma once
// Port enhancement camera views (tweaks.hpp, not in the PC game). The race camera (4858D0) gets
// more views after the game's three and a view of the player's own:
//   extra_views=1   view 4 (a farther, lower chase: eye 1.75 up and 6.4 behind, FOV 70) and
//                   view 3 (a high chase: eye 21.75 up, FOV 90) of the game's own tables
//                   (818FE8 / 813750 per car model). Views 5..21 repeat view 4 with other FOVs
//                   and are left out.
//   tv_camera=1     the TV view: the attract demo's fixed-point camera (485B40 record kind 0:
//                   an eye fixed on the course looking at the car, the FOV narrowing with the
//                   distance). The attract reads its points from demo records a race does not
//                   have, so the eye is put on the ground ahead of the car, alternately left and
//                   right, and moved ahead once the car has passed it.
//   custom_view=1   CUSTOM VIEW: view 4's follow, steering swing (483CE0) and 30-frame blend
//                   (483600) with the eye, target and FOV of custom_view_height / _distance /
//                   _pitch / _fov, set in the race pause (view_editor.hpp).
// The view button (484A40, input 0x40000) steps 2 -> 1 -> 0 -> 4 -> 3 -> TV -> CUSTOM -> 2,
// keeping only the enabled ones. The game's crash views (4832F0: +340 / +344 running), its
// scripted views and its view blend keep priority. A new race starts on the game's view.
// Header only: the driving library calls it without linking the tweaks (tweaks.cpp keeps the
// keys in step).
#include "enhancements/config.hpp"
#include "enhancements/camera_znear.hpp"
#include "system/dev_hooks.hpp"
#include "driving/pc_camera.hpp"
#include "driving/pc_collision.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

namespace outrun::enhancements {
enum class ExtraView : std::uint8_t { None, Far, High, Tv, Custom };
struct CustomView { float height{1.75f},distance{5.5f},pitch{4.0f},fov{80.0f}; };   // defaults: the user's Switch setting (2026-12-01)
// The CUSTOM VIEW steps (values in options.ini; the SETTINGS rows step through them).
constexpr float CustomHeightMin=0.5f,CustomHeightMax=8.0f,CustomHeightStep=0.25f;
constexpr float CustomDistanceMin=2.0f,CustomDistanceMax=16.0f,CustomDistanceStep=0.5f;
constexpr float CustomPitchMin=-10.0f,CustomPitchMax=30.0f,CustomPitchStep=2.0f;   // degrees, + looks down
constexpr float CustomFovMin=45.0f,CustomFovMax=110.0f,CustomFovStep=5.0f;          // degrees
struct CameraViewsState {
    bool extra_views{},tv{},custom_on{OR2_ENHANCEMENTS!=0};   // extra_views / tv_camera: off by default (user, 2026-10-10)
    CustomView custom{};
    ExtraView extra{ExtraView::None};
    // TV view
    bool anchored{},moving{};
    float ax{},ay{},az{},px{},py{},pz{},dx{},dz{1.f};
    int side{1};
    std::array<std::uint8_t,0x34> entry{};   // CUSTOM VIEW: the private copy of view 4's entry
    std::uint8_t edit_row{};                 // the setting the VIEW VALUE row edits (CustomViewRow)
    bool editing{};                          // the CUSTOM VIEW editor is open (view_editor.hpp)
    CustomView backup{};                     // the values before it, for its cancel
    bool show_custom{};                      // SAVE: the race goes on in CUSTOM VIEW (+34A at the next step)
    bool smooth_blend{OR2_ENHANCEMENTS!=0};  // smooth_view_blend: the view blend eases in and out
    bool start_custom{};                     // custom_view_start: a race starts in CUSTOM VIEW (Settings CAMERA "Custom")
    bool look_on{OR2_ENHANCEMENTS!=0};       // look_around: the right-stick look works
    // The right-stick look: the stick's direction this frame (input_sample, x right, y up, length
    // 0..1 past the dead zone) and the camera's eased copy of it.
    float orbit_tx{},orbit_ty{},orbit_x{},orbit_y{};
    float cockpit_yaw{};                     // the head's turn this frame (radians, 0 outside a cockpit view)
    // The cockpit head turn's cabin lock (camera_views_cockpit_lock): the player's car (its work), the
    // matrix its in-car / outside model is drawn with instead of its own, and how much (0..1).
    const std::uint8_t* lock_car{};
    std::array<float,16> lock_matrix{};
    std::array<float,16> lock_eye_inverse{};  // the ideal eye in the car (rel's inverse): lock_matrix = it x the view's world
    float lock_weight{};
};
inline CameraViewsState g_camera_views;
constexpr std::int8_t FarView=4,HighView=3,CustomBaseView=4;
constexpr float TvLead=45.f,TvSide=7.f,TvHeight=2.5f,TvReach=80.f,TvPassed=12.f;
constexpr float TvFovNear=55.f,TvFovFar=16.f;   // degrees at distance 0 and at TvReach

// The CUSTOM VIEW editor runs the race camera on CUSTOM VIEW while the race is paused.
inline bool view_editing(){return g_camera_views.editing;}
inline bool extra_view_enabled(ExtraView v){
    const auto& s=g_camera_views;
    switch(v){case ExtraView::Far:case ExtraView::High:return s.extra_views;case ExtraView::Tv:return s.tv;
    case ExtraView::Custom:return s.custom_on;default:return false;}
}
// The table view the camera runs under an extra view (+34A).
inline std::int8_t extra_view_index(ExtraView v){
    switch(v){case ExtraView::Far:return FarView;case ExtraView::High:return HighView;case ExtraView::Custom:return CustomBaseView;default:return 0;}
}
inline ExtraView next_extra_view(ExtraView from){
    for(int k=int(from)+1;k<=int(ExtraView::Custom);++k)if(extra_view_enabled(ExtraView(k)))return ExtraView(k);
    return ExtraView::None;
}
inline void camera_views_reset(){
    auto& s=g_camera_views;s.extra=ExtraView::None;s.anchored=false;s.moving=false;s.show_custom=false;
    // custom_view_start: the race goes on in CUSTOM VIEW once the start camera hands over (the step's show_custom).
    if(s.start_custom&&s.custom_on){s.extra=ExtraView::Custom;s.show_custom=true;}
}
// No crash view running (the game's own priority).
inline bool camera_views_free(driving::Bytes c){return c.i16(0x340)==0&&c.i16(0x344)==0;}
// After 484A40 in the race view. `pressed`: the view button was taken this frame by the player
// step (no crash view running); `before`: +34A before the step.
inline void camera_views_step(driving::Bytes c,std::int8_t before,bool pressed){
    auto& s=g_camera_views;
    if(s.show_custom){s.show_custom=false;if(s.extra==ExtraView::Custom&&camera_views_free(c))c.put8(0x34a,CustomBaseView);}
    if(s.extra!=ExtraView::None&&!extra_view_enabled(s.extra)){s.extra=ExtraView::None;c.put8(0x34a,2);}
    if(!pressed)return;
    if(s.extra==ExtraView::None){
        if(before!=0||c.i8(0x34a)!=2)return;                         // only the game's wrap 0 -> 2
        const auto next=next_extra_view(ExtraView::None);
        if(next==ExtraView::None)return;
        s.extra=next;
    }else s.extra=next_extra_view(s.extra);
    s.anchored=false;
    c.put8(0x34a,std::uint8_t(s.extra==ExtraView::None?2:extra_view_index(s.extra)));
}
// The view 485590 runs this frame: +34A, CUSTOM VIEW while its editor is open.
inline std::int8_t camera_views_frame_view(driving::Bytes c){
    const auto& s=g_camera_views;
    if(s.editing&&s.extra==ExtraView::Custom&&camera_views_free(c))return CustomBaseView;
    return c.i8(0x34a);
}
// The entry 485590 reads: CUSTOM VIEW's private copy (its FOV) instead of the table's.
inline driving::Bytes camera_views_entry(driving::Bytes c,driving::Bytes table_entry,std::int8_t view){
    auto& s=g_camera_views;
    if(s.extra!=ExtraView::Custom||view!=CustomBaseView||!camera_views_free(c)||table_entry.size()<0x34)return table_entry;
    for(std::size_t k=0;k<0x34;++k)s.entry[k]=table_entry.u8(k);
    driving::Bytes e(s.entry.data(),s.entry.size());
    e.putf(0x24,s.custom.fov*0.0174532924f);
    return e;
}
// Inside 485590, after the per-model eye / target copy: CUSTOM VIEW's eye and target (car
// space: +z behind, y up), the target on the car's centre line, `pitch` degrees below the eye.
inline void camera_views_custom_eye(driving::Bytes c,driving::Bytes e,std::int8_t view){
    const auto& s=g_camera_views;
    if(s.extra!=ExtraView::Custom||view!=CustomBaseView||!camera_views_free(c))return;
    const auto& v=s.custom;
    e.putf(0,0.f);e.putf(4,v.height);e.putf(8,v.distance+e.f32(0x2c));   // 485590 then subtracts the +2C trim
    const float drop=std::tan(v.pitch*0.0174532924f)*v.distance;
    e.putf(0xc,0.f);e.putf(0x10,v.height-drop);e.putf(0x14,0.f);
}
// The right-stick look: the stick turns the view around the car toward the sides, at most
// OrbitYawMax (up or down: the view as it is, left / right: the sides), eased in and back when the
// stick is let go. The eye turns around the car and looks at it; a cockpit view (eye within
// OrbitCockpit of the car) turns the head instead. No look behind (r4dius 2026-10-21: the rear
// view and its button are gone).
// In a cockpit view the head turns at most CockpitYawMax; past CockpitBodyYaw the car is drawn with
// its outside model (469600 display 1), whose interior (seats, doors, roll bar) fills the sides the
// in-car model (layout +4, bank object 0x10: dashboard and bonnet only) leaves open (user 2026-10-20).
constexpr float OrbitDeadZone=0.25f,OrbitEase=0.18f,OrbitCockpit=1.5f;
constexpr float OrbitYawMax=1.57079637f;   // 90 degrees each side
constexpr float CockpitYawMax=0.78539819f,CockpitBodyYaw=0.43633232f;   // 45 and 25 degrees (user 2026-10-20: 45 is enough)
// The cockpit head turn is far enough round for the outside model (469600).
inline bool camera_views_cockpit_body(){return std::fabs(g_camera_views.cockpit_yaw)>CockpitBodyYaw;}
// The outside model's glass fades in with the head turn (user 2026-10-20: none straight ahead as the
// in-car model has none, shown little by little): 0 at CockpitBodyYaw, 1 at CockpitYawMax, smoothstep.
inline float camera_views_glass_opacity(){
    const float t=std::clamp((std::fabs(g_camera_views.cockpit_yaw)-CockpitBodyYaw)/(CockpitYawMax-CockpitBodyYaw),0.f,1.f);
    return t*t*(3.f-2.f*t);
}
inline float orbit_weight(){const auto& s=g_camera_views;return std::min(1.f,std::sqrt(s.orbit_x*s.orbit_x+s.orbit_y*s.orbit_y));}
// The stick's raw axes (-32768..32767, y up) for this frame; 0, 0 outside a race.
inline void camera_views_orbit_input(std::int32_t x,std::int32_t y){
    auto& s=g_camera_views;
    float fx=float(x)/32767.f,fy=float(y)/32767.f;
    const float n=std::sqrt(fx*fx+fy*fy);
    if(!s.look_on||n<OrbitDeadZone){s.orbit_tx=s.orbit_ty=0.f;return;}
    const float k=std::min(1.f,(n-OrbitDeadZone)/(1.f-OrbitDeadZone))/n;
    s.orbit_tx=-fx*k;s.orbit_ty=fy*k;   // stick right: the view goes round to the car's left (user 2026-10-20)
}
inline void camera_views_orbit(driving::Bytes c,driving::Bytes car){
    auto& s=g_camera_views;
    s.orbit_x+=(s.orbit_tx-s.orbit_x)*OrbitEase;s.orbit_y+=(s.orbit_ty-s.orbit_y)*OrbitEase;
    const float w=orbit_weight();
    s.cockpit_yaw=0.f;g_camera_znear.cockpit_turn=false;
    if(w<1e-3f||!camera_views_free(c)||car.size()<0x20)return;
    // The angle of the stick's direction, scaled by how far it is pushed: 0 up or down, +-pi/2 at the
    // sides (the down half mirrors the up half: never behind).
    const float x=car.f32(0x14),y=car.f32(0x18),z=car.f32(0x1c);
    const float ex=c.f32(0xf8),ez=c.f32(0x100),tx=c.f32(0x104),tz=c.f32(0x10c);
    const bool cockpit=std::hypot(ex-x,ez-z)<OrbitCockpit;
    float yaw=std::clamp(std::atan2(s.orbit_x,std::fabs(s.orbit_y))*w,-OrbitYawMax,OrbitYawMax);
    if(cockpit){yaw=std::clamp(yaw,-CockpitYawMax,CockpitYawMax);s.cockpit_yaw=yaw;g_camera_znear.cockpit_turn=camera_views_cockpit_body();}
    const float sn=std::sin(yaw),cs=std::cos(yaw);
    // The view's heading is eye -> target; turning right is clockwise seen from above (x right, z ahead).
    auto turn=[&](float px,float pz,float ox,float oz,float& rx,float& rz){
        const float dx=px-ox,dz=pz-oz;rx=ox+dx*cs+dz*sn;rz=oz-dx*sn+dz*cs;};
    if(cockpit){   // a cockpit view: the head turns in place (the car near the eye fades, 404700)
        float rx,rz;turn(tx,tz,ex,ez,rx,rz);c.putf(0x104,rx);c.putf(0x10c,rz);return;
    }
    // The eye and the target both turn round the car: the view keeps its height and its tilt (user
    // 2026-10-20: it dipped toward the car, the car riding high in the picture). They turn round the
    // car's own up axis (its matrix +B0, row 1), not the world's: on a banked road or a car leaning in a
    // turn, a turn round the world vertical took the eye on the low side under the road surface, which
    // was then seen through (user 2026-12-01). On a flat road both axes are the same.
    float ux=0.f,uy=1.f,uz=0.f;
    if(car.size()>=0xd0){
        const float ax=car.f32(0xc0),ay=car.f32(0xc4),az=car.f32(0xc8),n=std::sqrt(ax*ax+ay*ay+az*az);
        if(n>1e-3f&&ay/n>0.5f){ux=ax/n;uy=ay/n;uz=az/n;}   // a sane up (never upside down)
    }
    auto spin=[&](std::size_t o){   // Rodrigues: v cos + (u x v) sin + u (u.v)(1 - cos), v from the car
        const float vx=c.f32(o)-x,vy=c.f32(o+4)-y,vz=c.f32(o+8)-z,d=ux*vx+uy*vy+uz*vz;
        const float wx=uy*vz-uz*vy,wy=uz*vx-ux*vz,wz=ux*vy-uy*vx;
        c.putf(o,x+vx*cs+wx*sn+ux*d*(1.f-cs));c.putf(o+4,y+vy*cs+wy*sn+uy*d*(1.f-cs));c.putf(o+8,z+vz*cs+wz*sn+uz*d*(1.f-cs));
    };
    spin(0xf8);spin(0x104);
}
// The cockpit head turn's cabin lock (r4dius 2026-10-21: at 45 degrees the cabin moved every way).
// The in-car eye follows the camera's own car matrix (+2C0: 483110's eased yaw, its swing), its roll
// (+130: 3/4 of the car's) and the frame blend of 482F20, the car is drawn with its own matrix: the
// cabin, right by the eye once the head turns, swam around it. While the head turns, the player's
// car is drawn as an ideal eye fixed in the car sees it: `rel` that eye in the car's space (the
// eye and target the camera computed, back in +2C0's frame, the trim +2C added back, the car's up);
// the model matrix inverse(rel) x inverse(view +140) shows it through the game's view as through
// that eye, whatever the camera does. Its weight rises to 1 at CockpitBodyYaw (the outside model's
// first angle), 0 straight ahead (the game's own in-car view).
using CameraMatrix=std::array<float,16>;   // row vectors (D3D): p' = p M
inline CameraMatrix camera_matrix_mul(const CameraMatrix& a,const CameraMatrix& b){
    CameraMatrix r{};
    for(unsigned i=0;i<4;++i)for(unsigned j=0;j<4;++j){float v=0.f;for(unsigned k=0;k<4;++k)v+=a[i*4+k]*b[k*4+j];r[i*4+j]=v;}
    return r;
}
inline CameraMatrix camera_matrix_rigid_inverse(const CameraMatrix& m){
    CameraMatrix r{};
    for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)r[i*4+j]=m[j*4+i];
    for(unsigned j=0;j<3;++j)r[12+j]=-(m[12]*m[j*4]+m[13]*m[j*4+1]+m[14]*m[j*4+2]);
    r[15]=1.f;return r;
}
inline void camera_views_cockpit_lock(driving::Bytes c,driving::Bytes car,float trim){
    auto& s=g_camera_views;
    s.lock_weight=0.f;s.lock_car=nullptr;
    if(s.cockpit_yaw==0.f||car.size()<0x20||c.size()<0x300)return;
    auto load=[&](std::size_t o){CameraMatrix m{};for(unsigned k=0;k<16;++k)m[k]=c.f32(o+k*4);return m;};
    const CameraMatrix frame=camera_matrix_rigid_inverse(load(0x2c0)),world=camera_matrix_rigid_inverse(load(0x140));
    auto to_car=[&](std::size_t o,float out[3]){
        const float p[3]{c.f32(o),c.f32(o+4),c.f32(o+8)};
        for(unsigned j=0;j<3;++j)out[j]=p[0]*frame[j]+p[1]*frame[4+j]+p[2]*frame[8+j]+frame[12+j];
        out[2]+=trim;};
    float e[3],t[3];to_car(0xf8,e);to_car(0x104,t);
    // The ideal eye's axes in the car's space, in the game camera's own conventions (its world matrix's
    // rows: which way z points along the view, the handedness).
    float f[3]{t[0]-e[0],t[1]-e[1],t[2]-e[2]};
    auto norm=[](float v[3]){const float n=std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);if(n>1e-6f)for(unsigned k=0;k<3;++k)v[k]/=n;return n>1e-6f;};
    auto cross=[](const float a[3],const float b[3],float o[3]){o[0]=a[1]*b[2]-a[2]*b[1];o[1]=a[2]*b[0]-a[0]*b[2];o[2]=a[0]*b[1]-a[1]*b[0];};
    auto dot=[](const float a[3],const float b[3]){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];};
    if(!norm(f))return;
    const float ax[3]{world[0],world[1],world[2]},ay[3]{world[4],world[5],world[6]},az[3]{world[8],world[9],world[10]};
    const float wf[3]{c.f32(0x104)-c.f32(0xf8),c.f32(0x108)-c.f32(0xfc),c.f32(0x10c)-c.f32(0x100)};
    const float zs=dot(az,wf)>=0.f?1.f:-1.f;                                  // z along or against the view
    float yz[3];cross(ay,az,yz);const float xs=dot(yz,ax)>=0.f?1.f:-1.f;      // x = +-(y x z)
    float z[3]{f[0]*zs,f[1]*zs,f[2]*zs},up[3]{0.f,1.f,0.f},x[3],y[3];
    cross(up,z,x);if(!norm(x))return;for(float& v:x)v*=xs;
    cross(z,x,y);norm(y);for(float& v:y)v*=xs;                              // y = +-(z x x), the same handedness
    const CameraMatrix rel{x[0],x[1],x[2],0.f, y[0],y[1],y[2],0.f, z[0],z[1],z[2],0.f, e[0],e[1],e[2],1.f};
    s.lock_eye_inverse=camera_matrix_rigid_inverse(rel);
    s.lock_matrix=camera_matrix_mul(s.lock_eye_inverse,world);
    const float k=std::clamp(std::fabs(s.cockpit_yaw)/CockpitBodyYaw,0.f,1.f);
    s.lock_weight=k*k*(3.f-2.f*k);s.lock_car=car.data();
}
// Above 60 frames per second a frame without a tick draws the camera between its last two ticks
// (PcSceneRenderer::note_camera_replay): the lock then follows that view (its +140, rebuilt), so
// the car stays where the eye sees it instead of where the tick's view put it (r4dius 2026-11-06:
// at 120 the car looked doubled while the in-car view turned).
inline void camera_views_cockpit_lock_view(driving::Bytes c){
    auto& s=g_camera_views;
    if(!s.lock_car||s.lock_weight<=0.f||c.size()<0x180)return;
    CameraMatrix v{};for(unsigned k=0;k<16;++k)v[k]=c.f32(0x140+k*4);
    s.lock_matrix=camera_matrix_mul(s.lock_eye_inverse,camera_matrix_rigid_inverse(v));
}
// The matrix the player's car is drawn with under the cockpit lock: `own` (its own, row vectors)
// moved toward the lock by its weight, rows made orthonormal again.
inline bool camera_views_cockpit_locked(const std::uint8_t* car,CameraMatrix& m){
    const auto& s=g_camera_views;
    if(!s.lock_car||car!=s.lock_car||s.lock_weight<=0.f)return false;
    const float w=s.lock_weight;
    // Port diagnostic: OR2_LOCK_TRACE, the car's own matrix and the lock's
    if(static const bool trace=std::getenv("OR2_LOCK_TRACE")!=nullptr;trace){
        std::fprintf(stderr,"[lock] w %.2f own",double(w));for(unsigned k=0;k<16;++k)std::fprintf(stderr," %.3f",double(m[k]));
        std::fprintf(stderr," | lock");for(unsigned k=0;k<16;++k)std::fprintf(stderr," %.3f",double(s.lock_matrix[k]));std::fprintf(stderr,"\n");}
    for(unsigned k=0;k<16;++k)m[k]+=(s.lock_matrix[k]-m[k])*w;
    auto norm=[&](unsigned r){const float n=std::sqrt(m[r*4]*m[r*4]+m[r*4+1]*m[r*4+1]+m[r*4+2]*m[r*4+2]);if(n>1e-6f)for(unsigned k=0;k<3;++k)m[r*4+k]/=n;};
    auto dot=[&](unsigned a,unsigned b){return m[a*4]*m[b*4]+m[a*4+1]*m[b*4+1]+m[a*4+2]*m[b*4+2];};
    norm(0);
    {const float d=dot(1,0);for(unsigned k=0;k<3;++k)m[4+k]-=d*m[k];norm(1);}
    {const float d0=dot(2,0),d1=dot(2,1);for(unsigned k=0;k<3;++k)m[8+k]-=d0*m[k]+d1*m[4+k];norm(2);}
    return true;
}
// smooth_view_blend: 485590's blend weight of the previous view (1 at the change, 0 at the
// end) eased in and out (smoothstep), so the camera starts and stops moving gently.
inline float camera_views_blend_weight(float t){
    if(!g_camera_views.smooth_blend||!(t>0.f&&t<1.f))return t;
    return t*t*(3.f-2.f*t);
}
// smooth_view_blend: the FOV 4833E0 saves as the blend's start. The PC saves +A4, the FOV 483C10
// already widened for the screen's aspect (the same value at 4:3); the blend then widens it again,
// a zoom jump at every view change on a wide screen. The base FOV +AC keeps the start in place.
inline std::uint32_t camera_views_saved_fov(std::uint32_t fov_a4,std::uint32_t base_ac){
    return g_camera_views.smooth_blend?base_ac:fov_a4;
}
// After 485590: the TV eye, target and FOV over the view-0 result.
inline void camera_views_tv(driving::Bytes c,driving::Bytes car,const std::function<void(driving::CourseProbe&)>& ground){
    auto& s=g_camera_views;
    if(s.extra!=ExtraView::Tv||!s.tv||car.size()<0x20||!camera_views_free(c))return;
    const float x=car.f32(0x14),y=car.f32(0x18),z=car.f32(0x1c);
    if(s.anchored||s.moving){
        const float mx=x-s.px,mz=z-s.pz,len=std::sqrt(mx*mx+mz*mz);
        if(len>0.02f){s.dx=mx/len;s.dz=mz/len;s.moving=true;}
    }
    s.px=x;s.py=y;s.pz=z;
    const float ex=s.ax-x,ey=s.ay-y,ez=s.az-z;
    const bool passed=ex*s.dx+ez*s.dz<-TvPassed;
    if(!s.anchored||passed||std::sqrt(ex*ex+ey*ey+ez*ez)>TvReach){
        s.side=-s.side;
        driving::CourseProbe p{x+s.dx*TvLead-s.dz*TvSide*float(s.side),y,z+s.dz*TvLead+s.dx*TvSide*float(s.side)};
        if(ground){ground(p);if(!std::isfinite(p.y)||std::fabs(p.y-y)>30.f)p.y=y;}
        s.ax=p.x;s.ay=p.y+TvHeight;s.az=p.z;s.anchored=true;
    }
    const float tx=x,ty=y+0.8f,tz=z;
    c.putf(0xf8,s.ax);c.putf(0xfc,s.ay);c.putf(0x100,s.az);
    c.putf(0x104,tx);c.putf(0x108,ty);c.putf(0x10c,tz);
    const float lx=tx-s.ax,ly=ty-s.ay,lz=tz-s.az,dist=std::sqrt(lx*lx+ly*ly+lz*lz);
    const float t=std::clamp(dist/TvReach,0.f,1.f);
    const float fov=(TvFovNear+(TvFovFar-TvFovNear)*t)*0.0174532924f;
    c.putf(0xa4,fov);c.putf(0xac,fov);
}

// CUSTOM VIEW rows (settings_rows): the values in the game's style.
enum class CustomViewRow : std::uint8_t { Height, Distance, Pitch, Fov };
inline float& custom_view_value(CustomViewRow r){
    auto& v=g_camera_views.custom;
    switch(r){case CustomViewRow::Height:return v.height;case CustomViewRow::Distance:return v.distance;case CustomViewRow::Pitch:return v.pitch;default:return v.fov;}
}
inline void custom_view_range(CustomViewRow r,float& lo,float& hi,float& step){
    switch(r){
    case CustomViewRow::Height:lo=CustomHeightMin;hi=CustomHeightMax;step=CustomHeightStep;break;
    case CustomViewRow::Distance:lo=CustomDistanceMin;hi=CustomDistanceMax;step=CustomDistanceStep;break;
    case CustomViewRow::Pitch:lo=CustomPitchMin;hi=CustomPitchMax;step=CustomPitchStep;break;
    default:lo=CustomFovMin;hi=CustomFovMax;step=CustomFovStep;break;
    }
}
// Two SETTINGS rows: CUSTOM VIEW picks the setting (Height / Distance / Angle / FOV), VIEW VALUE
// steps it (the window keeps two rows for the four settings).
inline std::vector<std::string> custom_view_settings(int& index){
    index=std::min<int>(g_camera_views.edit_row,3);return {"Height","Distance","Angle","FOV"};
}
inline bool custom_view_pick(bool next){
    auto& e=g_camera_views.edit_row;const int to=int(e)+(next?1:-1);
    if(to<0||to>3)return false;e=std::uint8_t(to);return true;
}
inline CustomViewRow custom_view_edited(){return CustomViewRow(std::min<int>(g_camera_views.edit_row,3));}
// "2.25 m", "5.5 m", "Level" / "Down 4" / "Up 2", "80".
inline std::string custom_view_text(CustomViewRow r,float v){
    char t[24];
    switch(r){
    case CustomViewRow::Height:std::snprintf(t,sizeof t,"%.2f m",double(v));break;
    case CustomViewRow::Distance:std::snprintf(t,sizeof t,"%.1f m",double(v));break;
    case CustomViewRow::Pitch:{const int d=int(std::lround(v));
        if(d==0)std::snprintf(t,sizeof t,"Level");else std::snprintf(t,sizeof t,"%s %d",d>0?"Down":"Up",d>0?d:-d);break;}
    default:std::snprintf(t,sizeof t,"%d",int(std::lround(v)));break;
    }
    return t;
}
// The choices of a row (lowest first) and the index of the current value.
inline std::vector<std::string> custom_view_choices(CustomViewRow r,int& index){
    float lo,hi,step;custom_view_range(r,lo,hi,step);
    const float cur=custom_view_value(r);
    std::vector<std::string> out;index=0;float best=1e9f;
    for(int k=0;lo+float(k)*step<=hi+step*0.01f;++k){
        const float v=lo+float(k)*step;out.push_back(custom_view_text(r,v));
        if(std::fabs(v-cur)<best){best=std::fabs(v-cur);index=k;}
    }
    return out;
}
// One step; false at either end. The value is snapped to the row's steps.
inline bool custom_view_step(CustomViewRow r,bool next){
    float lo,hi,step;custom_view_range(r,lo,hi,step);
    int index{};const int n=int(custom_view_choices(r,index).size());
    const int to=index+(next?1:-1);if(to<0||to>=n)return false;
    custom_view_value(r)=lo+float(to)*step;
    return true;
}
}
