#include "render/native_model_asset.hpp"
#include "render/pmt_texture_source.hpp"
#include "render/typed_policy.hpp"
#include "enhancements/arcade_models.hpp"
#include "platform/pc_pmt_records.hpp"
#include "platform/pc_dds_alpha_floor.hpp"
#include "render/native_world_alpha.hpp"
#include "system/dev_hooks.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <unordered_map>

namespace outrun::render {
NativeModelPreparationProfile::Scope::Scope(NativeModelPreparationProfile* profile, Stage stage) noexcept
    : sample_(profile ? &profile->stages[stage] : nullptr), start_(sample_ ? Clock::now() : Clock::time_point{}) {}

NativeModelPreparationProfile::Scope::~Scope(){
    if(!sample_)return;
    const auto elapsed=Clock::now()-start_;
    sample_->total+=elapsed;
    sample_->peak=std::max(sample_->peak,elapsed);
    ++sample_->calls;
}

namespace {
using Preparation=NativeModelPreparationProfile;

// Every material input consumed by native_model_colour_parameters, including
// the three descriptor choices that change the per-pass colour policy.
std::array<std::uint32_t,43> colour_inputs(const typed::MaterialDesc& material){
    std::array<std::uint32_t,43> key;
    static_assert(sizeof(typed::MaterialColours)==18u*sizeof(std::uint32_t));
    static_assert(sizeof(typed::Vector)==4u*sizeof(std::uint32_t));
    std::memcpy(key.data(),&material.colours,sizeof(material.colours));
    for(unsigned layer=0;layer<3u;++layer){
        std::memcpy(key.data()+18u+layer*8u,material.layers[layer].constant_a.data(),sizeof(typed::Vector));
        std::memcpy(key.data()+22u+layer*8u,material.layers[layer].constant_b.data(),sizeof(typed::Vector));
    }
    const auto& variant=material.variant;
    key.back()=unsigned(material.model_function.pixel.fixed_function!=0u)|
        (unsigned(variant.arcade_lighting&&!variant.legacy_colour_bytes)<<1u)|
        (unsigned(variant.scaled_specular_lighting)<<2u);
    return key;
}

bool same_layout(const typed::VertexLayout& a,const typed::VertexLayout& b){
    if(a.count!=b.count||a.strides!=b.strides)return false;
    for(unsigned k=0;k<a.count;++k){const auto& x=a.elements[k];const auto& y=b.elements[k];
        if(x.semantic!=y.semantic||x.component!=y.component||x.stream!=y.stream||x.semantic_index!=y.semantic_index||
            x.components!=y.components||x.offset!=y.offset)return false;
    }
    return true;
}
typed::MeshHandle create_model_mesh(typed::Resources& resources,const NativeMeshSource& source,
        const MeshSourceGroup& group,const typed::VertexLayout& layout){
    std::vector<typed::View<std::uint8_t>> frames;
    frames.reserve(group.vertex_frames.size());
    for(const auto range:group.vertex_frames){
        const auto data=source.bytes(range);
        frames.push_back({data.data,data.size});
    }
    const auto indices=source.bytes(group.indices);
    return resources.create_mesh({{frames.data(),frames.size()},{indices.data,indices.size},layout});
}

struct PmtTextures {
    typed::Resources& resources;
    std::shared_ptr<const void> pass_lease;
    std::vector<NativeMaterialTexture> slots;
    std::vector<bool> borrowed;
    std::vector<std::shared_ptr<const void>> shared;

