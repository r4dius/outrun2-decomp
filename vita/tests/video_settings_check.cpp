#include "video_settings.hpp"
#include "fxaa_surface.hpp"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <cstdio>
using namespace outrun;
using namespace vita_runtime;
namespace {
unsigned checks{};
void require(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
std::string read(const std::filesystem::path& p){std::ifstream f(p);return {std::istreambuf_iterator<char>(f),{}};}
}
int main(int argc,char** argv){try{
    require(argc==2,"scratch directory argument required");
    auto dir=std::filesystem::absolute(argv[1]);require(!std::filesystem::exists(dir),"scratch must be new");
    std::filesystem::create_directories(dir);const auto ini=dir/"options.ini";
    {std::ofstream f(ini);f<<"# keep\nrender_worker=1\nresolution=640x480\nantialiasing=off\nantialiasing=off\nframerate=30\nwidescreen=0\ncustom=value";}
    VitaVideoBackend video(ini.string(),544,30,true,enhancements::Antialiasing::Off,true);
    require(video.antialiasing_modes()==std::vector<enhancements::Antialiasing>{enhancements::Antialiasing::Off,enhancements::Antialiasing::Fxaa},"FXAA menu modes missing");
    unsigned pushes=0;enhancements::VideoSettings pushed;
    video.attach([&](const auto& s){pushed=s;++pushes;});
    auto s=video.current();s.antialiasing=enhancements::Antialiasing::Fxaa;video.apply(s);
    require(pushes==2&&pushed.antialiasing==enhancements::Antialiasing::Fxaa,"live FXAA setting not pushed");
    auto text=read(ini);require(text.find("antialiasing=fxaa\n")!=std::string::npos,"FXAA not saved");
    require(text.find("render_worker=1\n")!=std::string::npos&&text.find("custom=value\n")!=std::string::npos,"unrelated options lost");
    require(text.find("antialiasing=")==text.rfind("antialiasing="),"duplicate AA keys retained");
    enhancements::Antialiasing parsed=enhancements::Antialiasing::Off;
    require(enhancements::parse_antialiasing("fxaa",parsed),"FXAA reload parser failed");
    VitaVideoBackend reload(ini.string(),544,30,true,parsed,true);
    require(reload.current().antialiasing==enhancements::Antialiasing::Fxaa,"FXAA restart selection lost");
    s=video.current();s.antialiasing=enhancements::Antialiasing::Off;video.apply(s);
    require(read(ini).find("antialiasing=off\n")!=std::string::npos,"FXAA disable not persisted");
    require(video.default_settings()->antialiasing==enhancements::Antialiasing::Off,"reset enabled FXAA");
    VitaVideoBackend unsupported(ini.string(),544,30,true,parsed,false);
    require(unsupported.antialiasing_modes().size()==1&&unsupported.current().antialiasing==enhancements::Antialiasing::Off,"unsupported backend advertises FXAA");
    // Exercise the actual colour exchange contract, including two consecutive
    // frames. Depth/stencil and the back-buffer object's identity must survive.
    struct Image {int texture,data;};
    struct Surface {int colour,colour_data,depth,stencil;bool has_depth;};
    Image back_image{1,11},filtered_image{2,22};
    Surface back{101,11,31,41,true},filtered{202,22,0,0,false};
    fxaa_exchange_colour(back_image,back,filtered_image,filtered);
    require(back_image.data==22&&back.colour_data==22&&back.colour==202,"filtered image not presented");
    require(back.depth==31&&back.stencil==41&&back.has_depth,"FXAA replaced scene depth/stencil");
    require(!filtered.has_depth&&filtered.depth==0,"FXAA target acquired depth ownership");
    fxaa_exchange_colour(back_image,back,filtered_image,filtered);
    require(back_image.data==11&&back.colour_data==11&&back.depth==31,"second FXAA frame broke image/depth ownership");
    std::filesystem::remove_all(dir);
    std::printf("Vita video: %u checks passed; FXAA menu/apply/save/reload/reset and colour/depth exchange\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Vita video FAIL: %s\n",e.what());return 1;}}
