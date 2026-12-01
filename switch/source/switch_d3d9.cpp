#include "system/runtime_attribution.hpp"
#include "system/dev_hooks.hpp"
#include "system/perf.hpp"
#include "platform/diagnostic_wireframe.hpp"
#include "platform/gameplay_diagnostics.hpp"
#include "platform/soft_particle_context.hpp"
#include "switch_d3d9.hpp"
#include "switch_native_pass_backend.hpp"
#include "platform/render_worker.hpp"
#include "switch_startup_trace.hpp"
#include "platform/performance_trials.hpp"   // g_loading_trace (upload parts)
#include "platform/glow_capture.hpp"
#include "platform/pc_dds_alpha_floor.hpp"
#include "render/compatibility_census.hpp"
#include "render/typed_policy.hpp"
#include "render/typed_viewport.hpp"
#include "platform/pc_ffp_alpha_test.hpp"
#include "platform/pc_ffp_dead_draw.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "platform/pc_surface_batch_family.hpp"
#if OR2_GAMEPLAY_DIAGNOSTICS
#include "platform/pc_sky_alpha.hpp"
#include "platform/pc_world_readonly_early.hpp"
#endif
#include "switch_surface_batch_validate.hpp"
#include "frame_profile.hpp"
#include "enhancements/hud_widescreen.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/pc_screen.hpp"
#include "platform/pc_file_texture.hpp"   // R102: pc_texture_file_parse
#include <map>
#include <cstddef>
#include <new>
#include <cmath>
#include <cstdio>
#include <limits>
#ifdef __SWITCH__
#if OR2_GAMEPLAY_DIAGNOSTICS
#include <switch.h>
#endif
#include <algorithm>
#include <cstdio>
#include <cstring>
namespace outrun::switch_runtime {
using namespace outrun::platform;
namespace census=render::compatibility_census;
namespace {
// Device draw time: in the frame profile on the main thread; on the render
// thread (switch_d3d9_relay.hpp) in g_pc_device_worker_ticks, which the relay
// adds to the profile from the main thread (the profile is not thread-safe).
// Development builds only: a release build reads no clock per draw.
#if OR2_SWITCH_RELEASE
struct DeviceDrawScope {};
#else
struct DeviceDrawScope {
    std::uint64_t t0{OR2_PROFILE_TICK()};
    ~DeviceDrawScope(){
        const std::uint64_t t=OR2_PROFILE_TICK()-t0;
        if(g_pc_device_worker)g_pc_device_worker_ticks.fetch_add(t,std::memory_order_relaxed);
        else frame_profile().add(profile_key(ProfileRenderer,0,ProfDeviceDraw),t);
    }
};
#endif
enum Kind : std::uint32_t { KBuffer=1,KDecl,KVs,KPs,KTexture,KSurface };
// 16384 image descriptors (512 KB): a live TEXTURES / MODELS switch prepares the other version of
// every resident bank before the swap, so a race holds up to twice its ~1900 images for a moment;
// 4096 ran out after several switches in one session (r4dius 2026-11-22: the sky, the car and a
// barrier turned black, their new textures never made). Handles carry 20 bits of image index.
constexpr std::uint32_t MaxImages=16384,MaxSamplers=1024;
// Uniform blocks (std140), see the generated ubershaders.
// path_nd: the pixel program without its alpha-test discard (bound while the test is off: early Z).
struct SpecEntry { std::uint32_t kind,count;std::uint32_t blobs[16];const char* path;const char* path_nd; };
const SpecEntry SpecTable[]={
#include "pc_spec_shaders.inc"
};
constexpr std::uint32_t UboVsConst=0,UboVsProgram=0x1000,UboVsFix=0x1100,UboPsConst=0x1200,UboPsProgram=0x1300,UboPsFixed=0x1500,UboHalf=0x1600,UboSize=0x1700;
std::uint32_t align(std::uint32_t v,std::uint32_t a){return (v+a-1)&~(a-1);}
DkPrimitive up_primitive(std::uint32_t type){
    switch(type){case 1:return DkPrimitive_Points;case 2:return DkPrimitive_Lines;case 3:return DkPrimitive_LineStrip;
        case 4:return DkPrimitive_Triangles;case 5:return DkPrimitive_TriangleStrip;default:return DkPrimitive_TriangleFan;}
}
DkWrapMode wrap(std::uint32_t d3d){
    switch(d3d){case 2:return DkWrapMode_MirroredRepeat;case 3:return DkWrapMode_ClampToEdge;case 4:return DkWrapMode_ClampToBorder;
        case 5:return DkWrapMode_MirrorClampToEdge;default:return DkWrapMode_Repeat;}
}
}
bool SwitchD3D9Device::allocate(std::uint32_t size,std::uint32_t al,DkGpuAddr& gpu,std::uint8_t*& cpu){
    reap_resources();
    size=align(size,al);
    GpuFreeRanges::Range reuse{};
    if(data_free_.take(size,al,reuse)){
        auto b=data_blocks_[reuse.block];gpu=dkMemBlockGetGpuAddr(b)+reuse.offset;
        cpu=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(b))+reuse.offset;return true;
    }
    data_used_=align(data_used_,al);
    if(data_blocks_.empty()||data_used_+size>data_block_size_){
        data_block_size_=std::max<std::uint32_t>(32u<<20,align(size,DK_MEMBLOCK_ALIGNMENT));
        DkMemBlockMaker m;dkMemBlockMakerDefaults(&m,device_,data_block_size_);m.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
        auto b=dkMemBlockCreate(&m);if(!b)return false;data_blocks_.push_back(b);data_used_=0;
    }
    auto b=data_blocks_.back();gpu=dkMemBlockGetGpuAddr(b)+data_used_;cpu=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(b))+data_used_;
    data_used_+=size;return true;
}
bool SwitchD3D9Device::load_shader(DkShader& shader,const char* path,std::string& error,int usage_slot){
    std::FILE* f=std::fopen(path,"rb");if(!f){error=std::string("missing shader ")+path;return false;}
    std::fseek(f,0,SEEK_END);const long n=std::ftell(f);std::rewind(f);
    const std::uint32_t off=align(code_used_,DK_SHADER_CODE_ALIGNMENT);
    if(n<=0||off+std::uint32_t(n)+DK_SHADER_CODE_UNUSABLE_SIZE>dkMemBlockGetSize(code_)){std::fclose(f);error="shader code memory";return false;}
    const auto read=std::fread(static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(code_))+off,1,std::size_t(n),f);std::fclose(f);
    if(read!=std::size_t(n)){error="shader read";return false;}
    DkShaderMaker sm;dkShaderMakerDefaults(&sm,code_,off);dkShaderInitialize(&shader,&sm);code_used_=off+std::uint32_t(n);
    if(usage_slot>=0&&unsigned(usage_slot)<pixel_uniform_slots_.size())pixel_uniform_slots_[unsigned(usage_slot)].record(off,std::uint32_t(n));
    return true;
}
bool SwitchD3D9Device::initialize(DkDevice device,DkQueue queue,std::string& error){
    surface_index_cache_.clear();
    device_=device;queue_=queue;
    if constexpr(!render::typed::native_renderer_required&&platform::gameplay_diag::Built){
        const auto* setting=std::getenv("OR2_SWITCH_NATIVE_ONLY");
        native_only_probe_=setting&&std::strcmp(setting,"1")==0;
    }
    if(requires_native_renderer()&&!render::typed::all_requested()){
        error="OR2_SWITCH_NATIVE_ONLY requires OR2_TYPED=1";
        return false;
    }
    native_vs96_=!requires_native_renderer()&&[]{
        if constexpr(!platform::RuntimeAttributionAvailable)return false;
        const auto* value=std::getenv("OR2_SWITCH_NATIVE_VS96");
        return value&&value[0]=='1'&&value[1]=='\0';
    }()&&native_scene_enabled();

    DkMemBlockMaker m;
    // The code block is sized from the shader files themselves (the unrolled
    // uber programs are ~1 MB together; a fixed 256 KB block made the whole
    // PC device fail on the console with "shader code memory").
    struct ShaderFile {DkShader& shader;const char* path;bool frame_service{};};
    const ShaderFile shaders[]{
        {vs_,"romfs:/shaders/pc_vs_uber_vsh.dksh"},
        {ps14_,"romfs:/shaders/pc_ps14_uber_fsh.dksh"},
        {ps11_,"romfs:/shaders/pc_ps11_uber_fsh.dksh"},
        {ffp_vsin_fs_,"romfs:/shaders/pc_ffp_vsin_fsh.dksh"},
        {ffp_vs_,"romfs:/shaders/pc_ffp_vsh.dksh"},
        {ffp_fs_,"romfs:/shaders/pc_ffp_fsh.dksh"},
        {ffp_vsps_,"romfs:/shaders/pc_ffp_vsps_vsh.dksh"},
        {particle_fs_,"romfs:/shaders/pc_particle_lean_fsh.dksh"},
        {particle_half_fs_,"romfs:/shaders/pc_particle_half_fsh.dksh"},
        // Native reduced-resolution particles and glow capture also use these frame services.
        {particle_comp_vs_,"romfs:/shaders/pc_particle_comp_vsh.dksh",true},
        {particle_comp_fs_,"romfs:/shaders/pc_particle_comp_fsh.dksh",true},
        {particle_depth_fs_,"romfs:/shaders/pc_particle_depth_fsh.dksh",true},
        {particle_lean2d_fs_,"romfs:/shaders/pc_particle_lean2d_fsh.dksh"},
        {particle_half2d_fs_,"romfs:/shaders/pc_particle_half2d_fsh.dksh"},
        {particle_straight_half_fs_,"romfs:/shaders/pc_particle_straight_half_fsh.dksh"},
        {stencil_fs_,"romfs:/shaders/pc_stencil_fsh.dksh"},
        {ffp_fs_nd_,"romfs:/shaders/pc_ffp_nd_fsh.dksh"},
        {ffp_vsin_fs_nd_,"romfs:/shaders/pc_ffp_vsin_nd_fsh.dksh"},
    };
    std::uint32_t code_size=0;
    std::vector<const char*> paths;
    for(const auto& file:shaders)if(!requires_native_renderer()||file.frame_service)paths.push_back(file.path);
    // transparency_supersampling: per-sample variants (optional: without them the tweak is off).
    static const char* const SampleShaders[]{"romfs:/shaders/pc_ps14_uber_ss_fsh.dksh","romfs:/shaders/pc_ps11_uber_ss_fsh.dksh",
        "romfs:/shaders/pc_ffp_vsin_ss_fsh.dksh","romfs:/shaders/pc_ffp_ss_fsh.dksh"};
    if(!requires_native_renderer())for(const char* path:SampleShaders)if(std::FILE* f=std::fopen(path,"rb")){std::fclose(f);paths.push_back(path);}
    static const char* const GlowCapture="romfs:/shaders/pc_glow_capture_fsh.dksh";   // optional: without it the glow blits twice
    if(std::FILE* f=std::fopen(GlowCapture,"rb")){std::fclose(f);paths.push_back(GlowCapture);}
#if OR2_GAMEPLAY_DIAGNOSTICS
    static const char* const SkyAlpha="romfs:/shaders/pc_sky_alpha_fsh.dksh";
    if(!requires_native_renderer())if(std::FILE* f=std::fopen(SkyAlpha,"rb")){
        std::fseek(f,0,SEEK_END);const auto size=std::ftell(f);std::fclose(f);if(size>0)paths.push_back(SkyAlpha);
    }
#endif
    if(!requires_native_renderer()){
        for(const auto& e:SpecTable){paths.push_back(e.path);if(e.path_nd)paths.push_back(e.path_nd);}
        spec_variant_paths(paths);
    }
    if(native_vs96_)native_vs96_paths(paths);
    for(const char* path:paths){
        std::FILE* f=std::fopen(path,"rb");if(!f){error=std::string("missing shader ")+path;return false;}
        std::fseek(f,0,SEEK_END);const long n=std::ftell(f);std::fclose(f);
        if(n<=0){error=std::string("empty shader ")+path;return false;}
        code_size=align(code_size,DK_SHADER_CODE_ALIGNMENT)+std::uint32_t(n);
    }
    code_size=align(code_size+DK_SHADER_CODE_UNUSABLE_SIZE,DK_MEMBLOCK_ALIGNMENT);
    startup_mark("d3d9 shader files sized",code_size);
    dkMemBlockMakerDefaults(&m,device_,code_size);m.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached|DkMemBlockFlags_Code;
    startup_mark("d3d9 code block create");
    code_=dkMemBlockCreate(&m);if(!code_){error="d3d9 code memory";return false;}
    startup_mark("d3d9 code block created");
    for(const auto& file:shaders)
        if((!requires_native_renderer()||file.frame_service)&&!load_shader(file.shader,file.path,error))return false;
    if(!requires_native_renderer()){
        std::string ss_error;
        ss_ready_=load_shader(ps14_ss_,SampleShaders[0],ss_error)&&load_shader(ps11_ss_,SampleShaders[1],ss_error)&&
                  load_shader(ffp_vsin_fs_ss_,SampleShaders[2],ss_error)&&load_shader(ffp_fs_ss_,SampleShaders[3],ss_error);
        if(!ss_ready_)std::printf("[transparency] per-sample shaders missing (%s): transparency_supersampling off\n",ss_error.c_str());
    }
    {std::string gc_error;glow_capture_fs_ready_=load_shader(glow_capture_fs_,GlowCapture,gc_error);
     if(!glow_capture_fs_ready_)std::printf("[glow] one-pass capture shader missing (%s): two blits\n",gc_error.c_str());}
#if OR2_GAMEPLAY_DIAGNOSTICS
    if(!requires_native_renderer()){std::string sky_error;sky_alpha_ready_=load_shader(sky_alpha_fs_,SkyAlpha,sky_error);
     if(!sky_alpha_ready_)std::printf("[sky alpha] sampled shader unavailable (%s): original sky shaders retained\n",sky_error.c_str());}
#endif
    if(!requires_native_renderer()){
        for(const auto& e:SpecTable){
            Spec sp;sp.kind=e.kind;sp.blobs.assign(e.blobs,e.blobs+e.count);
            if(!load_shader(sp.shader,e.path,error))return false;
            if(e.path_nd){if(!load_shader(sp.shader_nd,e.path_nd,error))return false;sp.has_nd=true;}
            spec_.push_back(std::move(sp));
        }
        if(!load_spec_variants(error))return false;
        if(native_vs96_&&!load_native_vs96(error))return false;
    }else std::printf("[switch native only] frame service shaders loaded, code bytes=%u\n",code_used_);
    startup_mark("d3d9 shaders loaded");
    if(!requires_native_renderer()){
        dkMemBlockMakerDefaults(&m,device_,FrameSlots*UpRingSize);
        m.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
        up_ring_=dkMemBlockCreate(&m);if(!up_ring_){error="d3d9 DrawPrimitiveUP ring";return false;}
    }
    dkMemBlockMakerDefaults(&m,device_,align(MaxImages*sizeof(DkImageDescriptor)+MaxSamplers*sizeof(DkSamplerDescriptor),DK_MEMBLOCK_ALIGNMENT));
    m.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
    descriptors_=dkMemBlockCreate(&m);if(!descriptors_){error="d3d9 descriptor memory";return false;}
    dkMemBlockMakerDefaults(&m,device_,align(UboSize,DK_MEMBLOCK_ALIGNMENT));m.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
    uniforms_=dkMemBlockCreate(&m);if(!uniforms_){error="d3d9 uniform memory";return false;}
    // Native pass uniform arena (switch_prepared_pass.hpp): only with the native scene test switch.
    if(!requires_native_renderer()&&native_scene_enabled()&&!native_uniforms_.initialize(device_,FrameSlots)){error="native pass uniform arena";return false;}
    std::memset(dkMemBlockGetCpuAddr(uniforms_),0,UboSize);ubo_shadow_.assign(UboSize,0u);
    dkMemBlockMakerDefaults(&m,device_,UploadCmdSize);m.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
    upload_cmd_mem_=dkMemBlockCreate(&m);if(!upload_cmd_mem_){error="d3d9 upload command memory";return false;}
    DkCmdBufMaker cm;dkCmdBufMakerDefaults(&cm,device_);upload_cmd_=dkCmdBufCreate(&cm);
    dkCmdBufAddMemory(upload_cmd_,upload_cmd_mem_,0,UploadCmdSize);
    dkMemBlockMakerDefaults(&m,device_,StagingSize);m.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
    staging_=dkMemBlockCreate(&m);   // optional: without it every upload takes a block of its own
    dkMemBlockMakerDefaults(&m,device_,align(MaxQueries*QuerySlots*32u,DK_MEMBLOCK_ALIGNMENT));m.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
    reports_=dkMemBlockCreate(&m);if(!reports_){error="d3d9 query report memory";return false;}
    std::memset(dkMemBlockGetCpuAddr(reports_),0,align(MaxQueries*QuerySlots*32u,DK_MEMBLOCK_ALIGNMENT));
    dkMemBlockMakerDefaults(&m,device_,align(FrameSlots*MaxProbes*32u,DK_MEMBLOCK_ALIGNMENT));m.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
#if !OR2_SWITCH_RELEASE
    probes_=dkMemBlockCreate(&m);   // opt-in development draw probes
#endif
    dkMemBlockMakerDefaults(&m,device_,align(FrameSlots*MaxPhases*16u,DK_MEMBLOCK_ALIGNMENT));m.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
    phases_=dkMemBlockCreate(&m);   // optional (live-log GPU phases only)
    images_.reserve(MaxImages); // DkImage objects stay at fixed addresses
    // Borrowed framebuffer/depth descriptors also occupy images_ slots. Index
    // ownership by the actual descriptor slot, including those unowned holes.
    image_allocations_.resize(MaxImages);
    for(unsigned k=0;k<ReservedImageBlocks;++k){   // (optional: without them the blocks are made when needed)
        DkMemBlockMaker im;dkMemBlockMakerDefaults(&im,device_,32u<<20);im.flags=DkMemBlockFlags_GpuCached|DkMemBlockFlags_Image;
        if(auto b=dkMemBlockCreate(&im))image_spares_.push_back(b);else break;
    }
    startup_mark("d3d9 memory blocks");
    // Unbound texture stages: D3D9 pixel shaders read (0, 0, 0, 1) (as
    // PcSoftD3D9Device::sample); without these, handle 0 sampled the first
    // texture ever created.
    if(!solid_image(false,dummy2d_)||!solid_image(true,dummycube_)){error="d3d9 unbound texture images";return false;}
    startup_mark("d3d9 unbound images submitted");
    if constexpr(platform::gameplay_diag::Built){
        dkQueueWaitIdle(queue_);startup_mark("d3d9 unbound images done, queue error",dkQueueIsInErrorState(queue_)?1u:0u);}
    return true;
}
// A 1x1 opaque black RGBA8 image (2D, or a cube with six faces).
bool SwitchD3D9Device::solid_image(bool cube,std::uint32_t& index){
    if(!create_image(cube?DkImageType_Cubemap:DkImageType_2D,DkImageFormat_RGBA8_Unorm,1,1,cube?6u:1u,1,0,index))return false;
    DkMemBlockMaker sm;dkMemBlockMakerDefaults(&sm,device_,DK_MEMBLOCK_ALIGNMENT);sm.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
    auto stage=dkMemBlockCreate(&sm);if(!stage)return false;
    auto* cpu=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(stage));
    for(unsigned f=0;f<6u;++f){const std::uint8_t px[4]{0,0,0,255};std::memcpy(cpu+f*DK_IMAGE_LINEAR_STRIDE_ALIGNMENT,px,4);}
    DkImageView view;dkImageViewDefaults(&view,&images_[index]);if(cube)view.type=DkImageType_2DArray;
    for(unsigned f=0;f<(cube?6u:1u);++f){
        const DkCopyBuf src{dkMemBlockGetGpuAddr(stage)+f*DK_IMAGE_LINEAR_STRIDE_ALIGNMENT,0u,0u};const DkImageRect rect{0u,0u,f,1u,1u,1u};
        dkCmdBufCopyBufferToImage(upload_cmd_,&src,&view,&rect,0u);
    }
    submit_upload(stage);
    return true;
}
// The uploads run on the render queue, in order before every later draw; the
// staging block and the command memory stay until the upload's fence passes.
// Upload staging memory: from the persistent ring (its space comes back as the uploads' fences
// pass), or a block of its own when the ring has no room (stage: freed with the upload).
bool SwitchD3D9Device::staging_alloc(std::uint32_t size,DkMemBlock& stage,DkGpuAddr& gpu,std::uint8_t*& cpu){
    stage=nullptr;size=align(std::max(size,1u),256u);
    if(staging_&&size<=StagingSize/2u){
        reap_uploads(false);
        std::uint64_t at=staging_head_;const std::uint64_t off=at%StagingSize;
        if(off+size>StagingSize)at+=StagingSize-off;                 // to the ring's start
        if(at+size-staging_tail_<=StagingSize){
            staging_head_=at+size;
            gpu=dkMemBlockGetGpuAddr(staging_)+at%StagingSize;cpu=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(staging_))+at%StagingSize;
            return true;
        }
    }
    DkMemBlockMaker sm;dkMemBlockMakerDefaults(&sm,device_,align(size,DK_MEMBLOCK_ALIGNMENT));sm.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
    stage=dkMemBlockCreate(&sm);if(!stage)return false;
    gpu=dkMemBlockGetGpuAddr(stage);cpu=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(stage));
    return true;
}
void SwitchD3D9Device::submit_upload(DkMemBlock stage){
    dkQueueSubmitCommands(queue_,dkCmdBufFinishList(upload_cmd_));
    uploads_.push_back(PendingUpload{stage,{},staging_head_});
    dkQueueSignalFence(queue_,&uploads_.back().fence,false);
    dkQueueFlush(queue_);
    ++uploads_since_clear_;
    // About 1 KB of commands per texture: past 512 uploads without a clear, wait for all of them.
    reap_uploads(uploads_since_clear_>=512u);
}
void SwitchD3D9Device::reap_uploads(bool all){
    if(all&&!uploads_.empty())dkQueueWaitIdle(queue_);
    while(!uploads_.empty()&&(all||dkFenceWait(&uploads_.front().fence,0)==DkResult_Success)){
        if(uploads_.front().stage)dkMemBlockDestroy(uploads_.front().stage);
        staging_tail_=uploads_.front().ring_end;uploads_.pop_front();
    }
    if(uploads_.empty()&&uploads_since_clear_){   // no list in flight: the command memory is free again
        dkCmdBufClear(upload_cmd_);dkCmdBufAddMemory(upload_cmd_,upload_cmd_mem_,0,UploadCmdSize);uploads_since_clear_=0;
    }
}
void SwitchD3D9Device::shutdown(){
    // Caller joined traversal then Relay. A stable detached native transport
    // outlives late publication deleters; GPU storage lives through queue idle.
    native_pass_shutdown_=true;
    if(native_pass_holder_){native_pass_holder_->end_frame();native_pass_holder_->detach();}
    // Publications can retire through the native scene transport later: it stays allocated, detached.
    if(scene_transport_)scene_transport_->detach();
    pixel_uniform_slots_={};
    surface_index_cache_.clear();
    if(queue_)dkQueueWaitIdle(queue_);
    native_uniforms_.destroy(); // AFTER the last GPU read, including direct shutdown.
    ffp_observed_up_.shutdown(nullptr); // Its code is no longer referenced by the idle queue.
    for(auto& refs:surface_refs_){for(auto h:refs)release(h);refs.clear();}
    surface_batch_.shutdown(queue_);
    surface_failed_=false;
#if OR2_GAMEPLAY_DIAGNOSTICS
    sky_alpha_ready_=false;sky_alpha_draws_=sky_alpha_total_=0;
    world_early_.shutdown(nullptr); // The enclosing device waited for its queue above.
    world_early_selected_=false;world_early_draws_=world_early_total_=world_early_rejected_=0;
#endif
    reap_resources(true);
    reap_uploads(true);
    if(upload_cmd_)dkCmdBufDestroy(upload_cmd_);upload_cmd_=nullptr;
    for(auto b:data_blocks_)dkMemBlockDestroy(b);data_blocks_.clear();
    for(auto b:image_blocks_)dkMemBlockDestroy(b);image_blocks_.clear();
    for(auto b:image_spares_)dkMemBlockDestroy(b);image_spares_.clear();
    for(auto* b:{&code_,&descriptors_,&uniforms_,&upload_cmd_mem_,&up_ring_,&reports_,&probes_,&phases_,&staging_})if(*b){dkMemBlockDestroy(*b);*b=nullptr;}
}
void SwitchD3D9Device::add_ref(std::uint32_t h){
    auto* o=object(h);if(!o||!o->kind)return;
    ++o->references;
    if(o->kind==KSurface&&o->parent)add_ref(o->parent);
}
void SwitchD3D9Device::release(std::uint32_t h){
    auto* o=object(h);if(!o||!o->kind||!o->references)return;
    if(o->kind==KBuffer&&o->references==1u)surface_index_cache_.invalidate(h);
    --o->references;
    if(!o->references&&(o->kind==KTexture||o->kind==KSurface))native_pass_resources_changed();
    // Surface records are weak metadata; each outstanding surface reference owns
    // one parent reference. Cache entries never pin an unloaded bank's image.
    if(o->kind==KSurface&&o->parent){release(o->parent);return;}
    if(!o->references&&!o->retirement_pending){o->retirement_pending=true;released_.push_back(h);}
}
bool SwitchD3D9Device::resource_bound(std::uint32_t h)const{
    if(h==vertex_shader||h==pixel_shader||h==declaration||h==indices||h==colour_target_||h==depth_target_)return true;
    for(const auto t:textures)if(t==h)return true;
    for(const auto& s:streams)if(s.buffer==h)return true;
    for(const auto target:{colour_target_,depth_target_})
        if(target&&target<=objects_.size()&&objects_[target-1].parent==h)return true;
    return false;
}
void SwitchD3D9Device::retire_resources(){
    if(released_.empty()||!cmd_)return;
    RetiredResources batch;
    auto keep=released_.begin();
    for(const auto h:released_){auto* o=object(h);
        if(!o||!o->kind)continue;
        if(o->references){o->retirement_pending=false;continue;}
        if(resource_bound(h)||typed_leased(h)){*keep++=h;continue;}   // a typed import still views it: kept
        batch.handles.push_back(h);
    }
    released_.erase(keep,released_.end());
    if(batch.handles.empty())return;
    // The fence belongs to stable deque storage, and follows the last commands
    // that can still read these images/buffers. Never wait on the CPU here.
    retired_.push_back(std::move(batch));dkCmdBufSignalFence(cmd_,&retired_.back().fence,true);
}
void SwitchD3D9Device::reap_resources(bool all){
    while(!retired_.empty()&&(all||dkFenceWait(&retired_.front().fence,0)==DkResult_Success)){
        for(const auto h:retired_.front().handles){auto* o=object(h);if(!o||!o->kind)continue;
            if(o->references){o->retirement_pending=false;continue;}
            if(resource_bound(h)){released_.push_back(h);continue;}
            if(o->kind==KBuffer&&o->gpu){
                for(std::uint32_t b=0;b<data_blocks_.size();++b){const auto base=dkMemBlockGetGpuAddr(data_blocks_[b]);
                    if(o->gpu>=base&&o->gpu-base<dkMemBlockGetSize(data_blocks_[b])){
                        data_free_.give({b,std::uint32_t(o->gpu-base),align(std::max(o->size,4u),16u)});break;}}
            }else if(o->kind==KTexture||(o->kind==KSurface&&!o->parent)){
                if(!o->archive_texture&&o->image<image_allocations_.size()){
                    if(image_allocations_[o->image].size)image_free_.give(image_allocations_[o->image]);
                    else external_images_.erase(std::remove_if(external_images_.begin(),external_images_.end(),
                        [image=o->image](const auto& entry){return entry.first==image;}),external_images_.end());
                    image_allocations_[o->image]={};
                    free_images_.push_back(o->image);
                }
            }
            *o=Object{};o->references=0;
        }
        retired_.pop_front();
    }
}
std::uint32_t SwitchD3D9Device::create_vertex_buffer(std::uint32_t n,std::uint32_t,std::uint32_t,std::uint32_t){
    if constexpr(render::typed::native_renderer_required)return 0u;
    census::note(census::Buffer);
    Object o;o.kind=KBuffer;o.size=n;if(!allocate(std::max(n,4u),16,o.gpu,o.cpu)){errors.push_back("vertex buffer memory");return 0;}
    objects_.push_back(std::move(o));return std::uint32_t(objects_.size());}
