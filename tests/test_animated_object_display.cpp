// Animated scenery: 120 Hz draws interpolate the same two simulation poses
// without replacing their history. The production traffic service supplies
// the blend; no GPU or audio device is used by this regression.
#include "platform/native_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include "platform/race_traffic.hpp"
#include "enhancements/frame_rate.hpp"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
using namespace outrun;
namespace {
unsigned checks{},failures{};
void check(bool ok,const char* message){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}}
float as_float(std::uint32_t u){float f;std::memcpy(&f,&u,4);return f;}
void matrix(driving::Bytes b,unsigned at,float x,float scale){
    for(unsigned k=0;k<16;++k)b.putf(at+k*4,(k%5u)==0u?(k==15u?1.f:scale):0.f);
    b.putf(at+0x30,x);
}
}
int main(){
    try{
        auto runtime=std::make_unique<platform::NativeRuntimeContext>();
        auto& c=*runtime;auto& t=platform::native_race_traffic(c);
        constexpr unsigned event=100,work=platform::NativeRaceTraffic::ObjectWorkBase+event*platform::NativeRaceTraffic::ObjectWorkSlot;
        driving::Bytes b(t.object_works.data()+event*platform::NativeRaceTraffic::ObjectWorkSlot,platform::NativeRaceTraffic::ObjectWorkSlot);
        std::array<std::uint8_t,0x1000> ca{},cb{},cc{};
        std::array<std::uint8_t,0x4000> constants_5c1000{};
        driving::Bytes a(ca.data(),ca.size()),d(cb.data(),cb.size()),e(cc.data(),cc.size());
        a.putf(0x9e0,0.0001f);a.putf(0x9d8,-3.141592653589793f);a.putf(0x9dc,6.283185307179586f);
        e.putf(0x06c,1.f);e.putf(0x0c8,3.141592653589793f);e.putf(0x260,1.5707963267948966f);
        std::vector<platform::PcVehicleDrawCall> draws;
        auto display=[&]{
            draws.clear();
            check(platform::native_race_traffic_context_run(c,[&](platform::PcRaceContext& ctx){
                ctx.m.map(0x5a2000u,ca.data(),ca.size());ctx.m.map(0x5b4000u,cb.data(),cb.size());ctx.m.map(0x628000u,cc.data(),cc.size());ctx.m.map(0x5c1000u,constants_5c1000.data(),constants_5c1000.size());
                ctx.draws=&draws;
                check(platform::traffic_object_callback(ctx,0x4a9df0u,work),"animated scenery display routed");
                ctx.draws=nullptr;
            }),"native object display services complete");
            unsigned models=0;float x=0;
            for(const auto& draw:draws)if(draw.pc==0x405360u){++models;std::memcpy(&x,draw.matrix.data()+0x30,4);}
            check(models==1&&draws.size()==4,"one model draw per display, with balanced LOD leaves");
            return x;
        };
        b.put8(0x54,1);b.put32(0x64,0x570021);
        matrix(b,0,20,2);matrix(b,0xe0,0,3);
        enhancements::set_display_rate(60);
        check(std::fabs(display()-20.f)<0.0001f,"60 Hz retains original current-pose draw");
        check(std::memcmp(b.data(),b.data()+0xe0,64)==0,"60 Hz retains original history copy");
        for(unsigned rate:{120u,144u}){
            enhancements::set_display_rate(rate);enhancements::display_before_tick();
            matrix(b,0,20,2);matrix(b,0xe0,0,3);
            std::array<std::uint8_t,64> current{},previous{};
            std::memcpy(current.data(),b.data(),64);std::memcpy(previous.data(),b.data()+0xe0,64);
            for(float blend:{0.f,0.25f,0.5f,0.75f,1.f}){
                enhancements::display_after_ticks(blend,blend==0.f?1u:0u);
                for(unsigned pass=0;pass<2;++pass){
                    check(std::fabs(display()-blend*20.f)<0.0001f,"high-rate scenery follows subframe blend");
                    check(std::memcmp(current.data(),b.data(),64)==0,"display does not normalize simulation pose in place");
                    check(std::memcmp(previous.data(),b.data()+0xe0,64)==0,"extra display retains previous simulation pose");
                }
                check(platform::native_race_traffic_context_run(c,[&](platform::PcRaceContext& ctx){
                    platform::PcRaceCall call{};call.pc=0x4493e0u;
                    check(as_float(ctx.service(call))==1.f,"control services use tick blend, not display fraction");
                }),"control blend service completes");
            }
            // The next simulation pose changes endpoints, with the previous
            // tick retained. The draw never carries the old section's pose.
            enhancements::display_before_tick();matrix(b,0,40,2);matrix(b,0xe0,20,3);
            enhancements::display_after_ticks(0.5f,1);
            check(std::fabs(display()-30.f)<0.0001f,"next tick uses new pair of scenery poses");
        }
        // Paused controls leave two distinct simulation endpoints in place.
        // Alternating subframe fractions must not make scenery jump between them.
        enhancements::set_display_rate(120);enhancements::display_before_tick();
        matrix(b,0,20,2);matrix(b,0xe0,0,3);
        c.start_mode.game_flag_780248=1;
        for(float fraction:{0.f,.25f,.5f,.75f,1.f,0.f,.5f}){
            enhancements::display_after_ticks(fraction,0);
            check(std::fabs(display()-20.f)<.0001f,"Paused animated scenery keeps one completed pose");
            check(b.f32(0x30)==20.f&&b.f32(0x110)==0.f,"Paused displays retain simulation history");
        }
        c.start_mode.game_flag_780248=0;
        enhancements::display_after_ticks(.25f,0);
        check(std::fabs(display()-5.f)<.0001f,"Resume restores animated scenery interpolation");
        // Interpolate rotations across the +/-pi boundary via the short arc.
        enhancements::display_before_tick();
        matrix(b,0,40,1);matrix(b,0xe0,20,1);
        const float cosine=std::cos(2.7f),sine=std::sin(2.7f);
        for(unsigned at:{0u,0xe0u}){
            b.putf(at,cosine);b.putf(at+0x28,cosine);
            b.putf(at+8,at?-sine:sine);b.putf(at+0x20,at?sine:-sine);
        }
        enhancements::display_after_ticks(0.5f,0);
        check(std::fabs(display()-30.f)<0.0001f,"rotating object retains position interpolation");
        for(const auto& draw:draws)if(draw.pc==0x405360u){
            float x,z;std::memcpy(&x,draw.matrix.data(),4);std::memcpy(&z,draw.matrix.data()+0x20,4);
            check(x<-0.999f&&std::fabs(z)<0.001f,"rotation crosses pi on the short arc");
        }
        enhancements::set_display_rate(60);
        check(std::fabs(display()-40.f)<0.0001f,"120 to 60 restores original draw behavior");
        b.put8(0x54,3);draws.clear();
        check(platform::native_race_traffic_context_run(c,[&](platform::PcRaceContext& ctx){
            ctx.draws=&draws;check(platform::traffic_object_callback(ctx,0x4a9df0u,work),"hidden object callback routed");ctx.draws=nullptr;
        })&&draws.empty(),"hidden objects remain hidden");

        // A hit roadside object uses the rigid-body control/display path,
        // not the animated-scenery callback above. Give its inactive body a
        // new pose: the real control copies it into the object work, without
        // needing course collision assets or running an extra physics step.
        std::memset(b.data(),0,b.size());
        b.put8(0x54,1);b.put32(0x64,0x570021);b.put32(0x60,0x570022);
        auto control_object=[&](float next,float angle=0.f){
            matrix(b,0x90,next,1);
            if(angle!=0.f){
                b.putf(0x90,std::cos(angle));b.putf(0xb8,std::cos(angle));
                b.putf(0x98,-std::sin(angle));b.putf(0xb0,std::sin(angle));
            }
            check(platform::native_race_traffic_context_run(c,[&](platform::PcRaceContext& ctx){
                ctx.m.map(0x5a2000u,ca.data(),ca.size());ctx.m.map(0x5b4000u,cb.data(),cb.size());ctx.m.map(0x628000u,cc.data(),cc.size());ctx.m.map(0x5c1000u,constants_5c1000.data(),constants_5c1000.size());
                check(platform::traffic_object_callback(ctx,0x4acbc0u,work),"projected object control routed");
            }),"projected object control services complete");
        };
        auto object_display=[&](std::uint32_t callback){
            draws.clear();
            check(platform::native_race_traffic_context_run(c,[&](platform::PcRaceContext& ctx){
                ctx.m.map(0x5a2000u,ca.data(),ca.size());ctx.m.map(0x5b4000u,cb.data(),cb.size());ctx.m.map(0x628000u,cc.data(),cc.size());ctx.m.map(0x5c1000u,constants_5c1000.data(),constants_5c1000.size());
                ctx.draws=&draws;check(platform::traffic_object_callback(ctx,callback,work),"projected object display routed");ctx.draws=nullptr;
            }),"projected object display services complete");
            unsigned models=0;float x=0;
            for(const auto& draw:draws)if(draw.pc==0x405360u){++models;std::memcpy(&x,draw.matrix.data()+0x30,4);}
            check(models==1,"projected object submits one model per pass");
            return x;
        };
        matrix(b,0,0,1);
        for(unsigned rate:{120u,144u}){
            enhancements::set_display_rate(rate);enhancements::display_before_tick();
            matrix(b,0,0,1);control_object(20);
            std::array<std::uint8_t,platform::NativeRaceTraffic::ObjectWorkSlot> simulated{};
            std::memcpy(simulated.data(),b.data(),simulated.size());
            for(float fraction:{0.f,.25f,.5f,.75f,1.f}){
                enhancements::display_after_ticks(fraction,0);
                for(unsigned pass=0;pass<2;++pass){
                    check(std::fabs(object_display(0x4a8a90u)-fraction*20.f)<.0001f,"projected prop follows camera subframe fraction");
                    check(std::fabs(object_display(0x4a9030u)-fraction*20.f)<.0001f,"projected prop shadow uses the same pose");
                    check(std::memcmp(simulated.data(),b.data(),simulated.size())==0,"prop displays leave physics work unchanged");
                }
            }
            c.start_mode.game_flag_780248=1;
            for(float fraction:{0.f,.5f,1.f,0.f}){
                enhancements::display_after_ticks(fraction,0);
                check(std::fabs(object_display(0x4a8a90u)-20.f)<.0001f,"paused projected prop has one completed pose");
            }
            c.start_mode.game_flag_780248=0;
            enhancements::display_after_ticks(.25f,0);
            check(std::fabs(object_display(0x4a8a90u)-5.f)<.0001f,"projected prop resumes interpolation after pause");
            enhancements::display_before_tick();control_object(40);enhancements::display_after_ticks(.5f,1);
            check(std::fabs(object_display(0x4a8a90u)-30.f)<.0001f,"next rigid-body tick replaces both render endpoints");
            enhancements::set_display_rate(60);
            check(std::fabs(object_display(0x4a8a90u)-40.f)<.0001f,"60 FPS keeps original projected prop pose");
            enhancements::set_display_rate(rate);enhancements::display_after_ticks(0.f,0);
            check(std::fabs(object_display(0x4a8a90u)-40.f)<.0001f,"rate switch invalidates old projected prop history");
        }
        enhancements::display_before_tick();control_object(60);enhancements::display_after_ticks(.5f,1);
        check(std::fabs(object_display(0x4a8a90u)-50.f)<.0001f,"fresh projected history survives a rate switch");
        c.event_state.current_slot=event;
        check(platform::native_race_traffic_context_run(c,[&](platform::PcRaceContext& ctx){
            platform::PcRaceCall call{};call.pc=0x440a60u;call.argc=2;call.args[0]=0x410;call.args[1]=1;
            check(ctx.service(call)==work,"object slot reallocated through native service");
        }),"object reallocation service completes");
        matrix(b,0,99,1);enhancements::display_after_ticks(0.f,0);
        check(std::fabs(object_display(0x4a8a90u)-99.f)<.0001f,"reused event slot does not inherit a flying prop pose");
        enhancements::set_display_rate(60);

        enhancements::set_display_rate(120);enhancements::display_before_tick();
        matrix(b,0,0,1);
        b.putf(0,std::cos(2.7f));b.putf(0x28,std::cos(2.7f));
        b.putf(8,-std::sin(2.7f));b.putf(0x20,std::sin(2.7f));
        control_object(20,-2.7f);enhancements::display_after_ticks(.5f,1);
        check(std::fabs(object_display(0x4a8a90u)-10.f)<.0001f,"rotating projected prop interpolates its translation");
        for(const auto& draw:draws)if(draw.pc==0x405360u){
            float x,z;std::memcpy(&x,draw.matrix.data(),4);std::memcpy(&z,draw.matrix.data()+0x20,4);
            check(x<-.999f&&std::fabs(z)<.001f,"projected prop rotates across pi on the short arc");
        }
        b.put32(0x64,0x570024);
        enhancements::display_after_ticks(0.f,0);
        check(std::fabs(object_display(0x4a8a90u)-20.f)<.0001f,"replacement model rejects previous prop history");
        b.put8(0x54,3);draws.clear();
        check(platform::native_race_traffic_context_run(c,[&](platform::PcRaceContext& ctx){
            ctx.draws=&draws;check(platform::traffic_object_callback(ctx,0x4a8a90u,work),"hidden projected callback routed");ctx.draws=nullptr;
        })&&draws.empty(),"hidden projected props remain hidden");
        enhancements::set_display_rate(60);
        std::printf("animated object display: %u checks, %u failures\n",checks,failures);
        return failures?1:0;
    }catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 2;}
}
