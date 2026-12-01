#include "platform/pc_dds_alpha_provenance.hpp"
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace outrun::platform;
namespace {
unsigned checks{};
void require(bool value){++checks;if(!value){std::fprintf(stderr,"DDS provenance check %u failed\n",checks);std::exit(1);}}
PcDdsTexture image(PcDdsTexture::Format format,bool cube=false){
    PcDdsTexture out;out.width=out.height=4;out.levels=3;out.format=format;out.cube=cube;
    out.faces.resize(cube?6u:1u);
    for(auto& face:out.faces)for(unsigned size:{4u,2u,1u}){
        const auto bytes=format==PcDdsTexture::Format::rgba8?size*size*4u:format==PcDdsTexture::Format::bc1?8u:16u;
        face.push_back({size,size,std::vector<std::uint8_t>(bytes,255)});
    }
    return out;
}
}
int main(){
    for(const auto format:{PcDdsTexture::Format::rgba8,PcDdsTexture::Format::bc1,PcDdsTexture::Format::bc2,PcDdsTexture::Format::bc3})for(const bool cube:{false,true}){
        auto texture=image(format,cube);auto proof=pc_dds_alpha_provenance(texture,17);
        require(proof.known&&proof.handle==17&&proof.width==4&&proof.height==4&&proof.levels==3&&proof.faces==(cube?6u:1u));
        require(proof.format==static_cast<unsigned>(format)&&proof.content_revision==1&&proof.payload_bytes>0);
        require(proof.minimum_alpha==pc_dds_alpha_floor(texture));
        auto crc=crc32(0,Z_NULL,0);std::uint64_t bytes=0;
        for(const auto& face:texture.faces)for(const auto& level:face){crc=crc32(crc,level.data.data(),static_cast<uInt>(level.data.size()));bytes+=level.data.size();}
        require(proof.payload_bytes==bytes&&proof.payload_crc32==crc);
        require(!pc_dds_alpha_provenance(texture,0).known);
        auto invalid=texture;invalid.faces.back().pop_back();require(!pc_dds_alpha_provenance(invalid,17).known);
        invalid=texture;invalid.faces.back().back().data.pop_back();require(!pc_dds_alpha_provenance(invalid,17).known);
        invalid=texture;invalid.faces.back().back().data.push_back(0);require(!pc_dds_alpha_provenance(invalid,17).known);
        invalid=texture;invalid.faces.back().back().width=2;require(!pc_dds_alpha_provenance(invalid,17).known);
        invalid=texture;invalid.faces.back().back().data.clear();require(!pc_dds_alpha_provenance(invalid,17).known);
        invalid=texture;invalid.faces.push_back(texture.faces.front());require(!pc_dds_alpha_provenance(invalid,17).known);
    }
    auto texture=image(PcDdsTexture::Format::rgba8,true);
    require(pc_dds_alpha_provenance(texture,3).minimum_alpha==255);
    texture.faces.back().back().data[3]=128;require(pc_dds_alpha_provenance(texture,3).minimum_alpha==128);
    texture.faces[0][0].data[3]=0;const auto transparent=pc_dds_alpha_provenance(texture,3);
    require(transparent.known&&transparent.minimum_alpha==0); // Known transparency is not opacity.
    texture.width=0;require(!pc_dds_alpha_provenance(texture,3).known);
    texture.width=4;texture.levels=33;require(!pc_dds_alpha_provenance(texture,3).known);
    texture.levels=4;require(!pc_dds_alpha_provenance(texture,3).known);
    texture=image(PcDdsTexture::Format::rgba8);texture.format=static_cast<PcDdsTexture::Format>(99);
    require(!pc_dds_alpha_provenance(texture,3).known);
    texture=image(PcDdsTexture::Format::rgba8);texture.width=texture.height=std::numeric_limits<std::uint32_t>::max();
    texture.faces[0][0].width=texture.faces[0][0].height=texture.width;
    require(!pc_dds_alpha_provenance(texture,3).known);
    // A changed payload has distinct evidence; the CRC alone never proves GPU state.
    auto a=image(PcDdsTexture::Format::rgba8),b=a;b.faces[0][0].data[0]=0;
    require(pc_dds_alpha_provenance(a,3).payload_crc32!=pc_dds_alpha_provenance(b,3).payload_crc32);
    std::printf("DDS alpha provenance: %u checks passed\n",checks);
}
