// Port: the production replay body of a native course batch (switch/source/switch_native_course_replay.hpp,
// the one the Switch device runs) on a recording software device: per-draw state at each DIP, override
// resets, active/inactive sampler history, alpha pass, animated streams, constants, final restoration.
#include "switch_native_course_replay.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include <cstdio>
#include <cstring>
#include <stdexcept>
using namespace outrun::platform;
using namespace outrun::switch_runtime;
namespace {
unsigned checks;
void need(bool condition,const char* text){++checks;if(!condition)throw std::runtime_error(text);}
struct Seen {
    std::array<std::uint32_t,6> args{};std::uint32_t vs{},ps{},decl{},indices{};
    std::array<std::uint32_t,256> render{};std::array<std::uint32_t,8> textures{};
    std::array<std::array<std::uint32_t,14>,3> sampler{};
    PcD3D9StateDevice::Stream stream0{},stream1{};std::array<float,4> c20{},p3{};
};
struct Recorder:PcSoftD3D9Device {
    Recorder():PcSoftD3D9Device(8,8){}
    std::vector<Seen> seen;
    std::uint32_t draw_indexed_primitive(std::uint32_t type,std::int32_t base,std::uint32_t minimum,std::uint32_t vertices,std::uint32_t start,std::uint32_t count)override{
        Seen s;s.args={type,std::uint32_t(base),minimum,vertices,start,count};s.vs=vertex_shader;s.ps=pixel_shader;s.decl=declaration;s.indices=indices;
        s.render=render;for(unsigned t=0;t<8&&t<textures.size();++t)s.textures[t]=textures[t];
        for(unsigned t=0;t<3;++t)for(unsigned k=0;k<14;++k)s.sampler[t][k]=sampler[t][k];
        s.stream0=streams[0];s.stream1=streams[1];s.c20=vs_constants[20];s.p3=ps_constants[3];
        seen.push_back(s);return 0;
    }
};
NativeCourseProgram program(std::uint32_t vs,std::uint32_t texture,std::uint32_t render_word){
    NativeCourseProgram p;p.vertex_shader=vs;p.pixel_shader=vs+1;p.declaration=vs+2;
    p.render_mask[0]=1u<<7;p.render[7]=render_word;   // state 7 owned by the program
    p.textures={texture,0,0};for(unsigned k=0;k<14;++k)p.samplers[0][k]=100+k;
    for(unsigned k=0;k<14;++k)p.samplers[1][k]=900+k;   // stage 1 untextured: never applied
    return p;
}
NativeCourseDraw draw(std::uint32_t program,std::uint32_t frames=1u){
    NativeCourseDraw d;d.vertex_buffers={11,12,13,14};d.frames=frames;d.index_buffer=21;d.stride=36;d.program=program;
    d.base_vertex=3;d.vertices=8;d.start=6;d.count=4;return d;
}
}
int main(){try{
    Recorder dev;
    // Logical state before the batch (as the relay mirror holds it).
    dev.set_render_state(7,0x70);dev.set_render_state(9,0x90);dev.set_render_state(15,0x150);
    dev.set_sampler_state(0,3,0x33);dev.set_sampler_state(1,5,0x55);dev.set_texture(0,77);dev.set_texture(1,78);
    dev.set_stream_source(0,41,0,20);dev.set_stream_source(1,42,0,20);dev.set_indices(43);
    float before[4]={9,9,9,9};dev.set_vertex_shader_constant_f(20,before,1);dev.set_pixel_shader_constant_f(3,before,1);
    const auto initial_render=dev.render;const auto initial_sampler=dev.sampler;const auto initial_textures=dev.textures;
    const auto initial_stream0=dev.streams[0],initial_stream1=dev.streams[1];const auto initial_vs=dev.vs_constants;const auto initial_ps=dev.ps_constants;
    NativeCourseOwner owner;owner.live=true;
    owner.programs={program(1,51,0x71),program(4,52,0x72)};
    owner.meshes.resize(1);owner.meshes[0].resize(2);
    owner.meshes[0][0][0]={draw(0),draw(0),draw(1)};          // opaque: program 0, 0, then 1
    owner.meshes[0][0][1]={draw(1)};                          // alpha pass
    owner.meshes[0][1][0]={draw(0,3u)};                       // animated, 3 frames
    NativeCourseBatch batch;batch.pass=0;batch.context_render=dev.render;batch.context_mask.fill(~0u);
    batch.values={1,2,3,4,5,6,7,8};
    batch.constants={{0,20,1,0},{1,3,1,4}};                  // instance c20, draw-input p3
    batch.render={{9,0x99}};batch.samplers={{0,3,0x3a},{0,10,16}};
    NativeCourseDrawInputs d0;d0.draw=0;d0.constants={1,2};d0.render={0,1};d0.samplers={0,2};
    batch.inputs={d0};
    NativeCourseInstance a;a.object=0;a.mesh=0;a.constants={0,1};a.draws={0,1};
    NativeCourseInstance anim;anim.object=0;anim.mesh=1;anim.animation_frame=7;   // 7 % 3 = 1
    batch.instances={a,anim};
    bool restored=false;
    const auto drawn=native_course_replay(dev,owner,batch,[&]{restored=true;});
    need(drawn==4&&dev.seen.size()==4&&restored,"Draw count / restoration hook");
    const auto& s0=dev.seen[0];const auto& s1=dev.seen[1];const auto& s2=dev.seen[2];const auto& s3=dev.seen[3];
    need(s0.args==std::array<std::uint32_t,6>{5,3,0,8,6,4},"DIP arguments");
    need(s0.vs==1&&s0.ps==2&&s0.decl==3&&s0.indices==21&&s0.textures[0]==51,"Program bindings");
    need(s0.render[7]==0x71&&s0.render[9]==0x99&&s0.render[15]==0x150,"Program, override and context render words");
    need(s0.sampler[0][3]==0x3a&&s0.sampler[0][10]==16&&s0.sampler[0][4]==104,"Stage-0 record and sampler overrides");
    need(s0.sampler[1][5]==0x55&&s0.textures[1]==0,"Untextured stage keeps its sampler history");
    need(s0.c20==std::array<float,4>{1,2,3,4}&&s0.p3==std::array<float,4>{5,6,7,8},"Instance and per-draw constants");
    need(s0.stream0.buffer==11&&s0.stream0.stride==36&&s0.stream1.buffer==42,"Static draw: stream 1 untouched");
    need(s1.render[9]==0x90,"Render override reset to the context word on the next draw");
    need(s1.sampler[0][3]==103&&s1.sampler[0][10]==110,"Sampler overrides reset to the program record");
    need(s2.vs==4&&s2.render[7]==0x72&&s2.textures[0]==52,"Program change");
    need(s3.stream0.buffer==12&&s3.stream1.buffer==13&&s3.stream1.stride==36,"Animated frame 7 % 3 and the next frame");
    need(dev.render==initial_render&&dev.sampler==initial_sampler&&dev.textures==initial_textures,"Render/sampler/texture restoration");
    need(dev.streams[0].buffer==initial_stream0.buffer&&dev.streams[1].buffer==initial_stream1.buffer&&dev.indices==43,"Stream/index restoration");
    need(dev.vs_constants==initial_vs&&dev.ps_constants==initial_ps,"Constant restoration");
    need(dev.vs_dirty_lo<=20u&&dev.vs_dirty_hi>=21u,"Restored VS register re-uploaded");
    {   // A batch that leaves every VS register as it found it adds nothing to the pending upload.
        Recorder quiet;quiet.vs_dirty_lo=256u;quiet.vs_dirty_hi=0u;NativeCourseBatch none=batch;none.clear();
        NativeCourseInstance i;i.object=0;i.mesh=0;none.instances={i};
        (void)native_course_replay(quiet,owner,none,[]{});
        need(quiet.vs_dirty_lo==256u&&quiet.vs_dirty_hi==0u,"No VS upload when nothing differs");
        Recorder pending;pending.vs_dirty_lo=40u;pending.vs_dirty_hi=42u;
        (void)native_course_replay(pending,owner,none,[]{});
        need(pending.vs_dirty_lo==40u&&pending.vs_dirty_hi==42u,"Pending VS interval kept");
    }
    // Alpha pass: its own draws, submitted order.
    dev.seen.clear();batch.pass=1;NativeCourseInstance alpha;alpha.object=0;alpha.mesh=0;batch.clear();batch.instances={alpha};
    need(native_course_replay(dev,owner,batch,[]{})==1&&dev.seen.size()==1&&dev.seen[0].vs==4,"Alpha pass draws its own list");
    std::printf("switch native course replay: %u checks passed\n",checks);
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"switch native course replay: %s\n",e.what());return 1;}}
