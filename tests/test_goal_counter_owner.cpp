// The real goal-car prefix must share its replay cursor with the creation owner.
// A deliberate 80FBE8 frontier remains visible: record/body/tire initialization
// is outside this binding regression and no internal callee is substituted.
#include "platform/native_runtime.hpp"
#include "platform/race_end_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/vehicle_constructor.hpp"
#include "platform/embedded_exe_data.hpp"
#include "platform/bulk_fallback.hpp"
#include "platform/bulk_native.hpp"
#include "system/exe_image.hpp"
#include "driving/pc_x87.hpp"
#include "enhancements/tweaks.hpp"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
using namespace outrun;
namespace {
unsigned checks;
void require(bool value,const char* message) {
    ++checks;
    if(!value) throw std::runtime_error(message);
}
void load_metadata(platform::NativeRuntimeContext& owner) {
    std::vector<unsigned char> data(platform::LegacyEventMetadataFileSize);
    std::memcpy(data.data(),"OR2EVT1",8);
    driving::Bytes metadata(data.data(),data.size());
    metadata.put32(8,platform::LegacyEventMetadataVersion);
    metadata.put32(12,driving::PcEventSlotCount);
    metadata.put32(16,driving::PcEventFunctionTableCount);
    metadata.put32(20,0);
    std::memcpy(data.data()+platform::EventMetadataHeaderSize,
        platform::exe_image_bytes(0x599808,driving::PcEventSlotCount*24),driving::PcEventSlotCount*24);
    std::memcpy(data.data()+platform::EventMetadataHeaderSize+driving::PcEventSlotCount*24,
        platform::exe_image_bytes(0x59be78,driving::PcEventFunctionTableCount*20),driving::PcEventFunctionTableCount*20);
    std::string error;
    require(platform::parse_event_metadata(data.data(),data.size(),owner,&error),"actual EXE event metadata");
    require(owner.event_state.slots[8].work_token==0,"metadata parsing does not fabricate an opened event");
    driving::init_event_control_440bf0(owner.event_state,owner.event_descriptors,owner.event_functions);
    require(owner.event_state.slots[8].work_token==0x7804b0&&owner.event_state.slots[8].flags==0,
        "actual440BF0 publishes the descriptor work while event8 stays closed");
}
void run_case(bool traffic,platform::DrivingDataPack& pack) {
    auto owner=std::make_unique<platform::NativeRuntimeContext>();
    load_metadata(*owner);
    require(platform::vehicle_creation_reset_49fa60(owner->vehicle_creation),"real queue reset");
    unsigned opening_return=0;
    require(platform::native_start_owned_call(*owner,0x440380,nullptr,0,opening_return),"real offline440380 binding");
    const auto& event=owner->event_state.slots[8];
    require(event.work_token==0x7804b0&&event.flags==1&&event.init_callback==0x4a6ed0&&
        event.ctrl_callback==0x4a8330&&event.disp_callback==0x49f3e0&&event.dest_callback==0x49f4e0,
        "440380/440110 opens the actual pending event8 lifecycle");
    require(owner->start_mode.start_bootstrap_event8_setups==1&&
        owner->start_mode.start_bootstrap_records_49fa80==1,"one real setup and queue record");
    auto& car=owner->event_function36.car_select;
    platform::VehicleParameterChoice choice;
    platform::VehicleParameterSelection selection;
    require(platform::vehicle_construct_4a5830(driving::Bytes(car.car_799d18.data(),car.car_799d18.size()),
        owner->vehicle_creation,pack,selection,driving::Bytes(car.shared_83db30.data(),car.shared_83db30.size()),&choice),
        "actual constructor consumes the queued car");
    (void)platform::native_race_area_memory(*owner,nullptr,true);
    auto before=owner->vehicle_creation.object;
    driving::Bytes initial(before.data(),before.size());
    require(initial.u32(0)==8&&initial.u32(4)==0x4081&&initial.u8(0x108)==1&&initial.u8(0x109)==1,
        "actual record and queue cursors");
    require(initial.u32(0x4d0)==0,"existing owner starts with its original slot0 cursor");
    bool entered=false,completed=false,alias=false;
    auto body=[&](platform::PcRaceContext& real) {
        entered=true;
        alias=real.m.mapped(0x841f90,16)&&
            real.m.at(0x841f90,16,true)==owner->vehicle_creation.object.data()+0x4d0;
        driving::pc_matrix_identity(real.matrices);
        driving::pc_matrix_translate_vector(real.matrices,{1,2,3});
        platform::PcRaceCall call{};
        call.pc=0x4a7c50;call.argc=1;call.args[0]=0x7804b0;
        (void)platform::bulk_call(real.m,real.service,call,&real.matrices,nullptr,&platform::bulk_pure_callees());
        completed=true;
    };
    const bool ok=traffic?platform::native_race_traffic_context_run(*owner,body):
        platform::native_race_end_context_run(*owner,body);
    const std::string error=traffic?platform::native_race_traffic(*owner).error:platform::native_race_end(*owner).error;
    // Retain the exact diagnostic frontier in all three before/after variants.
    std::cerr<<(traffic?"TRAFFIC":"END")<<" observed frontier: "<<error<<'\n';
    require(entered&&!ok&&!completed,"the body remains explicitly incomplete");
    if(error.find("0x80fbe8")==std::string::npos)
        throw std::runtime_error("expected real80FBE8 frontier; observed "+error);
    require(alias,"guest counter must alias the existing queue owner, without a parallel mirror");
    auto expected=before;
    driving::Bytes model(expected.data(),expected.size());
    model.put32(0x4d0,1);
    require(owner->vehicle_creation.object==expected,
        "real4A7C50/4A7690 postincrement changes only slot0 across all1248queue bytes");
    require(owner->event_state.slots[8].flags==1,"pending4A6ED0 is not promoted to initialized");
    require(platform::vehicle_creation_reset_49fa60(owner->vehicle_creation),"actual reset after the nonzero cursor");
    model.put8(0x108,0);model.put8(0x109,0);
    std::fill(expected.begin()+0x110,expected.begin()+0x4d0,0);
    require(owner->vehicle_creation.object==expected,
        "49FA60 preserves records and nonzero tail cursor; full1248byte model");
    require(model.u32(0x4d0)==1,"reset retains the actual generated cursor1");
}
}
int main(int argc,char**argv) {try {
    const char* path=argc>1?argv[1]:std::getenv("OR2_EXE");
    require(path&&*path,"OR2_EXE must name the owned executable");
    std::ifstream input(path,std::ios::binary);
    std::vector<unsigned char> pe(std::istreambuf_iterator<char>(input),{}),image;
    std::string error;
    require(platform::exe_image_map_pe(pe,image,&error)&&platform::exe_image_verify(image,&error),"owned executable image");
    platform::exe_image_install(std::move(image));driving::x87_set_control(0x7f);
    for(unsigned i=0;i<unsigned(enhancements::Tweak::Count);++i) enhancements::set_tweak(enhancements::Tweak(i),false);
    enhancements::set_tweak_anisotropy(0);
    platform::DrivingDataPack pack;
    require(platform::parse_driving_data_pack(platform::EmbeddedDrivingData,platform::EmbeddedDrivingDataSize,pack,&error),"real parameter pack");
    unsigned failures=0;
    for(bool traffic:{false,true}) {
        try {run_case(traffic,pack);}
        catch(const std::exception& e) {++failures;std::cerr<<(traffic?"TRAFFIC":"END")<<" counter regression: "<<e.what()<<'\n';}
    }
    std::cout<<"goal counter owner: "<<checks<<" checks; 2 cases; "<<failures<<" failures; full script remains open\n";
    return failures?1:0;
}catch(const std::exception& e){std::cerr<<"counter owner regression: "<<e.what()<<'\n';return 1;}}

