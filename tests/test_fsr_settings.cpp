#include "enhancements/gpu_backend.hpp"
#include "enhancements/fsr.hpp"
#include "enhancements/fsr_motion.hpp"
#include "enhancements/frame_rate.hpp"
#include "enhancements/settings_rows.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <fstream>
#include <stdexcept>
using namespace outrun::enhancements;
static unsigned checks;
static void check(bool ok,const char* reason){++checks;if(!ok)throw std::runtime_error(reason);}
static void motion_cache_cases(){
#if OR2_ENHANCEMENTS
    using namespace outrun::enhancements;
    unsigned entry{},other{},owner{},owner2{};
    std::array<float,16> matrix{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    auto identity=[&](const void* p,unsigned pass=0){FsrDrawScope scope(p,pass,0,0);return fsr_draw_identity();};
    fsr_begin_capture(true);fsr_queue_entry(&entry,matrix.data(),1,2,3,4);
    check(fsr_capture_active()&&fsr_draw_identity()==0,"Capture is active before a per-draw identity exists");
    const auto first=identity(&entry);check(first!=0,"Queued FSR draw has an identity");
    check(identity(&other)==0&&identity(&entry,1)!=first,"Unknown slots rejected; passes distinct");
    {FsrDrawScope outer(&entry,0,0,0);check(fsr_draw_identity()==first,"Draw scope publishes identity");
        {FsrDrawScope inner(&other,0,0,0);check(fsr_draw_identity()==0,"Unknown nested scope clears identity");}
        check(fsr_draw_identity()==first,"Nested draw scope restores outer identity");}
    check(fsr_draw_identity()==0,"Draw scope leaves no active identity");
    fsr_begin_capture(false);check(identity(&entry)==0,"Disabled capture cannot publish cached data");
    check(!fsr_capture_active(),"Disabled capture allows non-temporal batching");
    {FsrReplayIdentity replay(13);check(fsr_capture_active()&&fsr_draw_identity()==13,"Replay publishes temporal capture activity");}
    check(!fsr_capture_active()&&fsr_draw_identity()==0,"Replay restores capture activity as well as identity");
    fsr_begin_capture(true);check(identity(&entry)==0,"Old frame's queue slot is stale until rewritten");
    fsr_queue_entry(&entry,matrix.data(),1,2,3,4);check(identity(&entry)==first,"Stable geometry retains exact identity next frame");
    matrix[12]=1;fsr_queue_entry(&entry,matrix.data(),1,2,3,4);check(identity(&entry)!=first,"Static transform change refreshes cache");
    matrix[12]=0;fsr_queue_entry(&entry,matrix.data(),1,2,3,5);check(identity(&entry)!=first,"Mesh change refreshes cache");
    {FsrOwnerScope moving(&owner);fsr_queue_entry(&entry,matrix.data(),1,2,3,4);const auto moving_key=identity(&entry);
        matrix[12]=2;fsr_queue_entry(&entry,matrix.data(),1,2,3,4);check(identity(&entry)==moving_key,"Moving owner's identity survives pose changes");
        {FsrOwnerScope second(&owner2);fsr_queue_entry(&other,matrix.data(),1,2,3,4);check(identity(&other)!=moving_key,"Different moving owners stay distinct");}
        fsr_queue_entry(&other,matrix.data(),1,2,3,4);check(identity(&other)==moving_key,"Owner scope restores prior owner");}
    matrix[12]=0;fsr_queue_entry(&entry,matrix.data(),1,2,3,4);check(identity(&entry)==first,"Leaving owner scope restores static geometry identity");
    fsr_begin_capture(false);fsr_begin_capture(true);
    fsr_queue_entry(&other,matrix.data(),1,2,3,4);fsr_begin_capture(false);
    fsr_begin_capture(true);check(identity(&entry)==0,"Removed queue slot never acquires cached identity");
    fsr_queue_entry(&entry,matrix.data(),1,2,3,4);check(identity(&entry)==first,"Pruned slot can be safely registered again");
    fsr_begin_capture(false);fsr_begin_capture(false);fsr_begin_capture(true);
    check(identity(&entry)==0,"Disabling FSR releases metadata and preserves stale-slot rejection");fsr_begin_capture(false);
#endif
}
int main(){
    motion_cache_cases();try{
    VideoSettings loaded;loaded.resolution={1920,1080};loaded.widescreen=true;
    check(GpuVideoBackend::parse_option("antialiasing","fsr3.1",loaded),"Parse FSR selection");
    check(GpuVideoBackend::parse_option("fsr_quality","balanced",loaded),"Parse quality");
    check(!GpuVideoBackend::parse_option("fsr","off",loaded),"Legacy alias cannot override canonical AA");
    const char* path="test_fsr_video_options.ini";
    {std::ofstream f(path);f<<"# keep\nreflections=1\nfsr=off\n";}
    GpuVideoBackend backend(path,loaded);
    check(backend.current().antialiasing==Antialiasing::Off,"Unsupported FSR hidden before renderer registration");
    unsigned samples=0;bool fxaa=true;FsrSettings actual;
    backend.attach([&](auto,auto,bool,unsigned s,bool f){samples=s;fxaa=f;});
    backend.set_fsr_versions({FsrVersion::Off,FsrVersion::Fsr31,FsrVersion::Fsr31,static_cast<FsrVersion>(255)},[&](const auto& s){actual=s;});
    check(backend.fsr_versions().size()==1,"Advertise valid distinct adapters only");
    check(backend.antialiasing_modes().size()==5,"FSR extends legacy AA choices");
    check(backend.current().antialiasing==Antialiasing::Fsr31&&actual.quality==FsrQuality::Balanced,"Saved FSR restored after capability registration");
    check(samples==1&&!fxaa&&actual.version==FsrVersion::Fsr31,"FSR excludes legacy AA");
    auto s=backend.current();s.fsr.quality=FsrQuality::NativeAA;backend.apply(s);
    check(fsr_render_resolution(s.resolution,s.fsr.quality)==s.resolution,"Native AA preserves output resolution");
    s.antialiasing=Antialiasing::Msaa4x;backend.apply(s);
    check(samples==4&&!fxaa&&actual.version==FsrVersion::Off,"Selecting MSAA disables FSR");
    s.antialiasing=Antialiasing::Fxaa;backend.apply(s);
    check(samples==1&&fxaa&&actual.version==FsrVersion::Off,"Selecting FXAA disables FSR");
    s.antialiasing=Antialiasing::Fsr4Int8;backend.apply(s);
    check(backend.current().antialiasing==Antialiasing::Off&&actual.version==FsrVersion::Off,"Unsupported FSR 4 cannot silently substitute another upscaler");
    s.antialiasing=Antialiasing::Fsr31;s.fsr.quality=FsrQuality::Quality;backend.apply(s);
    VideoSettings reload;std::ifstream f(path);std::string line;
    while(std::getline(f,line)){const auto p=line.find('=');if(p!=std::string::npos)GpuVideoBackend::parse_option(line.substr(0,p),line.substr(p+1),reload);}
    check(reload.antialiasing==Antialiasing::Fsr31&&reload.fsr.quality==FsrQuality::Quality,"Persisted selection and quality survive reload");
    f.close();std::remove(path);
    VideoSettings retired=reload;retired.antialiasing=Antialiasing::Fsr4Int8;
    retired.fsr.quality=FsrQuality::NativeAA;retired.resolution={3840,2160};
    GpuVideoBackend migrated("",retired);
    migrated.set_fsr_versions({FsrVersion::Fsr31},[](const auto&){});
    check(migrated.current().antialiasing==Antialiasing::Fsr31&&
          migrated.current().fsr.quality==FsrQuality::NativeAA&&
          migrated.current().resolution==Resolution{3840,2160},"Retired saved FSR4 selection migrates without changing quality or output size");
    const auto migrated_modes=migrated.antialiasing_modes();
    check(std::find(migrated_modes.begin(),migrated_modes.end(),Antialiasing::Fsr4Int8)==migrated_modes.end(),"Retired adapter absent from menu");
    GpuVideoBackend unavailable("",reload);unavailable.set_fsr_versions({FsrVersion::Fsr31},{});
    check(unavailable.fsr_versions().empty()&&unavailable.antialiasing_modes().size()==4,"Renderer without adapter keeps original menu");
    int selection{};auto menu=backend.current();menu.antialiasing=Antialiasing::Off;backend.apply(menu);menu=backend.current();
    check(settings_choices(backend,menu,SettingsOption::FsrProcessing,selection)==std::vector<std::string>{"Disabled"},"Inactive FSR quality clearly disabled");
    check(!settings_change(backend,menu,SettingsOption::FsrProcessing,true),"Disabled quality cannot perform ineffective changes");
    check(settings_change(backend,menu,SettingsOption::Upscaler,true),"Explicit upscaling activation");backend.apply(menu);menu=backend.current();
    check(actual.version==FsrVersion::Fsr31&&samples==1&&!fxaa,"Upscaling activation selects temporal AA exclusively");
    check(settings_choices(backend,menu,SettingsOption::Antialiasing,selection).size()==1&&!settings_change(backend,menu,SettingsOption::Antialiasing,false),"Temporal AA is automatic while upscaling is enabled");
    menu.fsr.quality=FsrQuality::NativeAA;backend.apply(menu);
    check(settings_change(backend,menu,SettingsOption::FsrProcessing,true),"Quality changes active reconstruction");backend.apply(menu);menu=backend.current();
    menu.fsr.sharpening=true;menu.fsr.sharpness=.2f;
    check(settings_change(backend,menu,SettingsOption::FsrSharpening,false)&&!menu.fsr.sharpening,"Sharpening can be explicitly disabled to avoid emphasizing edge noise");
    backend.apply(menu);check(!actual.sharpening,"Sharpening option reaches renderer");
    check(menu.resolution==Resolution{1920,1080},"Output resolution remains explicit and stable");
    check(settings_change(backend,menu,SettingsOption::Upscaler,false),"Explicit upscaling disable");backend.apply(menu);menu=backend.current();
    check(settings_choices(backend,menu,SettingsOption::Antialiasing,selection)==std::vector<std::string>{"Off","FXAA","MSAA 2x","MSAA 2x + Supersampling","MSAA 4x","MSAA 4x + Supersampling"},"Combined MSAA choices become editable without FSR");
    const auto legacy_rows=settings_options(unavailable);
    check(std::find(legacy_rows.begin(),legacy_rows.end(),SettingsOption::Upscaler)==legacy_rows.end(),"Ports without FSR retain their existing menu");
    VideoSettings fg;fg.antialiasing=Antialiasing::Fsr31;fg.frame_rate=120;fg.fsr.frame_generation=true;
    GpuVideoBackend gen("",fg);FsrSettings received;unsigned pacing{};
    gen.set_fsr_versions({FsrVersion::Fsr31,FsrVersion::Fsr4Int8},[&](const auto& value){received=value;});
    gen.set_frame_generation_available(true);gen.set_frame_rates({60,120},[&](auto rate){pacing=rate;});
    check(gen.current().fsr.frame_generation&&received.frame_generation,"Saved frame generation survives late capability and rate registration");
    check(display_rate()==60&&pacing==120,"Frame generation runs game at 60 while pacing output to 120");
    auto configuration=gen.current();configuration.fsr.frame_generation=false;gen.apply(configuration);
    check(display_rate()==120&&pacing==120&&!received.frame_generation,"Native 120 remains independent");
    configuration.fsr.frame_generation=true;configuration.frame_rate=60;gen.apply(configuration);
    check(!received.frame_generation&&display_rate()==60&&pacing==60,"60 Hz output cannot interpolate to unsupported 120 rate");
    configuration.antialiasing=Antialiasing::Fsr4Int8;configuration.frame_rate=120;configuration.resolution={3840,2160};configuration.widescreen=true;configuration.fsr.fsr4_max_height=1080;gen.apply(configuration);
    configuration=gen.current();
    const auto active_rows=settings_options(gen);
    check(std::count(active_rows.begin(),active_rows.end(),SettingsOption::Resolution)==1,"Exactly one resolution row");
    check(std::count(active_rows.begin(),active_rows.end(),SettingsOption::FsrProcessing)==1,"Exactly one FSR processing row for both versions");
    auto processing=settings_choices(gen,configuration,SettingsOption::FsrProcessing,selection);
    check(processing.size()==15&&processing[selection]=="Native / 1080p","FSR4 exposes explicit combined quality/neural presets");
    const auto output_before=configuration.resolution;
    check(settings_change(gen,configuration,SettingsOption::FsrProcessing,true)&&configuration.fsr.fsr4_max_height==1440&&configuration.fsr.quality==FsrQuality::NativeAA,"One processing row changes FSR4 work size");
    check(configuration.resolution==output_before,"Processing never changes final output resolution");
    configuration.antialiasing=Antialiasing::Fsr31;
    check(settings_choices(gen,configuration,SettingsOption::FsrProcessing,selection).size()==5,"Same row switches to standard FSR3.1 presets");
    configuration.antialiasing=Antialiasing::Fsr4Int8;configuration.resolution={1920,1080};
    check(settings_choices(gen,configuration,SettingsOption::FsrProcessing,selection).size()==5,"No duplicate ineffective neural caps at 1080p output");
    configuration.fsr.frame_generation=true;gen.apply(configuration);gen.set_frame_generation_available(false);
    check(!received.frame_generation&&display_rate()==120,"Runtime interpolation failure falls back to native 120 Hz");
    // DLSS: antialiasing=dlss, shown only when a port registers it; DLAA for Native AA, no sharpening
    {VideoSettings d;
     check(GpuVideoBackend::parse_option("antialiasing","dlss",d)&&d.antialiasing==Antialiasing::Dlss&&d.fsr.version==FsrVersion::Dlss,"Parse DLSS");
     check(std::string(antialiasing_key(Antialiasing::Dlss))=="dlss"&&std::string(antialiasing_label(Antialiasing::Dlss))=="DLSS"
         &&std::string(fsr_version_key(FsrVersion::Dlss))=="dlss"&&fsr_antialiasing(FsrVersion::Dlss)==Antialiasing::Dlss,"DLSS key and label");
     d.resolution={1920,1080};d.widescreen=true;
     GpuVideoBackend none("",d);none.set_fsr_versions({FsrVersion::Fsr31},[](const auto&){});
     const auto none_modes=none.antialiasing_modes();
     check(none.current().antialiasing==Antialiasing::Off&&std::find(none_modes.begin(),none_modes.end(),Antialiasing::Dlss)==none_modes.end(),"DLSS hidden and not selected without a registered adapter");
     int sel{};auto up=settings_choices(none,none.current(),SettingsOption::Upscaler,sel);
     check(std::find(up.begin(),up.end(),"DLSS")==up.end(),"No DLSS upscaling choice when unregistered");
     const char* dpath="test_dlss_video_options.ini";{std::ofstream f(dpath);f<<"antialiasing=dlss\n";}
     GpuVideoBackend dl(dpath,d);FsrSettings got;
     dl.set_fsr_versions({FsrVersion::Fsr31,FsrVersion::Dlss},[&](const auto& v){got=v;});
     check(dl.current().antialiasing==Antialiasing::Dlss&&got.version==FsrVersion::Dlss,"Saved DLSS restored once registered");
     up=settings_choices(dl,dl.current(),SettingsOption::Upscaler,sel);
     check(up==std::vector<std::string>{"Off","FSR 3.1","DLSS"}&&sel==2,"Upscaling row lists DLSS after FSR");
     auto m=dl.current();m.fsr.quality=FsrQuality::NativeAA;dl.apply(m);m=dl.current();
     auto proc=settings_choices(dl,m,SettingsOption::FsrProcessing,sel);
     check(proc==std::vector<std::string>{"DLAA","Quality","Balanced","Performance","Ultra Performance"}&&sel==0,"DLSS presets, DLAA native");
     check(settings_choices(dl,m,SettingsOption::FsrSharpening,sel)==std::vector<std::string>{"Disabled"}
         &&!settings_change(dl,m,SettingsOption::FsrSharpening,true),"Sharpening disabled with DLSS");
     check(fsr_render_resolution({3840,2160},FsrQuality::Balanced,FsrVersion::Dlss)==Resolution{2232,1255}
         &&fsr_render_resolution({3840,2160},FsrQuality::Quality,FsrVersion::Dlss)==Resolution{2560,1440}
         &&fsr_render_resolution({3840,2160},FsrQuality::UltraPerformance,FsrVersion::Dlss)==Resolution{1280,720}
         &&fsr_render_resolution({3840,2160},FsrQuality::NativeAA,FsrVersion::Dlss)==Resolution{3840,2160}
         &&fsr_render_resolution({3840,2160},FsrQuality::Balanced,FsrVersion::Fsr31)==fsr_render_resolution({3840,2160},FsrQuality::Balanced),"DLSS ratios 1.5 / 1.72 / 3 / native");
     m.fsr.quality=FsrQuality::Performance;dl.apply(m);
     VideoSettings back;{std::ifstream f(dpath);std::string line;
      while(std::getline(f,line)){const auto q=line.find('=');if(q!=std::string::npos)GpuVideoBackend::parse_option(line.substr(0,q),line.substr(q+1),back);}}
     check(back.antialiasing==Antialiasing::Dlss&&back.fsr.quality==FsrQuality::Performance,"DLSS and its preset survive write / reload");
     std::remove(dpath);
     VideoSettings g=d;g.antialiasing=Antialiasing::Dlss;g.frame_rate=120;g.fsr.frame_generation=true;
     GpuVideoBackend gd("",g);gd.set_fsr_versions({FsrVersion::Dlss},[](const auto&){});gd.set_frame_generation_available(true);gd.set_frame_rates({60,120},{});
     check(!gd.current().fsr.frame_generation&&settings_choices(gd,gd.current(),SettingsOption::FrameGeneration,sel)==std::vector<std::string>{"Disabled"},"FSR frame generation off with DLSS");}
    std::remove(path);
    std::printf("FSR settings: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
