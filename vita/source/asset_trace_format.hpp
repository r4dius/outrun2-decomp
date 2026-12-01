#pragma once
#include <cstddef>
#include <cstdio>
namespace outrun::vita_runtime {
// VitaSDK's printf formatter does not consume %z. A following %s would
// interpret the byte count as an address. Use an explicitly unsigned argument.
inline int asset_trace_format(char* line,std::size_t capacity,unsigned long long time,
    unsigned thread,const char* event,unsigned bytes,const char* path){
    return std::snprintf(line,capacity,"%llu us thread=%08x %s bytes=%u %s\n",time,thread,event,bytes,path);
}
}
