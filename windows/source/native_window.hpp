#pragma once
// The one game window (window_win32.cpp). or2_windows_main (main.cpp) runs
// on the thread that owns it.
#include <string>
#ifdef OR2_WINDOWS_VULKAN
#include "render/vulkan/vk_context.hpp"
#endif
namespace outrun::windows_runtime {
struct NativeWindow {
    void* hwnd{};                // HWND
    unsigned width{},height{};   // client area in pixels (the swap chain follows it)
};
NativeWindow& native_window();
// Dispatches the pending window events; false once the window was closed.
bool pump_window_events();
// Alt+Enter / F11: borderless full screen on the window's monitor, or back.
void set_fullscreen(bool on);
bool window_fullscreen();
// True while the game window has the keyboard focus (keyboard and gamepad
// input are ignored in the background).
bool window_active();
// The executable's folder: the Steam game folder it is copied into.
std::string launch_folder();
// The refresh rate of the window's monitor (the PC never changes the mode).
unsigned select_refresh_rate(unsigned hz);
// Width / height of the primary monitor (16/9 when unknown).
float monitor_aspect();
// A command-line argument (UTF-16) as UTF-8.
std::string utf8_argument(const wchar_t* w);
#ifdef OR2_WINDOWS_VULKAN
// The window as the shared Vulkan back end takes it (Win32 surface).
render::vulkan::Context::Window vulkan_window();
#endif
}
int or2_windows_main(int argc,char** argv);