    ~PmtTextures(){
        for(std::size_t k=0;k<slots.size();++k){
            const auto& slot=slots[k];
            if(k<borrowed.size()&&borrowed[k])continue;
            if(!slot.texture.valid()) continue;
            try{ resources.release(slot.texture); }
            catch(...){ std::fprintf(stderr, "[native model] texture release failed\n"); }
        }
    }
};

typed::TextureFormat upload_format(TextureImage::Format format){
    switch(format){
    case TextureImage::Format::rgba8:return typed::TextureFormat::Rgba8;
    case TextureImage::Format::bc1:return typed::TextureFormat::Bc1;
    case TextureImage::Format::bc2:return typed::TextureFormat::Bc2;
    case TextureImage::Format::bc3:return typed::TextureFormat::Bc3;
    default: throw std::invalid_argument("Unsupported PMT native texture format");
    }
}

std::uint32_t upload_row(TextureImage::Format format,std::uint32_t width){
    return format==TextureImage::Format::rgba8?width*4u:
        ((width+3u)/4u)*(format==TextureImage::Format::bc1?8u:16u);
}

NativeMaterialTexture upload(typed::Resources& resources,const typed::TextureDesc& descriptor){
    const auto texture=resources.create_texture(descriptor);
    if(!texture.valid())throw std::runtime_error("Native texture allocation or upload was rejected");
    NativeMaterialTexture result{texture,descriptor.width,descriptor.height,descriptor.faces};
#if OR2_GAMEPLAY_DIAGNOSTICS
    const bool need_floor=OR2_ENV_ON("OR2_TYPED_ORIGIN_ALPHA")||OR2_ENV_ON("OR2_TYPED_WORLD_OPAQUE_ALPHA");
#else
    constexpr bool need_floor=false;
#endif
    if((need_floor||native_sun_glow_elision_enabled())&&descriptor.data.size){
        using Format=platform::PcDdsTexture::Format;
        std::optional<Format> format;
        switch(descriptor.format){
        case typed::TextureFormat::Rgba8:case typed::TextureFormat::Bgra8:format=Format::rgba8;break;
        case typed::TextureFormat::Bc1:format=Format::bc1;break;
        case typed::TextureFormat::Bc2:format=Format::bc2;break;
        case typed::TextureFormat::Bc3:format=Format::bc3;break;
        default:break;
        }
        result.normalized_alpha=bool(format);
#if OR2_GAMEPLAY_DIAGNOSTICS
        if(format&&need_floor){
            auto alpha=std::uint8_t(255u);
            for(std::size_t level=0;level<descriptor.data.size&&alpha;++level){
                const auto bytes=descriptor.data.data[level].bytes;
                alpha=platform::pc_dds_level_alpha_floor(*format,bytes.data,bytes.size,alpha);
            }
            result.diagnostic_alpha_floor=alpha;
        }
#endif
    }
    return result;
}

NativeMaterialTexture upload(typed::Resources& resources,const TextureImage& image){
    std::vector<typed::TextureLevel> levels;
    levels.reserve(image.faces.size() * image.levels);
    for(unsigned face = 0; face < image.faces.size(); ++face){
        for(unsigned mip = 0; mip < image.levels; ++mip){
            const auto& level = image.faces[face].at(mip);
            levels.push_back({{level.data.data(),level.data.size()},level.width,level.height,
                upload_row(image.format,level.width),mip,face});
        }
    }
    return upload(resources,{upload_format(image.format),image.width,image.height,image.levels,
        image.cube?6u:1u,{levels.data(),levels.size()}});
}

NativeMaterialTexture upload_pmt_texture(typed::Resources& resources,const TextureDecodeRequest& request,
        unsigned slot,std::size_t* byte_count,unsigned* levels,Preparation* profile,std::size_t& borrowed_bytes,
        const PreparedPmtMip* prepared){
    TextureImage image;
    AuthoredBcTexture authored;
    const auto* ready=prepared?prepared->match(request):nullptr;
    if(!ready){
        const Preparation::Scope timing(profile,Preparation::TextureDecode);
        if(OR2_ENV_ON("OR2_TYPED_PMT_BORROW_BC_REFERENCE")||!view_authored_bc_texture(request,authored)){
            std::string error;
            if(!decode_texture_image(request,image,error))
                throw std::runtime_error("PMT texture "+std::to_string(slot)+": "+error);
        }
    }
    if(!authored.data.empty()){
        const Preparation::Scope timing(profile,Preparation::TextureUpload);
        std::vector<typed::TextureLevel> views;
        views.reserve(authored.data.size());
        std::size_t bytes=0;
        for(unsigned face=0;face<authored.faces;++face)for(unsigned mip=0;mip<authored.levels;++mip){
            const auto& level=authored.data[face*authored.levels+mip];
            views.push_back({{level.data,level.size},level.width,level.height,
                upload_row(authored.format,level.width),mip,face});
            bytes+=level.size;
        }
        auto texture=upload(resources,{upload_format(authored.format),authored.width,authored.height,
            authored.levels,authored.faces,{views.data(),views.size()}});
        if(byte_count)*byte_count+=bytes;
        if(levels)*levels=authored.levels;
        if(OR2_ENV_ON("OR2_TYPED_PMT_BORROW_BC_CENSUS"))borrowed_bytes=bytes;
        return texture;
    }
    const auto& decoded=ready?*ready:image;
    if(byte_count)for(const auto& face:decoded.faces)for(const auto& level:face)*byte_count+=level.data.size();
    if(levels)*levels=decoded.levels;
    const Preparation::Scope timing(profile,Preparation::TextureUpload);
    auto texture=upload(resources,decoded);
    const auto lowest=std::max(decoded.width,decoded.height)>>(decoded.levels-1u);
    texture.water_material_only=request.omit_generated_levels&&lowest>1u&&
        (!request.mip_levels||request.mip_levels>decoded.levels);
    return texture;
}
}

struct NativeModelTextureCache::Entry {
    typed::Resources& resources;
    std::weak_ptr<const NativeMeshSource> source;
    TextureDecodeRequest request;
    NativeMaterialTexture texture;
    std::size_t decoded_bytes{};
    unsigned levels{};
    explicit Entry(typed::Resources& owner):resources(owner){}
    ~Entry(){
        if(texture.texture.valid())try{resources.release(texture.texture);}
        catch(...){std::fprintf(stderr,"[native model] shared texture release failed\n");}
    }
};

class NativeModelTextureSet final {
    struct Slot {
        TextureDecodeRequest request;
        std::shared_ptr<const NativeModelTextureCache::Entry> lease;
        bool water_only{};
    };
    typed::Resources* resources_{};
    std::shared_ptr<const NativeMeshSource> source_;
    std::vector<Slot> slots_;
    unsigned texture_pack_generation_{};
    bool without_packs_{},arcade_textures_{},pc_car_lighting_{},water_mipmaps_{},keep_water_levels_{};
    friend class NativeModelAsset;
};

void NativeModelTextureCache::prune(){
    for(auto it=entries_.begin();it!=entries_.end();){
        const auto entry=it->second.lock();
        if(!entry||entry->source.expired())it=entries_.erase(it);
        else ++it;
    }
}

std::shared_ptr<const NativeModelTextureCache::Entry> NativeModelTextureCache::load(
        const std::shared_ptr<const NativeMeshSource>& source,const TextureDecodeRequest& request,unsigned slot,
        NativeModelPreparationProfile* profile,const PreparedPmtMip* prepared){
    const auto hash=enhancements::xxh32(request.data,request.size);
    const auto range=entries_.equal_range(hash);
    for(auto it=range.first;it!=range.second;++it){
        const auto entry=it->second.lock();
        if(!entry)continue;
        const auto owner=entry->source.lock();
        const auto& data=entry->request;
        if(!owner||data.size!=request.size||data.cube!=request.cube||data.mip_levels!=request.mip_levels||
            data.mip_filter!=request.mip_filter||data.omit_generated_levels!=request.omit_generated_levels||
            std::memcmp(data.data,request.data,request.size)!=0)continue;
        // Keep a valid comparison span while callers change which banks retain the GPU image.
        entry->source=source;
        entry->request=request;
        ++hits_;
        return entry;
    }
    auto entry=std::make_shared<Entry>(resources_);
    entry->source=source;
    entry->request=request;
    std::size_t borrowed_bytes=0;
    entry->texture=upload_pmt_texture(resources_,request,slot,&entry->decoded_bytes,&entry->levels,profile,borrowed_bytes,prepared);
    borrowed_bc_uploads_+=borrowed_bytes!=0;
    borrowed_bc_bytes_+=borrowed_bytes;
    ++uploads_;
    entries_.emplace(hash,entry);
    return entry;
}

NativeModelMeshSet::~NativeModelMeshSet(){
    for(auto& object:objects_)for(auto& entry:object)if(entry.mesh.valid())try{resources_.release(entry.mesh);}
        catch(...){std::fprintf(stderr,"[native model] prepared mesh release failed\n");}
}
typed::MeshHandle NativeModelMeshSet::matching_mesh(unsigned object,unsigned group,
        const typed::VertexLayout& layout)const noexcept{
    const auto& row=objects_[object];
    if(group>=row.size())return {};
    const auto& entry=row[group];
    return same_layout(entry.layout,layout)?entry.mesh:typed::MeshHandle{};
}
std::shared_ptr<const NativeModelMeshSet> NativeModelMeshSet::prepare(typed::Resources& resources,
        std::shared_ptr<const NativeMeshSource> source,typed::View<NativeModelObjectPolicy> objects,
        std::string& error)noexcept{
    try{
        if(!source||(objects.size&&(!objects.data||objects.size!=source->objects().size())))
            throw std::invalid_argument("Prepared model meshes have no matching source and object policy");
        auto result=std::shared_ptr<NativeModelMeshSet>(new NativeModelMeshSet(resources,std::move(source)));
        result->objects_.resize(result->source_->objects().size());
        for(unsigned oi=0;oi<result->objects_.size();++oi){
            const auto object_policy=objects.size?objects.data[oi]:NativeModelObjectPolicy{};
            if(!object_policy.selected)continue;
            const auto& object=result->source_->objects()[oi];
            auto& row=result->objects_[oi];
            row.resize(object.groups.size());
            for(const auto& primitive:object.primitives){
                if(!primitive.referenced||(primitive.passes[0].empty()&&primitive.passes[1].empty()))continue;
                auto& entry=row.at(primitive.group);
                if(entry.mesh.valid())continue;
                entry.layout=native_model_vertex_layout(*result->source_,oi,primitive.group,
                    object_policy.override_vertex_kind,object_policy.vertex_kind,object_policy.shader_group_type);
                entry.mesh=create_model_mesh(resources,*result->source_,object.groups[primitive.group],entry.layout);
                if(!entry.mesh.valid())throw std::runtime_error("Prepared native model mesh resource creation failed");
                ++result->count_;
            }
        }
        error.clear();
        return result;
    }catch(const std::exception& failure){try{error=failure.what();}catch(...){}}
    catch(...){try{error="Prepared native model mesh creation failed";}catch(...){}}
    return {};
}

NativeModelAsset::~NativeModelAsset(){
    for(auto it=materials_.rbegin();it!=materials_.rend();++it){
        if(it->borrowed_from_geometry_owner)continue;
        try{resources_->release(it->handle);}
        catch(...){std::fprintf(stderr,"[native model] material release failed\n");}
    }
    for(auto it=meshes_.rbegin();it!=meshes_.rend();++it)try{resources_->release(*it);}
        catch(...){std::fprintf(stderr,"[native model] mesh release failed\n");}
}
std::shared_ptr<const NativeModelAsset> NativeModelAsset::create(typed::Resources& resources,
        std::shared_ptr<const NativeMeshSource> source,typed::View<NativeMaterialTexture> textures,
        std::shared_ptr<const void> texture_lease,const NativeModelAssetPolicy& policy,std::string& error)noexcept{
    return create_publication(resources,std::move(source),textures,std::move(texture_lease),policy,{},error);
}
std::shared_ptr<const NativeModelAsset> NativeModelAsset::rebind_materials(std::shared_ptr<const NativeModelAsset> asset,
        const std::array<NativeMaterialPolicy,2>& passes,std::string& error,Preparation* profile,
        unsigned reuse_root_passes)noexcept{
    if(!asset){try{error="Native material variant has no asset";}catch(...){}return {};}
    const auto root=asset->geometry_owner_?asset->geometry_owner_:asset;
    NativeModelAssetPolicy policy;
    policy.passes=passes;
    policy.objects={root->object_policy_.data(),root->object_policy_.size()};
    policy.preparation_profile=profile;
    return create_publication(*root->resources_,root->source_,{root->textures_.data(),root->textures_.size()},
        root->texture_lease_,policy,root,error,reuse_root_passes);
}
struct NativeModelAsset::Assembly {
    typed::Resources& resources;
    typed::View<NativeMaterialTexture> textures;
    NativeModelAssetPolicy policy;
    std::shared_ptr<NativeModelAsset> output;
    std::vector<std::vector<NativeModelGroupBinding>> bindings;
    const bool share_colour_records=typed::native_renderer_required&&!OR2_ENV_ON("OR2_TYPED_COLOUR_RECORDS_REFERENCE");
    std::array<std::unordered_multimap<std::uint32_t,std::uint32_t>,2> colour_exemplars;
    const unsigned reuse_root_passes;

