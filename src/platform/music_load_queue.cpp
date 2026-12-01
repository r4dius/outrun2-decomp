#include "platform/music_load_queue.hpp"
#include "system/port_fault.hpp"
#include <condition_variable>
#include <mutex>
#include <thread>
#include <utility>

namespace outrun::platform {
struct MusicLoadQueue::Impl {
    struct Job { std::uint64_t generation{};unsigned track{};bool loop{};Reader read; };
    struct Ready {
        std::uint64_t generation{};unsigned track{};bool ok{};
        MusicStream stream;std::string error;
        std::unique_ptr<Ready> next;
    };
    std::mutex mutex;std::condition_variable wake;
    std::thread thread;std::function<void()> join;
    bool running{},quit{};std::uint64_t generation{};
    std::unique_ptr<Job> pending;
    std::unique_ptr<Ready> ready,retired;
    void retire(std::unique_ptr<Ready> item){
        item->next=std::move(retired);retired=std::move(item);
    }
    static void destroy(std::unique_ptr<Ready> items){
        // An iterative drain also bounds the stack during rapid track changes.
        while(items){auto next=std::move(items->next);items=std::move(next);}
    }
    void work(){
        for(;;){
            std::unique_ptr<Job> job;std::unique_ptr<Ready> garbage;
            {std::unique_lock<std::mutex> lock(mutex);
             wake.wait(lock,[this]{return quit||pending||retired;});
             garbage=std::move(retired);
             if(quit){lock.unlock();destroy(std::move(garbage));return;}
             job=std::move(pending);}
            destroy(std::move(garbage));if(!job)continue;
            auto result=std::make_unique<Ready>();
            result->generation=job->generation;result->track=job->track;
            try{
                std::vector<std::uint8_t> bytes;
                result->ok=job->read(bytes,result->error)&&
                    result->stream.open(std::move(bytes),job->loop,result->error)&&
                    result->stream.prime(result->error);
            }catch(const std::exception& e){OR2_PORT_FAULT();result->error=e.what();}
             catch(...){OR2_PORT_FAULT();result->error="music: background preparation failed";}
            std::unique_ptr<Ready> previous;
            {std::lock_guard<std::mutex> lock(mutex);
             if(!quit&&job->generation==generation){previous=std::move(ready);ready=std::move(result);}}
            // Stale results, replaced results and their readers die on this thread.
        }
    }
};
MusicLoadQueue::MusicLoadQueue():impl_(new Impl){}
MusicLoadQueue::~MusicLoadQueue(){shutdown();}
bool MusicLoadQueue::request(unsigned track,bool loop,Reader read,std::string& error){
    auto& s=*impl_;error.clear();
    std::lock_guard<std::mutex> lock(s.mutex);
    try{
        if(!s.running){
            s.quit=false;
            if(spawn)s.join=spawn([&s]{s.work();});else s.thread=std::thread([&s]{s.work();});
            s.running=true;
        }
        auto job=std::make_unique<Impl::Job>();
        job->generation=++s.generation;job->track=track;job->loop=loop;job->read=std::move(read);
        s.pending=std::move(job);
        if(s.ready)s.retire(std::move(s.ready));
        s.wake.notify_one();return true;
    }catch(const std::exception& e){OR2_PORT_FAULT();error=e.what();return false;}
}
void MusicLoadQueue::cancel(MusicStream& stream){
    auto& s=*impl_;std::lock_guard<std::mutex> lock(s.mutex);
    ++s.generation;s.pending.reset();
    if(s.ready)s.retire(std::move(s.ready));
    if(s.running){
        auto old=std::make_unique<Impl::Ready>();
        const auto stats=stream.stats;const bool playing=stream.playing();
        stream.swap(old->stream);stream.stats=stats;if(playing)++stream.stats.stops;
        s.retire(std::move(old));s.wake.notify_one();
    }else stream.stop();
}
MusicLoadQueue::Result MusicLoadQueue::poll(MusicStream& stream,unsigned& track,std::string& error){
    auto& s=*impl_;std::lock_guard<std::mutex> lock(s.mutex);
    if(!s.ready||s.ready->generation!=s.generation)return Result::Pending;
    const bool ok=s.ready->ok;track=s.ready->track;error.swap(s.ready->error);
    if(ok){
        const auto stats=stream.stats;stream.swap(s.ready->stream);
        stream.stats.opens+=stats.opens;stream.stats.stops+=stats.stops;
        stream.stats.frames+=stats.frames;stream.stats.loops+=stats.loops;stream.stats.ends+=stats.ends;
    }
    s.retire(std::move(s.ready));s.wake.notify_one();
    return ok?Result::Started:Result::Failed;
}
void MusicLoadQueue::shutdown(){
    auto& s=*impl_;
    {std::lock_guard<std::mutex> lock(s.mutex);s.quit=true;++s.generation;s.wake.notify_one();}
    if(s.join){s.join();s.join={};}else if(s.thread.joinable())s.thread.join();
    std::lock_guard<std::mutex> lock(s.mutex);
    s.running=false;s.pending.reset();s.ready.reset();Impl::destroy(std::move(s.retired));
}
}
