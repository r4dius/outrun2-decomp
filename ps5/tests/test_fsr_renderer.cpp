#include "render/vulkan/vk_d3d9.hpp"
#include "system/exe_image.hpp"
#include "enhancements/fsr_motion.hpp"
#include "enhancements/hud_widescreen.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <stdexcept>
using namespace outrun::render;
using namespace outrun::platform;
using namespace outrun::platform::d3d9;
using namespace outrun::enhancements;
static unsigned checks;
static std::vector<std::uint8_t> traced_readback(vulkan::Context& context,const vulkan::Texture& texture){
    auto bytes=context.readback(texture);
    static std::FILE* trace=[](){const auto* path=std::getenv("OR2_FSR_PIXEL_TRACE");return path?std::fopen(path,"wb"):nullptr;}();
    if(trace){const std::uint64_t size=bytes.size();std::fwrite(&size,sizeof size,1,trace);std::fwrite(bytes.data(),1,bytes.size(),trace);std::fflush(trace);}
    return bytes;
}
static void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
static float scalar(const std::vector<std::uint8_t>& bytes,std::size_t at){float v;std::memcpy(&v,bytes.data()+at*4,4);return v;}
#include "fsr4_dot.inc"
int main(int argc,char** argv){try{
    if(argc==3&&std::strcmp(argv[1],"--dot")==0)return test_fsr4_dot(argv[2]);
    const bool generation=argc>1&&(std::strcmp(argv[1],"--framegen")==0||std::strcmp(argv[1],"--framegen-fsr4")==0);
    const bool fsr4=argc>1&&(std::strcmp(argv[1],"--fsr4")==0||std::strcmp(argv[1],"--framegen-fsr4")==0);
    const auto version=fsr4?FsrVersion::Fsr4Int8:FsrVersion::Fsr31;
    if(!outrun::platform::exe_image_autoload()){std::puts("Set OR2_EXE to the supported user EXE/cache for recovered game shader tests");return 77;}
    vulkan::Context context(128,96,false);
    VulkanD3D9Device gpu(context,64,48,false);gpu.resize_back_buffer(128,96);
    check(gpu.fsr_available(),"FSR capability advertised");
    if(fsr4)check(gpu.fsr4_available(),"FSR 4 arithmetic enabled on test device");
    FsrSettings settings{version,FsrQuality::NativeAA,false,.2f};
    check(gpu.set_fsr(settings),"Selected FSR version accepted");
    auto unsupported=settings;unsupported.version=static_cast<FsrVersion>(255);
    check(!gpu.set_fsr(unsupported),"Unknown FSR version rejected");
    gpu.set_render_state(RS_CULLMODE,CULL_NONE);gpu.set_render_state(RS_LIGHTING,0);
    gpu.set_render_state(RS_ZENABLE,1);gpu.set_render_state(RS_ZWRITEENABLE,1);
    gpu.set_render_state(RS_TEXTUREFACTOR,0xff336699);
    gpu.set_texture_stage_state(0,1,2);gpu.set_texture_stage_state(0,2,3);
    gpu.set_texture_stage_state(0,4,2);gpu.set_texture_stage_state(0,5,3);
    struct Position{float x,y,z,w;};
    Position vertices[]{{-.7f,-.7f,.5f,1},{.7f,-.7f,.5f,1},{-.7f,.7f,.5f,1},{.7f,.7f,.5f,1}};
    const std::uint16_t indices[]{0,1,2,2,1,3};
    auto vb=gpu.create_vertex_buffer(sizeof vertices,0,0,0);
    std::memcpy(gpu.lock(vb,0,sizeof vertices,0),vertices,sizeof vertices);gpu.unlock(vb);
    auto ib=gpu.create_index_buffer(sizeof indices,0,0,0);
    std::memcpy(gpu.lock(ib,0,sizeof indices,0),indices,sizeof indices);gpu.unlock(ib);
    const PcVertexElement elements[]{{0,0,3,0,0,0},{PcDeclEndStream,0,17,0,0,0}};
    auto decl=gpu.create_vertex_declaration(elements);
    const auto tokens=link_vertex_shader_40e140(8);
    auto shader=gpu.create_vertex_shader(tokens.data());check(shader!=0,"Recovered game shader created");
    for(unsigned row=0;row<4;++row){float c[4]{};c[row]=1;gpu.set_vertex_shader_constant_f(64+row,c,1);}
    const float one[]{1,1,1,1};gpu.set_vertex_shader_constant_f(0,one,1);gpu.set_vertex_shader_constant_f(8,one,1);
    gpu.set_msaa(4);gpu.set_fxaa(true); // FSR must enforce exclusivity itself.
    unsigned entry{},owner{};const float world[]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    if(generation){
#ifdef OR2_FSR_FRAMEGEN
        settings.frame_generation=true;check(gpu.set_fsr(settings),"Frame generation accepted");
        set_hud_full_width(true);
        // Motion is stored at render resolution, including upscaled modes.
        // A display-resolution shader permutation samples the wrong pixels.
        for(const auto ratio:{FsrQuality::NativeAA,FsrQuality::Quality,FsrQuality::Performance}){
        settings.quality=ratio;check(gpu.set_fsr(settings),"Generation accepts scene render scale");
        std::vector<std::uint8_t> previous;
        unsigned generated_count{};double total_midpoint_error{},total_real_error{};
        for(unsigned frame=0;frame<8;++frame){
            // Two frames can be queued: no CPU readback between recording and
            // submitting the real scene and its generated image/HUD.
            if(frame==4)gpu.set_fsr_camera(.1f,1000.f,1.f,true);
            gpu.fsr_test_previous_frame_now();gpu.begin_frame();gpu.clear(7,0xff000000,1,0);
            gpu.set_fvf(0);gpu.set_vertex_declaration(decl);gpu.set_vertex_shader(shader);
            gpu.set_stream_source(0,vb,0,sizeof(Position));gpu.set_indices(ib);
            const float shift[]{1,0,0,float(frame)*.08f};gpu.set_vertex_shader_constant_f(64,shift,1);
            const float depth_now=.5f+.02f*frame,depth_plane[]{0,0,0,depth_now};
            gpu.set_vertex_shader_constant_f(66,depth_plane,1);
            FsrOwnerScope object(&owner);fsr_queue_entry(&entry,world,1,2,3,4);
            {FsrDrawScope draw(&entry,0,0,0);gpu.draw_indexed_primitive(4,0,0,4,0,2);}
            gpu.finish_scene();
            struct Hud{float x,y,z,w;unsigned colour;};
            const Hud hud[]{{1,1,.1f,1,0xff00ff00},{8,1,.1f,1,0xff00ff00},{1,8,.1f,1,0xff00ff00},{8,8,.1f,1,0xff00ff00}};
            gpu.set_vertex_shader(0);gpu.set_fvf(0x44);gpu.set_texture_stage_state(0,2,0);gpu.set_texture_stage_state(0,5,0);
            gpu.draw_primitive_up(5,2,hud,sizeof(Hud));gpu.end_frame();context.submit();
            const auto generated=gpu.generated_texture();const auto real=traced_readback(context,gpu.back_texture());
            const auto z=traced_readback(context,gpu.fsr_test_depth());
            const auto at=std::size_t(gpu.fsr_test_depth()->height/2)*gpu.fsr_test_depth()->width+gpu.fsr_test_depth()->width/2;
            check(gpu.fsr_test_depth()->format==VK_FORMAT_R32G32_SFLOAT,"Generation retains paired depth");
            check(std::abs(scalar(z,at*2)-depth_now)<.001f,"Generation leaves current reconstruction depth unchanged");
            check(std::abs(scalar(z,at*2+1)-(frame==0||frame==4?depth_now:depth_now-.02f))<.001f,
                "Moving geometry retains true previous depth instead of current depth");
            check(bool(generated)==(frame!=0&&frame!=4),"First frame and camera cut suppress stale generated image");
            if(generated){++generated_count;const auto middle=traced_readback(context,generated);
                check(middle[(4*128+4)*4+1]>250&&middle[(4*128+4)*4]<5,"Generated frame contains crisp current HUD");
                check(middle[(48*128+64)*4+3]==255,"Generated scene is opaque");
                auto centroid=[](const std::vector<std::uint8_t>& p){double n=0,x=0;for(unsigned y=20;y<76;++y)for(unsigned i=0;i<128;++i){auto b=p[(y*128+i)*4+2];n+=b;x+=i*b;}return x/std::max(1.,n);};
                if(frame>=2&&frame!=4&&frame!=5){const double a=centroid(previous),b=centroid(real),m=centroid(middle);
                    total_midpoint_error+=std::abs(m-(a+b)*.5);total_real_error+=std::abs(b-(a+b)*.5);
                    std::printf("FG frame=%u previous=%.3f generated=%.3f real=%.3f\n",frame,a,m,b);
                }
            }
            previous=real;gpu.set_texture_stage_state(0,2,3);gpu.set_texture_stage_state(0,5,3);
        }
        check(generated_count==6,"Continuous real frames produce intermediate images");
        check(total_midpoint_error<total_real_error*.8,"Generated moving edge is closer to the true midpoint than duplicated current frame");
        }
        settings.quality=FsrQuality::NativeAA;gpu.set_fsr(settings);
        // Cars are rendered after a depth clear, with opaque material passes
        // that can disable Z writes. Their visible depth/motion must replace
        // the road metadata even though the hardware depth buffer is untouched.
        unsigned background_owner{},background_entry{},car_owner{},car_entry{};
        for(unsigned frame=0;frame<6;++frame){
            gpu.fsr_test_previous_frame_now();gpu.begin_frame();gpu.clear(7,0xff000000,1,0);
            gpu.set_fvf(0);gpu.set_vertex_declaration(decl);gpu.set_vertex_shader(shader);
            gpu.set_stream_source(0,vb,0,sizeof(Position));gpu.set_indices(ib);
            gpu.set_render_state(RS_ZWRITEENABLE,1);gpu.set_render_state(RS_ALPHABLENDENABLE,0);gpu.set_render_state(RS_TEXTUREFACTOR,0xff336699);
            const float bx[]{1,0,0,float(frame)*.1f},by[]{0,1,0,0},bz[]{0,0,1,0};
            gpu.set_vertex_shader_constant_f(64,bx,1);gpu.set_vertex_shader_constant_f(65,by,1);gpu.set_vertex_shader_constant_f(66,bz,1);
            {FsrOwnerScope object(&background_owner);fsr_queue_entry(&background_entry,world,10,20,30,40);
                FsrDrawScope draw(&background_entry,0,0,0);gpu.draw_indexed_primitive(4,0,0,4,0,2);}
            gpu.clear(6,0,1,0);gpu.set_render_state(RS_ZWRITEENABLE,0);
            // Alpha-blended materials can contain fully opaque pixels even
            // with Z writes off. Those pixels replace the visible surface too.
            gpu.set_render_state(RS_ALPHABLENDENABLE,frame>=2);
            gpu.set_render_state(RS_SRCBLEND,frame==3||frame==4?5:2);gpu.set_render_state(RS_DESTBLEND,frame>=3?6:1);
            if(frame==4)gpu.set_render_state(RS_TEXTUREFACTOR,0x00336699); // zero colour coverage
            const float cx[]{.4f,0,0,float(frame)*.02f},cy[]{0,.4f,0,0},cz[]{0,0,0,.1f};
            gpu.set_vertex_shader_constant_f(64,cx,1);gpu.set_vertex_shader_constant_f(65,cy,1);gpu.set_vertex_shader_constant_f(66,cz,1);
            {FsrOwnerScope object(&car_owner);fsr_queue_entry(&car_entry,world,11,21,31,41);
                FsrDrawScope draw(&car_entry,0,0,0);gpu.draw_indexed_primitive(4,0,0,4,0,2);}
            auto motion=gpu.fsr_test_motion();const auto at=std::size_t(motion->height/2)*motion->width+motion->width/2;
            const auto z=traced_readback(context,gpu.fsr_test_depth()),mv=traced_readback(context,motion);
            const bool invisible=frame==4;
            check(std::abs(scalar(z,at*2)-(invisible?.5f:.1f))<.001f,
                invisible?"Transparent pixels preserve visible road depth":"Opaque car with Z writes off replaces visible road depth");
            if(frame)check(std::abs(scalar(mv,at*2)+(invisible?.05f:.01f)*motion->width)<.02f,
                invisible?"Transparent pixels preserve visible road motion":"Opaque car with Z writes off replaces road motion");
            gpu.finish_scene();gpu.end_frame();context.submit();
        }
        const float restore_y[]{0,1,0,0},restore_z[]{0,0,1,0};
        gpu.set_vertex_shader_constant_f(65,restore_y,1);gpu.set_vertex_shader_constant_f(66,restore_z,1);
        gpu.set_render_state(RS_ZWRITEENABLE,1);gpu.set_render_state(RS_ALPHABLENDENABLE,0);
        // Layered interpolation: a stationary foreground silhouette must
        // stay intact while the road behind it moves independently.
        unsigned layered_background{},layered_background_entry{},layered_car{},layered_car_entry{};
        for(unsigned frame=0;frame<18;++frame){
            gpu.fsr_test_previous_frame_now();gpu.begin_frame();gpu.clear(7,0xff000000,1,0);
            gpu.set_fvf(0);gpu.set_vertex_declaration(decl);gpu.set_vertex_shader(shader);
            gpu.set_stream_source(0,vb,0,sizeof(Position));gpu.set_indices(ib);
            gpu.set_render_state(RS_ZWRITEENABLE,1);gpu.set_render_state(RS_ALPHABLENDENABLE,0);
            gpu.set_render_state(RS_TEXTUREFACTOR,0xff336699);
            const float background[]{8,0,0,float(frame<9?frame:18-frame)*.4f,0,8,0,0,0,0,1,0,0,0,0,1};
            gpu.set_vertex_shader_constant_f(64,background,4);
            {FsrOwnerScope object(&layered_background);fsr_queue_entry(&layered_background_entry,world,12,22,32,42);
                FsrDrawScope draw(&layered_background_entry,0,0,0);gpu.draw_indexed_primitive(4,0,0,4,0,2);}
            gpu.clear(6,0,1,0);gpu.set_render_state(RS_ZWRITEENABLE,0);
            gpu.set_render_state(RS_TEXTUREFACTOR,0xffff3300);
            const float foreground[]{.4f,0,0,0,0,.4f,0,0,0,0,0,.1f,0,0,0,1};
            gpu.set_vertex_shader_constant_f(64,foreground,4);
            {FsrOwnerScope object(&layered_car);fsr_queue_entry(&layered_car_entry,world,13,23,33,43);
                FsrDrawScope draw(&layered_car_entry,0,0,0);gpu.draw_indexed_primitive(4,0,0,4,0,2);}
            gpu.finish_scene();gpu.end_frame();context.submit();
            if(frame>=2){
                const auto real=traced_readback(context,gpu.back_texture()),middle=traced_readback(context,gpu.generated_texture());
                unsigned displaced=0,missing=0;
                for(unsigned y=0;y<96;++y)for(unsigned x=0;x<128;++x){
                    const auto at=(y*128+x)*4;
                    const bool car=middle[at]>180&&middle[at+1]<80&&middle[at+2]<40;
                    if(car&&(x<44||x>85||y<33||y>63))++displaced;
                    if(x>=49&&x<=79&&y>=39&&y<=57&&!car)++missing;
                }
                std::printf("FG layered frame=%u displaced=%u missing=%u\n",frame,displaced,missing);
                check(displaced==0,"Stationary foreground has no displaced pieces on moving background");
                check(missing==0,"Stationary foreground interior remains intact in generated frame");
            }
        }
        gpu.set_render_state(RS_ZWRITEENABLE,1);gpu.set_render_state(RS_TEXTUREFACTOR,0xff336699);
        for(unsigned row=0;row<4;++row){float c[4]{};c[row]=1;gpu.set_vertex_shader_constant_f(64+row,c,1);}
        // Rapidly moving untracked translucent quads model smoke/spray. Their
        // current colour and previous occupied area must not become displaced
        // pieces of the car/road in the interpolated image.
        struct Particle {float x,y,z,w;unsigned colour;};
        for(unsigned frame=0;frame<4;++frame){
            gpu.fsr_test_previous_frame_now();gpu.begin_frame();gpu.clear(7,0xff000000,1,0);
            gpu.set_fvf(0);gpu.set_vertex_declaration(decl);gpu.set_vertex_shader(shader);gpu.set_stream_source(0,vb,0,sizeof(Position));gpu.set_indices(ib);
            const float shift[]{1,0,0,0};gpu.set_vertex_shader_constant_f(64,shift,1);
            {FsrOwnerScope object(&owner);fsr_queue_entry(&entry,world,1,2,3,4);FsrDrawScope draw(&entry,0,0,0);gpu.draw_indexed_primitive(4,0,0,4,0,2);}
            const float x=12.f+float(frame)*8.f;
            const Particle particle[]{{x,16,.1f,1,0x80ff0000},{x+5,16,.1f,1,0x80ff0000},{x,24,.1f,1,0x80ff0000},{x+5,24,.1f,1,0x80ff0000}};
            gpu.set_vertex_shader(0);gpu.set_fvf(0x44);gpu.set_texture_stage_state(0,2,0);gpu.set_texture_stage_state(0,5,0);
            gpu.set_render_state(RS_ZWRITEENABLE,0);gpu.set_render_state(RS_ALPHABLENDENABLE,1);gpu.set_render_state(RS_SRCBLEND,5);gpu.set_render_state(RS_DESTBLEND,6);
            gpu.draw_primitive_up(5,2,particle,sizeof(Particle));gpu.finish_scene();gpu.end_frame();context.submit();
            check(bool(gpu.generated_texture()),"Reactive particles retain an interpolated opaque scene");
            const auto real=traced_readback(context,gpu.back_texture()),middle=traced_readback(context,gpu.generated_texture());
            for(float at_x:{x+2.f,frame?x-6.f:x+2.f}){
                const auto at=(40*128+unsigned(at_x*2))*4;
                for(unsigned channel=0;channel<3;++channel)check(std::abs(int(real[at+channel])-int(middle[at+channel]))<=2,"Generated particle/current and former regions preserve real colour");
                check(middle[at+3]==255,"Stabilized particle output is opaque");
            }
            gpu.set_render_state(RS_ZWRITEENABLE,1);gpu.set_render_state(RS_ALPHABLENDENABLE,0);gpu.set_texture_stage_state(0,2,3);gpu.set_texture_stage_state(0,5,3);
        }

        set_hud_full_width(false);gpu.fsr_test_previous_frame_now();gpu.begin_frame();gpu.clear(7,0xff336699,1,0);gpu.finish_scene();gpu.end_frame();
        check(!gpu.generated_texture(),"Menus do not generate interpolated frames");
        set_hud_full_width(true);gpu.resize_back_buffer(192,144);
        gpu.fsr_test_previous_frame_now();gpu.begin_frame();gpu.clear(7,0xff336699,1,0);gpu.finish_scene();gpu.end_frame();context.submit();
        check(!gpu.generated_texture(),"Resize starts fresh interpolation history");
        gpu.fsr_test_previous_frame_now();gpu.begin_frame();gpu.clear(7,0xff336699,1,0);gpu.finish_scene();gpu.end_frame();context.submit();
        check(bool(gpu.generated_texture()),"Resize resumes generation with matching resources");
        const auto pixels=traced_readback(context,gpu.generated_texture());
        check(pixels.size()==192*144*4&&std::abs(int(pixels[(72*192+96)*4])-51)<8,"Generated resized frame preserves scene colour");
        settings.quality=FsrQuality::Quality;if(fsr4)settings.fsr4_max_height=72;gpu.set_fsr(settings);
        gpu.fsr_test_previous_frame_now();gpu.begin_frame();gpu.clear(7,0xff336699,1,0);gpu.finish_scene();gpu.end_frame();context.submit();
        check(!gpu.generated_texture(),"Quality/cap change invalidates generated history");
        gpu.fsr_test_previous_frame_now();gpu.begin_frame();gpu.clear(7,0xff336699,1,0);gpu.finish_scene();gpu.end_frame();context.submit();
        check(bool(gpu.generated_texture()),"Generation resumes at changed render/processing size");
        const auto scaled=traced_readback(context,gpu.generated_texture());
        check(scaled.size()==192*144*4&&std::abs(int(scaled[(72*192+96)*4])-51)<8,"Generated capped image scales to full selected output");
        if(fsr4)check(gpu.fsr_test_motion()->width==64&&gpu.fsr_test_motion()->height==48,"FSR4 FG shares reduced 96x72 neural output and 64x48 scene input");
        settings.frame_generation=false;gpu.set_fsr(settings);gpu.begin_frame();gpu.clear(7,0xff336699,1,0);gpu.finish_scene();gpu.end_frame();
        check(!gpu.frame_generation_enabled()&&!gpu.generated_texture(),"Disabling frame generation resumes native rendering");
        check(gpu.fsr_test_depth()->format==VK_FORMAT_R32_SFLOAT,"Generation OFF restores one-channel depth bandwidth");
        std::printf("Frame generation renderer: %u checks passed\n",checks);return 0;
#else
        return 77;
#endif
    }
    for(unsigned frame=0;frame<6;++frame){
        if(frame==2){settings.quality=FsrQuality::Quality;check(gpu.set_fsr(settings),"Quality switch accepted");}
        // Software shader compilation/readbacks are not simulated frame time.
        gpu.fsr_test_previous_frame_now();
        gpu.begin_frame();gpu.clear(7,0xff000000,1,0);
        gpu.set_fvf(0);gpu.set_vertex_declaration(decl);gpu.set_vertex_shader(shader);
        if(frame==3){for(auto& v:vertices)v.x+=.02f;
            std::memcpy(gpu.lock(vb,0,sizeof vertices,0),vertices,sizeof vertices);gpu.unlock(vb);}
        if(frame==4){std::memcpy(gpu.lock(ib,0,sizeof indices,0),indices,sizeof indices);gpu.unlock(ib);}
        gpu.set_stream_source(0,vb,0,sizeof(Position));gpu.set_indices(ib);
        const float shift[]{1,0,0,float(frame)*.08f};gpu.set_vertex_shader_constant_f(64,shift,1);
        if(frame==1)check(gpu.draw_indexed_primitive(4,0,0,4,0,2)==0,"Untracked opaque background accepted");
        FsrOwnerScope object(&owner);fsr_queue_entry(&entry,world,1,2,3,4);
        {FsrDrawScope draw(&entry,0,0,0);check(gpu.draw_indexed_primitive(4,0,0,4,0,2)==0,"Native temporal draw accepted");}
        if(frame==1)gpu.clear(6,0,1,0); // game-layer depth/stencil clear, colour preserved
        const auto motion=gpu.fsr_test_motion(),depth=gpu.fsr_test_depth(),reactive=gpu.fsr_test_reactive();
        const auto mv=traced_readback(context,motion),z=traced_readback(context,depth),mask=traced_readback(context,reactive);
        const auto centre=std::size_t(motion->height/2)*motion->width+motion->width/2;
        const bool reset=frame==0||frame==2||frame==4;
        const float expected=reset?0.f:-(frame==3?.05f:.04f)*motion->width;
        const float actual=scalar(mv,centre*2);
        if(std::abs(actual-expected)>.02f)std::fprintf(stderr,"frame %u motion %f expected %f\n",frame,actual,expected);
        check(std::abs(actual-expected)<.02f,"Previous object transform supplies unjittered motion");
        check(std::abs(scalar(mv,centre*2+1))<.02f,"No spurious vertical motion");
        check(std::abs(scalar(z,centre)-.5f)<.001f,"Conventional scene depth recorded");
        check(reset?mask[centre]==255:mask[centre]==0,"History validity reflected in reactive mask");
        gpu.finish_scene();
        // Draw HUD after reconstruction: crisp, independent of render quality.
        struct Hud{float x,y,z,w;unsigned colour;};
        const Hud hud[]{{1,1,.1f,1,0xff00ff00},{8,1,.1f,1,0xff00ff00},{1,8,.1f,1,0xff00ff00},{8,8,.1f,1,0xff00ff00}};
        gpu.set_vertex_shader(0);gpu.set_fvf(0x44);gpu.set_texture_stage_state(0,2,0);gpu.set_texture_stage_state(0,5,0);
        gpu.draw_primitive_up(5,2,hud,sizeof(Hud));gpu.end_frame();
        auto pixels=traced_readback(context,gpu.back_texture());
        const auto at=(48*128+64)*4;
        check(std::abs(int(pixels[at])-51)<5&&std::abs(int(pixels[at+1])-102)<5&&std::abs(int(pixels[at+2])-153)<5,"FSR output preserves native scene colour");
        check(pixels[(4*128+4)*4+1]>250&&pixels[(4*128+4)*4]<5,"HUD is rendered after FSR");
        check(gpu.msaa_resolves==0&&gpu.fxaa_passes==0,"FSR excludes MSAA and FXAA");
        gpu.set_texture_stage_state(0,2,3);gpu.set_texture_stage_state(0,5,3);
    }
    // A stationary scene must converge despite changing subpixel jitter.
    // Repeat with equivalent opaque blending to expose reactive-mask errors.
    const auto before_stability=gpu.native_vertex_draws;
    std::uint64_t opaque_difference=0;
    for(unsigned mode:{0u,1u,2u}){const bool blend=mode==1;
        settings.quality=FsrQuality::NativeAA;settings.sharpening=false;gpu.set_fsr(settings);
        gpu.set_render_state(RS_TEXTUREFACTOR,mode==2?0x00336699:0xff336699);
        gpu.set_render_state(RS_ALPHABLENDENABLE,blend);gpu.set_render_state(RS_SRCBLEND,2);gpu.set_render_state(RS_DESTBLEND,1);
        std::vector<std::uint8_t> previous;std::uint64_t difference=0;unsigned changed=0,max_difference=0;
        std::uint64_t warm_history_allocations=0;
        for(unsigned frame=0;frame<24;++frame){
            gpu.fsr_test_previous_frame_now();gpu.begin_frame();gpu.clear(7,0xff000000,1,0);
            gpu.set_fvf(0);gpu.set_vertex_declaration(decl);gpu.set_vertex_shader(shader);
            gpu.set_stream_source(0,vb,0,sizeof(Position));gpu.set_indices(ib);
            const float shift[]{1,0,0,0};gpu.set_vertex_shader_constant_f(64,shift,1);
            if(frame>=1)check(gpu.draw_indexed_primitive(4,0,0,4,0,2)==0,"Untracked opaque background accepted");
        FsrOwnerScope object(&owner);fsr_queue_entry(&entry,world,1,2,3,4);
            {FsrDrawScope draw(&entry,0,0,0);gpu.draw_indexed_primitive(4,0,0,4,0,2);}
            if(frame>=2){
                const auto mask=traced_readback(context,gpu.fsr_test_reactive());
                const auto at=std::size_t(gpu.fsr_test_reactive()->height/2)*gpu.fsr_test_reactive()->width+gpu.fsr_test_reactive()->width/2;
                check(mask[at]==0,"Opaque overwrite replaces an untracked background's reactive mask");
            }
            gpu.finish_scene();gpu.end_frame();const auto pixels=traced_readback(context,gpu.back_texture());
            if(frame==2)warm_history_allocations=gpu.fsr_history_allocations;
            if(frame>=3)check(gpu.fsr_history_allocations==warm_history_allocations,
                              "Stable temporal geometry reuses history records without frame allocations");
            if(frame>=16)for(unsigned i=0;i<pixels.size();++i)if(i%4!=3){
                const auto delta=unsigned(std::abs(int(pixels[i])-int(previous[i])));difference+=delta;
                changed+=delta>2;max_difference=std::max(max_difference,delta);
            }
            previous=pixels;
        }
        std::printf("FSR stationary mode=%u: delta=%llu changed=%u max=%u\n",mode,(unsigned long long)difference,changed,max_difference);
        if(mode==0)opaque_difference=difference;
        else check(difference<=opaque_difference*2,"Static blended/opaque-alpha scene retains temporal stability");
    }
    gpu.set_render_state(RS_ALPHABLENDENABLE,0);gpu.set_render_state(RS_TEXTUREFACTOR,0xff336699);
    const auto stability_draws=gpu.native_vertex_draws-before_stability;
    if(std::getenv("OR2_FSR_REQUIRE_PREPARED"))check(context.prepared_shader_uses()>0,"FSR uses offline prepared programs");
    check(gpu.native_vertex_draws-stability_draws==7,"Temporal geometry uses GPU vertex shaders");
    settings.version=FsrVersion::Off;check(gpu.set_fsr(settings),"FSR disabled");
    gpu.set_fxaa(false);
    gpu.begin_frame();gpu.clear(7,0xff000000,1,0);gpu.finish_scene();gpu.end_frame();
    check(gpu.msaa_resolves==1&&gpu.fxaa_passes==0,"MSAA resumes after disabling FSR");
    gpu.set_msaa(1);gpu.set_fxaa(true);
    gpu.begin_frame();gpu.clear(7,0xff000000,1,0);gpu.finish_scene();gpu.end_frame();
    check(gpu.fxaa_passes==1,"FXAA resumes after disabling FSR");
    // Exercise the reported transition with queued legacy work, without
    // using intermediate readbacks to hide resource-lifetime mistakes.
    for(unsigned samples:{2u,4u}){
        // Lavapipe advertises 4x/8x but not 2x; only exercise legal counts
        // for both colour and depth formats on the selected test device.
        const auto vkGetPhysicalDeviceImageFormatProperties=reinterpret_cast<PFN_vkGetPhysicalDeviceImageFormatProperties>(vulkan::get_instance_proc_addr(context.instance(),"vkGetPhysicalDeviceImageFormatProperties"));
        check(vkGetPhysicalDeviceImageFormatProperties!=nullptr,"Image-format query available");
        VkImageFormatProperties colour_caps{},depth_caps{};
        const auto colour_ok=vkGetPhysicalDeviceImageFormatProperties(context.physical(),VK_FORMAT_R8G8B8A8_UNORM,VK_IMAGE_TYPE_2D,VK_IMAGE_TILING_OPTIMAL,VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,0,&colour_caps);
        const auto depth_ok=vkGetPhysicalDeviceImageFormatProperties(context.physical(),context.depth_format(),VK_IMAGE_TYPE_2D,VK_IMAGE_TILING_OPTIMAL,VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,0,&depth_caps);
        if(colour_ok!=VK_SUCCESS||depth_ok!=VK_SUCCESS||!(colour_caps.sampleCounts&depth_caps.sampleCounts&samples)){
            std::printf("MSAA %ux transition skipped: test device does not support it\n",samples);continue;
        }
        settings.version=FsrVersion::Off;gpu.set_fsr(settings);gpu.set_msaa(samples);gpu.set_fxaa(false);
        gpu.begin_frame();gpu.clear(7,0xff000000,1,0);gpu.finish_scene();gpu.end_frame();
        settings.version=version;check(gpu.set_fsr(settings),"MSAA to FSR accepted");
        gpu.begin_frame();gpu.clear(7,0xff336699,1,0);gpu.finish_scene();gpu.end_frame();
        const auto pixels=traced_readback(context,gpu.back_texture());
        check(std::abs(int(pixels[(48*128+64)*4])-51)<5,"MSAA to FSR reconstructs colour");
    }
    // Keep textured/native geometry and real visibility queries alive across
    // AA, reconstruction-quality and output-size changes. This catches the
    // reported disappearing car/road instead of testing only clear colours.
    const auto visibility=gpu.create_occlusion_query();
    unsigned road_owner{},car_owner{},road_entry{},car_entry{};
    for(unsigned cycle=0;cycle<12;++cycle){
        const auto mode=cycle%6;
        const Resolution size=mode==2?Resolution{192,144}:mode>=4?Resolution{96,72}:Resolution{128,96};
        gpu.resize_back_buffer(size.width,size.height);
        settings.version=mode==1||mode==4?FsrVersion::Off:version;
        settings.quality=mode==2?FsrQuality::Quality:mode==3?FsrQuality::Balanced:FsrQuality::NativeAA;
        check(gpu.set_fsr(settings),"Geometry transition accepts configuration");gpu.set_msaa(mode==1?4:1);gpu.set_fxaa(mode==4);
        gpu.fsr_test_previous_frame_now();gpu.begin_frame();gpu.clear(7,0xff000000,1,0);
        gpu.set_fvf(0);gpu.set_vertex_declaration(decl);gpu.set_vertex_shader(shader);gpu.set_stream_source(0,vb,0,sizeof(Position));gpu.set_indices(ib);
        auto object_draw=[&](const void* owner_ptr,const void* entry_ptr,float scale,float y,float z,unsigned colour){
            float matrix[16]{scale,0,0,0,0,scale,0,y,0,0,z,0,0,0,0,1};
            gpu.set_vertex_shader_constant_f(64,matrix,4);gpu.set_render_state(RS_TEXTUREFACTOR,colour);
            FsrOwnerScope object(owner_ptr);fsr_queue_entry(entry_ptr,world,1,2,3,4);FsrDrawScope draw(entry_ptr,0,0,0);
            check(gpu.draw_indexed_primitive(4,0,0,4,0,2)==0,"Native object survives renderer configuration change");
        };
        object_draw(&road_owner,&road_entry,.7f,0,1,0xff336699);
        gpu.query_issue(visibility,2);object_draw(&car_owner,&car_entry,.2f,.2f,.5f,0xffcc3322);gpu.query_issue(visibility,1);
        gpu.finish_scene();gpu.end_frame();const auto pixels=traced_readback(context,gpu.back_texture());
        const auto car_at=(std::size_t(size.height*4/10)*size.width+size.width/2)*4;
        const auto road_at=(std::size_t(size.height*65/100)*size.width+size.width/2)*4;
        check(std::abs(int(pixels[car_at])-204)<15,"Car remains visible after quality/output/AA switch");
        check(std::abs(int(pixels[road_at])-51)<15&&std::abs(int(pixels[road_at+2])-153)<15,"Road remains visible after quality/output/AA switch");
        unsigned visible{};check(gpu.query_get_data(visibility,visible)==0&&visible>0,"Visibility query remains valid after configuration changes");
    }
    if(fsr4){
        // Exercise every scale/sharpening mode with two real submissions in
        // flight. No intermediate readback can hide a host constant/descriptor
        // overwrite. Include odd output extents and partial compute tiles.
        for(const auto size:{Resolution{128,96},Resolution{191,143}}){
            gpu.resize_back_buffer(size.width,size.height);
            for(auto quality:{FsrQuality::NativeAA,FsrQuality::Quality,FsrQuality::Balanced,FsrQuality::Performance,FsrQuality::UltraPerformance}){
                settings.version=version;settings.quality=quality;settings.sharpening=true;settings.sharpness=.4f;
                check(gpu.set_fsr(settings),"FSR 4 accepts all scaling ratios with RCAS");
                for(unsigned frame=0;frame<4;++frame){
                    settings.sharpening=(frame%2)==0;settings.sharpness=float(frame)/3;gpu.set_fsr(settings);
                    gpu.fsr_test_previous_frame_now();gpu.begin_frame();gpu.clear(7,0xff000000,1,0);
                    gpu.set_fvf(0);gpu.set_vertex_declaration(decl);gpu.set_vertex_shader(shader);gpu.set_stream_source(0,vb,0,sizeof(Position));gpu.set_indices(ib);
                    for(unsigned row=0;row<4;++row){float c[4]{};c[row]=1;gpu.set_vertex_shader_constant_f(64+row,c,1);}
                    gpu.set_render_state(RS_TEXTUREFACTOR,0xff336699);
                    FsrOwnerScope object(&owner);fsr_queue_entry(&entry,world,1,2,3,4);
                    {FsrDrawScope draw(&entry,0,0,0);check(gpu.draw_indexed_primitive(4,0,0,4,0,2)==0,"Queued temporal geometry accepted");}
                    gpu.finish_scene();gpu.end_frame();context.submit();
                }
                const auto pixels=traced_readback(context,gpu.back_texture());
                const auto centre=(std::size_t(size.height/2)*size.width+size.width/2)*4;
                check(std::abs(int(pixels[centre])-51)<8&&std::abs(int(pixels[centre+2])-153)<8&&pixels[centre+3]==255,"FSR 4 preserves colour/alpha with queued frames, RCAS and padded output");
            }
        }
        settings.sharpening=false;settings.fsr4_max_height=48;settings.quality=FsrQuality::NativeAA;
        gpu.resize_back_buffer(128,96);gpu.set_fsr(settings);
        gpu.begin_frame();gpu.clear(7,0xff336699,1,0);gpu.finish_scene();gpu.end_frame();
        const auto capped=traced_readback(context,gpu.back_texture());
        check(gpu.presentation_width()==128&&gpu.presentation_height()==96,"FSR4 cap preserves selected presentation resolution");
        check(gpu.fsr_test_motion()->width==64&&gpu.fsr_test_motion()->height==48,"FSR4 cap reduces actual processing dimensions");
        check(capped.size()==128*96*4&&std::abs(int(capped[(48*128+64)*4])-51)<8,"Bounded FSR4 scales back to complete output");
        settings.fsr4_max_height=1080;
    }
    gpu.resize_back_buffer(128,96);gpu.set_render_state(RS_TEXTUREFACTOR,0xff336699);gpu.set_msaa(4);gpu.set_fxaa(false);
    // Failed initialization retires an allocated context and keeps drawing.
    settings.version=FsrVersion::Off;gpu.set_fsr(settings);
    gpu.begin_frame();gpu.clear(7,0,1,0);gpu.finish_scene();gpu.end_frame();
    settings.version=version;gpu.set_fsr(settings);gpu.fsr_test_fail_initialization();
    gpu.begin_frame();gpu.clear(7,0xff336699,1,0);gpu.finish_scene();gpu.end_frame();
    check(!(fsr4?gpu.fsr4_available():gpu.fsr_available()),"Failed adapter no longer advertised");
    check(!gpu.set_fsr(settings),"Failed adapter cannot be selected again");
    const auto fallback=traced_readback(context,gpu.back_texture());
    check(fallback[(48*128+64)*4]==51,"Legacy frame survives failed FSR activation");
    std::printf("FSR renderer: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
