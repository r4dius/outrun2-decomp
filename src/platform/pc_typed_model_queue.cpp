#include "platform/pc_typed_model_queue.hpp"

#include "driving/pc_d3dx.hpp"
#include "driving/pc_x87.hpp"
#include "enhancements/arcade_models.hpp"
#include "platform/pc_model_lighting_trace.hpp"
#include "platform/pc_pmt_primitive_order.hpp"
#include "platform/pc_render_flush.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include "render/typed_program_key.hpp"
#include "render/native_world_alpha.hpp"
#include "system/dev_hooks.hpp"
#include "system/perf.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <set>
#include <stdexcept>
#include <tuple>
#include <unordered_map>

namespace outrun::platform {
#if OR2_GAMEPLAY_DIAGNOSTICS
struct PcTypedCourseLayout {
    struct Bank {
        std::uint64_t key,revision;
        std::weak_ptr<const render::NativeModelAsset> generation;
    };
    struct Range {std::size_t begin{},end{};};
    struct Entry {
        std::array<std::uint32_t,4> source{};
        std::uint32_t bank{},flags{},object{},mesh{};
        const render::MeshSourceNode* node{};
        std::array<Range,2> materials;
        bool ordered{};
    };
    struct MaterialRun {
        const render::NativePreparedMaterial* material;
        std::size_t frames;
        std::uint32_t group,instance;
    };
    unsigned pass_mask{};
    std::vector<Bank> banks;
    std::vector<Entry> entries;
    std::vector<std::uint32_t> order;
    std::vector<MaterialRun> materials;
    std::shared_ptr<const render::typed::ModelDrawLayout> commands;
};
#endif
namespace {

namespace native = render::typed;
using pmt_records::DrawEntry;
using pmt_records::pmt_u32;
using X87 = driving::X87Render;
constexpr native::Matrix identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};

#if OR2_GAMEPLAY_DIAGNOSTICS
std::array<std::uint32_t,4> course_source(const std::array<std::uint32_t,15>& entry){
    return {entry[4],entry[5],entry[6],entry[7]}; // resource, object, node, selected mesh
}
bool course_entry_supported(const std::array<std::uint32_t,15>& entry){
    return entry[2]==1u&&!entry[11]&&!entry[13]; // one world matrix, no morph or special view
}
bool course_layout_matches(const PcTypedCourseLayout& previous,const PcRenderQueue& queue,
        const std::vector<std::uint32_t>& order,native::View<PcTypedModelBankSelection> banks,unsigned passes){
    if(!previous.commands||previous.pass_mask!=passes||previous.entries.size()!=queue.count||
       previous.banks.size()!=banks.size||!std::equal(previous.order.begin(),previous.order.end(),order.begin()))return false;
    for(std::size_t i=0;i<banks.size;++i){
        const auto& current=banks.data[i];
        const auto& saved=previous.banks[i];
        if(!current.bank.owner||!current.bank.asset||saved.key!=current.key||
           saved.revision!=current.bank.owner->native_course_revision||
           saved.generation.owner_before(current.bank.asset)||current.bank.asset.owner_before(saved.generation))return false;
    }
    for(std::size_t i=0;i<previous.entries.size();++i){
        const auto& saved=previous.entries[i];
        const auto& source=queue.entries[i];
        if(!course_entry_supported(source)||saved.source!=course_source(source)||
           pmt_u32(banks.data[saved.bank].bank.owner->system,saved.source[2])!=saved.flags)return false;
    }
    return true;
}

bool begin_course_layout(PcTypedCourseLayout& plan,const PcRenderQueue& queue,
        const std::vector<std::uint32_t>& order,native::View<PcTypedModelBankSelection> banks,unsigned passes){
    plan.commands.reset();
    plan.pass_mask=passes;
    plan.banks.clear();
    plan.banks.reserve(banks.size);
    for(std::size_t i=0;i<banks.size;++i){
        const auto& bank=banks.data[i];
        if(!bank.bank.owner||!bank.bank.asset)return false;
        plan.banks.push_back({bank.key,bank.bank.owner->native_course_revision,bank.bank.asset});
    }
    plan.entries.assign(queue.count,{});
    plan.order.assign(order.begin(),order.begin()+queue.count);
    plan.materials.clear();
    plan.materials.reserve(queue.count);
    return true;
}

enum class QueuePhase : unsigned {Setup, Entry, Transform, Order, Material, Append, Close,
    MaterialLookup, MaterialColour, MaterialCoordinates, MaterialBindings, MaterialInstance, Count};

class ModelQueueMeasurements {
public:
    explicit ModelQueueMeasurements(bool material_detail):material_detail_(material_detail),started_(pc_perf_now()){}

    void enter(QueuePhase phase){
        if(material_detail_&&phase==QueuePhase::Material)phase=QueuePhase::MaterialLookup;
        if(phase==phase_)return;
        const auto now=pc_perf_now();
        account(now);
        phase_=phase;
        started_=now;
    }

    void enter_material(QueuePhase phase){if(material_detail_)enter(phase);}

    ~ModelQueueMeasurements(){
        account(pc_perf_now());
        static PcPerfZone zones[]{
            PcPerfZone("model queue setup"),
            PcPerfZone("model queue entry lookup"),
            PcPerfZone("model queue transforms"),
            PcPerfZone("model queue draw ordering"),
            PcPerfZone("model queue materials"),
            PcPerfZone("model queue draw append"),
            PcPerfZone("model queue close"),
            PcPerfZone("model material lookup"),
            PcPerfZone("model material colour row"),
            PcPerfZone("model material coordinates"),
            PcPerfZone("model material texture aliases"),
            PcPerfZone("model material instance row"),
        };
        static_assert(std::size(zones)==unsigned(QueuePhase::Count));
        for(unsigned i=0;i<std::size(zones);++i){
            if(!totals_[i].calls)continue;
            zones[i].ticks.fetch_add(totals_[i].ticks,std::memory_order_relaxed);
            zones[i].calls.fetch_add(totals_[i].calls,std::memory_order_relaxed);
        }
    }

private:
    void account(std::uint64_t now){
        auto& total=totals_[unsigned(phase_)];
        total.ticks+=now-started_;
        ++total.calls;
    }

    struct Time {std::uint64_t ticks{},calls{};};
    std::array<Time,unsigned(QueuePhase::Count)> totals_{};
    QueuePhase phase_{QueuePhase::Setup};
    bool material_detail_;
    std::uint64_t started_;
};

#define OR2_MODEL_QUEUE_PHASE(phase) do { if(phases) phases->enter(QueuePhase::phase); } while(false)
#define OR2_MODEL_MATERIAL_PHASE(phase) do { if(phases) phases->enter_material(QueuePhase::phase); } while(false)
#else
#define OR2_MODEL_QUEUE_PHASE(phase) do {} while(false)
#define OR2_MODEL_MATERIAL_PHASE(phase) do {} while(false)
#endif

native::Matrix world_at(const PcRenderQueue& queue, unsigned index){
    if(index >= queue.matrix_count) throw std::out_of_range("Native queue matrix is outside the pool");
    native::Matrix matrix;
    std::memcpy(matrix.data(), queue.matrices.at(index).data(), sizeof(matrix));
    return matrix;
}

std::optional<float> animation_sample(PcRenderGlobals& globals,std::uint32_t flags,const render::MeshSourceNode& node){
    if(!(flags&0x20u)||node.animation>=0x400u)return std::nullopt;
    const auto& animation = globals.animation();
    const auto& track = animation.table[node.animation];
    if(std::int32_t(track.count) > 0){
        const auto offset = std::size_t(track.unknown) + (track.base + animation.clock) % track.count;
        return globals.animation_values.at(offset);
    }
    return render_state::f32(pc_shader_data_u32(0x619a34u));
}

void apply_animation_sample(float sample,std::uint32_t& frame,std::array<float,2>& weights){
    const X87 value(sample);
    frame = std::uint32_t(driving::x87_ftol32(value));
    X87 whole{std::int32_t(frame)};
    if(std::int32_t(frame) < 0) whole += X87(4294967296.0f);
    const auto fraction = value - whole;
    weights = {driving::x87_float(X87(1.f) - fraction), driving::x87_float(fraction)};
}

void update_animation(PcRenderGlobals& globals,const DrawEntry& entry,std::uint32_t flags,
        const render::MeshSourceNode& node,std::uint32_t& frame,std::array<float,2>& weights){
    if(entry.morph_target){
        const auto weight=render_state::f32(entry.morph_weight);
        weights={weight,driving::x87_float(X87(1.f)-X87(weight))};
    }else if(const auto sample=animation_sample(globals,flags,node))
        apply_animation_sample(*sample,frame,weights);
}

#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
// Measure the benefit available to an earlier source-layout matcher. Only
// exact ordered draw fields and generational resource handles count as reuse.
class CourseLayoutCensus {
public:
    enum Restriction : unsigned {NoPublication=1u, Override=2u, Style=4u, Morph=8u,
        Palette=16u, Alias=32u, Animation=64u, Sort=128u};
private:
    struct Snapshot {
        std::shared_ptr<const native::ModelSubmission> models;
        unsigned restrictions;
    };
    std::vector<Snapshot> previous_,current_;
    const PcFlushContext* owner_{};
    unsigned sample_{},report_window_{};
    std::uint64_t queues_{},draws_{},paired_draws_{},matched_batches_{},matched_draws_{},
        matching_prefix_{},ordinary_draws_{},ordinary_matches_{},geometry_matches_{},binding_matches_{};
    std::array<std::uint64_t,8> matching_restrictions_{};

