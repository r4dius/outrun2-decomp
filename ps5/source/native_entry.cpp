#include <cstdio>
#include <atomic>
#include <chrono>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <fcntl.h>
#include <unistd.h>
#include "system/log_file.hpp"   // the single log, LOG FILE
#include "storage.hpp"
// Compiled with the native title CRT; the game archive retains C++ exceptions.
int or2_ps5_main(int argc,char** argv);
void application_shutdown();
extern "C" int sceSystemServiceLoadExec(const char* path,const char* argv[]);
extern "C" int sceKernelUsleep(unsigned int microseconds);

namespace {
// LOG FILE without file writes on the game threads (2026-11-06: while an HD pack was unpacked, every
// flush of the log blocked the game thread ~950 ms behind the unpack's writes on the same file
// system). stdout and stderr go into a pipe: a reader thread moves its bytes into memory at once (a
// write never waits for the disk), a writer thread appends them to outrun2006.log every 200 ms.
std::mutex g_log_lock;std::vector<char> g_log_pending;int g_log_file=-1,g_log_pipe=-1;
std::atomic<bool> g_log_on{false};
constexpr std::size_t MaxLogPending=4u<<20;   // dropped beyond (a stalled disk must not grow memory)
void log_write_out(){
    std::vector<char> out;
    {std::lock_guard<std::mutex> g(g_log_lock);out.swap(g_log_pending);}
    for(std::size_t at=0;at<out.size();){const auto n=::write(g_log_file,out.data()+at,out.size()-at);if(n<=0)break;at+=std::size_t(n);}
}
void async_log_drain(){
    if(!g_log_on.load())return;
    std::fflush(stdout);std::fflush(stderr);
    std::this_thread::sleep_for(std::chrono::milliseconds(150));   // the reader empties the pipe
    log_write_out();
}
bool async_log_start(const std::string& path){
    int p[2];if(::pipe(p)!=0)return false;
    const int file=::open(path.c_str(),O_WRONLY|O_APPEND);if(file<0){::close(p[0]);::close(p[1]);return false;}
    std::fflush(stdout);std::fflush(stderr);
    if(::dup2(p[1],1)<0||::dup2(p[1],2)<0){::close(p[0]);::close(p[1]);::close(file);return false;}
    ::close(p[1]);g_log_pipe=p[0];g_log_file=file;
    std::thread([]{std::vector<char> b(64*1024);
        for(;;){const auto n=::read(g_log_pipe,b.data(),b.size());if(n<=0)return;
            std::lock_guard<std::mutex> g(g_log_lock);
            if(g_log_pending.size()+std::size_t(n)<=MaxLogPending)g_log_pending.insert(g_log_pending.end(),b.data(),b.data()+n);}}).detach();
    std::thread([]{for(;;){std::this_thread::sleep_for(std::chrono::milliseconds(200));log_write_out();}}).detach();
    g_log_on=true;
    return true;
}
}
// The native CRT calls this weak hook after main and its local destructors.
// A native title's libc exit() path raises SIGSYS on this homebrew runtime;
// ask the shell to close the title, as the native boilerplate examples do.
// This entry is not linked by desktop tests/runners or ELF payload builds.
extern "C" [[noreturn]] void catchReturnFromMain(int status){
    std::fprintf(stdout,"[ps5-exit] game returned status=%d; stopping platform\n",status);
    application_shutdown();   // stop haptics, close the pad and quit SDL before the shell request
    std::fflush(nullptr);async_log_drain();
    const int rc=sceSystemServiceLoadExec("exit",nullptr);
    std::fprintf(stdout,"[ps5-exit] shell close rc=%08x status=%d\n",unsigned(rc),status);
    std::fflush(nullptr);
    // The request is asynchronous. Never fall through to the CRT's exit(),
    // including when the shell refuses it: the PS button can still close us.
    for(;;)(void)sceKernelUsleep(100000u);
}

int main(int argc,char** argv){
    std::string home;
    if(!outrun::ps5_runtime::prepare_native_storage(argc,argv,home))return 1;
    // The console streams into user/outrun2006.log when LOG FILE is on (system/log_file.hpp), kept
    // buffered, stderr included, from the native entry; no log otherwise.
    if(outrun::platform::log_file_open(home)){
        static char out_buffer[64*1024],error_buffer[64*1024];
        std::setvbuf(stdout,out_buffer,_IOFBF,sizeof out_buffer);
        std::setvbuf(stderr,error_buffer,_IOFBF,sizeof error_buffer);
        (void)async_log_start(home+"/"+outrun::platform::LogFileName);   // writes off the game threads
    }
    std::fprintf(stdout,"[ps5-startup] native entry compiled=%s %s\n",__DATE__,__TIME__);
    return or2_ps5_main(argc,argv);
}
// thread_local objects with destructors (race_translated.cpp) register them
// through this C++ ABI hook, which the native title CRT does not export. The
// game threads live until the process ends, so the destructors are not needed.
#ifndef OR2_PS5_VULKAN
extern "C" int __cxa_thread_atexit_impl(void (*)(void*),void*,void*){return 0;}
#endif
