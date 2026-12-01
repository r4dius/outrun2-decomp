#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/native_runtime.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/vehicle_preview_init.hpp"
#include "enhancements/tweaks.hpp"
#include "system/exe_image.hpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace outrun;
namespace { unsigned checks;
void check(bool ok,const char* text){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",text);std::exit(1);}}
}
int main(int argc,char**argv){
#if !OR2_ENHANCEMENTS
    (void)argc;(void)argv;std::puts("reflection_resize: enhancements disabled");return 0;
#else
    check(argc==2&&platform::exe_image_autoload(),"Retail root and reference image");
    platform::RetailAssetStore store;std::string error;
    check(platform::retail_asset_store_open(store,argv[1],&error),"Retail assets open");
    std::vector<std::uint8_t> bytes;
    check(platform::retail_asset_read_relative_inflated(store,platform::VehicleResourcePaths[0],bytes,128u<<20,&error),"Car bank read");
    platform::PcSoftD3D9Device device(64,48);device.count_only=true;
    platform::PcSceneRenderer scene(device);
    check(scene.load_bank(platform::VehicleResourceIds[0],bytes,error),"Car bank loaded");
    auto context=std::make_unique<platform::NativeRuntimeContext>();
    enhancements::set_tweak_reflection_size(16);(void)enhancements::tweak_reflection_size_take_change();
    platform::native_car_reflection_init(scene);
    const auto token=platform::VehicleResourceIds[0]<<16;
    auto slot=scene.bank_resources(platform::VehicleResourceIds[0]);auto table=slot->view();
    const auto address=table.u32(slot->texture_table_24);
    const auto original=table.u32(address);device.add_ref(original);
    auto cube=scene.globals().w(0x8a89f4);
    check(scene.texture_swap_406630(token,cube),"Resident car uses the live cube");
    check(scene.texture_swap_406630(0x2200000u,cube),"Deferred bank also uses the cube");
    for(unsigned size:{32u,64u,32u}){
        enhancements::set_tweak_reflection_size(size);
        check(platform::native_car_reflection_leaf(*context,scene),"Settings rebuild the reflection producer");
        const auto next=scene.globals().w(0x8a89f4);
        check(next!=cube&&next,"Reflection cube recreated");
        check(table.u32(address)==next,"Car material follows the new reflection cube without RETRY");
        check(scene.pending_swaps_406630.size()==1&&scene.pending_swaps_406630.front().second==next,"Deferred materials follow the same new cube");
        unsigned w=0,h=0;
        check(device.texture_level_size(next,0,w,h)&&w==size&&h==size,"Selected reflection size is live");
        check(!device.texture_level_size(cube,0,w,h),"Old frozen cube has no remaining owners");
        check(platform::native_car_reflection_leaf(*context,scene)&&scene.globals().w(0x8a89f4)==next,"No rebuild without another size change");
        cube=next;
    }
    check(scene.texture_swap_406630(token,original),"Original material restored");device.release(original);
    check(device.errors.empty(),"No device errors");
    std::printf("reflection_resize: %u checks passed\n",checks);
#endif
}
