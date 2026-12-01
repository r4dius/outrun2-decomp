// The game window (Win32): size, Alt+Enter / F11 borderless full screen,
// focus, and the executable's folder.
#include "native_window.hpp"
#include "render/d3d11/d3d11_display.hpp"
#include "enhancements/video.hpp"
#include "enhancements/settings_rows.hpp"
#include <windows.h>
#include <shellapi.h>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>
namespace outrun::windows_runtime {
namespace {
bool closed=false,active=true,fullscreen=false;
RECT windowed_rect{};
std::string utf8(const std::wstring& w){
    if(w.empty())return {};const int n=WideCharToMultiByte(CP_UTF8,0,w.data(),int(w.size()),nullptr,0,nullptr,nullptr);
    std::string s(std::size_t(n),'\0');WideCharToMultiByte(CP_UTF8,0,w.data(),int(w.size()),s.data(),n,nullptr,nullptr);return s;
}
// Alt+Enter / F11: DISPLAY MODE follows (saved, and its row shows the new value).
void report_display_mode(){
    if(auto* b=outrun::enhancements::video_backend()){b->display_mode_changed(fullscreen);outrun::enhancements::settings_backend_changed();}
}
LRESULT CALLBACK window_proc(HWND hwnd,UINT message,WPARAM w,LPARAM l){
    switch(message){
    case WM_CLOSE:closed=true;return 0;
    case WM_ACTIVATEAPP:active=w!=FALSE;return 0;
    case WM_SIZE:
        if(w!=SIZE_MINIMIZED&&LOWORD(l)&&HIWORD(l)){auto& n=native_window();n.width=LOWORD(l);n.height=HIWORD(l);}
        return 0;
    case WM_SYSKEYDOWN:
        if(w==VK_RETURN&&(HIWORD(l)&KF_ALTDOWN)){set_fullscreen(!fullscreen);report_display_mode();return 0;}
        break;
    case WM_KEYDOWN:
        if(w==VK_F11&&!(HIWORD(l)&KF_REPEAT)){set_fullscreen(!fullscreen);report_display_mode();return 0;}
        break;
    case WM_SYSCHAR:return 0;   // no menu beep on Alt+Enter
    case WM_SETCURSOR:
        if(fullscreen&&LOWORD(l)==HTCLIENT){SetCursor(nullptr);return TRUE;}
        break;
    }
    return DefWindowProcW(hwnd,message,w,l);
}
}
NativeWindow& native_window(){
    static NativeWindow w;
    // CreateWindowW sends WM_SIZE (visible window) before it returns: window_proc then asks for
    // the window again; without this guard every nested call created one more window.
    static bool creating=false;
    if(w.hwnd||creating)return w;
    creating=true;
    const HINSTANCE instance=GetModuleHandleW(nullptr);
    WNDCLASSW c{};c.lpfnWndProc=window_proc;c.hInstance=instance;c.lpszClassName=L"OutRun2006Windows";c.hCursor=LoadCursor(nullptr,IDC_ARROW);
    c.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));
    RegisterClassW(&c);
    // Development: OR2_WINDOWS_SIZE=WxH, the window's first client size (high-resolution captures).
    unsigned cw=1280,ch=720;
    if(const char* s=std::getenv("OR2_WINDOWS_SIZE")){unsigned a=0,b=0;if(std::sscanf(s,"%ux%u",&a,&b)==2&&a>=320&&b>=240){cw=a;ch=b;}}
    RECT r{0,0,LONG(cw),LONG(ch)};AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
    w.width=cw;w.height=ch;
    // Development: OR2_WINDOWS_HIDDEN=1 keeps the window hidden (scripted checks off the desktop).
    const DWORD visible=std::getenv("OR2_WINDOWS_HIDDEN")?0u:WS_VISIBLE;
    w.hwnd=CreateWindowW(L"OutRun2006Windows",L"OutRun 2006: Coast 2 Coast",WS_OVERLAPPEDWINDOW|visible,CW_USEDEFAULT,CW_USEDEFAULT,
                         r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);
    creating=false;
    return w;
}
bool pump_window_events(){
    MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
    return !closed;
}
void set_fullscreen(bool on){
    const auto hwnd=static_cast<HWND>(native_window().hwnd);
    if(!hwnd||on==fullscreen)return;
    if(on){
        GetWindowRect(hwnd,&windowed_rect);
        MONITORINFO info{};info.cbSize=sizeof info;GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&info);
        SetWindowLongPtrW(hwnd,GWL_STYLE,WS_POPUP|WS_VISIBLE);
        const auto& m=info.rcMonitor;
        SetWindowPos(hwnd,HWND_TOP,m.left,m.top,m.right-m.left,m.bottom-m.top,SWP_FRAMECHANGED|SWP_NOOWNERZORDER);
    }else{
        SetWindowLongPtrW(hwnd,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE);
        const auto& r=windowed_rect;
        SetWindowPos(hwnd,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED|SWP_NOOWNERZORDER|SWP_NOZORDER);
    }
    fullscreen=on;
}
bool window_fullscreen(){return fullscreen;}
bool window_active(){return active&&GetForegroundWindow()==static_cast<HWND>(native_window().hwnd);}
std::string launch_folder(){
    std::wstring path(MAX_PATH,L'\0');
    const DWORD n=GetModuleFileNameW(nullptr,path.data(),DWORD(path.size()));path.resize(n);
    const auto slash=path.find_last_of(L"\\/");return utf8(slash==std::wstring::npos?L".":path.substr(0,slash));
}
unsigned select_refresh_rate(unsigned){
    MONITORINFOEXW info{};info.cbSize=sizeof info;
    if(!GetMonitorInfoW(MonitorFromWindow(static_cast<HWND>(native_window().hwnd),MONITOR_DEFAULTTOPRIMARY),&info))return 60;
    DEVMODEW mode{};mode.dmSize=sizeof mode;
    return EnumDisplaySettingsW(info.szDevice,ENUM_CURRENT_SETTINGS,&mode)&&mode.dmDisplayFrequency>1?unsigned(mode.dmDisplayFrequency):60u;
}
float monitor_aspect(){
    // The monitor the game window is on (two screens: the one it goes full screen on), else the primary.
    if(const auto hwnd=static_cast<HWND>(native_window().hwnd)){
        MONITORINFO info{};info.cbSize=sizeof info;
        if(GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&info)){
            const auto& m=info.rcMonitor;const int w=m.right-m.left,h=m.bottom-m.top;if(w>0&&h>0)return float(w)/float(h);}
    }
    const int w=GetSystemMetrics(SM_CXSCREEN),h=GetSystemMetrics(SM_CYSCREEN);
    return w>0&&h>0?float(w)/float(h):16.f/9.f;
}
std::string utf8_argument(const wchar_t* w){return utf8(w?std::wstring(w):std::wstring());}
}
// The window for the shared Direct3D 11 back end (render/d3d11/d3d11_display.hpp).
namespace outrun::render {
D3D11Window d3d11_window(){const auto& w=outrun::windows_runtime::native_window();return {w.hwnd,nullptr,w.width,w.height};}
bool d3d11_pump_window_events(){return outrun::windows_runtime::pump_window_events();}
unsigned d3d11_select_refresh_rate(unsigned hz){return outrun::windows_runtime::select_refresh_rate(hz);}
}
#ifdef OR2_WINDOWS_VULKAN
#include <vulkan/vulkan_win32.h>
namespace outrun::windows_runtime {
// The window for the shared Vulkan back end (render/vulkan Context::set_window).
render::vulkan::Context::Window vulkan_window(){
    render::vulkan::Context::Window w;
    w.instance_extensions={VK_KHR_SURFACE_EXTENSION_NAME,VK_KHR_WIN32_SURFACE_EXTENSION_NAME};
    w.create_surface=[](VkInstance instance){
        const auto create=reinterpret_cast<PFN_vkCreateWin32SurfaceKHR>(render::vulkan::get_instance_proc_addr(instance,"vkCreateWin32SurfaceKHR"));
        if(!create)throw std::runtime_error("Vulkan: no VK_KHR_win32_surface");
        VkWin32SurfaceCreateInfoKHR info{VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR};
        info.hinstance=GetModuleHandleW(nullptr);info.hwnd=static_cast<HWND>(native_window().hwnd);
        VkSurfaceKHR surface{};render::vulkan::require(create(instance,&info,nullptr,&surface),"vkCreateWin32SurfaceKHR");return surface;};
    w.drawable_size=[](int& width,int& height){
        // Minimized: zero (the swapchain keeps its images until the window shows again).
        const auto hwnd=static_cast<HWND>(native_window().hwnd);
        if(IsIconic(hwnd)){width=height=0;return;}
        const auto& n=native_window();width=int(n.width);height=int(n.height);};
    w.refresh_hz=[]{return select_refresh_rate(120u);};
    return w;
}
}
#endif
