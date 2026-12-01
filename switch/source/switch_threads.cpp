// std::thread::detach on the Switch. newlib's pthread_detach (libsysbase) calls the
// weak __syscall_thread_detach, which libnx does not provide: it returned ENOSYS,
// std::thread::detach threw std::system_error and the game terminated (a shared
// helper started with std::thread(...).detach(), e.g. the arcade texture prefetch,
// crashed the menus a few seconds after launch). A detached thread keeps running;
// its libnx thread object and stack are released with the process.
#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)
extern "C" int __syscall_thread_detach(void* thread){
    (void)thread;
    return 0;
}
#endif
// pread for the shared file readers (texture packs, pack downloads, 2026-11-06): newlib on the Switch
// has no pread. The same thing as an lseek + read pair under one lock, the descriptor's offset put
// back afterwards (a reader on another thread may share the descriptor).
#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)
#include <switch.h>
#include <unistd.h>
extern "C" ssize_t pread(int fd,void* buf,size_t n,off_t offset){
    static Mutex lock;   // zero-initialised: a valid unlocked libnx mutex
    mutexLock(&lock);
    const off_t was=lseek(fd,0,SEEK_CUR);
    ssize_t got=-1;
    if(was>=0&&lseek(fd,offset,SEEK_SET)==offset){got=read(fd,buf,n);lseek(fd,was,SEEK_SET);}
    mutexUnlock(&lock);
    return got;
}
#endif