    void find_colour_exemplar(NativePreparedMaterial& material,unsigned pass,std::uint32_t index){
        const auto key=colour_inputs(material.descriptor);
        const auto hash=enhancements::xxh32(reinterpret_cast<const std::uint8_t*>(key.data()),sizeof(key));
        auto& exemplars=colour_exemplars[pass];
        const auto range=exemplars.equal_range(hash);
        for(auto it=range.first;it!=range.second;++it){
            if(colour_inputs(output->materials_[it->second].descriptor)!=key)continue;
            material.colour_exemplar=it->second;
            return;
        }
        exemplars.emplace(hash,index);
    }

    Assembly(typed::Resources& device,std::shared_ptr<const NativeMeshSource> source,
             typed::View<NativeMaterialTexture> images,std::shared_ptr<const void> texture_lease,
             const NativeModelAssetPolicy& request,std::shared_ptr<const NativeModelAsset> geometry_owner={},
             unsigned reusable_passes=0u)
        :resources(device),textures(images),policy(request),reuse_root_passes(reusable_passes){
        if(!source)throw std::invalid_argument("Native model asset has no source owner");
        if((textures.size&&!textures.data)||!texture_lease)throw std::invalid_argument("Native model asset has no native texture publication lease");
        if(policy.objects.size&&(!policy.objects.data||policy.objects.size!=source->objects().size()))
            throw std::invalid_argument("Native model object policy differs from source");
        output=std::shared_ptr<NativeModelAsset>(new NativeModelAsset(resources));
        output->source_=std::move(source);output->texture_lease_=std::move(texture_lease);
        output->geometry_owner_=std::move(geometry_owner);
        if(!output->geometry_owner_){
            if(request.prepared_meshes && &request.prepared_meshes->resources_==&resources &&
               request.prepared_meshes->source_==output->source_)
                output->prepared_meshes_=request.prepared_meshes;
            if(textures.size)output->textures_.assign(textures.data,textures.data+textures.size);
            if(policy.objects.size)output->object_policy_.assign(policy.objects.data,policy.objects.data+policy.objects.size);
        }
        output->objects_.resize(output->source_->objects().size());
        bindings.resize(output->objects_.size());
    }

