#include "platform/diagnostic_wireframe.hpp"
#include "platform/gameplay_diagnostics.hpp"
#include "platform/pc_compatibility_draw_trace.hpp"
#include "vk_d3d9.hpp"
#include "vk_strict_census.hpp"
#include "render/typed_backend.hpp"
#include "render/typed_policy.hpp"
#include "render/typed_viewport.hpp"
#include "platform/performance_trials.hpp"
#include "platform/glow_capture.hpp"
#include "system/port_fault.hpp"
#include "system/race_load_guard.hpp"
#include "system/dev_hooks.hpp"
#include "enhancements/fsr_motion.hpp"
#include "enhancements/hud_widescreen.hpp"
#include "enhancements/tweaks.hpp"
#ifdef OR2_FSR_FRAMEGEN
#include "enhancements/frame_generation_vulkan.hpp"
#endif
#ifdef OR2_VK_FSR
#include "enhancements/fsr_vulkan.hpp"
#ifdef OR2_FSR4_VULKAN
#include "enhancements/fsr4_vulkan.hpp"
#endif
#ifdef OR2_DLSS_VULKAN
#include "enhancements/dlss_vulkan.hpp"
#endif
#endif
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <chrono>
#include <cstdlib>
#include <cstdio>
#if defined(_MSC_VER)
#include <intrin.h>
extern "C" char __ImageBase;
#endif
namespace outrun::render {
using namespace vulkan;
using namespace platform::d3d9;
namespace {
// The index of the lowest set bit of a non-zero mask (MSVC has no __builtin_ctz).
inline unsigned lowest_set_bit(unsigned mask){
#if defined(_MSC_VER)
    unsigned long i;_BitScanForward(&i,mask);return unsigned(i);
#else
    return unsigned(__builtin_ctz(mask));
#endif
}
}
#include "vk_fsr.inc"
bool VulkanD3D9Device::default_frame_queries(){
#ifdef OR2_PS5_PAYLOAD
    return false;
#else
    static const bool on=[]{const char* v=std::getenv("OR2_VK_FRAME_QUERIES");return v&&*v&&*v!='0';}();return on;
#endif
}
VulkanD3D9Device::VulkanD3D9Device(Context& context,unsigned w,unsigned h,bool frame_queries):PcSoftD3D9Device(w,h,RasterStorage::Gpu),context_(context),frame_queries_(frame_queries){
    if constexpr(platform::gameplay_diag::Built){
        platform::gameplay_diag::wireframe_supported=context_.wireframe_supported();
        if(!context_.wireframe_supported())platform::gameplay_diag::command("diag wireframe off");
        ++platform::gameplay_diag::configuration_revision;
    }
    static_assert(sizeof(Vertex)==180,"Vulkan vertex layout must match recovered vertex records");
#ifdef OR2_PS5_PAYLOAD
    cpu_preparation_profile.enabled=true;
#endif
    if(const char* value=vulkan::env("VK_CPU_SAMPLES"))cpu_preparation_profile.enabled=std::strtol(value,nullptr,10)!=0;
    // Resident-bank caches are keyed by monotonic D3D handles. Their iteration
    // order never controls rendering; lookups must not grow as a tree walk
    // for every stream and texture in a long draw-distance scene.
    geometry_.reserve(2048);images_.reserve(2048);index_ranges_.reserve(1024);
    native_layouts_.reserve(256);depths_.reserve(32);draw_pipelines_.reserve(1024);
    retire_listener_=context_.add_retire_listener([this](std::uint64_t epoch,const std::vector<std::uint64_t>& samples){retire_queries(epoch,samples);});
    resize_back_buffer(w,h);dummy2d_=context_.image(1,1);dummycube_=context_.image(1,1,1,6);
    const unsigned char black[4]{0,0,0,255};context_.upload(dummy2d_,0,0,black,4);
    for(unsigned f=0;f<6;++f)context_.upload(dummycube_,f,0,black,4);
    context_.clear({back_,back_depth_},7,0xff000000,1,0);
}
VulkanD3D9Device::~VulkanD3D9Device(){
    // Publications may outlive the device and retire through the transport: it stays allocated, detached.
    if(scene_transport_)scene_transport_->detach();
    try{context_.finish();}catch(...){OR2_PORT_FAULT();}context_.remove_retire_listener(retire_listener_);}
platform::native_course_api::Transport* VulkanD3D9Device::native_course_transport(){
    if(!scene_transport_)scene_transport_=new NativeSceneDeviceTransport<VulkanD3D9Device>(*this);
    return scene_transport_;
}
// One native scene draw with the device's own preparation and recording (the logical arrays hold
// the native image during the batch): no compatibility entry point, catalogue hook or diagnostics.
void VulkanD3D9Device::native_scene_draw(std::int32_t base,std::uint32_t,std::uint32_t start,std::uint32_t count){
    batch_.clear();native_vertices_=false;
    auto sample=cpu_preparation_profile.begin();
    // Checked at registration (native_scene_check) and per commit (native_scene_ready): never a CPU fallback.
    if(!prepare_native(5u,base,start,count))throw std::logic_error("native scene draw left the GPU vertex path");
    sample.mark(CpuPreparationProfile::Prepare);flush(&sample);
}
bool VulkanD3D9Device::native_scene_check(std::uint32_t vs,std::uint32_t declaration_handle,std::uint32_t index_buffer,const std::array<std::uint32_t,4>& vertex_buffers,
        std::uint32_t frames,std::uint32_t stride,std::int32_t base,std::uint32_t,std::uint32_t start,std::uint32_t count){
    const auto saved_vs=vertex_shader,saved_declaration=declaration,saved_indices=indices;const auto saved_streams=streams;
    bool ok=frames>=1u&&frames<=4u;
    for(std::uint32_t f=0;ok&&f<frames;++f){
        vertex_shader=vs;declaration=declaration_handle;indices=index_buffer;streams[0]={vertex_buffers[f],0u,stride};
        if(frames>1u)streams[1]={vertex_buffers[(f+1u)%frames],0u,stride};
        native_check_only_=true;ok=prepare_native(5u,base,start,count);native_check_only_=false;
        // A static draw reading stream 1 would depend on an earlier draw's binding: not admitted.
        if(ok&&frames==1u&&(native_stream_mask_&2u))ok=false;
        native_vertices_=false;
    }
    vertex_shader=saved_vs;declaration=saved_declaration;indices=saved_indices;streams=saved_streams;
    return ok;
}
bool VulkanD3D9Device::native_scene_ready()const{
    static const bool cpu=vulkan::env("CPU_VERTEX")||std::getenv("OR2_DBG_DRAWSTATS")||std::getenv("OR2_DBG_ONLY");
    return !cpu&&!count_only&&targets_consistent();
}
void VulkanD3D9Device::resize_back_buffer(unsigned w,unsigned h){
    if(back_&&back_->width==w&&back_->height==h)return;
    context_.end_pass();back_=context_.image(w,h);back_depth_=context_.image(w,h,1,1,context_.depth_format());
    msaa_colour_.reset();msaa_depth_.reset();fxaa_copy_.reset();
}
namespace {
// Context::prepare_* keys: this device's handles (one device at a time; a new one starts over).
std::uint64_t prepare_key(const void* device,std::uint32_t handle){return (std::uint64_t(reinterpret_cast<std::uintptr_t>(device))<<24)^handle;}
}
std::uint32_t VulkanD3D9Device::create_texture_from_file(const platform::PcTextureFileRequest& request){
    platform::PcAuthoredTextureInfo authored;
    if constexpr(typed::native_renderer_required){
        if(request.archive&&platform::pc_native_archive_texture(request,authored))return add_archive_texture(request,authored);
    }
    if(request.archive&&platform::pc_authored_archive_texture(request,authored)){
        platform::PcDdsTexture format;
        format.format=authored.format;
        if(keep_compressed(format))return add_archive_texture(request,authored);
    }
    strict_census::note(strict_census::TextureFile);
    const auto h=PcSoftD3D9Device::create_texture_from_file(request);
    if(const auto* o=object(h);o&&o->kind==5&&!count_only&&!o->rgba.empty()&&o->texture.width&&o->texture.height&&o->texture.levels)
        context_.prepare_image(prepare_key(this,h),o->texture.width,o->texture.height,o->texture.levels,o->texture.cube?6:1);
    return h;
}
std::uint32_t VulkanD3D9Device::create_vertex_buffer(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e){
    if constexpr(typed::native_renderer_required)return 0u;
    strict_census::note(strict_census::Buffer);
    const auto h=PcSoftD3D9Device::create_vertex_buffer(a,b,c,e);
    if(const auto* o=object(h);o&&!o->bytes.empty()&&!count_only)context_.prepare_buffer(prepare_key(this,h),o->bytes.size());
    return h;
}
std::uint32_t VulkanD3D9Device::create_index_buffer(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e){
    if constexpr(typed::native_renderer_required)return 0u;
    strict_census::note(strict_census::Buffer);
    const auto h=PcSoftD3D9Device::create_index_buffer(a,b,c,e);
    if(const auto* o=object(h);o&&!o->bytes.empty()&&!count_only)context_.prepare_buffer(prepare_key(this,h),o->bytes.size());
    return h;
}
std::uint32_t VulkanD3D9Device::create_immutable_geometry(const platform::PcImmutableBufferSource& source,bool){
    if constexpr(typed::native_renderer_required)return 0u;
    return add_immutable_buffer(source);
}
namespace {
VkFormat block_format(platform::PcDdsTexture::Format f){
    using F=platform::PcDdsTexture::Format;
    return f==F::bc1?VK_FORMAT_BC1_RGBA_UNORM_BLOCK:f==F::bc2?VK_FORMAT_BC2_UNORM_BLOCK:f==F::bc3?VK_FORMAT_BC3_UNORM_BLOCK:VK_FORMAT_UNDEFINED;
}
}
// Port: file textures in BC1..BC3 go to the GPU as their blocks, RGBA8 ones from their file levels, as on the PC's D3D9 device: no
// RGBA8 copy decoded on the CPU and four (BC2/3) or eight (BC1) times less memory. CPU paths
// that read the texels (diagnostic hashes, the reference rasteriser, a lock) make the copy then.
// OR2_VK_RGBA_TEXTURES=1: the RGBA8 copies as before (A/B).
bool VulkanD3D9Device::keep_compressed(const platform::PcDdsTexture& t)const{
    static const bool off=vulkan::env("VK_RGBA_TEXTURES")!=nullptr;
    if(off||count_only||hash_draws)return false;
    // RGBA8 files: their levels are the texels already (no second copy).
    return t.format==platform::PcDdsTexture::Format::rgba8||(context_.compressed_textures()&&block_format(t.format)!=VK_FORMAT_UNDEFINED);
}
bool VulkanD3D9Device::texture_resident_ready(std::uint32_t handle){return !context_.prepare_pending(prepare_key(this,handle));}
bool VulkanD3D9Device::make_texture_resident(std::uint32_t handle){
    const auto* o=object(handle);
    if(o&&o->archive_texture&&!count_only)return bool(texture(handle));
    if(!o||o->kind!=5||count_only||o->texture.faces.empty()||o->texture.faces[0].empty()||o->texture.faces[0][0].data.empty())return false;
    (void)texture(handle);return true;
}
Texture VulkanD3D9Device::typed_sampled_image(std::uint32_t handle){
    return texture(handle);
}
const platform::PcTextureFileRequest* VulkanD3D9Device::deferred_native_texture(std::uint32_t handle){
    auto* record=object(handle);
    return typed::native_renderer_required&&record&&record->kind==5u?record->archive_texture.get():nullptr;
}
bool VulkanD3D9Device::attach_native_texture(std::uint32_t handle,const Texture& image){
    auto* record=object(handle);
    if(!record||!record->archive_texture||!image||image->aspect!=VK_IMAGE_ASPECT_COLOR_BIT||
       image->layers!=(record->texture.cube?6u:1u)||image->levels!=record->texture.levels||
       image->width!=record->texture.width||image->height!=record->texture.height)return false;
    if(!images_.emplace(handle,image).second)return false;
    record->archive_texture.reset();
    return true;
}
const Texture& VulkanD3D9Device::texture(std::uint32_t handle){
    static const Texture empty;auto* o=object(handle);if(!o||o->kind!=5)return empty;
    if(auto it=images_.find(handle);it!=images_.end())return it->second;
    if(o->archive_texture){
        strict_census::note(strict_census::TextureFile);
        if(!materialize_archive_texture(*o))return empty;
    }
    const unsigned layers=o->texture.cube?6:1;
    if(o->rgba.empty()){
        if(!keep_compressed(o->texture))ensure_rgba(o);
        else{
            const bool texels=o->texture.format==platform::PcDdsTexture::Format::rgba8;
            auto t=context_.image(o->texture.width,o->texture.height,o->texture.levels,layers,texels?VK_FORMAT_R8G8B8A8_UNORM:block_format(o->texture.format));
            for(unsigned face=0;face<o->texture.faces.size();++face)for(unsigned level=0;level<o->texture.faces[face].size();++level){
                const auto& blocks=o->texture.faces[face][level].data;if(!blocks.empty())context_.upload(t,face,level,blocks.data(),blocks.size());
            }
            return images_.emplace(handle,std::move(t)).first->second;
        }
    }
    auto t=context_.prepared_image(prepare_key(this,handle),o->texture.width,o->texture.height,o->texture.levels,layers);
    if(!t)t=context_.image(o->texture.width,o->texture.height,o->texture.levels,layers);
    static const bool timing=std::getenv("OR2_ARCADE_TIMING")!=nullptr;   // the slow uploads (HD packs)
    const auto t_upload=std::chrono::steady_clock::now();
    const auto t0=t_upload;
    for(unsigned face=0;face<o->rgba.size();++face)for(unsigned level=0;level<o->rgba[face].size();++level){
        const auto& rgba=o->rgba[face][level];if(!rgba.empty())context_.upload(t,face,level,rgba.data(),rgba.size());
    }
    if(timing){const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
        if(ms>=5.0)std::fprintf(stderr,"[texture_timing] upload %ux%u levels=%u %.1f ms\n",o->texture.width,o->texture.height,o->texture.levels,ms);}
    // system/race_load_guard.hpp: a texture first drawn in a race is uploaded here, on the render thread.
    if(platform::race_load_guard_race()){char what[48];std::snprintf(what,sizeof what,"%ux%u",o->texture.width,o->texture.height);
        platform::race_sync_load("render_texture_upload",what,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t_upload).count());}
    // Port: a file texture's RGBA8 copy is not kept once on the GPU (its file levels stay;
    // ensure_rgba makes the copy again for a CPU path). Only created-empty textures (render
    // targets, the movie, the cube normaliser) are locked, and they keep theirs.
    if(!o->texture.faces.empty()&&!o->texture.faces[0].empty()&&!o->texture.faces[0][0].data.empty()&&!keep_cpu_texels_)
        std::vector<std::vector<std::vector<std::uint8_t>>>().swap(o->rgba);
    return images_.emplace(handle,std::move(t)).first->second;
}
typed::ReflectionAliases VulkanD3D9Device::retain_reflection_images(Texture cube,Texture z){
    if(!cube||!z||cube->layers!=6u||cube->levels!=1u||z->layers!=1u||
       cube->width!=z->width||cube->height!=z->height||
       cube->format!=VK_FORMAT_R8G8B8A8_UNORM||z->format!=context_.depth_format())return {};
    // Face surfaces need ordinary texture metadata. Pixel and depth storage
    // belong to the shared native images, including through frame retirement.
    Object colour;
    colour.kind=5u;
    colour.format=21u;
    colour.width=cube->width;
    colour.height=cube->height;
    colour.texture.cube=true;
    colour.texture.width=cube->width;
    colour.texture.height=cube->height;
    colour.texture.levels=1u;
    colour.texture.faces.resize(6u);
    for(auto& face:colour.texture.faces)face.push_back({cube->width,cube->height,{}});
    typed::ReflectionAliases aliases;
    try{
        aliases.cube=add_object(std::move(colour));
        images_.emplace(aliases.cube,std::move(cube));
        aliases.depth=create_depth_stencil_surface(z->width,z->height,75u,0u,0u,0u);
        if(aliases.depth){
            depths_.emplace(aliases.depth,std::move(z));
            return aliases;
        }
    }catch(...){
        if(aliases.depth)release(aliases.depth);
        if(aliases.cube)release(aliases.cube);
        throw;
    }
    release(aliases.cube);
    return {};
}
Texture VulkanD3D9Device::depth(std::uint32_t handle){
    if(handle==DepthBuffer)return back_depth_;if(!handle)return {};
    if(auto it=depths_.find(handle);it!=depths_.end())return it->second;
    auto* o=object(handle);if(!o||o->kind!=6||o->parent)throw std::runtime_error("Invalid Vulkan depth surface");
    return depths_[handle]=context_.image(o->width,o->height,1,1,context_.depth_format());
}
void VulkanD3D9Device::stretch_rect(std::uint32_t src,const std::int32_t* src_rect,std::uint32_t dst,const std::int32_t* dst_rect,std::uint32_t filter){
    strict_census::note(strict_census::StretchRect);
    if constexpr(typed::native_renderer_required)return;
    if(count_only||src==dst)return;
    if(src_rect||dst_rect){errors.push_back("StretchRect: rectangles are not supported");return;}
    auto surface_image=[this](std::uint32_t handle)->Texture{
        auto* s=object(handle);if(!s||s->kind!=6||!s->parent||s->face||s->level)return {};return texture(s->parent);};
    Texture source,destination;
    if(src==BackBuffer){
        // The scene as drawn so far: the FSR input, or the multisampled image
        // resolved into the back buffer (finish_scene resolves it again).
#ifdef OR2_VK_FSR
        if(fsr_&&fsr_->active&&!layer_2d_)source=fsr_->colour;
#endif
        if(!source){if(msaa_live_)context_.resolve(msaa_colour_,back_);source=back_;}
    }else source=surface_image(src);
    destination=dst==BackBuffer?back_:surface_image(dst);
    if(!source||!destination){errors.push_back("StretchRect: unsupported surface");return;}
    const bool arcade=filter==platform::ArcadeGlowFilter;
    context_.scale(source,destination,filter==2u||arcade,arcade);
}
Target VulkanD3D9Device::target(){
    if(colour_target_==BackBuffer){
#ifdef OR2_VK_FSR
        if(fsr_&&fsr_->active&&!layer_2d_)return {fsr_->colour,fsr_->depth,0,0,fsr_->motion,fsr_->linear_depth,fsr_->reactive};
#endif
        if(msaa_live_){if(depth_target_!=DepthBuffer&&depth_target_)throw std::runtime_error("Multisampled back buffer with separate depth surface");
            return {msaa_colour_,depth_target_?msaa_depth_:Texture{}};}
        return {back_,depth(depth_target_)};
    }
    auto* surface=object(colour_target_);if(!surface||!surface->parent)throw std::runtime_error("Invalid Vulkan colour surface");
    return {texture(surface->parent),depth(depth_target_),surface->face,surface->level};
}
std::uint8_t* VulkanD3D9Device::lock(std::uint32_t handle,std::uint32_t offset,std::uint32_t size,std::uint32_t flags){
    strict_census::note(strict_census::BufferLock);
    if(filling_.erase(handle))context_.cancel_fill(prepare_key(this,handle));
    return PcSoftD3D9Device::lock(handle,offset,size,flags);
}
void VulkanD3D9Device::unlock(std::uint32_t handle){
    invalidate_geometry(handle);
    PcSoftD3D9Device::unlock(handle);
    constexpr std::size_t FillAhead=16u<<10;   // smaller buffers (per-frame dynamic ones) copy at the draw as before
    if(const auto* o=object(handle);o&&o->bytes.size()>=FillAhead&&!count_only){
        context_.prepare_fill(prepare_key(this,handle),o->bytes.data(),o->bytes.size());filling_.insert(handle);}
}
void VulkanD3D9Device::release(std::uint32_t handle){
    // NULL and stale handles destroy nothing. Binding a material from an
    // empty slot must not sweep every resident GPU resource.
    const auto* released=object(handle);if(!released)return;
    const auto kind=released->kind,parent=released->parent;
    if(kind==1u&&filling_.erase(handle))context_.cancel_fill(prepare_key(this,handle));   // a buffer: the copy ahead reads its bytes
    PcSoftD3D9Device::release(handle);if(object(handle))return;
    context_.forget_prepared(prepare_key(this,handle));
    if(kind==2||kind==3){
        last_native_layout_=nullptr;
        for(auto it=native_layouts_.begin();it!=native_layouts_.end();)
            if(!object(std::uint32_t(it->first))||!object(std::uint32_t(it->first>>32)))it=native_layouts_.erase(it);else ++it;
    }
    // Base release can destroy only this object and its parent chain.
    // A cube-face switch destroys a surface every time: scanning all resident
    // geometry/textures here makes reflection cost grow with loaded banks.
    // Recursive parent release dispatches back here; also check the captured
    // parent explicitly. Erasing an already removed entry is harmless.
    // Frame slots retain referenced images/buffers until their fences signal.
    auto erase=[this](std::uint32_t dead){
        images_.erase(dead);depths_.erase(dead);invalidate_geometry(dead);
    };
    erase(handle);
    if(parent&&!object(parent))erase(parent);
}
void VulkanD3D9Device::unlock_rect(std::uint32_t handle){
    strict_census::note(strict_census::TextureUpload);
    auto* s=object(handle);const auto parent=s?s->parent:0;PcSoftD3D9Device::unlock_rect(handle);
    if(!parent||!images_.count(parent))return;s=object(handle);auto* p=object(parent);
    // A compressed image locked: its texels are RGBA8 now (ensure_rgba), the image is made again from them.
    if(images_.at(parent)->format!=VK_FORMAT_R8G8B8A8_UNORM&&images_.at(parent)->format>=VK_FORMAT_BC1_RGB_UNORM_BLOCK&&images_.at(parent)->format<=VK_FORMAT_BC7_SRGB_BLOCK){images_.erase(parent);return;}
    const auto& rgba=p->rgba[s->face][s->level];context_.upload(images_.at(parent),s->face,s->level,rgba.data(),rgba.size());
}
void VulkanD3D9Device::clear(std::uint32_t flags,std::uint32_t colour,float z,std::uint32_t stencil){
    strict_census::note(strict_census::Clear);
    if constexpr(!typed::native_renderer_required){
        if(!count_only)context_.clear(target(),flags,colour,z,stencil);
    }
}
void VulkanD3D9Device::raster(const Vertex* vertices,unsigned count){
    if(count<3)return;batch_rhw_=pretransformed_;
    const float side=pretransformed_?ui_side():0.f;
    auto push=[&](const Vertex& source){batch_.push_back(source);auto& v=batch_.back();   // adjusted in place: one copy
        if(pretransformed_){const float w=1.f/v.pos[3];v.pos[0]=(2*(v.pos[0]+.5f-(soft_viewport_.x-side))/(soft_viewport_.w+2*side)-1)*w;
            v.pos[1]=(1-2*(v.pos[1]+.5f-soft_viewport_.y)/soft_viewport_.h)*w;v.pos[2]*=w;v.pos[3]=w;}
        else{v.pos[0]+=v.pos[3]/soft_viewport_.w;v.pos[1]-=v.pos[3]/soft_viewport_.h;}};
    for(unsigned i=1;i+1<count;++i){push(vertices[0]);push(vertices[i]);push(vertices[i+1]);++triangles_drawn;}
}
std::uint32_t VulkanD3D9Device::draw_indexed_primitive(std::uint32_t type,std::int32_t base,std::uint32_t min,std::uint32_t vertices,std::uint32_t start,std::uint32_t count){
    strict_census::note(strict_census::DrawIndexed);
    if constexpr(typed::native_renderer_required)return 1u;
    if(enhancements::hud_race_scene()){
        ++compat_race_draws_[0];
        if(compat_census_on_){
            const auto* vs=object(vertex_shader);
            const auto* ps=object(pixel_shader);
            const auto first_blob=[](const auto* shader){
                return shader&&!shader->program.blobs.empty()?shader->program.blobs.front():~0u;
            };
            char key[320];
            std::snprintf(key,sizeof key,"indexed type=%u vs_blob=%u ps_blob=%u back=%d depth_write=%u alpha=%u blend=%u stencil=%u colour=%x",
                type,first_blob(vs),first_blob(ps),colour_target_==BackBuffer?1:0,
                render[RS_ZWRITEENABLE],render[RS_ALPHATESTENABLE],render[RS_ALPHABLENDENABLE],
                render[RS_STENCILENABLE],render[RS_COLORWRITEENABLE]);
#if defined(_MSC_VER)
            const auto length=std::strlen(key);
            const auto caller=reinterpret_cast<std::uintptr_t>(_ReturnAddress())-reinterpret_cast<std::uintptr_t>(&__ImageBase);
            std::snprintf(key+length,sizeof key-length," caller_rva=%llx",static_cast<unsigned long long>(caller));
#endif
#if OR2_GAMEPLAY_DIAGNOSTICS
            namespace trace=platform::pc_compatibility_draw_trace;
            if(trace::enabled()){
                const auto length=std::strlen(key);
                const auto& origin=trace::current;
                std::snprintf(key+length,sizeof key-length," origin=%s layer=%u refusal=\"%s\"",
                    origin.origin,origin.layer,origin.refusal);
            }
#endif
            ++compat_census_[key];
        }
    }
    const outrun::platform::gameplay_diag::DrawScope diagnostic_draw(count);if(!diagnostic_draw){return 0u;}
    if(has_immutable_buffers_){
        if(auto* buffer=object(indices))materialize_buffer(*buffer);
        for(const auto& stream:streams)
            if(auto* buffer=object(stream.buffer))materialize_buffer(*buffer);
    }
    diagnostic_draw_bindings();
    std::uint32_t wire_result=0;
    if(outrun::platform::diagnostic_wire_draw(*this,colour_target_==BackBuffer&&vertex_shader!=0&&type>=4u,
        [&]{wire_result=draw_indexed_primitive(type,base,min,vertices,start,count);}))return wire_result;


    catalogue_hook(1,type,0);   // Port: shader catalogue: sweep record / warm before the first draw (pc_soft_d3d9.hpp)
    const auto begin=sample_draw_times_?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
    batch_.clear();native_vertices_=false;
    if(menu_trace_draws_){--menu_trace_draws_;auto* ib=object(indices);auto* vs=object(vertex_shader);auto* ps=object(pixel_shader);
        std::fprintf(stdout,"[vk-menu-draw] type=%u count=%u VS=%u PS=%u target=%x depth=%x z=%u/%u/%u cull=%u colour=%x blend=%u/%u/%u alpha=%u/%u/%u viewport=%.0f,%.0f,%.0f,%.0f\n",
            type,count,vs&&!vs->program.blobs.empty()?vs->program.blobs[0]:999u,ps&&!ps->program.blobs.empty()?ps->program.blobs[0]:999u,
            colour_target_,depth_target_,render[RS_ZENABLE],render[RS_ZWRITEENABLE],render[RS_ZFUNC],render[RS_CULLMODE],render[RS_COLORWRITEENABLE],
            render[RS_ALPHABLENDENABLE],render[RS_SRCBLEND],render[RS_DESTBLEND],render[RS_ALPHATESTENABLE],render[RS_ALPHAREF],render[RS_ALPHAFUNC],
            float(soft_viewport_.x),float(soft_viewport_.y),float(soft_viewport_.w),float(soft_viewport_.h));
        if(ib&&count)for(unsigned k=0;k<3&&2*(std::size_t(start)+k+1)<=ib->bytes.size();++k){std::uint16_t i;std::memcpy(&i,ib->bytes.data()+2*(std::size_t(start)+k),2);Vertex v{};
            if(shade_vertex(i,base,v))std::fprintf(stdout,"[vk-menu-vertex] i=%u clip=%.6g,%.6g,%.6g,%.6g diffuse=%.3g,%.3g,%.3g,%.3g\n",unsigned(i),v.pos[0],v.pos[1],v.pos[2],v.pos[3],v.d[0].x,v.d[0].y,v.d[0].z,v.d[0].w);
        }
    }
    auto sample=cpu_preparation_profile.begin();
    std::uint32_t result;
    if(!count_only&&prepare_native(type,base,start,count)){
        if(draw_profiling_||hash_draws)note_dip_state(count);if(hash_draws)hash_draw(1,{type,std::uint32_t(base),min,vertices,start,count});result=0;
    }else result=prepare_indexed(type,base,min,vertices,start,count);
    const auto prepared=sample_draw_times_?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
    sample.mark(CpuPreparationProfile::Prepare);flush(&sample);
    if(sample_draw_times_){const auto recorded=std::chrono::steady_clock::now();
        vertex_prepare_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(prepared-begin).count();
        command_record_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(recorded-prepared).count();}return result;
}
bool VulkanD3D9Device::prepare_native(std::uint32_t type,std::int32_t base,std::uint32_t start,std::uint32_t count){
    static const bool cpu=vulkan::env("CPU_VERTEX")||std::getenv("OR2_DBG_DRAWSTATS")||std::getenv("OR2_DBG_ONLY");
    if(cpu||!count||(!native_check_only_&&!targets_consistent()))return false;
    auto* ib=object(indices);auto* decl=object(declaration);auto* vs=object(vertex_shader);
    const std::size_t total=type==5?std::size_t(count)+2:type==4?std::size_t(count)*3:0;
    if(!ib||!decl||!vs||vs->kind!=3||vs->program.blobs.size()>32||!total||(std::size_t(start)+total)*2>ib->bytes.size())return false;
    // The index contents change only at Unlock. Keep bounds per submitted
    // range, while validating the current base/streams on every draw below.
    // MinVertexIndex/NumVertices are advisory D3D parameters, not trusted bounds.
    auto* cached=preparation_cache_&&last_index_handle_==indices?last_index_ranges_:nullptr;
    if(!cached){cached=&index_ranges_[indices];last_index_handle_=indices;last_index_ranges_=cached;}
    auto& ranges=*cached;const auto key=(std::uint64_t(start)<<32)|total;
    auto range=ranges.find(key);
    if(range==ranges.end()){
        IndexRange bounds{65535,0};
        for(std::size_t k=start;k<std::size_t(start)+total;++k){std::uint16_t i;std::memcpy(&i,ib->bytes.data()+k*2,2);bounds.low=std::min(bounds.low,unsigned(i));bounds.high=std::max(bounds.high,unsigned(i));}
        index_scan_count+=total;
        // Extended scenery exceeds 256 ranges in one index buffer. Clearing
        // the whole cache made that working set rescan its indices every
        // frame. Keep a bounded larger set and evict only one range at a time.
        if(preparation_cache_){if(ranges.size()>=4096)ranges.erase(ranges.begin());}
        else if(ranges.size()>=256)ranges.clear();
        range=ranges.emplace(key,bounds).first;
    }else ++index_range_hits;
    const auto low=range->second.low,high=range->second.high;
    if(std::int64_t(base)+low<0)return false;
    const auto layout_key=(std::uint64_t(vertex_shader)<<32)|declaration;
    const NativeLayout* layout=last_native_layout_key_==layout_key?last_native_layout_:nullptr;
    if(!layout){
        auto it=native_layouts_.find(layout_key);
        if(it==native_layouts_.end()){
            NativeLayout built;built.blobs.fill(-1);built.blobs[32]=0;
            for(unsigned i=0;i<vs->program.blobs.size();++i)built.blobs[i]=int(vs->program.blobs[i]);
            for(auto& attribute:built.attributes)attribute={4,VK_FORMAT_R32G32B32A32_SFLOAT,0};
            constexpr VkFormat formats[]{VK_FORMAT_R32_SFLOAT,VK_FORMAT_R32G32_SFLOAT,VK_FORMAT_R32G32B32_SFLOAT,VK_FORMAT_R32G32B32A32_SFLOAT,VK_FORMAT_R8G8B8A8_UNORM,VK_FORMAT_R8G8B8A8_USCALED};
            for(const auto& e:decl->elements){
                if(e.stream==platform::PcDeclEndStream)break;
                if(e.type>5||e.stream>=streams.size())return false;
                const unsigned need=e.type<=3?4u*(e.type+1):4u;
                built.ends[e.stream]=std::max(built.ends[e.stream],unsigned(e.offset)+need);built.stream_mask|=1u<<e.stream;
                for(const auto& input:vs->program.inputs)if(input.usage==e.usage&&input.usage_index==e.usage_index){
                    if(input.reg>=16)return false;
                    built.attributes[input.reg]={e.stream,std::uint32_t(formats[e.type]),e.offset};
                    built.blobs[32]&=~(1<<input.reg);if(e.type==4)built.blobs[32]|=1<<input.reg;
                }
            }
            if(native_layouts_.size()>=256){native_layouts_.clear();last_native_layout_=nullptr;}
            it=native_layouts_.emplace(layout_key,std::move(built)).first;
        }
        layout=&it->second;last_native_layout_key_=layout_key;last_native_layout_=layout;
    }
    // The immutable base never receives fragment/render state (flush copies
    // it before adding those). Avoid clearing 1460 bytes for every mesh.
    if(native_state_layout_key_!=layout_key){
        native_state_.vertex_blobs=layout->blobs;native_state_.attributes=layout->attributes;
        native_state_layout_key_=layout_key;
    }
    native_state_.layout=3;native_state_.primitive=type;native_state_.strides={};
    for(unsigned i=0;i<streams.size();++i)if(layout->stream_mask&(1u<<i)){
        const auto& stream=streams[i];auto* buffer=object(stream.buffer);if(!buffer)return false;
        if(std::uint64_t(stream.offset)+std::uint64_t(std::int64_t(base)+high)*stream.stride+layout->ends[i]>buffer->bytes.size())return false;
        native_state_.strides[i]=stream.stride;
    }
    native_stream_mask_=layout->stream_mask;native_vertices_=true;native_base_=base;native_start_=start;native_count_=unsigned(total);pretransformed_=false;return true;
}
void VulkanD3D9Device::invalidate_geometry(std::uint32_t handle){
    for(auto& ref:geometry_refs_)if(ref.handle==handle)ref={};
    if(last_index_handle_==handle){last_index_ranges_=nullptr;last_index_handle_=0;}
    geometry_.erase(handle);index_ranges_.erase(handle);
}
const std::shared_ptr<Buffer>& VulkanD3D9Device::geometry(std::uint32_t handle,unsigned slot){
    auto& ref=geometry_refs_.at(slot);
    if(preparation_cache_&&ref.owner&&ref.handle==handle){context_.retain(*ref.owner);return *ref.owner;}
    auto found=geometry_.find(handle);
    if(found==geometry_.end()){auto* buffer=object(handle);if(!buffer||buffer->bytes.empty())throw std::runtime_error("Invalid Vulkan geometry buffer");
        found=geometry_.emplace(handle,context_.prepared_geometry(prepare_key(this,handle),buffer->bytes.data(),buffer->bytes.size())).first;}
    ref={handle,&found->second};context_.retain(found->second);return found->second;
}
std::uint32_t VulkanD3D9Device::prepare_indexed(std::uint32_t type,std::int32_t base,std::uint32_t min,std::uint32_t vertices,std::uint32_t start,std::uint32_t count){
    // Keep the reference renderer's optional draw filtering/statistics intact.
    static const bool debug=std::getenv("OR2_DBG_DRAWSTATS")||std::getenv("OR2_DBG_ONLY");
    if(debug)return PcSoftD3D9Device::draw_indexed_primitive(type,base,min,vertices,start,count);
    auto* ib=object(indices);auto* ps=object(pixel_shader);if(!ib)return 1;
    ps_=ps&&ps->kind==4?&ps->program:nullptr;
    const std::size_t total=type==5?std::size_t(count)+2:type==4?std::size_t(count)*3:0;
    if(!total||(std::size_t(start)+total)*2>ib->bytes.size())return 1;
    if(draw_profiling_||hash_draws||count_only)note_dip_state(count);if(hash_draws)hash_draw(1,{type,std::uint32_t(base),min,vertices,start,count});
    if(count_only)return 0;
    if(!targets_consistent()){errors.push_back("draw with the depth surface smaller than the render target");return 1;}
    if(!count)return 0;
    auto* decl=object(declaration);auto* vs=object(vertex_shader);if(!decl||!vs||vs->kind!=3)return 1;
    // Resolve declaration streams/input registers and copy constants once per
    // draw, rather than walking bindings and copying 4 KiB for every vertex.
    inputs_.clear();
    for(const auto& e:decl->elements){
        if(e.stream==platform::PcDeclEndStream)break;
        const auto& stream=streams.at(e.stream);auto* buffer=object(stream.buffer);if(!buffer)return 1;
        unsigned registers=0;
        for(const auto& input:vs->program.inputs)if(input.usage==e.usage&&input.usage_index==e.usage_index){
            if(input.reg>=16)return 1;
            registers|=1u<<input.reg;
        }
        inputs_.push_back({&buffer->bytes,std::size_t(stream.offset)+e.offset,stream.stride,e.type,registers});
    }
    std::array<platform::pc_shader::V4,256> constants;
    for(unsigned i=0;i<256;++i)constants[i]={vs_constants[i][0],vs_constants[i][1],vs_constants[i][2],vs_constants[i][3]};
    // All supported game index buffers contain uint16 indices. Allocating the
    // bounded cache once also keeps pointers stable when a new index is shaded.
    if(indexed_vertices_.empty()){indexed_vertices_.resize(65536);vertex_epochs_.resize(65536);}
    if(++vertex_epoch_==0){std::fill(vertex_epochs_.begin(),vertex_epochs_.end(),0);vertex_epoch_=1;}
    batch_.reserve(std::max(batch_.capacity(),std::size_t(count)*3));
    auto index=[&](std::size_t k){std::uint16_t i;std::memcpy(&i,ib->bytes.data()+k*2,2);return i;};
    auto vertex=[&](std::uint16_t i)->const Vertex*{
        if(vertex_epochs_[i]!=vertex_epoch_){
            if(!prepare_vertex(i,base,vs->program,constants.data(),indexed_vertices_[i]))return nullptr;
            vertex_epochs_[i]=vertex_epoch_;
        }return &indexed_vertices_[i];
    };
    for(std::uint32_t p=0;p<count;++p){
        const auto at=std::size_t(start)+(type==5?p:std::size_t(p)*3);
        auto a=index(at),b=index(at+1),c=index(at+2);if(type==5&&(p&1))std::swap(a,b);
        const auto* va=vertex(a);const auto* vb=vertex(b);const auto* vc=vertex(c);
        if(!va||!vb||!vc)return 1;
        clipped_triangle(*va,*vb,*vc);
    }return 0;
}
bool VulkanD3D9Device::prepare_vertex(std::uint16_t index,std::int32_t base,const platform::PcShaderProgram& program,const platform::pc_shader::V4* constants,Vertex& out){
    using namespace platform::pc_shader;
    VsState state;state.C=constants;for(auto& v:state.V)v={0,0,0,1};
    const auto address=std::int64_t(base)+index;if(address<0)return false;
    for(const auto& binding:inputs_){
        const auto at=std::uint64_t(address)*binding.stride+binding.offset;
        const unsigned need=binding.type<=3?4u*(binding.type+1):4u;
        if(at>binding.bytes->size()||need>binding.bytes->size()-at)return false;
        if(!binding.registers)continue;
        const auto* data=binding.bytes->data()+std::size_t(at);V4 value{0,0,0,1};
        if(binding.type<=3)std::memcpy(&value,data,need);
        else if(binding.type==4)value={data[2]/255.f,data[1]/255.f,data[0]/255.f,data[3]/255.f};
        else if(binding.type==5)value={float(data[0]),float(data[1]),float(data[2]),float(data[3])};
        for(unsigned mask=binding.registers;mask;mask&=mask-1)state.V[lowest_set_bit(mask)]=value;
    }
    platform::pc_shader_run_vs(program,state);std::memcpy(out.pos,&state.oPos,16);
    out.d[0]=sat(state.oD[0]);out.d[1]=sat(state.oD[1]);
    for(unsigned i=0;i<8;++i)out.t[i]=state.oT[i];
    out.fog=clamp01(state.oFog.x);return true;
}
void VulkanD3D9Device::clipped_triangle(const Vertex& a,const Vertex& b,const Vertex& c){
    // Same D3D depth clipping/order/interpolation as the reference, with bounded
    // stack polygons instead of three heap-allocated vectors per triangle.
    auto inside=[](const Vertex& v){return v.pos[2]>=0.f&&v.pos[3]-v.pos[2]>=0.f&&v.pos[3]>1e-6f;};
    if(inside(a)&&inside(b)&&inside(c)){const Vertex vertices[]{a,b,c};raster(vertices,3);return;}
    Vertex first[8],second[8];first[0]=a;first[1]=b;first[2]=c;
    auto* polygon=first;auto* output=second;unsigned count=3;
    auto lerp=[](const Vertex& p,const Vertex& q,float t){Vertex r;
        for(unsigned i=0;i<4;++i)r.pos[i]=p.pos[i]+(q.pos[i]-p.pos[i])*t;
        for(unsigned i=0;i<2;++i)r.d[i]=platform::pc_shader::lrp(platform::pc_shader::v4(t),q.d[i],p.d[i]);
        for(unsigned i=0;i<8;++i)r.t[i]=platform::pc_shader::lrp(platform::pc_shader::v4(t),q.t[i],p.t[i]);
        r.fog=p.fog+(q.fog-p.fog)*t;return r;
    };
    for(unsigned plane=0;plane<2;++plane){
        unsigned written=0;
        for(unsigned i=0;i<count;++i){const auto& p=polygon[i];const auto& q=polygon[(i+1)%count];
            const float dp=plane==0?p.pos[2]:p.pos[3]-p.pos[2],dq=plane==0?q.pos[2]:q.pos[3]-q.pos[2];
            if(dp>=0.f)output[written++]=p;
            if((dp>=0.f)!=(dq>=0.f))output[written++]=lerp(p,q,dp/(dp-dq));
        }
        count=written;std::swap(polygon,output);if(count<3)return;
    }
    for(unsigned i=0;i<count;++i)if(!(polygon[i].pos[3]>1e-6f))return;
    raster(polygon,count);
}
void VulkanD3D9Device::draw_primitive_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    strict_census::note(strict_census::DrawUp);
    if constexpr(typed::native_renderer_required)return;
    if(enhancements::hud_race_scene()){
        ++compat_race_draws_[1];
        if(compat_census_on_){
            const auto* t=object(textures[0]);
            char key[192];
            std::snprintf(key,sizeof key,"type=%u fvf=%03x stride=%u vs=%u ps=%u back=%d tex0=%ux%u prims=%u",type,fvf_,stride,
                vertex_shader,pixel_shader,colour_target_==BackBuffer?1:0,t?t->width:0u,t?t->height:0u,count<=2u?count:3u);
#if defined(_MSC_VER)
            const auto length=std::strlen(key);
            const auto caller=reinterpret_cast<std::uintptr_t>(_ReturnAddress())-reinterpret_cast<std::uintptr_t>(&__ImageBase);
            std::snprintf(key+length,sizeof key-length," caller_rva=%llx",static_cast<unsigned long long>(caller));
#endif
            ++compat_census_[key];
        }
    }
    const outrun::platform::gameplay_diag::DrawScope diagnostic_draw(count);if(!diagnostic_draw){return;}
    diagnostic_draw_bindings();
    if(outrun::platform::diagnostic_wire_draw(*this,colour_target_==BackBuffer&&(fvf_&0x400eu)==0x002u&&type>=4u,
        [&]{draw_primitive_up(type,count,data,stride);}))return;


    catalogue_hook(2,type,stride);   // Port: shader catalogue: sweep record / warm before the first draw (pc_soft_d3d9.hpp)
    auto sample=cpu_preparation_profile.begin();
    const auto begin=sample_draw_times_?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
    batch_.clear();native_vertices_=false;
    if(type==1)prepare_points(count,data,stride);
    else if(!prepare_rhw(type,count,data,stride)&&!prepare_up_native(type,count,data,stride))PcSoftD3D9Device::draw_primitive_up(type,count,data,stride);
    const auto prepared=sample_draw_times_?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
    // Point sprites are independent of triangle winding. Restore game state
    // even when a driver error interrupts recording.
    const auto cull=render[RS_CULLMODE];if(type==1)render[RS_CULLMODE]=CULL_NONE;
    sample.mark(CpuPreparationProfile::Prepare);
    try{flush(&sample);}catch(...){render[RS_CULLMODE]=cull;throw;}
    render[RS_CULLMODE]=cull;
    if(sample_draw_times_){const auto recorded=std::chrono::steady_clock::now();
        vertex_prepare_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(prepared-begin).count();
        command_record_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(recorded-prepared).count();}
}

