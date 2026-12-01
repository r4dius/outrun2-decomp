// LOG FILE without SD writes on the game threads (2026-11-02: a spike every ~6 s in races, the
// 300-frame report lines each written straight to the SD card by the render and main threads).
// stdout and stderr write into memory: a write copies the bytes into a buffer under a mutex
// (dropped when 1 MB is already waiting), and a low-priority thread on core 2 appends them to
// outrun2006.log every 200 ms. switch_async_log_drain() writes what is left before an exit.
#include "switch_async_log.hpp"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <atomic>
#include <unistd.h>
#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)
#include <switch.h>
#include <sys/socket.h>
namespace outrun::switch_runtime {
namespace {
Mutex g_lock;
Mutex g_live_lock;
int g_live_socket=-1;
std::vector<char> g_pending;
std::FILE* g_file=nullptr;   // the log, opened once by start
Thread g_thread;
bool g_on=false;
decltype(stdout->_write) g_original_write[2]{};
std::atomic<bool> g_stop{false};
constexpr std::size_t MaxPending=1u<<20;
// The FILE's own write hook (newlib): stdout/stderr stay the same objects for every thread
// (each thread's reent points at them), only where their bytes go changes.
_ssize_t log_write(struct _reent*,void*,const char* data,_READ_WRITE_BUFSIZE_TYPE n){
    if(n<=0)return n;
    mutexLock(&g_lock);
    if(g_pending.size()+std::size_t(n)<=MaxPending)g_pending.insert(g_pending.end(),data,data+n);
    mutexUnlock(&g_lock);
    return _ssize_t(n);
}
void write_out(){
    std::vector<char> out;
    mutexLock(&g_lock);out.swap(g_pending);mutexUnlock(&g_lock);
    if(out.empty())return;
    if(g_file){std::fwrite(out.data(),1,out.size(),g_file);std::fflush(g_file);}
    // Network loss, partial sends or a slow reader must never stop SD logging
    // or block a gameplay thread. Only this background/drain path sends bytes.
    mutexLock(&g_live_lock);
    if(g_live_socket>=0)send(g_live_socket,out.data(),out.size(),MSG_DONTWAIT);
    mutexUnlock(&g_live_lock);
}
void writer(void*){while(!g_stop.load(std::memory_order_acquire)){svcSleepThread(200000000ll);write_out();}}
}
bool switch_async_log_start(const std::string& path){
    if(g_on)return true;
    mutexInit(&g_lock);g_pending.reserve(64u*1024u);
    g_stop.store(false,std::memory_order_release);
    std::fflush(stdout);std::fflush(stderr);
    // Open exactly one SD handle. Do not freopen/close descriptors1/2: the live
    // stream must not reuse and overwrite the file's descriptor via dup2.
    if(!path.empty()){
        g_file=std::fopen(path.c_str(),"wb");
        if(!g_file)return false;
    }
    const Result created=threadCreate(&g_thread,writer,nullptr,nullptr,0x8000,0x3b,2);
    if(R_FAILED(created)||R_FAILED(threadStart(&g_thread))){
        if(R_SUCCEEDED(created))threadClose(&g_thread);
        if(g_file){std::fclose(g_file);g_file=nullptr;}
        return false;
    }
    unsigned i=0;
    for(std::FILE* f:{stdout,stderr}){
        flockfile(f);g_original_write[i++]=f->_write;f->_write=log_write;
        std::clearerr(f);std::setvbuf(f,nullptr,_IOLBF,4096);funlockfile(f);
    }
    g_on=true;
    return true;
}
void switch_async_log_live_socket(int socket){
    mutexLock(&g_live_lock);
    if(g_live_socket>=0)close(g_live_socket);
    g_live_socket=socket;
    mutexUnlock(&g_live_lock);
}
void switch_async_log_drain(){
    if(!g_on)return;
    std::fflush(stdout);std::fflush(stderr);write_out();
}
void switch_async_log_stop(){
    if(!g_on)return;
    g_stop.store(true,std::memory_order_release);threadWaitForExit(&g_thread);threadClose(&g_thread);
    switch_async_log_drain();if(g_file){std::fclose(g_file);g_file=nullptr;}
    unsigned i=0;
    for(std::FILE* f:{stdout,stderr}){flockfile(f);f->_write=g_original_write[i++];std::clearerr(f);funlockfile(f);}
    g_on=false;
}
}
#else
namespace outrun::switch_runtime {
bool switch_async_log_start(const std::string&){return false;}
void switch_async_log_live_socket(int){}
void switch_async_log_drain(){}
void switch_async_log_stop(){}
}
#endif
