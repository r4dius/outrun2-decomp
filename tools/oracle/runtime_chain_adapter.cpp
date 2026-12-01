#include "runtime_chain_adapter.hpp"
#include "system/exe_image.hpp"
#include "platform/native_runtime.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/race_requests.hpp"
#include "platform/race_variant_owners.hpp"
#include "platform/race_traffic_runtime.hpp"
#include <cstring>
#include <stdexcept>
using namespace outrun;
struct RuntimeC2cChain::Impl {
    platform::NativeRuntimeContext context;
    std::array<std::uint8_t,Size> bytes{};
    void call(unsigned pc,unsigned object,unsigned argument){
        bool handled=false;
        const bool ok=platform::native_race_traffic_context_run(context,[&](platform::PcRaceContext& ctx){
            ctx.m.map(Base,bytes.data(),bytes.size());
            platform::PcRaceCall call{};call.pc=pc;call.ecx=object;call.argc=1;call.args[0]=argument;
            unsigned result{};handled=platform::race_requests_native(ctx,call,result);
        });
        if(!ok||!handled)throw std::runtime_error("runtime chain native producer failed");
    }
};
RuntimeC2cChain::RuntimeC2cChain():impl_(std::make_unique<Impl>()){
    if(!platform::exe_image_autoload())throw std::runtime_error("runtime chain requires the original read-only image");
    impl_->context.mode_state.current=16;impl_->context.game_mode.game_variant=5;
    active(true);
    (void)platform::native_race_area_memory(impl_->context,nullptr,true); // normal AREA constants/owner bindings
}
RuntimeC2cChain::~RuntimeC2cChain()=default;
void RuntimeC2cChain::reset(){impl_->call(0x481250,0x7f9460,1);}
void RuntimeC2cChain::active(bool enabled){impl_->context.start_mode.manager_state_7f94c0=enabled?1:0;}
void RuntimeC2cChain::request(unsigned phase){
    auto& t=platform::native_race_traffic(impl_->context);
    driving::Bytes manager(t.requests_7f9460.data(),t.requests_7f9460.size());
    manager.put32(0x80,Row);manager.put32(0x7660,Car);
    driving::Bytes fixture(impl_->bytes.data(),impl_->bytes.size());
    fixture.put32(Object-Base+4,0x7f9460);fixture.put32(Object-Base+8,17);
    fixture.put32(Row-Base+8,phase);fixture.put32(Row-Base+0x58,Record);
    fixture.put32(Record-Base,17); // marker absent and grade != 6: no sound/score service
    impl_->call(0x50b4f0,Object,0);
}
unsigned RuntimeC2cChain::grip_bits() const{
    const float grip=platform::race_player_car_slip_inputs(impl_->context).assist_state;
    unsigned bits;std::memcpy(&bits,&grip,4);return bits;
}
void RuntimeC2cChain::step(bool historical_stale_copy){
    auto input=platform::race_player_car_slip_inputs(impl_->context);
    if(historical_stale_copy)input.assist_state=0; // detector control only; reproduces C55
    driving::Bytes fixture(impl_->bytes.data(),impl_->bytes.size());
    driving::slip_angle_ctrl(fixture.sub(Car-Base,0x1000),fixture.sub(Body-Base,0x800),fixture.sub(Params-Base,0x2600),input);
}
std::array<std::uint8_t,RuntimeC2cChain::Size>& RuntimeC2cChain::arena(){return impl_->bytes;}

struct RuntimeModeChain::Impl {
    platform::NativeRuntimeContext c;
    std::array<unsigned,16> calls{};
    int fire{-1};unsigned request{};bool drop{};
    static void observe(void* user,unsigned token,unsigned,platform::NativeModePhase phase){
        auto& s=*static_cast<Impl*>(user);
        if(s.calls[0]>=15)throw std::runtime_error("native mode callback trace overflow");
        s.calls[++s.calls[0]]=token;
        if(int(phase)==s.fire&&!s.drop){s.c.mode_state.requested=s.request;s.c.mode_state.transition_pending=1;}
    }
};
RuntimeModeChain::RuntimeModeChain():impl_(std::make_unique<Impl>()){
    for(unsigned mode=0;mode<platform::NativeModeCount;++mode)
        impl_->c.mode_descriptors[mode]={0,callback(mode,0),callback(mode,1),callback(mode,2)};
}
RuntimeModeChain::~RuntimeModeChain()=default;
void RuntimeModeChain::initialize(const std::array<unsigned,7>& a){
    auto& s=impl_->c.mode_state;s.snapshot_destination=a[0];s.snapshot_source=a[1];s.requested=a[2];s.current=a[3];s.previous=a[4];s.transition_pending=a[5];s.exit_byte_unknown=std::uint8_t(a[6]);
}
void RuntimeModeChain::step(unsigned snapshot,int external,int fire,unsigned requested,bool drop){
    auto& p=*impl_;auto& s=p.c.mode_state;p.calls.fill(0);s.snapshot_source=snapshot;s.exit_byte_unknown=0xa5;
    if(external>=0){s.requested=unsigned(external);s.transition_pending=1;}
    p.fire=fire;p.request=requested;p.drop=drop;
    if(!platform::native_runtime_mode_control(p.c,{&p,Impl::observe}))throw std::runtime_error("native mode chain rejected a valid mode");
}
std::array<unsigned,7> RuntimeModeChain::state()const{
    const auto& s=impl_->c.mode_state;return {s.snapshot_destination,s.snapshot_source,s.requested,s.current,s.previous,s.transition_pending,s.exit_byte_unknown};
}
std::array<unsigned,16> RuntimeModeChain::trace()const{return impl_->calls;}

unsigned RuntimeModeChain::fight_state(unsigned value,unsigned selection){
    auto& c=impl_->c;c.start_mode.scene_state_8421c0=value;
    c.start_mode.scene_state_8421c0_known=true;c.start_mode.selection_active_836374=selection;
    return platform::native_race_attack_value(c,0x4b00d0,nullptr,0);
}

unsigned RuntimeModeChain::frontend_gate(unsigned mode,unsigned variant,unsigned value){
    auto& c=impl_->c;c.mode_state.current=mode;c.game_mode.game_variant=variant;
    c.event_function36.runtime=&c;c.event_function36.title_game_mode_78026c=mode;
    c.race.camera_override.override_82e7d8=std::int32_t(value);
    return platform::native_frontend_gate_inputs(c.event_function36).external_block_82e7d8;
}