    void prepare_object(unsigned oi,Preparation* profile){
        if(policy.objects.size&&!policy.objects.data[oi].selected)return;
        const auto& object=output->source_->objects()[oi];auto& destination=output->objects_[oi];
        const auto* existing=output->geometry_owner_.get();
        destination.resize(object.groups.size());bindings[oi].resize(object.groups.size());
        // Discover only source-referenced (group, material, pass) pairs.
        // Dense integer maps are small; descriptors/resources exist only
        // for used entries, not every theoretical group/material product.
        for(const auto& primitive:object.primitives)if(primitive.referenced)
            for(unsigned pass=0;pass<2u;++pass)for(const auto& draw:primitive.passes[pass]){
                auto& group=destination.at(primitive.group);auto& selected=group.materials[pass];
                if(selected.empty())selected.assign(object.material_count,typed::NoIndex);
                selected.at(draw.material)=0u;
            }
        for(unsigned gi=0;gi<destination.size();++gi){auto& group=destination[gi];const auto& raw=object.groups[gi];
            bool layout_known=false;typed::VertexLayout layout;
            const auto set_layout=[&](const typed::VertexLayout& proposed){
                if(layout_known&&!same_layout(layout,proposed))
                    throw std::invalid_argument("Native group material functions require incompatible vertex layouts");
                layout=proposed;layout_known=true;
            };
#if OR2_GAMEPLAY_DIAGNOSTICS
            std::optional<bool> bounded_alpha_inputs;
#endif
            std::optional<bool> sun_alpha_inputs;
            for(unsigned pass=0;pass<2u;++pass){auto& native=bindings[oi][gi].materials[pass];
                if(group.materials[pass].empty())continue;native.resize(object.material_count);
                const bool reuse_materials=existing&&(reuse_root_passes&(1u<<pass));
                auto material_policy=policy.passes[pass];
                if(policy.objects.size&&policy.objects.data[oi].override_vertex_kind){
                    const auto& object_policy=policy.objects.data[oi];
                    material_policy.override_vertex_kind=true;
                    material_policy.vertex_kind=object_policy.vertex_kind;
                    material_policy.shader_group_type=object_policy.shader_group_type;
                }
                for(unsigned mi=0;mi<object.material_count;++mi){auto& index=group.materials[pass][mi];if(index==typed::NoIndex)continue;
                    if(output->materials_.size()>=typed::NoIndex)throw std::length_error("Native model material table is too large");
                    index=std::uint32_t(output->materials_.size());
                    if(reuse_materials){
                        auto record=existing->material(oi,gi,mi,pass);
                        set_layout(record.descriptor.layout);
                        record.borrowed_from_geometry_owner=true;
                        record.colour_exemplar=typed::NoIndex;
                        if(share_colour_records)find_colour_exemplar(record,pass,index);
                        native[mi]=record.handle;
                        output->materials_.push_back(std::move(record));
                        if(profile)++profile->reused_materials;
                        continue;
                    }
                    typed::MaterialDesc descriptor;
                    platform::pmt_records::PmtMaterial source_material;
                    {
                        const Preparation::Scope timing(profile,Preparation::MaterialDescription);
                        std::string failure;
                        if(!native_model_material(*output->source_,oi,gi,mi,textures,material_policy,descriptor,failure))
                            throw std::runtime_error("Native model material "+std::to_string(oi)+"/"+std::to_string(gi)+"/"+std::to_string(mi)+": "+failure);
                        const auto bytes=output->source_->material(oi,mi,material_policy.pc_car_lighting);
                        std::memcpy(&source_material,bytes.data,sizeof(source_material));
                        descriptor.reflection_colour_source=typed::ReflectionColourSource(
                            unsigned(typed::ReflectionColourSource::Pass0)+((source_material.flags>>27u)&3u));
                    }
                    set_layout(descriptor.layout);
                    const auto handle=[&]{
                        const Preparation::Scope timing(profile,Preparation::MaterialResource);
                        return resources.create_material(descriptor);
                    }();
                    if(!handle.valid())throw std::runtime_error("Native model material resource creation failed");
                    try{
                        NativePreparedMaterial record{handle,std::move(descriptor)};
                        if(OR2_ENV_ON("OR2_TYPED_SKIP_UNUSED_TEXCOORDS"))
                            record.needs_texture_coordinates=resources.material_reads_texture_coordinates(handle);
                        record.colour_index = source_material.colour_index;
                        record.hidden_foliage = raw.stride == 36u &&
                            source_material.unknown44[3] == enhancements::PcHiddenFoliageTag;
                        const auto mode = record.descriptor.model_function.pixel.fixed_function;
                        if(mode==5u) record.texture_matrices[1] = NativePreparedMaterial::TextureMatrix::Environment;
                        for(unsigned stage=0;stage<(mode==4u?2u:3u);++stage){
                            record.texture_slots[stage] = source_material.layer[stage].texture;
                            if(record.texture_slots[stage]==typed::NoIndex) continue;
                            const auto flags = source_material.layer[stage].flags;
                            if(flags&0x8au) record.texture_matrices[stage] = NativePreparedMaterial::TextureMatrix::Environment;
                            else if(flags&4u) record.texture_matrices[stage] = NativePreparedMaterial::TextureMatrix::Projected;
                        }
                        if(mode==5u) record.texture_slots[3] = source_material.environment_texture;
                        if(share_colour_records)find_colour_exemplar(record,pass,index);
#if OR2_GAMEPLAY_DIAGNOSTICS
                        if(!pass&&OR2_ENV_ON("OR2_TYPED_WORLD_OPAQUE_ALPHA")){
                            const auto slot=record.texture_slots[0];
                            const auto& r=record.descriptor.raster;
                            const auto& sampler=record.descriptor.samplers[0];
                            using namespace typed;
                            if(r.alpha_test&&r.alpha_comparison==Compare::GreaterEqual&&
                               r.alpha_reference_source==AlphaReferenceSource::GlowExposure&&
                               r.depth_test&&r.depth_write&&r.fill==Fill::Solid&&!r.blend&&!r.stencil&&r.depth_bias==0.f&&
                               sampler.u!=Address::ClampBorder&&sampler.v!=Address::ClampBorder&&slot<textures.size&&
                               native_world_alpha_program(authored_program_key(record.descriptor))){
                                const auto& texture=textures.data[slot];
                                const auto bound=record.descriptor.textures[0];
                                if(bound.valid()&&texture.faces==1u&&texture.texture.slot==bound.slot&&
                                   texture.texture.generation==bound.generation&&texture.diagnostic_alpha_floor==255u){
                                    if(!bounded_alpha_inputs)
                                        bounded_alpha_inputs=native_world_alpha_inputs_bounded(*output->source_,raw,layout);
                                    record.opaque_alpha_candidate=*bounded_alpha_inputs;
                                }
                            }
                        }
#endif
                        if(pass&&oi==8u&&native_sun_glow_elision_enabled()){
                            using namespace typed;
                            const auto& raster=record.descriptor.raster;
                            const auto slot=record.texture_slots[0];
                            const auto& sampler=record.descriptor.samplers[0];
                            if(raster.alpha_test&&raster.alpha_comparison==Compare::GreaterEqual&&
                               raster.alpha_reference_source==AlphaReferenceSource::Fixed&&raster.alpha_reference==4u&&
                               raster.blend&&raster.source_blend==BlendFactor::SourceAlpha&&
                               raster.destination_blend==BlendFactor::One&&raster.colour_write==7u&&!raster.stencil&&
                               !raster.depth_test&&!raster.depth_write&&raster.fill==Fill::Solid&&
                               sampler.u!=Address::ClampBorder&&sampler.v!=Address::ClampBorder&&slot<textures.size&&
                               native_sun_glow_program(authored_program_key(record.descriptor))){
                                const auto& texture=textures.data[slot];
                                const auto bound=record.descriptor.textures[0];
                                if(bound.valid()&&texture.faces==1u&&texture.texture.slot==bound.slot&&
                                   texture.texture.generation==bound.generation&&texture.normalized_alpha){
                                    if(!sun_alpha_inputs)
                                        sun_alpha_inputs=native_world_alpha_inputs_bounded(*output->source_,raw,layout,true);
                                    record.sun_alpha_candidate=*sun_alpha_inputs;
                                }
                            }
                        }
                        output->materials_.push_back(std::move(record));
                    }catch(...){resources.release(handle);throw;}
                    native[mi]=handle;
                }
            }
            if(!layout_known)continue;
            if(existing){
                const auto& original=existing->objects_.at(oi).at(gi);
                const NativePreparedMaterial* exemplar=nullptr;
                for(const auto& phase:original.materials){
                    const auto found=std::find_if(phase.begin(),phase.end(),[](auto index){return index!=typed::NoIndex;});
                    if(found!=phase.end()){
                        exemplar=&existing->materials_.at(*found);
                        break;
                    }
                }
                if(!exemplar||!original.mesh.valid()||!same_layout(layout,exemplar->descriptor.layout))
                    throw std::invalid_argument("Native material variant requires a different mesh layout");
                group.mesh=bindings[oi][gi].mesh=original.mesh;
                continue;
            }
            if(output->prepared_meshes_){
                const auto mesh=output->prepared_meshes_->matching_mesh(oi,gi,layout);
                if(mesh.valid()){
                    group.mesh=bindings[oi][gi].mesh=mesh;
                    ++output->prepared_mesh_count_;
                    continue;
                }
            }
            const auto handle=[&]{
                const Preparation::Scope timing(profile,Preparation::MeshResource);
                return create_model_mesh(resources,*output->source_,raw,layout);
            }();
            if(!handle.valid())throw std::runtime_error("Native model mesh resource creation failed");
            try{output->meshes_.push_back(handle);}catch(...){resources.release(handle);throw;}
            group.mesh=bindings[oi][gi].mesh=handle;
        }
    }

