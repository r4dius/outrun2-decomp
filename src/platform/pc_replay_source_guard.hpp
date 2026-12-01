#pragma once
#include "platform/pc_pmt_loader.hpp"
#include <array>
#include <cstring>
#include <limits>
namespace outrun::platform::ordinary_replay {
using U=std::uint32_t;
// This is a producer dependency matcher, not a strong CPU-bank owner.
// Capture may allocate and fail before any anchor. Matching allocates nothing
// and never dereferences a retained bank; lookup returns the current owner.
class SourceBankRefs {
    struct Span {std::uint32_t at{};std::vector<std::uint8_t> bytes;};
    std::uint32_t resource_{};
    const PcPmtResources* identity_{};
    const std::uint8_t *system_{},*source_{},*video_{};
    std::size_t system_bytes_{},source_bytes_{},video_bytes_{};
    std::array<std::uint32_t,4> fields_{};
    std::vector<Span> spans_;
    bool valid_{};
public:
    void begin(std::uint32_t resource,const PcPmtResources& b){
        resource_=resource;identity_=&b;system_=b.system.data();system_bytes_=b.system.size();
        source_=b.source;source_bytes_=b.source_bytes;video_=b.video;video_bytes_=b.video_size;
        fields_={b.object_count_0c,b.object_table_20,b.texture_table_24,b.texture_records_04};spans_.clear();valid_=true;
    }
    bool retain(const PcPmtResources& b,std::uint32_t at,std::size_t bytes){
        if(&b!=identity_||bytes>b.system.size()||at>b.system.size()-bytes){valid_=false;return false;}
        for(const auto& s:spans_)if(s.at==at&&s.bytes.size()==bytes)return true;
        if(!valid_)return false;
        valid_=false; // A throwing optional capture cannot publish a partial proof.
        spans_.push_back({at,{b.system.begin()+at,b.system.begin()+at+bytes}});valid_=true;return true;
    }
    bool retain_texture_slot(const PcPmtResources& b,std::uint32_t index){
        const auto header=b.texture_table_24;
        if(!retain(b,header,4))return false;
        std::uint32_t table;std::memcpy(&table,b.system.data()+header,4);
        const std::uint64_t slot=std::uint64_t(table)+std::uint64_t(index)*4u;
        if(slot>std::numeric_limits<std::uint32_t>::max()){valid_=false;return false;}
        return retain(b,std::uint32_t(slot),4);
    }
    template<class Lookup> const PcPmtResources* reacquire_and_match(Lookup&& lookup)const noexcept {
        try{
            if(!valid_||spans_.empty())return nullptr;
            const PcPmtResources* b=lookup(resource_);
            if(!b||b!=identity_||b->system.data()!=system_||b->system.size()!=system_bytes_||
               b->source!=source_||b->source_bytes!=source_bytes_||b->video!=video_||b->video_size!=video_bytes_||
               fields_!=std::array<std::uint32_t,4>{b->object_count_0c,b->object_table_20,b->texture_table_24,b->texture_records_04})return nullptr;
            for(const auto& s:spans_)if(s.bytes.size()>b->system.size()||s.at>b->system.size()-s.bytes.size()||
                (!s.bytes.empty()&&std::memcmp(b->system.data()+s.at,s.bytes.data(),s.bytes.size())))return nullptr;
            return b;
        }catch(...){return nullptr;}
    }
    std::size_t bytes()const noexcept {std::size_t total=0;for(const auto& s:spans_)total+=s.bytes.size();return total;}
};
template<class T> bool read_record(const PcPmtResources& b,std::uint64_t at,T& out)noexcept {
    if(at>b.system.size()||sizeof(T)>b.system.size()-std::size_t(at))return false;
    std::memcpy(&out,b.system.data()+std::size_t(at),sizeof(T));return true;
}
// Bounded exact static read-set of the existing four-frame ordinary coastal
// recipe. No VB/IB value copies: ordinary replay consumes the original buffers.
// Live queue matrices, animation samples, frame controls and shader/pixel warm
// prediction are separate per-Flush preflight inputs, not certified here.
inline bool capture_coastal_dependencies(SourceBankRefs& out,U resource,const PcPmtResources& b,U object_at){
    using namespace pmt_records;
    SourceBankRefs candidate;candidate.begin(resource,b);
    auto keep=[&](std::uint64_t at,std::size_t bytes){return at<=std::numeric_limits<U>::max()&&candidate.retain(b,U(at),bytes);};
    PmtObject o{};if(!read_record(b,object_at,o)||!keep(object_at,sizeof o)||!o.info||!keep(o.info,0x34))return false;
    U materials{},colours{};
    if(!read_record(b,std::uint64_t(o.info)+0x2c,materials)||!read_record(b,std::uint64_t(o.info)+0x30,colours)||
       !materials||materials>16||!colours||colours>64)return false;
    U first{},matrix{},mesh{};
    if(!read_record(b,o.info,first)||!read_record(b,std::uint64_t(o.info)+4,matrix)||
       !read_record(b,std::uint64_t(o.info)+8,mesh))return false;
    const bool absolute=first==o.nodes&&mesh==o.meshes;
    const bool relative=std::uint64_t(o.info)+first==o.nodes&&std::uint64_t(o.info)+mesh==o.meshes;
    if((!absolute&&!relative)||(absolute?std::uint64_t(matrix):std::uint64_t(o.info)+matrix)>b.system.size())return false;
    // Loaded banks can relocate matrices after meshes. Use the same bounded
    // node extent as queue construction instead of guessing their ordering.
    const auto count=pmt_node_count(b.system.data(),b.system.size(),o);
    const auto bytes=std::uint64_t(count)*sizeof(PmtNode);
    if(!count||count>512||std::uint64_t(o.nodes)+bytes>o.meshes||!keep(o.nodes,std::size_t(bytes)))return false;
    unsigned selected=0,total_draws=0;
    for(U n=0;n<count;++n){PmtNode node{};
        if(!read_record(b,std::uint64_t(o.nodes)+n*sizeof node,node))return false;
        if(node.flags!=0x2au||node.mesh[0]<0||node.matrix<0)continue;
        if(node.animation!=16&&node.animation!=18&&node.animation!=20&&node.animation!=22)return false;
        ++selected;if(!keep(std::uint64_t(o.matrices)+U(node.matrix)*64ull,64))return false;
        PmtMesh m{};const auto mesh_at=std::uint64_t(o.meshes)+U(node.mesh[0])*sizeof m;
        if(!read_record(b,mesh_at,m)||m.primitives<=0||m.primitives>16||!keep(mesh_at,sizeof m))return false;
        unsigned node_draws=0;
        for(U p=0;p<U(m.primitives);++p){PmtPrimitive primitive{};
            const auto at=std::uint64_t(o.primitives)+(std::uint64_t(m.first_primitive)+p)*sizeof primitive;
            if(!read_record(b,at,primitive)||primitive.draws[1]<=0||primitive.draws[1]>2||!keep(at,sizeof primitive))return false;
            PmtGroup group{};const auto group_at=std::uint64_t(o.groups)+primitive.group*sizeof group;
            if(!read_record(b,group_at,group)||group.frames!=4||group.stride!=36||group.unknown20!=0x152||group.unknown28!=2||
               !group.vertex_bytes||group.vertex_bytes%36||!keep(group_at,sizeof group)||
               !keep(std::uint64_t(o.vertex_buffers)+primitive.group*16ull,16)||!keep(std::uint64_t(o.index_buffers)+primitive.group*4ull,4)||
               !keep(std::uint64_t(o.shader_records)+std::uint64_t(primitive.group)*materials*sizeof(PmtShaderRecord),materials*sizeof(PmtShaderRecord)))return false;
            for(U d=0;d<U(primitive.draws[1]);++d){PmtDraw draw{};
                const auto draw_at=std::uint64_t(o.draws)+(std::uint64_t(primitive.first_draw[1])+d)*sizeof draw;
                if(!read_record(b,draw_at,draw)||draw.material>=materials||!keep(draw_at,sizeof draw)||
                   !keep(std::uint64_t(o.ranges)+draw.range*sizeof(PmtRange),sizeof(PmtRange)))return false;
                PmtMaterial material{};const auto mat_at=std::uint64_t(o.materials)+draw.material*sizeof material;
                if(!read_record(b,mat_at,material)||material.colour_index>=colours||!keep(mat_at,sizeof material)||
                   !keep(std::uint64_t(o.colours)+material.colour_index*0x48ull,0x48))return false;
                for(const auto& layer:material.layer)if(layer.texture!=~0u&&!candidate.retain_texture_slot(b,layer.texture))return false;
                if(((material.flags>>19)&15u)==5u&&material.environment_texture!=~0u&&
                   !candidate.retain_texture_slot(b,material.environment_texture))return false;
                if(++node_draws>2||++total_draws>1024)return false;
            }
        }
    }
    if(!selected||!total_draws)return false;
    out=std::move(candidate);return true;
}
struct ColourKey {std::uint32_t list{},key{},index{};};
// Called anew for this Flush; no negative result survives into the next one.
template<class Provider> bool fresh_no_alternatives(const ColourKey* keys,std::size_t count,Provider&& provider)noexcept {
    if(count>16u||(count&&!keys))return false;
    try{for(std::size_t i=0;i<count;++i){std::uint32_t alternate=0;
        if(keys[i].list&&provider(keys[i].list,keys[i].key,keys[i].index,alternate)&&alternate!=~0u)return false;}
        return true;
    }catch(...){return false;}
}
}