    static bool same(const native::Draw& left,const native::Draw& right){
        return left.mesh.slot==right.mesh.slot&&left.mesh.generation==right.mesh.generation&&
            left.material.slot==right.material.slot&&left.material.generation==right.material.generation&&
            left.topology==right.topology&&left.first_index==right.first_index&&
            left.index_count==right.index_count&&left.base_vertex==right.base_vertex&&left.instance==right.instance;
    }
    static bool same_bindings(const native::ModelSubmission& left,const native::ModelSubmission& right){
        if(left.bindings.size()!=right.bindings.size()||left.instances.size()!=right.instances.size())return false;
        for(std::size_t index=0;index<left.bindings.size();++index)
            for(unsigned stage=0;stage<left.bindings[index].textures.size();++stage){
                const auto a=left.bindings[index].textures[stage],b=right.bindings[index].textures[stage];
                if(a.slot!=b.slot||a.generation!=b.generation)return false;
            }
        for(std::size_t index=0;index<left.instances.size();++index)
            if(left.instances[index].bindings!=right.instances[index].bindings)return false;
        return true;
    }
public:
    void observe(const PcFlushContext& owner,unsigned sample,unsigned restrictions,
                 const std::shared_ptr<const native::ModelSubmission>& models){
        if(owner_!=&owner||sample!=sample_){
            std::swap(previous_,current_);
            current_.clear();
            if(owner_!=&owner||sample!=sample_+1u)previous_.clear();
            owner_=&owner;
            sample_=sample;
        }
        const auto& commands=models->draw_commands();
        const auto size=commands.size();
        const auto ordinal=current_.size();
        ++queues_;
        draws_+=size;
        if(!restrictions)ordinary_draws_+=size;
        if(ordinal<previous_.size()){
            paired_draws_+=size;
            const auto& before=previous_[ordinal];
            const auto& last=before.models->draw_commands();
            const auto mismatch=std::mismatch(commands.begin(),commands.end(),last.begin(),last.end(),same);
            matching_prefix_+=std::distance(commands.begin(),mismatch.first);
            if(mismatch.first==commands.end()&&mismatch.second==last.end()){
                ++matched_batches_;
                matched_draws_+=size;
                const auto combined=restrictions|before.restrictions;
                if(!combined)ordinary_matches_+=size;
                if(!(combined&~(Alias|Override)))geometry_matches_+=size;
                if(same_bindings(*models,*before.models))binding_matches_+=size;
                for(unsigned bit=0;bit<matching_restrictions_.size();++bit)
                    if(combined&(1u<<bit))matching_restrictions_[bit]+=size;
            }
        }
        current_.push_back({models,restrictions});
        if(const auto window=sample/300u;window!=report_window_){
            report_window_=window;
            std::fprintf(stderr,"[typed course layout] sample=%u queues=%llu draws=%llu paired=%llu matched-batches=%llu matched-draws=%llu prefix=%llu ordinary=%llu ordinary-matched=%llu\n",
                sample,static_cast<unsigned long long>(queues_),static_cast<unsigned long long>(draws_),
                static_cast<unsigned long long>(paired_draws_),static_cast<unsigned long long>(matched_batches_),
                static_cast<unsigned long long>(matched_draws_),static_cast<unsigned long long>(matching_prefix_),
                static_cast<unsigned long long>(ordinary_draws_),static_cast<unsigned long long>(ordinary_matches_));
            std::fprintf(stderr,"[typed course layout scope] sample=%u geometry-matched=%llu bindings-matched=%llu "
                "matched-no-publication=%llu override=%llu style=%llu morph=%llu palette=%llu alias=%llu animation=%llu sort=%llu\n",
                sample,static_cast<unsigned long long>(geometry_matches_),static_cast<unsigned long long>(binding_matches_),
                static_cast<unsigned long long>(matching_restrictions_[0]),static_cast<unsigned long long>(matching_restrictions_[1]),
                static_cast<unsigned long long>(matching_restrictions_[2]),static_cast<unsigned long long>(matching_restrictions_[3]),
                static_cast<unsigned long long>(matching_restrictions_[4]),static_cast<unsigned long long>(matching_restrictions_[5]),
                static_cast<unsigned long long>(matching_restrictions_[6]),static_cast<unsigned long long>(matching_restrictions_[7]));
        }
    }
};

void report_model_origin(unsigned frame,unsigned layer,unsigned pass,const DrawEntry& entry,unsigned object,
        unsigned group,unsigned material_index,const render::NativePreparedMaterial& material,
        const native::Draw& draw,const native::Instance& instance,const native::TransformRecord& transform,
        const native::ColourRecord& colour,const native::PassBlock& state,const render::NativeModelAsset& asset){
    const auto selected_bank=OR2_ENV_COUNT("OR2_TYPED_ORIGIN_BANK");
    if(selected_bank&&selected_bank!=entry.resource)return;
    bool host_origins=false;
#if defined(OR2_DEV_HOST_HOOKS)
    host_origins=OR2_ENV_ON("OR2_HOST_TRACE_MODEL_ORIGINS");
#endif
    const bool all=(selected_bank||host_origins)&&OR2_ENV_ON("OR2_TYPED_ORIGIN_ALL");
    const auto selected_layer=OR2_ENV_COUNT("OR2_TYPED_ORIGIN_LAYER");
    if(all&&(!host_origins||selected_layer)&&layer!=(selected_layer?selected_layer:5u))return;
    const auto key=native::authored_program_key(material.descriptor);
    if(!all&&key!=OR2_ENV_COUNT("OR2_TYPED_ORIGIN_KEY")&&key!=OR2_ENV_COUNT("OR2_TYPED_ORIGIN_KEY_SECOND"))return;
    const auto& world=transform.world;
    const bool fullscreen_glow=layer==8u&&entry.id==0x570008u&&
        world[0]*world[0]+world[1]*world[1]+world[2]*world[2]>1.f;
    auto id=std::make_tuple(key,layer,pass,entry.resource,entry.id,entry.node,entry.mesh,group,material_index,
                            draw.first_index,fullscreen_glow);
    static std::mutex mutex;
    static std::set<decltype(id)> reported;
    std::lock_guard<std::mutex> lock(mutex);
    if(reported.size()>=(all?4096u:256u)||!reported.insert(id).second)return;
    const auto& raster=material.descriptor.raster;
    std::fprintf(stderr,"[typed model origin] key=%08x frame=%u layer=%u pass=%u bank=%u id=%08x object=%u "
        "node=%08x mesh=%08x group=%u material=%u first=%u indices=%u base_vertex=%d "
        "blend=%u blend-factors=%u,%u colour-write=%u depth-test=%u depth-write=%u "
        "alpha-test=%u alpha-comparison=%u alpha-reference=%u alpha-source=%u texture-slots=%u,%u,%u fullscreen-glow=%u\n",
        key,frame,layer,pass,entry.resource,entry.id,object,entry.node,entry.mesh,group,material_index,
        draw.first_index,draw.index_count,draw.base_vertex,unsigned(raster.blend),
        unsigned(raster.source_blend),unsigned(raster.destination_blend),unsigned(raster.colour_write),
        unsigned(raster.depth_test),unsigned(raster.depth_write),unsigned(raster.alpha_test),
        unsigned(raster.alpha_comparison),unsigned(raster.alpha_reference),unsigned(raster.alpha_reference_source),
        material.texture_slots[0],material.texture_slots[1],material.texture_slots[2],unsigned(fullscreen_glow));
    if(host_origins){
        const auto& desc=material.descriptor;
        const auto& lit=colour.material;
        std::fprintf(stderr,"[host model light] frame=%u bank=%u object=%u group=%u material=%u "
            "function=%u arcade=%u extended=%u diffuse=%.4f,%.4f,%.4f ambient=%.4f "
            "specular=%.4f,%.4f,%.4f power=%.4f emissive=%.4f "
            "light-scale=%.4f colour-choice=%u\n",
            frame,entry.resource,object,group,material_index,desc.model_function.pixel.fixed_function,
            unsigned(desc.variant.arcade_lighting),unsigned(desc.variant.restore_light_range),
            double(lit.diffuse[0]),double(lit.diffuse[1]),double(lit.diffuse[2]),double(lit.ambient[0]),
            double(lit.specular[0]),double(lit.specular[1]),double(lit.specular[2]),double(lit.power),
            double(lit.emissive[0]),double(colour.lighting_scale[0]),unsigned(colour.light_colours));
    }
    if(all){
        std::array<char,16u*9u+1u> clip{};
        for(unsigned i=0;i<transform.clip.size();++i)
            std::snprintf(clip.data()+i*9u,10u,"%08x,",render_state::bits(transform.clip[i]));
        clip[16u*9u-1u]='\0';
        std::fprintf(stderr,"[typed world origin depth] frame=%u bank=%u node=%08x key=%08x vertex=%u,%u "
            "depth-compare=%u depth-bias=%.9g stencil=%u cull=%u fill=%u "
            "animation-frame=%u palette=%u morph=%u aliases=%u clip=%s\n",
            frame,entry.resource,entry.node,key,unsigned(material.descriptor.model_function.vertex.family),
            unsigned(material.descriptor.model_function.vertex.function),unsigned(raster.depth_comparison),double(raster.depth_bias),
            unsigned(raster.stencil),unsigned(raster.cull),unsigned(raster.fill),instance.animation_frame,
            unsigned(instance.palette!=native::NoIndex),unsigned(instance.morph_target.valid()),
            unsigned(instance.bindings!=native::NoIndex),clip.data());
        if(!OR2_ENV_ON("OR2_TYPED_ORIGIN_ALPHA"))return;
        const auto slot=material.texture_slots[0];
        const auto texture=asset.texture(slot), bound=material.descriptor.textures[0];
        const auto floor=instance.bindings==native::NoIndex&&texture.valid()&&
            texture.slot==bound.slot&&texture.generation==bound.generation?asset.texture_alpha_floor(slot):std::nullopt;
        const auto& sampler=material.descriptor.samplers[0];
        const auto& light=state.lights[0];
        const auto light_alpha=colour.light_colours==native::ColourRecord::LightColours::ScaledSpecular?
            light.scaled_specular[3]:light.diffuse[3];
        const auto& source=asset.source();
        const bool bounded_inputs=!instance.morph_target.valid()&&instance.palette==native::NoIndex&&
            render::native_world_alpha_inputs_bounded(source,source.objects()[object].groups[group],material.descriptor.layout);
        std::fprintf(stderr,"[typed world origin alpha] frame=%u bank=%u node=%08x key=%08x test=%u "
            "texture-floor=%u address=%u,%u border=%u light-alpha=%.9g diffuse-alpha=%.9g "
            "ambient-alpha=%.9g emissive-alpha=%.9g environment=%.9g,%.9g lighting-scale=%.9g "
            "final-stage-alpha=%.9g bounded-inputs=%u bounded-direction=%u\n",
            frame,entry.resource,entry.node,key,unsigned(render::native_model_alpha_reference(material.descriptor,state.reflection_alpha)),
            floor?unsigned(*floor):256u,unsigned(sampler.u),unsigned(sampler.v),sampler.border_colour>>24u,
            double(light_alpha),double(colour.material.diffuse[3]),double(colour.material.ambient[3]),
            double(colour.material.emissive[3]),double(state.environment_diffuse[3]),
            double(state.environment_ambient[3]),double(colour.lighting_scale[3]),double(colour.final_stage_colour[3]),
            unsigned(bounded_inputs),unsigned(render::native_world_alpha_direction_bounded(transform)));
    }
}
#endif

native::TextureCoordinateRecord texture_coordinates(const render::NativePreparedMaterial& material,
        const PcTypedModelInputs& context, const native::TransformRecord& transform){
    using Kind = render::NativePreparedMaterial::TextureMatrix;
    native::TextureCoordinateRecord result;
    result.matrices[3] = context.fourth_texture_matrix;
    auto rotation = transform.world_view;
    rotation[12] = rotation[13] = rotation[14] = 0.f;
    for(unsigned stage=0; stage<3; ++stage){
        const auto kind = material.texture_matrices[stage];
        if(kind == Kind::Identity){
            result.matrices[stage] = identity;
            continue;
        }
        const auto& source = kind == Kind::Environment ? context.pass.camera.environment : context.projected_texture_matrix;
        result.matrices[stage] = driving::pc_d3dx_matrix_transpose(
            driving::render_math::matrix_multiply(rotation, source));
    }
    return result;
}

struct ModelQueueLive {
    PcFlushContext& flush;
    const PcTypedModelQueue& context;
};

struct HeldModelQueue final : native::ModelBuildSource {
    struct Entry {
        const render::NativeModelAsset* asset;
        std::uint32_t flags;
        std::optional<float> animation_sample;
        std::uint32_t colour_list{native::NoIndex};
        std::size_t diffuse_alpha_first{};
    };
    struct ColourList {
        struct Alternate {
            std::uint32_t key,token;
            native::TextureHandle texture;
        };
        std::uint32_t list,id_high,index;
        std::vector<Alternate> alternates;
    };
    PcTypedModelInputs inputs;
    PcRenderQueue queue;
    std::vector<std::uint32_t> order;
    std::vector<Entry> entries;
    std::vector<ColourList> colour_lists;
    std::vector<std::uint32_t> diffuse_alpha;
    std::vector<std::shared_ptr<const void>> colour_textures;
    std::vector<std::shared_ptr<const render::NativeModelAsset>> assets;
    std::array<bool,2> passes{};
    bool live_diffuse_alpha{};
    bool sun_glow_elision{};
    std::uint32_t animation_frame{};
    native::Matrix sort_world=identity;
#if defined(__aarch64__) && defined(__GNUC__)
    std::uint64_t fp_mode{};
#endif
    native::ModelBuildResult build() const noexcept override;
};

template<bool Deferred>
native::ModelBuildResult build_model_queue(const PcRenderQueue& queue, const std::vector<std::uint32_t>& order,
        const PcTypedModelInputs& context,const ModelQueueLive* serial,const HeldModelQueue* captured,std::string& error){
    unsigned source_position = native::NoIndex;
#if OR2_GAMEPLAY_DIAGNOSTICS
    std::optional<PcPerfScope> production;
    std::optional<ModelQueueMeasurements> phases;
    if(pc_perf_zone_needed()){
        if constexpr(Deferred){
            static PcPerfZone zone("deferred model queue production");
            production.emplace(zone);
        }else{
            static PcPerfZone zone("typed model queue production");
            production.emplace(zone);
        }
        if(pc_perf_enabled().load(std::memory_order_relaxed)&&OR2_ENV_ON("OR2_TYPED_MODEL_QUEUE_PHASES"))
            phases.emplace(OR2_ENV_ON("OR2_TYPED_MODEL_MATERIAL_PHASES"));
    }
#endif
    try{
        if(order.size() < queue.count)
            throw std::invalid_argument("Native model queue context is incomplete");
        if constexpr(!Deferred){
            if(!serial->context.bank||!serial->flush.bank)
                throw std::invalid_argument("Native model queue context is incomplete");
            if(std::any_of(queue.undo.begin(),queue.undo.end(),[](const auto& change){
                return (change.resource&PcRenderQueue::DeferredOverride)!=0u;
            }))throw std::invalid_argument("Native model queue has an unapplied colour override");
        }
        const bool has_live_alpha=Deferred?captured->live_diffuse_alpha:!queue.undo.empty();

        render::NativeModelSubmission submission(native::Family::Course);
        struct LiveBank {
            const PcPmtResources* owner{};
            std::array<PcTypedModelBank,3> views;
        };
        std::unordered_map<std::uint32_t,LiveBank> retained;
        // A submission reads one stable set of PMT owners. Keep their pointers
        // and style publications local to the submission, including both passes.
        struct BankLookup {
            std::uint32_t resource{};
            LiveBank* bank{};
        };
        std::array<BankLookup,16> bank_lookup{};
        const bool repeat_owner_lookup=OR2_ENV_ON("OR2_TYPED_BANK_REFERENCE");
        const auto published=Deferred?native::View<PcTypedModelBankSelection>{}:serial->context.prepared_banks;
        const bool use_prepared_banks=published.size&&!repeat_owner_lookup;
        auto* bank_census=Deferred?nullptr:serial->context.bank_census;
        if(use_prepared_banks&&!published.data)
            throw std::invalid_argument("Native model bank publications are missing");
        if(use_prepared_banks&&bank_census)++bank_census->direct_queues;
#if OR2_GAMEPLAY_DIAGNOSTICS
        auto* layout_cache=Deferred?nullptr:serial->context.retained_course_layout;
        auto* world_draw_census=Deferred?nullptr:serial->context.world_draw_census;
#endif
        const bool sun_alpha_elision=[&]{
            if constexpr(!native::native_renderer_required)return false;
            if constexpr(Deferred)return captured->sun_glow_elision;
            const auto& destination=serial->context.destination;
            return destination.diagnostic_layer==8u&&!serial->flush.typed_destination&&
                !destination.clear_colour&&!destination.clear_depth&&!destination.clear_stencil&&
                !destination.present_fallback&&render::native_sun_glow_elision_enabled();
        }();
#if OR2_GAMEPLAY_DIAGNOSTICS
        const bool filter_colour_aliases=!Deferred&&native::native_renderer_required&&!has_live_alpha&&
            serial->context.destination.diagnostic_layer==5u&&!serial->flush.typed_destination&&
            serial->flush.material_programs_safe&&serial->flush.colour_list_key_mask&&
            OR2_ENV_ON("OR2_TYPED_COLOUR_ALIAS_FILTER");
        const bool count_colour_aliases=filter_colour_aliases&&OR2_ENV_ON("OR2_TYPED_COLOUR_ALIAS_FILTER_CENSUS");
        struct ColourAliasPresence {std::uint32_t list{};std::uint64_t key_mask{~std::uint64_t(0u)};};
        std::array<ColourAliasPresence,16u> colour_alias_presence;
        std::uint64_t colour_entries=0u,colour_scans=0u,colour_queries_skipped=0u;
#if defined(OR2_DEV_REPLAY)
        if(model_lighting_trace::selected_frame()||OR2_ENV_COUNT("OR2_TYPED_ORIGIN_KEY")||
           OR2_ENV_COUNT("OR2_TYPED_ORIGIN_KEY_SECOND")||OR2_ENV_ON("OR2_TYPED_ORIGIN_ALL"))layout_cache=nullptr;
#endif
        const PcTypedCourseLayout* layout_hit=nullptr;
        std::shared_ptr<PcTypedCourseLayout> layout_draft;
        if(layout_cache){
            if(use_prepared_banks&&!has_live_alpha&&queue.count>=16u&&queue.entries.size()>=queue.count){
                const unsigned passes=unsigned(bool(serial->flush.g.pass(0u).enabled))|
                    (unsigned(bool(serial->flush.g.pass(1u).enabled))<<1u);
                try{
                    if(*layout_cache&&course_layout_matches(**layout_cache,queue,order,published,passes))
                        layout_hit=layout_cache->get();
                    else{
                        layout_draft=std::move(*layout_cache);
                        if(!layout_draft)layout_draft=std::make_shared<PcTypedCourseLayout>();
                        if(!begin_course_layout(*layout_draft,queue,order,published,passes))layout_draft.reset();
                    }
                }catch(const std::exception&){
                    layout_draft.reset(); // The ordinary producer still owns input validation.
                }
            }
            if(!layout_hit)layout_cache->reset();
        }
        submission.reserve(queue.count,layout_hit?0u:queue.count);
#else
        submission.reserve(queue.count,queue.count);
#endif
        const auto live_bank = [&](std::uint32_t resource) -> LiveBank& {
            auto& cached = bank_lookup[resource%bank_lookup.size()];
            if(!cached.bank || cached.resource!=resource)
                cached={resource,&retained[resource]};
            auto& bank = *cached.bank;
            if(!bank.owner||repeat_owner_lookup){
                if(bank_census)++bank_census->owner_lookups;
                bank.owner=serial->flush.bank(resource);
            }
            return bank;
        };
        const auto bank_for = [&](std::uint32_t resource, LiveBank& bank,
                PcTypedModelView style=PcTypedModelView::Ordinary){
            auto& binding = bank.views[unsigned(style)];
            if(!binding.asset){
                if(bank_census)++bank_census->publication_lookups;
                binding=style==PcTypedModelView::Ordinary?serial->context.bank(resource):serial->context.styled_bank(resource,style);
            }
            if(!bank.owner)
                throw std::invalid_argument("Live model bank "+std::to_string(resource)+" is missing");
            if(!binding.asset)
                throw std::invalid_argument("Native model bank "+std::to_string(resource)+" has no published asset for view "+std::to_string(unsigned(style)));
            if(binding.owner != bank.owner)
                throw std::invalid_argument("Native model bank "+std::to_string(resource)+" has a different live owner");
            return binding.asset.get();
        };
        struct PreparedBank {
            std::uint32_t resource{};
            const PcPmtResources* owner{};
            std::array<const render::NativeModelAsset*,3> views{};
#if OR2_GAMEPLAY_DIAGNOSTICS
            std::uint32_t ordinary_slot{native::NoIndex};
#endif
        };
        std::array<PreparedBank,16> prepared_cache{};
        const auto prepared_bank=[&](std::uint32_t resource)->const PreparedBank& {
            auto& cached=prepared_cache[resource%prepared_cache.size()];
            if(cached.owner&&cached.resource==resource)return cached;
            if(bank_census)++bank_census->direct_scans;
            cached={resource};
            for(std::size_t i=0;i<published.size;++i){
                const auto& selection=published.data[i];
                if((selection.key>>2u)!=resource)continue;
                const auto view=unsigned(selection.key&3u);
                const auto& bank=selection.bank;
                if(view>=cached.views.size()||!bank.owner||!bank.asset||(cached.owner&&cached.owner!=bank.owner))
                    throw std::invalid_argument("Native model bank publications disagree on the live owner");
                cached.owner=bank.owner;
                cached.views[view]=bank.asset.get();
#if OR2_GAMEPLAY_DIAGNOSTICS
                if(view==unsigned(PcTypedModelView::Ordinary)&&layout_draft)
                    cached.ordinary_slot=std::uint32_t(i);
#endif
            }
            return cached;
        };
        struct ColourTexture {
            std::uint32_t token{native::NoIndex};
            native::TextureHandle texture;
        };
        std::array<ColourTexture,3> last_colour_textures;
        auto inverse_carry = context.inverse_carry;
        auto specular_carry = context.specular_carry;
        auto animation_weights = context.animation_weights;
        auto animation_frame = Deferred?captured->animation_frame:serial->flush.g.animation().frame;
        auto* inverse_cache=Deferred?nullptr:serial->context.inverse_cache;
        auto* inverse_census=Deferred?nullptr:serial->context.inverse_census;
        auto* coordinate_census=Deferred?nullptr:serial->context.texture_coordinate_census;
        auto transform_index = native::NoIndex;
        auto near_glass_transform = native::NoIndex;
        auto matrix_index = native::NoIndex;
        struct MatrixRow {
            std::uint32_t matrix{native::NoIndex}, transform{native::NoIndex}, glass{native::NoIndex};
        };
        std::array<MatrixRow,64> matrix_rows{};
        const bool reuse_transforms=queue.count>=8u&&!OR2_ENV_ON("OR2_TYPED_TRANSFORM_REFERENCE");
        MatrixRow* reusable_row=nullptr;
        bool invertible=false;
        using TextureMatrix = render::NativePreparedMaterial::TextureMatrix;
        constexpr auto matrix_kinds = unsigned(TextureMatrix::Projected) + 1u;
        struct Coordinates {std::uint32_t transform{native::NoIndex}, index{native::NoIndex};};
        std::array<Coordinates,matrix_kinds * matrix_kinds * matrix_kinds> coordinates{};
        std::optional<native::Matrix> sort_view;
        struct ColourRow {std::uint32_t index{native::NoIndex};native::Vector specular_after{};};
        struct InlineColourRow {const render::NativePreparedMaterial* material{};ColourRow row;};
        constexpr std::size_t inline_colour_capacity=128u;
        std::optional<std::array<InlineColourRow,inline_colour_capacity>> inline_colour_rows;
        const bool reuse_colours=!OR2_ENV_ON("OR2_TYPED_COLOUR_REFERENCE");
#if OR2_GAMEPLAY_DIAGNOSTICS
        const bool memo_identical_live_alpha=!Deferred&&has_live_alpha&&!serial->flush.typed_destination&&
            serial->context.destination.diagnostic_layer==8u&&OR2_ENV_ON("OR2_TYPED_LAYER8_IDENTICAL_ALPHA_MEMO");
        const bool count_colour_records=OR2_ENV_ON("OR2_TYPED_SHARE_COLOUR_RECORDS_CENSUS");
        std::uint64_t colour_requests=0u,colour_evaluations=0u,colour_exemplars=0u,identical_live_alpha=0u;
#else
        constexpr bool memo_identical_live_alpha=false;
#endif
        if(reuse_colours&&(!has_live_alpha||memo_identical_live_alpha)&&queue.count>=16u&&
           !OR2_ENV_ON("OR2_TYPED_INLINE_COLOUR_ROWS_REFERENCE"))
            inline_colour_rows.emplace();
        std::unordered_map<const render::NativePreparedMaterial*,ColourRow> colour_rows;
        // Large queues reuse many prepared materials. Keep the common entries
        // inline and preserve the ordinary map for collisions and small queues.
        const auto colour_row=[&](const render::NativePreparedMaterial* material)->ColourRow&{
            if(inline_colour_rows){
                const auto key=std::uint64_t(reinterpret_cast<std::uintptr_t>(material))>>4u;
                const auto start=(key*0x9e3779b97f4a7c15ull)>>57u;
                for(unsigned probe=0;probe<4u;++probe){
                    auto& entry=(*inline_colour_rows)[(start+probe)&(inline_colour_capacity-1u)];
                    if(entry.material==material)return entry.row;
                    if(!entry.material){
                        entry.material=material;
                        return entry.row;
                    }
                }
            }
            return colour_rows[material];
        };
        struct SortItem {float z;unsigned index;};
        std::array<SortItem,pmt_records::SortedPrimitiveCapacity> sort_order;
        native::ModelOrigin submission_origin;
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
        struct LightingDraw {
            model_lighting_trace::DrawId id;
            const native::MaterialDesc* material;
            unsigned instance;
        };
        std::vector<LightingDraw> lighting_draws;
        const auto lighting_frame=Deferred||serial->flush.typed_destination?0u:model_lighting_trace::selected_frame();
        const auto lighting_bank=lighting_frame?model_lighting_trace::selected_bank():0u;
        const bool gpu_origin=!Deferred&&serial->context.destination.diagnostic_layer==8u&&
            OR2_ENV_ON("OR2_TYPED_GPU_SOURCE_TAG");
        const auto origin_frame=!Deferred&&(gpu_origin||OR2_ENV_COUNT("OR2_TYPED_ORIGIN_KEY")||
            OR2_ENV_COUNT("OR2_TYPED_ORIGIN_KEY_SECOND")||OR2_ENV_ON("OR2_TYPED_ORIGIN_ALL"))?
            model_lighting_trace::replay_sample.load(std::memory_order_relaxed):0u;
        const bool trace_origin=origin_frame&&origin_frame>=OR2_ENV_COUNT("OR2_TYPED_ORIGIN_FROM")&&
            origin_frame<=OR2_ENV_COUNT("OR2_TYPED_ORIGIN_TO");
        const auto layout_sample=!Deferred&&serial->context.destination.diagnostic_layer==5u&&
            OR2_ENV_ON("OR2_TYPED_COURSE_LAYOUT_CENSUS")?
            model_lighting_trace::replay_sample.load(std::memory_order_relaxed):0u;
        unsigned layout_restrictions=0u;
        if(layout_sample){
            if(has_live_alpha)layout_restrictions|=CourseLayoutCensus::Override;
            if(!use_prepared_banks)layout_restrictions|=CourseLayoutCensus::NoPublication;
        }
#endif
        for(unsigned pass=0; pass<2; ++pass){
            if(!(Deferred?captured->passes[pass]:bool(serial->flush.g.pass(pass).enabled)))continue;
            for(unsigned visit=0; visit<queue.count; ++visit){
                OR2_MODEL_QUEUE_PHASE(Entry);
                source_position = pass==0u ? queue.count-1u-visit : visit;
                const auto queue_index = order.at(source_position);
                if(queue_index >= queue.count) throw std::out_of_range("Order names an invisible model entry");
                DrawEntry entry;
                std::memcpy(&entry, queue.entries.at(queue_index).data(), sizeof(entry));
#if OR2_GAMEPLAY_DIAGNOSTICS
                const auto* saved_entry=layout_hit?&layout_hit->entries[queue_index]:nullptr;
#endif
                constexpr auto sky_styles=pmt_records::DrawFlagCubeSky|pmt_records::DrawFlagCubeSkyFade;
                constexpr auto near_styles=pmt_records::DrawFlagNearGlass|pmt_records::DrawFlagNearPart;
                const auto sky=Deferred?0u:entry.flags&sky_styles;
                const auto near=Deferred?0u:entry.flags&near_styles;
                const PcPmtResources* live=nullptr;
                const render::NativeModelAsset* asset;
                std::uint32_t flags;
                if constexpr(Deferred){
                    const auto& prepared=captured->entries.at(queue_index);
                    flags=prepared.flags;
                    if(!(flags&(1u<<pass)))continue;
                    asset=prepared.asset;
                }else{
#if OR2_GAMEPLAY_DIAGNOSTICS
                    if(saved_entry){
                        flags=saved_entry->flags;
                        if(!(flags&(1u<<pass)))continue;
                        const auto& bank=published.data[saved_entry->bank].bank;
                        live=bank.owner;
                        asset=bank.asset.get();
                    }else
#endif
                    {
                        const auto* prepared=use_prepared_banks?&prepared_bank(entry.resource):nullptr;
                        auto* legacy=prepared?nullptr:&live_bank(entry.resource);
                        if(prepared&&bank_census)++bank_census->direct_entries;
                        live=prepared?prepared->owner:legacy->owner;
                        if(!live)throw std::invalid_argument("Visible model bank is missing");
                        flags=pmt_u32(live->system,entry.node);
#if OR2_GAMEPLAY_DIAGNOSTICS
                        if(layout_draft){
                            auto& planned=layout_draft->entries[queue_index];
                            const bool first=pass==((layout_draft->pass_mask&1u)?0u:1u);
                            const auto& raw=queue.entries[queue_index];
                            const bool suitable=first?!planned.ordered&&course_entry_supported(raw)&&
                                prepared->ordinary_slot!=native::NoIndex:planned.ordered&&planned.flags==flags;
                            if(!suitable||(pass==1u&&(flags&0x202u)==0x202u))layout_draft.reset();
                            else if(first){
                                planned.source=course_source(raw);
                                planned.bank=prepared->ordinary_slot;
                                planned.flags=flags;
                                planned.ordered=true;
                            }
                        }
#endif
                        if(!(flags&(1u<<pass)))continue;
                        const bool use_near_view=pass==0u?near!=0u:
                            !(flags&0x200u)&&(near&pmt_records::DrawFlagNearGlass);
                        const auto style=sky?PcTypedModelView::ReflectionSky:
                            use_near_view?PcTypedModelView::NearCamera:PcTypedModelView::Ordinary;
                        if((entry.flags&~(1u|sky_styles|near_styles))||(sky&&near)||
                           (!prepared&&style!=PcTypedModelView::Ordinary&&!serial->context.styled_bank))
                            throw std::invalid_argument("Native model queue needs an unprepared view material variant");
                        asset=prepared?prepared->views[unsigned(style)]:bank_for(entry.resource,*legacy,style);
                    }
                }
                const bool sort_primitives=pass==1u&&(flags&0x200u);
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
                if(layout_sample){
                    if(entry.flags)layout_restrictions|=CourseLayoutCensus::Style;
                    if(entry.morph_target)layout_restrictions|=CourseLayoutCensus::Morph;
                    if(entry.palette_count!=1u)layout_restrictions|=CourseLayoutCensus::Palette;
                    if(entry.colour_list)layout_restrictions|=CourseLayoutCensus::Alias;
                    if(flags&0x20u)layout_restrictions|=CourseLayoutCensus::Animation;
                    if(sort_primitives)layout_restrictions|=CourseLayoutCensus::Sort;
                }
#endif
                const bool near_glass=pass==1u&&!sort_primitives&&(near&pmt_records::DrawFlagNearGlass);
                const bool near_body=pass==0u&&near!=0u;
                if(!asset)throw std::invalid_argument("Native model queue needs an unpublished view");
                const auto& source = asset->source();
#if OR2_GAMEPLAY_DIAGNOSTICS
                const auto object=saved_entry?saved_entry->object:source.object_index(entry.object);
                const auto mesh=saved_entry?saved_entry->mesh:source.mesh_index(object,entry.mesh);
                const auto* node=Deferred?nullptr:saved_entry?saved_entry->node:
                    &source.objects().at(object).nodes.at(source.node_index(object,entry.node));
                if(layout_draft){
                    auto& planned=layout_draft->entries[queue_index];
                    planned.object=object;
                    planned.mesh=mesh;
                    planned.node=node;
                }
#else
                const auto object=source.object_index(entry.object);
                const auto mesh=source.mesh_index(object,entry.mesh);
                const auto* node=Deferred?nullptr:&source.objects().at(object).nodes.at(source.node_index(object,entry.node));
#endif
                // 4056D0 has applied the temporary alpha to the relocated colour records.
                // Read that value into the submission while 4052C0 still owns its restoration.
                const auto live_colours=!Deferred&&has_live_alpha?pmt_u32(live->system,
                    entry.object+offsetof(pmt_records::PmtObject,colours)):0u;
                const auto diffuse_alpha_first=Deferred?captured->entries[queue_index].diffuse_alpha_first:0u;
                unsigned authored_alpha_table=0u;
                if(sky&pmt_records::DrawFlagCubeSky){
                    const auto info=pmt_u32(live->system,entry.object+offsetof(pmt_records::PmtObject,info));
                    if(std::uint64_t(info)+0x3cu<=live->system.size()&&
                       pmt_u32(live->system,info+0x34u)==enhancements::ArcadeDiffuseAlphaInfoTag)
                        authored_alpha_table=pmt_u32(live->system,info+0x38u);
                }
                OR2_MODEL_QUEUE_PHASE(Transform);
                if(transform_index == native::NoIndex || matrix_index != entry.matrix){
                    reusable_row=reuse_transforms?&matrix_rows[entry.matrix%matrix_rows.size()]:nullptr;
                    if(reusable_row&&reusable_row->transform!=native::NoIndex&&reusable_row->matrix==entry.matrix){
                        transform_index=reusable_row->transform;
                        near_glass_transform=reusable_row->glass;
                        inverse_carry=submission.transform_record(transform_index).inverse_world;
                        invertible=true;
                    }else{
                        const auto world = world_at(queue, entry.matrix);
                        if(transform_index == native::NoIndex ||
                           std::memcmp(submission.transform_record(transform_index).world.data(),world.data(),sizeof(world))){
                            if(inverse_cache){
                                invertible=inverse_cache->inverse_prepared(inverse_carry,world,inverse_census);
                                transform_index=submission.transform(render::native_model_transform_from_inverse(
                                    context.pass,world,inverse_carry));
                            }else{
                                if(inverse_census){
                                    ++inverse_census->requests;
                                    ++inverse_census->calculations;
                                }
                                transform_index=submission.transform(render::native_model_transform_parameters(
                                    context.pass,world,inverse_carry,&invertible));
                            }
                            near_glass_transform=native::NoIndex;
                        }
                        // Singular matrices depend on the preceding inverse. Preserve that carry
                        // by recomputing when they return after a different world transform.
                        if(reusable_row&&invertible)
                            *reusable_row={entry.matrix,transform_index,near_glass_transform};
                        else reusable_row=nullptr;
                    }
                    matrix_index = entry.matrix;
                }
                auto instance = native::Instance{};
                instance.transform = transform_index;
                if(near_glass){
                    if(near_glass_transform==native::NoIndex){
                        auto glass=submission.transform_record(transform_index);
                        for(unsigned column=0;column<4u;++column)
                            glass.clip[8u+column]=glass.clip[12u+column]*(1.f/1048576.f);
                        near_glass_transform=submission.transform(glass);
                        if(reusable_row)reusable_row->glass=near_glass_transform;
                    }
                    instance.transform=near_glass_transform;
                }
                instance.style.mirrored = bool(entry.flags & 1u);
                instance.style.near_glass=near_glass;
                instance.style.near_part=near_body;
                instance.style.reflection_sky=(sky&pmt_records::DrawFlagCubeSky)!=0u;
                instance.style.reflection_sky_fade=(sky&pmt_records::DrawFlagCubeSkyFade)!=0u;
                if(!entry.palette_count || entry.palette_count > queue.matrix_count - entry.matrix)
                    throw std::out_of_range("Native model palette is outside the matrix pool");
                if(entry.palette_count > 4u)
                    throw std::invalid_argument("Native model queue needs the extended palette layout");
                if(entry.palette_count > 1u){
                    native::PaletteRecord palette;
                    for(unsigned k=1; k<entry.palette_count; ++k)
                        palette.object_relative.push_back(driving::pc_d3dx_matrix_transpose(
                            driving::render_math::matrix_multiply(world_at(queue,entry.matrix+k),inverse_carry)));
                    instance.palette = submission.palette(std::move(palette));
                }
                if constexpr(Deferred){
                    if(const auto sample=captured->entries[queue_index].animation_sample)
                        apply_animation_sample(*sample,animation_frame,animation_weights);
                }else{
                    update_animation(serial->flush.g,entry,flags,*node,animation_frame,animation_weights);
                }
                instance.animation_weights = animation_weights;
                bool discard_sun_glow=false;
                const bool sun_glow=sun_alpha_elision&&entry.id==0x570008u&&!entry.flags&&!entry.morph_target&&
                    instance.palette==native::NoIndex;
#if OR2_GAMEPLAY_DIAGNOSTICS
                std::uint64_t colour_key_mask=~std::uint64_t(0u);
                if(filter_colour_aliases&&entry.colour_list){
                    const auto mask_index=((entry.colour_list>>2u)*0x9e3779b9u)>>28u;
                    auto& cached=colour_alias_presence[mask_index];
                    if(cached.list!=entry.colour_list){
                        cached={entry.colour_list,~std::uint64_t(0u)};
                        if(count_colour_aliases)++colour_scans;
                        try{cached.key_mask=serial->flush.colour_list_key_mask(entry.colour_list);}
                        catch(const std::out_of_range&){/* Keep the original provider for unrecognized data. */}
                    }
                    if(count_colour_aliases)++colour_entries;
                    colour_key_mask=cached.key_mask;
                }
#endif

                const auto setup_instance=[&](const render::NativePreparedMaterial& material,
                                              std::uint32_t group,std::size_t frames){
                    OR2_MODEL_MATERIAL_PHASE(MaterialColour);
                    if(!frames)throw std::invalid_argument("Native model group has no animation frame");
                    instance.animation_frame=entry.morph_target?0u:std::uint32_t(animation_frame%frames);
                    auto colour = context.colour_policy[pass];
                    colour.ambient_pass = material.descriptor.model_function.pixel.fixed_function != 0u;
                    if(has_live_alpha){
                        colour.override_diffuse_alpha=true;
                        const auto alpha=Deferred?captured->diffuse_alpha.at(diffuse_alpha_first+material.colour_index):
                            pmt_u32(live->system,live_colours+material.colour_index*0x48u+0xcu);
                        colour.diffuse_alpha=render_state::f32(alpha);
                    }
                    if(authored_alpha_table&&material.descriptor.variant.arcade_lighting){
                        const auto offset=std::uint64_t(authored_alpha_table)+std::uint64_t(material.colour_index)*4u;
                        if(offset+4u<=live->system.size()){
                            colour.override_diffuse_alpha=true;
                            colour.diffuse_alpha=render_state::f32(pmt_u32(live->system,std::uint32_t(offset)));
                        }
                    }
#if OR2_GAMEPLAY_DIAGNOSTICS
                    if(memo_identical_live_alpha&&
                       render_state::bits(colour.diffuse_alpha)==render_state::bits(material.descriptor.colours.diffuse[3])){
                        colour.override_diffuse_alpha=false;
                        if(count_colour_records)++identical_live_alpha;
                    }
#endif
                    if(material.descriptor.variant.scaled_specular_lighting){
                        colour.light_colours=native::ColourRecord::LightColours::ScaledSpecular;
                        colour.lighting_scale=context.specular_lighting_scale;
                    }else colour.light_colours=native::ColourRecord::LightColours::Diffuse;
                    colour.encoding = material.descriptor.variant.arcade_lighting && !material.descriptor.variant.legacy_colour_bytes
                        ? render::NativeColourEncoding::ArcadeTable : render::NativeColourEncoding::PcProduct;
                    // A material's lighting row is independent of the object transform. With no
                    // lights, the carried RGB remains the initial pass seed; otherwise this
                    // material's last enabled light writes it. The power is always overwritten.
                    ColourRow* cached=nullptr;
                    if(reuse_colours&&!colour.override_diffuse_alpha){
                        const auto* key=native::native_renderer_required?asset->colour_memo_key(material):&material;
#if OR2_GAMEPLAY_DIAGNOSTICS
                        if(count_colour_records)colour_exemplars+=key!=&material;
#endif
                        cached=&colour_row(key);
                    }
#if OR2_GAMEPLAY_DIAGNOSTICS
                    if(count_colour_records)++colour_requests;
#endif
                    if(cached&&cached->index!=native::NoIndex){
                        instance.colour=cached->index;
                        specular_carry=cached->specular_after;
                    }else{
#if OR2_GAMEPLAY_DIAGNOSTICS
                        if(count_colour_records)++colour_evaluations;
#endif
                        instance.colour=submission.colour(render::native_model_colour_parameters(
                            material.descriptor,context.pass,colour,specular_carry));
                        if(cached)*cached={instance.colour,specular_carry};
                    }
                    OR2_MODEL_MATERIAL_PHASE(MaterialCoordinates);
                    if(material.needs_texture_coordinates){
                        const auto& matrices = material.texture_matrices;
                        const auto coordinate_kind = unsigned(matrices[0]) + matrix_kinds *
                            (unsigned(matrices[1]) + matrix_kinds * unsigned(matrices[2]));
                        // Identity stages and the pass-owned fourth matrix have no object dependency.
                        const auto coordinate_transform = coordinate_kind ? transform_index : native::NoIndex;
                        auto& prepared = coordinates[coordinate_kind];
                        if(prepared.index == native::NoIndex || prepared.transform != coordinate_transform){
                            prepared.index = submission.texture_coordinates(texture_coordinates(
                                material,context,submission.transform_record(transform_index)));
                            prepared.transform = coordinate_transform;
                            if(coordinate_census)++coordinate_census->generated_rows;
                        }
                        instance.texture_coordinates = prepared.index;
                    }else{
                        instance.texture_coordinates=native::NoIndex;
                        if(coordinate_census)++coordinate_census->omitted_bindings;
                    }
                    if(entry.morph_target){
                        instance.morph_target = asset->mesh(source.object_index(entry.morph_target),group);
                        if(!instance.morph_target.valid()) throw std::invalid_argument("Native morph target was not prepared");
                    }
                    OR2_MODEL_MATERIAL_PHASE(MaterialBindings);
                    instance.bindings = native::NoIndex;
                    if constexpr(Deferred){
                        const auto list=captured->entries[queue_index].colour_list;
                        if(list!=native::NoIndex){
                            const auto& alternates=captured->colour_lists[list].alternates;
                            native::TextureBindings bindings;
                            bool changed=false;
                            for(unsigned stage=0;stage<3u;++stage){
                                const auto slot=material.texture_slots[stage];
                                if(slot==native::NoIndex)continue;
                                const auto key=slot|entry.id_high;
                                const auto found=std::find_if(alternates.begin(),alternates.end(),
                                    [&](const auto& alternate){return alternate.key==key;});
                                if(found==alternates.end())continue;
                                if(!found->texture.valid())
                                    throw std::invalid_argument("Held model colour texture is missing");
                                bindings.textures[stage]=found->texture;
                                changed=true;
                            }
                            if(changed)instance.bindings=submission.bindings(bindings);
                        }
                    }else if(entry.colour_list&&serial->flush.colour_alt){
                        native::TextureBindings bindings;
                        bool changed = false;
                        for(unsigned stage=0; stage<3u; ++stage){
                            const auto slot = material.texture_slots[stage];
                            if(slot==native::NoIndex)continue;
                            const auto key=slot|entry.id_high;
#if OR2_GAMEPLAY_DIAGNOSTICS
                            if(filter_colour_aliases&&(colour_key_mask&pc_colour_list_key_bit(key))==0u){
                                if(count_colour_aliases)++colour_queries_skipped;
                                continue;
                            }
#endif
                            std::uint32_t alternate;
                            if(!serial->flush.colour_alt(entry.colour_list,key,entry.colour,alternate) ||
                                alternate==native::NoIndex) continue;
                            auto& last=last_colour_textures[stage];
                            if(!serial->context.colour_texture||last.token!=alternate){
                                const auto resource=alternate>>16u;
                                auto& other=live_bank(resource);
                                if(!other.owner)throw std::invalid_argument("Colour texture bank is not loaded");
                                const auto texture=serial->context.colour_texture?serial->context.colour_texture(alternate,*other.owner):
                                    bank_for(resource,other)->texture(alternate&0xffffu);
                                if(!texture.valid())
                                    throw std::invalid_argument("Colour list uses an unpublished native texture "+std::to_string(alternate));
                                last={alternate,texture};
                            }
                            bindings.textures[stage]=last.texture;
                            changed = true;
                        }
                        if(changed) instance.bindings = submission.bindings(bindings);
                    }
                    OR2_MODEL_MATERIAL_PHASE(MaterialInstance);
#if OR2_GAMEPLAY_DIAGNOSTICS
                    instance.alpha_test_redundant=material.opaque_alpha_candidate&&!Deferred&&
                        serial->context.destination.diagnostic_layer==5u&&!serial->flush.typed_destination&&
                        !entry.flags&&!entry.morph_target&&instance.palette==native::NoIndex&&
                        instance.bindings==native::NoIndex&&render::native_world_alpha_test_redundant(
                            material.descriptor,context.pass,submission.colour_record(instance.colour),
                            submission.transform_record(instance.transform));
#endif
                    if(sun_glow){
                        const auto& transform=submission.transform_record(instance.transform);
                        const auto& world=transform.world;
                        const bool fullscreen=world[0]*world[0]+world[1]*world[1]+world[2]*world[2]>1.f;
                        discard_sun_glow=fullscreen&&material.sun_alpha_candidate&&instance.bindings==native::NoIndex&&
                            render::native_sun_glow_alpha_discarded(context.pass,submission.colour_record(instance.colour),
                                                                  transform);
                    }
                    return submission.instance(instance);
                };

                OR2_MODEL_QUEUE_PHASE(Order);
#if OR2_GAMEPLAY_DIAGNOSTICS
                if(saved_entry){
                    const auto range=saved_entry->materials[pass];
                    for(auto i=range.begin;i<range.end;++i){
                        const auto& run=layout_hit->materials[i];
                        if(setup_instance(*run.material,run.group,run.frames)!=run.instance)
                            throw std::logic_error("Retained course layout changed its instance map");
                    }
                    continue;
                }
                if(layout_draft)
                    layout_draft->entries[queue_index].materials[pass].begin=layout_draft->materials.size();
#endif
                const auto& binding = asset->bindings();
                const auto draws = binding.mesh(object,mesh,pass);
                const auto materials = binding.mesh_materials(object,mesh,pass);
                const auto groups = binding.mesh_groups(object,mesh,pass);
                native::View<render::NativeOrderedDraw> ordered;
                if(sort_primitives){
                    const auto prepared=binding.sorted_alpha(object,mesh);
                    if(!prepared)
                        throw std::invalid_argument("Native alpha order is missing from the bank generation");
                    ordered=*prepared;
                    if(!sort_view){
                        auto world=Deferred?captured->sort_world:identity;
                        if(!Deferred&&serial->flush.matrices){
                            const auto current=serial->flush.matrices->current();
                            for(unsigned k=0;k<16u;++k)world[k]=current.f32(k*4u);
                        }
                        sort_view=driving::render_math::matrix_multiply(world,context.pass.camera.view);
                    }
                    for(unsigned k=0;k<ordered.size;++k)
                        sort_order[k]={driving::render_math::vec3_transform_coord(ordered.data[k].centre,*sort_view)[2],k};
                    pmt_records::pmt_sort_draw_depth(sort_order.data(),ordered.size);
                }
                const render::NativePreparedMaterial* last_material = nullptr;
                auto instance_index = native::NoIndex;
                const auto count=sort_primitives?ordered.size:draws.size;
#if OR2_GAMEPLAY_DIAGNOSTICS
                PcTypedWorldDrawCensus::Bank entry_draws;
                const render::NativePreparedMaterial* counted_material=nullptr;
#endif
                for(unsigned draw=0; draw<count; ++draw){
                    OR2_MODEL_QUEUE_PHASE(Material);
                    const auto* sorted=sort_primitives?&ordered.data[sort_order[draw].index]:nullptr;
                    const auto& command=sorted?sorted->draw:draws.data[draw];
                    const auto group=sorted?sorted->group:groups.data[draw];
                    const auto material_index=sorted?sorted->material:materials.data[draw];
                    const auto& material = asset->material(object,group,material_index,pass);
                    if((!sort_primitives&&material.hidden_foliage) || !command.index_count) continue;
                    if(&material != last_material){
                        OR2_MODEL_MATERIAL_PHASE(MaterialColour);
                        const auto frames=source.objects()[object].groups[group].vertex_frames.size();
                        instance_index=setup_instance(material,group,frames);
#if OR2_GAMEPLAY_DIAGNOSTICS
                        if(layout_draft){
                            try{layout_draft->materials.push_back({&material,frames,group,instance_index});}
                            catch(const std::bad_alloc&){layout_draft.reset();}
                        }
#endif
                        last_material = &material;
                    }
                    if(discard_sun_glow){
#if OR2_GAMEPLAY_DIAGNOSTICS
                        static thread_local std::uint64_t skipped=0u;
                        if(++skipped==1u||skipped%30u==0u||OR2_ENV_ON("OR2_TYPED_SUN_ALPHA_ELISION_CENSUS")){
                            unsigned sample=0u;
#if defined(OR2_DEV_REPLAY)
                            sample=model_lighting_trace::replay_sample.load(std::memory_order_relaxed);
#endif
                            std::fprintf(stderr,"[typed sun glow elision] draws=%llu sample=%u\n",
                                static_cast<unsigned long long>(skipped),sample);
                        }
#endif
                        continue;
                    }
                    OR2_MODEL_QUEUE_PHASE(Append);
                    submission.draw(command,instance_index);
#if OR2_GAMEPLAY_DIAGNOSTICS
                    if(world_draw_census){
                        ++entry_draws.draws;
                        entry_draws.indices+=command.index_count;
                        if(counted_material!=&material){
                            counted_material=&material;
                            ++entry_draws.material_runs;
                        }
                    }
#endif
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
                    if(lighting_frame&&entry.resource==lighting_bank)
                        lighting_draws.push_back({model_lighting_trace::draw_id(lighting_frame,entry,group,material_index,pass),
                            &material.descriptor,instance_index});
                    if(trace_origin)
                        report_model_origin(origin_frame,serial->context.destination.diagnostic_layer,pass,entry,object,group,
                            material_index,material,command,instance,submission.transform_record(instance.transform),
                            submission.colour_record(instance.colour),context.pass,*asset);
                    if(gpu_origin&&origin_frame){
                        const auto& world=submission.transform_record(transform_index).world;
                        const auto scale=std::sqrt(world[0]*world[0]+world[1]*world[1]+world[2]*world[2]);
                        submission_origin={origin_frame,entry.id,scale};
                    }
#endif
                }
#if OR2_GAMEPLAY_DIAGNOSTICS
                if(entry_draws.draws){
                    auto& bank=world_draw_census->banks[entry.resource];
                    ++bank.drawn_entry_passes;
                    bank.material_runs+=entry_draws.material_runs;
                    bank.draws+=entry_draws.draws;
                    bank.indices+=entry_draws.indices;
                }
                if(layout_draft)
                    layout_draft->entries[queue_index].materials[pass].end=layout_draft->materials.size();
#endif
            }
        }
        OR2_MODEL_QUEUE_PHASE(Close);
#if OR2_GAMEPLAY_DIAGNOSTICS
        auto batch=submission.close(submission_origin,layout_hit?layout_hit->commands:nullptr,bool(layout_draft));
        if(layout_draft&&batch->draw_layout){
            layout_draft->commands=batch->draw_layout;
            *layout_cache=std::move(layout_draft);
        }
        if(layout_cache&&OR2_ENV_ON("OR2_TYPED_COURSE_LAYOUT_REUSE_CENSUS")){
            struct Totals {std::uint64_t queues{},hits{},draws{};};
            static thread_local Totals totals;
            if(layout_hit){
                ++totals.hits;
                totals.draws+=batch->draw_commands().size();
            }
            if(++totals.queues%300u==0u)
                std::fprintf(stderr,"[typed course layout reuse] queues=%llu hits=%llu reused-draws=%llu\n",
                    static_cast<unsigned long long>(totals.queues),static_cast<unsigned long long>(totals.hits),
                    static_cast<unsigned long long>(totals.draws));
        }
        if(count_colour_aliases){
            struct Totals {std::uint64_t queues{},eligible{},scans{},queries_skipped{};};
            static thread_local Totals totals;
            totals.eligible+=colour_entries;totals.scans+=colour_scans;totals.queries_skipped+=colour_queries_skipped;
            if(++totals.queues%300u==0u)
                std::fprintf(stderr,"[typed colour alias filter] entries=%llu scans=%llu skipped-queries=%llu\n",
                    static_cast<unsigned long long>(totals.eligible),static_cast<unsigned long long>(totals.scans),
                    static_cast<unsigned long long>(totals.queries_skipped));
        }
        if(count_colour_records){
            struct Totals {std::uint64_t queues{},requests{},evaluations{},exemplars{},identical_alpha{};};
            static thread_local Totals totals;
            totals.requests+=colour_requests;
            totals.evaluations+=colour_evaluations;
            totals.exemplars+=colour_exemplars;
            totals.identical_alpha+=identical_live_alpha;
            if(++totals.queues%300u==0u)
                std::fprintf(stderr,"[typed colour records] queues=%llu requests=%llu evaluations=%llu equivalent=%llu identical-alpha=%llu\n",
                    static_cast<unsigned long long>(totals.queues),static_cast<unsigned long long>(totals.requests),
                    static_cast<unsigned long long>(totals.evaluations),static_cast<unsigned long long>(totals.exemplars),
                    static_cast<unsigned long long>(totals.identical_alpha));
        }
#else
        auto batch = submission.close(submission_origin);
#endif
#if OR2_GAMEPLAY_DIAGNOSTICS
        phases.reset();
        production.reset();
#endif
        if(batch->draw_commands().empty()) return {};
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
        if(layout_sample){
            static thread_local CourseLayoutCensus layout;
            layout.observe(serial->flush,layout_sample,layout_restrictions,batch);
        }
        for(const auto& draw:lighting_draws)
            model_lighting_trace::candidate(draw.id,context.pass,*draw.material,*batch,draw.instance);
#endif
        return {{},std::move(batch)};
    }catch(const std::bad_alloc&){
        error = "Native model queue allocation failed";
        return {{native::SubmitStatus::AllocationFailure,source_position},{}};
    }catch(const std::exception& failure){
        error = failure.what();
        return {{native::SubmitStatus::InvalidGeometry,source_position},{}};
    }
}

native::SubmitResult submit_model_batch(PcFlushContext& flush,const PcTypedModelQueue& context,
        std::shared_ptr<const native::ModelSubmission> models,std::string& error,bool* accepted){
    try{
        if(const auto opened = context.frame.begin_pass(context.destination,context.pass); !opened){
            error = "Native model frame rejected the pass";
            return opened;
        }
        struct ClosePass {
            native::Frame& frame;
            PcFlushContext::PendingTargetClear* pending_clear;
            bool armed{true};
            void consume_clear(){
                if(pending_clear)pending_clear->consume();
            }
            native::SubmitResult finish(){
                armed=false;
                const auto result=frame.end_pass();
                if(result)consume_clear();
                return result;
            }
            ~ClosePass(){if(armed)try{(void)finish();}catch(...){}}
        } close{context.frame,context.destination.clear_colour?flush.typed_pending_clear:nullptr};
        const auto submitted = context.frame.submit_models(std::move(models));
        if(accepted)*accepted=bool(submitted);
        // An accepted draw owns its clear even if the backend reports an error when closing the pass.
        if(submitted){
            flush.g.typed_world_pending=true;
            close.consume_clear();
        }
        const auto ended = close.finish();
        if(submitted&&ended&&close.pending_clear)close.pending_clear->merged_with_draw=true;
        if(!submitted){
            error = "Native model frame rejected queue (status "+std::to_string(unsigned(submitted.status))+
                ", element "+std::to_string(submitted.element)+")";
            return submitted;
        }
        if(!ended) error = "Native model frame could not finish the pass";
        return ended;
    }catch(const std::bad_alloc&){
        error = "Native model queue allocation failed";
        return {native::SubmitStatus::AllocationFailure};
    }catch(const std::exception& failure){
        error = failure.what();
        return {native::SubmitStatus::InvalidGeometry};
    }
}

#if OR2_GAMEPLAY_DIAGNOSTICS || defined(__SWITCH__)
#if defined(__aarch64__) && defined(__GNUC__)
std::uint64_t model_queue_fp_mode(){
    std::uint64_t mode;
    __asm__ volatile("mrs %0, fpcr":"=r"(mode));
    return mode;
}
#endif

native::ModelBuildResult HeldModelQueue::build() const noexcept{
    try{
#if defined(__aarch64__) && defined(__GNUC__)
        if(fp_mode!=model_queue_fp_mode())return {{native::SubmitStatus::InvalidGeometry},{}};
#endif
        std::string error;
        return build_model_queue<true>(queue,order,inputs,nullptr,this,error);
    }catch(const std::bad_alloc&){return {{native::SubmitStatus::AllocationFailure},{}};}
    catch(...){return {{native::SubmitStatus::InvalidGeometry},{}};}
}

template<class Visit>
void visit_held_materials(const render::NativeModelAsset& asset,const DrawEntry& entry,
        std::uint32_t flags,const std::array<bool,2>& passes,Visit visit){
    if(!(flags&((passes[0]?1u:0u)|(passes[1]?2u:0u))))return;
    const auto& source=asset.source();
    const auto object=source.object_index(entry.object);
    const auto mesh=source.mesh_index(object,entry.mesh);
    const auto& bindings=asset.bindings();
    for(unsigned pass=0;pass<passes.size();++pass){
        if(!passes[pass]||!(flags&(1u<<pass)))continue;
        if(pass==1u&&(flags&0x200u)){
            if(const auto sorted=bindings.sorted_alpha(object,mesh)){
                for(std::size_t k=0;k<sorted->size;++k){
                    const auto& command=sorted->data[k];
                    if(command.draw.index_count&&visit(asset.material(object,command.group,command.material,pass)))return;
                }
            }
            continue;
        }
        const auto draws=bindings.mesh(object,mesh,pass);
        const auto materials=bindings.mesh_materials(object,mesh,pass);
        const auto groups=bindings.mesh_groups(object,mesh,pass);
        for(std::size_t k=0;k<draws.size;++k){
            if(!draws.data[k].index_count)continue;
            const auto& material=asset.material(object,groups.data[k],materials.data[k],pass);
            if(!material.hidden_foliage&&visit(material))return;
        }
    }
}

#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
struct Layer8HoldProfile {
    enum Phase {Admission,Bank,Alpha,Colour,Animation,Copy,PhaseCount};
    const unsigned sample;
    const unsigned entries;
    const unsigned matrices;
    const char*& refusal;
    std::uint64_t started=pc_perf_now(),last=started;
    std::array<std::uint64_t,PhaseCount> ticks{};
    std::size_t alpha_words{};