std::uint32_t SwitchD3D9Device::create_index_buffer(std::uint32_t n,std::uint32_t,std::uint32_t,std::uint32_t){
    return create_vertex_buffer(n,0,0,0);}
std::uint32_t SwitchD3D9Device::create_immutable_geometry(const platform::PcImmutableBufferSource& source,bool){
    if constexpr(render::typed::native_renderer_required)return 0u;
    if(!source.storage||!source.size||source.offset>source.storage->size()||
       source.size>source.storage->size()-source.offset)return 0u;
    Object buffer;
    buffer.kind=KBuffer;buffer.size=source.size;buffer.immutable=source;
    objects_.push_back(std::move(buffer));has_immutable_buffers_=true;
    return std::uint32_t(objects_.size());
}
bool SwitchD3D9Device::materialize_geometry(Object& buffer){
    if(!buffer.immutable.storage)return true;
    census::note(census::Buffer);
    if(!allocate(std::max(buffer.size,4u),16,buffer.gpu,buffer.cpu)){
        errors.push_back("immutable geometry buffer memory");return false;
    }
    std::memcpy(buffer.cpu,buffer.immutable.data(),buffer.size);
    if constexpr(platform::DevSwitches)
        std::fprintf(stderr,"[pmt compatibility geometry] materialized=1 bytes=%u\n",buffer.size);
    buffer.immutable={};
    return true;
}
std::uint8_t* SwitchD3D9Device::lock(std::uint32_t h,std::uint32_t off,std::uint32_t size,std::uint32_t){
    census::note(census::BufferLock);
    auto* o=object(h);if(!o||o->kind!=KBuffer||off>o->size||size>o->size-off)return nullptr;
    if(!materialize_geometry(*o))return nullptr;
    native_pass_buffer_will_change(h); // BEFORE exposing actual mapped VB/IB bytes
    surface_index_cache_.invalidate(h);
    if(o->buffer_locked!=std::numeric_limits<std::uint32_t>::max())++o->buffer_locked;
    return o->cpu+off;}
void SwitchD3D9Device::unlock(std::uint32_t h){
    native_pass_buffer_will_change(h); // catches a publication formed during a write scope
    surface_index_cache_.invalidate(h);auto* o=object(h);
    if(o&&o->kind==KBuffer&&o->buffer_locked&&o->buffer_locked!=std::numeric_limits<std::uint32_t>::max())--o->buffer_locked;
}
std::uint32_t SwitchD3D9Device::buffer_size(std::uint32_t h){auto* o=object(h);return o&&o->kind==KBuffer?o->size:0u;}
platform::PcBufferReadView SwitchD3D9Device::buffer_read_view(std::uint32_t h){
    const auto* o=object(h);
    if(!o||o->kind!=KBuffer||o->buffer_locked||!o->size)return {};
    if(o->immutable.storage)return {o->immutable.data(),o->size};
    if(!o->cpu)return {};
    return {o->cpu,o->size};
}
std::uint32_t SwitchD3D9Device::create_vertex_declaration(const PcVertexElement* e){
    if constexpr(render::typed::native_renderer_required)return 0u;
    census::note(census::Declaration);
    Object o;o.kind=KDecl;for(;;++e){o.elements.push_back(*e);if(e->stream==PcDeclEndStream)break;}
    objects_.push_back(std::move(o));return std::uint32_t(objects_.size());}
std::uint32_t SwitchD3D9Device::get_declaration(std::uint32_t h,PcVertexElement* out){
    auto* o=object(h);if(!o||o->kind!=KDecl)return 0;if(out)std::copy(o->elements.begin(),o->elements.end(),out);return std::uint32_t(o->elements.size());}
std::uint32_t SwitchD3D9Device::create_vertex_shader(const std::uint32_t* t){
    if constexpr(render::typed::native_renderer_required)return 0u;
    Object o;o.kind=KVs;
    if(requires_native_renderer()){
        // The game still stores its shader handles. Native programs come from the material catalogue.
        if(!t||t[0]!=0xfffe0101u)return 0;
    }else{
        census::note(census::Shader);
        if(!pc_shader_split(t,o.program)||o.program.blobs.size()>16){errors.push_back("vertex shader not made of EXE blobs");return 0;}
        o.spec=find_spec(0u,o.program.blobs);
    }
    objects_.push_back(std::move(o));return std::uint32_t(objects_.size());}
std::uint32_t SwitchD3D9Device::create_pixel_shader(const std::uint32_t* t){
    if constexpr(render::typed::native_renderer_required)return 0u;
    Object o;o.kind=KPs;
    if(requires_native_renderer()){
        if(!t||(t[0]!=0xffff0101u&&t[0]!=0xffff0104u))return 0;
    }else{
        census::note(census::Shader);
        if(!pc_shader_split(t,o.program)||o.program.blobs.size()>16){errors.push_back("pixel shader not made of EXE blobs");return 0;}
        o.spec=find_spec(o.program.version==0xffff0101u?1u:2u,o.program.blobs);
    }
    objects_.push_back(std::move(o));return std::uint32_t(objects_.size());}
std::uint32_t SwitchD3D9Device::create_texture_from_file(const PcTextureFileRequest& q){
    platform::PcAuthoredTextureInfo authored;
    if(q.archive&&g_texture_dump_dir.empty()&&(requires_native_renderer()?pc_native_archive_texture(q,authored):pc_authored_archive_texture(q,authored))&&
       (requires_native_renderer()||!expand_switch_bc_texture(authored.width,authored.height))){
        Object texture;
        texture.kind=KTexture;
        texture.width=authored.width;texture.height=authored.height;texture.levels=authored.levels;
        texture.cube=q.cube;
        texture.archive_texture=std::make_unique<PcTextureFileRequest>(q);
        objects_.push_back(std::move(texture));
        has_archive_textures_=true;
        if(OR2_ENV_ON("OR2_TYPED_PMT_COMPAT_TEXTURE_CENSUS"))
            std::fprintf(stderr,"[pmt compatibility textures] deferred=1 bytes=%u\n",q.size);
        return std::uint32_t(objects_.size());
    }
    PcDdsTexture t;std::string error;
    if(!prepare_texture_file(q,t,error)){errors.push_back(error);return 0;}
    return create_texture_prepared(t,false);
}
// The file decoded into the levels the device uploads (no device state: the relay runs it on the
// game thread while the render thread replays).
bool SwitchD3D9Device::prepare_texture_file(const PcTextureFileRequest& q,PcDdsTexture& t,std::string& error){
    LoadOperationTrace timing("Switch texture preparation");
    if(!pc_texture_file_parse(q,t,error))return false;   // R102: the file parsed ahead when it was
    if(!g_texture_dump_dir.empty()&&t.width==512u&&t.height==256u&&!t.faces.empty()&&!t.faces[0].empty()){   // development
        static unsigned n=0;char name[160];
        std::snprintf(name,sizeof name,"%s/tex-%03u-f%u-ck%08x-%ux%u.bin",g_texture_dump_dir.c_str(),n++,unsigned(t.format),q.colour_key,t.width,t.height);
        if(std::FILE* f=std::fopen(name,"wb")){std::fwrite(t.faces[0][0].data.data(),1,t.faces[0][0].data.size(),f);std::fclose(f);}
        if(q.data&&q.size>=128u){std::snprintf(name,sizeof name,"%s/tex-%03u-file.dds",g_texture_dump_dir.c_str(),n-1);
            if(std::FILE* f=std::fopen(name,"wb")){std::fwrite(q.data,1,q.size,f);std::fclose(f);}}
    }
    // Narrow BC images (one side <= 32 texels, e.g. the 256x32 SUMO_FE strip with the
    // NOT AVAILABLE label and the grey menu dashes) sample corrupted on the console when
    // uploaded compressed; they go up as RGBA8 (checked on hardware 2026-10-07 with
    // decompress_textures=1, which forces it for every BC file).
    if(t.format!=PcDdsTexture::Format::rgba8&&expand_switch_bc_texture(t.width,t.height)){
        for(unsigned f=0;f<t.faces.size();++f)for(unsigned l=0;l<t.faces[f].size();++l)t.faces[f][l].data=pc_dds_rgba(t,f,l);
        t.format=PcDdsTexture::Format::rgba8;t.alpha_floor=-1;
    }
    return true;
}
// The image of a decoded file and its upload. placeholder (the relay, which handed out the handle
// already): a failure still makes an object, without an image (drawn as an unbound stage).
std::uint32_t SwitchD3D9Device::create_texture_prepared(PcDdsTexture& t,bool placeholder){
    Object texture;
    const auto handle=std::uint32_t(objects_.size()+1u);
    if(!upload_file_texture(t,texture,handle)&&!placeholder)return 0u;
    objects_.push_back(std::move(texture));
    return handle;
}
bool SwitchD3D9Device::upload_file_texture(PcDdsTexture& t,Object& o,std::uint32_t handle){
    census::note(census::TextureFile);
    LoadOperationTrace timing("Switch texture upload");
    // Development (loading_trace): the parts of an upload over 2 ms.
    const bool parts=platform::g_loading_trace.load(std::memory_order_relaxed);
    const std::uint64_t p0=parts?armGetSystemTick():0u;std::uint64_t p1=0,p2=0,p3=0;
    std::uint32_t index=0;
    if(!create_image(t.cube?DkImageType_Cubemap:DkImageType_2D,
        t.format==PcDdsTexture::Format::bc1?DkImageFormat_RGBA_BC1:t.format==PcDdsTexture::Format::bc2?DkImageFormat_RGBA_BC2:
        t.format==PcDdsTexture::Format::bc3?DkImageFormat_RGBA_BC3:DkImageFormat_RGBA8_Unorm,
        t.width,t.height,t.cube?6u:1u,t.levels,0,index))return false;
    auto& image=images_[index];
    if(parts)p1=armGetSystemTick();
    // Staging copy of every face/level, then GPU copies.
    std::size_t staging=0;for(const auto& f:t.faces)for(const auto& l:f)staging+=align(std::uint32_t(l.data.size()),DK_IMAGE_LINEAR_STRIDE_ALIGNMENT);
    DkMemBlock stage{};DkGpuAddr gpu{};std::uint8_t* cpu{};
    if(!staging_alloc(std::uint32_t(staging),stage,gpu,cpu)){
        image_free_.give(image_allocations_[index]);image_allocations_[index]={};free_images_.push_back(index);
        errors.push_back("texture staging");return false;
    }
    if(parts)p2=armGetSystemTick();
    std::uint32_t at=0;
    for(unsigned f=0;f<t.faces.size();++f)for(unsigned l=0;l<t.faces[f].size();++l){
        const auto& lv=t.faces[f][l];std::memcpy(cpu+at,lv.data.data(),lv.data.size());
        DkImageView view;dkImageViewDefaults(&view,&image);view.mipLevelOffset=std::uint8_t(l);view.mipLevelCount=1;
        if(t.cube){view.type=DkImageType_2DArray;}
        const DkCopyBuf src{gpu+at,0u,0u};const DkImageRect rect{0u,0u,f,lv.width,lv.height,1u};
        dkCmdBufCopyBufferToImage(upload_cmd_,&src,&view,&rect,0u);
        at+=align(std::uint32_t(lv.data.size()),DK_IMAGE_LINEAR_STRIDE_ALIGNMENT);
    }
    submit_upload(stage);
    if(parts)p3=armGetSystemTick();
    if(!g_texture_dump_dir.empty()&&t.width==512u&&t.height==256u&&!t.faces.empty()&&!t.faces[0].empty()){   // development: by handle
        char name[160];std::snprintf(name,sizeof name,"%s/handle-%04u-f%u-%ux%u.bin",g_texture_dump_dir.c_str(),unsigned(handle),
            unsigned(t.format),t.width,t.height);
        if(std::FILE* f=std::fopen(name,"wb")){std::fwrite(t.faces[0][0].data.data(),1,t.faces[0][0].data.size(),f);std::fclose(f);}
    }
    o.kind=KTexture;o.image=index;o.cube=t.cube;o.width=t.width;o.height=t.height;o.levels=t.levels;
    o.min_alpha=t.alpha_floor>=0?std::uint8_t(t.alpha_floor):texture_min_alpha(t);
    if(parts){const std::uint64_t p4=armGetSystemTick();
        auto ms=[](std::uint64_t a,std::uint64_t b){return double(armTicksToNs(b-a))/1e6;};
        if(ms(p0,p4)>2.0)std::printf("[upload parts] %ux%u levels=%u format=%u bytes=%zu staging-ring=%u: image %.2f, staging %.2f, copy+submit %.2f, min alpha %.2f ms\n",
            t.width,t.height,t.levels,unsigned(t.format),staging,unsigned(stage==nullptr),ms(p0,p1),ms(p1,p2),ms(p2,p3),ms(p3,p4));}
    return true;
}
bool SwitchD3D9Device::make_archive_texture_resident(std::uint32_t handle){
    auto* texture=object(handle);
    if(!texture||!texture->archive_texture)return true;
    add_ref(handle);
    const struct Hold {
        SwitchD3D9Device& device;std::uint32_t handle;
        ~Hold(){device.release(handle);}
    } hold{*this,handle};
    PcDdsTexture decoded;
    std::string error;
    if(!pc_texture_file_parse(*texture->archive_texture,decoded,error)){
        errors.push_back(error);return false;
    }
    if(!upload_file_texture(decoded,*texture,handle))return false;
    if(OR2_ENV_ON("OR2_TYPED_PMT_COMPAT_TEXTURE_CENSUS"))
        std::fprintf(stderr,"[pmt compatibility textures] materialized=1 bytes=%u\n",texture->archive_texture->size);
    texture->archive_texture.reset();
    return true;
}
bool SwitchD3D9Device::make_bound_archive_textures_resident(){
    if(!has_archive_textures_)return true;
    for(unsigned slot=0;slot<6u;++slot)
        if(!make_archive_texture_resident(textures[slot]))return false;
    return true;
}
// The lowest alpha any texel of any level can sample (BC1 punch-through 0, BC3 its lowest endpoint
// or 0 in the 6-value mode): with it >= ALPHAREF a texture alone cannot fail the alpha test.
std::uint8_t SwitchD3D9Device::texture_min_alpha(const PcDdsTexture& t){
    return pc_dds_alpha_floor(t);
}
bool SwitchD3D9Device::create_image(DkImageType type,DkImageFormat format,std::uint32_t w,std::uint32_t h,std::uint32_t layers,
                                    std::uint32_t levels,std::uint32_t flags,std::uint32_t& index){
    reap_resources();
    if(free_images_.empty()&&images_.size()>=MaxImages){
        errors.push_back("image descriptor pool full");
        static bool told=false;if(!told){told=true;std::fprintf(stderr,"[switch_d3d9] image descriptor pool full (%u): textures not made\n",MaxImages);}
        return false;}
    DkImageLayoutMaker lm;dkImageLayoutMakerDefaults(&lm,device_);
    lm.type=type;lm.format=format;lm.flags=flags;
    lm.dimensions[0]=w;lm.dimensions[1]=h;lm.dimensions[2]=layers;lm.mipLevels=levels;
    DkImageLayout layout;dkImageLayoutInitialize(&layout,&lm);
    const auto size=std::uint32_t(dkImageLayoutGetSize(&layout)),al=dkImageLayoutGetAlignment(&layout);
    GpuFreeRanges::Range allocation{};
    if(!image_free_.take(size,al,allocation)){
      image_used_=align(image_used_,al);
      if(image_blocks_.empty()||image_used_+size>image_block_size_){
        image_block_size_=std::max<std::uint32_t>(32u<<20,align(size,DK_MEMBLOCK_ALIGNMENT));
        DkMemBlock b{};
        if(image_block_size_==(32u<<20)&&!image_spares_.empty()){b=image_spares_.back();image_spares_.pop_back();}   // made at initialisation
        else{
            DkMemBlockMaker m;dkMemBlockMakerDefaults(&m,device_,image_block_size_);m.flags=DkMemBlockFlags_GpuCached|DkMemBlockFlags_Image;
            b=dkMemBlockCreate(&m);
        }
        if(!b){errors.push_back("texture memory");return false;}image_blocks_.push_back(b);image_used_=0;
      }
      allocation={std::uint32_t(image_blocks_.size()-1),image_used_,size};image_used_+=size;
    }
    const bool reused=!free_images_.empty();
    if(reused){index=free_images_.back();free_images_.pop_back();}
    else{index=std::uint32_t(images_.size());images_.emplace_back();}
    auto& image=images_[index];image_allocations_.at(index)=allocation;
    dkImageInitialize(&image,&layout,image_blocks_[allocation.block],allocation.offset);
    DkImageView view;dkImageViewDefaults(&view,&image);
    auto* desc=static_cast<DkImageDescriptor*>(dkMemBlockGetCpuAddr(descriptors_));
    dkImageDescriptorInitialize(&desc[index],&view,false,false);
    // Empty render targets have no upload submission. Invalidate on the draw
    // command stream before use, rather than stranding this on upload_cmd_.
    descriptors_dirty_=true;
    native_pass_resources_changed(); // descriptor identity/reuse on the owning renderer
    if(reused){++pixel_gen_;invalidate_bound();}
    return true;
}
// ---- renderer-init objects (404250) ----
namespace {
std::uint32_t texel_bytes(std::uint32_t format){
    switch(format){case 21:case 22:return 4;case 23:return 2;case 75:return 4;default:return 0;}
}
}
std::uint32_t SwitchD3D9Device::empty_texture(bool cube,std::uint32_t w,std::uint32_t h,std::uint32_t levels,std::uint32_t format,std::uint32_t usage){
    census::note(census::EmptyTexture);
    if(!texel_bytes(format)||!w||!h||format==75u){errors.push_back("empty texture format");return 0;}
    if(levels==0){levels=1;for(std::uint32_t m=std::max(w,h);m>1;m>>=1)++levels;}
    const auto fmt=format==23u?DkImageFormat_RGB565_Unorm:DkImageFormat_RGBA8_Unorm;
    std::uint32_t index=0;
    if(!create_image(cube?DkImageType_Cubemap:DkImageType_2D,fmt,w,h,cube?6u:1u,levels,(usage&1u)?DkImageFlags_UsageRender:0u,index))return 0;
    Object o;o.kind=KTexture;o.image=index;o.cube=cube;o.format=format;o.width=w;o.height=h;o.levels=levels;
    objects_.push_back(std::move(o));return std::uint32_t(objects_.size());
}
std::uint32_t SwitchD3D9Device::create_cube_texture(std::uint32_t edge,std::uint32_t levels,std::uint32_t usage,std::uint32_t format,std::uint32_t){
    return empty_texture(true,edge,edge,levels,format,usage);}
std::uint32_t SwitchD3D9Device::create_texture(std::uint32_t w,std::uint32_t h,std::uint32_t levels,std::uint32_t usage,std::uint32_t format,std::uint32_t){
    return empty_texture(false,w,h,levels,format,usage);}
std::uint32_t SwitchD3D9Device::create_depth_stencil_surface(std::uint32_t w,std::uint32_t h,std::uint32_t format,std::uint32_t,std::uint32_t,std::uint32_t){
    census::note(census::DepthSurface);
    if(format!=75u){errors.push_back("depth-stencil format");return 0;}
    std::uint32_t index=0;
    if(!create_image(DkImageType_2D,DkImageFormat_Z24S8,w,h,1,1,DkImageFlags_UsageRender,index))return 0;
    Object o;o.kind=KSurface;o.image=index;o.format=format;o.width=w;o.height=h;
    objects_.push_back(std::move(o));return std::uint32_t(objects_.size());
}
std::array<std::uint32_t,2> SwitchD3D9Device::retain_reflection_images(const DkImage& cube,const DkImage& depth,
        std::uint32_t edge,std::shared_ptr<const void> lease){
    if(!edge||!lease)return {};
    reap_resources();
    if(MaxImages-images_.size()+free_images_.size()<2u)return {};
    objects_.reserve(objects_.size()+2u);
    external_images_.reserve(external_images_.size()+2u);
    auto* descriptors=static_cast<DkImageDescriptor*>(dkMemBlockGetCpuAddr(descriptors_));
    const auto retain=[&](const DkImage& source,bool is_cube){
        const bool reuse=!free_images_.empty();
        const auto index=reuse?free_images_.back():std::uint32_t(images_.size());
        if(reuse){free_images_.pop_back();images_[index]=source;}
        else images_.push_back(source);
        DkImageView view;
        dkImageViewDefaults(&view,&images_[index]);
        dkImageDescriptorInitialize(&descriptors[index],&view,false,false);
        image_allocations_[index]={};
        Object object;
        object.kind=is_cube?KTexture:KSurface;
        object.image=index;
        object.cube=is_cube;
        object.format=is_cube?21u:75u;
        object.width=object.height=edge;
        object.levels=1u;
        objects_.push_back(std::move(object));
        external_images_.emplace_back(index,lease);
        return std::uint32_t(objects_.size());
    };
    const auto colour=retain(cube,true);
    const auto z=retain(depth,false);
    descriptors_dirty_=true;
    native_pass_resources_changed();
    ++pixel_gen_;
    invalidate_bound();
    return {colour,z};
}
std::uint32_t SwitchD3D9Device::surface_of(std::uint32_t t,std::uint32_t face,std::uint32_t level){
    auto* o=object(t);if(!o||o->kind!=KTexture||!o->format)return 0;
    if(face>=(o->cube?6u:1u)||level>=o->levels)return 0;
    // One surface object per (texture, face, level), as D3D9 returns the same surface.
    for(std::size_t k=0;k<objects_.size();++k){const auto& x=objects_[k];
        if(x.kind==KSurface&&x.parent==t&&x.face==face&&x.level==level){const auto h=std::uint32_t(k+1);add_ref(h);return h;}}
    Object s;s.kind=KSurface;s.parent=t;s.face=face;s.level=level;s.format=o->format;s.image=o->image;s.cube=o->cube;
    s.width=std::max(1u,o->width>>level);s.height=std::max(1u,o->height>>level);
    s.references=0;objects_.push_back(std::move(s));const auto h=std::uint32_t(objects_.size());add_ref(h);return h;
}
std::uint32_t SwitchD3D9Device::get_cube_map_surface(std::uint32_t c,std::uint32_t face,std::uint32_t level){
    auto* o=object(c);if(!o||!o->cube)return 0;return surface_of(c,face,level);}
