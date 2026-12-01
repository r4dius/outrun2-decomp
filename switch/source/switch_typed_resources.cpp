// Switch typed renderer resources: see switch_typed_resources.hpp.
#include "render/typed_program_key.hpp"
#include "switch_typed_resources.hpp"
#include "render/typed_effect_generic.hpp"
#include "render/typed_policy.hpp"
#include "switch_typed_frame.hpp"
#ifdef __SWITCH__
#include "switch_texture_format.hpp"
#include "render/texture_decode.hpp"
#include "system/dev_hooks.hpp"
#include "runtime/frame_profile.hpp"   // hitch keys ev3040:N (typed resource creation in the frame)
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <thread>
#include <limits>

namespace outrun::switch_runtime {
namespace {
// Upload staging: fixed 1 MB chunks recycled after their copies (SwitchTypedResources::StagingBlock).
constexpr std::uint32_t StagingChunkBytes=1u<<20,StagingSpares=8u,LargeSpareBytes=24u<<20;
// The game thread (SwitchTypedResources::initialize's caller): background preparation jobs create resources too, and
// the hitch frame is the game thread's alone.
std::thread::id g_resources_game_thread;
std::uint32_t align(std::uint32_t v,std::uint32_t a){return (v+a-1u)&~(a-1u);}
// Handle generations are unique across renderer instances, so a handle from a released bank or an older renderer
// never resolves to a newer resource.
std::atomic<std::uint32_t> g_generation{0};
std::uint32_t next_generation(){std::uint32_t g;do g=g_generation.fetch_add(1u,std::memory_order_relaxed)+1u;while(!g);return g;}

bool location_of(const typed::VertexElement& e,unsigned& location){
    using S=typed::VertexSemantic;
    switch(e.semantic){
    case S::Position:case S::ScreenPosition:if(e.semantic_index>1u)return false;location=e.semantic_index?LocPosition1:LocPosition;return true;
    case S::Normal:if(e.semantic_index>1u)return false;location=e.semantic_index?LocNormal1:LocNormal;return true;
    case S::Colour:if(e.semantic_index>1u)return false;location=LocColour0+e.semantic_index;return true;
    case S::TexCoord:if(e.semantic_index>7u)return false;location=e.semantic_index<4u?LocTexCoord0+e.semantic_index:LocTexCoord4+e.semantic_index-4u;return true;
    case S::BlendWeights:if(e.semantic_index)return false;location=LocBlendWeights;return true;
    case S::BlendIndices:if(e.semantic_index)return false;location=LocBlendIndices;return true;
    case S::Tangent:if(e.semantic_index)return false;location=LocTangent;return true;
    case S::PointSize:if(e.semantic_index)return false;location=LocPointSize;return true;
    }
    return false;
}
bool attribute_format(const typed::VertexElement& e,DkVtxAttribState& a){
    using C=typed::VertexComponent;
    switch(e.component){
    case C::Float:
        switch(e.components){case 1:a.size=DkVtxAttribSize_1x32;break;case 2:a.size=DkVtxAttribSize_2x32;break;
            case 3:a.size=DkVtxAttribSize_3x32;break;case 4:a.size=DkVtxAttribSize_4x32;break;default:return false;}
        a.type=DkVtxAttribType_Float;return true;
    case C::ColourBgra8:if(e.components!=4u)return false;a.size=DkVtxAttribSize_4x8;a.type=DkVtxAttribType_Unorm;a.isBgra=1;return true;
    case C::UnsignedByte4:if(e.components!=4u)return false;a.size=DkVtxAttribSize_4x8;a.type=DkVtxAttribType_Uscaled;return true;
    case C::NormalizedShort:
        if(e.components==2u)a.size=DkVtxAttribSize_2x16;else if(e.components==4u)a.size=DkVtxAttribSize_4x16;else return false;
        a.type=DkVtxAttribType_Snorm;return true;
    }
    return false;
}
bool image_format(typed::TextureFormat f,DkImageFormat& out,std::uint32_t& block,std::uint32_t& block_bytes){
    using F=typed::TextureFormat;block=1u;
    switch(f){
    case F::Rgba8:out=DkImageFormat_RGBA8_Unorm;block_bytes=4u;return true;
    case F::Bgra8:out=DkImageFormat_BGRA8_Unorm;block_bytes=4u;return true;
    case F::R8:out=DkImageFormat_R8_Unorm;block_bytes=1u;return true;
    case F::Rg8:out=DkImageFormat_RG8_Unorm;block_bytes=2u;return true;
    case F::Bc1:out=DkImageFormat_RGBA_BC1;block=4u;block_bytes=8u;return true;
    case F::Bc2:out=DkImageFormat_RGBA_BC2;block=4u;block_bytes=16u;return true;
    case F::Bc3:out=DkImageFormat_RGBA_BC3;block=4u;block_bytes=16u;return true;
    case F::Bc4:out=DkImageFormat_R_BC4_Unorm;block=4u;block_bytes=8u;return true;
    case F::Bc5:out=DkImageFormat_RG_BC5_Unorm;block=4u;block_bytes=16u;return true;
    case F::Bc7:out=DkImageFormat_RGBA_BC7_Unorm;block=4u;block_bytes=16u;return true;
    case F::Rgba16Float:out=DkImageFormat_RGBA16_Float;block_bytes=8u;return true;
    case F::Depth24Stencil8:out=DkImageFormat_Z24S8;block_bytes=4u;return true;
    case F::Depth32Float:out=DkImageFormat_ZF32;block_bytes=4u;return true;
    }
    return false;
}
bool depth_format(typed::TextureFormat f){return f==typed::TextureFormat::Depth24Stencil8||f==typed::TextureFormat::Depth32Float;}
DkCompareOp compare(typed::Compare c){return DkCompareOp(unsigned(c)+1u);}
DkStencilOp stencil(typed::StencilOperation o){return DkStencilOp(unsigned(o)+1u);}
DkBlendFactor blend_factor(typed::BlendFactor f){
    using B=typed::BlendFactor;
    switch(f){
    case B::Zero:return DkBlendFactor_Zero;case B::One:return DkBlendFactor_One;
    case B::SourceColour:return DkBlendFactor_SrcColor;case B::InverseSourceColour:return DkBlendFactor_InvSrcColor;
    case B::SourceAlpha:return DkBlendFactor_SrcAlpha;case B::InverseSourceAlpha:return DkBlendFactor_InvSrcAlpha;
    case B::DestinationAlpha:return DkBlendFactor_DstAlpha;case B::InverseDestinationAlpha:return DkBlendFactor_InvDstAlpha;
    case B::DestinationColour:return DkBlendFactor_DstColor;case B::InverseDestinationColour:return DkBlendFactor_InvDstColor;
    case B::SourceAlphaSaturate:return DkBlendFactor_SrcAlphaSaturate;
    case B::Constant:return DkBlendFactor_ConstColor;case B::InverseConstant:return DkBlendFactor_InvConstColor;
    }
    return DkBlendFactor_One;
}
DkBlendOp blend_op(typed::BlendOperation o){return DkBlendOp(unsigned(o)+1u);}
DkWrapMode wrap(typed::Address a){
    using A=typed::Address;
    switch(a){case A::Repeat:return DkWrapMode_Repeat;case A::Mirror:return DkWrapMode_MirroredRepeat;
        case A::ClampEdge:return DkWrapMode_ClampToEdge;case A::ClampBorder:return DkWrapMode_ClampToBorder;
        case A::MirrorOnce:return DkWrapMode_MirrorClampToEdge;}
    return DkWrapMode_Repeat;
}
}

// The native program of a material: what its retail programs computed, named by the material's authored function
// (MaterialDesc::model_function) and its program kind (the constant family). Everything else (colours, layers, alpha
// test, fog, stage kinds) is material/pass data read by the program. FNV-1a over a canonical byte image, the same in
// tools/generate_switch_typed_shaders.py (program_key), which refuses colliding keys.
std::uint32_t typed_program_key(const typed::MaterialDesc& d){
    return typed::authored_program_key(d);
}
// The program variant of a material: its alpha test (off: the program has no discard, so the GPU tests depth before
// shading) and its cube-map stages (one fetch per stage). Mirrored in tools/generate_switch_typed_shaders.py.
std::uint32_t typed_program_variant_key(std::uint32_t base,bool alpha_test,unsigned cube_mask){
    return typed::authored_program_variant_key(base,alpha_test,cube_mask);
}

bool typed_vertex_input(const typed::VertexLayout& layout,TypedVertexInput& out,std::string& error){
    out={};
    for(auto& a:out.attributes){a={};a.isFixed=1;a.size=DkVtxAttribSize_1x32;a.type=DkVtxAttribType_Float;}
    if(layout.count>layout.elements.size()){error="vertex layout: element count";return false;}
    for(unsigned k=0;k<layout.count;++k){
        const auto& e=layout.elements[k];unsigned location=0;
        if(!location_of(e,location)){error="vertex layout: semantic "+std::to_string(unsigned(e.semantic))+" index "+std::to_string(e.semantic_index);return false;}
        if(out.present&(1u<<location)){error="vertex layout: semantic twice";return false;}
        if(e.stream>=out.buffers.size()||e.offset>=(1u<<14)){error="vertex layout: stream or offset";return false;}
        DkVtxAttribState a{};a.bufferId=e.stream;a.offset=e.offset;
        if(!attribute_format(e,a)){error="vertex layout: component "+std::to_string(unsigned(e.component))+"x"+std::to_string(e.components);return false;}
        out.attributes[location]=a;out.present|=1u<<location;
        out.streams=std::max<std::uint8_t>(out.streams,std::uint8_t(e.stream+1u));
    }
    if(!(out.present&(1u<<LocPosition))){error="vertex layout: no position";return false;}
    for(unsigned s=0;s<out.streams;++s){
        if(!layout.strides[s]){error="vertex layout: zero stride";return false;}
        out.buffers[s].stride=layout.strides[s];out.buffers[s].divisor=0;
    }
    return true;
}

// Intern the compiled input, including absent attributes and stream divisors. Comparing the SDK fields
// avoids relying on reserved bits in the SDK's bitfield representation.
static std::uint32_t mesh_input_state_id(std::vector<TypedVertexInput>& states,const TypedVertexInput& input){
    for(std::size_t index=0;index<states.size();++index){
        const auto& previous=states[index];
        if(previous.streams!=input.streams)continue;
        const bool buffers_match=std::equal(input.buffers.begin(),input.buffers.begin()+input.streams,
            previous.buffers.begin(),[](const DkVtxBufferState& a,const DkVtxBufferState& b){
                return a.stride==b.stride&&a.divisor==b.divisor;
            });
        if(!buffers_match)continue;
        const bool attributes_match=std::equal(input.attributes.begin(),input.attributes.end(),
            previous.attributes.begin(),[](const DkVtxAttribState& a,const DkVtxAttribState& b){
                return a.bufferId==b.bufferId&&a.isFixed==b.isFixed&&a.offset==b.offset&&
                       a.size==b.size&&a.type==b.type&&a.isBgra==b.isBgra;
            });
        if(attributes_match)return std::uint32_t(index+1u);
    }
    states.push_back(input);
    return std::uint32_t(states.size());
}

// ---- shared state: memory pools and descriptor slots ------------------------------------------------------------
struct SwitchTypedResources::State {
    class Pool {
    public:
        void init(DkDevice device,std::uint32_t flags,std::uint32_t block_size){device_=device;flags_=flags;block_size_=block_size;}
        bool take(std::uint32_t size,std::uint32_t alignment,Span& out){
            size=align(std::max(size,1u),alignment);
            platform::GpuFreeRanges::Range r{};
            if(!free_.take(size,alignment,r)){
                used_=align(used_,alignment);
                if(blocks_.empty()||used_+size>sizes_.back()){
                    const auto bytes=std::max(block_size_,align(size,DK_MEMBLOCK_ALIGNMENT));
                    DkMemBlockMaker m;dkMemBlockMakerDefaults(&m,device_,bytes);m.flags=flags_;
                    const auto t0=armGetSystemTick();
                    auto b=dkMemBlockCreate(&m);if(!b)return false;
                    blocks_.push_back(b);sizes_.push_back(bytes);used_=0;
#if OR2_GAMEPLAY_DIAGNOSTICS
                    // A pool block made during play (development): what it cost the thread that needed it.
                    std::fprintf(stderr,"[typed pool] new %s block %u MB in %.2f ms (%zu blocks)\n",(flags_&DkMemBlockFlags_Image)?"image":"buffer",
                        bytes>>20,double(armTicksToNs(armGetSystemTick()-t0))/1e6,blocks_.size());
#endif
                }
                r={std::uint32_t(blocks_.size()-1u),used_,size};used_+=size;
            }
            out.block=r.block;out.offset=r.offset;out.size=r.size;
            out.gpu=dkMemBlockGetGpuAddr(blocks_[r.block])+r.offset;
            out.cpu=(flags_&DkMemBlockFlags_Image)?nullptr:static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(blocks_[r.block]))+r.offset;
            bytes_+=r.size;return true;
        }
        void give(const Span& s){if(s.block==~0u)return;free_.give({s.block,s.offset,s.size});bytes_-=s.size;}
        // Blocks made now (at initialisation) instead of in a race frame: a new 32 MB image block costs ~10 ms on
        // the console (the compatibility device reserved its own the same way). They enter as free ranges.
        void reserve(unsigned count){
            for(unsigned k=0;k<count;++k){
                DkMemBlockMaker m;dkMemBlockMakerDefaults(&m,device_,block_size_);m.flags=flags_;
                auto b=dkMemBlockCreate(&m);if(!b)return;
                blocks_.push_back(b);sizes_.push_back(block_size_);
                free_.give({std::uint32_t(blocks_.size()-1u),0u,block_size_});
                used_=block_size_;   // the cursor never carves a reserved block: it is all free ranges
            }
        }
        void destroy(){for(auto b:blocks_)dkMemBlockDestroy(b);blocks_.clear();sizes_.clear();free_=platform::GpuFreeRanges{};used_=0;bytes_=0;}
        DkMemBlock block(std::uint32_t index)const{return blocks_[index];}
        std::uint64_t bytes()const noexcept{return bytes_;}
    private:
        DkDevice device_{};std::uint32_t flags_{},block_size_{},used_{};
        std::vector<DkMemBlock> blocks_;std::vector<std::uint32_t> sizes_;
        platform::GpuFreeRanges free_;std::uint64_t bytes_{};
    };
    std::mutex mutex;
    DkDevice device{};
    Pool buffers,images;
    DkMemBlock descriptors{};
    std::vector<std::uint32_t> free_images;std::uint32_t next_image{};
    std::vector<DkMemBlock> spare_staging;   // StagingChunkBytes blocks whose uploads completed (reused, never per texture)
    // Larger staging blocks (whole MB, for one big texture each) kept after their upload: a block made per big texture
    // cost ~1 ms per MB on the game thread (race-3 slow-create log). Reused by exact size, at most LargeSpareBytes in all.
    std::vector<std::pair<DkMemBlock,std::uint32_t>> spare_large;std::uint32_t spare_large_bytes{};
    std::atomic<bool> descriptors_dirty{false};
    bool alive{true};
    void give(const Span& span,bool image){std::lock_guard lock(mutex);if(alive)(image?images:buffers).give(span);}
    void give_image(std::uint32_t descriptor){std::lock_guard lock(mutex);if(alive&&descriptor!=~0u)free_images.push_back(descriptor);}
};
DkGpuAddr SwitchTypedResources::image_descriptors()const noexcept{return dkMemBlockGetGpuAddr(state_->descriptors);}
DkGpuAddr SwitchTypedResources::sampler_descriptors()const noexcept{return dkMemBlockGetGpuAddr(state_->descriptors)+MaxImages*sizeof(DkImageDescriptor);}
bool SwitchTypedResources::take_descriptors_dirty()noexcept{return state_&&state_->descriptors_dirty.exchange(false,std::memory_order_acq_rel);}