    std::vector<bool> sorted_object_policy()const{
        std::vector<bool> sorted_objects;
        if(!output->geometry_owner_&&policy.objects.size){
            sorted_objects.resize(policy.objects.size);
            for(unsigned k=0;k<policy.objects.size;++k)
                sorted_objects[k]=policy.objects.data[k].prepare_sorted_alpha;
        }
        return sorted_objects;
    }

    std::shared_ptr<const NativeModelAsset> finish(std::string& error,Preparation* profile){
        const Preparation::Scope timing(profile,Preparation::DrawBindings);
        if(output->geometry_owner_)output->bindings_=output->geometry_owner_->bindings().rebind_materials(bindings,error);
        else output->bindings_=NativeModelBindings::prepare(output->source_,bindings,policy.geometry,error,sorted_object_policy());
        if(!output->bindings_)return {};
        error.clear();return output;
    }
};

std::shared_ptr<const NativeModelAsset> NativeModelAsset::create_publication(typed::Resources& resources,
        std::shared_ptr<const NativeMeshSource> source,typed::View<NativeMaterialTexture> textures,
        std::shared_ptr<const void> texture_lease,const NativeModelAssetPolicy& policy,
        std::shared_ptr<const NativeModelAsset> geometry_owner,std::string& error,unsigned reuse_root_passes)noexcept{
    try{
        Assembly assembly(resources,std::move(source),textures,std::move(texture_lease),policy,
            std::move(geometry_owner),reuse_root_passes);
        for(unsigned object=0;object<assembly.bindings.size();++object)
            assembly.prepare_object(object,policy.preparation_profile);
        return assembly.finish(error,policy.preparation_profile);
    }catch(const std::exception& failure){try{error=failure.what();}catch(...){}return {};}
    catch(...){try{error="Native model asset publication failed";}catch(...){}return {};}
}

struct NativeModelAsset::PmtBuild::Impl {
    enum class TextureUse : std::uint8_t { Unused, WaterReflection, General };
    typed::Resources& resources;
    std::shared_ptr<const NativeMeshSource> source;
    NativeModelAssetPolicy policy;
    bool water_mipmaps;
    PmtTextureBankSource bank;
    std::shared_ptr<PmtTextures> textures;
    std::vector<TextureUse> use;
    std::vector<bool> water_bump_slots;
    std::vector<NativeModelObjectPolicy> objects;
    std::vector<std::shared_ptr<const PreparedPmtMip>> prepared_mips;
    NativeModelTextureCache* cache{};
    bool keep_water_levels{},count_water_levels{},share_textures{};
    bool reuse_selection{};
    unsigned next_slot{},next_object{};
    std::unique_ptr<Assembly> assembly;
    std::optional<NativeModelBindings::Builder> draw_bindings;
    std::shared_ptr<const NativeModelAsset> asset;
    Result result{Result::Pending};

