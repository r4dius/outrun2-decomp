#pragma once
// Port addition (not original code): every exception a native port catches and survives goes
// through OR2_PORT_FAULT, so no fault can vanish (2026-10-18: a Bytes::out_of_view thrown on every
// accepted wall crash, 5038D0, was latched into a field nothing printed; no wall crash ever ran).
//   - counted per source line (port_fault_counts(), port_fault_total());
//   - written once per distinct line+message to errors.log (system/fault_log.hpp, player builds);
//   - written to stderr on the host runners (dev_hooks().log_faults);
//   - OR2_STRICT_FAULTS=1 aborts on the first one (tests, host audit runs).
// A catch that is an expected control path still reports: the counts say how often it fires.
// tools/decomp_silent_catches.py fails the build tests on a catch that does not report.
#include "system/dev_hooks.hpp"
#include "system/fault_log.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <map>
#include <mutex>
#include <string>
#include <utility>
namespace outrun::platform {
struct PortFaultState {
    std::mutex lock;
    std::map<std::pair<const char*,int>,std::uint64_t> counts;
    std::uint64_t total{};
};
// Port diagnostic: exit handlers and late owner destructors still report.
// Keep this one bounded process-lifetime registry alive through their teardown.
inline PortFaultState& port_fault_state(){static auto* const s=new PortFaultState;return *s;}
inline bool port_fault_strict(){
    static const bool strict=[]{const char* v=std::getenv("OR2_STRICT_FAULTS");return v&&*v&&*v!='0';}();
    return strict;
}
inline void port_fault(const char* file,int line,const char* what){
    if(!what)what="(no message)";
    std::uint64_t n;
    {auto& s=port_fault_state();std::lock_guard<std::mutex> guard(s.lock);n=++s.counts[{file,line}];++s.total;}
    fault_log("port fault %s:%d: %s",file,line,what);
    if(n==1)dev_log("[port fault] %s:%d: %s",file,line,what);
    if(port_fault_strict()){
        std::fprintf(stderr,"[port fault] OR2_STRICT_FAULTS: %s:%d: %s\n",file,line,what);
        std::fflush(stderr);
        std::abort();
    }
}
// The message of the exception being handled (inside a catch block).
inline const char* port_fault_current_what(){
    try{throw;}
    catch(const std::exception& e){static thread_local std::string w;w=e.what();return w.c_str();}
    catch(...){return "non-standard exception";}
}
inline std::uint64_t port_fault_total(){auto& s=port_fault_state();std::lock_guard<std::mutex> guard(s.lock);return s.total;}
// One line per reporting site, for the host runners' exit summary.
inline void port_fault_summary(std::FILE* out){
    auto& s=port_fault_state();std::lock_guard<std::mutex> guard(s.lock);
    if(!s.total)return;
    std::fprintf(out,"port faults total=%llu\n",static_cast<unsigned long long>(s.total));
    for(const auto& [site,n]:s.counts)
        std::fprintf(out,"  port fault %s:%d x%llu\n",site.first,site.second,static_cast<unsigned long long>(n));
}
}
// Inside any catch block: reports the exception being handled (no variable needed).
#define OR2_PORT_FAULT() ::outrun::platform::port_fault(__FILE__,__LINE__,::outrun::platform::port_fault_current_what())
