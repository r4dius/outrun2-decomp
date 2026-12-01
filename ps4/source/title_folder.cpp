#include "title_folder.hpp"
#include <unistd.h>
namespace outrun::ps4_runtime {
const std::string& title_directory(){
    static const std::string directory=::access("/app0",W_OK)==0?std::string("/app0"):std::string("/data/OutRun2006");
    return directory;
}
}