bool SwitchTypedResources::initialize(DkDevice device,std::string& error){
    g_resources_game_thread=std::this_thread::get_id();
    state_=std::make_shared<State>();state_->device=device;
    state_->buffers.init(device,DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached,16u<<20);
    state_->images.init(device,DkMemBlockFlags_GpuCached|DkMemBlockFlags_Image,32u<<20);
    // Pool blocks made now: one made in a race cost the game thread ~4-8 ms (race-3 4473: a 350 KB texture took 8.5 ms).
    // OR2_TYPED_POOL_RESERVE_REFERENCE: the previous 2 image / 1 buffer blocks.
    if(OR2_ENV_ON("OR2_TYPED_POOL_RESERVE_REFERENCE")){state_->images.reserve(2u);state_->buffers.reserve(1u);}
    else{state_->images.reserve(4u);state_->buffers.reserve(2u);}
    for(unsigned k=0;k<4u;++k){   // upload staging chunks made now, not when a race section's textures arrive
        DkMemBlockMaker sm;dkMemBlockMakerDefaults(&sm,device,StagingChunkBytes);sm.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
        if(auto b=dkMemBlockCreate(&sm))state_->spare_staging.push_back(b);
    }
    // Large staging made now too (race-3: 1-2 MB textures, one of 5.6 MB): 2x2 MB and one 6 MB.
    if(!OR2_ENV_ON("OR2_TYPED_LARGE_STAGING_REFERENCE"))for(const std::uint32_t mb:{2u,2u,6u}){
        DkMemBlockMaker sm;dkMemBlockMakerDefaults(&sm,device,mb<<20);sm.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
        if(auto b=dkMemBlockCreate(&sm)){state_->spare_large.push_back({b,mb<<20});state_->spare_large_bytes+=mb<<20;}
    }
    DkMemBlockMaker m;dkMemBlockMakerDefaults(&m,device,align(MaxImages*sizeof(DkImageDescriptor)+MaxSamplers*sizeof(DkSamplerDescriptor),DK_MEMBLOCK_ALIGNMENT));
    m.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
    state_->descriptors=dkMemBlockCreate(&m);
    if(!state_->descriptors){error="typed renderer descriptor memory";state_.reset();return false;}
    std::memset(dkMemBlockGetCpuAddr(state_->descriptors),0,dkMemBlockGetSize(state_->descriptors));
    {auto back=std::make_shared<Target>();back->back_buffer=true;back->desc.has_depth=true;
     std::lock_guard lock(mutex_);back_buffer_=insert<typed::TargetTag>(targets_,std::move(back));}
    // Unbound stages read opaque black (as the compatibility device's solid images): two permanent textures.
    for(const bool cube:{false,true}){
        static const std::uint8_t black[4]{0,0,0,255};
        typed::TextureLevel levels[6];
        for(unsigned f=0;f<6u;++f)levels[f]={{black,4u},1u,1u,4u,0u,f};
        typed::TextureDesc d;d.format=typed::TextureFormat::Rgba8;d.width=d.height=d.levels=1u;d.faces=cube?6u:1u;d.data={levels,cube?6u:1u};
        const auto h=create_texture(d);const auto record=texture(h);
        if(!record){error="typed renderer dummy textures";return false;}
        (cube?dummy_cube_:dummy_2d_)=record->descriptor;
    }
    return true;
}
void SwitchTypedResources::shutdown(){
    programs_=nullptr;
    if(!state_)return;
    {std::lock_guard lock(mutex_);meshes_={};textures_={};materials_={};targets_={};samplers_.clear();
     deferred_meshes_.clear();deferred_textures_.clear();deferred_materials_.clear();
     mesh_input_states_.clear();
     pending_staging_.reset();uploads_.clear();uploads_pending_.store(false);
     if(OR2_ENV_ON("OR2_TYPED_SWITCH_UPLOAD_STAGING_CENSUS"))std::fprintf(stderr,
         "[typed upload staging] textures=%llu blocks=%llu slice-bytes=%llu block-bytes=%llu\n",
         static_cast<unsigned long long>(staging_stats_.textures),static_cast<unsigned long long>(staging_stats_.blocks),
         static_cast<unsigned long long>(staging_stats_.slice_bytes),static_cast<unsigned long long>(staging_stats_.block_bytes));
     staging_stats_={};}
    std::lock_guard lock(state_->mutex);
    state_->alive=false;   // records still referenced elsewhere free nothing from now on
    state_->buffers.destroy();state_->images.destroy();
    for(auto b:state_->spare_staging)dkMemBlockDestroy(b);
    state_->spare_staging.clear();
    for(auto& b:state_->spare_large)dkMemBlockDestroy(b.first);
    state_->spare_large.clear();state_->spare_large_bytes=0;
    if(state_->descriptors)dkMemBlockDestroy(state_->descriptors);
    state_->descriptors=nullptr;
}
void SwitchTypedResources::fail(std::string message){
    ++failures_;
    if(failures_<=16u)std::fprintf(stderr,"[typed renderer] %s\n",message.c_str());
    error_=std::move(message);
}
std::string SwitchTypedResources::last_error()const{std::lock_guard lock(mutex_);return error_;}
SwitchTypedResources::Counts SwitchTypedResources::counts()const{
    Counts c;{std::lock_guard lock(mutex_);c.meshes=meshes_.live;c.textures=textures_.live;c.materials=materials_.live;c.targets=targets_.live;c.failures=failures_;}
    if(state_){std::lock_guard lock(state_->mutex);c.buffer_bytes=state_->buffers.bytes();c.image_bytes=state_->images.bytes();}
    return c;
}

