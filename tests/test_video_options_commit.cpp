// Actual persistence, external-edit preservation and callback observations.
#include "enhancements/gpu_backend.hpp"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
using namespace outrun::enhancements;
namespace {
unsigned checks;
void check(bool value,const char* reason){++checks;if(!value){std::fprintf(stderr,"video options: %s\n",reason);std::exit(1);}}
std::string read(const std::string& path){std::ifstream file(path,std::ios::binary);return {std::istreambuf_iterator<char>(file),{}};}
void write(const std::string& path,const std::string& text){std::ofstream file(path,std::ios::binary);file<<text;check(bool(file),"fixture file written");}
}
int main(){
    const std::string path="test_video_options_commit.ini",temporary=path+".tmp";
    check(!std::filesystem::exists(path)&&!std::filesystem::exists(temporary),"fixture owns fresh output paths");
    write(path,"# retained\ncustom=77\nresolution=1920x1080\napi=d3d11\ndisplay=fullscreen\n");
    VideoSettings initial;initial.resolution={1920,1080};initial.widescreen=true;initial.fullscreen=true;
    GpuVideoBackend backend(path,initial);std::vector<std::string> events;
    backend.set_graphics_apis({{"d3d11","Direct3D 11"},{"vulkan","Vulkan"}},0,[&](std::uint8_t index){
        const auto file=read(path);check(index==1,"requested API passed to callback");
        check(file.find("resolution=1280x720\n")!=std::string::npos&&file.find("api=vulkan\n")!=std::string::npos,"API callback observes saved video and API keys");
        check(file.find("display=fullscreen\n")!=std::string::npos,"API callback retains previous display-file observation");
        events.push_back("api");return true;
    });
    backend.set_display_mode([&](bool fullscreen){
        if(events.empty()&&fullscreen)return; // Initial attachment follows existing behavior.
        check(!fullscreen&&read(path).find("display=window\n")!=std::string::npos,"display callback observes its saved preference");
        events.push_back("display");
    });
    auto selected=backend.current();selected.resolution={1280,720};selected.api=1;selected.fullscreen=false;
    backend.apply(selected);
    check(events==std::vector<std::string>{"api","display"},"API/display callback order preserved");
    const auto saved=read(path);check(saved.find("# retained\ncustom=77\n")!=std::string::npos,"unrelated input lines preserved");
    check(saved.find("fsr_quality=")!=std::string::npos&&saved.find("frame_generation_factor=")!=std::string::npos,"complete video preference group persisted");
    // A directory at the temporary path makes any rewrite fail. An unchanged
    // save must succeed without attempting that write or replacing the file.
    check(std::filesystem::create_directory(temporary),"block unnecessary temporary writes");
    check(write_options(path,{{"api","vulkan"}}),"identical save succeeds without a writable temporary file");
    check(read(path)==saved,"identical save preserves exact file bytes");
    backend.apply(backend.current());check(read(path)==saved&&events.size()==2,"unchanged apply needs no persistence or display callback");
    check(!write_options(path,{{"api","d3d11"}})&&read(path)==saved,"failed changed save preserves the existing file");
    check(std::filesystem::remove(temporary),"remove owned empty temporary directory");
    write(path,saved+"external=42\n");
    check(write_options(path,{{"resolution","1600x900"}}),"changed save succeeds after external edit");
    check(read(path).find("external=42\n")!=std::string::npos&&read(path).find("resolution=1600x900\n")!=std::string::npos,"fresh external edits survive the next save");
    write(path,"# retained\r\napi=vulkan\r\n");
    check(write_options(path,{{"api","vulkan"}})&&read(path)=="# retained\napi=vulkan\n","first-time line-ending normalization retained");
    check(std::filesystem::remove(path)&&!std::filesystem::exists(temporary),"owned fixture outputs removed");
    std::printf("Video options: %u persistence/callback/no-op/failure/external-edit checks passed\n",checks);
}
