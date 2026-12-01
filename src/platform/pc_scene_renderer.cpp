#include "platform/pc_scene_services.hpp"
#include "platform/extra_vehicle.hpp"
#include "platform/pc_effect_pipeline.hpp"
#include "platform/pc_render_texture_state.hpp"
#include "platform/pc_render_raster.hpp"
#include "platform/pc_effect_transforms.hpp"
#include "platform/pc_effect_lighting.hpp"
#include "platform/pc_render_viewport.hpp"
#include "runtime/frame_profile.hpp"   // development: the stutter log (advance_bank)
#include "platform/gameplay_diagnostics.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "platform/pc_prepared_recipe.hpp"
#include "platform/pc_native_course.hpp"
#include "platform/pc_native_course_runtime.hpp"
#include "platform/pc_native_scene_stats.hpp"
#include "platform/pc_native_pass_producer.hpp"
#include "platform/pc_native_pass_block.hpp"
#include "platform/pc_typed_model_queue.hpp"
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
#include "platform/pc_model_lighting_trace.hpp"
#endif
#include "platform/pc_typed_particles.hpp"
#include "render/typed_backend.hpp"
#include "render/typed_policy.hpp"
#include "platform/draw_workload_census.hpp"
#include "system/perf.hpp"
#include "system/race_load_guard.hpp"
#include "system/port_fault.hpp"
#include "system/fault_log.hpp"
#include "system/dev_hooks.hpp"
#include "platform/pc_pmt_records.hpp"
#include "platform/load_operation_trace.hpp"
#include "enhancements/camera_views.hpp"
#include "enhancements/draw_sort.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/sky_glow.hpp"
#include "enhancements/texture_packs.hpp"
#include "enhancements/arcade_models.hpp"
#include "enhancements/video.hpp"
#include <chrono>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <string_view>
#include <charconv>
#include <zlib.h>
#include "platform/pc_scene_renderer.hpp"
#include "render/pmt_texture_source.hpp"
#include "platform/pc_compatibility_draw_trace.hpp"
#include "platform/pc_identity_world_visibility.hpp"
#include "platform/pc_render_light_native.hpp"
#include "platform/pc_render_light_scope.hpp"
#include "platform/race_area.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/pc_address_view.hpp"
#include "platform/pc_sprite_2d.hpp"
#include "enhancements/frame_rate.hpp"
#include "enhancements/performance_overlay.hpp"
#include "enhancements/fsr_motion.hpp"
#include "driving/pc_d3dx.hpp"
#include <atomic>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include "platform/pc_headlight_pool.hpp"
#include "platform/pc_shadow_volume.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include "platform/embedded_camera_data.hpp"
#include "platform/pc_glare.hpp"
#include "platform/render_worker_ui.hpp"
#include "system/exe_image.hpp"
#include <cstring>
#include <cstdlib>
#include <stdexcept>
namespace outrun::platform {
using driving::Bytes;
namespace typed_model_detail {
namespace t=render::typed;

struct SourcePreparation {
    enum class Phase { Queued, Running, Ready, Cancelled };
    std::atomic<Phase> phase{Phase::Queued};
    std::shared_ptr<const render::NativeMeshSource> source;
};

struct MeshPreparation {
    using Phase=SourcePreparation::Phase;
    std::atomic<Phase> phase{Phase::Queued};
    std::shared_ptr<const render::NativeMeshSource> source;
    std::shared_ptr<const render::NativeModelMeshSet> meshes;
};

struct MeshPreparationGate {
    std::mutex mutex;
    bool closed{};
};

struct NormalCube {
    t::Resources& resources;
    t::TextureHandle texture;
    explicit NormalCube(t::Resources& target):resources(target){
        constexpr unsigned Edge=64u, Pixels=Edge*Edge;
        std::vector<std::uint32_t> texels(Pixels*6u);
        std::array<t::TextureLevel,6> levels;
        for(unsigned face=0;face<levels.size();++face){
            auto* data=texels.data()+face*Pixels;
            pc_normal_cube_face(Edge,face,data);
            levels[face]={{reinterpret_cast<const std::uint8_t*>(data),Pixels*sizeof(std::uint32_t)},
                Edge,Edge,Edge*sizeof(std::uint32_t),0u,face};
        }
        texture=resources.create_texture({t::TextureFormat::Bgra8,Edge,Edge,1u,6u,{levels.data(),levels.size()}});
    }
    ~NormalCube(){
        if(!texture.valid())return;
        try{resources.release(texture);}catch(...){OR2_PORT_FAULT();}
    }
};

struct ModelTextureAliases {
    t::Resources& resources;
    std::shared_ptr<const NormalCube> cube;
    std::shared_ptr<const void> reflection;
    std::vector<render::NativeModelTextureOverride> slots;
    std::vector<t::TextureHandle> imported;
    ~ModelTextureAliases(){
        for(const auto handle:imported)try{resources.release(handle);}catch(...){OR2_PORT_FAULT();}
    }
};

struct ColourTextureView {
    t::Resources& resources;
    const PcPmtResources* owner;
    std::uint64_t revision;
    std::uint32_t source;
    t::TextureHandle texture;

    ColourTextureView(t::Resources& resources,const PcPmtResources& owner,std::uint32_t source)
        :resources(resources),owner(&owner),revision(owner.native_course_revision),source(source){}
    ~ColourTextureView(){
        if(texture.valid())try{resources.release(texture);}catch(...){OR2_PORT_FAULT();}
    }
};

struct ModelStencil {
    bool enabled{};
    std::uint8_t reference{},read_mask{255u},write_mask{255u};
    t::StencilFace front{},back{};
    bool operator==(const ModelStencil& other) const noexcept {
        return enabled==other.enabled&&reference==other.reference&&read_mask==other.read_mask&&
            write_mask==other.write_mask&&front==other.front&&back==other.back;
    }
};

std::optional<ModelStencil> model_stencil(const PcD3D9StateDevice& device){
    using namespace d3d9;
    const auto& r=device.render;
    if(!r[RS_STENCILENABLE])return ModelStencil{};
    const auto face=[&](unsigned func,unsigned fail,unsigned depth_fail,unsigned pass)->std::optional<t::StencilFace>{
        const auto cmp=r[func],sf=r[fail],zf=r[depth_fail],sp=r[pass];
        if(cmp<1u||cmp>8u||sf<1u||sf>8u||zf<1u||zf>8u||sp<1u||sp>8u)return std::nullopt;
        return t::StencilFace{t::Compare(cmp-1u),t::StencilOperation(sf-1u),
            t::StencilOperation(zf-1u),t::StencilOperation(sp-1u)};
    };
    const auto front=face(RS_STENCILFUNC,RS_STENCILFAIL,RS_STENCILZFAIL,RS_STENCILPASS);
    const auto back=r[RS_TWOSIDEDSTENCILMODE]?
        face(RS_CCW_STENCILFUNC,RS_CCW_STENCILFAIL,RS_CCW_STENCILZFAIL,RS_CCW_STENCILPASS):front;
    if(!front||!back)return std::nullopt;
    return ModelStencil{true,std::uint8_t(r[RS_STENCILREF]),std::uint8_t(r[RS_STENCILMASK]),
        std::uint8_t(r[RS_STENCILWRITEMASK]),*front,*back};
}

std::optional<ModelStencil> model_stencil(const render::SceneRasterState& state){
    if(!state.stencil_test)return ModelStencil{};
    const auto front=state.front.validated();
    const auto back=state.separate_stencil_faces?state.back.validated():front;
    if(!front||!back)return std::nullopt;
    return ModelStencil{true,std::uint8_t(state.stencil_reference),std::uint8_t(state.stencil_read_mask),
        std::uint8_t(state.stencil_write_mask),*front,*back};
}

struct Profile {
    std::array<render_state::PassRecord,2> passes;
    bool z_enable{},alpha_enable{};
    t::Compare z_compare{},alpha_compare{};
    std::uint32_t anisotropy{},omitted_combiner_slots{};
    bool car_lighting_pc{},water_mipmaps{},xbox_lighting{},arcade_textures{},sky_glow{},extended_precision{},double_side{},geometry_fixes{};
    bool arcade_light_range{true};
    PcTypedModelView view{};
    ModelStencil stencil;
    auto bank_options()const{
        return std::tie(car_lighting_pc,water_mipmaps,arcade_textures,geometry_fixes);
    }
    bool operator==(const Profile& b)const{
        return bank_options()==b.bank_options()&&stencil==b.stencil&&!std::memcmp(passes.data(),b.passes.data(),sizeof(passes))&&
            std::tie(z_enable,z_compare,alpha_enable,alpha_compare,omitted_combiner_slots,anisotropy,
                xbox_lighting,arcade_light_range,sky_glow,extended_precision,double_side,view)==
            std::tie(b.z_enable,b.z_compare,b.alpha_enable,b.alpha_compare,b.omitted_combiner_slots,b.anisotropy,
                b.xbox_lighting,b.arcade_light_range,b.sky_glow,b.extended_precision,b.double_side,b.view);
    }
};

struct State {
    struct Variant {
        Profile profile;
        std::shared_ptr<const render::NativeModelAsset> asset;
        std::uint64_t last_request{};
        std::uint64_t waiting_entries{};
        bool attempted{};
        std::unique_ptr<render::NativeModelAsset::PmtBuild> preparation{};
        unsigned preparation_textures{};
        bool preparation_arcade{};
        bool stream_ahead{};
    };
    struct Publication {
        PcTypedModelBank bank;
        std::uint64_t revision{};
        std::set<std::uint32_t> slots;
        std::vector<Variant> variants;

#if OR2_GAMEPLAY_DIAGNOSTICS
        unsigned reusable_material_passes(const Profile& profile) const{
            if(!bank.asset)return 0u;
            const auto root=std::find_if(variants.begin(),variants.end(),[&](const auto& variant){return variant.asset==bank.asset;});
            if(root==variants.end())return 0u;
            unsigned mask=0u;
            for(std::size_t pass=0;pass<profile.passes.size();++pass){
                auto candidate=profile;
                candidate.passes=root->profile.passes;
                candidate.passes[pass]=profile.passes[pass];
                // The live queue, independent of material policy, enables each pass.
                candidate.passes[pass].enabled=root->profile.passes[pass].enabled;
                if(candidate==root->profile)mask|=1u<<pass;
            }
            return mask;
        }
#endif

        Variant& request(const Profile& profile,std::uint64_t frame,unsigned entries=0){
            const auto found=std::find_if(variants.begin(),variants.end(),[&](const auto& v){return v.profile==profile;});
            if(found==variants.end()){
                variants.push_back({profile,{},frame,entries});
                return variants.back();
            }
            if(!found->attempted){
                if(found->last_request!=frame)found->waiting_entries=0u;
                found->waiting_entries+=entries;
            }
            found->last_request=frame;
            return *found;
        }
        void invalidate(const PcPmtResources* owner=nullptr,std::uint64_t generation=0){
            bank={owner,{}};
            revision=generation;
            for(auto& variant:variants){
                variant.preparation.reset();
                variant.asset.reset();
                variant.attempted=false;
                variant.waiting_entries=0u;
            }
        }
    };
    struct QueueCensus {
        struct Rejection {
            std::uint64_t queues{},entries{};
            std::uint32_t first_frame{},last_frame{};
            std::string first_detail;
        };
        std::uint64_t queues{},entries{},accepted{},accepted_entries{},live_overrides{};
        std::uint64_t empty{},empty_entries{};
        std::uint64_t stencil_queues{},stencil_accepted{},target_queues{},target_accepted{};
        std::uint64_t near_queues{},near_accepted{};
        std::uint64_t bank_scan_entries{},bank_searches{},bank_requests{};
        std::uint32_t styles{};
        std::set<std::uint32_t> resources;
        std::map<std::string_view,Rejection> rejections;
    };
    struct SunQuery {
        const PcPmtResources* bank{};
        std::uint64_t bank_revision{};
        t::QueryHandle query;
        t::MaterialHandle material;
        t::Draw mesh;
        t::VertexLayout layout;
        std::uint32_t raster_key{t::NoIndex};
        bool issued{},reported{};

