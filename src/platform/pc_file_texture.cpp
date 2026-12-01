#include "platform/pc_scene_services.hpp"
#include "platform/pc_file_texture.hpp"
#include "platform/pc_dds_alpha_floor.hpp"
#include "render/typed_policy.hpp"
#include <cstdio>
#include <utility>

namespace outrun::platform {
void pc_decode_texture_file(PcDecodedTextureFile& f,bool prepare_device_texels){
    LoadTraceScope attribution(f.trace);LoadOperationTrace timing("texture worker decode");
    f.ok=pc_d3dx_texture_from_file(f.request,f.texture,f.error);
    if(!f.ok||!prepare_device_texels)return;
#if defined(__SWITCH__)
    f.texture.alpha_floor=pc_dds_alpha_floor(f.texture);   // (PcDdsTexture::alpha_floor)
#endif
    // the formats every GPU device makes RGBA8 levels of (keep_compressed: BC levels in whole blocks only)
    const bool blocks=f.texture.format!=PcDdsTexture::Format::rgba8&&f.texture.width%4u==0u&&f.texture.height%4u==0u;
    if(blocks)return;
    f.rgba.resize(f.texture.faces.size());
    for(unsigned face=0;face<f.texture.faces.size();++face)for(unsigned l=0;l<f.texture.faces[face].size();++l)f.rgba[face].push_back(pc_dds_rgba(f.texture,face,l));
}
bool pc_take_texture_file(PcDecodedTextureFile& f){
    std::unique_lock<std::mutex> g(f.lock);
    if(f.state==0){f.state=1;g.unlock();pc_decode_texture_file(f);g.lock();f.state=2;f.done.notify_all();}
    else {LoadTraceScope attribution(f.trace);LoadOperationTrace timing("texture decode wait");f.done.wait(g,[&]{return f.state==2;});}
    return f.ok;
}
bool pc_texture_file_parse(const PcTextureFileRequest& q,PcDdsTexture& out,std::string& error){
    if(!q.decoded)return pc_d3dx_texture_from_file(q,out,error);
    auto& f=*q.decoded;
    if(!pc_take_texture_file(f)){error=f.error;return false;}
    out=std::move(f.texture);return true;
}
std::uint32_t pc_create_sampled_file_texture(PcSceneServices& device,PcTextureFileRequest request,
                                            std::shared_ptr<const std::vector<std::uint8_t>> file){
    namespace t=render::typed;
#if OR2_NATIVE_SCENE_SERVICES
    (void)device;
#else
    if(!t::native_renderer_required){
        return file?device.create_texture_from_owned_file(request,std::move(file))
                   :device.create_texture_from_file(request);
    }
#endif
    auto& backend=t::backend();
    auto* resources=backend.resources.load(std::memory_order_acquire);
    if(!resources)return 0;
    if(file){request.data=file->data();request.size=std::uint32_t(file->size());}
    PcAuthoredTextureInfo archive;
    if(pc_native_archive_texture(request,archive)){
        const auto faces=request.cube?6u:1u;
        return backend.texture_tokens.publish_deferred(*resources,{{},archive.width,archive.height,archive.levels,faces,true},
            [request=std::move(request)](t::Resources& owner){return pc_load_native_file_texture(owner,request).handle;});
    }
    const auto loaded=pc_load_native_file_texture(*resources,request);
    return backend.texture_tokens.publish(*resources,{loaded.handle,loaded.width,loaded.height,loaded.levels,loaded.faces,true});
}
render::typed::ImportedTexture pc_load_native_file_texture(render::typed::Resources& resources,const PcTextureFileRequest& request){
    namespace t=render::typed;
    PcDdsTexture image;
    std::string error;
    if(!pc_texture_file_parse(request,image,error)){
        std::fprintf(stderr,"[native textures] file texture rejected: %s\n",error.c_str());
        return {};
    }
    const auto faces=image.cube?6u:1u;
    if(image.faces.size()!=faces||!image.levels)return {};
    for(const auto& levels:image.faces)if(levels.size()!=image.levels)return {};
    using Format=t::TextureFormat;
    auto output=Format::Rgba8;
    switch(image.format){
    case PcDdsTexture::Format::bc1:output=Format::Bc1;break;
    case PcDdsTexture::Format::bc2:output=Format::Bc2;break;
    case PcDdsTexture::Format::bc3:output=Format::Bc3;break;
    case PcDdsTexture::Format::rgba8:break;
    }
    if(output!=Format::Rgba8&&!resources.supports_bc_textures()){
        for(std::uint32_t face=0;face<faces;++face)
            for(std::uint32_t level=0;level<image.levels;++level)
                image.faces[face][level].data=pc_dds_rgba(image,face,level);
        output=Format::Rgba8;
    }
    std::vector<t::TextureLevel> levels;
    levels.reserve(std::size_t(image.levels)*faces);
    for(std::uint32_t face=0;face<faces;++face)
        for(std::uint32_t level=0;level<image.levels;++level){
            const auto& pixels=image.faces[face][level];
            levels.push_back({{pixels.data.data(),pixels.data.size()},pixels.width,pixels.height,0u,level,face});
        }
    return {resources.create_texture({output,image.width,image.height,image.levels,faces,{levels.data(),levels.size()}}),
        image.width,image.height,faces,image.levels};
}
}