    Impl(typed::Resources& device,std::shared_ptr<const NativeMeshSource> mesh,const NativeModelAssetPolicy& request,
         bool water,std::shared_ptr<const void> pass_texture_lease)
        :resources(device),source(std::move(mesh)),policy(request),water_mipmaps(water){
        auto* const profile=policy.preparation_profile;
        if(!source) throw std::invalid_argument("Native model asset has no PMT source");
        if(policy.objects.size && (!policy.objects.data || policy.objects.size != source->objects().size()))
            throw std::invalid_argument("Native model object policy differs from source");
        bank = PmtTextureBankSource::from_mesh(*source);
        if(bank.count() && bank.records + std::uint64_t(bank.count()) * 0x14u > bank.system.size)
            throw std::out_of_range("PMT texture table exceeds system section");
        bank.pc_car_lighting = policy.passes[0].pc_car_lighting;
        if(bank.pc_car_lighting != policy.passes[1].pc_car_lighting)
            throw std::invalid_argument("PMT passes disagree on bank car lighting");

        textures = std::shared_ptr<PmtTextures>(new PmtTextures{resources, std::move(pass_texture_lease), {}});
        textures->slots.resize(bank.count());
        use.resize(bank.count());
        const auto mark = [&](std::uint32_t slot, TextureUse kind = TextureUse::General){
            if(slot == typed::NoIndex) return;
            if(slot >= use.size()) throw std::out_of_range("Model uses a texture outside its PMT bank");
            use[slot] = std::max(use[slot], kind);
        };
        if(policy.extra_texture_slots.size&&!policy.extra_texture_slots.data)
            throw std::invalid_argument("Native texture request has no slot list");
        for(std::size_t k=0;k<policy.extra_texture_slots.size;++k)
            mark(policy.extra_texture_slots.data[k]);
        if(policy.texture_overrides.size&&(!policy.texture_overrides.data||!textures->pass_lease))
            throw std::invalid_argument("Native texture substitutions require a retained owner");
        if(policy.texture_overrides.size)textures->borrowed.resize(bank.count());
        for(std::size_t k=0;k<policy.texture_overrides.size;++k){
            const auto& override=policy.texture_overrides.data[k];
            if(override.slot>=use.size()||!override.texture.texture.valid()||textures->borrowed[override.slot])
                throw std::invalid_argument("Invalid or repeated native texture substitution");
            textures->borrowed[override.slot]=true;
            textures->slots[override.slot]=override.texture;
        }
        {
            const Preparation::Scope timing(profile,Preparation::TextureUse);
            for(unsigned object = 0; object < source->objects().size(); ++object){
                if(policy.objects.size && !policy.objects.data[object].selected) continue;
                const auto& owner = source->objects()[object];
                std::vector<bool> materials(owner.material_count);
                for(const auto& primitive : owner.primitives){
                    if(!primitive.referenced) continue;
                    for(const auto& pass : primitive.passes)
                        for(const auto& draw : pass) materials.at(draw.material) = true;
                }
                for(unsigned index = 0; index < materials.size(); ++index){
                    if(!materials[index]) continue;
                    const auto bytes = source->material(object, index, bank.pc_car_lighting);
                    platform::pmt_records::PmtMaterial material;
                    std::memcpy(&material, bytes.data, sizeof(material));
                    for(const auto& layer : material.layer) mark(layer.texture);
                    if(((material.flags >> 19u) & 15u) == 5u) mark(material.environment_texture, TextureUse::WaterReflection);
                }
            }
        }

        keep_water_levels=OR2_ENV_ON("OR2_TYPED_WATER_MIPS_REFERENCE")||
            OR2_ENV_ON("OR2_TYPED_WATER_CUBE_REFERENCE")||OR2_ENV_ON("OR2_TYPED_COLOUR_TEXTURE_REFERENCE");
        count_water_levels=OR2_ENV_ON("OR2_TYPED_WATER_MIP_CENSUS");
        cache=policy.texture_cache;
        if(cache && &cache->resources_!=&resources)throw std::invalid_argument("Native texture cache uses a different renderer");
        share_textures=cache&&OR2_ENV_ON("OR2_TYPED_SHARE_NATIVE_PMT_TEXTURES");
        if(share_textures){
            cache->prune();
            textures->borrowed.resize(bank.count());
        }
        if(policy.prepared_textures){
            const auto& prepared=*policy.prepared_textures;
            if(prepared.resources_!=&resources||prepared.source_!=source)policy.prepared_textures.reset();
            else textures->borrowed.resize(bank.count());
        }
        if(!use.empty() && use[0]==TextureUse::Unused) enhancements::texture_packs_use_launch_folder();
        if(policy.objects.size)objects.assign(policy.objects.data,policy.objects.data+policy.objects.size);
        policy.objects={objects.data(),objects.size()};
        if(policy.prepared_mips.size){
            if(!policy.prepared_mips.data)throw std::invalid_argument("Native PMT has no retained mip list");
            prepared_mips.assign(policy.prepared_mips.data,policy.prepared_mips.data+policy.prepared_mips.size);
        }
        policy.prepared_mips={};
        policy.extra_texture_slots={};
        policy.texture_overrides={};
        policy.preparation_profile=nullptr;
    }

