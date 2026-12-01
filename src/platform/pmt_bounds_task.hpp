#pragma once
#include "platform/pc_pmt_loader.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace outrun::platform {
// Pure geometry work, completed before any source offset becomes a GPU handle.
// Vertex references are sliced; per-node descriptor decoding and allocations
// remain soft work and are measured separately from the reference quota.
class PmtBoundsTask {
    using u32=std::uint32_t;
    struct Span {u32 vb,bytes,stride,ib,ib_bytes,base,start,count;};
    using BoundsKey=std::array<u32,7>;
    struct BoundsHash {
        std::size_t operator()(const BoundsKey& key)const{
            std::size_t value=0x811c9dc5u;for(const auto word:key)value=(value^word)*0x01000193u;return value;
        }
    };
    const PcPmtResources& bank_;
    pmt_records::PmtObject object_;
    std::vector<float> bounds_;
    std::vector<Span> spans_;
    std::size_t node_{},span_{};
    u32 index_{},last_work_{};
    float maximum_{};
    std::array<float,3> centre_{};
    BoundsKey key_{};
    std::unordered_map<BoundsKey,float,BoundsHash> completed_;
    std::uint64_t visited_{},index_references_{},vertex_evaluations_{},duplicate_vertices_{};
    u32 reused_nodes_{},evaluated_nodes_{};
    bool loaded_{},reused_{},reuse_{};
    void load_node(){
        using namespace pmt_records;
        const auto& system=bank_.system;spans_.clear();span_=0;index_=0;maximum_=0;
        const auto node=pmt<PmtNode>(system,object_.nodes+u32(node_)*sizeof(PmtNode));
        std::copy(node.centre,node.centre+3,centre_.begin());
        visited_=0;reused_=false;
        if(reuse_){
            // A node's local matrix, flags and authored radius do not enter
            // this geometry-only bound. Repeated centre/mesh inputs can use
            // the exact completed value while source offsets remain immutable.
            std::memcpy(key_.data(),node.centre,sizeof node.centre);
            std::memcpy(key_.data()+3,node.mesh,sizeof node.mesh);
            const auto found=completed_.find(key_);
            if(found!=completed_.end()){
                bounds_[node_]=found->second;loaded_=true;reused_=true;return;
            }
        }
        for(unsigned lod=0;lod<4;++lod){
            const auto mesh_index=node.mesh[lod];
            if(mesh_index<0)continue;
            if(reuse_&&std::find(node.mesh,node.mesh+lod,mesh_index)!=node.mesh+lod)continue;
            const auto mesh=pmt<PmtMesh>(system,object_.meshes+u32(mesh_index)*sizeof(PmtMesh));
            for(std::int32_t i=0;i<mesh.primitives;++i){
                const auto primitive=pmt<PmtPrimitive>(system,object_.primitives+(mesh.first_primitive+u32(i))*sizeof(PmtPrimitive));
                const auto group=pmt<PmtGroup>(system,object_.groups+primitive.group*sizeof(PmtGroup));
                const auto ib=pmt_u32(system,pmt_u32(system,object_.index_buffers+primitive.group*4u)+4u),ib_bytes=group.unknown04[5];
                if(group.stride<12u||std::size_t(ib)+ib_bytes>system.size())continue;
                for(int frame=0;frame<std::min(group.frames,4);++frame){
                    const auto vb=pmt_u32(system,pmt_u32(system,object_.vertex_buffers+primitive.group*16u+u32(frame)*4u)+4u);
                    if(vb>bank_.video_size||group.vertex_bytes>bank_.video_size-vb)continue;
                    for(u32 pass=0;pass<2;++pass)for(int k=0;k<primitive.draws[pass];++k){
                        const auto draw=pmt<PmtDraw>(system,object_.draws+(primitive.first_draw[pass]+u32(k))*sizeof(PmtDraw));
                        const auto range=pmt<PmtRange>(system,object_.ranges+draw.range*sizeof(PmtRange));
                        spans_.push_back({vb,group.vertex_bytes,group.stride,ib,ib_bytes,draw.base_vertex,range.start,
                            range.type==4u?range.count*3u:range.count+2u});
                    }
                }
            }
        }
        loaded_=true;
    }
public:
    PmtBoundsTask(const PcPmtResources& bank,u32 object,bool reuse=true):bank_(bank),object_(pmt_records::pmt<pmt_records::PmtObject>(bank.system,object)),
        bounds_(pmt_records::pmt_node_count(bank.system.data(),bank.system.size(),object_),0.f),reuse_(reuse){}
    bool step(u32 quota){
        last_work_=0;
        while(node_<bounds_.size()&&last_work_<quota){
            if(!loaded_){load_node();++last_work_;if(last_work_>=quota)break;}
            if(reused_){++reused_nodes_;++node_;loaded_=false;++last_work_;continue;}
            if(span_>=spans_.size()){
                bounds_[node_]=std::sqrt(maximum_);
                if(reuse_)completed_.emplace(key_,bounds_[node_]);
                ++evaluated_nodes_;++node_;loaded_=false;++last_work_;continue;
            }
            const auto& span=spans_[span_];
            if(index_>=span.count){++span_;index_=0;visited_=0;++last_work_;continue;}
            const auto at=(span.start+index_++)*2u;++last_work_;
            if(std::uint64_t(at)+2u>span.ib_bytes){index_=span.count;continue;}
            std::uint16_t ix;std::memcpy(&ix,bank_.system.data()+span.ib+at,2);
            ++index_references_;
            const u32 vertex=span.base+ix,offset=vertex*span.stride;
            if(std::uint64_t(offset)+12u>span.bytes)continue;
            if(reuse_&&ix<64u){
                // Strips often repeat the same small local vertex set. A
                // duplicate cannot enlarge a maximum. Keep the first encounter
                // and all frames; larger indices use the original calculation.
                const auto bit=std::uint64_t(1)<<ix;
                if(visited_&bit){++duplicate_vertices_;continue;}
                visited_|=bit;
            }
            ++vertex_evaluations_;
            float position[3];std::memcpy(position,bank_.video+span.vb+offset,12);
            const float dx=position[0]-centre_[0],dy=position[1]-centre_[1],dz=position[2]-centre_[2];
            maximum_=std::max(maximum_,dx*dx+dy*dy+dz*dz);
        }
        return node_==bounds_.size();
    }
    u32 last_work()const{return last_work_;}
    u32 reused_nodes()const{return reused_nodes_;}
    u32 evaluated_nodes()const{return evaluated_nodes_;}
    std::uint64_t index_references()const{return index_references_;}
    std::uint64_t vertex_evaluations()const{return vertex_evaluations_;}
    std::uint64_t duplicate_vertices()const{return duplicate_vertices_;}
    std::vector<float> take(){return std::move(bounds_);}
};
}
