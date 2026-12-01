#pragma once
// Small C-runtime compatibility layer for AMD's portable SDK sources. The
// upstream tree remains unchanged and hash-verifiable in work/deps.
#include <algorithm>
#include <cstring>
#include <cwchar>
#include <cstdio>
#include <cmath>
#include "ffx_names.hpp"
#include <FidelityFX/host/ffx_types.h>
#include <FidelityFX/host/ffx_util.h>
#ifndef _WIN32
#ifndef _countof
#define _countof(value) (sizeof(value)/sizeof((value)[0]))
#endif
template<class... Args> int sprintf_s(char* out,std::size_t count,const char* format,Args... args){
    return std::snprintf(out,count,format,args...);
}
inline int wcscpy_s(wchar_t* out,std::size_t count,const wchar_t* in){
    return or2_ffx::copy(out,count,in);
}
template<std::size_t N> int wcscpy_s(wchar_t (&out)[N],const wchar_t* in){return wcscpy_s(out,N,in);}
inline int strcpy_s(char* out,std::size_t count,const char* in){
    if(!out||!in||!count)return 22;
    const auto n=std::strlen(in);if(n>=count){out[0]=0;return 34;}
    std::memcpy(out,in,n+1);return 0;
}
template<std::size_t N> int strcpy_s(char (&out)[N],const char* in){return strcpy_s(out,N,in);}
#endif
