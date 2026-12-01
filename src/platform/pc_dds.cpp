#include "platform/pc_dds.hpp"
#include "render/texture_decode.hpp"

namespace outrun::platform {
namespace {
bool owns_texture_bytes(const PcTextureFileRequest& request){
    if(!request.archive||!request.data||request.decoded)return false;
    const auto from=reinterpret_cast<std::uintptr_t>(request.data);
    const auto base=reinterpret_cast<std::uintptr_t>(request.archive->data());
    return from>=base&&from-base<=request.archive->size()&&request.size<=request.archive->size()-(from-base);
}
}
bool pc_authored_archive_texture(const PcTextureFileRequest& request,PcAuthoredTextureInfo& info){
    if(request.cube||!owns_texture_bytes(request))return false;
    render::AuthoredBcTexture view;
    if(!render::view_authored_bc_texture({request.data,request.size,false,request.mip_levels},view))return false;
    info={view.format,view.width,view.height,view.levels};
    return true;
}
bool pc_native_archive_texture(const PcTextureFileRequest& request,PcAuthoredTextureInfo& info){
    if(!owns_texture_bytes(request))return false;
    render::TextureImageDescription description;
    if(!render::describe_texture_image({request.data,request.size,request.cube,request.mip_levels},description))return false;
    info={description.format,description.width,description.height,description.levels};
    return true;
}
bool pc_d3dx_texture_from_file(const PcTextureFileRequest& request,PcDdsTexture& output,std::string& error){
    const auto filter=request.mip_filter&255u;
    const auto reduction=filter==1u?render::TextureMipFilter::Copy:filter==2u?render::TextureMipFilter::Nearest:render::TextureMipFilter::Box;
    return render::decode_texture_image({request.data,request.size,request.cube,request.mip_levels,reduction},output,error);
}
std::vector<std::uint8_t> pc_dds_rgba(const PcDdsTexture& image,unsigned face,unsigned level){
    return render::texture_image_rgba(image,face,level);
}
}