    Layer8HoldProfile(unsigned sample,unsigned entries,unsigned matrices,const char*& refusal)
        :sample(sample),entries(entries),matrices(matrices),refusal(refusal){}

    void mark(Phase phase){
        const auto now=pc_perf_now();
        ticks[phase]+=now-last;
        last=now;
    }

    ~Layer8HoldProfile(){
        const double us=1000000.0/double(pc_perf_freq());
        const auto total=pc_perf_now()-started;
        std::fprintf(stderr,
            "[typed layer 8 hold] sample=%u entries=%u matrices=%u alpha-words=%zu result=%s "
            "total=%.3f admission=%.3f bank=%.3f alpha=%.3f colour=%.3f animation=%.3f copy=%.3f us\n",
            sample,entries,matrices,alpha_words,refusal?refusal:"ready",double(total)*us,
            double(ticks[Admission])*us,double(ticks[Bank])*us,double(ticks[Alpha])*us,
            double(ticks[Colour])*us,double(ticks[Animation])*us,double(ticks[Copy])*us);
    }
};
#endif

std::shared_ptr<const HeldModelQueue> hold_model_queue(PcFlushContext& flush,const PcRenderQueue& queue,
        const std::vector<std::uint32_t>& order,const PcTypedModelQueue& context,native::View<PcTypedModelBankSelection> published,
        const char*& refusal){
    const auto decline=[&](const char* why){
        refusal=why;
        return std::shared_ptr<const HeldModelQueue>{};
    };
    const bool layer8=context.destination.diagnostic_layer==8u&&!flush.typed_destination;
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
    std::optional<Layer8HoldProfile> profile;
    if(layer8&&OR2_ENV_ON("OR2_TYPED_LAYER8_HOLD_PROFILE")){
        static const auto first=OR2_ENV_COUNT("OR2_TYPED_LAYER8_SOURCE_SAMPLE");
        const auto sample=model_lighting_trace::replay_sample.load(std::memory_order_relaxed);
        if(first&&sample>=first&&sample-first<8u)
            profile.emplace(sample,queue.count,queue.matrix_count,refusal);
    }
#endif
    const auto minimum_entries=layer8?OR2_ENV_COUNT("OR2_TYPED_LAYER8_MIN_ENTRIES"):0u;
    if(queue.count<(minimum_entries?minimum_entries:8u))return decline("small queue");
    if(queue.entries.size()<queue.count||order.size()<queue.count||queue.matrices.size()<queue.matrix_count||
       !published.data||!published.size)return decline("incomplete queue storage");
    if(context.inverse_cache||context.bank_census||context.inverse_census||context.texture_coordinate_census)
        return decline("live cache or diagnostic");
    const auto& pass=context.destination;
    const bool live_diffuse_alpha=!queue.undo.empty();
    if(live_diffuse_alpha&&(!layer8||
       std::any_of(queue.undo.begin(),queue.undo.end(),[](const auto& change){
           return (change.resource&PcRenderQueue::DeferredOverride)!=0u;
       })))return decline("live material overrides");
    const bool reflection_clear=flush.typed_pending_clear&&
        flush.typed_destination==&flush.typed_pending_clear->pass&&pass.clear_colour;
    if((!reflection_clear&&(flush.typed_destination||pass.clear_colour||pass.clear_depth||pass.clear_stencil))||
       pass.reduced_resolution||pass.present_fallback||pass.ui_layer)return decline("special destination");
    const bool sun_glow_elision=layer8&&render::native_sun_glow_elision_enabled();
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
    if(model_lighting_trace::selected_frame())return decline("lighting trace");
#endif
    const auto first_order=order.begin();
    if(std::any_of(first_order,first_order+queue.count,[&](auto index){return index>=queue.count;}))
        return decline("bad queue order");
    auto captured=std::make_shared<HeldModelQueue>();
    captured->entries.reserve(queue.count);
    captured->live_diffuse_alpha=live_diffuse_alpha;
    captured->sun_glow_elision=sun_glow_elision;
    for(unsigned index=0;index<captured->passes.size();++index)
        captured->passes[index]=flush.g.pass(index).enabled!=0u;
    struct Source {std::uint32_t resource{native::NoIndex};const PcTypedModelBank* bank{};};
    std::array<Source,16> banks{};
    std::unordered_map<std::uint64_t,std::size_t> diffuse_alpha_offsets;
    std::vector<PcColourListValue> colour_answers;
    bool sorted=false,has_draw=false;
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
    if(profile)profile->mark(Layer8HoldProfile::Admission);
#endif
    for(std::uint32_t k=0;k<queue.count;++k){
        DrawEntry entry;
        std::memcpy(&entry,queue.entries[k].data(),sizeof(entry));
        if(entry.flags&~1u)return decline("special model view");
        if(entry.morph_target)return decline("live morph target");
        const bool may_elide_sun=sun_glow_elision&&entry.id==0x570008u&&!entry.flags;
        if(entry.matrix>=queue.matrix_count||entry.palette_count!=1u)return decline("matrix or skin palette");
        auto& source=banks[entry.resource%banks.size()];
        if(!source.bank||source.resource!=entry.resource){
            const auto* end=published.data+published.size;
            const auto key=(std::uint64_t(entry.resource)<<2u)|unsigned(PcTypedModelView::Ordinary);
            const auto* candidate=std::find_if(published.data,end,[&](const auto& selection){return selection.key==key;});
            if(candidate==end||!candidate->bank.owner||!candidate->bank.asset)return decline("missing prepared bank");
            source={entry.resource,&candidate->bank};
            const auto& asset=source.bank->asset;
            if(std::find(captured->assets.begin(),captured->assets.end(),asset)==captured->assets.end())
                captured->assets.push_back(asset);
        }
        // Live node flags can differ from the file. The worker sees this value,
        // while the originating bank and its mutable words remain on the caller.
        const auto flags=pmt_u32(source.bank->owner->system,entry.node);
        sorted|=(flags&0x202u)==0x202u;
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
        if(profile)profile->mark(Layer8HoldProfile::Bank);
#endif
        std::size_t diffuse_alpha_first=0u;
        if(live_diffuse_alpha){
            const auto key=(std::uint64_t(entry.resource)<<32u)|entry.object;
            const auto [offset,inserted]=diffuse_alpha_offsets.try_emplace(key,captured->diffuse_alpha.size());
            diffuse_alpha_first=offset->second;
            if(inserted){
                const auto& mesh_source=source.bank->asset->source();
                const auto& object=mesh_source.objects().at(mesh_source.object_index(entry.object));
                const auto& system=source.bank->owner->system;
                const auto colours=pmt_u32(system,entry.object+offsetof(pmt_records::PmtObject,colours));
                if(std::uint64_t(colours)+std::uint64_t(object.colour_count)*0x48u>system.size())
                    return decline("invalid live colour table");
                // 4052C0 restores the temporary values after the flush. Keep
                // one immutable alpha row per object for the deferred builder.
                for(std::uint32_t k=0;k<object.colour_count;++k)
                    captured->diffuse_alpha.push_back(pmt_u32(system,colours+k*0x48u+0xcu));
            }
        }
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
        if(profile)profile->mark(Layer8HoldProfile::Alpha);
#endif
        std::uint32_t colour_list=native::NoIndex;
        if(entry.colour_list&&flush.colour_alt){
            if(!flush.capture_colour_list)return decline("custom colour provider");
            auto& lists=captured->colour_lists;
            const auto found=std::find_if(lists.begin(),lists.end(),[&](const auto& list){
                return list.list==entry.colour_list&&list.id_high==entry.id_high&&list.index==entry.colour;
            });
            colour_list=std::uint32_t(found-lists.begin());
            if(found==lists.end()){
                colour_answers.clear();
                flush.capture_colour_list(entry.colour_list,entry.id_high,entry.colour,colour_answers);
                auto& list=lists.emplace_back(HeldModelQueue::ColourList{entry.colour_list,entry.id_high,entry.colour,{}});
                for(const auto& answer:colour_answers)
                    if(answer.alternate!=native::NoIndex)list.alternates.push_back({answer.key,answer.alternate,{}});
            }
        }
        auto* alternates=colour_list==native::NoIndex?nullptr:&captured->colour_lists[colour_list].alternates;
        const bool check_aliases=alternates&&!alternates->empty();
        if(!has_draw||check_aliases){
            bool missing_alias=false;
            visit_held_materials(*source.bank->asset,entry,flags,captured->passes,[&](const auto& material){
                // A held source must still produce a pass if the sky glow
                // is discarded. A sun-only queue stays on the serial path.
                has_draw|=!may_elide_sun||!material.sun_alpha_candidate;
                if(!check_aliases)return has_draw;
                for(unsigned stage=0;stage<3u;++stage){
                    const auto slot=material.texture_slots[stage];
                    if(slot==native::NoIndex)continue;
                    const auto key=slot|entry.id_high;
                    const auto found=std::find_if(alternates->begin(),alternates->end(),
                        [&](const auto& alternate){return alternate.key==key;});
                    if(found==alternates->end()||found->texture.valid())continue;
                    std::shared_ptr<const void> lifetime;
                    if(!context.hold_colour_texture){missing_alias=true;return true;}
                    found->texture=context.hold_colour_texture(found->token,lifetime);
                    if(!found->texture.valid()||!lifetime){missing_alias=true;return true;}
                    captured->colour_textures.push_back(std::move(lifetime));
                }
                return false;
            });
            if(missing_alias)return decline("unpublished colour texture");
        }
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
        if(profile)profile->mark(Layer8HoldProfile::Colour);
#endif
        std::optional<float> sample;
        if(flags&0x20u){
            const auto& mesh_source=source.bank->asset->source();
            const auto object=mesh_source.object_index(entry.object);
            const auto node=mesh_source.node_index(object,entry.node);
            sample=animation_sample(flush.g,flags,mesh_source.objects().at(object).nodes.at(node));
        }
        captured->entries.push_back({source.bank->asset.get(),flags,sample,colour_list,diffuse_alpha_first});
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
        if(profile){
            profile->alpha_words=captured->diffuse_alpha.size();
            profile->mark(Layer8HoldProfile::Animation);
        }
#endif
    }
    if(!has_draw)return decline("no visible draws");
    captured->inputs=context;
    captured->queue.count=queue.count;
    captured->queue.matrix_count=queue.matrix_count;
    captured->queue.entries.assign(queue.entries.begin(),queue.entries.begin()+queue.count);
    captured->queue.matrices.assign(queue.matrices.begin(),queue.matrices.begin()+queue.matrix_count);
    captured->order.assign(first_order,first_order+queue.count);
    captured->animation_frame=flush.g.animation().frame;
#if defined(__aarch64__) && defined(__GNUC__)
    captured->fp_mode=model_queue_fp_mode();
#endif
    if(sorted&&flush.matrices){
        const auto world=flush.matrices->current();
        for(unsigned k=0;k<captured->sort_world.size();++k)captured->sort_world[k]=world.f32(k*4u);
    }
#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
    if(profile)profile->mark(Layer8HoldProfile::Copy);
#endif
    return captured;
}
#endif

}

