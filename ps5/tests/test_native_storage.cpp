#include "storage.hpp"
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <stdexcept>
using namespace outrun::ps5_runtime;
namespace {unsigned chdir_calls;}
// Reproduce the native runtime's refused operation: configuring storage must
// succeed with explicit paths without ever invoking this API.
extern "C" int chdir(const char*) noexcept{++chdir_calls;errno=EPERM;return -1;}
int main(){
    unsetenv("OR2_PS5_HOME");unsigned checks=0;
    auto require=[&](bool ok){++checks;if(!ok){std::fprintf(stderr,"native storage check %u failed\n",checks);std::exit(1);}};
    // /app0 when writable (folder install), else the homebrew folder (pkg install; this host).
    const std::string T=title_directory(0,nullptr);
    require(T=="/app0"||T=="/data/homebrew/PPSA99106");
    char executable[]="/unrelated/launcher";char* launch[]{executable};
    require(title_directory(1,launch)==T);
    require(storage_home(0,nullptr)==T);
    auto resolve=[](const char* value){char exe[]="game";std::string arg="--home="+std::string(value);char* args[]{exe,arg.data()};return storage_home(2,args);};
    for(const std::string& path:std::initializer_list<std::string>{"/data/OutRunPS5","/download0/OutRunPS5","../escape",T+"/../escape",T+"0/user",""}){
        bool rejected=false;try{resolve(path.c_str());}catch(const std::exception&){rejected=true;}require(rejected);
    }
    require(resolve((T+"/custom").c_str())==T+"/custom");
    require(resolve((T+"/user/../other").c_str())==T+"/other");
    require(resolve("profiles/test")==T+"/profiles/test");
    require(resolve(T.c_str())==T);
    require(legacy_user_folders(T).front()==T+"/user");
    setenv("OR2_PS5_HOME","/outside/title/user",1);bool rejected=false;
    try{storage_home(0,nullptr);}catch(const std::exception&){rejected=true;}require(rejected);
    std::string home;require(!prepare_native_storage(0,nullptr,home));unsetenv("OR2_PS5_HOME");
    // The payload-only canonical-path guard rejects an outside target before mkdir.
    rejected=false;try{prepare_user_storage("/tmp/outrun-must-not-create-this",{});}catch(const std::exception&){rejected=true;}require(rejected);
    const auto original_cwd=std::filesystem::current_path();
    configure_storage("/app0");
    require(chdir_calls==0);require(std::filesystem::current_path()==original_cwd);
    for(const char* key:{"OR2_VK_CACHE","OR2_PS5_VK_CACHE"})
        require(std::string(std::getenv(key))=="/app0/cache/vulkan-pipelines.cache");
    for(const char* key:{"MESA_SHADER_CACHE_DIR","MESA_GLSL_CACHE_DIR"})
        require(std::string(std::getenv(key))=="/app0/cache/radv");
    require(std::string(std::getenv("XDG_CACHE_HOME"))=="/app0/cache");
    std::printf("ps5_native_storage: %u checks; per-title mount, containment, absolute caches, EPERM chdir never called\n",checks);
}