// ---- handle tables --------------------------------------------------------------------------------------------------
template<class Tag,class R>typed::Handle<Tag> SwitchTypedResources::insert(Table<R>& t,std::shared_ptr<R> record){
    std::uint32_t slot;
    if(!t.free.empty()){slot=t.free.back();t.free.pop_back();}else{slot=std::uint32_t(t.entries.size());t.entries.emplace_back();}
    auto& e=t.entries[slot];e.record=std::move(record);e.generation=next_generation();++t.live;
    return {slot,e.generation};
}
template<class Tag,class R>std::shared_ptr<const R> SwitchTypedResources::find(const Table<R>& t,typed::Handle<Tag> h)const{
    if(!h.valid()||h.slot>=t.entries.size())return nullptr;
    const auto& e=t.entries[h.slot];
    return e.generation==h.generation?e.record:nullptr;
}
template<class Tag,class R>void SwitchTypedResources::erase(Table<R>& t,typed::Handle<Tag> h){
    if(!h.valid()||h.slot>=t.entries.size())return;
    auto& e=t.entries[h.slot];if(e.generation!=h.generation||!e.record)return;
    e.record.reset();e.generation=0;t.free.push_back(h.slot);--t.live;
}
std::shared_ptr<const SwitchTypedResources::Mesh> SwitchTypedResources::mesh(typed::MeshHandle h)const{std::lock_guard lock(mutex_);return find(meshes_,h);}
std::shared_ptr<const SwitchTypedResources::Texture> SwitchTypedResources::texture(typed::TextureHandle h)const{std::lock_guard lock(mutex_);return find(textures_,h);}
typed::TextureHandle SwitchTypedResources::retain_texture(std::shared_ptr<const Texture> record){
    if(!record)return {};
    std::lock_guard lock(mutex_);
    return insert<typed::TextureTag>(textures_,std::const_pointer_cast<Texture>(record));
}
std::shared_ptr<const SwitchTypedResources::Material> SwitchTypedResources::material(typed::MaterialHandle h)const{std::lock_guard lock(mutex_);return find(materials_,h);}
bool SwitchTypedResources::material_reads_texture_coordinates(typed::MaterialHandle handle)const{
    if(!programs_)return true;
    const auto record=material(handle);
    if(!record||!programs_->find(record->program_key))return true;
    for(unsigned cube=0;cube<16u;++cube)for(bool alpha:{false,true}){
        const auto* variant=programs_->find(typed_program_variant_key(record->base_key,alpha,cube));
        constexpr unsigned texture_coordinates=1u<<6;
        if(variant&&((variant->vertex_uniforms|variant->fragment_uniforms|variant->sample_uniforms)&texture_coordinates))return true;
    }
    return false;
}
std::shared_ptr<const SwitchTypedResources::Target> SwitchTypedResources::target(typed::TargetHandle h)const{std::lock_guard lock(mutex_);return find(targets_,h);}
void SwitchTypedResources::release(typed::MeshHandle h){std::lock_guard lock(mutex_);if(defer_release_)deferred_meshes_.push_back(h);else erase(meshes_,h);}
void SwitchTypedResources::release(typed::TextureHandle h){std::lock_guard lock(mutex_);if(defer_release_)deferred_textures_.push_back(h);else erase(textures_,h);}
void SwitchTypedResources::release(typed::MaterialHandle h){std::lock_guard lock(mutex_);if(defer_release_)deferred_materials_.push_back(h);else erase(materials_,h);}
void SwitchTypedResources::set_deferred_release(bool on){
    if(!on)apply_deferred_releases();
    std::lock_guard lock(mutex_);defer_release_=on;
}
void SwitchTypedResources::apply_deferred_releases(){
    std::lock_guard lock(mutex_);
    for(const auto h:deferred_meshes_)erase(meshes_,h);
    for(const auto h:deferred_textures_)erase(textures_,h);
    for(const auto h:deferred_materials_)erase(materials_,h);
    deferred_meshes_.clear();deferred_textures_.clear();deferred_materials_.clear();
}
void SwitchTypedResources::release(typed::TargetHandle h){std::lock_guard lock(mutex_);erase(targets_,h);}