std::uint32_t SwitchD3D9Device::get_surface_level(std::uint32_t t,std::uint32_t level){
    auto* o=object(t);if(!o||o->cube)return 0;return surface_of(t,0,level);}
std::uint8_t* SwitchD3D9Device::lock_rect(std::uint32_t s,std::uint32_t& pitch){
    auto* o=object(s);pitch=0;if(!o||o->kind!=KSurface||!o->parent)return nullptr;
    o->texels.assign(std::size_t(o->width)*o->height*texel_bytes(o->format),0);
    pitch=o->width*texel_bytes(o->format);return o->texels.data();}
void SwitchD3D9Device::unlock_rect(std::uint32_t s){
    auto* o=object(s);if(!o||o->kind!=KSurface||!o->parent||o->texels.empty())return;
    census::note(census::TextureUpload);
    // D3D memory layout to the image format: X8R8G8B8/A8R8G8B8 (B,G,R,A
    // bytes) become RGBA8 (X8 reads as opaque); R5G6B5 is uploaded as is.
    std::vector<std::uint8_t> data(o->texels.size());
    const std::size_t n=std::size_t(o->width)*o->height;
    if(o->format==23u)data=o->texels;
    else for(std::size_t k=0;k<n;++k){data[k*4]=o->texels[k*4+2];data[k*4+1]=o->texels[k*4+1];data[k*4+2]=o->texels[k*4];
        data[k*4+3]=o->format==22u?0xffu:o->texels[k*4+3];}
    DkMemBlock stage{};DkGpuAddr stage_gpu{};std::uint8_t* stage_cpu{};
    if(!staging_alloc(std::uint32_t(data.size()),stage,stage_gpu,stage_cpu)){errors.push_back("surface upload staging");return;}
    std::memcpy(stage_cpu,data.data(),data.size());
    auto& image=images_[o->image];
    DkImageView view;dkImageViewDefaults(&view,&image);view.mipLevelOffset=std::uint8_t(o->level);view.mipLevelCount=1;
    if(o->cube)view.type=DkImageType_2DArray;
    const DkCopyBuf src{stage_gpu,0u,0u};const DkImageRect rect{0u,0u,o->face,o->width,o->height,1u};
    dkCmdBufCopyBufferToImage(upload_cmd_,&src,&view,&rect,0u);
    submit_upload(stage);
    native_pass_resources_changed(); // texture upload completed in owning/drained context
    o->texels.clear();
}
std::uint32_t SwitchD3D9Device::sampler_index(std::uint32_t st){
    const auto key=switch_sampler_key(sampler[st]);
    auto& memo=sampler_memo_[st];                      // [0..9] the tuple, [10] its index
    if(g_pc_state_cache&&sampler_memo_valid_[st]&&std::equal(key.begin(),key.end(),memo.begin()))return memo[10];
    const std::uint32_t index=sampler_lookup(key);
    std::copy(key.begin(),key.end(),memo.begin());memo[10]=index;sampler_memo_valid_[st]=true;
    return index;
}
std::uint32_t SwitchD3D9Device::sampler_lookup(std::uint32_t st,const std::array<std::uint32_t,9>& key){
    SwitchSamplerKey complete{};std::copy(key.begin(),key.end(),complete.begin());complete[9]=sampler[st][d3d9::SAMP_MAXANISOTROPY];
    return sampler_lookup(complete);
}
std::uint32_t SwitchD3D9Device::sampler_lookup(const SwitchSamplerKey& key){
    for(std::uint32_t k=0;k<samplers_.size();++k)if(samplers_[k]==key)return k;
    if(samplers_.size()>=MaxSamplers)return 0;
    DkSampler d;dkSamplerDefaults(&d);
    d.wrapMode[0]=wrap(key[0]);d.wrapMode[1]=wrap(key[1]);d.wrapMode[2]=wrap(key[2]);
    const auto b=key[3];d.borderColor[0].value_f=((b>>16)&255)/255.f;d.borderColor[1].value_f=((b>>8)&255)/255.f;
    d.borderColor[2].value_f=(b&255)/255.f;d.borderColor[3].value_f=(b>>24)/255.f;
    d.magFilter=key[4]>=2?DkFilter_Linear:DkFilter_Nearest;d.minFilter=key[5]>=2?DkFilter_Linear:DkFilter_Nearest;
    d.mipFilter=key[6]==0?DkMipFilter_None:key[6]==1?DkMipFilter_Nearest:DkMipFilter_Linear;
    d.lodBias=d3d9::sampler_finite_bias(key[7]);d.lodClampMin=float(key[8]);
    if(d3d9::sampler_base_mip(key[6],key[7]))d.lodClampMax=d.lodClampMin;
    if(key[5]==3)d.maxAnisotropy=float(std::max<std::uint32_t>(1,key[9]));
    auto* base=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(descriptors_))+MaxImages*sizeof(DkImageDescriptor);
    dkSamplerDescriptorInitialize(reinterpret_cast<DkSamplerDescriptor*>(base)+samplers_.size(),&d);
    descriptors_dirty_=true;
    samplers_.push_back(key);return std::uint32_t(samplers_.size()-1);
}
void SwitchD3D9Device::apply_viewport(){
    // D3D9 viewport (PC pixels) -> framebuffer pixels of the PC screen rectangle.
    const float sx=float(frame_w_)/float(pc_w_),sy=float(frame_h_)/float(pc_h_);
    const float x=float(frame_x_)+float(viewport_[0])*sx,y=float(frame_y_)+float(viewport_[1])*sy;
    const float w=float(viewport_[2])*sx,h=float(viewport_[3])*sy;
    const DkViewport vp{x,y,w,h,d3d9::f(viewport_[4]),d3d9::f(viewport_[5])};
    const DkScissor sc{std::uint32_t(x),std::uint32_t(y),std::uint32_t(w),std::uint32_t(h)};
    dkCmdBufSetViewports(cmd_,0,&vp,1);dkCmdBufSetScissors(cmd_,0,&sc,1);
    if(!requires_native_renderer()){
        const float fix[4]{1.f/w,1.f/h,0.f,float(diag_mode)};
        push_ubo(UboVsFix,0x100,0,16,fix);
    }
}
// A specialised pixel program: without its discard while the alpha test is off (or ALWAYS),
// so the GPU tests depth before the shader (early Z); the alpha-test block it lacks discards
// nothing in that state (pc_ps*_uber_fsh: alpha_test.x = the test, w = 1 the diagnostic "no test").
const DkShader* SwitchD3D9Device::spec_pixel_shader(const Spec& s,std::uint16_t* reads,const PixelUniformSlot** usage)const{
    if(usage)*usage=nullptr;
    // Specialised pixel epilogues use the same clamped, rounded UNORM8 alpha
    // comparison as FFP. GEQUAL0 and LEQUAL255 cannot reject either. The trial
    // only selects already-generated no-discard shaders; actual cutouts retain
    // their original alpha test. No texture-opacity assumption is sufficient.
    const bool tested=diag_mode!=1u&&(g_pc_pixel_alpha_early?
        ffp_alpha_test_can_reject(render[d3d9::RS_ALPHATESTENABLE]!=0u,render[d3d9::RS_ALPHAFUNC],render[d3d9::RS_ALPHAREF]):
        render[d3d9::RS_ALPHATESTENABLE]!=0u&&render[d3d9::RS_ALPHAFUNC]!=8u);
    // The variant of this draw state (switch_d3d9_spec.cpp), else the generic program.
    if(!s.variants.empty()){
        const auto key=const_cast<SwitchD3D9Device*>(this)->pixel_state_key(s,tested);
        const auto* v=s.variant(key);
        if(!v&&(key&0x8000u))v=s.variant(key&0xfffu);
        if(v){
            if(!tested)++const_cast<SwitchD3D9Device*>(this)->early_z_draws_;
            if(reads)*reads=v->reads;
            if(usage&&v->usage_slot<pixel_uniform_slots_.size())*usage=&pixel_uniform_slots_[v->usage_slot];
            return &v->shader;}}
    if(s.has_nd&&!tested){++const_cast<SwitchD3D9Device*>(this)->early_z_draws_;if(reads)*reads=s.reads_nd;return &s.shader_nd;}
    if(reads)*reads=s.reads;
    return &s.shader;
}
void SwitchD3D9Device::push_ps_fixed(){
    const auto u=dkMemBlockGetGpuAddr(uniforms_);
    {   float f[12]{};
        const auto fc=render[d3d9::RS_FOGCOLOR];
        f[0]=((fc>>16)&255)/255.f;f[1]=((fc>>8)&255)/255.f;f[2]=(fc&255)/255.f;f[3]=d3d9::f(render[d3d9::RS_FOGEND]);
        if(render[d3d9::RS_FOGENABLE]){const auto mode=render[d3d9::RS_FOGTABLEMODE];f[4]=mode?float(mode):4.f;}
        f[5]=d3d9::f(render[d3d9::RS_FOGSTART]);f[6]=d3d9::f(render[d3d9::RS_FOGDENSITY]);f[7]=1.f; // w-based fog
        f[8]=render[d3d9::RS_ALPHATESTENABLE]?1.f:0.f;f[9]=float(render[d3d9::RS_ALPHAREF]&255);f[10]=float(render[d3d9::RS_ALPHAFUNC]);
        f[11]=float(diag_mode);
        push_ubo(UboPsFixed,0x100,0,sizeof(f),f);}
}
void SwitchD3D9Device::apply_render_states(){
    {   DkRasterizerState rs;dkRasterizerStateDefaults(&rs);
        // D3D9 culls by on-screen winding. The 2026-09-28 hardware test that
        // chose CCW ran with the old y flip in pc_vs_uber; without it (clip +y
        // at the top, upper-left origin) the winding is D3D's own: with CCW
        // every culled draw (course, cars, robots) vanished on hardware
        // (2026-09-29 log: 510418 of 587946 first vertices on screen on the
        // CPU, only cull-none sky/sea/flag visible).
        rs.frontFace=DkFrontFace_CW;
        rs.polygonModeFront=rs.polygonModeBack=render[d3d9::RS_FILLMODE]==2u?DkPolygonMode_Line:DkPolygonMode_Fill;
        const auto cull=render[d3d9::RS_CULLMODE];
        const std::array<std::uint32_t,5> raster_key{cull,render[d3d9::RS_DEPTHBIAS],render[d3d9::RS_SLOPESCALEDEPTHBIAS],diag_mode,render[d3d9::RS_FILLMODE]};
        if(bound_.raster&&bound_.raster_key==raster_key)++binds_skipped;else{bound_.raster=true;bound_.raster_key=raster_key;
        rs.cullMode=cull==d3d9::CULL_CCW?DkFace_Back:cull==d3d9::CULL_CW?DkFace_Front:DkFace_None;
        if(diag_mode>=5u)rs.cullMode=DkFace_None;                         // console diagnostic 5..6
        const float bias=d3d9::f(render[d3d9::RS_DEPTHBIAS]),slope=d3d9::f(render[d3d9::RS_SLOPESCALEDEPTHBIAS]);
        rs.depthBiasEnableMask=(bias!=0.f||slope!=0.f)?DkPolygonFlag_All:0;
        dkCmdBufBindRasterizerState(cmd_,&rs);
        if(rs.depthBiasEnableMask)dkCmdBufSetDepthBias(cmd_,bias*16777215.f,0.f,slope);}
        const std::array<std::uint32_t,18> depth_key{render[d3d9::RS_ZENABLE],render[d3d9::RS_ZWRITEENABLE],render[d3d9::RS_ZFUNC],
            render[52],render[53],render[54],render[55],render[56],render[57],render[58],render[59],diag_mode,
            render[185],render[186],render[187],render[188],render[189],1u};
        if(bound_.depth&&bound_.depth_key==depth_key)++binds_skipped;else{bound_.depth=true;bound_.depth_key=depth_key;
        DkDepthStencilState ds;dkDepthStencilStateDefaults(&ds);
        ds.depthTestEnable=render[d3d9::RS_ZENABLE]!=0;ds.depthWriteEnable=render[d3d9::RS_ZWRITEENABLE]!=0;
        ds.depthCompareOp=DkCompareOp(std::clamp<std::uint32_t>(render[d3d9::RS_ZFUNC],1,8));
        // Stencil (RS 52..59): D3DSTENCILOP / D3DCMP share deko3d's numbering.
        ds.stencilTestEnable=render[52]!=0;
        const auto sop=[](std::uint32_t o){return DkStencilOp(std::clamp<std::uint32_t>(o,1,8));};
        ds.stencilFrontFailOp=ds.stencilBackFailOp=sop(render[53]);
        ds.stencilFrontDepthFailOp=ds.stencilBackDepthFailOp=sop(render[54]);
        ds.stencilFrontPassOp=ds.stencilBackPassOp=sop(render[55]);
        ds.stencilFrontCompareOp=ds.stencilBackCompareOp=DkCompareOp(std::clamp<std::uint32_t>(render[56],1,8));
        if(render[185]){
            ds.stencilBackFailOp=sop(render[186]);ds.stencilBackDepthFailOp=sop(render[187]);ds.stencilBackPassOp=sop(render[188]);
            ds.stencilBackCompareOp=DkCompareOp(std::clamp<std::uint32_t>(render[189],1,8));
        }
        if(diag_mode>=4u)ds.depthTestEnable=false;                   // console diagnostic 4..6
        dkCmdBufBindDepthStencilState(cmd_,&ds);
        if(ds.stencilTestEnable)dkCmdBufSetStencil(cmd_,DkFace_FrontAndBack,std::uint8_t(render[59]),std::uint8_t(render[57]),std::uint8_t(render[58]));}
        const std::uint32_t colour_key=render[d3d9::RS_ALPHABLENDENABLE]!=0?1u:0u;
        if(bound_.colour&&bound_.colour_key==colour_key)++binds_skipped;else{bound_.colour=true;bound_.colour_key=colour_key;
        DkColorState cs;dkColorStateDefaults(&cs);dkColorStateSetBlendEnable(&cs,0,colour_key!=0u);
        dkCmdBufBindColorState(cmd_,&cs);}
        const std::uint32_t write_key=render[d3d9::RS_COLORWRITEENABLE]&0xf;
        if(bound_.write&&bound_.write_key==write_key)++binds_skipped;else{bound_.write=true;bound_.write_key=write_key;
        DkColorWriteState ws;dkColorWriteStateDefaults(&ws);dkColorWriteStateSetMask(&ws,0,write_key);
        dkCmdBufBindColorWriteState(cmd_,&ws);}
        // RS 193 BLENDFACTOR: the constant of D3DBLEND_BLENDFACTOR / INVBLENDFACTOR (14 / 15, the glare blur).
        const std::array<std::uint32_t,4> blend_key{render[d3d9::RS_SRCBLEND],render[d3d9::RS_DESTBLEND],render[d3d9::RS_BLENDOP],render[193]};
        if(bound_.blend&&bound_.blend_key==blend_key){++binds_skipped;return;}
        bound_.blend=true;bound_.blend_key=blend_key;
        DkBlendState bs;dkBlendStateDefaults(&bs);
        auto factor=[](std::uint32_t f){return f>=1&&f<=11?DkBlendFactor(f):f==14u?DkBlendFactor_ConstColor:f==15u?DkBlendFactor_InvConstColor:DkBlendFactor_One;};
        {const auto k=render[193];
         dkCmdBufSetBlendConst(cmd_,float((k>>16)&255u)/255.f,float((k>>8)&255u)/255.f,float(k&255u)/255.f,float(k>>24)/255.f);}
        auto op=[](std::uint32_t o){return o>=1&&o<=5?DkBlendOp(o):DkBlendOp_Add;};
        dkBlendStateSetFactors(&bs,factor(render[d3d9::RS_SRCBLEND]),factor(render[d3d9::RS_DESTBLEND]),
                               factor(render[d3d9::RS_SRCBLEND]),factor(render[d3d9::RS_DESTBLEND]));
        dkBlendStateSetOps(&bs,op(render[d3d9::RS_BLENDOP]),op(render[d3d9::RS_BLENDOP]));
        dkCmdBufBindBlendState(cmd_,0,&bs);}
}
bool SwitchD3D9Device::texture_level_size(std::uint32_t texture,std::uint32_t level,std::uint32_t& w,std::uint32_t& h){
    w=h=0;auto* o=object(texture);
    if(!o||o->kind!=KTexture||!o->width||level>=std::max(1u,o->levels))return false;
    w=std::max(1u,o->width>>level);h=std::max(1u,o->height>>level);return true;
}
void SwitchD3D9Device::draw_primitive_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    census::note(census::DrawUp);
    if(requires_native_renderer())return;
    const outrun::platform::gameplay_diag::DrawScope diagnostic_draw(count);if(!diagnostic_draw){return;}
    ensure_targets();
    diagnostic_draw_bindings();
    if(outrun::platform::diagnostic_wire_draw(*this,colour_target_==BackBuffer&&(fvf_&0x400eu)==0x002u&&type>=4u,
        [&]{draw_primitive_up(type,count,data,stride);}))return;


    if(!cmd_||!data||!count)return;
    const std::uint32_t fvf=fvf_;
    // Development: a 2D quad off the origin (not the movie / full-screen picture) drawn without blending,
    // its texture's colour opaque, to tell a missing draw from a transparent texture (PRESS START, 2026-11-21).
    struct StateRestore{std::uint32_t& slot;std::uint32_t old;bool on;~StateRestore(){if(on)slot=old;}}
        opaque{render[27],render[27],false},untested{render[15],render[15],false};
    if(g_trace_untextured_2d&&ui_layer_&&fvf==0x144u&&stride==28u){float xy[2];std::memcpy(xy,data,8);
        if(xy[0]>1.f||xy[1]>1.f){opaque.on=untested.on=true;render[27]=0u;render[15]=0u;}}
    const bool rhw=(fvf&0x400eu)==0x004u,xyz=(fvf&0x400eu)==0x002u;
    if(!rhw&&!xyz){errors.push_back("draw_primitive_up: only XYZRHW / XYZ FVFs are supported");return;}
    // D3DPRIMITIVETYPE: 1 points, 2 lines, 3 line strip, 4 triangles, 5 strip, 6 fan.
    const std::uint32_t vertices=type==1?count:type==2?count*2u:type==3?count+1u:type==4?count*3u:(type==5||type==6)?count+2u:0u;
    if(!vertices){errors.push_back("draw_primitive_up: unsupported primitive type");return;}
    // All sampleable Switch texture formats are normalized RGBA/BC/RGB565.
    // No target, depth or stencil value can change for this strict UI identity;
    // omit vertex upload, command binding and fragment work together. Keep the
    // existing GPU-state cache intact because no command was recorded.
    bool samples_observed=queries_begun_!=0u;
#if !OR2_SWITCH_RELEASE
    samples_observed|=g_gpu_phases&&platform::g_pc_gpu_zone!=0u;
