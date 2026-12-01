#pragma once
// Port addition (not original code): the faults a player's game survives (a module stopped by a
// refusal, a service hole, a translated fallback reached), one line per distinct message, so a
// report from a console or PC build names them. In player builds they go to the single log
// (system/log_file.hpp, LOG FILE on) as "[error]" lines: fault_log_to_console. A path
// (fault_log_set_path) writes them to a file of their own instead, created on the first fault.
// Off until one of the two is set (host test runs keep their stderr lines only).
#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <set>
#include <string>
namespace outrun::platform {
struct FaultLog {
    std::mutex lock;
    std::string path;
    std::FILE* file{};
    bool console{};   // into stderr (the single log) as "[error]" lines
    std::set<std::string> seen;
};
inline FaultLog& fault_log_state(){static FaultLog log;return log;}
inline void fault_log_set_path(const std::string& path){
    auto& log=fault_log_state();
    std::lock_guard<std::mutex> guard(log.lock);
    if(log.file){std::fclose(log.file);log.file=nullptr;}
    log.path=path;
}
inline void fault_log_to_console(bool on){
    auto& log=fault_log_state();
    std::lock_guard<std::mutex> guard(log.lock);
    log.console=on;
}
inline void fault_log(const char* format,...){
    auto& log=fault_log_state();
    char text[512];
    std::va_list args;va_start(args,format);std::vsnprintf(text,sizeof text,format,args);va_end(args);
    std::lock_guard<std::mutex> guard(log.lock);
    if((log.path.empty()&&!log.console)||!log.seen.insert(text).second)return;
    if(log.console){std::fprintf(stderr,"[error] %s\n",text);std::fflush(stderr);return;}
    if(!log.file){
        log.file=std::fopen(log.path.c_str(),"a");
        if(!log.file){log.path.clear();return;}
        std::fputs("---- session ----\n",log.file);
    }
    std::fputs(text,log.file);std::fputc('\n',log.file);std::fflush(log.file);
}
}