// ---- meshes: unified memory, written once here -------------------------------------------------------------------
namespace {
// Stutter attribution (hitch log, development): typed resource creation inside a frame, ev3040:1 mesh, :2 texture,
// :3 material. Producer thread only (the hitch frame is the game thread's).
struct CreateLap {
    std::uint32_t kind;std::uint64_t t0{OR2_PROFILE_TICK()};
    ~CreateLap(){
        if(!runtime::frame_profile_hitches()||std::this_thread::get_id()!=g_resources_game_thread)return;
        const auto ticks=OR2_PROFILE_TICK()-t0;
        runtime::hitch_frame().add(runtime::profile_key(runtime::ProfileEvent,3040u,kind),ticks);
#if OR2_GAMEPLAY_DIAGNOSTICS
        // One creation over 1 ms on the game thread: what it was (development, first 64).
        static unsigned told=0;
        const double ms=double(armTicksToNs(ticks))/1e6;
        if(ms>1.0&&told<64u){++told;std::fprintf(stderr,"[typed create] slow %s %.2f ms (%u)\n",kind==1u?"mesh":kind==2u?"texture":"material",ms,detail);}
#endif
    }
    std::uint32_t detail{};   // bytes or size, set by the caller
};
}
typed::MeshHandle SwitchTypedResources::create_mesh(const typed::MeshDesc& d){
    CreateLap lap{1u};
    std::string error;TypedVertexInput input;
    if(!state_){std::lock_guard lock(mutex_);fail("mesh: renderer not initialised");return {};}
    if(!typed_vertex_input(d.layout,input,error)){std::lock_guard lock(mutex_);fail("mesh: "+error);return {};}
    const auto frames=d.vertex_frames.size;
    if(!frames||frames>4u||!d.vertex_frames.data){std::lock_guard lock(mutex_);fail("mesh: frame count "+std::to_string(frames));return {};}
    const auto bytes=d.vertex_frames.data[0].size;
    for(std::size_t f=0;f<frames;++f)if(!d.vertex_frames.data[f].data||d.vertex_frames.data[f].size!=bytes||!bytes){
        std::lock_guard lock(mutex_);fail("mesh: frame sizes differ");return {};}
    // Stream 0 is frame k, stream 1 (when declared) the paired record: frame k+1 or a morph target's frame 0, both full
    // interleaved frame records of the same size.
    if(input.streams>2u){std::lock_guard lock(mutex_);fail("mesh: "+std::to_string(input.streams)+" streams");return {};}
    if((d.indices.size&1u)||(d.indices.size&&!d.indices.data)){std::lock_guard lock(mutex_);fail("mesh: 16-bit index bytes");return {};}
    auto state=state_;
    auto* raw=new Mesh;
    std::shared_ptr<Mesh> record(raw,[state](Mesh* m){
        for(const auto& s:m->frames){state->give(s,false);}
        state->give(m->indices,false);delete m;});
    record->input=input;record->layout=d.layout;record->frame_count=std::uint32_t(frames);record->frame_bytes=std::uint32_t(bytes);
    bool memory=true;
    {
        // Lock order everywhere: mutex_ before state->mutex. Failures are reported after this scope.
        std::lock_guard lock(state->mutex);
        for(std::size_t f=0;f<frames&&memory;++f)if(!state->buffers.take(std::uint32_t(bytes),256u,record->frames[f])){record->frames[f]={};memory=false;}
        if(memory&&d.indices.size&&!state->buffers.take(std::uint32_t(d.indices.size),256u,record->indices)){record->indices={};memory=false;}
    }
    if(!memory){record.reset();std::lock_guard lock(mutex_);fail("mesh: buffer memory");return {};}
    // Fresh or fence-retired memory: the GPU reads it only from later frames, after their L2 invalidation.
    for(std::size_t f=0;f<frames;++f)std::memcpy(record->frames[f].cpu,d.vertex_frames.data[f].data,bytes);
    if(d.indices.size)std::memcpy(record->indices.cpu,d.indices.data,d.indices.size);
    state->descriptors_dirty.store(true,std::memory_order_release);   // CPU-written GPU memory: the next pass invalidates L2
    record->index_count=std::uint32_t(d.indices.size/2u);lap.detail=std::uint32_t(bytes*frames+d.indices.size);
    std::lock_guard lock(mutex_);
    if(typed::native_renderer_required&&!OR2_ENV_ON("OR2_TYPED_SWITCH_VERTEX_INPUT_REFERENCE"))
        record->input_state_id=mesh_input_state_id(mesh_input_states_,input);
    return insert<typed::MeshTag>(meshes_,std::move(record));
}