        void reset(t::Resources& resources){
            if(query.valid())resources.release(query);
            if(material.valid())resources.release(material);
            if(mesh.mesh.valid())resources.release(mesh.mesh);
            *this={};
        }
    };
    t::Resources& resources;
    render::NativeModelTextureCache texture_cache;
    std::shared_ptr<const NormalCube> cube;
    render::NativeMaterialTexture reflection;
    std::shared_ptr<const void> reflection_lease;
    std::optional<Profile> default_profile;
    std::optional<Profile> stream_world_profile;
    std::uint64_t stream_world_frame{};
    // The race's first accepted layer-6 (ordered alpha) profile: banks installed before the race and not drawn yet
    // are then prepared ahead with it (their first use, e.g. bank 14 at race-3 frame 1352, cost 24 ms).
    std::optional<Profile> stream_alpha_profile;
#if OR2_GAMEPLAY_DIAGNOSTICS
    std::shared_ptr<PcTypedCourseLayout> retained_course_layout;
#endif
    std::map<std::uint32_t,Publication> banks;
    std::map<std::uint32_t,std::shared_ptr<const render::NativeModelMeshSet>> prepared_meshes;
    std::shared_ptr<MeshPreparationGate> mesh_preparation_gate;
    std::map<std::uint32_t,std::shared_ptr<MeshPreparation>> pending_meshes;
    std::map<std::uint32_t,std::shared_ptr<const render::NativeModelTextureSet>> prepared_textures;
    std::map<std::uint32_t,std::shared_ptr<ColourTextureView>> colour_texture_views;
    std::uint64_t colour_texture_publications{},colour_texture_reuses{};
    std::uint64_t model_bank_builds{},model_variant_builds{};
    std::uint64_t model_index_decodes{},model_index_reuses{},model_archive_copy_bytes{};
    std::uint64_t prepared_source_hits{},prepared_source_misses{};
    PcTypedModelBankCensus model_bank_census;
#if OR2_GAMEPLAY_DIAGNOSTICS
    PcTypedWorldDrawCensus world_draw_census;
#endif
    PcTypedTextureCoordinateCensus texture_coordinate_census;
    PcWorldInverseCache::Counters model_inverse_census;
#if OR2_GAMEPLAY_DIAGNOSTICS
    struct ModelSourceCensus {
        std::uint64_t offered{},accepted{},entries{};
        void report(const char* name)const{
            if(offered)std::fprintf(stderr,"[typed %s sources] offers=%llu accepted=%llu entries=%llu\n",name,
                static_cast<unsigned long long>(offered),static_cast<unsigned long long>(accepted),
                static_cast<unsigned long long>(entries));
        }
    };
    ModelSourceCensus world_sources,reflection_sources,layer8_sources;
#endif
    std::array<SunQuery,3> sun_queries;
    std::array<QueueCensus,9> queue_census;
    struct ModeCensus {std::uint64_t offered{},accepted{};};
    std::map<std::uint32_t,ModeCensus> mode_census;
    std::array<std::uint64_t,9> reported_frames{};
    std::uint64_t profile_frame{};
    bool sliced_bank_pending{};
    bool startup_mesh_jobs_queued{};
    explicit State(t::Resources& target):resources(target),texture_cache(target){}
    ~State(){
        if(mesh_preparation_gate){
            // The backend retires this state before destroying Resources.
            std::lock_guard lock(mesh_preparation_gate->mutex);
            mesh_preparation_gate->closed=true;
            pending_meshes.clear();
        }
        for(auto& sun:sun_queries)try{sun.reset(resources);}catch(...){OR2_PORT_FAULT();}
        if(colour_texture_publications)
            std::fprintf(stderr,"[typed model colour textures] views=%llu reused=%llu resident=%zu\n",
                static_cast<unsigned long long>(colour_texture_publications),
                static_cast<unsigned long long>(colour_texture_reuses),colour_texture_views.size());
        if(OR2_ENV_ON("OR2_TYPED_BANK_PREPARATION_CENSUS")){
            std::size_t resident=0,variants=0;
            for(const auto& entry:banks){
                const auto& publication=entry.second;
                resident+=bool(publication.bank.asset);
                for(const auto& variant:publication.variants)
                    variants+=variant.asset&&variant.asset!=publication.bank.asset;
            }
            std::fprintf(stderr,"[typed model preparation] bank-builds=%llu variant-builds=%llu resident-banks=%zu resident-variants=%zu\n",
                static_cast<unsigned long long>(model_bank_builds),static_cast<unsigned long long>(model_variant_builds),resident,variants);
        }
        if(OR2_ENV_ON("OR2_TYPED_MODEL_SOURCE_CENSUS"))
            std::fprintf(stderr,"[typed model source] decoded=%llu reused=%llu copied-bytes=%llu\n",
                static_cast<unsigned long long>(model_index_decodes),
                static_cast<unsigned long long>(model_index_reuses),
                static_cast<unsigned long long>(model_archive_copy_bytes));
        if(OR2_ENV_ON("OR2_TYPED_MODEL_SOURCE_CENSUS")&&OR2_ENV_ON("OR2_TYPED_BANK_SOURCE_AHEAD"))
            std::fprintf(stderr,"[typed model source ahead] hits=%llu misses=%llu\n",
                static_cast<unsigned long long>(prepared_source_hits),static_cast<unsigned long long>(prepared_source_misses));
        if(OR2_ENV_ON("OR2_TYPED_QUEUE_BANK_CENSUS")){
            const auto& count=model_bank_census;
            std::fprintf(stderr,"[typed queue bank views] queues=%llu entries=%llu scans=%llu owners=%llu publications=%llu\n",
                static_cast<unsigned long long>(count.direct_queues),static_cast<unsigned long long>(count.direct_entries),
                static_cast<unsigned long long>(count.direct_scans),static_cast<unsigned long long>(count.owner_lookups),
                static_cast<unsigned long long>(count.publication_lookups));
        }
        if(OR2_ENV_ON("OR2_TYPED_TEXCOORD_CENSUS")){
            std::fprintf(stderr,"[typed model texture coordinates] rows=%llu omitted-bindings=%llu\n",
                static_cast<unsigned long long>(texture_coordinate_census.generated_rows),
                static_cast<unsigned long long>(texture_coordinate_census.omitted_bindings));
        }
        if(OR2_ENV_ON("OR2_TYPED_MODEL_INVERSE_CENSUS")){
            const auto& count=model_inverse_census;
            std::fprintf(stderr,"[typed model inverse] requests=%llu calculations=%llu hits=%llu singular-hits=%llu\n",
                static_cast<unsigned long long>(count.requests),
                static_cast<unsigned long long>(count.calculations),
                static_cast<unsigned long long>(count.hits),
                static_cast<unsigned long long>(count.failure_hits));
        }
#if OR2_GAMEPLAY_DIAGNOSTICS
        world_sources.report("model");
        reflection_sources.report("reflection");
        layer8_sources.report("layer 8");
        for(const auto& [bank,count]:world_draw_census.banks)
            std::fprintf(stderr,"[typed world draw banks] bank=%u entry-passes=%llu material-runs=%llu draws=%llu indices=%llu\n",
                bank,static_cast<unsigned long long>(count.drawn_entry_passes),static_cast<unsigned long long>(count.material_runs),
                static_cast<unsigned long long>(count.draws),static_cast<unsigned long long>(count.indices));
#endif
        if(OR2_ENV_ON("OR2_TYPED_NATIVE_PMT_TEXTURE_CENSUS")){
            std::fprintf(stderr,"[typed native PMT textures] uploads=%llu shared=%llu\n",
                static_cast<unsigned long long>(texture_cache.uploads()),
                static_cast<unsigned long long>(texture_cache.hits()));
        }
        if(OR2_ENV_ON("OR2_TYPED_PMT_BORROW_BC_CENSUS")){
            std::fprintf(stderr,"[typed authored BC] uploads=%llu bytes=%llu\n",
                static_cast<unsigned long long>(texture_cache.borrowed_bc_uploads()),
                static_cast<unsigned long long>(texture_cache.borrowed_bc_bytes()));
        }
        for(const auto& [mode,count]:mode_census)
            std::fprintf(stderr,"[typed model mode] mode=%u offered=%llu accepted=%llu\n",mode,
                static_cast<unsigned long long>(count.offered),static_cast<unsigned long long>(count.accepted));
        for(unsigned layer=0;layer<queue_census.size();++layer){
            const auto& count=queue_census[layer];
            if(!count.queues)continue;
            std::fprintf(stderr,"[typed model census] layer=%u queues=%llu entries=%llu accepted=%llu accepted_entries=%llu overrides=%llu styles=%x banks=",
                layer,static_cast<unsigned long long>(count.queues),static_cast<unsigned long long>(count.entries),
                static_cast<unsigned long long>(count.accepted),static_cast<unsigned long long>(count.accepted_entries),
                static_cast<unsigned long long>(count.live_overrides),count.styles);
            for(const auto resource:count.resources)std::fprintf(stderr,"%u,",resource);
            std::fputc('\n',stderr);
            if(count.stencil_queues||count.target_queues)
                std::fprintf(stderr,"[typed model scope] layer=%u stencil=%llu stencil_accepted=%llu target=%llu target_accepted=%llu\n",layer,
                    static_cast<unsigned long long>(count.stencil_queues),static_cast<unsigned long long>(count.stencil_accepted),
                    static_cast<unsigned long long>(count.target_queues),static_cast<unsigned long long>(count.target_accepted));
            if(count.near_queues)
                std::fprintf(stderr,"[typed model near] layer=%u queues=%llu accepted=%llu\n",layer,
                    static_cast<unsigned long long>(count.near_queues),static_cast<unsigned long long>(count.near_accepted));
            if(count.bank_scan_entries)
                std::fprintf(stderr,"[typed model bank discovery] layer=%u entries=%llu searches=%llu requests=%llu\n",layer,
                    static_cast<unsigned long long>(count.bank_scan_entries),static_cast<unsigned long long>(count.bank_searches),
                    static_cast<unsigned long long>(count.bank_requests));
            if(count.empty)
                std::fprintf(stderr,"[typed model empty] layer=%u queues=%llu entries=%llu\n",layer,
                    static_cast<unsigned long long>(count.empty),static_cast<unsigned long long>(count.empty_entries));
            for(const auto& [reason,rejected]:count.rejections){
                std::fprintf(stderr,"[typed model rejection] layer=%u queues=%llu entries=%llu first=%u last=%u reason=%.*s\n",layer,
                    static_cast<unsigned long long>(rejected.queues),static_cast<unsigned long long>(rejected.entries),
                    rejected.first_frame,rejected.last_frame,int(reason.size()),reason.data());
                if(!rejected.first_detail.empty())
                    std::fprintf(stderr,"[typed model rejection detail] layer=%u reason=%.*s detail=%s\n",layer,
                        int(reason.size()),reason.data(),rejected.first_detail.c_str());
            }
        }
    }
};

bool prepare_sun_mesh(State& state,State::SunQuery& query,const render::NativeMeshSource& source,std::uint32_t index,
                      SunOcclusionShape shape){
    using namespace pmt_records;
    if(index>=source.objects().size())return false;
    const auto& object=source.objects()[index];
    if(object.nodes.size()!=1u||object.nodes[0].matrix>=0||object.nodes[0].child>=0||object.nodes[0].sibling>=0)return false;
    const auto slot=object.nodes[0].meshes[0];
    if(slot<0||std::size_t(slot)>=object.meshes.size())return false;
    const auto& mesh=object.meshes[slot];
    if(mesh.primitive_count!=1u||mesh.first_primitive>=object.primitives.size())return false;
    const auto& primitive=object.primitives[mesh.first_primitive];
    if(!primitive.passes[0].empty()||primitive.passes[1].size()!=1u||primitive.group>=object.groups.size())return false;
    const auto& draw=primitive.passes[1].front();
    const auto& group=object.groups[primitive.group];
    if(draw.base_vertex||!draw.primitive_count||(draw.stored_topology!=5u&&draw.stored_topology!=6u)||group.vertex_frames.size()!=1u)return false;
    const auto raw_system=source.bytes({render::MeshSourceSection::System,0u,source.system_size()});
    const auto raw_object=pmt<PmtObject>(raw_system.data,raw_system.size,object.source_offset);
    const auto raw_group=pmt<PmtGroup>(raw_system.data,raw_system.size,raw_object.groups+primitive.group*sizeof(PmtGroup));
    if(raw_group.unknown20!=0x112u||group.stride<3u*sizeof(float))return false;
    const auto vertices=source.bytes(group.vertex_frames.front());
    const auto indices=source.bytes(group.indices);
    const auto index_count=std::uint64_t(draw.primitive_count)+2u;
    if(std::uint64_t(draw.first_index)+index_count>indices.size/sizeof(std::uint16_t))return false;
    const auto vertex_count=vertices.size/group.stride;
    for(std::uint64_t k=draw.first_index;k<draw.first_index+index_count;++k){
        std::uint16_t vertex;
        std::memcpy(&vertex,indices.data+k*sizeof(vertex),sizeof(vertex));
        if(vertex>=vertex_count)return false;
    }
    query.layout.count=1u;query.layout.strides[0]=group.stride;
    query.layout.elements[0]={t::VertexSemantic::Position,t::VertexComponent::Float,0,0,3,0};
    const t::View<std::uint8_t> frame{vertices.data,vertices.size};
    query.mesh.mesh=state.resources.create_mesh({{&frame,1u},{indices.data,indices.size},query.layout});
    query.mesh.topology=shape==SunOcclusionShape::OriginalFan&&draw.stored_topology==6u?
        t::Topology::TriangleFan:t::Topology::TriangleStrip;
    query.mesh.first_index=draw.first_index;
    query.mesh.index_count=std::uint32_t(index_count);
    return query.mesh.mesh.valid();
}

render::NativeModelAssetPolicy bank_policy(const Profile& p,std::uint32_t resource,t::TextureHandle cube){
    render::NativeModelAssetPolicy policy;
    auto& tables=policy.passes[0].tables;
    for(unsigned k=0;k<tables.blend_factors.size();++k)tables.blend_factors[k]=pc_shader_data_u32(0x61e784u+k*4u);
    for(unsigned k=0;k<tables.blend_operations.size();++k)tables.blend_operations[k]=pc_shader_data_u32(0x61e7b0u+k*4u);
    for(unsigned k=0;k<tables.layer_modes.size();++k)tables.layer_modes[k]=pc_shader_data_u32(0x61e750u+k*4u);
    tables.depth_bias_unit=render_state::f32(pc_shader_data_u32(0x628160u));
    for(unsigned phase=0;phase<2u;++phase){
        const auto& pass=p.passes[phase];
        auto& material=policy.passes[phase];
        material.tables=tables;
        material.resource=resource;
        material.normal_cube=cube;
        material.pc_car_lighting=p.car_lighting_pc;
        material.double_side_fix=p.double_side;
        material.xbox_lighting=p.xbox_lighting;
        material.arcade_light_range=p.arcade_light_range;
        material.extended_precision=p.extended_precision;
        material.glow=p.sky_glow;
        material.combiner_alpha_test=pass.alpha_test!=0u;
        material.reflection_sky=p.view==PcTypedModelView::ReflectionSky;
        if(p.view==PcTypedModelView::NearCamera)
            material.near_view=phase==0u?render::NativeNearView::Body:render::NativeNearView::Glass;
        material.course_geometry_fixes=p.geometry_fixes;
        material.omitted_combiner_slots=std::uint8_t(p.omitted_combiner_slots);
        material.anisotropy=std::uint8_t(std::clamp(p.anisotropy,1u,16u));
        auto& raster=material.raster;
        raster.depth_test=p.z_enable!=0u;
        raster.depth_write=pass.z_write!=0u;
        raster.depth_comparison=p.z_compare;
        raster.blend=pass.alpha_blend!=0u;
        raster.alpha_test=p.alpha_enable!=0u;
        raster.alpha_reference=std::uint8_t(pass.alpha_ref);
        raster.alpha_comparison=p.alpha_compare;
        raster.colour_write=std::uint8_t(pass.colour_write);
        raster.stencil=p.stencil.enabled;
        raster.stencil_reference=p.stencil.reference;
        raster.stencil_read_mask=p.stencil.read_mask;
        raster.stencil_write_mask=p.stencil.write_mask;
        raster.front=p.stencil.front;
        raster.back=p.stencil.back;
        auto& tail=material.tail[1];
        tail.alpha_count=1u;
        if(pass.alpha_test&&pass.alpha_ref>=0x80u)
            tail.instructions[0]={0,0,0x10101230u,0x4c00u,4u};
        else tail.instructions[0]={0,0,0x1c301010u,0xc0u,4u};
    }
    return policy;
}
}

std::shared_ptr<const render::NativeMeshSource> PcSceneRenderer::typed_mesh_source(
        Bank& bank,typed_model_detail::State& state,std::string& error){
    const bool census=OR2_ENV_ON("OR2_TYPED_MODEL_SOURCE_CENSUS");
    if(!render::typed::native_renderer_required&&OR2_ENV_ON("OR2_TYPED_MODEL_SOURCE_REFERENCE")){
        if(census){
            ++state.model_index_decodes;
            state.model_archive_copy_bytes+=bank.pmt->size();
        }
        return render::NativeMeshSource::open(*bank.pmt,error);
    }
    if(bank.native_source){
        if(census)++state.model_index_reuses;
        error.clear();
        return bank.native_source;
    }
    if(auto job=std::move(bank.native_source_preparation)){
        using Phase=typed_model_detail::SourcePreparation::Phase;
        auto phase=Phase::Queued;
        // Reclaim an unstarted job. A running worker owns its immutable input.
        if(!job->phase.compare_exchange_strong(phase,Phase::Cancelled)&&phase==Phase::Ready&&job->source){
            if(census)++state.prepared_source_hits;
            error.clear();
            bank.native_source=std::move(job->source);
            return bank.native_source;
        }
        if(census)++state.prepared_source_misses;
    }
    if(census)++state.model_index_decodes;
    bank.native_source=render::NativeMeshSource::open_shared(bank.pmt,error);
    return bank.native_source;
}

namespace {
bool model_object_policies(const render::NativeMeshSource& source,
        const std::vector<std::array<std::uint32_t,4>>& events,
        std::vector<render::NativeModelObjectPolicy>& objects,std::string& error){
    objects.resize(source.objects().size());
    for(const auto& event:events){
        if(event[1]>=objects.size())continue;
        if(event[0]==0x4066d0u&&OR2_ENV_ON("OR2_TYPED_GROUP_LAYOUT_REFERENCE")){
            error="post-load vertex group type override";
            return false;
        }
        auto& object=objects[event[1]];
        if(event[0]==0x4103f0u){
            object.override_vertex_kind=true;
            object.vertex_kind=event[2];
            if(event[3]!=render::typed::NoIndex)object.shader_group_type=event[3];
        }
        if(event[0]==0x406730u&&(event[3]&0x200u))object.prepare_sorted_alpha=true;
    }
    return true;
}
}

void PcSceneRenderer::prepare_typed_model_geometry(std::uint32_t resource,Bank& owner)try{
    auto* state=ensure_typed_render_state();
    if(!state)return;
    const bool report=OR2_ENV_ON("OR2_TYPED_BANK_PREPARE_PROFILE");
    const auto start=report?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
    std::string error;
    auto source=typed_mesh_source(owner,*state,error);
    std::vector<render::NativeModelObjectPolicy> objects;
    if(!source||!model_object_policies(*source,owner.post_load,objects,error))return;
    auto prepared=render::NativeModelMeshSet::prepare(state->resources,std::move(source),{objects.data(),objects.size()},error);
    if(report)std::fprintf(stderr,"[typed bank geometry ahead] frame=%u resource=%u meshes=%zu total=%.3f%s%s\n",
        frames,resource,prepared?prepared->count():0u,
        std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count(),
        prepared?"":" error=",prepared?"":error.c_str());
    if(!prepared||!prepared->count())return;
    state->prepared_meshes[resource]=std::move(prepared);
}catch(const std::exception& failure){
    if(OR2_ENV_ON("OR2_TYPED_BANK_PREPARE_PROFILE"))
        std::fprintf(stderr,"[typed bank geometry ahead] resource=%u error=%s\n",resource,failure.what());
}

namespace {
#if defined(__SWITCH__)
constexpr bool prepare_stage_and_traffic_by_default=ReleaseBuild&&render::typed::native_renderer_required;
#else
constexpr bool prepare_stage_and_traffic_by_default=false;
#endif
// The shared traffic model archive is CARS/obj_othcar_pmt.sz.
constexpr std::uint32_t shared_traffic_model_bank=14u;
}

bool PcSceneRenderer::stage_bank_preparation_enabled(){
    return prepare_stage_and_traffic_by_default||OR2_ENV_ON("OR2_TYPED_STREAM_STAGE_BANKS");
}

namespace {
std::set<std::uint32_t> selected_model_banks(const char* name,bool allow_diagnostics=false){
    std::set<std::uint32_t> result;
    if constexpr(!DevSwitches)if(!gameplay_diag::Built||!allow_diagnostics)return result;
    const auto* option=std::getenv(name);
    if(!option)return result;
    std::string_view list(option);
    while(!list.empty()){
        const auto comma=list.find(',');
        const auto token=list.substr(0,comma);
        std::uint32_t bank{};
        const auto parsed=std::from_chars(token.data(),token.data()+token.size(),bank);
        if(parsed.ec!=std::errc{}||parsed.ptr!=token.data()+token.size()||bank>=0x223u)return {};
        result.insert(bank);
        if(comma==std::string_view::npos)break;
        list.remove_prefix(comma+1u);
    }
    return result;
}
bool startup_texture_bank(std::uint32_t resource){
    static const auto banks=selected_model_banks("OR2_TYPED_START_TEXTURE_BANKS",true);
    return banks.count(resource)!=0;
}
const std::set<std::uint32_t>& streamed_model_banks(){
    static const auto banks=selected_model_banks("OR2_TYPED_STREAM_BANKS_AHEAD",true);
    return banks;
}
bool stream_world_preparation_requested(){
    return PcSceneRenderer::stage_bank_preparation_enabled()||!streamed_model_banks().empty();
}
std::chrono::nanoseconds stream_world_budget(){
#if defined(__SWITCH__)
    if(PcSceneRenderer::stage_bank_preparation_enabled()){
        const auto& history=enhancements::performance_history();
        constexpr unsigned observed_frames=6;
        constexpr float reserve_ms=2.f;
        if(history.size()<observed_frames)return {};
        const auto period=history.budget_ms();
        float peak_ms=0.f;
        for(auto i=history.size()-observed_frames;i<history.size();++i){
            const auto sample=history.at(i);
            if(!(sample.cpu_ms>0.f&&sample.gpu_ms>0.f&&sample.frame_ms>0.f&&sample.frame_ms<=period+1.5f))return {};
            peak_ms=std::max({peak_ms,sample.cpu_ms,sample.gpu_ms});
        }
        return std::chrono::nanoseconds(std::int64_t(std::clamp(period-peak_ms-reserve_ms,0.f,1.f)*1000000.f));
    }
#endif
    const auto spare=render_frame_spare_ns().load(std::memory_order_relaxed);
    return std::chrono::nanoseconds(spare==RenderSpareUnknown?1000000:std::clamp<std::int64_t>(spare,0,1000000));
}
#ifdef __SWITCH__
const std::set<std::uint32_t>& async_model_mesh_banks(){
    static const auto banks=selected_model_banks("OR2_TYPED_ASYNC_MESH_BANKS",true);
    return banks;
}
#endif

std::uint32_t early_particle_texture_slots(std::uint32_t resource,const PcPmtResources& bank){
    if(resource!=0x57u||!bank.texture_table_24||!OR2_ENV_ON("OR2_TYPED_PARTICLE_SLOTS_AHEAD")||
       !typed_particles::requested())return 0u;
    return pmt_records::pmt_u32(bank.system,8u);
}
}

void PcSceneRenderer::queue_typed_model_geometry(std::uint32_t resource,Bank& owner){
#ifdef __SWITCH__
    if(!async_model_mesh_banks().count(resource)||retail_asset_background_synchronous())return;
    auto* state=ensure_typed_render_state();
    if(!state||state->prepared_meshes.count(resource)||state->pending_meshes.count(resource))return;
    if(auto it=state->banks.find(resource);it!=state->banks.end()&&it->second.bank.owner==&owner.resources&&
       it->second.revision==owner.resources.native_course_revision&&it->second.bank.asset)return;
    using Job=typed_model_detail::MeshPreparation;
    try{
        if(!state->mesh_preparation_gate)
            state->mesh_preparation_gate=std::make_shared<typed_model_detail::MeshPreparationGate>();
        auto job=std::make_shared<Job>();
        std::weak_ptr<Job> pending=job;
        state->pending_meshes.insert_or_assign(resource,std::move(job));
        retail_asset_background_job([gate=state->mesh_preparation_gate,pending,archive=owner.pmt,
                                     source=owner.native_source,events=owner.post_load,resources=&state->resources]{
            std::lock_guard lock(gate->mutex);
            if(gate->closed)return;
            // Destroy a cancelled job's GPU handles before leaving the gate.
            const auto work=pending.lock();
            if(!work)return;
            auto phase=Job::Phase::Queued;
            if(!work->phase.compare_exchange_strong(phase,Job::Phase::Running))return;
            try{
                std::string error;
                work->source=source?source:render::NativeMeshSource::open_shared(archive,error);
                std::vector<render::NativeModelObjectPolicy> objects;
                if(work->source&&model_object_policies(*work->source,events,objects,error))
                    work->meshes=render::NativeModelMeshSet::prepare(*resources,work->source,
                                                                  {objects.data(),objects.size()},error);
            }catch(...){
                // Exact model preparation remains available on the scene thread.
            }
            work->phase.store(Job::Phase::Ready,std::memory_order_release);
        });
    }catch(...){
        state->pending_meshes.erase(resource);
    }
#else
    (void)resource;
    (void)owner;
#endif
}

void PcSceneRenderer::prepare_typed_model_textures(std::uint32_t resource,Bank& owner)try{
    auto* state=ensure_typed_render_state();
    if(!state)return;
    const bool report=OR2_ENV_ON("OR2_TYPED_BANK_PREPARE_PROFILE");
    const auto start=report?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
    std::string error;
    auto source=typed_mesh_source(owner,*state,error);
    if(!source)return;
    render::NativeModelPreparationProfile samples{};
    render::NativeModelAssetPolicy policy;
    for(auto& pass:policy.passes){pass.pc_car_lighting=car_lighting_pc_;pass.resource=resource;}
    std::vector<std::uint32_t> particle_slots(early_particle_texture_slots(resource,owner.resources));
    for(std::uint32_t i=0;i<particle_slots.size();++i)particle_slots[i]=i;
    policy.extra_texture_slots={particle_slots.data(),particle_slots.size()};
    const auto& mips=owner.resources.native_prepared_mips;
    policy.prepared_mips={mips.data(),mips.size()};
    policy.preparation_profile=report?&samples:nullptr;
    const auto water=enhancements::tweak_on(enhancements::Tweak::WaterMipmaps);
    auto prepared=render::NativeModelAsset::prepare_pmt_textures(state->texture_cache,std::move(source),policy,water,error);
    if(report)std::fprintf(stderr,"[typed bank textures ahead] frame=%u resource=%u slots=%u total=%.3f%s%s\n",
        frames,resource,prepared?samples.prepared_texture_slots:0u,
        std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count(),
        prepared?"":" error=",prepared?"":error.c_str());
    if(prepared)state->prepared_textures[resource]=std::move(prepared);
}catch(const std::exception& failure){
    if(OR2_ENV_ON("OR2_TYPED_BANK_PREPARE_PROFILE"))
        std::fprintf(stderr,"[typed bank textures ahead] resource=%u error=%s\n",resource,failure.what());
}

void PcSceneRenderer::prepare_typed_model_banks(std::uint32_t requested_resource,
        const typed_model_detail::Profile* requested_profile){
    using namespace typed_model_detail;
    if(!typed_models_||!typed_models_->default_profile)return;
    auto& state=*typed_models_;
    if(!state.cube){
        state.cube=std::make_shared<NormalCube>(state.resources);
        if(!state.cube->texture.valid()){
            std::fprintf(stderr,"[typed models] normalization cube upload refused\n");
            return;
        }
    }
    if(!state.cube->texture.valid())return;
    const bool demand_order=OR2_ENV_ON("OR2_TYPED_BANK_DEMAND_ORDER");
    const bool retain_small_bank=OR2_ENV_ON("OR2_TYPED_BANK_RETAIN_SMALL");
    const bool sliced=OR2_ENV_ON("OR2_TYPED_BANK_SLICED");
    const bool stream_enabled=stream_world_preparation_requested();
    std::optional<std::chrono::nanoseconds> stream_budget;
    const auto texture_generation=sliced||stream_enabled?enhancements::texture_packs_generation():0u;
    const bool arcade_textures=(sliced||stream_enabled)&&enhancements::texture_packs_arcade_chosen();
    auto selected=state.banks.end();
    auto stream_selected=state.banks.end();
    State::Variant* next=nullptr;
    State::Variant* stream_next=nullptr;
    const auto start_bank=requested_profile?state.banks.find(requested_resource):state.banks.begin();
    const auto end_bank=requested_profile&&start_bank!=state.banks.end()?std::next(start_bank):state.banks.end();
    for(auto bank=start_bank;bank!=end_bank;++bank){
        auto& [resource,publication]=*bank;
        const auto found=owned_banks_.find(resource);
        if(found==owned_banks_.end()){
            if(publication.bank.owner)publication.invalidate();
            continue;
        }
        const auto& owner=*found->second;
        const auto revision=owner.resources.native_course_revision;
        if(!revision){
            if(publication.bank.owner)publication.invalidate();
            continue;
        }
        if(publication.bank.owner!=&owner.resources||publication.revision!=revision)
            publication.invalidate(&owner.resources,revision);
        auto& variants=publication.variants;
        if(!requested_profile&&variants.size()>1u&&(!retain_small_bank||variants.size()>4u)){
            // Keep the geometry owner's material policy and policies still used by live queues.
            const auto old=[&](const auto& v){return (!v.asset||v.asset!=publication.bank.asset)&&
                state.profile_frame>v.last_request+120u;};
            variants.erase(std::remove_if(variants.begin(),variants.end(),old),variants.end());
        }
        if(variants.empty()){
            if(publication.bank.asset)continue;
            publication.request(*state.default_profile,state.profile_frame);
        }
        for(auto& variant:variants){
            if(requested_profile&&!(variant.profile==*requested_profile))continue;
            if(variant.attempted)continue;
            if(variant.preparation&&(variant.preparation_textures!=texture_generation||
                                    variant.preparation_arcade!=arcade_textures))
                variant.preparation.reset();
            if(variant.stream_ahead&&!requested_profile){
                // A speculative build can resume on a later frame. Let its
                // geometry job finish before taking the result or rebuilding.
                if(const auto pending=state.pending_meshes.find(resource);pending!=state.pending_meshes.end()){
                    const auto phase=pending->second->phase.load(std::memory_order_acquire);
                    if(phase==MeshPreparation::Phase::Queued||phase==MeshPreparation::Phase::Running)continue;
                }
                if(!stream_budget)stream_budget=stream_world_budget();
                if(current_mode_==16u&&stream_budget->count()>=100000&&(!stream_next||variant.preparation)){
                    stream_next=&variant;
                    stream_selected=bank;
                }
                continue;
            }
            if(!next||variant.preparation||(demand_order&&!next->preparation&&std::tie(variant.last_request,variant.waiting_entries)>
                      std::tie(next->last_request,next->waiting_entries))){
                selected=bank;
                next=&variant;
            }
            if(variant.preparation||(!demand_order&&!state.sliced_bank_pending))break;
        }
        if(next&&(next->preparation||(!demand_order&&!state.sliced_bank_pending)))break;
    }
    if(!requested_profile)state.sliced_bank_pending=false;
    if(!next&&stream_next){next=stream_next;selected=stream_selected;}
    if(!next)return;
    const auto resource=selected->first;
    auto& publication=selected->second;
    auto& owner=*owned_banks_.at(resource);
    if(!publication.bank.asset&&!next->preparation&&!state.pending_meshes.empty()){
        if(auto item=state.pending_meshes.extract(resource)){
            const auto& job=item.mapped();
            auto phase=MeshPreparation::Phase::Queued;
            if(!job->phase.compare_exchange_strong(phase,MeshPreparation::Phase::Cancelled)&&
               phase==MeshPreparation::Phase::Ready&&job->source&&
               (!owner.native_source||owner.native_source==job->source)){
                owner.native_source=job->source;
                // Asset assembly additionally requires the exact source and
                // tests every group's current vertex layout before using it.
                if(job->meshes&&job->meshes->count())
                    state.prepared_meshes.insert_or_assign(resource,job->meshes);
            }
            if(OR2_ENV_ON("OR2_TYPED_BANK_PREPARE_PROFILE"))
                std::fprintf(stderr,"[typed bank async geometry] frame=%u resource=%u phase=%u meshes=%zu\n",
                    frames,resource,unsigned(phase),phase==MeshPreparation::Phase::Ready&&job->meshes?job->meshes->count():0u);
        }
    }
    const auto prepared_meshes=state.prepared_meshes.find(resource);
    const auto revision=publication.revision;
    // Background publication is limited to one variant per frame. The exact
    // startup control publishes only the material requested by the real queue.
    next->attempted=true;
    std::string error;
    using Preparation=render::NativeModelPreparationProfile;
    Preparation samples{};
    auto* timing=OR2_ENV_ON("OR2_TYPED_BANK_PREPARE_PROFILE")?&samples:nullptr;
    const auto started=timing?Preparation::Clock::now():Preparation::Clock::time_point{};
    // A single texture upload, model object or binding mesh remains atomic.
    const bool stream=next->stream_ahead;
    const auto deadline=requested_profile?Preparation::Clock::time_point::max():
        stream?Preparation::Clock::now()+*stream_budget:
        sliced?Preparation::Clock::now()+std::chrono::milliseconds(2):Preparation::Clock::time_point::max();
    const auto report=[&](const char* mode,bool ok){
        if(!timing)return;
        const auto elapsed=Preparation::Clock::now()-started;
        static constexpr std::array<const char*,Preparation::StageCount> names{
            "source","policy","texture-use","texture-select","texture-decode","texture-upload",
            "material-desc","material-create","mesh-create","bindings"};
        std::string phases;
        double accounted=0.0;
        for(std::size_t i=0;i<names.size();++i){
            const auto& stage=samples.stages[i];
            if(!stage.calls)continue;
            const double total=std::chrono::duration<double,std::milli>(stage.total).count();
            const double peak=std::chrono::duration<double,std::milli>(stage.peak).count();
            accounted+=total;
            char phase[96];
            std::snprintf(phase,sizeof(phase)," %s=%.3f/%.3f/%u",names[i],total,peak,unsigned(stage.calls));
            phases+=phase;
        }
        const double total=std::chrono::duration<double,std::milli>(elapsed).count();
        std::fprintf(stderr,"[typed bank prepare] frame=%llu resource=%u revision=%llu mode=%s ok=%u total=%.3f other=%.3f%s\n",
            static_cast<unsigned long long>(runtime::hitch_frame().number),resource,
            static_cast<unsigned long long>(revision),mode,unsigned(ok),total,std::max(0.0,total-accounted),phases.c_str());
    };
    const auto advance_preparation=[&]{
        using Build=render::NativeModelAsset::PmtBuild;
        const auto result=next->preparation->step(deadline,error,timing);
        if(result==Build::Result::Pending){
            next->attempted=false;
            state.sliced_bank_pending=!stream;
            next->preparation_textures=enhancements::texture_packs_generation();
            next->preparation_arcade=enhancements::texture_packs_arcade_chosen();
            report(stream?"stream-slice":"bank-slice",true);
            return false;
        }
        publication.bank.asset=next->preparation->take_asset();
        next->preparation.reset();
        return true;
    };
    const auto publish_result=[&]{
        report(stream?"stream-bank":"bank",bool(publication.bank.asset));
        if(timing&&samples.reused_texture_slots)
            std::fprintf(stderr,"[typed bank textures reused] frame=%u resource=%u slots=%u\n",
                frames,resource,samples.reused_texture_slots);
        if(timing&&prepared_meshes!=state.prepared_meshes.end()&&publication.bank.asset)
            std::fprintf(stderr,"[typed bank geometry reused] frame=%u resource=%u used=%zu prepared=%zu\n",
                frames,resource,publication.bank.asset->prepared_mesh_count(),prepared_meshes->second->count());
        if(!publication.bank.asset)
            std::fprintf(stderr,"[typed models] bank %u revision %llu unavailable: %s\n",
                resource,static_cast<unsigned long long>(revision),error.c_str());
        next->asset=publication.bank.asset;
        if(next->asset&&gameplay_diag::race_mode(current_mode_)&&OR2_ENV_ON("OR2_TYPED_RETAIN_START_TEXTURES"))
            state.prepared_textures.erase(resource);
    };
    if(next->preparation){
        if(advance_preparation())publish_result();
        return;
    }
    std::optional<Preparation::Scope> scene_policy;
    scene_policy.emplace(timing,Preparation::ScenePolicy);
    const auto& profile=next->profile;
    auto policy=bank_policy(profile,resource,state.cube->texture);
    policy.preparation_profile=timing;
    scene_policy.reset();
    if(publication.bank.asset){
        ++state.model_variant_builds;
        unsigned reuse_passes=0u;
#if OR2_GAMEPLAY_DIAGNOSTICS
        if(OR2_ENV_ON("OR2_TYPED_REUSE_NATIVE_MATERIAL_PASSES"))
            reuse_passes=publication.reusable_material_passes(profile);
#endif
        next->asset=render::NativeModelAsset::rebind_materials(publication.bank.asset,policy.passes,error,timing,reuse_passes);
        report(stream?"stream-variant":"variant",bool(next->asset));
        if(timing&&samples.reused_materials)
            std::fprintf(stderr,"[typed bank materials reused] frame=%u resource=%u passes=%u count=%u\n",
                frames,resource,reuse_passes,samples.reused_materials);
        if(!next->asset)
            std::fprintf(stderr,"[typed models] bank %u material variant unavailable: %s\n",resource,error.c_str());
        return;
    }
    ++state.model_bank_builds;
    auto source=[&]{
        const Preparation::Scope scope(timing,Preparation::Source);
        return typed_mesh_source(owner,state,error);
    }();
    if(source){
        scene_policy.emplace(timing,Preparation::ScenePolicy);
        std::vector<render::NativeModelObjectPolicy> objects;
        if(!model_object_policies(*source,owner.post_load,objects,error))source.reset();
        if(source){
            std::shared_ptr<const void> texture_lease=state.cube;
            const auto start_token=resource<<16u;
            const auto end_token=(resource+1u)<<16u;
            const auto first=swapped_originals_406630.lower_bound(start_token);
            const auto last=swapped_originals_406630.lower_bound(end_token);
            const auto reflection_first=reflection_texture_slots_.lower_bound(start_token);
            const auto reflection_last=reflection_texture_slots_.lower_bound(end_token);
            const bool native_reflection=state.reflection_lease&&reflection_first!=reflection_last;
            const auto& file_textures=owner.resources.native_file_textures;
            if(first!=last||native_reflection||!file_textures.empty()){
                auto aliases=std::shared_ptr<ModelTextureAliases>(new ModelTextureAliases{state.resources,state.cube,{},{},{}});
                const auto imports=std::distance(first,last);
                aliases->slots.reserve(imports+(native_reflection?std::distance(reflection_first,reflection_last):0));
                aliases->imported.reserve(imports);
                const auto& bytes=owner.resources.system;
                using pmt_records::pmt_u32;
                const auto table=pmt_u32(bytes,owner.resources.texture_table_24);
                const auto import_slot=[&](std::uint32_t slot,std::uint32_t token){
                    const auto image=t::retain_game_texture(token);
                    if(!image.handle.valid()){
                        error="live PMT slot "+std::to_string(slot)+" has no native image";
                        source.reset();
                        return false;
                    }
                    aliases->imported.push_back(image.handle);
                    aliases->slots.push_back({slot,{image.handle,image.width,image.height,image.faces}});
                    return true;
                };
                if(native_reflection){
                    aliases->reflection=state.reflection_lease;
                    const auto slots=pmt_u32(bytes,8u);
                    for(auto entry=reflection_first;entry!=reflection_last;++entry){
                        const auto slot=*entry&0xffffu;
                        if(slot<slots)aliases->slots.push_back({slot,state.reflection});
                    }
                }
                for(auto entry=first;entry!=last;++entry){
                    if(native_reflection&&reflection_texture_slots_.count(entry->first))continue;
                    const auto slot=entry->first&0xffffu;
                    if(!import_slot(slot,pmt_u32(bytes,table+slot*4u)))break;
                }
                const auto file_slot_count=std::min(std::size_t(pmt_u32(bytes,8u)),file_textures.size());
                for(std::uint32_t slot=0;source&&slot<file_slot_count;++slot){
                    const auto token=start_token|slot;
                    if((native_reflection&&reflection_texture_slots_.count(token))||swapped_originals_406630.count(token))continue;
                    const auto selected=pc_texture_redirect(pmt_u32(bytes,table+slot*4u));
                    const auto& native=file_textures[slot];
                    if(selected&&(selected==native[0]||selected==native[1]))import_slot(slot,selected);
                }
                policy.texture_overrides={aliases->slots.data(),aliases->slots.size()};
                texture_lease=std::move(aliases);
            }
            policy.objects={objects.data(),objects.size()};
            if(prepared_meshes!=state.prepared_meshes.end())policy.prepared_meshes=prepared_meshes->second;
            // A late effect can request an extra slot while this bank is
            // still being installed. Keep its existing images through that rebuild.
            if(const auto textures=state.prepared_textures.find(resource);textures!=state.prepared_textures.end())
                policy.prepared_textures=textures->second;
            policy.texture_cache=&state.texture_cache;
            // The first particle display will ask for these slots. Include
            // them in the initial publication so it does not rebuild meshes.
            const auto prior_slots=publication.slots.size();
            const auto particle_slots=early_particle_texture_slots(resource,owner.resources);
            for(std::uint32_t i=0;i<particle_slots;++i)publication.slots.insert(i);
            if(timing&&publication.slots.size()!=prior_slots)
                std::fprintf(stderr,"[typed particle slots ahead] frame=%u resource=%u slots=%zu\n",
                    frames,resource,publication.slots.size()-prior_slots);
            const std::vector<std::uint32_t> extra(publication.slots.begin(),publication.slots.end());
            policy.extra_texture_slots={extra.data(),extra.size()};
            auto prepared_mips=std::move(owner.resources.native_prepared_mips);
            policy.prepared_mips={prepared_mips.data(),prepared_mips.size()};
            scene_policy.reset();
            if(source){
                if(sliced||stream){
                    next->preparation=render::NativeModelAsset::begin_from_pmt(state.resources,std::move(source),
                        policy,profile.water_mipmaps,std::move(texture_lease),error);
                    if(next->preparation&&!advance_preparation())return;
                }else publication.bank.asset=render::NativeModelAsset::create_from_pmt(state.resources,std::move(source),
                    policy,profile.water_mipmaps,std::move(texture_lease),error);
            }
        }
        scene_policy.reset();
    }
    publish_result();
}

void PcSceneRenderer::request_typed_model_textures(std::uint32_t id,render::typed::View<std::uint32_t> slots){
    if(!typed_models_||(slots.size&&!slots.data))return;
    auto& publication=typed_models_->banks[id];
    bool changed=false;
    for(std::size_t k=0;k<slots.size;++k)changed|=publication.slots.insert(slots.data[k]).second;
    if(changed)publication.invalidate();
}

PcTypedModelBank PcSceneRenderer::typed_model_bank(std::uint32_t id)const{
    if(!typed_models_||render::typed::backend().resources.load(std::memory_order_acquire)!=&typed_models_->resources)
        return {};
    const auto& state=*typed_models_;
    const auto owner=owned_banks_.find(id);
    const auto found=state.banks.find(id);
    if(owner==owned_banks_.end()||found==state.banks.end()||found->second.bank.owner!=&owner->second->resources||
        found->second.revision!=owner->second->resources.native_course_revision)
        return {};
    return found->second.bank;
}

render::typed::TextureHandle PcSceneRenderer::resolve_typed_colour_texture(std::uint32_t token,const PcPmtResources& owner,
        std::shared_ptr<const void>* lifetime){
    using namespace typed_model_detail;
    using pmt_records::pmt_u32;
    const auto slot=token&0xffffu;
    if(!owner.texture_table_24||slot>=pmt_u32(owner.system,8u))return {};
    auto& state=*typed_models_;
    if(state.reflection_lease&&reflection_texture_slots_.count(token)){
        if(lifetime)*lifetime=state.reflection_lease;
        return state.reflection.texture;
    }
    const auto table=pmt_u32(owner.system,owner.texture_table_24);
    const auto original=pmt_u32(owner.system,table+slot*4u);
    if(!original)return {};
    const auto source=pc_texture_redirect(original);
    const bool census=OR2_ENV_ON("OR2_TYPED_MODEL_CENSUS");
    auto& views=state.colour_texture_views;
    if(const auto found=views.find(token);found!=views.end()){
        const auto& view=*found->second;
        if(view.owner==&owner&&view.revision==owner.native_course_revision&&view.source==source){
            if(census)++state.colour_texture_reuses;
            if(lifetime)*lifetime=found->second;
            return view.texture;
        }
        views.erase(found);
    }
    if(source==original&&slot<owner.made_textures.size()&&original==owner.made_textures[slot]){
        if(const auto bank=typed_model_bank(token>>16u);bank.asset){
            const auto texture=bank.asset->texture(slot);
            if(texture.valid()){
                if(lifetime)*lifetime=bank.asset;
                return texture;
            }
        }
    }
    // Bind the exact selected loader image. Only the native sampled view is
    // created here, independent of the source bank's model geometry and policy.
    auto view=std::make_shared<ColourTextureView>(state.resources,owner,source);
    view->texture=t::retain_game_texture(source).handle;
    if(!view->texture.valid())return {};
    const auto texture=view->texture;
    if(lifetime)*lifetime=view;
    views.emplace(token,std::move(view));
    if(census)++state.colour_texture_publications;
    return texture;
}

typed_model_detail::State* PcSceneRenderer::ensure_typed_render_state(){
    if(render_worker_running())return nullptr;
    auto& backend=render::typed::backend();
    auto* resources=backend.resources.load(std::memory_order_acquire);
    if(!resources||!backend.frame.load(std::memory_order_acquire))return nullptr;
    if(!typed_models_){
        auto state=std::make_unique<typed_model_detail::State>(*resources);
        if(!render::typed::register_backend_withdrawal(*resources,this,[](void* owner)noexcept{
            auto& scene=*static_cast<PcSceneRenderer*>(owner);
            scene.flush_->typed_model_flush={};
            scene.typed_models_.reset();
            scene.flush_->owned_reflection.reset();
            if constexpr(render::typed::native_renderer_required)scene.appearance_.release(scene.device_);
        }))return nullptr;
        typed_models_=std::move(state);
    }
    return &typed_models_->resources==resources?typed_models_.get():nullptr;
}

std::optional<bool> PcSceneRenderer::typed_sun_coverage(SunOcclusionShape shape,std::uint32_t& samples)const{
    if(!typed_models_||render_worker_running())return {};
    auto& backend=render::typed::backend();
    auto* frame=backend.frame.load(std::memory_order_acquire);
    auto& query=typed_models_->sun_queries[unsigned(shape)];
    if(!frame||backend.resources.load(std::memory_order_acquire)!=&typed_models_->resources||!query.issued)return {};
    if(shape!=SunOcclusionShape::ScreenSquare){
        const auto bank=owned_banks_.find(0x57u);
        if(bank==owned_banks_.end()||query.bank!=&bank->second->resources||
           query.bank_revision!=bank->second->resources.native_course_revision)return {};
    }
    std::uint64_t coverage{};
    if(!frame->query_result(query.query,coverage))return false;
    samples=std::uint32_t(std::min<std::uint64_t>(coverage,0xffffffffu));
    return true;
}

bool PcSceneRenderer::submit_typed_sun_occlusion(std::uint32_t handle,SunOcclusionShape shape,render::typed::PassDesc pass,
        render::typed::View<render::NativeSpriteVertex> square){
    namespace t=render::typed;
    const bool authored=shape!=SunOcclusionShape::ScreenSquare;
    if(handle!=0x570010u||(authored?square.size!=0u:square.size!=4u||!square.data))return false;
    auto* typed=ensure_typed_render_state();
    if(!typed)return false;
    using namespace d3d9;
    std::optional<t::Cull> cull=t::Cull::None;
    std::optional<t::Compare> compare=t::Compare::LessEqual;
    if constexpr(t::native_renderer_required){
        const auto& raster=render::scene_raster_state();
        if(raster.scissor_enabled||raster.stencil_test||flush_->typed_destination)return false;
        if(authored){cull=raster.cull.value();compare=raster.depth_comparison.value();}
    }else{
        const auto* mirror=device_.state_mirror();
        if(!mirror||mirror->render[RS_SCISSORTESTENABLE]||mirror->render[RS_STENCILENABLE])return false;
        if(authored){
            cull=pc_decode_cull(mirror->render[RS_CULLMODE]);
            compare=pc_decode_compare(mirror->render[RS_ZFUNC]);
        }
        const auto colour=device_.get_render_target(0u);
        const auto depth=device_.get_depth_stencil_surface();
        const bool backbuffer=colour&&depth&&colour==frame_.backbuffer_7d25ec&&depth==frame_.depth_7d25f4;
        if(colour)device_.release(colour);
        if(depth)device_.release(depth);
        if(!backbuffer)return false;
    }
    if(!cull||!compare)return false;

    auto& candidate=typed->sun_queries[unsigned(shape)];
    const auto report=[&](const char* reason){
        if(!candidate.reported){
            candidate.reported=true;
            std::fprintf(stderr,"[typed sun] %s unavailable: %s\n",authored?"authored":"square",reason);
        }
        candidate.issued=false;
        return false;
    };
    if(authored){
        const auto bank=owned_banks_.find(handle>>16u);
        if(bank==owned_banks_.end())return report("bank unavailable");
        auto& owner=*bank->second;
        const auto revision=owner.resources.native_course_revision;
        if(candidate.bank!=&owner.resources||candidate.bank_revision!=revision){
            candidate.reset(typed->resources);
            candidate.bank=&owner.resources;
            candidate.bank_revision=revision;
            const auto published=typed_model_bank(handle>>16u);
            std::string error;
            const auto source=published.asset?nullptr:typed_mesh_source(owner,*typed,error);
            const auto* mesh_source=published.asset?&published.asset->source():source.get();
            if(!mesh_source||!typed_model_detail::prepare_sun_mesh(*typed,candidate,*mesh_source,handle&0xffffu,shape))
                return report(error.empty()?"unsupported authored geometry":error.c_str());
        }
        if(!candidate.mesh.mesh.valid())return false;
    }else if(!candidate.layout.count){
        auto& layout=candidate.layout;
        layout.count=2;layout.strides[0]=sizeof(render::NativeSpriteVertex);
        layout.elements[0]={t::VertexSemantic::ScreenPosition,t::VertexComponent::Float,0,0,4,0};
        layout.elements[1]={t::VertexSemantic::Colour,t::VertexComponent::ColourBgra8,0,0,4,16};
    }

    const auto raster_key=(std::uint32_t(*cull)<<8u)|std::uint32_t(*compare);
    if(candidate.raster_key!=raster_key){
        if(candidate.material.valid())typed->resources.release(candidate.material);
        t::MaterialDesc material;
        material.program=t::ProgramKind::Shadow;
        material.model_function.vertex.family=t::AuthoredVertexFamily::Fixed;
        material.model_function.vertex.function=authored?1u:2u;
        material.layout=candidate.layout;
        auto& raster=material.raster;
        raster.cull=*cull;
        raster.depth_comparison=*compare;
        raster.depth_write=false;
        raster.colour_write=0u;
        candidate.material=typed->resources.create_material(material);
        candidate.raster_key=raster_key;
    }
    if(!candidate.material.valid())return report("depth material refused");
    if(!candidate.query.valid())candidate.query=typed->resources.create_query();
    if(!candidate.query.valid())return report("query refused");

    std::shared_ptr<const t::ModelSubmission> model;
    std::shared_ptr<t::SpriteSubmission> quad;
    if(authored){
        render::NativeModelSubmission submission(t::Family::Sky);
        t::TransformRecord transform;
        transform.clip=driving::pc_d3dx_matrix_transpose(render_state::load(globals_.transform().world_view_projection));
        t::Instance instance;
        instance.transform=submission.transform(transform);
        auto draw=candidate.mesh;
        draw.material=candidate.material;
        submission.draw(draw,submission.instance(instance));
        model=submission.close();
    }else{
        quad=std::make_shared<t::SpriteSubmission>();
        quad->family=t::Family::Sky;
        quad->vertices.assign(square.data,square.data+square.size);
        t::SpriteDraw draw;
        draw.material=candidate.material;
        draw.vertex_count=4u;
        quad->draws.push_back(draw);
    }
    auto* frame=t::backend().frame.load(std::memory_order_acquire);
    pass.colour.target=pass.depth.target=typed->resources.back_buffer();
    if(!frame||!frame->begin_pass(pass,{}))return report("pass refused");
    const auto began=frame->begin_query(candidate.query);
    const bool recorded=began&&(authored?frame->submit_models(std::move(model)):frame->submit_sprites(std::move(quad)));
    const bool ended_query=began&&frame->end_query();
    const auto ended_pass=frame->end_pass();
    if(!recorded||!ended_query||!ended_pass)return report("query draw refused");
    if(!candidate.issued){
        candidate.issued=true;
        std::fprintf(stderr,"[typed sun] %s coverage active\n",authored?"authored":"square");
    }
    return true;
}

bool PcSceneRenderer::flush_typed_models(PcFlushContext& flush,const PcRenderQueue& queue,
        const std::vector<std::uint32_t>& order){
    using namespace typed_model_detail;
    using namespace d3d9;
    auto& state=*typed_models_;
    const auto layer=frame_.layer_7d25f0;
    if(!queue.count||layer>=state.queue_census.size())return false;
    State::QueueCensus* census=nullptr;
    State::ModeCensus* mode_census=nullptr;
    if(OR2_ENV_ON("OR2_TYPED_MODEL_CENSUS")){
        census=&state.queue_census[layer];
        mode_census=&state.mode_census[current_mode_];
        ++mode_census->offered;
        ++census->queues;
        census->entries+=queue.count;
        census->live_overrides+=!queue.undo.empty();
        for(unsigned k=0;k<queue.count;++k){
            const auto& entry=queue.entries.at(k);
            census->resources.insert(entry[4]);
            census->styles|=entry[13];
        }
    }
    const auto report=[&](const char* reason){
        auto& last=state.reported_frames[layer];
        if(!last||std::uint64_t(frames)+1u-last>=120u){
            last=std::uint64_t(frames)+1u;
            std::fprintf(stderr,"[typed models] frame %u layer %u: %s\n",frames,layer,reason);
        }
    };
    const auto reject=[&](const char* reason,const char* detail=nullptr){
#if OR2_GAMEPLAY_DIAGNOSTICS
        if(pc_compatibility_draw_trace::enabled())pc_compatibility_draw_trace::current.refusal=reason;
#endif
        if(census){
            auto& rejected=census->rejections[reason];
            if(++rejected.queues==1u){
                rejected.first_frame=frames;
                if(detail)rejected.first_detail=detail;
            }
            rejected.last_frame=frames;
            rejected.entries+=queue.count;
        }
        if(detail)report(detail);
        return false;
    };
    const auto mask=render::typed::native_renderer_required?0u:OR2_ENV_COUNT("OR2_TYPED_MODEL_LAYERS");
    const auto layers=mask?mask:render::typed::all_requested()?~0u:1u<<6u;
    if(!flush.typed_destination&&!(layers&(1u<<layer)))return reject("Layer disabled");
    auto* frame=t::backend().frame.load(std::memory_order_acquire);
    if(!frame||t::backend().resources.load(std::memory_order_acquire)!=&state.resources)return reject("Native backend unavailable");
    const PcD3D9StateDevice* mirror=nullptr;
    if constexpr(!t::native_renderer_required){
        mirror=device_.state_mirror();
        if(!mirror)return reject("Render state unavailable","render state is unavailable");
    }
    const bool stencil_active=t::native_renderer_required?render::scene_raster_state().stencil_test!=0u:
        mirror->render[RS_STENCILENABLE]!=0u;
    if(census){census->stencil_queues+=stencil_active;census->target_queues+=flush.typed_destination!=nullptr;}
    if(!render::typed::native_renderer_required&&stencil_active&&OR2_ENV_ON("OR2_TYPED_STENCIL_REFERENCE"))
        return reject("Stencil reference","stencil reference requested");
    const auto stencil=[&]{
        if constexpr(t::native_renderer_required)return model_stencil(render::scene_raster_state());
        else return model_stencil(*mirror);
    }();
    if(!stencil)return reject("Unsupported stencil state","unavailable stencil comparison or operation");
    const auto last_texture=t::native_renderer_required?render::scene_texture_state().texture_tokens[3]:mirror->textures[3];
    if(last_texture)return reject("External stage 3 texture","external stage 3 texture is not prepared");
    if(!render::typed::native_renderer_required&&!flush.typed_destination){
        const auto colour=device_.get_render_target(0u);
        const auto depth=device_.get_depth_stencil_surface();
        const bool backbuffer=colour==frame_.backbuffer_7d25ec&&depth==frame_.depth_7d25f4;
        if(colour)device_.release(colour);
        if(depth)device_.release(depth);
        if(!backbuffer)return reject("Offscreen destination","offscreen destination");
    }

    const auto& pixel=globals_.pixel();
    const auto& tail=pixel.stage[3];
    const auto& op=tail.entry[0];
    // The matched ps_1_1 and ps_1_4 fragments for these pairs consist only
    // of the version and end tokens. Keep the original nine-slot budget.
    const bool neutral_colour=tail.colour_count==0u||
        (tail.colour_count==1u&&op.colour_op==0x0c200000u&&op.colour_arg==0xc0u);
    const bool neutral_alpha=tail.alpha_count==0u||
        (tail.alpha_count==1u&&op.alpha_op==0x1c301010u&&op.alpha_arg==0xc0u);
    if(!neutral_colour||!neutral_alpha||pixel.texture[3].bound){
        char message[160];
        std::snprintf(message,sizeof(message),"course combiner tail c=%u:%08x/%08x a=%u:%08x/%08x bound=%u",
            tail.colour_count,op.colour_op,op.colour_arg,tail.alpha_count,op.alpha_op,op.alpha_arg,pixel.texture[3].bound);
        return reject("Course combiner tail",message);
    }
    using enhancements::Tweak;
    using enhancements::tweak_on;
    std::optional<t::Compare> z_compare,alpha_compare;
    bool z_enable{},alpha_enable{};
    if constexpr(t::native_renderer_required){
        const auto& raster=render::scene_raster_state();
        z_enable=raster.depth_test!=0u;alpha_enable=raster.alpha_test!=0u;
        z_compare=raster.depth_comparison.value();alpha_compare=raster.alpha_comparison.value();
    }else{
        const auto& raster=mirror->render;
        z_enable=raster[RS_ZENABLE]!=0u;alpha_enable=raster[RS_ALPHATESTENABLE]!=0u;
        z_compare=pc_decode_compare(raster[RS_ZFUNC]);alpha_compare=pc_decode_compare(raster[RS_ALPHAFUNC]);
    }
    if(!z_compare||!alpha_compare)return reject("Unsupported depth or alpha comparison","unavailable depth or alpha comparison");
    Profile profile{{globals_.pass(0),globals_.pass(1)},z_enable,alpha_enable,*z_compare,*alpha_compare,
        enhancements::tweak_anisotropy(),std::max(tail.colour_count,tail.alpha_count),
        car_lighting_pc_,tweak_on(Tweak::WaterMipmaps),
        tweak_on(Tweak::XboxLighting),tweak_on(Tweak::ArcadeTextures),enhancements::glow_exposure_on(),globals_.pixel_shader_14(),
        tweak_on(Tweak::DoubleSideShadingFix),tweak_on(Tweak::CourseGeometryFixes)};
    profile.arcade_light_range=enhancements::arcade_light_range();
    profile.stencil=*stencil;
    const auto this_frame=std::uint64_t(frames)+1u;
    if(state.profile_frame!=this_frame){
        state.profile_frame=this_frame;
        if(state.default_profile&&state.default_profile->bank_options()!=profile.bank_options()){
            state.stream_alpha_profile.reset();
            state.stream_world_profile.reset();
            state.stream_world_frame=0;
            for(auto& [id,publication]:state.banks){
                publication.variants.clear();
                publication.invalidate();
            }
        }
        state.default_profile=profile;
    }else if(state.default_profile->bank_options()!=profile.bank_options()){
        return reject("Bank settings changed","bank settings changed during the frame");
    }

    constexpr auto sky_style=pmt_records::DrawFlagCubeSky|pmt_records::DrawFlagCubeSkyFade;
    constexpr auto near_style=pmt_records::DrawFlagNearGlass|pmt_records::DrawFlagNearPart;
    const auto supported_style=1u|(flush.typed_destination?sky_style:near_style);
    const bool rescan_banks=OR2_ENV_ON("OR2_TYPED_BANK_DISCOVERY_REFERENCE");
    const bool trace_bank_waits=OR2_ENV_ON("OR2_TYPED_BANK_WAIT_TRACE");
    static const bool exact_visible=render::typed::family_requested("OR2_TYPED_VISIBLE_BANK_SYNCHRONOUS");
    const bool prepare_now=exact_visible||
        (current_mode_==13u&&OR2_ENV_ON("OR2_TYPED_START_EXACT_BANKS"));
    std::vector<PcTypedModelBankSelection> selected_banks;
    const auto bank_key=[](std::uint32_t resource,PcTypedModelView view){
        return (std::uint64_t(resource)<<2)|unsigned(view);
    };
    const auto selection=[&](std::uint64_t key){
        return std::find_if(selected_banks.begin(),selected_banks.end(),[&](const auto& selected){return selected.key==key;});
    };
    bool prepared=true;
    const auto publish_bank=[&](std::uint64_t key,PcTypedModelBank& bank){
#if OR2_GAMEPLAY_DIAGNOSTICS
        OR2_PERF_ZONE("typed model bank selection");
#endif
        const auto resource=std::uint32_t(key>>2u);
        auto material_profile=profile;
        material_profile.view=PcTypedModelView(key&3u);
        auto& publication=state.banks[resource];
        if(prepare_now){
            // A callback can change a live bank after frame-start preparation.
            // Check its revision before testing the old variant's attempted bit.
            const auto found=owned_banks_.find(resource);
            if(found!=owned_banks_.end()){
                const auto& owner=found->second->resources;
                if(publication.bank.owner!=&owner||publication.revision!=owner.native_course_revision)
                    publication.invalidate(&owner,owner.native_course_revision);
            }
        }
        const auto waiting_entries=OR2_ENV_ON("OR2_TYPED_BANK_DEMAND_ORDER")?queue.count:0u;
        auto& material=publication.request(material_profile,this_frame,waiting_entries);
        if(material.stream_ahead){
            if(trace_bank_waits)std::fprintf(stderr,"[typed bank stream demand] frame=%u resource=%u ready=%u\n",
                frames,resource,unsigned(bool(material.asset)));
            material.stream_ahead=false;
            if(!material.asset)material.attempted=false;
        }
        if(prepare_now&&!material.asset&&!material.attempted){
#if OR2_GAMEPLAY_DIAGNOSTICS
            if(OR2_ENV_ON("OR2_TYPED_MATERIAL_PROFILE_KEY_CENSUS")){
                const auto equivalent=std::find_if(publication.variants.begin(),publication.variants.end(),
                    [&](const auto& variant){
                        if(!variant.asset)return false;
                        auto candidate=material_profile;
                        // Queue emission still decides whether either pass runs.
                        for(std::size_t pass=0;pass<candidate.passes.size();++pass)
                            candidate.passes[pass].enabled=variant.profile.passes[pass].enabled;
                        return candidate==variant.profile;
                    });
                if(equivalent!=publication.variants.end())
                    std::fprintf(stderr,"[typed bank profile reuse] frame=%u resource=%u view=%u entries=%u\n",
                        frames,resource,unsigned(material_profile.view),queue.count);
                if(const auto mask=publication.reusable_material_passes(material_profile))
                    std::fprintf(stderr,"[typed bank material pass reuse] frame=%u resource=%u view=%u passes=%u\n",
                        frames,resource,unsigned(material_profile.view),mask);
            }
#endif
            if(trace_bank_waits)
                std::fprintf(stderr,"[typed bank exact request] frame=%u mode=%u layer=%u resource=%u view=%u entries=%u\n",
                    frames,current_mode_,layer,resource,unsigned(material_profile.view),queue.count);
            prepare_typed_model_banks(resource,&material_profile);
        }
        bank=typed_model_bank(resource);
        if(trace_bank_waits&&(!bank.asset||!material.asset)){
            const auto owner=owned_banks_.find(resource);
            const auto revision=owner==owned_banks_.end()?0ull:
                static_cast<unsigned long long>(owner->second->resources.native_course_revision);
            std::fprintf(stderr,"[typed bank wait] frame=%u hitch=%llu layer=%u resource=%u revision=%llu view=%u entries=%u stage=%s variants=%zu attempted=%u\n",
                frames,static_cast<unsigned long long>(runtime::hitch_frame().number),layer,resource,revision,unsigned(material_profile.view),queue.count,
                owner==owned_banks_.end()?"missing-owner":bank.asset?"material":"geometry",publication.variants.size(),unsigned(material.attempted));
        }
        if(bank.asset)bank.asset=material.asset;
        prepared&=bool(bank.asset);
    };
    std::array<std::uint64_t,3> last_keys{~0ull,~0ull,~0ull};
    std::uint64_t bank_searches=0;
    const auto discover_bank=[&](std::uint32_t resource,PcTypedModelView view){
        const auto key=bank_key(resource,view);
        if(!rescan_banks){
            auto& last=last_keys[unsigned(view)];
            if(last==key)return;
            last=key;
        }
        if(census)++bank_searches;
        if(selection(key)!=selected_banks.end())return;
        selected_banks.push_back({key,{}});
        if(rescan_banks)publish_bank(key,selected_banks.back().bank);
    };
    const auto discover_entry=[&](const auto& entry){
        if(entry[13]&sky_style)discover_bank(entry[4],PcTypedModelView::ReflectionSky);
        else{
            discover_bank(entry[4],PcTypedModelView::Ordinary);
            if(entry[13]&near_style)discover_bank(entry[4],PcTypedModelView::NearCamera);
        }
    };
    bool has_near=false;
    for(unsigned k=0;k<queue.count;++k){
        const auto& entry=queue.entries[k];
        const auto flags=entry[13];
        if(flags&~supported_style)return reject("Unsupported model style","special view needs a separate native material");
        has_near|=(flags&near_style)!=0u;
        if(!rescan_banks)discover_entry(entry);
    }
    if(census)census->near_queues+=has_near;
    if(!render::typed::native_renderer_required&&has_near&&OR2_ENV_ON("OR2_TYPED_NEAR_REFERENCE"))
        return reject("Near camera reference","near camera reference requested");
    // Keep material requests in first-use order and publish only after validating the complete queue.
    if(rescan_banks){
        for(unsigned k=0;k<queue.count;++k)discover_entry(queue.entries.at(k));
    }else{
        for(auto& [key,bank]:selected_banks)publish_bank(key,bank);
    }
    if(census){
        census->bank_scan_entries+=std::uint64_t(queue.count)*(rescan_banks?2u:1u);
        census->bank_searches+=bank_searches;
        census->bank_requests+=selected_banks.size();
    }
    if(!prepared)return reject("Material bank pending","waiting for the visible bank material variants");

    PcTypedModelQueue native{*frame};
#if OR2_GAMEPLAY_DIAGNOSTICS
    if(layer==5u&&!flush.typed_destination&&OR2_ENV_ON("OR2_TYPED_WORLD_DRAW_CENSUS"))
        native.world_draw_census=&state.world_draw_census;
    if(!native.world_draw_census&&current_mode_==16u&&layer==5u&&!stencil_active&&!has_near&&!flush.typed_destination&&
       OR2_ENV_ON("OR2_TYPED_COURSE_LAYOUT_REUSE"))
        native.retained_course_layout=&state.retained_course_layout;
#endif
    if(OR2_ENV_ON("OR2_TYPED_QUEUE_BANK_VIEWS")
#if OR2_GAMEPLAY_DIAGNOSTICS
       ||native.retained_course_layout
#endif
       )
        native.prepared_banks={selected_banks.data(),selected_banks.size()};
    if(OR2_ENV_ON("OR2_TYPED_QUEUE_BANK_CENSUS"))
        native.bank_census=&state.model_bank_census;
    if(OR2_ENV_ON("OR2_TYPED_TEXCOORD_CENSUS"))
        native.texture_coordinate_census=&state.texture_coordinate_census;
    if(OR2_ENV_ON("OR2_TYPED_MODEL_INVERSE_CACHE")&&flush.g.world_inverse_cache.prepare())
        native.inverse_cache=&flush.g.world_inverse_cache;
    if(OR2_ENV_ON("OR2_TYPED_MODEL_INVERSE_CENSUS"))
        native.inverse_census=&state.model_inverse_census;
    if(flush.typed_destination)native.destination=*flush.typed_destination;
    else{
        const auto target=state.resources.back_buffer();
        native.destination.colour.target=target;
        native.destination.depth.target=target;
        render::typed::set_pass_viewport(native.destination,pc_render_viewport(device_));
    }
    // Release model passes also use the layer to select compact shaders and prove sun-glow elision.
    native.destination.diagnostic_layer=std::uint8_t(layer);
    PcNativePassStatus status;
    native.pass=pc_native_pass_block(globals_,device_,&status);
    native.specular_lighting_scale=pc_native_pass_lighting_scale(true);
    if(!status.fog_available)return reject("Fog unavailable","pass fog is unavailable");
    const auto seeds=pc_native_pass_seeds(globals_);
    native.inverse_carry=seeds.inverse_world;
    native.specular_carry=seeds.specular;
    native.fourth_texture_matrix=seeds.texture_matrices[3];
    for(unsigned k=0;k<16u;++k)
        native.projected_texture_matrix[k]=render_state::f32(pc_shader_data_u32(0x61e710u+k*4u));
    for(auto& colour_policy:native.colour_policy){
        colour_policy.alpha_scale=native.pass.reflection_alpha;
        colour_policy.lighting_scale=native.pass.lighting_scale;
    }
    native.bank=[&](std::uint32_t id){
        if(const auto found=selection(bank_key(id,PcTypedModelView::Ordinary));found!=selected_banks.end())return found->bank;
        request_typed_model_textures(id,{});
        return typed_model_bank(id);
    };
    native.styled_bank=[&](std::uint32_t id,PcTypedModelView view){
        const auto found=selection(bank_key(id,view));
        return found!=selected_banks.end()?found->bank:PcTypedModelBank{};
    };
    if(render::typed::native_renderer_required||!OR2_ENV_ON("OR2_TYPED_COLOUR_TEXTURE_REFERENCE"))
        native.colour_texture=[this](std::uint32_t token,const PcPmtResources& owner){
            return resolve_typed_colour_texture(token,owner);
        };
    std::string error;
    bool accepted=false;
    std::optional<t::SubmitResult> delegated;
#if OR2_GAMEPLAY_DIAGNOSTICS || defined(__SWITCH__)
    const bool source_eligible=t::native_renderer_required&&current_mode_==16u&&!has_near&&!stencil_active;
    // Only the first model flush of a reflection face can own its pending clear.
    const bool owns_reflection_clear=flush.typed_pending_clear&&
        flush.typed_destination==&flush.typed_pending_clear->pass&&native.destination.clear_colour;
#if OR2_GAMEPLAY_DIAGNOSTICS
    State::ModelSourceCensus* source=nullptr;
    if(source_eligible&&!native.world_draw_census){
        if(!flush.typed_destination){
            if(layer==5u&&OR2_ENV_ON("OR2_TYPED_DEFERRED_MODEL_BUILD"))source=&state.world_sources;
            if(layer==8u&& &queue==&opaque_&&OR2_ENV_ON("OR2_TYPED_DEFERRED_LAYER8_BUILD"))
                source=&state.layer8_sources;
        }else if(owns_reflection_clear&&OR2_ENV_ON("OR2_TYPED_DEFERRED_REFLECTION_BUILD")){
            source=&state.reflection_sources;
        }
    }
    const bool submit_source=source!=nullptr;
#else
    const bool world_source=layer==5u&&!flush.typed_destination;
    const bool submit_source=source_eligible&&(world_source||owns_reflection_clear)&&frame->model_source_ready();
#endif
    if(submit_source){
        native.hold_colour_texture=[this](std::uint32_t token,std::shared_ptr<const void>& lifetime){
            const auto owner=owned_banks_.find(token>>16u);
            if(owner==owned_banks_.end())return t::TextureHandle{};
            return resolve_typed_colour_texture(token,owner->second->resources,&lifetime);
        };
#if OR2_GAMEPLAY_DIAGNOSTICS
        ++source->offered;
#endif
        delegated=pc_try_submit_typed_model_source(flush,queue,order,native,
            {selected_banks.data(),selected_banks.size()},error,accepted);
#if OR2_GAMEPLAY_DIAGNOSTICS
        if(accepted){
            ++source->accepted;
            source->entries+=queue.count;
        }
#if defined(OR2_DEV_REPLAY)
        if(source==&state.layer8_sources){
            static const auto probe=OR2_ENV_COUNT("OR2_TYPED_LAYER8_SOURCE_SAMPLE");
            if(probe){
                const auto sample=model_lighting_trace::replay_sample.load(std::memory_order_relaxed);
                if(sample>=probe&&sample-probe<8u)
                    std::fprintf(stderr,"[typed layer 8 offer] sample=%u entries=%u live-alpha=%u accepted=%u\n",
                        sample,queue.count,unsigned(!queue.undo.empty()),unsigned(accepted));
            }
        }
#endif
#endif
    }
#endif
    const auto result=delegated?*delegated:pc_submit_typed_model_queue(flush,queue,order,native,error,&accepted);
    if(!result&&flush.typed_destination_failed)*flush.typed_destination_failed=true;
    if(accepted&&current_mode_==16u&&layer==5u&&!stencil_active&&!flush.typed_destination&&!has_near&&stream_world_preparation_requested()){
        state.stream_world_profile=profile;
        state.stream_world_frame=this_frame;
    }
    if(accepted&&current_mode_==16u&&layer==6u&&!stencil_active&&!flush.typed_destination&&!has_near&&
       !state.stream_alpha_profile&&stream_world_preparation_requested()&&!OR2_ENV_ON("OR2_TYPED_STREAM_ALPHA_REFERENCE")){
        state.stream_alpha_profile=profile;
        unsigned queued=0;
        for(auto& [resource,owner]:owned_banks_){
            if constexpr(prepare_stage_and_traffic_by_default){
                if(resource!=shared_traffic_model_bank)continue;
            }else if(OR2_ENV_ON("OR2_TYPED_STREAM_ALPHA_BANKS_AHEAD")){
                static const auto selected=selected_model_banks("OR2_TYPED_STREAM_ALPHA_BANKS_AHEAD",true);
                if(!selected.count(resource))continue;
            }
            auto& publication=state.banks[resource];
            if(!publication.variants.empty())continue;   // drawn already (or requested): its own profiles apply
            publication.invalidate(&owner->resources,owner->resources.native_course_revision);
            publication.request(profile,this_frame).stream_ahead=true;++queued;
            queue_typed_model_geometry(resource,*owner);
        }
        if(OR2_ENV_ON("OR2_TYPED_BANK_WAIT_TRACE"))
            std::fprintf(stderr,"[typed bank alpha ahead] frame=%u banks=%u\n",frames,queued);
    }
    if(accepted&&census){
        ++mode_census->accepted;
        ++census->accepted;
        census->accepted_entries+=queue.count;
        census->stencil_accepted+=stencil_active;
        census->target_accepted+=flush.typed_destination!=nullptr;
        census->near_accepted+=has_near;
    }
    if(!result&&!accepted)return reject("Native queue rejected",error.c_str());
    if(census&&!accepted){++census->empty;census->empty_entries+=queue.count;}
    const auto* message=accepted?"submitted live gameplay model queue":"model queue has no draws";
    report(result?message:error.c_str());
    return true;
}
PcSceneRenderer::PcSceneRenderer(PcSceneServices& device):device_(device),matrix_arena_(64u*64u),
    matrices_{Bytes(matrix_arena_.data(),matrix_arena_.size()),0,0,64}{
    if constexpr(render::typed::native_renderer_required){
        pc_scene_effect_transforms()={};
        pc_scene_effect_lighting()={};
        pc_scene_effect_pipeline()={};
        render::scene_raster_state()={};
        render::scene_texture_state()={};
        render::scene_texture_state().retain_texture_tokens=device_.retains_bound_texture_tokens();
    }
    rendered_arcade_models_=enhancements::tweak_on(enhancements::Tweak::ArcadeModels);
    flush_=std::make_unique<PcFlushContext>(PcFlushContext{device_,globals_,
        [this](std::uint32_t r)->PcPmtResources*{auto it=banks_.find(r);return it==banks_.end()?nullptr:it->second;},
        pc_colour_list_alt_408c80,1});
#if OR2_GAMEPLAY_DIAGNOSTICS || defined(__SWITCH__)
    flush_->capture_colour_list=[](std::uint32_t list,std::uint32_t id_high,std::uint32_t index,
            std::vector<PcColourListValue>& answers){
        pc_capture_colour_list(list,id_high,index,pc_shader_data_u32,answers);
    };
#endif
#if OR2_GAMEPLAY_DIAGNOSTICS
    flush_->colour_list_key_mask=[](std::uint32_t list){
        return pc_colour_list_key_mask(list,pc_shader_data_u32);
    };
#endif
    flush_->material_programs_safe=true;
#if OR2_GAMEPLAY_DIAGNOSTICS
    flush_->compatibility_trace_layer=&frame_.layer_7d25f0;
#endif
    flush_->surface_buffers_safe=true;
    flush_->shader_cache=&shader_cache_;
    driving::pc_matrix_identity(matrices_);
    queue_=std::make_unique<PcRenderContext>(PcRenderContext{opaque_,alpha_,view_,matrices_,
        [this](std::uint32_t r)->const PcModelBank*{auto it=owned_banks_.find(r);return it==owned_banks_.end()?nullptr:&it->second->model;},7});
    camera_live_fe8_.resize(0x64c);camera_live_bb0_.resize(0x438);camera_live_750_.resize(0x5460);
    queue_->immediate_8999b0=1;
    queue_->flush_4052c0=[this]{render_queue_flush_4052c0(*flush_,*queue_);};
    // 40E4B0 -> 404250 once the device exists (render/stage defaults, 40F6B0,
    // 405160, fixed pixel shaders, normalisation cube map, shadow targets).
    renderer_init_gaps=renderer_init_404250(*flush_,*queue_,frame_.layer_7d25f0);
    // 418080: 40E4D0(".\outrun2006.ini") before the device; its DX/WINDOWED dword is 95AF08
    // (byte 1 = the glare switch 95AF09). 417855: 414CE0 after the device.
    // Port: sky_glow (enhancements/tweaks.hpp) sets the glare switch 95AF09 when the ini leaves it at 0.
    {const auto& ini=pc_config_ini();windowed_95af08_=enhancements::tweak_windowed_95af08(ini.windowed_95af08);globals_.w(0x95af08)=windowed_95af08_;
     glare_width_740c8c=ini.width_set?ini.width_740c8c:[]{float f;const auto u=exe_image_u32(0x740c8cu);std::memcpy(&f,&u,4);return f;}();}
    sky_glow_active_=enhancements::sky_glow_on();
    glare_init_414ce0(*flush_,glare_inputs());
    save_glare_resources();
    // 7D2614 freezes the animation clock; an initialized native device is
    // not a reason to freeze animated vertices (bird wings, flags, water).
    frame_.device_ready_7d2614=0;
}
PcGlareInputs PcSceneRenderer::glare_inputs(){
    PcGlareInputs in;in.screen_740c94=1.f;in.screen_740c98=1.f;in.width_740c8c=glare_width_740c8c;
    in.glare_95af09=std::uint8_t(windowed_95af08_>>8);   // the main thread's copy: no render worker fence
    in.event_flags_79fcd5=events_?events_->slots[397].flags:std::uint8_t(0);
    return in;
}
namespace {
constexpr std::array<std::uint32_t,8> GlareSlots{0x8a8c14u,0x8a8c10u,0x8a8c68u,0x8a8c6cu,0x8a8c70u,0x8a8c64u,0x8a8c0cu,0x8a8c60u};
}
void PcSceneRenderer::save_glare_resources(){
    auto& saved=glare_resources_[sky_glow_active_?1:0];
    for(unsigned i=0;i<GlareSlots.size();++i)saved.handles[i]=globals_.w(GlareSlots[i]);
    saved.half=globals_.sky_reduce_half;saved.initialized=true;
}
void PcSceneRenderer::select_glare_resources(bool glow){
    if(glow==sky_glow_active_)return;
    save_glare_resources();sky_glow_active_=glow;
    const auto windowed=enhancements::tweak_windowed_95af08(pc_config_ini().windowed_95af08);
    globals_.put_byte(0x95af09,std::uint8_t(windowed>>8));
    windowed_95af08_=(windowed_95af08_&~0xff00u)|(windowed&0xff00u);
    const auto& saved=glare_resources_[glow?1:0];
    for(unsigned i=0;i<GlareSlots.size();++i)globals_.w(GlareSlots[i])=saved.handles[i];
    globals_.sky_reduce_half=saved.half;
    // Keep both target sets until renderer shutdown. Besides avoiding repeat
    // allocation/compilation, this bounds memory on backends whose release is
    // deferred to shutdown (Switch). The GPU may still be reading the old set.
    if(!saved.initialized){glare_init_414ce0(*flush_,glare_inputs());save_glare_resources();}
}
void PcSceneRenderer::stop_model_switch(){
    if(model_switch_)model_switch_->cancel.store(true,std::memory_order_relaxed);
    if(model_switch_thread_.joinable()){
        model_switch_thread_.join();
        if constexpr(gameplay_diag::Built)
            std::fprintf(stderr,"[arcade_models] reload worker joined at shutdown\n");
    }
    model_switch_.reset();
}
PcSceneRenderer::~PcSceneRenderer(){
    stop_model_switch();
    render_worker_fence();
    if constexpr(render::typed::native_renderer_required)pc_clear_texture_bindings(device_);
    render::typed::unregister_backend_withdrawal(this);
    typed_models_.reset();
    flush_->owned_reflection.reset();
    if(static_material_active_)retire_static_material_control();
    try{retire_prepared_recipes();}catch(...){OR2_PORT_FAULT();}
    appearance_.release(device_);
    enhancements::set_arcade_models_rendering_override(this,-1);
    save_glare_resources();
    auto in=glare_inputs();in.glare_95af09=1; // release all owned sets, even when the active mode is OFF
    for(const auto& saved:glare_resources_)if(saved.initialized){
        for(unsigned i=0;i<GlareSlots.size();++i)globals_.w(GlareSlots[i])=saved.handles[i];
        globals_.sky_reduce_half=saved.half;
        glare_release_414df0(*flush_,in);   // 417ECA
    }
    for(const auto& swap:pending_swaps_406630)pc_release_texture_reference(device_,swap.second);
}
void PcSceneRenderer::prepare_native_pass_resources(){
    if constexpr(render::typed::native_renderer_required)return;
    const bool traversal=render_worker_running()&&pc_native_pass_traversal_enabled()&&
        flush_->native_pass_traversal_frame.authorizes(&globals_);
    const bool serial=!render_worker_running()&&flush_->persistent_course_allowed;
    if(!g_native_scene_submission||(!serial&&!traversal)||render_worker_thread())return;
    // Explicit ownership before even reading mutable Producer/publisher state.
    // This first candidate makes no zero-extra-fence claim.
    PcNativePassTraversalColdScope cold(traversal);
    PcNativePassTraversalOptionsScope options(traversal?&flush_->native_pass_traversal_frame.options:nullptr);
    auto* legacy=device_.native_course_transport();auto* target=legacy?legacy->native_pass_transport():nullptr;
    if(!target||!target->publication_epoch()||(target->pass_capabilities()&native_pass_api::RequiredCapabilities)!=native_pass_api::RequiredCapabilities)return;
    if(!globals_.native_pass_scratch)globals_.native_pass_scratch=std::make_shared<PcNativePassProducer>();
    auto& work=*globals_.native_pass_scratch;
    const auto preparation=work.preparation_decision(globals_,*target);
    if(preparation==PcNativePassProducer::PreparationDecision::DeferredWrite)return;
    // Four named runtime handles are independent of the bank/compiler key.
    // This stage is cold on change; steady frames only compare their exact key.
    (void)work.prepare_runtime_texture_roles(*flush_,*target);
    if(preparation!=PcNativePassProducer::PreparationDecision::Rebuild)return;
    const auto start=std::chrono::steady_clock::now();
    std::vector<PcPmtResources*> live;live.reserve(owned_banks_.size());
    for(auto& item:owned_banks_)live.push_back(&item.second->resources);
    work.prune_sources(live,*target);
    // This is a disclosed preparation stage, after load/post-load/settings
    // mutations settle. It is never called by a queue or material lookup.
    for(auto& item:owned_banks_){++work.counts.preparation_banks;
        try{if(!work.prepare_bank(*flush_,item.second->resources,item.first,*target))++work.counts.preparation_failures;}
        catch(...){++work.counts.preparation_failures;}
    }
    try{if(!work.prepare_closure(*flush_,*target))++work.counts.preparation_failures;}
    catch(...){++work.counts.preparation_failures;}
    work.preparation_complete(globals_,*target,std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now()-start).count()));
}
void PcSceneRenderer::retire_prepared_recipes(){
    flush_->prepared_recipes=nullptr;
    if(prepared_recipes_){
        render_worker_fence();
        // The cached pointer may name a destroyed renderer after an API switch.
        // Only the current live transport is queried; old owners were retired
        // by their relay before adoption or destruction.
        const auto current=device_.prepared_recipe_support();
        if(current.transport)current.transport->retire_prepared_owners();
        prepared_recipes_.reset();
    }
    prepared_recipe_failed_transport_=nullptr;prepared_recipe_failed_namespace_=0;
}
void PcSceneRenderer::prepare_recipe_frame(bool eligible){
    flush_->prepared_recipes=nullptr;
    if(!eligible||!g_render_cpu_shape_fast||g_render_cpu_layers_fast||g_object_constants_lazy||g_surface_batches||g_ordered_material_programs||g_ordered_material_validate||
       pc_perf_enabled().load(std::memory_order_relaxed)||cpu_attribution::enabled()||runtime_attribution_enabled()||
       !gameplay_diag::surface_batch_diagnostics_allowed()||!enhancements::sky_glow_on())return;
    if(prepared_recipes_&&prepared_recipes_->retire_requested)retire_prepared_recipes();
    const auto support=device_.prepared_recipe_support();
    constexpr auto Required=PcPreparedRecipeStateSettersNoThrow|PcPreparedRecipeOwnedTransport;
    if((support.flags&Required)!=Required||!support.transport||!support.namespace_cookie||!device_.state_mirror())return;
    if(prepared_recipes_&&!prepared_recipes_->matches(support))prepared_recipes_.reset();
    if(!prepared_recipes_){
        if(prepared_recipe_failed_transport_==support.transport&&prepared_recipe_failed_namespace_==support.namespace_cookie)return;
        try{prepared_recipes_=std::make_unique<PcPreparedRecipeController>(support);}
        catch(const std::bad_alloc&){
            prepared_recipe_failed_transport_=support.transport;prepared_recipe_failed_namespace_=support.namespace_cookie;
            pc_prepared_recipe_note_preparation(false);return;
        }
    }
    flush_->prepared_recipes=prepared_recipes_.get();
}
void PcSceneRenderer::retire_flat_node_preparations(){
    queue_->flat_nodes_serial=false;
    for(auto& pair:owned_banks_){auto& bank=*pair.second;bank.model.flat_nodes=nullptr;bank.flat_nodes.reset();bank.flat_nodes_attempted=false;}
    flat_nodes_active_=false;flat_nodes_pending_=true;
}
void PcSceneRenderer::prepare_flat_node_frame(bool eligible){
    queue_->flat_nodes_serial=eligible;
    if(!eligible)return;
    flat_nodes_active_=true;
    if(!flat_nodes_pending_)return;
    render_worker_fence();
    for(auto& pair:owned_banks_){auto& bank=*pair.second;
        if(bank.flat_nodes_attempted)continue;
        bank.flat_nodes_attempted=true;bank.flat_nodes=pc_prepare_flat_node_bank(bank.model);bank.model.flat_nodes=bank.flat_nodes.get();
    }
    flat_nodes_pending_=false;
}
void PcSceneRenderer::retire_static_material_control(){
    flush_->static_material_control=nullptr;
    for(auto& pair:owned_banks_){auto& bank=*pair.second;pc_static_material_clear_links(bank.resources);bank.static_materials.reset();bank.static_materials_attempted=false;}
    static_material_scratch_.reset();static_material_active_=false;static_material_pending_=true;static_material_allocation_failed_=false;
}
void PcSceneRenderer::prepare_static_material_frame(bool eligible){
    flush_->static_material_control=nullptr;
    if(!eligible||!flush_->material_programs_safe||static_material_allocation_failed_)return;
    static_material_active_=true;
    if(static_material_pending_){
        render_worker_fence();
        for(auto& pair:owned_banks_){auto& bank=*pair.second;
            if(pair.first!=PcStaticMaterialResource||bank.static_materials_attempted)continue;
            bank.static_materials_attempted=true;bank.static_materials=pc_prepare_static_material_bank(pair.first,bank.resources);bank.resources.static_material_control=bank.static_materials.get();
        }
        static_material_pending_=false;
    }
    const auto bank=owned_banks_.find(PcStaticMaterialResource);
    if(bank==owned_banks_.end()||!bank->second->static_materials||!bank->second->static_materials->source_valid)return;
    if(!static_material_scratch_)try{static_material_scratch_=std::make_unique<PcStaticMaterialScratch>();}
        catch(const std::bad_alloc&){static_material_allocation_failed_=true;return;}
    flush_->static_material_control=static_material_scratch_.get();
}
void PcSceneRenderer::flush_alpha(){
    OR2_PERF_ZONE("405830 alpha flush");
    // stutter log "ev3013:<entries/64>" (the alpha flush) and "ev3014:<entries/64>" (its sort; development)
    const bool timed=outrun::runtime::frame_profile_hitches();const std::uint64_t flush_t0=timed?OR2_PROFILE_TICK():0u;
    const std::uint32_t bucket=alpha_.count/64u;
    struct Lap{bool on;std::uint64_t t0;std::uint32_t b;~Lap(){if(on)outrun::runtime::hitch_frame().add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,3013u,b),OR2_PROFILE_TICK()-t0);}}
        lap{timed,flush_t0,bucket};
    auto& order=alpha_.sort_order;order.resize(alpha_.count);
    for(std::uint32_t k=0;k<alpha_.count;++k)order[k]=k;
    if(alpha_.count&&enhancements::tweak_on(enhancements::Tweak::StableDrawSort)){
        // Port: stable_draw_sort (enhancements/draw_sort.hpp) instead of 4499E0: the key is the
        // entry depth (+00) minus the radius (PmtNode +10) of its node (+18) in its bank (+10).
        OR2_PERF_ZONE("stable alpha sort");
        auto& key=alpha_.sort_keys;key.resize(alpha_.count);
        for(std::uint32_t k=0;k<alpha_.count;++k){
            const auto& e=alpha_.entries[k];std::memcpy(&key[k],&e[0],4);
            if(auto* bank=flush_->bank(e[4])){
                using namespace pmt_records;
                // The Milky Way water overlaps the baked shoreline reflections.
                // Their large bounds invert the authored layer order when the
                // radius is subtracted, leaving the baked colours over the water.
                constexpr std::uint32_t MilkyWayWater=0xde0004u;
                constexpr std::uint32_t MilkyWayShore=0xde0001u;
                if(e[14]==MilkyWayWater)continue;
                if(e[14]==MilkyWayShore){
                    const auto object=pmt<PmtObject>(bank->system,e[5]);
                    const auto node=(e[6]-object.nodes)/sizeof(PmtNode);
                    const bool arcade=pmt_u32(bank->system,e[5])==enhancements::ArcadeObjectLightingTag;
                    const auto first=arcade?17u:16u;
                    if(node>=first&&node<first+10u)continue;
                }
                key[k]-=pmt<PmtNode>(bank->system,e[6]).radius;
            }
        }
        enhancements::stable_draw_order_reuse(order,key);
    }
    else if(alpha_.count){OR2_PERF_ZONE("4499E0 alpha sort");render_queue_sort_4499e0(alpha_,order,0,std::int32_t(alpha_.count)-1);}
    if(timed)outrun::runtime::hitch_frame().add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,3014u,bucket),OR2_PROFILE_TICK()-flush_t0);
    // Potential-grouping research sorts a second copy of every alpha queue.
    // Coarse hitch logging must not enable that work during ordinary gameplay.
    static const bool grouping_audit=DevSwitches&&OR2_ENV_ON("OR2_ALPHA_GROUPING_AUDIT");
    if(grouping_audit){
        static std::uint64_t flushes=0,entries=0,meshes=0,runs=0;static std::vector<std::uint64_t> seen;
        seen.clear();std::uint64_t previous=~0ull;
        for(const auto k:order){const auto& e=alpha_.entries[k];const std::uint64_t key=(std::uint64_t(e[4])<<32)|e[7];
            seen.push_back(key);if(key!=previous)++runs;previous=key;}
        std::sort(seen.begin(),seen.end());entries+=seen.size();meshes+=std::uint64_t(std::unique(seen.begin(),seen.end())-seen.begin());
        if(++flushes%1800u==0u){std::printf("[alpha grouping] per flush: %.1f entries, %.1f distinct meshes, %.1f runs in sorted order\n",
            double(entries)/1800.0,double(meshes)/1800.0,double(runs)/1800.0);entries=meshes=runs=0;}
    }
    if(render_worker_running())render_queue_flush_405890_async(*flush_,alpha_,std::move(order));   // Port: on the render worker
    else render_queue_flush_405890(*flush_,alpha_,order);
    alpha_.count=0;alpha_.matrix_count=0;++alpha_flushes;
}
std::unique_ptr<PcSceneRenderer::Bank> PcSceneRenderer::open_bank(std::vector<std::uint8_t> pmt,std::string& error){
    if(pmt.size()<16){error="PMT too small";return nullptr;}
    Bytes pb(pmt.data(),pmt.size());
    const auto system=pb.u32(8),video=pb.u32(12);
    if(std::uint64_t(system)+video+16u>pmt.size()){error="PMT sections outside the archive";return nullptr;}
    auto bank=std::make_unique<Bank>();
    bank->pmt=std::make_shared<const std::vector<std::uint8_t>>(std::move(pmt));
    const auto& archive=*bank->pmt;
    auto& r=bank->resources;
    r.system.assign(archive.begin()+16,archive.begin()+16+system);
    r.video=archive.data()+16+system;r.video_size=video;
    r.source=archive.data();r.source_bytes=archive.size();
    const bool defer_geometry=!render::typed::native_renderer_required&&OR2_ENV_ON("OR2_TYPED_DEFER_PMT_COMPAT_GEOMETRY");
    const bool defer_textures=render::typed::native_renderer_required||OR2_ENV_ON("OR2_TYPED_DEFER_PMT_COMPAT_TEXTURES");
    if((defer_geometry||defer_textures)&&render::typed::all_requested()&&!render_worker_running()){
        auto& backend=render::typed::backend();
        if(backend.resources.load(std::memory_order_acquire)&&backend.frame.load(std::memory_order_acquire)){
            if(defer_geometry)r.compatibility_buffer_source=bank->pmt;
            if(defer_textures)r.compatibility_texture_source=bank->pmt;
        }
    }
    (void)pmt_car_lighting(r,car_lighting_pc_);   // before its objects are set up (42E4F0)
    return bank;
}
void PcSceneRenderer::apply_car_lighting(bool pc){
    car_lighting_pc_=pc;
    pc_native_pass_traversal_source_fence(); // BEFORE reading/writing shared Producer.
    if(globals_.native_pass_scratch)globals_.native_pass_scratch->preparation_pending();
    for(auto& [id,bank]:owned_banks_){
        if(!pmt_car_lighting(bank->resources,pc))continue;
        // the materials' shader records made again, then what the game set on its objects after the load
        pmt_material_shaders_again(bank->resources,bank->resources.object_count_0c,device_,shader_cache_,shader_globals);
        const auto post_load=bank->post_load;
        for(const auto& e:post_load)if(e[0]==0x4103f0u)(void)object_shaders_4103f0((id<<16)|e[1],e[2]);
    }
    for(auto& p:pending_banks_){
        if(!p.bank||!pmt_has_car_lighting(p.bank->resources))continue;
        // An explicit lighting change must not leave the already prepared
        // materials of a sliced object using the previous lighting choice.
        while(p.cursor.object_phase!=0u)(void)step_bank(p);
        if(pmt_car_lighting(p.bank->resources,pc))
            pmt_material_shaders_again(p.bank->resources,p.textures?p.bank->resources.object_count_0c:p.cursor.object_95b230,device_,shader_cache_,shader_globals);
    }
}
bool PcSceneRenderer::step_bank(PendingBank& p){
    LoadTraceScope attribution({frames,current_mode_,p.resource,p.cursor.texture_95b22c});
    LoadOperationTrace timing(p.textures?"bank texture":"bank geometry",p.resource,p.cursor.object_phase,
        p.cursor.object_95b230,p.cursor.object_group,p.cursor.object_material,p.cursor.texture_95b22c);
    auto& r=p.bank->resources;
    if(!p.textures){
        OR2_PERF_ZONE("bank object");
        if(!pmt_objects_step_sliced(r,p.cursor,device_,shader_cache_,shader_globals))return false;
        if constexpr(DevSwitches)if(r.immutable_buffer_count)
            std::fprintf(stderr,"[pmt compatibility geometry] bank=%x deferred=%zu bytes=%zu\n",
                p.resource,r.immutable_buffer_count,r.immutable_buffer_bytes);
        pmt_textures_begin_42e850(r,p.cursor);p.textures=true;return false;
    }
    OR2_PERF_ZONE("bank texture");
    const bool done=pmt_textures_step_42e8c0(r,p.cursor,device_);
    if(done&&g_loading_trace.load(std::memory_order_relaxed))std::printf("[load ready] resource=%x age=%.3f ms observed-draw-requests=%u\n",
        p.resource,double(pc_perf_now()-p.queued_tick)*1000./double(pc_perf_freq()),p.observed_draw_requests);
    return done;
}
bool PcSceneRenderer::queue_bank(std::uint32_t resource,std::vector<std::uint8_t> pmt,std::string& error,
                                 BankPreparation preparation){
    if(owned_banks_.count(resource)||bank_queued(resource)){error.clear();return true;}
    auto bank=open_bank(std::move(pmt),error);
    if(!bank)return false;
    bank->prepare_world_ahead=preparation==BankPreparation::StreamedWorld;
    const bool prepare_native_source=preparation==BankPreparation::StartupSource;
    PendingBank p;p.resource=resource;p.bank=std::move(bank);
    p.queued_tick=pc_perf_now();
    pmt_objects_begin_42e490(p.bank->resources,p.cursor);
    static const bool typed_models_requested=render::typed::family_requested("OR2_TYPED_MODELS");
    if(prepare_native_source&&OR2_ENV_ON("OR2_TYPED_PMT_MIP_REUSE")&&typed_models_requested&&
       !render_worker_running())try{
        if(!native_mip_budget_)native_mip_budget_=std::make_shared<render::PreparedPmtMipBudget>();
        p.bank->resources.native_mip_budget=native_mip_budget_;
    }catch(const std::bad_alloc&){}
    if(prepare_native_source&&OR2_ENV_ON("OR2_TYPED_BANK_SOURCE_AHEAD")&&typed_models_requested&&
       !OR2_ENV_ON("OR2_TYPED_MODEL_SOURCE_REFERENCE")&&!render_worker_running()){
        using Job=typed_model_detail::SourcePreparation;
        try{
            auto job=std::make_shared<Job>();
            std::weak_ptr<Job> pending=job;
            retail_asset_background_job([pending,archive=p.bank->pmt]{
                const auto work=pending.lock();
                if(!work)return;
                auto phase=Job::Phase::Queued;
                if(!work->phase.compare_exchange_strong(phase,Job::Phase::Running))return;
                try{
                    std::string error;
                    work->source=render::NativeMeshSource::open_shared(archive,error);
                }catch(...){
                    // The synchronous first-use parser retains the normal failure path.
                }
                work->phase.store(Job::Phase::Ready,std::memory_order_release);
            });
            p.bank->native_source_preparation=std::move(job);
            if(OR2_ENV_ON("OR2_TYPED_MODEL_SOURCE_CENSUS"))
                std::fprintf(stderr,"[typed bank source ahead] resource=%u frame=%u\n",resource,frames);
        }catch(...){
            // An unavailable optional job leaves the bank on regular preparation.
        }
    }
    pending_banks_.push_back(std::move(p));
    error.clear();return true;
}
bool PcSceneRenderer::bank_queued(std::uint32_t resource)const{
    for(const auto& p:pending_banks_)if(p.resource==resource)return true;
    return false;
}
void PcSceneRenderer::premake_other_textures(double budget_ms){
    if(premake_.empty()||budget_ms<=0.0)return;
    const auto start=std::chrono::steady_clock::now();
    const bool arcade=enhancements::tweak_on(enhancements::Tweak::ArcadeTextures);
    for(std::size_t tries=premake_.size();tries&&!premake_.empty();--tries){
        if(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()>=budget_ms)break;
        const auto [id,i]=premake_.front();premake_.pop_front();
        const auto it=owned_banks_.find(id);if(it==owned_banks_.end())continue;
        auto& b=it->second->resources;
        if(i>=b.made_textures.size()||!b.made_textures[i])continue;
        if(b.replacement_sources.size()<b.made_textures.size())b.replacement_sources.resize(b.made_textures.size());
        enhancements::texture_packs_choose_arcade(arcade?0:1);
        const auto other=pmt_texture_pack_source(b,i);
        enhancements::texture_packs_choose_arcade(-1);
        if(other==b.made_sources[i]||(b.replacements[i]&&b.replacement_sources[i]==other))continue;   // nothing else to make
        if(!arcade&&!other.empty()&&!pmt_texture_converted(b,i)){premake_.push_back({id,i});continue;}   // never converted here
        enhancements::texture_packs_choose_arcade(arcade?0:1);
        std::string source;bool native_file=false;
        const auto made=pmt_texture_create(b,i,device_,&source,nullptr,&native_file);
        enhancements::texture_packs_choose_arcade(-1);
        if(!made)continue;
        if(source==b.made_sources[i]){pc_release_texture_reference(device_,made);continue;}
        if(b.replacements[i])pc_release_texture_reference(device_,b.replacements[i]);   // not drawn: the current version is the loaded one
        b.replacements[i]=made;b.replacement_sources[i]=source;
        if constexpr(render::typed::native_renderer_required)b.record_native_file_texture(i,true,native_file?made:0u);
    }
    // Port diagnostic: OR2_ARCADE_TIMING, a frame's making ahead over 2 ms
    if(static const bool trace=std::getenv("OR2_ARCADE_TIMING")!=nullptr;trace){
        const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        if(ms>2.0)std::fprintf(stderr,"[arcade_timing] other versions made ahead %.1f ms (%zu left)\n",ms,premake_.size());}
}
bool PcSceneRenderer::advance_bank(std::uint32_t resource){
    if(gameplay_diag::skip(gameplay_diag::Feature::Preparation))return bank_loaded(resource);
    const gameplay_diag::CpuScope diagnostic_prepare(gameplay_diag::Feature::Preparation);
    if(owned_banks_.count(resource))return true;
    auto it=std::find_if(pending_banks_.begin(),pending_banks_.end(),[&](const PendingBank& p){return p.resource==resource;});
    if(it==pending_banks_.end())return false;
    if(g_loading_trace.load(std::memory_order_relaxed)&&++it->observed_draw_requests==1u)
        std::printf("[load deadline] resource=%x phase=%u object=%u texture=%u age=%.3f ms\n",resource,it->cursor.object_phase,
            it->cursor.object_95b230,it->cursor.texture_95b22c,double(pc_perf_now()-it->queued_tick)*1000./double(pc_perf_freq()));
    if(draw_bank_budget_ms_<0.0){std::string error;return load_bank(resource,{},error);}   // unbudgeted: whole, as before
    if(draw_bank_budget_ms_==0.0)return false;
    // (its arcade textures are converted on the worker first, as in step_banks)
    if(enhancements::tweak_on(enhancements::Tweak::ArcadeTextures)&&!it->arcade_wait.empty()&&!enhancements::arcade_textures_ready(it->arcade_wait))return false;
    OR2_PERF_ZONE("bank draw-needed");
    const auto start=std::chrono::steady_clock::now();
    bool done=false;
    try{while(!(done=step_bank(*it))){
            if(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()>=draw_bank_budget_ms_)break;}}
    catch(const std::exception& e){OR2_PORT_FAULT();++bank_failures;last_error="bank "+std::to_string(resource)+": PMT loader: "+e.what();
        pending_banks_.erase(it);draw_bank_budget_ms_=0.0;return false;}
    draw_bank_budget_ms_=std::max(0.0,draw_bank_budget_ms_-std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
    if(!done)return false;
    auto bank=std::move(it->bank);pending_banks_.erase(it);install_bank(resource,std::move(bank));
    return true;
}
void PcSceneRenderer::audit_bank_textures(const char* when){
#if OR2_GAMEPLAY_DIAGNOSTICS
    render_worker_fence();
    const auto resources=device_.diagnostic_resources();if(!resources.supported)return;
    std::unordered_map<std::uint32_t,std::uint32_t> held;   // handle -> kind, of the objects with a reference
    for(const auto& o:resources.objects)if(o.references)held[o.handle]=o.kind;
    // (kind 5: a texture with an image; a failed creation leaves an object without one, drawn black)
    auto texture_held=[&](std::uint32_t h){const auto it=held.find(h);return it!=held.end()&&it->second==5u;};
    std::size_t slots=0,dead=0,dead_redirects=0;
    for(const auto& [id,bank]:owned_banks_){
        auto& r=bank->resources;if(!r.texture_table_24)continue;
        auto v=r.view();const auto table=v.u32(r.texture_table_24),count=v.u32(8);
        for(std::uint32_t i=0;i<count;++i){
            const auto h=v.u32(table+i*4u);if(!h)continue;++slots;
            const bool swapped=swapped_originals_406630.count((id<<16)|i)!=0;
            if(!texture_held(h)){if(dead++<40)std::fprintf(stderr,"[texture_audit] %s: bank %x slot %u texture %x not held%s (made %x)\n",
                when,unsigned(id),unsigned(i),unsigned(h),swapped?" (406630 swap)":"",i<r.made_textures.size()?unsigned(r.made_textures[i]):0u);continue;}
            const auto to=pc_texture_redirect(h);
            if(to!=h&&!texture_held(to)&&dead_redirects++<40)std::fprintf(stderr,"[texture_audit] %s: bank %x slot %u texture %x redirected to %x, not held%s\n",
                when,unsigned(id),unsigned(i),unsigned(h),unsigned(to),swapped?" (406630 swap)":"");
        }
    }
    {std::lock_guard<std::mutex> g(texture_redirect_detail::lock);
     for(const auto& [from,to]:texture_redirect_detail::table)if(!texture_held(to)&&dead_redirects++<40)
         std::fprintf(stderr,"[texture_audit] %s: redirect %x -> %x, not held\n",when,unsigned(from),unsigned(to));}
    std::fprintf(stderr,"[texture_audit] %s: %zu bank slots, %zu not held, %zu redirects to a texture not held; memory %.1f / %.1f MB\n",when,slots,dead,dead_redirects,
        double(resources.process_used_bytes)/1048576.0,double(resources.process_limit_bytes)/1048576.0);
#else
    (void)when;
#endif
}
void PcSceneRenderer::step_banks(double budget_ms,bool prepare_alternates){
#if OR2_GAMEPLAY_DIAGNOSTICS
    if(audit_countdown_&&--audit_countdown_==0u)audit_bank_textures("2 s later");
#endif
    if(gameplay_diag::skip(gameplay_diag::Feature::Preparation))return;
    const gameplay_diag::CpuScope diagnostic_prepare(gameplay_diag::Feature::Preparation);
    draw_bank_budget_ms_=budget_ms>0.0?DrawBankBudgetMs:-1.0;   // the draws of this frame (advance_bank)
    // Optional versions for a later TEXTURES switch must not create textures
    // on a racing frame. A single upload can exceed the entire frame budget.
    if(pending_banks_.empty()){if(prepare_alternates)premake_other_textures(budget_ms);return;}
    OR2_PERF_ZONE("bank queue");
    const auto start=std::chrono::steady_clock::now();
    while(!pending_banks_.empty()){
        auto& p=pending_banks_.front();
        // Port (enhancements/texture_packs.hpp): in a race the arcade textures of a section are
        // converted on the arcade worker before its texture step, never here; the section waits
        // (later sections too: they keep their order).
        if(budget_ms>0.0&&p.textures){
            if(!p.arcade_asked){p.arcade_asked=true;p.arcade_wait=enhancements::arcade_textures_request(pmt_texture_sources(p.bank->resources));}
            // (asked with TEXTURES off too, for a switch; waited for only when they are drawn)
            if(enhancements::tweak_on(enhancements::Tweak::ArcadeTextures)&&!enhancements::arcade_textures_ready(p.arcade_wait)){++p.arcade_waited;break;}
            // Port diagnostic: OR2_ARCADE_TIMING, the frames a section waited for its arcade textures
            if(static const bool trace=std::getenv("OR2_ARCADE_TIMING")!=nullptr;trace&&!p.arcade_wait.empty())
                std::fprintf(stderr,"[arcade_prefetch] bank %x: %zu textures, waited %u frames\n",unsigned(p.resource),p.arcade_wait.size(),p.arcade_waited);
            p.arcade_wait.clear();
        }
        bool done=false;
        // stutter log "ev3007:<1 objects | 2 textures | 3 install>" (fork stutters, 2026-11-21, development)
        const bool timed=outrun::runtime::frame_profile_hitches();std::uint64_t t0=timed?OR2_PROFILE_TICK():0u;
        const std::uint32_t step_kind=p.textures?2u:1u;
        auto lap=[&](std::uint32_t part){if(!timed)return;const auto now=OR2_PROFILE_TICK();
            outrun::runtime::hitch_frame().add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,3007u,part),now-t0);t0=now;};
        try{done=step_bank(p);lap(step_kind);}
        catch(const std::exception& e){OR2_PORT_FAULT();++bank_failures;last_error="bank "+std::to_string(p.resource)+": PMT loader: "+e.what();
            pending_banks_.erase(pending_banks_.begin());continue;}
        if(done){const auto resource=p.resource;auto bank=std::move(p.bank);pending_banks_.erase(pending_banks_.begin());install_bank(resource,std::move(bank));lap(3u);}
        if(budget_ms>0.0&&std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()>=budget_ms)break;
    }
    if(prepare_alternates&&budget_ms>0.0)premake_other_textures(budget_ms-std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
}
bool PcSceneRenderer::load_bank(std::uint32_t resource,std::vector<std::uint8_t> pmt,std::string& error){
    if(owned_banks_.count(resource)){error.clear();return true;}
    OR2_PERF_ZONE("bank load");
    char what[16];std::snprintf(what,sizeof what,"%x",unsigned(resource));const RaceSyncLoad guard("bank",what);   // a bank forced whole
    PendingBank p;
    for(auto it=pending_banks_.begin();it!=pending_banks_.end();++it)
        if(it->resource==resource){p=std::move(*it);pending_banks_.erase(it);break;}   // queued: finish it now
    // Port diagnostic: OR2_ARCADE_TIMING, a bank a draw needs now while its arcade textures are still converted
    if(static const bool trace=std::getenv("OR2_ARCADE_TIMING")!=nullptr;trace&&!enhancements::arcade_textures_ready(p.arcade_wait))
        std::fprintf(stderr,"[arcade_prefetch] bank %x forced after %u frames\n",unsigned(resource),p.arcade_waited);
    if(!p.bank){
        p.queued_tick=pc_perf_now();
        p.resource=resource;p.bank=open_bank(std::move(pmt),error);
        if(!p.bank)return false;
        pmt_objects_begin_42e490(p.bank->resources,p.cursor);
    }
    try{while(!step_bank(p)){}}
    catch(const std::exception& e){OR2_PORT_FAULT();error=std::string("PMT loader: ")+e.what();return false;}
    install_bank(resource,std::move(p.bank));
    error.clear();return true;
}
void PcSceneRenderer::install_bank(std::uint32_t resource,std::unique_ptr<Bank> bank){
    render_worker_fence();   // Port: render_worker.hpp (the worker's flushes read the banks)
    if(typed_models_){
        typed_models_->prepared_meshes.erase(resource);
        typed_models_->pending_meshes.erase(resource);
        typed_models_->prepared_textures.erase(resource);
        auto& views=typed_models_->colour_texture_views;
        views.erase(views.lower_bound(resource<<16u),views.upper_bound((resource<<16u)|0xffffu));
    }
    if(owned_banks_.count(resource))retire_prepared_recipes();
    auto& r=bank->resources;
    // Port diagnostic: OR2_ARCADE_TIMING, each bank installed with the MODELS generation it meets
    if(static const bool trace=std::getenv("OR2_ARCADE_TIMING")!=nullptr;trace)
        std::fprintf(stderr,"[arcade_models] installed %x (%u objects, CRC32 %08x, MODELS generation %u)\n",
            unsigned(resource),unsigned(r.object_count_0c),unsigned(crc32(0u,bank->pmt->data(),uInt(bank->pmt->size()))),enhancements::arcade_models_generation());
    bank->model=PcModelBank{resource,r.view(),r.object_count_0c,&r.node_bounds};
#if OR2_GAMEPLAY_DIAGNOSTICS
    if(OR2_ENV_ON("OR2_COURSE_CONNECTOR_GROUPS")&&(resource==35u||resource==71u)){
        bank->connector_groups=pc_prepare_connector_cull_groups(bank->model);
        bank->model.connector_groups=bank->connector_groups.get();
    }
#endif
    flat_nodes_pending_=true;
    static_material_pending_=true;
    pc_native_pass_traversal_source_fence(); // BEFORE reading/writing shared Producer.
    if(globals_.native_pass_scratch)globals_.native_pass_scratch->preparation_pending();
    banks_[resource]=&bank->resources;
    if(enhancements::arcade_textures_available()&&!retail_asset_background_synchronous())   // the other TEXTURES version made ahead
        for(std::uint32_t i=0;i<r.made_textures.size();++i)premake_.push_back({resource,i});
    const bool prepare_world_ahead=bank->prepare_world_ahead;
    owned_banks_[resource]=std::move(bank);
    for(std::size_t i=0;i<pending_swaps_406630.size();){   // 406630 swaps asked before this bank was resident
        const auto [token,texture]=pending_swaps_406630[i];
        if((token>>16)==resource){pending_swaps_406630.erase(pending_swaps_406630.begin()+std::ptrdiff_t(i));(void)texture_swap_406630(token,texture);pc_release_texture_reference(device_,texture);}
        else ++i;
    }
    if(!render::typed::native_renderer_required&&(g_native_course_preparation||g_native_course_submission||g_native_scene_submission)){
        auto& installed=owned_banks_[resource]->resources;installed.native_course_attempted=true;
        installed.native_course=pc_prepare_native_course_bank(resource,installed);
    }
    static const bool typed_models_requested=render::typed::family_requested("OR2_TYPED_MODELS");
    if(current_mode_==13u&&OR2_ENV_ON("OR2_TYPED_BANK_GEOMETRY_AHEAD")&&typed_models_requested&&
       !OR2_ENV_ON("OR2_TYPED_MODEL_SOURCE_REFERENCE"))
        prepare_typed_model_geometry(resource,*owned_banks_.at(resource));
    if(typed_models_requested&&!OR2_ENV_ON("OR2_TYPED_MODEL_SOURCE_REFERENCE"))
        queue_typed_model_geometry(resource,*owned_banks_.at(resource));
    if(current_mode_==13u&&typed_models_requested&&!OR2_ENV_ON("OR2_TYPED_MODEL_SOURCE_REFERENCE")&&
       startup_texture_bank(resource))prepare_typed_model_textures(resource,*owned_banks_.at(resource));
    if(current_mode_==16u&&typed_models_&&(prepare_world_ahead||streamed_model_banks().count(resource))){
        auto& state=*typed_models_;
        // Reuse a recent world profile as a preparation hint. The actual queue
        // still requires an exact profile, bank owner and revision at first draw.
        if(state.stream_world_profile&&state.stream_world_frame>=frames){
            auto& publication=state.banks[resource];
            if(publication.variants.empty()){
                publication.invalidate(&r,r.native_course_revision);
                publication.request(*state.stream_world_profile,state.stream_world_frame).stream_ahead=true;
                if(OR2_ENV_ON("OR2_TYPED_BANK_WAIT_TRACE"))
                    std::fprintf(stderr,"[typed bank stream queued] frame=%u resource=%u\n",frames,resource);
            }
        }
    }
    if(OR2_ENV_ON("OR2_TYPED_BANK_WAIT_TRACE"))
        std::fprintf(stderr,"[typed bank install] frame=%u hitch=%llu resource=%u revision=%llu\n",
            frames,static_cast<unsigned long long>(runtime::hitch_frame().number),resource,
            static_cast<unsigned long long>(r.native_course_revision));
}
void PcSceneRenderer::note_post_load(std::uint32_t resource,std::array<std::uint32_t,4> call){
    const auto b=owned_banks_.find(resource);if(b==owned_banks_.end())return;
    auto& log=b->second->post_load;   // the latest call per object and kind (406730: per mask pair) is enough
    if(call[0]==0x4103f0u){
        // A later 4066D0 changes the group metadata without rebuilding this shader.
        const auto group=std::find_if(log.rbegin(),log.rend(),[&](const auto& event){
            return event[0]==0x4066d0u&&event[1]==call[1];
        });
        call[3]=group==log.rend()?render::typed::NoIndex:(*group)[2];
    }
    log.erase(std::remove_if(log.begin(),log.end(),[&](const auto& e){
        return e[0]==call[0]&&e[1]==call[1]&&(call[0]!=0x406730u||(e[2]==call[2]&&e[3]==call[3]));}),log.end());
    log.push_back(call);
}
std::uint32_t PcSceneRenderer::object_shaders_4103f0(std::uint32_t handle,std::uint32_t kind){
    render_worker_fence();   // Port: render_worker.hpp (the worker's flushes read the banks)
    const auto resource=handle>>16;
    if(resource>=0x223u)throw std::out_of_range("4103F0: resource outside the 7C2800 bank table");
    auto* r=bank_resources(resource);
    if(!r){pc_set_effect_vertex_shader(device_,0);return 0u;}                   // 448810 +0C = 0
    note_post_load(resource,{0x4103f0u,handle&0xffffu,kind,0u});
    pc_native_pass_traversal_source_fence(); // BEFORE reading/writing shared Producer.
    if(globals_.native_pass_scratch)globals_.native_pass_scratch->preparation_pending();
    return pmt_object_shaders_4103f0(*r,handle&0xffffu,kind,device_,shader_cache_,shader_globals);
}
std::uint32_t PcSceneRenderer::object_group_type_4066d0(std::uint32_t handle,std::uint32_t type){
    render_worker_fence();   // Port: render_worker.hpp (the worker's flushes read the banks)
    if(handle==0xffffffffu)return 0u;
    auto* r=bank_resources(handle>>16);
    if(r)note_post_load(handle>>16,{0x4066d0u,handle&0xffffu,type,0u});
    pc_native_pass_traversal_source_fence(); // BEFORE reading/writing shared Producer.
    if(globals_.native_pass_scratch)globals_.native_pass_scratch->preparation_pending();
    return r?pmt_object_group_type_4066d0(*r,handle&0xffffu,type):0u;
}
std::uint32_t PcSceneRenderer::object_mesh_flags_406730(std::uint32_t handle,std::uint32_t and_mask,std::uint32_t or_mask){
    render_worker_fence();   // Port: render_worker.hpp (the worker's flushes read the banks)
    if(handle==0xffffffffu)return 0u;
    auto* r=bank_resources(handle>>16);
    if(r)note_post_load(handle>>16,{0x406730u,handle&0xffffu,and_mask,or_mask});
    pc_native_pass_traversal_source_fence(); // BEFORE reading/writing shared Producer.
    if(globals_.native_pass_scratch)globals_.native_pass_scratch->preparation_pending();
    return r?pmt_object_mesh_flags_406730(*r,handle&0xffffu,and_mask,or_mask):0u;
}
void PcSceneRenderer::set_screen(float width,float height){
    if(screen_.width_740c8c==width&&screen_.height_740c90==height)return;
    screen_.width_740c8c=width;screen_.height_740c90=height;screen_projection_pending_=true;
}
void PcSceneRenderer::refresh_screen_projection(){
    if(!screen_projection_pending_||!camera_inits||!vehicle_camera)return;
    Bytes vehicle(nullptr,0),camera(nullptr,0);
    if(!vehicle_camera(vehicle,camera)||camera.size()<0x3b4u)return;
    const float aspect=screen_.aspect();
    const auto& frustum=view_.frustum_95bf40;
    if(!(aspect>0.f)||!std::isfinite(aspect)||!(camera.f32(0xac)>0.f)||!(frustum[4]>0.f)||!(frustum[5]>frustum[4]))return;
    camera.putf(0xb8,aspect);
    // Reuse 484BD0 on a scratch camera: it also advances view history, which
    // a settings change must not do. Keep the active near plane (including
    // the race's precision fix); apply only its projection and FOV scales.
    std::array<std::uint8_t,0x3b4> bytes;std::memcpy(bytes.data(),camera.data(),bytes.size());
    Bytes scratch(bytes.data(),bytes.size());scratch.putf(0xbc,frustum[4]);scratch.putf(0xc0,frustum[5]);
    driving::PcCameraDevice d;
    driving::camera_project_484bd0(scratch,matrices_,d,screen_,{0,0,0,1.f});
    d.stores.erase(std::remove_if(d.stores.begin(),d.stores.end(),[](const auto& s){return s.slot!=1u;}),d.stores.end());
    d.transforms.erase(std::remove_if(d.transforms.begin(),d.transforms.end(),[](auto s){return s!=1u;}),d.transforms.end());
    for(unsigned offset:{0xa0u,0xa4u,0xb0u,0xb4u})camera.put32(offset,scratch.u32(offset));
    apply_camera(d,camera);
}
void PcSceneRenderer::apply_camera(const driving::PcCameraDevice& d,Bytes camera){
    if(OR2_ENV_ON("OR2_CAMERA_PROFILE_TRACE")){
        static unsigned samples=0;
        if(++samples%120u==1u)std::fprintf(stdout,"[camera-profile] arcade=%d authored=%.7g vertical=%.7g horizontal=%.7g aspect=%.7g scale=%.7g,%.7g eye=%.7g,%.7g,%.7g\n",
            int(enhancements::tweak_on(enhancements::Tweak::ArcadeModels)),double(camera.f32(0xac)),double(camera.f32(0xa0)),double(camera.f32(0xa4)),double(camera.f32(0xb8)),
            double(camera.f32(0xb0)),double(camera.f32(0xb4)),double(camera.f32(0xf8)),double(camera.f32(0xfc)),double(camera.f32(0x100)));
    }
    for(const auto& st:d.stores){
        std::array<float,16> m{};std::memcpy(m.data(),st.matrix.data(),64);
        render_set_matrix_410f90(*flush_,m,st.slot);
    }
    // 409E00(slot): SetTransform of the same stack matrix (jump table 409E74:
    // 0 VIEW, 1 PROJECTION, 2..5 TEXTURE0..3, 6..9 WORLD..WORLD3).
    for(const auto slot:d.transforms){
        if(slot>=10||slot>=d.slots_95d860.size())continue;
        std::array<float,16> m{};std::memcpy(m.data(),d.slots_95d860[slot].data(),64);
        pc_set_effect_matrix(device_,slot,m.data());
    }
    // A high-rate replay writes only the view (slot 0). Its fresh device
    // record has no projection/frustum: copying those zero defaults would
    // cull the whole scene until a normal camera tick builds them again.
    for(const auto& st:d.stores){
        if(st.slot==0)view_.view_95d860=st.matrix;
        if(st.slot==1){view_.frustum_95bf40=d.frustum_95bf40;view_.planes_95bf58=d.planes_95bf58;screen_projection_pending_=false;}
    }
    for(unsigned k=0;k<3;++k){view_.eye[k]=camera.f32(0xf8+k*4);view_.target[k]=camera.f32(0x104+k*4);}
}
void PcSceneRenderer::note_camera_replay(Bytes camera,const std::vector<std::uint8_t>& before){
    auto after=std::make_shared<std::vector<std::uint8_t>>(camera.data(),camera.data()+0x3b4);
    enhancements::display_note(this,[this,camera,before,after]{
        const std::uint8_t autoscene=std::uint8_t(events_?events_->slots[6].flags:0u);
        float t=(autoscene&3u)==2u?1.f:driving::camera_blend_4493e0({camera_interpolation_override(),autoscene,0,enhancements::display_blend()});
        const Bytes prev(const_cast<std::uint8_t*>(before.data()),before.size()),cur(after->data(),after->size());
        auto delta=[&](std::size_t o){const float x=cur.f32(o)-prev.f32(o),y=cur.f32(o+4)-prev.f32(o+4),z=cur.f32(o+8)-prev.f32(o+8);return x*x+y*y+z*z;};
        if(delta(0xf8)>100.f||delta(0x104)>100.f)t=1.f;   // a camera cut: no blend across it
        for(std::size_t o:{0xf8u,0xfcu,0x100u,0x104u,0x108u,0x10cu})camera.putf(o,prev.f32(o)+(cur.f32(o)-prev.f32(o))*t);
        // LensFlare_Disp places the sun relative to the camera's tracked point
        // (+D4), then projects it with this replayed view. Both must describe
        // the same instant: leaving +D4 at the tick pose changes the sun angle
        // and occlusion as speed rises, even on a straight, flat road.
        static const bool legacy_anchor=DevSwitches&&std::getenv("OR2_CAMERA_LEGACY_EFFECT_ANCHOR")!=nullptr;
        if(!legacy_anchor)for(std::size_t o:{0xd4u,0xd8u,0xdcu})camera.putf(o,prev.f32(o)+(cur.f32(o)-prev.f32(o))*t);
        for(std::size_t o:{0x128u,0x12cu,0x130u})camera.putf(o,driving::camera_angle_lerp_449580(prev.f32(o),cur.f32(o),t));
        // 482F20 with blend 1 builds the view from these values, then the
        // inverse at +1C0 as the tail of 484BD0.
        driving::PcCameraDevice d;
        driving::camera_view_482f20(camera,matrices_,d,1.f);
        driving::pc_matrix_push_load(matrices_,camera.sub(0x140,64));
        driving::pc_d3dx_matrix_inverse(matrices_.current(),nullptr,matrices_.current());
        driving::pc_matrix_get(matrices_,camera.sub(0x1c0,64));
        driving::pc_matrix_pop(matrices_);
        // Port diagnostic: OR2_COCKPIT_TICK_LOCK, the lock of the tick's view (A/B checks, dev builds only)
        static const bool tick_lock=DevSwitches&&std::getenv("OR2_COCKPIT_TICK_LOCK")!=nullptr;
        if(!tick_lock)enhancements::camera_views_cockpit_lock_view(camera);   // the in-car lock on this view
        apply_camera(d,camera);
    },[this,camera,after]{
        std::memcpy(camera.data(),after->data(),0x3b4);
        // A replay from before a live aspect change must not restore the old
        // shape. Paused CAMERA controls do not rebuild it on the next tick.
        const float aspect=screen_.aspect();
        if(camera.f32(0xb8)!=aspect){camera.putf(0xb8,aspect);screen_projection_pending_=true;}
    });   // the tick's camera back for the next tick
}
void PcSceneRenderer::camera_reset_4857c0(){
    Bytes vehicle(nullptr,0),camera(nullptr,0);
    if(!vehicle_camera||!vehicle_camera(vehicle,camera)){++camera_unanswered;last_error="4857C0 without the shared car/camera";return;}
    if(camera.i8(0x34a)>=2)return;
    driving::PcRaceCameraInputs race{};
    race.car=vehicle;
    race.live_818fe8=Bytes(camera_live_fe8_.data(),camera_live_fe8_.size());
    race.live_818bb0=Bytes(camera_live_bb0_.data(),camera_live_bb0_.size());
    race.live_813750=Bytes(camera_live_750_.data(),camera_live_750_.size());
    if(!race_camera_inputs||!race_camera_inputs(race)){++camera_unanswered;last_error="4857C0 without the race camera inputs";return;}
    driving::PcCameraBlend blend{camera_interpolation_override(),std::uint8_t(events_?events_->slots[6].flags:0u),0,1.0f};
    if((blend.owner_flags_79fb4e&3u)==2u){
        if(!autoscene_work_799ca0||!events_||events_->slots[6].work_token==0u){++camera_unanswered;last_error="4857C0 needs the active AUTOSCENE work 799CA0";return;}
        std::memcpy(&blend.owner_mode_799ca0_1c,autoscene_work_799ca0+0x1c,4);}
    try{
        // 484BD0's device stores (the view / projection transforms and the frustum planes
        // 95BF58) are applied as the original applies them (the next 485FE0 sets them again).
        driving::PcCameraDevice d;
        if(camera_reset_4857c0_port(vehicle,camera,race,blend,matrices_,screen_,d))apply_camera(d,camera);
    }catch(const std::exception& e){OR2_PORT_FAULT();++camera_unanswered;last_error=std::string("4857C0 failed: ")+e.what();}
}
bool camera_reset_4857c0_port(Bytes vehicle,Bytes camera,const driving::PcRaceCameraInputs& race,const driving::PcCameraBlend& blend,
                              driving::PcMatrixStack& matrices,const driving::PcCameraScreen& screen,driving::PcCameraDevice& d){
    if(camera.i8(0x34a)>=2)return false;
    driving::race_camera_save_4833e0(camera,0);
    camera.put8(0x34a,0x1a);   // 49A650(0x16A, 1) / 49A650(0x16B, 1) are RET entries
    driving::race_camera_eye_look_485590(vehicle,camera,race.live_818fe8.sub(0x1a*0x34,0x34),30,matrices,race);
    driving::race_camera_angles_484df0(camera);
    driving::camera_project_484bd0(camera,matrices,d,screen,blend);
    return true;
}
bool PcSceneRenderer::invoke(std::uint32_t callback,std::uint32_t,std::uint32_t,std::uint32_t mode_78026c,
                             std::uint32_t race_mode_780258){
    if(callback==0x49a650u||callback==0x41bd40u)return true;          // RET entries
    if(callback==0x484ee0u||callback==0x485fe0u){
        Bytes vehicle(nullptr,0),camera(nullptr,0);
        if(!vehicle_camera||!vehicle_camera(vehicle,camera)){++camera_unanswered;last_error="CAMERA event without the shared car/camera";return true;}
        driving::PcCameraTables tables{Bytes(const_cast<std::uint8_t*>(EmbeddedCameraTable5b4a30),0x64c),
            Bytes(const_cast<std::uint8_t*>(EmbeddedCameraTable5ba4e0),0x438),Bytes(const_cast<std::uint8_t*>(EmbeddedCameraTable5b5080),0x5460),
            Bytes(camera_live_fe8_.data(),camera_live_fe8_.size()),Bytes(camera_live_bb0_.data(),camera_live_bb0_.size()),
            Bytes(camera_live_750_.data(),camera_live_750_.size())};
        // 4493E0 inputs: 82E7D8 (owner: CAMERA override event 7), 79FB4E =
        // AUTOSCENE (event 6) flags, 634B34 = .data constant 1.0f.
        driving::PcCameraBlend blend{camera_interpolation_override(),std::uint8_t(events_?events_->slots[6].flags:0u),0,1.0f};
        if((blend.owner_flags_79fb4e&3u)==2u){   // 4B5FD0: [[799CA0]+1C]
            if(!autoscene_work_799ca0||!events_||events_->slots[6].work_token==0u){++camera_unanswered;last_error="4B5FD0 needs the active AUTOSCENE work 799CA0";return true;}
            std::memcpy(&blend.owner_mode_799ca0_1c,autoscene_work_799ca0+0x1c,4);}
        driving::PcCameraDevice d;
        if(callback==0x484ee0u){
            driving::camera_init_484ee0(camera,matrices_,d,screen_,blend,0,tables);++camera_inits;
        }else{
            camera.putf(0xb8,screen_.aspect());
            const std::uint8_t display=events_?events_->slots[385].flags:0u;
            driving::PcCameraControl control{camera_pause_780248(),std::int32_t(mode_78026c),camera_preset_819634,display,vehicle,
                Bytes(const_cast<std::uint8_t*>(EmbeddedCameraTable5ba4e0),0x438)};
            driving::PcRaceCameraInputs race{};
            const bool goal_view=mode_78026c==0x13u||mode_78026c==0x1bu||mode_78026c==0x22u||mode_78026c==0x23u||   // 4853D0
                mode_78026c==20u||mode_78026c==21u||mode_78026c==22u;                                   // 485830 (Time Over)
            if((driving::race_camera_mode_48618d(std::int32_t(mode_78026c))||goal_view||mode_78026c==3u)&&race_camera_inputs){
                race.car=vehicle;
                race.live_818fe8=Bytes(camera_live_fe8_.data(),camera_live_fe8_.size());
                race.live_818bb0=Bytes(camera_live_bb0_.data(),camera_live_bb0_.size());
                race.live_813750=Bytes(camera_live_750_.data(),camera_live_750_.size());
                race.game_variant_780258=std::int32_t(race_mode_780258);
                if(race_camera_inputs(race))control.race=&race;
            }
            bool answered=false;
            std::vector<std::uint8_t> before;
            if(enhancements::display_frames()&&camera.size()>=0x3b4u)before.assign(camera.data(),camera.data()+0x3b4);
            try{answered=driving::camera_control_485fe0(camera,matrices_,d,screen_,blend,control);}
            catch(const std::exception& e){OR2_PORT_FAULT();
                ++camera_unanswered;last_error=std::string("485FE0 failed (view ")+std::to_string(camera.u8(0x34a))+"): "+e.what();return true;}
            if(!answered){
                ++camera_unanswered;last_error="485FE0 debug camera or race mode without inputs: mode "+std::to_string(mode_78026c)+" (view "+std::to_string(camera.u8(0x34a))+", +94/+98/+9C "+std::to_string(camera.u32(0x94))+"/"+std::to_string(camera.u32(0x98))+"/"+std::to_string(camera.u32(0x9c))+")";return true;}
            ++camera_controls;
            apply_camera(d,camera);
            if(!before.empty())note_camera_replay(camera,before);
            return true;
        }
        apply_camera(d,camera);
        return true;
    }
    if(callback==0x449fc0u){pull_lists();scene_environment_init_449fc0(environment_,device_,matrices_);push_lists();push_flags();++environment_inits;return true;}
    if(callback==0x44a890u){
        try{environment_frame_44a890(mode_78026c,race_mode_780258);++environment_controls;}
        catch(const std::exception& e){OR2_PORT_FAULT();
            ++environment_unanswered;last_error=std::string("44A890: ")+e.what();
            if(environment_error_first.empty())environment_error_first=e.what();
            environment_error_last=e.what();}
        return true;
    }
    return false;
}
Bytes PcSceneRenderer::environment_list(std::uint32_t token){
    if(token==0u)return Bytes(nullptr,0);
    if(token==0x844a08u&&select_table_&&!select_table_->empty())
        return Bytes(const_cast<std::uint8_t*>(select_table_->data()),select_table_->size());
    char text[80];std::snprintf(text,sizeof text,"environment list token %08x not resolved natively",token);
    throw std::runtime_error(text);
}
void PcSceneRenderer::pull_lists(){
    if(!sun_lists_)return;
    for(unsigned k=0;k<3;++k)environment_.sun_lists_7d26a8[k]=Bytes(sun_lists_->data(),12).u32(k*4);
}
void PcSceneRenderer::push_lists(){
    if(!sun_lists_)return;
    for(unsigned k=0;k<3;++k)Bytes(sun_lists_->data(),12).put32(k*4,environment_.sun_lists_7d26a8[k]);
}
void PcSceneRenderer::with_environment(Bytes vehicle,Bytes camera,
    const std::function<void(driving::PcEnvironmentFrame&,const driving::CourseCollisionTables&,driving::PcEnvironmentBlendContext&)>& fn){
    pull_lists();
    driving::Bytes flags(environment_.flags_7d28b0.data(),24);
    std::array<std::uint8_t,64> identity{};
    for(unsigned k=0;k<16;++k)driving::Bytes(identity.data(),64).putf(k*4,(k%5u)==0u?1.f:0.f);
    driving::PcEnvironmentBlendContext ec{environment_.phase_7d28c8,time_7d2934_,duration_7d28d8_,
        driving::Bytes(saved_sun_7d26d0_.data(),saved_sun_7d26d0_.size()),driving::Bytes(saved_fog_7d28e0_.data(),saved_fog_7d28e0_.size()),
        driving::Bytes(environment_.lights_899b98.data(),3*0xa0),driving::Bytes(environment_.fog_7d3a10.data(),environment_.fog_7d3a10.size()),
        driving::Bytes(identity.data(),64),matrices_};
    driving::PcEnvironmentFrame f{};
    for(unsigned k=0;k<3;++k){f.fog_lists[k]=environment_list(environment_.fog_lists_7d3a00[k]);f.sun_lists[k]=environment_list(environment_.sun_lists_7d26a8[k]);}
    f.vehicle=vehicle;f.camera=camera;f.flags_7d28b0=flags;f.nearest_7d2d58=driving::Bytes(nearest_7d2d58_.data(),nearest_7d2d58_.size());
    f.lights_899d78=driving::Bytes(environment_.lights_899b98.data()+0x1e0,6*0xa0);
    const driving::Bytes none(nullptr,0);
    const driving::CourseCollisionTables no_course{driving::CourseRunTables{none,none,none,0,false,false},none,none,none,none,0,false};
    fn(f,no_course,ec);
    time_7d2934_=ec.time_7d2934;duration_7d28d8_=ec.duration_7d28d8;environment_.phase_7d28c8=ec.phase_7d28c8;
    push_lists();
}
// 7D28B0 / 7D28C8: one PC global each (bind_course_environment), mirrored in environment():
// read before 44A890 and each 449050 frame (44AA80 writes them during START).
void PcSceneRenderer::pull_flags(){
    if(bound_flags_)environment_.flags_7d28b0=*bound_flags_;
    if(bound_phase_)environment_.phase_7d28c8=*bound_phase_;
    if(bound_fog_enabled_){
        Bytes fog(environment_.fog_7d3a10.data(),environment_.fog_7d3a10.size());
        for(unsigned layer=0;layer<3;++layer)fog.put32(layer*0x1cu,(*bound_fog_enabled_)[layer]);
    }
}
// written back after 449FC0 / 44A890.
void PcSceneRenderer::push_flags(){
    if(bound_flags_)*bound_flags_=environment_.flags_7d28b0;
    if(bound_phase_)*bound_phase_=environment_.phase_7d28c8;
    push_fog_enabled();
}
void PcSceneRenderer::push_fog_enabled(){
    if(bound_fog_enabled_){
        Bytes fog(environment_.fog_7d3a10.data(),environment_.fog_7d3a10.size());
        for(unsigned layer=0;layer<3;++layer)(*bound_fog_enabled_)[layer]=fog.u32(layer*0x1cu);
    }
}
// 44A890 (event 386 SCN_ENV control): course_environment_frame_44a890 over a PC memory view of the
// state it reads and writes, every one at its PC address except the objects the EXE reaches through
// pointers (the car, the course roots, the environment records, the 7D3188 chain), mapped at
// scratch addresses with the pointer words set to them:
//   78026C / 780258 the modes; 7D3A00 / 7D26A8 / 7D26B4 the lists: START's records (44A940's
//   pointers) once the course environment is loaded and no list token replaced them, else the
//   tokens (the car-select table 844A08 at its own address); 799D18 / 79F574 the shared car and
//   camera; 7D28B0 / 7D28C8 START's single copy (bind_course_environment); 7D2934 / 7D28D8 /
//   7D26D0 / 7D28E0 / 7D2D58 / 899B98 / 7D3A10 the renderer's; 7D2DA0 and the type-0 roots
//   780100.. the collision course; 79FCCE event 390's flags and 44C610's record.
std::uint32_t PcSceneRenderer::environment_frame_44a890(std::uint32_t mode_78026c,std::uint32_t race_mode_780258){
    pull_lists();pull_flags();
    PcRaceMemory m;
    // the EXE's read-only data (the original reads its constants there: 59943C ...); the state below shadows it
    for(std::size_t i=0;i<EmbeddedExeRangeCount;++i)m.map_const(EmbeddedExeRanges[i].base,EmbeddedExeRanges[i].data,EmbeddedExeRanges[i].size);
    std::uint32_t mode=mode_78026c,race=race_mode_780258;
    m.map(0x78026cu,reinterpret_cast<std::uint8_t*>(&mode),4);m.map(0x780258u,reinterpret_cast<std::uint8_t*>(&race),4);
    // the lists
    // Port scratch addresses, apart: chain 0E600000, car 0E700000, camera 0E780000, the three record
    // lanes 0E800000 + lane * 2 MB (admit_lane takes up to 2 MB), the course tables from 0F000000.
    // (The lane-2 light list used to sit at the car's 0EA00000: the car, mapped last, was read as it.)
    constexpr std::uint32_t RecordsBase=0x0e800000u,RecordsStride=0x00200000u;
    std::array<std::uint32_t,3> fog=environment_.fog_lists_7d3a00,sun=environment_.sun_lists_7d26a8;std::uint32_t light=0u;
    const auto none=[](const std::array<std::uint32_t,3>& v){return v[0]==0u&&v[1]==0u&&v[2]==0u;};
    const bool course=course_environment_&&course_world_&&course_environment_->initialized()&&none(fog)&&none(sun);
    if(course){
        const auto& layout=course_environment_->layout();
        for(std::uint32_t lane=0;lane<3u;++lane){auto& r=course_environment_->records(lane);
            if(!r.empty())m.map(RecordsBase+lane*RecordsStride,r.data(),r.size());}
        for(std::uint32_t slot=0;slot<3u;++slot){
            const auto& f=layout.lists[0][slot];if(f.present)fog[slot]=RecordsBase+f.offset;
            const auto& s2=layout.lists[1][slot];if(s2.present)sun[slot]=RecordsBase+RecordsStride+s2.offset;}
        if(layout.spline_present)light=RecordsBase+2u*RecordsStride;
    }
    for(const auto t:{fog[0],fog[1],fog[2],sun[0],sun[1],sun[2]})if(t&&!m.mapped(t,1)){
        if(t==0x844a08u&&select_table_&&!select_table_->empty())m.map(0x844a08u,const_cast<std::uint8_t*>(select_table_->data()),select_table_->size());   // as with_environment: 44A520 may fill its records
        else{char text[80];std::snprintf(text,sizeof text,"environment list %08x not resolved natively",t);throw std::runtime_error(text);}}
    std::array<std::uint32_t,7> lists{fog[0],fog[1],fog[2],sun[0],sun[1],sun[2],light};
    m.map(0x7d3a00u,reinterpret_cast<std::uint8_t*>(lists.data()),12);m.map(0x7d26a8u,reinterpret_cast<std::uint8_t*>(lists.data()+3),16);
    // the shared car and camera (only read)
    constexpr std::uint32_t CarBase=0x0e700000u,CameraBase=0x0e780000u;
    driving::Bytes vehicle(nullptr,0),camera(nullptr,0);
    std::array<std::uint32_t,2> objects{};
    if(vehicle_camera&&vehicle_camera(vehicle,camera)){
        m.map(CarBase,vehicle.data(),vehicle.size());m.map(CameraBase,camera.data(),camera.size());objects={CarBase,CameraBase};}
    m.map(0x799d18u,reinterpret_cast<std::uint8_t*>(&objects[0]),4);m.map(0x79f574u,reinterpret_cast<std::uint8_t*>(&objects[1]),4);
    // the retained environment state
    m.map(0x7d28b0u,reinterpret_cast<std::uint8_t*>(bound_flags_?bound_flags_->data():environment_.flags_7d28b0.data()),24);
    m.map(0x7d28c8u,reinterpret_cast<std::uint8_t*>(bound_phase_?bound_phase_:&environment_.phase_7d28c8),4);
    m.map(0x7d2934u,reinterpret_cast<std::uint8_t*>(&time_7d2934_),2);m.map(0x7d28d8u,reinterpret_cast<std::uint8_t*>(&duration_7d28d8_),4);
    m.map(0x7d26d0u,saved_sun_7d26d0_.data(),saved_sun_7d26d0_.size());m.map(0x7d28e0u,saved_fog_7d28e0_.data(),saved_fog_7d28e0_.size());
    m.map(0x7d2d58u,nearest_7d2d58_.data(),nearest_7d2d58_.size());
    m.map(0x899b98u,environment_.lights_899b98.data(),environment_.lights_899b98.size());m.map(0x7d3a10u,environment_.fog_7d3a10.data(),environment_.fog_7d3a10.size());
    // the collision course (type 0) and its matrix 7D2DA0
    std::array<std::uint8_t,64> identity{};for(unsigned k=0;k<16;++k)driving::Bytes(identity.data(),64).putf(k*4,(k%5u)==0u?1.f:0.f);
    driving::CourseWorldTables tables{};
    const bool world=course_world_&&course_world_->query_ready()&&course_world_->lane_loaded(0u);
    if(world)tables=course_world_->tables();
    if(world&&tables.transforms[0].size()==64u)std::memcpy(identity.data(),tables.transforms[0].data(),64);   // a copy: 44A8DF only reads it
    m.map(0x7d2da0u,identity.data(),64);
    constexpr std::uint32_t CourseBase=0x0f000000u;
    std::array<std::uint32_t,0x60> roots{};   // 780100..78025F (only the words 44A8DF reads are set)
    auto root=[&](std::uint32_t at,std::uint32_t v){roots[(at-0x780100u)/4u]=v;};
    if(world){
        const auto& p=tables.courses[0];std::uint32_t next=CourseBase;
        auto place=[&](std::uint32_t at,driving::Bytes b){if(!b.size())return;m.map(next,b.data(),b.size());root(at,next);next+=(std::uint32_t(b.size())+0xfffu)&~0xfffu;};
        place(0x780140u,p.runs.header);place(0x780228u,p.runs.lengths);place(0x780218u,p.runs.ranges);
        place(0x780100u,p.kinds);place(0x780110u,p.polygons);place(0x780120u,p.normals);place(0x7801f8u,p.area_lists);
        root(0x780238u,std::uint32_t(p.runs.total_length));
    }
    std::uint8_t force=world&&tables.courses[0].runs.force_ranges?1u:0u;
    m.map(0x780100u,reinterpret_cast<std::uint8_t*>(roots.data()),0x90u);m.map(0x780190u,&force,1);
    m.map(0x7801f8u,reinterpret_cast<std::uint8_t*>(roots.data()+0x3e),0x44u);
    // 79FCCE (event 390) and 44C610's record [[[7D3188]+14]+58]
    std::uint8_t area=events_?events_->slots[390].flags:std::uint8_t(0);
    m.map(0x79fcceu,&area,1);
    constexpr std::uint32_t ChainBase=0x0e600000u;
    std::array<std::uint8_t,0x100> chain{};std::uint32_t chain_root=ChainBase;
    driving::Bytes c(chain.data(),chain.size());c.put32(0x14,ChainBase+0x20u);   // [7D3188]+14 -> B; [B+58] -> the record at +80
    std::array<std::uint8_t,4> record{};
    if((area&3u)==2u&&transition_record_44c610&&transition_record_44c610(record)){
        c.put32(0x20u+0x58u,ChainBase+0x80u);for(unsigned i=0;i<4u;++i)c.put8(0x80u+i,record[i]);}
    m.map(ChainBase,chain.data(),chain.size());m.map(0x7d3188u,reinterpret_cast<std::uint8_t*>(&chain_root),4);
    // 49EED0 (the demo round 83DAF4, table-0 gate) and 49B2D0 (the countdown word 8367BC)
    PcRaceService service=[this](const PcRaceCall& k)->std::uint32_t{
        if(k.pc==0x49b2d0u){if(!timer_49b2d0)throw std::runtime_error("44A890 table-2 gate needs the 49B2D0 timer");return timer_49b2d0();}
        if(k.pc==0x49eed0u){if(!demo_round_49eed0)throw std::runtime_error("44A890 table-0 gate needs the 49EED0 demo round");return demo_round_49eed0();}
        char text[64];std::snprintf(text,sizeof text,"44A890 service %06x",k.pc);throw std::runtime_error(text);};
    PcRaceContext ctx{m,matrices_,service,nullptr};
    const auto depth=matrices_.depth;
    std::uint32_t eax=0u;
    try{eax=course_environment_frame_44a890(ctx);}
    catch(...){while(matrices_.depth>depth)driving::pc_matrix_pop(matrices_);push_fog_enabled();pull_flags();throw;}
    // 44A890 maps flags/phase directly to START, but writes fog-off into the
    // renderer's records. Publish those three headers before pulling START again.
    push_fog_enabled();
    pull_flags();   // environment() mirrors START's flags, phase and fog enables
    return eax;     // 44A890's EAX (the event callback result)
}
bool PcSceneRenderer::display_car(){
    Bytes vehicle(nullptr,0),camera(nullptr,0),body(nullptr,0);
    if(!vehicle_camera||!vehicle_camera(vehicle,camera)||!body_view||!body_view(body))return false;
    const auto model=vehicle.u8(0x11);
    if(model>=VehicleResourceIds.size())return false;
    const unsigned visual_resource=vehicle_visual_model&&vehicle_visual_model(vehicle)==ScudF40Model?ScudF40Resource:0u;
    for(const std::uint32_t id:{VehicleResourceIds[model],visual_resource?visual_resource:VehicleResourceIds[model],0xbbu}){
        if(bank_loaded(id))continue;
        std::vector<std::uint8_t> pmt;std::string error;
        if(!bank_source||!bank_source(id,pmt)||!load_bank(id,std::move(pmt),error)){++bank_failures;last_error="bank "+std::to_string(id)+": "+error;return false;}
    }
    PcEnvironmentRenderTables tables{Bytes(environment_.lights_899b98.data(),environment_.lights_899b98.size()),
        Bytes(environment_.fog_7d3a10.data(),environment_.fog_7d3a10.size()),pc_pixel_fog_740c88()};
    PcVehicleDisplayContext c{*flush_,*queue_,tables,events_?events_->slots[386].flags:std::uint8_t(0),frame_.layer_7d25f0,matrices_,body,
        std::int32_t(current_mode_),scene_82e7d4};
    c.visual_resource=visual_resource;
    if(events_){const auto& passenger=events_->slots[0x16bu];
        c.extra_passenger_present=(passenger.flags&3u)==2u&&
            (passenger.function_id==0x39u||passenger.function_id==0x3au);}

    vehicle_display_46c140(c,vehicle);++car_displays;return true;
}
// 49F3E0 (GamePlCar display): 46BD30 then 49A650 (RET).
bool PcSceneRenderer::display_race_car(){
    Bytes vehicle(nullptr,0),camera(nullptr,0),body(nullptr,0);
    if(!vehicle_camera||!vehicle_camera(vehicle,camera)||!body_view||!body_view(body))return false;
    const auto model=vehicle.u8(0x11);
    if(model>=VehicleResourceIds.size())return false;
    const unsigned visual_resource=vehicle_visual_model&&vehicle_visual_model(vehicle)==ScudF40Model?ScudF40Resource:0u;
    for(const std::uint32_t id:{VehicleResourceIds[model],visual_resource?visual_resource:VehicleResourceIds[model],0xbbu}){
        if(bank_loaded(id))continue;
        std::vector<std::uint8_t> pmt;std::string error;
        if(!bank_source||!bank_source(id,pmt)||!load_bank(id,std::move(pmt),error)){++bank_failures;last_error="bank "+std::to_string(id)+": "+error;return false;}
    }
    PcEnvironmentRenderTables tables{Bytes(environment_.lights_899b98.data(),environment_.lights_899b98.size()),
        Bytes(environment_.fog_7d3a10.data(),environment_.fog_7d3a10.size()),pc_pixel_fog_740c88()};
    PcVehicleDisplayContext c{*flush_,*queue_,tables,events_?events_->slots[386].flags:std::uint8_t(0),frame_.layer_7d25f0,matrices_,body,
        std::int32_t(current_mode_),scene_82e7d4};
    c.visual_resource=visual_resource;
    if(events_){const auto& passenger=events_->slots[0x16bu];
        c.extra_passenger_present=(passenger.flags&3u)==2u&&
            (passenger.function_id==0x39u||passenger.function_id==0x3au);}

    // 55A930(7F9460) is the C2C request manager's state word [7F9460+60] (variant 5), not a LAN
    // session; 800ABC (46C550) has no port yet and stays 0.
    c.shadow=[this,vehicle](const PcVehicleDrawCall& call){return shadow_leaf(call,vehicle);};
    vehicle_race_display_46bd30(c,race_display_,PcRaceCarDisplayInputs{request_manager_7f94c0,0u,pause_780248},vehicle,
        [this](std::uint32_t pc){++unported_leaves[pc];});
    ++race_car_displays;return true;
}
bool PcSceneRenderer::display_headlight_49f400(){
    // 49F400: [79FB50] & 3 (event 8 flags: 79FB4E + id) gate, then 4695C0(car).
    if(!events_||!(events_->slots[8].flags&3u))return true;
    Bytes vehicle(nullptr,0),camera(nullptr,0);
    if(!vehicle_camera||!vehicle_camera(vehicle,camera))return false;
    if(headlight_vb_.empty())headlight_vb_=pc_headlight_vertices_4171f0();
    const std::uint32_t texture=headlight_texture?headlight_texture():0u;
    // Typed headlights: bank 3 slot 9 from the scene's typed bank publication (requested once).
    render::typed::TextureHandle typed{};std::shared_ptr<const void> lease;
    if(static const bool on=render::typed::family_requested("OR2_TYPED_HEADLIGHTS");on){
        static bool requested=false;
        if(!requested){static const std::uint32_t slot=9u;request_typed_model_textures(3u,{&slot,1u});requested=true;}
        if(const auto bank=typed_model_bank(3u);bank.asset){typed=bank.asset->texture(9u);lease=bank.asset;}
    }
    if(pc_headlight_display_4695c0(vehicle,*flush_,device_,matrices_,headlight_vb_,texture,typed,lease))++headlight_draws_;
    return true;
}
bool PcSceneRenderer::display_ending_car(){
    Bytes vehicle(nullptr,0),camera(nullptr,0),body(nullptr,0);
    if(!vehicle_camera||!vehicle_camera(vehicle,camera)||!body_view||!body_view(body))return false;
    const auto model=vehicle.u8(0x11);
    if(model>=VehicleResourceIds.size())return false;
    const unsigned visual_resource=vehicle_visual_model&&vehicle_visual_model(vehicle)==ScudF40Model?ScudF40Resource:0u;
    for(const std::uint32_t id:{VehicleResourceIds[model],visual_resource?visual_resource:VehicleResourceIds[model],0xbbu}){
        if(bank_loaded(id))continue;
        std::vector<std::uint8_t> pmt;std::string error;
        if(!bank_source||!bank_source(id,pmt)||!load_bank(id,std::move(pmt),error)){++bank_failures;last_error="bank "+std::to_string(id)+": "+error;return false;}
    }
    PcEnvironmentRenderTables tables{Bytes(environment_.lights_899b98.data(),environment_.lights_899b98.size()),
        Bytes(environment_.fog_7d3a10.data(),environment_.fog_7d3a10.size()),pc_pixel_fog_740c88()};
    PcVehicleDisplayContext c{*flush_,*queue_,tables,events_?events_->slots[386].flags:std::uint8_t(0),frame_.layer_7d25f0,matrices_,body,
        std::int32_t(current_mode_),scene_82e7d4};
    c.visual_resource=visual_resource;
    if(events_){const auto& passenger=events_->slots[0x16bu];
        c.extra_passenger_present=(passenger.flags&3u)==2u&&
            (passenger.function_id==0x39u||passenger.function_id==0x3au);}

    c.shadow=[this,vehicle](const PcVehicleDrawCall& call){return shadow_leaf(call,vehicle);};
    c.unported=[this](std::uint32_t pc){++unported_leaves[pc];};
    std::vector<PcVehicleDrawCall> calls;
    driving::pc_matrix_push_load(matrices_,vehicle.sub(0xb0,64));                 // 409F90
    try{vehicle_ending_model_draw_469ff0(vehicle,std::int32_t(std::int8_t(model)),matrices_,calls,visual_resource);}
    catch(...){driving::pc_matrix_pop(matrices_);throw;}
    driving::pc_matrix_pop(matrices_);                                            // 40A010
    vehicle_draw_calls_execute(c,calls);++ending_car_displays;return true;
}
// ---- car shadow volumes -----------------------------------------------------
namespace {
constexpr std::uint32_t ShadowCar=0x7f000000u;   // the shared car work inside the shadow memory
// Port (render_worker.hpp): what a shadow leaf reads of the main thread's frame, copied for a
// worker command: the current matrix (slot 0 of a small stack the leaf pushes on), the light
// table 899B98 and the layer. While the worker runs, the shadow heap, the device and the
// render globals are the worker's: a main-thread shadow leaf is queued, not waited for.
struct ShadowWorkerInputs {
    std::array<std::uint8_t,4*64> stack_bytes{};
    std::array<std::uint8_t,0x960> lights{};
    std::uint32_t layer{};
    driving::PcMatrixStack stack(){return driving::PcMatrixStack{Bytes(stack_bytes.data(),stack_bytes.size()),0,0,4};}
};
std::shared_ptr<ShadowWorkerInputs> shadow_worker_inputs(const driving::PcMatrixStack& ms,const std::array<std::uint8_t,0x960>& lights,std::uint32_t layer){
    auto in=std::make_shared<ShadowWorkerInputs>();
    std::memcpy(in->stack_bytes.data(),ms.current().data(),64);
    in->lights=lights;in->layer=layer;return in;
}
bool shadow_on_worker(){return render_worker_running()&&!render_worker_thread();}
}
template<class F> bool PcSceneRenderer::with_shadow(Bytes car,F&& body,std::array<std::uint8_t,0x960>* lights){
    PcRaceMemory m;
    struct SourceView {
        std::uint32_t object{};
        const render::NativeMeshSource* source{};
        const render::MeshSourceObject* model{};
    } source_view;
    if(car.size())m.map(ShadowCar,car.data(),car.size());
    if(!lights)lights=&environment_.lights_899b98;   // a worker command passes its copy
    m.map(0x899b98u,lights->data(),lights->size());
    for(auto& [at,bytes]:shadow_.blocks)m.map(at,bytes.data(),bytes.size());
    for(const auto& [resource,base]:shadow_.bank_base)if(auto* b=bank_resources(resource))m.map(base,b->system.data(),b->system.size());
    PcShadowServices sv{m,device_,
        [this,&m](std::uint32_t n){
            const std::uint32_t at=shadow_.next;shadow_.next+=(n+15u)&~15u;
            auto& bytes=shadow_.blocks[at];bytes.assign(n,0);m.map(at,bytes.data(),bytes.size());return at;},
        [&m](std::uint32_t handle){
            // 440CD0 clears the caller's handle; storage stays mapped until
            // 46BB20 has finished reading the containing shadow object.
            if(m.u32(handle))m.put32(handle,0);},
        [this,&m](std::uint32_t resource,std::uint32_t& count,std::uint32_t& table){
            if(!bank_loaded(resource)){
                // The worker never installs a bank (the main thread reads the bank map meanwhile).
                if(render_worker_thread()){shadow_error="bank "+std::to_string(resource)+": not loaded (render worker)";return false;}
                std::vector<std::uint8_t> pmt;std::string error;
                if(!bank_source||!bank_source(resource,pmt)||!load_bank(resource,std::move(pmt),error)){shadow_error="bank "+std::to_string(resource)+": "+error;return false;}
            }
            auto* b=bank_resources(resource);if(!b)return false;
            auto it=shadow_.bank_base.find(resource);
            if(it==shadow_.bank_base.end()){
                it=shadow_.bank_base.emplace(resource,shadow_.next_bank).first;
                shadow_.next_bank+=(std::uint32_t(b->system.size())+0xfffffu)&~0xfffffu;
                m.map(it->second,b->system.data(),b->system.size());
            }
            count=b->object_count_0c;table=it->second+b->view().u32(b->object_table_20);return true;},
        [this](std::uint32_t field)->std::uint32_t{
            for(const auto& [resource,base]:shadow_.bank_base)if(auto* b=bank_resources(resource))
                if(field>=base&&field-base<b->system.size())return base;
            return 0u;},
        [this](std::uint32_t buffer,std::uint32_t flags,std::uint32_t& size)->const std::uint8_t*{
            size=device_.buffer_size(buffer);return size?device_.lock(buffer,0,0,flags):nullptr;},
        1.f,1.f};
    if constexpr(render::typed::native_renderer_required){
        sv.geometry=[this,&source_view](std::uint32_t object,std::uint32_t group_index,bool indices)->PcBufferReadView{
            if(source_view.object!=object){
                source_view={object};
                for(const auto& [resource,base]:shadow_.bank_base){
                    if(object<base)continue;
                    const auto bank=owned_banks_.find(resource);
                    if(bank==owned_banks_.end()||object-base>=bank->second->resources.system.size())continue;
                    auto* state=ensure_typed_render_state();
                    if(!state)return {};
                    std::string error;
                    const auto source=typed_mesh_source(*bank->second,*state,error);
                    if(!source)return {};
                    // The bank retains the source until this serial shadow pass returns.
                    source_view.source=source.get();
                    source_view.model=&source->objects().at(source->object_index(object-base));
                    break;
                }
            }
            if(!source_view.model)return {};
            const auto& group=source_view.model->groups.at(group_index);
            if(!indices&&group.vertex_frames.empty())return {};
            const auto bytes=source_view.source->bytes(indices?group.indices:group.vertex_frames.front());
            return {bytes.data,std::uint32_t(bytes.size)};
        };
    }
    try{body(sv,m);return true;}
    catch(const std::exception& e){OR2_PORT_FAULT();++shadow_failures;shadow_error=e.what();return false;}
}
std::uint32_t PcSceneRenderer::pixel_shader_95af9c(){
    if constexpr(render::typed::native_renderer_required)return 0u;
    if(!ps_95af9c_created_){ps_95af9c_created_=true;const auto tokens=pc_shader_tokens(0x623830u);ps_95af9c_=device_.create_pixel_shader(tokens.data());}
    return ps_95af9c_;
}
bool PcSceneRenderer::shadow_alloc(Bytes car){
    render_worker_fence();   // Port: the shadow heap is the worker's while it runs (draw_traffic_shadow)
    const bool ok=with_shadow(car,[&](PcShadowServices& sv,PcRaceMemory&){shadow_alloc_46ba20(sv,ShadowCar);});
    if(ok){++shadow_allocs;
        if(std::none_of(shadow_.cars.begin(),shadow_.cars.end(),[&](const Bytes& b){return b.data()==car.data();}))shadow_.cars.push_back(car);}
    return ok;
}
bool PcSceneRenderer::shadow_free(Bytes car){
    render_worker_fence();   // Port: the shadow heap is the worker's while it runs (draw_traffic_shadow)
    shadow_.cars.erase(std::remove_if(shadow_.cars.begin(),shadow_.cars.end(),[&](const Bytes& b){return b.data()==car.data();}),shadow_.cars.end());
    return with_shadow(car,[&](PcShadowServices& sv,PcRaceMemory& m){
        // 440CD0 on the tails: the blocks are released after 46BB20 cleared the words.
        std::vector<std::uint32_t> tails;
        for(const std::uint32_t slot:{0u,8u})if(const auto object=m.u32(ShadowCar+0x2bc+slot)){
            // 420E50 may legitimately leave the data tail empty when the
            // model is unavailable. 440CD0 accepts that empty handle.
            for(const auto tail:{m.u32(object+0x98),m.u32(ShadowCar+0x2b8+slot)})
                if(tail)tails.push_back(tail);
        }
        shadow_free_46bb20(sv,ShadowCar);
        for(const std::uint32_t t:tails){const std::uint32_t block=m.u32(t);shadow_.blocks.erase(block);}
    });
}
void PcSceneRenderer::init_shadow_shader(){
    if constexpr(render::typed::native_renderer_required)return;
    if(!shadow_.vs_created){
        shadow_.vs_created=true;
        const auto tokens=pc_shader_tokens(0x623e38u);                  // 41786C: CreateVertexShader(623E38, 955A40)
        shadow_.vs_955a40=device_.create_vertex_shader(tokens.data());
    }
}
void PcSceneRenderer::resolve_traffic_shadows(driving::PcMatrixStack& ms,std::uint32_t layer,std::array<std::uint8_t,0x960>* lights){
    if(!shadow_.pending_traffic_count)return;
    const auto current=ms.current();
    std::array<std::uint8_t,64> saved;std::memcpy(saved.data(),current.data(),saved.size());
    // Darkening clears stencil. Resolving the cropped parts in sequence
    // therefore shades their common pixels only once, retaining the road fade.
    with_shadow(Bytes(nullptr,0),[&](PcShadowServices& sv,PcRaceMemory&){
        for(unsigned i=0;i<shadow_.pending_traffic_count;++i){
            const auto& part=shadow_.pending_traffic[i];
            std::memcpy(current.data(),part.matrix.data(),64);
            PcShadowFrame frame{*flush_,ms,layer,shadow_.vs_955a40,{},true,part.alpha};
            shadow_darken_422740(sv,frame,part.object);
        }
    },lights);
    std::memcpy(current.data(),saved.data(),saved.size());
    shadow_.pending_traffic_count=0;
}
void PcSceneRenderer::draw_traffic_shadow(std::uint32_t id,unsigned alpha,unsigned part){
    if(shadow_on_worker()){   // one worker command, inputs copied (ShadowWorkerInputs)
        auto in=shadow_worker_inputs(queue_->matrices,environment_.lights_899b98,frame_.layer_7d25f0);
        const bool enabled=shadow_draw_enabled;
        render_worker_submit_ui([this,id,alpha,part,enabled,in]{
            auto ms=in->stack();traffic_shadow(id,alpha,part,enabled,ms,in->layer,&in->lights);});
        return;
    }
    traffic_shadow(id,alpha,part,shadow_draw_enabled,queue_->matrices,frame_.layer_7d25f0,nullptr);
}
void PcSceneRenderer::traffic_shadow(std::uint32_t id,unsigned alpha,unsigned part,bool enabled,driving::PcMatrixStack& ms,
    std::uint32_t layer,std::array<std::uint8_t,0x960>* lights){
    if(part!=2)resolve_traffic_shadows(ms,layer,lights);
    if(!alpha||!enabled||!bank_loaded(id>>16)){
        if(part==2)resolve_traffic_shadows(ms,layer,lights);
        return;
    }
    alpha=std::min(alpha,0x5fu);
    render_worker_fence();
    init_shadow_shader();
    if(!render::typed::native_renderer_required&&!shadow_.vs_955a40)return;
    constexpr auto light=0x899b98u+0xa0u+0x44u;  // stage directional light
    with_shadow(Bytes(nullptr,0),[&](PcShadowServices& sv,PcRaceMemory& m){
        auto& object=shadow_.traffic_meshes[id];
        if(!object){
            const auto next=sv.malloc(0xa8u);
            try{
                const bool timed=outrun::runtime::frame_profile_hitches()&&!render_worker_thread();const std::uint64_t t0=timed?OR2_PROFILE_TICK():0u;
                (void)shadow_build_420e50(sv,id,next,3u,true);
                // stutter log "ev3017:<model id>": a traffic shadow volume built (development)
                if(timed)outrun::runtime::hitch_frame().add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,3017u,id),OR2_PROFILE_TICK()-t0);
                object=next;
            }catch(...){
                if(const auto tail=m.u32(next+0x98u))shadow_.blocks.erase(m.u32(tail));
                shadow_.blocks.erase(next);
                throw;
            }
        }
        if(!m.u32(object+0x1c))return;
        PcShadowFrame frame{*flush_,ms,layer,shadow_.vs_955a40,{},true,alpha};
        shadow_draw_422550(sv,frame,object,light);
        if(m.u32(object+0x18)){
            if(part){
                ShadowHeap::TrafficPart pending{object,alpha,{}};
                std::memcpy(pending.matrix.data(),ms.current().data(),64);
                shadow_.pending_traffic[shadow_.pending_traffic_count++]=pending;
            }else shadow_darken_422740(sv,frame,object);
        }
    },lights);
    if(part==2)resolve_traffic_shadows(ms,layer,lights);
}
void PcSceneRenderer::free_traffic_shadow_bank(std::uint32_t resource){
    auto entry=shadow_.traffic_meshes.lower_bound(resource<<16);
    while(entry!=shadow_.traffic_meshes.end()&&(entry->first>>16)==resource){
        const auto object=entry->second;
        if(object){
            const Bytes work(shadow_.blocks.at(object).data(),0xa8u);
            if(const auto edges=work.u32(0xc))shadow_.blocks.erase(edges);
            shadow_.blocks.erase(object);
        }
        entry=shadow_.traffic_meshes.erase(entry);
    }
}
bool PcSceneRenderer::shadow_leaf(const PcVehicleDrawCall& call,Bytes car){
    if(!shadow_draw_enabled)return false;                               // leaves reported as unported
    if(shadow_on_worker()){   // one worker command, inputs copied (a failure counts in shadow_failures)
        auto in=shadow_worker_inputs(queue_->matrices,environment_.lights_899b98,frame_.layer_7d25f0);
        render_worker_submit_ui([this,call,car,in]{auto ms=in->stack();(void)shadow_leaf_draw(call,car,ms,in->layer,&in->lights);});
        return true;
    }
    return shadow_leaf_draw(call,car,queue_->matrices,frame_.layer_7d25f0,nullptr);
}
bool PcSceneRenderer::shadow_leaf_draw(const PcVehicleDrawCall& call,Bytes car,driving::PcMatrixStack& ms,std::uint32_t layer,
    std::array<std::uint8_t,0x960>* lights){
    init_shadow_shader();
    return with_shadow(car,[&](PcShadowServices& sv,PcRaceMemory&){
        PcShadowFrame f{*flush_,ms,layer,shadow_.vs_955a40,{}};
        f.clear_stencil=enhancements::tweak_on(enhancements::Tweak::TrafficShadows);
        if(call.pc==0x422550u){shadow_draw_422550(sv,f,call.args[0],call.args[1]);++shadow_draws;
            if(OR2_ENV_ON("OR2_SHADOW_DEBUG"))std::fprintf(stderr,"[shadow] obj=%08x verts=%u light=(%f,%f,%f) vs=%u\n",call.args[0],sv.m.u32(call.args[0]+0x18),
                sv.m.f32(call.args[1]),sv.m.f32(call.args[1]+4),sv.m.f32(call.args[1]+8),shadow_.vs_955a40);
            if(OR2_ENV_ON("OR2_SHADOW_DEBUG")){const auto b=device_.debug_stencil_box();std::fprintf(stderr,"[shadow] stencil nonzero=%zu box=%d,%d..%d,%d\n",device_.debug_stencil_nonzero(),b[0],b[1],b[2],b[3]);}
            }
        else{
            if(OR2_ENV_ON("OR2_SHADOW_DEBUG")){const auto t=pc_get_texture(device_,0);const auto pipeline=pc_effect_pipeline_trace(device_);
                std::fprintf(stderr,"[shadow] darken tex0=%u ps=%u fog=%u result0=%u colour1=%u stencil=%zu shaded=%zu quad:",t,
                    pipeline.pixel_shader,pc_get_render_state(device_,d3d9::RS_FOGENABLE),pc_get_texture_stage_state(device_,0u,28u),
                    pc_get_texture_stage_state(device_,1u,1u),device_.debug_stencil_nonzero(),device_.debug_shaded());if(t)pc_release_texture_reference(device_,t);
                for(std::uint32_t v=0;v<6u;++v){const auto p=call.args[0]+0x20u+v*0x14u;std::fprintf(stderr," (%.0f,%.0f,%.3f,%.3f %08x)",sv.m.f32(p),sv.m.f32(p+4),sv.m.f32(p+8),sv.m.f32(p+12),sv.m.u32(p+16));}
                std::fprintf(stderr,"\n");}
            const bool dbg=OR2_ENV_ON("OR2_SHADOW_DEBUG");const auto sum0=dbg?device_.debug_colour_sum():0u;
            shadow_darken_422740(sv,f,call.args[0]);
            if(dbg)std::fprintf(stderr,"[shadow] colour sum %llu -> %llu\n",(unsigned long long)sum0,(unsigned long long)device_.debug_colour_sum());
            if(OR2_ENV_ON("OR2_SHADOW_DEBUG")){std::fprintf(stderr,"[shadow] after darken shaded=%zu stencil=%zu rs:",device_.debug_shaded(),device_.debug_stencil_nonzero());
                for(std::uint32_t r:{7u,14u,15u,19u,20u,22u,24u,25u,27u,52u,53u,54u,55u,56u,57u,58u,59u,168u})std::fprintf(stderr," %u=%x",r,pc_get_render_state(device_,r));
                std::fprintf(stderr,"\n");}
        }
    },lights);
}
bool PcSceneRenderer::set_typed_reflection_texture(render::typed::Resources& resources,
        const render::NativeMaterialTexture& texture,std::shared_ptr<const void> lease){
    const auto handle=texture.texture;
    if(handle.valid()&&(!lease||texture.faces!=6u||!texture.width||texture.width!=texture.height))return false;
    if(render::typed::backend().resources.load(std::memory_order_acquire)!=&resources)return false;
    auto* state=handle.valid()?ensure_typed_render_state():typed_models_.get();
    if(!state)return !handle.valid();
    if(&state->resources!=&resources)return false;
    const auto& current=state->reflection;
    if(handle.slot==current.texture.slot&&handle.generation==current.texture.generation&&texture.width==current.width&&
       texture.height==current.height&&texture.faces==current.faces&&state->reflection_lease==lease)return true;
    auto previous_resource=render::typed::NoIndex;
    for(const auto token:reflection_texture_slots_){
        const auto resource=token>>16u;
        if(resource==previous_resource)continue;
        previous_resource=resource;
        const auto bank=state->banks.find(resource);
        if(bank!=state->banks.end())bank->second.invalidate();
    }
    state->reflection=texture;
    state->reflection_lease=handle.valid()?std::move(lease):nullptr;
    return true;
}

