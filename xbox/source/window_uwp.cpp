// Xbox (UWP, Developer Mode) entry: the application's CoreWindow. The game
// loop runs in IFrameworkView::Run on the window's thread and dispatches the
// window events once per frame (pump_window_events).
#include "native_window.hpp"
#include "system/log_file.hpp"   // the single log, LOG FILE
#include "render/d3d11/d3d11_display.hpp"
#include <windows.h>
#include <filesystem>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Graphics.Display.Core.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.UI.Core.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
namespace outrun::xbox_runtime {
using namespace winrt::Windows::ApplicationModel::Core;
using namespace winrt::Windows::UI::Core;
namespace {
CoreWindow window{nullptr};
bool closed=false;
struct App:winrt::implements<App,IFrameworkViewSource,IFrameworkView> {
    IFrameworkView CreateView(){return *this;}
    void Initialize(const CoreApplicationView&){}
    void Load(const winrt::hstring&){}
    void Uninitialize(){}
    void SetWindow(const CoreWindow& w){window=w;window.Closed([](auto&&,auto&&){closed=true;});}
    void Run(){
        window.Activate();
        // In the game folder (LocalState\OutRun2006), like every file the game writes.
        const auto home=local_state_folder()+"/OutRun2006";
        {std::error_code ec;std::filesystem::create_directories(home,ec);}
        outrun::platform::log_file_open(home);   // outrun2006.log when LOG FILE is on (system/log_file.hpp)
        char name[]="OutRunXbox";char* argv[]{name,nullptr};
        or2_xbox_main(1,argv);
        CoreApplication::Exit();
    }
};
}
namespace {
// The HDMI mode prefer_output chose (scanout size of the swap chain, refresh).
unsigned output_width=1920,output_height=1080,output_refresh=0;
}
NativeWindow& native_window(){
    static NativeWindow w;
    // The Xbox shell gives a game a 1920x1080 window; the swap chain has the
    // chosen output mode's size (prefer_output) and is stretched to the output.
    if(!w.core_window){w.core_window=winrt::get_abi(window);w.width=output_width;w.height=output_height;}
    return w;
}
void prefer_output(unsigned height,unsigned hz){
    using namespace winrt::Windows::Graphics::Display::Core;
    try{
        const auto hdmi=HdmiDisplayInformation::GetForCurrentView();if(!hdmi)return;
        const auto current=hdmi.GetCurrentDisplayMode();
        HdmiDisplayMode best{nullptr};
        auto usable=[&](const HdmiDisplayMode& m){return !m.StereoEnabled()&&m.ColorSpace()==current.ColorSpace()&&m.RefreshRate()>=49.0;};
        // The smallest mode holding the 3D height (else the tallest), then the
        // wanted rate at that size (else the rate nearest 60).
        unsigned size=0,tallest=0;
        for(const auto& m:hdmi.GetSupportedDisplayModes())if(usable(m)){const unsigned h=m.ResolutionHeightInRawPixels();
            tallest=std::max(tallest,h);if(h>=height&&(!size||h<size))size=h;}
        if(!size)size=tallest;if(!size)return;
        auto score=[&](const HdmiDisplayMode& m){const double r=m.RefreshRate();return r>=hz-1.0?1000.0+r:-std::abs(r-60.0);};
        for(const auto& m:hdmi.GetSupportedDisplayModes())
            if(usable(m)&&m.ResolutionHeightInRawPixels()==size&&(!best||score(m)>score(best)))best=m;
        if(!best)return;
        output_width=best.ResolutionWidthInRawPixels();output_height=best.ResolutionHeightInRawPixels();output_refresh=unsigned(best.RefreshRate()+0.5);
        if(best.ResolutionHeightInRawPixels()!=current.ResolutionHeightInRawPixels()||std::abs(best.RefreshRate()-current.RefreshRate())>0.5)
            hdmi.RequestSetCurrentDisplayModeAsync(best);   // the shell switches the TV asynchronously
        std::fprintf(stdout,"Xbox output: %ux%u at %u Hz (3D height %u)\n",output_width,output_height,output_refresh,height);
    }catch(...){}
}
bool pump_window_events(){window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);return !closed;}
std::string launch_folder(){return winrt::to_string(winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path());}
std::string local_state_folder(){return winrt::to_string(winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path());}
unsigned select_refresh_rate(unsigned hz){
    using namespace winrt::Windows::Graphics::Display::Core;
    if(output_refresh)return output_refresh;   // prefer_output already chose the mode
    try{
        const auto hdmi=HdmiDisplayInformation::GetForCurrentView();if(!hdmi)return 60;
        const auto current=hdmi.GetCurrentDisplayMode();
        if(current.RefreshRate()>=hz-1.0)return unsigned(current.RefreshRate()+0.5);
        // The same resolution and colour space at the wanted rate (Xbox One X: 1080p/1440p at 120 Hz).
        for(const auto& mode:hdmi.GetSupportedDisplayModes())
            if(mode.ResolutionWidthInRawPixels()==current.ResolutionWidthInRawPixels()&&mode.ResolutionHeightInRawPixels()==current.ResolutionHeightInRawPixels()&&
               mode.ColorSpace()==current.ColorSpace()&&mode.RefreshRate()>=hz-1.0){
                hdmi.RequestSetCurrentDisplayModeAsync(mode);   // the shell switches the TV asynchronously
                return unsigned(mode.RefreshRate()+0.5);
            }
        return unsigned(current.RefreshRate()+0.5);
    }catch(...){return 60;}
}
}
// The window for the shared Direct3D 11 back end (render/d3d11/d3d11_display.hpp).
namespace outrun::render {
D3D11Window d3d11_window(){const auto& w=outrun::xbox_runtime::native_window();return {w.hwnd,w.core_window,w.width,w.height};}
bool d3d11_pump_window_events(){return outrun::xbox_runtime::pump_window_events();}
unsigned d3d11_select_refresh_rate(unsigned hz){return outrun::xbox_runtime::select_refresh_rate(hz);}
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int){
    winrt::Windows::ApplicationModel::Core::CoreApplication::Run(winrt::make<outrun::xbox_runtime::App>());
    return 0;
}
