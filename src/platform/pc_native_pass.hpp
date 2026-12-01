#pragma once
// PRIVATE ordered-pass contract. The old scene API remains the reference.
#include "platform/pc_native_scene_runtime.hpp"
#include "platform/pc_pass_material_handover.hpp"
#include <cstring>
#include <limits>

namespace outrun::platform {
class PcNativePassJournal;
class PcNativePassBuilder;
namespace native_pass_detail { struct Access; }
namespace native_pass_api {
using OwnerIndex=std::uint32_t;
inline constexpr std::uint32_t None=~std::uint32_t{};
struct Span {std::uint32_t first{},count{};};
enum class SeedMode:std::uint32_t {Seed,Carry};
enum class TerminalUse:std::uint32_t {LegacyConsumer,QueueCleanup};
enum Capability:std::uint32_t {
    OrderedOwners=1u,CopyBeforeReturn=2u,AtomicPreflight=4u,OnePassEntryExit=8u,
    RasterCarry=16u,TerminalHandover=32u,PaletteSpans=64u,SourceColourRows=128u,
    InstanceReflection=256u,TextureBindings=512u,
    // Source admission stays atomic. Ordinary GPU cache/setup failures on the
    // renderer worker are renderer faults, never late CPU replay requests.
    RendererOwnedGpuSetup=1024u,
    QueueBoundaryCarry=2048u
};
inline constexpr std::uint32_t RequiredCapabilities=OrderedOwners|CopyBeforeReturn|
    AtomicPreflight|OnePassEntryExit|RasterCarry|TerminalHandover;
struct Limits {
    std::uint32_t owners{},items{},matrices{},palettes{},colour_rows{},texture_overrides{},texture_bindings{};
};
struct PaletteCarry {
    std::array<native_course_api::SceneMatrix,3> source{},object_relative{};
    std::uint32_t source_write_mask{},object_relative_write_mask{};
};
struct GeometryCarry {
    std::array<std::uint32_t,2> streams{},strides{};
    std::uint32_t indices{},vertex_shader{},declaration{};
};
struct UniformSeed {
    native_course_api::SceneVector light_scale{},material_diffuse{},material_ambient{},material_emissive{};
    std::array<native_course_api::SceneVector,5> material_specular{},light_colours{};
    std::array<native_course_api::SceneMatrix,4> texture_matrices{};
};
struct Scheduler {
    void* ctx{};
    bool (*submit)(void*,void(*)(void*),void*)noexcept{};
    void (*drain)(void*){};
    // Producer-owned scope ledger, queried before any native preflight. A
    // render-thread snapshot cannot certify queries queued after that snapshot.
    bool (*can_prepare)(void*)noexcept{};
    bool valid()const noexcept{return ctx&&submit&&drain;}
    bool detach_marker()const noexcept{return ctx&&!submit&&!drain&&!can_prepare;}
};
struct Begin {
    native_course_api::SceneInputs inputs;
    native_course_api::ScenePass raster;
    SeedMode seed_mode{SeedMode::Seed};
    // Carry + raster.history_mode BeginQueue applies the exact deferred queue
    // cleanup/new-begin transition before this pass. It keeps the SAME accepted
    // history_scope and requires QueueBoundaryCarry plus a live predecessor.
    // Build raster from Continue first; never import a stale compatibility seed.
    PcPassMaterialState material_seed;
    PcPassForeignPixelContext foreign_pixel;
    // Exact source pass tail after 404600/40AE80. Carry imports only this
    // explicit prologue delta, never stale compatibility material dirty state.
    PcNativePixelContext pixel_context;
    std::uint32_t pass_alpha_mode4{};
    bool pass_pixel_dirty_delta{};
    PcPassColourCarry colours;
    PaletteCarry palette_seed;
    GeometryCarry geometry_seed;
    UniformSeed uniform_seed;
    TerminalUse terminal_use{TerminalUse::LegacyConsumer};
};
struct ColourRow {
    OwnerIndex owner{None};
    std::uint32_t object{},colour_index{};
    std::array<std::uint32_t,18> effective_source_words{};
};
enum class PaletteBinding:std::uint32_t {RetailWorldThenAdditional};
struct Palette {Span matrices;PaletteBinding binding{PaletteBinding::RetailWorldThenAdditional};};
enum class OwnerKind:std::uint32_t {Geometry,ProgramCatalog};
struct OwnerPin {
    std::shared_ptr<const PcNativeScenePublication> publication;
    class PassTransport* endpoint{};
    OwnerKind kind{OwnerKind::Geometry};
};
struct TextureBinding {OwnerIndex owner{None};std::uint32_t slot{None},handle{};};
struct Item {
    OwnerIndex owner{None};
    native_course_api::SceneInstance instance;
    std::uint32_t palette{None};
    Span colour_rows;
    Span texture_bindings;
    // Only meaningful when present; absent preserves material environment slot.
    // Present zero is an explicit null instance override.
    std::uint32_t reflection_cube_texture{};
    bool reflection_override_present{};
    // Exact original additional-slot writes, at the source occurrence; bit k
    // selects matrix[k+1]. A skipped reload must not recompute with a new inverse.
    std::uint32_t additional_matrix_write_mask{};
};
struct Ticket {std::uint64_t serial{};};
struct Terminal {
    native_course_api::SceneHistory history;
    PcPassMaterialState material;
    PcPassColourCarry colours;
    PcPassMaterialHandover handover;
    PaletteCarry palette;
    GeometryCarry geometry;
    PcNativePixelContext pixel_context;
    std::uint32_t pass_alpha_mode4{};
};
class PassTransport {
public:
    virtual ~PassTransport()=default;
    virtual std::uint32_t pass_capabilities()const noexcept{return 0u;}
    virtual std::uint64_t publication_epoch()const noexcept{return 0u;}
    // A matching context with both callbacks null explicitly detaches forever.
    virtual bool install_scheduler(Scheduler)noexcept{return false;}
    // Notify before a queued source-buffer write becomes visible. Untracked
    // buffers do not invalidate native publications; accepted jobs keep their
    // already-owned pre-write GPU resources in original queue order.
    virtual void source_buffer_will_change(std::uint32_t)noexcept{}
    virtual native_course_api::Refusal register_pass_owner(std::shared_ptr<const PcNativeCourseBank>,
        const std::vector<native_course_api::SceneTexture>&,
        const std::vector<native_course_api::SceneMaterial>&,
        const std::vector<PcPassProgramDescriptor>&,native_course_api::Registration&,
        std::vector<PcPassProgramRef>&){return native_course_api::Refusal::UnsupportedProgram;}
    virtual native_course_api::Refusal register_pass_catalog(const std::vector<PcPassProgramDescriptor>&,
        const std::vector<std::vector<std::uint32_t>>&,const std::vector<std::uint32_t>&,native_course_api::Registration&,
        std::vector<PcPassProgramRef>&){return native_course_api::Refusal::UnsupportedProgram;}
    virtual void retire_pass_owner(native_course_api::Owner){}
    virtual native_course_api::Refusal prepare_pass(std::shared_ptr<const PcNativePassJournal>,Ticket&)noexcept=0;
    virtual bool commit_pass(Ticket)noexcept=0;
    virtual bool finish_pass(Ticket,Terminal&)noexcept=0;
    virtual void cancel_pass(Ticket)noexcept=0;
};
inline bool same_owner(native_course_api::Owner a,native_course_api::Owner b)noexcept{
    return a.device_namespace==b.device_namespace&&a.slot==b.slot&&a.generation==b.generation;
}
}

// A complete journal is the lifetime unit. No independently owning Entry or
// public borrowed subset exists. Producer appends through Builder; transport
// implementations use the internal Access facade only while holding a journal.
class PcNativePassJournal final {
public:
    PcNativePassJournal(const PcNativePassJournal&)=delete;
    PcNativePassJournal& operator=(const PcNativePassJournal&)=delete;
    PcNativePassJournal(PcNativePassJournal&&)=delete;
    PcNativePassJournal& operator=(PcNativePassJournal&&)=delete;
    ~PcNativePassJournal(){clear();}
    bool sealed()const noexcept{return sealed_;}
    std::uint32_t size()const noexcept{return static_cast<std::uint32_t>(items_.size());}
private:
    PcNativePassJournal()=default;
    friend class PcNativePassBuilder;
    friend struct native_pass_detail::Access;
    native_pass_api::Begin begin_;
    native_pass_api::Limits limits_;
    native_pass_api::PassTransport* endpoint_{};
    std::vector<native_pass_api::OwnerPin> owners_;
    std::vector<native_pass_api::Item> items_;
    std::vector<native_pass_api::Span> overrides_of_;
    std::vector<native_course_api::SceneMaterialOverride> overrides_;
    std::vector<native_course_api::SceneMatrix> matrices_;
    std::vector<native_pass_api::Palette> palettes_;
    std::vector<native_pass_api::ColourRow> colours_;
    std::vector<native_pass_api::TextureBinding> bindings_;
    struct SpanSlot {std::uint64_t hash{};std::uint32_t first{},count{},stamp{};};
    struct BindingSlot {std::uint32_t owner{},slot{},handle{},stamp{};};
    std::vector<SpanSlot> binding_index_,colour_index_;
    std::vector<BindingSlot> binding_keys_;
    std::uint32_t index_stamp_{1u},binding_key_stamp_{1u};
    bool sealed_{};
    void clear()noexcept{
        // Destroy all pointer-bearing payloads before releasing publication pins.
        sealed_=false;items_.clear();overrides_of_.clear();overrides_.clear();
        matrices_.clear();palettes_.clear();colours_.clear();bindings_.clear();owners_.clear();
        if(!++index_stamp_){for(auto& slot:binding_index_)slot.stamp=0;for(auto& slot:colour_index_)slot.stamp=0;index_stamp_=1u;}
        limits_={};begin_={};endpoint_=nullptr;
    }
    void bind()noexcept{
        for(std::size_t k=0;k<items_.size();++k){const auto span=overrides_of_[k];
            items_[k].instance.overrides=span.count?overrides_.data()+span.first:nullptr;
            items_[k].instance.override_count=span.count;}
    }
};

class PcNativePassBuilder final {
    std::vector<std::shared_ptr<PcNativePassJournal>> pool_;
    PcNativePassJournal* j_{};
    std::shared_ptr<const PcNativePassJournal> sealed_token_;
    static bool fits(std::size_t current,std::size_t add,std::uint32_t maximum)noexcept{
        return current<=maximum&&add<=maximum-current;
    }
    static void word(std::uint64_t& hash,std::uint32_t value)noexcept{hash=(hash^value)*0x100000001b3ull;}
    template<class Slot>static void reserve_index(std::vector<Slot>& table,std::uint32_t maximum){
        if(!maximum)return;
        std::size_t slots=2u;
        while(slots<std::uint64_t(maximum)*2u){if(slots>std::numeric_limits<std::size_t>::max()/2u)throw std::bad_alloc();slots*=2u;}
        if(table.size()<slots)table.resize(slots);
    }
    template<class Equal>static native_pass_api::Span find_span(
            const std::vector<PcNativePassJournal::SpanSlot>& table,std::uint32_t stamp,
            std::uint64_t hash,std::uint32_t count,Equal equal)noexcept{
        if(table.empty())return {native_pass_api::None,0u};
        const auto mask=table.size()-1u;auto index=std::size_t(hash)&mask;
        for(std::size_t n=0;n<table.size();++n,index=(index+1u)&mask){const auto& slot=table[index];
            if(slot.stamp!=stamp)return {native_pass_api::None,0u};
            if(slot.hash==hash&&slot.count==count&&equal(slot.first))return {slot.first,count};}
        return {native_pass_api::None,0u};
    }
    static void insert_span(std::vector<PcNativePassJournal::SpanSlot>& table,
            std::uint32_t stamp,std::uint64_t hash,native_pass_api::Span span)noexcept{
        const auto mask=table.size()-1u;auto index=std::size_t(hash)&mask;
        for(std::size_t n=0;n<table.size();++n,index=(index+1u)&mask)if(table[index].stamp!=stamp){
            table[index]={hash,span.first,span.count,stamp};return;}
        std::terminate(); // Reserved bound permits at most one span per new pool element.
    }
public:
    PcNativePassBuilder()=default;
    PcNativePassBuilder(const PcNativePassBuilder&)=delete;
    PcNativePassBuilder& operator=(const PcNativePassBuilder&)=delete;
    bool reset(const native_pass_api::Begin& begin,native_pass_api::PassTransport& endpoint)noexcept{
        if(j_)j_->clear();
        j_=nullptr;sealed_token_.reset();
        for(auto& slot:pool_)if(slot.use_count()==1){j_=slot.get();break;}
        if(!j_)try{
            // Constructor is private: no mutable journal pointer escapes Builder.
            auto slot=std::shared_ptr<PcNativePassJournal>(new PcNativePassJournal);
            pool_.push_back(std::move(slot));j_=pool_.back().get();
        }catch(...){return false;}
        j_->clear();j_->begin_=begin;j_->endpoint_=&endpoint;return true;
    }
    native_course_api::Refusal reserve(const native_pass_api::Limits& limits)noexcept{
        using R=native_course_api::Refusal;
        if(!j_||j_->sealed_||!j_->items_.empty()||!j_->owners_.empty())return R::Capacity;
        try{
            j_->owners_.reserve(limits.owners);j_->items_.reserve(limits.items);
            j_->overrides_of_.reserve(limits.items);j_->overrides_.reserve(limits.texture_overrides);
            j_->matrices_.reserve(limits.matrices);j_->palettes_.reserve(limits.palettes);
            j_->colours_.reserve(limits.colour_rows);j_->bindings_.reserve(limits.texture_bindings);
            reserve_index(j_->binding_index_,limits.texture_bindings);reserve_index(j_->colour_index_,limits.colour_rows);
            reserve_index(j_->binding_keys_,limits.texture_bindings);
            j_->limits_=limits;return R::None;
        }catch(...){return R::OutOfMemory;}
    }
    native_course_api::Refusal owner(const native_pass_api::OwnerPin& pin,
            native_pass_api::OwnerIndex& out)noexcept{
        using namespace native_pass_api;using R=native_course_api::Refusal;
        out=None;const auto& publication=pin.publication;
        if(!j_||j_->sealed_||!publication||
                (pin.kind==OwnerKind::Geometry&&!publication->source)||pin.endpoint!=j_->endpoint_)return R::StaleOwner;
        const auto id=publication->registration.owner;
        if(!id.device_namespace||!id.generation||id.slot==None)return R::StaleOwner;
        for(std::uint32_t k=0;k<j_->owners_.size();++k){const auto& existing=j_->owners_[k];
            const auto& p=existing.publication;
            if(same_owner(p->registration.owner,id)){
                if(p.get()!=publication.get()||existing.endpoint!=pin.endpoint||existing.kind!=pin.kind)return R::StaleOwner;
                out=k;return R::None;}
            if(p->registration.owner.device_namespace!=id.device_namespace)return R::StaleOwner;
        }
        if(!fits(j_->owners_.size(),1,j_->limits_.owners))return R::Capacity;
        out=static_cast<std::uint32_t>(j_->owners_.size());j_->owners_.push_back(pin);return R::None;
    }
    native_course_api::Refusal texture_bindings(const native_pass_api::TextureBinding* source,
            std::uint32_t count,native_pass_api::Span& out)noexcept{
        using namespace native_pass_api;using R=native_course_api::Refusal;out={};
        if(!j_||j_->sealed_||(count&&!source))return R::UnsupportedResources;
        if(!fits(0u,count,j_->limits_.texture_bindings))return R::Capacity;
        if(!++j_->binding_key_stamp_){for(auto& slot:j_->binding_keys_)slot.stamp=0;j_->binding_key_stamp_=1u;}
        std::uint64_t hash=0xcbf29ce484222325ull;word(hash,count);
        for(std::uint32_t k=0;k<count;++k){const auto& b=source[k];
            if(b.owner>=j_->owners_.size()||b.slot>=j_->owners_[b.owner].publication->textures.size())return R::StaleOwner;
            word(hash,b.owner);word(hash,b.slot);word(hash,b.handle);
            std::uint64_t pair_hash=0xcbf29ce484222325ull;word(pair_hash,b.owner);word(pair_hash,b.slot);
            const auto mask=j_->binding_keys_.size()-1u;auto index=std::size_t(pair_hash)&mask;
            for(;;index=(index+1u)&mask){auto& slot=j_->binding_keys_[index];
                if(slot.stamp!=j_->binding_key_stamp_){slot={b.owner,b.slot,b.handle,j_->binding_key_stamp_};break;}
                if(slot.owner==b.owner&&slot.slot==b.slot){if(slot.handle!=b.handle)return R::UnsupportedResources;break;}}
        }
        if(!count)return R::None;
        const auto existing=find_span(j_->binding_index_,j_->index_stamp_,hash,count,[&](std::uint32_t first){
            for(std::uint32_t k=0;k<count;++k){const auto& a=j_->bindings_[first+k];const auto& b=source[k];
                if(a.owner!=b.owner||a.slot!=b.slot||a.handle!=b.handle)return false;}return true;});
        if(existing.first!=None){out=existing;return R::None;}
        if(!fits(j_->bindings_.size(),count,j_->limits_.texture_bindings))return R::Capacity;
        out={static_cast<std::uint32_t>(j_->bindings_.size()),count};
        j_->bindings_.insert(j_->bindings_.end(),source,source+count);
        insert_span(j_->binding_index_,j_->index_stamp_,hash,out);return R::None;
    }
    native_course_api::Refusal append(const native_pass_api::Item& source,
            const native_course_api::SceneMatrix* palette,std::uint32_t palette_count,
            const native_pass_api::ColourRow* rows,std::uint32_t row_count)noexcept{
        using namespace native_pass_api;using R=native_course_api::Refusal;
        if(!j_||j_->sealed_||source.owner>=j_->owners_.size())return R::StaleOwner;
        if(j_->owners_[source.owner].kind!=OwnerKind::Geometry)return R::UnsupportedResources;
        if(source.texture_bindings.first>j_->bindings_.size()||
           source.texture_bindings.count>j_->bindings_.size()-source.texture_bindings.first)return R::UnsupportedResources;
        if((palette_count&&!palette)||(row_count&&!rows)||
                (source.instance.override_count&&!source.instance.overrides))return R::UnsupportedResources;
        // Count >4 aliases source transform fields. It is never silently clamped.
        if(palette_count>4u)return R::UnsupportedProgram;
        const auto additional=palette_count?palette_count-1u:0u;
        if(source.additional_matrix_write_mask&~((1u<<additional)-1u))return R::UnsupportedProgram;
        if(palette_count&&std::memcmp(palette->data(),source.instance.world.data(),64u))return R::UnsupportedProgram;
        Span colour_span{static_cast<std::uint32_t>(j_->colours_.size()),row_count};
        bool shared_rows=!row_count;
        std::uint64_t colour_hash=0xcbf29ce484222325ull;word(colour_hash,row_count);
        for(std::uint32_t k=0;k<row_count;++k){const auto& row=rows[k];
            if(row.owner!=source.owner||row.object!=source.instance.object)return R::UnsupportedResources;
            word(colour_hash,row.owner);word(colour_hash,row.object);word(colour_hash,row.colour_index);
            for(auto value:row.effective_source_words)word(colour_hash,value);}
        // A q.undo row belongs to owner/object/colour index, not to each mesh.
        // Reuse exact existing source rows without charging changed alpha as a
        // new semantic cache identity. No source fields are normalized.
        if(row_count){const auto existing=find_span(j_->colour_index_,j_->index_stamp_,colour_hash,row_count,[&](std::uint32_t first){
            for(std::uint32_t k=0;k<row_count;++k){const auto& a=j_->colours_[first+k];const auto& b=rows[k];
                if(a.owner!=b.owner||a.object!=b.object||a.colour_index!=b.colour_index||a.effective_source_words!=b.effective_source_words)return false;}return true;});
            if(existing.first!=None){colour_span=existing;shared_rows=true;}}
        if(!fits(j_->items_.size(),1,j_->limits_.items)||
           !fits(j_->overrides_.size(),source.instance.override_count,j_->limits_.texture_overrides)||
           !fits(j_->matrices_.size(),palette_count,j_->limits_.matrices)||
           !fits(j_->palettes_.size(),palette_count?1u:0u,j_->limits_.palettes)||
           !fits(j_->colours_.size(),shared_rows?0u:row_count,j_->limits_.colour_rows))return R::Capacity;
        Item item=source;item.instance.overrides=nullptr;item.palette=None;
        item.colour_rows=colour_span;
        const Span over{static_cast<std::uint32_t>(j_->overrides_.size()),source.instance.override_count};
        // Capacity was reserved in one fallible step; these trivial inserts cannot
        // allocate or throw. The external ranges must not alias this journal.
        if(over.count)j_->overrides_.insert(j_->overrides_.end(),source.instance.overrides,source.instance.overrides+over.count);
        if(!shared_rows){j_->colours_.insert(j_->colours_.end(),rows,rows+row_count);
            insert_span(j_->colour_index_,j_->index_stamp_,colour_hash,colour_span);}
        if(palette_count){item.palette=static_cast<std::uint32_t>(j_->palettes_.size());
            j_->palettes_.push_back({{static_cast<std::uint32_t>(j_->matrices_.size()),palette_count},PaletteBinding::RetailWorldThenAdditional});
            j_->matrices_.insert(j_->matrices_.end(),palette,palette+palette_count);}
        j_->items_.push_back(item);j_->overrides_of_.push_back(over);return R::None;
    }
    native_course_api::Refusal seal()noexcept{
        using namespace native_pass_api;using R=native_course_api::Refusal;
        if(!j_||j_->sealed_)return R::UnsupportedPass;
        if(j_->begin_.raster.pass>1u||!j_->begin_.raster.history_scope)return R::UnsupportedPass;
        for(const auto& over:j_->overrides_){
            if(over.stage>=3u)return R::UnsupportedResources;
            if(over.texture.slot==None)continue;
            bool found=false;for(const auto& p:j_->owners_)
                if(same_owner(p.publication->registration.owner,over.texture.owner)&&over.texture.slot<p.publication->textures.size()){found=true;break;}
            if(!found)return R::StaleOwner;
        }
        j_->bind();j_->sealed_=true;
        for(const auto& slot:pool_)if(slot.get()==j_){sealed_token_=slot;break;}
        j_=nullptr;return R::None;
    }
    std::shared_ptr<const PcNativePassJournal> journal()const noexcept{return sealed_token_;}
};

namespace native_pass_detail {
// Internal backend access, not an ownership-bearing view or a public subset API.
// Any references are valid ONLY while the complete sealed journal remains alive.
struct Access {
    static const auto& begin(const PcNativePassJournal& j)noexcept{return j.begin_;}
    static const auto& owners(const PcNativePassJournal& j)noexcept{return j.owners_;}
    static const auto& items(const PcNativePassJournal& j)noexcept{return j.items_;}
    static const auto& matrices(const PcNativePassJournal& j)noexcept{return j.matrices_;}
    static const auto& palettes(const PcNativePassJournal& j)noexcept{return j.palettes_;}
    static const auto& colours(const PcNativePassJournal& j)noexcept{return j.colours_;}
    static const auto& bindings(const PcNativePassJournal& j)noexcept{return j.bindings_;}
    static auto endpoint(const PcNativePassJournal& j)noexcept{return j.endpoint_;}
};
}
}
