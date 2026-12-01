#pragma once
// PRIVATE ORACLE ONLY: reconstruct D3D reference state from actual typed common
// output and invoke the owned software Device recorder. NEVER a production
// endpoint, native-performance proof, physical GPU or GPU-fence qualification.
#include "platform/pc_native_pass_endpoint.hpp"
#include "platform/pc_native_scene_draw.hpp"
#include "render/native_pass_transport.hpp"
#include <algorithm>
#include <cstdio>

template<class Device>
class PcPassReferenceBackend {
    using Owner=outrun::platform::native_course_api::Owner;
    using Registration=outrun::platform::native_course_api::Registration;
    using Refusal=outrun::platform::native_course_api::Refusal;
    using Key=std::tuple<std::uint64_t,std::uint32_t,std::uint32_t>;
    using CommonRecord=outrun::platform::PcNativePassOwnerRecord;
    using Program=outrun::platform::PcPassPublishedProgram;
    using Descriptor=outrun::platform::PcPassProgramDescriptor;
    using ProgramRef=outrun::platform::PcPassProgramRef;
    using Journal=outrun::platform::PcNativePassJournal;
    using A=outrun::platform::native_pass_detail::Access;
    static Key key(Owner o){return {o.device_namespace,o.slot,o.generation};}
    Device& device_;
    outrun::platform::PcFlushContext& context_;
    struct Pins {
        Device* device{};
        std::vector<unsigned> handles;
        ~Pins(){if(device)for(auto h:handles)device->release(h);}
        bool add(unsigned handle){
            if(!handle||std::find(handles.begin(),handles.end(),handle)!=handles.end())return true;
            if(!device->pass_live_handle(handle))return false;
            handles.push_back(handle);device->add_ref(handle);return true;
        }
    };
    struct Registered {
        Owner owner;
        std::shared_ptr<Pins> pins;
        std::shared_ptr<const std::vector<Program>> catalog;
    };
    std::map<Key,std::shared_ptr<Registered>> registered_;
    unsigned next_slot_{},generation_{1u};
    outrun::platform::PcSceneDrawImage image_;
    const outrun::platform::native_pass_api::Begin* begin_{};
    struct QueueEnd {std::array<unsigned,4> keys{};unsigned saved3{},fog{};} queue_end_;
    bool detached_{};
    Owner allocate(){
        if(next_slot_==~0u||!generation_)throw std::bad_alloc();
        return {reinterpret_cast<std::uintptr_t>(this),next_slot_++,generation_};
    }
    static void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
    void apply_image(){
        // Oracle-only full arrays; the production common packet stays typed.
        std::copy(image_.vs.begin(),image_.vs.end(),device_.vs_constants.begin());
        std::copy(image_.ps.begin(),image_.ps.end(),device_.ps_constants.begin());
        device_.render=image_.render;
        // Resource slots own binding references in PcSoftD3D9Device. Raw handle
        // assignments would let a later ordinary setter release an unacquired
        // reference and consume the cache/registration owner's final reference.
        for(unsigned s=0;s<4u;++s){device_.set_texture(s,image_.textures[s]);device_.sampler[s]=image_.samplers[s];}
        device_.set_vertex_shader(image_.vertex_shader);device_.set_pixel_shader(image_.pixel_shader);
        device_.set_vertex_declaration(image_.declaration);device_.set_indices(image_.indices);
        for(unsigned s=0;s<2u;++s)device_.set_stream_source(s,image_.stream[s],0u,image_.stride[s]);
    }
public:
    struct ResourceScope {
        std::vector<std::shared_ptr<Registered>> owners;
        std::shared_ptr<const ResourceScope> prior;
        std::shared_ptr<Pins> dynamic;
    };
    struct Lease {std::shared_ptr<const ResourceScope> resources;};
    struct Stats {std::uint64_t registered{},retired{},retains{},enters{},leaves{},source_steps{},gpu_draws{},skips{},drains{};} stats;
    bool force_prepare_refusal{},force_commit_refusal{};
    unsigned refuse_pass{~0u};
    explicit PcPassReferenceBackend(Device& device,outrun::platform::PcFlushContext& context):device_(device),context_(context){}
    unsigned capabilities()const noexcept{
        namespace npa=outrun::platform::native_pass_api;
        return detached_?0u:npa::RequiredCapabilities|npa::PaletteSpans|npa::SourceColourRows|npa::TextureBindings|npa::InstanceReflection;
    }
    std::uint64_t publication_epoch()const noexcept{return detached_?0u:generation_;}
    Refusal register_owner(std::shared_ptr<const outrun::platform::PcNativeCourseBank> source,
            const std::vector<outrun::platform::native_course_api::SceneTexture>& textures,
            const std::vector<outrun::platform::native_course_api::SceneMaterial>& materials,
            const std::vector<Descriptor>& descriptors,Registration& registration,std::vector<ProgramRef>& refs){
        if(!source||descriptors.size()!=materials.size())return Refusal::UnsupportedProgram;
        auto r=std::make_shared<Registered>();r->pins=std::make_shared<Pins>();r->pins->device=&device_;r->owner=allocate();
        for(const auto& texture:textures)if(!r->pins->add(texture.handle))return Refusal::UnsupportedResources;
        for(const auto& material:materials){
            if(!r->pins->add(material.source_vertex_shader)||!r->pins->add(material.source_declaration)||
               !r->pins->add(material.source_pixel_shader))return Refusal::UnsupportedResources;
        }
        registration.mesh_status.resize(source->objects.size());
        for(unsigned o=0;o<source->objects.size();++o){const auto& object=source->objects[o];
            registration.mesh_status[o].resize(object.meshes.size());
            for(const auto& mesh:object.meshes)for(const auto& primitive:mesh.primitives){
                if(!primitive.frames||primitive.frames>4u)return Refusal::UnsupportedResources;
                for(unsigned f=0;f<primitive.frames;++f)if(!r->pins->add(primitive.vertex_buffers[f]))return Refusal::UnsupportedResources;
                if(!r->pins->add(primitive.index_buffer))return Refusal::UnsupportedResources;
            }
            for(const auto& mesh:object.meshes)for(const auto& pass:mesh.draws)for(const auto& draw:pass)
                if(!r->pins->add(draw.index_buffer))return Refusal::UnsupportedResources;
        }
        refs.resize(materials.size());for(unsigned k=0;k<refs.size();++k)refs[k]={r->owner,k};
        registration.owner=r->owner;registered_.emplace(key(r->owner),r);++stats.registered;return Refusal::None;
    }
    Refusal register_catalog(const std::vector<Descriptor>& descriptors,
            const std::vector<std::vector<unsigned>>& tokens,const std::vector<unsigned>& compatibility_shaders,
            Registration& registration,std::vector<ProgramRef>& refs){
        if(tokens.size()!=descriptors.size()||compatibility_shaders.size()!=descriptors.size())return Refusal::UnsupportedProgram;
        auto r=std::make_shared<Registered>();r->owner=allocate();r->pins=std::make_shared<Pins>();r->pins->device=&device_;
        auto catalog=std::make_shared<std::vector<Program>>();catalog->reserve(descriptors.size());refs.resize(descriptors.size());
        for(unsigned k=0;k<descriptors.size();++k){
            // Cold oracle identity adoption: never create a second alias.
            const auto shader=compatibility_shaders[k];
            if(!shader||!device_.pass_live_handle(shader))return Refusal::UnsupportedResources;
            if(tokens[k].empty()||device_.pixel_tokens(shader)!=tokens[k])return Refusal::UnsupportedProgram;
            if(!r->pins->add(shader))return Refusal::UnsupportedResources;
            refs[k]={r->owner,k};catalog->push_back({descriptors[k],shader,refs[k],outrun::platform::pc_pass_program_exposure(descriptors[k])});
        }
        if(!outrun::platform::pc_pass_program_catalog_seal(*catalog))return Refusal::UnsupportedProgram;
        r->catalog=catalog;registration.owner=r->owner;registered_.emplace(key(r->owner),r);++stats.registered;return Refusal::None;
    }
    void retire_owner(Owner owner){if(registered_.erase(key(owner)))++stats.retired;}
    Refusal retain_pass(const Journal& journal,const std::vector<std::shared_ptr<const CommonRecord>>& records,
            std::shared_ptr<const ResourceScope> prior,Lease& lease,std::shared_ptr<const ResourceScope>& resources,
            std::shared_ptr<const std::vector<Program>>& catalog){
        namespace npa=outrun::platform::native_pass_api;
        if(force_prepare_refusal)return Refusal::UnsupportedResources;
        if(A::begin(journal).raster.pass==refuse_pass)return Refusal::UnsupportedPass;
        auto scope=std::make_shared<ResourceScope>();scope->prior=std::move(prior);scope->dynamic=std::make_shared<Pins>();scope->dynamic->device=&device_;
        for(const auto& record:records){const auto found=registered_.find(key(record->owner));
            if(found==registered_.end())return Refusal::StaleOwner;
            scope->owners.push_back(found->second);
            if(record->kind==npa::OwnerKind::ProgramCatalog){
                if(catalog&&catalog!=found->second->catalog)return Refusal::UnsupportedProgram;
                catalog=found->second->catalog;
            }
        }
        if(!catalog)catalog=std::make_shared<const std::vector<Program>>(); // All-fixed epoch.
        const auto& begin=A::begin(journal);
        for(const auto handle:{begin.inputs.normal_cube_texture,begin.inputs.reflection_texture,begin.raster.incoming.saved_texture3})
            if(!scope->dynamic->add(handle))return Refusal::UnsupportedResources;
        if(begin.seed_mode==npa::SeedMode::Seed)for(auto handle:begin.raster.incoming.texture_handles)
            if(!scope->dynamic->add(handle))return Refusal::UnsupportedResources;
        for(const auto& binding:A::bindings(journal))if(!scope->dynamic->add(binding.handle))return Refusal::UnsupportedResources;
        for(const auto& item:A::items(journal))if(item.reflection_override_present&&!scope->dynamic->add(item.reflection_cube_texture))return Refusal::UnsupportedResources;
        resources=scope;lease.resources=std::move(scope);++stats.retains;return Refusal::None;
    }
    // This direct software oracle does not support relay scheduling. Accepting
    // a scheduler while reading the live Device seed would invent a stronger
    // concurrency contract than this reference implementation has qualified.
    bool install_scheduler(outrun::platform::native_pass_api::Scheduler)noexcept{return false;}
    void source_buffer_will_change(std::uint32_t)noexcept{} // Oracle owns no prepared GPU buffers.
    // Deliberate ORACLE NOOPS: no Vulkan reservation or native GPU preparation
    // is proved here. The reference reconstructs Device outputs during emit.
    Refusal prepare_draw(Lease&,const outrun::platform::PcNativePassPreparedDrawView&)noexcept{return Refusal::None;}
    Refusal seal_pass(Lease&)noexcept{return Refusal::None;}
    void release(Lease& lease)noexcept{lease.resources.reset();}
    void detach()noexcept{
        // Coordinator has drained and released all plans before this hook.
        // Source registries/Pins release while Device is still alive; actual
        // Device binding references remain owned by the Device's real setters.
        detached_=true;begin_=nullptr;registered_.clear();
        image_.texture_resolver=nullptr;
        outrun::platform::pc_scene_draw_release(image_);
    }
    void enter(Lease&,const outrun::platform::native_pass_api::Begin& begin)noexcept{
        namespace p=outrun::platform;namespace npa=p::native_pass_api;
        ++stats.enters;begin_=&begin;
        if(begin.seed_mode==npa::SeedMode::Seed){
            image_.render=device_.render;image_.vs=device_.vs_constants;std::copy_n(device_.ps_constants.begin(),8u,image_.ps.begin());
            image_.vertex_shader=device_.vertex_shader;image_.pixel_shader=device_.pixel_shader;image_.declaration=device_.declaration;image_.indices=device_.indices;
            for(unsigned s=0;s<4u;++s){image_.textures[s]=device_.textures[s];image_.samplers[s]=device_.sampler[s];}
            auto pass=begin.raster;pass.history_mode=p::native_course_api::SceneHistoryMode::Seed;
            auto history=pass.incoming;p::pc_scene_draw_begin(image_,history,begin.inputs,pass);
            queue_end_={history.texture_keys,history.saved_texture3,history.saved_fog_enable};
        }else if(begin.raster.history_mode==p::native_course_api::SceneHistoryMode::BeginQueue){
            // Actual source cleanup visible before the next queue's first DIP;
            // preserve every float/uniform and the sticky VS/declaration.
            for(unsigned s=0;s<3u;++s)if(std::int32_t(queue_end_.keys[s])>=0)image_.textures[s]=0u;
            if(std::int32_t(queue_end_.keys[3])>=0)image_.textures[3]=queue_end_.saved3;
            image_.render[p::d3d9::RS_FOGENABLE]=queue_end_.fog;image_.pixel_shader=0u;
            image_.stream={};image_.stride={};image_.indices=0u;
        }
        // Apply pass raster even on Carry, with no material/history reseeding.
        auto& r=image_.render;const auto& pass=begin.raster;using namespace p::d3d9;
        r[RS_ZENABLE]=pass.depth_enabled;r[RS_ZWRITEENABLE]=pass.depth_write;r[RS_ZFUNC]=pass.depth_compare;
        r[RS_STENCILENABLE]=pass.stencil_enabled;r[185]=pass.two_sided_stencil;
        r[57]=pass.stencil_reference;r[58]=pass.stencil_read_mask;r[59]=pass.stencil_write_mask;
        r[56]=pass.stencil[0].compare;r[53]=pass.stencil[0].fail;r[54]=pass.stencil[0].depth_fail;r[55]=pass.stencil[0].pass;
        r[189]=pass.stencil[1].compare;r[186]=pass.stencil[1].fail;r[187]=pass.stencil[1].depth_fail;r[188]=pass.stencil[1].pass;
        r[RS_SLOPESCALEDEPTHBIAS]=pass.depth_slope_bias_word;r[RS_FILLMODE]=pass.fill_mode;
        r[RS_ALPHABLENDENABLE]=pass.blend_enabled;r[RS_ALPHATESTENABLE]=pass.alpha_test;r[RS_ALPHAFUNC]=pass.alpha_compare;
        r[RS_SEPARATEALPHABLENDENABLE]=pass.separate_alpha_blend;r[RS_SRCBLENDALPHA]=pass.source_alpha_blend;
        r[RS_DESTBLENDALPHA]=pass.destination_alpha_blend;r[RS_BLENDOPALPHA]=pass.alpha_blend_operation;
        r[193]=pass.blend_constant_rgba;r[RS_COLORWRITEENABLE]=pass.colour_write_mask;r[RS_ALPHAREF]=pass.alpha_reference;
        r[RS_FOGTABLEMODE]=begin.inputs.fog.mode;r[RS_FOGCOLOR]=begin.inputs.fog.colour_rgba;
        r[RS_FOGSTART]=p::render_state::bits(begin.inputs.fog.start);r[RS_FOGEND]=p::render_state::bits(begin.inputs.fog.end);r[RS_FOGDENSITY]=p::render_state::bits(begin.inputs.fog.density);
    }
    void emit(Lease&,const outrun::platform::PcNativePassDrawView& draw)noexcept{
        namespace p=outrun::platform;using namespace p::d3d9;
        ++stats.source_steps;const auto& h=draw.history;const auto& result=draw.material_writes;
        queue_end_={h.texture_keys,h.saved_texture3,h.saved_fog_enable};
        if(draw.object_writes.world){p::pc_scene_draw_vs(image_,64u,h.clip_transform.data(),4u);p::pc_scene_draw_vs(image_,17u,h.eye_object);}
        for(unsigned k=0;k<7u;++k)if(draw.object_writes.light_vector_mask&(1u<<k))p::pc_scene_draw_vs(image_,37u+k,h.light_vectors[k]);
        if(draw.object_writes.animation)p::pc_scene_draw_vs(image_,7u,h.animation.blend);
        for(unsigned k=0;k<3u;++k)if(draw.object_writes.additional_matrix_mask&(1u<<k))p::pc_scene_draw_vs(image_,84u+k*4u,draw.palette.object_relative[k].data(),4u);
        for(unsigned s=0;s<4u;++s)if(result.source.texture_matrix_mask&(1u<<s))p::pc_scene_draw_vs(image_,68u+s*4u,result.source.texture_matrix[s].data(),4u);
        if(result.colour_written){const auto& c=result.colour;p::pc_scene_draw_vs(image_,18u,c.diffuse);p::pc_scene_draw_vs(image_,19u,c.ambient);p::pc_scene_draw_vs(image_,20u,c.emissive);
            for(unsigned k=0;k<5u;++k)if(c.light_mask&(1u<<k))p::pc_scene_draw_vs(image_,32u+k,c.specular[k]);}
        if(result.pixel.light_colours){p::native_course_api::SceneVector scale;const auto address=result.pixel.half_light?0x6222dcu:0x6222ccu;
            for(unsigned k=0;k<4u;++k)scale[k]=p::render_state::f32(p::pc_shader_data_u32(address+k*4u));p::pc_scene_draw_vs(image_,16u,scale);
            for(unsigned k=0;k<5u;++k)if(begin_->inputs.lights[k].enabled)p::pc_scene_draw_vs(image_,21u+k,result.pixel.half_light?begin_->inputs.lights[k].scaled_specular:begin_->inputs.lights[k].diffuse);}
        for(unsigned k=0;k<8u;++k)if(result.pixel_colour_mask&(1u<<k))p::pc_scene_draw_ps(image_,k,draw.colours.value[k]);
        image_.vertex_shader=draw.streams.vertex_shader;image_.declaration=draw.streams.declaration;image_.pixel_shader=draw.material_state.bound_shader;image_.indices=draw.streams.indices;
        image_.stream=draw.streams.streams;image_.stride=draw.streams.strides;
        auto& r=image_.render;r[RS_SPECULARENABLE]=h.raster.specular_enable;r[RS_CULLMODE]=h.raster.cull_mode;r[RS_FOGENABLE]=h.raster.fog_enable;
        r[RS_SRCBLEND]=h.raster.source_blend;r[RS_DESTBLEND]=h.raster.destination_blend;r[RS_BLENDOP]=h.raster.blend_operation;r[RS_DEPTHBIAS]=h.raster.base_depth_bias_word;
        if(draw.emit_geometry&&draw.material.facade_depth_bias)r[RS_DEPTHBIAS]=p::render_state::bits(p::render_state::f32(r[RS_DEPTHBIAS])+draw.material.facade_depth_bias);
        p::pc_scene_draw_vs(image_,9u,h.raster.reflection_colour);
        if(result.pixel.alpha_state){r[RS_COLORWRITEENABLE]=result.pixel.colour_write;r[RS_ALPHAREF]=result.pixel.alpha_reference;}
        for(unsigned s=0;s<4u;++s){image_.textures[s]=h.texture_handles[s];image_.samplers[s]=p::pc_scene_sampler_export(h.samplers[s]);}
        for(unsigned s=0;s<3u;++s)if(result.source.bump_mask&(1u<<s)){const auto& b=draw.material_state.bump[s];
            device_.stage[s][TSS_BUMPENVMAT00]=b.m00;device_.stage[s][TSS_BUMPENVMAT01]=b.m01;
            device_.stage[s][TSS_BUMPENVMAT10]=b.m10;device_.stage[s][TSS_BUMPENVMAT11]=b.m11;}
        apply_image();
        if(draw.emit_geometry){++stats.gpu_draws;const auto& g=draw.geometry.geometry;
            try{device_.draw_indexed_primitive(5u,std::int32_t(g.draw.base_vertex),0u,g.vertices,g.range.start,g.range.count);}
            catch(const std::exception& e){std::fprintf(stderr,"[pass oracle] accepted source draw failed: %s\n",e.what());std::terminate();}
        }else ++stats.skips;
        // Original facade offset is scoped around the emitted DIP only.
        image_.render[RS_DEPTHBIAS]=h.raster.base_depth_bias_word;device_.render[RS_DEPTHBIAS]=h.raster.base_depth_bias_word;
        p::pc_scene_draw_uploads_consumed(image_);
    }
    void leave(Lease&)noexcept{++stats.leaves;begin_=nullptr;}
    bool submit(void(*execute)(void*),void* payload)noexcept{if(detached_||force_commit_refusal)return false;execute(payload);return true;}
    void drain()noexcept{++stats.drains;}
};

