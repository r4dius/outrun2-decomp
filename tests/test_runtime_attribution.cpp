#ifdef OR2_TEST_ATTRIBUTION_COMPILED_OUT
#undef OR2_GAMEPLAY_DIAGNOSTICS
#define OR2_GAMEPLAY_DIAGNOSTICS 0
#define OR2_SWITCH_RELEASE 1
#undef OR2_DEV_HOST_HOOKS
#undef OR2_DEV_REPLAY
#undef OR2_HOST_NRO
#undef OR2_MAC_HOST
#endif
#include "system/runtime_attribution.hpp"
#include "system/cpu_input_liveness.hpp"
#ifdef OR2_TEST_ATTRIBUTION_COMPILED_OUT
static_assert(!outrun::platform::RuntimeAttributionAvailable,"compiled-out fixture must model an ordinary shipped runtime");
static_assert(!outrun::platform::CpuInputReferenceAvailable,"shipped fixture must omit eager input reference");
#endif
#ifndef OR2_TEST_ATTRIBUTION_COMPILED_OUT
#include "platform/native_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include "platform/race_end_runtime.hpp"
#include "platform/race_sound_runtime.hpp"
#include "platform/race_hud_runtime.hpp"
#include <memory>
#include <optional>
#include <vector>
#endif
#include <cstdio>
#include <map>
#include <stdexcept>
using namespace outrun::platform;
namespace {
unsigned checks{};
void require(bool ok,const char* text){++checks;if(!ok)throw std::runtime_error(text);}
struct CounterMap {
    unsigned accesses{},count{};
    unsigned& operator[](std::uint32_t){++accesses;return count;}
};
struct ValueMap {
    unsigned accesses{},value{};std::uint64_t key{};
    unsigned& operator[](std::uint64_t at){++accesses;key=at;return value;}
};
}
int main(){try{
    if constexpr(!CpuInputReferenceAvailable){
        require(cpu_inputs_lazy()&&!cpu_inputs_set_lazy(false)&&cpu_inputs_lazy(),"shipped runtime enables eager input preparation");
    }
    CounterMap counts;
    ValueMap values;
    runtime_attribution_set(false);
    for(unsigned i=0;i<1000;++i)runtime_attribution_count(counts,0x49b2d0);
    require(!counts.accesses,"disabled attribution touches its map");
    for(unsigned i=0;i<1000;++i)runtime_attribution_value(values,std::uint64_t(0xfedcba9800001234ull),i);
    require(!values.accesses,"disabled attribution touches its value-history map");
    if constexpr(RuntimeAttributionAvailable){
        require(runtime_attribution_set(true)&&runtime_attribution_enabled(),"available attribution cannot be enabled");
        for(unsigned i=0;i<7;++i)runtime_attribution_count(counts,0x49b2d0);
        require(counts.accesses==7&&counts.count==7,"explicit counters miss calls");
        runtime_attribution_value(values,std::uint64_t(0xfedcba9800001234ull),51u);
        require(values.accesses==1&&values.key==0xfedcba9800001234ull&&values.value==51,"value history loses its 64-bit key or assignment");
        runtime_attribution_set(false);runtime_attribution_count(counts,0x49b2d0);
        runtime_attribution_value(values,std::uint64_t(1),99u);
        require(counts.accesses==7&&counts.count==7,"turning counters off loses prior counts or keeps touching map");
        require(values.accesses==1&&values.value==51,"turning attribution off changes or accesses prior value history");
    }else{
        require(!runtime_attribution_set(true)&&!runtime_attribution_enabled(),"ordinary runtime enables attribution");
        runtime_attribution_count(counts,0x49b2d0);require(!counts.accesses,"ordinary runtime performs counter work");
        runtime_attribution_value(values,std::uint64_t(1),99u);require(!values.accesses,"ordinary runtime performs value-history work");
    }
#ifndef OR2_TEST_ATTRIBUTION_COMPILED_OUT
    auto context=std::make_unique<NativeRuntimeContext>();
    context->game_mode.start_countdown=321;
    for(bool enabled:{false,true,false}){
        runtime_attribution_set(enabled);std::uint32_t result{};
        require(native_race_traffic_context_run(*context,[&](PcRaceContext& call){PcRaceCall k{};k.pc=0x49b2d0;result=call.service(k);}),"attribution changes actual dispatch completion");
        auto& traffic=native_race_traffic(*context);
        require(result==321&&traffic.last_routed_pc==0x49b2d0,"dispatch value or last-service diagnostics depend on counters");
        const auto found=traffic.routed.find(0x49b2d0);
        require(enabled?(found!=traffic.routed.end()&&found->second==1):
            (found==traffic.routed.end()||found->second==1),"actual map counts include disabled calls");
    }
    // Exercise the real END owner on both a supported query and its adjacent
    // refused entry. Counter policy must not turn either outcome into another.
    for(bool enabled:{false,true,false}){
        auto owner=std::make_unique<NativeRuntimeContext>();
        auto& end=native_race_end(*owner);
        outrun::driving::Bytes boot(end.state.boot_83dae0.data(),end.state.boot_83dae0.size());
        boot.put32(0x14,0x8a37f129u);
        const auto boot_before=end.state.boot_83dae0;
        const auto stats_before=end.state.stats_7d6720;
        const auto book_before=end.state.bookkeeping;
        const auto tables_before=end.state.sp_tables;
        const auto queue_before=owner->vehicle_creation.object;
        runtime_attribution_set(enabled);std::uint32_t result{};bool completed=false;
        require(native_race_end_context_run(*owner,[&](PcRaceContext& call){
            PcRaceCall k{};k.pc=0x49eed0u;k.eax=0x12345678u;result=call.service(k);completed=true;
        }),"attribution changes supported END completion");
        require(completed&&result==0x8a37f129u&&!end.fault,"attribution changes supported END EAX or fault");
        completed=false;
        require(!native_race_end_context_run(*owner,[&](PcRaceContext& call){
            PcRaceCall k{};k.pc=0x453301u;call.service(k);completed=true;
        }),"attribution turns a refused END entry into completion");
        require(!completed&&end.fault==0x453301u&&end.error.find("after service 453301")!=std::string::npos,
            "attribution changes refused END fault or last-service evidence");
        require(end.state.boot_83dae0==boot_before&&end.state.stats_7d6720==stats_before&&
            end.state.bookkeeping==book_before&&end.state.sp_tables==tables_before&&owner->vehicle_creation.object==queue_before,
            "END query/refusal mutates owner bytes when changing counter policy");
        require(enabled?(end.routed.size()==2&&end.routed.at(0x49eed0u)==1&&end.routed.at(0x453301u)==1):end.routed.empty(),
            "END service map touches disabled calls or misses enabled calls");
    }
    std::optional<RaceSoundState> sound_reference;
    std::vector<std::uint8_t> entries_reference,state_reference;
    for(bool enabled:{false,true,false}){
        auto owner=std::make_unique<NativeRuntimeContext>();owner->mode_state.current=32;
        auto& sound=owner->race.sound;sound.audio_ready=[]{return true;};owner->pc_sound.ready=true;
        std::vector<unsigned> effects;sound.effect=[&](unsigned id){effects.push_back(id);return id==0x12;};
        runtime_attribution_set(enabled);
        require(native_race_sound_invoke(*owner,0x424650,nullptr)&&sound.initialized&&!sound.latched,"native sound initialization fails");
        owner->event_state.slots[383].flags=2;
        owner->race.clock.time_842110=100;
        require(native_race_hud_voice_45bd30(*owner,0x12,1,1)==1,"native HUD voice request not accepted");
        owner->race.clock.time_842110=200;
        require(native_race_hud_voice_45bd30(*owner,0x13,1,1)==1,"second native HUD voice request not accepted");
        auto& hud=native_race_hud(*owner);
        require(hud.pending_sounds.empty()&&hud.sounds_enqueued==2&&!hud.sounds_dropped,"attribution changes actual HUD sound draining");
        require(native_race_sound_invoke(*owner,0x424700,nullptr)&&!sound.latched,"native sound control fails");
        require(effects==std::vector<unsigned>{0x12,0x13},"attribution changes actual ordered sound effects");
        require(sound.ics_updates>0&&owner->pc_sound.stats.ics_params==sound.ics_updates,"attribution changes real ICS parameter dispatch");
        require(sound.refused.at(0x13)==1,"disabling successful attribution loses refusal evidence");
        require(enabled?(!sound.ics_last.empty()&&sound.played.at(0x12)==1&&hud.sounds_424940.size()==2):
            (sound.ics_last.empty()&&sound.played.empty()&&hud.sounds_424940.empty()),"report-only sound/HUD history touches disabled calls or misses enabled calls");
        const auto& world=owner->race.car_world;
        const std::vector<std::uint8_t> entries(world.sound_entries_9563e8.begin(),world.sound_entries_9563e8.end()),state(world.sound_state.begin(),world.sound_state.end());
        if(!sound_reference){sound_reference=sound.state;entries_reference=entries;state_reference=state;}
        else require(sound.state.block==sound_reference->block&&sound.state.cheer_95b208==sound_reference->cheer_95b208&&
            sound.state.cheer_95b20c==sound_reference->cheer_95b20c&&sound.state.counter_98abd0==sound_reference->counter_98abd0&&
            sound.state.phase_98abd4==sound_reference->phase_98abd4&&sound.state.surface_780024==sound_reference->surface_780024&&
            sound.state.surface_780028==sound_reference->surface_780028&&entries==entries_reference&&state==state_reference,
            "counter policy changes complete sound owner/queue bytes");
    }
#endif
    runtime_attribution_set(false);
    std::printf("Runtime attribution: %u checks, available=%u; disabled map work absent, dispatch and last service preserved\n",checks,unsigned(RuntimeAttributionAvailable));return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Runtime attribution FAIL: %s\n",e.what());return 1;}}