#endif
    if(g_pc_ui_identity_skip&&diag_mode==0u&&
       ffp_zero_alpha_up_can_skip(render,stage,pixel_shader,fvf,data,vertices,stride,samples_observed)){
        ++ui_identity_draws_;ui_identity_bytes_+=std::uint64_t(vertices)*stride;return;
    }
    if(!make_bound_archive_textures_resident())return;
    scene_class_mark();
    struct PixelForget{PixelBound& p;~PixelForget(){p={};}} forget{pixel_bound_};   // this path pushes the pixel uniforms itself (and may bind other textures)
    DeviceDrawScope prof;
    // Binds the vertex input and shaders itself (not through the cache).
    if(!g_pc_state_cache)invalidate_bound();
    struct Unbind{Bound& b;explicit Unbind(Bound& bb):b(bb){b.vertex=false;b.shaders=false;}~Unbind(){b.vertex=false;b.shaders=false;}} unbind(bound_);
    if(xyz&&!vertex_shader&&render[d3d9::RS_LIGHTING]&&type>=4u){
        // Reuse the shared D3D9 lighting and UP expansion, including emissive
        // and ambient contributions when this FVF has no normal (PC headlights).
        // The expanded draw temporarily disables lighting to avoid recursion.
        std::vector<std::uint32_t> indices(vertices);
        for(std::uint32_t i=0;i<vertices;++i)indices[i]=i;
        PcD3D9StateDevice::draw_indexed_primitive_up(type,0,vertices,count,indices.data(),0x66u,data,stride);
        return;
    }
    stencil_box_up(data,stride,vertices,xyz);   // shadow volumes: their screen rectangle (switch_d3d9_stencil.cpp)
    if(g_gpu_phases&&ui_layer_&&rhw){   // [2d] measurement: the 2D layer's draws and their screen area (bounding box)
        float x0=1e9f,y0=1e9f,x1=-1e9f,y1=-1e9f;const auto* b=static_cast<const std::uint8_t*>(data);
        for(std::uint32_t i=0;i<vertices;++i){float v[2];std::memcpy(v,b+std::size_t(i)*stride,8);x0=std::min(x0,v[0]);x1=std::max(x1,v[0]);y0=std::min(y0,v[1]);y1=std::max(y1,v[1]);}
        ++ui_draws_;if(x1>x0&&y1>y0)ui_pixels_+=std::uint64_t((x1-x0)*(y1-y0));
        if(render[d3d9::RS_ALPHABLENDENABLE])++ui_blended_;}
    const bool half_draw=particle_half_draw(xyz,rhw);
    if(half_open_&&!half_draw)half_close();
    if(colour_target_!=BackBuffer){++offscreen_.draws;offscreen_.pixels+=std::uint64_t(frame_w_)*frame_h_;}
    // Widescreen: the 2D layer keeps the PC's 4:3 placement, centred.
    const bool full_frame=enhancements::ui_layer_full_frame();
    SwitchUpViewport<SwitchD3D9Device> ui_rect(*this,
        rhw&&(full_frame||(ui_rect_on_&&(ui_layer_||enhancements::ui_layer_flush())))&&colour_target_==BackBuffer,
        full_frame,!half_draw);
    // FVF layout: position (16), [normal 12], [psize 4], [diffuse], [specular], texture sets.
    std::uint32_t off=rhw?16u:12u;if(fvf&0x010u)off+=12;if(fvf&0x020u)off+=4;
    const std::uint32_t diffuse_at=off;if(fvf&0x040u)off+=4;
    const std::uint32_t specular_at=off;if(fvf&0x080u)off+=4;
    const unsigned sets=std::min(4u,(fvf>>8)&0xfu);std::uint32_t tex_at[4]{};unsigned tex_n[4]{};
    for(unsigned k=0;k<sets;++k){const unsigned f=(fvf>>(16+2*k))&3u;tex_n[k]=f==0?2:f==1?3:f==2?4:1;tex_at[k]=off;off+=4u*tex_n[k];}
    if(stride<off){errors.push_back("draw_primitive_up: stride smaller than the FVF vertex");return;}
    const std::uint32_t bytes=vertices*stride,at=align(up_used_,16u);
    if(at+bytes>UpRingSize){errors.push_back("draw_primitive_up: ring full");return;}
    std::memcpy(static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(up_ring_))+slot_*UpRingSize+at,data,bytes);up_used_=at+bytes;
    const auto gpu=dkMemBlockGetGpuAddr(up_ring_)+slot_*UpRingSize+at;
    if(auto* vs=object(vertex_shader);xyz&&vs&&vs->kind==KVs){
        // XYZ vertices through the bound vertex shader: POSITION 0, NORMAL 3,
        // COLOR 10 (0 diffuse, 1 specular), TEXCOORD 5 (set).
        std::array<DkVtxAttribState,16> va{};
        for(auto& a:va){a={};a.isFixed=1;a.size=DkVtxAttribSize_4x32;a.type=DkVtxAttribType_Float;}
        auto input=[&](std::uint8_t usage,std::uint8_t index,std::uint32_t offset,DkVtxAttribSize size,DkVtxAttribType type,bool bgra){
            for(const auto& in:vs->program.inputs){
                if(in.usage!=usage||in.usage_index!=index||in.reg>=16)continue;
                auto& a=va[in.reg];a={};a.bufferId=0;a.offset=offset;a.size=size;a.type=type;a.isBgra=bgra?1:0;}};
        input(0,0,0,DkVtxAttribSize_3x32,DkVtxAttribType_Float,false);
        if(fvf&0x010u)input(3,0,12,DkVtxAttribSize_3x32,DkVtxAttribType_Float,false);
        if(fvf&0x040u)input(10,0,diffuse_at,DkVtxAttribSize_4x8,DkVtxAttribType_Unorm,true);
        if(fvf&0x080u)input(10,1,specular_at,DkVtxAttribSize_4x8,DkVtxAttribType_Unorm,true);
        for(unsigned k=0;k<sets;++k)input(5,std::uint8_t(k),tex_at[k],tex_n[k]==1?DkVtxAttribSize_1x32:tex_n[k]==2?DkVtxAttribSize_2x32:
            tex_n[k]==3?DkVtxAttribSize_3x32:DkVtxAttribSize_4x32,DkVtxAttribType_Float,false);
        const DkVtxBufferState vbuf{stride,0};
        dkCmdBufBindVtxBuffer(cmd_,0,gpu,bytes);
        dkCmdBufBindVtxAttribState(cmd_,va.data(),16);
        dkCmdBufBindVtxBufferState(cmd_,&vbuf,1);
        bind_programmable(vs,object(pixel_shader));
        apply_render_states();
        const int probe=probe_begin();
        dkCmdBufDraw(cmd_,up_primitive(type),vertices,1,0,0);
        probe_end(probe);
        ++draws;
        return;
    }
    std::array<DkVtxAttribState,7> attribs{};
    for(auto& a:attribs){a={};a.isFixed=1;a.size=DkVtxAttribSize_4x32;a.type=DkVtxAttribType_Float;}
    attribs[0]={};attribs[0].bufferId=0;attribs[0].offset=0;attribs[0].size=rhw?DkVtxAttribSize_4x32:DkVtxAttribSize_3x32;attribs[0].type=DkVtxAttribType_Float;
    if(fvf&0x040u){auto& a=attribs[1];a={};a.offset=diffuse_at;a.size=DkVtxAttribSize_4x8;a.type=DkVtxAttribType_Unorm;a.isBgra=1;}
    if(fvf&0x080u){auto& a=attribs[2];a={};a.offset=specular_at;a.size=DkVtxAttribSize_4x8;a.type=DkVtxAttribType_Unorm;a.isBgra=1;}
    for(unsigned k=0;k<sets;++k){auto& a=attribs[3+k];a={};a.offset=tex_at[k];a.type=DkVtxAttribType_Float;
        a.size=tex_n[k]==1?DkVtxAttribSize_1x32:tex_n[k]==2?DkVtxAttribSize_2x32:tex_n[k]==3?DkVtxAttribSize_3x32:DkVtxAttribSize_4x32;}
    const DkVtxBufferState buf{stride,0};
    dkCmdBufBindVtxBuffer(cmd_,0,gpu,bytes);
    dkCmdBufBindVtxAttribState(cmd_,attribs.data(),std::uint32_t(attribs.size()));
    dkCmdBufBindVtxBufferState(cmd_,&buf,1);
    // D3D9 applies a bound pixel shader to fixed-function vertices too (the
    // particles draw with 623830, PcSoftD3D9Device::draw_primitive_up runs it):
    // the transform of pc_ffp_vsh in the pixel programs' layout, then the
    // program. Without one, the texture stage cascade.
    auto* ps=object(pixel_shader);if(ps&&ps->kind!=KPs)ps=nullptr;
    bool ffp_stages_live=true;
    const PixelUniformSlot* pixel_usage_source=nullptr;
    const DkShader* specialized_pixel=ps&&ps->spec>=0&&diag_mode==0u?spec_pixel_shader(spec_[std::size_t(ps->spec)],nullptr,g_pixel_uniform_usage&&g_pc_dead_uniforms?&pixel_usage_source:nullptr):nullptr;
    const DkShader* shaders[2]{ps?&ffp_vsps_:&ffp_vs_,ps?(specialized_pixel?specialized_pixel:
        ps->program.version==0xffff0101u?&ps11_:&ps14_):ffp_up_shader(&ffp_stages_live)};
    const bool half=half_draw;
    if(ps&&g_pc_particle_mode!=0u&&diag_mode==0u&&ps->program.blobs.size()==1u&&ps->program.blobs[0]==54u){
        shaders[1]=particle_shader(false);
    }
    if(colour_target_==BackBuffer&&fb_ms_==DkMsMode_1x&&render[d3d9::RS_ALPHATESTENABLE]!=0u&&render[d3d9::RS_ALPHAFUNC]!=8u&&
       !(render[d3d9::RS_ALPHAFUNC]==7u&&render[d3d9::RS_ALPHAREF]==0u))++ss_single_;   // 1x: the original shader
    if(shaders[1]!=&particle_fs_&&shaders[1]!=&particle_lean2d_fs_&&alpha_samples()){
        if(transparency_mode()==1u){
            shaders[1]=ps?(ps->program.version==0xffff0101u?&ps11_ss_:&ps14_ss_):&ffp_fs_ss_;++dip.alpha_ss;ss_scene_ms_=std::max(ss_scene_ms_,fb_ms_);}
    }
    // A per-sample or particle override above can replace the specialized PS.
    // Decide header liveness only after that final choice, never from ps->spec.
    if(ps){const auto usage=g_pixel_uniform_usage&&g_pc_dead_uniforms&&shaders[1]==specialized_pixel?pixel_uniform_usage(pixel_usage_source,code_,pixel_uniform_slots_):PixelUniformUsage{};
        if(g_pixel_uniform_usage)push_pixel_program_used(ps,!g_pc_dead_uniforms||shaders[1]!=specialized_pixel,usage);else push_pixel_program(ps,!g_pc_dead_uniforms||shaders[1]!=specialized_pixel);}
    dkCmdBufBindShaders(cmd_,DkStageFlag_GraphicsMask,shaders,2);
    if(ps)++dip.up_ps;
    const auto u=dkMemBlockGetGpuAddr(uniforms_);
    // Screen: the whole PC screen is the viewport of pretransformed vertices;
    // the D3D viewport rectangle only clips (scissor). D3D9 pixel centres are
    // integral: +0.5 framebuffer pixel, in PC pixels.
    {   struct {float screen[4];std::int32_t present[4];float fix[4];float wvp[16];} v{};
        const float pc_w=float(pc_w_)+2.f*ui_offset_;   // port: the full-width 2D layer (ui_offset_ 0 otherwise)
        v.screen[0]=2.f/pc_w;v.screen[1]=2.f/float(pc_h_);
        v.screen[2]=0.5f*pc_w/float(frame_w_)+ui_offset_;v.screen[3]=0.5f*float(pc_h_)/float(frame_h_);
        v.present[0]=(fvf&0x040u)?1:0;v.present[1]=(fvf&0x080u)?1:0;v.present[2]=xyz?1:0;
        if(xyz){const auto m=transform_wvp();for(unsigned k=0;k<16;++k)v.wvp[k]=m[k];
            // D3D9 viewport transform through the deko3d viewport (apply_viewport): pixel-centre fix only.
            const float sx=float(frame_w_)/float(pc_w_),sy=float(frame_h_)/float(pc_h_);
            v.fix[0]=1.f/(float(viewport_[2])*sx);v.fix[1]=1.f/(float(viewport_[3])*sy);}
        push_ubo(UboVsFix,0x100,0,sizeof(v),&v);
        dkCmdBufBindUniformBuffer(cmd_,DkStage_Vertex,0,u+UboVsFix,0x100);}
    if(!ps){
        if(!g_pc_dead_uniforms||ffp_stages_live||shaders[1]==&ffp_fs_ss_)push_ffp_stages();else ++dead_ffp_stages_;
        push_ps_fixed();
        bind_pixel_textures();}                                    // 2D 0..5, cube 6..11
    apply_render_states();
    DkScissor box{};
    const bool boxed=half&&up_screen_box(data,stride,vertices,box,rhw);
    if(half&&draw_particles_half(up_primitive(type),vertices,boxed?&box:nullptr,rhw)){
        ++draws;
        ui_rect.restore_before_indexed();
        dkCmdBufBindUniformBuffer(cmd_,DkStage_Vertex,0,u+UboVsConst,0x1100);
        dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,1,u+UboPsProgram,0x200);
        return;
    }
    // Pretransformed: full PC-screen viewport, the D3D viewport rectangle as
    // the scissor. Transformed vertices keep the D3D viewport (apply_viewport).
    if(rhw){   const float sx=float(frame_w_)/float(pc_w_),sy=float(frame_h_)/float(pc_h_);
        const DkViewport vp{float(frame_x_),float(frame_y_),float(frame_w_),float(frame_h_),0.f,1.f};
        DkScissor sc{std::uint32_t(float(frame_x_)+float(viewport_[0])*sx),std::uint32_t(float(frame_y_)+float(viewport_[1])*sy),
                     std::uint32_t(float(viewport_[2])*sx),std::uint32_t(float(viewport_[3])*sy)};
        if(ui_offset_>0.f){sc.x=frame_x_;sc.width=frame_w_;}   // port: the full-width 2D layer
        stencil_box_limit(sc);                                 // the shadow darkening quad: the volumes' rectangle
        dkCmdBufSetViewports(cmd_,0,&vp,1);dkCmdBufSetScissors(cmd_,0,&sc,1);}
    const int probe=probe_begin();
    dkCmdBufDraw(cmd_,up_primitive(type),vertices,1,0,0);
    probe_end(probe);
    ++draws;
    // Back to the indexed-draw bindings: the D3D viewport and the uber uniforms.
    ui_rect.restore_before_indexed();
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Vertex,0,u+UboVsConst,0x1100);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,1,u+UboPsProgram,0x200);
}
void SwitchD3D9Device::Sprite::draw_now(std::uint32_t texture,const std::int32_t* rect,const float* center,const float* position,std::uint32_t colour){
    auto& d=d_;
    std::uint32_t tw=0,th=0;
    if(texture&&!platform::pc_texture_logical_size(d,texture,0,tw,th))return;
    float l=0,t=0,r=float(tw),b=float(th);
    if(rect){l=float(rect[0]);t=float(rect[1]);r=float(rect[2]);b=float(rect[3]);}
    const float w=r-l,h=b-t;
    const float cx=center?center[0]:0.f,cy=center?center[1]:0.f,cz=center?center[2]:0.f;
    const float px=position?position[0]:0.f,py=position?position[1]:0.f,pz=position?position[2]:0.f;
    const float* M=m_;
    struct V { float x,y,z,rhw; std::uint32_t c; float u,v; } q[4];
    static_assert(sizeof(V)==28,"FVF 0x144 vertex");
    const float cu[4]{0,w,0,w},cv[4]{0,0,h,h};
    for(unsigned k=0;k<4;++k){
        const float x=cu[k]-cx+px,y=cv[k]-cy+py,z=pz-cz;
        q[k].x=x*M[0]+y*M[4]+z*M[8]+M[12];
        q[k].y=x*M[1]+y*M[5]+z*M[9]+M[13];
        q[k].z=x*M[2]+y*M[6]+z*M[10]+M[14];
        q[k].rhw=1.f;q[k].c=colour;
        q[k].u=tw?(l+cu[k])/float(tw):0.f;q[k].v=th?(t+cv[k])/float(th):0.f;
    }
    const auto saved_stage0=d.stage[0],saved_stage1=d.stage[1];
    const std::uint32_t saved_tex=d.textures[0],saved_ps=d.pixel_shader,saved_vs=d.vertex_shader,saved_fvf=d.fvf_;
    const std::uint32_t saved_cull=d.render[d3d9::RS_CULLMODE],saved_ab=d.render[d3d9::RS_ALPHABLENDENABLE],
        saved_src=d.render[d3d9::RS_SRCBLEND],saved_dst=d.render[d3d9::RS_DESTBLEND];
    if(!(flags_&2u)){
        d.render[d3d9::RS_CULLMODE]=d3d9::CULL_NONE;
        if(flags_&0x10u){d.render[d3d9::RS_ALPHABLENDENABLE]=1;d.render[d3d9::RS_SRCBLEND]=5;d.render[d3d9::RS_DESTBLEND]=6;}
    }
    d.stage[0][1]=4;d.stage[0][2]=2;d.stage[0][3]=0;d.stage[0][4]=4;d.stage[0][5]=2;d.stage[0][6]=0;d.stage[0][11]=0;d.stage[0][28]=1;
    d.stage[1][1]=1;d.stage[1][4]=1;
    d.textures[0]=texture;d.pixel_shader=0;d.vertex_shader=0;d.fvf_=0x144u;
    d.draw_primitive_up(5,2,q,sizeof(V));
    d.stage[0]=saved_stage0;d.stage[1]=saved_stage1;d.textures[0]=saved_tex;d.pixel_shader=saved_ps;d.vertex_shader=saved_vs;d.fvf_=saved_fvf;
    d.render[d3d9::RS_CULLMODE]=saved_cull;d.render[d3d9::RS_ALPHABLENDENABLE]=saved_ab;d.render[d3d9::RS_SRCBLEND]=saved_src;d.render[d3d9::RS_DESTBLEND]=saved_dst;
}
void SwitchD3D9Device::set_viewport(const std::uint32_t v[6]){
    PcD3D9Device::set_viewport(v);
    if(cmd_)apply_viewport();
}
void SwitchD3D9Device::clear(std::uint32_t flags,std::uint32_t colour,float z,std::uint32_t stencil){
    census::note(census::Clear);
    if(requires_native_renderer())return;
    clear_frame_attachments(flags,colour,z,stencil);
}
void SwitchD3D9Device::clear_frame_attachments(std::uint32_t flags,std::uint32_t colour,float z,std::uint32_t stencil){
    half_close();   // an open smoke batch is composited before anything else
    if(!cmd_)return;
    clear(colour,z,(flags&1u)!=0u,false);
    if(flags&6u)dkCmdBufClearDepthStencil(cmd_,(flags&2u)!=0u,z,(flags&4u)?0xffu:0u,std::uint8_t(stencil));
    stencil_box_cleared(flags,stencil);
}
bool SwitchD3D9Device::bind_targets(bool preserve_viewport){
    targets_deferred_=false;
    if(!cmd_)return false;
    DkImageView colour,depth;const DkImageView* colours[1]{&colour};
    std::uint32_t w,h;
    if(colour_target_==BackBuffer){
        if(!fb_colour_){errors.push_back("back buffer image not set");return false;}
        dkImageViewDefaults(&colour,fb_colour_);
        frame_x_=fb_x_;frame_y_=fb_y_;frame_w_=fb_w_;frame_h_=fb_h_;pc_w_=fb_pc_w_;pc_h_=fb_pc_h_;w=fb_pc_w_;h=fb_pc_h_;
    }else{
        auto* o=object(colour_target_);auto* t=o?object(o->parent):nullptr;
        if(!o||!t||t->image>=images_.size()){errors.push_back("render target surface");return false;}
        dkImageViewDefaults(&colour,&images_[t->image]);
        if(t->cube){colour.type=DkImageType_2DArray;colour.layerOffset=std::uint16_t(o->face);colour.layerCount=1;}
        colour.mipLevelOffset=std::uint8_t(o->level);colour.mipLevelCount=1;
        frame_x_=0;frame_y_=0;frame_w_=o->width;frame_h_=o->height;pc_w_=o->width;pc_h_=o->height;w=o->width;h=o->height;
        ++offscreen_.binds;
    }
    const DkImageView* depth_view=nullptr;
    if(depth_target_==DepthBuffer){if(fb_depth_){dkImageViewDefaults(&depth,fb_depth_);depth_view=&depth;}}
    else if(auto* d=object(depth_target_);d&&d->kind==KSurface&&!d->parent&&d->image<images_.size()){dkImageViewDefaults(&depth,&images_[d->image]);depth_view=&depth;}
    dkCmdBufBindRenderTargets(cmd_,colours,1u,depth_view);
    {DkMultisampleState ms;dkMultisampleStateDefaults(&ms);
     if(colour_target_==BackBuffer){ms.mode=fb_ms_;ms.rasterizerMode=fb_ms_;}
     dkCmdBufBindMultisampleState(cmd_,&ms);}
    if(!preserve_viewport){
        const std::uint32_t full[6]{0,0,w,h,0,0x3f800000u};
        PcD3D9Device::set_viewport(full);
    }
    apply_viewport();
    ++target_switches;
    phase_mark(phase_kind());
    return true;
}
void SwitchD3D9Device::stretch_rect(std::uint32_t src,const std::int32_t* src_rect,std::uint32_t dst,const std::int32_t* dst_rect,std::uint32_t filter){
    const bool arcade=filter==platform::ArcadeGlowFilter;
    if(arcade&&src==BackBuffer&&glow_capture_fs_ready_){
        stretch_glow(src,0,0,dst,true);
        return;
    }
    census::note(census::StretchRect);
    if(requires_native_renderer())return;
    half_close();   // an open smoke batch is composited before anything else
    if(!cmd_)return;
    struct Side{DkImageView view;DkImageRect rect;bool ok{};};
    auto side=[&](std::uint32_t s,const std::int32_t* r)->Side{
        Side out{};
        if(s==BackBuffer){
            if(!fb_colour_||fb_ms_!=DkMsMode_1x)return out;           // a multisampled back buffer is not copied
            dkImageViewDefaults(&out.view,fb_colour_);
            out.rect={fb_x_,fb_y_,0u,fb_w_,fb_h_,1u};
            if(r){const float sx=float(fb_w_)/float(fb_pc_w_),sy=float(fb_h_)/float(fb_pc_h_);   // PC pixels -> framebuffer
                out.rect={fb_x_+std::uint32_t(float(r[0])*sx),fb_y_+std::uint32_t(float(r[1])*sy),0u,
                          std::uint32_t(float(r[2]-r[0])*sx),std::uint32_t(float(r[3]-r[1])*sy),1u};}
        }else{
            auto* o=object(s);auto* t=o&&o->kind==KSurface?object(o->parent):nullptr;
            if(!t||t->image>=images_.size())return out;
            dkImageViewDefaults(&out.view,&images_[t->image]);
            out.view.mipLevelOffset=std::uint8_t(o->level);out.view.mipLevelCount=1;
            if(t->cube)out.view.type=DkImageType_2DArray;
            out.rect={0u,0u,o->face,o->width,o->height,1u};
            if(r)out.rect={std::uint32_t(r[0]),std::uint32_t(r[1]),o->face,std::uint32_t(r[2]-r[0]),std::uint32_t(r[3]-r[1]),1u};
        }
        out.ok=out.rect.width&&out.rect.height;return out;};
    Side a=side(src,src_rect);const Side b=side(dst,dst_rect);
    if(!a.ok||!b.ok){errors.push_back("StretchRect: not a colour surface");return;}
    ++offscreen_.stretches;offscreen_.stretch_pixels+=std::uint64_t(b.rect.width)*b.rect.height;
    phase_mark(4u);
    dkCmdBufBarrier(cmd_,DkBarrier_Fragments,0);                     // the rendering into the source is done
    if(arcade){
        using platform::glow_sample_pixel;
        const auto uv=platform::ArcadeGlowReduce;
        const auto x=glow_sample_pixel(uv.x,a.rect.width),y=glow_sample_pixel(uv.y,a.rect.height);
        a.rect.width=std::uint32_t(glow_sample_pixel(uv.x+uv.width,a.rect.width)-x);
        a.rect.height=std::uint32_t(glow_sample_pixel(uv.y+uv.height,a.rect.height)-y);
        a.rect.x+=std::uint32_t(x);a.rect.y+=std::uint32_t(y);
    }
    dkCmdBufBlitImage(cmd_,&a.view,&a.rect,&b.view,&b.rect,filter==2u||arcade?DkBlitFlag_FilterLinear:DkBlitFlag_FilterNearest,0);
    dkCmdBufBarrier(cmd_,DkBarrier_Full,DkInvalidateFlags_Image|DkInvalidateFlags_L2Cache);   // sampled next
    phase_mark(phase_kind());
}
// The sky_glow capture (414E50 with its sky_reduce_half step) in one draw: each texel of the glow
// target mixes four bilinear samples of the back buffer rectangle, those the two linear blits
// (back buffer -> mid_w x mid_h -> target) would combine (platform/glow_capture.hpp, the same
// arithmetic; only the intermediate's 8-bit rounding is skipped). One read of the 3D image
// instead of a blit of it, no intermediate image written and read again.
void SwitchD3D9Device::stretch_rect_twice(std::uint32_t src,std::uint32_t mid_w,std::uint32_t mid_h,std::uint32_t dst){
    stretch_glow(src,mid_w,mid_h,dst,false);
}
void SwitchD3D9Device::stretch_glow(std::uint32_t src,std::uint32_t mid_w,std::uint32_t mid_h,std::uint32_t dst,bool arcade){
    census::note(census::StretchRect);
    if(requires_native_renderer())return;
    half_close();   // an open smoke batch is composited before anything else
    if(!cmd_)return;
    auto* o=object(dst);auto* t=o&&o->kind==KSurface?object(o->parent):nullptr;
    if(src!=BackBuffer||!t||t->image>=images_.size()||t->cube||!o->width||!o->height||
       !glow_capture(&images_[t->image],o->level,o->width,o->height,mid_w,mid_h,arcade?&platform::ArcadeGlowReduce:nullptr))
        errors.push_back("StretchRect twice: not the back buffer to a texture");
}
// The capture draw into level `level` (w x h) of `image`: the compatibility glare's StretchRect pair, or the typed
// renderer's two-step resolve (ResolveDesc::intermediate); with `region`, that normalized region of the back buffer
// sampled bilinearly (the cabinet's reduction, ResolveDesc::source_region). False: not available on this frame.
bool SwitchD3D9Device::glow_capture(const DkImage* image,unsigned level,std::uint32_t w,std::uint32_t h,std::uint32_t mid_w,std::uint32_t mid_h,
                                    const platform::GlowSampleRect* region){
    const bool arcade=region!=nullptr;
    half_close();
    if(!cmd_||!image||!glow_capture_fs_ready_||!fb_colour_||fb_ms_!=DkMsMode_1x||(!arcade&&(!mid_w||!mid_h))||!w||!h)return false;
    // The frame image's descriptor (written once per image: a frame in flight may still read it).
    auto* desc=static_cast<DkImageDescriptor*>(dkMemBlockGetCpuAddr(descriptors_));
    if(colour_desc_dirty_){
        // The renderer waited for idle before replacing the frame targets.
        // Refresh borrowed views in place; repeated dock changes need no slots.
        for(const auto& [image,index]:colour_desc_)if(image){
            DkImageView view;dkImageViewDefaults(&view,image);
            dkImageDescriptorInitialize(&desc[index],&view,false,false);
        }
        colour_desc_dirty_=false;descriptors_dirty_=true;
    }
    std::uint32_t slot=~0u;
    for(auto& [image,index]:colour_desc_){
        if(image==fb_colour_){slot=index;break;}
        if(!image){
            if(images_.size()>=MaxImages)break;
            images_.emplace_back();index=std::uint32_t(images_.size()-1);image=fb_colour_;
            DkImageView v;dkImageViewDefaults(&v,fb_colour_);dkImageDescriptorInitialize(&desc[index],&v,false,false);
            slot=index;descriptors_dirty_=true;break;
        }
    }
    if(slot==~0u){errors.push_back("StretchRect twice: no frame image descriptor");return true;}
    ++offscreen_.stretches;offscreen_.stretch_pixels+=std::uint64_t(w)*h;
    phase_mark(4u);
    std::uint32_t saved_viewport[6];PcD3D9Device::get_viewport(saved_viewport);
    DkImageView tv;dkImageViewDefaults(&tv,image);tv.mipLevelOffset=std::uint8_t(level);tv.mipLevelCount=1;
    const DkImageView* tc[1]{&tv};
    // This pass samples the just-rendered back buffer through a texture view.
    // Complete its writes and flush L2 before the render-target-to-sampler use.
    dkCmdBufBarrier(cmd_,DkBarrier_Full,DkInvalidateFlags_Image|DkInvalidateFlags_L2Cache);
    dkCmdBufBindRenderTargets(cmd_,tc,1u,nullptr);
    {DkMultisampleState ms;dkMultisampleStateDefaults(&ms);dkCmdBufBindMultisampleState(cmd_,&ms);}
    const DkViewport vp{0.f,0.f,float(w),float(h),0.f,1.f};dkCmdBufSetViewports(cmd_,0,&vp,1);
    const DkScissor all{0u,0u,w,h};dkCmdBufSetScissors(cmd_,0,&all,1);
    DkDepthStencilState ds;dkDepthStencilStateDefaults(&ds);ds.depthTestEnable=false;ds.depthWriteEnable=false;dkCmdBufBindDepthStencilState(cmd_,&ds);
    DkColorState cs;dkColorStateDefaults(&cs);dkColorStateSetBlendEnable(&cs,0,false);dkCmdBufBindColorState(cmd_,&cs);
    DkColorWriteState ws;dkColorWriteStateDefaults(&ws);dkColorWriteStateSetMask(&ws,0,DkColorMask_RGBA);dkCmdBufBindColorWriteState(cmd_,&ws);
    DkRasterizerState rs;dkRasterizerStateDefaults(&rs);rs.cullMode=DkFace_None;dkCmdBufBindRasterizerState(cmd_,&rs);
    dkCmdBufBindVtxAttribState(cmd_,nullptr,0);
    // Capture: k = source / intermediate and intermediate / target scales; src = the rectangle's origin
    // (the shader divides by the image size); mid = the intermediate's last texel.
    float p[12]{};
    if(arcade){
        const auto uv=*region;
        p[0]=float(fb_w_)*uv.width/float(w);
        p[1]=float(fb_h_)*uv.height/float(h);
        p[4]=float(fb_x_)+float(fb_w_)*uv.x;
        p[5]=float(fb_y_)+float(fb_h_)*uv.y;
        p[10]=1.f;
    }else{
        p[0]=float(fb_w_)/float(mid_w);p[1]=float(fb_h_)/float(mid_h);
        p[2]=float(mid_w)/float(w);p[3]=float(mid_h)/float(h);
        p[4]=float(fb_x_);p[5]=float(fb_y_);
        p[8]=float(mid_w-1u);p[9]=float(mid_h-1u);
    }
    const auto u=dkMemBlockGetGpuAddr(uniforms_);
    push_ubo(UboHalf,0x100,0,sizeof(p),p);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,3,u+UboHalf,0x100);
    const std::array<std::uint32_t,9> linear_clamp{3u,3u,3u,0u,2u,2u,0u,0u,0u};
    const auto capture_sampler=sampler_lookup(0,linear_clamp);
    flush_descriptors();
    if(requires_native_renderer())bind_own_descriptors();
    dkCmdBufBindTexture(cmd_,DkStage_Fragment,0,dkMakeTextureHandle(slot,capture_sampler));
    const DkShader* shaders[2]{&particle_comp_vs_,&glow_capture_fs_};
    dkCmdBufBindShaders(cmd_,DkStageFlag_GraphicsMask,shaders,2);
    dkCmdBufDraw(cmd_,DkPrimitive_Triangles,3,1,0,0);
    dkCmdBufBarrier(cmd_,DkBarrier_Full,DkInvalidateFlags_Image|DkInvalidateFlags_L2Cache);   // sampled next
    // Back to the device's own target, viewport and states.
    invalidate_bound();
    bind_targets();
    PcD3D9Device::set_viewport(saved_viewport);apply_viewport();
    return true;
}
void SwitchD3D9Device::retarget_back_buffer(const DkImage* colour,const DkImage* depth,std::uint32_t x,std::uint32_t y,std::uint32_t w,std::uint32_t h,
                                             std::uint32_t ui_x,std::uint32_t ui_w){
    half_close();
    fb_colour_=colour;fb_depth_=depth;fb_ms_=DkMsMode_1x;fb_x_=x;fb_y_=y;fb_w_=w;fb_h_=h;ui_x_=ui_x;ui_w_=ui_w;
    stencil_box_.known=false;
    invalidate_bound();
    if(!cmd_||colour_target_!=BackBuffer||depth_target_!=DepthBuffer)return;
    frame_x_=x;frame_y_=y;frame_w_=w;frame_h_=h;
    DkImageView c,d;dkImageViewDefaults(&c,colour);dkImageViewDefaults(&d,depth);
    const DkImageView* colours[1]{&c};
    dkCmdBufBindRenderTargets(cmd_,colours,1u,&d);
    DkMultisampleState ms;dkMultisampleStateDefaults(&ms);dkCmdBufBindMultisampleState(cmd_,&ms);
    apply_viewport();
    dkCmdBufClearDepthStencil(cmd_,true,1.0f,0xffu,0u);
    ++target_switches;
}
// Particle mode 2 (the 623830 smoke quads of 419DC0, blending ONE / INVSRCALPHA,
// no depth writes, an alpha test that rejects nothing): the draw goes to a
// half-resolution target cleared to (0,0,0,1) with the alpha channel blended
// ZERO / INVSRCALPHA, so rgb holds the smoke colour and a the transmittance. Its
// depth test runs in hardware against a half-resolution depth (the farthest of
// each 2x2 block, pc_particle_depth_fsh). One triangle then adds it to the scene:
// rgb + dst * a. About a quarter of the fill of the full-resolution draw (up to
// 22 screens of smoke on the beach courses). False: the draw is left to the caller.
// Port (GPU): the rectangle of the screen the smoke covers. Each smoke draw made a full-frame
// half-resolution depth copy and a full-frame composite (dozens per frame at a race start in
// the smoke); outside the smoke the half image stays (0,0,0,1) and the composite leaves the
// scene unchanged, so both are limited to this rectangle with the same image.
bool SwitchD3D9Device::up_screen_box(const void* data,std::uint32_t stride,std::uint32_t vertices,DkScissor& box,bool rhw)const{
    if(!data||!vertices||stride<12u)return false;
    const auto m=rhw?std::array<float,16>{}:transform_wvp();
    float x0=1e30f,y0=1e30f,x1=-1e30f,y1=-1e30f;
    const auto* p=static_cast<const std::uint8_t*>(data);
    for(std::uint32_t v=0;v<vertices;++v,p+=stride){
        float q[3];std::memcpy(q,p,12);
        if(rhw){
            if(!std::isfinite(q[0])||!std::isfinite(q[1]))return false;
            x0=std::min(x0,q[0]);x1=std::max(x1,q[0]);y0=std::min(y0,q[1]);y1=std::max(y1,q[1]);continue;
        }
        const float cx=q[0]*m[0]+q[1]*m[4]+q[2]*m[8]+m[12],cy=q[0]*m[1]+q[1]*m[5]+q[2]*m[9]+m[13],cw=q[0]*m[3]+q[1]*m[7]+q[2]*m[11]+m[15];
        if(!(cw>1e-4f))return false;                                   // at or behind the eye: clipped by the GPU, keep the whole viewport
        const float nx=cx/cw,ny=cy/cw;
        x0=std::min(x0,nx);x1=std::max(x1,nx);y0=std::min(y0,ny);y1=std::max(y1,ny);
    }
    // NDC -> D3D viewport (PC pixels) -> framebuffer pixels (apply_viewport), 2 pixels of margin.
    const float sx=float(frame_w_)/float(pc_w_),sy=float(frame_h_)/float(pc_h_);
    const float vx=float(frame_x_)+float(viewport_[0])*sx,vy=float(frame_y_)+float(viewport_[1])*sy;
    const float vw=float(viewport_[2])*sx,vh=float(viewport_[3])*sy;
    const float l=std::max(vx,rhw?float(frame_x_)+x0*sx-2.f:vx+(x0*0.5f+0.5f)*vw-2.f);
    const float r=std::min(vx+vw,rhw?float(frame_x_)+x1*sx+2.f:vx+(x1*0.5f+0.5f)*vw+2.f);
    const float t=std::max(vy,rhw?float(frame_y_)+y0*sy-2.f:vy+(0.5f-y1*0.5f)*vh-2.f);
    const float b=std::min(vy+vh,rhw?float(frame_y_)+y1*sy+2.f:vy+(0.5f-y0*0.5f)*vh+2.f);
    if(!(r>l)||!(b>t)){box={std::uint32_t(vx),std::uint32_t(vy),0u,0u};return true;}   // off screen: nothing to draw
    box={std::uint32_t(l),std::uint32_t(t),std::uint32_t(std::ceil(r))-std::uint32_t(l),std::uint32_t(std::ceil(b))-std::uint32_t(t)};
    return true;
}
// The smoke's pixel shader (pc_particle_lean, or pc_particle_half in the half image): its 2D
// variant when stage 0 holds no cube, fog is off and (full resolution) the alpha test rejects
// nothing, the states where the generic shader's branches change nothing.
const DkShader* SwitchD3D9Device::particle_shader(bool half)const{
    const auto* t=const_cast<SwitchD3D9Device*>(this)->object(textures[0]);
    const bool plain=!(t&&t->kind==KTexture&&t->cube)&&render[d3d9::RS_FOGENABLE]==0u;
    if(half)return plain?&particle_half2d_fs_:&particle_half_fs_;
    const std::uint32_t af=render[d3d9::RS_ALPHAFUNC];
    const bool passes=render[d3d9::RS_ALPHATESTENABLE]==0u||af==8u||(af==7u&&(render[d3d9::RS_ALPHAREF]&255u)==0u)||diag_mode==1u;
    return plain&&passes?&particle_lean2d_fs_:&particle_fs_;
}
// The states draw_particles_half requires (its caller tests them first: a smoke draw that
// cannot go to the half image must not find it open, see half_close).
bool SwitchD3D9Device::particle_half_ok()const{
    if(colour_target_!=BackBuffer||depth_target_!=DepthBuffer||!fb_colour_||!fb_depth_||fb_ms_!=DkMsMode_1x)return false;
    if(render[d3d9::RS_ZWRITEENABLE]!=0u||render[d3d9::RS_CULLMODE]!=d3d9::CULL_NONE)return false;
    const std::uint32_t af=render[d3d9::RS_ALPHAFUNC];
    if(render[d3d9::RS_ALPHATESTENABLE]!=0u&&af!=8u&&!(af==7u&&render[d3d9::RS_ALPHAREF]==0u))return false;
    const bool ztest=render[d3d9::RS_ZENABLE]!=0u;const std::uint32_t zf=render[d3d9::RS_ZFUNC];
    if(ztest&&(zf<1u||zf>8u))return false;
    if(render[d3d9::RS_STENCILENABLE]!=0u||render[d3d9::RS_SEPARATEALPHABLENDENABLE]!=0u)return false;
    if(frame_w_>HalfW*2u||frame_h_>HalfH*2u||frame_w_<2u||frame_h_<2u)return false;
    return true;
}
// Both PC billboards and cabinet screen quads may use the half target, but
// only explicitly tagged smoke/dust. Other FFP sprites can have identical states.
bool SwitchD3D9Device::particle_half_draw(bool xyz,bool rhw)const{
    using namespace d3d9;
    if(!platform::g_pc_soft_particles||g_pc_particle_mode<2u||diag_mode||ui_layer_||enhancements::ui_layer_flush()||!particle_half_ok())return false;
    if(render[RS_DESTBLEND]!=6u||render[RS_BLENDOP]!=1u||!render[RS_ALPHABLENDENABLE]||(render[RS_COLORWRITEENABLE]&15u)!=15u)return false;
    auto* self=const_cast<SwitchD3D9Device*>(this);
    const auto* ps=self->object(pixel_shader);
    if(ps&&ps->kind==KPs)return xyz&&render[RS_SRCBLEND]==2u&&ps->program.blobs.size()==1u&&ps->program.blobs[0]==54u;
    const auto* tex=self->object(textures[0]);
    if(!rhw||fvf_!=0x144u||vertex_shader||render[RS_SRCBLEND]!=5u||render[RS_FOGENABLE]||!tex||tex->cube)return false;
    const auto& t=stage[0];
    return t[1]==4u&&t[2]==2u&&t[3]==0u&&t[4]==4u&&t[5]==2u&&t[6]==0u&&stage[1][1]==1u;
}
// Port (GPU): consecutive smoke draws share one half image: it is cleared when the first one
// opens it and composited once, over the union of their rectangles, when anything else is
// drawn (half_close). The smoke draws accumulate there as they did one by one (colour added,
// transmittance multiplied, the order kept), the composite then does rgb + dst * a once.
// Each draw used to clear the half image, copy the depth and composite the whole frame.
bool SwitchD3D9Device::draw_particles_half(DkPrimitive prim,std::uint32_t vertices,const DkScissor* box,bool rhw){
    if(!particle_half_ok())return false;
    const bool ztest=render[d3d9::RS_ZENABLE]!=0u;const std::uint32_t zf=render[d3d9::RS_ZFUNC];
    if(box&&(!box->width||!box->height))return true;                // entirely off screen: nothing to draw
    const std::uint32_t fx=frame_x_,fy=frame_y_,fw=frame_w_,fh=frame_h_;
    const std::uint32_t hw=(fw+1u)/2u,hh=(fh+1u)/2u;
    const std::array<std::uint32_t,9> linear_clamp{3u,3u,3u,0u,2u,2u,0u,0u,0u};
    const std::uint32_t smp=sampler_lookup(0,linear_clamp);
    const auto u=dkMemBlockGetGpuAddr(uniforms_);
    if(!half_open_){
        if(half_image_==~0u&&!create_image(DkImageType_2D,DkImageFormat_RGBA8_Unorm,HalfW,HalfH,1,1,DkImageFlags_UsageRender,half_image_)){
            half_image_=~0u;return false;}
        if(half_depth_==~0u&&!create_image(DkImageType_2D,DkImageFormat_Z24S8,HalfW,HalfH,1,1,DkImageFlags_UsageRender|DkImageFlags_HwCompression,half_depth_)){
            half_depth_=~0u;return false;}
        auto* desc=static_cast<DkImageDescriptor*>(dkMemBlockGetCpuAddr(descriptors_));
        bool written=false;
        if(depth_desc_==~0u){if(images_.size()>=MaxImages)return false;images_.emplace_back();depth_desc_=std::uint32_t(images_.size()-1);}
        if(depth_desc_image_!=fb_depth_){DkImageView v;dkImageViewDefaults(&v,fb_depth_);dkImageDescriptorInitialize(&desc[depth_desc_],&v,false,false);
            depth_desc_image_=fb_depth_;written=true;descriptors_dirty_=true;}
        half_probe_=probe_begin();
        DkImageView hv,hd;dkImageViewDefaults(&hv,&images_[half_image_]);dkImageViewDefaults(&hd,&images_[half_depth_]);const DkImageView* hc[1]{&hv};
        dkCmdBufBarrier(cmd_,DkBarrier_Fragments,written?DkInvalidateFlags_Image|DkInvalidateFlags_Descriptors:DkInvalidateFlags_Image);
        dkCmdBufBindRenderTargets(cmd_,hc,1u,&hd);
        DkMultisampleState ms;dkMultisampleStateDefaults(&ms);dkCmdBufBindMultisampleState(cmd_,&ms);
        const DkScissor all{0u,0u,HalfW,HalfH};dkCmdBufSetScissors(cmd_,0,&all,1);
        dkCmdBufClearColorFloat(cmd_,0,DkColorMask_RGBA,0.f,0.f,0.f,1.f);
        half_open_=true;half_box_={};half_box_whole_=false;half_depth_ready_=false;half_smp_=smp;
        ++particle_batches_;
    }
    const float hp[12]{float(fx),float(fy),0.f,0.f, float(fx),float(fy),float(hw)/float(fw*HalfW),float(hh)/float(fh*HalfH),
                       float(fx),float(fy),float(fw)/float(hw),float(fh)/float(hh)};
    push_ubo(UboHalf,0x100,0,sizeof(hp),hp);
    flush_descriptors();
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,3,u+UboHalf,0x100);
    // Do not call apply_viewport here: it replaces UboVsFix's first vec4
    // with the programmable VS pixel fix. FFP screen quads keep their screen
    // scale/offset there; overwriting it displaces the entire smoke cloud.
    const float sx=float(hw)/float(pc_w_),sy=float(hh)/float(pc_h_);
    const DkViewport vp{rhw?0.f:float(viewport_[0])*sx,rhw?0.f:float(viewport_[1])*sy,
        rhw?float(hw):float(viewport_[2])*sx,rhw?float(hh):float(viewport_[3])*sy,
        d3d9::f(viewport_[4]),d3d9::f(viewport_[5])};
    dkCmdBufSetViewports(cmd_,0,&vp,1);
    DkScissor hs{std::uint32_t(float(viewport_[0])*sx),std::uint32_t(float(viewport_[1])*sy),
        std::uint32_t(float(viewport_[2])*sx),std::uint32_t(float(viewport_[3])*sy)};
    if(box){   // the smoke's rectangle in the half image (origin: the frame's corner), within the viewport's scissor
        const std::uint32_t hx=(box->x>fx?box->x-fx:0u)*hw/fw,hy=(box->y>fy?box->y-fy:0u)*hh/fh;
        const std::uint32_t hr=std::min(hw,((box->x+box->width-std::min(box->x+box->width,fx))*hw+fw-1u)/fw+1u);
        const std::uint32_t hb=std::min(hh,((box->y+box->height-std::min(box->y+box->height,fy))*hh+fh-1u)/fh+1u);
        hs={hx,hy,hr>hx?hr-hx:0u,hb>hy?hb-hy:0u};
        particle_px_+=std::uint64_t(hs.width)*hs.height*4u;
        if(!half_box_.width){half_box_=*box;}
        else{const std::uint32_t l=std::min(half_box_.x,box->x),t=std::min(half_box_.y,box->y);
            const std::uint32_t r=std::max(half_box_.x+half_box_.width,box->x+box->width),b=std::max(half_box_.y+half_box_.height,box->y+box->height);
            half_box_={l,t,r-l,b-t};}
    }else{particle_px_+=std::uint64_t(fw)*fh;half_box_whole_=true;}
    ++particle_draws_;
    DkRasterizerState rs;dkRasterizerStateDefaults(&rs);rs.cullMode=DkFace_None;dkCmdBufBindRasterizerState(cmd_,&rs);
    // Scene depth cannot change while a batch is open: all its particles have
    // depth writes disabled. Copy it once, instead of once per overlapping puff.
    if(ztest&&!half_depth_ready_){
        const DkScissor all{0u,0u,hw,hh};dkCmdBufSetScissors(cmd_,0,&all,1);
        DkColorWriteState ws;dkColorWriteStateDefaults(&ws);dkColorWriteStateSetMask(&ws,0,0);dkCmdBufBindColorWriteState(cmd_,&ws);
        DkDepthStencilState ds;dkDepthStencilStateDefaults(&ds);ds.depthTestEnable=true;ds.depthWriteEnable=true;ds.depthCompareOp=DkCompareOp_Always;
        dkCmdBufBindDepthStencilState(cmd_,&ds);
        dkCmdBufBindTexture(cmd_,DkStage_Fragment,12,dkMakeTextureHandle(depth_desc_,smp));
        const DkShader* shaders[2]{&particle_comp_vs_,&particle_depth_fs_};
        dkCmdBufBindShaders(cmd_,DkStageFlag_GraphicsMask,shaders,2);
        dkCmdBufDraw(cmd_,DkPrimitive_Triangles,3,1,0,0);
    }
    half_depth_ready_=half_depth_ready_||ztest;
    dkCmdBufSetScissors(cmd_,0,&hs,1);
    // The smoke: the game's depth test, no depth writes.
    DkDepthStencilState ds;dkDepthStencilStateDefaults(&ds);ds.depthTestEnable=ztest;ds.depthWriteEnable=false;
    ds.depthCompareOp=DkCompareOp(ztest?zf:8u);
    dkCmdBufBindDepthStencilState(cmd_,&ds);
    DkColorState cs;dkColorStateDefaults(&cs);dkColorStateSetBlendEnable(&cs,0,true);dkCmdBufBindColorState(cmd_,&cs);
    DkColorWriteState ws;dkColorWriteStateDefaults(&ws);dkColorWriteStateSetMask(&ws,0,DkColorMask_RGBA);dkCmdBufBindColorWriteState(cmd_,&ws);
    DkBlendState bs;dkBlendStateDefaults(&bs);
    dkBlendStateSetFactors(&bs,DkBlendFactor_One,DkBlendFactor_InvSrcAlpha,DkBlendFactor_Zero,DkBlendFactor_InvSrcAlpha);
    dkBlendStateSetOps(&bs,DkBlendOp_Add,DkBlendOp_Add);dkCmdBufBindBlendState(cmd_,0,&bs);
    // The vertex input of the caller (dkCmdBufBindVtx*) is still bound.
    const DkShader* shaders[2]{&ffp_vsps_,pixel_shader?particle_shader(true):&particle_straight_half_fs_};
    dkCmdBufBindShaders(cmd_,DkStageFlag_GraphicsMask,shaders,2);
    dkCmdBufDraw(cmd_,prim,vertices,1,0,0);
    invalidate_bound();
    return true;
}
bool SwitchD3D9Device::typed_half_open(bool depth_test,std::uint32_t& half_w,std::uint32_t& half_h){
    if(!cmd_||!fb_colour_||!fb_depth_||fb_ms_!=DkMsMode_1x||frame_w_>HalfW*2u||frame_h_>HalfH*2u||frame_w_<2u||frame_h_<2u)return false;
    half_close();   // an open compatibility batch first
    const std::uint32_t fw=frame_w_,fh=frame_h_,hw=(fw+1u)/2u,hh=(fh+1u)/2u;
    const std::array<std::uint32_t,9> linear_clamp{3u,3u,3u,0u,2u,2u,0u,0u,0u};
    const std::uint32_t smp=sampler_lookup(0,linear_clamp);
    if(half_image_==~0u&&!create_image(DkImageType_2D,DkImageFormat_RGBA8_Unorm,HalfW,HalfH,1,1,DkImageFlags_UsageRender,half_image_)){
        half_image_=~0u;return false;}
    if(half_depth_==~0u&&!create_image(DkImageType_2D,DkImageFormat_Z24S8,HalfW,HalfH,1,1,DkImageFlags_UsageRender|DkImageFlags_HwCompression,half_depth_)){
        half_depth_=~0u;return false;}
    auto* desc=static_cast<DkImageDescriptor*>(dkMemBlockGetCpuAddr(descriptors_));
    bool written=false;
    if(depth_desc_==~0u){if(images_.size()>=MaxImages)return false;images_.emplace_back();depth_desc_=std::uint32_t(images_.size()-1);}
    if(depth_desc_image_!=fb_depth_){DkImageView v;dkImageViewDefaults(&v,fb_depth_);dkImageDescriptorInitialize(&desc[depth_desc_],&v,false,false);
        depth_desc_image_=fb_depth_;written=true;descriptors_dirty_=true;}
    half_probe_=probe_begin();
    DkImageView hv,hd;dkImageViewDefaults(&hv,&images_[half_image_]);dkImageViewDefaults(&hd,&images_[half_depth_]);const DkImageView* hc[1]{&hv};
    dkCmdBufBarrier(cmd_,DkBarrier_Fragments,written?DkInvalidateFlags_Image|DkInvalidateFlags_Descriptors:DkInvalidateFlags_Image);
    dkCmdBufBindRenderTargets(cmd_,hc,1u,&hd);
    {DkMultisampleState ms;dkMultisampleStateDefaults(&ms);dkCmdBufBindMultisampleState(cmd_,&ms);}
    {const DkScissor all{0u,0u,HalfW,HalfH};dkCmdBufSetScissors(cmd_,0,&all,1);}
    dkCmdBufClearColorFloat(cmd_,0,DkColorMask_RGBA,0.f,0.f,0.f,1.f);
    half_open_=true;half_box_={};half_box_whole_=true;half_depth_ready_=false;half_smp_=smp;
    ++particle_batches_;
    const auto u=dkMemBlockGetGpuAddr(uniforms_);
    const float hp[12]{float(frame_x_),float(frame_y_),0.f,0.f, float(frame_x_),float(frame_y_),float(hw)/float(fw*HalfW),float(hh)/float(fh*HalfH),
                       float(frame_x_),float(frame_y_),float(fw)/float(hw),float(fh)/float(hh)};
    push_ubo(UboHalf,0x100,0,sizeof(hp),hp);
    flush_descriptors();
    bind_own_descriptors();   // a typed pass is open: its sets are bound, the depth copy samples this device's
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,3,u+UboHalf,0x100);
    if(depth_test){   // the scene depth into the half depth (pc_particle_depth_fsh), once for the pass
        const DkViewport vp{0.f,0.f,float(hw),float(hh),0.f,1.f};dkCmdBufSetViewports(cmd_,0,&vp,1);
        const DkScissor all{0u,0u,hw,hh};dkCmdBufSetScissors(cmd_,0,&all,1);
        DkRasterizerState rs;dkRasterizerStateDefaults(&rs);rs.cullMode=DkFace_None;dkCmdBufBindRasterizerState(cmd_,&rs);
        DkColorWriteState ws;dkColorWriteStateDefaults(&ws);dkColorWriteStateSetMask(&ws,0,0);dkCmdBufBindColorWriteState(cmd_,&ws);
        DkDepthStencilState ds;dkDepthStencilStateDefaults(&ds);ds.depthTestEnable=true;ds.depthWriteEnable=true;ds.depthCompareOp=DkCompareOp_Always;
        dkCmdBufBindDepthStencilState(cmd_,&ds);
        dkCmdBufBindVtxAttribState(cmd_,nullptr,0);
        dkCmdBufBindTexture(cmd_,DkStage_Fragment,12,dkMakeTextureHandle(depth_desc_,smp));
        const DkShader* shaders[2]{&particle_comp_vs_,&particle_depth_fs_};
        dkCmdBufBindShaders(cmd_,DkStageFlag_GraphicsMask,shaders,2);
        dkCmdBufDraw(cmd_,DkPrimitive_Triangles,3,1,0,0);
        half_depth_ready_=true;
    }
    invalidate_bound();
    half_w=hw;half_h=hh;
    return true;
}
void SwitchD3D9Device::bind_own_descriptors(){
    if(!cmd_)return;
    const auto gpu=dkMemBlockGetGpuAddr(descriptors_);
    dkCmdBufBindImageDescriptorSet(cmd_,gpu,MaxImages);
    dkCmdBufBindSamplerDescriptorSet(cmd_,gpu+MaxImages*sizeof(DkImageDescriptor),MaxSamplers);
    dkCmdBufBarrier(cmd_,DkBarrier_None,DkInvalidateFlags_Descriptors);
}
void SwitchD3D9Device::typed_half_close(){
    bind_own_descriptors();
    if(requires_native_renderer()&&cmd_&&half_open_){
        // The particle pass can bind its transform block at fragment slot 3.
        const auto u=dkMemBlockGetGpuAddr(uniforms_);
        dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,3,u+UboHalf,0x100);
    }
    half_close();
}
// Composite the open half-resolution smoke image before the next target change.
void SwitchD3D9Device::half_close(){
    ensure_targets();   // every device command that needs its attachments passes here first (or draw_primitive_up)
    if(!half_open_||!cmd_)return;
    half_open_=false;
    DkImageView c,d;dkImageViewDefaults(&c,fb_colour_);dkImageViewDefaults(&d,fb_depth_);const DkImageView* cc[1]{&c};
    dkCmdBufBarrier(cmd_,DkBarrier_Fragments,DkInvalidateFlags_Image);
    dkCmdBufBindRenderTargets(cmd_,cc,1u,&d);
    apply_viewport();
    if(!half_box_whole_&&half_box_.width)dkCmdBufSetScissors(cmd_,0,&half_box_,1);   // outside the smoke the half image is (0,0,0,1): the scene is unchanged
    DkDepthStencilState ds;dkDepthStencilStateDefaults(&ds);ds.depthTestEnable=false;ds.depthWriteEnable=false;dkCmdBufBindDepthStencilState(cmd_,&ds);
    DkColorState cs;dkColorStateDefaults(&cs);dkColorStateSetBlendEnable(&cs,0,true);dkCmdBufBindColorState(cmd_,&cs);
    DkColorWriteState ws;dkColorWriteStateDefaults(&ws);dkColorWriteStateSetMask(&ws,0,DkColorMask_RGBA);dkCmdBufBindColorWriteState(cmd_,&ws);
    DkRasterizerState rs;dkRasterizerStateDefaults(&rs);rs.cullMode=DkFace_None;dkCmdBufBindRasterizerState(cmd_,&rs);
    DkBlendState bs;dkBlendStateDefaults(&bs);
    dkBlendStateSetFactors(&bs,DkBlendFactor_One,DkBlendFactor_SrcAlpha,DkBlendFactor_Zero,DkBlendFactor_One);
    dkBlendStateSetOps(&bs,DkBlendOp_Add,DkBlendOp_Add);dkCmdBufBindBlendState(cmd_,0,&bs);
    dkCmdBufBindVtxAttribState(cmd_,nullptr,0);
    dkCmdBufBindTexture(cmd_,DkStage_Fragment,0,dkMakeTextureHandle(half_image_,half_smp_));
    const DkShader* shaders[2]{&particle_comp_vs_,&particle_comp_fs_};
    dkCmdBufBindShaders(cmd_,DkStageFlag_GraphicsMask,shaders,2);
    dkCmdBufDraw(cmd_,DkPrimitive_Triangles,3,1,0,0);
    probe_end(half_probe_);half_probe_=-1;
    invalidate_bound();
    apply_viewport();
    if(!requires_native_renderer()){
        const auto u=dkMemBlockGetGpuAddr(uniforms_);
        dkCmdBufBindUniformBuffer(cmd_,DkStage_Vertex,0,u+UboVsConst,0x1100);
        dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,1,u+UboPsProgram,0x200);
    }
}
// Occlusion queries: SamplesPassed reported before (BEGIN) and after (END)
// the query's draws into reports_ (32 bytes per query: two {u64 counter,
// u64 timestamp} reports). The result is read once the frame that issued it
// has completed on the GPU, i.e. two begin_frame calls later (the frame slots
// alternate and each waits for its previous use).
// Stencil draw probes (g_pc_stencil_probe): a SamplesPassed report {counter,
// timestamp} before and after each draw with the stencil test on. Read back when
// the frame slot comes round again (its fence has been waited on).
int SwitchD3D9Device::probe_begin(){
#if OR2_SWITCH_RELEASE
    // SamplesPassed reports serialize shadow draws. Shipped builds retain the
    // scene's two timestamps, never per-draw occlusion-counter instrumentation.
    return -1;
#else
    const unsigned zone=std::min(platform::g_pc_gpu_zone,6u);
    if(!g_gpu_phases||!probes_||!cmd_||(render[52]==0u&&zone==0u)||probe_n_[slot_]>=MaxProbes)return -1;
    const unsigned n=probe_n_[slot_]++;
    probe_kind_[slot_][n]=std::uint8_t(zone?zone+1u:(render[d3d9::RS_COLORWRITEENABLE]&0xfu)==0u?0u:1u);
    dkCmdBufReportCounter(cmd_,DkCounter_SamplesPassed,dkMemBlockGetGpuAddr(probes_)+(slot_*MaxProbes+n)*32u);
    return int(n);
#endif
}
void SwitchD3D9Device::probe_end(int probe){
    if(probe<0)return;
    dkCmdBufReportCounter(cmd_,DkCounter_SamplesPassed,dkMemBlockGetGpuAddr(probes_)+(slot_*MaxProbes+unsigned(probe))*32u+16u);
}
unsigned SwitchD3D9Device::phase_kind()const{
    if(colour_target_==BackBuffer)return ui_layer_?3u:0u;
    auto* o=const_cast<SwitchD3D9Device*>(this)->object(colour_target_);auto* t=o?const_cast<SwitchD3D9Device*>(this)->object(o->parent):nullptr;
    return t&&t->cube?1u:2u;
}
// GPU phases, the 3D scene split by draw class: 0 opaque, 5 alpha-tested, 6 blended (a mark at
// each class change; development measurement with LOG FILE).
void SwitchD3D9Device::scene_class_mark(){
    if(!g_gpu_phases||colour_target_!=BackBuffer||ui_layer_)return;
    const bool tested=render[d3d9::RS_ALPHATESTENABLE]!=0u&&render[d3d9::RS_ALPHAFUNC]!=8u;
    const bool stencil=render[52]!=0u;
    const unsigned kind=stencil?((render[d3d9::RS_COLORWRITEENABLE]&0xfu)==0u?7u:8u):
        tested?5u:render[d3d9::RS_ALPHABLENDENABLE]!=0u?6u:0u;
    const unsigned n=phase_n_[slot_];
    if(n&&phase_label_[slot_][n-1u]==kind)return;
    phase_mark(kind);
}
void SwitchD3D9Device::phase_mark(unsigned kind){
    if(!g_gpu_phases||!phases_||!cmd_||phase_n_[slot_]>=MaxPhases)return;
    const unsigned n=phase_n_[slot_]++;phase_label_[slot_][n]=std::uint8_t(kind);
    dkCmdBufReportCounter(cmd_,DkCounter_Timestamp,dkMemBlockGetGpuAddr(phases_)+(slot_*MaxPhases+n)*16u);
}
// The slot's fence has passed (set_frame_slot): each mark's time runs to the next mark.
void SwitchD3D9Device::collect_phases(){
    if(!phases_)return;
    const unsigned n=phase_n_[slot_];phase_n_[slot_]=0;
    phase_marks_max_=std::max(phase_marks_max_,n);
    if(n==MaxPhases){++phase_dropped_frames_;return;} // incomplete timeline: never publish it as a whole frame
    if(n<2u)return;
    const auto* base=static_cast<const std::uint8_t*>(dkMemBlockGetCpuAddr(phases_))+slot_*MaxPhases*16u;
    std::uint64_t prev;std::memcpy(&prev,base+8,8);
    for(unsigned k=1;k<n;++k){std::uint64_t t;std::memcpy(&t,base+k*16u+8,8);
        const unsigned kind=phase_label_[slot_][k-1u];
        if(t>prev&&kind<PhaseKinds)phase_ms_[kind]+=double(dkTimestampToNs(t-prev))/1e6;
        prev=t;}
    ++phase_frames_;
}
void SwitchD3D9Device::collect_probes(){
    collect_phases();
    if(!probes_)return;
    PcStencilProbe p;
    const auto* base=static_cast<const std::uint8_t*>(dkMemBlockGetCpuAddr(probes_))+slot_*MaxProbes*32u;
    for(unsigned k=0;k<probe_n_[slot_];++k){
        std::uint64_t c0,t0,c1,t1;const auto* r=base+k*32u;
        std::memcpy(&c0,r,8);std::memcpy(&t0,r+8,8);std::memcpy(&c1,r+16,8);std::memcpy(&t1,r+24,8);
        const unsigned kind=probe_kind_[slot_][k];
        if(t1>t0)p.ms[kind]+=double(dkTimestampToNs(t1-t0))/1e6;
        if(c1>c0)p.samples[kind]+=c1-c0;
        ++p.draws[kind];
    }
    if(probe_n_[slot_])g_pc_stencil_probe=p;
    probe_n_[slot_]=0;
}
double SwitchD3D9Device::occlusion_sample_density(){
    if(colour_target_!=BackBuffer||!fb_colour_)return 1.0;
    return double(fb_w_)*fb_h_*(1u<<unsigned(fb_ms_))/(double(fb_pc_w_)*fb_pc_h_);
}
std::uint32_t SwitchD3D9Device::create_occlusion_query(){
    if(!reports_||queries_.size()>=MaxQueries)return 0;
    queries_.push_back({});return QueryBase+std::uint32_t(queries_.size()-1u);
}
void SwitchD3D9Device::query_issue(std::uint32_t handle,std::uint32_t flags){
    half_close();   // an open smoke batch is composited before anything else
    if(handle<QueryBase||handle-QueryBase>=queries_.size()||!cmd_)return;
    auto& q=queries_[handle-QueryBase];
    const unsigned slot=q.next%QuerySlots;
    const auto gpu=dkMemBlockGetGpuAddr(reports_)+((handle-QueryBase)*QuerySlots+slot)*32u;
    if(flags&2u){dkCmdBufReportCounter(cmd_,DkCounter_SamplesPassed,gpu);if(!q.begun)++queries_begun_;q.begun=true;}
    if((flags&1u)&&q.begun){dkCmdBufReportCounter(cmd_,DkCounter_SamplesPassed,gpu+16u);q.begun=false;--queries_begun_;
        q.pending[slot]=true;q.issued[slot]=frame_serial_;++q.next;}
}
std::uint32_t SwitchD3D9Device::query_get_data(std::uint32_t handle,std::uint32_t& samples){
    samples=0;
    if(handle<QueryBase||handle-QueryBase>=queries_.size())return 1u;
    auto& q=queries_[handle-QueryBase];
    // Three frames: the relay's worker now reads answers as soon as the device gives them (no poll round
    // trip adding a frame); at two, end reports were read before the GPU wrote them (C2C hill, 2026-11-21).
    if(q.begun)return 1u;
    // The newest issue written by now (its frame three frames back); the older ones are dropped with it.
    int newest=-1;bool waiting=false;
    const bool any_issue=platform::g_query_newest_answer.load(std::memory_order_relaxed);
    const unsigned latest=(q.next+QuerySlots-1u)%QuerySlots;   // (off: the latest issue only, as before)
    for(unsigned s=0;s<QuerySlots;++s){
        if(!q.pending[s]||(!any_issue&&s!=latest))continue;
        if(frame_serial_<q.issued[s]+3u){waiting=true;continue;}
        if(newest<0||q.issued[s]>q.issued[unsigned(newest)])newest=int(s);
    }
    if(newest>=0){
        const auto* r=static_cast<const std::uint8_t*>(dkMemBlockGetCpuAddr(reports_))+((handle-QueryBase)*QuerySlots+unsigned(newest))*32u;
        std::uint64_t a,b;std::memcpy(&a,r,8);std::memcpy(&b,r+16,8);
        q.result=std::uint32_t(b-a);
        for(unsigned s=0;s<QuerySlots;++s)if(q.pending[s]&&q.issued[s]<=q.issued[unsigned(newest)])q.pending[s]=false;
        samples=q.result;return 0u;
    }
    if(waiting)return 1u;
    samples=q.result;return 0u;
}
bool SwitchD3D9Device::defer_additive_composite(std::uint32_t texture,std::uint32_t src_blend,std::uint32_t dst_blend){
    if(!g_bloom_fusion_frame.load(std::memory_order_relaxed)||dst_blend!=2u||(src_blend!=2u&&src_blend!=5u))return false;   // D3DBLEND_ONE / SRCALPHA
    auto* o=object(texture);
    if(!o||o->kind!=KTexture||o->cube||o->image>=images_.size())return false;
    deferred_composite_=texture;deferred_composite_mode_=src_blend==5u?1u:0u;return true;
}
bool SwitchD3D9Device::typed_texture_image(std::uint32_t texture,const DkImage*& image,std::uint32_t& width,std::uint32_t& height,
                                           std::uint32_t& levels,bool& cube){
    if(!make_archive_texture_resident(texture))return false;
    auto* o=object(texture);
    if(!o||o->kind!=KTexture||o->image>=images_.size())return false;
    image=&images_[o->image];width=o->width;height=o->height;levels=o->levels;cube=o->cube;return true;
}
std::shared_ptr<const SwitchTypedResources::Texture> SwitchD3D9Device::native_texture(std::uint32_t handle){
    auto* record=object(handle);
    return record&&record->kind==KTexture?record->native_texture:nullptr;
}
const PcTextureFileRequest* SwitchD3D9Device::deferred_native_texture(std::uint32_t handle){
    auto* record=object(handle);
    return requires_native_renderer()&&record&&record->kind==KTexture?record->archive_texture.get():nullptr;
}
bool SwitchD3D9Device::attach_native_texture(std::uint32_t handle,std::shared_ptr<const SwitchTypedResources::Texture> texture){
    auto* record=object(handle);
    if(!record||!record->archive_texture||!texture||texture->depth||texture->cube!=record->cube||
       texture->width!=record->width||texture->height!=record->height||texture->levels!=record->levels)return false;
    record->image=~0u;
    record->native_texture=std::move(texture);
    record->archive_texture.reset();
    return true;
}
bool SwitchD3D9Device::typed_depth_image(std::uint32_t surface,const DkImage*& image,std::uint32_t& width,std::uint32_t& height){
    auto* d=object(surface);
    if(!d||d->kind!=KSurface||d->parent||d->image>=images_.size())return false;
    image=&images_[d->image];width=d->width;height=d->height;return true;
}
bool SwitchD3D9Device::defer_typed_composite(const DkImage* image,unsigned mode,const float region[4]){
    if(!g_bloom_fusion_frame.load(std::memory_order_relaxed)||!image)return false;
    deferred_typed_composite_=image;deferred_composite_=0;deferred_composite_mode_=mode;
    for(unsigned k=0;k<4u;++k)deferred_region_[k]=region?region[k]:(k<2u?0.f:1.f);
    return true;
}
const DkImage* SwitchD3D9Device::take_deferred_composite(unsigned& mode,float region[4]){
    if(const auto* typed=deferred_typed_composite_){deferred_typed_composite_=nullptr;deferred_composite_=0;mode=deferred_composite_mode_;
        for(unsigned k=0;k<4u;++k)region[k]=deferred_region_[k];return typed;}
    for(unsigned k=0;k<4u;++k)region[k]=k<2u?0.f:1.f;   // the compatibility glare's whole texture
    const auto texture=deferred_composite_;deferred_composite_=0;
    auto* o=texture?object(texture):nullptr;
    if(!o||o->kind!=KTexture||o->image>=images_.size())return nullptr;
    mode=deferred_composite_mode_;return &images_[o->image];
}
void SwitchD3D9Device::set_render_target(std::uint32_t index,std::uint32_t surface){
    half_close();   // an open smoke batch is composited before anything else
    if(index!=0u||surface==0u){errors.push_back("SetRenderTarget: index 0 and a surface only");return;}
    if(surface!=BackBuffer){
        auto* o=object(surface);auto* t=o?object(o->parent):nullptr;
        if(!o||o->kind!=KSurface||!t||t->kind!=KTexture){errors.push_back("SetRenderTarget: not a texture surface");return;}
    }
    const bool to_back=surface==BackBuffer&&colour_target_!=BackBuffer;
    colour_target_=surface;
    if(to_back&&cmd_)dkCmdBufBarrier(cmd_,DkBarrier_Fragments,DkInvalidateFlags_Image);   // the offscreen target is sampled next
    bind_targets();
}
void SwitchD3D9Device::set_depth_stencil_surface(std::uint32_t surface){
    half_close();   // an open smoke batch is composited before anything else
    if(surface==depth_target_)return;
    if(surface!=DepthBuffer&&surface!=0u){
        auto* d=object(surface);
        if(!d||d->kind!=KSurface||d->parent){errors.push_back("SetDepthStencilSurface: not a depth surface");return;}
    }
    depth_target_=surface;
    bind_targets();
}
platform::native_pass_api::PassTransport* SwitchD3D9Device::native_scene_pass_transport()noexcept{
    if(requires_native_renderer()||native_pass_shutdown_||!native_scene_enabled())return nullptr;
    if(!native_pass_holder_){
        // Only the main cold preparer can install this stable pointer; it joins
        // traversal before discovery. A first worker-only lookup refuses.
        if(platform::render_worker_thread()||g_pc_device_worker)return nullptr;
        // Allocation/CPU construction only; no Device table/GPU reads. Cold
        // publication drains through the installed distinct Relay scheduler.
        try{native_pass_holder_=new SwitchNativePassHolder(*this);}catch(...){return nullptr;}
    }
    return &native_pass_holder_->transport;
}
void SwitchD3D9Device::native_scene_pass_report(std::FILE* out)const noexcept{
    if(native_pass_holder_&&!native_pass_shutdown_)native_pass_holder_->report(out);
}
void SwitchD3D9Device::native_pass_frame_begun(){
    if(native_pass_frame_hooks_active())native_pass_holder_->begin_frame();
}
void SwitchD3D9Device::native_pass_frame_ended()noexcept{
    if(native_pass_frame_hooks_active())native_pass_holder_->end_frame();
}
void SwitchD3D9Device::native_pass_set_source_write_guard(void* context,NativeSourceWriteGuard ready,NativeSourceWriteGuard known)noexcept{
    native_source_write_guard_.attach(context,ready,known);
}
void SwitchD3D9Device::native_pass_clear_source_write_guard(void* context)noexcept{native_source_write_guard_.detach(context);}
bool SwitchD3D9Device::native_pass_source_write_allowed()const noexcept{return native_source_write_guard_.ready();}
bool SwitchD3D9Device::native_pass_source_write_known()const noexcept{return native_source_write_guard_.known();}
bool SwitchD3D9Device::native_pass_source_write_poisoned()const noexcept{return native_source_write_guard_.poisoned();}
void SwitchD3D9Device::native_pass_source_writes_closed()noexcept{
    // Source caller only. Never invoke this from a Device renderer callback:
    // the predicates deliberately read the producer's non-atomic ledger.
    if(native_pass_source_write_allowed()&&native_pass_holder_&&!native_pass_shutdown_)native_pass_holder_->source_writes_closed();
}
bool SwitchD3D9Device::native_pass_buffer_will_change(std::uint32_t handle)noexcept{
    return native_pass_holder_&&!native_pass_shutdown_&&native_pass_holder_->invalidate_source_buffer(handle);
}
void SwitchD3D9Device::native_pass_resources_changed()noexcept{
    if(native_pass_holder_&&!native_pass_shutdown_)native_pass_holder_->resources_changed();
}
void SwitchD3D9Device::begin_frame(DkCmdBuf cmd,std::uint32_t vx,std::uint32_t vy,std::uint32_t vw,std::uint32_t vh,
                                   std::uint32_t pc_w,std::uint32_t pc_h){
    cmd_=cmd;draws=0;up_used_=0;++frame_serial_;deferred_composite_=0;deferred_typed_composite_=nullptr;
    // Renderer waits pc_fences[slot_] before beginning this slot again. Release
    // source ownership only after that fence; other slots remain in flight.
    for(auto handle:surface_refs_[slot_])release(handle);
    surface_refs_[slot_].clear();
    surface_batch_.begin_frame(slot_);
    stencil_box_.known=false;
    reap_uploads(false);reap_resources();             // only recycle completed GPU work
    native_uniforms_.begin_frame(slot_);              // this slot's previous frame has completed
    frame_x_=vx;frame_y_=vy;frame_w_=vw;frame_h_=vh;pc_w_=pc_w?pc_w:640u;pc_h_=pc_h?pc_h:480u;
    fb_x_=frame_x_;fb_y_=frame_y_;fb_w_=frame_w_;fb_h_=frame_h_;fb_pc_w_=pc_w_;fb_pc_h_=pc_h_;
    colour_target_=BackBuffer;depth_target_=DepthBuffer;
    if constexpr(render::typed::native_renderer_required)
        render::typed::scene_viewport()={{0u,0u,pc_w_,pc_h_}};
    else{
        const std::uint32_t full[6]{0,0,pc_w_,pc_h_,0,0x3f800000u};
        PcD3D9Device::set_viewport(full);
    }
    rebind_frame_resources();
    // Viewport, scissor and the D3D9 half-pixel fix of the full PC screen;
    // the back buffer (the frame, or the scaled offscreen image) is bound here.
    if constexpr(!render::typed::native_renderer_required)apply_viewport();
    bind_targets();
}
// Native scene (render/native_scene_transport.hpp): the logical arrays were just swapped between the
// compatibility state and the native image. Physical bindings are dropped; the VS uniform buffer
// holds the other side's registers, so exactly the registers that differ join the dirty range.
void SwitchD3D9Device::native_scene_swapped(){
    ++pixel_gen_;invalidate_bound();
    const auto* physical=ubo_shadow_.data()+UboVsConst;
    for(std::uint32_t k=0;k<std::uint32_t(vs_constants.size());++k)if(std::memcmp(physical+k*16u,vs_constants[k].data(),16u)){
        vs_dirty_lo=std::min(vs_dirty_lo,k);vs_dirty_hi=std::max(vs_dirty_hi,k+1u);}
}
void SwitchD3D9Device::rebind_frame_resources(){
    half_close();   // an open smoke batch is composited before anything else
    invalidate_bound();
    if(!cmd_||requires_native_renderer())return;
    const auto gpu=dkMemBlockGetGpuAddr(descriptors_);
    dkCmdBufBindImageDescriptorSet(cmd_,gpu,MaxImages);
    dkCmdBufBindSamplerDescriptorSet(cmd_,gpu+MaxImages*sizeof(DkImageDescriptor),MaxSamplers);
    const auto u=dkMemBlockGetGpuAddr(uniforms_);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Vertex,0,u+UboVsConst,0x1100);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Vertex,1,u+UboVsProgram,0x100);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Vertex,2,u+UboVsFix,0x100);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,0,u+UboPsConst,0x100);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,1,u+UboPsProgram,0x200);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,2,u+UboPsFixed,0x100);
}
// Undo the binding changes made by the typed commands before a compatibility draw can run.
void SwitchD3D9Device::typed_pass_restore(bool stencil_written,bool shader_bindings_changed){
    OR2_PERF_ZONE("typed device restore");
    // A typed pass that cleared or may have written a stencil: the shadow volumes' rectangle (stencil_box_) no longer
    // describes it, whichever depth attachment it was (a typed target's depth is never the box's; conservative).
    if(stencil_written)stencil_box_.known=false;
    if(!cmd_)return;
    if(shader_bindings_changed&&!requires_native_renderer()){
        rebind_frame_resources();
        dkCmdBufBarrier(cmd_,DkBarrier_None,DkInvalidateFlags_Descriptors);
        ++pixel_gen_;
    }
    if(OR2_ENV_ON("OR2_TYPED_SWITCH_RESTORE_REFERENCE")){
        std::uint32_t game_viewport[6];
        for(unsigned k=0;k<6;++k)game_viewport[k]=viewport_[k];
        bind_targets();
        PcD3D9Device::set_viewport(game_viewport);
        apply_viewport();
    }else if(OR2_ENV_ON("OR2_TYPED_SWITCH_EAGER_RESTORE")){
        if(!bind_targets(true))apply_viewport();   // the old restore also emitted the viewport when its target could not be bound
    }else{targets_deferred_=true;++deferred_restores_;}
}
void SwitchD3D9Device::clear(std::uint32_t argb,float depth,bool colour,bool zbuffer){
    ensure_targets();
    if(colour)dkCmdBufClearColorFloat(cmd_,0,DkColorMask_RGBA,((argb>>16)&255)/255.f,((argb>>8)&255)/255.f,(argb&255)/255.f,(argb>>24)/255.f);
    if(zbuffer)dkCmdBufClearDepthStencil(cmd_,true,depth,0xff,0);
}
bool SwitchD3D9Device::alpha_samples()const{
    if(enhancements::transparency_aa()==enhancements::TransparencyAa::Off||colour_target_!=BackBuffer||fb_ms_==DkMsMode_1x)return false;
    const std::uint32_t af=render[d3d9::RS_ALPHAFUNC];
    return render[d3d9::RS_ALPHATESTENABLE]!=0u&&af!=8u&&!(af==7u&&render[d3d9::RS_ALPHAREF]==0u);   // a real test (not ALWAYS / > 0)
}
unsigned SwitchD3D9Device::transparency_mode()const{
    if(!alpha_samples())return 0;
    const auto* ps=pixel_shader&&pixel_shader<=objects_.size()?&objects_[pixel_shader-1]:nullptr;
    const auto mode=enhancements::material_transparency_aa(enhancements::transparency_aa(),ps&&ps->program.exposure_alpha,ss_ready_);
    return mode==enhancements::TransparencyAa::Sample?1u:0u;
}
void SwitchD3D9Device::end_frame(){
    half_close();   // an open smoke batch is composited before anything else
    retire_resources();
    phase_mark(0u);   // the last phase's end
    // transparency_supersampling measure: fps and alpha-tested draws per frame every 300 frames (nxlink log).
    if(++ss_frames_>=300u){
        const std::uint64_t now=OR2_PROFILE_TICK();
        if(ss_tick_){const double s=double(now-ss_tick_)/double(OR2_PROFILE_FREQ());
            std::printf("[transparency] mode=%s msaa=%ux fps=%.1f per-sample=%.1f draws/frame, 1x scene alpha tests %.1f (original shader)\n",
                enhancements::transparency_aa_key(enhancements::transparency_aa()),ss_scene_ms_==DkMsMode_4x?4u:ss_scene_ms_==DkMsMode_2x?2u:1u,
                s>0.0?300.0/s:0.0,dip.alpha_ss/300.0,ss_single_/300.0);
            std::printf("[offscreen] per frame: %.1f target binds, %.1f draws covering %.2f Mpx, %.1f StretchRect %.2f Mpx\n",
                offscreen_.binds/300.0,offscreen_.draws/300.0,double(offscreen_.pixels)/300.0/1e6,offscreen_.stretches/300.0,double(offscreen_.stretch_pixels)/300.0/1e6);
            std::printf("[device targets] per frame: %.1f attachment binds, %.1f typed restores deferred\n",
                double(target_switches-target_switches_reported_)/300.0,deferred_restores_/300.0);
            target_switches_reported_=target_switches;deferred_restores_=0;}
        if(phase_frames_){const double f=double(phase_frames_);
            std::printf("[gpu phases] ms/frame: 3D scene opaque %.2f, alpha-tested %.2f, blended %.2f, reflection cube %.2f, offscreen targets %.2f, 2D layer %.2f, copies %.2f, stencil volumes %.2f, stencil resolve %.2f, scene composite/AA %.2f (%u marks max, %u truncated frames excluded)\n",
                phase_ms_[0]/f,phase_ms_[5]/f,phase_ms_[6]/f,phase_ms_[1]/f,phase_ms_[2]/f,phase_ms_[3]/f,phase_ms_[4]/f,phase_ms_[7]/f,phase_ms_[8]/f,phase_ms_[9]/f,phase_marks_max_,phase_dropped_frames_);}
        else if(phase_dropped_frames_)std::printf("[gpu phases] no complete frame: %u truncated frames excluded (%u marks max)\n",phase_dropped_frames_,phase_marks_max_);
        phase_marks_max_=0;
        phase_dropped_frames_=0;
        if(g_gpu_phases)std::printf("[ffp paths] draws/frame specialised=%.1f generic=%.1f generic-early=%.1f hot=%.1f\n",ffp_draws_[0]/300.0,ffp_draws_[1]/300.0,ffp_draws_[2]/300.0,ffp_draws_[3]/300.0);
#if OR2_GAMEPLAY_DIAGNOSTICS
        std::printf("[sky alpha] sampled-only=%u ready=%u draws/frame=%.3f accepted-total=%llu\n",
            unsigned(g_pc_sky_alpha_only),unsigned(sky_alpha_ready_),double(sky_alpha_draws_)/300.0,(unsigned long long)sky_alpha_total_);
        sky_alpha_draws_=0;
        std::printf("[world early] ready=%u attempted=%u draws/frame=%.3f accepted-total=%llu rejected-binds=%llu\n",
            unsigned(world_early_.ready()),unsigned(world_early_.attempted()),double(world_early_draws_)/300.0,
            (unsigned long long)world_early_total_,(unsigned long long)world_early_rejected_);
        world_early_draws_=0;
#endif
        ffp_draws_.fill(0);
        for(auto& v:phase_ms_)v=0.0;phase_frames_=0;
        std::printf("[smoke] per frame: %.1f half-resolution draws in %.1f composites, covering %.2f Mpx (a full frame per draw before 11-02)\n",
            particle_draws_/300.0,particle_batches_/300.0,double(particle_px_)/300.0/1e6);
        particle_draws_=0;particle_px_=0;particle_batches_=0;
        std::printf("[early z] per frame: %.1f pixel-program draws whose alpha test cannot reject, %.1f alpha-tested draws whose texture alone cannot fail\n",
            early_z_draws_/300.0,alpha_opaque_tex_draws_/300.0);
        early_z_draws_=0;alpha_opaque_tex_draws_=0;
        std::printf("[2d] per frame: %.1f draws (%.1f blended) covering %.2f Mpx\n",ui_draws_/300.0,ui_blended_/300.0,double(ui_pixels_)/300.0/1e6);
        std::printf("[2d identity] per frame: %.1f transparent draws and %.1f vertex bytes omitted; enabled=%u\n",
            ui_identity_draws_/300.0,ui_identity_bytes_/300.0,unsigned(g_pc_ui_identity_skip));
        std::printf("[uniform dead] per frame: %.1f VS headers, %.1f PS headers, %.1f FFP stage blocks omitted (%.1f CPU preparation bytes); enabled=%u\n",
            dead_vertex_headers_/300.0,dead_pixel_headers_/300.0,dead_ffp_stages_/300.0,
            (80.0*dead_vertex_headers_+80.0*dead_pixel_headers_+288.0*dead_ffp_stages_)/300.0,unsigned(g_pc_dead_uniforms));
        if(surface_batch_.ready())std::printf("[surface batch] per frame: %.1f GPU draws replace %.1f original draws, %.1f encoded indices; native=%u\n",
            surface_batches_/300.0,surface_draws_/300.0,surface_indices_/300.0,unsigned(g_surface_batches_native.load(std::memory_order_relaxed)));
        std::printf("[resources] image-slots=%zu occupied=%zu reusable=%zu image-blocks=%zu buffer-blocks=%zu pending-batches=%zu\n",
            images_.size(),images_.size()-free_images_.size(),free_images_.size(),image_blocks_.size(),data_blocks_.size(),retired_.size());
        ui_draws_=0;ui_blended_=0;ui_pixels_=0;
        ui_identity_draws_=0;ui_identity_bytes_=0;
        dead_vertex_headers_=dead_pixel_headers_=dead_ffp_stages_=0;
        surface_batches_=surface_draws_=surface_indices_=0;
        offscreen_={};
        ss_tick_=now;ss_frames_=0;dip.alpha_ss=0;ss_scene_ms_=DkMsMode_1x;ss_single_=0;
    }
    invalidate_bound();
    // Leave default states for the command lists that follow (UI).
    DkRasterizerState rs;dkRasterizerStateDefaults(&rs);rs.cullMode=DkFace_None;dkCmdBufBindRasterizerState(cmd_,&rs);
    DkColorState cs;dkColorStateDefaults(&cs);dkCmdBufBindColorState(cmd_,&cs);
    DkColorWriteState ws;dkColorWriteStateDefaults(&ws);dkCmdBufBindColorWriteState(cmd_,&ws);
    DkDepthStencilState ds;dkDepthStencilStateDefaults(&ds);dkCmdBufBindDepthStencilState(cmd_,&ds);
    dkCmdBufSetDepthBias(cmd_,0.f,0.f,0.f);
    cmd_=nullptr;
}
#if OR2_GAMEPLAY_DIAGNOSTICS
std::string SwitchD3D9Device::world_early_diagnostics()const{
    char text[192];std::snprintf(text,sizeof text,"[world early] ready=%u attempted=%u accepted-total=%llu rejected-binds=%llu",
        unsigned(world_early_.ready()),unsigned(world_early_.attempted()),
        (unsigned long long)world_early_total_,(unsigned long long)world_early_rejected_);
    return text;
}
platform::DiagnosticResources SwitchD3D9Device::diagnostic_resources(){
    // The public device/relay report drains the worker before this snapshot.
    const auto uniform_usage=pixel_uniform_usage_stats();
    std::printf("[pixel uniforms] supported=1 requested=%u master=%u used_refreshes=%llu pc7_refreshes=%llu full_refreshes=%llu queries=%llu hashes=%llu verified=%llu mismatches=%llu unknown=%llu metadata_accepted=%llu tail_bytes_omitted=%llu constant_bytes_omitted=%llu\n",
        unsigned(g_pixel_uniform_usage),unsigned(g_pc_dead_uniforms),
        (unsigned long long)uniform_usage.used_refreshes,(unsigned long long)uniform_usage.used_pc7_refreshes,
        (unsigned long long)uniform_usage.full_refreshes,(unsigned long long)uniform_usage.queries,
        (unsigned long long)uniform_usage.hashes,(unsigned long long)uniform_usage.verified,
        (unsigned long long)uniform_usage.mismatches,(unsigned long long)uniform_usage.unknown,
        (unsigned long long)uniform_usage.accepted,(unsigned long long)(192u*uniform_usage.used_refreshes),
        (unsigned long long)(128u*uniform_usage.used_refreshes-16u*uniform_usage.used_pc7_refreshes));
    platform::DiagnosticResources result;result.supported=true;
    result.reserved_gpu_pool_known=true;
    std::uint64_t used=0,limit=0;
    result.process_memory_known=R_SUCCEEDED(svcGetInfo(&used,InfoType_UsedMemorySize,CUR_PROCESS_HANDLE,0))&&R_SUCCEEDED(svcGetInfo(&limit,InfoType_TotalMemorySize,CUR_PROCESS_HANDLE,0));
    if(result.process_memory_known){result.process_used_bytes=used;result.process_limit_bytes=limit;}

    for(auto block:data_blocks_)result.reserved_gpu_pool_bytes+=dkMemBlockGetSize(block);
    for(auto block:image_blocks_)result.reserved_gpu_pool_bytes+=dkMemBlockGetSize(block);
    for(auto block:{code_,descriptors_,uniforms_,upload_cmd_mem_,up_ring_,reports_,probes_,phases_,staging_})if(block)result.reserved_gpu_pool_bytes+=dkMemBlockGetSize(block);
    result.reserved_gpu_pool_bytes+=surface_batch_.reserved_bytes();
    result.reserved_gpu_pool_bytes+=ffp_observed_up_.reserved_bytes();
    result.reserved_gpu_pool_bytes+=world_early_.reserved_bytes();

    for(std::size_t i=0;i<objects_.size();++i){const auto& o=objects_[i];if(!o.references&&!o.retirement_pending)continue;
        platform::DiagnosticResource r;r.handle=std::uint32_t(i+1);r.kind=o.kind;r.references=o.references;r.parent=o.parent;
        r.width=o.width;r.height=o.height;r.levels=o.levels;r.pending_retirement=o.retirement_pending;
        r.host_bytes=o.texels.size()+o.elements.size()*sizeof(platform::PcVertexElement);
        r.payload_bytes=o.kind==KBuffer?o.size:0u;
        if((o.kind==KTexture||(o.kind==KSurface&&!o.parent))&&o.image<image_allocations_.size())r.payload_bytes=image_allocations_[o.image].size;
        result.objects.push_back(r);
    }
    // Development: the creations that failed so far (a texture that failed is drawn black).
    if(!errors.empty()){std::map<std::string,std::uint32_t> counts;for(const auto& e:errors)++counts[e];
        std::string out;for(const auto& [e,n]:counts)out+=" ["+e+"] x"+std::to_string(n);
        std::fprintf(stderr,"[switch_d3d9] errors:%s\n",out.c_str());}
    return result;
}
#endif
bool SwitchD3D9Device::try_draw_surface_batch(const PcSurfaceBatch& batch){
    if(requires_native_renderer())return false;
    // No GPU state or commands may change before every guard and allocation has
    // succeeded. A false result leaves the complete original sequence to caller.
    if(!g_surface_batches_native.load(std::memory_order_relaxed)||!cmd_||surface_failed_||ui_layer_||
       colour_target_!=BackBuffer||depth_target_!=DepthBuffer||queries_begun_||diag_mode||g_pc_spec_disabled||g_gpu_phases||
       render[d3d9::RS_FILLMODE]!=3u||render[d3d9::RS_SHADEMODE]!=2u||render[d3d9::RS_STENCILENABLE]||transparency_mode()!=0u)return false;
    if(!gameplay_diag::surface_batch_diagnostics_allowed())return false;
    if(vertex_shader!=batch.vertex_shader||pixel_shader!=batch.pixel_shader||declaration!=batch.declaration||indices!=batch.index_buffer)return false;
    auto* vs=object(batch.vertex_shader);auto* ps=object(batch.pixel_shader);auto* decl=object(batch.declaration);auto* ib=object(batch.index_buffer);
    if(!vs||vs->kind!=KVs||!ps||ps->kind!=KPs||!decl||decl->kind!=KDecl||!ib||ib->kind!=KBuffer)return false;
    if(!materialize_geometry(*ib)||!ib->cpu)return false;
    if(!pc_surface_batch_family_supported(vs->program,ps->program,decl->elements))return false;
    bool indices_valid{};
    if(g_surface_index_cache.load(std::memory_order_relaxed)){
        const auto hits=surface_index_cache_.stats().hits,checks=surface_index_cache_.stats().full_checks;
        // This device has no adoption/handle replacement path; reset/shutdown
        // clears the per-device proof cache before any storage can be reused.
        indices_valid=surface_index_cache_.validate(batch,ib->cpu,ib->size,1u,!ib->buffer_locked&&ib->references!=0u);
        const auto hit_delta=surface_index_cache_.stats().hits-hits,check_delta=surface_index_cache_.stats().full_checks-checks;
        if(hit_delta)g_surface_index_cache_hits.fetch_add(hit_delta,std::memory_order_relaxed);
        if(check_delta)g_surface_index_cache_checks.fetch_add(check_delta,std::memory_order_relaxed);
    }else indices_valid=switch_surface_indices_match(batch,ib->cpu,ib->size);
    if(!indices_valid)return false;
    const auto& last=batch.records[batch.record_count-1u];
    const unsigned last_frames[]{last.frame0,last.frame1};
    for(unsigned stream=0;stream<2u;++stream){const auto frame=last_frames[stream];
        if(streams[stream].buffer!=batch.vertex_buffers[frame]||streams[stream].offset!=batch.vertex_offsets[frame]||streams[stream].stride!=batch.stride)return false;
    }
    if(textures[0]!=batch.textures[last.material]||sampler[0]!=batch.samplers[last.material]||
       std::memcmp(vs_constants[7].data(),last.blend.data(),16u)||
       std::memcmp(vs_constants[37].data(),last.light_direction.data(),16u)||
       std::memcmp(vs_constants[64].data(),last.wvp.data(),64u))return false;
    std::array<SwitchSurfaceBatch::Buffer,4> frames{};
    for(unsigned i=0;i<frames.size();++i){
        auto* buffer=object(batch.vertex_buffers[i]);
        if(!buffer||buffer->kind!=KBuffer||!buffer->references||batch.vertex_offsets[i]%4u||
           std::uint64_t(batch.vertex_offsets[i])+batch.vertex_bytes>buffer->size)return false;
        if(!materialize_geometry(*buffer))return false;
        frames[i]={buffer->gpu+batch.vertex_offsets[i],batch.vertex_bytes};
    }
    std::array<SwitchSamplerKey,2> keys{};
    std::array<std::uint32_t,2> images{};
    unsigned new_samplers=0;
    for(unsigned i=0;i<2u;++i){
        if(!make_archive_texture_resident(batch.textures[i]))return false;
        auto* texture=object(batch.textures[i]);
        if(!texture||texture->kind!=KTexture||!texture->references||texture->cube||!texture->image||texture->image>=images_.size())return false;
        images[i]=texture->image;keys[i]=switch_sampler_key(batch.samplers[i]);
        if(std::find(samplers_.begin(),samplers_.end(),keys[i])==samplers_.end()&&(i==0u||keys[i]!=keys[0]))++new_samplers;
    }
    if(samplers_.size()+new_samplers>MaxSamplers)return false;
    SwitchSurfaceBatch::Upload upload;
    try{
        std::string error;
        if(!surface_batch_.initialize(device_,"romfs:/shaders/pc_surface_batch_vsh.dksh","romfs:/shaders/pc_surface_batch_fsh.dksh",error,"romfs:/shaders/pc_surface_batch_nd_fsh.dksh")){
            surface_failed_=true;std::printf("[surface batch] unavailable: %s; original draws retained\n",error.c_str());return false;
        }
        surface_refs_[slot_].reserve(surface_refs_[slot_].size()+6u);
        if(!surface_batch_.upload(batch.encoded_indices,batch.index_count,batch.records,batch.record_count,upload))return false;
    }catch(const std::bad_alloc&){return false;}
    if constexpr(gameplay_diag::Built)if(!gameplay_diag::replay_depth)
        for(unsigned i=0;i<batch.record_count;++i){const gameplay_diag::DrawScope draw(batch.ranges[i].primitives);if(!draw)return false;}
    // The ring allocation is now owned and every later operation is infallible.
    // Keep every source/descriptor object until this frame slot's fence passes.
    auto keep=[&](std::uint32_t handle){auto& refs=surface_refs_[slot_];
        if(std::find(refs.begin(),refs.end(),handle)==refs.end()){refs.push_back(handle);add_ref(handle);}};
    for(auto h:batch.vertex_buffers)keep(h);
    for(auto h:batch.textures)keep(h);
    half_close();scene_class_mark();DeviceDrawScope profile;
    // The logical mirror already equals the final original draw. Its shared
    // constants/alpha/fog/render states are the collector's compatibility key.
    // Custom material descriptors never overwrite logical texture/sampler 1.
    // C7/C37/WVP come from immutable records. Do not prepare their legacy
    // upload span or any dead PS interpreter/sampling block for this shader.
    // Keep the dirty span pending for the next ordinary programmable draw.
    for(auto reg:SurfaceSharedVertexRegisters)push_ubo(UboVsConst,0x1100,reg*16u,16u,vs_constants[reg].data());
    push_ps_fixed();apply_render_states();
    const auto constants=dkMemBlockGetGpuAddr(uniforms_);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Vertex,0u,constants+UboVsConst,0x1100u);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Vertex,2u,constants+UboVsFix,0x100u);
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,2u,constants+UboPsFixed,0x100u);
    const std::array<DkResHandle,2> textures{dkMakeTextureHandle(images[0],sampler_lookup(keys[0])),
                                         dkMakeTextureHandle(images[1],sampler_lookup(keys[1]))};
    const bool tested=g_pc_pixel_alpha_early?
        ffp_alpha_test_can_reject(render[d3d9::RS_ALPHATESTENABLE]!=0u,render[d3d9::RS_ALPHAFUNC],render[d3d9::RS_ALPHAREF]):
        render[d3d9::RS_ALPHATESTENABLE]!=0u&&render[d3d9::RS_ALPHAFUNC]!=8u;
    flush_descriptors();surface_batch_.record(cmd_,upload,frames,textures,!tested);
    census::note(census::SurfaceBatch);
    invalidate_bound();++draws;++dip.drawn;++surface_batches_;surface_draws_+=batch.record_count;surface_indices_+=batch.index_count;
    g_surface_batches_native_runs.fetch_add(1,std::memory_order_relaxed);
    return true;
}
std::uint32_t SwitchD3D9Device::draw_indexed_primitive(std::uint32_t type,std::int32_t base,std::uint32_t min,std::uint32_t vertices,std::uint32_t start,std::uint32_t count){
    census::note(census::DrawIndexed);
    if(requires_native_renderer())return 1u;
    const outrun::platform::gameplay_diag::DrawScope diagnostic_draw(count);if(!diagnostic_draw){return 0u;}
    diagnostic_draw_bindings();
    std::uint32_t wire_result=0;
    if(outrun::platform::diagnostic_wire_draw(*this,colour_target_==BackBuffer&&vertex_shader!=0&&type>=4u,
        [&]{wire_result=draw_indexed_primitive(type,base,min,vertices,start,count);}))return wire_result;


    if(!cmd_)return 1;
    half_close();
    scene_class_mark();
    DeviceDrawScope prof;
    auto* decl=object(declaration);auto* vs=object(vertex_shader);auto* ps=object(pixel_shader);auto* ib=object(indices);
    ++dip.calls;
    if(!decl){++dip.no_decl;return 1;}
    if(!vs||vs->kind!=KVs){++dip.no_vs;return 1;}
    if(!ib){++dip.no_ib;return 1;}
    // Console diagnostic 5..6: only the opaque alpha-tested draws (ALPHAREF 0x80), painted red.
    if(diag_mode>=5u&&!(render[d3d9::RS_ALPHATESTENABLE]&&(render[d3d9::RS_ALPHAREF]&0xffu)==0x80u))return 0;
    if(!make_bound_archive_textures_resident())return 1;
    if(has_immutable_buffers_){
        if(!materialize_geometry(*ib))return 1;
        for(std::size_t slot=0;slot<4u;++slot)
            if(auto* buffer=object(streams[slot].buffer);buffer&&!materialize_geometry(*buffer))return 1;
    }
    if(!ps||ps->kind!=KPs)++dip.ffp_ps;
    if(render[d3d9::RS_ALPHATESTENABLE]){auto* t=object(textures[0]);if(!t||t->kind!=KTexture||!t->image)++dip.alpha_no_image;
        else if(render[d3d9::RS_ALPHAFUNC]!=8u&&t->min_alpha>=(render[d3d9::RS_ALPHAREF]&0xffu))++alpha_opaque_tex_draws_;}
    if(diag_mode!=0u){   // CPU check of the first vertex of the draw (console diagnostic modes only: it costs a CPU vertex shader run per draw).
        pc_shader::VsState s;std::array<pc_shader::V4,256> cst;
        for(unsigned k=0;k<256;++k)cst[k]={vs_constants[k][0],vs_constants[k][1],vs_constants[k][2],vs_constants[k][3]};
        s.C=cst.data();for(auto& v:s.V)v={0,0,0,1};
        bool ok=std::size_t(start)*2u+2u<=ib->size;
        std::uint16_t index=0;if(ok)std::memcpy(&index,ib->cpu+std::size_t(start)*2u,2);
        for(const auto& e:decl->elements){
            if(!ok||e.stream==platform::PcDeclEndStream)break;
            auto* b=e.stream<4?object(streams[e.stream].buffer):nullptr;if(!b||!b->cpu){ok=false;break;}
            const std::size_t at=std::size_t(streams[e.stream].offset)+std::size_t(std::int64_t(base)+index)*streams[e.stream].stride+e.offset;
            if(at+16u>b->size&&e.type<=3){ok=false;break;}
            pc_shader::V4 v{0,0,0,1};float f[4]{0,0,0,1};
            if(e.type<=3){std::memcpy(f,b->cpu+at,4u*(e.type+1u));v={f[0],f[1],f[2],e.type==3?f[3]:1.f};}
            for(const auto& in:vs->program.inputs)if(in.usage==e.usage&&in.usage_index==e.usage_index&&in.reg<16)s.V[in.reg]=v;
        }
        if(!ok)++dip.cpu_unread;
        else{
            platform::pc_shader_run_vs(vs->program,s);
            const auto& p=s.oPos;
            if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||!std::isfinite(p.w))++dip.cpu_bad;
            else if(!(p.w>0.f))++dip.cpu_behind;
            else if(std::fabs(p.x)<=p.w*1.2f&&std::fabs(p.y)<=p.w*1.2f&&p.z>=0.f&&p.z<=p.w)++dip.cpu_on;
            else ++dip.cpu_off;
        }
    }
    const auto u=dkMemBlockGetGpuAddr(uniforms_);
    // Vertex input: declaration elements -> v registers declared by the shader.
    std::array<DkVtxBufferState,4> bufs{};
    if(!g_pc_state_cache)invalidate_bound();
    if(vs->attr_decl!=declaration||!g_pc_state_cache){   // declaration elements -> the shader's inputs, once per (shader, declaration)
    std::array<DkVtxAttribState,16> attribs{};
    for(auto& a:attribs){a={};a.isFixed=1;a.size=DkVtxAttribSize_4x32;a.type=DkVtxAttribType_Float;}
    std::uint32_t max_stream=0;
    for(const auto& e:decl->elements){
        if(e.stream==PcDeclEndStream)break;
        for(const auto& in:vs->program.inputs){
            if(in.usage!=e.usage||in.usage_index!=e.usage_index||in.reg>=16)continue;
            auto& a=attribs[in.reg];a={};a.bufferId=e.stream;a.offset=e.offset;
            switch(e.type){
            case 0:a.size=DkVtxAttribSize_1x32;a.type=DkVtxAttribType_Float;break;
            case 1:a.size=DkVtxAttribSize_2x32;a.type=DkVtxAttribType_Float;break;
            case 2:a.size=DkVtxAttribSize_3x32;a.type=DkVtxAttribType_Float;break;
            case 3:a.size=DkVtxAttribSize_4x32;a.type=DkVtxAttribType_Float;break;
            case 4:a.size=DkVtxAttribSize_4x8;a.type=DkVtxAttribType_Unorm;a.isBgra=1;break;
            default:a.size=DkVtxAttribSize_4x8;a.type=DkVtxAttribType_Uscaled;break;
            }
        }
        max_stream=std::max<std::uint32_t>(max_stream,e.stream+1u);
    }
    vs->attr=attribs;vs->attr_streams=max_stream;vs->attr_decl=declaration;
    }
    const auto& attribs=vs->attr;const std::uint32_t max_stream=vs->attr_streams;
    if(!bound_.vertex){bound_.vb.fill(~DkGpuAddr(0));bound_.buf_count=0;}
    for(std::uint32_t s=0;s<max_stream&&s<4;++s){
        bufs[s]={streams[s].stride,0};
        if(auto* b=object(streams[s].buffer)){
            const DkGpuAddr at=b->gpu+streams[s].offset;const std::uint32_t size=b->size-streams[s].offset;
            if(bound_.vb[s]==at&&bound_.vb_size[s]==size)++binds_skipped;
            else{dkCmdBufBindVtxBuffer(cmd_,s,at,size);bound_.vb[s]=at;bound_.vb_size[s]=size;}
        }
    }
    const std::uint32_t buf_count=std::max(1u,max_stream);
    if(bound_.vertex&&!std::memcmp(bound_.attribs.data(),attribs.data(),sizeof attribs))++binds_skipped;
    else{dkCmdBufBindVtxAttribState(cmd_,attribs.data(),16);std::memcpy(bound_.attribs.data(),attribs.data(),sizeof attribs);}
    if(bound_.vertex&&bound_.buf_count==buf_count&&!std::memcmp(bound_.bufs.data(),bufs.data(),sizeof(DkVtxBufferState)*buf_count))++binds_skipped;
    else{dkCmdBufBindVtxBufferState(cmd_,bufs.data(),buf_count);std::memcpy(bound_.bufs.data(),bufs.data(),sizeof bufs);bound_.buf_count=buf_count;}
    bound_.vertex=true;
    if(bound_.index&&bound_.ib==ib->gpu)++binds_skipped;
    else{dkCmdBufBindIdxBuffer(cmd_,DkIdxFormat_Uint16,ib->gpu);bound_.index=true;bound_.ib=ib->gpu;}
