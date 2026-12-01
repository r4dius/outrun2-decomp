// Port: the whole-pass native renderer's Switch endpoint (switch_native_pass_backend.hpp). The admission
// logic follows Codex's Vulkan backend (render/vulkan/vk_native_pass_backend.cpp) step for step; the GPU
// side binds deko3d prepared records (switch_prepared_pass.hpp) instead of Vulkan pipelines/descriptors.
// Device-side helpers used here (SwitchD3D9Device, friend of this backend):
//   native_object(h), native_frame_supported(), native_back_size(w,h), native_output_scale(sx,sy),
//   native_vertex_shader(spec,reads), native_pixel_shader(spec,key,reads), native_material_flags(spec),
//   prepare_vertex(...), prepare_texture_handles(...), native_uniform(...), native_pass_viewport(vp),
//   native_pass_enter/emit/leave, add_ref/release, diag_mode.
#include "switch_native_pass_backend.hpp"
#include "switch_native_uniform_stage.hpp"
#include "switch_native_pass_raster.hpp"
#include "switch_native_pass_static_bounds.hpp"
#include "switch_native_pass_vertex_usage.hpp"
#include "switch_d3d9.hpp"
#include "switch_prepared_pass.hpp"
#include "switch_native_pass_budget.hpp"
#include "switch_native_pass_write_epoch.hpp"
#include "platform/pc_d3d9_state.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/render_worker.hpp"   // render_worker_thread (capabilities: producer-only guard read)
#include "enhancements/tweaks.hpp"
#include <algorithm>
#include <atomic>
#include <cstring>
#include <limits>
#include <map>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <tuple>
#include <unordered_map>

