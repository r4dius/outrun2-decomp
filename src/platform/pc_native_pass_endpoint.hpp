#pragma once
// PRIVATE common semantic engine. Backend supplies native resource certification
// and emission; it never runs the legacy VM.
#include "platform/pc_native_pass.hpp"
#include "platform/pc_native_pass_diagnostics.hpp"
#include "platform/pc_pass_material_preview.hpp"
#include "platform/pc_pass_material_resolve.hpp"
#include "platform/pc_pass_material_prologue.hpp"
#include "platform/pc_native_pass_queue_boundary.hpp"
#include "platform/pc_native_pass_mesh_skeleton.hpp"
#include <cstdio>
#include <map>
#include <tuple>

namespace outrun::platform {
struct PcNativePassOwnerRecord {
    native_course_api::Owner owner;
    native_pass_api::OwnerKind kind{native_pass_api::OwnerKind::Geometry};
    std::shared_ptr<const PcNativeCourseBank> source;
    std::vector<native_course_api::SceneTexture> textures;
    std::vector<native_course_api::SceneMaterial> materials;
    std::vector<PcPassProgramDescriptor> descriptors;
    std::vector<PcPassProgramRef> prepared_of;
    PcNativePassSkeletons skeletons;
};
struct PcNativePassObjectWrites {
    bool world{},animation{};
    std::uint32_t light_vector_mask{},additional_matrix_mask{};
};
// Ephemeral output-owner view, valid only for the synchronous emit call. This
// is not a queued borrowed packet, setter list or a compatibility register image.
struct PcNativePassDrawView {
    native_course_api::Owner owner;
    std::uint32_t source_material{},prepared_material{};
    bool emit_geometry{};
    const PcNativeCourseDraw& geometry;
    const native_course_api::SceneMaterial& material;
    const native_course_api::SceneHistory& history;
    const PcPassMaterialState& material_state;
    const PcPassColourCarry& colours;
    const PcPassMaterialResult& material_writes;
    const PcNativePassObjectWrites& object_writes;
    const native_pass_api::PaletteCarry& palette;
    const native_pass_api::GeometryCarry& streams;
};
// Predicate-only preparation point. No world/light/colour-vector evaluation is
// repeated here; the reached program/raster/geometry is already computed by the
// existing preview. RendererOwnedGpuSetup certifies source only; Vulkan setup
// may run after acceptance on the ordinary renderer worker.
struct PcNativePassPreparedDrawView {
    native_course_api::Owner owner;
    std::uint32_t ordinal{},item_index{},primitive_index{},source_draw{},source_material{},prepared_material{};
    bool emit_geometry{};
    const native_pass_api::Begin& begin;
    const native_course_api::SceneInstance& instance;
    const PcNativeCourseDraw& geometry;
    const native_course_api::SceneMaterial& material;
    const PcPassResolvedMaterial& resolved;
    const PcPassMaterialPreview& prediction;
    const native_pass_api::GeometryCarry& streams;
    std::uint32_t colour_write{},alpha_reference{};
};

// Backend contract (actual renderer implementation remains backend-owned):
//   Lease; ResourceScope; capabilities(); publication_epoch();
//   register_owner(source,textures,materials,descriptors,Registration&,refs&);
//   register_catalog(descriptors,tokens,compatibility_shaders,Registration&,refs&); retire_owner(Owner);
//   retain_pass(journal,ownerRecords,priorResourceScope,Lease&,resourceScope&,
//               shared_ptr<const vector<PcPassPublishedProgram>>& catalog);
//   release(Lease&) noexcept; enter(Lease&,Begin const&);
//   emit(Lease&,PcNativePassDrawView const&); leave(Lease&);
//   submit(callback,payload)->bool noexcept; drain() may throw renderer errors.
// retain_pass is fallible pre-emission work. It validates every immutable source
// geometry/declaration/program, current dynamic texture and incoming/kept binding
// before acceptance and retains resources through GPU fences. The immutable
// ResourceScope owns live semantic program/texture bindings across pass completion
// and resource retirement. Catalog is prepublished/indexed, never compiled here.
// RendererOwnedGpuSetup may perform ordinary Context cache/allocation work on
// the existing renderer worker. A failure after acceptance is a renderer fault,
// never CPU replay. Other backends may retain allocation-free prepared emit.
// Production emit must not dispatch a generic D3D draw or swap a D3D state image.
template<class Backend>
class PcNativePassEndpoint {
    using A=native_pass_detail::Access;
    using R=native_course_api::Refusal;
    using Owner=native_course_api::Owner;
    using OwnerRecord=PcNativePassOwnerRecord;
    using Catalog=std::vector<PcPassPublishedProgram>;
    using ResourceScope=typename Backend::ResourceScope;
    using Key=std::tuple<std::uint64_t,std::uint32_t,std::uint32_t>;
    static Key key(Owner owner)noexcept{return {owner.device_namespace,owner.slot,owner.generation};}
public:
    struct Prediction {
        PcPassMaterialPreview material;
        native_pass_api::GeometryCarry geometry;
        std::uint32_t colour_write{},alpha_reference{};
        std::shared_ptr<const ResourceScope> resources;
    };
    struct ResolvedDraw {
        const PcNativeCourseDraw* geometry{};
        const native_course_api::SceneMaterial* material{};
        PcPassResolvedMaterial resolved;
        std::uint32_t source_material{},prepared_material{};
        bool emit_geometry{};
    };
    struct ItemPlan {
        const PcNativePassMeshPassSkeleton* skeleton{};
        native_pass_api::Span resolved;
    };
    using ResolvedMaterial=PcPassResolvedMaterial;
    struct Prepared {
        Prediction predicted;
        typename Backend::Lease native;
        std::vector<std::shared_ptr<const OwnerRecord>> owners;
        std::vector<ResolvedMaterial> resolved_materials;
        std::vector<ItemPlan> items;
        std::shared_ptr<const Catalog> catalog;
    };
    struct CompactCounts {
        std::uint64_t cold_meshes{},cold_refused_meshes{},cold_draws{},cold_unique_materials{};
        std::uint64_t prepared_passes{},prepared_items{},prepared_dips{},prepared_unique_materials{},
            resolved_bytes{},item_plan_bytes{},expanded_draw_bytes{},actual_source_steps{};
    };

private:
    Backend& backend_;
    std::map<Key,std::shared_ptr<const OwnerRecord>> owners_;
    Prediction completed_prediction_;
    native_pass_api::Terminal actual_;
    PcNativePassObjectWrites object_writes_;
    PcPassMaterialWrites pending_source_;
    const native_pass_api::Begin* begin_{};
    std::uint64_t actual_scope_{},record_epoch_{};
    PcWorldInverseCache inverse_;
    PcWorldInverseCache::Counters inverse_counts_;
    bool inverse_enabled_{};
    CompactCounts compact_counts_;
    void epoch(){const auto epoch=backend_.publication_epoch();if(epoch!=record_epoch_){owners_.clear();record_epoch_=epoch;}}
    static std::uint64_t source_key(const PcNativeCourseBank& bank,unsigned object)noexcept{
        return (std::uint64_t(bank.resource)<<32)|std::uint32_t(0x18u+object*sizeof(pmt_records::PmtObject));
    }
    static bool valid_refs(Owner owner,const std::vector<PcPassProgramRef>& refs,std::size_t count)noexcept{
        if(!owner.device_namespace||!owner.generation||owner.slot==native_pass_api::None||refs.size()!=count)return false;
        for(const auto& ref:refs)if(!ref.valid()||!native_pass_api::same_owner(owner,ref.owner))return false;
        return true;
    }
    static void merge_source(PcPassMaterialWrites& later,const PcPassMaterialWrites& earlier)noexcept{
        for(unsigned s=0;s<4u;++s)if((earlier.texture_matrix_mask&(1u<<s))&&!(later.texture_matrix_mask&(1u<<s)))
            later.texture_matrix[s]=earlier.texture_matrix[s];
        later.texture_matrix_mask|=earlier.texture_matrix_mask;later.bump_mask|=earlier.bump_mask;
        later.clear_animation_latches=later.clear_animation_latches||earlier.clear_animation_latches;
    }
public:
    explicit PcNativePassEndpoint(Backend& backend):backend_(backend),inverse_enabled_(pc_scene_inverse_cache_enabled()){
        // Only before submissions. A failed allocation leaves raw no-allocation
        // arithmetic; producer preflight must never resize a worker's live cache.
        if(inverse_enabled_)(void)inverse_.prepare();
    }
    std::uint32_t capabilities()const noexcept{
        const auto caps=backend_.capabilities();
        return (caps&native_pass_api::RequiredCapabilities)==native_pass_api::RequiredCapabilities?
            caps|native_pass_api::QueueBoundaryCarry:caps;
    }
    std::uint64_t publication_epoch()const noexcept{return backend_.publication_epoch();}
    bool install_scheduler(native_pass_api::Scheduler value)noexcept{return backend_.install_scheduler(value);}
    void source_buffer_will_change(std::uint32_t handle)noexcept{backend_.source_buffer_will_change(handle);}
    R register_owner(std::shared_ptr<const PcNativeCourseBank> source,
            const std::vector<native_course_api::SceneTexture>& textures,
            const std::vector<native_course_api::SceneMaterial>& materials,
            const std::vector<PcPassProgramDescriptor>& descriptors,native_course_api::Registration& registration,
            std::vector<PcPassProgramRef>& refs){
        epoch();if(!record_epoch_||!source||materials.size()!=descriptors.size())return R::UnsupportedResources;
        auto record=std::make_shared<OwnerRecord>();record->source=source;record->textures=textures;
        record->materials=materials;record->descriptors=descriptors;
        const auto compiled=pc_native_pass_build_skeletons(*record->source,materials,record->skeletons);
        if(compiled!=R::None)return compiled;
        const auto reason=backend_.register_owner(std::move(source),textures,materials,descriptors,registration,refs);
        if(reason!=R::None)return reason;
        if(!valid_refs(registration.owner,refs,materials.size())){backend_.retire_owner(registration.owner);return R::UnsupportedProgram;}
        try{record->owner=registration.owner;record->prepared_of=refs;
            if(registration.mesh_status.size()!=record->skeletons.size()){
                backend_.retire_owner(registration.owner);return R::UnsupportedResources;}
            for(unsigned o=0;o<record->skeletons.size();++o){
                if(registration.mesh_status[o].size()!=record->skeletons[o].size()){
                    backend_.retire_owner(registration.owner);return R::UnsupportedResources;}
                for(unsigned mi=0;mi<record->skeletons[o].size();++mi)for(unsigned pass=0;pass<2u;++pass){auto& skel=record->skeletons[o][mi][pass];
                    ++compact_counts_.cold_meshes;
                    if(skel.status!=R::None)registration.mesh_status[o][mi][pass]=skel.status;
                    else if(registration.mesh_status[o][mi][pass]!=R::None)skel.status=registration.mesh_status[o][mi][pass];
                    if(skel.status!=R::None)++compact_counts_.cold_refused_meshes;
                    else{compact_counts_.cold_draws+=skel.draw_codes.size();compact_counts_.cold_unique_materials+=skel.materials.size();}
                }
            }
            if(!owners_.emplace(key(record->owner),record).second){backend_.retire_owner(record->owner);return R::StaleOwner;}}
        catch(...){backend_.retire_owner(registration.owner);throw;}
        return R::None;
    }
    R register_catalog(const std::vector<PcPassProgramDescriptor>& descriptors,
            const std::vector<std::vector<std::uint32_t>>& tokens,const std::vector<std::uint32_t>& compatibility_shaders,native_course_api::Registration& registration,
            std::vector<PcPassProgramRef>& refs){
        epoch();if(!record_epoch_||descriptors.size()!=tokens.size()||descriptors.size()!=compatibility_shaders.size())return R::UnsupportedProgram;
        auto record=std::make_shared<OwnerRecord>();record->kind=native_pass_api::OwnerKind::ProgramCatalog;record->descriptors=descriptors;
        const auto reason=backend_.register_catalog(descriptors,tokens,compatibility_shaders,registration,refs);if(reason!=R::None)return reason;
        if(!valid_refs(registration.owner,refs,descriptors.size())){backend_.retire_owner(registration.owner);return R::UnsupportedProgram;}
        try{record->owner=registration.owner;record->prepared_of=refs;
            if(!owners_.emplace(key(record->owner),record).second){backend_.retire_owner(record->owner);return R::StaleOwner;}}
        catch(...){backend_.retire_owner(registration.owner);throw;}
        return R::None;
    }
    void retire_owner(Owner owner){owners_.erase(key(owner));backend_.retire_owner(owner);}
    const Prediction& prediction(const Prepared& plan)const noexcept{return plan.predicted;}
    R preflight(const PcNativePassJournal& journal,const Prediction* predecessor,Prepared& plan){
        using namespace native_pass_api;epoch();const auto& begin=A::begin(journal);
        const bool queue_boundary=pc_pass_is_queue_boundary(begin);
        if(queue_boundary&&(begin.seed_mode!=SeedMode::Carry||!predecessor||!predecessor->resources||
                !(capabilities()&QueueBoundaryCarry)))return R::UnsupportedPass;
        if(begin.inputs.math_profile!=std::uint32_t(driving::pc_d3dx_cpu_profile())||
           begin.inputs.x87_precision!=std::uint32_t(driving::x87_precision()))return R::UnsupportedPass;
        plan.owners.reserve(A::owners(journal).size());
        for(const auto& pin:A::owners(journal)){
            const auto found=owners_.find(key(pin.publication->registration.owner));
            if(found==owners_.end()||found->second->kind!=pin.kind||found->second->source.get()!=pin.publication->source.get())return R::StaleOwner;
            plan.owners.push_back(found->second);
        }
        const auto* prior=predecessor?predecessor:&completed_prediction_;
        if(begin.seed_mode==SeedMode::Carry)plan.predicted=*prior;
        else{plan.predicted={};plan.predicted.material.history=begin.raster.incoming;
            plan.predicted.material.material=begin.material_seed;plan.predicted.material.packed=begin.colours.packed;
            plan.predicted.geometry=begin.geometry_seed;}
        if(queue_boundary)pc_pass_queue_cleanup_begin(plan.predicted.material.history,
            plan.predicted.material.material,plan.predicted.geometry,begin.pixel_context.xbox_lighting);
        plan.predicted.colour_write=begin.raster.colour_write_mask;
        plan.predicted.alpha_reference=begin.raster.alpha_reference;
        if(begin.raster.pass>1u)return R::UnsupportedPass;
        std::size_t total_unique=0u,total_draws=0u;
        plan.items.reserve(journal.size());
        for(const auto& item:A::items(journal)){
            if(item.instance.flags&~native_course_api::SceneKeepWorld)return R::UnsupportedProgram;
            if(item.owner>=plan.owners.size())return R::StaleOwner;
            const auto& record=*plan.owners[item.owner];
            if(item.instance.object>=record.skeletons.size()||item.instance.mesh>=record.skeletons[item.instance.object].size())return R::UnsupportedResources;
            const auto& skel=record.skeletons[item.instance.object][item.instance.mesh][begin.raster.pass];
            if(skel.status!=R::None)return skel.status;
            if(skel.draw_codes.size()>std::numeric_limits<std::uint32_t>::max()-total_draws||
               skel.materials.size()>std::numeric_limits<std::uint32_t>::max()-total_unique)return R::Capacity;
            plan.items.push_back({&skel,{std::uint32_t(total_unique),std::uint32_t(skel.materials.size())}});
            total_draws+=skel.draw_codes.size();total_unique+=skel.materials.size();
        }
        const auto retained=backend_.retain_pass(journal,plan.owners,
            begin.seed_mode==SeedMode::Carry?prior->resources:std::shared_ptr<const ResourceScope>{},
            plan.native,plan.predicted.resources,plan.catalog);
        if(retained!=R::None)return retained;
        if(!plan.catalog)return R::UnsupportedProgram;
        auto& preview=plan.predicted.material;
        pc_pass_apply_prologue_result(preview.history,begin.pass_pixel_dirty_delta);
        plan.resolved_materials.reserve(total_unique);
        std::uint32_t ordinal=0u;
        for(unsigned item_index=0;item_index<A::items(journal).size();++item_index){const auto& item=A::items(journal)[item_index];
            const auto& record=*plan.owners[item.owner];const auto& bank=*record.source;
            const auto& mesh=bank.objects[item.instance.object].meshes[item.instance.mesh];
            const auto& ip=plan.items[item_index];const auto& skel=*ip.skeleton;
            PcPassMaterialOwnerView owner_view{A::owners(journal)[item.owner].publication.get(),record.prepared_of.data(),record.prepared_of.size()};
            for(const auto compiled:skel.materials){
                const auto source_material=record.materials[compiled].material;
                const native_course_api::SceneMaterial* material=nullptr;ResolvedMaterial resolved;
                if(!pc_pass_resolve_draw_material(journal,item,owner_view,source_material,material,resolved)||
                   owner_view.publication->material_of[item.instance.object][source_material]!=compiled||
                   material!=&owner_view.publication->materials[compiled])return R::UnsupportedProgram;
                plan.resolved_materials.push_back(resolved);
            }
            if(!(item.instance.flags&native_course_api::SceneKeepWorld)){
                preview.history.world=item.instance.world;pc_pass_texture_world(preview.material,preview.history,nullptr);}
            preview.history.animation=item.instance.animation;
            unsigned primitive_index=0u;
            for(const auto& primitive:mesh.primitives){
                const auto frame=primitive.frames>1u?item.instance.animation.frame%primitive.frames:0u;
                auto& streams=plan.predicted.geometry;
                streams.streams[0]=primitive.vertex_buffers[frame];streams.strides[0]=primitive.stride;
                if(primitive.frames>1u){streams.streams[1]=primitive.vertex_buffers[(frame+1u)%primitive.frames];streams.strides[1]=primitive.stride;}
                for(unsigned k=0;k<primitive.draw_count[begin.raster.pass];++k){
                    const auto source_draw=primitive.first_draw[begin.raster.pass]+k;
                    const auto& draw=mesh.draws[begin.raster.pass][source_draw];const auto code=skel.draw_codes[source_draw];
                    const auto unique=code>>1,compiled=skel.materials[unique];
                    const auto& material=owner_view.publication->materials[compiled];const auto& resolved=plan.resolved_materials[ip.resolved.first+unique];
                    PcPassPixelWrites pixel_writes;
                    if(!pc_pass_preview_material(preview,material,resolved,source_key(bank,item.instance.object),
                            begin.inputs,begin.raster,begin.pixel_context,plan.catalog->data(),plan.catalog->size(),false,&pixel_writes))return R::UnsupportedProgram;
                    if(pixel_writes.alpha_state){plan.predicted.colour_write=pixel_writes.colour_write;plan.predicted.alpha_reference=pixel_writes.alpha_reference;}
                    streams.indices=draw.index_buffer;streams.vertex_shader=material.source_vertex_shader;streams.declaration=material.source_declaration;
                    PcNativePassPreparedDrawView prepared_view{record.owner,ordinal++,item_index,primitive_index,source_draw,
                        draw.material,compiled,bool(code&1u),begin,item.instance,draw,material,resolved,preview,streams,
                        plan.predicted.colour_write,plan.predicted.alpha_reference};
                    const auto preparation=backend_.prepare_draw(plan.native,prepared_view);if(preparation!=R::None)return preparation;
                }
                ++primitive_index;
            }
        }
        const auto sealed=backend_.seal_pass(plan.native);
        if(sealed==R::None){++compact_counts_.prepared_passes;compact_counts_.prepared_items+=plan.items.size();
            compact_counts_.prepared_dips+=total_draws;compact_counts_.prepared_unique_materials+=plan.resolved_materials.size();
            compact_counts_.resolved_bytes+=plan.resolved_materials.size()*sizeof(ResolvedMaterial);
            compact_counts_.item_plan_bytes+=plan.items.size()*sizeof(ItemPlan);compact_counts_.expanded_draw_bytes+=total_draws*sizeof(ResolvedDraw);}
        return sealed;
    }
    void release(Prepared& plan)noexcept{
        backend_.release(plan.native);plan.predicted={};plan.items.clear();plan.resolved_materials.clear();plan.owners.clear();plan.catalog.reset();
    }
    void completed(const Prepared& plan)noexcept{completed_prediction_=plan.predicted;}
    void enter(Prepared& plan,const native_pass_api::Begin& begin){
        using namespace native_pass_api;
        if(begin.inputs.math_profile!=std::uint32_t(driving::pc_d3dx_cpu_profile())||
           begin.inputs.x87_precision!=std::uint32_t(driving::x87_precision()))std::terminate();
        begin_=&begin;
        if(begin.seed_mode==SeedMode::Seed){
            actual_={};actual_.history=begin.raster.incoming;actual_.material=begin.material_seed;
            actual_.colours=begin.colours;actual_.palette=begin.palette_seed;actual_.geometry=begin.geometry_seed;
            object_writes_={};pending_source_={};actual_scope_=begin.raster.history_scope;
        }else if(actual_scope_!=begin.raster.history_scope)std::terminate();
        if(pc_pass_is_queue_boundary(begin)){
            if(begin.seed_mode!=SeedMode::Carry)std::terminate();
            pc_pass_queue_cleanup_begin(actual_.history,actual_.material,actual_.geometry,begin.pixel_context.xbox_lighting);
        }
        actual_.pixel_context=begin.pixel_context;actual_.pass_alpha_mode4=begin.pass_alpha_mode4;
        pc_pass_apply_prologue_result(actual_.history,begin.pass_pixel_dirty_delta);
        // 404600 writes these on EVERY enabled pass, even with no source DIPs.
        // This is a last-write reducer across passes: later material writes may
        // override them, but an older opaque write cannot outlive this prologue.
        actual_.handover.alpha_written=true;
        actual_.handover.colour_write=begin.raster.colour_write_mask;
        actual_.handover.alpha_reference=begin.raster.alpha_reference;
        backend_.enter(plan.native,begin);
    }
    void emit(Prepared& plan,const PcNativePassJournal& journal,unsigned item_index){
        const auto& item=A::items(journal)[item_index];const auto& instance=item.instance;
        const auto& bank=*plan.owners[item.owner]->source;auto& h=actual_.history;
        if(!(instance.flags&native_course_api::SceneKeepWorld)){
            const auto object=pc_scene_object_uniforms(begin_->inputs,instance.world,h.inverse_world,false,
                inverse_enabled_?&inverse_:nullptr,pc_scene_inverse_observer(inverse_counts_));
            h.world=instance.world;h.world_view=object.world_view;h.clip_transform=object.clip_transform;h.eye_object=object.eye;
            for(unsigned k=0;k<7u;++k)if(object.light_vector_mask&(1u<<k))h.light_vectors[k]=object.light_vectors[k];
            object_writes_.world=true;object_writes_.light_vector_mask|=object.light_vector_mask;
            PcPassMaterialWrites source;pc_pass_texture_world(actual_.material,h,&source);
            actual_.handover.append_source(source);merge_source(source,pending_source_);pending_source_=source;
        }
        if(item.palette!=native_pass_api::None){const auto& palette=A::palettes(journal)[item.palette];
            for(unsigned k=0;k<3u;++k)if(item.additional_matrix_write_mask&(1u<<k)){
                const auto& matrix=A::matrices(journal)[palette.matrices.first+k+1u];
                actual_.palette.source[k]=matrix;
                actual_.palette.object_relative[k]=driving::pc_d3dx_matrix_transpose(driving::render_math::matrix_multiply(matrix,h.inverse_world));
                actual_.palette.source_write_mask|=1u<<k;actual_.palette.object_relative_write_mask|=1u<<k;
                object_writes_.additional_matrix_mask|=1u<<k;
            }}
        if(std::memcmp(h.animation.blend.data(),instance.animation.blend.data(),16u))object_writes_.animation=true;
        h.animation=instance.animation;
        const auto& mesh=bank.objects[instance.object].meshes[instance.mesh];
        const auto& ip=plan.items[item_index];const auto& skel=*ip.skeleton;
        const auto& publication=*A::owners(journal)[item.owner].publication;
        for(const auto& primitive:mesh.primitives){const auto frame=h.animation.frame%primitive.frames;
            actual_.geometry.streams[0]=primitive.vertex_buffers[frame];actual_.geometry.strides[0]=primitive.stride;
            if(primitive.frames>1u){actual_.geometry.streams[1]=primitive.vertex_buffers[(frame+1u)%primitive.frames];actual_.geometry.strides[1]=primitive.stride;}
            for(unsigned k=0;k<primitive.draw_count[begin_->raster.pass];++k){
                const auto source_draw=primitive.first_draw[begin_->raster.pass]+k;const auto code=skel.draw_codes[source_draw];
                const auto unique=code>>1,compiled=skel.materials[unique];const auto& geometry=mesh.draws[begin_->raster.pass][source_draw];
                const auto& material=publication.materials[compiled];const auto& resolved=plan.resolved_materials[ip.resolved.first+unique];
                PcPassMaterialResult result;
                actual_.geometry.vertex_shader=material.source_vertex_shader;actual_.geometry.declaration=material.source_declaration;
                if(!pc_pass_evaluate_material(actual_.material,h,actual_.colours,material,resolved,
                    source_key(bank,instance.object),begin_->inputs,begin_->raster,begin_->pixel_context,
                    plan.catalog->data(),plan.catalog->size(),false,result))std::terminate();
                actual_.geometry.indices=geometry.index_buffer;
                actual_.handover.append(result);merge_source(result.source,pending_source_);
                PcNativePassDrawView view{plan.owners[item.owner]->owner,geometry.material,compiled,bool(code&1u),
                    geometry,material,h,actual_.material,actual_.colours,result,object_writes_,actual_.palette,actual_.geometry};
                ++compact_counts_.actual_source_steps;
                backend_.emit(plan.native,view);object_writes_={};pending_source_={};
            }
        }
    }
    CompactCounts compact_counts()const noexcept{return compact_counts_;}
    void report_compact(std::FILE* out)const noexcept{
        native_pass_diagnostics::report(out);
        if(!out)return;const auto& c=compact_counts_;
        std::fprintf(out,"[native pass compact] cold_meshes=%llu cold_refused=%llu cold_dips=%llu cold_unique=%llu prepared_passes=%llu prepared_items=%llu prepared_dips=%llu prepared_unique=%llu resolved_bytes=%llu item_plan_bytes=%llu old_draw_bytes=%llu old_item_span_bytes=%llu actual_source_steps=%llu resolved_material_size=%zu item_plan_size=%zu\n",
            (unsigned long long)c.cold_meshes,(unsigned long long)c.cold_refused_meshes,(unsigned long long)c.cold_draws,
            (unsigned long long)c.cold_unique_materials,(unsigned long long)c.prepared_passes,(unsigned long long)c.prepared_items,
            (unsigned long long)c.prepared_dips,(unsigned long long)c.prepared_unique_materials,(unsigned long long)c.resolved_bytes,
            (unsigned long long)c.item_plan_bytes,(unsigned long long)c.expanded_draw_bytes,
            (unsigned long long)(c.prepared_items*sizeof(native_pass_api::Span)),(unsigned long long)c.actual_source_steps,
            sizeof(ResolvedMaterial),sizeof(ItemPlan));
    }
    void leave(Prepared& plan){backend_.leave(plan.native);begin_=nullptr;}
    void terminal(const Prepared&,native_pass_api::Terminal& out)const noexcept{out=actual_;}
    bool submit(void(*execute)(void*),void* payload)noexcept{return backend_.submit(execute,payload);}
    void drain(){backend_.drain();}
    void detach()noexcept{
        completed_prediction_={};actual_={};object_writes_={};pending_source_={};begin_=nullptr;
        owners_.clear();actual_scope_=record_epoch_=0u;inverse_.release();backend_.detach();
    }
};
}
