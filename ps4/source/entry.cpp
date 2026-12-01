// PS4 entry: the game's single log (system/log_file.hpp: outrun2006.log at the
// title folder's root, only with LOG FILE on), then the PS5 port's main
// (ps5/source/main.cpp, compiled as or2_ps4_main).
#include "title_folder.hpp"
#include "system/log_file.hpp"
#include <cstdio>
#include <string>
#include <sys/stat.h>
int or2_ps4_main(int argc,char** argv);
int main(int argc,char** argv){
    const auto& title=outrun::ps4_runtime::title_directory();
    mkdir(title.c_str(),0777);
    outrun::platform::log_file_open(title);
    std::fprintf(stdout,"PS4 title folder: %s\n",title.c_str());
    return or2_ps4_main(argc,argv);
}
// thread_local objects with destructors (race_translated.cpp) register them
// through this C++ ABI hook, which the PS4 libc does not export. The game
// threads live until the process ends, so the destructors are not needed.
extern "C" int __cxa_thread_atexit_impl(void (*)(void*),void*,void*){return 0;}