namespace outrun::switch_runtime {
namespace {
namespace p=platform;
namespace a=p::native_course_api;
namespace n=p::native_pass_api;
using R=a::Refusal;
using A=p::native_pass_detail::Access;
using OwnerKey=std::tuple<std::uint64_t,std::uint32_t,std::uint32_t>;
OwnerKey owner_key(a::Owner o)noexcept{return {o.device_namespace,o.slot,o.generation};}
constexpr std::uint32_t KindBuffer=1u,KindDecl=2u,KindVs=3u,KindPs=4u,KindTexture=5u;   // switch_d3d9.cpp Kind
// Refusal sites: counted (no samples on the Switch; the Vulkan backend keeps the detailed bins).
enum class Site:unsigned {
    RegisterArguments,ColdConstants,ColdPrimitiveBuffer,ColdMaterialMissing,ColdDrawBuffer,ColdIndexBounds,
    ColdNegativeBase,ColdLogicalPin,CatalogHandle,CatalogTokens,CatalogSeal,QueryScope,DirectScope,Detached,
    FrameMissing,FrameUnsupported,RenderTarget,DepthTarget,OwnerMissing,CatalogConflict,DrawCapacity,
    LeaseMissing,DrawOwner,DrawMetadata,ZeroCount,VertexProgram,ReachedTexturePin,ReachedSavedPin,PixelProgram,
    IndexStale,VertexMissing,VertexStale,VertexBounds,SealLease,ColdPassDomain,SelectedMesh,EmptyPass,ColdDeclaration,UniformBudget,SourceWriteScope,Count
};
constexpr const char* site_names[]{
    "register_arguments","cold_constants","cold_primitive_buffer","cold_material_missing","cold_draw_buffer","cold_index_bounds",
    "cold_negative_base","cold_logical_pin","catalog_handle","catalog_tokens","catalog_seal","query_scope","direct_scope","detached",
    "frame_missing","frame_unsupported","render_target","depth_target","owner_missing","catalog_conflict","draw_capacity",
    "lease_missing","draw_owner","draw_metadata","zero_count","vertex_program","reached_texture_pin","reached_saved_pin","pixel_program",
    "index_stale","vertex_missing","vertex_stale","vertex_bounds","seal_lease","cold_pass_domain","selected_mesh","empty_pass","cold_declaration","uniform_budget","source_write_scope"};
static_assert(std::size(site_names)==unsigned(Site::Count));
// The vertex program of a material: the specialised shader family (its variant is chosen by the
// pixel shader's reads at emission), the attribute layout and the stream extents it reads.
struct VertexRecord {
    std::int32_t spec{-1};
    SwitchPreparedVertex layout;   // attributes + streams (layout.shader: the family's generic shader)
    std::array<unsigned,2> ends{};
    unsigned mask{},constant_count{};
    std::uint32_t material_flags{~0u};
};
struct BufferRecord { DkGpuAddr gpu{};std::uint32_t bytes{};std::atomic<bool> current{true}; };
struct PixelRecord {
    std::array<std::int32_t,16> blobs{};
    unsigned count{},kind{},shader{};std::int32_t spec{-1};unsigned sampled{};bool exposure{};
};
struct DrawRecord { std::shared_ptr<const VertexRecord> vertex;std::shared_ptr<BufferRecord> index;unsigned high{},low{};bool static_vertex_bounds{}; };
struct Registered {
    a::Owner owner;
    std::shared_ptr<const p::PcNativeCourseBank> source;
    std::vector<std::shared_ptr<const VertexRecord>> vertices;
    std::vector<PixelRecord> pixels;
    std::unordered_map<unsigned,std::shared_ptr<BufferRecord>> buffers;
    std::unordered_map<const p::PcNativeCourseDraw*,DrawRecord> draws;
    std::shared_ptr<const std::vector<p::PcPassPublishedProgram>> catalog;
    std::vector<std::vector<std::array<R,2>>> mesh_status;
    std::vector<std::vector<std::array<unsigned,2>>> gpu_draws;
    std::vector<unsigned> logical_handles,texture_handles;
    bool retired{};
};
// Constructed ONLY by renderer begin_frame after Device.begin_frame reset the
// already-waited slot. Never reset an old ledger while producer leases retain it.
struct FrameRecord {
    const bool vs96;
    explicit FrameRecord(bool use_vs96):vs96(use_vs96),uniform_budget(use_vs96){}
    unsigned back_width{},back_height{};bool depth{},supported{};
    SwitchNativePassBudget uniform_budget;
};
static_assert(SwitchUniformArena::SlotBytes==SwitchNativePassBudget::SlotBytes);
static_assert(DK_UNIFORM_BUF_ALIGNMENT==SwitchNativePassBudget::UploadAlignment,
    "Recompute the conservative budget for a different native UBO alignment");
// D3D9 sampler state words 1..13 of a scene sampler (the order switch_sampler_key reads).
std::array<std::uint32_t,14> sampler_words(const a::SceneSampler& s)noexcept{
    return {0u,s.address_u,s.address_v,s.address_w,s.border_rgba,s.mag_filter,s.min_filter,s.mip_filter,
            s.lod_bias_word,s.max_mip_level,s.max_anisotropy,s.srgb,s.element_index,s.displacement_offset};
}
bool named_pixel_textures(const std::vector<std::uint32_t>& words)noexcept{   // as the Vulkan backend
    if(words.size()<2u)return false;
    for(std::size_t at=1u;at<words.size();){
        const auto op=words[at++]&0xffffu;
        if(op==0xffffu)return at==words.size();
        if(op==0xfffeu){const auto count=(words[at-1]>>16)&0x7fffu;if(count>words.size()-at)return false;at+=count;continue;}
        if(op==81u){if(words.size()-at<5u)return false;at+=5u;continue;}
        const auto first=at;while(at<words.size()&&(words[at]&0x80000000u))++at;
        if(op==0x42u||op==0x44u||op==0x4du){if(first==at||(words[first]&0x7ffu)>=4u)return false;}
        if(at==first&&op!=0u&&op!=0xfffdu)return false;
    }
    return false;
}
}

struct SwitchNativePassBackend::ResourceScope {
    std::vector<std::shared_ptr<const Registered>> owners;
    std::shared_ptr<const ResourceScope> prior;
    std::shared_ptr<const FrameRecord> frame;
    std::vector<unsigned> logical_textures;
};
struct SwitchNativePassBackend::LeaseState {
    std::shared_ptr<const ResourceScope> resources;
    std::size_t expected_steps{},seen_steps{},expected_gpu_steps{},prepared_steps{},prepared_gpu_steps{},seen_gpu_steps{};
    std::uint32_t uniform_reservation{},uniform_consumed{};
    bool executed{};
    std::array<unsigned,4> checked_texture_handles{};
    std::array<DkGpuAddr,5> uniform_gpu{};std::array<std::size_t,5> uniform_sizes{};unsigned uniform_valid{};
    void reset_worker_cache()noexcept{uniform_gpu={};uniform_sizes={};uniform_valid=0u;}
    bool entered{},sealed{};
};
struct SwitchNativePassBackend::Impl {
    SwitchD3D9Device& device;
    n::Scheduler scheduler;
    const std::thread::id direct_thread{std::this_thread::get_id()};
    std::map<OwnerKey,std::shared_ptr<Registered>> owners;
    std::mutex buffer_mutex;
    std::unordered_map<unsigned,std::weak_ptr<BufferRecord>> tracked_buffers;
    std::shared_ptr<const FrameRecord> frame;
    // REPORT ONLY. FrameRecord owns dimensions/policy/atomic ledger, NO owner,
    // ResourceScope, texture, buffer, lease or arena. Never used for admission.
    // Retain at most one closed metadata record until next close or detach.
    std::shared_ptr<const FrameRecord> last_closed_frame;
    SwitchNativePassUniforms uniforms;
    Stats counts;
    std::array<std::uint64_t,unsigned(Site::Count)> failures{};
    std::atomic<std::uint64_t> epoch{1u};
    SwitchNativePassWriteEpoch write_retry;
    std::uint64_t write_retry_epochs{};
    // Report only: why the source write scope refused (guard poisoned / ledger unknown / a tracked lock open).
    std::uint64_t write_refused_poisoned{},write_refused_unknown{},write_refused_open{};
    // Report only: why a catalog program was refused (the whole catalog fails with it), and the first ones' blobs.
    std::uint64_t catalog_refused_tokens{},catalog_refused_spec{},catalog_refused_version{},catalog_refused_textures{},catalog_refused_other{};
    std::vector<std::string> catalog_refused_samples;
    template<class Ps> void note_catalog_refusal(const Ps& ps,bool tokens_differ){
        const auto& program=ps.program;const char* why="other";
        if(tokens_differ){++catalog_refused_tokens;why="tokens";}
        else if(ps.spec<0){++catalog_refused_spec;why="no_spec";}
        else if((program.version!=0xffff0101u&&program.version!=0xffff0104u)||program.blobs.empty()||program.blobs.size()>16u){++catalog_refused_version;why="version";}
        else if(!named_pixel_textures(p::pc_shader_program_tokens(program))){++catalog_refused_textures;why="textures";}
        else ++catalog_refused_other;
        if(catalog_refused_samples.size()<16u){
            char t[256];int n=std::snprintf(t,sizeof t,"reason=%s version=%08x count=%u blobs=",why,unsigned(program.version),unsigned(program.blobs.size()));
            for(std::size_t b=0;b<program.blobs.size()&&b<16u&&n>0&&n<int(sizeof t)-12;++b)n+=std::snprintf(t+n,sizeof t-std::size_t(n),"%s%u",b?",":"",unsigned(program.blobs[b]));
            if(std::find(catalog_refused_samples.begin(),catalog_refused_samples.end(),std::string(t))==catalog_refused_samples.end())catalog_refused_samples.emplace_back(t);
        }
    }
    // Report only, producer thread: capabilities() answers that withheld RequiredCapabilities, by reason.
    mutable std::uint64_t caps_blocked_poisoned{},caps_blocked_unknown{},caps_blocked_open{};
    void note_write_refusal()noexcept{
        if(device.native_pass_source_write_poisoned())++write_refused_poisoned;
        else if(!device.native_pass_source_write_known())++write_refused_unknown;
        else ++write_refused_open;
    }
    std::atomic<bool> detached{false};
    unsigned next_slot{};
    std::uint64_t supported_meshes{},declined_meshes{},static_bounds{},sticky_bounds{};
    // Emission caches (render thread): the raster record of the last words, the shaders of the last key.
    SwitchNativeRasterCache rasters;
    std::uint64_t last_shader_key{~0ull};const DkShader* last_vs{};const DkShader* last_ps{};
    std::array<std::uint32_t,4> last_textures{};std::array<a::SceneSampler,4> last_samplers{};std::array<DkResHandle,12> last_handles{};bool handles_valid{};
    const n::Begin* active_begin{};LeaseState* active_lease{};
    unsigned colour_write{},alpha_reference{};
    explicit Impl(SwitchD3D9Device& d):device(d){}
    R failure(Site site,R reason)noexcept{++failures[unsigned(site)];return reason;}
    static const Registered* owner_in(const ResourceScope& scope,a::Owner id)noexcept{
        for(auto current=&scope;current;current=current->prior.get())
            for(const auto& owner:current->owners)if(n::same_owner(owner->owner,id))return owner.get();
        return nullptr;
    }
    static const BufferRecord* buffer_in(const ResourceScope& scope,unsigned handle)noexcept{
        for(auto current=&scope;current;current=current->prior.get())
            for(const auto& owner:current->owners)if(auto it=owner->buffers.find(handle);it!=owner->buffers.end())return it->second.get();
        return nullptr;
    }
    void abort_pass()noexcept{device.native_pass_leave();if(active_lease){active_lease->entered=false;active_lease->reset_worker_cache();}active_lease=nullptr;active_begin=nullptr;}
    a::Owner allocate(){if(next_slot==~0u)throw std::bad_alloc();return {reinterpret_cast<std::uintptr_t>(this),next_slot++,1u};}
    void collect_retired(){
        for(auto it=owners.begin();it!=owners.end();){
            if(it->second->retired&&it->second.use_count()==1){for(auto handle:it->second->logical_handles)device.release(handle);it=owners.erase(it);}
            else ++it;
        }
    }
    std::shared_ptr<const VertexRecord> vertex(unsigned vs,unsigned declaration){
        const auto* shader=device.native_object(vs);const auto* decl=device.native_object(declaration);
        if(!shader||shader->kind!=KindVs||!decl||decl->kind!=KindDecl||shader->spec<0||shader->program.blobs.size()>32u)return {};
        const auto tokens=p::pc_shader_program_tokens(shader->program);
        const auto usage=switch_native_pass_vertex_usage(tokens.data(),tokens.size());if(!usage.known)return {};
        auto record=std::make_shared<VertexRecord>();record->constant_count=usage.highestConstantCount;record->spec=shader->spec;
        if(!device.prepare_vertex(vs,declaration,SwitchD3D9Device::AllReads,record->layout))return {};
        record->material_flags=device.native_material_flags(shader->spec);
        for(const auto& e:decl->elements){
            if(e.stream==p::PcDeclEndStream)break;
            for(const auto& input:shader->program.inputs)if(input.usage==e.usage&&input.usage_index==e.usage_index){
                if(input.reg>=16u||e.type>5u||e.stream>=2u)return {};
                record->mask|=1u<<e.stream;record->ends[e.stream]=std::max(record->ends[e.stream],unsigned(e.offset)+(e.type<=3u?4u*(e.type+1u):4u));
            }
        }
        return record;
    }
    bool add_buffer(Registered& record,unsigned handle){
        if(!handle)return false;if(record.buffers.count(handle))return true;
        std::lock_guard<std::mutex> lock(buffer_mutex);
        if(const auto found=tracked_buffers.find(handle);found!=tracked_buffers.end())
            if(auto live=found->second.lock();live&&live->current.load(std::memory_order_acquire)){record.buffers.emplace(handle,std::move(live));return true;}
        const auto* object=device.native_object(handle);
        if(!object||object->kind!=KindBuffer||!object->size||object->buffer_locked)return false;
        auto buffer=std::make_shared<BufferRecord>();buffer->gpu=object->gpu;buffer->bytes=object->size;
        tracked_buffers[handle]=buffer;record.buffers.emplace(handle,std::move(buffer));return true;
    }
    bool pin(Registered& record,unsigned handle){
        if(!handle)return true;if(std::find(record.logical_handles.begin(),record.logical_handles.end(),handle)!=record.logical_handles.end())return true;
        if(!device.native_object(handle))return false;
        record.logical_handles.push_back(handle);device.add_ref(handle);return true;
    }
    bool pixel(unsigned shader,PixelRecord& out){
        const auto* ps=device.native_object(shader);
        if(!ps||ps->kind!=KindPs||ps->spec<0)return false;
        const auto& program=ps->program;
        if((program.version!=0xffff0101u&&program.version!=0xffff0104u)||program.blobs.empty()||program.blobs.size()>out.blobs.size())return false;
        if(!named_pixel_textures(p::pc_shader_program_tokens(program)))return false;
        out.blobs.fill(-1);out.count=unsigned(program.blobs.size());out.kind=program.version==0xffff0101u?1u:2u;
        out.shader=shader;out.spec=ps->spec;out.sampled=device.native_sampled_stages(ps->spec);out.exposure=program.exposure_alpha;
        for(unsigned k=0;k<out.count;++k)out.blobs[k]=std::int32_t(program.blobs[k]);return true;
    }
    struct ColdGuard { Impl& impl;Registered& record;bool committed{};
        ~ColdGuard(){if(!committed)for(auto handle:record.logical_handles)impl.device.release(handle);} };
    // The raster record of these words (render thread; a few dozen distinct states per course).
    const SwitchPreparedRaster& raster(const a::SceneMaterialRaster& source,float facade,unsigned colour_write){
        const auto result=rasters.get(switch_native_raster_draw(source,facade,colour_write),device.diag_mode);
        if(result.hit)++counts.raster_hits;else ++counts.raster_misses;
        return result.raster;
    }
};

SwitchNativePassBackend::SwitchNativePassBackend(SwitchD3D9Device& device):impl_(std::make_unique<Impl>(device)){}
SwitchNativePassBackend::~SwitchNativePassBackend()=default;
unsigned SwitchNativePassBackend::capabilities()const noexcept{
    auto& i=*impl_;
    if(i.detached.load())return 0u;
    constexpr unsigned all=n::RequiredCapabilities|n::PaletteSpans|n::SourceColourRows|n::TextureBindings|n::InstanceReflection|n::RendererOwnedGpuSetup;
    // Producer (main thread) only: the source write guard reads the Relay's non-atomic ledger. When it already
    // guarantees a registration refusal (poisoned / ledger unknown / a tracked write open), withhold support so
    // the Scene skips its cold bank preparation (pc_scene_renderer.cpp checks this first); register_owner keeps
    // its own final check. Worker-side queue checks keep the static answer.
    if(!platform::render_worker_thread()&&!g_pc_device_worker&&!i.device.native_pass_source_write_allowed()){
        if(i.device.native_pass_source_write_poisoned())++i.caps_blocked_poisoned;
        else if(!i.device.native_pass_source_write_known())++i.caps_blocked_unknown;
        else ++i.caps_blocked_open;
        return all&~n::RequiredCapabilities;
    }
    return all;
}
std::uint64_t SwitchNativePassBackend::publication_epoch()const noexcept{return impl_->detached.load()?0u:impl_->epoch.load(std::memory_order_acquire);}
bool SwitchNativePassBackend::install_scheduler(n::Scheduler value)noexcept{
    if(impl_->detached.load()||!value.valid()||!value.can_prepare)return false;
    auto& current=impl_->scheduler;
    if(current.valid())return current.ctx==value.ctx&&current.submit==value.submit&&current.drain==value.drain&&current.can_prepare==value.can_prepare;
    current=value;return true;
}
R SwitchNativePassBackend::register_owner(std::shared_ptr<const p::PcNativeCourseBank> source,
    const std::vector<a::SceneTexture>& textures,const std::vector<a::SceneMaterial>& materials,
    const std::vector<p::PcPassProgramDescriptor>& descriptors,a::Registration& registration,std::vector<p::PcPassProgramRef>& refs){
    auto& i=*impl_;
    // This runs only under producer/cold ownership, never on a concurrent
    // render callback. Do not snapshot a first-discovery open caller writer.
    if(!i.device.native_pass_source_write_allowed()){
        i.note_write_refusal();
        if(i.device.native_pass_source_write_known())i.write_retry.blocked_by_open_write();
        return i.failure(Site::SourceWriteScope,R::UnsupportedResources);
    }
    if(i.detached.load()||!source||materials.size()!=descriptors.size())return i.failure(Site::RegisterArguments,R::UnsupportedResources);
    i.collect_retired();
    const bool roles_only=source->objects.empty()&&materials.empty();
    const unsigned requested_pass=materials.empty()?~0u:materials.front().pass;
    if(!materials.empty()){
        if(requested_pass>1u)return i.failure(Site::ColdPassDomain,R::UnsupportedProgram);
        for(const auto& material:materials)if(material.pass!=requested_pass)return i.failure(Site::ColdPassDomain,R::UnsupportedProgram);
        if(!i.uniforms.prepare_constants())return i.failure(Site::ColdConstants,R::UnsupportedProgram);
    }
    auto record=std::make_shared<Registered>();record->owner=i.allocate();record->source=source;
    Impl::ColdGuard guard{i,*record};
    record->vertices.reserve(materials.size());record->pixels.resize(materials.size());
    std::map<std::pair<unsigned,unsigned>,std::shared_ptr<const VertexRecord>> layouts;
    std::map<std::pair<unsigned,unsigned>,unsigned> material_of;
    for(unsigned k=0;k<materials.size();++k){const auto& m=materials[k];
        if(m.object>=source->objects.size()||!material_of.emplace(std::make_pair(m.object,m.material),k).second)return i.failure(Site::ColdPassDomain,R::UnsupportedProgram);
        const auto key=std::make_pair(m.source_vertex_shader,m.source_declaration);
        auto found=layouts.find(key);if(found==layouts.end())found=layouts.emplace(key,i.vertex(key.first,key.second)).first;
        auto vertex=found->second;
        if(vertex&&(!i.pin(*record,m.source_vertex_shader)||!i.pin(*record,m.source_declaration)))vertex.reset();
        record->vertices.push_back(std::move(vertex));
        if(m.source_pixel_shader&&i.pixel(m.source_pixel_shader,record->pixels[k]))i.pin(*record,m.source_pixel_shader);
    }
    registration.mesh_status.assign(source->objects.size(),{});
    record->gpu_draws.resize(source->objects.size());
    for(unsigned o=0;o<source->objects.size();++o){const auto& object=source->objects[o];
        registration.mesh_status[o].assign(object.meshes.size(),{R::UnsupportedProgram,R::UnsupportedProgram});
        record->gpu_draws[o].resize(object.meshes.size());
        for(unsigned mi=0;mi<object.meshes.size();++mi){const auto& mesh=object.meshes[mi];
            if(requested_pass>1u||!mesh.valid)continue;
            R admission=R::None;
            for(const auto& draw:mesh.draws[requested_pass]){
                const auto found=material_of.find({o,draw.material});
                if(found==material_of.end()||!record->vertices[found->second]){admission=i.failure(Site::ColdMaterialMissing,R::UnsupportedProgram);break;}
                if(draw.material>=object.materials.size()||!object.materials[draw.material].declaration_known){admission=i.failure(Site::ColdDeclaration,R::UnsupportedResources);break;}
            }
            if(admission!=R::None){registration.mesh_status[o][mi][requested_pass]=admission;++i.declined_meshes;continue;}
            // A selected zero-DIP mesh still changes stream0 and possibly the sticky stream1: every primitive binding kept.
            for(const auto& primitive:mesh.primitives){
                if(!primitive.frames||primitive.frames>4u||!i.add_buffer(*record,primitive.index_buffer)){admission=i.failure(Site::ColdPrimitiveBuffer,R::UnsupportedResources);break;}
                for(unsigned f=0;f<primitive.frames;++f)if(!i.add_buffer(*record,primitive.vertex_buffers[f])){admission=i.failure(Site::ColdPrimitiveBuffer,R::UnsupportedResources);break;}
                if(admission!=R::None)break;
            }
            if(admission==R::None)for(const auto& draw:mesh.draws[requested_pass]){
                const auto material=material_of.find({o,draw.material});
                if(!i.add_buffer(*record,draw.index_buffer)){admission=i.failure(Site::ColdDrawBuffer,R::UnsupportedResources);break;}
                DrawRecord d;d.vertex=record->vertices[material->second];d.index=record->buffers.at(draw.index_buffer);
                const auto* ib=i.device.native_object(draw.index_buffer);const auto& g=draw.geometry;
                const auto count=std::uint64_t(g.range.count)+2u;
                if(!ib||!ib->cpu||(std::uint64_t(g.range.start)+count)*2u>ib->size){admission=i.failure(Site::ColdIndexBounds,R::UnsupportedResources);break;}
                d.low=65535u;
                for(std::uint64_t x=g.range.start;x<std::uint64_t(g.range.start)+count;++x){std::uint16_t index;std::memcpy(&index,ib->cpu+x*2u,2u);
                    d.low=std::min(d.low,unsigned(index));d.high=std::max(d.high,unsigned(index));}
                const auto base=std::int32_t(g.draw.base_vertex);
                if(std::int64_t(base)+d.low<0){admission=i.failure(Site::ColdNegativeBase,R::UnsupportedResources);break;}
                const auto& source_material=object.materials[draw.material];
                const bool emits=g.range.count&&draw.stride==source_material.declaration_bytes&&
                    !(draw.stride==36u&&source_material.material_program.material.unknown44[3]==enhancements::PcHiddenFoliageTag);
                if(emits){
                    SwitchNativePassStaticBoundsInput input{base,d.low,d.high,draw.frames,draw.stride,d.vertex->mask,{d.vertex->ends[0],d.vertex->ends[1]},{}};
                    for(unsigned frame=0;frame<draw.frames&&frame<input.bytes.size();++frame){
                        const auto buffer=record->buffers.find(draw.vertex_buffers[frame]);
                        if(buffer==record->buffers.end()){admission=R::UnsupportedResources;break;}
                        input.bytes[frame]=buffer->second->bytes;
                    }
                    const auto bounds=switch_native_pass_static_bounds(input);
                    if(admission!=R::None||!bounds.valid){admission=i.failure(Site::VertexBounds,R::UnsupportedResources);break;}
                    d.static_vertex_bounds=!bounds.sticky_stream1;
                    if(d.static_vertex_bounds)++i.static_bounds;else ++i.sticky_bounds;
                }
                record->draws.emplace(&draw,std::move(d));
            }
            registration.mesh_status[o][mi][requested_pass]=admission;
            if(admission==R::None){++i.supported_meshes;
                for(const auto& draw:mesh.draws[requested_pass]){const auto& material=object.materials[draw.material];
                    if(draw.geometry.range.count&&material.declaration_known&&draw.stride==material.declaration_bytes&&
                       !(draw.stride==36u&&material.material_program.material.unknown44[3]==enhancements::PcHiddenFoliageTag))
                        ++record->gpu_draws[o][mi][requested_pass];
                }
            }else ++i.declined_meshes;
        }
    }
    record->mesh_status=registration.mesh_status;
    for(const auto& buffer:record->buffers)if(!i.pin(*record,buffer.first))return i.failure(Site::ColdLogicalPin,R::UnsupportedResources);
    for(const auto& texture:textures)if(texture.handle){
        const auto* object=i.device.native_object(texture.handle);
        if(!object||object->kind!=KindTexture||!i.pin(*record,texture.handle))return i.failure(Site::ColdLogicalPin,R::UnsupportedResources);
        record->texture_handles.push_back(texture.handle);
    }
    std::sort(record->texture_handles.begin(),record->texture_handles.end());
    record->texture_handles.erase(std::unique(record->texture_handles.begin(),record->texture_handles.end()),record->texture_handles.end());
    refs.resize(materials.size());for(unsigned k=0;k<refs.size();++k)refs[k]={record->owner,k};
    registration.owner=record->owner;i.owners.emplace(owner_key(record->owner),record);guard.committed=true;++i.counts.registrations;
    (void)roles_only;return R::None;
}
R SwitchNativePassBackend::register_catalog(const std::vector<p::PcPassProgramDescriptor>& descriptors,
    const std::vector<std::vector<unsigned>>& tokens,const std::vector<unsigned>& compatibility_shaders,a::Registration& registration,std::vector<p::PcPassProgramRef>& refs){
    auto& i=*impl_;
    if(!i.device.native_pass_source_write_allowed()){
        i.note_write_refusal();
        if(i.device.native_pass_source_write_known())i.write_retry.blocked_by_open_write();
        return i.failure(Site::SourceWriteScope,R::UnsupportedResources);
    }
    if(i.detached.load()||tokens.size()!=descriptors.size()||compatibility_shaders.size()!=descriptors.size()||!i.uniforms.prepare_constants())return R::UnsupportedProgram;
    i.collect_retired();auto record=std::make_shared<Registered>();record->owner=i.allocate();record->pixels.resize(tokens.size());Impl::ColdGuard guard{i,*record};
    auto programs=std::make_shared<std::vector<p::PcPassPublishedProgram>>();programs->reserve(tokens.size());refs.resize(tokens.size());
    for(unsigned k=0;k<tokens.size();++k){
        const auto shader=compatibility_shaders[k];const auto* live=i.device.native_object(shader);
        if(tokens[k].size()<2u||tokens[k].back()!=0xffffu||!live||live->kind!=KindPs)return i.failure(Site::CatalogHandle,R::UnsupportedProgram);
        const auto exact=p::pc_shader_program_tokens(live->program);
        if(exact.empty()||exact!=tokens[k]||!i.pixel(shader,record->pixels[k])||!i.pin(*record,shader)){
            i.note_catalog_refusal(*live,exact.empty()||exact!=tokens[k]);
            // Report only: every other program of this catalog without a specialised shader (one refusal fails all).
            for(unsigned r=k+1u;r<tokens.size();++r)if(const auto* other=i.device.native_object(compatibility_shaders[r]);other&&other->kind==KindPs&&other->spec<0)
                i.note_catalog_refusal(*other,false);
            return i.failure(Site::CatalogTokens,R::UnsupportedProgram);
        }
        refs[k]={record->owner,k};programs->push_back({descriptors[k],shader,refs[k],p::pc_pass_program_exposure(descriptors[k])});
    }
    if(!p::pc_pass_program_catalog_seal(*programs))return i.failure(Site::CatalogSeal,R::UnsupportedProgram);
    record->catalog=programs;registration.owner=record->owner;i.owners.emplace(owner_key(record->owner),record);guard.committed=true;++i.counts.catalog_registrations;return R::None;
}
void SwitchNativePassBackend::retire_owner(a::Owner owner){
    auto& i=*impl_;
    if(const auto found=i.owners.find(owner_key(owner));found!=i.owners.end()&&!found->second->retired){found->second->retired=true;++i.counts.retirements;}
    i.collect_retired();
}
void SwitchNativePassBackend::source_buffer_will_change(unsigned handle)noexcept{(void)invalidate_source_buffer(handle);}
bool SwitchNativePassBackend::invalidate_source_buffer(unsigned handle)noexcept{
    auto& i=*impl_;if(!handle||i.detached.load())return false;
    try{std::lock_guard<std::mutex> lock(i.buffer_mutex);
        const auto found=i.tracked_buffers.find(handle);if(found==i.tracked_buffers.end())return false;
        auto buffer=found->second.lock();if(!buffer||!buffer->current.exchange(false,std::memory_order_acq_rel))return false;
        ++i.counts.buffer_invalidations;
        auto version=i.epoch.load(std::memory_order_relaxed);
        if(version)i.epoch.store(version==std::numeric_limits<std::uint64_t>::max()?0u:version+1u,std::memory_order_release);
        return true;
    }catch(...){std::terminate();}
}
void SwitchNativePassBackend::source_writes_closed()noexcept{
    auto& i=*impl_;if(i.detached.load())return;
    // Called only by the producer's final KNOWN close, never a renderer read of
    // source ledger. Serialize epoch changes with tracked buffer invalidation.
    std::lock_guard<std::mutex> lock(i.buffer_mutex);
    if(i.write_retry.known_close(i.epoch))++i.write_retry_epochs;
}
void SwitchNativePassBackend::resources_changed()noexcept{
    // Texture handles are resolved at emission (no published table on the Switch): nothing to rebuild,
    // but cached bindings must not survive a resource change.
    impl_->handles_valid=false;
}
void SwitchNativePassBackend::begin_frame(){
    auto& i=*impl_;if(i.detached.load())return;
    // Device arena reset and publication run under the same exclusive owner,
    // after traversal -> Relay join -> waited GPU slot. Never overlap emission.
    if(i.active_lease)std::terminate();
    auto frame=std::make_shared<FrameRecord>(i.device.native_vs96_enabled());
    i.device.native_back_size(frame->back_width,frame->back_height);
    frame->depth=true;frame->supported=i.device.native_frame_supported();
    float sx=1.f,sy=1.f;i.device.native_output_scale(sx,sy);i.uniforms.set_output(sx,sy,float(i.device.diag_mode));
    i.handles_valid=false;
    std::atomic_store(&i.frame,std::shared_ptr<const FrameRecord>(std::move(frame)));
}
void SwitchNativePassBackend::end_frame()noexcept{
    // Admission close only. Existing accepted jobs may still execute in this
    // SAME frame and retain their FrameRecord/resources; no arena reset here.
    // Renderer joins traversal before this call, and Relay before NEXT reset.
    auto closed=std::atomic_exchange(&impl_->frame,std::shared_ptr<const FrameRecord>{});
    if(closed)std::atomic_store(&impl_->last_closed_frame,std::move(closed));
}
R SwitchNativePassBackend::retain_pass(const p::PcNativePassJournal& journal,
    const std::vector<std::shared_ptr<const p::PcNativePassOwnerRecord>>& records,
    std::shared_ptr<const ResourceScope> prior,Lease& lease,std::shared_ptr<const ResourceScope>& output,
    std::shared_ptr<const std::vector<p::PcPassPublishedProgram>>& catalog){
    auto& i=*impl_;const auto& begin=A::begin(journal);
    const auto refuse=[&](Site site,R reason){++i.counts.refused;return i.failure(site,reason);};
    if(A::items(journal).empty())return refuse(Site::EmptyPass,R::UnsupportedPass);
    if(i.scheduler.valid()){if(!i.scheduler.can_prepare||!i.scheduler.can_prepare(i.scheduler.ctx))return refuse(Site::QueryScope,R::UnsupportedPass);}
    else if(std::this_thread::get_id()!=i.direct_thread||!i.device.native_frame_supported())return refuse(Site::DirectScope,R::UnsupportedPass);
    auto frame=std::atomic_load(&i.frame);
    if(i.detached.load())return refuse(Site::Detached,R::UnsupportedPass);
    if(!frame)return refuse(Site::FrameMissing,R::UnsupportedPass);
    if(!frame->supported)return refuse(Site::FrameUnsupported,R::UnsupportedPass);
    if(begin.raster.render_target!=p::PcSoftD3D9Device::BackBuffer)return refuse(Site::RenderTarget,R::UnsupportedPass);
    if(begin.raster.depth_target!=(frame->depth?p::PcSoftD3D9Device::DepthBuffer:0u))return refuse(Site::DepthTarget,R::UnsupportedPass);
    auto scope=std::make_shared<ResourceScope>();scope->prior=std::move(prior);scope->frame=std::move(frame);
    scope->owners.reserve(records.size());
    std::size_t steps=0,gpu_steps=0;
    for(const auto& record:records){const auto found=i.owners.find(owner_key(record->owner));
        if(found==i.owners.end()||found->second->retired)return refuse(Site::OwnerMissing,R::StaleOwner);
        scope->owners.push_back(found->second);
        scope->logical_textures.insert(scope->logical_textures.end(),found->second->texture_handles.begin(),found->second->texture_handles.end());
        if(record->kind==n::OwnerKind::ProgramCatalog){
            if(catalog&&catalog!=found->second->catalog)return refuse(Site::CatalogConflict,R::UnsupportedProgram);
            catalog=found->second->catalog;
        }
    }
    if(scope->prior)scope->logical_textures.insert(scope->logical_textures.end(),scope->prior->logical_textures.begin(),scope->prior->logical_textures.end());
    std::sort(scope->logical_textures.begin(),scope->logical_textures.end());
    scope->logical_textures.erase(std::unique(scope->logical_textures.begin(),scope->logical_textures.end()),scope->logical_textures.end());
    if(!catalog)catalog=std::make_shared<const std::vector<p::PcPassPublishedProgram>>();
    for(const auto& item:A::items(journal)){
        const auto& owner=*records[item.owner];const auto& registered=*scope->owners[item.owner];
        if(begin.raster.pass>1u||item.instance.object>=registered.mesh_status.size()||
           item.instance.mesh>=registered.mesh_status[item.instance.object].size()||
           registered.mesh_status[item.instance.object][item.instance.mesh][begin.raster.pass]!=R::None)return refuse(Site::SelectedMesh,R::UnsupportedResources);
        const auto& mesh=owner.source->objects[item.instance.object].meshes[item.instance.mesh];
        if(mesh.draws[begin.raster.pass].size()>std::numeric_limits<unsigned>::max()-steps)return refuse(Site::DrawCapacity,R::Capacity);
        steps+=mesh.draws[begin.raster.pass].size();
        gpu_steps+=registered.gpu_draws[item.instance.object][item.instance.mesh][begin.raster.pass];
    }
    // A GPU-empty pass saves nothing: the original pass replays with all its effects.
    if(!gpu_steps)return refuse(Site::EmptyPass,R::UnsupportedPass);
    auto state=lease.state;if(!state)state=std::make_shared<LeaseState>();
    state->resources=scope;state->expected_steps=steps;state->seen_steps=0u;
    state->expected_gpu_steps=gpu_steps;state->prepared_steps=state->prepared_gpu_steps=state->seen_gpu_steps=0u;
    state->uniform_reservation=state->uniform_consumed=0u;state->executed=false;
    state->entered=state->sealed=false;state->checked_texture_handles={};
    output=scope;lease.state=std::move(state);++i.counts.prepared;return R::None;
}
R SwitchNativePassBackend::prepare_draw(Lease& lease,const p::PcNativePassPreparedDrawView& view){
    auto& i=*impl_;if(!lease.state)return i.failure(Site::LeaseMissing,R::UnsupportedResources);
    auto& state=*lease.state;const auto& scope=*state.resources;
    const Registered* source=nullptr;
    for(const auto& owner:scope.owners)if(n::same_owner(owner->owner,view.owner)){source=owner.get();break;}
    if(!source||view.prepared_material>=source->vertices.size())return i.failure(Site::DrawOwner,R::StaleOwner);
    const auto draw=source->draws.find(&view.geometry);if(draw==source->draws.end())return i.failure(Site::DrawMetadata,R::UnsupportedResources);
    const auto& geometry=draw->second;
    if(view.emit_geometry&&!view.geometry.geometry.range.count)return i.failure(Site::ZeroCount,R::UnsupportedResources);
    const auto& vertex_record=source->vertices[view.prepared_material];
    if(!vertex_record)return i.failure(Site::VertexProgram,R::UnsupportedProgram);
    const auto logical_pin=[&](unsigned handle){return !handle||std::binary_search(scope.logical_textures.begin(),scope.logical_textures.end(),handle);};
    for(unsigned s=0;s<4u;++s){const auto handle=view.prediction.history.texture_handles[s];
        if(handle==state.checked_texture_handles[s])continue;
        if(!logical_pin(handle)){++i.counts.unknown_resources;return i.failure(Site::ReachedTexturePin,R::UnsupportedResources);}
        state.checked_texture_handles[s]=handle;
    }
    if(view.begin.terminal_use==n::TerminalUse::QueueCleanup&&std::int32_t(view.prediction.history.texture_keys[3])>=0&&
       !logical_pin(view.prediction.history.saved_texture3)){++i.counts.unknown_resources;return i.failure(Site::ReachedSavedPin,R::UnsupportedResources);}
    const auto program=view.prediction.material.prepared_program;
    const PixelRecord* pixel=nullptr;
    for(const ResourceScope* current=&scope;current&&!pixel;current=current->prior.get())
        for(const auto& owner:current->owners)if(n::same_owner(owner->owner,program.owner)&&program.index<owner->pixels.size()){pixel=&owner->pixels[program.index];break;}
    if(!pixel||!pixel->shader||!pixel->count)return i.failure(Site::PixelProgram,R::UnsupportedProgram);
    if(state.sealed||state.prepared_steps>=state.expected_steps)return i.failure(Site::DrawCapacity,R::Capacity);
    ++state.prepared_steps;
    if(view.emit_geometry){
        if(state.prepared_gpu_steps>=state.expected_gpu_steps)return i.failure(Site::DrawCapacity,R::Capacity);
        ++state.prepared_gpu_steps;
    }
    if(!view.emit_geometry||geometry.static_vertex_bounds)return R::None;
    // Single-frame draws consuming stream 1 inherit its real buffer/stride: checked at run time.
    if(!geometry.index->current.load(std::memory_order_acquire)){++i.counts.unknown_resources;return i.failure(Site::IndexStale,R::UnsupportedResources);}
    const auto base=std::int32_t(view.geometry.geometry.draw.base_vertex);
    for(unsigned stage=0;stage<2u;++stage)if(vertex_record->mask&(1u<<stage)){
        const auto* buffer=Impl::buffer_in(scope,view.streams.streams[stage]);
        const auto required=std::uint64_t(std::int64_t(base)+geometry.high)*view.streams.strides[stage]+vertex_record->ends[stage];
        if(!buffer){++i.counts.unknown_resources;return i.failure(Site::VertexMissing,R::UnsupportedResources);}
        if(!buffer->current.load(std::memory_order_acquire)){++i.counts.unknown_resources;return i.failure(Site::VertexStale,R::UnsupportedResources);}
        if(required>buffer->bytes){++i.counts.unknown_resources;return i.failure(Site::VertexBounds,R::UnsupportedResources);}
    }
    return R::None;
}
R SwitchNativePassBackend::seal_pass(Lease& lease)noexcept{
    if(!lease.state)return impl_->failure(Site::SealLease,R::OutOfMemory);
    auto& state=*lease.state;
    if(state.sealed||!state.resources||!state.resources->frame||
       std::atomic_load(&impl_->frame)!=state.resources->frame||
       state.prepared_steps!=state.expected_steps||state.prepared_gpu_steps!=state.expected_gpu_steps)
        return impl_->failure(Site::SealLease,R::UnsupportedResources);
    // No GPU arena state is read or mutated here. One shared frame ledger
    // atomically bounds ALL accepted/cancelled leases against the same 4MiB.
    if(!state.resources->frame->uniform_budget.reserve(state.prepared_gpu_steps,state.uniform_reservation)){
        ++impl_->counts.refused;return impl_->failure(Site::UniformBudget,R::Capacity);
    }
    state.sealed=true;return R::None;
}
void SwitchNativePassBackend::release(Lease& lease)noexcept{
    if(lease.state){auto& s=*lease.state;
        // Do NOT refund a rejected commit/cancel: later reservations may exist.
        // The arena is a worker-owned monotonic cursor; holes are conservative.
        if(s.uniform_reservation&&!s.executed&&s.resources&&s.resources->frame)
            s.resources->frame->uniform_budget.abandon(s.uniform_reservation);
        s.resources.reset();s.expected_steps=s.seen_steps=s.expected_gpu_steps=s.prepared_steps=s.prepared_gpu_steps=s.seen_gpu_steps=0u;
        s.uniform_reservation=s.uniform_consumed=0u;s.executed=false;
        s.entered=s.sealed=false;s.checked_texture_handles={};s.reset_worker_cache();
    }
}
void SwitchNativePassBackend::enter(Lease& lease,const n::Begin& begin){
    auto& i=*impl_;if(!lease.state||!lease.state->sealed||i.active_lease)std::terminate();
    if(begin.seed_mode==n::SeedMode::Seed)i.uniforms.seed(begin);else i.uniforms.prologue(begin);
    lease.state->reset_worker_cache();
    i.active_begin=&begin;i.active_lease=lease.state.get();
    i.colour_write=begin.raster.colour_write_mask;i.alpha_reference=begin.raster.alpha_reference;
    i.rasters.begin(begin.raster,i.device.diag_mode);
    i.device.native_pass_enter();i.device.native_pass_viewport(begin.raster.viewport.data());
    lease.state->entered=lease.state->executed=true;++i.counts.entered;
}
void SwitchNativePassBackend::emit(Lease& lease,const p::PcNativePassDrawView& view){
    using namespace platform::d3d9;
    auto& i=*impl_;auto& state=*lease.state;
    if(!state.entered||i.active_lease!=&state||state.seen_steps>=state.expected_steps)std::terminate();
    ++state.seen_steps;++i.counts.source_steps;
    try{
        i.uniforms.apply(view);
        if(view.material_writes.pixel.alpha_state){i.colour_write=view.material_writes.pixel.colour_write;i.alpha_reference=view.material_writes.pixel.alpha_reference;}
        if(!view.emit_geometry)return;
        if(state.seen_gpu_steps>=state.prepared_gpu_steps)std::terminate();
        ++state.seen_gpu_steps;
        const auto& scope=*state.resources;const auto& begin=*i.active_begin;const auto& pass=begin.raster;const auto& raster=view.history.raster;
        const auto* owner=Impl::owner_in(scope,view.owner);
        const auto* program_owner=Impl::owner_in(scope,view.material_state.prepared_program.owner);
        if(!owner||!program_owner||view.prepared_material>=owner->vertices.size()||view.material_state.prepared_program.index>=program_owner->pixels.size())std::terminate();
        const auto found=owner->draws.find(&view.geometry);if(found==owner->draws.end())std::terminate();
        const auto& geometry=found->second;const auto& vertex=*owner->vertices[view.prepared_material];
        const auto& pixel=program_owner->pixels[view.material_state.prepared_program.index];
        SwitchPreparedDraw d;
        // Textures and samplers (2D 0..5, cube 6..11); the last stage set is kept while unchanged.
        std::array<std::array<std::uint32_t,14>,4> samplers{};std::uint32_t cube_mask=0;
        bool same=i.handles_valid;
        for(unsigned s=0;s<4u;++s){
            const auto handle=view.history.texture_handles[s];const auto& smp=view.history.samplers[s];
            if(handle!=i.last_textures[s]||std::memcmp(&smp,&i.last_samplers[s],sizeof smp))same=false;
            samplers[s]=sampler_words(smp);
            if(const auto* t=i.device.native_object(handle);t&&t->kind==KindTexture&&t->cube)cube_mask|=1u<<s;
        }
        if(!same){
            std::array<std::uint32_t,4> handles{};for(unsigned s=0;s<4u;++s)handles[s]=view.history.texture_handles[s];
            i.device.prepare_texture_handles(handles,samplers,i.last_handles);
            i.last_textures=handles;for(unsigned s=0;s<4u;++s)i.last_samplers[s]=view.history.samplers[s];i.handles_valid=true;
        }
        d.textures=i.last_handles;
        // Native typed pass state + six source-varying words. No D3D image.
        d.raster=&i.raster(raster,view.material.facade_depth_bias,i.colour_write);
        // Shaders: the specialised pixel variant of this draw state (alpha function when the test can
        // reject, fog mode, cube stages, the vertex program's material flags), then the vertex variant
        // writing what that pixel shader reads.
        const auto af=pass.alpha_compare;
        const bool tested=i.device.diag_mode!=1u&&pass.alpha_test&&af!=8u&&!(af==7u&&(i.alpha_reference&255u)==0u);
        const std::uint32_t fog=raster.fog_enable?(begin.inputs.fog.mode?begin.inputs.fog.mode:4u):0u;
        std::uint32_t key=(tested?af&15u:0u)|(fog>15u?15u:fog)<<4|(cube_mask&pixel.sampled)<<8;
        if(vertex.material_flags!=~0u&&i.uniforms.vertex_c0w()==1.f)key|=0x8000u|vertex.material_flags<<12;
        const std::uint64_t shader_key=(std::uint64_t(std::uint32_t(pixel.spec))<<40)|(std::uint64_t(std::uint32_t(vertex.spec))<<20)|key;
        if(shader_key!=i.last_shader_key){
            std::uint16_t reads=SwitchD3D9Device::AllReads;
            i.last_ps=i.device.native_pixel_shader(pixel.spec,key,reads);
            i.last_vs=i.device.native_vertex_shader(vertex.spec,reads);
            i.last_shader_key=shader_key;++i.counts.shader_misses;
        }else ++i.counts.shader_hits;
        if(!i.last_ps||!i.last_vs)std::terminate();
        static thread_local SwitchPreparedVertex prepared;prepared=vertex.layout;prepared.shader=i.last_vs;
        d.vertex=&prepared;d.pixel=i.last_ps;
        // Geometry.
        for(unsigned stage=0;stage<2u;++stage)if(vertex.mask&(1u<<stage)){
            const auto* buffer=Impl::buffer_in(scope,view.streams.streams[stage]);if(!buffer)std::terminate();
            d.vertex_buffer[stage]=buffer->gpu;d.vertex_size[stage]=buffer->bytes;d.stride[stage]=view.streams.strides[stage];
        }
        d.index_buffer=geometry.index->gpu;
        d.primitive=DkPrimitive_TriangleStrip;d.index_count=view.geometry.geometry.range.count+2u;
        d.first_index=view.geometry.geometry.range.start;d.base_vertex=std::int32_t(view.geometry.geometry.draw.base_vertex);
        // Uniform blocks: re-uploaded into this frame's arena only when changed (dirty) or resized.
        i.uniforms.set_program(pixel.blobs,pixel.count,cube_mask);
        auto ranges=i.uniforms.ranges(vertex.constant_count?vertex.constant_count:1u);
        const auto dirty=i.uniforms.dirty_mask();
        constexpr SwitchPreparedUbo slot_of[5]{PsConst,PsProgram,PsFixed,VsConst,VsFix};
        const auto& bind_size=state.resources->frame->vs96?SwitchNativePassBudget::UploadSizesVs96:SwitchNativePassBudget::UploadSizes;
        d.vertex_uniform_bytes=bind_size[3u];
        for(unsigned k=0;k<5u;++k){
            if((dirty&(1u<<k))||!(state.uniform_valid&(1u<<k))||state.uniform_sizes[k]!=ranges[k].size){
                // The bound range is read whole: the block is uploaded at its bound size (zero tail).
                alignas(16) static thread_local std::uint8_t staging[0x1100];
                switch_native_uniform_stage(staging,bind_size[k],ranges[k].data,ranges[k].size);
                // Source/prepared-step count and the shared reservation prove
                // capacity BEFORE acceptance. A violation is an internal defect,
                // never permission for a partially executed Original replay.
                if(state.uniform_consumed>state.uniform_reservation||bind_size[k]>state.uniform_reservation-state.uniform_consumed)std::terminate();
                state.uniform_consumed+=bind_size[k];
                if(!i.device.native_uniform(staging,bind_size[k],state.uniform_gpu[k]))throw std::runtime_error("native pass uniform reservation invariant failed");
                state.uniform_sizes[k]=ranges[k].size;state.uniform_valid|=1u<<k;++i.counts.uniform_calls;i.counts.upload_bytes+=bind_size[k];
            }else ++i.counts.uniform_skips;
            d.ubo[slot_of[k]]=state.uniform_gpu[k];
        }
        i.uniforms.uploads_consumed(31u);
        i.device.native_pass_emit(d);++i.counts.draws;
    }catch(...){i.abort_pass();throw;}
}
void SwitchNativePassBackend::leave(Lease& lease){
    auto& i=*impl_;auto& state=*lease.state;
    if(!state.entered||state.seen_steps!=state.expected_steps||state.seen_gpu_steps!=state.prepared_gpu_steps)std::terminate();
    i.device.native_pass_leave();state.entered=false;state.reset_worker_cache();i.active_lease=nullptr;i.active_begin=nullptr;++i.counts.left;
}
bool SwitchNativePassBackend::submit(void(*callback)(void*),void* payload)noexcept{
    const auto& i=*impl_;if(i.detached.load())return false;
    if(i.scheduler.valid())return i.scheduler.submit(i.scheduler.ctx,callback,payload);
    if(std::this_thread::get_id()!=i.direct_thread)return false;
    try{callback(payload);}catch(...){}return true;   // execution started: never a source replay
}
void SwitchNativePassBackend::drain(){auto& i=*impl_;if(i.scheduler.valid()){++i.counts.relay_waits;i.scheduler.drain(i.scheduler.ctx);}}
void SwitchNativePassBackend::detach()noexcept{
    auto& i=*impl_;if(i.detached.exchange(true))return;
    if(i.active_lease)i.abort_pass();
    for(auto& owner:i.owners)for(auto handle:owner.second->logical_handles)i.device.release(handle);
    i.owners.clear();{std::lock_guard<std::mutex> lock(i.buffer_mutex);i.tracked_buffers.clear();}
    std::atomic_store(&i.frame,std::shared_ptr<const FrameRecord>{});
    std::atomic_store(&i.last_closed_frame,std::shared_ptr<const FrameRecord>{});
    i.rasters.clear();i.last_shader_key=~0ull;i.handles_valid=false;i.scheduler={};
}
SwitchNativePassBackend::Stats SwitchNativePassBackend::stats()const noexcept{return impl_->counts;}
void SwitchNativePassBackend::report(std::FILE* output)const noexcept{
    if(!output)return;const auto c=stats();const auto& i=*impl_;
    std::fprintf(output,"[native pass Switch] registrations=%llu catalogs=%llu retired=%llu prepared=%llu refused=%llu source_steps=%llu draws=%llu entered=%llu left=%llu waits=%llu raster_hits=%llu raster_misses=%llu shader_hits=%llu shader_misses=%llu unknown_resources=%llu uniform_calls=%llu uniform_skips=%llu upload_bytes=%llu buffer_invalidations=%llu\n",
        (unsigned long long)c.registrations,(unsigned long long)c.catalog_registrations,(unsigned long long)c.retirements,(unsigned long long)c.prepared,
        (unsigned long long)c.refused,(unsigned long long)c.source_steps,(unsigned long long)c.draws,(unsigned long long)c.entered,(unsigned long long)c.left,
        (unsigned long long)c.relay_waits,(unsigned long long)c.raster_hits,(unsigned long long)c.raster_misses,(unsigned long long)c.shader_hits,
        (unsigned long long)c.shader_misses,(unsigned long long)c.unknown_resources,(unsigned long long)c.uniform_calls,(unsigned long long)c.uniform_skips,
        (unsigned long long)c.upload_bytes,(unsigned long long)c.buffer_invalidations);
    const auto& rc=i.rasters.counts;
    std::fprintf(output,"[native pass Switch raster typed] pass_key_bytes=%zu draw_key_bytes=%zu begins=%llu pass_lookups=%llu pass_misses=%llu draw_lookups=%llu last_hits=%llu hits=%llu misses=%llu diag_changes=%llu native_d3d_image_words=0\n",
        sizeof(SwitchNativeRasterPass),sizeof(SwitchNativeRasterDraw),(unsigned long long)rc.begins,
        (unsigned long long)rc.pass_lookups,(unsigned long long)rc.pass_misses,(unsigned long long)rc.draw_lookups,
        (unsigned long long)rc.last_hits,(unsigned long long)rc.hits,(unsigned long long)rc.misses,(unsigned long long)rc.diag_changes);
    std::fprintf(output,"[native pass Switch cold] supported_meshes=%llu declined_meshes=%llu static_bounds=%llu sticky_bounds=%llu\n",
        (unsigned long long)i.supported_meshes,(unsigned long long)i.declined_meshes,(unsigned long long)i.static_bounds,(unsigned long long)i.sticky_bounds);
    auto budget_frame=std::atomic_load(&i.frame);const bool closed_budget=!budget_frame;
    if(!budget_frame)budget_frame=std::atomic_load(&i.last_closed_frame);
    if(budget_frame){
        const auto budget=budget_frame->uniform_budget.snapshot();
        std::fprintf(output,"[native pass Switch budget] reserved=%u capacity=%u reservations=%u refusals=%u abandoned_bytes=%u abandoned_reservations=%u max_per_gpu_step=%u refunds=0 report_only_closed=%u\n",
            budget.reserved,SwitchNativePassBudget::SlotBytes,budget.reservations,budget.refusals,budget.abandoned,budget.abandoned_reservations,budget_frame->uniform_budget.bytes_per_step(),unsigned(closed_budget));
    }
    std::fprintf(output,"[native pass Switch writes] blocked_registration_retry_epochs=%llu refused_poisoned=%llu refused_unknown=%llu refused_open=%llu\n",
        (unsigned long long)i.write_retry_epochs,(unsigned long long)i.write_refused_poisoned,(unsigned long long)i.write_refused_unknown,(unsigned long long)i.write_refused_open);
    std::fprintf(output,"[native pass Switch readiness] caps_blocked_poisoned=%llu caps_blocked_unknown=%llu caps_blocked_open=%llu\n",
        (unsigned long long)i.caps_blocked_poisoned,(unsigned long long)i.caps_blocked_unknown,(unsigned long long)i.caps_blocked_open);
    std::fprintf(output,"[native pass Switch catalog] refused tokens=%llu no_spec=%llu version=%llu textures=%llu other=%llu\n",
        (unsigned long long)i.catalog_refused_tokens,(unsigned long long)i.catalog_refused_spec,(unsigned long long)i.catalog_refused_version,
        (unsigned long long)i.catalog_refused_textures,(unsigned long long)i.catalog_refused_other);
    for(const auto& sample:i.catalog_refused_samples)std::fprintf(output,"[native pass Switch catalog]   %s\n",sample.c_str());
    for(unsigned s=0;s<unsigned(Site::Count);++s)if(i.failures[s])std::fprintf(output,"[native pass Switch refusal] site=%s count=%llu\n",site_names[s],(unsigned long long)i.failures[s]);
}
}
