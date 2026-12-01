#include "platform/native_runtime.hpp"
#include "platform/pc_address_view.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/retail_world_file_cache.hpp"
#include <zlib.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <future>
#include <memory>
#include <stdexcept>
#include <thread>
using namespace outrun::platform;
namespace outrun::platform {
std::uint32_t native_scene_owner_geometry_44c310(NativeRuntimeContext&,std::uint32_t,std::uint32_t);
std::uint32_t native_scene_owner_geometry_reset_44c2e0(NativeRuntimeContext&);
}
namespace {
namespace fs=std::filesystem;
unsigned checks{};
constexpr unsigned PathToken=0x5c5200u;
const unsigned char Paths[]="\\world-owner.bin\0\\world-crc.bin\0";
const unsigned CrcToken=PathToken+unsigned(std::strlen(reinterpret_cast<const char*>(Paths)))+1u;
void check(bool ok,const char* text){++checks;if(!ok)throw std::runtime_error(text);}
std::vector<std::uint8_t> geometry(unsigned marker){
    std::vector<std::uint8_t> bytes(8);unsigned size=4;
    std::memcpy(bytes.data(),&size,4);std::memcpy(bytes.data()+4,&marker,4);return bytes;
}
unsigned checksum(const std::vector<std::uint8_t>& bytes){return unsigned(::crc32(0,bytes.data(),uInt(bytes.size())));}
struct Fixture {
    fs::path root;
    Fixture(){
        const char* output=std::getenv("OR2_HOST_TEST_OUTPUT");
        root=fs::absolute((output?fs::path(output):fs::current_path())/
             ("world-file-owner-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())));
        for(const char* side:{"first","second","third","missing"}){
            fs::create_directories(root/side);
            for(const char* name:{"Scripts/bin/Races.bin","Scripts/bin/csc_data_cvt.bin",
                 "Stage/BEAC/coli_CS_BEAC_bin.sz","CARS/obj_plcar_250gto_pmt.sz","Sprite/spr_SPRANI_SUMO_FE_CVT_Exst.sz"})put(side,name,{1});
            put(side,"barrier.bin",{1,2,3});
        }
    }
    void put(const char* side,const char* name,const std::vector<std::uint8_t>& bytes){
        const auto path=root/side/name;fs::create_directories(path.parent_path());std::ofstream file(path,std::ios::binary);
        file.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));check(bool(file),"private asset write");
    }
    ~Fixture(){std::error_code error;fs::remove_all(root,error);}
};
std::unique_ptr<NativeRuntimeContext> context(RetailAssetStore& store){
    auto result=std::make_unique<NativeRuntimeContext>();result->event_function36.retail_assets=&store;return result;
}
void expect_loaded(NativeRuntimeContext& c,const std::vector<std::uint8_t>& expected){
    check(c.start_mode.scene_owner_course_objects[0]==expected,"geometry bytes belong to this store");
    check(c.start_mode.scene_owner_course_object_identities[0].payload_crc32==checksum(expected),"source checksum describes the admitted bytes");
    check(!c.start_mode.scene_owner_fault,"valid geometry has no source fault");
}
void load_cached(NativeRuntimeContext& c){
    native_scene_owner_geometry_reset_44c2e0(c);
    check(native_scene_owner_geometry_44c310(c,CrcToken,0)==1,"cached geometry retains its request transition");
    check(native_scene_owner_geometry_44c310(c,CrcToken,0)==0,"cached geometry completes");
}
void replacement_and_copy(){
    RetailAssetStore original;const auto initial=geometry(0xa1a2a3a4u);
    original.path_cache.emplace("R:world-crc.bin",initial);auto c=context(original);
    load_cached(*c);expect_loaded(*c,initial);
    const auto* address=retail_asset_cached(original,"\\world-crc.bin",false);
    RetailAssetStore copied(original);check(!copied.world_file_cache,"copy does not retain another owner's pending reads or checksum pointers");
    auto cc=context(copied);load_cached(*cc);expect_loaded(*cc,initial);
    for(unsigned i=0;i<8;++i){
        const auto next=geometry(0xb1b2b300u+i);std::vector<RetailModelFile> files(1);
        files[0].cache_key="R:world-crc.bin";files[0].bytes=next;files[0].ok=true;
        retail_asset_replace_model_files(original,files);
        check(retail_asset_cached(original,"\\world-crc.bin",false)==address,"replacement retains the cached vector identity");
        load_cached(*c);expect_loaded(*c,next);
        check(original.world_file_cache->checksums.size()==1,"repeated replacements keep one live checksum entry");
        load_cached(*cc);expect_loaded(*cc,initial);
    }
    copied=original;check(!copied.world_file_cache,"copy assignment drops its old coordinator");
    load_cached(*cc);expect_loaded(*cc,original.path_cache.at("R:world-crc.bin"));
    auto coordinator=copied.world_file_cache;copied=copied;
    check(copied.world_file_cache==coordinator,"self-assignment preserves the live store");
    RetailAssetStore moved(std::move(copied));cc->event_function36.retail_assets=&moved;
    check(moved.world_file_cache==coordinator,"move transfers requests and their cache nodes together");
    load_cached(*cc);expect_loaded(*cc,moved.path_cache.at("R:world-crc.bin"));
}
void asynchronous_owners(Fixture& files){
    const auto a=geometry(0xa1a2a3a4u),b=geometry(0xb1b2b3b4u),third=geometry(0xc1c2c3c4u);
    files.put("first","world-owner.bin",a);files.put("second","world-owner.bin",b);files.put("third","world-owner.bin",third);
    auto first=std::make_unique<RetailAssetStore>();first->root=(files.root/"first").string();
    RetailAssetStore second;second.root=(files.root/"second").string();auto ca=context(*first);auto cb=context(second);
    std::promise<void> started,release;auto began=started.get_future();auto gate=release.get_future().share();
    retail_asset_set_background_spawner([&started,gate](std::function<void()> body){
        std::thread([&started,gate,body=std::move(body)]()mutable{started.set_value();gate.wait();body();}).detach();});
    retail_asset_set_background_synchronous(false);
    const auto ra=native_scene_owner_geometry_44c310(*ca,PathToken,0);began.wait();
    const auto rb=native_scene_owner_geometry_44c310(*cb,PathToken,0);
    RetailAssetStore copy(*first);copy.root=(files.root/"third").string();auto cc=context(copy);
    const auto rc=native_scene_owner_geometry_44c310(*cc,PathToken,0);
    RetailAssetStore moved(std::move(second));cb->event_function36.retail_assets=&moved;
    RetailAssetStore missing;missing.root=(files.root/"missing").string();auto cm=context(missing);
    const auto rm=native_scene_owner_geometry_44c310(*cm,PathToken,0);
    std::weak_ptr<RetailWorldFileCache> old_cache=first->world_file_cache;ca.reset();first.reset();
    auto barrier=retail_asset_guest_path_async(moved,"barrier.bin",false);release.set_value();retail_asset_wait(*barrier);
    check(ra==1&&rb==1&&rc==1&&rm==1,"pending requests do not invent completion");
    check(old_cache.expired(),"destroyed store does not remain in a process-static coordinator");
    check(native_scene_owner_geometry_44c310(*cb,PathToken,0)==0,"moved second owner completes its own read");expect_loaded(*cb,b);
    check(native_scene_owner_geometry_44c310(*cc,PathToken,0)==0,"copy of a pending store obtains its own file");expect_loaded(*cc,third);
    check(native_scene_owner_geometry_44c310(*cm,PathToken,0)==1&&cm->start_mode.scene_owner_fault!=0,"missing source reports a real failure");
    check(!retail_asset_cached(missing,"\\world-owner.bin",false)&&cm->start_mode.scene_owner_course_objects[0].empty(),"failed read publishes no payload");
    check(moved.world_file_cache->reads.empty()&&copy.world_file_cache->reads.empty()&&missing.world_file_cache->reads.empty(),"completed and failed requests release their pending coordinator entries");
    files.put("missing","world-owner.bin",third);auto retry=context(missing);
    check(native_scene_owner_geometry_44c310(*retry,PathToken,0)==1,"new owner can retry after a failed read");
    auto done=retail_asset_guest_path_async(missing,"barrier.bin",false);retail_asset_wait(*done);
    check(native_scene_owner_geometry_44c310(*retry,PathToken,0)==0,"failed path does not poison a later request");expect_loaded(*retry,third);
    retail_asset_set_background_synchronous(true);
}
void reopen_store(Fixture& files){
    RetailAssetStore store;std::string error;
    check(retail_asset_store_open(store,(files.root/"first").string(),&error),"first valid fixture root opens");
    auto c=context(store);native_scene_owner_geometry_44c310(*c,PathToken,0);native_scene_owner_geometry_44c310(*c,PathToken,0);
    std::weak_ptr<RetailWorldFileCache> old=store.world_file_cache;
    check(retail_asset_store_open(store,(files.root/"second").string(),&error),"same store reopens on its new root");
    check(old.expired()&&store.path_cache.empty()&&!store.world_file_cache,"reopen releases cache identities and pending requests");
    auto fresh=context(store);native_scene_owner_geometry_44c310(*fresh,PathToken,0);native_scene_owner_geometry_44c310(*fresh,PathToken,0);expect_loaded(*fresh,geometry(0xb1b2b3b4u));
    const auto expected_root=store.root;
    check(retail_asset_store_open(store,store.root,&error)&&store.root==expected_root,"reopening with its own root preserves that input across reset");
    auto again=context(store);native_scene_owner_geometry_44c310(*again,PathToken,0);native_scene_owner_geometry_44c310(*again,PathToken,0);expect_loaded(*again,geometry(0xb1b2b3b4u));
    auto retained=store.world_file_cache;
    check(!retail_asset_store_open(store,(files.root/"absent").string(),&error)&&!error.empty(),"invalid new root is rejected");
    check(store.root==expected_root&&store.world_file_cache==retained,"a rejected root preserves the live store");
}
}
int main(){try{
    const auto saved=EmbeddedExeRanges[0];EmbeddedExeRanges[0]={PathToken,Paths,sizeof Paths};
    retail_asset_set_background_synchronous(true);Fixture files;replacement_and_copy();asynchronous_owners(files);reopen_store(files);
    EmbeddedExeRanges[0]=saved;
    std::printf("world file lifetime: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){retail_asset_set_background_synchronous(true);std::fprintf(stderr,"world file lifetime: %s\n",e.what());return 1;}}
