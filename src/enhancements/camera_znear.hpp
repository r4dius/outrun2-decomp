#pragma once
// Port enhancement z_precision_fix (tweaks.hpp): the race camera's near plane. The PC projects
// every view with +BC = 0.1 (484BD0 -> 404310), which leaves the far scenery a few depth steps
// (z-fighting, far objects dropping out). In a race (78026C = 0x10) or at the goal (0x13), the
// views from behind and the bumper view (+34A 0 / 2) project with 1.0 once no view switch is
// running (+364 = 0); the in-car views keep the precision they need (0.25, 0.2 for the car kind
// +11 = 7 whose interior shows a gap at 0.25), 0.1 while switching and at the goal. +BC itself
// is left as the EXE has it.
// Header only: the driving library reads it without linking the tweaks (tweaks.cpp keeps
// `enabled` in step with the key).
#include "enhancements/config.hpp"

namespace outrun::enhancements {
struct CameraZnearState { bool enabled{OR2_ENHANCEMENTS!=0}; int scope{}; bool goal{}; signed char car_kind{}; bool cockpit_turn{}; };
inline CameraZnearState g_camera_znear;
// Set around the race (race_camera_race_4858d0) and goal (race_camera_goal_4853d0) cameras.
struct CameraZnearScope {
    CameraZnearScope(bool goal,signed char car_kind){
        ++g_camera_znear.scope;g_camera_znear.goal=goal;g_camera_znear.car_kind=car_kind;}
    ~CameraZnearScope(){--g_camera_znear.scope;}
    CameraZnearScope(const CameraZnearScope&)=delete;CameraZnearScope& operator=(const CameraZnearScope&)=delete;
};
// The near plane 484BD0 projects with: `original` (+BC) outside the scopes or with the key at 0.
inline float camera_znear(float original,signed char view,float switch_timer){
    const auto& s=g_camera_znear;
    if(!s.enabled||s.scope<=0)return original;
    if((view==0||view==2)&&switch_timer==0.f)return 1.0f;
    if(switch_timer!=0.f||s.goal)return 0.1f;
    if(s.cockpit_turn)return 0.1f;   // the cockpit head turn (camera_views.hpp): the outside model's door and pillar sit closer than 0.25
    return s.car_kind==7?0.2f:0.25f;
}
}
