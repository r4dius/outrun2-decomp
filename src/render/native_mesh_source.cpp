#include "render/native_mesh_source.hpp"
#include "platform/pc_pmt_primitive_order.hpp"
#include <algorithm>
#include <cstring>
#include <limits>
#include <stdexcept>

namespace outrun::render {
namespace {
using namespace platform::pmt_records;
void span(std::size_t size,std::uint64_t offset,std::uint64_t bytes){
    if(offset>size||bytes>size-offset)throw std::out_of_range("Native mesh source range outside section: offset="+
        std::to_string(offset)+" bytes="+std::to_string(bytes)+" section_bytes="+std::to_string(size));
}
template<class T>T read(MeshSourceBytes bytes,std::uint64_t offset){
    span(bytes.size,offset,sizeof(T));T result;std::memcpy(&result,bytes.data+offset,sizeof(T));return result;
}
std::uint32_t positive(std::int32_t count){return std::uint32_t(std::max(count,0));}
}
MeshSourceBytes NativeMeshSource::bytes(MeshSourceRange range)const{
    const bool video=range.section==MeshSourceSection::Video;
    if(!video&&range.section!=MeshSourceSection::System)throw std::out_of_range("Invalid native mesh source section");
    const auto size=video?video_bytes_:system_bytes_;span(size,range.offset,range.bytes);
    return {storage_->data()+16u+(video?std::size_t(system_bytes_):0u)+range.offset,range.bytes};
}
MeshSourceBytes NativeMeshSource::material(std::uint32_t object_index,std::uint32_t index,bool pc_lighting)const{
    if(object_index>=objects_.size()||index>=objects_[object_index].material_count)throw std::out_of_range("Native material outside source object");
    const auto offset=objects_[object_index].materials.offset+index*std::uint32_t(sizeof(PmtMaterial));
    const auto found=material_alternatives_.find(offset);
    if(found!=material_alternatives_.end())return bytes(found->second[pc_lighting?1u:0u]);
    return bytes({MeshSourceSection::System,offset,std::uint32_t(sizeof(PmtMaterial))});
}
namespace {
std::uint32_t source_index(std::uint32_t offset, std::uint32_t base, std::uint32_t stride, std::size_t count){
    if(offset < base || (offset - base) % stride || (offset - base) / stride >= count)
        throw std::out_of_range("Visible queue offset does not name a record in its native bank");
    return (offset - base) / stride;
}
}
std::uint32_t NativeMeshSource::object_index(std::uint32_t offset) const {
    return source_index(offset, 0x18u, sizeof(PmtObject), objects_.size());
}
std::uint32_t NativeMeshSource::mesh_index(std::uint32_t index, std::uint32_t offset) const {
    const auto& object = objects_.at(index);
    return source_index(offset, object.mesh_offset, sizeof(PmtMesh), object.meshes.size());
}
std::uint32_t NativeMeshSource::node_index(std::uint32_t index, std::uint32_t offset) const {
    const auto& object = objects_.at(index);
    return source_index(offset, object.node_offset, sizeof(PmtNode), object.nodes.size());
}
std::optional<std::array<float,3>> NativeMeshSource::primitive_centre(std::uint32_t index,
        std::uint32_t group_index, const MeshSourceDraw& draw) const{
    const auto system=bytes({MeshSourceSection::System,0u,system_bytes_});
    const auto video=bytes({MeshSourceSection::Video,0u,video_bytes_});
    const auto object=read<PmtObject>(system,objects_.at(index).source_offset);
    const auto group=read<PmtGroup>(system,std::uint64_t(object.groups)+std::uint64_t(group_index)*sizeof(PmtGroup));
    return pmt_sorted_draw_centre({system.data,system.size},{video.data,video.size},object,group,
        read<PmtDraw>(system,draw.source_offset));
}
void NativeMeshSource::decode(){
    span(storage_->size(),0,16u);const MeshSourceBytes file{storage_->data(),storage_->size()};
    system_bytes_=read<std::uint32_t>(file,8u);video_bytes_=read<std::uint32_t>(file,12u);
    span(storage_->size(),16u,std::uint64_t(system_bytes_)+video_bytes_);
    const auto system=bytes({MeshSourceSection::System,0u,system_bytes_});
    const auto count=read<std::uint32_t>(system,4u);
    span(system.size,0x18u,std::uint64_t(count)*sizeof(PmtObject));objects_.resize(count);
    for(std::uint32_t index=0;index<count;++index){
        auto& output=objects_[index];output.source_offset=0x18u+index*std::uint32_t(sizeof(PmtObject));
        const auto object=read<PmtObject>(system,output.source_offset);output.source_tag=object.unknown00;
        output.mesh_offset=object.meshes;output.node_offset=object.nodes;
        output.material_count=positive(read<std::int32_t>(system,std::uint64_t(object.info)+0x2cu));
        output.colour_count=positive(read<std::int32_t>(system,std::uint64_t(object.info)+0x30u));
        const auto range=[&](MeshSourceSection section,std::uint32_t offset,std::uint64_t size){
            if(size>std::numeric_limits<std::uint32_t>::max())throw std::out_of_range("Native mesh source range too large");
            MeshSourceRange result{section,offset,std::uint32_t(size)};(void)bytes(result);return result;
        };
        output.materials=range(MeshSourceSection::System,object.materials,std::uint64_t(output.material_count)*sizeof(PmtMaterial));
        output.colours=range(MeshSourceSection::System,object.colours,std::uint64_t(output.colour_count)*0x48u);
        const auto groups=positive(read<std::int32_t>(system,std::uint64_t(object.info)+0x24u));
        span(system.size,object.groups,std::uint64_t(groups)*sizeof(PmtGroup));output.groups.resize(groups);
        for(std::uint32_t group_index=0;group_index<groups;++group_index){
            auto& destination=output.groups[group_index];
            const auto group=read<PmtGroup>(system,std::uint64_t(object.groups)+group_index*sizeof(PmtGroup));
            destination.stride=group.stride;
            const auto frames=positive(group.frames);
            const auto slots=std::uint64_t(object.vertex_buffers)+std::uint64_t(group_index)*16u;
            span(system.size,slots,std::uint64_t(frames)*4u);destination.vertex_frames.reserve(frames);
            for(std::uint32_t frame=0;frame<frames;++frame){
                const auto record=read<std::uint32_t>(system,slots+std::uint64_t(frame)*4u);
                const auto offset=read<std::uint32_t>(system,std::uint64_t(record)+4u);
                destination.vertex_frames.push_back(range(MeshSourceSection::Video,offset,group.vertex_bytes));
            }
            const auto record=read<std::uint32_t>(system,std::uint64_t(object.index_buffers)+std::uint64_t(group_index)*4u);
            destination.indices=range(MeshSourceSection::System,read<std::uint32_t>(system,std::uint64_t(record)+4u),group.unknown04[5u]);
        }
        const auto nodes=pmt_node_count(system.data,system.size,object);output.nodes.reserve(nodes);
        std::uint32_t mesh_count=0;
        for(std::uint32_t node_index=0;node_index<nodes;++node_index){
            const auto node=read<PmtNode>(system,std::uint64_t(object.nodes)+node_index*sizeof(PmtNode));
            output.nodes.push_back({node.flags,node.animation,{node.centre[0],node.centre[1],node.centre[2]},node.radius,
                node.lod_bias,node.matrix,node.child,node.sibling,{node.mesh[0],node.mesh[1],node.mesh[2],node.mesh[3]}});
            for(const auto mesh:node.mesh)if(mesh>=0)mesh_count=std::max(mesh_count,std::uint32_t(mesh)+1u);
        }
        span(system.size,object.meshes,std::uint64_t(mesh_count)*sizeof(PmtMesh));output.meshes.reserve(mesh_count);
        std::vector<bool> referenced_meshes(mesh_count);
        for(const auto& node:output.nodes)for(const auto mesh:node.meshes)if(mesh>=0)referenced_meshes[std::uint32_t(mesh)]=true;
        std::uint32_t primitive_count=0;
        for(std::uint32_t mesh_index=0;mesh_index<mesh_count;++mesh_index){
            if(!referenced_meshes[mesh_index]){output.meshes.push_back({});continue;}
            const auto mesh=read<PmtMesh>(system,std::uint64_t(object.meshes)+mesh_index*sizeof(PmtMesh));
            const auto count=positive(mesh.primitives);const auto end=std::uint64_t(mesh.first_primitive)+count;
            if(count){span(system.size,object.primitives,end*sizeof(PmtPrimitive));primitive_count=std::max(primitive_count,std::uint32_t(end));}
            output.meshes.push_back({mesh.first_primitive,count,true});
        }
        output.primitives.resize(primitive_count);
        for(const auto& mesh:output.meshes)if(mesh.referenced)for(std::uint32_t index=0;index<mesh.primitive_count;++index)
            output.primitives[mesh.first_primitive+index].referenced=true;
        for(std::uint32_t primitive_index=0;primitive_index<primitive_count;++primitive_index){
            if(!output.primitives[primitive_index].referenced)continue;
            const auto primitive=read<PmtPrimitive>(system,std::uint64_t(object.primitives)+primitive_index*sizeof(PmtPrimitive));
            auto& destination=output.primitives[primitive_index];destination.group=primitive.group;
            if(primitive.group>=groups)throw std::out_of_range("Native mesh primitive group outside object");
            auto& group=output.groups[primitive.group];group.referenced=true;
            for(unsigned pass=0;pass<2u;++pass){
                const auto count=positive(primitive.draws[pass]);
                if(count)span(system.size,object.draws,(std::uint64_t(primitive.first_draw[pass])+count)*sizeof(PmtDraw));
                auto& draws=destination.passes[pass];draws.reserve(count);
                for(std::uint32_t draw_index=0;draw_index<count;++draw_index){
                    const auto offset=std::uint64_t(object.draws)+(std::uint64_t(primitive.first_draw[pass])+draw_index)*sizeof(PmtDraw);
                    const auto draw=read<PmtDraw>(system,offset);
                    const auto source=read<PmtRange>(system,std::uint64_t(object.ranges)+std::uint64_t(draw.range)*sizeof(PmtRange));
                    if(draw.material>=output.material_count)throw std::out_of_range("Native mesh material outside object");
                    draws.push_back({draw.base_vertex,draw.material,source.start,source.count,source.type,draw.range,std::uint32_t(offset)});
                }
            }
        }
    }
    // Same source footer policy as the original bank loader: absent/malformed
    // tables leave authored materials intact; invalid destination entries are
    // ignored. Index once, retain both variants, and never patch system bytes.
    const auto video=bytes({MeshSourceSection::Video,0u,video_bytes_});
    if(video.size>=12u&&!std::memcmp(video.data+video.size-4u,"OR2L",4u)){
        const auto count=read<std::uint32_t>(video,video.size-12u),start=read<std::uint32_t>(video,video.size-8u);
        constexpr std::uint32_t entry=4u+2u*sizeof(PmtMaterial);
        if(start<=video.size-12u&&std::uint64_t(count)*entry<=video.size-12u-start)
            for(std::uint32_t k=0;k<count;++k){const auto at=start+k*entry;const auto destination=read<std::uint32_t>(video,at);
                if(std::uint64_t(destination)+sizeof(PmtMaterial)>system_bytes_)continue;
                material_alternatives_[destination]={MeshSourceRange{MeshSourceSection::Video,at+4u,std::uint32_t(sizeof(PmtMaterial))},
                    MeshSourceRange{MeshSourceSection::Video,at+4u+std::uint32_t(sizeof(PmtMaterial)),std::uint32_t(sizeof(PmtMaterial))}};
            }
        // The converted arcade cars (arcade_models.cpp, CAR LIGHTING PC) store the PC object's colours right after
        // the arcade ones, past the object's colour count, and their PC materials index them there; the original
        // loader reads them from the same array. Each object's colour range covers what its alternatives name.
        for(const auto& [destination,variants]:material_alternatives_){
            for(auto& object:objects_){
                if(destination<object.materials.offset||destination>=object.materials.offset+object.materials.bytes)continue;
                for(const auto& variant:variants){
                    const auto colour=read<std::uint32_t>(bytes(variant),0u);   // PmtMaterial +00: the colour record
                    if(colour<object.colour_count)continue;
                    const std::uint64_t end=std::uint64_t(object.colours.offset)+(std::uint64_t(colour)+1u)*0x48u;
                    if(end>system_bytes_)continue;   // malformed: the material check keeps refusing it
                    object.colour_count=colour+1u;object.colours.bytes=std::uint32_t(std::uint64_t(object.colour_count)*0x48u);
                }
                break;
            }
        }
    }
}
std::shared_ptr<const NativeMeshSource> NativeMeshSource::open(std::vector<std::uint8_t> bytes,std::string& error)noexcept{
    try{return open_shared(std::make_shared<const std::vector<std::uint8_t>>(std::move(bytes)),error);}
    catch(const std::exception& failure){try{error=failure.what();}catch(...){}return {};}
    catch(...){try{error="Native mesh source allocation failed";}catch(...){}return {};}
}
std::shared_ptr<const NativeMeshSource> NativeMeshSource::open_shared(
        std::shared_ptr<const std::vector<std::uint8_t>> archive,std::string& error)noexcept{
    try{
        if(!archive)throw std::invalid_argument("Native mesh source has no archive");
        auto result=std::shared_ptr<NativeMeshSource>(new NativeMeshSource(std::move(archive)));
        result->decode();
        error.clear();
        return result;
    }
    catch(const std::exception& failure){try{error=failure.what();}catch(...){}return {};}
    catch(...){try{error="Native mesh source decode failed";}catch(...){}return {};}
}
}
