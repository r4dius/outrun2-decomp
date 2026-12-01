#pragma once
// Development (diagnostic builds): startup steps written straight to <game folder>/startup-trace.txt,
// each line opened, written and closed at once. The LOG FILE goes through a background writer and
// loses its last lines when the system ends the process (a GPU fault, error 2162-0004), so this file
// names the last step reached. Truncated at each start; main.cpp sets the path.
#include "platform/gameplay_diagnostics.hpp"
#include <cstdio>
#include <string>
#include <switch.h>
namespace outrun::switch_runtime {
inline std::string g_startup_trace_path;
inline unsigned g_startup_trace_frames=0;   // frames still traced after the start
inline void startup_mark(const char* what,unsigned value=0){
    if constexpr(!platform::gameplay_diag::Built)return;
    if(g_startup_trace_path.empty())return;
    static bool first=true;
    if(std::FILE* f=std::fopen(g_startup_trace_path.c_str(),first?"wb":"ab")){
        u64 total=0,used=0;svcGetInfo(&total,InfoType_TotalMemorySize,CUR_PROCESS_HANDLE,0);svcGetInfo(&used,InfoType_UsedMemorySize,CUR_PROCESS_HANDLE,0);
        std::fprintf(f,"%.3f %s %u mem=%lluM/%lluM\n",double(armTicksToNs(armGetSystemTick()))/1e9,what,value,
            (unsigned long long)(used>>20),(unsigned long long)(total>>20));std::fclose(f);}
    first=false;
}
}
