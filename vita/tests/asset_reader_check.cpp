#include "platform/retail_asset_store.hpp"
#include "platform/vita_asset_trace.hpp"
#include <cstdlib>
#include <cstring>
#include <new>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <future>
#include <stdexcept>
#include <thread>
#include <zlib.h>
using namespace outrun::platform;
thread_local bool fail_next_allocation=false;
void* operator new(std::size_t bytes){
    if(fail_next_allocation){fail_next_allocation=false;throw std::bad_alloc();}
    if(void* p=std::malloc(bytes?bytes:1))return p;throw std::bad_alloc();
}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
int main(int argc,char** argv){try{
    namespace fs=std::filesystem;
    require(argc==2,"usage: asset_reader_check new-scratch-directory");
    const auto root=fs::absolute(argv[1]);require(!fs::exists(root),"scratch already exists");fs::create_directories(root);
    RetailAssetStore store;store.root=root.string();
    std::vector<std::uint8_t> plain(65536);for(unsigned i=0;i<plain.size();++i)plain[i]=std::uint8_t(i*131u+i/17u);
    uLongf length=compressBound(plain.size());std::vector<std::uint8_t> packed(length);
    require(compress2(packed.data(),&length,plain.data(),plain.size(),6)==Z_OK,"compress fixture");packed.resize(length);
    {std::ofstream f(root/"fixture.sz",std::ios::binary);f.write(reinterpret_cast<const char*>(packed.data()),packed.size());}
    vita_asset_trace=[](const char* event,const char* path,std::size_t){
        if(std::strcmp(event,"begin")==0&&std::strcmp(path,"fault.sz")==0)fail_next_allocation=true;
    };
    std::promise<void> release;auto gate=release.get_future().share();unsigned spawned=0;
    retail_asset_set_background_spawner([&](std::function<void()> body){++spawned;std::thread([gate,body=std::move(body)]{gate.wait();body();}).detach();});
    retail_asset_set_background_synchronous(false);
    auto inflated=retail_asset_guest_path_async(store,"fixture.sz",true);
    auto raw=retail_asset_guest_path_async(store,"fixture.sz",false);
    require(!inflated->done&&!raw->done,"IO ran synchronously on the caller");release.set_value();
    retail_asset_wait(*inflated);retail_asset_wait(*raw);
    require(inflated->ok&&inflated->bytes==plain,"worker inflate differs");require(raw->ok&&raw->bytes==packed,"raw read differs");
    require(retail_asset_cache_read(store,*inflated)&&retail_asset_cache_read(store,*raw),"cache installation failed");
    fs::remove(root/"fixture.sz"); // A cache hit must now succeed without opening a file.
    auto cached_i=retail_asset_guest_path_async(store,"\\FIXTURE.sz",true);
    auto cached_r=retail_asset_guest_path_async(store,"/Fixture.SZ",false);
    require(cached_i->done&&cached_i->ok&&cached_i->bytes==plain&&cached_i->path.empty(),"inflated cache reread the disk");
    require(cached_r->done&&cached_r->ok&&cached_r->bytes==packed&&cached_r->path.empty(),"raw cache representation changed");
    // The original loader and the path reader share a source index, retaining
    // their own ownership without a duplicate persistent compressed payload.
    fs::create_directory(root/"Sprite");
    const auto fe=root/"Sprite/spr_SPRANI_SUMO_FE_CVT_Exst.sz";
    {std::ofstream f(fe,std::ios::binary);f.write(reinterpret_cast<const char*>(packed.data()),packed.size());}
    const auto* loaded=retail_asset_lookup(store,0x44,9);
    require(loaded&&loaded->bytes==packed,"fixed loader fixture read failed");
    fs::remove(fe);fs::remove(root/"Sprite");
    require(retail_asset_cached(store,"sprite/spr_sprani_sumo_fe_cvt_exst.sz",false)==&loaded->bytes,"loader and path cache not shared");
    auto copy=store;
    require(retail_asset_cached(copy,"SPRITE/SPR_SPRANI_SUMO_FE_CVT_EXST.SZ",false)==&copy.loader_cache.begin()->second.bytes,"source index retained a pointer into another store");
    auto from_loader=retail_asset_guest_path_async(store,"sprite/spr_sprani_sumo_fe_cvt_exst.sz",true);
    retail_asset_wait(*from_loader);
    require(from_loader->ok&&from_loader->bytes==plain&&from_loader->path.empty(),"raw loader cache reread disk before inflate");
    require(retail_asset_cache_read(store,*from_loader),"loader inflated bytes not cached");
    std::vector<std::uint8_t> limited;std::string limit_error;
    require(!retail_asset_read_relative(store,"Sprite/spr_SPRANI_SUMO_FE_CVT_Exst.sz",limited,1,&limit_error),"cached bytes bypassed the size limit");
    require(store.path_cache.size()==3&&store.source_index.size()==1,"loader payload duplicated in path cache");
    for(const char* name:{"fault.sz","recovery.sz"}){
        std::ofstream f(root/name,std::ios::binary);f.write(reinterpret_cast<const char*>(packed.data()),packed.size());
    }
    // Fail a real vector allocation inside the reader, then require the same
    // queue/worker to complete the next file. The diagnostic hook only arms
    // the allocator; it does not replace file reading or completion logic.
    auto failed=retail_asset_guest_path_async(store,"fault.sz",true);retail_asset_wait(*failed);
    require(!failed->ok&&failed->error=="out of memory","worker exception did not publish a completed error");
    auto recovered=retail_asset_guest_path_async(store,"recovery.sz",true);retail_asset_wait(*recovered);
    require(recovered->ok&&recovered->bytes==plain,"worker did not recover after an exception");
    fs::remove(root/"fault.sz");fs::remove(root/"recovery.sz");
    auto missing=retail_asset_guest_path_async(store,"missing.sz",true);retail_asset_wait(*missing);
    require(!missing->ok&&!missing->error.empty(),"missing read did not complete as an error");
    retail_asset_set_background_synchronous(true);
    {std::ofstream f(root/"sync.sz",std::ios::binary);f.write(reinterpret_cast<const char*>(packed.data()),packed.size());}
    auto sync=retail_asset_guest_path_async(store,"sync.sz",true);
    require(sync->done&&sync->ok&&sync->bytes==plain,"restored synchronous path failed");
    fs::remove(root/"sync.sz");
    require(spawned==1,"reader spawned more than one worker");
    fs::remove(root);
    std::puts("PASS: IO/inflate off caller; one worker; case/slash aliases survive file removal; raw/inflated separated; loader/path reuse without persistent duplicate; store copy owns its index; cached size cap; missing file completes; allocation failure and recovery; synchronous path");
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
