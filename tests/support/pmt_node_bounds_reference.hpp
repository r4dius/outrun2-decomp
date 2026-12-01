// Frozen per-vertex square-root implementation, before the loading optimization.
// Used only by the owned-data regression check.
#pragma once
#include "platform/pc_pmt_loader.hpp"
#include "enhancements/arcade_models.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>
namespace outrun::platform::test_reference {
inline std::vector<float> node_bounds(const PcPmtResources& r,std::uint32_t o){
    using namespace pmt_records;
    const auto& s=r.system;
    const auto obj=pmt<PmtObject>(s,o);
    std::vector<float> bound(pmt_node_count(s.data(),s.size(),obj),0.0f);
    for(std::size_t n=0;n<bound.size();++n){
        const auto node=pmt<PmtNode>(s,obj.nodes+u32(n)*0x38u);
        float farthest=0.0f;
        for(const std::int32_t m:node.mesh){
            if(m<0)continue;
            const auto mesh=pmt<PmtMesh>(s,obj.meshes+u32(m)*8u);
            for(std::int32_t i=0;i<mesh.primitives;++i){
                const auto prim=pmt<PmtPrimitive>(s,obj.primitives+(mesh.first_primitive+u32(i))*0x14u);
                const auto group=pmt<PmtGroup>(s,obj.groups+prim.group*0x2cu);
                const u32 ib=pmt<u32>(s,pmt<u32>(s,obj.index_buffers+prim.group*4u)+4u),ib_bytes=group.unknown04[5];
                if(group.stride<12u||std::size_t(ib)+ib_bytes>s.size())continue;
                for(std::int32_t f=0;f<std::min(group.frames,4);++f){
                    const u32 vb=pmt<u32>(s,pmt<u32>(s,obj.vertex_buffers+prim.group*16u+u32(f)*4u)+4u);
                    if(vb>r.video_size||group.vertex_bytes>r.video_size-vb)continue;
                    const std::uint8_t* vertices=r.video+vb;
                    for(u32 pass=0;pass<2u;++pass)for(std::int32_t k=0;k<prim.draws[pass];++k){
                        const auto dr=pmt<PmtDraw>(s,obj.draws+(prim.first_draw[pass]+u32(k))*0x20u);
                        const auto range=pmt<PmtRange>(s,obj.ranges+dr.range*16u);
                        const u32 count=range.type==4u?range.count*3u:range.count+2u;   // list, else strip / fan
                        for(u32 j=0;j<count;++j){
                            const u32 at=(range.start+j)*2u;if(at+2u>ib_bytes)break;
                            std::uint16_t ix;std::memcpy(&ix,s.data()+ib+at,2);
                            const u32 v=(dr.base_vertex+ix)*group.stride;if(v+12u>group.vertex_bytes)continue;
                            float p[3];std::memcpy(p,vertices+v,12);
                            const float dx=p[0]-node.centre[0],dy=p[1]-node.centre[1],dz=p[2]-node.centre[2];
                            farthest=std::max(farthest,std::sqrt(dx*dx+dy*dy+dz*dz));
                        }
                    }
                }
            }
        }
        bound[n]=farthest;
    }
    return bound;
}
inline std::uint32_t upload(PcD3D9Device& device,std::uint32_t buffer,const std::uint8_t* from,std::uint32_t length){
    auto* p=device.lock(buffer,0,length,0);
    if(!p)throw std::runtime_error("Reference buffer lock failed");
    std::memcpy(p,from,length);device.unlock(buffer);return buffer;
}
inline const std::uint8_t* video_bytes(const PcPmtResources& r,std::uint32_t source,std::uint32_t length){
    if(source>r.video_size||length>r.video_size-source)throw std::out_of_range("Reference video section");
    return r.video+source;
}
inline bool objects_step(PcPmtResources& r,PcPmtLoadCursor& c,PcD3D9Device& device,PcShaderCache& cache,
    const PcShaderGlobals& globals){
    auto s=r.view();
    if(c.object_95b230>=r.object_count_0c)return true;
    const auto o=c.offset_95b234+c.object_95b230*0x3cu;
    s.check(o,0x3c); // fields +04..+38 are relocated by the PC; they stay offsets here
    auto object_globals=globals;
    object_globals.arcade_lighting=s.u32(o)==enhancements::ArcadeObjectLightingTag;
    if(r.node_bounds.size()<r.object_count_0c)r.node_bounds.resize(r.object_count_0c);
    try{r.node_bounds[c.object_95b230]=node_bounds(r,o);}catch(const std::exception&){r.node_bounds[c.object_95b230].clear();}   // the view test then uses the node radius
    const auto info=s.u32(o+0x18);
    const auto groups=s.i32(info+0x24);
    for(std::int32_t g=0;g<groups;++g){
        const auto group=s.u32(o+0x30)+std::uint32_t(g)*0x2cu;
        for(std::int32_t k=0;k<s.i32(group);++k){
            const auto slot=s.u32(o+0x08)+std::uint32_t(g)*16u+std::uint32_t(k)*4u;
            const auto source=s.u32(s.u32(slot)+4);
            const auto length=s.u32(group+0x1c);
            const auto vb=device.create_vertex_buffer(length,0,0,1);
            s.put32(slot,vb?upload(device,vb,video_bytes(r,source,length),length):0u);
        }
        {
            const auto slot=s.u32(o+0x04)+std::uint32_t(g)*4u;
            const auto source=s.u32(s.u32(slot)+4);
            const auto length=s.u32(group+0x18);
            const auto ib=device.create_index_buffer(length,0,0x65,1); // D3DFMT_INDEX16, D3DPOOL_MANAGED
            s.check(source,length); // index data is copied from the system section
            s.put32(slot,ib?upload(device,ib,r.system.data()+source,length):0u);
        }
        const auto count=s.i32(s.u32(o+0x18)+0x2c);
        for(std::int32_t k=0;k<count;++k){
            const auto rec=s.u32(o+0x0c)+std::uint32_t(count*g+k)*0x18u;
            const auto material=s.u32(o+0x34)+std::uint32_t(k)*0x58u;
            material_setup_40fd70(s.sub(rec,0x18),s.sub(material,0x58),s.sub(group,0x2c),device,cache,object_globals);
        }
    }
    // Only immutable geometry is prepared; live lighting and group shader
    // changes cannot stale this plan. Unsupported legacy fixtures keep decoding.
    try{pmt_prepare_object(r,c.object_95b230);}
    catch(const std::out_of_range&){r.prepared_objects[c.object_95b230].primitives.clear();}
    ++c.object_95b230;
    if(c.object_95b230<r.object_count_0c)return false;
    c.offset_95b234+=r.object_count_0c*0x3cu;
    return true;
}
}
