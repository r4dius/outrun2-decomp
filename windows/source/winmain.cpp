// Windows entry: runtime.log in the game folder, the crash report, then
// or2_windows_main (main.cpp). The executable goes in the Steam game folder,
// next to the original OR2006C2C.EXE.
#include "native_window.hpp"
#include "sampler.hpp"
#include "render/d3d9_relay.hpp"
#include "system/log_file.hpp"   // the single log, LOG FILE
#include <cstdlib>
#include <windows.h>
#include <shellapi.h>
#include <timeapi.h>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
// A crash writes its address and the return addresses on the stack (as
// offsets in the executable, for llvm-symbolizer with the PDB) to runtime.log.
static LONG WINAPI crash_report(EXCEPTION_POINTERS* e){
    const auto base=reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    std::fprintf(stderr,"crash: exception %08lx at exe+0x%llx\n",e->ExceptionRecord->ExceptionCode,
        (unsigned long long)(reinterpret_cast<std::uintptr_t>(e->ExceptionRecord->ExceptionAddress)-base));
    if(e->ExceptionRecord->NumberParameters>=2)std::fprintf(stderr,"  %s address %016llx\n",e->ExceptionRecord->ExceptionInformation[0]?"write":"read",
        (unsigned long long)e->ExceptionRecord->ExceptionInformation[1]);
    const auto& r=*e->ContextRecord;
    std::fprintf(stderr,"  rax=%016llx rbx=%016llx rcx=%016llx rdx=%016llx\n  rsi=%016llx rdi=%016llx r8=%016llx r9=%016llx rsp=%016llx\n",
        r.Rax,r.Rbx,r.Rcx,r.Rdx,r.Rsi,r.Rdi,r.R8,r.R9,r.Rsp);
    CONTEXT c=*e->ContextRecord;
    for(int depth=0;depth<24;++depth){
        DWORD64 image=0;auto* f=RtlLookupFunctionEntry(c.Rip,&image,nullptr);
        if(!f){c.Rip=*reinterpret_cast<DWORD64*>(c.Rsp);c.Rsp+=8;}
        else{void* data=nullptr;DWORD64 frame=0;RtlVirtualUnwind(UNW_FLAG_NHANDLER,image,c.Rip,f,&c,&data,&frame,nullptr);}
        if(!c.Rip)break;
        std::fprintf(stderr,"  #%d %s+0x%llx\n",depth,image==base?"exe":"other",(unsigned long long)(c.Rip-(image?image:0)));
    }
    std::fflush(stderr);
    return EXCEPTION_CONTINUE_SEARCH;
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int){
    // One instance, as 418080: CreateMutexA with the window class name ([74DB8C] = 625E00);
    // no mutex returns 1, an existing one (ERROR_ALREADY_EXISTS) closes it and returns 2,
    // silently. The handle stays open until the process ends.
    const HANDLE instance=CreateMutexA(nullptr,FALSE,"OutRun2006: Coast to Coast");
    if(!instance)return 1;
    if(GetLastError()==ERROR_ALREADY_EXISTS){CloseHandle(instance);return 2;}
    SetUnhandledExceptionFilter(crash_report);
    // 1 ms system timer for every sleep (audio pump, frame waits), honoured on Windows 11 also
    // while the window is hidden or covered (else its timer requests are ignored then).
    {PROCESS_POWER_THROTTLING_STATE state{};state.Version=PROCESS_POWER_THROTTLING_CURRENT_VERSION;
     state.ControlMask=PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION;state.StateMask=0;
     SetProcessInformation(GetCurrentProcess(),ProcessPowerThrottling,&state,sizeof state);}
    timeBeginPeriod(1);
    // Per-monitor DPI: the swap chain gets the real pixel size, not a scaled one.
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    // The console streams into outrun2006.log when LOG FILE is on (system/log_file.hpp); no log otherwise.
    outrun::platform::log_file_open(outrun::windows_runtime::launch_folder());
    std::vector<std::string> args;int count=0;
    if(wchar_t** argv=CommandLineToArgvW(GetCommandLineW(),&count)){
        for(int i=0;i<count;++i)args.push_back(outrun::windows_runtime::utf8_argument(argv[i]));LocalFree(argv);}
    std::vector<char*> argv;for(auto& a:args)argv.push_back(a.data());argv.push_back(nullptr);
    outrun::windows_runtime::sampler_start();   // OR2_WINDOWS_SAMPLE only
    if(std::getenv("OR2_WINDOWS_SAMPLE_RENDER"))outrun::render::D3D9Relay::on_thread_start=outrun::windows_runtime::sampler_target_this_thread;
    const int rc=or2_windows_main(int(args.size()),argv.data());
    outrun::windows_runtime::sampler_stop();
    timeEndPeriod(1);
    return rc;
}
