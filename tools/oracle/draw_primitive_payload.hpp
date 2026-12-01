#pragma once
#include <cstdint>
#include <stdexcept>
namespace oracle_draw {
// Recording limit, not a Direct3D device limit. Exceeding it is unverified.
inline constexpr std::uint32_t PrimitiveTraceCapacity=0x300000u;
inline std::uint64_t primitive_up_vertices(std::uint32_t type,std::uint32_t count){
    if(type<1u||type>6u)throw std::runtime_error("unsupported D3D primitive topology");
    if(!count)return 0;
    const std::uint64_t n=count;
    switch(type){
    case 1:return n;case 2:return n*2;case 3:return n+1;
    case 4:return n*3;default:return n+2;
    }
}
inline std::uint32_t primitive_up_bytes(std::uint32_t type,std::uint32_t count,std::uint32_t stride){
    const auto vertices=primitive_up_vertices(type,count);
    if(!stride)throw std::runtime_error("zero D3D vertex stride");
    if(vertices>PrimitiveTraceCapacity/stride)throw std::runtime_error("primitive payload exceeds oracle recording capacity");
    return std::uint32_t(vertices*stride);
}
inline std::uint32_t primitive_up_words(std::uint32_t type,std::uint32_t count,std::uint32_t stride){
    const auto bytes=primitive_up_bytes(type,count,stride);
    if(bytes%4u)throw std::runtime_error("unaligned primitive payload needs a byte decoder");
    return bytes/4u;
}

struct IndexedUpLayout {std::uint32_t indices,vertices,offset,padded;};
inline IndexedUpLayout indexed_up_layout(std::uint32_t type,std::uint32_t minimum,std::uint32_t vertices,
    std::uint32_t count,std::uint32_t format,std::uint32_t stride){
    if(format!=0x65u&&format!=0x66u)throw std::runtime_error("unsupported indexed primitive format");
    if(!stride)throw std::runtime_error("zero indexed vertex stride");
    const auto ni=primitive_up_vertices(type,count);
    const std::uint64_t ib=ni*(format==0x65u?2u:4u);
    const std::uint64_t vb=count?std::uint64_t(vertices)*stride:0u;
    const std::uint64_t offset=count?std::uint64_t(minimum)*stride:0u;
    if(count&&!vertices)throw std::runtime_error("empty indexed vertex range");
    if(offset>0xffffffffu||ib>PrimitiveTraceCapacity||vb>PrimitiveTraceCapacity||ib+vb+11u>PrimitiveTraceCapacity+3u)
        throw std::runtime_error("indexed payload outside oracle recording bounds");
    const auto total=(ib+vb+11u)&~std::uint64_t(3u);
    if(total>PrimitiveTraceCapacity)throw std::runtime_error("indexed trace capacity");
    return {std::uint32_t(ib),std::uint32_t(vb),std::uint32_t(offset),std::uint32_t(total)};
}
}