    void refresh_texture_selection(){
        const auto* prepared=policy.prepared_textures.get();
        if(!prepared||!prepared->without_packs_)return;
        enhancements::texture_packs_use_launch_folder();
        reuse_selection=!enhancements::texture_packs_file_count()&&
            prepared->texture_pack_generation_==enhancements::texture_packs_generation()&&
            prepared->arcade_textures_==enhancements::texture_packs_arcade_chosen()&&
            prepared->pc_car_lighting_==bank.pc_car_lighting&&prepared->water_mipmaps_==water_mipmaps&&
            prepared->keep_water_levels_==keep_water_levels;
    }

    PmtTextureSelection select_texture(unsigned slot,Preparation* profile){
        const Preparation::Scope timing(profile,Preparation::TextureSelection);
        return select_pmt_texture(bank,slot,water_mipmaps,
            OR2_ENV_ON("OR2_TYPED_WATER_SLOTS_REFERENCE")?nullptr:&water_bump_slots);
    }
    TextureDecodeRequest request_for(unsigned slot,const PmtTextureSelection& selected)const{
        auto request=selected.decode_request();
        request.omit_generated_levels=request.cube&&use[slot]==TextureUse::WaterReflection&&!keep_water_levels;
        return request;
    }
    std::shared_ptr<const PreparedPmtMip> take_mip(unsigned slot){
        const auto retained=std::find_if(prepared_mips.begin(),prepared_mips.end(),[slot](const auto& item){
            return item&&item->slot()==slot;
        });
        return retained==prepared_mips.end()?nullptr:std::move(*retained);
    }
    void reuse_texture(unsigned slot,const NativeModelTextureSet::Slot& early,Preparation* profile){
        textures->shared.push_back(early.lease);
        textures->borrowed[slot]=true;
        textures->slots[slot]=early.lease->texture;
        if(profile)++profile->reused_texture_slots;
    }
    void prepare_texture(unsigned slot,Preparation* profile){
        const auto* early=policy.prepared_textures?&policy.prepared_textures->slots_.at(slot):nullptr;
        if(early&&early->lease&&reuse_selection&&early->water_only==(use[slot]==TextureUse::WaterReflection)){
            reuse_texture(slot,*early,profile);
            return;
        }
        const auto selected=select_texture(slot,profile);
        const auto request=request_for(slot,selected);
        const auto prepared=take_mip(slot);
        if(early&&early->lease&&!selected.replacement){
            const auto& saved=early->request;
            // The source is the same immutable archive. Equal spans refer
            // to the exact DDS bytes, including any authored PC alternative.
            if(saved.data==request.data&&saved.size==request.size&&saved.cube==request.cube&&
               saved.mip_levels==request.mip_levels&&saved.mip_filter==request.mip_filter&&
               saved.omit_generated_levels==request.omit_generated_levels){
                reuse_texture(slot,*early,profile);
                return;
            }
        }
        const bool water_cube=request.cube&&use[slot]==TextureUse::WaterReflection;
        std::size_t bytes=0;
        unsigned levels=0;
        if(share_textures&&!selected.replacement&&request.data&&request.size){
            const auto lease=cache->load(source,request,slot,profile,prepared.get());
            textures->shared.push_back(lease);
            textures->borrowed[slot]=true;
            textures->slots[slot]=lease->texture;
            bytes=lease->decoded_bytes;
            levels=lease->levels;
        }else{
            std::size_t borrowed_bytes=0;
            textures->slots[slot]=upload_pmt_texture(resources,request,slot,count_water_levels&&water_cube?&bytes:nullptr,
                &levels,profile,borrowed_bytes,prepared.get());
            if(cache){
                ++cache->uploads_;
                cache->borrowed_bc_uploads_+=borrowed_bytes!=0;
                cache->borrowed_bc_bytes_+=borrowed_bytes;
            }
        }
        if(prepared&&OR2_ENV_ON("OR2_TYPED_PMT_MIP_REUSE_CENSUS"))
            std::fprintf(stderr,"[typed pmt prepared mip] checked resource=%u slot=%u match=%u\n",
                policy.passes[0].resource,slot,unsigned(prepared->match(request)!=nullptr));
        if(count_water_levels&&water_cube){
            std::fprintf(stderr,"[typed water mip] bank=%u slot=%u levels=%u bytes=%zu\n",
                policy.passes[0].resource,slot,levels,bytes);
        }
    }

