#pragma once
#include <string>
#include <vector>

namespace outrun::ps5_runtime {
// Native titles use the OS-provided per-title mount; payload/host builds
// resolve the executable directory. No physical installation path is stored.
std::string title_directory(int argc,char** argv);
std::string storage_home(int argc,char** argv);
// user/ and OutRunPS5/ of older installs, read once by prepare_user_storage.
std::vector<std::string> legacy_user_folders(const std::string& title);
// The native CRT entry is compiled without exceptions. Keep its error
// boundary in the application archive, which has the normal C++ runtime.
bool prepare_native_storage(int argc,char** argv,std::string& home) noexcept;
// Copies missing user files once; never changes or removes a legacy source.
// The explicit source list also permits isolated host regression checks.
void prepare_user_storage(const std::string& home,const std::vector<std::string>& legacy,const std::string& title={});
void configure_storage(const std::string& home);
}
