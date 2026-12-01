#include "platform/goal_render_trace.hpp"
#include <fstream>
#include <iterator>
#include <cstdlib>
using outrun::platform::GoalRenderTrace;
static unsigned checks;
static void check(bool value,const char* name){++checks;if(!value){std::fprintf(stderr,"FAIL: %s\n",name);std::exit(1);}}
int main(){
    auto trace=std::make_unique<GoalRenderTrace>();
    trace->path="goal-render-trace-test.log";
    auto begin=[&](unsigned frame,unsigned pause,unsigned mode=19){return trace->begin(true,frame,mode,1,20,579,pause,120,1,1,.5f,50);};
    auto* moving=begin(100,0);check(moving&&moving->phase==9,"Capture moving arcade goal phase");
    GoalRenderTrace::Entry draw;draw.resource=0x1c;draw.node=0x123;draw.world[0]=0x3f800000;
    moving->record(draw);
    auto* next=begin(101,0);check(next&&next!=moving,"Each pending flush retains its own frame storage");
    moving->record(draw);check(moving->entries.load()==2&&next->entries.load()==0,"Late asynchronous entry stays with its original frame");
    auto* paused=begin(102,1);check(paused&&paused->phase==10,"Pause has a distinct snapshot phase");
    auto* resumed=begin(103,0);check(resumed&&resumed->phase==11,"Resumed geometry has a distinct phase");
    for(unsigned i=0;i<GoalRenderTrace::EntriesPerFrame+5;++i)resumed->record(draw);
    GoalRenderTrace::GpuEntry packet;packet.source_constants=GoalRenderTrace::hash(draw.world);packet.uploaded_constants=draw.world;
    resumed->record_gpu(packet);
    packet.uniform_buffer=1;packet.source_wvp=GoalRenderTrace::hash(draw.world);packet.uploaded_wvp=draw.world;
    resumed->record_gpu(packet);
    check(resumed->gpu_constant_mismatches.load()==0,"Uploaded world-view-projection matches c64..c67");
    packet.uploaded_wvp[0]^=1u;resumed->record_gpu(packet);
    check(resumed->gpu_constant_mismatches.load()==1,"A stale uploaded c64 matrix is detected independently of c0");
    for(unsigned i=104;i<2000;++i)begin(i,0);
    check(trace->captured[11]==GoalRenderTrace::FramesPerPhase,"Long-running goal stays bounded");
    auto* pc=trace->begin(true,2000,19,1,20,579,0,120,1,0,1.f,0);
    check(pc&&pc->phase==5&&trace->captured[11]==GoalRenderTrace::FramesPerPhase,"PC/arcade model switching preserves both sets of snapshots");
    check(resumed->entries.load()==GoalRenderTrace::EntriesPerFrame+5,"Overflow is counted without overwriting retained entries");
    trace->begin(false,2001,34,1,20,579,0,120,1,1,1.f,0);
    check(!trace->current&&trace->dump_requested,"Leaving the goal requests a safe deferred dump");
    check(trace->dump(),"Snapshot serializes after workers settle");
    auto* palm=trace->begin(true,2002,16,1,0,40,0,60,1,1,1.f,0);
    check(palm&&palm->phase==18,"Palm Beach has independent diagnostic storage");
    check(trace->captured[9]>0,"Capturing Palm Beach preserves the Cape Way evidence");
    std::array<std::uint8_t,68*16> memory{};
    GoalRenderTrace::GpuEntry uploaded;uploaded.constant_memory=memory.data();palm->record_gpu(uploaded);
    palm->verify_gpu_uploads();check(palm->final_constant_checks==1&&!palm->final_constant_mismatches,"Retained uploads stay valid through the entire scene");
    memory[64*16]=1;palm->verify_gpu_uploads();
    check(palm->final_constant_mismatches==1,"A later draw overwriting an earlier WVP upload is detected");
    std::ifstream file(trace->path);const std::string contents((std::istreambuf_iterator<char>(file)),{});file.close();
    check(contents.find("frame=100 ")!=std::string::npos&&contents.find("frame=103 ")!=std::string::npos,"Moving and resumed frames survive the whole capture");
    check(contents.find("dropped=5")!=std::string::npos,"Dump exposes truncated entry lists");
    check(contents.find("gpu epoch=")!=std::string::npos&&contents.find("source-c0=")!=std::string::npos,"Dump includes uploaded Vulkan constant evidence");
    const auto path=trace->path;trace->path.clear();trace.reset();std::remove(path.c_str());
    trace=std::make_unique<GoalRenderTrace>();trace->first_frame=1800;trace->last_frame=1900;
    for(unsigned frame=0;frame<1800;++frame)check(!begin(frame,0),"Earlier frames preserve the delayed capture budget");
    auto* delayed=begin(1800,0);
    check(delayed&&delayed->frame==1800&&trace->captured[9]==1,"First requested frame starts a fresh snapshot phase");
    check(!begin(1901,0)&&!trace->current,"Frames after the requested window are not recorded");
    std::printf("goal render trace: %u checks passed\n",checks);
}
