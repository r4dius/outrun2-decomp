#include "platform/pc_sound.hpp"
#include "platform/retail_asset_store.hpp"
#include "system/exe_image.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <future>
#include <stdexcept>
#include <thread>
using namespace outrun::platform;
namespace {
unsigned checks{};
void check(bool v,const char* message){++checks;if(!v)throw std::runtime_error(message);}
struct Fixture {
    std::filesystem::path root=std::filesystem::temp_directory_path()/
        ("or2-file-protocol-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Fixture(){std::filesystem::create_directories(root/"first/Sound");std::filesystem::create_directories(root/"second/Sound");}
    ~Fixture(){std::error_code e;std::filesystem::remove_all(root,e);}
    void put(const char* name,const std::vector<std::uint8_t>& bytes){std::ofstream f(root/name,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());}
};
struct ProbeFile:FileReadRequest {
    unsigned polls{};bool pending=true;
    int poll_read(std::vector<std::uint8_t>& bytes,std::string&)override{
        ++polls;if(pending)return 0;bytes.assign(8,0);std::fill_n(bytes.begin(),4,0xff);return 1;
    }
};
void sound_stages(){
    check(exe_image_autoload(),"Configured bank table image loads");
    auto s=std::make_unique<PcSound>();s->ready=true;s->voice_set_427db0(0,true,2,0);
    auto descriptor=std::make_shared<ProbeFile>();unsigned opens{};std::vector<std::string> names;
    s->open_file=[&](const std::string& name,OpenedReadFile& file,std::string&){
        names.push_back(name);if(++opens<3)return 0;file=descriptor;return 1;
    };
    check(s->request_427700(0x8200)==1,"Request enters the load state");
    check(s->request_427700(0x8200)==1&&opens==1&&descriptor->polls==0,"Open admission stays pending without starting a read");
    check(s->request_427700(0x8200)==1&&opens==2&&descriptor->polls==0,"Pending open remains in state zero");
    s->voice_set_427db0(1,true,2,0);
    check(s->request_427700(0x8200)==1&&opens==3&&descriptor->polls==0,"Descriptor acceptance returns before read submission");
    check(names[0].rfind("ENGLISHC_",0)==0&&names[2].rfind("FRENCH_",0)==0,"Filename is chosen until actual descriptor acceptance");
    s->voice_set_427db0(2,true,2,0);
    check(s->request_427700(0x8200)==1&&opens==3&&descriptor->polls==1,"State one submits and polls the accepted descriptor immediately");
    descriptor->pending=false;
    check(s->request_427700(0x8200)==1&&opens==3&&descriptor->polls==2&&s->stats.loads==1,"Read completion parses once without reopening the new language");
    check(s->request_427700(0x8200)==0&&descriptor->polls==2,"State six completes on the following call");

    auto t=std::make_unique<PcSound>();t->ready=true;unsigned instant_polls{};
    struct Instant:FileReadRequest {
        unsigned* count;explicit Instant(unsigned& n):count(&n){}
        int poll_read(std::vector<std::uint8_t>& b,std::string&)override{++*count;b.assign(8,0xff);return 1;}
    };
    t->open_file=[&](const std::string&,OpenedReadFile& f,std::string&){f=std::make_shared<Instant>(instant_polls);return 1;};
    check(t->request_427700(0x200)==1&&t->request_427700(0x200)==1,"Immediate provider accepts the open");
    check(t->request_427700(0x200)==1&&instant_polls==1&&t->stats.loads==1,"Ready read has no invented extra pending frame");
    check(t->request_427700(0x200)==0,"Immediate read keeps completion stage");
}
void owned_files(){
    Fixture f;f.put("first/Sound/Mixed.PAK",{1,2,3,4});f.put("first/Sound/other.PAK",{5,6});f.put("second/Sound/Mixed.PAK",{7,8,9});
    RetailAssetStore store;store.root=(f.root/"first").string();RetailFileOpener open(store);
    OpenedReadFile a,b;std::string e;std::vector<std::uint8_t> bytes;
    retail_asset_set_background_synchronous(true);
    check(open.poll_open("sound/mixed.pak",a,e)==0&&!a,"Even a completed synchronous open is first admitted as pending");
    check(open.poll_open("Sound/other.PAK",b,e)==0&&!b,"A different pathname cannot consume or replace the shared result");
    check(open.poll_open("sound/mixed.pak",a,e)==1&&a,"Matching caller accepts the opened file with case-resolved path");
#ifndef _WIN32
    std::filesystem::rename(f.root/"first/Sound/Mixed.PAK",f.root/"first/Sound/old.PAK");
    f.put("first/Sound/Mixed.PAK",{99});
#endif
    check(a->poll_read(bytes,e)==1&&bytes==std::vector<std::uint8_t>({1,2,3,4}),"Accepted descriptor survives pathname replacement; read does not reopen it");
    check(a->poll_read(bytes,e)==-1,"A completed read cannot deliver a second result");a.reset();
    check(open.poll_open("Sound/other.PAK",b,e)==0&&open.poll_open("Sound/other.PAK",b,e)==1,"The shared open slot is reusable after acceptance");
    check(b->poll_read(bytes,e)==1&&bytes==std::vector<std::uint8_t>({5,6}),"Second descriptor retains its own contents");b.reset();
    store.root=(f.root/"second").string();auto separate=std::make_unique<RetailFileOpener>(store);store.root.clear();
    check(separate->poll_open("Sound/Mixed.PAK",a,e)==0&&separate->poll_open("Sound/Mixed.PAK",a,e)==1,"A new host has its own copied root and pending slot");
    separate.reset();check(a->poll_read(bytes,e)==1&&bytes==std::vector<std::uint8_t>({7,8,9}),"An accepted file outlives its opener and source store");a.reset();
    check(open.poll_open("../outside",a,e)==0&&open.poll_open("../outside",a,e)==-1&&!a&&!e.empty(),"Traversal returns a completed open error");
    check(open.poll_open("Sound/missing.PAK",a,e)==0&&open.poll_open("Sound/missing.PAK",a,e)==-1&&!a,"Missing files have no descriptor");
    RetailFileOpener empty(store);
    check(empty.poll_open("Sound/Mixed.PAK",a,e)==0&&empty.poll_open("Sound/Mixed.PAK",a,e)==-1,"A missing root never falls back to the launcher working directory");
}
void async_lifetime(){
    Fixture f;f.put("first/Sound/a.PAK",{1,3,5});RetailAssetStore store;store.root=(f.root/"first").string();
    std::promise<void> release,started;auto gate=release.get_future().share();auto began=started.get_future();
    retail_asset_set_background_spawner([&](std::function<void()> body){std::thread([&,gate,body=std::move(body)]()mutable{started.set_value();gate.wait();body();}).detach();});
    retail_asset_set_background_synchronous(false);
    auto open=std::make_unique<RetailFileOpener>(store);OpenedReadFile file;std::string error;
    const int admitted=open->poll_open("Sound/a.PAK",file,error);began.wait();
    const bool pending=open->poll_open("Sound/a.PAK",file,error)==0&&!file;
    // Drop the opener while its real OS open is queued; no worker may touch it
    // or the source store. A following asset read is a FIFO completion barrier.
    open.reset();store.root.clear();release.set_value();
    RetailAssetStore barrier_store;barrier_store.root=(f.root/"first").string();
    auto barrier=retail_asset_guest_path_async(barrier_store,"Sound/a.PAK",false);retail_asset_wait(*barrier);
    check(admitted==0&&pending,"An async admission remains pending while the worker is gated");
    check(barrier->ok&&barrier->bytes==std::vector<std::uint8_t>({1,3,5}),"Worker remains safe and usable after an abandoned open");
    RetailFileOpener ready(barrier_store);check(ready.poll_open("Sound/a.PAK",file,error)==0,"Async open submits without waiting");
    barrier=retail_asset_guest_path_async(barrier_store,"Sound/a.PAK",false);retail_asset_wait(*barrier);
    check(ready.poll_open("Sound/a.PAK",file,error)==1,"Completed async open transfers one descriptor");
    std::vector<std::uint8_t> bytes;const int read=file->poll_read(bytes,error);
    file.reset(); // The read job owns the stream until its completion.
    barrier=retail_asset_guest_path_async(barrier_store,"Sound/a.PAK",false);retail_asset_wait(*barrier);
    check((read==0||read==1)&&barrier->ok,"Dropping an in-flight read cannot close the stream under the worker");
    retail_asset_set_background_synchronous(true);
    retail_asset_set_background_spawner([](std::function<void()> body){std::thread(std::move(body)).detach();});
}
}
int main(){try{sound_stages();owned_files();async_lifetime();std::printf("Bank file protocol: %u checks passed\n",checks);return 0;}
catch(const std::exception& e){std::fprintf(stderr,"Bank file protocol: %s\n",e.what());return 1;}}