bool PcSceneRenderer::bind_car_reflection(std::uint32_t token,std::uint32_t compatibility_texture){
#if defined(OR2_DEV_HOST_HOOKS)
    if(static const bool stock=std::getenv("OR2_HOST_STOCK_CAR_REFLECTION")!=nullptr;stock)return true;
#endif
    if(!texture_swap_406630(token,compatibility_texture))return false;
    if(reflection_texture_slots_.insert(token).second&&typed_models_&&typed_models_->reflection_lease){
        const auto bank=typed_models_->banks.find(token>>16u);
        if(bank!=typed_models_->banks.end())bank->second.invalidate();
    }
    return true;
}

bool PcSceneRenderer::texture_swap_406630(std::uint32_t token,std::uint32_t texture){
    render_worker_fence();   // Port: render_worker.hpp (the worker's flushes read the banks)
    auto* r=bank_resources(token>>16);
    if(!r){   // not loaded yet here (the PC has it resident): applied when load_bank brings it
        for(auto& p:pending_swaps_406630)if(p.first==token){pc_add_texture_reference(device_,texture);pc_release_texture_reference(device_,p.second);p.second=texture;return true;}
        pc_add_texture_reference(device_,texture);pending_swaps_406630.push_back({token,texture});++texture_swaps_deferred;return true;}
    if(!r->texture_table_24){++texture_swap_failures;return false;}
    auto v=r->view();const std::uint32_t index=token&0xffffu;
    if(index>=v.u32(8)){++texture_swaps;return true;}
    const std::uint32_t slot=v.u32(r->texture_table_24)+index*4u;
    const auto old=v.u32(slot);
    if(old!=texture){
        if(typed_models_)typed_models_->colour_texture_views.erase(token);
        pc_native_course_invalidate(*r,PcNativeCourseInvalidation::TextureBindings);
    }
    // The slot owns a separate reference from the reflection producer. Acquire
    // it before releasing the old slot, including when both handles are equal.
    pc_add_texture_reference(device_,texture);
    if(old){
        // The bank's own texture is kept for 4489F0 (restore_texture_swaps_4489f0); later swaps release.
        if(!swapped_originals_406630.count(token))swapped_originals_406630[token]=old;else pc_release_texture_reference(device_,old);
    }
    v.put32(slot,texture);++texture_swaps;return true;
}
void PcSceneRenderer::restore_texture_swaps_4489f0(){
    render_worker_fence();   // Port: render_worker.hpp (the worker's flushes read the banks)
    if(typed_models_&&typed_models_->reflection_lease)
        (void)set_typed_reflection_texture(typed_models_->resources,{},{});
    reflection_texture_slots_.clear();
    for(const auto& [token,original]:swapped_originals_406630){
        if(typed_models_)typed_models_->colour_texture_views.erase(token);
        auto* r=bank_resources(token>>16);
        if(!r||!r->texture_table_24){pc_release_texture_reference(device_,original);continue;}
        auto v=r->view();const std::uint32_t index=token&0xffffu;
        if(index>=v.u32(8)){pc_release_texture_reference(device_,original);continue;}
        const std::uint32_t slot=v.u32(r->texture_table_24)+index*4u;
        pc_native_course_invalidate(*r,PcNativeCourseInvalidation::TextureBindings);
        if(const auto now=v.u32(slot))pc_release_texture_reference(device_,now);
        v.put32(slot,original);
    }
    swapped_originals_406630.clear();
    for(auto& p:pending_swaps_406630)pc_release_texture_reference(device_,p.second);   // the next race asks again
    pending_swaps_406630.clear();
}
void PcSceneRenderer::remake_bank_textures(){
    // Redirects are process-wide, while previously accepted draw packets can
    // still be replaying. Retire their CPU consumers before publishing a new
    // mapping, even when every replacement texture is already cached.
    render_worker_fence();device_.diagnostic_drain();
    if(typed_models_)typed_models_->colour_texture_views.clear();
    retire_prepared_recipes();
    // Every texture a bank loaded follows the current choice: where that gives another file than
    // the one loaded, the loaded handle is drawn as the other version (pc_texture_redirect), else
    // as itself. The other version, once made, stays made (replacements): later switches only move
    // the redirect, without a texture made again (r4dius 2026-10-21). The bank's handles never
    // change: the game keeps copies of them (particles, reflections) and slots given dynamic
    // textures stay as they are.
    const auto t0=std::chrono::steady_clock::now();
    std::size_t redirected=0,same=0,made=0,failed=0;
    for(const auto& [id,bank]:banks_){
        if(!bank||!bank->texture_table_24||!bank->video)continue;
        pc_native_course_invalidate(*bank,PcNativeCourseInvalidation::TextureBindings);
        if(bank->replacement_sources.size()<bank->made_textures.size())bank->replacement_sources.resize(bank->made_textures.size());
        for(std::uint32_t i=0;i<bank->made_textures.size();++i){
            const auto loaded=bank->made_textures[i];if(!loaded)continue;
            const auto want=pmt_texture_pack_source(*bank,i);
            auto& replacement=bank->replacements[i];
            if(want==bank->made_sources[i]){if(replacement)pc_texture_redirect_set(loaded,0);++same;continue;}
            if(!replacement||bank->replacement_sources[i]!=want){
                std::string source;bool native_file=false;
                const auto made_now=pmt_texture_create(*bank,i,device_,&source,nullptr,&native_file);
                if(!made_now){++failed;continue;}
                if(source==bank->made_sources[i]){pc_release_texture_reference(device_,made_now);if(replacement)pc_texture_redirect_set(loaded,0);++same;continue;}
                if(replacement){pc_texture_redirect_set(loaded,0);pc_release_texture_reference(device_,replacement);}
                replacement=made_now;bank->replacement_sources[i]=source;++made;
                if constexpr(render::typed::native_renderer_required)
                    bank->record_native_file_texture(i,true,native_file?made_now:0u);
            }
            pc_texture_redirect_set(loaded,replacement);++redirected;
        }
    }
    std::fprintf(stderr,"[texture_packs] textures switched: %zu replaced (%zu made now), %zu as loaded, %zu failed, %zu banks in %.1f ms (arcade textures %s)\n",
        redirected,made,same,failed,banks_.size(),std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count(),
        enhancements::tweak_on(enhancements::Tweak::ArcadeTextures)?"on":"off");
#if OR2_GAMEPLAY_DIAGNOSTICS
    audit_bank_textures("textures switched");audit_countdown_=120u;
#endif
}
void PcSceneRenderer::reload_model_banks(){
    if(!bank_reread){std::fprintf(stderr,"[arcade_models] no bank reader: models from the next load\n");return;}
    std::vector<std::tuple<std::uint32_t,std::string,std::vector<std::uint8_t>>> banks;
    for(const auto& e:owned_banks_){
        if(e.first==0x57u||e.first==0xd0u)continue;   // mapped into the race memory once (native_race_effects)
        std::string relative;std::vector<std::uint8_t> pmt;
        if(bank_reread(e.first,relative,pmt))banks.emplace_back(e.first,std::move(relative),std::move(pmt));
    }
    reload_model_banks(std::move(banks));
}
void PcSceneRenderer::reload_model_banks(std::vector<std::tuple<std::uint32_t,std::string,std::vector<std::uint8_t>>> banks){
    render_worker_fence();device_.diagnostic_drain();
    retire_prepared_recipes();
    std::size_t replaced=0,same=0,later=0,failed=0;
    // Banks still loading (read before the switch) are finished now, then swapped as the others: none
    // is left in the other version beside lists and banks of the new one.
    for(auto& [id,relative,pmt]:banks){
        (void)relative;(void)pmt;
        for(auto it=pending_banks_.begin();it!=pending_banks_.end();++it){
            if(it->resource!=id)continue;
            auto p=std::move(*it);pending_banks_.erase(it);
            try{while(!step_bank(p)){}install_bank(id,std::move(p.bank));}catch(const std::exception&){OR2_PORT_FAULT();++failed;}
            break;
        }
    }
    for(auto& [id,relative,pmt]:banks){
        if(!owned_banks_.count(id))continue;   // released while the files were read
        const int kind=enhancements::arcade_model_kind(relative);if(!kind)continue;
        auto& old=owned_banks_[id];
        if(pmt==*old->pmt){++same;continue;}
        std::string error;auto fresh=open_bank(std::move(pmt),error);if(!fresh){++failed;continue;}
        // Another object count: only the course banks. Their lists come with them, the backdrops (BK/cs_BK_*,
        // cs_LRBK_*, cs_ENVBK_*) have none and are drawn by index: an object the other version lacks is
        // skipped (405360, 406780), as in a race loaded with that version.
        {auto v=fresh->resources.view();
         // (another texture count is fine: the texture slots are made again below, the old ones released)
         if(kind!=3&&v.u32(4)!=old->resources.object_count_0c){
             platform::fault_log("[arcade_models] %s kept: %u objects / %u textures, %u / %u in the other version",relative.c_str(),
                 unsigned(old->resources.object_count_0c),unsigned(old->resources.view().u32(8)),unsigned(v.u32(4)),unsigned(v.u32(8)));
             if(static const bool trace=std::getenv("OR2_ARCADE_TIMING")!=nullptr;trace)std::fprintf(stderr,"[arcade_models] kept %02x %s: %u objects / %u textures, %u / %u in the other version\n",unsigned(id),relative.c_str(),
                 unsigned(old->resources.object_count_0c),unsigned(old->resources.view().u32(8)),unsigned(v.u32(4)),unsigned(v.u32(8)));
             ++later;continue;}}
        PendingBank p;p.resource=id;p.bank=std::move(fresh);pmt_objects_begin_42e490(p.bank->resources,p.cursor);
        try{while(!step_bank(p)){}}catch(const std::exception&){OR2_PORT_FAULT();++failed;continue;}
        auto& nr=p.bank->resources;auto& orr=old->resources;
        auto nv=nr.view();auto ov=orr.view();
        const auto ntable=nv.u32(nr.texture_table_24),otable=ov.u32(orr.texture_table_24),count=ov.u32(8),fresh_count=nv.u32(8);
        for(std::uint32_t i=0;i<count&&i<orr.made_textures.size();++i){
            // TEXTURES redirects of the old textures dropped (the new ones follow the current choice)
            if(orr.replacements[i]){pc_texture_redirect_set(orr.made_textures[i],0);pc_release_texture_reference(device_,orr.replacements[i]);orr.replacements[i]=0;}
            const std::uint32_t token=(id<<16)|i;const auto slot=ov.u32(otable+i*4u);
            if(auto it=swapped_originals_406630.find(token);it!=swapped_originals_406630.end()&&i<fresh_count){
                // a 406630 swap (the reflection cube in a car slot) stays: the new slot takes it,
                // the new bank's own texture becomes the one 4489F0 restores
                pc_add_texture_reference(device_,slot);it->second=nv.u32(ntable+i*4u);nv.put32(ntable+i*4u,slot);
                pc_release_texture_reference(device_,slot);pc_release_texture_reference(device_,orr.made_textures[i]);
            }else pc_release_texture_reference(device_,slot);
        }
        // The cars' shadow volumes keep pointers into the shadow bank (46BA20): freed before the swap
        // and made again on the new bank, as at the race start.
        std::vector<Bytes> shadowed;
        if(shadow_.bank_base.count(id)){shadowed=shadow_.cars;for(const auto& car:shadowed)(void)shadow_free(car);shadow_.bank_base.erase(id);}
        free_traffic_shadow_bank(id);
        const auto post_load=std::move(old->post_load);
        pmt_objects_release(orr,device_);
        install_bank(id,std::move(p.bank));
        // What the game set on the old bank's objects after its load, on the new one (the sky lost its shaders).
        if(auto* fresh=bank_resources(id))for(const auto& e:post_load){
            if(e[0]==0x4103f0u)(void)object_shaders_4103f0((id<<16)|e[1],e[2]);
            else if(e[0]==0x4066d0u)(void)object_group_type_4066d0((id<<16)|e[1],e[2]);
            else (void)object_mesh_flags_406730((id<<16)|e[1],e[2],e[3]);
            (void)fresh;
        }
        for(const auto& car:shadowed)(void)shadow_alloc(car);
        if(static const bool trace=std::getenv("OR2_ARCADE_TIMING")!=nullptr;trace)std::fprintf(stderr,"[arcade_models] swapped %02x %s\n",unsigned(id),relative.c_str());
        ++replaced;
    }
    std::fprintf(stderr,"[arcade_models] models reloaded: %zu replaced, %zu unchanged, %zu at their next load, %zu failed (arcade models %s)\n",
        replaced,same,later,failed,enhancements::tweak_on(enhancements::Tweak::ArcadeModels)?"on":"off");
#if OR2_GAMEPLAY_DIAGNOSTICS
    audit_bank_textures("models reloaded");audit_countdown_=120u;
#endif
}
void PcSceneRenderer::replace_texture_bindings(std::uint32_t previous,std::uint32_t replacement){
    render_worker_fence();   // Port: render_worker.hpp (the worker's flushes read the banks)
    if(!previous||previous==replacement)return;
    for(const auto& entry:banks_){
        auto& bank=*entry.second;if(!bank.texture_table_24)continue;
        auto bytes=bank.view();const auto table=bytes.u32(bank.texture_table_24);
        for(std::uint32_t i=0;i<bytes.u32(8);++i){
            const auto slot=table+i*4u;if(bytes.u32(slot)!=previous)continue;
            pc_native_course_invalidate(bank,PcNativeCourseInvalidation::TextureBindings);
            pc_add_texture_reference(device_,replacement);bytes.put32(slot,replacement);pc_release_texture_reference(device_,previous);
        }
    }
    for(auto& swap:pending_swaps_406630)if(swap.second==previous){
        pc_add_texture_reference(device_,replacement);swap.second=replacement;pc_release_texture_reference(device_,previous);
    }
}
bool PcSceneRenderer::environment_map_46bbc0(driving::Bytes car){
    const std::int32_t model=std::int8_t(car.u8(0x11));
    std::uint32_t token=0;bool found=false;
    for(std::size_t i=0;i<EmbeddedExeRangeCount&&!found;++i){const auto& e=EmbeddedExeRanges[i];
        const std::uint32_t a=0x5b2fe4u+std::uint32_t(model)*8u;
        if(a>=e.base&&a+4u<=e.base+e.size){std::memcpy(&token,e.data+(a-e.base),4);found=true;}}
    if(!found){++texture_swap_failures;return false;}
    const auto cube=globals_.w(0x8a89f4);
    if(!bind_car_reflection(token,cube))return false;
    // The optional car keeps the original F40 physics/layout byte, while its
    // materials live in a separate bank. Publish the live cube to both banks.
    if(vehicle_visual_model&&vehicle_visual_model(car)==ScudF40Model)
        return bind_car_reflection((ScudF40Resource<<16)|(token&0xffffu),cube);
    return true;
}
// 449050: the frame (pc_frame_render.cpp frame_render_449050).
void PcSceneRenderer::render_frame(driving::PcEventControlState& events,std::uint32_t mode_78026c,const std::array<std::uint8_t,64>* course_matrix){
    run_frame(events,mode_78026c,false,course_matrix);
}
// 449220 after 449050 (the frame step's 4819C0, the C2C photo request's shot): the photo scene
// pass into the current target, with the same display services as the frame.
bool PcSceneRenderer::render_photo_pass(driving::PcEventControlState& events,std::uint32_t mode_78026c,render::typed::TargetHandle target){
    render::typed::PassDesc pass;
    bool failed=false;
    struct DestinationScope {
        PcFlushContext& flush;
        const render::typed::PassDesc* saved;
        PcFlushContext::PendingTargetClear* saved_clear;
        bool* saved_failure;
        ~DestinationScope(){
            flush.typed_destination=saved;
            flush.typed_pending_clear=saved_clear;
            flush.typed_destination_failed=saved_failure;
        }
    } destination{*flush_,flush_->typed_destination,flush_->typed_pending_clear,flush_->typed_destination_failed};
    if(target.valid()){
        pass.colour.target=pass.depth.target=target;
        render::typed::set_pass_viewport(pass,pc_render_viewport(device_));
        flush_->typed_destination=&pass;
        flush_->typed_pending_clear=nullptr;
        flush_->typed_destination_failed=&failed;
    }
    run_frame(events,mode_78026c,true,nullptr);
    return !failed;
}
void PcSceneRenderer::run_frame(driving::PcEventControlState& events,std::uint32_t mode_78026c,bool photo,const std::array<std::uint8_t,64>* course_matrix){
    // Join BEFORE frame RAII, source options or Producer invalidation can change.
    pc_native_pass_traversal_source_fence();
    struct TraversalFrameScope {
        PcNativePassTraversalFrame& value;PcNativePassTraversalFrame old;
        ~TraversalFrameScope(){value=old;}
    } traversal_frame_scope{flush_->native_pass_traversal_frame,flush_->native_pass_traversal_frame};
    flush_->native_pass_traversal_frame={};
    struct PersistentScope {bool& value;bool old;~PersistentScope(){value=old;}} persistent_scope{flush_->persistent_course_allowed,flush_->persistent_course_allowed};
    flush_->persistent_course_allowed=!render::typed::native_renderer_required&&
        (g_native_course_preparation||g_native_course_submission||g_native_scene_submission)&&!photo&&gameplay_diag::race_mode(mode_78026c)&&!render_worker_running();
    if(flush_->persistent_course_allowed){
        for(auto& entry:owned_banks_){auto& bank=entry.second->resources;
            if(bank.native_course_attempted)continue;
            bank.native_course_attempted=true;bank.native_course=pc_prepare_native_course_bank(entry.first,bank);
        }
    }
    const PcRenderLightContextScope native_light_context(flush_->native_render_light_allowed,
        mode_78026c,photo,g_render_light_native&&render_worker_running(),g_render_light_native);
    if(g_static_material_control)prepare_static_material_frame(!photo&&gameplay_diag::race_mode(mode_78026c)&&!render_worker_running()&&
        g_render_prepared_fast&&!g_render_cpu_layers_fast&&!g_object_constants_lazy&&!g_ordered_material_programs&&!g_ordered_material_validate&&!g_surface_batches&&
        !pc_perf_zone_needed()&&!cpu_attribution::enabled()&&!runtime_attribution_enabled()&&!enhancements::fsr_capture_active()&&
        gameplay_diag::surface_batch_diagnostics_allowed()&&!gameplay_diag::wireframe_applied.load(std::memory_order_relaxed)&&!gameplay_diag::track_resources.load(std::memory_order_relaxed));
    else{flush_->static_material_control=nullptr;if(static_material_active_)retire_static_material_control();}
    if(g_flat_node_preparation)prepare_flat_node_frame(!photo&&gameplay_diag::race_mode(mode_78026c)&&!render_worker_running()&&
        g_render_cpu_fast&&!g_node_matrix_reuse&&!g_node_cull_groups&&!pc_perf_enabled()&&!cpu_attribution::enabled()&&!runtime_attribution_enabled()&&
        gameplay_diag::surface_batch_diagnostics_allowed()&&!gameplay_diag::wireframe_all());
    else{queue_->flat_nodes_serial=false;if(flat_nodes_active_)retire_flat_node_preparations();}
    if(prepared_recipes_&&!gameplay_diag::race_mode(mode_78026c))retire_prepared_recipes();
    if(g_prepared_original_recipes)prepare_recipe_frame(!photo&&gameplay_diag::race_mode(mode_78026c)&&!render_worker_running());
    else flush_->prepared_recipes=nullptr;
    // The census is one serial PMT frame. Asynchronous traversal keeps the
    // request armed rather than racing a worker or changing its scheduling.
    const draw_census::FrameScope census(frames,mode_78026c,!photo&&!render_worker_running(),render_worker_running);
#if OR2_GAMEPLAY_DIAGNOSTICS
    // This first attribution lane covers the scene's producer thread. Keep
    // traversal workers and intrusive census/batch replay explicitly unsupported.
    std::optional<cpu_attribution::Window> attribution_window;
    if(!photo&&gameplay_diag::race_mode(mode_78026c)&&cpu_attribution::enabled())
        attribution_window.emplace(!render_worker_running()&&!draw_census::active()&&!g_surface_batches);
    auto attribution_context=cpu_attribution::current_context();
    if(cpu_attribution::active()&&attribution_context.phase==cpu_attribution::Unknown)attribution_context.phase=0;
    const cpu_attribution::ContextScope attribution_root_context(attribution_context);
    const PcPerfScope attribution_root([]()->PcPerfZone*{
        if(!cpu_attribution::active())return nullptr;
        static PcPerfZone zone("renderer attributed frame");return &zone;
    }());
#endif
    const gameplay_diag::CpuScope diagnostic_cpu(gameplay_diag::Feature::Render);
    flush_->goal_trace=current_goal_render_trace();
    events_=&events;
    if(current_mode_==13u&&mode_78026c!=13u&&typed_models_){
        typed_models_->prepared_meshes.clear();
        if(!OR2_ENV_ON("OR2_TYPED_RETAIN_START_TEXTURES"))typed_models_->prepared_textures.clear();
    }
    if(gameplay_diag::race_mode(current_mode_)&&!gameplay_diag::race_mode(mode_78026c)&&
       typed_models_&&OR2_ENV_ON("OR2_TYPED_RETAIN_START_TEXTURES")){
        // Release unused startup leases at race exit. A published asset
        // already owns the exact textures it accepted from the startup set.
        typed_models_->prepared_textures.clear();
    }
    if(current_mode_==16u&&mode_78026c!=16u&&typed_models_){
        typed_models_->stream_alpha_profile.reset();
        typed_models_->stream_world_profile.reset();
        typed_models_->stream_world_frame=0;
#if OR2_GAMEPLAY_DIAGNOSTICS
        typed_models_->retained_course_layout.reset();
#endif
    }
    current_mode_=mode_78026c;
    if(gameplay_diag::skip(gameplay_diag::Feature::Render)){
        frame_begin_448db0(*flush_,frame_,PcFrameInputs{});
        // Flush the existing sprite queue even for a blank scene. Paused menu
        // draws bypass suppression; racing HUD draws are discarded, not retained.
        const gameplay_diag::UiScope keep_menu(mode_78026c==18u||camera_pause_780248()!=0);
        if(leaf_hook)leaf_hook(0x42d710u,0x15u);
        frame_end_448e40(*flush_,frame_);++frames;return;
    }

    // Keep the resident profile published between frames too: a menu
    // request must not change glare/fog while the old banks are displayed.
    if(bank_reread)enhancements::set_arcade_models_rendering_override(this,rendered_arcade_models_);
    // Port diagnostic: OR2_CARLIGHT_FLIP_AT=<n>: CAR LIGHTING flipped the same way (dev builds).
    if(static const long flip=(DevSwitches||gameplay_diag::Built)&&std::getenv("OR2_CARLIGHT_FLIP_AT")?std::atol(std::getenv("OR2_CARLIGHT_FLIP_AT")):-1;flip>0&&banks_.size()>=2){
        static long frames=0;
        if(++frames%flip==0)enhancements::set_tweak(enhancements::Tweak::CarLightingPc,!enhancements::tweak_on(enhancements::Tweak::CarLightingPc));
    }
    // Port (CAR LIGHTING): the loaded arcade cars' materials switched at once (a few records each).
    if(const bool pc=enhancements::tweak_on(enhancements::Tweak::CarLightingPc);pc!=car_lighting_pc_)apply_car_lighting(pc);
    // Port diagnostic: OR2_ARCADE_FLIP_AT=<n>: TEXTURES flipped as the menu does every n scene frames
    // counted while two banks or more are resident (a race).
    if(static const long flip=(DevSwitches||gameplay_diag::Built)&&std::getenv("OR2_ARCADE_FLIP_AT")?std::atol(std::getenv("OR2_ARCADE_FLIP_AT")):-1;flip>0&&banks_.size()>=2){
        static long frames=0;
        if(++frames%flip==0){enhancements::set_tweak(enhancements::Tweak::ArcadeTextures,!enhancements::tweak_on(enhancements::Tweak::ArcadeTextures));enhancements::texture_packs_changed();}
    }
    // Port diagnostic: OR2_MODELS_FLIP_AT=<n>: MODELS flipped the same way.
    if(static const long flip=(DevSwitches||gameplay_diag::Built)&&std::getenv("OR2_MODELS_FLIP_AT")?std::atol(std::getenv("OR2_MODELS_FLIP_AT")):-1;flip>0&&banks_.size()>=2){
        static long frames=0;
        if(++frames%flip==0){enhancements::set_tweak(enhancements::Tweak::ArcadeModels,!enhancements::tweak_on(enhancements::Tweak::ArcadeModels));enhancements::arcade_models_changed();}
    }
    // TEXTURES / MODELS changed: in a race (background reads on) the other version is prepared off
    // the game thread (the arcade worker, a reading thread) and put in place in one frame once ready;
    // the current one is drawn until then. Synchronous runs (the host checks) switch at once.
    const bool live=!retail_asset_background_synchronous();
    bool appearance_changed=false;
    if(!photo){
    appearance_.begin_mode(mode_78026c);
    if(const auto g=enhancements::texture_packs_generation();g!=texture_generation_){
        if(live&&(!texture_switch_asked_||texture_switch_for_!=g)){
            texture_switch_asked_=true;texture_switch_for_=g;texture_switch_wait_.clear();
            for(const auto& [id,bank]:banks_)if(bank&&bank->texture_table_24&&bank->video){
                auto names=enhancements::arcade_textures_request(pmt_texture_sources(*bank));
                texture_switch_wait_.insert(texture_switch_wait_.end(),names.begin(),names.end());}
        }
        if((!live||enhancements::arcade_textures_ready(texture_switch_wait_))&&appearance_.prepare()){
            texture_generation_=g;texture_switch_asked_=false;texture_switch_wait_.clear();remake_bank_textures();appearance_changed=true;}
    }
    const auto models_requested=enhancements::arcade_models_generation();
    // Coalesce requests without waiting for an obsolete read/conversion on
    // this foreground thread. The current resident banks/profile remain live.
    // A single in-progress file is indivisible; its result stays job-owned.
    if(model_switch_&&(model_switch_for_!=models_requested||!live||!bank_reread)){
        model_switch_->cancel.store(true,std::memory_order_relaxed);
    }
    if(model_switch_&&model_switch_->cancel.load(std::memory_order_relaxed)&&model_switch_->done.load(std::memory_order_acquire)){
        model_switch_thread_.join();model_switch_.reset();
    }
    if(const auto g=models_requested;g!=model_generation_){
        if(!live||!bank_reread){
            if(appearance_.prepare()){
            model_generation_=g;
            if(bank_reread&&model_files&&model_file_read&&model_files_install){
                auto files=model_files();for(auto& f:files)model_file_read(f);course_lists_swap=model_files_install(files);}
            reload_model_banks();course_lists_swap.clear();
            rendered_arcade_models_=enhancements::tweak_on(enhancements::Tweak::ArcadeModels);
            enhancements::set_arcade_models_rendering_override(this,bank_reread?int(rendered_arcade_models_):-1);
            appearance_changed=true;}}
        else if(!model_switch_){
            enhancements::set_arcade_models_rendering_override(this,rendered_arcade_models_);
            try{
            model_switch_=std::make_shared<ModelSwitch>();model_switch_for_=g;
            std::vector<std::uint32_t> ids;   // 0x57, 0xD0: mapped into the race memory once (native_race_effects)
            for(const auto& e:owned_banks_)if(e.first!=0x57u&&e.first!=0xd0u)ids.push_back(e.first);
            for(const auto& p:pending_banks_)if(p.resource!=0x57u&&p.resource!=0xd0u)ids.push_back(p.resource);   // loading: finished at the swap
            if(model_files&&model_file_read)model_switch_->files=model_files();
            model_switch_thread_=std::thread([s=model_switch_,ids,g,reread=bank_reread,read=model_file_read]{
                const auto cancelled=[&]{return s->cancel.load(std::memory_order_relaxed)||enhancements::arcade_models_generation()!=g;};
                try{
                if(read)for(auto& f:s->files){if(cancelled())break;read(f);}
                for(const auto id:ids){
                    if(cancelled())break;
                    std::string relative;std::vector<std::uint8_t> pmt;
                    if(!reread(id,relative,pmt))continue;
                    if(cancelled())break;
                    auto names=enhancements::arcade_textures_request_pmt(pmt);
                    s->textures.insert(s->textures.end(),names.begin(),names.end());
                    s->banks.emplace_back(id,std::move(relative),std::move(pmt));
                }
                }catch(...){s->failure=std::current_exception();}
                s->done.store(true,std::memory_order_release);});
            }catch(const std::exception& error){
                model_switch_.reset();model_generation_=g;++bank_failures;
                last_error=std::string("model switch start: ")+error.what();
                std::fprintf(stderr,"[arcade_models] %s; resident profile retained\n",last_error.c_str());
            }
        }else if(model_switch_for_==g&&model_switch_->done.load(std::memory_order_acquire)&&model_switch_->failure){
            model_switch_thread_.join();auto s=std::move(model_switch_);model_generation_=g;++bank_failures;
            try{std::rethrow_exception(s->failure);}catch(const std::exception& error){last_error=std::string("model switch: ")+error.what();}
            catch(...){last_error="model switch: unknown worker failure";}
            std::fprintf(stderr,"[arcade_models] %s; resident profile retained\n",last_error.c_str());
        }else if(model_switch_for_==g&&model_switch_->done.load(std::memory_order_acquire)&&enhancements::arcade_textures_ready(model_switch_->textures)&&appearance_.prepare()){
            model_switch_thread_.join();model_generation_=g;
            auto s=std::move(model_switch_);
            // The cached files and the course lanes first (the AREA remakes the lane images before its
            // display this frame), then every bank, the course sections with them.
            if(model_files_install)course_lists_swap=model_files_install(s->files);
            reload_model_banks(std::move(s->banks));course_lists_swap.clear();
            rendered_arcade_models_=enhancements::tweak_on(enhancements::Tweak::ArcadeModels);
            enhancements::set_arcade_models_rendering_override(this,rendered_arcade_models_);
            appearance_changed=true;
        }
    }
    if(appearance_changed)appearance_.changed();
    }
    select_glare_resources(enhancements::sky_glow_on());
    // Port: sky_glow: a RESOLUTION change makes the glow targets again at a quarter of the new image
    // (the old set is released as 417ECA does; backends keep it until the GPU is done with it).
    if(sky_glow_active_&&glare_resources_[1].initialized&&enhancements::sky_glow_target_stale()){
        auto in=glare_inputs();in.glare_95af09=1;
        glare_release_targets_414c80(*flush_,in);glare_create_targets_414c00(*flush_,in);save_glare_resources();
    }
    if(pc_native_pass_traversal_enabled()&&render_worker_running()&&g_native_scene_submission&&
       !photo&&gameplay_diag::race_mode(mode_78026c)&&!flush_->goal_trace&&
       flush_->material_programs_safe&&flush_->surface_buffers_safe&&flush_->shader_cache){
        flush_->native_pass_traversal_frame={&globals_,flush_->shader_cache,std::uint64_t(frames)+1u,
            true,true,pc_native_pass_capture_traversal_options()};
    }
    prepare_native_pass_resources();
    struct TypedModelFlushScope {
        PcFlushContext& flush;
        bool installed{};
        ~TypedModelFlushScope(){if(installed)flush.typed_model_flush={};}
    } typed_scope{*flush_};
    static const bool typed_models_requested=render::typed::family_requested("OR2_TYPED_MODELS");
    static const bool typed_start_requested=render::typed::family_requested("OR2_TYPED_RACE_START");
    static const bool typed_all_scenes=render::typed::family_requested("OR2_TYPED_ALL_SCENES");
    const bool typed_start=typed_start_requested&&(mode_78026c==13u||mode_78026c==32u);
    if(typed_models_requested&&!render_worker_running()&&
       (typed_all_scenes||(!photo&&(gameplay_diag::race_mode(mode_78026c)||typed_start)))&&ensure_typed_render_state()){
#ifdef __SWITCH__
        if(mode_78026c==13u)typed_models_->startup_mesh_jobs_queued=false;
        if(mode_78026c==16u&&!typed_models_->startup_mesh_jobs_queued&&!async_model_mesh_banks().empty()&&
           !retail_asset_background_synchronous()){
            // Replay and startup loaders can run synchronously until the race.
            typed_models_->startup_mesh_jobs_queued=true;
            for(const auto resource:async_model_mesh_banks())
                if(auto owner=owned_banks_.find(resource);owner!=owned_banks_.end())
                    queue_typed_model_geometry(resource,*owner->second);
        }
#endif
        prepare_typed_model_banks();
        flush_->typed_model_flush=[this](auto& c,const auto& q,const auto& order){
            return flush_typed_models(c,q,order);
        };
        typed_scope.installed=true;
    }
    refresh_screen_projection();
    pull_flags();   // 44AA80 (START) may have written 7D28B0 / 7D28C8 since the last callback
    if(clear_colour_89bd5c)frame_.clear_colour_89bd5c=*clear_colour_89bd5c;
    PcEnvironmentRenderTables tables{Bytes(environment_.lights_899b98.data(),environment_.lights_899b98.size()),
        Bytes(environment_.fog_7d3a10.data(),environment_.fog_7d3a10.size()),pc_pixel_fog_740c88()};
    struct Ctx{PcSceneRenderer* self;};
    Ctx ctx{this};
    PcSceneDisplayServices display{&ctx,
        [](void* u,std::uint32_t callback,std::uint32_t work,std::uint32_t event){
            auto& r=*static_cast<Ctx*>(u)->self;
#if OR2_GAMEPLAY_DIAGNOSTICS
            auto attribution=cpu_attribution::current_context();attribution.caller=callback;
            attribution.bank=attribution.object=attribution.node=attribution.mesh=attribution.material=attribution.pass=cpu_attribution::Unknown;
            if((attribution.phase==0u||attribution.phase==cpu_attribution::Unknown)&&gameplay_diag::display_feature(callback,event)==gameplay_diag::Feature::Hud)attribution.phase=4;
            const cpu_attribution::ContextScope attribution_scope(attribution);
            OR2_PERF_ZONE("renderer display callback");
#endif
            // stutter log "ev<event+0x4000>:<callback>": each display of layer 6 (development)
            struct Lap{bool on;std::uint64_t t0;std::uint32_t e,cb;~Lap(){if(on)outrun::runtime::hitch_frame().add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,0x4000u+e,cb),OR2_PROFILE_TICK()-t0);}}
                display_lap{outrun::runtime::frame_profile_hitches()&&r.frame_.layer_7d25f0==6u,outrun::runtime::frame_profile_hitches()?OR2_PROFILE_TICK():0u,event,callback};
            if(callback!=0x405830u&&callback!=0x49a650u){
                const auto family=gameplay_diag::display_feature(callback,event);
                const bool menu_ui=family==gameplay_diag::Feature::Hud&&(r.current_mode_==18u||r.camera_pause_780248()!=0);
                if(!menu_ui&&gameplay_diag::skip(family))return;
            }
            const gameplay_diag::CpuScope diagnostic_cpu(gameplay_diag::display_feature(callback,event));
            if(r.trace)r.trace("display",callback);
            struct Timer{PcSceneRenderer& r;std::uint32_t pc;std::chrono::steady_clock::time_point t0;
                ~Timer(){if(r.profile)r.profile(0u,pc,std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-t0).count()));}};
            const Timer timer{r,callback,r.profile?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{}};