render::typed::SubmitResult pc_submit_typed_model_queue(PcFlushContext& flush,const PcRenderQueue& queue,
        const std::vector<std::uint32_t>& order,const PcTypedModelQueue& context,std::string& error,bool* accepted){
    error.clear();
    if(accepted)*accepted=false;
    if(!queue.count)return {};
    const ModelQueueLive live{flush,context};
    auto built=build_model_queue<false>(queue,order,context,&live,nullptr,error);
    if(!built.result||!built.models)return built.result;
    return submit_model_batch(flush,context,std::move(built.models),error,accepted);
}

#if OR2_GAMEPLAY_DIAGNOSTICS || defined(__SWITCH__)
std::optional<render::typed::SubmitResult> pc_try_submit_typed_model_source(PcFlushContext& flush,
        const PcRenderQueue& queue,const std::vector<std::uint32_t>& order,const PcTypedModelQueue& context,
        native::View<PcTypedModelBankSelection> published,std::string& error,bool& accepted){
    std::shared_ptr<const HeldModelQueue> retained;
    const char* refusal=nullptr;
    try{
        OR2_PERF_ZONE("hold native model queue");
        retained=hold_model_queue(flush,queue,order,context,published,refusal);
    }catch(const std::exception&){refusal="snapshot failed";}
    if(!retained){
        if(refusal&&OR2_ENV_ON("OR2_TYPED_MODEL_SOURCE_CENSUS")){
            static std::mutex mutex;
            static std::array<const char*,16> reported{};
            std::lock_guard<std::mutex> lock(mutex);
            const auto end=std::find(reported.begin(),reported.end(),nullptr);
            if(end!=reported.end()&&std::find(reported.begin(),end,refusal)==end){
                *end=refusal;
                std::fprintf(stderr,"[typed model source] held queue declined: %s\n",refusal);
            }
        }
        return {};
    }
    if(OR2_ENV_ON("OR2_TYPED_MODEL_SOURCE_INLINE")){
        auto built=retained->build();
        if(!built.result){
            error="Held model queue could not be built";
            return built.result;
        }
        if(!built.models)return built.result;
        return submit_model_batch(flush,context,std::move(built.models),error,&accepted);
    }
    const auto result=context.frame.submit_model_source(context.destination,context.pass,std::move(retained));
    if(result.status==native::SubmitStatus::Capacity)return {};
    if(!result){
        error="Native frame rejected the held model queue";
        return result;
    }
    accepted=true;
    if(auto* clear=flush.typed_pending_clear;clear&&context.destination.clear_colour){
        clear->consume();
        clear->merged_with_draw=true;
    }
    flush.g.typed_world_pending=true;
    return result;
}
#endif

#undef OR2_MODEL_QUEUE_PHASE
#undef OR2_MODEL_MATERIAL_PHASE

}
