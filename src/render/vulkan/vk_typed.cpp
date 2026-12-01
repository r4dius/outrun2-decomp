// Vulkan typed renderer: see vk_typed.hpp.
#include "render/typed_program_key.hpp"
#include "vk_typed.hpp"
#include "render/typed_gpu_abi.hpp"
#include "render/typed_program_diagnostics.hpp"
#include "render/typed_effect_generic.hpp"
#include "vk_typed_shaders.hpp"   // generated: tools/compile_vulkan_typed_shaders.py
#include "enhancements/tweaks.hpp"
#include "system/dev_hooks.hpp"
#include <algorithm>
#include <cmath>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <zlib.h>

namespace outrun::render::vulkan {
namespace t=render::typed;
namespace abi=render::typed_gpu;
namespace {
std::atomic<std::uint32_t> g_generation{0x40000000u};   // apart from the Switch's range: diagnostics only
std::uint32_t next_generation(){std::uint32_t g;do g=g_generation.fetch_add(1u,std::memory_order_relaxed)+1u;while(!g);return g;}
std::uint64_t fnv(std::uint64_t h,const void* data,std::size_t size){
    const auto* p=static_cast<const unsigned char*>(data);
    for(std::size_t k=0;k<size;++k)h=(h^p[k])*0x100000001b3ull;
    return h;
}
constexpr std::uint64_t FnvBasis=0xcbf29ce484222325ull;
std::uint64_t handle_key(std::uint32_t slot,std::uint32_t generation){return std::uint64_t(slot)<<32|generation;}
// Uniform bindings (the generated programs' blocks) and the sampler bindings (8 + the retail binding: 2D 8..13, cube 14..19).
enum : std::uint32_t { UboPass=0,UboInstance=2,UboTransform=3,UboColour=4,UboMaterial=5,UboTexCoords=6,UboPalette=7,SamplerFirst=8,SamplerCount=12 };
constexpr std::uint32_t RecordStride=512u;   // every per-draw record (dynamic uniform range); 256-aligned offsets
constexpr std::uint32_t TransformStride=sizeof(abi::GpuTransform);
static_assert(TransformStride%256u==0u&&sizeof(abi::GpuColour)<=RecordStride&&sizeof(abi::GpuMaterial)<=RecordStride);
constexpr unsigned DynamicCount=6;   // instance, transform, colour, material, texture coordinates, palette

bool location_of(const t::VertexElement& e,unsigned& location){
    using S=t::VertexSemantic;const unsigned i=e.semantic_index;
    switch(e.semantic){
    case S::Position:case S::ScreenPosition:if(i>1u)return false;location=i?12u:0u;return true;
    case S::Normal:if(i>1u)return false;location=i?13u:1u;return true;
    case S::Colour:if(i>1u)return false;location=2u+i;return true;
    case S::TexCoord:if(i>7u)return false;location=i<4u?4u+i:14u+i-4u;return true;
    case S::BlendWeights:if(i)return false;location=8u;return true;
    case S::BlendIndices:if(i)return false;location=9u;return true;
    case S::Tangent:if(i)return false;location=10u;return true;
    case S::PointSize:if(i)return false;location=11u;return true;
    }
    return false;
}
bool vertex_format(const t::VertexElement& e,VkFormat& f){
    using C=t::VertexComponent;
    switch(e.component){
    case C::Float:
        switch(e.components){case 1:f=VK_FORMAT_R32_SFLOAT;return true;case 2:f=VK_FORMAT_R32G32_SFLOAT;return true;
            case 3:f=VK_FORMAT_R32G32B32_SFLOAT;return true;case 4:f=VK_FORMAT_R32G32B32A32_SFLOAT;return true;default:return false;}
    case C::ColourBgra8:if(e.components!=4u)return false;f=VK_FORMAT_B8G8R8A8_UNORM;return true;   // D3DCOLOR bytes
    case C::UnsignedByte4:if(e.components!=4u)return false;f=VK_FORMAT_R8G8B8A8_USCALED;return true;
    case C::NormalizedShort:
        if(e.components==2u){f=VK_FORMAT_R16G16_SNORM;return true;}
        if(e.components==4u){f=VK_FORMAT_R16G16B16A16_SNORM;return true;}
        return false;
    }
    return false;
}
bool texture_format(t::TextureFormat in,VkFormat& f,unsigned& block,unsigned& block_bytes){
    using F=t::TextureFormat;block=1u;
    switch(in){
    case F::Rgba8:f=VK_FORMAT_R8G8B8A8_UNORM;block_bytes=4u;return true;
    case F::Bgra8:f=VK_FORMAT_B8G8R8A8_UNORM;block_bytes=4u;return true;
    case F::Bc1:f=VK_FORMAT_BC1_RGBA_UNORM_BLOCK;block=4u;block_bytes=8u;return true;
    case F::Bc2:f=VK_FORMAT_BC2_UNORM_BLOCK;block=4u;block_bytes=16u;return true;
    case F::Bc3:f=VK_FORMAT_BC3_UNORM_BLOCK;block=4u;block_bytes=16u;return true;
    case F::Bc7:f=VK_FORMAT_BC7_UNORM_BLOCK;block=4u;block_bytes=16u;return true;
    default:return false;   // Context::upload takes RGBA8 texels or BC1/2/3/7 blocks
    }
}
VkCompareOp compare(t::Compare c){return VkCompareOp(unsigned(c));}            // same order: Never .. Always
VkStencilOp stencil(t::StencilOperation o){return VkStencilOp(unsigned(o));}   // same order: Keep .. DecrementWrap
VkBlendFactor blend_factor(t::BlendFactor b){
    using B=t::BlendFactor;
    switch(b){
    case B::Zero:return VK_BLEND_FACTOR_ZERO;case B::One:return VK_BLEND_FACTOR_ONE;
    case B::SourceColour:return VK_BLEND_FACTOR_SRC_COLOR;case B::InverseSourceColour:return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
    case B::SourceAlpha:return VK_BLEND_FACTOR_SRC_ALPHA;case B::InverseSourceAlpha:return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    case B::DestinationAlpha:return VK_BLEND_FACTOR_DST_ALPHA;case B::InverseDestinationAlpha:return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
    case B::DestinationColour:return VK_BLEND_FACTOR_DST_COLOR;case B::InverseDestinationColour:return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
    case B::SourceAlphaSaturate:return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
    case B::Constant:return VK_BLEND_FACTOR_CONSTANT_COLOR;case B::InverseConstant:return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR;
    }
    return VK_BLEND_FACTOR_ONE;
}
VkBlendOp blend_op(t::BlendOperation o){
    using O=t::BlendOperation;
    switch(o){case O::Add:return VK_BLEND_OP_ADD;case O::Subtract:return VK_BLEND_OP_SUBTRACT;case O::ReverseSubtract:return VK_BLEND_OP_REVERSE_SUBTRACT;
        case O::Minimum:return VK_BLEND_OP_MIN;case O::Maximum:return VK_BLEND_OP_MAX;}
    return VK_BLEND_OP_ADD;
}
VkSamplerAddressMode address(t::Address a){
    using A=t::Address;
    switch(a){case A::Repeat:return VK_SAMPLER_ADDRESS_MODE_REPEAT;case A::Mirror:return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
        case A::ClampEdge:return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;case A::ClampBorder:return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
        case A::MirrorOnce:return VK_SAMPLER_ADDRESS_MODE_MIRROR_CLAMP_TO_EDGE;}
    return VK_SAMPLER_ADDRESS_MODE_REPEAT;
}
VkPrimitiveTopology topology(t::Topology p){
    using T=t::Topology;
    switch(p){case T::Points:return VK_PRIMITIVE_TOPOLOGY_POINT_LIST;case T::Lines:return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
        case T::LineStrip:return VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;case T::Triangles:return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        case T::TriangleStrip:return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;case T::TriangleFan:return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN;}
    return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
}
}

// ---- keys shared with the Switch (switch_typed_resources.cpp, tools/generate_switch_typed_shaders.py) ----------------
std::uint32_t typed_program_key(const t::MaterialDesc& d){
    return t::authored_program_key(d);
}
std::uint32_t typed_program_variant_key(std::uint32_t base,bool alpha_test,unsigned cube_mask){
    return t::authored_program_variant_key(base,alpha_test,cube_mask);
}
bool TypedResources::material_reads_texture_coordinates(t::MaterialHandle handle)const{
    const auto record=material(handle);
    if(!record)return true;
    const auto& usage=typed_shaders::TextureCoordinateUsage;
    const auto find_usage=[&](std::uint32_t key){
        const auto last=std::end(usage);
        const auto row=std::lower_bound(std::begin(usage),last,key,
            [](const auto& entry,std::uint32_t value){return entry.key<value;});
        return row!=last&&row->key==key?row:nullptr;
    };
    if(!find_usage(record->program_key))return true;
    for(unsigned cube=0;cube<16u;++cube)for(bool alpha:{false,true}){
        const auto* variant=find_usage(typed_program_variant_key(record->base_key,alpha,cube));
        if(variant&&variant->read)return true;
    }
    return false;
}
bool typed_vertex_input(const t::VertexLayout& layout,TypedVertexInput& out,std::string& error){
    out={};
    if(layout.count>layout.elements.size()){error="vertex layout: element count";return false;}
    for(unsigned k=0;k<layout.count;++k){
        const auto& e=layout.elements[k];unsigned location=0;VkFormat format{};
        if(!location_of(e,location)){error="vertex layout: semantic";return false;}
        if(out.present&(1u<<location)){error="vertex layout: semantic twice";return false;}
        if(e.stream>1u){error="vertex layout: stream";return false;}
        if(!vertex_format(e,format)){error="vertex layout: component";return false;}
        out.attributes.push_back({location,e.stream,format,e.offset});
        out.present|=1u<<location;out.streams=std::max<std::uint32_t>(out.streams,e.stream+1u);
    }
    if(!(out.present&1u)){error="vertex layout: no position";return false;}
    for(unsigned s=0;s<out.streams;++s){if(!layout.strides[s]){error="vertex layout: zero stride";return false;}out.strides[s]=layout.strides[s];}
    out.hash=fnv(FnvBasis,out.attributes.data(),out.attributes.size()*sizeof(VkVertexInputAttributeDescription));
    out.hash=fnv(out.hash,out.strides.data(),sizeof out.strides);
    return true;
}

// ---- resources ------------------------------------------------------------------------------------------------------
TypedResources::TypedResources(Context& context):context_(context){
    auto back=std::make_shared<Target>();back->back_buffer=true;back->desc.has_depth=true;
    back_buffer_=insert<t::TargetTag>(targets_,std::move(back));
}
TypedResources::~TypedResources(){for(auto& [key,s]:samplers_)vkDestroySampler(context_.device(),s,nullptr);}
void TypedResources::fail(const std::string& message){
    if(++failures_<=16u)std::fprintf(stderr,"[vk typed] %s\n",message.c_str());
}
template<class Tag,class R>t::Handle<Tag> TypedResources::insert(Table<R>& table,std::shared_ptr<R> record){
    std::uint32_t slot;
    if(!table.free.empty()){slot=table.free.back();table.free.pop_back();}else{slot=std::uint32_t(table.entries.size());table.entries.emplace_back();}
    auto& e=table.entries[slot];e.record=std::move(record);e.generation=next_generation();
    return {slot,e.generation};
}
template<class Tag,class R>std::shared_ptr<const R> TypedResources::find(const Table<R>& table,t::Handle<Tag> h)const{
    if(!h.valid()||h.slot>=table.entries.size())return nullptr;
    const auto& e=table.entries[h.slot];return e.generation==h.generation?e.record:nullptr;
}
template<class Tag,class R>void TypedResources::erase(Table<R>& table,t::Handle<Tag> h){
    if(!h.valid()||h.slot>=table.entries.size())return;
    auto& e=table.entries[h.slot];if(e.generation!=h.generation||!e.record)return;
    e.record.reset();e.generation=0;table.free.push_back(h.slot);
}
std::shared_ptr<const TypedResources::Mesh> TypedResources::mesh(t::MeshHandle h)const{std::lock_guard l(mutex_);return find(meshes_,h);}
std::shared_ptr<const TypedResources::TextureRecord> TypedResources::texture(t::TextureHandle h)const{std::lock_guard l(mutex_);return find(textures_,h);}
std::shared_ptr<const TypedResources::Material> TypedResources::material(t::MaterialHandle h)const{std::lock_guard l(mutex_);return find(materials_,h);}
std::shared_ptr<const TypedResources::Target> TypedResources::target(t::TargetHandle h)const{std::lock_guard l(mutex_);return find(targets_,h);}
void TypedResources::release(t::MeshHandle h){std::lock_guard l(mutex_);erase(meshes_,h);}
void TypedResources::release(t::TextureHandle h){std::lock_guard l(mutex_);erase(textures_,h);}
void TypedResources::release(t::MaterialHandle h){std::lock_guard l(mutex_);erase(materials_,h);}
void TypedResources::release(t::TargetHandle h){std::lock_guard l(mutex_);erase(targets_,h);}

// Context calls (buffers, images, uploads) belong to the thread that drives the context: the producer creates
// resources at bank load, on that same thread (or through the device's in-order post).
t::MeshHandle TypedResources::create_mesh(const t::MeshDesc& d){
    if(context_guard_)context_guard_();
    std::lock_guard l(mutex_);
    auto m=std::make_shared<Mesh>();std::string error;
    if(!typed_vertex_input(d.layout,m->input,error)){fail("mesh: "+error);return {};}
    const auto frames=d.vertex_frames.size;
    if(!frames||frames>4u||!d.vertex_frames.data){fail("mesh: frames");return {};}
    const auto bytes=d.vertex_frames.data[0].size;
    for(std::size_t f=0;f<frames;++f)if(!d.vertex_frames.data[f].data||d.vertex_frames.data[f].size!=bytes||!bytes){fail("mesh: frame sizes");return {};}
    if((d.indices.size&1u)||(d.indices.size&&!d.indices.data)){fail("mesh: indices");return {};}
    for(std::size_t f=0;f<frames;++f)m->frames[f]=context_.geometry(d.vertex_frames.data[f].data,bytes);
    if(d.indices.size)m->indices=context_.geometry(d.indices.data,d.indices.size);
    m->frame_count=std::uint32_t(frames);m->frame_bytes=std::uint32_t(bytes);m->index_count=std::uint32_t(d.indices.size/2u);
    return insert<t::MeshTag>(meshes_,std::move(m));
}
t::TextureHandle TypedResources::create_texture(const t::TextureDesc& d){
    if(context_guard_)context_guard_();
    std::lock_guard l(mutex_);
    VkFormat format;unsigned block,block_bytes;
    if(!texture_format(d.format,format,block,block_bytes)){fail("texture: format");return {};}
    if(!d.width||!d.height||!d.levels||(d.faces!=1u&&d.faces!=6u)||d.data.size!=std::size_t(d.levels)*d.faces||!d.data.data){fail("texture: dimensions");return {};}
    if(block==4u&&!context_.compressed_textures()){fail("texture: BC formats unsupported on this device");return {};}
    auto r=std::make_shared<TextureRecord>();r->cube=d.faces==6u;
    r->image=context_.image(d.width,d.height,d.levels,d.faces,format);
    for(std::size_t k=0;k<d.data.size;++k){
        const auto& lv=d.data.data[k];
        const auto lw=std::max(1u,d.width>>lv.level),lh=std::max(1u,d.height>>lv.level);
        const auto expected=std::size_t((lw+block-1u)/block)*((lh+block-1u)/block)*block_bytes;
        if(lv.width!=lw||lv.height!=lh||lv.face>=d.faces||lv.bytes.size<expected||!lv.bytes.data){fail("texture: level");return {};}
        context_.upload(r->image,lv.face,lv.level,lv.bytes.data,expected);
    }
    return insert<t::TextureTag>(textures_,std::move(r));
}
t::TextureHandle TypedResources::retain_sampled_image(Texture image){
    if(!image||!image->view||image->aspect!=VK_IMAGE_ASPECT_COLOR_BIT||
       image->samples!=VK_SAMPLE_COUNT_1_BIT||(image->layers!=1u&&image->layers!=6u))return {};
    std::lock_guard lock(mutex_);
    auto record=std::make_shared<TextureRecord>();
    record->cube=image->layers==6u;
    record->image=std::move(image);
    return insert<t::TextureTag>(textures_,std::move(record));
}
t::TextureHandle TypedResources::retain_sampled_texture(t::TextureHandle handle){
    std::lock_guard lock(mutex_);
    auto record=find(textures_,handle);
    if(!record)return {};
    return insert<t::TextureTag>(textures_,std::const_pointer_cast<TextureRecord>(std::move(record)));
}
bool TypedResources::update_rgba8_texture(t::TextureHandle handle,t::View<std::uint8_t> pixels){
    if(context_guard_)context_guard_();
    const auto record=texture(handle);
    if(!record||!record->image||!pixels.data)return false;
    const auto& image=record->image;
    if(image->format!=VK_FORMAT_R8G8B8A8_UNORM||image->layers!=1u||image->levels!=1u||
       image->samples!=VK_SAMPLE_COUNT_1_BIT||pixels.size!=std::size_t(image->width)*image->height*4u)return false;
    context_.upload(image,0u,0u,pixels.data,pixels.size);
    return true;
}
t::TargetHandle TypedResources::retain_target(Texture colour,Texture depth){
    if(!colour||!colour->view||colour->aspect!=VK_IMAGE_ASPECT_COLOR_BIT||colour->samples!=VK_SAMPLE_COUNT_1_BIT||
       (colour->layers!=1u&&colour->layers!=6u)){fail("import target: colour image");return {};}
    if(depth&&(!depth->view||depth->aspect==VK_IMAGE_ASPECT_COLOR_BIT||depth->width<colour->width||depth->height<colour->height)){
        fail("import target: depth image");return {};}
    auto r=std::make_shared<Target>();
    r->desc.width=colour->width;r->desc.height=colour->height;r->desc.faces=colour->layers;r->desc.has_depth=bool(depth);
    auto c=std::make_shared<TextureRecord>();c->cube=colour->layers==6u;c->image=std::move(colour);r->colour=c;
    if(depth){auto z=std::make_shared<TextureRecord>();z->depth=true;z->image=std::move(depth);r->depth=z;}
    std::lock_guard lock(mutex_);
    return insert<t::TargetTag>(targets_,std::move(r));
}
t::QueryHandle TypedResources::create_query(){
    std::lock_guard l(mutex_);
    for(std::uint32_t k=0;k<MaxQueries;++k)if(!query_generation_[k]){
        const auto generation=query_next_generation_++;if(!query_next_generation_)query_next_generation_=1u;
        query_generation_[k]=generation;return {k,generation};
    }
    return {};
}
void TypedResources::release(t::QueryHandle h){
    std::lock_guard l(mutex_);
    if(h.slot<MaxQueries&&h.generation&&query_generation_[h.slot]==h.generation)query_generation_[h.slot]=0u;
}
t::TargetHandle TypedResources::create_target(const t::TargetDesc& d){
    if(context_guard_)context_guard_();
    std::lock_guard l(mutex_);
    if(!d.width||!d.height||(d.faces!=1u&&d.faces!=6u)||d.samples!=1u){fail("target: dimensions");return {};}
    VkFormat colour;unsigned block,bytes;
    if(!texture_format(d.colour,colour,block,bytes)||block!=1u){fail("target: colour format");return {};}
    auto r=std::make_shared<Target>();r->desc=d;
    auto c=std::make_shared<TextureRecord>();c->cube=d.faces==6u;c->image=context_.image(d.width,d.height,1u,d.faces,colour);r->colour=c;
    if(d.has_depth){auto z=std::make_shared<TextureRecord>();z->depth=true;z->image=context_.image(d.width,d.height,1u,1u,context_.depth_format());r->depth=z;}
    return insert<t::TargetTag>(targets_,std::move(r));
}
t::TextureHandle TypedResources::target_texture(t::TargetHandle h,t::TargetAspect aspect){
    std::lock_guard l(mutex_);
    const auto target=find(targets_,h);
    if(!target||target->back_buffer){fail("target texture: invalid target or the back buffer");return {};}
    const auto& image=aspect==t::TargetAspect::Depth?target->depth:target->colour;
    if(!image){fail("target texture: no such aspect");return {};}
    return insert<t::TextureTag>(textures_,std::const_pointer_cast<TextureRecord>(image));
}
VkSampler TypedResources::sampler(const t::SamplerDesc& s){
    std::uint32_t bias;std::memcpy(&bias,&s.lod_bias,4);
    const std::array<std::uint32_t,6> key{unsigned(s.u)|unsigned(s.v)<<4|unsigned(s.w)<<8,
        unsigned(s.minimum)|unsigned(s.magnification)<<4|unsigned(s.mip)<<8,s.anisotropy,bias,s.border_colour,0u};
    for(const auto& [k,v]:samplers_)if(k==key)return v;
    VkSamplerCreateInfo info{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    info.magFilter=s.magnification==t::Filter::Linear?VK_FILTER_LINEAR:VK_FILTER_NEAREST;
    info.minFilter=s.minimum==t::Filter::Linear?VK_FILTER_LINEAR:VK_FILTER_NEAREST;
    info.mipmapMode=s.mip==t::MipFilter::Linear?VK_SAMPLER_MIPMAP_MODE_LINEAR:VK_SAMPLER_MIPMAP_MODE_NEAREST;
    info.addressModeU=address(s.u);info.addressModeV=address(s.v);info.addressModeW=address(s.w);
    const auto bias_limit=context_.max_sampler_lod_bias();
    info.mipLodBias=std::isnan(s.lod_bias)?0.f:std::clamp(s.lod_bias,-bias_limit,bias_limit);
    const auto aniso=s.minimum==t::Filter::Linear?float(s.anisotropy):1.f;
    info.maxAnisotropy=std::clamp(aniso,1.f,context_.max_sampler_anisotropy());
    info.anisotropyEnable=info.maxAnisotropy>1.f;
    info.minLod=0.f;info.maxLod=s.mip==t::MipFilter::None?0.f:VK_LOD_CLAMP_NONE;
    // Border colours: Vulkan has fixed ones; the game's are black/white (opaque or transparent).
    const auto b=s.border_colour;
    info.borderColor=(b>>24)==0u?VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK:(b&0xffffffu)==0u?VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK:VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
    VkSampler result{};require(vkCreateSampler(context_.device(),&info,nullptr,&result),"Create typed sampler");
    samplers_.push_back({key,result});return result;
}
t::MaterialHandle TypedResources::create_material(const t::MaterialDesc& d){
    std::lock_guard l(mutex_);
    auto m=std::make_shared<Material>();m->desc=d;std::string error;
    if(!typed_vertex_input(d.layout,m->input,error)){fail("material: "+error);return {};}
    unsigned cube_mask=0;
    for(unsigned s=0;s<4u;++s){
        if(d.textures[s].valid()&&!(m->textures[s]=find(textures_,d.textures[s]))){fail("material: texture");return {};}
        if(m->textures[s]&&m->textures[s]->cube)cube_mask|=1u<<s;
        m->samplers[s]=sampler(d.samplers[s]);
    }
    m->base_key=typed_program_key(d);m->alpha_test=d.raster.alpha_test;m->cube_mask=std::uint8_t(cube_mask);
    m->program_key=typed_program_variant_key(m->base_key,d.raster.alpha_test,cube_mask);
    if(t::MaterialDesc generic;t::generic_effect_desc(d,generic))m->generic_base_key=typed_program_key(generic);
    m->raster_hash=fnv(FnvBasis,&d.raster,sizeof d.raster);
    abi::pack_material(d,cube_mask,m->packed);
    return insert<t::MaterialTag>(materials_,std::move(m));
}

// ---- programs -------------------------------------------------------------------------------------------------------
struct TypedFrame::Programs {
    VkDevice device{};std::vector<VkShaderModule> modules;std::vector<std::uint32_t> inputs;
    std::unordered_map<std::uint32_t,std::uint32_t> by_key;
    explicit Programs(VkDevice d):device(d){
        std::vector<std::uint32_t> words(typed_shaders::SpirvWords);
        uLongf size=uLongf(words.size()*4u);
        if(uncompress(reinterpret_cast<Bytef*>(words.data()),&size,typed_shaders::Packed,sizeof typed_shaders::Packed)!=Z_OK||size!=words.size()*4u)
            throw std::runtime_error("Typed SPIR-V unpack");
        for(const auto& s:typed_shaders::Stages){
            VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};info.codeSize=std::size_t(s.count)*4u;info.pCode=words.data()+s.first;
            VkShaderModule m{};require(vkCreateShaderModule(device,&info,nullptr,&m),"Create typed shader module");
            modules.push_back(m);inputs.push_back(s.inputs);
        }
        std::uint32_t index=0;
        by_key.reserve(std::size(typed_shaders::Programs));
        for(const auto& p:typed_shaders::Programs)by_key.emplace(p.key,index++);
    }
    ~Programs(){for(auto m:modules)vkDestroyShaderModule(device,m,nullptr);}
};

// ---- validated passes -----------------------------------------------------------------------------------------------
struct TypedFrame::Pass {
    TypedFrame* frame{};t::PassDesc desc{};t::PassBlock block{};
    std::shared_ptr<const TypedResources::Target> colour,depth;
    enum class Kind:std::uint8_t {Models,Sprites,Particles,Shadows,Query};
    struct Draws {
        std::vector<const TypedResources::Mesh*> meshes,morphs;std::vector<std::uint32_t> materials;
        std::vector<const TypedResources::Material*> distinct;
        std::vector<std::array<const TypedResources::TextureRecord*,4>> bindings;
        // Per draw: the resolved program under the textures the draw samples.
        std::vector<std::uint32_t> programs;
    };
    struct Item { Kind kind;std::shared_ptr<const void> payload;Draws draws;std::uint32_t query{~0u},generation{};bool begin{}; };
    std::vector<Item> items;std::vector<std::shared_ptr<const void>> retain;
    std::unordered_map<std::uint64_t,const void*> seen;
};
namespace {
template<class T>const T* remember(TypedFrame::Pass& pass,std::uint64_t k,std::shared_ptr<const T> record){
    auto& slot=pass.seen[k];
    if(!slot&&record){slot=record.get();pass.retain.push_back(std::move(record));}
    return static_cast<const T*>(slot);
}
unsigned draw_cube_mask(const TypedResources::Material& m,const std::array<const TypedResources::TextureRecord*,4>* override){
    unsigned cube=m.cube_mask;
    if(override)for(unsigned k=0;k<override->size();++k){
        if(const auto* texture=(*override)[k])cube=(cube&~(1u<<k))|(unsigned(texture->cube)<<k);
    }
    return cube;
}
void log_missing_program(std::uint32_t key,const TypedResources::Material& material,unsigned cube,std::size_t draw,const char* family){
    const auto descriptor = t::authored_program_descriptor(material.desc, cube);
    std::fprintf(stderr, "[vk typed] missing %s program %08x (base=%08x draw=%zu) descriptor=%s\n",
                 family, key, material.base_key, draw, descriptor.c_str());
}
}

TypedFrame::TypedFrame(Context& context,TypedResources& resources,Hooks hooks):context_(context),resources_(resources),hooks_(hooks){
    programs_=std::make_unique<Programs>(context.device());
    std::vector<VkDescriptorSetLayoutBinding> bindings;
    bindings.push_back({UboPass,VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,nullptr});
    for(std::uint32_t b=UboInstance;b<=UboPalette;++b)
        bindings.push_back({b,VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,1,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,nullptr});
    for(std::uint32_t k=0;k<SamplerCount;++k)
        bindings.push_back({SamplerFirst+k,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr});
    VkDescriptorSetLayoutCreateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};info.bindingCount=std::uint32_t(bindings.size());info.pBindings=bindings.data();
    require(vkCreateDescriptorSetLayout(context.device(),&info,nullptr,&set_layout_),"Create typed descriptor layout");
    VkPipelineLayoutCreateInfo layout{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};layout.setLayoutCount=1;layout.pSetLayouts=&set_layout_;
    require(vkCreatePipelineLayout(context.device(),&layout,nullptr,&layout_),"Create typed pipeline layout");
    // Locations a program reads but the mesh lacks take a zero attribute from this buffer (stride 0).
    const std::array<float,4> zero{};zero_vertices_=context.geometry(zero.data(),sizeof zero);
    const std::array<std::uint8_t,4> black{0,0,0,255};
    dummy_2d_=context.image(1,1);context.upload(dummy_2d_,0,0,black.data(),4);
    dummy_cube_=context.image(1,1,1,6);for(unsigned f=0;f<6u;++f)context.upload(dummy_cube_,f,0,black.data(),4);
    VkSamplerCreateInfo s{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};s.magFilter=s.minFilter=VK_FILTER_NEAREST;s.maxLod=0.25f;
    require(vkCreateSampler(context.device(),&s,nullptr,&dummy_sampler_),"Create typed dummy sampler");
    {VkQueryPoolCreateInfo q{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};q.queryType=VK_QUERY_TYPE_OCCLUSION;q.queryCount=QueryPoolSize;
     if(vkCreateQueryPool(context.device(),&q,nullptr,&query_pool_)==VK_SUCCESS)
         for(std::uint32_t k=QueryPoolSize;k-->0;)free_query_indices_.push_back(k);}
    listener_=context.add_retire_listener([this](std::uint64_t epoch,const std::vector<std::uint64_t>&){
        while(!in_flight_.empty()&&in_flight_.front().epoch<=epoch&&in_flight_.front().epoch!=context_.recording_epoch()){
            // The retired recording's query issues: complete now, read without waiting.
            for(const auto& q:in_flight_.front().queries){
                std::uint64_t samples=0;
                if(vkGetQueryPoolResults(context_.device(),query_pool_,q.index,1,sizeof samples,&samples,sizeof samples,VK_QUERY_RESULT_64_BIT)==VK_SUCCESS){
                    query_samples_[q.slot].store(std::uint64_t(double(samples)/q.density+0.5),std::memory_order_relaxed);
                    query_answered_[q.slot].store(q.generation,std::memory_order_release);
                }
                free_query_indices_.push_back(q.index);
            }
            for(auto p:in_flight_.front().pools){vkResetDescriptorPool(context_.device(),p,0);spare_pools_.push_back(p);}
            in_flight_.pop_front();
        }
    });
}
TypedFrame::~TypedFrame(){
#if OR2_GAMEPLAY_DIAGNOSTICS
    if(stats_.opaque_alpha_draws)
        std::fprintf(stderr,"[vk typed opaque alpha] draws=%llu\n",static_cast<unsigned long long>(stats_.opaque_alpha_draws));
#endif
    if(OR2_ENV_ON("OR2_TYPED_MODEL_PROGRAM_CENSUS"))model_programs_.report(stderr,"vulkan");
    context_.remove_retire_listener(listener_);
    const auto device=context_.device();
    for(auto& f:in_flight_)for(auto p:f.pools)vkDestroyDescriptorPool(device,p,nullptr);
    for(auto p:spare_pools_)vkDestroyDescriptorPool(device,p,nullptr);
    if(query_pool_)vkDestroyQueryPool(device,query_pool_,nullptr);
    for(auto& [k,p]:pipelines_)vkDestroyPipeline(device,p,nullptr);
    for(auto& [k,p]:passes_)vkDestroyRenderPass(device,p,nullptr);
    if(dummy_sampler_)vkDestroySampler(device,dummy_sampler_,nullptr);
    if(layout_)vkDestroyPipelineLayout(device,layout_,nullptr);
    if(set_layout_)vkDestroyDescriptorSetLayout(device,set_layout_,nullptr);
}
t::SubmitResult TypedFrame::refuse(t::SubmitStatus s,std::uint32_t element){
    if(++stats_.refused<=16u)std::fprintf(stderr,"[vk typed frame] refused status=%u element=%u\n",unsigned(s),unsigned(element));
    return {s,element};
}
t::SubmitResult TypedFrame::begin_pass(const t::PassDesc& d,const t::PassBlock& b){
    if(open_)return refuse(t::SubmitStatus::InvalidPass);
    if(!d.colour.target.valid()&&!d.depth.target.valid())return refuse(t::SubmitStatus::InvalidPass);
    auto pass=std::make_unique<Pass>();pass->frame=this;pass->desc=d;pass->block=b;
    if(d.colour.target.valid()&&!(pass->colour=resources_.target(d.colour.target)))return refuse(t::SubmitStatus::InvalidPass);
    if(d.depth.target.valid()&&!(pass->depth=resources_.target(d.depth.target)))return refuse(t::SubmitStatus::InvalidPass);
    // Vulkan render passes need a colour attachment here (Context::target): depth-only passes are not supported yet.
    if(!pass->colour)return refuse(t::SubmitStatus::InvalidPass);
    open_=std::move(pass);return {};
}
t::SubmitResult TypedFrame::submit_models(std::shared_ptr<const t::ModelSubmission> s){
    using S=t::SubmitStatus;
    if(!open_)return refuse(S::InvalidPass);
    if(!s)return refuse(S::InvalidGeometry);
    auto& pass=*open_;Pass::Item item{Pass::Kind::Models,s,{}};auto& d=item.draws;
    const auto& commands=s->draw_commands();
    d.meshes.resize(commands.size());d.materials.resize(commands.size());d.bindings.resize(s->bindings.size());
    for(std::size_t b=0;b<s->bindings.size();++b)for(unsigned k=0;k<4u;++k){
        const auto h=s->bindings[b].textures[k];d.bindings[b][k]=nullptr;if(!h.valid())continue;
        if(!(d.bindings[b][k]=remember(pass,handle_key(h.slot,h.generation)|1ull<<63,resources_.texture(h))))return refuse(S::InvalidResource,std::uint32_t(b));
    }
    const auto& in=s->instances;d.morphs.assign(in.size(),nullptr);
    for(std::size_t i=0;i<in.size();++i){
        const auto& x=in[i];
        if(x.transform>=s->transforms.size()||(x.colour!=t::NoIndex&&x.colour>=s->colours.size())||
           (x.palette!=t::NoIndex&&x.palette>=s->palettes.size())||(x.texture_coordinates!=t::NoIndex&&x.texture_coordinates>=s->texture_coordinates.size())||
           (x.bindings!=t::NoIndex&&x.bindings>=s->bindings.size()))return refuse(S::InvalidGeometry,std::uint32_t(i));
        if(x.palette!=t::NoIndex&&s->palettes[x.palette].object_relative.size()>4u)return refuse(S::Capacity,std::uint32_t(i));
        if(const auto h=x.morph_target;h.valid()&&!(d.morphs[i]=remember(pass,handle_key(h.slot,h.generation),resources_.mesh(h))))
            return refuse(S::InvalidResource,std::uint32_t(i));
    }
    std::unordered_map<std::uint64_t,std::uint32_t> index;
    std::uint32_t first_missing=t::NoIndex;
    d.programs.reserve(commands.size());
    for(std::size_t k=0;k<commands.size();++k){
        const auto& dr=commands[k];
        const auto* mesh=remember(pass,handle_key(dr.mesh.slot,dr.mesh.generation),resources_.mesh(dr.mesh));
        if(!mesh)return refuse(S::InvalidResource,std::uint32_t(k));
        if(dr.instance>=in.size()||in[dr.instance].animation_frame>=mesh->frame_count||!dr.index_count||
           std::uint64_t(dr.first_index)+dr.index_count>mesh->index_count)return refuse(S::InvalidGeometry,std::uint32_t(k));
        const auto mk=handle_key(dr.material.slot,dr.material.generation);auto found=index.find(mk);
        if(found==index.end()){
            const auto* m=remember(pass,mk|1ull<<62,resources_.material(dr.material));
            if(!m)return refuse(S::InvalidResource,std::uint32_t(k));
            found=index.emplace(mk,std::uint32_t(d.distinct.size())).first;d.distinct.push_back(m);
        }
        d.meshes[k]=mesh;d.materials[k]=found->second;
        const auto& x=in[dr.instance];
        const auto& material = *d.distinct[found->second];
        const auto cube = draw_cube_mask(material, x.bindings == t::NoIndex ? nullptr : &d.bindings[x.bindings]);
        const auto key=cube==material.cube_mask?material.program_key:typed_program_variant_key(material.base_key,material.alpha_test,cube);
        auto program=programs_->by_key.find(key);
#if OR2_GAMEPLAY_DIAGNOSTICS
        if(x.alpha_test_redundant&&cube==0u&&program!=programs_->by_key.end()&&
           enhancements::transparency_aa()==enhancements::TransparencyAa::Off){
            const auto opaque=programs_->by_key.find(typed_program_variant_key(material.base_key,false,0u));
            if(opaque!=programs_->by_key.end()&&
               typed_shaders::Programs[opaque->second].vertex==typed_shaders::Programs[program->second].vertex){
                program=opaque;
                ++stats_.opaque_alpha_draws;
            }
        }
#endif
        if(program==programs_->by_key.end()){
            if(missing_model_programs_.insert(key).second)
                log_missing_program(key,material,cube,k,"model");
            if(first_missing==t::NoIndex)first_missing=std::uint32_t(k);
        }else{
            d.programs.push_back(program->second);
        }
    }
    if(first_missing!=t::NoIndex)return refuse(S::InvalidProgram,first_missing);
    pass.items.push_back(std::move(item));++stats_.submissions;return {};
}
template<class Submission>t::SubmitResult TypedFrame::submit_list(std::uint8_t kind,std::shared_ptr<const Submission> s){
    using S=t::SubmitStatus;
    if(!open_)return refuse(S::InvalidPass);
    if(!s)return refuse(S::InvalidGeometry);
    auto& pass=*open_;Pass::Item item{Pass::Kind(kind),s,{}};auto& d=item.draws;
    d.materials.resize(s->draws.size());d.bindings.resize(s->draws.size());
    d.programs.reserve(s->draws.size());
    std::unordered_map<std::uint64_t,std::uint32_t> index;
    for(std::size_t k=0;k<s->draws.size();++k){
        const auto& dr=s->draws[k];
        if(std::uint64_t(dr.first_vertex)+dr.vertex_count>s->vertices.size()||!dr.vertex_count)return refuse(S::InvalidGeometry,std::uint32_t(k));
        if constexpr(!std::is_same_v<Submission,t::SpriteSubmission>)if(dr.transform>=s->transforms.size())return refuse(S::InvalidGeometry,std::uint32_t(k));
        d.bindings[k]={};
        if constexpr(!std::is_same_v<Submission,t::ShadowSubmission>)for(unsigned b=0;b<4u;++b){
            const auto h=dr.bindings.textures[b];if(!h.valid())continue;
            if(!(d.bindings[k][b]=remember(pass,handle_key(h.slot,h.generation)|1ull<<63,resources_.texture(h))))return refuse(S::InvalidResource,std::uint32_t(k));
        }
        const auto mk=handle_key(dr.material.slot,dr.material.generation);auto found=index.find(mk);
        if(found==index.end()){
            const auto* m=remember(pass,mk|1ull<<62,resources_.material(dr.material));
            if(!m)return refuse(S::InvalidResource,std::uint32_t(k));
            found=index.emplace(mk,std::uint32_t(d.distinct.size())).first;d.distinct.push_back(m);
        }
        d.materials[k]=found->second;
        const auto& material = *d.distinct[found->second];
        const auto cube=draw_cube_mask(material,&d.bindings[k]);
        const auto key=cube==material.cube_mask?material.program_key:typed_program_variant_key(material.base_key,material.alpha_test,cube);
        auto program=programs_->by_key.find(key);
        // An effect cascade without its specialised program: the generic cascade (typed_effect_generic.hpp), never a refusal.
        if(program==programs_->by_key.end()&&material.generic_base_key)
            program=programs_->by_key.find(typed_program_variant_key(material.generic_base_key,material.alpha_test,0u));
        if(program==programs_->by_key.end()){
            if(OR2_ENV_ON("OR2_TYPED_PROGRAM_LINES")&&missing_model_programs_.insert(key).second){
                const char* family=std::is_same_v<Submission,t::ParticleSubmission>?"particle":
                                   std::is_same_v<Submission,t::SpriteSubmission>?"sprite":"shadow";
                log_missing_program(key,material,cube,k,family);
            }
            return refuse(S::InvalidProgram,std::uint32_t(k));
        }
        d.programs.push_back(program->second);
    }
    pass.items.push_back(std::move(item));++stats_.submissions;return {};
}
t::SubmitResult TypedFrame::submit_sprites(std::shared_ptr<const t::SpriteSubmission> s){return submit_list(std::uint8_t(Pass::Kind::Sprites),std::move(s));}
t::SubmitResult TypedFrame::submit_particles(std::shared_ptr<const t::ParticleSubmission> s){return submit_list(std::uint8_t(Pass::Kind::Particles),std::move(s));}
t::SubmitResult TypedFrame::submit_shadows(std::shared_ptr<const t::ShadowSubmission> s){return submit_list(std::uint8_t(Pass::Kind::Shadows),std::move(s));}
t::SubmitResult TypedFrame::begin_query(t::QueryHandle q){
    if(!open_||open_query_.valid()||!resources_.query_valid(q)||!query_pool_)return refuse(t::SubmitStatus::InvalidPass);
    Pass::Item item{};item.kind=Pass::Kind::Query;item.query=q.slot;item.generation=q.generation;item.begin=true;
    open_->items.push_back(std::move(item));open_query_=q;return {};
}
t::SubmitResult TypedFrame::end_query(){
    if(!open_||!open_query_.valid())return refuse(t::SubmitStatus::InvalidPass);
    Pass::Item item{};item.kind=Pass::Kind::Query;item.query=open_query_.slot;item.generation=open_query_.generation;item.begin=false;
    open_->items.push_back(std::move(item));open_query_={};return {};
}
bool TypedFrame::query_result(t::QueryHandle q,std::uint64_t& samples){
    if(q.slot>=TypedResources::MaxQueries||!q.generation||query_answered_[q.slot].load(std::memory_order_acquire)!=q.generation)return false;
    samples=query_samples_[q.slot].load(std::memory_order_relaxed);return true;
}
t::SubmitResult TypedFrame::end_pass(){
    if(!open_)return refuse(t::SubmitStatus::InvalidPass);
    if(open_query_.valid())(void)end_query();   // a query open at the pass end ends with it
    auto* pass=open_.release();++stats_.passes;
    if(hooks_.post)hooks_.post(hooks_.owner,&TypedFrame::record_pass,pass);else record_pass(pass);
    return {};
}
namespace {
struct ResolveOp { TypedFrame* frame;t::ResolveDesc desc;std::shared_ptr<const TypedResources::Target> source,destination,intermediate; };
}
// StretchRect replacement: a blit between target images (faces, rectangles, filter), outside any render pass.
t::SubmitResult TypedFrame::resolve(const t::ResolveDesc& d){
    if(open_)return refuse(t::SubmitStatus::InvalidPass);
    auto* op=new ResolveOp{this,d,resources_.target(d.source.target),resources_.target(d.destination.target),
                           d.intermediate.target.valid()?resources_.target(d.intermediate.target):nullptr};
    if(!op->source||!op->destination||
       (op->destination->back_buffer&&(op->source->back_buffer||op->intermediate))||
       (d.intermediate.target.valid()&&(!op->intermediate||op->intermediate->back_buffer))){delete op;return refuse(t::SubmitStatus::InvalidResource);}
    auto run=[](void* p){
        std::unique_ptr<ResolveOp> op(static_cast<ResolveOp*>(p));auto& self=*op->frame;
        vulkan::Texture source,destination;
        t::Rect sr=op->desc.source_rect,dr=op->desc.destination_rect;
        BackBuffer b;
        const bool from_back=op->source->back_buffer,to_back=op->destination->back_buffer;
        if((from_back||to_back)&&(!self.hooks_.back_buffer||!self.hooks_.back_buffer(self.hooks_.owner,b)||!b.target.colour)){
            ++self.stats_.dropped;return;
        }
        const auto frame_rect=[&](t::Rect r,const Texture& image){
            if(op->desc.physical_back_buffer)
                return r.width&&r.height?r:t::Rect{0u,0u,image->width,image->height};
            if(!r.width||!r.height)r={0u,0u,b.pc_width,b.pc_height};
            const float sx=b.width/float(b.pc_width),sy=b.height/float(b.pc_height);
            return t::Rect{std::uint32_t(b.x+float(r.x)*sx+.5f),std::uint32_t(b.y+float(r.y)*sy+.5f),
                           std::uint32_t(float(r.width)*sx+.5f),std::uint32_t(float(r.height)*sy+.5f)};
        };
        if(from_back){
            source=b.target.colour;
            if(source->samples!=VK_SAMPLE_COUNT_1_BIT&&b.resolve_target){
                // Capture the current scene and keep the multisampled attachments active for subsequent draws.
                self.context_.resolve(source,b.resolve_target);
                source=std::move(b.resolve_target);
            }
            sr=frame_rect(sr,source);
        }
        else source=op->source->colour->image;
        if(to_back){destination=b.target.colour;dr=frame_rect(dr,destination);}
        else destination=op->destination->colour->image;
        if(source->samples!=VK_SAMPLE_COUNT_1_BIT||destination->samples!=VK_SAMPLE_COUNT_1_BIT){++self.stats_.dropped;return;}
        // A normalized source region (ResolveDesc::source_region): one bilinear draw over the whole destination.
        const auto& region=op->desc.source_region;
        if(region[2]>0.f&&region[3]>0.f&&!to_back&&!op->intermediate&&!op->desc.destination.level&&!op->desc.destination.face&&
           !op->desc.destination_rect.width&&!op->desc.destination_rect.height){
            self.context_.scale_region(source,destination,region.data());
            auto& f=self.current();f.retained.push_back(std::move(op->source));f.retained.push_back(std::move(op->destination));return;
        }
        self.context_.end_pass();
        self.context_.transition(source,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);self.context_.transition(destination,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const auto cmd=self.context_.commands();
        VkImageBlit blit{};
        blit.srcSubresource={VK_IMAGE_ASPECT_COLOR_BIT,op->desc.source.level,op->desc.source.face,1};
        blit.dstSubresource={VK_IMAGE_ASPECT_COLOR_BIT,op->desc.destination.level,op->desc.destination.face,1};
        auto rect=[](const t::Rect& r,const vulkan::Texture& image,VkOffset3D* out){
            const auto w=r.width?r.width:image->width,h=r.height?r.height:image->height;
            out[0]={std::int32_t(r.x),std::int32_t(r.y),0};out[1]={std::int32_t(r.x+w),std::int32_t(r.y+h),1};};
        const auto filter=op->desc.filter==t::Filter::Linear?VK_FILTER_LINEAR:VK_FILTER_NEAREST;
        rect(sr,source,blit.srcOffsets);rect(dr,destination,blit.dstOffsets);
        if(op->intermediate){   // two steps: the source rectangle to the whole intermediate, that to the destination rectangle
            const auto& mid=op->intermediate->colour->image;
            VkImageBlit first=blit;first.dstSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
            rect({},mid,first.dstOffsets);
            self.context_.transition(mid,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdBlitImage(self.context_.commands(),source->image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,mid->image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&first,filter);
            self.context_.transition(mid,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            self.context_.transition(destination,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            VkImageBlit second=blit;second.srcSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};rect({},mid,second.srcOffsets);
            vkCmdBlitImage(self.context_.commands(),mid->image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,destination->image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&second,filter);
        }else vkCmdBlitImage(cmd,source->image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,destination->image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&blit,filter);
        auto& f=self.current();f.retained.push_back(std::move(op->source));f.retained.push_back(std::move(op->destination));f.retained.push_back(std::move(op->intermediate));
    };
    if(hooks_.post)hooks_.post(hooks_.owner,run,op);else run(op);
    return {};
}
void TypedFrame::synchronize(){}
void TypedFrame::record_pass(void* p){std::unique_ptr<Pass> pass(static_cast<Pass*>(p));pass->frame->record(*pass);}

// ---- recording ------------------------------------------------------------------------------------------------------
TypedFrame::Pools& TypedFrame::current(){
    const auto epoch=context_.recording_epoch();
    if(in_flight_.empty()||in_flight_.back().epoch!=epoch){in_flight_.emplace_back();in_flight_.back().epoch=epoch;}
    return in_flight_.back();
}
VkDescriptorSet TypedFrame::allocate_set(){
    auto& f=current();
    for(;;){
        if(f.used<f.pools.size()){
            VkDescriptorSetAllocateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};info.descriptorPool=f.pools[f.used];info.descriptorSetCount=1;info.pSetLayouts=&set_layout_;
            VkDescriptorSet set{};if(vkAllocateDescriptorSets(context_.device(),&info,&set)==VK_SUCCESS){++f.sets;return set;}
            ++f.used;continue;
        }
        VkDescriptorPool pool{};
        if(!spare_pools_.empty()){pool=spare_pools_.back();spare_pools_.pop_back();}
        else{
            const VkDescriptorPoolSize sizes[]{{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,256},{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,256*DynamicCount},
                                               {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,256*SamplerCount}};
            VkDescriptorPoolCreateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};info.maxSets=256;info.poolSizeCount=3;info.pPoolSizes=sizes;
            require(vkCreateDescriptorPool(context_.device(),&info,nullptr,&pool),"Create typed descriptor pool");
        }
        f.pools.push_back(pool);f.used=unsigned(f.pools.size()-1u);
    }
}
VkRenderPass TypedFrame::compatible_pass(VkFormat colour,VkSampleCountFlagBits samples,VkFormat depth){
    const auto key=std::uint64_t(colour)|std::uint64_t(samples)<<24|std::uint64_t(depth)<<32;
    if(auto i=passes_.find(key);i!=passes_.end())return i->second;
    // Compatible with Context::render_pass: the same attachments (formats, samples, count), subpass and dependencies
    // (render pass compatibility includes the dependencies); only used for pipeline creation.
    VkAttachmentDescription a[2]{};
    const VkFormat formats[2]{colour,depth};
    for(unsigned i=0;i<2u;++i){a[i].format=formats[i];a[i].samples=samples;a[i].loadOp=a[i].stencilLoadOp=VK_ATTACHMENT_LOAD_OP_LOAD;
        a[i].storeOp=a[i].stencilStoreOp=VK_ATTACHMENT_STORE_OP_STORE;
        a[i].initialLayout=a[i].finalLayout=i==1u?VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;}
    VkAttachmentReference c{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL},z{1,VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sub{};sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;sub.colorAttachmentCount=1;sub.pColorAttachments=&c;
    if(depth!=VK_FORMAT_UNDEFINED)sub.pDepthStencilAttachment=&z;
    VkSubpassDependency dependencies[2]{};dependencies[0].srcSubpass=VK_SUBPASS_EXTERNAL;dependencies[0].dstSubpass=0;
    dependencies[1].srcSubpass=0;dependencies[1].dstSubpass=VK_SUBPASS_EXTERNAL;
    for(auto& d:dependencies){d.srcStageMask=d.dstStageMask=VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;d.srcAccessMask=VK_ACCESS_MEMORY_WRITE_BIT;
        d.dstAccessMask=VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;}
    VkRenderPassCreateInfo info{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};info.attachmentCount=depth!=VK_FORMAT_UNDEFINED?2u:1u;info.pAttachments=a;
    info.subpassCount=1;info.pSubpasses=&sub;info.dependencyCount=2;info.pDependencies=dependencies;
    VkRenderPass pass{};require(vkCreateRenderPass(context_.device(),&info,nullptr,&pass),"Create typed render pass");
    passes_.emplace(key,pass);return pass;
}
VkPipeline TypedFrame::pipeline(const TypedResources::Material& m,std::uint32_t program_index,const TypedVertexInput& input,VkFormat colour,
                                VkSampleCountFlagBits samples,VkFormat depth,bool mirrored,t::Topology prim,bool sample_shading,bool reference){
    const auto& program=typed_shaders::Programs[program_index];
    const auto fragment=sample_shading&&program.fragment_sample!=~0u?program.fragment_sample:program.fragment;
    // Different material keys can link exactly the same stages. Raster state,
    // vertex layout and render target still have to match before sharing a pipeline.
    const auto state=reference?fnv(m.raster_hash,&m.program_key,sizeof m.program_key):m.raster_hash;
    const auto shaders=reference?std::uint64_t(program.key):(std::uint64_t(program.vertex)<<32u)|fragment;
    std::uint64_t key=fnv(state,&input.hash,sizeof input.hash);
    const std::uint64_t extra[]{std::uint64_t(colour),std::uint64_t(samples),std::uint64_t(depth),mirrored?1u:0u,std::uint64_t(prim),shaders,reference&&sample_shading?1u:0u};
    key=fnv(key,extra,sizeof extra);
    if(auto i=pipelines_.find(key);i!=pipelines_.end())return i->second;
    const auto inputs_read=programs_->inputs[program.vertex];
    VkPipelineShaderStageCreateInfo shader[2]{{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO},{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
    shader[0].stage=VK_SHADER_STAGE_VERTEX_BIT;shader[0].module=programs_->modules[program.vertex];shader[0].pName="main";
    shader[1].stage=VK_SHADER_STAGE_FRAGMENT_BIT;shader[1].pName="main";
    shader[1].module=programs_->modules[fragment];
    // Vertex input: the layout's attributes the program reads; every other read location takes the zero buffer (binding 2).
    std::vector<VkVertexInputBindingDescription> bindings;std::vector<VkVertexInputAttributeDescription> attributes;
    for(std::uint32_t s=0;s<input.streams;++s)bindings.push_back({s,input.strides[s],VK_VERTEX_INPUT_RATE_VERTEX});
    for(const auto& a:input.attributes)if(inputs_read>>a.location&1u)attributes.push_back(a);
    const std::uint32_t missing=inputs_read&~input.present;
    if(missing){bindings.push_back({2u,0u,VK_VERTEX_INPUT_RATE_VERTEX});
        for(std::uint32_t l=0;l<TypedLocationCount;++l)if(missing>>l&1u)attributes.push_back({l,2u,VK_FORMAT_R32G32B32A32_SFLOAT,0u});}
    VkPipelineVertexInputStateCreateInfo vertex{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vertex.vertexBindingDescriptionCount=std::uint32_t(bindings.size());vertex.pVertexBindingDescriptions=bindings.data();
    vertex.vertexAttributeDescriptionCount=std::uint32_t(attributes.size());vertex.pVertexAttributeDescriptions=attributes.data();
    VkPipelineInputAssemblyStateCreateInfo assembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};assembly.topology=topology(prim);
    VkPipelineViewportStateCreateInfo viewport{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};viewport.viewportCount=viewport.scissorCount=1;
    const auto& r=m.desc.raster;
    VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.polygonMode=r.fill==t::Fill::Wireframe&&context_.wireframe_supported()?VK_POLYGON_MODE_LINE:VK_POLYGON_MODE_FILL;
    raster.frontFace=VK_FRONT_FACE_CLOCKWISE;   // the D3D9 winding (the programs negate y, as the compatibility device's)
    auto cull=r.cull==t::Cull::None?VK_CULL_MODE_NONE:r.cull==t::Cull::CounterClockwise?VK_CULL_MODE_BACK_BIT:VK_CULL_MODE_FRONT_BIT;
    if(mirrored&&cull!=VK_CULL_MODE_NONE)cull=cull==VK_CULL_MODE_BACK_BIT?VK_CULL_MODE_FRONT_BIT:VK_CULL_MODE_BACK_BIT;
    raster.cullMode=cull;raster.depthBiasEnable=r.depth_bias!=0.f;raster.lineWidth=1.f;
    VkPipelineMultisampleStateCreateInfo multisample{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};multisample.rasterizationSamples=samples;
    VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ds.depthTestEnable=r.depth_test&&depth!=VK_FORMAT_UNDEFINED;ds.depthWriteEnable=r.depth_write&&depth!=VK_FORMAT_UNDEFINED;ds.depthCompareOp=compare(r.depth_comparison);
    ds.stencilTestEnable=r.stencil&&depth!=VK_FORMAT_UNDEFINED;
    auto face=[&](const t::StencilFace& f){VkStencilOpState s{};s.failOp=stencil(f.fail);s.depthFailOp=stencil(f.depth_fail);s.passOp=stencil(f.pass);
        s.compareOp=compare(f.comparison);s.compareMask=r.stencil_read_mask;s.writeMask=r.stencil_write_mask;s.reference=r.stencil_reference;return s;};
    ds.front=face(r.front);ds.back=face(r.back);
    VkPipelineColorBlendAttachmentState blend{};blend.blendEnable=r.blend;blend.colorWriteMask=r.colour_write&15u;
    blend.srcColorBlendFactor=blend.srcAlphaBlendFactor=blend_factor(r.source_blend);
    blend.dstColorBlendFactor=blend.dstAlphaBlendFactor=blend_factor(r.destination_blend);
    blend.colorBlendOp=blend.alphaBlendOp=blend_op(r.blend_operation);
    VkPipelineColorBlendStateCreateInfo blending{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};blending.attachmentCount=1;blending.pAttachments=&blend;
    const VkDynamicState dynamics[]{VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR,VK_DYNAMIC_STATE_DEPTH_BIAS,VK_DYNAMIC_STATE_BLEND_CONSTANTS};
    VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};dynamic.dynamicStateCount=4;dynamic.pDynamicStates=dynamics;
    VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    info.stageCount=2;info.pStages=shader;info.pVertexInputState=&vertex;info.pInputAssemblyState=&assembly;info.pViewportState=&viewport;
    info.pRasterizationState=&raster;info.pMultisampleState=&multisample;info.pDepthStencilState=&ds;info.pColorBlendState=&blending;
    info.pDynamicState=&dynamic;info.layout=layout_;info.renderPass=compatible_pass(colour,samples,depth);
    VkPipeline p{};require(vkCreateGraphicsPipelines(context_.device(),context_.compute_pipeline_cache(),1,&info,nullptr,&p),"Create typed pipeline");
    pipelines_.emplace(key,p);++stats_.pipelines;++stats_.late_pipelines;
    return p;
}
void TypedFrame::record(Pass& pass){
    // Targets: the back buffer target is the device's frame image (and its PC-screen rectangle).
    Target target{};float sx=1.f,sy=1.f,ox=0.f,oy=0.f,tw=0.f,th=0.f,ui_side=0.f;
    const bool back=(pass.colour&&pass.colour->back_buffer)||(pass.depth&&pass.depth->back_buffer);
    if(back){
        BackBuffer b;if(!hooks_.back_buffer||!hooks_.back_buffer(hooks_.owner,b)){++stats_.dropped;return;}
        if(b.target.motion){++stats_.dropped;return;}   // the FSR temporal pass has other attachments: not this pass's
        target=b.target;tw=float(b.pc_width);th=float(b.pc_height);sx=b.width/tw;sy=b.height/th;ox=b.x;oy=b.y;
        // The 2D layer (PassDesc::ui_layer), as VulkanD3D9Device places pretransformed 2D draws: the 4:3 rectangle
        // centred in a wide image, or the whole width as the PC units [-side, 640 + side] for the full-width HUD (a
        // pass over the whole PC width) and the full-frame layer.
        if(pass.desc.ui_layer){
            const auto& pv=pass.desc.viewport;
            const bool whole=pv.x==0u&&(pv.width==0u||pv.width==b.pc_width);
            const float extended=b.height>0.f?(b.width*th/b.height-tw)*.5f:0.f;
            if(pass.desc.ui_full_frame)ui_side=std::max(0.f,extended);
            else if(b.ui_rect){
                ox=b.x+std::floor((b.width-b.height*4.f/3.f)*.5f);sx=b.height*4.f/3.f/tw;
                if(b.ui_full&&whole)ui_side=std::max(0.f,extended);
            }
            if(ui_side>0.f){ox=b.x;sx=b.width/(tw+2.f*ui_side);}
        }
    }
    if(pass.colour&&!pass.colour->back_buffer){target.colour=pass.colour->colour->image;target.face=pass.desc.colour.face;
        if(!back){tw=float(pass.colour->desc.width);th=float(pass.colour->desc.height);}}
    // An invalid depth view is no depth attachment, the back buffer's included.
    if(!pass.depth)target.depth=nullptr;
    else if(!pass.depth->back_buffer)target.depth=pass.depth->depth?pass.depth->depth->image:nullptr;
    if(!target.colour){++stats_.dropped;return;}
    // Sampled images to their shader layout before the render pass (no barrier inside it).
    for(auto& item:pass.items){
        for(const auto* m:item.draws.distinct)for(const auto& tx:m->textures)if(tx)context_.transition(tx->image,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        for(const auto& b:item.draws.bindings)for(const auto* tx:b)if(tx)context_.transition(tx->image,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }
    context_.transition(dummy_2d_,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);context_.transition(dummy_cube_,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    // Query issues: a pool index each, reset outside the render pass (the retire listener frees them).
    std::vector<std::uint32_t> issue_index;
    for(const auto& item:pass.items)if(item.kind==Pass::Kind::Query&&item.begin){
        if(free_query_indices_.empty()){issue_index.push_back(~0u);continue;}
        const auto k=free_query_indices_.back();free_query_indices_.pop_back();issue_index.push_back(k);
        context_.end_pass();vkCmdResetQueryPool(context_.commands(),query_pool_,k,1);
    }
    context_.target(target,false);
    if(pass.desc.clear_colour||pass.desc.clear_depth||pass.desc.clear_stencil){
        const auto& k=pass.desc.colour_value;auto byte=[](float v){return std::uint32_t(std::clamp(v,0.f,1.f)*255.f+.5f);};
        const std::uint32_t argb=byte(k[3])<<24|byte(k[0])<<16|byte(k[1])<<8|byte(k[2]);
        context_.clear(target,(pass.desc.clear_colour?1u:0u)|(pass.desc.clear_depth&&target.depth?2u:0u)|(pass.desc.clear_stencil&&target.depth?4u:0u),
            argb,pass.desc.depth_value,pass.desc.stencil_value);
    }
    const auto cmd=context_.commands();
    const auto& v=pass.desc.viewport;
    // With the full-width 2D layer's sides the pass covers the PC units [x - side, x + width + side].
    const float vw=(v.width?float(v.width):tw)+2.f*ui_side,vh=v.height?float(v.height):th,vx=float(v.x)-ui_side;
    const VkViewport vp{ox+(vx+ui_side)*sx,oy+float(v.y)*sy,vw*sx,vh*sy,pass.desc.depth_min,pass.desc.depth_max};
    vkCmdSetViewport(cmd,0,1,&vp);
    VkRect2D sc{{std::int32_t(vp.x),std::int32_t(vp.y)},{std::uint32_t(vp.width),std::uint32_t(vp.height)}};
    if(pass.desc.scissor_enabled){const auto& r=pass.desc.scissor;
        sc={{std::int32_t(ox+float(r.x)*sx),std::int32_t(oy+float(r.y)*sy)},{std::uint32_t(float(r.width)*sx),std::uint32_t(float(r.height)*sy)}};}
    vkCmdSetScissor(cmd,0,1,&sc);
    const float engine[4]{vx,float(v.y),vw,vh};abi::GpuPass gpass;abi::convert(pass.block,vp.width,vp.height,engine,gpass);
    // Vulkan's compatibility draws apply the half-pixel offset before output scaling.
    gpass.viewport_fix[0]=vw>0.f?1.f/vw:0.f;
    gpass.viewport_fix[1]=vh>0.f?1.f/vh:0.f;
    const auto pass_slice=context_.allocate(&gpass,sizeof gpass,256);
    const auto colour_format=target.colour->format;const auto samples=target.colour->samples;
    const bool sample_pass=back&&pass.colour&&pass.colour->back_buffer&&samples!=VK_SAMPLE_COUNT_1_BIT&&context_.sample_shading()&&
        enhancements::transparency_aa()!=enhancements::TransparencyAa::Off;
    const auto depth_format=target.depth?target.depth->format:VK_FORMAT_UNDEFINED;
    auto records=[&](std::uint32_t count,auto&& fill,std::uint32_t stride=RecordStride){
        const auto bytes=std::size_t(std::max(count,1u))*stride;
        const auto slice=context_.allocate(nullptr,bytes,256);
        auto* out=static_cast<std::uint8_t*>(slice.mapped);std::memset(out,0,bytes);
        for(std::uint32_t k=0;k<count;++k)fill(k,out+std::size_t(k)*stride);
        return slice;
    };
    std::size_t issue=0;std::uint32_t open_index=~0u;
    for(auto& item:pass.items){
        if(item.kind==Pass::Kind::Query){   // samples passed between begin and end, in this pass's order
            if(item.begin){
                open_index=issue<issue_index.size()?issue_index[issue]:~0u;++issue;
                if(open_index!=~0u)vkCmdBeginQuery(cmd,query_pool_,open_index,0);
            }else if(open_index!=~0u){
                vkCmdEndQuery(cmd,query_pool_,open_index);
                const double scale=back?double(vp.width)*double(vp.height)/(double(vw)*double(vh)):1.0;
                const double density=scale*double(samples);
                current().queries.push_back({open_index,item.query,item.generation,density>0.0?density:1.0});
                open_index=~0u;
            }
            continue;
        }
        auto& d=item.draws;
        const bool repack_materials=OR2_ENV_ON("OR2_TYPED_MATERIAL_PACK_REFERENCE");
        const auto materials=records(std::uint32_t(d.distinct.size()),[&](std::uint32_t k,std::uint8_t* out){
            const auto& material=*d.distinct[k];
            if(repack_materials){
                abi::GpuMaterial block;
                abi::pack_material(material.desc,material.cube_mask,block,pass.block.reflection_alpha);
                std::memcpy(out,&block,sizeof block);
            }else abi::write_material(material.packed,material.desc,pass.block.reflection_alpha,out);
        });
        Slice instances{},transforms{},colours{},texcoords{},palettes{};
        const t::ModelSubmission* model=item.kind==Pass::Kind::Models?static_cast<const t::ModelSubmission*>(item.payload.get()):nullptr;
        if(model){
            const auto& s=*model;
            transforms=records(std::uint32_t(s.transforms.size()),[&](std::uint32_t k,std::uint8_t* out){abi::GpuTransform g;abi::convert(s.transforms[k],g);std::memcpy(out,&g,sizeof g);},TransformStride);
            colours=records(std::uint32_t(s.colours.size()),[&](std::uint32_t k,std::uint8_t* out){abi::GpuColour g;abi::convert(s.colours[k],g);std::memcpy(out,&g,sizeof g);});
            texcoords=records(std::uint32_t(s.texture_coordinates.size()),[&](std::uint32_t k,std::uint8_t* out){std::memcpy(out,s.texture_coordinates[k].matrices.data(),256);});
            palettes=records(std::uint32_t(s.palettes.size()),[&](std::uint32_t k,std::uint8_t* out){
                const auto& m=s.palettes[k].object_relative;for(std::size_t j=0;j<m.size()&&j<4u;++j)std::memcpy(out+j*64u,m[j].data(),64u);});
            instances=records(std::uint32_t(s.instances.size()),[&](std::uint32_t k,std::uint8_t* out){
                const auto& x=s.instances[k];abi::GpuInstance g{};g.transform=x.transform;g.colour=x.colour;g.palette_first=x.palette==t::NoIndex?0u:x.palette;
                g.palette_count=x.palette==t::NoIndex?0u:std::uint32_t(s.palettes[x.palette].object_relative.size());
                g.texture_coordinates=x.texture_coordinates;g.animation_frame=x.animation_frame;
                g.flags=(x.style.mirrored?abi::Mirrored:0u)|(x.style.near_glass?abi::NearGlass:0u)|(x.style.near_part?abi::NearPart:0u)|
                        (x.style.reflection_sky?abi::ReflectionSky:0u)|(x.style.reflection_sky_fade?abi::ReflectionSkyFade:0u);
                g.weights[0]=x.animation_weights[0];g.weights[1]=x.animation_weights[1];std::memcpy(out,&g,sizeof g);});
        }else if(item.kind!=Pass::Kind::Sprites){
            const auto* tr=item.kind==Pass::Kind::Particles?&static_cast<const t::ParticleSubmission*>(item.payload.get())->transforms
                                                         :&static_cast<const t::ShadowSubmission*>(item.payload.get())->transforms;
            transforms=records(std::uint32_t(tr->size()),[&](std::uint32_t k,std::uint8_t* out){abi::GpuTransform g;abi::convert((*tr)[k],g);std::memcpy(out,&g,sizeof g);},TransformStride);
        }
        auto zero=[&](Slice& s,std::uint32_t stride=RecordStride){if(!s.buffer)s=records(0u,[](std::uint32_t,std::uint8_t*){},stride);};
        zero(instances);zero(transforms,TransformStride);zero(colours);zero(texcoords);zero(palettes);
        // One descriptor set per distinct (material, bindings): images; the uniform tables are dynamic ranges.
        std::unordered_map<std::uint64_t,VkDescriptorSet> sets;
        auto set_for=[&](const TypedResources::Material* m,const std::array<const TypedResources::TextureRecord*,4>* override)->VkDescriptorSet{
            std::array<const TypedResources::TextureRecord*,4> tx{};
            for(unsigned s=0;s<4u;++s)tx[s]=override&&(*override)[s]?(*override)[s]:m->textures[s].get();
            std::uint64_t key=fnv(FnvBasis,tx.data(),sizeof tx);key=fnv(key,m->samplers.data(),sizeof m->samplers);
            if(auto i=sets.find(key);i!=sets.end())return i->second;
            const auto set=allocate_set();
            VkDescriptorBufferInfo buffers[7]{{pass_slice.buffer,pass_slice.offset,sizeof gpass},
                {instances.buffer,instances.offset,RecordStride},{transforms.buffer,transforms.offset,TransformStride},{colours.buffer,colours.offset,RecordStride},
                {materials.buffer,materials.offset,RecordStride},{texcoords.buffer,texcoords.offset,256},{palettes.buffer,palettes.offset,256}};
            VkDescriptorImageInfo images[SamplerCount]{};
            for(unsigned k=0;k<SamplerCount;++k){
                const unsigned stage=k%6u;const bool cube=k>=6u;
                const auto* x=stage<4u?tx[stage]:nullptr;const bool use=x&&x->cube==cube;
                images[k]={use?m->samplers[stage]:dummy_sampler_,use?x->image->view:(cube?dummy_cube_:dummy_2d_)->view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
            }
            VkWriteDescriptorSet writes[3]{};
            writes[0]={VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,nullptr,set,UboPass,0,1,VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,nullptr,buffers,nullptr};
            writes[1]={VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,nullptr,set,UboInstance,0,DynamicCount,VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,nullptr,buffers+1,nullptr};
            writes[2]={VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,nullptr,set,SamplerFirst,0,SamplerCount,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,images,nullptr,nullptr};
            vkUpdateDescriptorSets(context_.device(),3,writes,0,nullptr);
            sets.emplace(key,set);return set;
        };
        VkPipeline bound_pipeline{};
        const bool pipeline_reference=OR2_ENV_ON("OR2_TYPED_VK_PIPELINE_REFERENCE");
        const bool pipeline_census=OR2_ENV_ON("OR2_TYPED_VK_PIPELINE_CENSUS");
        std::tuple<const TypedResources::Material*,const TypedVertexInput*,std::uint32_t,bool,t::Topology> last_pipeline_request{};
        auto draw_state=[&](const TypedResources::Material* m,std::uint32_t program_index,const TypedVertexInput& input,bool mirrored,t::Topology prim,VkDescriptorSet set,
                            std::uint32_t instance,std::uint32_t transform,std::uint32_t colour,std::uint32_t material,std::uint32_t texcoord,std::uint32_t palette){
            const auto request=std::make_tuple(m,&input,program_index,mirrored,prim);
            if(pipeline_reference||request!=last_pipeline_request){
                // transparency_supersampling: a real alpha test on the multisampled back buffer runs per sample.
                const auto& r=m->desc.raster;
                const bool sample=sample_pass&&r.alpha_test&&r.alpha_comparison!=t::Compare::Always&&!(r.alpha_comparison==t::Compare::GreaterEqual&&r.alpha_reference==0u);
                const auto p=pipeline(*m,program_index,input,colour_format,samples,depth_format,mirrored,prim,sample,pipeline_reference);
                if(pipeline_census)++stats_.pipeline_searches;
                last_pipeline_request=request;
                if(p!=bound_pipeline){vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,p);bound_pipeline=p;
                    vkCmdSetDepthBias(cmd,r.depth_bias*16777215.f,0.f,0.f);vkCmdSetBlendConstants(cmd,pass.desc.blend_constant.data());}
            }else if(pipeline_census)++stats_.pipeline_reuses;
            const std::uint32_t offsets[DynamicCount]{instance*RecordStride,transform*TransformStride,colour*RecordStride,material*RecordStride,texcoord*RecordStride,palette*RecordStride};
            vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,layout_,0,1,&set,DynamicCount,offsets);
        };
        if(model){
            const auto& s=*model;
            const bool count_programs=OR2_ENV_ON("OR2_TYPED_MODEL_PROGRAM_CENSUS");
            const auto& commands=s.draw_commands();
            for(std::size_t k=0;k<commands.size();++k){
                const auto& dr=commands[k];const auto& x=s.instances[dr.instance];
                const auto* m=d.distinct[d.materials[k]];const auto* mesh=d.meshes[k];const auto* morph=d.morphs[dr.instance];
                const auto set=set_for(m,x.bindings==t::NoIndex?nullptr:&d.bindings[x.bindings]);
                draw_state(m,d.programs[k],mesh->input,x.style.mirrored,dr.topology,set,dr.instance,x.transform,x.colour==t::NoIndex?0u:x.colour,d.materials[k],
                    x.texture_coordinates==t::NoIndex?0u:x.texture_coordinates,x.palette==t::NoIndex?0u:x.palette);
                const auto& f0=mesh->frames[x.animation_frame];
                const auto& f1=mesh->input.streams>1u?(morph?morph->frames[0]:mesh->frames[(x.animation_frame+1u)%mesh->frame_count]):f0;
                const VkBuffer buffers[3]{f0->buffer,f1->buffer,zero_vertices_->buffer};const VkDeviceSize offsets[3]{0,0,0};
                vkCmdBindVertexBuffers(cmd,0,3,buffers,offsets);
                context_.retain(f0);context_.retain(f1);context_.retain(mesh->indices);
                vkCmdBindIndexBuffer(cmd,mesh->indices->buffer,0,VK_INDEX_TYPE_UINT16);
                vkCmdDrawIndexed(cmd,dr.index_count,1,dr.first_index,dr.base_vertex,0);++stats_.draws;
                if(count_programs)model_programs_.record(pass.desc,pass.block,back,typed_shaders::Programs[d.programs[k]].key,
                    dr,x,m->desc);
            }
        }else{
            auto list=[&](const auto& s,auto topology_of,auto transform_of){
                using V=typename std::decay_t<decltype(s.vertices)>::value_type;
                const auto vertices=context_.allocate(s.vertices.data(),s.vertices.size()*sizeof(V),16);
                for(std::size_t k=0;k<s.draws.size();++k){
                    const auto& dr=s.draws[k];const auto* m=d.distinct[d.materials[k]];
                    const auto set=set_for(m,&d.bindings[k]);
                    draw_state(m,d.programs[k],m->input,false,topology_of(dr),set,0u,transform_of(dr),0u,d.materials[k],0u,0u);
                    const VkBuffer buffers[3]{vertices.buffer,vertices.buffer,zero_vertices_->buffer};const VkDeviceSize offsets[3]{vertices.offset,vertices.offset,0};
                    vkCmdBindVertexBuffers(cmd,0,3,buffers,offsets);
                    vkCmdDraw(cmd,dr.vertex_count,1,dr.first_vertex,0);++stats_.draws;
                }
            };
            if(item.kind==Pass::Kind::Sprites)list(*static_cast<const t::SpriteSubmission*>(item.payload.get()),[](const t::SpriteDraw& dr){return dr.topology;},[](const t::SpriteDraw&){return 0u;});
            else if(item.kind==Pass::Kind::Particles)list(*static_cast<const t::ParticleSubmission*>(item.payload.get()),[](const t::ParticleDraw& dr){return dr.topology;},[](const t::ParticleDraw& dr){return dr.transform;});
            else list(*static_cast<const t::ShadowSubmission*>(item.payload.get()),[](const t::ShadowDraw&){return t::Topology::Triangles;},[](const t::ShadowDraw& dr){return dr.transform;});
        }
    }
    context_.retain(zero_vertices_);
    // The CPU records, payloads and images stay until this recording retires.
    auto& f=current();
    for(auto& r:pass.retain)f.retained.push_back(std::move(r));
    for(auto& item:pass.items)f.retained.push_back(std::move(item.payload));
    f.retained.push_back(std::move(pass.colour));f.retained.push_back(std::move(pass.depth));
}
}
