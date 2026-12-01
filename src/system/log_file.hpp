#pragma once
// Port addition (not original code): the game's single log, outrun2006.log at the game-folder root,
// written only when options.ini has log_file=1 (OPTIONS > SETTINGS > LOG FILE, off by default) or
// the environment has OR2_LOG_FILE=1 (test runs). It takes stdout and stderr (the console lines,
// the end-of-run report, the faults the game survives as "[error]" lines). Off, the game writes no
// log at all; crash.txt (written on a crash only) stays separate.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
namespace outrun::platform {
inline constexpr const char* LogFileName="outrun2006.log";
// True once log_file_open has redirected the console streams into the log.
inline bool& log_file_on(){static bool on=false;return on;}
// LOG FILE as options.ini in `folder` sets it, read on its own: the console streams are redirected
// before the options are loaded.
inline bool log_file_requested(const std::string& folder){
#if defined(OR2_GLOW_BENCH)
    (void)folder;return true;   // the glow bench build (switch/Makefile GLOW_BENCH, dev only) always logs
#endif
    if(const char* e=std::getenv("OR2_LOG_FILE"))return *e&&std::strcmp(e,"0")!=0;
    std::FILE* f=std::fopen((folder+"/options.ini").c_str(),"rb");if(!f)return false;
    bool on=false;char line[256];
    while(std::fgets(line,sizeof line,f)){
        const char* p=line;while(*p==' '||*p=='\t')++p;
        if(std::strncmp(p,"log_file",8)!=0)continue;
        p+=8;while(*p==' '||*p=='\t')++p;
        if(*p!='=')continue;
        ++p;while(*p==' '||*p=='\t')++p;
        on=*p=='1'||std::strncmp(p,"on",2)==0||std::strncmp(p,"true",4)==0;
    }
    std::fclose(f);return on;
}
// stdout and stderr into <folder>/outrun2006.log (emptied at each launch) when LOG FILE is on;
// untouched otherwise. Both streams append, so neither overwrites the other's lines.
inline bool log_file_open(const std::string& folder){
    log_file_on()=false;
    if(!log_file_requested(folder))return false;
    const std::string path=folder+"/"+LogFileName;
    if(std::FILE* f=std::fopen(path.c_str(),"w"))std::fclose(f);else return false;
    // Buffered (256 KiB each), written out by log_file_tick about once a second and at exit:
    // unbuffered, the PS5's libc wrote a system call per character into a growing file, and the
    // 300-frame reports froze a race 160-900 ms (r4dius 2026-11-05).
    static char out_buffer[256*1024],err_buffer[256*1024];
    if(std::freopen(path.c_str(),"a",stdout))std::setvbuf(stdout,out_buffer,_IOFBF,sizeof out_buffer);
    if(std::freopen(path.c_str(),"a",stderr))std::setvbuf(stderr,err_buffer,_IOFBF,sizeof err_buffer);
    log_file_on()=true;
    return true;
}
// Once per frame (the game host): the log's buffers written out every `every` calls (~1 s at 120 Hz).
inline void log_file_tick(unsigned every=120){
    static unsigned n=0;
    if(!log_file_on()||++n<every)return;
    n=0;std::fflush(stdout);std::fflush(stderr);
}
}