bool VulkanD3D9Device::prepare_up_native(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    static const bool cpu=vulkan::env("CPU_VERTEX")||vulkan::env("CPU_UP")||std::getenv("OR2_DBG_DRAWSTATS")||std::getenv("OR2_DBG_ONLY");
    const std::uint32_t fvf=fvf_;
    if(cpu||hash_draws||count_only||!data||!count||(type!=4u&&type!=5u)||!targets_consistent()||(fvf&0x400eu)!=0x002u||(fvf&0x020u))return false;
    auto* vs=object(vertex_shader);if(!vs||vs->kind!=3||vs->program.blobs.size()>32)return false;
    // The FVF layout as PcSoftD3D9Device::draw_primitive_up reads it: POSITION 0, NORMAL 0,
    // COLOR 0 / 1 (D3DCOLOR), TEXCOORD n; stream 0 only.
    const auto layout_key=(std::uint64_t(vertex_shader)<<32)|0x80000000u|(fvf&0x7fffffffu);
    auto it=native_layouts_.find(layout_key);
    if(it==native_layouts_.end()){
        NativeLayout built;built.blobs.fill(-1);built.blobs[32]=0;
        for(unsigned i=0;i<vs->program.blobs.size();++i)built.blobs[i]=int(vs->program.blobs[i]);
        for(auto& attribute:built.attributes)attribute={4,VK_FORMAT_R32G32B32A32_SFLOAT,0};
        unsigned off=12;
        auto feed=[&](std::uint8_t usage,std::uint8_t index,VkFormat format,unsigned at,bool colour){
            for(const auto& input:vs->program.inputs)if(input.usage==usage&&input.usage_index==index&&input.reg<16){
                built.attributes[input.reg]={0,std::uint32_t(format),at};built.blobs[32]&=~(1<<input.reg);if(colour)built.blobs[32]|=1<<input.reg;}};
        feed(0,0,VK_FORMAT_R32G32B32_SFLOAT,0,false);
        if(fvf&0x010u){feed(3,0,VK_FORMAT_R32G32B32_SFLOAT,off,false);off+=12;}
        if(fvf&0x040u){feed(10,0,VK_FORMAT_R8G8B8A8_UNORM,off,true);off+=4;}
        if(fvf&0x080u){feed(10,1,VK_FORMAT_R8G8B8A8_UNORM,off,true);off+=4;}
        constexpr VkFormat tex_formats[4]{VK_FORMAT_R32G32_SFLOAT,VK_FORMAT_R32G32B32_SFLOAT,VK_FORMAT_R32G32B32A32_SFLOAT,VK_FORMAT_R32_SFLOAT};
        const unsigned sets=std::min(8u,(fvf>>8)&15u);
        for(unsigned k=0;k<sets;++k){const unsigned f=(fvf>>(16+2*k))&3u;feed(5,std::uint8_t(k),tex_formats[f],off,false);off+=4u*(f==0?2:f==1?3:f==2?4:1);}
        built.ends[0]=off;built.stream_mask=1u;
        if(native_layouts_.size()>=256){native_layouts_.clear();last_native_layout_=nullptr;last_native_layout_key_=0;}
        it=native_layouts_.emplace(layout_key,std::move(built)).first;
    }
    const auto& layout=it->second;
    if(stride<layout.ends[0])return false;
    const std::size_t total=type==5u?std::size_t(count)+2:std::size_t(count)*3;
    if(native_state_layout_key_!=layout_key){native_state_.vertex_blobs=layout.blobs;native_state_.attributes=layout.attributes;native_state_layout_key_=layout_key;}
    native_state_.layout=3;native_state_.primitive=type;native_state_.strides={};native_state_.strides[0]=stride;
    native_up_vertices_=context_.allocate(data,total*stride);
    native_stream_mask_=1u;native_vertices_=true;native_up_=true;native_base_=0;native_start_=0;native_count_=unsigned(total);pretransformed_=false;
    return true;
}
// Pretransformed UP vertices already contain the game's positions/colours.
// Decode straight into the upload list instead of decoding a full temporary
// list, copying each triangle, then copying/converting it again in raster().
// Unusual/debug draws keep the reference path and its diagnostics/hash.
bool VulkanD3D9Device::prepare_rhw(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    if(hash_draws||count_only||!data||!count||(fvf_&0x400eu)!=4u||!targets_consistent()||(type!=4u&&type!=5u&&type!=6u))return false;
    constexpr std::size_t none=~std::size_t(0);
    std::size_t off=16;if(fvf_&0x10u)off+=12;if(fvf_&0x20u)off+=4;
    const auto diffuse=fvf_&0x40u?off:none;if(fvf_&0x40u)off+=4;
    const auto specular=fvf_&0x80u?off:none;if(fvf_&0x80u)off+=4;
    const unsigned sets=std::min(8u,(fvf_>>8)&15u);std::size_t tex_at[8]{};unsigned tex_n[8]{};
    for(unsigned k=0;k<sets;++k){const unsigned f=(fvf_>>(16+2*k))&3u;tex_n[k]=f==0?2:f==1?3:f==2?4:1;tex_at[k]=off;off+=4u*tex_n[k];}
    if(stride<off)return false;
    // Match raster()'s 4:3/full-width half-pixel and RHW arithmetic exactly.
    pretransformed_=true;const float side=ui_side();pretransformed_=false;
    const auto* bytes=static_cast<const std::uint8_t*>(data);
    auto rdf=[](const std::uint8_t* p){float f;std::memcpy(&f,p,4);return f;};
    auto colour=[](const std::uint8_t* p){return platform::pc_shader::V4{p[2]/255.f,p[1]/255.f,p[0]/255.f,p[3]/255.f};};
    const auto first=batch_.size();batch_.resize(first+std::size_t(count)*3u);
    std::size_t written=first;
    for(std::uint32_t tri=0;tri<count;++tri){
        std::size_t a,b,c;
        if(type==4u){a=std::size_t(tri)*3u;b=a+1;c=a+2;}
        else if(type==5u){a=tri;b=a+1;c=a+2;if(tri&1u)std::swap(a,b);}
        else{a=0;b=std::size_t(tri)+1;c=b+1;}
        const std::uint8_t* points[]{bytes+a*stride,bytes+b*stride,bytes+c*stride};
        if(!(rdf(points[0]+12)>0.f)||!(rdf(points[1]+12)>0.f)||!(rdf(points[2]+12)>0.f))continue;
        for(const auto* p:points){auto& v=batch_[written++];v=Vertex{};
            const float w=1.f/rdf(p+12);
            v.pos[0]=(2*(rdf(p)+.5f-(soft_viewport_.x-side))/(soft_viewport_.w+2*side)-1)*w;
            v.pos[1]=(1-2*(rdf(p+4)+.5f-soft_viewport_.y)/soft_viewport_.h)*w;
            v.pos[2]=rdf(p+8)*w;v.pos[3]=w;
            v.d[0]=diffuse!=none?colour(p+diffuse):platform::pc_shader::V4{1,1,1,1};
            if(specular!=none){v.d[1]=colour(p+specular);v.fog=v.d[1].w;v.d[1].w=0.f;}else v.fog=1.f;
            for(unsigned k=0;k<sets;++k){platform::pc_shader::V4 t{0,0,0,1};for(unsigned q=0;q<tex_n[k];++q)t[q]=rdf(p+tex_at[k]+4*q);v.t[k]=t;}
        }
        ++triangles_drawn;
    }
    batch_.resize(written);batch_rhw_=true;return true;
}

