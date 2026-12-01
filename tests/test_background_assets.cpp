#include "platform/retail_asset_store.hpp"
#include <zlib.h>
#include <filesystem>
#include <fstream>
#include <future>
#include <thread>
#include <chrono>
#include <cstdio>
#include <stdexcept>
using namespace outrun::platform;
static unsigned checks=0;
static void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
int main(){try{
    namespace fs=std::filesystem;
    const auto root=fs::temp_directory_path()/("or2-background-assets-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directory(root);
    std::vector<std::uint8_t> expected(1024*1024);for(std::size_t i=0;i<expected.size();++i)expected[i]=std::uint8_t(i*37);
    uLongf size=compressBound(expected.size());std::vector<std::uint8_t> packed(size);
    check(compress2(packed.data(),&size,expected.data(),expected.size(),1)==Z_OK,"Synthetic zlib fixture");packed.resize(size);
    {std::ofstream f(root/"sample.sz",std::ios::binary);f.write(reinterpret_cast<const char*>(packed.data()),packed.size());}
    {std::ofstream f(root/"broken.sz",std::ios::binary);f<<"invalid stream";}
    RetailAssetStore store;store.root=root.string();
    // Music preparation and game asset lookup now resolve paths concurrently.
    // Misses must not race the shared case-insensitive path memoization map.
    fs::create_directories(root/"Mixed/Sub");
    for(unsigned i=0;i<16;++i){std::ofstream f(root/"Mixed/Sub"/("Track"+std::to_string(i)+".bin"));f<<"path fixture";}
    std::atomic<bool> paths_ok{true};std::vector<std::thread> resolvers;
    for(unsigned lane=0;lane<4;++lane)resolvers.emplace_back([&]{
        for(unsigned i=0;i<64;++i){
            const auto path=retail_asset_path(store,"mixed/sUB/tRACK"+std::to_string(i%16)+".BIN");
            std::ifstream file(path);std::string line;std::getline(file,line);
            if(line!="path fixture")paths_ok=false;
        }
    });
    for(auto& resolver:resolvers)resolver.join();
    check(paths_ok,"Concurrent case-resolved paths retain the correct file");

    retail_asset_set_background_synchronous(true);
    auto sync=retail_asset_guest_path_async(store,"\\sample.sz",true);
    check(sync->done&&sync->ok&&sync->bytes==expected,"Synchronous decoded reference");
    std::promise<std::thread::id> started;auto thread_id=started.get_future();
    std::promise<void> release;auto gate=release.get_future().share();
    const auto caller=std::this_thread::get_id();
    std::promise<void> ended;auto worker_ended=ended.get_future();
    retail_asset_set_background_spawner([&started,&ended,gate](std::function<void()> body){
        std::thread([&started,&ended,gate,body=std::move(body)]()mutable{started.set_value(std::this_thread::get_id());gate.wait();body();ended.set_value();}).detach();});
    retail_asset_set_background_synchronous(false);
    auto async=retail_asset_guest_path_async(store,"\\sample.sz",true);
    check(thread_id.get()!=caller,"Asset IO worker is distinct from game thread");
    const bool was_pending=!async->done;
    const bool cache_untouched=store.file_reads==0&&store.path_cache.empty();
    release.set_value(); // Always open the gate before asserting.
    check(was_pending&&cache_untouched,"Submitting read returns before worker IO; game cache untouched");
    retail_asset_wait(*async);check(async->done&&async->ok&&async->bytes==sync->bytes,"Async inflate matches synchronous bytes exactly");
    const auto* cached=retail_asset_cache_read(store,*async);
    check(cached&&*cached==expected&&store.file_reads==1,"Completed read enters cache on caller only");
    check(retail_asset_cache_read(store,*async)==cached&&store.file_reads==1,"Same result registered once");
    std::vector<std::shared_ptr<RetailBackgroundRead>> pending;
    for(unsigned i=0;i<64;++i)pending.push_back(retail_asset_guest_path_async(store,"sample.sz",i%2==0));
    for(unsigned i=0;i<pending.size();++i){retail_asset_wait(*pending[i]);check(pending[i]->ok&&pending[i]->bytes==(i%2==0?expected:packed),"Queued raw and decoded reads keep request ownership");}
    auto missing=retail_asset_guest_path_async(store,"missing.sz",true);retail_asset_wait(*missing);
    check(missing->done&&!missing->ok&&!missing->error.empty(),"Missing file completes with an error");
    auto broken=retail_asset_guest_path_async(store,"broken.sz",true);retail_asset_wait(*broken);
    check(broken->done&&!broken->ok&&!retail_asset_cache_read(store,*broken),"Corrupt zlib fails without registering bytes");
    auto invalid=retail_asset_guest_path_async(store,"../sample.sz",true);
    check(invalid->done&&!invalid->ok,"Invalid path rejected before worker submission");
    auto recovery=retail_asset_guest_path_async(store,"sample.sz",true);retail_asset_wait(*recovery);
    check(recovery->ok&&recovery->bytes==expected,"Worker remains usable after failed requests");
    // Quitting: the worker returns, so a platform can join its thread (Switch .bss stacks, hbl 2347-0026).
    retail_asset_background_stop();
    check(worker_ended.wait_for(std::chrono::seconds(5))==std::future_status::ready,"Stop: the worker thread returns");
    auto after_stop=retail_asset_guest_path_async(store,"sample.sz",true);
    check(after_stop->done&&after_stop->ok&&after_stop->bytes==expected,"After stop a read completes inline");
    retail_asset_set_background_synchronous(true);
    retail_asset_set_background_spawner([](std::function<void()> body){std::thread(std::move(body)).detach();});
    for(unsigned i=0;i<16;++i)fs::remove(root/"Mixed/Sub"/("Track"+std::to_string(i)+".bin"));
    fs::remove(root/"Mixed/Sub");fs::remove(root/"Mixed");
    fs::remove(root/"sample.sz");fs::remove(root/"broken.sz");fs::remove(root);
    std::printf("Background retail assets: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
