#pragma once
// Port addition (not original code): the caches the port builds (shader and pipeline caches) live in
// a cache/ folder of the game folder, never anywhere else. An older build's cache elsewhere is not
// used: the caches are built again.
#include <filesystem>
#include <string>
#include <system_error>
namespace outrun::platform {
// <folder>/cache/<name>, the folder created.
inline std::string cache_file(const std::string& folder,const char* name){
    namespace fs=std::filesystem;
    const fs::path dir=fs::path(folder)/"cache";
    std::error_code ec;fs::create_directories(dir,ec);
    return (dir/name).string();
}
}