#if OR2_GAMEPLAY_DIAGNOSTICS
    const bool sky_alpha=bind_programmable(vs,ps,true);
#else
    bind_programmable(vs,ps);
#endif
    apply_render_states();
    const std::uint32_t indices_count=type==5?count+2:type==4?count*3:0;
    if(!indices_count)return 1;
    if(stencil_writes())stencil_box_join(nullptr);   // not a shadow volume: the stencil contents are unknown
    dkCmdBufDrawIndexed(cmd_,type==5?DkPrimitive_TriangleStrip:DkPrimitive_Triangles,indices_count,1,start,base,0);
#if OR2_GAMEPLAY_DIAGNOSTICS
    if(sky_alpha){++sky_alpha_draws_;++sky_alpha_total_;}
    if(world_early_selected_){++world_early_draws_;++world_early_total_;}
#endif
    ++draws;++dip.drawn;
#if !OR2_SWITCH_RELEASE
    note_dip_state(count);   // development: primitives per render-state combination (diagnostics())
#endif
    if(colour_target_!=BackBuffer){++offscreen_.draws;offscreen_.pixels+=std::uint64_t(frame_w_)*frame_h_;}
    return 0;
}
std::string SwitchD3D9Device::diagnostics()const{
#if OR2_SWITCH_RELEASE
    std::string out="errors:";   // a release build counts nothing
#else
    char t[600];
    std::snprintf(t,sizeof t,"diag_mode=%u dip calls=%u ffp_ps=%u up_ps=%u drawn=%u no_decl=%u no_vs=%u no_ib=%u alpha_no_image=%u cpu_first_vertex on=%u off=%u behind=%u bad=%u unread=%u "
        "shaders spec=%zu vs spec/uber=%u/%u ps spec/uber=%u/%u vs_const_bytes=%u push bytes=%u skipped=%u binds_skipped=%u errors:",
        diag_mode,dip.calls,dip.ffp_ps,dip.up_ps,dip.drawn,dip.no_decl,dip.no_vs,dip.no_ib,dip.alpha_no_image,dip.cpu_on,dip.cpu_off,dip.cpu_behind,dip.cpu_bad,dip.cpu_unread,
        spec_.size(),dip.spec_vs,dip.uber_vs,dip.spec_ps,dip.uber_ps,dip.const_bytes,dip.push_bytes,dip.push_skipped,binds_skipped);
    std::string out=t;
    out+=" states:"+dip_state_summary(12);
#endif
    std::map<std::string,std::uint32_t> counts;for(const auto& e:errors)++counts[e];
    for(const auto& [e,n]:counts){out+=" ["+e+"] x"+std::to_string(n);}
    return out;
}
void SwitchD3D9Device::push_ffp_stages(){
    const auto u=dkMemBlockGetGpuAddr(uniforms_);
    struct {std::int32_t op[4][4],arg[4][4],misc[4][4];float konst[4][4],tfactor[4];std::int32_t flags[4];} f{};
    for(unsigned st=0;st<4;++st){
        const auto& t=stage[st];
        f.op[st][0]=std::int32_t(t[1]);f.op[st][1]=std::int32_t(t[2]);f.op[st][2]=std::int32_t(t[3]);f.op[st][3]=std::int32_t(t[4]);
        f.arg[st][0]=std::int32_t(t[5]);f.arg[st][1]=std::int32_t(t[6]);f.arg[st][2]=std::int32_t(t[26]);f.arg[st][3]=std::int32_t(t[27]);
        auto* tx=object(textures[st]);
        f.misc[st][0]=std::int32_t(t[28]);f.misc[st][1]=std::int32_t(t[11]&7u);f.misc[st][2]=tx&&tx->kind==KTexture&&!tx->cube?1:0;f.misc[st][3]=tx&&tx->kind==KTexture&&tx->cube?1:0;
        const auto k=t[32];f.konst[st][0]=((k>>16)&255)/255.f;f.konst[st][1]=((k>>8)&255)/255.f;f.konst[st][2]=(k&255)/255.f;f.konst[st][3]=(k>>24)/255.f;
    }
    const auto tf=render[d3d9::RS_TEXTUREFACTOR];
    f.tfactor[0]=((tf>>16)&255)/255.f;f.tfactor[1]=((tf>>8)&255)/255.f;f.tfactor[2]=(tf&255)/255.f;f.tfactor[3]=(tf>>24)/255.f;
    f.flags[0]=render[d3d9::RS_SPECULARENABLE]?1:0;
    push_ubo(UboPsProgram,0x200,0,sizeof(f),&f);
    if(bound_.ps_program_ubo){++binds_skipped;return;}   // slot 1 only ever holds this buffer
    dkCmdBufBindUniformBuffer(cmd_,DkStage_Fragment,1,u+UboPsProgram,0x200);bound_.ps_program_ubo=true;
}
// Shaders, their programs and constants, the pixel stage textures.
// dkCmdBufPushConstants into the device uniform block, skipped when the
// bytes equal what the earlier pushes left there (ubo_shadow_ follows the
// block in command order; it starts zeroed like the block).
void SwitchD3D9Device::push_ubo(std::uint32_t at,std::uint32_t range,std::uint32_t off,std::uint32_t size,const void* data){
    if(at+off+size<=ubo_shadow_.size()&&!std::memcmp(ubo_shadow_.data()+at+off,data,size)){dip.push_skipped+=size;return;}
    // At most 512 bytes per push: one inline constant-buffer update of a larger
    // size (the 4 KB vertex constants of a first frame) overruns Ryujinx's update
    // buffer ("ConstantBufferUpdater: Destination is too short"); the console
    // takes either.
    for(std::uint32_t done=0;done<size;){
        const std::uint32_t n=std::min<std::uint32_t>(size-done,512u);
        dkCmdBufPushConstants(cmd_,dkMemBlockGetGpuAddr(uniforms_)+at,range,off+done,n,static_cast<const std::uint8_t*>(data)+done);
        done+=n;
    }
    if(at+off+size<=ubo_shadow_.size())std::memcpy(ubo_shadow_.data()+at+off,data,size);
    dip.push_bytes+=size;
}
std::int32_t SwitchD3D9Device::find_spec(std::uint32_t kind,const std::vector<std::uint32_t>& blobs){
    if(g_pc_spec_disabled)return -1;
    for(std::size_t i=0;i<spec_.size();++i)if(spec_[i].kind==kind&&spec_[i].blobs==blobs)return std::int32_t(i);
    // Reported once per created shader: add the line to tools/pc_spec_programs.txt.
    std::string line=std::string("uber fallback ")+(kind==0u?"vs":kind==1u?"ps11":"ps14");
    for(auto b:blobs)line+=" "+std::to_string(b);
    errors.push_back(line);
    return -1;
}
#if OR2_GAMEPLAY_DIAGNOSTICS
bool SwitchD3D9Device::bind_programmable(Object* vs,Object* ps,bool sky_alpha_allowed){
#else
void SwitchD3D9Device::bind_programmable(Object* vs,Object* ps){
#endif
    const auto u=dkMemBlockGetGpuAddr(uniforms_);
#if OR2_GAMEPLAY_DIAGNOSTICS
    bool sampled_sky=false;
    world_early_selected_=false;
#endif
    if(ps&&ps->kind!=KPs)ps=nullptr;
    // SetPixelShader(NULL): the fixed-function texture stage cascade (an
    // empty ps14 program would output black with alpha 0 and fail the
    // alpha test of every opaque material).
    // Specialised shaders unless a console diagnostic mode needs the uber ones.
    const bool spec_vs=vs->spec>=0&&diag_mode==0u,spec_ps=ps&&ps->spec>=0&&diag_mode==0u;
    const bool stencil_only=!ps&&(render[d3d9::RS_COLORWRITEENABLE]&15u)==0u&&
        (!render[d3d9::RS_ALPHATESTENABLE]||render[d3d9::RS_ALPHAFUNC]==8u);
    const PixelUniformSlot* pixel_usage_source=nullptr;
    std::uint16_t reads=AllReads;bool ffp_stages_live=true;   // inputs of the pixel shader: the vertex variant writes only those
    const DkShader* shaders[2]{spec_vs?&spec_[std::size_t(vs->spec)].shader:&vs_,
        stencil_only?&stencil_fs_:!ps?ffp_vsin_shader(reads,&ffp_stages_live):spec_ps?spec_pixel_shader(spec_[std::size_t(ps->spec)],&reads,g_pixel_uniform_usage&&g_pc_dead_uniforms?&pixel_usage_source:nullptr):ps->program.version==0xffff0101u?&ps11_:&ps14_};
    const auto* original_pixel=shaders[1];
    if(stencil_only)reads=0;
    if(colour_target_==BackBuffer&&fb_ms_==DkMsMode_1x&&render[d3d9::RS_ALPHATESTENABLE]!=0u&&render[d3d9::RS_ALPHAFUNC]!=8u&&
       !(render[d3d9::RS_ALPHAFUNC]==7u&&render[d3d9::RS_ALPHAREF]==0u))++ss_single_;   // 1x: the original shader
    if(alpha_samples()){
        if(transparency_mode()==1u){
            shaders[1]=!ps?&ffp_vsin_fs_ss_:ps->program.version==0xffff0101u?&ps11_ss_:&ps14_ss_;++dip.alpha_ss;ss_scene_ms_=std::max(ss_scene_ms_,fb_ms_);
            reads=AllReads;}
    }
#if OR2_GAMEPLAY_DIAGNOSTICS
    if(sky_alpha_allowed&&g_pc_sky_alpha_only&&sky_alpha_ready_&&spec_vs&&spec_ps&&pc_sky_alpha_programs_supported(vs->program,ps->program)){
        const auto* image=object(textures[0]);
        PcSkyAlphaState state;
        state.colour_write=render[d3d9::RS_COLORWRITEENABLE];
        state.fog_mode=render[d3d9::RS_FOGENABLE]?(render[d3d9::RS_FOGTABLEMODE]?render[d3d9::RS_FOGTABLEMODE]:4u):0u;
        state.fill_mode=render[d3d9::RS_FILLMODE];state.shade_mode=render[d3d9::RS_SHADEMODE];
        state.source_blend=render[d3d9::RS_SRCBLEND];state.destination_blend=render[d3d9::RS_DESTBLEND];state.blend_operation=render[d3d9::RS_BLENDOP];
        state.main_target=colour_target_==BackBuffer&&depth_target_==DepthBuffer&&!ui_layer_;
        state.single_sample=fb_ms_==DkMsMode_1x;state.texture_2d=image&&image->kind==KTexture&&!image->cube&&image->references&&image->image&&image->image<images_.size();
        state.query_active=queries_begun_!=0;state.stencil=render[d3d9::RS_STENCILENABLE]!=0;
        state.diagnostic=diag_mode!=0u||g_pc_spec_disabled||gameplay_diag::wireframe_applied.load(std::memory_order_relaxed)!=0u;
        state.per_sample=alpha_samples();state.separate_alpha=render[d3d9::RS_SEPARATEALPHABLENDENABLE]!=0u;
        if(pc_sky_alpha_only_eligible(vs->program,ps->program,state)){
            shaders[1]=&sky_alpha_fs_; // Keep the original VS/read mask, sampling and alpha test.
            sampled_sky=true;
        }
    }
#endif
    if(spec_vs)shaders[0]=spec_vertex_shader(spec_[std::size_t(vs->spec)],reads);
#if OR2_GAMEPLAY_DIAGNOSTICS
    // Only the exact already-selected fragment receives its expression-identical
    // companion. Keep the original VS, input read mask, draw and logical state.
    if(g_pc_world_early&&sky_alpha_allowed){
        PcWorldEarlyState state;
        const auto mode=gameplay_diag::mode.load(std::memory_order_relaxed);
        state.gameplay=mode==16u||mode==18u;state.indexed=true;
        state.depth_enable=render[d3d9::RS_ZENABLE];state.depth_write=render[d3d9::RS_ZWRITEENABLE];
        state.stencil_enable=render[d3d9::RS_STENCILENABLE];state.fill_mode=render[d3d9::RS_FILLMODE];
        state.shade_mode=render[d3d9::RS_SHADEMODE];state.colour_mask=render[d3d9::RS_COLORWRITEENABLE];
        state.main_target=colour_target_==BackBuffer&&depth_target_==DepthBuffer&&!ui_layer_;
        state.single_sample=fb_ms_==DkMsMode_1x;state.query_active=queries_begun_!=0;
        state.per_sample=alpha_samples();state.diagnostic=diag_mode!=0u||g_pc_spec_disabled||g_gpu_phases||
            gameplay_diag::wireframe_applied.load(std::memory_order_relaxed)!=0u;
        if(spec_vs&&spec_ps&&pc_world_readonly_early_eligible(ps->program,state)){
            if(!world_early_.attempted()){
                auto& original=spec_[std::size_t(ps->spec)];const auto* variant=original.variant(0x8017u);
                const std::array<const DkShader*,2> sources{&original.shader,variant?&variant->shader:nullptr};
                const std::array<const char*,2> paths{"romfs:/shaders/pc_world_early_generic_fsh.dksh","romfs:/shaders/pc_world_early_8017_fsh.dksh"};
                std::string error;
                if(!world_early_.initialize(device_,sources,paths,error))std::printf("[world early] unavailable: %s; original fragments retained\n",error.c_str());
            }
            const auto* selected=world_early_.select(shaders[1]);world_early_selected_=selected!=shaders[1];shaders[1]=selected;
        }
        if(!world_early_selected_)++world_early_rejected_;
    }
#endif
    if(spec_vs)++dip.spec_vs;else ++dip.uber_vs;
    if(ps){if(spec_ps)++dip.spec_ps;else ++dip.uber_ps;}
    const bool pixel_usage_shader_changed=g_pixel_uniform_usage&&(!bound_.shaders||bound_.shader[1]!=shaders[1]);
    if(bound_.shaders&&bound_.shader[0]==shaders[0]&&bound_.shader[1]==shaders[1])++binds_skipped;
    else{dkCmdBufBindShaders(cmd_,DkStageFlag_GraphicsMask,shaders,2);bound_.shaders=true;bound_.shader[0]=shaders[0];bound_.shader[1]=shaders[1];}
    // Specialized vertex programs call their linked fragments directly and
    // never read the interpreter header. Keep header preparation on every uber
    // path, including diagnostics, so switching back cannot use stale IDs.
    if(!g_pc_dead_uniforms||!spec_vs){float prog[20]{};for(int k=0;k<16;++k)prog[k]=-1.f;for(std::size_t k=0;k<vs->program.blobs.size()&&k<16;++k)prog[k]=float(vs->program.blobs[k]);
        prog[16]=std::int32_t(vs->program.blobs.size());
        push_ubo(UboVsConst,0x1100,UboVsProgram,sizeof(prog),prog);}   // same buffer as the binding (u, 0x1100)
    else ++dead_vertex_headers_;
    // Only the registers set since the last push: push constants update the
    // buffer in command order, so the rest already holds the current values
    // (it was cleared with vs_constants at initialisation).
    if(vs_dirty_hi>vs_dirty_lo){
        const std::uint32_t bytes=(vs_dirty_hi-vs_dirty_lo)*16u;
        push_ubo(UboVsConst,0x1100,vs_dirty_lo*16u,bytes,vs_constants[vs_dirty_lo].data());
        dip.const_bytes+=bytes;vs_dirty_lo=256u;vs_dirty_hi=0u;
    }
    if(stencil_only){pixel_bound_={};}
    else if(ps){
        const bool interpreter_header=!g_pc_dead_uniforms||!spec_ps||shaders[1]==&ps11_ss_||shaders[1]==&ps14_ss_;
        // Per-sample fallback can need fresh interpreter IDs without a D3D9
        // state-generation change. It is part of this binding's cache key.
        if(g_pc_state_cache&&bound_.textures&&pixel_bound_.ps==pixel_shader&&pixel_shader&&pixel_bound_.gen==pixel_gen_&&pixel_bound_.diag==diag_mode&&pixel_bound_.interpreter_header==interpreter_header&&pixel_bound_.usage_trial==g_pixel_uniform_usage&&!pixel_usage_shader_changed)++binds_skipped;
        else{const auto usage=g_pixel_uniform_usage&&g_pc_dead_uniforms&&shaders[1]==original_pixel?pixel_uniform_usage(pixel_usage_source,code_,pixel_uniform_slots_):PixelUniformUsage{};
            if(g_pixel_uniform_usage)push_pixel_program_used(ps,interpreter_header,usage);else push_pixel_program(ps,interpreter_header);pixel_bound_={pixel_shader,pixel_gen_,diag_mode,interpreter_header,g_pixel_uniform_usage};}
    }else{
        pixel_bound_={};
        if(!g_pc_dead_uniforms||ffp_stages_live||shaders[1]==&ffp_vsin_fs_ss_)push_ffp_stages();else ++dead_ffp_stages_;
        push_ubo(UboPsConst,0x100,0,sizeof(float)*32,ps_constants.data());
        push_ps_fixed();
        bind_pixel_textures();
    }
#if OR2_GAMEPLAY_DIAGNOSTICS
    return sampled_sky;
#endif
}
// The caller has already selected the final pixel shader, including sample
// shading fallbacks. Specialized programs retain live sampling data but do
// not consume the interpreter's program/info header. Offsets stay unchanged.
void SwitchD3D9Device::push_pixel_program(Object* ps,bool interpreter_header){
    struct Tail{std::int32_t kind[8];float bump[8][4];float lum[2][4];};
    struct Program{std::int32_t program[16];std::int32_t info[4];Tail tail;};
    static_assert(offsetof(Program,tail)==80u&&sizeof(Program)==272u);
    auto sampling=[&]{Tail p{};
        for(unsigned s=0;s<8;++s){
            auto* t=object(textures[s]);p.kind[s]=t&&t->kind==KTexture&&t->cube?1:0;
            for(unsigned k=0;k<4;++k)p.bump[s][k]=d3d9::f(stage[s][7+k]);
        }
        for(unsigned s=0;s<4;++s){p.lum[s>>1][(s&1)*2]=d3d9::f(stage[s][22]);p.lum[s>>1][(s&1)*2+1]=d3d9::f(stage[s][23]);}
        return p;
    };
    if(interpreter_header){Program p{};
        for(int k=0;k<16;++k)p.program[k]=-1;
        for(std::size_t k=0;k<ps->program.blobs.size();++k)p.program[k]=std::int32_t(ps->program.blobs[k]);
        p.info[0]=std::int32_t(ps->program.blobs.size());p.tail=sampling();
        push_ubo(UboPsProgram,0x200,0,sizeof(p),&p);
    }else{const auto p=sampling();push_ubo(UboPsProgram,0x200,offsetof(Program,tail),sizeof(p),&p);++dead_pixel_headers_;}
    push_ubo(UboPsConst,0x100,0,sizeof(float)*32,ps_constants.data());
    push_ps_fixed();
    bind_pixel_textures();
}
// Qualified modules read no program tail and either no PC or only PC7.
// All unknown descriptors and other domains take the unchanged ordinary method.
#if defined(_MSC_VER)
__declspec(noinline)
#else
__attribute__((noinline))
#endif
void SwitchD3D9Device::push_pixel_program_used(Object* ps,bool interpreter_header,const PixelUniformUsage& usage){
    if(interpreter_header||!g_pc_dead_uniforms||!usage.known||usage.tail||(usage.constants!=0u&&usage.constants!=128u)){
        ++pixel_uniform_stats.full_refreshes;push_pixel_program(ps,interpreter_header);return;
    }
    ++pixel_uniform_stats.used_refreshes;++dead_pixel_headers_;
    if(usage.constants==128u){++pixel_uniform_stats.used_pc7_refreshes;
        push_ubo(UboPsConst,0x100,7u*16u,16u,ps_constants[7].data());}
    push_ps_fixed();
    bind_pixel_textures();
}
// Textures: 2D bindings 0..5, cube bindings 6..11.
void SwitchD3D9Device::bind_pixel_textures(){
    std::array<DkResHandle,12> h{};
    for(unsigned s=0;s<6;++s){
        auto* t=object(textures[s]);const auto smp=sampler_index(s);
        if(t&&t->kind!=KTexture)t=nullptr;
        h[s]=dkMakeTextureHandle(t&&!t->cube?t->image:dummy2d_,smp);h[6+s]=dkMakeTextureHandle(t&&t->cube?t->image:dummycube_,smp);
    }
    flush_descriptors();
    if(bound_.textures&&bound_.texture==h){++binds_skipped;return;}
    dkCmdBufBindTextures(cmd_,DkStage_Fragment,0,h.data(),12);bound_.textures=true;bound_.texture=h;
}
void SwitchD3D9Device::flush_descriptors(){
    if(!cmd_||!descriptors_dirty_)return;
    dkCmdBufBarrier(cmd_,DkBarrier_None,DkInvalidateFlags_Image|DkInvalidateFlags_Descriptors|DkInvalidateFlags_L2Cache);
    descriptors_dirty_=false;
}
}
#endif