template<class Device>
struct PcPassReferenceStack {
    using Backend=PcPassReferenceBackend<Device>;
    using Endpoint=outrun::platform::PcNativePassEndpoint<Backend>;
    using Coordinator=outrun::render::NativePassTransport<Endpoint>;
    Backend backend;
    Endpoint endpoint;
    Coordinator transport;
    struct Discovery:outrun::platform::native_course_api::Transport {
        Coordinator& pass;
        explicit Discovery(Coordinator& value):pass(value){}
        outrun::platform::native_pass_api::PassTransport* native_pass_transport()noexcept override{return &pass;}
        using R=outrun::platform::native_course_api::Refusal;
        R register_owner(std::shared_ptr<const outrun::platform::PcNativeCourseBank>,const std::vector<outrun::platform::native_course_api::MaterialProgram>&,outrun::platform::native_course_api::Registration&)override{return R::UnsupportedProgram;}
        R reserve(outrun::platform::native_course_api::Owner,const outrun::platform::native_course_api::Context&,unsigned,outrun::platform::native_course_api::Ticket&)noexcept override{return R::UnsupportedPass;}
        bool commit(outrun::platform::native_course_api::Ticket,const outrun::platform::native_course_api::Instance*,unsigned)noexcept override{return false;}
        void cancel(outrun::platform::native_course_api::Ticket)noexcept override{}
        void retire(outrun::platform::native_course_api::Owner)override{}
    } discovery;
    PcPassReferenceStack(Device& device,outrun::platform::PcFlushContext& context):backend(device,context),endpoint(backend),transport(endpoint),discovery(transport){}
};
