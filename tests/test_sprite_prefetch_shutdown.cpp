#include "platform/native_runtime.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/sprite_2d_runtime.hpp"
#include "enhancements/tweaks.hpp"
#include <chrono>
#include <filesystem>
#include <memory>
#include <thread>

int main(int argc,char**){
    namespace fs=std::filesystem;
    namespace pf=outrun::platform;
    const auto dir=fs::temp_directory_path()/("outrun-sprite-prefetch-shutdown-"+
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    outrun::enhancements::tweaks_load((dir/"options.ini").string());
    pf::RetailAssetStore store;store.root=dir.string();
    const auto* xst=pf::native_sprite2d_xst_path(0x47u);
    const auto* ani=pf::native_sprite2d_ani_path(0x47u);
    if(!xst||!ani)return 1;
    store.path_cache[std::string("I:")+xst]={0};
    store.path_cache[std::string("I:")+ani]={0};
    auto context=std::make_unique<pf::NativeRuntimeContext>();
    context->event_function36.retail_assets=&store;
    auto& sprite=pf::native_sprite2d(*context);
    for(const auto bank:{0x44u,0x2cu,0u,3u})sprite.bank_status[bank]="test: already loaded";
    pf::native_sprite2d_boot_prefetch(*context);
    // The queued empty bank starts the worker; let it reach its idle wait before exit.
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    if(argc>1){
        pf::native_sprite2d_shutdown_prefetch();
        pf::native_sprite2d_shutdown_prefetch();   // safe when already stopped
        pf::native_sprite2d_boot_prefetch(*context);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        pf::native_sprite2d_shutdown_prefetch();
    }
    context.reset();
    fs::remove(dir);
    return 0;
}
