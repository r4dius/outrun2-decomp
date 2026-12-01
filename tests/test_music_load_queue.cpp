#include "platform/music_load_queue.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <mutex>
#include <thread>
using namespace outrun::platform;
namespace {
unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"music queue line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
std::vector<std::uint8_t> wav(){
    std::vector<std::uint8_t> b;auto word=[&](unsigned v,unsigned n){while(n--){b.push_back(std::uint8_t(v));v>>=8;}};
    auto tag=[&](const char* s){b.insert(b.end(),s,s+4);};
    tag("RIFF");word(36+16384,4);tag("WAVE");tag("fmt ");word(16,4);
    word(1,2);word(2,2);word(48000,4);word(192000,4);word(4,2);word(16,2);
    tag("data");word(16384,4);for(unsigned i=0;i<4096;++i){word(1000+i,2);word(unsigned(-1000-int(i)),2);}return b;
}
struct Gate {
    std::mutex mutex;std::condition_variable wake;bool entered{},released{};
    void enter(){std::unique_lock<std::mutex> lock(mutex);entered=true;wake.notify_all();wake.wait(lock,[&]{return released;});}
    void wait(){std::unique_lock<std::mutex> lock(mutex);CHECK(wake.wait_for(lock,std::chrono::seconds(5),[&]{return entered;}));}
    void release(){std::lock_guard<std::mutex> lock(mutex);released=true;wake.notify_all();}
};
MusicLoadQueue::Result wait(MusicLoadQueue& q,MusicStream& stream,unsigned& track,std::string& error){
    const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    do{const auto r=q.poll(stream,track,error);if(r!=MusicLoadQueue::Result::Pending)return r;std::this_thread::yield();}
    while(std::chrono::steady_clock::now()<until);
    CHECK(false);return MusicLoadQueue::Result::Pending;
}
void parity(const std::vector<std::uint8_t>& file,bool loop){
    MusicStream original,prepared;std::string error;
    CHECK(original.open(file,loop,error));CHECK(prepared.open(file,loop,error));CHECK(prepared.prime(error));
    for(unsigned n:{1u,31u,2048u,4000u,8000u}){
        std::vector<double> a(n*2),b(n*2);
        CHECK(original.mix_add(a.data(),n,.75,error));CHECK(prepared.mix_add(b.data(),n,.75,error));
        CHECK(a==b);CHECK(original.playing()==prepared.playing());
    }
}
}
int main(int argc,char** argv){
#if !OR2_ENHANCEMENTS
    std::puts("music_load_queue: WAV fixtures require OR2_ENHANCEMENTS");return 77;
#endif
    const auto file=wav();parity(file,false);parity(file,true);
    // Optional owned Ogg checks include callback pointer stability after swap.
    if(argc==2){std::ifstream f(argv[1],std::ios::binary);CHECK(bool(f));
        const std::vector<std::uint8_t> ogg{std::istreambuf_iterator<char>(f),{}};parity(ogg,false);parity(ogg,true);}
    MusicLoadQueue q;MusicStream stream;unsigned track=99;std::string error;
    Gate first;std::atomic<bool> background{false};const auto caller=std::this_thread::get_id();
    CHECK(q.request(1,true,[&](auto& bytes,auto&){background=std::this_thread::get_id()!=caller;first.enter();bytes=file;return true;},error));
    first.wait();CHECK(background);CHECK(!stream.playing());
    CHECK(q.poll(stream,track,error)==MusicLoadQueue::Result::Pending);
    // Cancel during disk IO, then queue two replacements. Only the newest starts.
    q.cancel(stream);std::atomic<unsigned> discarded{0};
    CHECK(q.request(2,true,[&](auto& b,auto&){++discarded;b=file;return true;},error));
    CHECK(q.request(3,true,[&](auto& b,auto&){b=file;return true;},error));
    first.release();CHECK(wait(q,stream,track,error)==MusicLoadQueue::Result::Started);
    CHECK(track==3&&stream.playing()&&discarded==0);CHECK(stream.stats.opens==1);
    std::vector<double> samples(2);CHECK(stream.mix_add(samples.data(),1,1,error));CHECK(samples[0]==1000&&samples[1]==-1000);
    // A stop also invalidates an already completed result, not just a queued job.
    q.cancel(stream);CHECK(!stream.playing()&&stream.stats.stops==1);
    Gate second;CHECK(q.request(4,false,[&](auto& b,auto&){second.enter();b=file;return true;},error));
    second.wait();q.cancel(stream);second.release();q.shutdown();
    CHECK(q.poll(stream,track,error)==MusicLoadQueue::Result::Pending&&!stream.playing());
    // Shutdown is reusable; read/decoder failures are reported without starting music.
    CHECK(q.request(5,false,[](auto&,auto& e){e="fixture read error";return false;},error));
    CHECK(wait(q,stream,track,error)==MusicLoadQueue::Result::Failed&&error=="fixture read error"&&track==5);
    CHECK(q.request(6,false,[](auto& b,auto&){b={1,2,3};return true;},error));
    CHECK(wait(q,stream,track,error)==MusicLoadQueue::Result::Failed&&!error.empty());
    CHECK(q.request(7,false,[&](auto& b,auto&){b=file;return true;},error));
    CHECK(wait(q,stream,track,error)==MusicLoadQueue::Result::Started&&track==7);
    CHECK(stream.stats.opens==2&&stream.stats.frames==1&&stream.stats.rate==48000);
    q.cancel(stream);q.shutdown();CHECK(!stream.playing());
    // Destruction joins a pending reader and safely retires the live decoder.
    for(unsigned i=0;i<32;++i){MusicLoadQueue pending;
        CHECK(pending.request(i,true,[&](auto& b,auto&){b=file;return true;},error));}
    std::printf("music_load_queue: %u checks; PCM parity, background reader, cancellation, replacement, errors, shutdown\n",checks);
}
