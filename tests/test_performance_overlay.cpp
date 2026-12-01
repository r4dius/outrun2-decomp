#include "enhancements/performance_overlay.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/frontend_text.hpp"
#include "runtime/frame_profile.hpp"
#include <cmath>
#include <limits>
#include <cstdio>
#include <stdexcept>
using namespace outrun;
static void check(bool b,const char* why){if(!b)throw std::runtime_error(why);}
class OverlayDevice:public platform::PcSoftD3D9Device {
public:
    OverlayDevice():PcSoftD3D9Device(640,480){}
    unsigned batches{},vertices{};bool fail{};float side{};
    float diagnostic_side()const override{return side;}
    void draw_primitive_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride)override{
        check(type==4&&stride==sizeof(enhancements::PerformanceVertex),"batch vertex layout");
        check(vertex_shader==0&&pixel_shader==0&&fvf_==0x144,"diagnostic pipeline");
        const auto* v=static_cast<const enhancements::PerformanceVertex*>(data);
        for(unsigned i=0;i<count*3;++i)check(std::isfinite(v[i].x)&&std::isfinite(v[i].y)&&std::isfinite(v[i].u)&&std::isfinite(v[i].v),"finite panel geometry");
        ++batches;vertices+=count*3;
        if(fail)throw std::runtime_error("injected draw failure");
    }
};
int main(int argc,char** argv){try{
    const bool details=runtime::frame_profile_callback_details();
    runtime::frame_profile_callback_details()=false;
    check(!runtime::frame_profile_wanted(runtime::profile_key(runtime::ProfileDisplay,1,0x405830)),"Coarse telemetry excludes per-object timing");
    check(runtime::frame_profile_wanted(runtime::profile_key(runtime::ProfileRenderer,0,runtime::ProfAcquire)),"Coarse telemetry retains GPU wait attribution");
    runtime::frame_profile_callback_details()=details;

    enhancements::PerformanceHistory h;
    for(unsigned i=0;i<1500;++i)h.sample({8.34f,i==1490?10.f:4.f,2.f,4.34f},120);
    check(h.size()>1190&&h.size()<=1200,"ten seconds at 120 Hz");check(h.summary().overruns==1,"CPU overrun");
    check(h.at(h.size()-10).cpu_ms==8.34f,"CPU clamped to elapsed frame");
    const auto columns=h.graph_columns();float peak=0;unsigned samples=0;
    for(const auto& c:columns){peak=std::max(peak,c.cpu_ms);samples+=c.samples;}
    check(peak==8.34f&&samples+20>=h.size()&&samples<=h.size()+20,"downsampling preserves a one-frame peak");
    for(unsigned i=0;i<700;++i)h.sample({16.67f,4.f,2.f,12.67f},60);
    check(h.size()>590&&h.size()<=600,"ten seconds at 60 Hz");
    h.sample({9000.f,5.f,2.f,0.f},60);
    check(h.duration_ms()<=10000.f&&h.size()<65,"long stall ages out old samples");
    h.sample({8.34f,4.f,2.f,4.f},120);
    // A platform's disabled detailed profile must stay disabled across frames
    // even when a render-only frame never invokes the platform input callback.
    // Off by default (each zone reads the clock twice); OR2_PERF_ZONES turns them on.
    check(runtime::frame_profile_renderer_zones()==(std::getenv("OR2_PERF_ZONES")!=nullptr),"renderer zones off by default");
    runtime::frame_profile().frame_start(true,16);
    check(platform::pc_perf_enabled()==runtime::frame_profile_renderer_zones(),"default race frame: no zone clock reads");
    runtime::frame_profile_renderer_zones()=false;
    for(unsigned i=0;i<4;++i){runtime::frame_profile().frame_start(true,16);check(!platform::pc_perf_enabled(),"disabled zones stay off on every render frame");}
    runtime::frame_profile_renderer_zones()=true;runtime::frame_profile().frame_start(true,16);
    check(platform::pc_perf_enabled(),"explicit detailed profile remains available");
    runtime::frame_profile().frame_start(false);check(!platform::pc_perf_enabled(),"non-race zones stay off");
    h.sample({16.67f,8.f,3.f,8.67f},60);check(h.size()==1,"target change clears old budget");
    h.sample({std::numeric_limits<float>::quiet_NaN(),1,1,1},60);check(h.size()==1,"invalid sample ignored");
    enhancements::PerformanceHistory core_history;
    enhancements::PerformanceSample core_sample{16.67f,9.f,6.f,7.f};
    core_sample.core_count=3;core_sample.core_mask=7;core_sample.core_percent={40.f,75.f,20.f};
    for(unsigned i=0;i<700;++i){core_sample.core_percent[1]=i==690?99.f:50.f;core_history.sample(core_sample,60);}
    float core_peak=0;for(const auto& c:core_history.graph_columns())if(c.core_mask&2u)core_peak=std::max(core_peak,c.core_percent[1]);
    check(core_peak==99.f,"Per-core graph preserves a brief load peak independently of main-thread time");
    core_sample.core_mask=3;core_sample.core_percent[0]=std::numeric_limits<float>::quiet_NaN();core_history.sample(core_sample,60);
    check(core_history.summary().core_mask==2u,"Unavailable cores remain unavailable instead of showing zero load");
    enhancements::PerformanceHistory stable;
    for(unsigned i=0;i<25;++i)stable.sample({10.f,float(i%7),2.f,0.f},60);
    const auto sealed=stable.graph_columns();
    stable.sample({10.f,9.f,8.f,0.f},60);
    const auto unchanged=stable.graph_columns();
    for(unsigned i=0;i<sealed.size();++i)check(sealed[i].cpu_ms==unchanged[i].cpu_ms&&sealed[i].gpu_ms==unchanged[i].gpu_ms&&sealed[i].samples==unchanged[i].samples,
        "New measurements cannot reshape an already plotted history point");
    for(unsigned i=0;i<8;++i)stable.sample({10.f,1.f,1.f,0.f},60);
    const auto advanced=stable.graph_columns();
    for(unsigned i=0;i+1<sealed.size();++i)check(sealed[i+1].cpu_ms==advanced[i].cpu_ms&&sealed[i+1].gpu_ms==advanced[i].gpu_ms&&sealed[i+1].samples==advanced[i].samples,
        "A completed interval scrolls old points without changing their values");
    auto& history=enhancements::performance_history();
    for(unsigned i=0;i<1500;++i)history.sample({9.f,i%40==0?8.8f:5.f,3.f,4.f},120);
    OverlayDevice d;auto tex=d.create_texture(256,256,1,0,21,0),old=d.create_texture(8,8,1,0,21,0);d.set_texture(0,old);
    const std::uint32_t vs_code[]{0xfffe0101,0x0000ffff},ps_code[]{0xffff0101,0x0000ffff};
    const platform::PcVertexElement elements[]{{0xff,0,17,0,0,0}};
    const auto vs=d.create_vertex_shader(vs_code),ps=d.create_pixel_shader(ps_code),decl=d.create_vertex_declaration(elements);
    d.set_vertex_shader(vs);d.set_pixel_shader(ps);d.set_vertex_declaration(decl);d.set_fvf(0x112);
    d.release(vs);d.release(ps);d.release(decl);const auto live=d.live_objects();
    const auto rs=d.render;const auto stage=d.stage;const auto sampler=d.sampler;
    platform::FrontendFont f;f.token=9;f.width=16;f.height=16;f.first=0;f.spacing_x=4;f.metrics.assign(128,{2,10});
    enhancements::PerformanceOverlayGeometry g;
    const std::string text="FPS 120.0 8.3ms\nCPU 5.0ms 60%\nGPU 3.0ms 36%\nDRAW 4.0ms SWAP 0.1ms\nWAIT 3.3ms\nVulkan 3840x2160 fsr3.1";
    enhancements::draw_performance_overlay(d,f,tex,text,1,1,g);
    check(d.batches==2&&d.vertices>600,"two batches including graph");
    check(std::abs((g.text.front().x-g.solid.front().x)-1.f)<1e-5f&&
        std::abs((g.text.front().y-g.solid.front().y)-1.f)<1e-5f,"Equal left and top panel padding");
    check(std::abs(g.solid.front().x-1.5f)<1e-5f&&std::abs(g.solid.front().y-1.5f)<1e-5f,"Equal display margins");
    check(g.width==150.f&&g.height==79.f,"Compact panel uses the approved automatic dimensions");
    const float first_text_x=g.text.front().x;d.side=106.66667f;
    enhancements::draw_performance_overlay(d,f,tex,text,1,1,g);
    check(std::abs(g.text.front().x-(first_text_x-d.side))<1e-4f,"Panel anchors to display edge independently of game aspect");
    d.side=0;enhancements::draw_performance_overlay(d,f,tex,text,1,1,g);

    check(d.render==rs&&d.stage==stage&&d.sampler==sampler&&d.textures[0]==old,"render and texture states restored");
    check(d.live_objects()==live,"device-only shader and layout references survive the overlay");
    check(d.vertex_shader==vs&&d.pixel_shader==ps&&d.declaration==decl&&d.fvf_==0x112,"shader and layout restored");
    const auto text_capacity=g.text.capacity(),solid_capacity=g.solid.capacity();
    for(unsigned i=0;i<120;++i){history.sample({9,5,3,4},120);enhancements::draw_performance_overlay(d,f,tex,text,1,1,g);}
    check(g.text.capacity()==text_capacity&&g.solid.capacity()==solid_capacity,"steady-state geometry storage reused");
    d.fail=true;try{enhancements::draw_performance_overlay(d,f,tex,text,1,1,g);}catch(const std::runtime_error&){}
    check(d.render==rs&&d.stage==stage&&d.sampler==sampler&&d.textures[0]==old&&d.vertex_shader==vs,"draw failure restores game state");
    d.fail=false;enhancements::draw_performance_overlay(d,f,tex,"REFLECTIONS OFF",1,1,g);check(!g.graph,"toast has no diagnostics graph");
    if(argc==3){
        platform::FrontendFontPack fonts;std::string error;check(platform::load_frontend_font_pack(argv[1],fonts,&error),"preview fonts");
        const auto& atlas=fonts.textures[9];platform::PcDdsTexture image;image.width=atlas.width;image.height=atlas.height;
        image.format=atlas.format==platform::MeshPreviewTextureFormat::bc2?platform::PcDdsTexture::Format::bc2:platform::PcDdsTexture::Format::bc3;
        image.faces={{{atlas.width,atlas.height,atlas.bytes}}};const auto rgba=platform::pc_dds_rgba(image,0,0);
        platform::PcSoftD3D9Device preview(1280,960);preview.clear(7,0xff497d9e,1,0);
        auto texture=preview.create_texture(atlas.width,atlas.height,1,0,21,0);auto surface=preview.get_surface_level(texture,0);
        std::uint32_t pitch=0;auto* data=preview.lock_rect(surface,pitch);check(data!=nullptr,"preview atlas upload");
        for(unsigned y=0;y<atlas.height;++y)for(unsigned x=0;x<atlas.width;++x){const auto p=(y*atlas.width+x)*4,q=y*pitch+x*4;
            data[q]=rgba[p+2];data[q+1]=rgba[p+1];data[q+2]=rgba[p];data[q+3]=rgba[p+3];}
        preview.unlock_rect(surface);preview.release(surface);
        for(unsigned i=0;i<1200;++i){const float cpu=i%43==0?13.f:5.2f+1.3f*std::sin(float(i)*.13f);
            history.sample({std::max(8.34f,cpu),cpu,2.6f+.4f*std::sin(float(i)*.23f),std::max(0.f,8.34f-cpu)},120);}
        for(unsigned i=0;i<600;++i){enhancements::PerformanceSample cs{16.67f,11.f,8.4f,5.67f};
            cs.core_count=3;cs.core_mask=7;cs.core_percent={65.f+12.f*std::sin(float(i)*.13f),42.f+10.f*std::sin(float(i)*.23f),18.f};
            history.sample(cs,60);}
        const std::string compact="FPS 60\nCPU 11\nGPU 8\nCLK 1020/768 MHz\nDock 1920x1080 100% noAA 16:9";
        enhancements::PerformanceOverlayGeometry geometry;enhancements::draw_performance_overlay(preview,fonts.fonts[9],texture,compact,2,2,geometry);
        check(preview.write_png(argv[2]),"preview image saved");
    }
    std::puts("Performance overlay: bounded history, budgets, two batches, reused storage and state restoration OK");
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"overlay: %s\n",e.what());return 1;}}