// ---- textures and targets -----------------------------------------------------------------------------------------
std::shared_ptr<SwitchTypedResources::Texture> SwitchTypedResources::make_image(DkImageType type,DkImageFormat format,std::uint32_t w,std::uint32_t h,
                                                                                 std::uint32_t layers,std::uint32_t levels,std::uint32_t flags){
    auto state=state_;
    DkImageLayoutMaker lm;dkImageLayoutMakerDefaults(&lm,state->device);
    lm.type=type;lm.format=format;lm.flags=flags;lm.dimensions[0]=w;lm.dimensions[1]=h;lm.dimensions[2]=layers;lm.mipLevels=levels;
    // Pitch linear images are only the RGBA8 ones create_texture asks for (4 bytes a texel).
    if(flags&DkImageFlags_PitchLinear)lm.pitchStride=(w*4u+DK_IMAGE_LINEAR_STRIDE_ALIGNMENT-1u)&~(DK_IMAGE_LINEAR_STRIDE_ALIGNMENT-1u);
    DkImageLayout layout;dkImageLayoutInitialize(&layout,&lm);
    const auto size=std::uint32_t(dkImageLayoutGetSize(&layout)),alignment=dkImageLayoutGetAlignment(&layout);
    auto* raw=new Texture;
    std::shared_ptr<Texture> record(raw,[state](Texture* t){state->give(t->memory,true);state->give_image(t->descriptor);delete t;});
    std::lock_guard lock(state->mutex);
    if(!state->images.take(size,alignment,record->memory)){record->memory={};return nullptr;}
    if(!state->free_images.empty()){record->descriptor=state->free_images.back();state->free_images.pop_back();}
    else if(state->next_image<MaxImages)record->descriptor=state->next_image++;
    else return nullptr;
    dkImageInitialize(&record->image,&layout,state->images.block(record->memory.block),record->memory.offset);
    DkImageView view;dkImageViewDefaults(&view,&record->image);
    auto* descriptors=static_cast<DkImageDescriptor*>(dkMemBlockGetCpuAddr(state->descriptors));
    dkImageDescriptorInitialize(&descriptors[record->descriptor],&view,false,false);
    state->descriptors_dirty.store(true,std::memory_order_release);
    record->width=w;record->height=h;record->levels=levels;record->faces=type==DkImageType_Cubemap?6u:1u;
    record->cube=type==DkImageType_Cubemap;record->render=(flags&DkImageFlags_UsageRender)!=0u;
    return record;
}
typed::TextureHandle SwitchTypedResources::import_image(const DkImage& image,std::uint32_t width,std::uint32_t height,std::uint32_t levels,bool cube,
                                                       std::shared_ptr<void> lease){
    auto state=state_;
    if(!state){std::lock_guard lock(mutex_);fail("import: renderer not initialised");return {};}   // the lease ends on return
    auto* raw=new Texture;   // throws: the lease ends with the unwinding
    // Only the descriptor slot is this renderer's: the memory stays the device's (Span empty: nothing given back),
    // leased until this record is gone (after the GPU's last use: the frame rings retain it).
    // (shared_ptr's constructor throwing calls the deleter: the lease still ends exactly once.)
    std::shared_ptr<Texture> record(raw,[state,lease=std::move(lease)](Texture* t)mutable{state->give_image(t->descriptor);delete t;lease.reset();});
    {std::lock_guard lock(state->mutex);
     if(!state->free_images.empty()){record->descriptor=state->free_images.back();state->free_images.pop_back();}
     else if(state->next_image<MaxImages)record->descriptor=state->next_image++;
     else{std::lock_guard l2(mutex_);fail("import: descriptor pool full");return {};}   // the record's deleter ends the lease
     record->image=image;
     DkImageView view;dkImageViewDefaults(&view,&record->image);
     auto* descriptors=static_cast<DkImageDescriptor*>(dkMemBlockGetCpuAddr(state->descriptors));
     dkImageDescriptorInitialize(&descriptors[record->descriptor],&view,false,false);
     state->descriptors_dirty.store(true,std::memory_order_release);}
    record->width=width;record->height=height;record->levels=levels;record->faces=cube?6u:1u;record->cube=cube;
    record->uploaded.store(true,std::memory_order_release);
    std::lock_guard lock(mutex_);
    return insert<typed::TextureTag>(textures_,std::move(record));
}
struct SwitchTypedResources::StagingBlock {
    DkMemBlock memory{};
    const std::uint32_t size;
    std::uint32_t used{};
    std::shared_ptr<State> state;   // chunk-sized blocks go back to its spares instead of being destroyed

    StagingBlock(DkDevice device,std::uint32_t capacity,std::shared_ptr<State> owner):size(capacity),state(std::move(owner)){
        if(size==StagingChunkBytes&&state){
            std::lock_guard lock(state->mutex);
            if(!state->spare_staging.empty()){memory=state->spare_staging.back();state->spare_staging.pop_back();return;}
        }else if(state){
            std::lock_guard lock(state->mutex);
            for(auto k=state->spare_large.begin();k!=state->spare_large.end();++k)if(k->second==size){
                memory=k->first;state->spare_large_bytes-=size;state->spare_large.erase(k);return;}
        }
        DkMemBlockMaker maker;
        dkMemBlockMakerDefaults(&maker,device,capacity);
        maker.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
        memory=dkMemBlockCreate(&maker);
    }
    // The last reference goes after the GPU's copies (the frame rings retain the block through its fence).
    ~StagingBlock(){
        if(!memory)return;
        if(size==StagingChunkBytes&&state){
            std::lock_guard lock(state->mutex);
            if(state->alive&&state->spare_staging.size()<StagingSpares){state->spare_staging.push_back(memory);return;}
        }else if(state){
            std::lock_guard lock(state->mutex);
            if(state->alive&&state->spare_large_bytes+size<=LargeSpareBytes){state->spare_large.push_back({memory,size});state->spare_large_bytes+=size;return;}
        }
        dkMemBlockDestroy(memory);
    }
    StagingBlock(const StagingBlock&)=delete;
    StagingBlock& operator=(const StagingBlock&)=delete;
};

SwitchTypedResources::StagingSlice SwitchTypedResources::reserve_staging(DkDevice device,std::uint32_t bytes){
    constexpr std::uint32_t SliceAlignment=256u;
    static_assert(StagingChunkBytes%DK_MEMBLOCK_ALIGNMENT==0&&SliceAlignment%DK_IMAGE_LINEAR_STRIDE_ALIGNMENT==0);
    const auto page_bytes=align(bytes,DK_MEMBLOCK_ALIGNMENT);
    if(bytes<=StagingChunkBytes/2u&&!OR2_ENV_ON("OR2_TYPED_SWITCH_UPLOAD_STAGING_REFERENCE")){
        std::lock_guard lock(mutex_);
        const auto length=align(bytes,SliceAlignment);
        if(pending_staging_&&length<=pending_staging_->size-pending_staging_->used){
            const auto offset=pending_staging_->used;
            pending_staging_->used+=length;
            return {pending_staging_,offset,false};
        }
        // Fixed-size chunks, recycled through the state's spares: no memory block made or freed per texture.
        auto block=std::make_shared<StagingBlock>(device,StagingChunkBytes,state_);
        if(block->memory){
            block->used=length;
            pending_staging_=block;
            return {std::move(block),0u,true};
        }
        return {};
    }
    // Whole MB: a recycled large block fits the next texture of a similar size.
    const auto large=OR2_ENV_ON("OR2_TYPED_LARGE_STAGING_REFERENCE")?page_bytes:align(bytes,StagingChunkBytes);
    auto block=std::make_shared<StagingBlock>(device,large,OR2_ENV_ON("OR2_TYPED_LARGE_STAGING_REFERENCE")?nullptr:state_);
    return block->memory?StagingSlice{std::move(block),0u,true}:StagingSlice{};
}

