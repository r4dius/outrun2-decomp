// Port (R102): a file texture parsed / decoded ahead (PcTextureFileRequest::decoded) is what the device creates: its
// own bytes are not parsed again (here: the request's data are another, smaller file, so a second parse would show).
#include "platform/pc_soft_d3d9.hpp"
#include "driving/pc_driving.hpp"
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <vector>
using namespace outrun;
namespace {
unsigned checks{};
void check(bool b,const char* s){++checks;if(!b)throw std::runtime_error(s);}
// a one-level BC1 DDS, w x h (whole blocks)
std::vector<std::uint8_t> dds(std::uint32_t w,std::uint32_t h){
    std::vector<std::uint8_t> v(128+std::size_t(w/4)*(h/4)*8);driving::Bytes d(v.data(),v.size());
    d.put32(0,0x20534444);d.put32(4,124);d.put32(8,0x81007);d.put32(12,h);d.put32(16,w);d.put32(20,std::uint32_t(v.size()-128));
    d.put32(28,1);d.put32(76,32);d.put32(80,4);d.put32(84,0x31545844);d.put32(108,0x1000);
    return v;
}
platform::PcTextureFileRequest request(const std::vector<std::uint8_t>& f){
    platform::PcTextureFileRequest q;q.data=f.data();q.size=std::uint32_t(f.size());
    q.width=q.height=0xffffffffu;q.mip_levels=1;q.pool=1;q.filter=1;q.mip_filter=1;return q;
}
std::shared_ptr<platform::PcDecodedTextureFile> ahead(const std::vector<std::uint8_t>& f,bool decode){
    auto d=std::make_shared<platform::PcDecodedTextureFile>();
    d->bytes=std::make_shared<const std::vector<std::uint8_t>>(f);d->request=request(*d->bytes);
    if(decode){platform::pc_decode_texture_file(*d);d->state=2;}
    return d;
}
class ArchiveDevice:public platform::PcSoftD3D9Device {
public:
    ArchiveDevice():PcSoftD3D9Device(16,16){}
    std::uint32_t add(const platform::PcTextureFileRequest& request){
        platform::PcAuthoredTextureInfo info;
        return platform::pc_authored_archive_texture(request,info)?add_archive_texture(request,info):0u;
    }
    const std::vector<std::uint8_t>& blocks(std::uint32_t handle)const{
        return object(handle)->texture.faces[0][0].data;
    }
};
void check_archive_texture(std::vector<std::uint8_t> file){
    file.at(128)=0x5a;
    auto embedded=std::make_shared<std::vector<std::uint8_t>>(24u);
    embedded->insert(embedded->end(),file.begin(),file.end());
    auto q=request(file);
    q.archive=embedded;
    ArchiveDevice first;
    check(!first.add(q),"unrelated bytes cannot borrow this PMT");
    q.data=embedded->data()+24u;
    q.mip_levels=4;
    check(!first.add(q),"generated mip levels retain the original loader");
    q.mip_levels=1;
    const auto handle=first.add(q);
    std::uint32_t width=0,height=0;
    check(handle&&first.texture_level_size(handle,0,width,height)&&width==8u&&height==8u,
        "deferred file keeps its original dimensions");
    check(first.blocks(handle).empty(),"deferred file has no duplicate blocks");
    std::weak_ptr<const std::vector<std::uint8_t>> lease=q.archive;
    q.archive.reset();
    embedded.reset();
    check(!lease.expired(),"device holds the owning PMT archive");
    ArchiveDevice second;
    second.adopt(first);
    check(lease.expired(),"API adoption materializes and releases the archive");
    check(second.blocks(handle)==std::vector<std::uint8_t>(file.begin()+128,file.end()),
        "API adoption preserves the original handle and exact compressed blocks");
}
}
int main(){try{
    const auto big=dds(64,32),small=dds(8,8);
    for(const bool decode:{true,false}){   // done on the worker, or not begun (the creation does it)
        auto q=request(small);q.decoded=ahead(big,decode);
        platform::PcDdsTexture t;std::string error;
        check(platform::pc_texture_file_parse(q,t,error),"the decoded file parsed");
        check(t.width==64u&&t.height==32u,"pc_texture_file_parse: the decoded file's texture, not the request's bytes");
        platform::PcSoftD3D9Device device(16,16);std::uint32_t w=0,h=0;
        auto q2=request(small);q2.decoded=ahead(big,decode);
        const auto handle=device.create_texture_from_file(q2);
        check(handle&&device.texture_level_size(handle,0,w,h)&&w==64u&&h==32u,"PcSoftD3D9Device: the decoded file's texture");
    }
    {platform::PcDdsTexture t;std::string error;   // no decoded file: the request's own bytes
     check(platform::pc_texture_file_parse(request(small),t,error)&&t.width==8u,"no decoded file: parsed here");}
    check_archive_texture(small);
    std::printf("texture file decoded: %u checks\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"texture file decoded: %s\n",e.what());return 1;}}
