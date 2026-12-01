#pragma once
// Ordered reference replay and pointer-free inline transport for surface runs.
// The caller's shared state and logical mirror already describe the LAST draw.
#include "platform/pc_scene_services.hpp"
#include "platform/structural_cpu_trials.hpp"
#include <cstddef>
#include <cstring>
#include <limits>

namespace outrun::platform {
inline constexpr std::size_t PcSurfaceMaxEncodedIndices=PcSurfaceBatch::MaxRecords*(PcSurfaceBatch::MaxVertices*4u+1u);
// Scalar/metadata checks only: callers with an exact geometry proof cache must
// still validate live resources, flags and record fields on every cache hit.
// This function never reads a single encoded-index word.
inline bool pc_surface_batch_metadata_valid(const PcSurfaceBatch& b){
    // These are already-resolved mirror IDs. A second redirect could turn
    // A->B into B->C during replay; such runs retain their original path.
    if(texture_redirect_detail::any.load(std::memory_order_acquire))return false;
    if(!b.records||!b.ranges||!b.encoded_indices||!b.record_count||b.record_count>PcSurfaceBatch::MaxRecords||
       !b.index_count||b.index_count>PcSurfaceMaxEncodedIndices||b.stride!=36u||!b.vertex_bytes||b.vertex_bytes%b.stride||
       b.vertex_bytes/b.stride>PcSurfaceBatch::MaxVertices||!b.index_buffer||!b.vertex_shader||!b.pixel_shader||!b.declaration)return false;
    for(unsigned frame=0;frame<4;++frame)if(!b.vertex_buffers[frame]||(b.vertex_offsets[frame]&3u)||
        std::uint64_t(b.vertex_offsets[frame])+b.vertex_bytes>std::numeric_limits<std::uint32_t>::max())return false;
    const auto vertices=b.vertex_bytes/b.stride;std::uint64_t count=b.record_count-1u,minimum=count;
    bool compact=false;
    for(unsigned draw=0;draw<b.record_count;++draw){
        const auto& record=b.records[draw];const auto& range=b.ranges[draw];
        if(record.frame0>=4u||record.frame1>=4u||record.material>=2u||(record.reserved&~PcSurfaceRecord::CompactStrip)||!b.textures[record.material]||
           range.base_vertex<0||!range.vertices||std::uint64_t(range.base_vertex)+range.vertices>vertices||!range.primitives||
           (std::uint64_t(range.start)+range.primitives+2u)*2u>std::numeric_limits<std::uint32_t>::max())return false;
        const bool shortened=(record.reserved&PcSurfaceRecord::CompactStrip)!=0;
        compact|=shortened;count+=std::uint64_t(range.primitives)+2u;
        minimum+=shortened?3u:std::uint64_t(range.primitives)+2u;
        if(count>PcSurfaceMaxEncodedIndices||minimum>b.index_count)return false;
    }
    return compact?b.index_count<=count:count==b.index_count;
}
namespace surface_transport_detail {
struct EncodedSpan {const std::uint32_t* data{};std::uint32_t count{};};
// Record tags disambiguate internal restarts from the one boundary restart.
// No leading/trailing/empty strip segment is accepted. This is transport
// validation only; native code separately proves the original triangle stream.
inline bool take_record(const PcSurfaceBatch& b,unsigned draw,std::size_t& at,EncodedSpan& span){
    if(draw){if(at>=b.index_count||b.encoded_indices[at++]!=PcSurfaceBatch::Restart)return false;}
    const auto begin=at;const auto& range=b.ranges[draw];const auto original=std::uint64_t(range.primitives)+2u;
    const auto base=std::uint32_t(range.base_vertex),last=base+range.vertices;
    const bool compact=(b.records[draw].reserved&PcSurfaceRecord::CompactStrip)!=0;
    unsigned segment=0;
    while(at<b.index_count){
        const auto word=b.encoded_indices[at];
        if(word==PcSurfaceBatch::Restart){
            if(segment<3u||at+1u>=b.index_count)return false;
            const auto next=b.encoded_indices[at+1u];
            if(next==PcSurfaceBatch::Restart)return false;
            const auto owner=next>>PcSurfaceBatch::VertexBits;
            if(owner==draw+1u)break;
            if(!compact||owner!=draw)return false;
            if(at-begin>=original)return false;
            segment=0;++at;continue;
        }
        if(word>>PcSurfaceBatch::VertexBits!=draw||at-begin>=original)return false;
        const auto vertex=word&(PcSurfaceBatch::MaxVertices-1u);
        if(vertex<base||vertex>=last)return false;
        ++segment;++at;
    }
    const auto words=at-begin;
    if(segment<3u||words>original||(!compact&&words!=original))return false;
    span={b.encoded_indices+begin,std::uint32_t(words)};return true;
}
}
inline bool pc_surface_batch_valid(const PcSurfaceBatch& b){
    if(!pc_surface_batch_metadata_valid(b))return false;
    std::size_t at=0;surface_transport_detail::EncodedSpan span;
    for(unsigned draw=0;draw<b.record_count;++draw)if(!surface_transport_detail::take_record(b,draw,at,span))return false;
    return at==b.index_count;
}
inline void pc_surface_batch_apply_record(PcSceneServices& device,const PcSurfaceBatch& b,unsigned index){
    const auto& record=b.records[index];
    device.set_vertex_shader_constant_f(7,record.blend.data(),1);
    device.set_vertex_shader_constant_f(37,record.light_direction.data(),1);
    device.set_vertex_shader_constant_f(64,record.wvp.data(),4);
    device.set_stream_source(0,b.vertex_buffers[record.frame0],b.vertex_offsets[record.frame0],b.stride);
    device.set_stream_source(1,b.vertex_buffers[record.frame1],b.vertex_offsets[record.frame1],b.stride);
    device.set_texture(0,b.textures[record.material]);
    for(unsigned sampler=0;sampler<14;++sampler)device.set_sampler_state(0,sampler,b.samplers[record.material][sampler]);
}
inline bool pc_draw_surface_batch_reference(PcSceneServices& device,const PcSurfaceBatch& b){
    if(!pc_surface_batch_valid(b))return false;
    g_surface_batches_reference_runs.fetch_add(1,std::memory_order_relaxed);
    try{
        device.set_indices(b.index_buffer); // Original 16-bit buffer; encoded indices are never its replacement here.
        for(unsigned draw=0;draw<b.record_count;++draw){
            pc_surface_batch_apply_record(device,b,draw);const auto& range=b.ranges[draw];
            device.draw_indexed_primitive(5,range.base_vertex,0,range.vertices,range.start,range.primitives);
        }
    }catch(...){
        // The accepted packet enters with LAST state. Retain that contract
        // when a backend throws after an earlier reference draw completed.
        try{pc_surface_batch_apply_record(device,b,b.record_count-1u);}catch(...){}
        throw;
    }
    return true;
}

// Forty-eight words, no process pointers or owners. All following spans start
// at 16-byte boundaries; the final encoded-index span is zero-padded to 16.
struct PcSurfaceBatchInlineHeader {
    std::array<std::uint32_t,4> vertex_buffers{},vertex_offsets{};
    std::uint32_t vertex_bytes{},stride{},index_buffer{};
    std::array<std::uint32_t,2> textures{};
    std::array<std::array<std::uint32_t,14>,2> samplers{};
    std::uint32_t vertex_shader{},pixel_shader{},declaration{},vertex_signature{},pixel_signature{},record_count{},index_count{};
};
static_assert(std::is_trivially_copyable_v<PcSurfaceBatchInlineHeader> && sizeof(PcSurfaceBatchInlineHeader)==192);
inline std::size_t pc_surface_batch_inline_size(std::uint32_t records,std::uint32_t indices){
    if(!records||records>PcSurfaceBatch::MaxRecords||!indices||indices>PcSurfaceMaxEncodedIndices)return 0;
    const auto raw=std::uint64_t(sizeof(PcSurfaceBatchInlineHeader))+std::uint64_t(records)*(sizeof(PcSurfaceRecord)+sizeof(PcSurfaceRange))+std::uint64_t(indices)*4u;
    if(raw>std::numeric_limits<std::size_t>::max()-15u)return 0;
    return (std::size_t(raw)+15u)&~std::size_t(15);
}
namespace pc_surface_batch_detail {
// Caller already validated source spans and destination size. Keeping this
// copy separate avoids a second index scan after the relay reserved its slot.
inline void write_validated(void* destination,std::size_t bytes,const PcSurfaceBatch& b){
    PcSurfaceBatchInlineHeader h{};h.vertex_buffers=b.vertex_buffers;h.vertex_offsets=b.vertex_offsets;
    h.vertex_bytes=b.vertex_bytes;h.stride=b.stride;h.index_buffer=b.index_buffer;h.textures=b.textures;h.samplers=b.samplers;
    h.vertex_shader=b.vertex_shader;h.pixel_shader=b.pixel_shader;h.declaration=b.declaration;
    h.vertex_signature=b.vertex_signature;h.pixel_signature=b.pixel_signature;h.record_count=b.record_count;h.index_count=b.index_count;
    auto* p=static_cast<std::uint8_t*>(destination);std::memcpy(p,&h,sizeof h);p+=sizeof h;
    const auto record_bytes=std::size_t(b.record_count)*sizeof(PcSurfaceRecord),range_bytes=std::size_t(b.record_count)*sizeof(PcSurfaceRange),index_bytes=std::size_t(b.index_count)*4u;
    std::memcpy(p,b.records,record_bytes);p+=record_bytes;std::memcpy(p,b.ranges,range_bytes);p+=range_bytes;
    std::memcpy(p,b.encoded_indices,index_bytes);p+=index_bytes;
    std::memset(p,0,bytes-std::size_t(p-static_cast<std::uint8_t*>(destination)));
}
}
inline bool pc_surface_batch_write_inline(void* destination,std::size_t bytes,const PcSurfaceBatch& b){
    const auto needed=pc_surface_batch_inline_size(b.record_count,b.index_count);
    if(!destination||!needed||bytes!=needed||!pc_surface_batch_valid(b))return false;
    pc_surface_batch_detail::write_validated(destination,bytes,b);return true;
}
namespace pc_surface_batch_detail {
inline bool read_inline_bounded(const void* source,std::size_t bytes,PcSurfaceBatch& out){
    if(!source||bytes<sizeof(PcSurfaceBatchInlineHeader)||reinterpret_cast<std::uintptr_t>(source)%alignof(PcSurfaceRecord))return false;
    PcSurfaceBatchInlineHeader h;std::memcpy(&h,source,sizeof h);
    const auto needed=pc_surface_batch_inline_size(h.record_count,h.index_count);if(!needed||bytes!=needed)return false;
    PcSurfaceBatch b{};b.vertex_buffers=h.vertex_buffers;b.vertex_offsets=h.vertex_offsets;
    b.vertex_bytes=h.vertex_bytes;b.stride=h.stride;b.index_buffer=h.index_buffer;b.textures=h.textures;b.samplers=h.samplers;
    b.vertex_shader=h.vertex_shader;b.pixel_shader=h.pixel_shader;b.declaration=h.declaration;
    b.vertex_signature=h.vertex_signature;b.pixel_signature=h.pixel_signature;b.record_count=h.record_count;b.index_count=h.index_count;
    const auto* p=static_cast<const std::uint8_t*>(source)+sizeof h;b.records=reinterpret_cast<const PcSurfaceRecord*>(p);
    p+=std::size_t(h.record_count)*sizeof(PcSurfaceRecord);b.ranges=reinterpret_cast<const PcSurfaceRange*>(p);
    p+=std::size_t(h.record_count)*sizeof(PcSurfaceRange);b.encoded_indices=reinterpret_cast<const std::uint32_t*>(p);
    out=b;return true;
}
// Internal relay boundary only: the producer fully validated all index words,
// copied them into its owned ring, and published that immutable span. The ring
// cannot be reused until this consumer completes. Recheck header bounds and
// every live scalar/record field without rescanning those same index words.
// Native submission still independently proves the actual original IB (or
// compares its exact cached proof); declined packets use the fully validating
// complete reference replay. This is not a reader for arbitrary public input.
inline bool read_inline_validated_transport(const void* source,std::size_t bytes,PcSurfaceBatch& out){
    PcSurfaceBatch b;if(!read_inline_bounded(source,bytes,b)||!pc_surface_batch_metadata_valid(b))return false;
    out=b;return true;
}
}
inline bool pc_surface_batch_read_inline(const void* source,std::size_t bytes,PcSurfaceBatch& out){
    PcSurfaceBatch b;
    if(!pc_surface_batch_detail::read_inline_bounded(source,bytes,b)||!pc_surface_batch_valid(b))return false;
    out=b;return true;
}
}
