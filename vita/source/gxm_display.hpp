#pragma once
// The Vita screen on sceGxm (the direct backend): the same composition as GlDisplay (the PC
// frame, the title movie, the START loading scene, the frontend quads of the 1280x720 logical
// frame, scaled to 960x544 with its aspect kept), drawn into the display buffers of gxm_context.
#include "vita_backend.hpp"
#include "gxm_context.hpp"
#include "gxm_texture.hpp"
#include <map>
namespace outrun::vita_runtime {
class GxmDisplay final: public VitaDisplay {
public:
    ~GxmDisplay()override;
    bool open(unsigned width,unsigned height,std::string& error)override;
    void set_frame(unsigned width,unsigned height)override{width_=width;height_=height;}
    void clear()override;
    unsigned texels(const void*,platform::MeshPreviewTextureFormat,unsigned,unsigned,const std::vector<std::uint8_t>&)override;
    void quad(const std::array<platform::MeshPreviewVertex,4>&,unsigned texture,unsigned,unsigned)override;
    void rgba(const void*,const std::uint8_t*,unsigned,unsigned,int,int,int,int)override;
    void pc_frame(unsigned texture,int,int,int,int)override;
    bool set_fxaa(bool on)override;
    bool present(std::string& error)override;
private:
    void begin();
    void draw(const std::array<platform::MeshPreviewVertex,4>&,unsigned texture,bool blend,bool flip_v,bool post=false);
    void rectangle(unsigned texture,int,int,int,int,bool blend,bool flip_v,bool post=false);
    std::map<const void*,std::pair<gxm::Image,unsigned>> images_;   // the image and its texture handle
    gxm::Program vertex_{},fragment_{};
    SceGxmVertexProgram* vertex_program_{};SceGxmFragmentProgram* opaque_{};SceGxmFragmentProgram* blended_{};
    unsigned sampler_{};std::uint16_t* indices_{};gxm::Image white_{};unsigned white_handle_{};
    gxm::Program fxaa_fragment_{};SceGxmFragmentProgram* fxaa_program_{};
    const SceGxmProgramParameter* fxaa_texel_{};unsigned fxaa_sampler_{};
    bool fxaa_enabled_{},fxaa_failed_{},fxaa_traced_{};
    unsigned width_{},height_{};
};
namespace gxm {
// Textures the display can show by handle (its own images and the device's back buffer).
unsigned texture_handle(const SceGxmTexture* texture,unsigned reuse=0);
const SceGxmTexture* texture_of(unsigned handle);
}
}