typed::TextureHandle SwitchTypedResources::create_texture(const typed::TextureDesc& d){
    CreateLap lap{2u};
    auto refuse=[&](std::string why)->typed::TextureHandle{std::lock_guard lock(mutex_);fail("texture: "+why);return {};};
    if(!state_)return refuse("renderer not initialised");
    DkImageFormat format;std::uint32_t block=1u,block_bytes=4u;
    if(!image_format(d.format,format,block,block_bytes)||depth_format(d.format))return refuse("format "+std::to_string(unsigned(d.format)));
    if(!d.width||!d.height||!d.levels||d.levels>16u||(d.faces!=1u&&d.faces!=6u))return refuse("dimensions");
    if(d.data.size!=std::size_t(d.levels)*d.faces||!d.data.data)return refuse("level count "+std::to_string(d.data.size));
    using Format=render::TextureImage::Format;
    Format compressed=Format::rgba8;
    switch(d.format){
    case typed::TextureFormat::Bc1:compressed=Format::bc1;break;
    case typed::TextureFormat::Bc2:compressed=Format::bc2;break;
    case typed::TextureFormat::Bc3:compressed=Format::bc3;break;
    default:break;
    }
    const bool expand=compressed!=Format::rgba8&&expand_switch_bc_texture(d.width,d.height)&&
        !OR2_ENV_ON("OR2_TYPED_SWITCH_BC_REFERENCE");
    if(expand)format=DkImageFormat_RGBA8_Unorm;
    // Staging: every level at a linear-stride aligned offset; the GPU copies are recorded by the render thread.
    constexpr auto max_staging=std::numeric_limits<std::uint32_t>::max()&~(DK_MEMBLOCK_ALIGNMENT-1u);
    std::uint32_t staging=0;
    std::vector<std::uint32_t> at(d.data.size);
    for(std::size_t k=0;k<d.data.size;++k){
        const auto& l=d.data.data[k];
        if(l.level>=d.levels||l.face>=d.faces)return refuse("level index");
        const auto lw=std::max(1u,d.width>>l.level),lh=std::max(1u,d.height>>l.level);
        if(l.width!=lw||l.height!=lh)return refuse("level size");
        const auto row=(std::uint64_t(lw)+block-1u)/block*block_bytes;
        if(row>max_staging)return refuse("level row exceeds staging capacity");
        const auto expected=row*((std::uint64_t(lh)+block-1u)/block);
        if((l.row_bytes&&l.row_bytes!=row)||l.bytes.size<expected||!l.bytes.data)return refuse("level bytes");
        const auto pixels=std::uint64_t(lw)*lh;
        if(expand&&pixels>max_staging/4u)return refuse("expanded level exceeds staging capacity");
        const auto bytes=expand?pixels*4u:expected;
        if(bytes>max_staging-staging)return refuse("levels exceed staging capacity");
        at[k]=staging;staging=align(staging+std::uint32_t(bytes),DK_IMAGE_LINEAR_STRIDE_ALIGNMENT);
    }
    // A single-level expanded texture is stored pitch linear. In the block-linear layout the copy of a 32x8 RGBA8 image
    // (two 64-byte GOBs side by side, one GOB high) did not land where the sampler reads its second GOB: the right half
    // of the player's number-plate shadow (Dino, race4-2) showed stale memory, a dark rectangle or pastel blocks
    // depending on the launch. Development A/B: OR2_TYPED_SWITCH_SMALL_TILED_REFERENCE=1.
    const bool pitch=expand&&d.levels==1u&&d.faces==1u&&!OR2_ENV_ON("OR2_TYPED_SWITCH_SMALL_TILED_REFERENCE");
    auto texture=make_image(d.faces==6u?DkImageType_Cubemap:DkImageType_2D,format,d.width,d.height,d.faces,d.levels,pitch?unsigned(DkImageFlags_PitchLinear):0u);
    if(!texture)return refuse("image memory or descriptor pool full");
    texture->format=expand?typed::TextureFormat::Rgba8:d.format;
    const auto slice=reserve_staging(state_->device,std::max(staging,1u));
    if(!slice.block)return refuse("staging memory");
    Upload upload;upload.stage=slice.block;upload.copies.reserve(d.data.size);
    auto* cpu=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(slice.block->memory))+slice.offset;
    const auto gpu=dkMemBlockGetGpuAddr(slice.block->memory)+slice.offset;
    for(std::size_t k=0;k<d.data.size;++k){
        const auto& l=d.data.data[k];
        if(expand)render::expand_bc_texture_level(compressed,l.width,l.height,l.bytes.data,cpu+at[k]);
        else{
            const auto row=(l.width+block-1u)/block*block_bytes,expected=row*((l.height+block-1u)/block);
            std::memcpy(cpu+at[k],l.bytes.data,expected);
        }
        upload.copies.push_back({gpu+at[k],l.level,l.face,l.width,l.height});
    }
    upload.texture=texture;lap.detail=staging;
    if(expand&&OR2_ENV_ON("OR2_TYPED_SWITCH_BC_CENSUS"))
        std::fprintf(stderr,"[Switch typed texture] BC%u %ux%u, %u levels, %u faces expanded to RGBA8\n",
            unsigned(compressed)+1u,d.width,d.height,d.levels,d.faces);
    std::lock_guard lock(mutex_);
    uploads_.push_back(std::move(upload));uploads_pending_.store(true,std::memory_order_release);
    if(OR2_ENV_ON("OR2_TYPED_SWITCH_UPLOAD_STAGING_CENSUS")){
        ++staging_stats_.textures;
        staging_stats_.slice_bytes+=staging;
        if(slice.allocated){++staging_stats_.blocks;staging_stats_.block_bytes+=slice.block->size;}
    }
    return insert<typed::TextureTag>(textures_,std::move(texture));
}
bool SwitchTypedResources::update_rgba8_texture(typed::TextureHandle handle,typed::View<std::uint8_t> pixels){
    const auto record=texture(handle);
    if(!record||!state_||!pixels.data||record->render||record->format!=typed::TextureFormat::Rgba8||
       record->faces!=1u||record->levels!=1u)return false;
    const auto bytes=std::uint64_t(record->width)*record->height*4u;
    if(bytes!=pixels.size||bytes>(std::numeric_limits<std::uint32_t>::max()&~(DK_MEMBLOCK_ALIGNMENT-1u)))return false;
    const auto slice=reserve_staging(state_->device,std::uint32_t(bytes));
    if(!slice.block)return false;
    auto* cpu=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(slice.block->memory))+slice.offset;
    std::memcpy(cpu,pixels.data,pixels.size);
    Upload upload;
    upload.texture=std::const_pointer_cast<Texture>(record);
    upload.stage=slice.block;upload.overwrite=true;
    upload.copies.push_back({dkMemBlockGetGpuAddr(slice.block->memory)+slice.offset,0u,0u,record->width,record->height});
    std::lock_guard lock(mutex_);
    uploads_.push_back(std::move(upload));uploads_pending_.store(true,std::memory_order_release);
    return true;
}
void SwitchTypedResources::record_uploads(DkCmdBuf cmd,std::vector<std::shared_ptr<const void>>& retain){
    std::vector<Upload> work;
    {
        std::lock_guard lock(mutex_);
        if(uploads_.empty())return;
        retain.reserve(retain.size()+2u*uploads_.size());
        // Seal the chunk. Uploads staged by a concurrent producer already own their slice.
        pending_staging_.reset();
        work.swap(uploads_);
        uploads_pending_.store(false,std::memory_order_release);
    }
    const StagingBlock* last_stage=nullptr;
    for(auto& u:work){
        if(u.overwrite)dkCmdBufBarrier(cmd,DkBarrier_Full,DkInvalidateFlags_Image|DkInvalidateFlags_L2Cache);
        if(u.stage.get()!=last_stage){
            last_stage=u.stage.get();
            retain.push_back(u.stage);
        }
        for(const auto& c:u.copies){
            DkImageView view;dkImageViewDefaults(&view,&u.texture->image);view.mipLevelOffset=std::uint8_t(c.level);view.mipLevelCount=1;
            if(u.texture->cube)view.type=DkImageType_2DArray;
            const DkCopyBuf src{c.from,0u,0u};const DkImageRect rect{0u,0u,c.face,c.width,c.height,1u};
            dkCmdBufCopyBufferToImage(cmd,&src,&view,&rect,0u);
        }
        u.texture->uploaded.store(true,std::memory_order_release);
        retain.push_back(std::move(u.texture));
    }
    dkCmdBufBarrier(cmd,DkBarrier_Full,DkInvalidateFlags_Image|DkInvalidateFlags_L2Cache);
}
typed::QueryHandle SwitchTypedResources::create_query(){
    std::lock_guard<std::mutex> g(mutex_);
    for(std::uint32_t k=0;k<MaxQueries;++k)if(!query_generation_[k].load(std::memory_order_relaxed)){
        const auto generation=query_next_generation_++;if(!query_next_generation_)query_next_generation_=1u;
        query_generation_[k].store(generation,std::memory_order_release);return {k,generation};
    }
    fail("occlusion queries: all slots in use");return {};
}
void SwitchTypedResources::release(typed::QueryHandle h){
    std::lock_guard<std::mutex> g(mutex_);
    if(query_valid(h))query_generation_[h.slot].store(0u,std::memory_order_release);
}
typed::TargetHandle SwitchTypedResources::create_target(const typed::TargetDesc& d){
    auto refuse=[&](std::string why)->typed::TargetHandle{std::lock_guard lock(mutex_);fail("target: "+why);return {};};
    if(!state_)return refuse("renderer not initialised");
    if(!d.width||!d.height||(d.faces!=1u&&d.faces!=6u)||d.samples!=1u)return refuse("dimensions or samples");
    DkImageFormat colour,depth;std::uint32_t b,bb;
    if(!image_format(d.colour,colour,b,bb)||depth_format(d.colour)||b!=1u)return refuse("colour format");
    auto record=std::make_shared<Target>();record->desc=d;
    // Hardware colour compression on render targets (glow, reflection cube), as on the scene target: race-3 GPU
    // -0.19 ms, same binary. The 2D-engine resolves still name them. Diagnostic A/B: OR2_TYPED_TARGET_COMPRESSION=0.
#if OR2_GAMEPLAY_DIAGNOSTICS
    static const bool compress=[]{const char* e=std::getenv("OR2_TYPED_TARGET_COMPRESSION");return !(e&&e[0]=='0');}();
#else
    constexpr bool compress=true;
#endif
    auto c=make_image(d.faces==6u?DkImageType_Cubemap:DkImageType_2D,colour,d.width,d.height,d.faces,1u,
                      DkImageFlags_UsageRender|DkImageFlags_Usage2DEngine|(compress?DkImageFlags_HwCompression:0u));
    if(!c)return refuse("colour memory");
    c->format=d.colour;c->uploaded.store(true);record->colour=c;
    if(d.has_depth){
        if(!image_format(d.depth,depth,b,bb)||!depth_format(d.depth))return refuse("depth format");
        auto z=make_image(DkImageType_2D,depth,d.width,d.height,1u,1u,DkImageFlags_UsageRender|DkImageFlags_HwCompression);
        if(!z)return refuse("depth memory");
        z->format=d.depth;z->depth=true;z->uploaded.store(true);record->depth=z;
    }
    std::lock_guard lock(mutex_);
    return insert<typed::TargetTag>(targets_,std::move(record));
}