#if defined(__vita__)
            // The Vita sampling profiler (system/perf.hpp): the display as a tag (frame_profile.hpp key kind 2, event FFFE).
            struct Sample{PcSampleStack* s;~Sample(){pc_sample_pop(s);}};
            const Sample sample{pc_sample_push((2ull<<56)|(0xfffeull<<32)|callback)};
#endif
            struct Count2d{std::array<std::uint64_t,2>& n;std::uint64_t at;~Count2d(){++n[0];n[1]+=g_pc2d_queued-at;}};
            const Count2d count2d{r.display_2d[callback],g_pc2d_queued};
            try{
            if(r.race_area_display&&r.race_area_display(callback,work,event)){}   // race AREA/SKY hook (events 390/391)
            else if(callback==0x405830u)r.flush_alpha();
            else if(callback==0x49a650u){}
            else if(callback==0x414a40u){   // event 0x196 (function 0x51) Bink quad: the open movie's frame into the 2D queue (sprite_2d_runtime); with none ([95AF18] = 0) 414A40 returns
                if(!r.sprite2d_display||!r.sprite2d_display(callback))++r.unported_displays[callback];}
            else if(callback==0x49f500u){if(!r.display_car())++r.unported_displays[callback];}
            else if(callback==0x49f3e0u){if(!r.display_race_car())++r.unported_displays[callback];}
            else if(callback==0x49f400u){(void)r.display_headlight_49f400();}   // drawn only with the lights on
            else if(callback==0x49f4c0u){if(!r.display_ending_car())++r.unported_displays[callback];}
            else if(callback==0x49f4d0u){if(!r.display_select_car())++r.unported_displays[callback];}
            else if(r.ghost_display&&r.ghost_display(callback,work)){}          // TA ghost cars 4AE5F0/4ADAC0
            else if(r.robot_display&&r.robot_display(callback,work)){}          // ROB01/ROB03 displays
            else if(r.external_display&&r.external_display(callback)){}                 // scn-efc: 41BD10
            else if(r.race_manager_display&&r.race_manager_display(callback)){} // race manager 44FE00 (event 359)
            else if(r.sprite2d_display&&r.sprite2d_display(callback)){}         // 2D sprite pool 428170
            else ++r.unported_displays[callback];
            }catch(const std::exception& e){char t[48];std::snprintf(t,sizeof t,"display %08x: ",callback);throw std::runtime_error(t+std::string(e.what()));}},
        [](void* u,std::uint32_t work)->std::uint32_t{
            auto& r=*static_cast<Ctx*>(u)->self;std::uint32_t kind=0;
            if(!r.car_work_d10||!r.car_work_d10(work,kind))throw std::runtime_error("43FB40 kind query needs the event work");
            return kind;},
        [](void* u){static_cast<Ctx*>(u)->self->flush_alpha();},
        [](void* u){render_lights_reset_410740(*static_cast<Ctx*>(u)->self->flush_);},
        [](void* u,std::uint8_t* l){render_light_add_4107a0(*static_cast<Ctx*>(u)->self->flush_,Bytes(l,0x94));}};
    PcFrameInputs in{};in.game_mode_78026c=mode_78026c;in.screen_740c94=1.f;in.screen_740c98=1.f;
    // Port: BLOOM STRENGTH Off (glow_strength 0) skips the glare passes; their targets stay for the other values.
    in.glare_95af09=enhancements::glow_strength()?std::uint8_t(windowed_95af08_>>8):std::uint8_t(0);in.paused_780248=pause_780248;
    // 4089A0 orients the course cubemaps in the active route placement.
    if(course_matrix)
        std::memcpy(in.matrix_7d2da0.data(),course_matrix->data(),course_matrix->size());
    else for(unsigned k=0;k<16;k+=5)in.matrix_7d2da0[k]=1.f;
    if(course_effects)course_effects(in.course_work_79f5ec,in.course_flags);
    PcFrameServices sv{[this](std::uint32_t pc,std::uint32_t arg){if(trace)trace("leaf",pc);
#if OR2_GAMEPLAY_DIAGNOSTICS
        auto attribution=cpu_attribution::current_context();attribution.caller=pc;
        attribution.bank=attribution.object=attribution.node=attribution.mesh=attribution.material=attribution.pass=cpu_attribution::Unknown;
        if(pc==0x414340u)attribution.phase=1;
        else if(attribution.phase!=1u){
            if(pc==0x414e50u||pc==0x414f00u)attribution.phase=3;
            else if(pc==0x42d710u)attribution.phase=4;
            else if(pc==0x422820u||pc==0x422f20u)attribution.phase=2;
            else if(pc==0x40bf10u||pc==0x40c150u||pc==0x40c1b0u||pc==0x40c4a0u||pc==0x40c550u||pc==0x40c8d0u||pc==0x40cbc0u)attribution.phase=5;
        }
        const cpu_attribution::ContextScope attribution_scope(attribution);
        OR2_PERF_ZONE("renderer frame leaf");
#endif
        static const bool cube_debug=std::getenv("OR2_CUBE_DEBUG")!=nullptr;
        if(pc==0x49f4d0u){if(!display_select_car())++unported_displays[pc];return;}   // 449050 end: the car-select car over the 2D layer
        if((pc==0x414e50u||pc==0x414f00u)&&gameplay_diag::skip(gameplay_diag::Feature::Bloom))return;
        if(pc==0x414340u&&gameplay_diag::skip(gameplay_diag::Feature::Reflections))return;
        const auto diagnostic_family=pc==0x414340u?gameplay_diag::Feature::Reflections:(pc==0x414e50u||pc==0x414f00u)?gameplay_diag::Feature::Bloom:pc==0x42d710u?gameplay_diag::Feature::Hud:gameplay_diag::Feature::CourseEffects;
        const gameplay_diag::CpuScope diagnostic_leaf(diagnostic_family);

        if(pc==0x414e50u||pc==0x414f00u){                                              // layer 6 glare
            const auto in=glare_inputs();const auto layer=frame_.layer_7d25f0;
            if(render_worker_running()&&!render_worker_thread()){
                // Port (render_worker.hpp): the glare reads and sets device states and render
                // globals the worker owns while it runs: the whole leaf is one worker command
                // (inputs copied) instead of a main-thread wait for the scene's flushes.
                PcFlushContext* fl=flush_.get();
                render_worker_submit_ui([fl,in,layer,pc]{
                    if constexpr(gameplay_diag::Built)
                        if(std::uint8_t(fl->g.w(0x95af08)>>8)!=in.glare_95af09)throw std::logic_error("glare switch 95AF09 copy differs from the render globals");
                    if(pc==0x414e50u)glare_capture_414e50(*fl,in);else glare_render_414f00(*fl,in,layer);});
                return;
            }
            if(pc==0x414e50u)glare_capture_414e50(*flush_,in);else glare_render_414f00(*flush_,in,layer);
            return;
        }
        if(pc==0x414340u&&cube_debug)std::fprintf(stderr,"[cube] frame %u depth %d offset %td\n",frames,matrices_.depth,matrices_.current_offset);
#if defined(__vita__)
        struct Sample{PcSampleStack* s;~Sample(){pc_sample_pop(s);}};
        const Sample sample{pc_sample_push((2ull<<56)|(0xffffull<<32)|pc)};   // the leaf as a sampler tag (event FFFF)
#endif
        const auto t0=profile?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
        if(!(leaf_hook&&leaf_hook(pc,arg)))++unported_leaves[pc];
        if(profile)profile(1u,pc,std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-t0).count()));},events,scene_,
        environment_.lights_899b98.data()+0x140,display,tables};
    sv.mode_84a318=mode_84a318;
    if(layer_callback)for(std::uint32_t k=0;k<frame_.layers.size();++k)frame_.layers[k].callback=layer_callback(k);
    if(photo){frame_photo_449220(*flush_,frame_,in,sv);return;}
    frame_render_449050(*flush_,frame_,in,sv);
    ++frames;
}
void PcSceneRenderer::appearance_scene_complete(){
    unsigned width=0,height=0;
    // The selected output, including letterboxing, is also the backend's
    // resolved scene extent (FSR's smaller input is already upscaled here).
    if(appearance_.work_pending()){
        render_worker_fence();
        if(auto* backend=enhancements::video_backend()){
            const auto settings=backend->current();const auto size=enhancements::render_size(settings.resolution,settings);
            width=size.width;height=size.height;
        }else{
            const auto viewport=pc_render_viewport(device_).rect;
            width=viewport.width;
            height=viewport.height;
        }
    }
    auto now=PcAppearanceTransition::Clock::now();
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
    if(OR2_ENV_ON("OR2_APPEARANCE_REPLAY_CLOCK")){
        using FrameTicks=std::chrono::duration<std::uint64_t,std::ratio<1,60>>;
        now=PcAppearanceTransition::Clock::time_point(
            std::chrono::duration_cast<PcAppearanceTransition::Clock::duration>(FrameTicks(frames)));
    }
#endif
    appearance_.scene_complete(device_,width,height,now);
}
#if OR2_GAMEPLAY_DIAGNOSTICS
void PcSceneRenderer::diagnostic_report(){
    device_.diagnostic_drain();
    gameplay_diag::print_report();
    pc_animation_blend_report(stdout,g_render_animation_fast&&!(DevSwitches&&OR2_ENV_ON("OR2_ANIMATION_BLEND_REFERENCE")));
    pc_colour_alt_report(stdout,g_render_colour_alt_fast&&!(DevSwitches&&OR2_ENV_ON("OR2_COLOUR_ALT_REFERENCE")));
    pc_pixel_view_report(stdout,g_render_pixel_view_fast&&!(DevSwitches&&OR2_ENV_ON("OR2_PIXEL_VIEW_REFERENCE")));
    pc_flat_node_report(stdout,g_flat_node_preparation);
    pc_native_course_report(stdout,g_native_course_preparation,g_native_course_materials);
    pc_native_course_execution_report(stdout,g_native_course_submission);
    pc_native_scene_report(stdout,g_native_scene_submission);
    pc_static_material_report(stdout,g_static_material_control);
    pc_identity_world_report(stdout);
    std::printf("%s\n",pc_render_light_native_report().c_str());
    std::printf("[disabled surface dispatch] enabled=%u; bypass disabled trial helpers only\n",
        unsigned(g_surface_disabled_dispatch_fast&&!(DevSwitches&&OR2_ENV_ON("OR2_DISABLED_SURFACE_DISPATCH_REFERENCE"))));
    const auto prepared=pc_prepared_recipe_stats();
    std::printf("[prepared recipes] enabled=%u runs=%llu draws=%llu queued_runs=%llu queued_draws=%llu preparations=%llu source_checks=%llu source_check_bytes=%llu live_bytes=%llu token_bytes=%llu pool_full=%llu preparation_failures=%llu fallback_runs=%llu failed_packets=%llu failed_draws=%llu; cumulative transport events\n",
        unsigned(g_prepared_original_recipes),(unsigned long long)prepared.runs,(unsigned long long)prepared.draws,
        (unsigned long long)prepared.queued_runs,(unsigned long long)prepared.queued_draws,(unsigned long long)prepared.preparations,
        (unsigned long long)prepared.source_checks,(unsigned long long)prepared.source_check_bytes,
        (unsigned long long)prepared.live_bytes,(unsigned long long)prepared.token_bytes,(unsigned long long)prepared.pool_full,
        (unsigned long long)prepared.preparation_failures,(unsigned long long)prepared.fallback_runs,
        (unsigned long long)prepared.failed_packets,(unsigned long long)prepared.failed_draws);
    const auto recipe_reasons=pc_prepared_recipe_reason_stats();
    std::printf("[prepared coverage] flushes=%llu attempts=%llu scanned_nodes=%llu phase_samples=%llu predictions=%llu; cumulative enabled-trial producer decisions\n",
        (unsigned long long)recipe_reasons.flushes,(unsigned long long)recipe_reasons.attempts,
        (unsigned long long)recipe_reasons.scanned_nodes,(unsigned long long)recipe_reasons.phase_samples,
        (unsigned long long)recipe_reasons.predictions);
    for(std::size_t i=0;i<recipe_reasons.decisions.size();++i)if(recipe_reasons.decisions[i])
        std::printf("[prepared decision] reason=%s count=%llu\n",pc_prepared_recipe_reason_name(PcPreparedRecipeReason(i)),(unsigned long long)recipe_reasons.decisions[i]);
    for(std::size_t i=0;i<recipe_reasons.first_prediction.size();++i){
        if(recipe_reasons.first_prediction[i])std::printf("[prepared prediction] anchor=first reason=%s count=%llu\n",pc_prepared_prediction_reason_name(PcPreparedPredictionReason(i)),(unsigned long long)recipe_reasons.first_prediction[i]);
        if(recipe_reasons.final_prediction[i])std::printf("[prepared prediction] anchor=final reason=%s count=%llu\n",pc_prepared_prediction_reason_name(PcPreparedPredictionReason(i)),(unsigned long long)recipe_reasons.final_prediction[i]);
    }
    for(std::size_t i=0;i<recipe_reasons.scan_stops.size();++i)if(recipe_reasons.scan_stops[i])
        std::printf("[prepared scan stop] reason=%s count=%llu\n",pc_prepared_scan_stop_name(PcPreparedScanStop(i)),(unsigned long long)recipe_reasons.scan_stops[i]);
    for(std::size_t i=0;i<recipe_reasons.exclusions.size();++i)if(recipe_reasons.exclusions[i])
        std::printf("[prepared exclusion] reason=%s count=%llu\n",pc_prepared_recipe_exclusion_name(PcPreparedRecipeExclusion(i)),(unsigned long long)recipe_reasons.exclusions[i]);
    std::uint64_t camera_hash=1469598103934665603ull;
    const auto* camera_bytes=reinterpret_cast<const std::uint8_t*>(view_.view_95d860.data());
    for(std::size_t i=0;i<sizeof(view_.view_95d860);++i){camera_hash^=camera_bytes[i];camera_hash*=1099511628211ull;}
    std::printf("[gameplay scene] camera=%016llx mode=%u models=%u textures=%u distance=%u reflections=%u/%.3f bloom=%u shadows=%u\n",(unsigned long long)camera_hash,current_mode_,unsigned(rendered_arcade_models_),unsigned(enhancements::tweak_on(enhancements::Tweak::ArcadeTextures)),enhancements::tweak_draw_distance(),enhancements::tweak_reflection_size(),double(enhancements::tweak_reflection_rate()),unsigned(enhancements::glow_quality()),unsigned(enhancements::tweak_on(enhancements::Tweak::TrafficShadows)));

    auto resources=device_.diagnostic_resources();
    std::array<std::uint64_t,7> counts{};std::uint64_t host=0,payload=0,retired=0,bank_bytes=0;
    for(const auto& r:resources.objects){if(r.kind<counts.size())++counts[r.kind];host+=r.host_bytes;payload+=r.payload_bytes;retired+=r.pending_retirement;}
    for(const auto& [id,bank]:owned_banks_){bank_bytes+=bank->pmt->size();
        std::printf("[gameplay bank] id=%x input-bytes=%zu objects=%u state=resident\n",id,bank->pmt->size(),unsigned(bank->model.object_count));}
    for(const auto& pending:pending_banks_)if(pending.bank){bank_bytes+=pending.bank->pmt->size();
        std::printf("[gameplay bank] id=%x input-bytes=%zu state=pending draw-requests=%u\n",pending.resource,pending.bank->pmt->size(),pending.observed_draw_requests);}
    std::printf("[gameplay resources] supported=%u objects=%zu retired=%llu host-payload=%llu resource-payload=%llu reserved-pool-known=%u reserved-pool=%llu bytes\n",
        unsigned(resources.supported),resources.objects.size(),(unsigned long long)retired,(unsigned long long)host,(unsigned long long)payload,unsigned(resources.reserved_gpu_pool_known),(unsigned long long)resources.reserved_gpu_pool_bytes);
    std::printf("[gameplay resources] host payload excludes allocator/container overhead; payload is not physical VRAM or residency. Surfaces with parents alias textures. Report cost excluded from frame window.\n");
    std::printf("[gameplay bindings] tracking=%u distinct-handles=%zu; accepted-draw bindings, not proof a shader samples every bound stage\n",unsigned(gameplay_diag::track_resources.load()),gameplay_diag::resource_bindings().size());
    for(const auto& [handle,count]:gameplay_diag::resource_bindings())std::printf("[gameplay binding] handle=%u accepted-draws=%llu\n",handle,(unsigned long long)count);
    std::sort(resources.objects.begin(),resources.objects.end(),[](const auto& a,const auto& b){return a.payload_bytes+a.host_bytes>b.payload_bytes+b.host_bytes;});
    for(std::size_t i=0;i<std::min<std::size_t>(resources.objects.size(),64);++i){const auto& r=resources.objects[i];
        std::printf("[gameplay resource] handle=%u kind=%u refs=%u parent=%u size=%ux%u levels=%u host=%llu payload=%llu retiring=%u\n",r.handle,r.kind,r.references,r.parent,r.width,r.height,r.levels,(unsigned long long)r.host_bytes,(unsigned long long)r.payload_bytes,unsigned(r.pending_retirement));}
    auto& values=gameplay_diag::resource_values();
    values[0]=resources.supported?std::to_string(resources.objects.size()-retired)+" / "+std::to_string(retired):"Unknown";
    values[1]=resources.supported?std::to_string(counts[5])+" / "+std::to_string(counts[6]):"Unknown";
    values[2]=resources.supported?std::to_string(counts[1])+" / "+std::to_string(counts[3]+counts[4]):"Unknown";
    const auto mb=[](std::uint64_t bytes){char text[40];std::snprintf(text,sizeof text,"%.2f MiB",double(bytes)/(1024.*1024.));return std::string(text);};
    values[3]=resources.supported?mb(host):"Unknown";values[4]=resources.supported?mb(payload):"Unknown";values[5]=resources.reserved_gpu_pool_known?mb(resources.reserved_gpu_pool_bytes):"Unknown (not zero)";
    values[6]=std::to_string(owned_banks_.size())+" / "+std::to_string(pending_banks_.size());values[7]=mb(bank_bytes);
    values[8]=resources.process_memory_known?mb(resources.process_used_bytes)+" / "+mb(resources.process_limit_bytes):"Unknown (not zero)";
    std::printf("[gameplay process memory] known=%u used=%llu limit=%llu bytes; process accounting, not GPU occupancy\n",unsigned(resources.process_memory_known),(unsigned long long)resources.process_used_bytes,(unsigned long long)resources.process_limit_bytes);

    std::printf("[gameplay report end] generation=%u mode=%u\n",gameplay_diag::generation,gameplay_diag::mode.load());
    std::fflush(stdout);
}
#endif

}