void VulkanD3D9Device::prepare_points(std::uint32_t count,const void* data,std::uint32_t stride){
    if(!data||!count)return;
    if(hash_draws){hash_draw(2,{1,count,stride});const auto* b=static_cast<const std::uint8_t*>(data);
        for(std::size_t i=0;i+4<=std::size_t(count)*stride;i+=4){std::uint32_t v;std::memcpy(&v,b+i,4);draw_hash=(draw_hash^v)*0x100000001b3ull;}}
    if(count_only)return;
    // Same retail 41A6F0 / 41AE40 path as the Metal port. The small particle
    // batches become quads; ordinary indexed geometry keeps the GPU VS path.
    if(fvf_!=0x42||stride<16||vertex_shader){errors.push_back("Vulkan point sprite: unsupported vertex layout");return;}
    if(!targets_consistent()){errors.push_back("draw with the depth surface smaller than the render target");return;}
    const auto wvp=transform_wvp();
    auto transform=[](const float* v,const std::array<float,16>& m){std::array<float,4> out{};
        for(unsigned k=0;k<4;++k)out[k]=v[0]*m[k]+v[1]*m[4+k]+v[2]*m[8+k]+v[3]*m[12+k];return out;};
    const float minimum=f(render[155]),maximum=render[166]?f(render[166]):64.f;
    if(!std::isfinite(minimum)||!std::isfinite(maximum)||minimum<0||maximum<minimum){errors.push_back("Vulkan point sprite: invalid size limits");return;}
    const auto* bytes=static_cast<const std::uint8_t*>(data);pretransformed_=false;
    for(unsigned i=0;i<count;++i){
        float xyz[4]{0,0,0,1};std::uint32_t colour;
        std::memcpy(xyz,bytes+std::size_t(i)*stride,12);std::memcpy(&colour,bytes+std::size_t(i)*stride+12,4);
        const auto clip=replaying_?std::array<float,4>{0.f,0.f,0.f,1.f}:transform(xyz,wvp);   // catalogue replay: a point inside the clip volume
        if(!(clip[3]>0)||clip[2]<0||clip[2]>clip[3]||std::abs(clip[0])>clip[3]||std::abs(clip[1])>clip[3])continue;
        float size=render[154]?f(render[154]):1.f;
        if(render[157]){const auto world=transform(xyz,transform_world);const auto eye=transform(world.data(),transform_view);
            const float distance=std::sqrt(eye[0]*eye[0]+eye[1]*eye[1]+eye[2]*eye[2]);
            const float denominator=f(render[158])+f(render[159])*distance+f(render[160])*distance*distance;
            size=denominator>0?soft_viewport_.h*size/std::sqrt(denominator):maximum;}
        if(!std::isfinite(size)){errors.push_back("Vulkan point sprite: invalid size");return;}
        size=std::clamp(size,minimum,maximum);
        const float dx=size*clip[3]/soft_viewport_.w,dy=size*clip[3]/soft_viewport_.h;
        Vertex q[4]{};
        for(unsigned k=0;k<4;++k){auto& v=q[k];std::copy(clip.begin(),clip.end(),v.pos);
            v.pos[0]+=(k&1)?dx:-dx;v.pos[1]+=(k&2)?-dy:dy;
            v.d[0]={float((colour>>16)&255)/255.f,float((colour>>8)&255)/255.f,float(colour&255)/255.f,float(colour>>24)/255.f};v.fog=1;
            for(auto& uv:v.t)uv=render[156]?platform::pc_shader::V4{float(k&1),float((k>>1)&1),0,1}:platform::pc_shader::V4{0,0,0,1};}
        const Vertex a[]{q[0],q[1],q[2]},b[]{q[2],q[1],q[3]};raster(a,3);raster(b,3);
    }
}
double VulkanD3D9Device::occlusion_sample_density(){
    if(count_only||colour_target_!=BackBuffer)return 1.0;
    const auto* image=back_.get();
#ifdef OR2_VK_FSR
    if(fsr_&&fsr_->active&&!layer_2d_)image=fsr_->colour.get();
    else
#endif
    if(msaa_live_)image=msaa_colour_.get();
    return double(image->width)*image->height*unsigned(image->samples)/(double(back_width_)*back_height_);
}
void VulkanD3D9Device::begin_frame(){
    if constexpr(typed::native_renderer_required)typed::scene_viewport()={{0u,0u,back_width_,back_height_}};
    goal_trace_frame_=platform::current_goal_render_trace();
    cpu_preparation_profile.next_frame();
#ifdef OR2_PS5_PAYLOAD
    // Native clock reads themselves cost about 2 ms for a race's draw list.
    // Per-draw development timing is opt-in, even for one frame per second.
    // Frame/CPU/GPU/wait totals remain measured independently every frame.
    sample_draw_times_=draw_profiling_&&++diagnostic_frames_%120==60;
#else
    sample_draw_times_=draw_profiling_;
#endif
    if(sample_draw_times_)++timed_frames;
    frame_samples_=context_.samples_passed();scene_finished_=false;layer_2d_=false;begin_fsr();msaa_live_=msaa_>1&&!count_only&&!(fsr_&&fsr_->active);
    frame_open_=true;
    if(msaa_live_){
        if(!context_.samples_available(msaa_))throw std::runtime_error("Requested MSAA count unsupported by Vulkan device");
        if(!msaa_colour_||msaa_colour_->samples!=VkSampleCountFlagBits(msaa_)){
            msaa_colour_=context_.image(back_->width,back_->height,1,1,back_->format,msaa_);
            msaa_depth_=context_.image(back_->width,back_->height,1,1,context_.depth_format(),msaa_);}
    }
}
bool VulkanD3D9Device::typed_back_buffer(vulkan::Target& t,vulkan::Texture& resolve_target,
                                        unsigned& pc_width,unsigned& pc_height)const{
    // After finish_scene the 2D layer's passes draw where the device's own 2D draws go (target(): the resolved back_).
    if(!frame_open_||!back_)return false;
#ifdef OR2_VK_FSR
    if(fsr_&&fsr_->active&&!layer_2d_)t={fsr_->colour,fsr_->depth,0,0,fsr_->motion,fsr_->linear_depth,fsr_->reactive};
    else
#endif
    if(msaa_live_){
        t={msaa_colour_,msaa_depth_};
        resolve_target=back_;
    }
    else t={back_,back_depth_};
    pc_width=back_width_;pc_height=back_height_;return true;
}
void VulkanD3D9Device::end_frame(){
    frame_open_=false;
    finish_scene();
#ifdef OR2_FSR_FRAMEGEN
    if(fsr_&&fsr_->generated_ready){
        // Replay only the already-recorded UI draws onto each generated scene.
        // One contiguous pass keeps HUD out of interpolation without rerunning
        // the game's display/culling/geometry work or uploading constants twice.
        for(unsigned k=0;k<fsr_->generated_count;++k){
            context_.target({k?fsr_->more[k-1]:fsr_->generated,k?fsr_->more_depth[k-1]:fsr_->generated_depth});
            for(const auto& draw:fsr_->ui_draws){const auto command=context_.bind_draw(draw.bindings);
                if(draw.indexed)vkCmdDrawIndexed(command,draw.count,1,draw.start,draw.base,0);
                else vkCmdDraw(command,draw.count,1,0,0);}
        }
    }
#endif
    context_.mark_scene_timing();
    // Native presentation submits scene and compositor together. Diagnostics
    // still retire here, and explicit game queries retain their own fences.
    if(frame_queries_){context_.finish();pixels_shaded+=context_.samples_passed()-frame_samples_;}
}
unsigned VulkanD3D9Device::transparency_mode()const{
    const auto t=enhancements::transparency_aa();
    if(t==enhancements::TransparencyAa::Off||colour_target_!=BackBuffer||!msaa_live_)return 0;
    const auto af=render[RS_ALPHAFUNC];
    if(!render[RS_ALPHATESTENABLE]||af==8u||(af==7u&&(render[RS_ALPHAREF]&255u)==0u))return 0;
    const auto* ps=object(pixel_shader);
    const auto mode=enhancements::material_transparency_aa(t,ps&&ps->program.exposure_alpha,context_.sample_shading());
    if(mode==enhancements::TransparencyAa::Sample)return 1;
    static bool logged=false;
    if(!logged){logged=true;std::fprintf(stderr,"[transparency] no per-sample shading on this Vulkan device: transparency_supersampling off\n");}
    return 0;
}
float VulkanD3D9Device::diagnostic_side()const{
    if(!back_||!back_->height)return 0.f;
    const float side=(float(back_->width)*float(back_height_)/float(back_->height)-float(back_width_))*.5f;return side>0.f?side:0.f;
}
float VulkanD3D9Device::ui_side()const{
    if(enhancements::ui_layer_full_frame())return diagnostic_side();
    if(!ui_full_||!ui_draw()||soft_viewport_.x!=0||soft_viewport_.w!=float(back_width_)||!back_->height)return 0;
    const float s=(float(back_->width)*float(back_height_)/float(back_->height)-float(back_width_))*0.5f;
    return s>0?s:0;
}
bool VulkanD3D9Device::two_sided_stencil_supported()const{
    return !OR2_ENV_ON("OR2_TRAFFIC_SHADOW_TWO_PASS");
}
void VulkanD3D9Device::finish_scene(){
    if(colour_target_==BackBuffer)layer_2d_=true;   // the 2D layer (42D710): the 4:3 / full-width UI placement from here
    if(scene_finished_||count_only||colour_target_!=BackBuffer)return;
    if(platform::gameplay_diag::disabled(platform::gameplay_diag::Feature::Composite)||platform::gameplay_diag::disabled(platform::gameplay_diag::Feature::Render)){
        scene_finished_=true;msaa_live_=false;context_.clear({back_,back_depth_},7,0,1,0);return;
    }

    if(goal_trace_frame_)goal_trace_frame_->verify_gpu_uploads();
    scene_finished_=true;
    // Catalogue entries prepare pipeline state, never scene pixels. Empty
    // render passes and postprocessing can overflow the native AGC stream.
    if(replaying_){msaa_live_=false;return;}
    if(finish_fsr())return;
    if(msaa_live_){context_.resolve(msaa_colour_,back_);msaa_live_=false;
        context_.clear({back_,back_depth_},6,0,1,0);++msaa_resolves;return;}
    if(!fxaa_)return;
    if(!fxaa_copy_)fxaa_copy_=context_.image(back_->width,back_->height);
    context_.copy(back_,fxaa_copy_);
    std::array<Texture,12> textures{};textures[0]=fxaa_copy_;std::array<VkSampler,12> samplers{};
    std::array<std::uint32_t,14> state{};state[1]=state[2]=state[3]=3;state[5]=state[6]=2;samplers[0]=context_.sampler(state,1);
    const auto descriptor=context_.descriptors({},textures,samplers);context_.target({back_,{}});
    PipelineState p{};p.layout=2;p.format=back_->format;p.render[RS_CULLMODE]=CULL_NONE;p.render[RS_COLORWRITEENABLE]=15;
    p.blobs[0]=platform::g_fxaa_early_exit?1:0;
    const auto command=context_.commands();vkCmdBindPipeline(command,VK_PIPELINE_BIND_POINT_GRAPHICS,context_.pipeline(p));
    VkViewport viewport{0,0,float(back_->width),float(back_->height),0,1};VkRect2D rect{{0,0},{back_->width,back_->height}};
    vkCmdSetViewport(command,0,1,&viewport);vkCmdSetScissor(command,0,1,&rect);vkCmdSetDepthBias(command,0,0,0);
    const float blend[4]{};vkCmdSetBlendConstants(command,blend);vkCmdSetStencilReference(command,VK_STENCIL_FACE_FRONT_AND_BACK,0);
    const auto offsets=Context::uniform_offsets({});
    vkCmdBindDescriptorSets(command,VK_PIPELINE_BIND_POINT_GRAPHICS,context_.pipeline_layout(),0,1,&descriptor,unsigned(offsets.size()),offsets.data());vkCmdDraw(command,3,1,0,0);++fxaa_passes;
}
#include "vk_draw_pipeline.inc"
void VulkanD3D9Device::flush(CpuPreparationProfile::Sample* sample){
    context_.set_warming(replaying_);context_.set_playing(!replaying_&&warmed_key_!=0);   // the draw catalogue's replay builds its pipelines as a warm-up
    const auto mark=[&](CpuPreparationProfile::Stage stage){if(sample)sample->mark(stage);};
    if((batch_.empty()&&!native_vertices_)||count_only)return;
    if(pretransformed_&&msaa_live_&&colour_target_==BackBuffer&&!(ui_rect_&&enhancements::ui_layer_flush())){
#ifdef OR2_VK_TEST_HOOKS
        static const bool trace_boundary=vulkan::env("TRACE_SCENE_BOUNDARY")!=nullptr;   // read once: flush is per draw
        if(trace_boundary)std::fprintf(stdout,"[vk-scene-boundary] early-resolve epoch=%llu fvf=%x vs=%u ps=%u\n",(unsigned long long)context_.recording_epoch(),fvf_,vertex_shader,pixel_shader);
#endif
        finish_scene();   // a 16:9 early 2D flush keeps the scene multisampled
    }
#ifdef OR2_VK_TEST_HOOKS
    static const bool trace_late_3d=vulkan::env("TRACE_SCENE_BOUNDARY")!=nullptr;   // read once: flush is per draw
    if(scene_finished_&&!pretransformed_&&colour_target_==BackBuffer&&trace_late_3d)
        std::fprintf(stdout,"[vk-scene-boundary] late-3d epoch=%llu vs=%u ps=%u count=%zu native=%d\n",(unsigned long long)context_.recording_epoch(),vertex_shader,pixel_shader,batch_.size(),int(native_vertices_));
#endif
    mark(CpuPreparationProfile::Scene);
    auto* ps=object(pixel_shader);const unsigned kind=ps&&ps->kind==4?(ps->program.version==0xffff0101u?1:2):0;
    if(replaying_){
        // The pipeline depends on target metadata and shader/render state.
        // Uniforms, descriptors, render passes and postprocessing are GPU work,
        // not shader preparation; keep them out of the catalogue replay.
        const auto destination=target();
        const unsigned temporal=destination.motion?(destination.linear_depth->format==VK_FORMAT_R32G32_SFLOAT?2u:1u):0u;
        draw_pipeline(kind?&ps->program:nullptr,temporal,transparency_mode(),destination);
        batch_.clear();batch_rhw_=false;native_vertices_=false;native_up_=false;return;
    }
    std::array<Slice,3> uniforms{};uniforms[0]=context_.uniform(0,ps_constants.data(),8*4*sizeof(float));
    unsigned temporal=0;
    if(kind){
        if(ps->program.blobs.size()>16)throw std::runtime_error("Vulkan PS program exceeds 16 blobs");
        struct {std::int32_t program[16],info[4],kinds[8];float bump[8][4],lum[2][4];} p{};
        std::fill(std::begin(p.program),std::end(p.program),-1);p.info[0]=int(ps->program.blobs.size());
        for(unsigned i=0;i<ps->program.blobs.size();++i)p.program[i]=int(ps->program.blobs[i]);
        for(unsigned s=0;s<8;++s){auto* t=object(textures[s]);p.kinds[s]=t&&t->kind==5&&t->texture.cube;for(unsigned k=0;k<4;++k)p.bump[s][k]=f(stage[s][7+k]);}
        for(unsigned s=0;s<4;++s){p.lum[s>>1][(s&1)*2]=f(stage[s][22]);p.lum[s>>1][(s&1)*2+1]=f(stage[s][23]);}uniforms[1]=context_.uniform(1,&p,sizeof p);
    }else{
        struct {std::int32_t op[4][4],arg[4][4],misc[4][4];float konst[4][4],tfactor[4];std::int32_t flags[4];} p{};
        for(unsigned s=0;s<4;++s){const auto& t=stage[s];p.op[s][0]=int(t[1]);p.op[s][1]=int(t[2]);p.op[s][2]=int(t[3]);p.op[s][3]=int(t[4]);
            p.arg[s][0]=int(t[5]);p.arg[s][1]=int(t[6]);p.arg[s][2]=int(t[26]);p.arg[s][3]=int(t[27]);auto* tx=object(textures[s]);
            p.misc[s][0]=int(t[28]);p.misc[s][1]=int(t[11]&3);p.misc[s][2]=tx&&tx->kind==5&&!tx->texture.cube;p.misc[s][3]=tx&&tx->kind==5&&tx->texture.cube;
            const auto c=t[32];p.konst[s][0]=float((c>>16)&255)/255;p.konst[s][1]=float((c>>8)&255)/255;p.konst[s][2]=float(c&255)/255;p.konst[s][3]=float(c>>24)/255;}
        const auto c=render[RS_TEXTUREFACTOR];p.tfactor[0]=float((c>>16)&255)/255;p.tfactor[1]=float((c>>8)&255)/255;p.tfactor[2]=float(c&255)/255;p.tfactor[3]=float(c>>24)/255;p.flags[0]=render[RS_SPECULARENABLE]!=0;uniforms[1]=context_.uniform(1,&p,sizeof p);
    }
    const unsigned tsaa=transparency_mode();
    float fixed[12]{};const auto c=render[RS_FOGCOLOR];fixed[0]=float((c>>16)&255)/255;fixed[1]=float((c>>8)&255)/255;fixed[2]=float(c&255)/255;fixed[3]=f(render[RS_FOGEND]);
    if(render[RS_FOGENABLE])fixed[4]=render[RS_FOGTABLEMODE]?float(render[RS_FOGTABLEMODE]):4.f;
    fixed[5]=f(render[RS_FOGSTART]);fixed[6]=f(render[RS_FOGDENSITY]);fixed[7]=1;fixed[8]=render[RS_ALPHATESTENABLE]&&tsaa!=2u?1.f:0.f;fixed[9]=float(render[RS_ALPHAREF]&255);fixed[10]=float(render[RS_ALPHAFUNC]);uniforms[2]=context_.uniform(2,fixed,sizeof fixed);
    mark(CpuPreparationProfile::Uniforms);
    // Borrow stable map/member references while preparing this draw.
    // Context still retains each image in its fenced frame slot; copying the
    // twelve shared owners per draw only repeats atomic reference updates.
    std::array<const Texture*,12> images{};std::array<VkSampler,12> samplers{};
    for(unsigned s=0;s<6;++s){const auto& tex=texture(textures[s]);const bool cube=tex&&tex->layers==6;
        images[s]=tex&&!cube?&tex:&dummy2d_;images[s+6]=tex&&cube?&tex:&dummycube_;
        const auto levels=tex?tex->levels:1;auto& cached=sampler_cache_[s];
        if(!cached.handle||cached.levels!=levels||cached.state!=sampler[s]){
            cached.handle=context_.sampler(sampler[s],levels);cached.state=sampler[s];cached.levels=levels;
        }
        samplers[s]=samplers[s+6]=cached.handle;
    }
    const auto target=this->target();
    for(const auto* image:images)if(*image==target.colour)throw std::runtime_error("D3D texture feedback into its Vulkan render target");
    mark(CpuPreparationProfile::Textures);
    std::array<Slice,2> vertex_uniforms{};Slice vertices{};
    // Borrow cache owners only for this synchronous preparation. Context
    // retains each used buffer until its fence; FSR history takes its own
    // owners below. Avoid atomic shared_ptr copies for every ordinary draw.
    std::array<const std::shared_ptr<Buffer>*,4> buffers{};std::array<VkBuffer,10> vertex_buffers{};std::array<VkDeviceSize,10> offsets{};
    const std::shared_ptr<Buffer>* index_buffer{};
    if(native_vertices_){
        if(!target.motion)vertex_uniforms[0]=context_.uniform(3,vs_constants.data(),NativeVertexConstantCount*sizeof(vs_constants[0]));
        const float fix[]{1.f/soft_viewport_.w,1.f/soft_viewport_.h,0,0};vertex_uniforms[1]=context_.uniform(4,fix,sizeof fix);
        const float defaults[]{0,0,0,1};const auto fallback=context_.uniform(5,defaults,sizeof defaults);
        for(unsigned i=0;i<5;++i){vertex_buffers[i]=fallback.buffer;offsets[i]=fallback.offset;}
        // D3D retains old morph/character stream bindings. A declaration
        // that does not reference them must not upload/retain/bind them on
        // every scenery mesh; zero-stride active streams still count.
        if(native_up_){vertex_buffers[0]=native_up_vertices_.buffer;offsets[0]=native_up_vertices_.offset;}
        else{
            for(unsigned i=0;i<4;++i)if(native_stream_mask_&(1u<<i)){buffers[i]=&geometry(streams[i].buffer,i);vertex_buffers[i]=(*buffers[i])->buffer;offsets[i]=streams[i].offset;}
            index_buffer=&geometry(indices,4);
        }
    }else vertices=context_.allocate(batch_.data(),batch_.size()*sizeof(Vertex));
    mark(CpuPreparationProfile::Geometry);
    #include "vk_fsr_draw.inc"
    mark(CpuPreparationProfile::History);
    const auto descriptors=context_.borrowed_descriptors(uniforms,images,samplers,vertex_uniforms);
    mark(CpuPreparationProfile::Descriptors);
    context_.target(target);
    mark(CpuPreparationProfile::Pass);
    DrawBindings bindings{};bindings.pipeline=draw_pipeline(kind?&ps->program:nullptr,temporal,tsaa,target);
    bindings.descriptors=descriptors;bindings.uniforms=Context::uniform_offsets(uniforms,vertex_uniforms);
    mark(CpuPreparationProfile::Pipeline);
    const bool back=colour_target_==BackBuffer;double sx=back?double(target.colour->width)/back_width_:1,sy=back?double(target.colour->height)/back_height_:1,ox=0;
    if(back&&ui_draw()&&batch_rhw_){const double w=double(back_->height)*4/3;ox=std::floor((back_->width-w)/2);sx=w/back_width_;}
    VkViewport viewport{float(ox+soft_viewport_.x*sx),float(soft_viewport_.y*sy),float(soft_viewport_.w*sx),float(soft_viewport_.h*sy),soft_viewport_.min_z,soft_viewport_.max_z};
    if(batch_rhw_&&ui_side()>0){viewport.x=0;viewport.width=float(back_->width);}   // the whole width: PC units [-side, 640 + side]
    const int x=std::max(0,int(std::lround(viewport.x))),y=std::max(0,int(std::lround(viewport.y)));
    const int width=std::max(0,std::min(int(std::max(1u,target.colour->width>>target.level)),int(std::lround(viewport.x+viewport.width)))-x);
    const int height=std::max(0,std::min(int(std::max(1u,target.colour->height>>target.level)),int(std::lround(viewport.y+viewport.height)))-y);
    bindings.viewport=viewport;bindings.scissor={{x,y},{unsigned(width),unsigned(height)}};
    bindings.depth_bias=f(render[RS_DEPTHBIAS])*16777215.f;bindings.slope_bias=f(render[RS_SLOPESCALEDEPTHBIAS]);bindings.stencil=render[57]&255;
    const auto factor=render[193];bindings.blend={float((factor>>16)&255)/255,float((factor>>8)&255)/255,float(factor&255)/255,float(factor>>24)/255};
    if(native_vertices_){bindings.vertex_count=target.motion?10:5;bindings.vertices=vertex_buffers;bindings.offsets=offsets;bindings.index=index_buffer?(*index_buffer)->buffer:VK_NULL_HANDLE;}
    else{bindings.vertex_count=1;bindings.vertices[0]=vertices.buffer;bindings.offsets[0]=vertices.offset;}
    const bool samples=frame_queries_||gpu_active_queries_!=0;
    if(goal_trace_frame_&&back&&!ui_draw()){
        platform::GoalRenderTrace::GpuEntry sample;
        sample.epoch=context_.recording_epoch();sample.vs=vertex_shader;sample.ps=pixel_shader;sample.fvf=fvf_;
        sample.count=native_vertices_?native_count_:unsigned(batch_.size());sample.first=native_vertices_?native_start_:0;
        sample.base=native_vertices_?native_base_:0;sample.samples=unsigned(target.colour->samples);
        sample.depth_format=target.depth?unsigned(target.depth->format):0u;
        sample.cull=render[RS_CULLMODE];sample.depth_compare=render[RS_ZFUNC];sample.depth_bias=render[RS_DEPTHBIAS];
        sample.alpha_blend=render[RS_ALPHABLENDENABLE];sample.colour_write=render[RS_COLORWRITEENABLE];
        sample.flags=(pretransformed_?1u:0u)|(batch_rhw_?2u:0u)|(scene_finished_?4u:0u)|(msaa_live_?8u:0u);
        sample.viewport={viewport.x,viewport.y,viewport.width,viewport.height};
        sample.uniform_offsets=bindings.uniforms;
        static_assert(sizeof(VkBuffer)<=sizeof(sample.vertex_buffer));
        std::memcpy(&sample.pipeline,&bindings.pipeline,sizeof bindings.pipeline);
        std::memcpy(&sample.vertex_buffer,&bindings.vertices[0],sizeof bindings.vertices[0]);
        std::memcpy(&sample.index_buffer,&bindings.index,sizeof bindings.index);
        std::memcpy(&sample.uniform_buffer,&vertex_uniforms[0].buffer,sizeof vertex_uniforms[0].buffer);
        platform::GoalRenderTrace::Matrix source;
        std::memcpy(source.data(),vs_constants.data(),64);sample.source_constants=platform::GoalRenderTrace::hash(source);
        if(vertex_uniforms[0].mapped&&vertex_uniforms[0].size>=64)
            std::memcpy(sample.uploaded_constants.data(),vertex_uniforms[0].mapped,64);
        // The flush uploads world/view/projection to c64..c67; c0..c3 alone
        // do not verify the actual transform used by a linked native program.
        if(vertex_uniforms[0].mapped&&vertex_uniforms[0].size>=68u*16u){
            sample.constant_memory=static_cast<const std::uint8_t*>(vertex_uniforms[0].mapped);
            std::memcpy(source.data(),vs_constants[64].data(),64);sample.source_wvp=platform::GoalRenderTrace::hash(source);
            std::memcpy(sample.uploaded_wvp.data(),static_cast<const std::uint8_t*>(vertex_uniforms[0].mapped)+64u*16u,64);
        }
        const void* geometry=vertices.mapped;auto geometry_size=vertices.size;
        if(native_vertices_&&buffers[0]&&*buffers[0]){const auto& buffer=**buffers[0];
            if(buffer.mapped&&offsets[0]<=buffer.size){geometry=static_cast<const std::uint8_t*>(buffer.mapped)+offsets[0];geometry_size=buffer.size-offsets[0];}}
        if(geometry&&geometry_size>=64){platform::GoalRenderTrace::Matrix words;std::memcpy(words.data(),geometry,64);sample.geometry_hash=platform::GoalRenderTrace::hash(words);}
        goal_trace_frame_->record_gpu(sample);
    }
    if(samples){const auto command=context_.bind_draw(bindings);context_.begin_occlusion();
        if(native_vertices_&&!native_up_)vkCmdDrawIndexed(command,native_count_,1,native_start_,native_base_,0);
        else vkCmdDraw(command,native_up_?native_count_:unsigned(batch_.size()),1,0,0);
    }else{
        // Index offsets belong only to native indexed geometry. CPU-expanded
        // geometry/HUD lists always start at vertex zero in their own upload.
        context_.record_draw(bindings,native_vertices_&&!native_up_,native_vertices_?native_count_:unsigned(batch_.size()),
            native_vertices_?native_start_:0,native_vertices_?native_base_:0);
    }
    mark(CpuPreparationProfile::Commands);
    if(native_vertices_){++native_vertex_draws;
        triangles_drawn+=native_state_.primitive==5?native_count_-2:native_count_/3;
        if(native_vertex_draws==1)context_.trace_next_submission();}
#ifdef OR2_FSR_FRAMEGEN
    if(fsr_&&fsr_->generated_ready&&scene_finished_&&colour_target_==BackBuffer){
        fsr_->ui_draws.push_back({bindings,native_vertices_&&!native_up_,native_vertices_?native_count_:unsigned(batch_.size()),
            native_vertices_?native_start_:0,native_vertices_?native_base_:0});
    }
#endif
    ++submitted_draws;
    if(samples){const auto index=context_.end_occlusion();const auto epoch=context_.recording_epoch();
        for(auto& [handle,q]:gpu_queries_)if(q.active){query_draws_.push_back({epoch,index,handle,q.generation});++q.outstanding;}}
    batch_.clear();batch_rhw_=false;native_vertices_=false;native_up_=false;
}
void VulkanD3D9Device::retire_queries(std::uint64_t epoch,const std::vector<std::uint64_t>& samples){
    std::size_t kept=0;
    for(const auto& d:query_draws_){
        if(d.epoch!=epoch){query_draws_[kept++]=d;continue;}
        auto it=gpu_queries_.find(d.handle);if(it==gpu_queries_.end()||it->second.generation!=d.generation)continue;
        auto& q=it->second;if(d.index<samples.size())q.total+=samples[d.index];
        if(q.outstanding&&--q.outstanding==0&&q.ended){q.result=std::uint32_t(std::min<std::uint64_t>(q.total,std::numeric_limits<std::uint32_t>::max()));q.ready=true;}
    }
    query_draws_.resize(kept);
}
void VulkanD3D9Device::query_issue(std::uint32_t handle,std::uint32_t flags){
    if(handle<QueryBase||handle-QueryBase>=queries_.size())return;
    if(count_only){PcSoftD3D9Device::query_issue(handle,flags);return;}
    auto& q=gpu_queries_[handle];
    // BEGIN restarts the query; draws still in flight for the previous
    // generation no longer count towards it.
    if(flags&2){if(!q.active)++gpu_active_queries_;q.active=true;q.ended=false;q.ready=false;++q.generation;q.outstanding=0;q.total=0;}
    if((flags&1)&&q.active){q.active=false;q.ended=true;--gpu_active_queries_;
        if(!q.outstanding){q.result=std::uint32_t(std::min<std::uint64_t>(q.total,std::numeric_limits<std::uint32_t>::max()));q.ready=true;}}
}
std::uint32_t VulkanD3D9Device::query_get_data(std::uint32_t handle,std::uint32_t& samples){
    if(count_only)return PcSoftD3D9Device::query_get_data(handle,samples);
    samples=0;if(handle<QueryBase||handle-QueryBase>=queries_.size())return 1;
    // Like the reference device, a query never issued is complete with 0 samples.
    auto it=gpu_queries_.find(handle);if(it==gpu_queries_.end())return 0;if(it->second.active)return 1;
    if(!it->second.ready)context_.poll();
    // Lockstep checks (OR2_HOST_FIXEDCLOCK): a query of a submitted frame answers once the GPU has
    // it, as the D3D11 / D3D12 devices wait there; the game's sun flare is then the same each run.
    if(!it->second.ready&&platform::dev_hooks().fixed_clock){context_.wait_submitted();context_.poll();}
    if(!it->second.ready)return 1;
    samples=it->second.result;return 0;
}
// Port: shader catalogue. Each back-buffer entry is replayed in every scene variant the
// anti-aliasing options can give (no MSAA, MSAA 2x and 4x where the device has them, each with
// transparency supersampling off and on), in the upscaled scene while an upscaler runs, and in the
// 2D layer after the scene: switching anti-aliasing in the menus then builds nothing (r4dius
// 2026-10-20). Only an upscaler change warms again.
std::uint64_t VulkanD3D9Device::warm_key()const{
    return 1u+std::uint64_t(fsr_requested_.version)*256u;
}
unsigned VulkanD3D9Device::catalogue_back_modes(){
    warm_scenes_.clear();
    if(fsr_&&fsr_->active)warm_scenes_.push_back({0u,0u});   // the upscaled scene (0: the FSR target)
    else for(const unsigned n:{1u,2u,4u}){
        if(n>1&&!context_.samples_available(n))continue;
        warm_scenes_.push_back({n,std::uint8_t(enhancements::TransparencyAa::Off)});
        if(n>1&&context_.sample_shading())warm_scenes_.push_back({n,std::uint8_t(enhancements::TransparencyAa::Sample)});
    }
    return unsigned(warm_scenes_.size())+1u;   // + the 2D layer
}
void VulkanD3D9Device::catalogue_back_mode(int mode){
    if(mode<0){
        if(back_saved_){msaa_live_=saved_msaa_live_;layer_2d_=saved_layer_2d_;scene_finished_=saved_scene_finished_;
            msaa_colour_=saved_msaa_colour_;msaa_depth_=saved_msaa_depth_;msaa_=saved_msaa_;
            enhancements::set_transparency_aa(enhancements::TransparencyAa(saved_transparency_));
            saved_msaa_colour_={};saved_msaa_depth_={};back_saved_=false;}
        return;}
    if(!back_saved_){saved_msaa_live_=msaa_live_;saved_layer_2d_=layer_2d_;saved_scene_finished_=scene_finished_;
        saved_msaa_colour_=msaa_colour_;saved_msaa_depth_=msaa_depth_;saved_msaa_=msaa_;
        saved_transparency_=std::uint8_t(enhancements::transparency_aa());back_saved_=true;}
    if(std::size_t(mode)>=warm_scenes_.size()){   // the 2D layer
        layer_2d_=true;scene_finished_=true;msaa_live_=false;
        msaa_colour_=saved_msaa_colour_;msaa_depth_=saved_msaa_depth_;msaa_=saved_msaa_;return;}
    const auto& w=warm_scenes_[std::size_t(mode)];
    layer_2d_=false;scene_finished_=false;
    enhancements::set_transparency_aa(enhancements::TransparencyAa(w.transparency));
    if(w.samples<=1){msaa_live_=false;return;}   // no MSAA (or the upscaled scene: target() takes FSR's)
    auto& t=warm_targets_[w.samples];
    if(!t.first){t.first=context_.image(16,16,1,1,back_->format,w.samples);t.second=context_.image(16,16,1,1,context_.depth_format(),w.samples);}
    msaa_colour_=t.first;msaa_depth_=t.second;msaa_=w.samples;msaa_live_=true;
}
}