    void discard_partial(){
        draw_bindings.reset();
        assembly.reset();
        prepared_mips.clear();
        textures.reset();
        source.reset();
    }
};

std::shared_ptr<const NativeModelTextureSet> NativeModelAsset::prepare_pmt_textures(NativeModelTextureCache& cache,
        std::shared_ptr<const NativeMeshSource> source,const NativeModelAssetPolicy& policy,
        bool water_mipmaps,std::string& error)noexcept{
    try{
        PmtBuild::Impl plan(cache.resources_,std::move(source),policy,water_mipmaps,{});
        auto result=std::make_shared<NativeModelTextureSet>();
        result->resources_=&plan.resources;
        result->source_=plan.source;
        result->slots_.resize(plan.use.size());
        enhancements::texture_packs_use_launch_folder();
        result->texture_pack_generation_=enhancements::texture_packs_generation();
        result->without_packs_=!enhancements::texture_packs_file_count();
        result->arcade_textures_=enhancements::texture_packs_arcade_chosen();
        result->pc_car_lighting_=plan.bank.pc_car_lighting;
        result->water_mipmaps_=water_mipmaps;
        result->keep_water_levels_=plan.keep_water_levels;
        cache.prune();
        auto* profile=policy.preparation_profile;
        for(unsigned slot=0;slot<plan.use.size();++slot){
            if(plan.use[slot]==PmtBuild::Impl::TextureUse::Unused)continue;
            const auto selected=plan.select_texture(slot,profile);
            if(selected.replacement)continue;
            const auto request=plan.request_for(slot,selected);
            const auto mip=plan.take_mip(slot);
            result->slots_[slot]={request,cache.load(plan.source,request,slot,profile,mip.get()),
                plan.use[slot]==PmtBuild::Impl::TextureUse::WaterReflection};
            if(profile)++profile->prepared_texture_slots;
        }
        if(result->texture_pack_generation_!=enhancements::texture_packs_generation()||
           result->arcade_textures_!=enhancements::texture_packs_arcade_chosen())result->without_packs_=false;
        error.clear();
        return result;
    }catch(const std::exception& failure){try{error=failure.what();}catch(...){}}
    catch(...){try{error="Native PMT texture preparation failed";}catch(...){}}
    return {};
}

NativeModelAsset::PmtBuild::PmtBuild(std::unique_ptr<Impl> impl):impl_(std::move(impl)){}
NativeModelAsset::PmtBuild::~PmtBuild()=default;

NativeModelAsset::PmtBuild::Result NativeModelAsset::PmtBuild::step(
        Preparation::Clock::time_point deadline,std::string& error,Preparation* profile) noexcept{
    auto& job=*impl_;
    if(job.result!=Result::Pending)return job.result;
    error.clear();
    const bool bounded=deadline!=Preparation::Clock::time_point::max();
    bool did_work=false;
    const auto yield=[&]{return bounded&&did_work&&Preparation::Clock::now()>=deadline;};
    try{
        if(job.next_slot<job.use.size())job.refresh_texture_selection();
        while(job.next_slot<job.use.size()){
            const auto slot=job.next_slot;
            if(job.use[slot]==Impl::TextureUse::Unused||job.textures->slots[slot].texture.valid()){
                ++job.next_slot;
                continue;
            }
            if(yield())return Result::Pending;
            job.prepare_texture(slot,profile);
            ++job.next_slot;
            did_work=true;
        }
        if(yield())return Result::Pending;
        if(!job.assembly){
            const auto& slots=job.textures->slots;
            job.assembly=std::make_unique<Assembly>(job.resources,job.source,
                typed::View<NativeMaterialTexture>{slots.data(),slots.size()},job.textures,job.policy);
        }
        while(job.next_object<job.assembly->output->objects_.size()){
            if(yield())return Result::Pending;
            job.assembly->prepare_object(job.next_object++,profile);
            did_work=true;
        }
        if(yield())return Result::Pending;
        if(job.draw_bindings||(bounded&&!OR2_ENV_ON("OR2_TYPED_BINDINGS_ATOMIC_REFERENCE"))){
            const Preparation::Scope timing(profile,Preparation::DrawBindings);
            auto& assembly=*job.assembly;
            if(!job.draw_bindings){
                job.draw_bindings.emplace();
                if(!job.draw_bindings->start(assembly.output->source_,std::move(assembly.bindings),
                                              assembly.policy.geometry,assembly.sorted_object_policy(),error)){
                    job.discard_partial();
                    return job.result=Result::Failed;
                }
            }
            const auto budget=bounded?std::max(std::chrono::nanoseconds::zero(),
                std::chrono::duration_cast<std::chrono::nanoseconds>(deadline-Preparation::Clock::now())):
                std::chrono::nanoseconds::max();
            if(job.draw_bindings->advance(budget,error)){
                assembly.output->bindings_=job.draw_bindings->finish(error);
                if(assembly.output->bindings_)job.asset=assembly.output;
            }else if(job.draw_bindings->started())return Result::Pending;
        }else job.asset=job.assembly->finish(error,profile);
        job.result=job.asset?Result::Ready:Result::Failed;
        job.discard_partial();
        return job.result;
    }catch(const std::exception& failure){try{error=failure.what();}catch(...){} }
    catch(...){try{error="Native PMT texture publication failed";}catch(...){} }
    job.discard_partial();
    job.result=Result::Failed;
    return job.result;
}

std::shared_ptr<const NativeModelAsset> NativeModelAsset::PmtBuild::take_asset() noexcept{
    return std::move(impl_->asset);
}

std::unique_ptr<NativeModelAsset::PmtBuild> NativeModelAsset::begin_from_pmt(typed::Resources& resources,
        std::shared_ptr<const NativeMeshSource> source,const NativeModelAssetPolicy& policy,
        bool water_mipmaps,std::shared_ptr<const void> pass_texture_lease,std::string& error) noexcept{
    try{
        auto impl=std::make_unique<PmtBuild::Impl>(resources,std::move(source),policy,water_mipmaps,std::move(pass_texture_lease));
        auto job=std::unique_ptr<PmtBuild>(new PmtBuild(std::move(impl)));
        error.clear();
        return job;
    }catch(const std::exception& failure){try{error=failure.what();}catch(...){} }
    catch(...){try{error="Native PMT texture publication failed";}catch(...){} }
    return {};
}

std::shared_ptr<const NativeModelAsset> NativeModelAsset::create_from_pmt(typed::Resources& resources,
        std::shared_ptr<const NativeMeshSource> source,const NativeModelAssetPolicy& policy,
        bool water_mipmaps,std::shared_ptr<const void> pass_texture_lease,std::string& error) noexcept{
    auto job=begin_from_pmt(resources,std::move(source),policy,water_mipmaps,std::move(pass_texture_lease),error);
    if(!job||job->step(Preparation::Clock::time_point::max(),error,policy.preparation_profile)!=PmtBuild::Result::Ready)
        return {};
    return job->take_asset();
}
const NativePreparedMaterial& NativeModelAsset::material(unsigned object,unsigned group,unsigned material_index,unsigned pass)const{
    if(pass>1u)throw std::out_of_range("Native model pass outside asset");
    const auto index=objects_.at(object).at(group).materials[pass].at(material_index);
    if(index==typed::NoIndex)throw std::out_of_range("Native model material was not prepared");
    return materials_.at(index);
}
typed::MeshHandle NativeModelAsset::mesh(unsigned object,unsigned group)const{return objects_.at(object).at(group).mesh;}
typed::TextureHandle NativeModelAsset::texture(std::uint32_t slot) const noexcept {
    if(geometry_owner_)return geometry_owner_->texture(slot);
    if(slot>=textures_.size()||textures_[slot].water_material_only)return {};
    return textures_[slot].texture;
}
#if OR2_GAMEPLAY_DIAGNOSTICS
std::optional<std::uint8_t> NativeModelAsset::texture_alpha_floor(std::uint32_t slot) const noexcept{
    if(geometry_owner_)return geometry_owner_->texture_alpha_floor(slot);
    return slot<textures_.size()?textures_[slot].diagnostic_alpha_floor:std::nullopt;
}
#endif
}
