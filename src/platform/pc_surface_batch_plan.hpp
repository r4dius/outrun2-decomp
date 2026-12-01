#pragma once
#include "platform/pc_surface_batch.hpp"
#include "platform/pc_surface_index_proof.hpp"
#include "platform/pc_surface_strip_compact.hpp"
#include "platform/pc_vertex_constant_usage.hpp"
#include <array>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <new>
#include <vector>

namespace outrun::platform {
struct PcSurfaceWordView {const std::uint32_t* data{};std::size_t size{};};
// Borrow the authoritative mirror. Constants can be float or raw-word arrays;
// comparisons and record copies preserve their bits, including NaNs and -0.
struct PcSurfaceStateView {
    const std::array<std::uint32_t,256>* render{};
    const std::array<std::array<std::uint32_t,14>,16>* sampler{};
    const std::array<std::array<std::uint32_t,33>,8>* stage{};
    const std::array<std::uint32_t,16>* textures{};
    const void* pixel_constants{};    // eight four-word registers
    const void* vertex_constants{};   // 256 four-word registers
    bool valid()const{return render&&sampler&&stage&&textures&&pixel_constants&&vertex_constants;}
};
struct PcSurfaceDrawView {
    // A serial scope changes whenever unlisted context changes: targets,
    // viewport/scissor, query state, pass, resource generation or callbacks.
    std::uint64_t context{};
    PcSurfaceStateView state;
    PcSurfaceWordView vertex_tokens,pixel_tokens,declaration_words;
    std::array<std::uint32_t,4> vertex_buffers{},vertex_offsets{};
    std::array<std::uint32_t,6> viewport{};
    std::uint32_t vertex_bytes{},stride{36},index_buffer{};
    std::uint32_t vertex_shader{},pixel_shader{},declaration{},vertex_signature{},pixel_signature{};
    const std::uint8_t* original_indices{};std::size_t original_index_bytes{};
    const PcSurfaceCompactStrip* compact{};
    PcSurfaceRange range{};
    std::uint32_t frame0{},frame1{},topology{5},fvf{0x152},vertex_kind{2},vertex_frames{4};
    std::uint32_t pass{1},palette{1},morph{},entry_flags{};
    bool transport_supported{},query_active{},wireframe{};
};

// Correctness-first ordered planner. It copies one anchor per run and compares
// live state without per-draw snapshots. A future trusted-source fast path must
// prove the same compatibility relation; a token hash is never that proof.
class PcSurfaceBatchPlan {
    using Word=std::uint32_t;
    struct Anchor {
        PcSurfaceBatch packet{};
        std::uint64_t context{};
        std::array<Word,6> viewport{};
        std::array<Word,256> render{};
        std::array<std::array<Word,14>,16> sampler{};
        std::array<std::array<Word,33>,8> stage{};
        std::array<Word,16> textures{};
        std::array<std::array<Word,4>,8> pixel_constants{};
        std::array<std::array<Word,4>,256> vertex_constants{};
        std::vector<Word> vertex_tokens,pixel_tokens,declaration_words;
        std::vector<unsigned> shared_constants;
    };
    std::unique_ptr<Anchor> anchor_;
    std::vector<PcSurfaceRecord> records_;
    std::vector<PcSurfaceRange> ranges_;
    std::vector<Word> indices_;
    std::uint64_t original_indices_count_{};
    unsigned materials_{};
    static constexpr std::size_t MaxIndices=PcSurfaceBatch::MaxRecords*(PcSurfaceBatch::MaxVertices*4u+1u);
    template<class T> static void reserve_growing(std::vector<T>& values,std::size_t needed,std::size_t initial,std::size_t limit){
        if(needed>values.capacity())values.reserve(std::min(limit,std::max(needed,std::max(initial,values.capacity()*2u))));
    }
    static bool dynamic_constant(unsigned reg){return reg==7u||reg==37u||(reg>=64u&&reg<=67u);}
    static bool same_words(const std::vector<Word>& stored,PcSurfaceWordView live){
        return stored.size()==live.size&&(!live.size||(live.data&&!std::memcmp(stored.data(),live.data,live.size*sizeof(Word))));
    }
    bool geometry_valid(const PcSurfaceDrawView& draw)const{
        if(!draw.transport_supported||draw.query_active||draw.wireframe||!draw.state.valid()||draw.topology!=5u||
           draw.pass!=1u||draw.palette!=1u||draw.morph||draw.entry_flags||draw.fvf!=0x152u||draw.vertex_kind!=2u||draw.vertex_frames!=4u||
           draw.stride!=36u||!draw.vertex_bytes||draw.vertex_bytes%draw.stride||draw.vertex_bytes/draw.stride>PcSurfaceBatch::MaxVertices||
           draw.frame0>=4u||draw.frame1>=4u||!draw.index_buffer||!draw.vertex_shader||!draw.pixel_shader||!draw.declaration)return false;
        for(unsigned frame=0;frame<4;++frame)if(!draw.vertex_buffers[frame]||(draw.vertex_offsets[frame]&3u)||
            std::uint64_t(draw.vertex_offsets[frame])+draw.vertex_bytes>std::numeric_limits<Word>::max())return false;
        // Solid fill, Gouraud shading and no stencil: backend-specific support
        // and exact original program/input transport still require its guard.
        const auto& render=*draw.state.render;
        return render[8]==3u&&render[9]==2u&&!render[52]&&(*draw.state.textures)[0]!=0u;
    }
    bool program_valid(const PcSurfaceDrawView& draw,PcVertexConstantUsage& usage)const{
        for(const auto words:{draw.vertex_tokens,draw.pixel_tokens,draw.declaration_words})
            if(!words.data||!words.size||words.size>8192u)return false;
        if(draw.vertex_tokens.size<2||draw.vertex_tokens.data[draw.vertex_tokens.size-1]!=0xffffu||
           draw.pixel_tokens.size<2||draw.pixel_tokens.data[draw.pixel_tokens.size-1]!=0xffffu||
           (draw.pixel_tokens.data[0]!=0xffff0101u&&draw.pixel_tokens.data[0]!=0xffff0104u))return false;
        usage=pc_vertex_constant_usage(draw.vertex_tokens.data,draw.vertex_tokens.size);return usage.known;
    }
    bool same_identity(const PcSurfaceDrawView& draw)const{
        const auto& a=*anchor_;const auto& p=a.packet;
        return a.context==draw.context&&a.viewport==draw.viewport&&p.vertex_buffers==draw.vertex_buffers&&p.vertex_offsets==draw.vertex_offsets&&
            p.vertex_bytes==draw.vertex_bytes&&p.stride==draw.stride&&p.index_buffer==draw.index_buffer&&p.vertex_shader==draw.vertex_shader&&
            p.pixel_shader==draw.pixel_shader&&p.declaration==draw.declaration&&p.vertex_signature==draw.vertex_signature&&p.pixel_signature==draw.pixel_signature&&
            same_words(a.vertex_tokens,draw.vertex_tokens)&&same_words(a.pixel_tokens,draw.pixel_tokens)&&same_words(a.declaration_words,draw.declaration_words);
    }
    bool same_material_state(const PcSurfaceDrawView& draw)const{
        const auto& a=*anchor_;const auto& state=draw.state;
        if(a.render!=*state.render||a.stage!=*state.stage||std::memcmp(a.pixel_constants.data(),state.pixel_constants,sizeof a.pixel_constants))return false;
        for(unsigned stage=1;stage<16;++stage)if(a.sampler[stage]!=(*state.sampler)[stage]||a.textures[stage]!=(*state.textures)[stage])return false;
        return true;
    }
    bool same_shared_constants(const PcSurfaceDrawView& draw)const{
        const auto* live=static_cast<const std::uint8_t*>(draw.state.vertex_constants);
        for(auto reg:anchor_->shared_constants)if(std::memcmp(anchor_->vertex_constants[reg].data(),live+reg*16u,16u))return false;
        return true;
    }
    bool valid_indices(const PcSurfaceDrawView& draw)const{
        const auto& range=draw.range;const auto vertices=draw.vertex_bytes/draw.stride;
        const auto count=std::uint64_t(range.primitives)+2u;
        if(!draw.original_indices||!range.primitives||!range.vertices||range.base_vertex<0||
           std::uint64_t(range.base_vertex)>=vertices||range.vertices>vertices-Word(range.base_vertex)||
           (std::uint64_t(range.start)+count)*2u>draw.original_index_bytes)return false;
        if(count+original_indices_count_+(!records_.empty())>MaxIndices)return false;
        for(std::uint64_t i=0;i<count;++i){
            const auto source=surface_index_detail::read16(draw.original_indices+(std::uint64_t(range.start)+i)*2u);
            // 0xffff is not a vertex in the supported <=512-vertex source.
            // Retain the original draw if a different restart convention occurs.
            if(source>=range.vertices||std::uint64_t(range.base_vertex)+source>=vertices)return false;
        }
        return true;
    }
    bool proven_indices(const PcSurfaceDrawView& draw,const PcSurfaceIndexSource& source,const PcSurfaceIndexProof& proof)const{
        return source.indices==draw.original_indices&&source.bytes==draw.original_index_bytes&&source.index_buffer==draw.index_buffer&&
            source.vertices==draw.vertex_bytes/draw.stride&&proof.valid_for(source,draw.range)&&
            std::uint64_t(draw.range.primitives)+2u+original_indices_count_+(!records_.empty())<=MaxIndices;
    }
    static const PcSurfaceCompactStrip* compact_indices(const PcSurfaceDrawView& draw){
        return draw.compact&&draw.compact->matches(draw.original_indices,draw.original_index_bytes,draw.range,draw.vertex_bytes/draw.stride)?
            draw.compact:nullptr;
    }
    void encode_indices(const PcSurfaceDrawView& draw,Word number,const PcSurfaceCompactStrip* compact){
        const auto prefix=number<<PcSurfaceBatch::VertexBits,base=Word(draw.range.base_vertex);
        if(compact){
            for(std::size_t i=0;i<compact->size();++i){const auto index=compact->data()[i];
                indices_.push_back(index==PcSurfaceCompactStrip::RestartWord?PcSurfaceBatch::Restart:prefix|(base+index));}
        }else for(std::uint64_t i=0;i<std::uint64_t(draw.range.primitives)+2u;++i){
            const auto index=surface_index_detail::read16(draw.original_indices+(std::uint64_t(draw.range.start)+i)*2u);
            indices_.push_back(prefix|(base+index));
        }
    }
    void capture_anchor(const PcSurfaceDrawView& draw,const PcVertexConstantUsage& usage){
        if(!anchor_)anchor_=std::make_unique<Anchor>();auto& a=*anchor_;
        a.context=draw.context;a.viewport=draw.viewport;a.render=*draw.state.render;a.sampler=*draw.state.sampler;a.stage=*draw.state.stage;a.textures=*draw.state.textures;
        std::memcpy(a.pixel_constants.data(),draw.state.pixel_constants,sizeof a.pixel_constants);
        a.vertex_tokens.assign(draw.vertex_tokens.data,draw.vertex_tokens.data+draw.vertex_tokens.size);
        a.pixel_tokens.assign(draw.pixel_tokens.data,draw.pixel_tokens.data+draw.pixel_tokens.size);
        a.declaration_words.assign(draw.declaration_words.data,draw.declaration_words.data+draw.declaration_words.size);
        // The port appends arcade vertex fog to VS26. Its C12 input is not in
        // retail bytecode and remains shared even when unused by this PS.
        a.shared_constants.clear();for(unsigned reg=0;reg<256;++reg)if((usage.uses(reg)||reg==12u)&&!dynamic_constant(reg))a.shared_constants.push_back(reg);
        const auto* constants=static_cast<const std::uint8_t*>(draw.state.vertex_constants);
        for(auto reg:a.shared_constants)std::memcpy(a.vertex_constants[reg].data(),constants+reg*16u,16u);
        a.packet={};a.packet.vertex_buffers=draw.vertex_buffers;a.packet.vertex_offsets=draw.vertex_offsets;a.packet.vertex_bytes=draw.vertex_bytes;
        a.packet.stride=draw.stride;a.packet.index_buffer=draw.index_buffer;a.packet.vertex_shader=draw.vertex_shader;a.packet.pixel_shader=draw.pixel_shader;
        a.packet.declaration=draw.declaration;a.packet.vertex_signature=draw.vertex_signature;a.packet.pixel_signature=draw.pixel_signature;
    }
public:
    enum class Rejection {None,Geometry,Program,ContextOrProgram,SharedState,SharedConstants,MaterialLimit,Indices,RecordLimit,Allocation};
    Rejection last_rejection{Rejection::None};
    void clear(){records_.clear();ranges_.clear();indices_.clear();original_indices_count_=0;materials_=0;last_rejection=Rejection::None;}
    std::size_t size()const{return records_.size();}
    std::size_t encoded_words_saved()const{return std::size_t(original_indices_count_-indices_.size());}
    bool ready()const{return size()>=2;}
    unsigned material_count()const{return materials_;}
    bool prepare_capacity(std::size_t records,std::size_t indices){
        if(!records_.empty()||records>PcSurfaceBatch::MaxRecords||indices>MaxIndices)return false;
        try{
            if(!anchor_)anchor_=std::make_unique<Anchor>();
            reserve_growing(records_,records,64,PcSurfaceBatch::MaxRecords);
            reserve_growing(ranges_,records,64,PcSurfaceBatch::MaxRecords);
            reserve_growing(indices_,indices,4096,MaxIndices);
            anchor_->vertex_tokens.reserve(8192);anchor_->pixel_tokens.reserve(8192);anchor_->declaration_words.reserve(130);
            anchor_->shared_constants.reserve(256);
        }catch(const std::bad_alloc&){last_rejection=Rejection::Allocation;return false;}
        return true;
    }
    // A serial source guard may prove shared program/material compatibility
    // once for a complete run. It still supplies every original range/index;
    // this API never authorizes a program, source mutation or state transition.
    bool define_material(unsigned slot,std::uint32_t texture,const std::array<Word,14>& sampler){
        if(records_.empty()||slot>materials_||slot>=2u||!texture)return false;
        anchor_->packet.textures[slot]=texture;anchor_->packet.samplers[slot]=sampler;
        if(slot==materials_)++materials_;return true;
    }
private:
    bool append_proven_impl(const PcSurfaceRange& range,const std::uint8_t* source,std::size_t bytes,const PcSurfaceRecord& record,
                            const PcSurfaceIndexSource* proof_source,const PcSurfaceIndexProof* proof,const PcSurfaceCompactStrip* prepared){
        auto reject=[&](Rejection reason){last_rejection=reason;return false;};
        if(records_.empty()||record.material>=materials_||record.frame0>=4u||record.frame1>=4u||record.reserved)
            return reject(Rejection::Geometry);
        if(records_.size()==PcSurfaceBatch::MaxRecords)return reject(Rejection::RecordLimit);
        PcSurfaceDrawView geometry;geometry.vertex_bytes=anchor_->packet.vertex_bytes;geometry.stride=anchor_->packet.stride;
        geometry.range=range;geometry.original_indices=source;geometry.original_index_bytes=bytes;geometry.index_buffer=anchor_->packet.index_buffer;geometry.compact=prepared;
        if(proof?!proven_indices(geometry,*proof_source,*proof):!valid_indices(geometry))return reject(Rejection::Indices);
        const auto* compact=compact_indices(geometry);
        const auto words=compact?compact->size():std::size_t(range.primitives)+2u;
        try{
            reserve_growing(records_,records_.size()+1,64,PcSurfaceBatch::MaxRecords);
            reserve_growing(ranges_,ranges_.size()+1,64,PcSurfaceBatch::MaxRecords);
            reserve_growing(indices_,indices_.size()+words+1u,4096,MaxIndices);
        }catch(const std::bad_alloc&){return reject(Rejection::Allocation);}
        const auto number=Word(records_.size());auto output=record;if(compact)output.reserved=PcSurfaceRecord::CompactStrip;
        records_.push_back(output);ranges_.push_back(range);indices_.push_back(PcSurfaceBatch::Restart);encode_indices(geometry,number,compact);
        original_indices_count_+=std::uint64_t(range.primitives)+3u;
        last_rejection=Rejection::None;return true;
    }
    bool append_impl(const PcSurfaceDrawView& draw,const PcSurfaceIndexSource* proof_source,const PcSurfaceIndexProof* proof){
        auto reject=[&](Rejection reason){last_rejection=reason;return false;};
        if(!geometry_valid(draw))return reject(Rejection::Geometry);
        if(records_.size()==PcSurfaceBatch::MaxRecords)return reject(Rejection::RecordLimit);
        const bool first=records_.empty();
        PcVertexConstantUsage usage;
        if(first){if(!program_valid(draw,usage))return reject(Rejection::Program);}
        else{
            if(!same_identity(draw))return reject(Rejection::ContextOrProgram);
            if(!same_material_state(draw))return reject(Rejection::SharedState);
            if(!same_shared_constants(draw))return reject(Rejection::SharedConstants);
        }
        if(proof?!proven_indices(draw,*proof_source,*proof):!valid_indices(draw))return reject(Rejection::Indices);
        const auto* compact=compact_indices(draw);
        const auto words=compact?compact->size():std::size_t(draw.range.primitives)+2u;
        unsigned material=0;
        if(!first){
            for(;material<materials_;++material)if(anchor_->packet.textures[material]==(*draw.state.textures)[0]&&
                anchor_->packet.samplers[material]==(*draw.state.sampler)[0])break;
            if(material==2u)return reject(Rejection::MaterialLimit);
        }
        try{
            reserve_growing(records_,records_.size()+1,64,PcSurfaceBatch::MaxRecords);
            reserve_growing(ranges_,ranges_.size()+1,64,PcSurfaceBatch::MaxRecords);
            reserve_growing(indices_,indices_.size()+words+(!first),4096,MaxIndices);
            if(first)capture_anchor(draw,usage);
        }catch(const std::bad_alloc&){if(first)clear();return reject(Rejection::Allocation);}
        if(material==materials_){
            anchor_->packet.textures[material]=(*draw.state.textures)[0];anchor_->packet.samplers[material]=(*draw.state.sampler)[0];++materials_;
        }
        PcSurfaceRecord record{};const auto* constants=static_cast<const std::uint8_t*>(draw.state.vertex_constants);
        std::memcpy(record.wvp.data(),constants+64u*16u,64);std::memcpy(record.blend.data(),constants+7u*16u,16);
        std::memcpy(record.light_direction.data(),constants+37u*16u,16);record.frame0=draw.frame0;record.frame1=draw.frame1;record.material=material;
        if(compact)record.reserved=PcSurfaceRecord::CompactStrip;
        const auto number=Word(records_.size());records_.push_back(record);ranges_.push_back(draw.range);
        if(!first)indices_.push_back(PcSurfaceBatch::Restart);
        encode_indices(draw,number,compact);
        original_indices_count_+=std::uint64_t(draw.range.primitives)+2u+(!first);
        last_rejection=Rejection::None;return true;
    }
public:
    // The ordinary APIs always validate every source index. The overloads
    // accept only an opaque proof from the same live immutable serial scope;
    // they still check complete state compatibility and aggregate bounds.
    bool append(const PcSurfaceDrawView& draw){return append_impl(draw,nullptr,nullptr);}
    bool append(const PcSurfaceDrawView& draw,const PcSurfaceIndexSource& source,const PcSurfaceIndexProof& proof){
        return append_impl(draw,&source,&proof);
    }
    bool append_proven(const PcSurfaceRange& range,const std::uint8_t* source,std::size_t bytes,const PcSurfaceRecord& record,const PcSurfaceCompactStrip* compact=nullptr){
        return append_proven_impl(range,source,bytes,record,nullptr,nullptr,compact);
    }
    bool append_proven(const PcSurfaceRange& range,const PcSurfaceIndexSource& source,const PcSurfaceIndexProof& proof,const PcSurfaceRecord& record,const PcSurfaceCompactStrip* compact=nullptr){
        return append_proven_impl(range,source.indices,source.bytes,record,&source,&proof,compact);
    }
    // Borrowed until the next append/clear, including a rejected attempt. The
    // caller keeps the logical mirror at
    // the last original draw (streams, dynamic constants, tex0/full sampler0).
    PcSurfaceBatch packet()const{
        if(records_.empty())return {};
        auto result=anchor_->packet;
        if(materials_==1){result.textures[1]=result.textures[0];result.samplers[1]=result.samplers[0];}
        result.records=records_.data();result.ranges=ranges_.data();result.record_count=Word(records_.size());
        result.encoded_indices=indices_.data();result.index_count=Word(indices_.size());return result;
    }
};
}
