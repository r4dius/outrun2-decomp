#pragma once
#include "platform/pc_dds.hpp"
#include <algorithm>
#include <cstring>
namespace outrun::platform {
// Conservative alpha floor used for native FFP endpoint specialization.
// Preserve the previous result, including unused BC3 transparent entries and
// padded BC texels. Stop once zero makes the remaining scan irrelevant.
inline std::uint8_t pc_dds_level_alpha_floor(PcDdsTexture::Format format,const std::uint8_t* data,
                                           std::size_t size,unsigned minimum=255u){
    switch(format){
    case PcDdsTexture::Format::rgba8:
        for(std::size_t i=3;i<size;i+=4)minimum=std::min<unsigned>(minimum,data[i]);
        break;
    case PcDdsTexture::Format::bc1:
        for(std::size_t i=0;i+8<=size;i+=8){
            const unsigned first=data[i]|data[i+1]<<8,second=data[i+2]|data[i+3]<<8;
            if(first>second)continue;
            std::uint32_t indices;std::memcpy(&indices,data+i+4,4);
            if(indices&(indices>>1)&0x55555555u)return 0;
        }
        break;
    case PcDdsTexture::Format::bc2:
        for(std::size_t i=0;i+16<=size;i+=16){
            for(unsigned k=0;k<8;++k){
                const unsigned pair=data[i+k];
                minimum=std::min(minimum,std::min(pair&15u,pair>>4)*17u);
            }
            if(!minimum)return 0;
        }
        break;
    case PcDdsTexture::Format::bc3:
        for(std::size_t i=0;i+16<=size;i+=16){
            if(data[i]<=data[i+1]||!data[i+1])return 0;
            minimum=std::min<unsigned>(minimum,data[i+1]);
        }
        break;
    default:return 0;
    }
    return std::uint8_t(minimum);
}
inline std::uint8_t pc_dds_alpha_floor(const PcDdsTexture& texture){
    auto minimum=std::uint8_t(255u);
    for(const auto& face:texture.faces)for(const auto& level:face){
        minimum=pc_dds_level_alpha_floor(texture.format,level.data.data(),level.data.size(),minimum);
        if(!minimum)return 0;
    }
    return minimum;
}
}
