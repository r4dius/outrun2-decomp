#pragma once
#include "platform/pc_surface_batch_reference.hpp"
#include <array>
#include <cstdint>
#include <cstring>

namespace outrun::platform {
namespace surface_triangle_validation {
// Independent of the compactor's DP/bridge algorithm: assemble the actual
// source and actual submitted primitive streams, rather than re-encoding.
struct Original {
    const std::uint8_t* bytes{};PcSurfaceRange range{};std::uint32_t vertices{},at{};
    std::array<std::uint32_t,2> tail{};bool valid{true};
    bool next(std::array<std::uint32_t,3>& triangle){
        const auto count=std::uint64_t(range.primitives)+2u;
        while(at<count){
            std::uint16_t raw;std::memcpy(&raw,bytes+(std::uint64_t(range.start)+at)*2u,2u);
            const auto absolute=std::int64_t(range.base_vertex)+raw;
            if(raw>=range.vertices||absolute<0||std::uint64_t(absolute)>=vertices){valid=false;return false;}
            const auto vertex=std::uint32_t(absolute);const auto ordinal=at++;
            if(ordinal>=2u)triangle=((ordinal-2u)&1u)?std::array<std::uint32_t,3>{tail[1],tail[0],vertex}:
                std::array<std::uint32_t,3>{tail[0],tail[1],vertex};
            tail={tail[1],vertex};
            if(ordinal>=2u&&triangle[0]!=triangle[1]&&triangle[0]!=triangle[2]&&triangle[1]!=triangle[2])return true;
        }
        return false;
    }
};
struct Encoded {
    surface_transport_detail::EncodedSpan span{};std::uint32_t at{},ordinal{};
    std::array<std::uint32_t,2> tail{};
    bool next(std::array<std::uint32_t,3>& triangle){
        while(at<span.count){
            const auto word=span.data[at++];
            if(word==PcSurfaceBatch::Restart){ordinal=0;continue;}
            const auto vertex=word&(PcSurfaceBatch::MaxVertices-1u);const auto number=ordinal++;
            if(number>=2u)triangle=((number-2u)&1u)?std::array<std::uint32_t,3>{tail[1],tail[0],vertex}:
                std::array<std::uint32_t,3>{tail[0],tail[1],vertex};
            tail={tail[1],vertex};
            if(number>=2u&&triangle[0]!=triangle[1]&&triangle[0]!=triangle[2]&&triangle[1]!=triangle[2])return true;
        }
        return false;
    }
};
}
inline bool pc_surface_batch_indices_match(const PcSurfaceBatch& batch,
                                         const std::uint8_t* original,std::uint32_t original_bytes){
    using Batch=PcSurfaceBatch;
    if(!original||batch.record_count<2u||!pc_surface_batch_metadata_valid(batch))return false;
    const auto vertices=batch.vertex_bytes/batch.stride;std::size_t out=0;
    for(std::uint32_t record=0;record<batch.record_count;++record){
        const auto& range=batch.ranges[record];
        const auto count=std::uint64_t(range.primitives)+2u;
        if((std::uint64_t(range.start)+count)*2u>original_bytes)return false;
        if(!(batch.records[record].reserved&PcSurfaceRecord::CompactStrip)){
            // Keep the original inexpensive one-to-one proof on the default path.
            if(record&&(out>=batch.index_count||batch.encoded_indices[out++]!=Batch::Restart))return false;
            if(count>batch.index_count-out)return false;
            for(std::uint64_t index=0;index<count;++index){
                std::uint16_t source;std::memcpy(&source,original+(std::uint64_t(range.start)+index)*2u,2u);
                const std::int64_t absolute=std::int64_t(range.base_vertex)+source;
                if(source>=range.vertices||absolute<0||std::uint64_t(absolute)>=vertices)return false;
                if(batch.encoded_indices[out++]!=((record<<Batch::VertexBits)|std::uint32_t(absolute)))return false;
            }
        }else{
            surface_transport_detail::EncodedSpan span;
            if(!surface_transport_detail::take_record(batch,record,out,span))return false;
            surface_triangle_validation::Original source{original,range,vertices};
            surface_triangle_validation::Encoded encoded{span};
            std::array<std::uint32_t,3> a{},b{};bool emitted=false;
            for(;;){
                const bool have_source=source.next(a),have_encoded=encoded.next(b);
                if(!source.valid||have_source!=have_encoded)return false;
                if(!have_source)break;
                if(a!=b)return false;emitted=true;
            }
            if(!emitted)return false;
        }
    }
    return out==batch.index_count;
}
}
