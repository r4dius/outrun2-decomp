// A live shape change must rebuild the projection, including paused frames
// and the restoration of a 120 Hz camera replay from before the change.
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "enhancements/frame_rate.hpp"
#include "enhancements/tweaks.hpp"
#include "system/exe_image.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace outrun;
namespace {
unsigned checks;
void check(bool ok,const char* text){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",text);std::exit(1);}}
void shape(platform::PcSceneRenderer& r,driving::Bytes camera,float aspect,float vertical){
    const auto p=r.globals().matrix(0x95d8a0);
    std::printf("aspect %.6f camera %.6f projection %.6f / %.6f\n",aspect,camera.f32(0xb8),p[0],p[5]);
    check(std::fabs(p[0]*aspect-p[5])<1e-4f,"Projection matches the selected aspect without stretching");
    check(std::fabs(p[5]-vertical)<1e-4f,"Hor+ preserves vertical field of view");
    check(std::fabs(camera.f32(0xb8)-aspect)<1e-5f,"Active camera retains selected aspect");
    const auto f=r.render_view().frustum_95bf40;
    check(f[4]>0&&f[5]>f[4]&&std::fabs((f[1]-f[0])/(f[3]-f[2])-aspect)<1e-4f,"Culling projection follows the visible shape");
}
}
int main(){
    check(platform::exe_image_autoload(),"Load reference image");
    const bool original_models=enhancements::tweak_on(enhancements::Tweak::ArcadeModels);
    for(bool arcade:{false,true})for(unsigned rate:{60u,120u}){
        enhancements::set_tweak(enhancements::Tweak::ArcadeModels,arcade);
        // Cabinet projection retains its authored 800:480 shape within 16:9.
        const float layout=arcade?15.f/16.f:1.f;
        enhancements::set_display_rate(rate);enhancements::display_before_tick();
        platform::PcSoftD3D9Device device(64,48);device.count_only=true;
        platform::PcSceneRenderer r(device);driving::PcEventControlState events{};
        std::vector<std::uint8_t> car(0x1000),camera(0x400);
        driving::Bytes c(camera.data(),camera.size());r.set_events(&events);
        r.vehicle_camera=[&](driving::Bytes& v,driving::Bytes& cam){v=driving::Bytes(car.data(),car.size());cam=c;return true;};
        check(r.invoke(0x484ee0,0,385,32,0)&&r.invoke(0x485fe0,0,385,32,0)&&!r.camera_unanswered,"Initial camera tick");
        const float vertical=r.globals().matrix(0x95d8a0)[5];
        r.pause_780248=1;const auto controls=r.camera_controls;
        enhancements::display_after_ticks(.5f,0);
        // Reproduce the host's writes, without running the paused CAMERA control.
        for(float aspect:{16.f/9.f,4.f/3.f,64.f/27.f,32.f/9.f,16.f/9.f}){
            r.set_screen(480.f*aspect,480.f);c.putf(0xb8,aspect);
            r.render_frame(events,32);shape(r,c,aspect*layout,vertical);
            check(r.camera_controls==controls,"Live shape update does not advance camera controls");
        }
        // Leave an interpolation restore owing from an old 4:3 camera.
        enhancements::display_before_tick();r.pause_780248=0;r.set_screen(640,480);
        check(r.invoke(0x485fe0,0,385,32,0),"Camera tick before shape change");
        enhancements::display_after_ticks(.25f,0);r.pause_780248=1;
        r.set_screen(480.f*32.f/9.f,480);c.putf(0xb8,32.f/9.f);
        r.render_frame(events,32);shape(r,c,32.f/9.f*layout,vertical);
        enhancements::display_before_tick(); // restores the old snapshot
        r.render_frame(events,32);shape(r,c,32.f/9.f*layout,vertical);
        check(device.errors.empty(),"No render errors after shape changes");
        enhancements::set_display_rate(60);enhancements::display_before_tick();
    }
    enhancements::set_tweak(enhancements::Tweak::ArcadeModels,original_models);
    std::printf("display_aspect: %u checks passed\n",checks);
}
