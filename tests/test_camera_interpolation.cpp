// CAMERA and car replays must read the same event-7 interpolation state.
// Reproduce the host order: control -> high-rate replay -> presenter publishes
// its cached camera fields. Change the live override before control, in both
// directions; a stale render copy makes the car jump relative to the scenery.
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "enhancements/frame_rate.hpp"
#include "enhancements/tweaks.hpp"
#include "driving/pc_wrecker.hpp"
#include "system/exe_image.hpp"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
using namespace outrun;
namespace {
unsigned checks;
void check(bool ok,const char* text){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",text);std::exit(1);}}
void moving_camera(unsigned rate,bool live_source){
    enhancements::set_display_rate(rate);enhancements::display_before_tick();
    platform::PcSoftD3D9Device device(64,48);device.count_only=true;
    platform::PcSceneRenderer scene(device);
    scene.set_screen(1920.f,1080.f);
    driving::PcEventControlState events{};events.slots[385].flags=2;scene.set_events(&events);
    std::vector<std::uint8_t> vehicle(0x10f0),camera(0x400);
    driving::Bytes car(vehicle.data(),vehicle.size()),cam(camera.data(),camera.size());
    car.put8(0x11,9);car.put32(4,1);car.putf(0x1c4,.1f);
    scene.vehicle_camera=[&](driving::Bytes& v,driving::Bytes& c){v=car;c=cam;return true;};
    scene.race_camera_inputs=[](driving::PcRaceCameraInputs& in){
        in.timer_8367bc=100;in.byte_7c24b8=2;
        in.ground_43eb60=[](driving::CourseProbe& point){point.y=-100.f;};return true;};
    int live_override=0;
    if(live_source)scene.interpolation_override_source=[&]{return live_override;};
    check(scene.invoke(0x484ee0,0,385,16,0),"Initialize real CAMERA tables");
    cam.put8(0x34a,2);cam.put8(0x34b,2);
    check(scene.invoke(0x485fe0,0,385,16,0),"Warm chase camera");
    check(std::fabs(cam.f32(0xb8)-16.f/9.f)<1e-6f,"Both model families retain the selected output aspect");
    const auto frustum=scene.render_view().frustum_95bf40;
    // The first steady ticks warm both endpoints, then exercise enter/leave.
    for(int next:{0,0,1,1,0,0,1,0,1,0}){
        enhancements::display_before_tick();
        live_override=next;
        if(!live_source)scene.interpolation_override_82e7d8=next;
        car.putf(0x174,car.f32(0x1c));car.putf(0x1c,car.f32(0x1c)+.1f);
        driving::PcDispMatrixContext display{scene.matrices(),1.f,0};
        driving::pc_calc_disp_matrix(car,display);
        enhancements::display_note_car(car,[&]{
            return driving::camera_blend_4493e0({live_override,0,0,enhancements::display_blend()});},0);
        check(scene.invoke(0x485fe0,0,385,16,0)&&!scene.camera_unanswered,"Camera tick answered");
        const auto tick_camera=camera;
        const float physical=car.f32(0x1c),previous=car.f32(0x174);
        const float tick_eye=cam.f32(0x100),tick_target=cam.f32(0x10c);
        const float tick_anchor=cam.f32(0xdc);
        const float relative=car.f32(0xe8)-tick_eye;
        for(float fraction:{0.f,.25f,.5f,.75f,.99f}){
            enhancements::display_after_ticks(fraction,fraction==0.f?1u:0u);
            if(std::fabs((car.f32(0xe8)-cam.f32(0x100))-relative)>=3e-5f)
                std::fprintf(stderr,"rate=%u live=%d cached=%d blend=%.2f car=%.6f eye=%.6f relative=%.6f expected=%.6f\n",
                    rate,live_override,scene.interpolation_override_82e7d8,fraction,car.f32(0xe8),cam.f32(0x100),car.f32(0xe8)-cam.f32(0x100),relative);
            check(std::fabs((car.f32(0xe8)-cam.f32(0x100))-relative)<3e-5f,
                  "Car and camera keep their relative position when the live override changes");
            check(std::fabs((car.f32(0xe8)-cam.f32(0x10c))-(physical-tick_target))<3e-5f,
                  "Camera target and car use the same interpolation endpoint");
            check(std::fabs((cam.f32(0xdc)-cam.f32(0x100))-(tick_anchor-tick_eye))<3e-5f,
                  "Sun anchor and camera eye use the same interpolation endpoint");
            check(car.f32(0x1c)==physical&&car.f32(0x174)==previous,"Display preserves physical endpoints");
            check(scene.render_view().frustum_95bf40==frustum,"Replay retains culling projection");
            // This used to be the first publication of event 7 to CAMERA.
            scene.interpolation_override_82e7d8=live_override;
        }
        enhancements::display_before_tick();
        check(camera==tick_camera,"Before tick restores the authoritative camera snapshot");
        check(std::fabs(car.f32(0xe8)-physical)<3e-5f&&cam.f32(0x100)==tick_eye,"Before tick restores both poses");
    }
    check(device.errors.empty(),"No device errors");
    enhancements::set_display_rate(60);enhancements::display_before_tick();
}
// Leaving the pause menu: a frame that runs several ticks clears [780248] in one tick and moves
// the car in the next ones, before the presenter publishes pause_780248 again. CAMERA control
// must read the live word, or it stays paused while the car drives off (user 2026-11-04).
void resume_in_one_frame(){
    platform::PcSoftD3D9Device device(64,48);device.count_only=true;
    platform::PcSceneRenderer scene(device);
    driving::PcEventControlState events{};events.slots[385].flags=2;scene.set_events(&events);
    std::vector<std::uint8_t> vehicle(0x10f0),camera(0x400);
    driving::Bytes car(vehicle.data(),vehicle.size()),cam(camera.data(),camera.size());
    car.put8(0x11,9);car.put32(4,1);car.putf(0x1c4,.1f);
    scene.vehicle_camera=[&](driving::Bytes& v,driving::Bytes& c){v=car;c=cam;return true;};
    scene.race_camera_inputs=[](driving::PcRaceCameraInputs& in){
        in.timer_8367bc=100;in.byte_7c24b8=2;
        in.ground_43eb60=[](driving::CourseProbe& point){point.y=-100.f;};return true;};
    std::uint8_t live_pause=1;
    scene.pause_source=[&]{return live_pause;};
    check(scene.invoke(0x484ee0,0,385,18,0),"Initialize real CAMERA tables");
    cam.put8(0x34a,2);cam.put8(0x34b,2);
    scene.pause_780248=1;   // the presenter's copy from the last paused frame
    const float paused_eye=(scene.invoke(0x485fe0,0,385,18,0),cam.f32(0x100));
    car.putf(0x1c,car.f32(0x1c)+1.f);
    check(scene.invoke(0x485fe0,0,385,18,0)&&cam.f32(0x100)==paused_eye,"A paused camera stays put");
    live_pause=0;   // 4409C0 in an earlier tick of the same frame
    for(int tick=0;tick<3;++tick){
        car.putf(0x1c,car.f32(0x1c)+1.f);
        check(scene.invoke(0x485fe0,0,385,18,0)&&!scene.camera_unanswered,"Resumed camera tick answered");
    }
    check(cam.f32(0x100)!=paused_eye,"The camera follows the resumed car before the next present");
    check(device.errors.empty(),"No device errors");
}
}
int main(){
    check(platform::exe_image_autoload(),"Load owned reference tables");
    resume_in_one_frame();
    const bool original_models=enhancements::tweak_on(enhancements::Tweak::ArcadeModels);
    for(bool arcade:{false,true}){
        enhancements::set_tweak(enhancements::Tweak::ArcadeModels,arcade);
        for(unsigned rate:{60u,120u,144u})for(bool live:{false,true})moving_camera(rate,live);
    }
    enhancements::set_tweak(enhancements::Tweak::ArcadeModels,original_models);
    std::printf("camera interpolation: %u checks passed\n",checks);
}
