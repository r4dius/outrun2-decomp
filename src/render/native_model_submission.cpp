#include "render/native_model_submission.hpp"
#include <chrono>
#include <cstdio>
#include "system/dev_hooks.hpp"
#include "platform/pc_pmt_primitive_order.hpp"
#include <cstring>
#include <limits>
#include <stdexcept>
#include <utility>
#include <algorithm>

namespace outrun::render {
namespace {
typed::Topology stored_topology(std::uint32_t value){
    switch(value){
    case 1u:return typed::Topology::Points;case 2u:return typed::Topology::Lines;
    case 3u:return typed::Topology::LineStrip;case 4u:return typed::Topology::Triangles;
    case 5u:return typed::Topology::TriangleStrip;case 6u:return typed::Topology::TriangleFan;
    default:throw std::invalid_argument("Native mesh topology is unknown");}
}
std::uint32_t index_count(typed::Topology topology,std::uint32_t count){
    if(!count)return 0u;std::uint64_t result=count;
    switch(topology){
    case typed::Topology::Lines:result*=2u;break;case typed::Topology::Triangles:result*=3u;break;
    case typed::Topology::LineStrip:++result;break;
    case typed::Topology::TriangleStrip:case typed::Topology::TriangleFan:result+=2u;break;
    default:break;}
    if(result>std::numeric_limits<std::uint32_t>::max())throw std::length_error("Native mesh index count is too large");
    return std::uint32_t(result);
}
typed::Draw prepare_draw(const NativeMeshSource& source,const MeshSourceGroup& group,
        const NativeModelGroupBinding& handles,const MeshSourceDraw& draw,unsigned pass,typed::Topology topology){
    if(!handles.mesh.valid()||draw.material>=handles.materials[pass].size()||!handles.materials[pass][draw.material].valid())
        throw std::invalid_argument("Native model mesh/material binding is missing");
    const auto count=index_count(topology,draw.primitive_count);
    if((std::uint64_t(draw.first_index)+count)*2u>group.indices.bytes)
        throw std::out_of_range("Native model index range is outside its source");
    std::int32_t base;
    std::memcpy(&base,&draw.base_vertex,sizeof base);
    if(count){
        if(!group.stride||group.vertex_frames.empty())throw std::invalid_argument("Native model has no vertex source");
        const auto vertices=group.vertex_frames[0].bytes/group.stride;
        const auto indices=source.bytes(group.indices);
        const auto* range=indices.data+std::size_t(draw.first_index)*2u;
        std::uint16_t smallest=std::numeric_limits<std::uint16_t>::max(),largest=0;
        // Every addressed vertex is in range exactly when both extrema are.
        // Keep the byte loads valid for unaligned source data.
        for(std::uint32_t index=0;index<count;++index){
            std::uint16_t value;
            std::memcpy(&value,range+std::size_t(index)*2u,sizeof value);
            smallest=std::min(smallest,value);
            largest=std::max(largest,value);
        }
        const auto first=std::int64_t(base)+smallest;
        const auto last=std::int64_t(base)+largest;
        if(first<0||std::uint64_t(last)>=vertices)
            throw std::out_of_range("Native model vertex index is outside its source");
    }
    return {handles.mesh,handles.materials[pass][draw.material],topology,draw.first_index,count,base,0u};
}
template<class T>std::uint32_t add(std::vector<T>& table,T value){
    if(table.size()>=typed::NoIndex)throw std::length_error("Native model table is too large");
    const auto index=std::uint32_t(table.size());table.push_back(std::move(value));return index;
}
void require_index(std::uint32_t index,std::size_t size,bool optional=false){
    if(!(optional&&index==typed::NoIndex)&&index>=size)throw std::out_of_range("Native model table reference is invalid");
}
}
// One object's draw tables, a mesh at a time (NativeModelBindings::prepare and the incremental Builder share these).
// begin_object: false for an unselected object (no resources, no tables; it may not be submitted until explicitly
// prepared at its load stage); else the sorted-alpha mesh flags are filled.
bool NativeModelBindings::begin_object(NativeModelBindings& output,std::size_t object_index,
        const std::vector<std::vector<NativeModelGroupBinding>>& bindings,const std::vector<bool>& extra_sorted_objects,
        std::vector<bool>& sorted){
    const auto& object=output.source_->objects()[object_index];const auto& bound=bindings[object_index];
    if(bound.empty())return false;
    if(bound.size()!=object.groups.size())throw std::invalid_argument("Native model group binding count differs");
    output.objects_[object_index].meshes.resize(object.meshes.size());
    sorted.assign(object.meshes.size(),!extra_sorted_objects.empty()&&extra_sorted_objects[object_index]);
    for(const auto& node:object.nodes)
        if((node.flags&0x202u)==0x202u)
            for(const auto lod:node.meshes)
                if(lod>=0)sorted.at(std::uint32_t(lod))=true;
    return true;
}
void NativeModelBindings::prepare_mesh(NativeModelBindings& output,std::size_t object_index,std::size_t mesh_index,
        const std::vector<std::vector<NativeModelGroupBinding>>& bindings,NativeModelGeometry geometry,const std::vector<bool>& sorted){
    const auto& object=output.source_->objects()[object_index];const auto& bound=bindings[object_index];
    const auto& mesh=object.meshes[mesh_index];if(!mesh.referenced)return;
    auto& prepared=output.objects_[object_index].meshes[mesh_index];
    if(sorted[mesh_index])prepared.ordered_alpha.emplace();
    for(std::uint32_t primitive_index=0;primitive_index<mesh.primitive_count;++primitive_index){
        const auto& primitive=object.primitives.at(mesh.first_primitive+primitive_index);
        const auto& group=object.groups.at(primitive.group);const auto& handles=bound.at(primitive.group);
        for(unsigned pass=0;pass<2u;++pass)for(const auto& draw:primitive.passes[pass]){
            const auto topology=geometry==NativeModelGeometry::SceneStrip?typed::Topology::TriangleStrip:stored_topology(draw.stored_topology);
            const auto ordinary=prepare_draw(*output.source_,group,handles,draw,pass,topology);
            prepared.passes[pass].push_back(ordinary);
            prepared.materials[pass].push_back(draw.material);
            prepared.groups[pass].push_back(primitive.group);
            if(pass==1u&&prepared.ordered_alpha&&prepared.ordered_alpha->size()<platform::pmt_records::SortedPrimitiveCapacity){
                if(const auto centre=output.source_->primitive_centre(std::uint32_t(object_index),primitive.group,draw)){
                    const auto order_topology=stored_topology(draw.stored_topology);
                    const auto ordered=order_topology==topology?ordinary:
                        prepare_draw(*output.source_,group,handles,draw,pass,order_topology);
                    prepared.ordered_alpha->push_back({ordered,draw.material,primitive.group,*centre});
                }
            }
        }
    }
}
std::shared_ptr<const NativeModelBindings> NativeModelBindings::prepare(std::shared_ptr<const NativeMeshSource> source,
        const std::vector<std::vector<NativeModelGroupBinding>>& bindings,NativeModelGeometry geometry,std::string& error,
        const std::vector<bool>& extra_sorted_objects)noexcept{
    try{
        if(!source||bindings.size()!=source->objects().size())throw std::invalid_argument("Native model object binding count differs");
        if(!extra_sorted_objects.empty()&&extra_sorted_objects.size()!=bindings.size())
            throw std::invalid_argument("Native sorted object policy differs from source");
        auto output=std::make_shared<NativeModelBindings>();output->source_=std::move(source);output->objects_.resize(bindings.size());
        // The synchronous preparation: one unbounded run of the same steps as the Builder.
        std::vector<bool> sorted;
        for(std::size_t object_index=0;object_index<bindings.size();++object_index){
            if(!begin_object(*output,object_index,bindings,extra_sorted_objects,sorted))continue;
            for(std::size_t mesh_index=0;mesh_index<sorted.size();++mesh_index)
                prepare_mesh(*output,object_index,mesh_index,bindings,geometry,sorted);
            output->objects_[object_index].prepared=true;
        }
        if(OR2_ENV_ON("OR2_NATIVE_BINDINGS_INCREMENTAL_CHECK"))incremental_check(*output,bindings,geometry,extra_sorted_objects);
        error.clear();return output;
    }catch(const std::exception& failure){try{error=failure.what();}catch(...){}return {};}
    catch(...){try{error="Native model binding preparation failed";}catch(...){}return {};}
}
// Development check (OR2_NATIVE_BINDINGS_INCREMENTAL_CHECK=1): the Builder, one mesh per step, must publish exactly
// the synchronous tables (draws, materials, groups, ordered-alpha draws and centres, prepared flags).
void NativeModelBindings::incremental_check(const NativeModelBindings& reference,
        const std::vector<std::vector<NativeModelGroupBinding>>& bindings,NativeModelGeometry geometry,
        const std::vector<bool>& extra_sorted_objects){
    static std::uint64_t checked=0,steps_total=0,failed=0;
    Builder builder;std::string error;
    if(!builder.start(reference.source_,bindings,geometry,extra_sorted_objects,error)){++failed;std::fprintf(stderr,"[bindings check] start failed: %s\n",error.c_str());return;}
    std::uint64_t steps=0;
    while(!builder.advance(std::chrono::nanoseconds(0),error)){++steps;if(error.size()){++failed;std::fprintf(stderr,"[bindings check] advance failed: %s\n",error.c_str());return;}}
    const auto result=builder.finish(error);
    const auto same=[](const auto& a,const auto& b){return a.size()==b.size()&&(a.empty()||!std::memcmp(a.data(),b.data(),a.size()*sizeof(a[0])));};
    bool equal=result&&result->source_==reference.source_&&result->objects_.size()==reference.objects_.size();
    for(std::size_t o=0;equal&&o<reference.objects_.size();++o){
        const auto& x=reference.objects_[o];const auto& y=result->objects_[o];
        equal=x.prepared==y.prepared&&x.meshes.size()==y.meshes.size();
        for(std::size_t m=0;equal&&m<x.meshes.size();++m){
            const auto& a=x.meshes[m];const auto& b=y.meshes[m];
            for(unsigned p=0;p<2u;++p)equal=equal&&same(a.passes[p],b.passes[p])&&same(a.materials[p],b.materials[p])&&same(a.groups[p],b.groups[p]);
            equal=equal&&a.ordered_alpha.has_value()==b.ordered_alpha.has_value()&&(!a.ordered_alpha||same(*a.ordered_alpha,*b.ordered_alpha));
        }
    }
    ++checked;steps_total+=steps;if(!equal)++failed;
    if(!equal||checked<=4u||(checked&(checked-1u))==0u)std::fprintf(stderr,"[bindings check] %s: %llu tables checked, %llu different, %llu incremental steps\n",
        equal?"identical":"DIFFERENT",static_cast<unsigned long long>(checked),static_cast<unsigned long long>(failed),static_cast<unsigned long long>(steps_total));
}
bool NativeModelBindings::Builder::start(std::shared_ptr<const NativeMeshSource> source,
        std::vector<std::vector<NativeModelGroupBinding>> bindings,NativeModelGeometry geometry,
        std::vector<bool> extra_sorted_objects,std::string& error)noexcept{
    try{
        output_.reset();next_=0;mesh_=0;in_object_=false;
        if(!source||bindings.size()!=source->objects().size())throw std::invalid_argument("Native model object binding count differs");
        if(!extra_sorted_objects.empty()&&extra_sorted_objects.size()!=bindings.size())
            throw std::invalid_argument("Native sorted object policy differs from source");
        bindings_=std::move(bindings);sorted_=std::move(extra_sorted_objects);geometry_=geometry;
        output_=std::make_shared<NativeModelBindings>();output_->source_=std::move(source);output_->objects_.resize(bindings_.size());
        error.clear();return true;
    }catch(const std::exception& failure){output_.reset();try{error=failure.what();}catch(...){}return false;}
    catch(...){output_.reset();try{error="Native model binding preparation failed";}catch(...){}return false;}
}
bool NativeModelBindings::Builder::advance(std::chrono::nanoseconds budget,std::string& error)noexcept{
    if(!output_)return false;
    try{
        // A mesh at a time: an object can stop at a mesh boundary and continue at the next step.
        const auto start=std::chrono::steady_clock::now();
        do{
            if(next_>=bindings_.size())return true;
            if(!in_object_){
                if(!begin_object(*output_,next_,bindings_,sorted_,object_sorted_)){++next_;continue;}
                in_object_=true;mesh_=0;
            }
            if(mesh_<object_sorted_.size()){prepare_mesh(*output_,next_,mesh_,bindings_,geometry_,object_sorted_);++mesh_;}
            if(mesh_>=object_sorted_.size()){output_->objects_[next_].prepared=true;in_object_=false;++next_;}
        }while(std::chrono::steady_clock::now()-start<budget);
        return next_>=bindings_.size();
    }catch(const std::exception& failure){output_.reset();try{error=failure.what();}catch(...){}return false;}
    catch(...){output_.reset();try{error="Native model binding preparation failed";}catch(...){}return false;}
}
std::shared_ptr<const NativeModelBindings> NativeModelBindings::Builder::finish(std::string& error)noexcept{
    if(!output_||next_<bindings_.size()){try{error="Native model binding preparation incomplete";}catch(...){}return {};}
    error.clear();bindings_.clear();sorted_.clear();object_sorted_.clear();next_=0;mesh_=0;in_object_=false;
    return std::move(output_);
}
bool NativeModelBindings::prepared(unsigned object)const noexcept{return object<objects_.size()&&objects_[object].prepared;}
std::shared_ptr<const NativeModelBindings> NativeModelBindings::rebind_materials(
        const std::vector<std::vector<NativeModelGroupBinding>>& bindings,std::string& error)const noexcept{
    try{
        if(bindings.size()!=objects_.size())throw std::invalid_argument("Native material variant has a different object count");
        auto output=std::make_shared<NativeModelBindings>(*this);
        for(unsigned object=0;object<output->objects_.size();++object){
            const auto& groups=bindings[object];
            const auto update=[&](typed::Draw& draw,unsigned group,unsigned material,unsigned pass){
                const auto& binding=groups.at(group);
                const auto handle=binding.materials[pass].at(material);
                if(binding.mesh.slot!=draw.mesh.slot||binding.mesh.generation!=draw.mesh.generation||!handle.valid())
                    throw std::invalid_argument("Native material variant changes a prepared draw's geometry");
                draw.material=handle;
            };
            for(auto& mesh:output->objects_[object].meshes){
                for(unsigned pass=0;pass<2u;++pass)
                    for(unsigned index=0;index<mesh.passes[pass].size();++index)
                        update(mesh.passes[pass][index],mesh.groups[pass][index],mesh.materials[pass][index],pass);
                if(mesh.ordered_alpha)for(auto& sorted:*mesh.ordered_alpha)
                    update(sorted.draw,sorted.group,sorted.material,1u);
            }
        }
        error.clear();
        return output;
    }catch(const std::exception& failure){try{error=failure.what();}catch(...){}return {};}
    catch(...){try{error="Native material variant binding failed";}catch(...){}return {};}
}
typed::View<typed::Draw> NativeModelBindings::mesh(unsigned object,unsigned mesh,unsigned pass)const{
    if(!prepared(object)||pass>1u)throw std::out_of_range("Native model object/pass is not prepared");
    const auto& draws=objects_[object].meshes.at(mesh).passes[pass];return {draws.data(),draws.size()};
}
typed::View<std::uint32_t> NativeModelBindings::mesh_materials(unsigned object,unsigned mesh,unsigned pass)const{
    if(!prepared(object)||pass>1u)throw std::out_of_range("Native model object/pass is not prepared");
    const auto& materials=objects_[object].meshes.at(mesh).materials[pass];return {materials.data(),materials.size()};
}
typed::View<std::uint32_t> NativeModelBindings::mesh_groups(unsigned object,unsigned mesh,unsigned pass)const{
    if(!prepared(object)||pass>1u)throw std::out_of_range("Native model object/pass is not prepared");
    const auto& groups=objects_[object].meshes.at(mesh).groups[pass];return {groups.data(),groups.size()};
}
std::optional<typed::View<NativeOrderedDraw>> NativeModelBindings::sorted_alpha(unsigned object,unsigned mesh)const{
    if(!prepared(object))throw std::out_of_range("Native sorted object is not prepared");
    const auto& draws=objects_[object].meshes.at(mesh).ordered_alpha;
    if(!draws)return std::nullopt;
    return typed::View<NativeOrderedDraw>{draws->data(),draws->size()};
}
NativeModelSubmission::NativeModelSubmission(typed::Family family):batch_(std::make_shared<typed::ModelSubmission>()){batch_->family=family;}
typed::ModelSubmission& NativeModelSubmission::writable(){if(!batch_)throw std::logic_error("Native model submission is closed");return *batch_;}
void NativeModelSubmission::reserve(std::size_t instances,std::size_t draws){
    auto& output=writable();if(instances>=typed::NoIndex||draws>=typed::NoIndex)throw std::length_error("Native model submission is too large");
    output.instances.reserve(instances);output.transforms.reserve(instances);output.draws.reserve(draws);
}
std::uint32_t NativeModelSubmission::transform(typed::TransformRecord value){return add(writable().transforms,std::move(value));}
const typed::TransformRecord& NativeModelSubmission::transform_record(std::uint32_t index)const noexcept{
    return batch_->transforms[index];
}
const typed::ColourRecord& NativeModelSubmission::colour_record(std::uint32_t index)const noexcept{
    return batch_->colours[index];
}
std::uint32_t NativeModelSubmission::colour(typed::ColourRecord value){return add(writable().colours,std::move(value));}
std::uint32_t NativeModelSubmission::palette(typed::PaletteRecord value){return add(writable().palettes,std::move(value));}
std::uint32_t NativeModelSubmission::texture_coordinates(typed::TextureCoordinateRecord value){return add(writable().texture_coordinates,std::move(value));}
std::uint32_t NativeModelSubmission::bindings(typed::TextureBindings value){return add(writable().bindings,std::move(value));}
std::uint32_t NativeModelSubmission::instance(typed::Instance value){
    auto& output=writable();require_index(value.transform,output.transforms.size());
    require_index(value.colour,output.colours.size(),true);require_index(value.palette,output.palettes.size(),true);
    require_index(value.texture_coordinates,output.texture_coordinates.size(),true);require_index(value.bindings,output.bindings.size(),true);
    return add(output.instances,std::move(value));
}
void NativeModelSubmission::draw(typed::Draw draw, std::uint32_t instance){
    auto& output = writable();
    require_index(instance, output.instances.size());
    if(!draw.mesh.valid() || !draw.material.valid())
        throw std::invalid_argument("Native model draw has invalid resource handles");
    draw.instance = instance;
    (void)add(output.draws, draw);
}
void NativeModelSubmission::mesh(const NativeModelBindings& source,unsigned object,unsigned mesh,unsigned pass,std::uint32_t instance){
    auto& output=writable();require_index(instance,output.instances.size());const auto draws=source.mesh(object,mesh,pass);
    if(draws.size>typed::NoIndex-output.draws.size())throw std::length_error("Native model draw table is too large");
    const auto required=output.draws.size()+draws.size;
    if(output.draws.capacity()<required){const auto capacity=output.draws.capacity();
        output.draws.reserve(std::max(required,capacity>typed::NoIndex/2u?std::size_t(typed::NoIndex):std::max(std::size_t(16u),capacity*2u)));}
    for(std::size_t index=0;index<draws.size;++index){auto draw=draws.data[index];draw.instance=instance;output.draws.push_back(draw);}
}
void NativeModelSubmission::mesh(const NativeModelBindings& source,unsigned object,unsigned mesh,unsigned pass,
        typed::View<std::uint32_t> material_instances){
    auto& output=writable();const auto draws=source.mesh(object,mesh,pass);const auto materials=source.mesh_materials(object,mesh,pass);
    if(draws.size!=materials.size)throw std::logic_error("Native model material table differs from its draws");
    // Check the complete slice before appending: a rejected mapping cannot
    // leave half a mesh in an otherwise valid submission.
    for(std::size_t k=0;k<materials.size;++k){
        if(!material_instances.data||materials.data[k]>=material_instances.size)throw std::out_of_range("Native model material-instance map is incomplete");
        require_index(material_instances.data[materials.data[k]],output.instances.size());
    }
    if(draws.size>typed::NoIndex-output.draws.size())throw std::length_error("Native model draw table is too large");
    const auto required=output.draws.size()+draws.size;
    if(output.draws.capacity()<required){const auto capacity=output.draws.capacity();
        output.draws.reserve(std::max(required,capacity>typed::NoIndex/2u?std::size_t(typed::NoIndex):std::max(std::size_t(16u),capacity*2u)));}
    for(std::size_t k=0;k<draws.size;++k){auto draw=draws.data[k];draw.instance=material_instances.data[materials.data[k]];output.draws.push_back(draw);}
}
std::shared_ptr<const typed::ModelSubmission> NativeModelSubmission::close(typed::ModelOrigin origin,
        std::shared_ptr<const typed::ModelDrawLayout> reused,bool retain_commands){
    auto& output=writable();
    if(reused){
        if(!output.draws.empty())throw std::logic_error("Native draw layout cannot replace submitted commands");
        output.draw_layout=std::move(reused);
    }else if(retain_commands&&!output.draws.empty()){
        // The optional storage must not turn a successful ordinary packet into an allocation failure.
        try{output.draw_layout=std::make_shared<const typed::ModelDrawLayout>(std::move(output.draws));}
        catch(const std::bad_alloc&){}
    }
    if(origin.replay_sample&&output.draw_commands().size()==1u)output.origin=origin;
    return std::move(batch_);
}
typed::SubmitResult NativeModelSubmission::submit(typed::Frame& frame){return frame.submit_models(close());}
}
