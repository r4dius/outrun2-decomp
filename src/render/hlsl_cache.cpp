// HLSL bytecode cache: see hlsl_cache.hpp.
#include "render/hlsl_cache.hpp"
#include "system/fault_log.hpp"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>
namespace outrun::render::hlsl_cache {
namespace {
using Microsoft::WRL::ComPtr;
struct Key {
    std::uint64_t a,b,size;
    bool operator==(const Key& o)const{return a==o.a&&b==o.b&&size==o.size;}
};
struct KeyHash {std::size_t operator()(const Key& k)const{return std::size_t(k.a^(k.b*0x9e3779b97f4a7c15ull));}};
constexpr char Magic[8]{'O','R','2','H','L','S','1','\0'};
struct Job { Key key; std::string source,name,entry,target; unsigned flags; };
struct Cache {
    std::mutex lock;std::condition_variable done;   // done: a background compile finished
    std::unordered_map<Key,std::vector<std::uint8_t>,KeyHash> blobs;
    std::unordered_map<Key,std::string,KeyHash> failures;   // background compile errors, rethrown at the draw
    std::unordered_set<Key,KeyHash> pending;                // queued or being compiled in the background
    std::deque<Job> jobs;std::condition_variable work;std::thread worker;bool stopping{};
    std::string path;bool loaded{};Stats stats;
    ~Cache(){
        // A detached compiler could still access these maps during static
        // destruction (reproduced after the arcade shader replay, 2026-11-08).
        {std::lock_guard<std::mutex> g(lock);stopping=true;jobs.clear();}
        work.notify_all();
        if(worker.joinable())worker.join();
    }
    void load(){
        if(loaded)return;loaded=true;
        const char* p=std::getenv("OR2_HLSL_CACHE");if(!p||!*p)return;
        path=p;
        std::FILE* f=std::fopen(path.c_str(),"rb");if(!f)return;
        char magic[8]{};
        if(std::fread(magic,1,8,f)!=8||std::memcmp(magic,Magic,8)!=0){std::fclose(f);std::remove(path.c_str());return;}
        for(;;){
            Key k{};std::uint32_t n=0;
            if(std::fread(&k,sizeof k,1,f)!=1||std::fread(&n,4,1,f)!=1||n>(16u<<20))break;
            std::vector<std::uint8_t> blob(n);
            if(std::fread(blob.data(),1,n,f)!=n)break;   // a torn last entry (killed during a write): ignored
            blobs[k]=std::move(blob);++stats.loaded;
        }
        std::fclose(f);
    }
    void append(const Key& k,const std::vector<std::uint8_t>& blob){
        if(path.empty())return;
        std::FILE* f=std::fopen(path.c_str(),"ab");if(!f)return;
        std::fseek(f,0,SEEK_END);   // in append mode the position is 0 until the first write
        if(std::ftell(f)==0)std::fwrite(Magic,1,8,f);
        const auto n=std::uint32_t(blob.size());
        std::fwrite(&k,sizeof k,1,f);std::fwrite(&n,4,1,f);std::fwrite(blob.data(),1,n,f);std::fclose(f);
    }
};
Cache& cache(){static Cache c;return c;}
// Development: OR2_HLSL_TRACE=1 prints each prefetch and each compile a draw had to do itself.
void trace(const char* what,double ms){
    static const bool on=std::getenv("OR2_HLSL_TRACE")!=nullptr;if(!on)return;
    static const auto start=std::chrono::steady_clock::now();
    std::fprintf(stdout,"[hlsl] %.3f s %s %.1f ms\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count(),what,ms);
}
std::uint64_t fnv(const void* data,std::size_t n,std::uint64_t h){
    const auto* p=static_cast<const std::uint8_t*>(data);
    for(std::size_t i=0;i<n;++i){h^=p[i];h*=0x100000001b3ull;}
    return h;
}
Key key_of(const std::string& source,const char* entry,const char* target,unsigned flags){
    std::uint64_t a=0xcbf29ce484222325ull,b=0x84222325cbf29ce4ull;
    auto mix=[&](const void* d,std::size_t n){a=fnv(d,n,a);b=fnv(d,n,b^0x5bd1e995u);b=(b<<29)|(b>>35);};
    mix(source.data(),source.size());mix(entry,std::strlen(entry)+1);mix(target,std::strlen(target)+1);mix(&flags,sizeof flags);
    return Key{a,b,source.size()};
}
ComPtr<ID3DBlob> blob_of(const std::vector<std::uint8_t>& bytes){
    ComPtr<ID3DBlob> b;
    if(FAILED(D3DCreateBlob(bytes.size(),&b)))throw std::runtime_error("D3DCreateBlob failed");
    std::memcpy(b->GetBufferPointer(),bytes.data(),bytes.size());return b;
}
// D3DCompile; the bytes or the error text.
bool compile_now(const std::string& source,const char* name,const char* entry,const char* target,unsigned flags,
                 std::vector<std::uint8_t>& bytes,std::string& error,double& ms){
    const auto t0=std::chrono::steady_clock::now();
    ComPtr<ID3DBlob> code,errors;
    const HRESULT hr=D3DCompile(source.data(),source.size(),name,nullptr,nullptr,entry,target,flags,0,&code,&errors);
    ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
    if(FAILED(hr)){error=std::string("HLSL compile: ")+(errors?static_cast<const char*>(errors->GetBufferPointer()):"unknown error");return false;}
    const auto* p=static_cast<const std::uint8_t*>(code->GetBufferPointer());bytes.assign(p,p+code->GetBufferSize());
    return true;
}
void worker_loop(){
    auto& c=cache();
    for(;;){
        Job job;
        {std::unique_lock<std::mutex> g(c.lock);c.work.wait(g,[&]{return c.stopping||!c.jobs.empty();});
         if(c.stopping)return;
         job=std::move(c.jobs.front());c.jobs.pop_front();}
        std::vector<std::uint8_t> bytes;std::string error;double ms=0;
        const bool ok=compile_now(job.source,job.name.c_str(),job.entry.c_str(),job.target.c_str(),job.flags,bytes,error,ms);
        {std::lock_guard<std::mutex> g(c.lock);
         if(ok){++c.stats.compiled;c.stats.compile_ms+=ms;c.append(job.key,bytes);c.blobs[job.key]=std::move(bytes);}
         else c.failures[job.key]=error;
         c.pending.erase(job.key);}
        c.done.notify_all();
    }
}
}
void prefetch(std::string source,const char* name,const char* entry,const char* target,unsigned flags){
    auto& c=cache();
    const Key k=key_of(source,entry,target,flags);
    std::lock_guard<std::mutex> g(c.lock);c.load();
    if(c.blobs.count(k)||c.pending.count(k)||c.failures.count(k))return;
    if(!c.worker.joinable())c.worker=std::thread(worker_loop);
    c.pending.insert(k);c.jobs.push_back(Job{k,std::move(source),name,entry,target,flags});++c.stats.prefetched;
    trace("prefetch",0.0);
    c.work.notify_one();
}
std::atomic<bool>& playing(){static std::atomic<bool> on{false};return on;}
void set_playing(bool on){playing().store(on,std::memory_order_relaxed);}
ComPtr<ID3DBlob> compile(const std::string& source,const char* name,const char* entry,const char* target,unsigned flags){
    auto& c=cache();
    const Key k=key_of(source,entry,target,flags);
    {std::unique_lock<std::mutex> g(c.lock);c.load();
     if(c.pending.count(k)){
         // Queued but not started: take it out and compile here; being compiled: wait for it.
         for(auto it=c.jobs.begin();it!=c.jobs.end();++it)if(it->key==k){c.jobs.erase(it);c.pending.erase(k);break;}
         if(c.pending.count(k)){++c.stats.waited;c.done.wait(g,[&]{return !c.pending.count(k);});}
     }
     if(auto it=c.blobs.find(k);it!=c.blobs.end()){++c.stats.hits;return blob_of(it->second);}
     if(auto it=c.failures.find(k);it!=c.failures.end())throw std::runtime_error(it->second);}
    std::vector<std::uint8_t> bytes;std::string error;double ms=0;
    if(!compile_now(source,name,entry,target,flags,bytes,error,ms))throw std::runtime_error(error);
    trace("compiled at its draw",ms);
    if(playing().load(std::memory_order_relaxed))
        platform::fault_log("[shaders] an HLSL shader (%s %s) was compiled during play in %.1f ms: missing from the shader catalogue",entry,target,ms);
    auto blob=blob_of(bytes);
    std::lock_guard<std::mutex> g(c.lock);
    ++c.stats.compiled;c.stats.compile_ms+=ms;c.append(k,bytes);c.blobs[k]=std::move(bytes);
    return blob;
}
Stats stats(){auto& c=cache();std::lock_guard<std::mutex> g(c.lock);return c.stats;}
}