typed::TargetHandle SwitchTypedResources::import_target(const DkImage& colour,std::uint32_t width,std::uint32_t height,bool cube,
                                                       const DkImage* depth,std::uint32_t depth_width,std::uint32_t depth_height,
                                                       std::shared_ptr<void> lease){
    auto refuse=[&](std::string why)->typed::TargetHandle{std::lock_guard lock(mutex_);fail("import target: "+why);return {};};
    if(!state_)return refuse("renderer not initialised");
    if(!width||!height||(depth&&(depth_width<width||depth_height<height)))return refuse("dimensions");
    // Neither image is this renderer's: no memory, no descriptor (the device samples it through its own); the lease
    // keeps the device from retiring them while a record (and so a recorded pass) may still use them.
    auto image=[&](const DkImage& i,bool is_depth,std::uint32_t w,std::uint32_t h){
        std::shared_ptr<Texture> t(new Texture,[lease](Texture* x)mutable{delete x;lease.reset();});
        t->image=i;t->width=w;t->height=h;t->levels=1u;t->faces=!is_depth&&cube?6u:1u;t->cube=!is_depth&&cube;
        t->render=true;t->depth=is_depth;t->format=is_depth?typed::TextureFormat::Depth24Stencil8:typed::TextureFormat::Rgba8;
        t->uploaded.store(true,std::memory_order_release);return t;};
    auto record=std::make_shared<Target>();record->imported=true;
    record->desc.width=width;record->desc.height=height;record->desc.faces=cube?6u:1u;record->desc.has_depth=depth!=nullptr;
    record->colour=image(colour,false,width,height);
    if(depth)record->depth=image(*depth,true,depth_width,depth_height);
    std::lock_guard lock(mutex_);
    return insert<typed::TargetTag>(targets_,std::move(record));
}
// An owned sampled view of a target's image: its own texture table entry sharing the image record, so releasing the
// target leaves the view (and the reverse); the image is freed with the last reference.
typed::TextureHandle SwitchTypedResources::target_texture(typed::TargetHandle h,typed::TargetAspect aspect){
    std::lock_guard lock(mutex_);
    const auto target=find(targets_,h);
    if(!target||target->back_buffer){fail("target texture: invalid target or the back buffer");return {};}
    if(target->imported){fail("target texture: an imported target (sample the device texture through its import)");return {};}
    const auto& image=aspect==typed::TargetAspect::Depth?target->depth:target->colour;
    if(!image){fail("target texture: no such aspect");return {};}
    return insert<typed::TextureTag>(textures_,std::const_pointer_cast<Texture>(image));
}

