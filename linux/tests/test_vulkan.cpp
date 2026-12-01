// Linux port check that needs no game data and no display: the Vulkan
// context opens off screen with the port's SPIR-V (every module is created
// at start), clears the compositor image and reads it back.
#include "render/vulkan/vk_context.hpp"
#include <cstdio>
#include <exception>
#include <string>
using namespace outrun::render::vulkan;
int main(){
    try{
        Context context(64,64,false);
        const auto target=context.display_target();
        context.clear({target,{}},1u,0xff336699u,1.f,0u);
        const auto pixels=context.readback(target);
        if(pixels.size()!=64u*64u*4u){std::fprintf(stderr,"FAIL: readback size %zu\n",pixels.size());return 1;}
        const auto* p=pixels.data()+(32u*64u+32u)*4u;
        if(p[0]!=0x33||p[1]!=0x66||p[2]!=0x99||p[3]!=0xff){
            std::fprintf(stderr,"FAIL: cleared pixel %02x%02x%02x%02x, expected 336699ff\n",p[0],p[1],p[2],p[3]);return 1;}
        std::printf("linux vulkan: %s, clear + readback ok\n",context.device_name());
        return 0;
    }catch(const std::exception& e){
        // No Vulkan driver on the build machine: skipped, not failed.
        const std::string what=e.what();
        if(what.find("Create Vulkan instance")!=std::string::npos||what.find("No Vulkan physical device")!=std::string::npos){
            std::fprintf(stderr,"SKIP: %s\n",e.what());return 77;}
        std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;
    }
}
