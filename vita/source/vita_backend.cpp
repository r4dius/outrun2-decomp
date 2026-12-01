#include "vita_root.hpp"   // R18s
#include "vita_backend.hpp"
#include "gl_display.hpp"
#include "gl_d3d9.hpp"
#include "gxm_context.hpp"
#include "gxm_display.hpp"
#include "gxm_d3d9.hpp"
#include <vitaGL.h>
#include <cctype>
#include <cstdio>
namespace outrun::vita_runtime {
namespace {GraphicsBackend g_backend=GraphicsBackend::vitagl;}
GraphicsBackend graphics_backend(){return g_backend;}
const char* graphics_backend_name(){return g_backend==GraphicsBackend::gxm?"sceGxm":"vitaGL";}
bool vita_graphics_initialize(std::string& error){
    static bool done=false;if(done)return true;
    if(std::FILE* f=std::fopen((std::string(vita_root())+"/vita-debug.txt").c_str(),"rb")){unsigned m=0;if(std::fscanf(f,"%u",&m)==1)g_vita_debug=m;std::fclose(f);
        char t[48];std::snprintf(t,sizeof t,"debug mode %u",g_vita_debug);vita_trace(t);}
    // vita-backend.txt: "gxm" for the direct sceGxm backend, anything else (or no file) vitaGL.
    if(std::FILE* f=std::fopen((std::string(vita_root())+"/vita-backend.txt").c_str(),"rb")){char word[16]{};
        if(std::fscanf(f,"%15s",word)==1){for(auto& c:word)c=char(std::tolower(static_cast<unsigned char>(c)));
            if(std::string(word)=="gxm")g_backend=GraphicsBackend::gxm;}
        std::fclose(f);}
    {char t[48];std::snprintf(t,sizeof t,"graphics backend %s",graphics_backend_name());vita_trace(t);}
    const bool ok=g_backend==GraphicsBackend::gxm?gxm::initialize(error):vita_gl_initialize(error);
    done=ok;return ok;
}
void graphics_memory_free(unsigned& ram_kb,unsigned& vram_kb){
    if(g_backend==GraphicsBackend::gxm){gxm::memory_free(ram_kb,vram_kb);return;}
    ram_kb=unsigned(vglMemFree(VGL_MEM_RAM)/1024u);vram_kb=unsigned(vglMemFree(VGL_MEM_VRAM)/1024u);
}
std::unique_ptr<VitaDisplay> make_vita_display(){
    if(g_backend==GraphicsBackend::gxm)return std::make_unique<GxmDisplay>();
    return std::make_unique<GlDisplay>();
}
std::unique_ptr<VitaD3D9Device> make_vita_device(unsigned width,unsigned height){
    if(g_backend==GraphicsBackend::gxm)return std::make_unique<GxmD3D9Device>(width,height);
    return std::make_unique<VitaGLD3D9Device>(width,height);
}
}