// ---- materials: every fixed-function state precompiled once ------------------------------------------------------
std::uint32_t SwitchTypedResources::sampler(const typed::SamplerDesc& s){
    std::uint32_t bias;std::memcpy(&bias,&s.lod_bias,4);
    const std::array<std::uint32_t,6> key{unsigned(s.u)|unsigned(s.v)<<4|unsigned(s.w)<<8,
        unsigned(s.minimum)|unsigned(s.magnification)<<4|unsigned(s.mip)<<8,s.anisotropy,bias,s.border_colour,0u};
    for(const auto& [k,index]:samplers_)if(k==key)return index;
    if(samplers_.size()>=MaxSamplers)return ~0u;
    DkSampler d;dkSamplerDefaults(&d);
    d.wrapMode[0]=wrap(s.u);d.wrapMode[1]=wrap(s.v);d.wrapMode[2]=wrap(s.w);
    d.minFilter=s.minimum==typed::Filter::Linear?DkFilter_Linear:DkFilter_Nearest;
    d.magFilter=s.magnification==typed::Filter::Linear?DkFilter_Linear:DkFilter_Nearest;
    d.mipFilter=s.mip==typed::MipFilter::None?DkMipFilter_None:s.mip==typed::MipFilter::Point?DkMipFilter_Nearest:DkMipFilter_Linear;
    d.lodBias=s.lod_bias;d.maxAnisotropy=float(std::max<std::uint8_t>(1u,s.anisotropy));
    const auto b=s.border_colour;   // ARGB, as the game's D3DCOLOR
    d.borderColor[0].value_f=float((b>>16)&255u)/255.f;d.borderColor[1].value_f=float((b>>8)&255u)/255.f;
    d.borderColor[2].value_f=float(b&255u)/255.f;d.borderColor[3].value_f=float(b>>24)/255.f;
    const auto index=std::uint32_t(samplers_.size());
    {std::lock_guard lock(state_->mutex);
     auto* base=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(state_->descriptors))+MaxImages*sizeof(DkImageDescriptor);
     dkSamplerDescriptorInitialize(reinterpret_cast<DkSamplerDescriptor*>(base)+index,&d);}
    state_->descriptors_dirty.store(true,std::memory_order_release);
    samplers_.push_back({key,index});return index;
}
typed::MaterialHandle SwitchTypedResources::create_material(const typed::MaterialDesc& d){
    CreateLap lap{3u};
    auto refuse=[&](std::string why)->typed::MaterialHandle{fail("material: "+why);return {};};
    std::lock_guard lock(mutex_);
    if(!state_)return refuse("renderer not initialised");
    const bool static_materials=typed::native_renderer_required
        ?!OR2_ENV_ON("OR2_TYPED_SWITCH_STATIC_MATERIALS_REFERENCE"):OR2_ENV_ON("OR2_TYPED_SWITCH_STATIC_MATERIALS");
    const bool resident=static_materials&&!OR2_ENV_ON("OR2_TYPED_MATERIAL_PACK_REFERENCE")&&
        d.raster.alpha_reference_source!=typed::AlphaReferenceSource::GlowExposure;
    auto m=resident?std::shared_ptr<Material>(new Material,[state=state_](Material* record){
        state->give(record->uniform,false);
        delete record;
    }):std::make_shared<Material>();
    m->desc=d;
    std::string error;
    if(!typed_vertex_input(d.layout,m->input,error))return refuse(error);
    if(d.uv_count>4u)return refuse("uv count");
    const auto& r=d.raster;
    dkRasterizerStateDefaults(&m->raster);
    m->raster.frontFace=DkFrontFace_CW;   // D3D9 winding (see SwitchD3D9Device::apply_render_states)
    m->raster.cullMode=r.cull==typed::Cull::CounterClockwise?DkFace_Back:r.cull==typed::Cull::Clockwise?DkFace_Front:DkFace_None;
    m->raster.polygonModeFront=m->raster.polygonModeBack=r.fill==typed::Fill::Wireframe?DkPolygonMode_Line:DkPolygonMode_Fill;
    m->raster.depthBiasEnableMask=r.depth_bias!=0.f?unsigned(DkPolygonFlag_All):0u;m->depth_bias=r.depth_bias*16777215.f;
    dkDepthStencilStateDefaults(&m->depth);
    m->depth.depthTestEnable=r.depth_test;m->depth.depthWriteEnable=r.depth_write;m->depth.depthCompareOp=compare(r.depth_comparison);
    m->depth.stencilTestEnable=r.stencil;
    m->depth.stencilFrontFailOp=stencil(r.front.fail);m->depth.stencilFrontDepthFailOp=stencil(r.front.depth_fail);
    m->depth.stencilFrontPassOp=stencil(r.front.pass);m->depth.stencilFrontCompareOp=compare(r.front.comparison);
    m->depth.stencilBackFailOp=stencil(r.back.fail);m->depth.stencilBackDepthFailOp=stencil(r.back.depth_fail);
    m->depth.stencilBackPassOp=stencil(r.back.pass);m->depth.stencilBackCompareOp=compare(r.back.comparison);
    m->stencil_read=r.stencil_read_mask;m->stencil_write=r.stencil_write_mask;m->stencil_reference=r.stencil_reference;
    dkColorStateDefaults(&m->colour);dkColorStateSetBlendEnable(&m->colour,0,r.blend);
    dkColorWriteStateDefaults(&m->write);dkColorWriteStateSetMask(&m->write,0,r.colour_write&15u);
    dkBlendStateDefaults(&m->blend);
    dkBlendStateSetFactors(&m->blend,blend_factor(r.source_blend),blend_factor(r.destination_blend),blend_factor(r.source_blend),blend_factor(r.destination_blend));
    dkBlendStateSetOps(&m->blend,blend_op(r.blend_operation),blend_op(r.blend_operation));
    m->alpha_reference=r.alpha_test?float(r.alpha_reference)/255.f:0.f;
    for(unsigned s=0;s<4u;++s){
        if(d.textures[s].valid()&&!(m->textures[s]=find(textures_,d.textures[s])))
            return refuse("texture "+std::to_string(s)+" invalid or released");
        m->samplers[s]=sampler(d.samplers[s]);
        if(m->samplers[s]==~0u)return refuse("sampler pool full");
    }
    unsigned cube_mask=0;
    for(unsigned s=0;s<4u;++s)if(m->textures[s]&&m->textures[s]->cube)cube_mask|=1u<<s;
    m->base_key=typed_program_key(d);m->alpha_test=r.alpha_test;m->cube_mask=std::uint8_t(cube_mask);
    m->program_key=typed_program_variant_key(m->base_key,r.alpha_test,cube_mask);
    if(typed::MaterialDesc generic;typed::generic_effect_desc(d,generic))m->generic_base_key=typed_program_key(generic);
    typed_abi::pack_material(d,cube_mask,m->packed);
    if(resident){
        {
            std::lock_guard state_lock(state_->mutex);
            state_->buffers.take(MaterialStride,DK_UNIFORM_BUF_ALIGNMENT,m->uniform);
        }
        if(m->uniform.cpu){
            std::memcpy(m->uniform.cpu,&m->packed,sizeof m->packed);
            std::memset(m->uniform.cpu+sizeof m->packed,0,MaterialStride-sizeof m->packed);
            // The pass retains this material through its frame fence. A reused range
            // follows the same cache invalidation as a newly published mesh.
            state_->descriptors_dirty.store(true,std::memory_order_release);
        }
    }
    return insert<typed::MaterialTag>(materials_,std::move(m));
}
}  // namespace outrun::switch_runtime
#endif
