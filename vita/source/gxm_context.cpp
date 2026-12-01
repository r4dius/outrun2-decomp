#include "vita_root.hpp"   // R18s
#include "gxm_context.hpp"
#include "gl_display.hpp"
#include <vitashark.h>
#include <psp2/display.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>
namespace outrun::vita_runtime::gxm {
namespace {
constexpr unsigned DisplayBuffers=3,FramesInFlight=DisplayBuffers;
constexpr unsigned DisplayStride=(ScreenWidth+63u)&~63u;
constexpr std::size_t RingSize=3u*1024u*1024u;   // transient data per frame in flight
constexpr unsigned ScenesPerTarget=8;            // scenes a render target takes per frame
// The game's newlib heap is reserved at start (main.cpp); the main-memory pool takes what is left
// but this margin (thread stacks, system modules), as vitaGL did.
constexpr std::size_t RamMargin=8u*1024u*1024u,VramMargin=1u*1024u*1024u;
const std::string& cache_dir(){static const std::string d=std::string(vita_root())+"/cache/gxm_cache";return d;}   // R18t: cache/

struct Pool {SceClibMspace space{};std::uint8_t* base{};std::size_t size{};std::size_t used{};
    bool owns(const void* p)const{auto* b=static_cast<const std::uint8_t*>(p);return b>=base&&b<base+size;}};
Pool g_vram,g_ram;
SceGxmContext* g_context{};
SceGxmShaderPatcher* g_patcher{};
void* g_context_host{};
// Frames: the display buffers, the ring segment and deferred frees of each frame in flight.
Surface g_display[DisplayBuffers];
unsigned g_front=0,g_back=1;
std::uint32_t g_frame=0;
std::uint8_t* g_ring{};std::size_t g_ring_offset{};
std::uint32_t g_frame_fence[FramesInFlight]{};
std::vector<void*> g_releases[FramesInFlight];
// Scene completion fence (notification region slot 0).
SceGxmNotification g_fence{};
std::uint32_t g_fence_next=1;
DiagnosticCounters g_diagnostic;
Surface* g_bound{};
// Render targets by size: ScenesPerTarget scenes each per frame, more targets when needed.
struct Targets {std::vector<SceGxmRenderTarget*> list;unsigned used{};};
std::map<std::uint32_t,Targets> g_targets;
volatile unsigned g_vblanks=2;
std::uint32_t* g_visibility{};unsigned g_query_active=~0u;

struct DisplayData {void* address;};
void display_callback(const void* data){
    const auto* d=static_cast<const DisplayData*>(data);
    SceDisplayFrameBuf fb{};fb.size=sizeof fb;fb.base=d->address;fb.pitch=DisplayStride;
    fb.pixelformat=SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;fb.width=ScreenWidth;fb.height=ScreenHeight;
    sceDisplaySetFrameBuf(&fb,SCE_DISPLAY_SETBUF_NEXTFRAME);
    sceDisplayWaitVblankStartMulti(g_vblanks);
}
// Host memory of the shader compiler and patcher: a cached block of its own (the game's newlib
// heap fills up with the game data; cached, so compiling stays fast).
SceClibMspace g_host{};std::uint8_t* g_host_base{};std::size_t g_host_size{};
void* host_alloc(std::size_t size){void* p=g_host?sceClibMspaceMalloc(g_host,size):nullptr;return p?p:std::malloc(size);}
void host_free(void* p){
    auto* b=static_cast<std::uint8_t*>(p);
    if(b>=g_host_base&&b<g_host_base+g_host_size)sceClibMspaceFree(g_host,p);else std::free(p);
}
void* patcher_alloc(void*,unsigned size){return host_alloc(size);}
void patcher_free(void*,void* p){host_free(p);}
// A memory block mapped for the GPU (rings, pools).
void* mapped_block(const char* name,SceKernelMemBlockType type,std::size_t size,SceUID* uid=nullptr){
    const SceUID id=sceKernelAllocMemBlock(name,type,size,nullptr);if(id<0)return nullptr;
    void* base=nullptr;sceKernelGetMemBlockBase(id,&base);
    if(sceGxmMapMemory(base,size,SceGxmMemoryAttribFlags(SCE_GXM_MEMORY_ATTRIB_READ|SCE_GXM_MEMORY_ATTRIB_WRITE))<0){sceKernelFreeMemBlock(id);return nullptr;}
    if(uid)*uid=id;return base;
}
void* usse_block(std::size_t size,bool vertex,unsigned& offset){
    const SceUID id=sceKernelAllocMemBlock(vertex?"gxm vertex usse":"gxm fragment usse",SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE,size,nullptr);if(id<0)return nullptr;
    void* base=nullptr;sceKernelGetMemBlockBase(id,&base);
    if((vertex?sceGxmMapVertexUsseMemory(base,size,&offset):sceGxmMapFragmentUsseMemory(base,size,&offset))<0)return nullptr;
    return base;
}
bool make_pool(Pool& p,const char* name,SceKernelMemBlockType type,std::size_t size){
    p.base=static_cast<std::uint8_t*>(mapped_block(name,type,size));if(!p.base)return false;
    p.size=size;p.space=sceClibMspaceCreate(p.base,size);return p.space!=nullptr;
}
void* pool_alloc(Pool& p,std::size_t size,std::size_t align){
    if(!p.space)return nullptr;
    void* r=sceClibMspaceMemalign(p.space,align<16?16:align,size);
    if(r)p.used+=sceClibMspaceMallocUsableSize(r);
    return r;
}
std::uint64_t fnv(const std::string& s,bool fragment){
    std::uint64_t h=1469598103934665603ull^(fragment?0x46u:0x56u);
    for(unsigned char c:s){h^=c;h*=1099511628211ull;}
    return h;
}
void shark_log(const char* msg,shark_log_level level,int line){
    if(level==SHARK_LOG_ERROR){char t[220];std::snprintf(t,sizeof t,"shark error line %d: %s",line,msg);vita_trace(t);}
}
// The deferred frees and ring segment of the frame about to be recorded, once the GPU is done with them.
void start_frame(){
    const unsigned slot=g_frame%FramesInFlight;
    wait_fence(g_frame_fence[slot]);
    for(void* p:g_releases[slot])release(p);
    g_releases[slot].clear();
    g_ring_offset=0;
    if(g_vita_debug&&g_frame%300u==0u){std::string line="gxm scenes last frame:";
        for(auto& [k,t]:g_targets){char e[40];std::snprintf(e,sizeof e," %ux%u=%u",k>>16,k&0xffffu,t.used);line+=e;}
        vita_trace(line.c_str());}
    for(auto& [k,t]:g_targets)t.used=0;
}
}

bool initialize(std::string& error){
    static bool done=false;if(done)return true;
    vita_trace("gxm initialize");
    {SceKernelFreeMemorySizeInfo m{};m.size=sizeof m;sceKernelGetFreeMemorySize(&m);
     char t[96];std::snprintf(t,sizeof t,"free memory at start: main %uK video %uK phycont %uK",unsigned(m.size_user/1024),unsigned(m.size_cdram/1024),unsigned(m.size_phycont/1024));vita_trace(t);}
    constexpr std::size_t HostSize=4u*1024u*1024u;
    {const SceUID id=sceKernelAllocMemBlock("gxm host",SCE_KERNEL_MEMBLOCK_TYPE_USER_RW,HostSize,nullptr);void* base=nullptr;
     if(id>=0&&sceKernelGetMemBlockBase(id,&base)>=0){g_host=sceClibMspaceCreate(base,HostSize);g_host_base=static_cast<std::uint8_t*>(base);g_host_size=HostSize;}}
    shark_set_allocators(host_alloc,host_free);
    if(shark_init(nullptr)<0&&shark_init("ur0:data/external/libshacccg.suprx")<0){
        error="ur0:data/libshacccg.suprx is missing: extract it once with ShaRKBR33D (the shader compiler of the system)";return false;}
    shark_install_log_cb(shark_log);
    SceGxmInitializeParams init{};
    init.flags=0;init.displayQueueMaxPendingCount=DisplayBuffers-1;
    init.displayQueueCallback=display_callback;init.displayQueueCallbackDataSize=sizeof(DisplayData);
    init.parameterBufferSize=SCE_GXM_DEFAULT_PARAMETER_BUFFER_SIZE;
    if(int r=sceGxmInitialize(&init);r<0){char t[64];std::snprintf(t,sizeof t,"sceGxmInitialize failed (%08x)",unsigned(r));error=t;return false;}
    // The context and its rings. The vertex ring holds the per-draw vertex constants (96 vectors).
    constexpr std::size_t VdmRing=SCE_GXM_DEFAULT_VDM_RING_BUFFER_SIZE,VertexRing=4u*1024u*1024u,
        FragmentRing=2u*1024u*1024u,FragmentUsseRing=SCE_GXM_DEFAULT_FRAGMENT_USSE_RING_BUFFER_SIZE;
    SceGxmContextParams cp{};
    g_context_host=std::malloc(SCE_GXM_MINIMUM_CONTEXT_HOST_MEM_SIZE);
    cp.hostMem=g_context_host;cp.hostMemSize=SCE_GXM_MINIMUM_CONTEXT_HOST_MEM_SIZE;
    cp.vdmRingBufferMem=mapped_block("gxm vdm ring",SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE,VdmRing);cp.vdmRingBufferMemSize=VdmRing;
    cp.vertexRingBufferMem=mapped_block("gxm vertex ring",SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE,VertexRing);cp.vertexRingBufferMemSize=VertexRing;
    cp.fragmentRingBufferMem=mapped_block("gxm fragment ring",SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE,FragmentRing);cp.fragmentRingBufferMemSize=FragmentRing;
    unsigned usse_offset=0;
    cp.fragmentUsseRingBufferMem=usse_block(FragmentUsseRing,false,usse_offset);cp.fragmentUsseRingBufferMemSize=FragmentUsseRing;cp.fragmentUsseRingBufferOffset=usse_offset;
    if(!cp.vdmRingBufferMem||!cp.vertexRingBufferMem||!cp.fragmentRingBufferMem||!cp.fragmentUsseRingBufferMem){error="sceGxm ring buffers: out of memory";return false;}
    if(int r=sceGxmCreateContext(&cp,&g_context);r<0){char t[64];std::snprintf(t,sizeof t,"sceGxmCreateContext failed (%08x)",unsigned(r));error=t;return false;}
    // The shader patcher.
    constexpr std::size_t PatcherBuffer=2u*1024u*1024u,PatcherUsse=4u*1024u*1024u;
    SceGxmShaderPatcherParams pp{};
    pp.hostAllocCallback=patcher_alloc;pp.hostFreeCallback=patcher_free;
    pp.bufferMem=mapped_block("gxm patcher",SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE,PatcherBuffer);pp.bufferMemSize=PatcherBuffer;
    unsigned vo=0,fo=0;
    pp.vertexUsseMem=usse_block(PatcherUsse,true,vo);pp.vertexUsseMemSize=PatcherUsse;pp.vertexUsseOffset=vo;
    pp.fragmentUsseMem=usse_block(PatcherUsse,false,fo);pp.fragmentUsseMemSize=PatcherUsse;pp.fragmentUsseOffset=fo;
    if(!pp.bufferMem||!pp.vertexUsseMem||!pp.fragmentUsseMem){error="sceGxm shader patcher: out of memory";return false;}
    if(int r=sceGxmShaderPatcherCreate(&pp,&g_patcher);r<0){char t[64];std::snprintf(t,sizeof t,"sceGxmShaderPatcherCreate failed (%08x)",unsigned(r));error=t;return false;}
    // The frame rings, then the pools over the memory left.
    g_ring=static_cast<std::uint8_t*>(mapped_block("gxm frame ring",SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE,RingSize*FramesInFlight));
    if(!g_ring){error="sceGxm frame ring: out of memory";return false;}
    SceKernelFreeMemorySizeInfo info{};info.size=sizeof info;sceKernelGetFreeMemorySize(&info);
    const std::size_t vram=info.size_cdram>int(VramMargin)?(std::size_t(info.size_cdram)-VramMargin)&~std::size_t(256u*1024u-1u):0;
    const std::size_t ram=info.size_user>int(RamMargin)?(std::size_t(info.size_user)-RamMargin)&~std::size_t(1024u*1024u-1u):0;
    {char t[96];std::snprintf(t,sizeof t,"gxm pools: video %uK main %uK",unsigned(vram/1024u),unsigned(ram/1024u));vita_trace(t);}
    if(!vram||!make_pool(g_vram,"gxm video pool",SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,vram)){error="sceGxm video memory pool failed";return false;}
    // The main-memory pool is optional: on the console the game's heap leaves little main memory,
    // and every allocation falls back to the video pool.
    if(ram>=4u*1024u*1024u&&!make_pool(g_ram,"gxm main pool",SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE,ram))vita_trace("gxm main pool not created");
    // Display buffers (no depth: the screen gets the 2D composition only).
    for(unsigned i=0;i<DisplayBuffers;++i){
        auto& d=g_display[i];d.width=ScreenWidth;d.height=ScreenHeight;
        d.colour_data=allocate(std::size_t(DisplayStride)*ScreenHeight*4u,256u*1024u,true);
        if(!d.colour_data){error="sceGxm display buffers: out of memory";return false;}
        std::memset(d.colour_data,0,std::size_t(DisplayStride)*ScreenHeight*4u);
        sceGxmColorSurfaceInit(&d.colour,SCE_GXM_COLOR_FORMAT_A8B8G8R8,SCE_GXM_COLOR_SURFACE_LINEAR,SCE_GXM_COLOR_SURFACE_SCALE_NONE,
            SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT,ScreenWidth,ScreenHeight,DisplayStride,d.colour_data);
        sceGxmSyncObjectCreate(&d.sync);
    }
    // Occlusion queries: one counter per query and GPU core.
    g_visibility=static_cast<std::uint32_t*>(allocate(MaxQueries*4u*4u,16u,false));
    if(g_visibility){std::memset(g_visibility,0,MaxQueries*4u*4u);sceGxmSetVisibilityBuffer(g_context,g_visibility,MaxQueries*4u);}
    g_fence.address=sceGxmGetNotificationRegion();g_fence.value=0;*g_fence.address=0;
    sceIoMkdir(cache_dir().c_str(),0777);
    done=true;vita_trace("gxm ready");return true;
}
void memory_free(unsigned& ram_kb,unsigned& vram_kb){
    ram_kb=unsigned((g_ram.size-g_ram.used)/1024u);vram_kb=unsigned((g_vram.size-g_vram.used)/1024u);
}
SceGxmContext* context(){return g_context;}
SceGxmShaderPatcher* patcher(){return g_patcher;}

void* allocate(std::size_t size,std::size_t align,bool video){
    if(!size)size=16;
    void* r=pool_alloc(video?g_vram:g_ram,size,align);
    if(!r)r=pool_alloc(video?g_ram:g_vram,size,align);
    return r;
}
void release(void* p){
    if(!p)return;
    Pool* pool=g_vram.owns(p)?&g_vram:g_ram.owns(p)?&g_ram:nullptr;if(!pool)return;
    pool->used-=sceClibMspaceMallocUsableSize(p);sceClibMspaceFree(pool->space,p);
}
void release_later(void* p){if(p)g_releases[g_frame%FramesInFlight].push_back(p);}
void* temp(std::size_t size,std::size_t align){
    std::size_t at=(g_ring_offset+align-1)&~(align-1);
    if(at+size<=RingSize){g_ring_offset=at+size;return g_ring+std::size_t(g_frame%FramesInFlight)*RingSize+at;}
    // The ring is full this frame: a pool block freed with the frame.
    void* p=allocate(size,align,false);
    if(p)release_later(p);
    {static unsigned traced=0;if(traced<8){++traced;char t[80];std::snprintf(t,sizeof t,"gxm ring full: %u bytes from the pool",unsigned(size));vita_trace(t);}}
    return p;
}

bool program(const std::string& cg,bool fragment,Program& out,std::string& error){
    const auto hash=fnv(cg,fragment);
    char path[128];std::snprintf(path,sizeof path,"%s/%016llx.gxp",cache_dir().c_str(),(unsigned long long)hash);
    SceGxmProgram* gxp=nullptr;
    if(std::FILE* f=std::fopen(path,"rb")){
        std::fseek(f,0,SEEK_END);const long size=std::ftell(f);std::fseek(f,0,SEEK_SET);
        if(size>0){gxp=static_cast<SceGxmProgram*>(std::malloc(std::size_t(size)));
            if(std::fread(gxp,1,std::size_t(size),f)!=std::size_t(size)||sceGxmProgramCheck(gxp)<0){std::free(gxp);gxp=nullptr;}}
        std::fclose(f);
    }
    if(!gxp){
        std::uint32_t size=std::uint32_t(cg.size());   // in: the source length; out: the program size
        const SceGxmProgram* compiled=shark_compile_shader_extended(cg.c_str(),&size,fragment?SHARK_FRAGMENT_SHADER:SHARK_VERTEX_SHADER,SHARK_OPT_UNSAFE,SHARK_ENABLE,SHARK_DISABLE,SHARK_DISABLE);
        {static unsigned traced=0;if(traced<6&&g_host){++traced;SceClibMspaceStats st{};sceClibMspaceMallocStats(g_host,&st);
            char t[96];std::snprintf(t,sizeof t,"shader compile %s: host peak %uK now %uK",compiled?"ok":"failed",unsigned(st.peak_in_use/1024u),unsigned(st.current_in_use/1024u));vita_trace(t);}}
        if(!compiled){shark_clear_output();error=std::string(fragment?"fragment":"vertex")+" program did not compile:\n"+cg;return false;}
        gxp=static_cast<SceGxmProgram*>(std::malloc(size));std::memcpy(gxp,compiled,size);shark_clear_output();
        if(std::FILE* f=std::fopen(path,"wb")){std::fwrite(gxp,1,size,f);std::fclose(f);}
    }
    if(int r=sceGxmShaderPatcherRegisterProgram(g_patcher,gxp,&out.id);r<0){
        std::free(gxp);char t[64];std::snprintf(t,sizeof t,"sceGxmShaderPatcherRegisterProgram failed (%08x)",unsigned(r));error=t;return false;}
    out.gxp=gxp;return true;   // kept for the patcher (programs are never unregistered)
}
const SceGxmProgramParameter* parameter(const SceGxmProgram* gxp,const char* name){return sceGxmProgramFindParameterByName(gxp,name);}

bool make_surface(Surface& s,void* data,unsigned width,unsigned height,bool depth){
    s=Surface{};s.width=width;s.height=height;s.colour_data=data;
    if(sceGxmColorSurfaceInit(&s.colour,SCE_GXM_COLOR_FORMAT_A8B8G8R8,SCE_GXM_COLOR_SURFACE_LINEAR,SCE_GXM_COLOR_SURFACE_SCALE_NONE,
        SCE_GXM_OUTPUT_REGISTER_SIZE_32BIT,width,height,(width+7u)&~7u,data)<0)return false;
    if(depth){
        const unsigned w=(width+SCE_GXM_TILE_SIZEX-1u)&~(SCE_GXM_TILE_SIZEX-1u),h=(height+SCE_GXM_TILE_SIZEY-1u)&~(SCE_GXM_TILE_SIZEY-1u);
        s.depth_data=allocate(std::size_t(w)*h*4u,SCE_GXM_DEPTHSTENCIL_SURFACE_ALIGNMENT,true);
        s.stencil_data=allocate(std::size_t(w)*h,SCE_GXM_DEPTHSTENCIL_SURFACE_ALIGNMENT,true);
        if(!s.depth_data||!s.stencil_data){release(s.depth_data);release(s.stencil_data);s.depth_data=s.stencil_data=nullptr;return false;}
        std::memset(s.depth_data,0x80,std::size_t(w)*h*4u);std::memset(s.stencil_data,0,std::size_t(w)*h);
        sceGxmDepthStencilSurfaceInit(&s.depth,SCE_GXM_DEPTH_STENCIL_FORMAT_DF32M_S8,SCE_GXM_DEPTH_STENCIL_SURFACE_LINEAR,w,s.depth_data,s.stencil_data);
        // Kept across the scene breaks of a frame (render-target switches, query reads).
        sceGxmDepthStencilSurfaceSetForceLoadMode(&s.depth,SCE_GXM_DEPTH_STENCIL_FORCE_LOAD_ENABLED);
        sceGxmDepthStencilSurfaceSetForceStoreMode(&s.depth,SCE_GXM_DEPTH_STENCIL_FORCE_STORE_ENABLED);
        s.has_depth=true;
    }
    return true;
}
void free_surface(Surface& s){
    if(g_bound==&s)end_scene();
    release_later(s.depth_data);release_later(s.stencil_data);s.depth_data=s.stencil_data=nullptr;s.has_depth=false;
}
bool bind(Surface* s){
    if(g_bound==s)return false;
    if(g_bound)end_scene();
    auto& targets=g_targets[(s->width<<16)|s->height];
    const unsigned index=targets.used/ScenesPerTarget;++targets.used;
    if(index>=targets.list.size()){
        SceGxmRenderTargetParams p{};p.width=s->width;p.height=s->height;p.scenesPerFrame=ScenesPerTarget;
        p.multisampleMode=SCE_GXM_MULTISAMPLE_NONE;p.driverMemBlock=-1;
        SceGxmRenderTarget* rt=nullptr;
        if(int r=sceGxmCreateRenderTarget(&p,&rt);r<0){char t[80];std::snprintf(t,sizeof t,"sceGxmCreateRenderTarget %ux%u failed (%08x)",s->width,s->height,unsigned(r));vita_trace(t);return false;}
        targets.list.push_back(rt);
    }
    // Even a colour-only scene needs a defined background mask. A null surface
    // leaves the render target's mask unspecified, which may reject every fragment.
    SceGxmDepthStencilSurface disabled{};
    sceGxmDepthStencilSurfaceInitDisabled(&disabled);
    sceGxmBeginScene(g_context,0,targets.list[index],nullptr,nullptr,s->sync,&s->colour,s->has_depth?&s->depth:&disabled);
    g_bound=s;return true;
}
Surface* bound(){return g_bound;}
void end_scene(){
    if(!g_bound)return;
    ++g_diagnostic.scenes;
    g_fence.value=g_fence_next++;
    sceGxmEndScene(g_context,nullptr,&g_fence);
    g_bound=nullptr;
}
std::uint32_t fence_value(){return g_fence_next;}
bool fence_done(std::uint32_t value){return std::int32_t(*g_fence.address-value)>=0;}
void wait_fence(std::uint32_t value){
    if(!value)return;
    if(g_bound&&!fence_done(value)&&std::int32_t(value-g_fence_next)>=0)end_scene();   // the open scene signals it
    if(fence_done(value))return;
    const auto begin=sceKernelGetProcessTimeWide();
    while(!fence_done(value))sceKernelDelayThread(100);
    g_diagnostic.notification_wait_us+=sceKernelGetProcessTimeWide()-begin;++g_diagnostic.notification_waits;
}
void finish(){end_scene();const auto begin=sceKernelGetProcessTimeWide();sceGxmFinish(g_context);g_diagnostic.finish_wait_us+=sceKernelGetProcessTimeWide()-begin;}
DiagnosticCounters diagnostic_counters(){return g_diagnostic;}

Surface& display_surface(){return g_display[g_back];}
void present(unsigned vblanks){
    g_vblanks=vblanks==1u?1u:2u;
    if(g_bound!=&g_display[g_back])bind(&g_display[g_back]);   // an empty frame still flips
    end_scene();
    g_frame_fence[g_frame%FramesInFlight]=g_fence_next-1u;
    DisplayData data{g_display[g_back].colour_data};
    // Time blocked on the GPU: the flip queue (full while the GPU is behind) and the fence of the
    // frame whose ring segment is reused next.
    static std::uint64_t queue_us=0,fence_us=0;
    const auto t0=sceKernelGetProcessTimeWide();
    sceGxmDisplayQueueAddEntry(g_display[g_front].sync,g_display[g_back].sync,&data);
    const auto t1=sceKernelGetProcessTimeWide();
    g_front=g_back;g_back=(g_back+1u)%DisplayBuffers;
    ++g_frame;start_frame();
    const auto t2=sceKernelGetProcessTimeWide();
    queue_us+=t1-t0;fence_us+=t2-t1;
    g_diagnostic.queue_wait_us+=t1-t0;g_diagnostic.retire_us+=t2-t1;
    if((g_vita_debug||g_vita_timing_log)&&g_frame%300u==0u){char t[120];std::snprintf(t,sizeof t,"gxm waits per frame: flip queue %.2f ms, frame fence %.2f ms",
        double(queue_us)/300000.,double(fence_us)/300000.);vita_trace(t);queue_us=fence_us=0;}
}
std::uint32_t frame_number(){return g_frame;}

void query_begin(unsigned index){
    if(!g_visibility||index>=MaxQueries)return;
    for(unsigned c=0;c<4;++c)g_visibility[c*MaxQueries+index]=0;
    sceGxmSetFrontVisibilityTestIndex(g_context,index);sceGxmSetBackVisibilityTestIndex(g_context,index);
    sceGxmSetFrontVisibilityTestOp(g_context,SCE_GXM_VISIBILITY_TEST_OP_INCREMENT);sceGxmSetBackVisibilityTestOp(g_context,SCE_GXM_VISIBILITY_TEST_OP_INCREMENT);
    sceGxmSetFrontVisibilityTestEnable(g_context,SCE_GXM_VISIBILITY_TEST_ENABLED);sceGxmSetBackVisibilityTestEnable(g_context,SCE_GXM_VISIBILITY_TEST_ENABLED);
    g_query_active=index;
}
void query_end(){
    if(g_query_active==~0u)return;
    sceGxmSetFrontVisibilityTestEnable(g_context,SCE_GXM_VISIBILITY_TEST_DISABLED);sceGxmSetBackVisibilityTestEnable(g_context,SCE_GXM_VISIBILITY_TEST_DISABLED);
    g_query_active=~0u;
}
std::uint32_t query_result(unsigned index){
    if(!g_visibility||index>=MaxQueries)return 0;
    std::uint32_t n=0;for(unsigned c=0;c<4;++c)n+=g_visibility[c*MaxQueries+index];return n;
}
}
