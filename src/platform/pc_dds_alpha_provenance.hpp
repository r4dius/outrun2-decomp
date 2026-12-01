#pragma once
#include "platform/pc_dds_alpha_floor.hpp"
#include "platform/diagnostic_resources.hpp"
#include <limits>
#include <zlib.h>
namespace outrun::platform {
// Selected, fully parsed DDS data only. This does not establish that a GPU
// resource still contains these bytes: the backend must separately prove its
// upload, ownership and absence of subsequent writes. CRC is evidence identity,
// never an authorization based on a hash match.
inline DiagnosticTextureAlpha pc_dds_alpha_provenance(const PcDdsTexture& texture,std::uint32_t handle){
    DiagnosticTextureAlpha out{};
    if(!handle||!texture.width||!texture.height||!texture.levels||texture.levels>32u||
       texture.faces.size()!=(texture.cube?6u:1u)||
       (texture.cube&&texture.width!=texture.height))return out;
    const auto format=static_cast<unsigned>(texture.format);
    if(format>static_cast<unsigned>(PcDdsTexture::Format::rgba8))return out;
    unsigned maximum_levels=1;
    for(auto dimension=std::max(texture.width,texture.height);dimension>1u;dimension>>=1u)++maximum_levels;
    if(texture.levels>maximum_levels)return out;
    auto crc=crc32(0,Z_NULL,0);std::uint64_t total=0;
    for(const auto& face:texture.faces){
        if(face.size()!=texture.levels)return out;
        auto width=texture.width,height=texture.height;
        for(const auto& level:face){
            if(level.width!=width||level.height!=height)return out;
            const std::uint64_t units_w=texture.format==PcDdsTexture::Format::rgba8?width:(std::uint64_t(width)+3u)/4u;
            const std::uint64_t units_h=texture.format==PcDdsTexture::Format::rgba8?height:(std::uint64_t(height)+3u)/4u;
            const unsigned bytes_per_unit=texture.format==PcDdsTexture::Format::rgba8?4u:texture.format==PcDdsTexture::Format::bc1?8u:16u;
            if(units_w>std::numeric_limits<std::uint64_t>::max()/units_h/bytes_per_unit)return out;
            const auto bytes=units_w*units_h*bytes_per_unit;
            if(bytes!=level.data.size()||total>std::numeric_limits<std::uint64_t>::max()-bytes)return out;
            total+=bytes;
            // zlib's byte count is uInt even on 64-bit hosts.
            for(std::size_t offset=0;offset<level.data.size();){
                const auto count=static_cast<uInt>(std::min<std::size_t>(level.data.size()-offset,1048576u));
                crc=crc32(crc,level.data.data()+offset,count);offset+=count;
            }
            width=std::max(1u,width>>1u);height=std::max(1u,height>>1u);
        }
    }
    out.known=true;out.handle=handle;out.minimum_alpha=pc_dds_alpha_floor(texture);
    out.width=texture.width;out.height=texture.height;out.levels=texture.levels;
    out.faces=static_cast<std::uint32_t>(texture.faces.size());out.format=format;
    out.payload_crc32=static_cast<std::uint32_t>(crc);out.content_revision=1;out.payload_bytes=total;
    return out;
}
}
