// PcSceneRenderer: SCN_ENV callbacks owned natively, one 449050 frame over a
// runtime-like event state on the software reference device, honest
// reporting of unported displays/leaves and of unanswered 44A890 gates.
#include "platform/pc_scene_renderer.hpp"
#include "platform/extra_vehicle.hpp"
#include <algorithm>
#include "platform/structural_cpu_trials.hpp"
#include "platform/pc_vertex_constant_usage.hpp"
#include <random>
#include "platform/draw_workload_census.hpp"
#include "platform/native_runtime.hpp"
#include "system/exe_image.hpp"
#include "system/dev_hooks.hpp"
#include "enhancements/frame_rate.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/arcade_models.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/pc_shadow_math.hpp"
#include "platform/vehicle_preview_init.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <future>
#include <chrono>
#include <map>
#include <fstream>
using namespace outrun;
namespace {
unsigned checks=0;
void require(bool ok,const char* what){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",what);std::exit(1);}}
void check_extra_car_reflection(){
    platform::PcSoftD3D9Device device(32,24);
    platform::PcSceneRenderer scene(device);
    auto cube=device.create_cube_texture(16,1,1,21,0);
    scene.globals().w(0x8a89f4)=cube;
    std::array<std::uint8_t,0x20> storage{};driving::Bytes car(storage.data(),storage.size());
    car.put8(0x11,platform::ScudF40BaseModel);
    scene.vehicle_visual_model=[](driving::Bytes){return platform::ScudF40Model;};
    require(scene.environment_map_46bbc0(car),"Scud reflection binding succeeds before bank residency");
    const auto& swaps=scene.pending_swaps_406630;
    require(swaps.size()==2&&swaps[0]==std::make_pair(0x90003u,cube)&&
            swaps[1]==std::make_pair((platform::ScudF40Resource<<16)|3u,cube),
            "Original F40 and Scud both receive the same live scene cube");
    require(scene.environment_map_46bbc0(car)&&swaps.size()==2,"Repeated reflection binding retains two slots");
    const auto resized=device.create_cube_texture(32,1,1,21,0);
    scene.replace_texture_bindings(cube,resized);
    require(swaps.size()==2&&swaps[0].second==resized&&swaps[1].second==resized,
            "Reflection resize updates both deferred bank aliases");
    unsigned width{},height{};device.release(cube);
    require(!device.texture_level_size(cube,0,width,height),"Old cube retires after both aliases move");
    cube=resized;scene.globals().w(0x8a89f4)=cube;
    scene.restore_texture_swaps_4489f0();
    require(swaps.empty()&&device.texture_level_size(cube,0,width,height),"Scene teardown releases aliases but retains cube producer");
    scene.vehicle_visual_model={};
    require(scene.environment_map_46bbc0(car)&&swaps.size()==1&&swaps[0].first==0x90003u,
            "Ordinary F40 reflection binding remains unchanged");
    scene.restore_texture_swaps_4489f0();scene.globals().w(0x8a89f4)=0;device.release(cube);
}
void check_course_effects_isolation(){
    namespace pf=platform;namespace gd=pf::gameplay_diag;
    // Unconsumed course-map casters are absent by default. The host switch
    // exercises their retained reference path in a separate test process.
    const bool casters=pf::DevSwitches&&std::getenv("OR2_COURSE_SHADOW_CASTERS")!=nullptr;
    struct RecordingDevice:pf::PcSoftD3D9Device {
        using PcSoftD3D9Device::PcSoftD3D9Device;
        unsigned target_changes{},depth_changes{};
        void set_render_target(std::uint32_t index,std::uint32_t handle)override{
            ++target_changes;PcSoftD3D9Device::set_render_target(index,handle);
        }
        void set_depth_stencil_surface(std::uint32_t handle)override{
            ++depth_changes;PcSoftD3D9Device::set_depth_stencil_surface(handle);
        }
    };
    for(const unsigned mode:{16u,18u,32u})for(const bool effects:{true,false})for(const bool shadows:{true,false})for(unsigned pass_mask=0;pass_mask<16;++pass_mask){
        RecordingDevice device(32,24);device.count_only=true;
        pf::PcSceneRenderer renderer(device);
        auto& frame=renderer.frame();auto& globals=renderer.globals();
        driving::PcEventControlState events{};pf::PcSceneDisplayGlobals scene{};
        events.slots[387].flags=2;scene.shadow_79f5ec=4;
        auto& actor=events.slots[8];actor.flags=2;actor.event_id=8;
        actor.display_scene=0x1f8;actor.disp_callback=0x1001;actor.shadow_callback=0x1002;
        auto& traffic=events.slots[9];traffic.flags=2;traffic.event_id=9;
        traffic.display_scene=0x40;traffic.disp_callback=0x1003;
        pf::PcFrameInputs inputs{};inputs.game_mode_78026c=mode;inputs.course_flags=15;
        inputs.screen_740c94=inputs.screen_740c98=1.f;inputs.glare_95af09=1;
        for(unsigned i=0;i<16;i+=5)inputs.matrix_7d2da0[i]=1.f;
        struct Context {
            RecordingDevice& device;pf::PcRenderGlobals& globals;pf::PcFrameState& frame;
            std::uint32_t target{},depth{},camera{},saved_target{},saved_depth{},saved_camera{};
            std::array<std::uint32_t,6> viewport{},saved_viewport{};
            std::vector<std::uint32_t> leaves;
            unsigned shadow_draws{},ordinary_draws{},traffic_displays{},setup{},reset{},hud{},reflections{},bloom{};
        } context{device,globals,frame};
        context.target=device.get_render_target(0);context.depth=device.get_depth_stencil_surface();
        device.get_viewport(context.viewport.data());context.camera=globals.transform().slot[0][0];
        pf::PcSceneDisplayServices display{};display.user=&context;
        display.display=[](void* user,std::uint32_t callback,std::uint32_t,std::uint32_t){
            auto& c=*static_cast<Context*>(user);
            const auto target=c.device.get_render_target(0);
            const auto depth=c.device.get_depth_stencil_surface();
            if(callback==0x1002){
                ++c.shadow_draws;
                require(c.setup==1&&c.reset==0&&c.frame.layer_7d25f0==2,"Course shadow draw stays between its setup and reset");
                require(target==c.globals.w(0x95afc4)&&depth==c.globals.w(0x95afcc)&&c.globals.transform().slot[0][0]==0x41200000u,
                        "Course shadow draw uses its offscreen target, depth and camera");
            }else{
                ++c.ordinary_draws;
                if(callback==0x1003)++c.traffic_displays;
                require(target==c.target&&depth==c.depth&&c.globals.transform().slot[0][0]==c.camera,
                        "Other layer draws keep their main target, depth and camera");
            }
            c.device.release(target);c.device.release(depth);
        };
        pf::PcFrameServices services{[&](std::uint32_t pc,std::uint32_t arg){
            context.leaves.push_back(pc);
            if(pc==0x422820u){
                ++context.setup;context.saved_target=device.get_render_target(0);context.saved_depth=device.get_depth_stencil_surface();
                device.get_viewport(context.saved_viewport.data());context.saved_camera=globals.transform().slot[0][0];
                device.set_render_target(0,globals.w(0x95afc4));device.set_depth_stencil_surface(globals.w(0x95afcc));
                const std::uint32_t viewport[]{0,0,512,512,0,0x3f800000u};device.set_viewport(viewport);
                globals.transform().slot[0][0]=0x41200000u;
            }else if(pc==0x422f20u){
                ++context.reset;require(context.setup==1,"Course shadow reset has a matching setup");
                device.set_render_target(0,context.saved_target);device.set_depth_stencil_surface(context.saved_depth);
                device.set_viewport(context.saved_viewport.data());globals.transform().slot[0][0]=context.saved_camera;
                device.release(context.saved_target);device.release(context.saved_depth);
            }else if(pc==0x42d710u){++context.hud;require(arg==0x15,"Final HUD arguments remain exact");}
            else if(pc==0x414340u)++context.reflections;
            else if(pc==0x414e50u||pc==0x414f00u)++context.bloom;
        },events,scene,nullptr,display,{}};
        const auto mask=(!effects?gd::bit(gd::Feature::CourseEffects):0u)|(!shadows?gd::bit(gd::Feature::Shadows):0u);
        gd::requested=mask;gd::course_requested=pass_mask;gd::frame_begin(mode,1000);
        device.target_changes=device.depth_changes=0;
        pf::frame_render_449050(renderer.flush_context(),frame,inputs,services);
        const bool effects_live=!gd::Built||mode==32u||effects;
        const bool shadows_live=!gd::Built||mode==32u||shadows;
        const unsigned passes=gd::Built&&gd::race_mode(mode)?pass_mask:15u;
        const bool course_shadow_live=effects_live&&(passes&4u);
        require(context.setup==unsigned(course_shadow_live)&&context.reset==unsigned(course_shadow_live),"Course producer setup and reset are paired in every diagnostic mode");
        require(context.shadow_draws==unsigned(course_shadow_live&&shadows_live&&casters),"Course Effects isolation cannot reroute shadow draws to the main target");
        require(context.ordinary_draws==6&&context.traffic_displays==1&&context.hud==1&&context.reflections==1&&context.bloom==2,
                "Course isolation retains ordinary traffic displays, other layers, reflection, bloom and final HUD");
        const auto leaf_count=[&](std::uint32_t pc){return std::count(context.leaves.begin(),context.leaves.end(),pc);};
        require(leaf_count(0x40bf10u)==4*unsigned(effects_live&&(passes&1u))&&leaf_count(0x40c150u)==4*unsigned(effects_live&&(passes&1u))&&
                leaf_count(0x40c1b0u)==4*unsigned(course_shadow_live)&&leaf_count(0x40c4a0u)==4*unsigned(course_shadow_live)&&
                leaf_count(0x40c550u)==2*unsigned(effects_live&&(passes&8u))&&leaf_count(0x40c8d0u)==3*unsigned(effects_live&&(passes&8u))&&
                leaf_count(0x40cbc0u)==unsigned(effects_live&&(passes&2u)),"Course isolation consistently gates rain, projected shadows, headlights and sun");
        require(device.target_changes==2*unsigned(course_shadow_live)&&device.depth_changes==2*unsigned(course_shadow_live),
                "Disabled course producer performs no target or depth round trip");
        std::uint32_t viewport[6];device.get_viewport(viewport);
        require(!std::memcmp(viewport,context.viewport.data(),sizeof viewport)&&globals.transform().slot[0][0]==context.camera,
                "Frame completion restores the original viewport and camera");
        device.release(context.target);device.release(context.depth);
    }
    gd::requested=0;gd::course_requested=15;gd::frame_begin(32,2000);
}
void check_shader_constant_liveness(){
    namespace pf=platform;
    std::mt19937 random(0x4c495645);
    unsigned tested=0,omitted=0;
    for(std::size_t index=0;index<pf::PcShaderBlobCount;++index){
        const auto& blob=pf::PcShaderBlobs[index];if(blob.version!=0xfffe0101u)continue;
        const auto tokens=pf::pc_shader_tokens(blob.va);
        pf::PcShaderProgram exact;
        require(pf::pc_shader_split(tokens.data(),exact)&&pf::pc_shader_program_tokens(exact)==tokens,
                "Created-program metadata exports exact original shader tokens");
        const auto usage=pf::pc_object_constant_usage(tokens.data(),tokens.size());
        for(unsigned attempt=0;attempt<16;++attempt){
            std::array<pf::pc_shader::V4,256> constants,changed;
            auto value=[&]{return .125f+float(random()%1024)/512.f;};
            for(auto& c:constants)c={value(),value(),value(),value()};changed=constants;
            for(unsigned bit=0;bit<8;++bit)if(!(usage&(1u<<bit))){
                const auto reg=bit?36u+bit:17u;changed[reg]={value(),value(),value(),value()};++omitted;
            }
            pf::pc_shader::VsState reference{};
            for(auto& r:reference.R)r={value(),value(),value(),value()};
            for(auto& v:reference.V)v={value(),value(),value(),value()};
            auto candidate=reference;reference.C=constants.data();candidate.C=changed.data();
            pf::PcShaderBlobFns_vs[blob.index](reference);pf::PcShaderBlobFns_vs[blob.index](candidate);
            candidate.C=reference.C;
            require(!std::memcmp(&reference,&candidate,sizeof reference),"Unread object constants cannot change a vertex fragment result");++tested;
        }
    }
    require(tested>0&&omitted>0,"Owned shader liveness checks exercise omitted constants");
    std::printf("Shader liveness: %u fragment trials, %u unused object constants perturbed\n",tested,omitted);
}
void check_draw_census(){
    namespace dc=platform::draw_census;
    const auto* video=reinterpret_cast<const std::uint8_t*>("123456789");
    dc::Capture capture;capture.rows.reserve(dc::Capture::MaxRows);capture.banks.reserve(dc::Capture::MaxBanks);
    dc::Row row{};row.bank=219;row.world[0]=0x80000000u;row.world[1]=0x7fc01234u;
    row.flush=3;row.queue_tag=8;row.animation_frame=2;row.animation_blend_known=true;
    row.animation_blend={0x3f400000u,0x3e800000u,0,0};row.entry[14]=0x12345678u;
    capture.record(row,video,9);require(capture.rows.empty(),"Inactive census retains no draw data");
    capture.active=true;capture.record(row,video,9);
    require(capture.banks.size()==1&&capture.banks[0].video_crc==0xcbf43926u,"Census source checksum matches the standard CRC32 oracle");
    require(capture.rows[0].world==row.world,"Census preserves signed-zero and NaN matrix payload bits");
    for(std::size_t i=1;i<dc::Capture::MaxRows+2;++i)capture.record(row,video,9);
    require(capture.rows.size()==dc::Capture::MaxRows&&capture.dropped==2&&capture.attempted==dc::Capture::MaxRows+2,
        "Census reports bounded overflow without reallocating or claiming completeness");
    if constexpr(platform::gameplay_diag::Built){
        const char* path="draw-workload-census-test.json";
        require(dc::request(path),"Census arms a single requested frame");
        {const dc::FrameScope menu(1,32,true);require(!dc::active()&&dc::requested,"Menus retain an armed gameplay census");}
        {const dc::FrameScope parallel(2,16,false);require(!dc::active()&&dc::requested,"Parallel traversal does not race or silently alter census scheduling");}
        {const dc::FrameScope frame(3,16,true);
            require(dc::active()&&!dc::request(path),"Active census rejects another request");
            dc::current->surface_proof=true;
            require(dc::begin_flush(true)==1&&dc::begin_flush(true)==2,"Census identifies separate flush boundaries");
            const auto captured=dc::record(row,video,9,true);
            dc::SurfaceState surface{};surface.row=captured;surface.pixel_constants[7][0]=0x7fc01234u;
            surface.vertex_constants[17][2]=0x80000000u;surface.vertex_tokens={0xfffe0101u,0xffffu};
            dc::surface_record(std::move(surface));
            {const dc::FrameScope nested(4,16,true);require(dc::active(),"Nested render passes do not close the owner census");}
            dc::record(row,video,9,false);
        }
        require(!dc::active()&&!dc::current,"Completed census releases capture storage");
        std::ifstream input(path);const std::string text((std::istreambuf_iterator<char>(input)),std::istreambuf_iterator<char>());
        require(text.find("\"worker_transition\":true")!=std::string::npos&&text.find("cbf43926")!=std::string::npos,
            "Census file reports source identity and an unsupported worker transition");
        require(text.find("OutRun PMT draw census v2")!=std::string::npos&&text.find("\"flushes\":2")!=std::string::npos&&
                text.find("\"queue_tag\":8")!=std::string::npos&&text.find("305419896]")!=std::string::npos&&
                text.find("\"animation_blend_known\":true")!=std::string::npos&&text.find("\"checksum_ms\":")!=std::string::npos,
            "Buffered census retains queue, entry, animation and phase metadata");
        require(text.find("OutRun surface state proof v1")!=std::string::npos&&text.find("2143294004")!=std::string::npos&&
                text.find("2147483648")!=std::string::npos&&text.find("\"vertex_tokens\":[4294836481,65535]")!=std::string::npos,
                "Optional surface proof preserves raw NaN/signed-zero constants and exact bytecode words");
        input.close();require(std::remove(path)==0,"Census test removes its generated output");
    }else require(!dc::request("unused-census.json")&&!dc::current,"Non-diagnostic builds cannot arm capture storage");
}
void check_shadow_math(){
    const auto precision=driving::x87_precision();driving::x87_precision()=driving::X87Precision::Single24;
    std::uint32_t seed=0x16f09u;
    auto random=[&](){seed=seed*1664525u+1013904223u;return (float(int(seed&65535u)-32768)/32768.f);};
    for(unsigned i=0;i<50000;++i){
        float normal[]{random(),random(),random()},light[]{random()*25.f,random()*25.f,random()*25.f};
        if(i&1u)normal[2]=-((normal[0]*light[0]+normal[1]*light[1])/(light[2]?light[2]:1.f));
        require(platform::shadow_face_lit(normal,light,true)==platform::shadow_face_lit(normal,light,false),
            "Native shadow face classification matches x87, including grazing light");
        const float a=random()*50.f,b=random()*25.f;
        const auto native=platform::shadow_extrude(a,b,true),reference=platform::shadow_extrude(a,b,false);
        require(std::memcmp(&native,&reference,4)==0,"Native shadow extrusion matches x87 bits");
    }
    for(const std::uint32_t bits:{0u,0x80000000u,1u,0x007fffffu,0x00800000u,0x7f800000u,0xff800000u,0x7fc00000u}){
        float value;std::memcpy(&value,&bits,4);const float normal[]{value,1.f,-1.f},light[]{1.f,1.f,1.f};
        require(platform::shadow_face_lit(normal,light,true)==platform::shadow_face_lit(normal,light,false),"Exceptional shadow inputs retain x87 classification");
    }
    driving::x87_precision()=precision;
}
class ShadowRecordingDevice:public platform::PcSoftD3D9Device {
public:
    using PcSoftD3D9Device::PcSoftD3D9Device;
    unsigned resource_fences{};
    void diagnostic_drain()override{++resource_fences;}
    std::map<std::uint32_t,unsigned> source_locks;
    std::uint8_t* lock(std::uint32_t buffer,std::uint32_t offset,std::uint32_t size,std::uint32_t flags)override{
        auto* data=PcSoftD3D9Device::lock(buffer,offset,size,flags);
        if(data)++source_locks[buffer];
        return data;
    }
    void unlock(std::uint32_t buffer)override{
        require(source_locks[buffer]!=0,"Buffer Unlock has a matching successful Lock");
        PcSoftD3D9Device::unlock(buffer);--source_locks[buffer];
    }
    bool source_reads_closed()const{
        return std::all_of(source_locks.begin(),source_locks.end(),[](const auto& pair){return pair.second==0;});
    }
    bool record{},two_sided{},record_volume{};std::vector<char> shadow_passes;
    std::vector<std::array<float,3>> volume;
    bool two_sided_stencil_supported()const override{return two_sided;}
    void draw_primitive_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride)override{
        if(record_volume&&stride==12&&type==4){
            const auto* p=static_cast<const std::array<float,3>*>(data);volume.assign(p,p+count*3);
        }
        if(record){
            shadow_passes.push_back(fvf()==0x44?'D':'V');
            if(fvf()==0x44)require(get_render_state(0x37)==2,"Articulated shadow resolve clears its winding counter");
            else{
                require(get_render_state(55)==1,"Traffic volume preserves stencil on depth pass after every preceding part");
                if(two_sided)require(get_render_state(185)==1&&get_render_state(54)==7&&get_render_state(187)==8,
                    "Single-pass traffic volumes retain opposite wrapping z-fail operations");
            }
        }
        PcSoftD3D9Device::draw_primitive_up(type,count,data,stride);
    }
};
void check_traffic_volume_closure(platform::PcSceneRenderer& scene,ShadowRecordingDevice& device){
    using Point=std::array<float,3>;using Edge=std::pair<Point,Point>;
    const auto saved=scene.environment().lights_899b98;
    driving::Bytes lights(scene.environment().lights_899b98.data(),scene.environment().lights_899b98.size());
    device.count_only=true;device.record_volume=true;scene.shadow_draw_enabled=true;
    const unsigned models[]{0xb,0x29,0x65,0x83,0xa1,0xbf,0xdd,0xfa,0x47,0x123,0x124,0x15c,0x15d,0x196,0x197};
    for(const auto id:models)for(const float x:{-.65f,.35f}){
        lights.putf(0xa0+0x44,x);lights.putf(0xa0+0x48,-.7f);lights.putf(0xa0+0x4c,.4f);
        device.volume.clear();scene.draw_traffic_shadow(0xe0000u|id,95);
        require(device.source_reads_closed(),"Traffic silhouettes release every source buffer read");
        if(const auto* directory=std::getenv("OR2_SHADOW_VOLUME_DUMP")){
            const auto path=std::string(directory)+"/"+std::to_string(id)+(x<0?"-left":"-right")+".bin";
            std::ofstream(path,std::ios::binary).write(reinterpret_cast<const char*>(device.volume.data()),std::streamsize(device.volume.size()*sizeof(Point)));
        }
        require(!device.volume.empty(),"Retail traffic caster generates a volume");
        std::map<Edge,int> winding;
        for(std::size_t i=0;i<device.volume.size();i+=3){
            const auto& a=device.volume[i];const auto& b=device.volume[i+1];const auto& c=device.volume[i+2];
            if(a==b||b==c||c==a)continue;
            for(unsigned k=0;k<3;++k){auto p=device.volume[i+k],q=device.volume[i+(k+1)%3];
                if(p<q)++winding[{p,q}];else --winding[{q,p}];
            }
        }
        unsigned open=0;for(const auto& [edge,balance]:winding)if(balance)++open;
        std::printf("Traffic caster %x: %zu triangles, %u unbalanced volume edges\n",id,device.volume.size()/3,open);
        require(open==0,"Every traffic caster, including bus and tanker, forms a closed oriented z-fail volume");
    }
    require(scene.shadow_failures==0,"Traffic caster closure has no renderer fault");
    scene.environment().lights_899b98=saved;device.count_only=false;device.record_volume=false;scene.shadow_draw_enabled=false;
}
void check_articulated_shadow(platform::PcSceneRenderer& scene,ShadowRecordingDevice& device,std::uint32_t model){
    const char* crop=std::getenv("OR2_TRAFFIC_SHADOW_CROP_OFF");
    const std::string previous=crop?crop:"";
    auto set_crop=[](const char* value){
#ifdef _WIN32
        _putenv_s("OR2_TRAFFIC_SHADOW_CROP_OFF",value);
#else
        if(*value)setenv("OR2_TRAFFIC_SHADOW_CROP_OFF",value,1);else unsetenv("OR2_TRAFFIC_SHADOW_CROP_OFF");
#endif
    };
    set_crop("1"); // Observe stencil ordering independently of camera clipping.
    scene.shadow_draw_enabled=true;device.count_only=true;device.record=true;
    scene.draw_traffic_shadow(model,0x5f,1);
    require(device.source_reads_closed(),"Articulated volume releases its source buffer reads");
    require(device.shadow_passes==std::vector<char>({'V','V'}),"Cab volume waits for trailer before darkening");
    scene.draw_traffic_shadow(model,0x5f,2);
    require(device.shadow_passes==std::vector<char>({'V','V','V','V','D','D'}),"Cab and trailer enter the same stencil union before resolving");
    device.shadow_passes.clear();
    scene.draw_traffic_shadow(model,0x5f);
    require(device.shadow_passes==std::vector<char>({'V','V','D'}),"Next vehicle resolves independently of articulated owner");
    device.shadow_passes.clear();
    scene.draw_traffic_shadow(model,0x5f,1);
    scene.draw_traffic_shadow(0xffffffffu,0x5f,2);
    require(device.shadow_passes==std::vector<char>({'V','V','D'}),"Missing trailer bank still resolves the cab and clears stencil");
    require(scene.shadow_failures==0,"Articulated stencil grouping has no renderer fault");
    device.shadow_passes.clear();device.two_sided=true;
    scene.draw_traffic_shadow(model,0x5f,1);scene.draw_traffic_shadow(model,0x5f,2);
    require(device.shadow_passes==std::vector<char>({'V','V','D','D'}),"Single-pass cab and trailer retain one shared stencil union");
    require(device.get_render_state(185)==0,"Two-sided stencil is disabled after a traffic volume");
    if(const char* count=std::getenv("OR2_BENCH_TRAFFIC_SHADOWS")){
        device.record=false;
        const auto draws=std::max(1,std::atoi(count));const auto start=std::chrono::steady_clock::now();
        for(int i=0;i<draws;++i)scene.draw_traffic_shadow(model,0x5f);
        const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        std::printf("Traffic shadow CPU preparation: %d draws, %.3f ms (%.3f us/draw)\n",draws,ms,ms*1000/draws);
        require(scene.shadow_failures==0,"Repeated traffic shadows retain valid mappings");
    }
    device.record=false;device.count_only=false;scene.shadow_draw_enabled=false;
    set_crop(previous.c_str());
}
void check_async_model_lighting(){
    namespace en=enhancements;
    const bool saved=en::tweak_on(en::Tweak::ArcadeModels),synchronous=platform::retail_asset_background_synchronous();
    en::set_tweak(en::Tweak::ArcadeModels,false);en::set_tweak(en::Tweak::XboxLighting,true);
    platform::retail_asset_set_background_synchronous(false);
    {
        platform::PcSoftD3D9Device device(32,24);device.count_only=true;
        platform::PcSceneRenderer scene(device);driving::PcEventControlState events{};
        scene.model_generation_=en::arcade_models_generation();
        scene.bank_reread=[](unsigned,std::string&,std::vector<std::uint8_t>&){return false;};
        scene.model_files=[]{return std::vector<platform::RetailModelFile>(1);};
        scene.render_frame(events,16);
        for(const bool target:{true,false,true,false}){
            std::promise<void> release;const auto gate=release.get_future().share();bool worker_requested=false;
            scene.model_file_read=[&,gate,target](auto&){worker_requested=en::tweak_on(en::Tweak::ArcadeModels)==target;gate.wait();};
            en::set_tweak(en::Tweak::ArcadeModels,target);en::arcade_models_changed();
            require(en::rendering_arcade_models()!=target,"A menu request cannot flash the new profile before frame preparation");
            scene.render_frame(events,16);
            require(en::rendering_arcade_models()!=target,"Pending models retain the resident lighting/glow/fog profile");
            require(en::tweak_on(en::Tweak::XboxLighting)==target,"Pending PC materials retain their Xbox lighting preference");
            release.set_value();const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(2);
            while(!scene.model_switch_->done){
                require(std::chrono::steady_clock::now()<deadline,"Background fixture finishes promptly");std::this_thread::yield();
            }
            require(worker_requested,"Background conversion reads the requested asset family");
            scene.render_frame(events,16);
            require(en::rendering_arcade_models()==target,"Lighting changes on the model commit frame");
            require(en::tweak_on(en::Tweak::XboxLighting)!=target,"Committed models select the matching effective Xbox lighting");
        }
    }
    platform::retail_asset_set_background_synchronous(synchronous);en::set_tweak(en::Tweak::ArcadeModels,saved);
    en::set_tweak(en::Tweak::XboxLighting,en::tweak_default(en::Tweak::XboxLighting));
}
// Follow the real START service into SCN_ENV and a display-only frame. The
// original 4518A0/4518C0 store to all three record headers, not an unrelated flag.
void check_start_fog_lifecycle(){
    auto runtime=std::make_unique<platform::NativeRuntimeContext>();
    auto& start=runtime->start_mode;
    platform::PcSoftD3D9Device device(32,24);
    platform::PcSceneRenderer scene(device);
    scene.bind_course_environment(&start.scene_owner_environment,&start.scene_owner_course_world,
                                  &start.environment_flags_7d28b0,&start.environment_phase_7d28c8,&start.fog_enabled_7d3a10);
    driving::PcEventControlState events{};
    require(scene.invoke(0x449fc0u,0,386,13,0),"Fog lifecycle SCN_ENV init");
    driving::Bytes fog(scene.environment().fog_7d3a10.data(),0x54);
    for(unsigned layer=0;layer<3;++layer){
        fog.put32(layer*0x1c+4,2);fog.putf(layer*0x1c+16,.0004f);
        fog.put32(layer*0x1c+20,0x00faf8f4u);
    }
    for(unsigned race=0;race<2;++race){
        std::uint32_t result=0;
        require(platform::native_start_owned_call(*runtime,0x4518a0u,nullptr,0,result)&&result==1,
                "START enables fog through the owned original service");
        scene.render_frame(events,16);
        for(unsigned layer=0;layer<3;++layer)
            require(fog.u32(layer*0x1c)==1,"START fog enable reaches all displayed layers");
        // Mode 4 takes the original 44A890 fog-off branch. A subsequent
        // display must not restore stale START flags over the callback's writes.
        require(scene.invoke(0x44a890u,0,386,4,0),"SCN_ENV fog-off mode callback");
        scene.render_frame(events,4);
        for(unsigned layer=0;layer<3;++layer){
            require(fog.u32(layer*0x1c)==0,"Fog-off callback persists into the display");
            require(fog.u32(layer*0x1c+20)==0x00faf8f4u,"Enable changes preserve loaded fog colors");
        }
    }
    std::uint32_t result=0;
    require(platform::native_start_owned_call(*runtime,0x4518a0u,nullptr,0,result),"Enable before frontend return");
    scene.render_frame(events,16);
    require(platform::native_start_owned_call(*runtime,0x4518c0u,nullptr,0,result)&&result==0,
            "Frontend return owns the original fog disable service");
    scene.render_frame(events,32);
    for(unsigned layer=0;layer<3;++layer)
        require(fog.u32(layer*0x1c)==0,"Frontend return disables every displayed layer");
}
// Compare every root mode's binding behavior with the mode table read from
// the owned original image. This is state-routing coverage, not gameplay coverage.
void check_environment_mode_bindings(){
    auto runtime=std::make_unique<platform::NativeRuntimeContext>();auto& start=runtime->start_mode;
    platform::PcSoftD3D9Device device(32,24);platform::PcSceneRenderer scene(device);
    scene.bind_course_environment(&start.scene_owner_environment,&start.scene_owner_course_world,
        &start.environment_flags_7d28b0,&start.environment_phase_7d28c8,&start.fog_enabled_7d3a10);
    std::array<std::uint8_t,0x1000> car{};std::array<std::uint8_t,0x400> camera{};
    scene.vehicle_camera=[&](driving::Bytes& v,driving::Bytes& c){
        v=driving::Bytes(car.data(),car.size());c=driving::Bytes(camera.data(),camera.size());return true;};
    scene.timer_49b2d0=[](){return 0u;};scene.demo_round_49eed0=[](){return 0u;};
    driving::PcEventControlState events{};
    const auto* gates=platform::exe_image_bytes(0x44a910u,34);
    for(std::uint32_t mode=0;mode<=40;++mode){
        require(scene.invoke(0x449fc0u,0,386,mode,0),"Environment init for mode routing");
        require(start.environment_phase_7d28c8==3,"Scene init publishes the shared environment phase");
        for(auto flag:start.environment_flags_7d28b0)require(flag==1,"Scene init publishes all six progression flags");
        std::uint32_t result=0;
        require(platform::native_start_owned_call(*runtime,0x4518a0u,nullptr,0,result),"Enable for root-mode routing");
        require(scene.invoke(0x44a890u,0,386,mode,0),"Root-mode environment callback owned");
        require(scene.environment_unanswered==0,"Root-mode callback has no missing input");
        const bool enabled=mode>=3&&mode<=36&&gates[mode-3]!=3;
        for(auto flag:start.fog_enabled_7d3a10)require(flag==unsigned(enabled),"Shared fog follows original root-mode gate");
        // Photo and display-only frames must consume the same live state.
        scene.render_photo_pass(events,mode);
        driving::Bytes fog(scene.environment().fog_7d3a10.data(),0x54);
        for(unsigned layer=0;layer<3;++layer)require(fog.u32(layer*0x1c)==unsigned(enabled),"Photo pass preserves routed fog state");
    }
    scene.demo_round_49eed0=[](){return 1u;};std::uint32_t result=0;
    require(platform::native_start_owned_call(*runtime,0x4518a0u,nullptr,0,result),"Enable before demo-round gate");
    require(scene.invoke(0x44a890u,0,386,3,0),"Original demo-round fog-off branch");
    for(auto flag:start.fog_enabled_7d3a10)require(flag==0,"Demo-round gate clears shared fog enables");
}
void check_shadow_lifecycle(platform::PcSceneRenderer& scene,ShadowRecordingDevice& device){
    std::vector<std::uint8_t> car(0x10f0);
    driving::Bytes cb(car.data(),car.size());cb.put8(0x11,0); // F50
    for(unsigned cycle=0;cycle<3;++cycle){
        require(scene.shadow_alloc(cb),"F50 shadow allocation");
        require(device.source_reads_closed(),"Player shadow allocation releases every source buffer read");
        for(const unsigned slot:{0u,8u})
            require(cb.u32(0x2bc+slot)!=0&&cb.u32(0x2b8+slot)==cb.u32(0x2bc+slot)+0xa0,
                    "Both real F50 shadow owners are present");
        require(scene.shadow_free(cb),"Shadow release also accepts absent model data");
        for(const unsigned slot:{0u,8u})
            require(cb.u32(0x2b8+slot)==0&&cb.u32(0x2bc+slot)==0,
                    "440CD0 clears caller-held shadow handles");
    }
    require(scene.shadow_failures==0,"Repeated shadow lifetimes have no port fault");
}
}
int main(int argc,char** argv){
    if(argc>1&&std::strcmp(argv[1],"--extra-reflection")==0){
        if(!platform::exe_image_loaded())return 1;
        check_extra_car_reflection();
        std::printf("extra car reflection: %u checks passed\n",checks);return 0;
    }
    if(std::getenv("OR2_TEST_MATERIAL_FAST")){
        platform::g_render_cpu_colour_fast=true;platform::g_render_cpu_program_fast=true;platform::g_render_cpu_layers_fast=true;platform::g_render_cpu_shape_fast=true;platform::g_render_prepared_fast=true;
    }
    check_shadow_math();
    check_draw_census();
    // The renderer's data comes from the player's EXE image (OR2_EXE, system/exe_image.hpp).
    if(!outrun::platform::exe_image_loaded()){std::fprintf(stderr,"FAIL: needs the EXE image: set OR2_EXE to OR2006C2C.EXE or OR2006C2C.cache\n");return 1;}
    check_extra_car_reflection();
    check_shader_constant_liveness();
    check_course_effects_isolation();
    check_start_fog_lifecycle();
    check_async_model_lighting();
    check_environment_mode_bindings();
    platform::PcSoftD3D9Device device(640,480);
    platform::PcSceneRenderer r(device);
    driving::PcEventControlState events{};
    events.slots[386].flags=2;events.slots[386].event_id=386;
    events.slots[396].flags=2;events.slots[396].event_id=396;events.slots[396].display_scene=0x1e0;events.slots[396].disp_callback=0x405830;
    events.slots[398].flags=2;events.slots[398].event_id=398;events.slots[398].display_scene=0x20;events.slots[398].disp_callback=0x428170;
    require(!r.invoke(0x12345678u,0,1,0x20,0),"foreign callbacks are not owned");
    require(r.invoke(0x449fc0u,0,386,0x20,0)&&r.environment_inits==1,"SCN_ENV init owned");
    driving::Bytes lights(r.environment().lights_899b98.data(),0x960);
    require(lights.u32(0)==1&&lights.u32(4)==3&&lights.u32(0x140)==1&&lights.u32(0x144)==3,"407940 sun defaults");
    require(lights.u32(0x1e0)==0&&lights.u32(0x1e4)==1&&lights.u32(0x5a0)==0,"407940 local lights disabled");
    require(r.environment().phase_7d28c8==3,"449FC0 phase 3");
    // Control without the shared car: reported, nothing guessed.
    require(r.invoke(0x44a890u,0,386,0x20,0)&&r.environment_unanswered==1&&r.environment_controls==0,"44A8DF needs the car");
    std::vector<std::uint8_t> car(0x1000),camera(0x400);
    r.vehicle_camera=[&](driving::Bytes& v,driving::Bytes& c){v=driving::Bytes(car.data(),car.size());c=driving::Bytes(camera.data(),camera.size());return true;};
    require(r.invoke(0x44a890u,0,386,0x20,0)&&r.environment_controls==1,"44A8DF over absent lists");
    const float px=lights.f32(0x140+0x38);
    require(px!=0.f||lights.f32(0x140+0x44)==0.f,"408310 sun position from its direction");
    // Mode 3 needs the 49EED0 demo round: reported while unbound.
    const auto before=r.environment_unanswered;
    require(r.invoke(0x44a890u,0,386,3,0)&&r.environment_unanswered==before+1,"49EED0 gate reported");
    // A display-only camera update at 120 Hz must retain the projection's
    // culling planes. Reproduce the rate toggle without FSR or GPU resources.
    r.set_events(&events);
    require(r.invoke(0x484ee0,0,385,32,0),"CAMERA init for high-rate display");
    enhancements::set_display_rate(120);
    enhancements::display_before_tick();
    require(r.invoke(0x485fe0,0,385,32,0)&&r.camera_unanswered==0,"CAMERA tick at 120 Hz");
    const auto frustum=r.render_view().frustum_95bf40;
    const auto planes=r.render_view().planes_95bf58;
    require(frustum[4]>0&&frustum[5]>frustum[4],"Tick supplies a real visible depth range");
    for(unsigned frame=0;frame<6;++frame){
        enhancements::display_after_ticks(float(frame%2)*.5f,frame==0?1:0);
        require(r.render_view().frustum_95bf40==frustum&&r.render_view().planes_95bf58==planes,
                "120 Hz replay retains the tick's culling projection");
    }
    enhancements::set_display_rate(60);
    require(r.render_view().frustum_95bf40==frustum,"120 to 60 preserves visibility");
    // One frame.
    device.clear(0xff000000u,1.f);
    r.render_frame(events,0x20);
    require(r.frames==1&&device.errors.empty(),"frame rendered without device errors");
    require(r.alpha_flushes>=4,"EXEC_DRAW flushes on layers 5..8");
    require(r.unported_displays.count(0x428170)==1,"SPRANI display reported as unported");
    require(r.unported_leaves.count(0x414340)&&r.unported_leaves.count(0x42d710),"layer-0 and 42D710 leaves reported");
    // 40EC70 cleared the back buffer with 89BD5C (0 here): opaque black.
    const auto& rgba=device.rgba();
    require(rgba[0]==0&&rgba[3]==0,"448DB0 clear through the D3D9 form");
    // 7D2614 is a freeze gate, not a device-ready latch. Vertex animations
    // such as bird wings must advance once per game tick, and stop in pause.
    auto clock=r.globals().animation().clock;
    require(clock>0,"Vertex animation clock runs on the native renderer");
    enhancements::set_display_rate(120);enhancements::display_before_tick();
    enhancements::display_after_ticks(.25f,1);r.render_frame(events,0x20);
    require(r.globals().animation().clock==++clock,"Tick advances vertex animation once");
    enhancements::display_after_ticks(.75f,0);r.render_frame(events,0x20);
    require(r.globals().animation().clock==clock,"Extra 120 Hz image does not advance vertex animation");
    // The pause (440930: 43F9D0(1), 429810(1), 449040(1)) freezes through [7D2614], set with [780248].
    r.pause_780248=1;r.frame().device_ready_7d2614=1;enhancements::display_after_ticks(.25f,1);r.render_frame(events,0x20);
    require(r.globals().animation().clock==clock,"Pause freezes vertex animation despite menu ticks");
    r.pause_780248=0;r.frame().device_ready_7d2614=0;enhancements::display_after_ticks(.75f,1);r.render_frame(events,0x20);
    require(r.globals().animation().clock==++clock,"Resume advances vertex animation again");
    // 449050 / 449220 test [7D2614] only: [780248] alone (no 449040) does not stop 40ED60.
    r.pause_780248=1;enhancements::display_after_ticks(.25f,1);r.render_frame(events,0x20);
    require(r.globals().animation().clock==++clock,"43F9C0 alone does not gate 449050 40ED60");
    r.render_photo_pass(events,0x20);
    require(r.globals().animation().clock==++clock,"43F9C0 alone does not gate 449220 40ED60");
    r.pause_780248=0;
    // The photo request (507950: 449040(1) with the shot, no pause) freezes 449220 and 449050.
    r.frame().device_ready_7d2614=1;enhancements::display_after_ticks(.25f,1);r.render_frame(events,0x20);r.render_photo_pass(events,0x20);
    require(r.globals().animation().clock==clock,"Photo freeze gate stops 40ED60 in 449050 and 449220");
    r.frame().device_ready_7d2614=0;
    r.frame().device_ready_7d2614=1;r.render_frame(events,0x20);
    require(r.globals().animation().clock==clock,"Explicit original freeze gate remains effective");
    r.frame().device_ready_7d2614=0;enhancements::set_display_rate(60);
    if(argc>1){
        // Retail F50 through the owner: banks, CAMERA 385 init/control, event 8
        // display 49F500 -> 46C140 at layer 8.
        platform::RetailAssetStore store;std::string error;
        require(platform::retail_asset_store_open(store,argv[1],&error),"retail root");
        std::vector<std::uint8_t> colour,f50;
        require(platform::retail_asset_read_relative_inflated(store,"COMMON/obj_pc_color_pmt.sz",colour,128u<<20,&error),"colour bank archive");
        require(platform::retail_asset_read_relative_inflated(store,platform::VehicleResourcePaths[0],f50,128u<<20,&error),"F50 archive");
        ShadowRecordingDevice dev(640,480);
        platform::PcSceneRenderer scene(dev);
        // 420E50 can return without model data before a bank is resident.
        check_shadow_lifecycle(scene,dev);
        require(scene.load_bank(0xbb,colour,error)&&scene.load_bank(platform::VehicleResourceIds[0],f50,error),"banks loaded");
        const auto before_fences=dev.resource_fences;
        const auto before_shaders=scene.flush_context().shader_cache->count;
        scene.reload_model_banks({{platform::VehicleResourceIds[0],platform::VehicleResourcePaths[0],f50}});
        require(dev.resource_fences==before_fences+1,"Cached asset-profile replacement fences queued resource consumers");
        require(scene.flush_context().shader_cache->count==before_shaders,"Unchanged resident bank does not recreate shaders at the resource fence");
        check_shadow_lifecycle(scene,dev);
        check_articulated_shadow(scene,dev,platform::VehicleResourceIds[0]<<16);
        std::vector<std::uint8_t> traffic;
        require(platform::retail_asset_read_relative_inflated(store,"Cars/obj_othcar_pmt.sz",traffic,128u<<20,&error),"traffic shadow bank archive");
        require(scene.load_bank(0xe,traffic,error),"traffic shadow bank loaded");
        check_traffic_volume_closure(scene,dev);
        // A reflection producer and a bank slot own independent references.
        const auto reflection=dev.create_cube_texture(16,1,1,21,0);
        auto* resource=scene.bank_resources(platform::VehicleResourceIds[0]);
        auto slots=resource->view();
        require(slots.u32(8)>0,"car bank has texture slots");
        const auto original_texture=slots.u32(slots.u32(resource->texture_table_24));
        dev.add_ref(original_texture);
        const auto token=platform::VehicleResourceIds[0]<<16;
        require(scene.texture_swap_406630(token,reflection)&&scene.texture_swap_406630(token,reflection),"repeated reflection assignment");
        unsigned rw=0,rh=0;
        require(dev.texture_level_size(reflection,0,rw,rh)&&rw==16,"same-handle swap does not delete producer");
        require(scene.texture_swap_406630(token,0),"reflection slot clears");
        require(dev.texture_level_size(reflection,0,rw,rh),"clearing slot retains producer");
        dev.release(reflection);require(!dev.texture_level_size(reflection,0,rw,rh),"last reflection reference releases");
        require(scene.texture_swap_406630(token,original_texture),"restore car texture after ownership regression");
        dev.release(original_texture);
        std::vector<std::uint8_t> carv(0x10f0),cam(0x400),body(0x800);
        driving::Bytes cb(carv.data(),carv.size());
        cb.put8(0x11,0);cb.put8(0x12,0);cb.put32(4,0x4081u);cb.putf(0x58,1.f);cb.put32(0x5c,1);cb.putf(0xb68,1.f);
        for(unsigned k=0;k<16;++k){cb.putf(0xf0+k*4,(k%5u)==0u?1.f:0.f);cb.putf(0xb0+k*4,(k%5u)==0u?1.f:0.f);}
        const auto start=platform::vehicle_preview_start_position(0,0);
        cb.putf(0x14,start.x);cb.putf(0x18,start.y);cb.putf(0x1c,start.z);
        cb.putf(0xb0+0x30,start.x);cb.putf(0xb0+0x34,start.y);cb.putf(0xb0+0x38,start.z);
        scene.vehicle_camera=[&](driving::Bytes& v,driving::Bytes& c){v=cb;c=driving::Bytes(cam.data(),cam.size());return true;};
        scene.body_view=[&](driving::Bytes& b){b=driving::Bytes(body.data(),body.size());return true;};
        driving::PcEventControlState ev{};
        ev.slots[8].flags=2;ev.slots[8].event_id=8;ev.slots[8].display_scene=0x100;ev.slots[8].disp_callback=0x49f500;
        ev.slots[385].flags=2;ev.slots[385].event_id=385;
        ev.slots[386].flags=2;ev.slots[386].event_id=386;
        ev.slots[396].flags=2;ev.slots[396].event_id=396;ev.slots[396].display_scene=0x1e0;ev.slots[396].disp_callback=0x405830;
        scene.set_events(&ev);
        require(scene.invoke(0x449fc0,0,386,0x20,0)&&scene.invoke(0x44a890,0,386,0x20,0),"SCN_ENV");
        require(scene.invoke(0x484ee0,0,385,0x20,0)&&scene.camera_inits==1,"CAMERA init");
        require(scene.invoke(0x485fe0,0,385,0x20,0)&&scene.camera_controls==1&&scene.camera_unanswered==0,"CAMERA control (mode 32)");
        scene.render_frame(ev,0x20);
        require(scene.car_displays==1&&scene.unported_displays.count(0x49f500)==0,"car displayed through 46C140");
        require(dev.triangles_drawn>1000&&dev.pixels_shaded>1000&&dev.errors.empty(),"car pixels drawn");
        // The load-time geometry plan must emit exactly the old renderer's pixels.
        // Shader records remain live even though primitive/range decoding is cached.
        require(!resource->prepared_objects.empty(),"Retail car prepares geometry at load time");
        auto prepared=std::move(resource->prepared_objects);
        resource->prepared_objects.clear();
        scene.render_frame(ev,0x20);
        const auto decoded_pixels=dev.rgba();
        resource->prepared_objects=std::move(prepared);
        scene.render_frame(ev,0x20);
        require(dev.rgba()==decoded_pixels&&dev.errors.empty(),"Prepared geometry is pixel-identical to direct PMT decoding");
        const auto old_lazy=platform::g_object_constants_lazy;
        platform::g_object_constants_lazy=false;scene.render_frame(ev,0x20);
        const auto eager_pixels=dev.rgba();const auto eager_constants=dev.vs_constants;
        const auto eager_transform=scene.globals().transform();
        platform::g_object_constants_lazy=true;scene.render_frame(ev,0x20);
        require(dev.rgba()==eager_pixels,"Shader liveness preserves owned car rendering");
        require(!std::memcmp(eager_constants.data(),dev.vs_constants.data(),sizeof eager_constants),"Flush end preserves every original vertex constant");
        require(!std::memcmp(&eager_transform,&scene.globals().transform(),sizeof eager_transform),"Shader liveness leaves original CPU transform state exact");
        require(platform::g_object_constants_requested>0&&platform::g_object_constants_computed<=platform::g_object_constants_requested,"Liveness exercises actual object constants without extra calculations");
        platform::g_object_constants_lazy=old_lazy;
        if(const auto* count=std::getenv("OR2_BENCH_GEOMETRY")){
            dev.count_only=true;const auto n=std::max(1,std::atoi(count));
            auto bench=[&](){const auto start=std::chrono::steady_clock::now();for(int i=0;i<n;++i)scene.render_frame(ev,0x20);
                return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/n;};
            bench();const auto cached=bench();prepared=std::move(resource->prepared_objects);resource->prepared_objects.clear();
            bench();const auto decoded=bench();resource->prepared_objects=std::move(prepared);dev.count_only=false;
            std::printf("Retail car CPU/frame (%d frames): decoded %.4f ms, prepared %.4f ms\n",n,decoded,cached);
        }
        // Keep the real car visible on interpolated display-only frames.
        enhancements::set_display_rate(120);enhancements::display_before_tick();
        require(scene.invoke(0x485fe0,0,385,0x20,0),"Retail camera tick registers replay");
        for(unsigned frame=0;frame<6;++frame){
            enhancements::display_after_ticks(float(frame%2)*.5f,frame==0?1:0);
            const auto triangles=dev.triangles_drawn,pixels=dev.pixels_shaded;
            scene.render_frame(ev,0x20);
            require(dev.triangles_drawn-triangles>1000&&dev.pixels_shaded-pixels>1000&&dev.errors.empty(),
                    "Retail car remains visible at 120 Hz without FSR");
        }
        enhancements::set_display_rate(60);
        if(const char* path=std::getenv("OR2_TEST_BLOCK_CORPUS")){
            std::ofstream output(path,std::ios::binary);require(bool(output),"Open owned combiner corpus output");
            unsigned blocks=0;
            for(const auto& entry:scene.globals().ps_blocks)if(entry.valid){
                output.write(reinterpret_cast<const char*>(entry.block.data()),entry.block.size());++blocks;
            }
            require(bool(output)&&blocks>0,"Write real renderer combiner blocks");
            std::printf("Owned combiner corpus: %u complete blocks\n",blocks);
        }
        if(argc>2)require(dev.write_png(argv[2]),"png");
        std::printf("pc_scene_renderer retail: triangles %llu pixels %llu\n",(unsigned long long)dev.triangles_drawn,(unsigned long long)dev.pixels_shaded);
    }
#if OR2_GAMEPLAY_DIAGNOSTICS
    {
        namespace gd=platform::gameplay_diag;
        platform::PcSoftD3D9Device diagnostic_device(32,24);
        platform::PcSceneRenderer diagnostic_scene(diagnostic_device);driving::PcEventControlState diagnostic_events{};
        bool final_ui=false;
        diagnostic_scene.leaf_hook=[&](std::uint32_t pc,std::uint32_t layer){final_ui=pc==0x42d710u&&layer==0x15u;return true;};
        gd::preset(3);gd::frame_begin(16,1000);diagnostic_scene.render_frame(diagnostic_events,16);
        require(final_ui,"Minimal scene retains the final UI flush for a recoverable debug inspector");
        gd::preset(0);gd::frame_begin(32,2000);
    }
#endif
    std::printf("pc_scene_renderer: %u checks passed\n",checks);
    return 0;
}
