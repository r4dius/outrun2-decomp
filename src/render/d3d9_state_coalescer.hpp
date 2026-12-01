#pragma once
#include "render/d3d9_compact_packets.hpp"
#include "render/d3d9_command_batch.hpp"
#include <array>
#include <cstdint>
#include <cstring>
namespace outrun::render {
inline bool g_relay_coalesce_states=false;
// Only compact plain states, before the next draw/resource/query/callback
// boundary. Retain the last assignment to an independent state. Draw records
// and their contexts are never reordered or removed.
class D3D9StateCoalescer {
    struct Entry {std::uint32_t op{},key0{},key1{},generation{};std::size_t offset{},bytes{};};
    std::array<Entry,64> entries_{};
    std::array<Entry,2> constants_{};
    std::uint32_t generation_{1};
    std::size_t pending_{},pending_bytes_{};
public:
    std::uint64_t omitted{},saved_bytes{};
    void reset(){pending_bytes_=0;if(!++generation_){entries_={};constants_={};generation_=1;}}
    template<class Op> void remember(Op op,std::size_t offset,std::size_t bytes){
        if(d3d9_plain_state(op)){pending_=offset;pending_bytes_=bytes;}
    }
    template<class Op> std::size_t finish(D3D9CommandBatch& batch){
        if(!pending_bytes_)return 0;
        const auto offset=pending_,bytes=pending_bytes_;pending_bytes_=0;
        auto* record=batch.data()+offset;std::uint32_t code;std::memcpy(&code,record,4);
        const auto op=Op(code&255u);auto* payload=record+4;
        std::uint32_t key0=0,key1=0;bool constant=false;
        switch(op){
        case Op::OpDeclaration:case Op::OpVertexShader:case Op::OpPixelShader:case Op::OpFvf:case Op::OpIndices:case Op::OpMaterial:break;
        case Op::OpRenderState:case Op::OpTexture:case Op::OpStream:case Op::OpTransform:case Op::OpLight:case Op::OpLightEnable:std::memcpy(&key0,payload,4);break;
        case Op::OpVsConst:case Op::OpPsConst:constant=true;[[fallthrough]];
        case Op::OpStageState:case Op::OpSamplerState:std::memcpy(&key0,payload,4);std::memcpy(&key1,payload+4,4);break;
        default:return 0;
        }
        // For constants, retain only the most recent range for that stage.
        // Any intervening range replaces it, so partial overlaps cannot move
        // a later write before an overlapping assignment.
        auto& entry=constant?constants_[op==Op::OpPsConst]:entries_[(unsigned(op)*17u+key0*7u+key1*3u)&63u];
        if(entry.generation==generation_&&entry.op==unsigned(op)&&entry.key0==key0&&entry.key1==key1&&entry.bytes==bytes){
            std::memcpy(batch.data()+entry.offset+4,payload,bytes-4);
            batch.truncate(offset);++omitted;saved_bytes+=bytes;return bytes;
        }
        entry={unsigned(op),key0,key1,generation_,offset,bytes};return 0;
    }
};
}
