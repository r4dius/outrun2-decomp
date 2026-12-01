#include "enhancements/fsr.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace outrun::enhancements;
static unsigned checks{};
static void check(bool ok,const char* message){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
int main(){
    FsrSettings settings;
    check(parse_fsr_option("fsr","fsr3.1",settings)&&settings.version==FsrVersion::Fsr31,"FSR 3.1 setting");
    check(parse_fsr_option("fsr","fsr4-int8",settings)&&settings.version==FsrVersion::Fsr4Int8,"FSR 4 experimental setting");
    check(!parse_fsr_option("fsr_sharpness","nan",settings),"reject NaN sharpness");
    check(!parse_fsr_option("fsr_sharpness","0.5junk",settings),"reject trailing garbage");
    check(!parse_fsr_option("fsr_sharpness","",settings),"reject empty sharpness");
    check(fsr_processing_resolution({3840,2160},settings)==Resolution{1920,1080},"Default neural work cap keeps 4K output independent");
    check(parse_fsr_option("fsr4_max_height","1440",settings)&&fsr_processing_resolution({3840,2160},settings)==Resolution{2560,1440},"Explicit 1440p neural cap");
    check(parse_fsr_option("fsr4_max_height","0",settings)&&fsr_processing_resolution({3840,2160},settings)==Resolution{3840,2160},"Full neural resolution selectable");
    check(!parse_fsr_option("fsr4_max_height","999",settings),"Reject unsupported neural work cap");
    check(parse_fsr_option("frame_generation","1",settings)&&settings.frame_generation,"Frame generation is independent from neural upscaling");
    check(!parse_fsr_option("frame_generation","true",settings),"Reject ambiguous frame generation option");
    settings.version=FsrVersion::Fsr31;settings.fsr4_max_height=1080;
    check(fsr_processing_resolution({3840,2160},settings)==Resolution{3840,2160},"FSR31 is not reduced by neural cap");
    check(fsr_render_resolution({3840,2160},FsrQuality::Quality)==Resolution{2560,1440},"4K Quality");
    check(fsr_render_resolution({3840,2160},FsrQuality::Performance)==Resolution{1920,1080},"4K Performance");
    check(fsr_jitter_phase_count({2560,1440},{3840,2160})==18,"Quality phase count");
    const auto first=fsr_jitter(0,18);
    check(first.x==0&&std::abs(first.y+1.f/6.f)<1e-6f,"first AMD Halton sample");
    const auto repeat=fsr_jitter(18,18);check(first.x==repeat.x&&first.y==repeat.y,"jitter cycle");
    FsrTemporal temporal;FsrFrameInfo info;info.render={1280,720};info.output={1920,1080};
    FsrPreparedFrame prepared;std::string error;
    check(!temporal.prepare(info,prepared,error)&&!error.empty(),"reject missing object motion vectors");
    info.motion_vectors_valid=true;
    check(temporal.prepare(info,prepared,error)&&prepared.reset,"first frame resets");
    check(temporal.commit(prepared)&&!temporal.commit(prepared),"history commits once");
    ++info.sequence;check(temporal.prepare(info,prepared,error)&&!prepared.reset,"continuous frame keeps history");
    auto stale=prepared;check(temporal.prepare(info,prepared,error)&&!temporal.commit(stale),"stale preparation cannot commit");
    check(temporal.commit(prepared),"latest preparation commits");
    info.sequence+=2;check(temporal.prepare(info,prepared,error)&&prepared.reset,"skipped frame resets");
    temporal.commit(prepared);++info.sequence;info.camera_cut=true;
    check(temporal.prepare(info,prepared,error)&&prepared.reset,"camera cut resets");
    temporal.commit(prepared);++info.sequence;info.camera_cut=false;info.render={960,540};
    check(temporal.prepare(info,prepared,error)&&prepared.reset,"render resize resets");
    temporal.commit(prepared);++info.sequence;temporal.invalidate();
    check(temporal.prepare(info,prepared,error)&&prepared.reset,"explicit invalidation resets");
    auto pending=prepared;
    info.camera_near=info.camera_far;check(!temporal.prepare(info,prepared,error),"invalid projection rejected");
    check(!prepared.ticket&&!temporal.commit(prepared)&&!temporal.commit(pending),"failed preparation cancels pending history");
    std::printf("FSR temporal: %u checks passed\n",checks);
}
