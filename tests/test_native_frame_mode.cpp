#include "platform/native_runtime.hpp"
#include "platform/pc_network.hpp"
#include "enhancements/frame_rate.hpp"
#include <cstdint>
#include <cstdio>
#include <memory>
using namespace outrun;
namespace {
struct Trace {
    std::uint32_t players{},inputs{},budget{},first_counter{},frame_starts{};
    std::int64_t now{};
    const platform::NativeRuntimeContext* context{};
};
std::uint32_t setup(void*,std::uint32_t,const std::uint32_t*,std::size_t){return 0;}
std::uint32_t frame(void* p,std::uint32_t pc,const std::uint32_t* a,std::size_t n){
    auto& t=*static_cast<Trace*>(p);
    if(pc==0x449430u){if(!t.frame_starts)t.first_counter=t.context->frame_state.frame_counter_95af0c;++t.frame_starts;}
    if(pc==0x455c20u)return t.players;
    if(pc==0x453bb0u)++t.inputs;
    if(pc==0x43fa10u&&n==1)t.budget=a[0];
    return 0;
}
float elapsed(void*,std::uint32_t){return 100.f;}
std::int64_t clock_query(void* p,std::uint32_t import){
    if(import==0x596104u)return 6000;
    auto& t=*static_cast<Trace*>(p);t.now+=300;return t.now;
}
void cleanup(void*,std::uint32_t,std::uint32_t,std::uint32_t){}
bool more(void*,std::uint32_t){return false;}
// Original 417C85..417CBD: unsigned player count >1, or modes 24/32/36,
// chooses one tick. Other modes consume the three ticks of this clock fixture.
bool single_tick(std::uint32_t mode,std::uint32_t players){
    return players>1u||mode==24u||mode==32u||mode==36u;
}
}
int main(){
    enhancements::set_display_rate(60);
    unsigned checks=0,failures=0;
    for(bool native_owner:{true,false})for(unsigned initial:{16u,32u})
    for(unsigned live=0;live<platform::NativeModeCount;++live)
    for(unsigned players:{0u,1u,2u,0xffffffffu})
    for(std::uint32_t initial_counter:{0u,17u,0xffffffffu}){
        auto owner=std::make_unique<platform::NativeRuntimeContext>();auto& c=*owner;
        c.loop_setup_state.mode_78026c=initial;c.mode_state.current=live;
        c.game_mode.game_variant=5;c.timing_state.gate_8a8cc8=1;
        c.frame_state.frame_counter_95af0c=initial_counter;
        Trace trace;trace.players=players;trace.context=&c;
        driving::PcRuntimeTimingServices417890 clock{&trace,clock_query};
        platform::NativeRuntimeLoopServices s;
        s.setup={nullptr,setup};s.frame={&trace,frame,elapsed,nullptr,&clock};
        s.cleanup={nullptr,cleanup};s.user=&trace;s.continue_running=more;
        s.use_native_mode_control=native_owner;
        platform::run_native_frame_loop(c,s);
        const unsigned mode=native_owner?live:initial;
        const unsigned expected=single_tick(mode,players)?1u:3u;
        ++checks;
        if(trace.inputs!=expected||trace.budget!=expected||c.completed_frames!=1u||
           trace.frame_starts!=1u||trace.first_counter!=std::uint32_t(initial_counter+1u)||
           c.frame_state.frame_counter_95af0c!=std::uint32_t(initial_counter+2u)||c.frame_state.mode_78026c!=mode){
            ++failures;
            std::fprintf(stderr,"frame mode owner=%u initial=%u live=%u players=%u: expected %u ticks, got %u; frame mode=%u counter=%u first=%u final=%u\n",
                unsigned(native_owner),initial,live,players,expected,trace.inputs,c.frame_state.mode_78026c,
                initial_counter,trace.first_counter,c.frame_state.frame_counter_95af0c);
        }
        owner.reset();
        ++checks;
        if(platform::native_network_mapped()||platform::native_network_view(0x7df108u,1u)){
            ++failures;
            std::fprintf(stderr,"network mappings outlived their runtime owner\n");
        }
    }
    std::printf("native frame mode: %u checks, %u failures\n",checks,failures);
    return failures?1:0;
}
