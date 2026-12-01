#include "render/vulkan/vk_display.hpp"
#include "render/d3d9_relay.hpp"
#include "enhancements/hud_widescreen.hpp"
#include <future>
#include "render/vulkan/vk_d3d9.hpp"
#include "render/vulkan/vk_typed_host.hpp"
#include "system/exe_image.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/fsr_motion.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include "platform/pc_occlusion_coverage.hpp"
#include "platform/pc_shadow_coverage.hpp"
#include "platform/pc_scene_renderer.hpp"
#include "platform/retail_asset_store.hpp"
#include "pc_vk_shaders.hpp"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <chrono>
#include <thread>
#include <string>
using namespace outrun::render;
using namespace outrun::platform;
using namespace outrun::platform::d3d9;
namespace outrun::render {
struct VulkanVertexTestAccess {
    static std::weak_ptr<vulkan::Image> sampled_image(VulkanD3D9Device& d,std::uint32_t h){
        auto it=d.images_.find(h);return it==d.images_.end()?std::weak_ptr<vulkan::Image>{}:it->second;
    }

    static void prime_image(VulkanD3D9Device& d,unsigned h){d.texture(h);}
    static bool geometry_cached(const VulkanD3D9Device& d,unsigned handle){return d.geometry_.count(handle)!=0;}
    static std::uint64_t pipeline_hits(const VulkanD3D9Device& d){return d.draw_pipeline_hits_;}
    static std::uint64_t pipeline_misses(const VulkanD3D9Device& d){return d.draw_pipeline_misses_;}
    static unsigned stencil_only_pipelines(const VulkanD3D9Device& d){
        unsigned count=0;for(const auto& entry:d.draw_pipelines_)if(entry.first[26])++count;return count;
    }
    static std::size_t staging_bytes(VulkanD3D9Device& d,unsigned h){const auto* o=d.object(h);return o?o->bytes.size():0;}
    static std::size_t scratch_bytes(VulkanD3D9Device& d){return d.depth_.size()*sizeof(float)+d.stencil_.size();}
    static bool consistent(VulkanD3D9Device& d){return d.targets_consistent();}

    // Previous cleanup algorithm, retained only for the local A/B benchmark.
    static void release_sweeping(VulkanD3D9Device& d,unsigned h){
        d.PcSoftD3D9Device::release(h);if(d.object(h))return;
        d.geometry_refs_={};d.last_index_ranges_=nullptr;d.last_index_handle_=0;
        for(auto it=d.images_.begin();it!=d.images_.end();)if(!d.object(it->first))it=d.images_.erase(it);else ++it;
        for(auto it=d.depths_.begin();it!=d.depths_.end();)if(!d.object(it->first))it=d.depths_.erase(it);else ++it;
        for(auto it=d.geometry_.begin();it!=d.geometry_.end();)if(!d.object(it->first))it=d.geometry_.erase(it);else ++it;
        for(auto it=d.index_ranges_.begin();it!=d.index_ranges_.end();)if(!d.object(it->first))it=d.index_ranges_.erase(it);else ++it;
    }
    static vulkan::Texture image(VulkanD3D9Device& d,unsigned h){return d.images_.at(h);}
    static vulkan::Texture depth(VulkanD3D9Device& d,unsigned h){return d.depths_.at(h);}
    static bool cached(VulkanD3D9Device& d,unsigned h){return d.images_.count(h)||d.depths_.count(h)||d.geometry_.count(h)||d.index_ranges_.count(h);}

    static bool prepare_rhw(VulkanD3D9Device& d,unsigned type,unsigned count,const void* data,unsigned stride,bool reference){
        d.batch_.clear();d.native_vertices_=false;
        if(reference){d.PcSoftD3D9Device::draw_primitive_up(type,count,data,stride);return true;}
        return d.prepare_rhw(type,count,data,stride);
    }
    static std::vector<std::uint8_t> rhw_bytes(const VulkanD3D9Device& d){
        if(d.batch_.empty())return {};const auto* p=reinterpret_cast<const std::uint8_t*>(d.batch_.data());return {p,p+d.batch_.size()*sizeof(VulkanD3D9Device::Vertex)};
    }
    static void flush_rhw(VulkanD3D9Device& d){d.flush();}
    static vulkan::PipelineState native_state(const VulkanD3D9Device& d){return d.native_state_;}
    static std::size_t native_layouts(const VulkanD3D9Device& d){return d.native_layouts_.size();}
    static bool native(VulkanD3D9Device& d,unsigned type,int base,unsigned start,unsigned count){
        const auto result=d.prepare_native(type,base,start,count);d.native_vertices_=false;return result;
    }
    static std::uint32_t draw(VulkanD3D9Device& d,unsigned type,int base,unsigned start,unsigned count,std::vector<float>& out){
        d.batch_.clear();const auto result=d.prepare_indexed(type,base,0,0,start,count);
        out.resize(d.batch_.size()*sizeof(VulkanD3D9Device::Vertex)/sizeof(float));
        if(!out.empty())std::memcpy(out.data(),d.batch_.data(),out.size()*sizeof(float));
        d.batch_.clear();return result;
    }
};
}
// Capture the unmodified common CPU shader/clipping output without rasterizing.
// Convert its fan into the same half-pixel-adjusted triangle list as Vulkan.
class ReferenceVertices:public PcSoftD3D9Device {
public:
    ReferenceVertices():PcSoftD3D9Device(64,48){}
    std::vector<float> captured;
private:
    void raster(const Vertex* vertices,unsigned count)override{
        auto push=[&](const Vertex& source){auto v=source;v.pos[0]+=v.pos[3]/soft_viewport_.w;v.pos[1]-=v.pos[3]/soft_viewport_.h;
            const auto at=captured.size();captured.resize(at+sizeof(Vertex)/sizeof(float));std::memcpy(captured.data()+at,&v,sizeof v);};
        for(unsigned i=1;i+1<count;++i){push(vertices[0]);push(vertices[i]);push(vertices[i+1]);}
    }
};
static unsigned checks=0;
static void check(bool ok,const char* message){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
#include "cpu_clip_cases.inc"
static void setup(PcSoftD3D9Device&);
#include "rhw_upload_cases.inc"
#include "pipeline_lookup_cases.inc"
struct V {float x,y,z,w;unsigned colour;};
static void quad(PcSoftD3D9Device& d,unsigned c,float z=0.5f){
    const V v[]{{4,3,z,1,c},{60,3,z,1,c},{4,45,z,1,c},{60,45,z,1,c}};
    d.set_fvf(0x44);d.draw_primitive_up(5,2,v,sizeof(V));
}
static void setup(PcSoftD3D9Device& d){
    d.set_render_state(RS_CULLMODE,CULL_NONE);
    d.set_texture_stage_state(0,1,2);d.set_texture_stage_state(0,2,0);
    d.set_texture_stage_state(0,4,2);d.set_texture_stage_state(0,5,0);
}
static void scene_quad(PcSoftD3D9Device& d,unsigned colour){
    struct G {float x,y,z;unsigned colour;};
    const G v[]{{-.8f,-.8f,.5f,colour},{.8f,-.8f,.5f,colour},{-.8f,.8f,.5f,colour},{.8f,.8f,.5f,colour}};
    d.set_render_state(RS_LIGHTING,0);d.set_fvf(0x42);d.draw_primitive_up(5,2,v,sizeof(G));
}
static void typed_scene_capture(vulkan::Context& context){
    VulkanD3D9Device gpu(context,64,48,false);
    vulkan::TypedHost host(context,gpu,nullptr,nullptr,nullptr);
    check(host.ready(),"Native renderer available for scene capture");
    auto& backend=typed::backend();
    auto& resources=static_cast<vulkan::TypedResources&>(*backend.resources.load());
    auto& frame=static_cast<vulkan::TypedFrame&>(*backend.frame.load());
    typed::TargetDesc desc;
    desc.width=16;desc.height=12;desc.has_depth=false;
    const auto capture=resources.create_target(desc);
    check(capture.valid(),"Native scene capture target created");
    for(unsigned samples:{1u,4u}){
        gpu.set_msaa(samples);
        gpu.begin_frame();gpu.clear(7,0xff336699,1,0);
        typed::ResolveDesc copy;
        copy.source.target=resources.back_buffer();copy.destination.target=capture;
        copy.source_region={.25f,.25f,.5f,.5f};
        check(bool(frame.resolve(copy)),"Native scene capture accepted");
        check(frame.stats().dropped==0,"Native scene capture recorded for the active sample count");
        gpu.clear(1,0xffcc7700,1,0);
        gpu.end_frame();
        const auto captured=context.readback(resources.target(capture)->colour->image);
        check(captured[0]==0x33&&captured[1]==0x66&&captured[2]==0x99,"Native capture saw the scene before later draws");
        const auto final=context.readback(gpu.back_texture());
        check(final[0]==0xcc&&final[1]==0x77&&final[2]==0,"Native capture preserved the final scene resolve");
    }
    resources.release(capture);
}
#include "traffic_shadow_cases.inc"
#include "arcade_fog_cases.inc"
static void compare(VulkanD3D9Device& gpu,PcSoftD3D9Device& cpu,vulkan::Context& context){
    const auto pixels=context.readback(gpu.back_texture());
    for(unsigned y=5;y<43;++y)for(unsigned x=6;x<58;++x)for(unsigned c=0;c<4;++c){
        if(std::abs(int(pixels[(y*64+x)*4+c])-int(cpu.rgba()[(y*64+x)*4+c]))>1){
            std::fprintf(stderr,"pixel (%u,%u) channel %u: Vulkan %u CPU %u\n",x,y,c,pixels[(y*64+x)*4+c],cpu.rgba()[(y*64+x)*4+c]);
            check(false,"Vulkan differs from CPU at interior pixel");
        }++checks;
    }
    check(cpu.errors.empty()&&gpu.errors.empty(),"D3D errors absent");
}
static void compare_clipped(VulkanD3D9Device& gpu,PcSoftD3D9Device& cpu,vulkan::Context& context){
    const auto pixels=context.readback(gpu.back_texture());unsigned stable=0;
    for(unsigned y=2;y<46;++y)for(unsigned x=2;x<62;++x){
        const auto at=(y*64+x)*4;bool interior=true;
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx)if(std::memcmp(cpu.rgba().data()+at,cpu.rgba().data()+((int(y)+dy)*64+int(x)+dx)*4,4))interior=false;
        if(!interior)continue;++stable;
        for(unsigned c=0;c<4;++c)check(std::abs(int(pixels[at+c])-int(cpu.rgba()[at+c]))<=1,"GPU homogeneous clipping matches stable reference pixels");
    }check(stable>500,"Clip comparison includes substantial interior/background coverage");
}
static void indexed_cases(VulkanD3D9Device& gpu,vulkan::Context& context){
    PcSoftD3D9Device cpu(64,48);ReferenceVertices reference;std::vector<float> actual;
    struct Position {float x,y,z,w;unsigned bytes;float uv[2];};
    std::vector<Position> positions(65538);
    // Asymmetric coordinates keep pixel comparisons away from exact shared
    // edges, where CPU floating-point coverage and hardware subpixels differ.
    positions[1]={-.91f,-.87f,.5f,1,0x04030201,{.1f,.2f}};
    positions[2]={ .87f,-.87f,.5f,1,0x04030201,{.9f,.2f}};
    positions[3]={-.91f, .89f,.5f,1,0x04030201,{.1f,.8f}};
    positions[4]={ .87f, .89f,.5f,1,0x04030201,{.9f,.8f}};
    positions[65536]=positions[4];
    std::vector<unsigned> colours(positions.size(),0xff336699);
    const std::uint16_t indices[]{123,456,0,1,2,2,1,3,0,1,2,3,0,1,65535};
    PcSoftD3D9Device* devices[]{&gpu,&cpu,&reference};
    unsigned vb[3]{},colour[3]{},ib[3]{};
    const PcVertexElement elements[]{{0,0,3,0,0,0},{1,0,4,0,10,0},{0,16,5,0,2,0},{0,20,1,0,5,0},{PcDeclEndStream,0,17,0,0,0}};
    for(unsigned i=0;i<3;++i){auto& d=*devices[i];d.reset_state();d.set_fvf(0);setup(d);d.hash_draws=true;
        d.set_render_state(RS_TEXTUREFACTOR,0xff336699);d.set_texture_stage_state(0,2,3);d.set_texture_stage_state(0,5,3);
        vb[i]=d.create_vertex_buffer(unsigned(positions.size()*sizeof(Position)+8),0,0,0);
        std::memcpy(d.lock(vb[i],8,unsigned(positions.size()*sizeof(Position)),0),positions.data(),positions.size()*sizeof(Position));d.unlock(vb[i]);
        colour[i]=d.create_vertex_buffer(unsigned(colours.size()*4+4),0,0,0);
        std::memcpy(d.lock(colour[i],4,unsigned(colours.size()*4),0),colours.data(),colours.size()*4);d.unlock(colour[i]);
        ib[i]=d.create_index_buffer(sizeof indices,0,0,0);std::memcpy(d.lock(ib[i],0,sizeof indices,0),indices,sizeof indices);d.unlock(ib[i]);
        d.set_stream_source(0,vb[i],8,sizeof(Position));d.set_stream_source(1,colour[i],4,4);d.set_indices(ib[i]);
        d.set_vertex_declaration(d.create_vertex_declaration(elements));
        for(unsigned row=0;row<4;++row){float c[4]{};c[row]=1;d.set_vertex_shader_constant_f(64+row,c,1);}
        const float one[]{1,1,1,1};d.set_vertex_shader_constant_f(0,one,1);
    }
    auto capture=[&](unsigned type,int base,unsigned start,unsigned count){
        reference.captured.clear();const auto expected=reference.draw_indexed_primitive(type,base,0,0,start,count);
        check(VulkanVertexTestAccess::draw(gpu,type,base,start,count,actual)==expected,"Indexed return code matches reference");
        check(actual.size()==reference.captured.size(),"Clipped triangle list size matches reference");
        for(std::size_t i=0;i<actual.size();++i){const auto a=actual[i],b=reference.captured[i];
            check(a==b||(std::isnan(a)&&std::isnan(b))||std::abs(a-b)<=1e-6f*std::max(1.f,std::abs(b)),"Indexed attributes match reference");}
    };
    // Stale bindings outside the active declaration are legal. In
    // particular a deleted old character/morph stream cannot affect scenery.
    unsigned unused[3]{};
    for(unsigned i=0;i<3;++i){auto& d=*devices[i];unused[i]=d.create_vertex_buffer(16,0,0,0);
        d.set_stream_source(2,unused[i],0,0);d.set_stream_source(3,0xfffffff0u,0,16);}
    const auto native_before=gpu.native_vertex_draws;
    for(unsigned config:{8u,8u|(1u<<9),0xffffffffu}){
        const auto tokens=config==0xffffffffu?pc_shader_tokens(0x621e10):link_vertex_shader_40e140(config);unsigned shaders[3]{};
        for(auto* d:devices){d->set_texture_stage_state(0,2,config==0xffffffffu?0:3);d->set_texture_stage_state(0,5,config==0xffffffffu?0:3);
            const float one[]{1,1,1,1};d->set_vertex_shader_constant_f(8,one,1);}
        for(unsigned i=0;i<3;++i){shaders[i]=devices[i]->create_vertex_shader(tokens.data());check(shaders[i]!=0,"Linked recovered VS created");devices[i]->set_vertex_shader(shaders[i]);}
        capture(4,1,2,2);capture(5,1,8,2);capture(4,1,12,1);capture(4,0,2,2);
        // Reused indices must see new constants, streams and buffer contents.
        for(auto* d:devices){const float shift[]{1,0,0,.15f};d->set_vertex_shader_constant_f(64,shift,1);}capture(4,1,2,2);
        for(auto* d:devices){const float reset[]{1,0,0,0};d->set_vertex_shader_constant_f(64,reset,1);}
        for(float z:{-.6f,1.6f,.5f}){
            positions[1].z=z;
            for(unsigned i=0;i<3;++i){std::memcpy(devices[i]->lock(vb[i],8+sizeof(Position),sizeof(Position),0),&positions[1],sizeof(Position));devices[i]->unlock(vb[i]);}
            capture(4,1,2,2);capture(5,1,8,2);
            if(z!=.5f){
                for(PcSoftD3D9Device* d:{devices[0],devices[1]}){d->clear(7,0xff000000,1,0);check(d->draw_indexed_primitive(5,1,0,4,8,2)==0,"GPU depth clipping draw succeeds");}
                reference.count_only=true;reference.draw_indexed_primitive(5,1,0,4,8,2);reference.count_only=false;
                compare_clipped(gpu,cpu,context);
            }
        }
        for(PcSoftD3D9Device* d:{devices[0],devices[1]}){d->clear(7,0xff000000,1,0);check(d->draw_indexed_primitive(5,1,0,4,8,2)==0,"Indexed pixel draw succeeds");}
        reference.count_only=true;reference.draw_indexed_primitive(5,1,0,4,8,2);reference.count_only=false;
        compare(gpu,cpu,context);
        if(config==0xffffffffu){
            for(auto* d:devices)d->clear(7,0xff000000,1,0);
            // Two draws use the same mutable stream before a fence. The first
            // snapshot must survive the second unlock and cache replacement.
            for(unsigned half=0;half<2;++half){
                std::fill(colours.begin(),colours.end(),half?0xff00ff00:0xffff0000);
                for(unsigned i=0;i<3;++i){auto& d=*devices[i];d.set_viewport(half*32,0,32,48,0,1);
                    std::memcpy(d.lock(colour[i],4,unsigned(colours.size()*4),0),colours.data(),colours.size()*4);d.unlock(colour[i]);
                    d.count_only=i==2;check(d.draw_indexed_primitive(5,1,0,4,8,2)==0,"Mutable GPU stream draw succeeds");d.count_only=false;}
            }
            compare(gpu,cpu,context);for(auto* d:devices)d->set_viewport(0,0,64,48,0,1);
            // The same prepared VS must survive the MSAA pipeline variant.
            gpu.set_msaa(4);gpu.begin_frame();
            for(auto* d:devices){d->clear(7,0xff000000,1,0);d->count_only=d==&reference;
                check(d->draw_indexed_primitive(5,1,0,4,8,2)==0,"Prepared indexed MSAA draw succeeds");d->count_only=false;}
            gpu.end_frame();compare_clipped(gpu,cpu,context);gpu.set_msaa(1);
        }
        capture(4,1,14,2);capture(6,1,2,2);capture(4,70000,2,1);capture(4,-2,2,1);
        for(unsigned i=0;i<3;++i){devices[i]->set_vertex_shader(0);devices[i]->release(shaders[i]);}
    }
    check(gpu.native_vertex_draws-native_before==(std::getenv("OR2_PS5_CPU_VERTEX")?0u:12u),"Indexed cases use the selected GPU or CPU vertex path");
    check(!VulkanVertexTestAccess::geometry_cached(gpu,unused[0]),"Unused declaration stream never uploads or retains GPU geometry");
    for(unsigned i=0;i<3;++i){auto& d=*devices[i];d.set_stream_source(2,0,0,0);d.set_stream_source(3,0,0,0);d.release(unused[i]);}
    // Hashes and state counters must remain equivalent independently of pixels.
    check(gpu.draw_hash==reference.draw_hash&&gpu.draws_hashed==reference.draws_hashed,"Indexed draw hashes preserve reference state/arguments");
    if(!std::getenv("OR2_PS5_CPU_VERTEX")){
        // A bounds-cache hit still validates a changed base, and Unlock must
        // invalidate a range even when its buffer handle and draw stay the same.
        const auto tokens=pc_shader_tokens(0x621e10);const auto shader=gpu.create_vertex_shader(tokens.data());gpu.set_vertex_shader(shader);
        check(VulkanVertexTestAccess::native(gpu,5,1,8,2),"Native index range warms");
        const auto scans=gpu.index_scan_count,hits=gpu.index_range_hits;
        check(VulkanVertexTestAccess::native(gpu,5,1,8,2),"Native index range reused");
        check(gpu.index_scan_count==scans&&gpu.index_range_hits==hits+1,"Cached range avoids repeated index scans");
        const auto large_ib=gpu.create_index_buffer(2048,0,101,0);
        std::memset(gpu.lock(large_ib,0,2048,0),0,2048);gpu.unlock(large_ib);gpu.set_indices(large_ib);
        for(unsigned i=0;i<600;++i)check(VulkanVertexTestAccess::native(gpu,5,1,i,1),"Extended scenery index range warms");
        const auto large_scans=gpu.index_scan_count;
        for(unsigned frame=0;frame<3;++frame)for(unsigned i=0;i<600;++i)
            check(VulkanVertexTestAccess::native(gpu,5,1,i,1),"Extended scenery range stays valid");
        check(vulkan::env("VK_PREP_CACHE_OFF")?gpu.index_scan_count>large_scans:gpu.index_scan_count==large_scans,
              "Large stable scenery working sets avoid the old repeated index scans");
        if(vulkan::env("VK_PREP_BENCH")){
            const auto before=gpu.index_scan_count;const auto begin=std::chrono::steady_clock::now();
            for(unsigned frame=0;frame<1000;++frame)for(unsigned i=0;i<600;++i)
                if(!VulkanVertexTestAccess::native(gpu,5,1,i,1))throw std::runtime_error("Preparation benchmark fixture became invalid");
            const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
            std::printf("[preparation-benchmark] cache=%s calls=600000 elapsed-ms=%.3f index-rescans=%llu\n",
                vulkan::env("VK_PREP_CACHE_OFF")?"old":"optimized",ms,(unsigned long long)(gpu.index_scan_count-before));
        }
        gpu.set_indices(ib[0]);gpu.release(large_ib);
        check(!VulkanVertexTestAccess::native(gpu,5,-1,8,2),"Cached range still rejects negative vertex address");
        std::uint16_t changed[sizeof(indices)/sizeof(indices[0])];std::memcpy(changed,indices,sizeof indices);changed[8]=65535;
        std::memcpy(gpu.lock(ib[0],0,sizeof changed,0),changed,sizeof changed);gpu.unlock(ib[0]);
        check(!VulkanVertexTestAccess::native(gpu,5,3,8,2),"Index unlock invalidates old bounds before stream validation");
        std::memcpy(gpu.lock(ib[0],0,sizeof indices,0),indices,sizeof indices);gpu.unlock(ib[0]);
        check(VulkanVertexTestAccess::native(gpu,5,3,8,2),"Restored index bounds see new contents");
        const auto layout_count=VulkanVertexTestAccess::native_layouts(gpu);
        const auto state=VulkanVertexTestAccess::native_state(gpu);
        gpu.set_stream_source(0,vb[0],0xffffffffu,sizeof(Position));
        check(!VulkanVertexTestAccess::native(gpu,5,3,8,2),"Cached vertex layout revalidates changed stream offset");
        gpu.set_stream_source(0,vb[0],8,0xffffffffu);
        check(!VulkanVertexTestAccess::native(gpu,5,3,8,2),"Cached vertex layout revalidates changed stream stride");
        const auto tiny=gpu.create_vertex_buffer(8,0,0,0);gpu.set_stream_source(0,tiny,0,sizeof(Position));
        check(!VulkanVertexTestAccess::native(gpu,5,3,8,2),"Cached vertex layout revalidates a smaller replacement buffer");
        gpu.set_stream_source(0,vb[0],8,sizeof(Position));gpu.release(tiny);
        gpu.set_stream_source(1,0,0,4);
        check(!VulkanVertexTestAccess::native(gpu,5,3,8,2),"Cached vertex layout rejects a removed stream");
        gpu.set_stream_source(1,colour[0],4,4);gpu.set_stream_source(0,vb[0],8,sizeof(Position)+4);
        check(VulkanVertexTestAccess::native(gpu,5,3,8,2),"Cached mapping accepts a valid new stride");
        check(VulkanVertexTestAccess::native_state(gpu).strides[0]==sizeof(Position)+4,"Pipeline uses the current stride");
        check(VulkanVertexTestAccess::native_layouts(gpu)==layout_count,"Dynamic streams reuse the immutable mapping");
        gpu.set_stream_source(0,vb[0],8,sizeof(Position));
        const auto original_decl=gpu.declaration;PcVertexElement changed_elements[sizeof(elements)/sizeof(elements[0])];
        std::memcpy(changed_elements,elements,sizeof elements);changed_elements[0].type=0;
        const auto changed_decl=gpu.create_vertex_declaration(changed_elements);gpu.set_vertex_declaration(changed_decl);
        check(VulkanVertexTestAccess::native(gpu,5,3,8,2),"A different declaration builds its own mapping");
        check(VulkanVertexTestAccess::native_state(gpu).attributes!=state.attributes,"Changed element type reaches the pipeline");
        gpu.set_vertex_declaration(original_decl);gpu.release(changed_decl);
        check(VulkanVertexTestAccess::native_layouts(gpu)==layout_count,"Destroyed declarations evict their mapping");
        check(VulkanVertexTestAccess::native(gpu,5,3,8,2),"Restored declaration has its original mapping");
        check(VulkanVertexTestAccess::native_state(gpu).attributes==state.attributes,"Restored attributes match the original layout");
        auto histogram_total=[&]{std::uint64_t total=0;for(const auto& entry:gpu.dip_states)total+=entry.second;return total;};
        gpu.hash_draws=false;gpu.set_draw_profiling(false);
        const auto histogram_before=histogram_total(),draws_before=gpu.submitted_draws;
        check(gpu.draw_indexed_primitive(5,3,0,4,8,2)==0,"Production draw without diagnostic histogram succeeds");
        check(histogram_total()==histogram_before&&gpu.submitted_draws==draws_before+1,"Disabled detailed profiling retains overlay draw counters without histogram work");
        gpu.set_draw_profiling(true);
        check(gpu.draw_indexed_primitive(5,3,0,4,8,2)==0&&histogram_total()==histogram_before+2,"Detailed profiling still records material state counts");
        gpu.set_draw_profiling(false);gpu.hash_draws=true;const auto hashed_before=gpu.draws_hashed;
        check(gpu.draw_indexed_primitive(5,3,0,4,8,2)==0&&gpu.draws_hashed==hashed_before+1&&histogram_total()==histogram_before+4,"Explicit draw hashing preserves diagnostic material counts");
        gpu.set_draw_profiling(true);
        gpu.set_vertex_shader(0);gpu.release(shader);
        check(VulkanVertexTestAccess::native_layouts(gpu)==0,"Destroyed shaders evict all their mappings");
    }
    for(unsigned i=0;i<3;++i){auto& d=*devices[i];d.hash_draws=false;d.set_stream_source(0,0,0,0);d.set_stream_source(1,0,0,0);d.set_indices(0);
        const auto decl=d.declaration;d.set_vertex_declaration(0);d.release(decl);d.release(vb[i]);d.release(colour[i]);d.release(ib[i]);}
    setup(gpu);
}
static void particle_cases(VulkanD3D9Device& gpu,PcSoftD3D9Device& cpu,vulkan::Context& context){
    unsigned handles[2]{},surfaces[2]{};unsigned index=0;
    for(auto* d:{static_cast<PcSoftD3D9Device*>(&gpu),&cpu}){
        setup(*d);d->set_vertex_shader(0);d->set_pixel_shader(0);
        handles[index]=d->create_texture(2,2,1,0,21,0);surfaces[index]=d->get_surface_level(handles[index],0);
        unsigned pitch=0;auto* p=d->lock_rect(surfaces[index],pitch);
        const unsigned colours[]{0xffff0000,0xff00ff00,0xff0000ff,0x80ffffff};
        for(unsigned y=0;y<2;++y)for(unsigned x=0;x<2;++x)std::memcpy(p+y*pitch+x*4,&colours[y*2+x],4);
        d->unlock_rect(surfaces[index]);d->set_texture(0,handles[index++]);
        d->set_texture_stage_state(0,1,4);d->set_texture_stage_state(0,2,0);d->set_texture_stage_state(0,3,2);
        d->set_texture_stage_state(0,4,4);d->set_texture_stage_state(0,5,2);d->set_texture_stage_state(0,6,3);
        d->set_render_state(RS_TEXTUREFACTOR,0x80ffffff);d->set_render_state(RS_ALPHABLENDENABLE,1);
        d->set_render_state(RS_SRCBLEND,5);d->set_render_state(RS_DESTBLEND,6);d->set_render_state(RS_ZWRITEENABLE,0);
    }
    struct Point {float x,y,z;unsigned colour;};struct Quad {float x,y,z,w;unsigned colour;float u,v;};
    // Exact retail FVF/state: textured colour, texture-factor alpha, distance
    // scaling, min/max clamp, centre clipping, and winding-independent sprites.
    for(unsigned test=0;test<4;++test){
        const float point_size=test==0?12.f:test==1?.2f:test==2?.001f:100.f;
        const float expected=test==0?12.f:test==1?19.2f:test==2?4.f:20.f;
        const bool sprite=test!=2;
        for(auto* d:{static_cast<PcSoftD3D9Device*>(&gpu),&cpu}){
            d->clear(7,0xff202020,1,0);d->set_render_state(154,u(point_size));d->set_render_state(155,u(4.f));d->set_render_state(166,u(20.f));
            d->set_render_state(156,sprite);d->set_render_state(157,test!=0);d->set_render_state(158,u(0.f));d->set_render_state(159,u(0.f));d->set_render_state(160,u(1.f));}
        gpu.set_render_state(RS_CULLMODE,CULL_CCW);gpu.set_fvf(0x42);
        const Point points[]{{0,0,.5f,0xffcc9966},{0,0,-.5f,0xffffffff},{2,0,.5f,0xffffffff},{0,0,1.5f,0xffffffff}};
        gpu.draw_primitive_up(1,4,points,sizeof(Point));
        const auto cull=gpu.render[RS_CULLMODE];check(cull==CULL_CCW,"Point sprites restore triangle culling state");
        cpu.set_render_state(RS_CULLMODE,CULL_NONE);cpu.set_fvf(0x144);
        const float lo_x=32-expected/2,hi_x=32+expected/2,lo_y=24-expected/2,hi_y=24+expected/2;
        const Quad q[]{{lo_x,lo_y,.5f,1,0xffcc9966,0,0},{hi_x,lo_y,.5f,1,0xffcc9966,sprite?1.f:0.f,0},
            {lo_x,hi_y,.5f,1,0xffcc9966,0,sprite?1.f:0.f},{hi_x,hi_y,.5f,1,0xffcc9966,sprite?1.f:0.f,sprite?1.f:0.f}};
        cpu.draw_primitive_up(5,2,q,sizeof(Quad));compare_clipped(gpu,cpu,context);
    }
    // World/view eye distance and perspective projection must both participate.
    std::array<float,16> world{1,0,0,0,0,1,0,0,0,0,1,0,0,0,2,1};
    std::array<float,16> projection{1,0,0,0,0,1,0,0,0,0,.5f,1,0,0,0,0};
    gpu.set_transform(0x100,world.data());gpu.set_transform(3,projection.data());gpu.set_render_state(154,u(.5f));
    gpu.set_render_state(155,u(1.f));gpu.set_render_state(166,u(64.f));gpu.set_render_state(156,1);
    gpu.clear(7,0xff202020,1,0);cpu.clear(7,0xff202020,1,0);
    const Point origin{0,0,0,0xffcc9966};gpu.draw_primitive_up(1,1,&origin,sizeof origin);
    const Quad expected[]{{26,18,.5f,1,0xffcc9966,0,0},{38,18,.5f,1,0xffcc9966,1,0},{26,30,.5f,1,0xffcc9966,0,1},{38,30,.5f,1,0xffcc9966,1,1}};
    cpu.draw_primitive_up(5,2,expected,sizeof(Quad));compare_clipped(gpu,cpu,context);
    const std::array<float,16> identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    gpu.set_transform(0x100,identity.data());gpu.set_transform(3,identity.data());
    index=0;for(auto* d:{static_cast<PcSoftD3D9Device*>(&gpu),&cpu}){
        d->set_texture(0,0);d->release(surfaces[index]);d->release(handles[index++]);d->set_render_state(RS_ZWRITEENABLE,1);
        d->set_render_state(RS_ALPHABLENDENABLE,0);setup(*d);}
    check(gpu.errors.empty(),"Retail particle POINTLIST no longer fails the renderer");
}
static void draw_catalogue_warmup_cases(){
    check(exe_image_autoload(),"The draw catalogue requires the owned EXE/cache");
    unsetenv("OR2_NO_CATALOGUE_WARM");
    unsetenv("OR2_PS5_VK_SKIP_PROFILE_WARMUP");
    // Exercise the production parallel startup: it must join every queued
    // compile before exposing the device or counting warmed pipelines.
    unsetenv("OR2_VK_PSO_INLINE");
    vulkan::Context context(64,48,false);
    check(context.loaded_driver_cache_bytes()==0,"The complete catalogue starts without cached driver binaries");
    const auto launch=context.pipeline_count();
    {
        VulkanD3D9Device gpu(context,64,48,false);
        gpu.clear(7,0xff305070u,1,0);
        const auto before=context.readback(gpu.back_texture());
        const auto passes_before=context.render_passes_started;
        check(gpu.catalogue_warm(-1),"The complete PC/arcade draw catalogue warms");
        check(gpu.errors.empty(),"Every catalogue entry has valid renderer state");
        check(gpu.catalogue_inconsistent==0,"Every catalogue target is consistent");
        std::printf("Catalogue GPU work: %llu render passes, %u MSAA resolves, %u FXAA passes\n",
            static_cast<unsigned long long>(context.render_passes_started-passes_before),gpu.msaa_resolves,gpu.fxaa_passes);
        check(context.render_passes_started==passes_before,"Catalogue preparation must not record empty GPU render passes");
        check(gpu.msaa_resolves==0,"Catalogue preparation must not resolve dummy MSAA scenes");
        check(gpu.fxaa_passes==0,"Catalogue preparation must not run image postprocessing");
        check(context.readback(gpu.back_texture())==before,"Catalogue preparation preserves existing scene pixels");
    }
    const auto warmed=context.pipeline_count();
    check(warmed==launch,"The bundled startup list already covers every PC/arcade catalogue draw");
    {
        VulkanD3D9Device gpu(context,64,48,false);
        check(gpu.catalogue_warm(-1),"A second device replays the complete catalogue");
        check(gpu.errors.empty(),"The second catalogue replay has valid renderer state");
    }
    check(context.pipeline_count()==warmed,"Reusing PC/arcade states compiles no additional pipelines");
    check(context.late_pipelines()==0,"The complete catalogue compiles only during startup warmup");
    std::printf("Draw catalogue: %zu launch pipelines, %zu after complete replay, zero late pipelines\n",launch,warmed);
}
static void profile_warmup_cases(){
    check(!vulkan::shaders::prepared_pipeline_states.empty(),"The PS5 build includes a pipeline catalogue");
    check(!vulkan::shaders::prepared_shaders.empty(),"The bundled catalogue prepares shaders without private profiles");
    const auto path=std::string("/tmp/or2-profile-warmup-")+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto* old=std::getenv("OR2_PS5_VK_CACHE");const bool had_old=old;const std::string previous=old?old:"";
    const auto* old_skip=std::getenv("OR2_PS5_VK_SKIP_PROFILE_WARMUP");
    const bool had_skip=old_skip;const std::string previous_skip=old_skip?old_skip:"";
    unsetenv("OR2_PS5_VK_CACHE");
    setenv("OR2_PS5_VK_SKIP_PROFILE_WARMUP","1",1);
    {
        vulkan::Context context(64,48,false);
        for(const auto& words:vulkan::shaders::prepared_pipeline_states){
            vulkan::PipelineState state;std::memcpy(&state,words.data(),sizeof state);
            if(context.samples_available(state.samples))context.pipeline(state);
        }
        check(context.late_pipelines()>0,"Without the catalogue, first use has real pipeline misses");
        std::printf("Cold without catalogue: %u first-use misses\n",context.late_pipelines());
    }
    unsetenv("OR2_PS5_VK_SKIP_PROFILE_WARMUP");
    setenv("OR2_PS5_VK_CACHE",path.c_str(),1);
    std::size_t warm_count=0;
    {
        vulkan::Context context(64,48,false);
        check(context.loaded_driver_cache_bytes()==0,"Observed pipelines can prepare on a fresh device cache");
        warm_count=context.pipeline_count();check(warm_count>0,"Observed states prepare pipelines before draws");
        for(const auto& words:vulkan::shaders::prepared_pipeline_states){
            vulkan::PipelineState state;std::memcpy(&state,words.data(),sizeof state);
            if(context.samples_available(state.samples))context.pipeline(state);
        }
        check(context.pipeline_count()==warm_count,"First use of observed states requires no new pipeline compilation");
        check(context.late_pipelines()==0,"Cold launch has no first-use misses for the bundled states");
        VulkanD3D9Device gpu(context,64,48,false);setup(gpu);gpu.begin_frame();gpu.clear(7,0xff000000,1,0);
        quad(gpu,0xff00ff00);gpu.end_frame();const auto pixels=context.readback(gpu.back_texture());
        check(pixels[(24*64+32)*4+1]==255,"A device prepared from observed states renders correct pixels");
    }
    {
        vulkan::Context context(64,48,false);
        check(context.loaded_driver_cache_bytes()>0&&context.warmed_pipelines()>=warm_count,
              "Startup preparation is persisted and reloads with driver binaries");
    }
    std::remove(path.c_str());std::remove((path+".tmp").c_str());
    if(had_old)setenv("OR2_PS5_VK_CACHE",previous.c_str(),1);else unsetenv("OR2_PS5_VK_CACHE");
    if(had_skip)setenv("OR2_PS5_VK_SKIP_PROFILE_WARMUP",previous_skip.c_str(),1);
    std::printf("Cold with catalogue: %zu warmed pipelines, zero first-use misses; pixels and persistence pass\n",warm_count);
}
static void pipeline_cache_cases(){
    // Keep corruption/checkpoint tests independent from the private build's
    // observed state list; exercise that list separately below.
    const auto* profile_env=std::getenv("OR2_PS5_VK_SKIP_PROFILE_WARMUP");
    const bool had_profile_env=profile_env;const std::string saved_profile_env=profile_env?profile_env:"";
    setenv("OR2_PS5_VK_SKIP_PROFILE_WARMUP","1",1);
    // The shader catalogue warm-up (pc_soft_d3d9.hpp) would persist its own pipelines: these cases count exactly one.
    const bool had_catalogue_env=std::getenv("OR2_NO_CATALOGUE_WARM")!=nullptr;setenv("OR2_NO_CATALOGUE_WARM","1",1);
    const auto path=std::string("/tmp/or2-vulkan-cache-")+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto* old=std::getenv("OR2_PS5_VK_CACHE");const bool had_old=old;const std::string previous=old?old:"";
    setenv("OR2_PS5_VK_CACHE",path.c_str(),1);
    // The pipelines a first run persists: the quad's and those the device makes for itself (its
    // MSAA warm-up); the later counts are relative to it.
    std::size_t saved=0,mandatory_warmups=0;
    {
        vulkan::Context context(64,48,false);
        // The renderer warms the arcade glow even without any saved cache keys.
        mandatory_warmups=context.warmed_pipelines();
        check(context.loaded_driver_cache_bytes()==0,"New cache starts without driver binaries");
        VulkanD3D9Device gpu(context,64,48,false);setup(gpu);
        gpu.clear(7,0xff000000,1,0);quad(gpu,0xffff0000);auto pixels=context.readback(gpu.back_texture());
        check(pixels[(24*64+32)*4]==255,"Cold-cache pipeline renders correctly");
        for(unsigned frame=0;frame<120;++frame)context.present();
        // Checkpoint storage runs asynchronously. It must become readable
        // while the renderer is still alive, without relying on its destructor.
        // Atomic rename exposes only a complete cache to an interrupted run.
        auto* checkpoint=std::fopen(path.c_str(),"rb");
        const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(2);
        while(!checkpoint&&std::chrono::steady_clock::now()<deadline){
            std::this_thread::sleep_for(std::chrono::milliseconds(1));checkpoint=std::fopen(path.c_str(),"rb");}
        check(checkpoint!=nullptr,"Background cache checkpoint survives an interrupted run");std::fclose(checkpoint);
        saved=context.pipeline_count();check(saved>=1,"The quad's pipeline is kept");
    }
    {
        vulkan::Context context(64,48,false);check(context.warmed_pipelines()==saved&&context.pipeline_count()==saved,"Persisted pipeline is prewarmed on next launch");
        VulkanD3D9Device gpu(context,64,48,false);setup(gpu);gpu.clear(7,0xff000000,1,0);quad(gpu,0xff00ff00);
        const auto pixels=context.readback(gpu.back_texture());check(pixels[(24*64+32)*4+1]==255,"Warm-cache pipeline renders correctly");
        check(context.pipeline_count()==saved,"Dynamic colour does not create a pipeline");
        gpu.set_render_state(RS_SRCBLEND,5);gpu.set_render_state(RS_DESTBLEND,6);gpu.set_render_state(53,3);gpu.set_render_state(59,0);
        quad(gpu,0xffff0000);context.finish();check(context.pipeline_count()==saved,"Disabled blend/stencil state reuses a pipeline");
        gpu.set_render_state(RS_ALPHABLENDENABLE,1);quad(gpu,0x8000ff00);context.finish();
        check(context.pipeline_count()==saved+1,"Enabling blending creates the required distinct pipeline");
    }
    {
        vulkan::Context context(64,48,false);
        check(context.warmed_pipelines()==saved+1,"Shutdown drains the latest background cache snapshot");
    }
    // A renderer shader update must not discard compatible compute binaries.
    // The driver's shader keys remain authoritative; only eager warming is
    // suppressed until the new renderer has created its own current keys.
    {
        auto* changed=std::fopen(path.c_str(),"r+b");check(changed!=nullptr,"Cache exists for shader-update case");
        std::uint64_t signature{};std::fseek(changed,24,SEEK_SET);std::fread(&signature,sizeof signature,1,changed);
        signature^=1;std::fseek(changed,24,SEEK_SET);std::fwrite(&signature,sizeof signature,1,changed);std::fclose(changed);
        vulkan::Context context(64,48,false);
        check(context.warmed_pipelines()==mandatory_warmups,"Changed shaders cannot eagerly warm old game pipeline keys");
        check(context.loaded_driver_cache_bytes()>0,"Changed game shaders preserve compatible driver binaries");
    }
    // Truncation and a damaged key/cache checksum are rejected before any data
    // is passed to the Vulkan driver; a fresh valid pipeline still renders.
    auto* file=std::fopen(path.c_str(),"r+b");check(file!=nullptr,"Pipeline cache was saved");
    std::fseek(file,48,SEEK_SET);const auto byte=std::fgetc(file);std::fseek(file,48,SEEK_SET);std::fputc(byte^0xff,file);std::fclose(file);
    {vulkan::Context context(64,48,false);check(context.warmed_pipelines()==mandatory_warmups&&context.loaded_driver_cache_bytes()==0,"Corrupt cache is ignored");}
    file=std::fopen(path.c_str(),"wb");std::fputs("OR2",file);std::fclose(file);
    {vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,64,48,false);setup(gpu);quad(gpu,0xff0000ff);
        const auto pixels=context.readback(gpu.back_texture());check(pixels[(24*64+32)*4+2]==255,"Truncated cache recovers and renders");}
    std::remove(path.c_str());std::remove((path+".tmp").c_str());
    if(had_old)setenv("OR2_PS5_VK_CACHE",previous.c_str(),1);else unsetenv("OR2_PS5_VK_CACHE");
    if(had_profile_env)setenv("OR2_PS5_VK_SKIP_PROFILE_WARMUP",saved_profile_env.c_str(),1);else unsetenv("OR2_PS5_VK_SKIP_PROFILE_WARMUP");
    if(!had_catalogue_env)unsetenv("OR2_NO_CATALOGUE_WARM");
}
// Immutable materials may survive frame-slot retirement, while released
// images must still die once their last GPU recording retires. Recycled Vulkan
// view handles must not revive an old material or its uploaded zero binding.
static void persistent_descriptor_cases(){
    vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,64,48,false);setup(gpu);
    gpu.set_texture_stage_state(0,2,2);gpu.set_texture_stage_state(0,5,2);
    auto texture=gpu.create_texture(1,1,1,0,21,0),surface=gpu.get_surface_level(texture,0);
    auto colour=[&](unsigned r,unsigned g,unsigned b){unsigned pitch=0;auto* p=gpu.lock_rect(surface,pitch);
        p[0]=b;p[1]=g;p[2]=r;p[3]=255;gpu.unlock_rect(surface);};
    colour(0,0,255);gpu.set_texture(0,texture);
    auto frame=[&](){gpu.begin_frame();gpu.clear(7,0xff000000,1,0);quad(gpu,0xffffffff);gpu.end_frame();return context.readback(gpu.back_texture());};
    for(unsigned i=0;i<6;++i){const auto sets=context.descriptor_sets_allocated;const auto pixels=frame();
        check(pixels[(24*64+32)*4+2]==255,"Persistent material keeps texture pixels across frame retirement");
        if(i>=2)check(context.descriptor_sets_allocated==sets,"Warmed fenced frame slot reuses immutable material descriptors");}
    colour(0,255,0);for(unsigned i=0;i<2;++i){const auto pixels=frame();
        check(pixels[(24*64+32)*4+1]==255&&pixels[(24*64+32)*4+2]==0,"Persistent material reads re-uploaded texture after its transition");}
    auto weak=VulkanVertexTestAccess::sampled_image(gpu,texture);
    gpu.set_texture(0,0);gpu.release(surface);gpu.release(texture);
    check(!VulkanVertexTestAccess::cached(gpu,texture),"Released texture leaves the device cache");
    for(unsigned i=0;i<vulkan::Context::FramesInFlight;++i){gpu.clear(7,0xff000000,1,0);context.finish();}
    check(weak.expired(),"Persistent descriptors do not retain released GPU images");
    texture=gpu.create_texture(1,1,1,0,21,0);surface=gpu.get_surface_level(texture,0);colour(255,0,0);gpu.set_texture(0,texture);
    for(unsigned i=0;i<4;++i){const auto pixels=frame();
        check(pixels[(24*64+32)*4]==255&&pixels[(24*64+32)*4+2]==0,"New texture cannot alias an old cached material");}
    gpu.set_texture(0,0);gpu.release(surface);gpu.release(texture);context.finish();
}

// Cutout texture edges are inside the polygon: ordinary MSAA does not
// antialias them. Test resolved pixels, rather than pipeline flags alone.
// Logical 1280x720 coordinates must not cap the final image at 720p. Verify
// one-pixel details survive the game render target and the compositor at 4K.
// Visibility must be invariant under live MSAA/resolution changes, including
// a result that completes after the new settings were selected.
static void occlusion_coverage_cases(){
    vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,64,48,false);setup(gpu);
    unsigned baseline=0;
    for(unsigned scale:{1u,2u})for(unsigned msaa:{1u,2u,4u}){
        if(!context.samples_available(msaa))continue;
        gpu.resize_back_buffer(64*scale,48*scale);gpu.set_msaa(msaa);gpu.begin_frame();
        gpu.set_render_state(RS_ZENABLE,1);gpu.set_render_state(RS_ZWRITEENABLE,0);
        gpu.set_render_state(RS_ZFUNC,CMP_LESS);gpu.set_render_state(RS_COLORWRITEENABLE,0);
        gpu.clear(7,0xff000000,1,0);
        const auto query=gpu.create_occlusion_query();PcOcclusionCoverage coverage;
        coverage.begin(gpu,query);
        struct G {float x,y,z;unsigned colour;};
        const G quad[]{{-.5f,-.5f,.5f,0xffffffff},{.5f,-.5f,.5f,0xffffffff},
                       {-.5f,.5f,.5f,0xffffffff},{.5f,.5f,.5f,0xffffffff}};
        gpu.set_render_state(RS_LIGHTING,0);gpu.set_fvf(0x42);gpu.draw_primitive_up(5,2,quad,sizeof(G));gpu.query_issue(query,1);
        gpu.end_frame();context.finish();
        unsigned raw=0,pixels=0;check(gpu.query_get_data(query,raw)==0&&raw>0,"Raw occlusion query completes");
        // Changing the current mode cannot reinterpret an older GPU result.
        gpu.set_msaa(1);gpu.resize_back_buffer(192,144);
        check(coverage.get(gpu,query,pixels)==0,"Coverage query completes");
        if(!baseline)baseline=pixels;
        std::printf("occlusion-coverage scale=%u msaa=%u raw=%u logical=%u reference=%u\n",scale,msaa,raw,pixels,baseline);
        check(std::abs(int(pixels)-int(baseline))<=1,"Sun visibility stays constant across MSAA and resolution changes");
        gpu.set_msaa(msaa);gpu.resize_back_buffer(64*scale,48*scale);gpu.begin_frame();
        gpu.clear(7,0xff000000,0,0);coverage.begin(gpu,query);
        gpu.set_fvf(0x42);gpu.draw_primitive_up(5,2,quad,sizeof(G));gpu.query_issue(query,1);gpu.end_frame();context.finish();
        check(coverage.get(gpu,query,pixels)==0&&pixels==0,"Hidden sun stays hidden in every mode");
    }
    check(gpu.errors.empty(),"Coverage cases have no device errors");
}

static void presentation_resolution_cases(){
    constexpr unsigned w=3840,h=2160;
    VulkanDisplay display;std::string error;
    check(display.open(w,h,error),error.c_str());display.set_frame(1280,720);
    auto& context=display.context();VulkanD3D9Device gpu(context,64,48,false);
    gpu.resize_back_buffer(w,h);
    gpu.set_render_state(RS_CULLMODE,CULL_NONE);gpu.set_render_state(RS_LIGHTING,0);
    gpu.set_render_state(RS_ZENABLE,0);gpu.set_render_state(RS_ZWRITEENABLE,0);gpu.set_render_state(RS_ALPHATESTENABLE,0);
    gpu.set_texture_stage_state(0,1,2);gpu.set_texture_stage_state(0,2,2);
    gpu.set_texture_stage_state(0,4,2);gpu.set_texture_stage_state(0,5,2);
    gpu.set_sampler_state(0,SAMP_MINFILTER,1);gpu.set_sampler_state(0,SAMP_MAGFILTER,1);
    gpu.set_sampler_state(0,SAMP_ADDRESSU,3);gpu.set_sampler_state(0,SAMP_ADDRESSV,3);
    const auto texture=gpu.create_texture(w,h,1,0,21,0),surface=gpu.get_surface_level(texture,0);
    unsigned pitch=0;auto* rgba=gpu.lock_rect(surface,pitch);check(rgba&&pitch>=w*4,"4K checker texture lock");
    for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){auto* p=rgba+std::size_t(y)*pitch+x*4;
        p[0]=p[1]=p[2]=((x+y)&1u)?255u:0u;p[3]=255;}
    gpu.unlock_rect(surface);gpu.set_texture(0,texture);
    struct G {float x,y,z;unsigned colour;float u,v;};
    const G quad[]{{-1,-1,.5f,0xffffffff,0,1},{1,-1,.5f,0xffffffff,1,1},
                   {-1,1,.5f,0xffffffff,0,0},{1,1,.5f,0xffffffff,1,0}};
    gpu.begin_frame();gpu.clear(7,0xff000000,1,0);gpu.set_fvf(0x142);gpu.draw_primitive_up(5,2,quad,sizeof(G));gpu.end_frame();
    check(gpu.back_texture()->width==w&&gpu.back_texture()->height==h,"Selected 4K is the actual game render target");
    const auto scene=context.readback(gpu.back_texture());
    for(unsigned y=512;y<520;++y)for(unsigned x=512;x<640;++x)
        check(std::abs(int(scene[(std::size_t(y)*w+x)*4])-int(scene[(std::size_t(y)*w+x+1)*4]))>=250,
              "Game target retains alternating one-pixel 4K details");
    display.clear();display.pc_frame(gpu.back_texture(),0,0,1280,720);check(display.present(error),error.c_str());
    const auto output=context.display_target();
    check(output->width==w&&output->height==h,"Logical 720p composition presents directly into a 4K image");
    const auto composed=context.readback(output);
    for(unsigned y=512;y<520;++y)for(unsigned x=512;x<640;++x)
        check(std::abs(int(composed[(std::size_t(y)*w+x)*4])-int(scene[(std::size_t(y)*w+x)*4]))<=1,
              "4K presentation preserves original one-pixel detail without an intermediate downscale");
    check(gpu.errors.empty(),"4K render and composition complete without errors");
    gpu.set_texture(0,0);gpu.release(surface);gpu.release(texture);context.finish();
    std::printf("presentation-resolution: scene=3840x2160 output=3840x2160 logical=1280x720 one-pixel detail preserved\n");
}

static void transparency_cases(){
    using namespace outrun::enhancements;
    const auto original=transparency_aa();
    vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,64,48,false);
    gpu.set_render_state(RS_CULLMODE,CULL_NONE);gpu.set_render_state(RS_LIGHTING,0);
    gpu.set_render_state(RS_ZENABLE,0);gpu.set_render_state(RS_ZWRITEENABLE,0);
    gpu.set_render_state(RS_ALPHATESTENABLE,1);gpu.set_render_state(RS_ALPHAFUNC,CMP_GREATER);gpu.set_render_state(RS_ALPHAREF,128);
    gpu.set_texture_stage_state(0,1,2);gpu.set_texture_stage_state(0,2,2);
    gpu.set_texture_stage_state(0,4,2);gpu.set_texture_stage_state(0,5,2);
    gpu.set_sampler_state(0,SAMP_MINFILTER,2);gpu.set_sampler_state(0,SAMP_MAGFILTER,2);
    gpu.set_sampler_state(0,SAMP_ADDRESSU,3);gpu.set_sampler_state(0,SAMP_ADDRESSV,3);
    const auto texture=gpu.create_texture(2,1,1,0,21,0),surface=gpu.get_surface_level(texture,0);
    unsigned pitch=0;auto* p=gpu.lock_rect(surface,pitch);check(p&&pitch>=8,"Cutout texture lock");
    const unsigned char rgba[]{255,255,255,0,255,255,255,255};std::memcpy(p,rgba,sizeof rgba);gpu.unlock_rect(surface);gpu.set_texture(0,texture);
    struct G {float x,y,z;unsigned colour;float u,v;};
    // Slightly diagonal alpha edge crosses different sample positions.
    const G v[]{{-.81f,-.79f,.5f,0xffffffff,0,.5f},{.87f,-.79f,.5f,0xffffffff,1,.5f},
                {-.81f,.85f,.5f,0xffffffff,.04f,.5f},{.87f,.85f,.5f,0xffffffff,1.04f,.5f}};
    for(unsigned version:{0u,0xffff0101u,0xffff0104u})for(bool exposure:{false,true}){
    if(!version&&exposure)continue;
    unsigned shader=0;
    if(version){
        if(!exe_image_autoload())continue;
        std::vector<unsigned> tokens{version};
        auto append=[&](unsigned index){
            for(std::size_t i=0;i<PcShaderBlobCount;++i){const auto& b=PcShaderBlobs[i];if(b.version==version&&b.index==index){
                tokens.insert(tokens.end(),PcShaderBlobTokens+b.token_offset,PcShaderBlobTokens+b.token_offset+b.token_count);return;}}
            check(false,"Cutout blob exists");
        };
        append(version==0xffff0101u?1u:2u);
        if(exposure){
            if(version==0xffff0104u){append(12);append(37);}
            for(std::size_t i=0;i<PcShaderBlobCount;++i){const auto& b=PcShaderBlobs[i];
                if(b.version==version&&b.va==(version==0xffff0101u?0x7f000000u:0x7f000020u)){append(b.index);break;}}
            if(version==0xffff0104u)append(43);
        }
        tokens.push_back(0xffff);shader=gpu.create_pixel_shader(tokens.data());check(shader!=0,"Cutout recovered pixel shader");gpu.set_pixel_shader(shader);
    }
    // Sky Glow's alpha is a lighting value. A fully opaque texel remains
    // fully covered even when its exposure is only one quarter.
    const float lighting[]{1,1,1,.25f};gpu.set_pixel_shader_constant_f(7,lighting,1);
    gpu.set_render_state(RS_ALPHAREF,exposure?32u:128u);
    for(unsigned samples:{4u,2u})for(auto mode:{TransparencyAa::Off,TransparencyAa::Sample}){
        if(!context.samples_available(samples)){if(mode==TransparencyAa::Off)std::printf("transparency-pixels: MSAA=%u unsupported on this test GPU\n",samples);continue;}
        if(mode==TransparencyAa::Sample&&!context.sample_shading())continue;
        gpu.set_msaa(samples);set_transparency_aa(mode);gpu.begin_frame();gpu.clear(7,0xff000000,1,0);
        gpu.set_fvf(0x142);gpu.draw_primitive_up(5,2,v,sizeof(G));gpu.end_frame();
        const auto pixels=context.readback(gpu.back_texture());unsigned fractional=0;
        for(unsigned y=12;y<36;++y)for(unsigned x=25;x<40;++x){const auto red=pixels[(y*64+x)*4];if(red>0&&red<255)++fractional;}
        std::printf("transparency-pixels: PS=%x MSAA=%u mode=%s exposure=%u fractional=%u\n",version,samples,transparency_aa_key(mode),unsigned(exposure),fractional);
        std::printf("cutout pixel left=%u middle=%u right=%u triangles=%llu errors=%zu\n",pixels[(24*64+12)*4],pixels[(24*64+32)*4],pixels[(24*64+54)*4],(unsigned long long)gpu.triangles_drawn,gpu.errors.size());
        check(pixels[(24*64+12)*4]==0,"Transparent texel preserves background");
        check(pixels[(24*64+54)*4]==255,"Opaque texel preserves foreground");
        if(exposure)check(std::abs(int(pixels[(24*64+54)*4+3])-64)<=1,"Transparency AA preserves Sky Glow exposure alpha");
        check(mode==TransparencyAa::Off?fractional==0:fractional>0,"Transparency AA smooths cutout edges only when selected");
    }
    gpu.set_pixel_shader(0);gpu.release(shader);
    }
    gpu.set_texture(0,0);gpu.release(surface);gpu.release(texture);context.finish();set_transparency_aa(original);
}

// Isolate surface churn with a resident texture cache. No rendering/audio,
// pipeline compilation or GPU fence is inside the measured intervals.
static int release_benchmark(){
    vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,64,48,false);
    std::vector<unsigned> textures;
    for(unsigned i=0;i<1500;++i){const auto h=gpu.create_texture(1,1,1,0,21,0);textures.push_back(h);VulkanVertexTestAccess::prime_image(gpu,h);}
    context.finish();const auto cube=gpu.create_cube_texture(1,1,1,21,0);
    constexpr unsigned count=20000;
    for(bool sweeping:{true,false}){
        std::vector<double> create,release;create.reserve(count);release.reserve(count);
        for(unsigned i=0;i<count;++i){
            const auto begin=std::chrono::steady_clock::now();const auto h=gpu.get_cube_map_surface(cube,i%6,0);
            const auto made=std::chrono::steady_clock::now();
            if(sweeping)VulkanVertexTestAccess::release_sweeping(gpu,h);else gpu.release(h);
            const auto end=std::chrono::steady_clock::now();
            create.push_back(std::chrono::duration<double,std::micro>(made-begin).count());
            release.push_back(std::chrono::duration<double,std::micro>(end-made).count());
        }
        auto report=[&](const char* part,std::vector<double>& times){std::sort(times.begin(),times.end());
            double sum=0;for(auto t:times)sum+=t;
            std::printf("release-benchmark: %s %s mean=%.3fus p50=%.3fus p99=%.3fus max=%.3fus handles=%zu\n",
                sweeping?"sweep":"targeted",part,sum/count,times[count/2],times[count*99/100],times.back(),gpu.total_objects());};
        report("create",create);report("release",release);
    }
    gpu.release(cube);for(auto h:textures)gpu.release(h);context.finish();check(gpu.live_objects()==0,"Release benchmark destroys all resources");return 0;
}

// Native indexed geometry leaves a nonzero index offset. Subsequent CPU
// geometry/HUD draws have their own vertex list beginning at vertex zero.
// Use the native title's no-occlusion path, both serially and with workers.
static void mixed_draw_offset_cases(){
    if(!exe_image_autoload())return;
    const auto* old=std::getenv("OR2_VK_RECORD_WORKERS");const bool had=old;const std::string previous=old?old:"";
    for(unsigned workers:{0u,2u}){
        setenv("OR2_VK_RECORD_WORKERS",std::to_string(workers).c_str(),1);
        vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,64,48,false);PcSoftD3D9Device cpu(64,48);
        setup(gpu);setup(cpu);
        struct P {float x,y,z,w;};const P vertices[]{{0,0,0,1},{0,0,0,1},{0,0,0,1},
            {-.7f,-.7f,.5f,1},{.7f,-.7f,.5f,1},{-.7f,.7f,.5f,1},{.7f,.7f,.5f,1}};
        const std::uint16_t indices[]{0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,1,3};
        const auto vb=gpu.create_vertex_buffer(sizeof vertices,0,0,0),ib=gpu.create_index_buffer(sizeof indices,0,0,0);
        std::memcpy(gpu.lock(vb,0,sizeof vertices,0),vertices,sizeof vertices);gpu.unlock(vb);
        std::memcpy(gpu.lock(ib,0,sizeof indices,0),indices,sizeof indices);gpu.unlock(ib);
        const PcVertexElement elements[]{{0,0,3,0,0,0},{PcDeclEndStream,0,17,0,0,0}};
        const auto declaration=gpu.create_vertex_declaration(elements);
        const auto tokens=link_vertex_shader_40e140(8);const auto shader=gpu.create_vertex_shader(tokens.data());
        for(unsigned row=0;row<4;++row){float c[4]{};c[row]=1;gpu.set_vertex_shader_constant_f(64+row,c,1);}
        const float one[]{1,1,1,1};gpu.set_vertex_shader_constant_f(0,one,1);gpu.set_vertex_shader_constant_f(8,one,1);
        for(unsigned frame=0;frame<4;++frame){
            gpu.begin_frame();gpu.clear(7,0xff000000,1,0);
            gpu.set_vertex_declaration(declaration);gpu.set_vertex_shader(shader);
            gpu.set_stream_source(0,vb,0,sizeof(P));gpu.set_indices(ib);
            const auto native_before=gpu.native_vertex_draws;
            // Enough geometry to cross a secondary-buffer batch boundary.
            for(unsigned draw=0;draw<140;++draw)
                check(gpu.draw_indexed_primitive(4,3,0,4,12,2)==0,"Nonzero native index offset draw succeeds");
            check(gpu.native_vertex_draws-native_before==140,"Mixed draw regression uses GPU vertex shaders");
            gpu.set_vertex_shader(0);gpu.set_vertex_declaration(0);gpu.set_indices(0);gpu.set_stream_source(0,0,0,0);
            // Isolate the following fallback geometry and pretransformed HUD.
            for(auto* d:{static_cast<PcSoftD3D9Device*>(&gpu),&cpu}){
                d->clear(7,0xff000000,1,0);setup(*d);scene_quad(*d,0xff0000ff);quad(*d,0xff00ff00);
            }
            gpu.end_frame();const auto pixels=context.readback(gpu.back_texture());
            const auto center=(24*64+32)*4;
            check(pixels[center]==0&&pixels[center+1]==255&&pixels[center+2]==0&&pixels[center+3]==255,
                "HUD quad starts at vertex zero after nonzero indexed geometry");
            // The software reference's triangle-edge coverage differs from
            // Vulkan; compare stable interiors and background as elsewhere.
            compare_clipped(gpu,cpu,context);
        }
        gpu.release(vb);gpu.release(ib);gpu.release(declaration);gpu.release(shader);context.finish();
    }
    if(had)setenv("OR2_VK_RECORD_WORKERS",previous.c_str(),1);else unsetenv("OR2_VK_RECORD_WORKERS");
}

// More than one chunk: alpha order, state snapshots, clear boundaries
// and both fenced slots must match serial Vulkan.
static void parallel_recording_cases(){
    vulkan::Context::set_recording_workers(2);
    {vulkan::Context configured(1,1,false);check(configured.recording_stats().workers==2,"Startup recording override applies without environment writes");}
    vulkan::Context::set_recording_workers(-1);
    const auto* old=std::getenv("OR2_VK_RECORD_WORKERS");const bool had=old;const std::string previous=old?old:"";
    auto render=[&](unsigned workers){
        setenv("OR2_VK_RECORD_WORKERS",std::to_string(workers).c_str(),1);
        vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,64,48,false);setup(gpu);
        gpu.set_render_state(RS_ZENABLE,0);gpu.set_render_state(RS_ZWRITEENABLE,0);
        gpu.set_render_state(RS_ALPHABLENDENABLE,1);gpu.set_render_state(RS_SRCBLEND,5);gpu.set_render_state(RS_DESTBLEND,6);
        for(unsigned frame=0;frame<6;++frame){
            gpu.begin_frame();gpu.clear(7,0xff000000,1,0);
            for(unsigned draw=0;draw<1050;++draw){
                if(draw==513)gpu.clear(1,0xff112233,1,0);
                const unsigned colours[]{0x31ff0000,0x6300ff00,0x470000ff};scene_quad(gpu,colours[(draw+frame)%3]);
            }
            gpu.end_frame();context.submit();
        }
        auto pixels=context.readback(gpu.back_texture());const auto stats=context.recording_stats();
        check(stats.workers==workers,"Recording worker count applies");
        if(workers){check(stats.draws==6300&&stats.batches>40,"Large draw lists execute through secondary chunks");
            for(unsigned i=0;i<workers;++i)check(stats.worker_draws[i]>0,"Every configured recording worker receives jobs");}
        return pixels;
    };
    const auto serial=render(0);const auto parallel=render(4);
    check(serial==parallel,"Multi-chunk blended pixels match serial Vulkan byte-for-byte");
    if(had)setenv("OR2_VK_RECORD_WORKERS",previous.c_str(),1);else unsetenv("OR2_VK_RECORD_WORKERS");
}

// A steady-state driver workload: alternating live materials, matrix
// updates, native indexed draws and repeated unbind/bind calls. Fences and
// pipeline warmup are excluded from the CPU recording interval.
static int record_benchmark(){
    if(!exe_image_autoload())throw std::runtime_error("Benchmark requires OR2_EXE");
    vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,64,48,false);
    gpu.set_draw_profiling(false); // match native production, with the overlay counters retained
    const bool materials=std::getenv("OR2_VK_BENCH_MATERIALS")!=nullptr;
    gpu.set_render_state(RS_CULLMODE,CULL_NONE);gpu.set_render_state(RS_LIGHTING,0);
    gpu.set_render_state(RS_ZENABLE,0);gpu.set_render_state(RS_ZWRITEENABLE,0);
    gpu.set_texture_stage_state(0,1,2);gpu.set_texture_stage_state(0,2,2);
    gpu.set_texture_stage_state(0,4,2);gpu.set_texture_stage_state(0,5,2);
    struct P {float x,y,z,w;};const P vertices[]{{-.7f,-.7f,.5f,1},{.7f,-.7f,.5f,1},{-.7f,.7f,.5f,1},{.7f,.7f,.5f,1}};
    const std::uint16_t indices[]{0,1,2,2,1,3};
    const auto vb=gpu.create_vertex_buffer(sizeof vertices,0,0,0),ib=gpu.create_index_buffer(sizeof indices,0,0,0);
    std::memcpy(gpu.lock(vb,0,sizeof vertices,0),vertices,sizeof vertices);gpu.unlock(vb);
    std::memcpy(gpu.lock(ib,0,sizeof indices,0),indices,sizeof indices);gpu.unlock(ib);
    const PcVertexElement elements[]{{0,0,3,0,0,0},{PcDeclEndStream,0,17,0,0,0}};
    gpu.set_vertex_declaration(gpu.create_vertex_declaration(elements));
    const auto tokens=link_vertex_shader_40e140(8);gpu.set_vertex_shader(gpu.create_vertex_shader(tokens.data()));
    gpu.set_stream_source(0,vb,0,sizeof(P));gpu.set_indices(ib);
    for(unsigned row=0;row<4;++row){float c[4]{};c[row]=1;gpu.set_vertex_shader_constant_f(64+row,c,1);}
    const float one[]{1,1,1,1};gpu.set_vertex_shader_constant_f(0,one,1);gpu.set_vertex_shader_constant_f(8,one,1);
    std::array<unsigned,256> textures{};
    for(unsigned i=0;i<textures.size();++i){textures[i]=gpu.create_texture(1,1,1,0,21,0);const auto surface=gpu.get_surface_level(textures[i],0);
        unsigned pitch=0;auto* rgba=gpu.lock_rect(surface,pitch);rgba[0]=i;rgba[1]=255-i;rgba[2]=127;rgba[3]=255;gpu.unlock_rect(surface);
        gpu.set_texture(0,textures[i]);gpu.draw_indexed_primitive(4,0,0,4,0,2);gpu.release(surface);}
    unsigned mesh_count=1;if(const auto* n=std::getenv("OR2_VK_BENCH_MESHES"))mesh_count=std::clamp(unsigned(std::strtoul(n,nullptr,10)),1u,4096u);
    std::vector<std::pair<unsigned,unsigned>> meshes{{vb,ib}};
    for(unsigned i=1;i<mesh_count;++i){
        const auto v=gpu.create_vertex_buffer(sizeof vertices,0,0,0),ix=gpu.create_index_buffer(sizeof indices,0,0,0);
        std::memcpy(gpu.lock(v,0,sizeof vertices,0),vertices,sizeof vertices);gpu.unlock(v);
        std::memcpy(gpu.lock(ix,0,sizeof indices,0),indices,sizeof indices);gpu.unlock(ix);
        meshes.emplace_back(v,ix);
    }
    context.finish();
    std::uint64_t ns=0,allocated=0,reused=0;constexpr unsigned frames=40,warm=8;
    unsigned draws=1000;if(const auto* n=std::getenv("OR2_VK_BENCH_DRAWS"))draws=std::clamp(unsigned(std::strtoul(n,nullptr,10)),128u,12000u);
    const bool temporal=std::getenv("OR2_VK_BENCH_FSR")!=nullptr;
    if(temporal)check(gpu.set_fsr({outrun::enhancements::FsrVersion::Fsr31,outrun::enhancements::FsrQuality::NativeAA,false,.2f}),"Benchmark FSR activates");
    std::vector<unsigned> entries(draws);const float world[]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    for(unsigned frame=0;frame<frames+warm;++frame){
        context.finish();const auto a=context.descriptor_sets_allocated,b=context.descriptor_sets_reused;
        const auto begin=std::chrono::steady_clock::now();gpu.begin_frame();gpu.clear(7,0xff000000,1,0);
        for(unsigned i=0;i<draws;++i){
            // NULL is a normal old binding, not destruction of a GPU object.
            if(materials){
                // Interleave opaque/transparent/depth states like a real
                // scene. Opaque source alpha keeps the resulting image equal.
                gpu.set_render_state(RS_ZENABLE,i&1u);gpu.set_render_state(RS_ZFUNC,4);
                gpu.set_render_state(RS_ALPHABLENDENABLE,(i>>1)&1u);
                gpu.set_render_state(RS_SRCBLEND,2);gpu.set_render_state(RS_DESTBLEND,1);
            }
            const auto& mesh=meshes[(i*17u)%meshes.size()];
            gpu.set_stream_source(0,mesh.first,0,sizeof(P));gpu.set_indices(mesh.second);
            gpu.set_texture(0,0);gpu.set_texture(0,textures[i%(mesh_count>1?textures.size():16)]);
            const float row[]{1,0,0,float(i%10)*.002f};gpu.set_vertex_shader_constant_f(64,row,1);
            if(temporal)outrun::enhancements::fsr_queue_entry(&entries[i],world,1,i,2,3);
            const outrun::enhancements::FsrDrawScope identity(&entries[i],0,0,0);
            gpu.draw_indexed_primitive(4,0,0,4,0,2);
        }
        gpu.end_frame();const auto end=std::chrono::steady_clock::now();
        if(frame>=warm){ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(end-begin).count();
            allocated+=context.descriptor_sets_allocated-a;reused+=context.descriptor_sets_reused-b;}
    }
    context.finish();check(gpu.native_vertex_draws>=std::uint64_t(frames+warm)*draws,"Benchmark executes native GPU vertices");
    std::printf("record-benchmark: draws=%u frames=%u CPU-record=%.6fms allocated=%.1f reused=%.1f\n",draws,frames,double(ns)/frames/1e6,double(allocated)/frames,double(reused)/frames);
    std::printf("record-materials: interleaved=%u histogram-states=%zu\n",unsigned(materials),gpu.dip_states.size());
    std::printf("material-cache: hits=%llu misses=%llu\n",(unsigned long long)VulkanVertexTestAccess::pipeline_hits(gpu),(unsigned long long)VulkanVertexTestAccess::pipeline_misses(gpu));
    const auto pixels=context.readback(gpu.back_texture());std::uint64_t pixel_hash=0xcbf29ce484222325ull;
    for(auto byte:pixels)pixel_hash=(pixel_hash^byte)*0x100000001b3ull;
    std::printf("resource-benchmark: meshes=%u pixel-hash=%llu native-draws=%llu\n",mesh_count,
        static_cast<unsigned long long>(pixel_hash),static_cast<unsigned long long>(gpu.native_vertex_draws));
    const auto stats=context.recording_stats();
    std::printf("record-workers: fsr=%u workers=%u draws=%llu batches=%llu wait=%.6fms worker-draws=%llu,%llu,%llu,%llu tail=%llu\n",unsigned(temporal),stats.workers,
        (unsigned long long)stats.draws,(unsigned long long)stats.batches,double(stats.wait_ns)/(frames+warm)/1e6,
        (unsigned long long)stats.worker_draws[0],(unsigned long long)stats.worker_draws[1],(unsigned long long)stats.worker_draws[2],(unsigned long long)stats.worker_draws[3],(unsigned long long)stats.caller_draws);
    return 0;
}


// Sky Glow and reflections resume the same target repeatedly. Check both
// reuse and exact face/mip/depth/temporal attachments, including retirement.

static int surface_benchmark(){
    vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,1280,720,false);
    const auto cube=gpu.create_cube_texture(1024,1,1,21,0);
    const auto depth=gpu.create_depth_stencil_surface(1024,1024,75,0,0,0);
    const auto half=gpu.create_texture(1920,1080,1,1,21,0),quarter=gpu.create_texture(960,540,1,1,21,0);
    for(bool glow:{false,true}){
        constexpr unsigned frames=80;double elapsed=0;
        for(unsigned frame=0;frame<frames+8;++frame){
            const auto begin=std::chrono::steady_clock::now();
            if(!glow){
                gpu.set_depth_stencil_surface(depth);
                for(unsigned face=0;face<6;++face){const auto surface=gpu.get_cube_map_surface(cube,face,0);
                    gpu.set_render_target(0,surface);gpu.release(surface);}
            }else{
                gpu.set_depth_stencil_surface(0);
                for(auto texture:{half,quarter,half,quarter}){const auto surface=gpu.get_surface_level(texture,0);
                    gpu.set_render_target(0,surface);gpu.release(surface);}
            }
            gpu.set_render_target(0,PcSoftD3D9Device::BackBuffer);gpu.set_depth_stencil_surface(PcSoftD3D9Device::DepthBuffer);
            const auto end=std::chrono::steady_clock::now();
            if(frame>=8)elapsed+=std::chrono::duration<double,std::milli>(end-begin).count();
        }
        std::printf("surface-benchmark glow=%u frames=%u ms-per-frame=%.6f\n",unsigned(glow),frames,elapsed/frames);
    }
    gpu.release(cube);gpu.release(depth);gpu.release(half);gpu.release(quarter);
    return 0;
}
static void gpu_target_storage_cases(){
    vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,64,48,false);
    const auto cube=gpu.create_cube_texture(64,2,1,21,0);
    const auto depth=gpu.create_depth_stencil_surface(64,64,75,0,0,0);
    auto surface=gpu.get_cube_map_surface(cube,0,0);
    check(VulkanVertexTestAccess::staging_bytes(gpu,surface)==0,"A GPU surface allocates staging only when locked");
    check(VulkanVertexTestAccess::staging_bytes(gpu,depth)==0,"A GPU depth surface needs no CPU staging before lock");
    gpu.set_depth_stencil_surface(depth);gpu.set_render_target(0,surface);
    check(VulkanVertexTestAccess::consistent(gpu),"GPU depth metadata accepts matching colour/depth dimensions");
    gpu.release(surface);
    gpu.set_depth_stencil_surface(0);
    for(unsigned face=0;face<6;++face)for(unsigned level=0;level<2;++level){
        surface=gpu.get_cube_map_surface(cube,face,level);gpu.set_render_target(0,surface);
        check(VulkanVertexTestAccess::consistent(gpu),"Depthless GPU targets support every cube face and mip");
        check(VulkanVertexTestAccess::scratch_bytes(gpu)==0,"Depthless GPU passes allocate no CPU depth/stencil scratch");
        gpu.release(surface);
    }
    surface=gpu.get_cube_map_surface(cube,0,1);unsigned pitch=0;
    auto* bytes=gpu.lock_rect(surface,pitch);check(bytes&&pitch==128,"Lazy cube staging retains the exact mip pitch");
    bytes[0]=0x12;bytes[1]=0x34;bytes[2]=0x56;bytes[3]=0x78;gpu.unlock_rect(surface);
    check(VulkanVertexTestAccess::staging_bytes(gpu,surface)==32u*32u*4u,"Lock allocates just the selected surface");
    gpu.set_depth_stencil_surface(depth);
    check(!VulkanVertexTestAccess::consistent(gpu),"GPU metadata rejects mismatched depth and mip sizes");
    gpu.set_depth_stencil_surface(0);gpu.release(surface);
    gpu.set_render_target(0,PcSoftD3D9Device::BackBuffer);gpu.set_depth_stencil_surface(PcSoftD3D9Device::DepthBuffer);
    check(VulkanVertexTestAccess::consistent(gpu),"Returning to the back buffer restores compatible depth metadata");
    gpu.release(cube);gpu.release(depth);context.finish();
}



// MAXANISOTROPY is sticky D3D9 state, not an instruction to enable filtering.
// A road may leave 16 behind when the next material requests point/linear sampling.
static void sampler_filter_cases(){
    vulkan::Context context(64,48,false);VulkanD3D9Device gpu(context,64,48,false);setup(gpu);
    std::array<std::uint32_t,14> state{};state[SAMP_ADDRESSU]=state[SAMP_ADDRESSV]=state[SAMP_ADDRESSW]=1;
    state[SAMP_MIPFILTER]=2;
    for(unsigned filter:{1u,2u}){
        state[SAMP_MINFILTER]=state[SAMP_MAGFILTER]=filter;state[SAMP_MAXANISOTROPY]=1;
        const auto ordinary=context.sampler(state,5);state[SAMP_MAXANISOTROPY]=16;
        check(context.sampler(state,5)==ordinary,"Point and linear samplers ignore retained MAXANISOTROPY");
    }
    const auto texture=gpu.create_texture(16,16,1,0,21,0),surface=gpu.get_surface_level(texture,0);unsigned pitch=0;
    auto* pixels=gpu.lock_rect(surface,pitch);check(pixels&&pitch>=64,"Sampler regression texture lock");
    for(unsigned y=0;y<16;++y)for(unsigned x=0;x<16;++x){auto* p=pixels+y*pitch+x*4;p[0]=(x^y)&1?255:0;p[1]=x*17;p[2]=y*17;p[3]=255;}gpu.unlock_rect(surface);
    gpu.set_texture(0,texture);gpu.set_texture_stage_state(0,2,2);gpu.set_texture_stage_state(0,5,2);
    struct U{float x,y,z,w;unsigned colour;float u,v;};
    const U vertices[]{{4,3,.5f,1,~0u,0,0},{60,3,.5f,1,~0u,8,0},{4,45,.5f,1,~0u,0,2},{60,45,.5f,1,~0u,8,2}};
    for(unsigned filter:{1u,2u}){
        gpu.set_sampler_state(0,SAMP_MINFILTER,filter);gpu.set_sampler_state(0,SAMP_MAGFILTER,filter);
        std::vector<std::uint8_t> baseline;
        for(unsigned maximum:{1u,16u}){
            gpu.set_sampler_state(0,SAMP_MAXANISOTROPY,maximum);gpu.clear(7,0xff000000,1,0);gpu.set_fvf(0x144);gpu.draw_primitive_up(5,2,vertices,sizeof(U));
            const auto image=context.readback(gpu.back_texture());if(maximum==1)baseline=image;
            else check(image==baseline,"Point/linear image is unaffected by a previous material's anisotropy");
        }
    }
    state[SAMP_MINFILTER]=3;state[SAMP_MAGFILTER]=2;state[SAMP_MAXANISOTROPY]=1;
    const auto low=context.sampler(state,5);state[SAMP_MAXANISOTROPY]=16;
    check(context.sampler(state,5)!=low,"Explicit anisotropic filtering keeps its requested maximum");
    gpu.set_texture(0,0);gpu.release(surface);gpu.release(texture);context.finish();
}

int main(int argc,char** argv){try{
    if(argc==2&&std::strcmp(argv[1],"--sampler-filters")==0){sampler_filter_cases();std::printf("Sampler filter regression: %u checks passed\n",checks);return 0;}
    sampler_filter_cases();
    if(argc==2&&std::strcmp(argv[1],"--draw-catalogue-warmup")==0){
        if(!exe_image_autoload()){std::puts("Draw catalogue check requires OR2_EXE (owned EXE/cache)");return 77;}
        draw_catalogue_warmup_cases();return 0;
    }
    if(argc==2&&std::strcmp(argv[1],"--profile-warmup")==0){profile_warmup_cases();return 0;}
    // The dedicated warm-up case covers this catalogue once per cache state.
    // Other tests create many isolated devices for unrelated rendering checks.
    setenv("OR2_PS5_VK_SKIP_PROFILE_WARMUP","1",1);
    if(argc==2&&std::strcmp(argv[1],"--surface-benchmark")==0)return surface_benchmark();
    if(argc==2&&std::strcmp(argv[1],"--surface-storage")==0){gpu_target_storage_cases();std::printf("surface-storage checks=%u\n",checks);return 0;}
    gpu_target_storage_cases();
    traffic_shadow_coverage_cases();
    traffic_shadow_overlap_cases();
    retail_traffic_shadow_union_cases();
    arcade_vertex_fog_cases();
    if(argc==2&&std::strcmp(argv[1],"--pipeline-benchmark")==0)return pipeline_lookup_benchmark();
    pipeline_lookup_cases();
    if(argc==2&&std::strcmp(argv[1],"--release-benchmark")==0)return release_benchmark();
    if(argc==2&&std::strcmp(argv[1],"--benchmark")==0)return record_benchmark();
    if(argc==2&&std::strcmp(argv[1],"--rhw-benchmark")==0)return rhw_benchmark();
    occlusion_coverage_cases();
    presentation_resolution_cases();
    rhw_upload_cases();
    ClipParity clipping;clipping.run(argc==2&&std::strcmp(argv[1],"--clip-benchmark")==0);
    if(argc==2&&std::strcmp(argv[1],"--clip-benchmark")==0)return 0;
    mixed_draw_offset_cases();
    parallel_recording_cases();
    transparency_cases();
    persistent_descriptor_cases();
    pipeline_cache_cases();
    std::vector<VkDisplayModePropertiesKHR> modes(4);
    modes[0].parameters={{3840,2160},119880};modes[1].parameters={{1920,1080},119880};
    modes[2].parameters={{2560,1440},59940};modes[3].parameters={{1920,1080},59940};
    auto mode=vulkan::select_display_mode(modes,1280,720);
    check(mode.parameters.visibleRegion.width==1920&&mode.parameters.refreshRate==59940,"Unordered native modes choose 1080p60 for 720p compositor");
    mode=vulkan::select_display_mode(modes,2560,1600);
    check(mode.parameters.visibleRegion.width==3840,"Scanout must fit both compositor dimensions");
    mode=vulkan::select_display_mode(modes,7680,4320);
    check(mode.parameters.visibleRegion.width==3840,"Largest scanout fallback for oversized compositor");
    bool invalid=false;try{vulkan::select_display_mode({},1280,720);}catch(const std::exception&){invalid=true;}
    check(invalid,"Empty display mode list fails explicitly");
    VulkanDisplay display;std::string error;check(display.open(64,48,error),error.c_str());auto& context=display.context();
    VulkanD3D9Device gpu(context,64,48,true);PcSoftD3D9Device cpu(64,48);   // frame queries on: pixels_shaded is checked below
    setup(gpu);setup(cpu);
    for(unsigned cull:{CULL_NONE,CULL_CW,CULL_CCW}){
        for(PcSoftD3D9Device* d:{static_cast<PcSoftD3D9Device*>(&gpu),&cpu}){
            d->set_render_state(RS_CULLMODE,cull);d->clear(7,0xff000000,1,0);quad(*d,0xffff0000);
        }compare(gpu,cpu,context);
    }
    for(PcSoftD3D9Device* d:{static_cast<PcSoftD3D9Device*>(&gpu),&cpu}){
        setup(*d);d->clear(7,0xff000000,1,0);quad(*d,0xffff0000,0.3f);quad(*d,0xff00ff00,0.7f);
        d->set_render_state(RS_ALPHABLENDENABLE,1);d->set_render_state(RS_SRCBLEND,5);d->set_render_state(RS_DESTBLEND,6);quad(*d,0x800000ff,0.2f);
    }compare(gpu,cpu,context);
    for(PcSoftD3D9Device* d:{static_cast<PcSoftD3D9Device*>(&gpu),&cpu}){
        d->set_render_state(RS_ALPHABLENDENABLE,0);d->clear(7,0xff000000,1,0);
        d->set_render_state(52,1);d->set_render_state(55,3);d->set_render_state(57,7);d->set_render_state(RS_COLORWRITEENABLE,0);
        quad(*d,0xffff0000);d->set_render_state(55,1);d->set_render_state(56,CMP_EQUAL);d->set_render_state(RS_COLORWRITEENABLE,15);
        quad(*d,0xff00ff00);d->set_render_state(52,0);
    }compare(gpu,cpu,context);
    for(PcSoftD3D9Device* d:{static_cast<PcSoftD3D9Device*>(&gpu),&cpu}){
        d->set_render_state(RS_ALPHATESTENABLE,1);d->set_render_state(RS_ALPHAFUNC,CMP_GREATER);d->set_render_state(RS_ALPHAREF,128);
        d->clear(7,0xff000000,1,0);quad(*d,0x7fff0000);quad(*d,0xff00ff00);
    }compare(gpu,cpu,context);
    for(PcSoftD3D9Device* d:{static_cast<PcSoftD3D9Device*>(&gpu),&cpu})d->set_render_state(RS_ALPHATESTENABLE,0);
    for(PcSoftD3D9Device* d:{static_cast<PcSoftD3D9Device*>(&gpu),&cpu}){
        d->set_render_state(RS_FOGENABLE,1);d->set_render_state(RS_FOGTABLEMODE,3);d->set_render_state(RS_FOGSTART,u(0.f));d->set_render_state(RS_FOGEND,u(2.f));
        d->set_render_state(RS_FOGCOLOR,0xff0000ff);d->clear(7,0xff000000,1,0);quad(*d,0xffff0000);d->set_render_state(RS_FOGENABLE,0);
    }compare(gpu,cpu,context);
    if(exe_image_autoload()){
        indexed_cases(gpu,context);
        // Bytecode comes only from the user's verified image. Both PS versions
        // and multi-blob specialization are compared to the recovered CPU code.
        for(unsigned version:{0xffff0101u,0xffff0104u})for(unsigned count:{1u,2u}){
            std::vector<unsigned> tokens{version};
            for(unsigned index=0;index<count;++index){const unsigned wanted=version==0xffff0101u?index:2+index;
                for(std::size_t i=0;i<PcShaderBlobCount;++i){const auto& b=PcShaderBlobs[i];if(b.version==version&&b.index==wanted){
                    tokens.insert(tokens.end(),PcShaderBlobTokens+b.token_offset,PcShaderBlobTokens+b.token_offset+b.token_count);break;}}}
            tokens.push_back(0xffff);
#ifdef OR2_PS5_FSR
            check(gpu.set_fsr({outrun::enhancements::FsrVersion::Fsr31,outrun::enhancements::FsrQuality::NativeAA,false,.2f}),"FSR accepts recovered pixel programs");
            gpu.set_fsr_camera(.1f,1000.f,1.f,true);gpu.begin_frame();
#endif
            for(PcSoftD3D9Device* d:{static_cast<PcSoftD3D9Device*>(&gpu),&cpu}){
                auto shader=d->create_pixel_shader(tokens.data());check(shader!=0,"Recovered pixel program creation");d->set_pixel_shader(shader);
                d->clear(7,0xff000000,1,0);quad(*d,0xff336699);d->set_pixel_shader(0);d->release(shader);
            }
#ifdef OR2_PS5_FSR
            gpu.end_frame();
#endif
            compare(gpu,cpu,context);
#ifdef OR2_PS5_FSR
            check(gpu.set_fsr({}),"Recovered pixel program test restores legacy renderer");gpu.begin_frame();
#endif
        }
        std::puts("Recovered PS 1.1/1.4 specialization: tested with verified user EXE");
    }else std::puts("Recovered PS 1.1/1.4 bytecode cases skipped: set OR2_EXE to your supported EXE/cache");
    unsigned sampled[2]{},surfaces[2]{};unsigned device_index=0;
    for(PcSoftD3D9Device* d:{static_cast<PcSoftD3D9Device*>(&gpu),&cpu}){
        sampled[device_index]=d->create_texture(2,2,2,0,21,0);surfaces[device_index]=d->get_surface_level(sampled[device_index],1);
        unsigned pitch=0;auto* p=d->lock_rect(surfaces[device_index],pitch);check(p&&pitch>=4,"Mip surface lock");
        p[0]=0x33;p[1]=0x66;p[2]=0x99;p[3]=255;d->unlock_rect(surfaces[device_index]);
        d->set_texture(0,sampled[device_index++]);d->set_texture_stage_state(0,2,2);d->set_texture_stage_state(0,5,2);
        d->set_sampler_state(0,SAMP_MAXMIPLEVEL,1);d->set_sampler_state(0,SAMP_MIPFILTER,2);
        d->clear(7,0xff000000,1,0);quad(*d,0xffffffff);
    }compare(gpu,cpu,context);
    device_index=0;
    for(PcSoftD3D9Device* d:{static_cast<PcSoftD3D9Device*>(&gpu),&cpu}){
        unsigned pitch=0;auto* p=d->lock_rect(surfaces[device_index],pitch);p[0]=255;p[1]=0;p[2]=0;p[3]=255;d->unlock_rect(surfaces[device_index]);
        d->clear(7,0xff000000,1,0);quad(*d,0xffffffff);
        d->set_texture(0,0);d->set_sampler_state(0,SAMP_MAXMIPLEVEL,0);d->set_sampler_state(0,SAMP_MIPFILTER,0);
        d->release(surfaces[device_index]);d->release(sampled[device_index++]);setup(*d);
    }compare(gpu,cpu,context);
    for(unsigned address:{5u,4u}){
        for(PcSoftD3D9Device* d:{static_cast<PcSoftD3D9Device*>(&gpu),&cpu}){
            auto t=d->create_texture(1,1,1,0,21,0);auto s=d->get_surface_level(t,0);unsigned pitch=0;auto* p=d->lock_rect(s,pitch);
            p[0]=255;p[1]=0;p[2]=0;p[3]=255;d->unlock_rect(s);d->set_texture(0,t);
            d->set_texture_stage_state(0,2,2);d->set_texture_stage_state(0,5,2);d->set_sampler_state(0,SAMP_ADDRESSU,address);d->set_sampler_state(0,SAMP_ADDRESSV,address);
            d->set_sampler_state(0,SAMP_BORDERCOLOR,0xff663399);
            struct U {float x,y,z,w;unsigned colour;float u,v;};
            const U v[]{{4,3,.5f,1,0xffffffff,-2,-2},{60,3,.5f,1,0xffffffff,-2,-2},{4,45,.5f,1,0xffffffff,-2,-2},{60,45,.5f,1,0xffffffff,-2,-2}};
            d->clear(7,0xff000000,1,0);d->set_fvf(0x144);d->draw_primitive_up(5,2,v,sizeof(U));d->set_texture(0,0);d->release(s);d->release(t);
            d->set_sampler_state(0,SAMP_ADDRESSU,1);d->set_sampler_state(0,SAMP_ADDRESSV,1);d->set_sampler_state(0,SAMP_BORDERCOLOR,0);setup(*d);
        }compare(gpu,cpu,context);
    }
    {   // Destroy a surface's parent while its image is recorded/in flight.
        context.finish();
        const auto t=gpu.create_texture(8,8,1,1,21,0),s=gpu.get_surface_level(t,0);
        const auto z=gpu.create_depth_stencil_surface(8,8,75,0,0,0);
        gpu.set_render_target(0,s);gpu.set_depth_stencil_surface(z);
        gpu.clear(7,0xff123456,1,0);
        std::weak_ptr<vulkan::Image> image=VulkanVertexTestAccess::image(gpu,t);
        std::weak_ptr<vulkan::Image> depth=VulkanVertexTestAccess::depth(gpu,z);
        gpu.add_ref(t);gpu.release(t);
        check(VulkanVertexTestAccess::cached(gpu,t),"Live reference release preserves the Vulkan image");
        gpu.release(t);gpu.release(s);gpu.release(z);
        gpu.set_render_target(0,PcSoftD3D9Device::BackBuffer);
        gpu.set_depth_stencil_surface(PcSoftD3D9Device::DepthBuffer);
        check(!VulkanVertexTestAccess::cached(gpu,t)&&!VulkanVertexTestAccess::cached(gpu,z),"Surface parent and depth removed from Vulkan caches");
        check(!image.expired()&&!depth.expired(),"Recorded GPU resources survive D3D destruction");
        context.submit();
        gpu.clear(7,0xff000000,1,0);context.submit();
        // Reusing the first slot waits its fence, destroys framebuffers, then
        // releases retained images. The second slot uses only the back buffer.
        context.commands();
        check(image.expired()&&depth.expired(),"GPU images are destroyed after their frame slot retires");
    }
    for(unsigned cycle=0;cycle<50;++cycle){
        auto t=gpu.create_cube_texture(16,2,1,21,0);auto s=gpu.get_cube_map_surface(t,cycle%6,1);
        auto depth=gpu.create_depth_stencil_surface(8,8,75,0,0,0);
        gpu.set_render_target(0,s);gpu.set_depth_stencil_surface(depth);gpu.release(s);gpu.release(depth);gpu.release(t);
        gpu.clear(7,0xff123456,1,0);gpu.set_render_target(0,PcSoftD3D9Device::BackBuffer);gpu.set_depth_stencil_surface(PcSoftD3D9Device::DepthBuffer);
        check(gpu.live_objects()==0,"Reflection targets release D3D resources before the GPU fence");
    }
    // Render a cube face, then sample it at a later draw in the same submission.
    auto cube=gpu.create_cube_texture(16,1,1,21,0);auto face=gpu.get_cube_map_surface(cube,0,0);
    auto depth=gpu.create_depth_stencil_surface(16,16,75,0,0,0);gpu.set_render_target(0,face);gpu.set_depth_stencil_surface(depth);
    gpu.clear(7,0xff336699,1,0);gpu.set_render_target(0,PcSoftD3D9Device::BackBuffer);gpu.set_depth_stencil_surface(PcSoftD3D9Device::DepthBuffer);
    gpu.set_texture(0,cube);gpu.set_texture_stage_state(0,2,2);gpu.set_texture_stage_state(0,5,2);
    struct T {float x,y,z,w;unsigned c;float u,v,t;};
    const T v[]{{4,3,.5f,1,0xffffffff,1,0,0},{60,3,.5f,1,0xffffffff,1,0,0},{4,45,.5f,1,0xffffffff,1,0,0},{60,45,.5f,1,0xffffffff,1,0,0}};
    gpu.clear(7,0xff000000,1,0);gpu.set_fvf(0x10144);gpu.draw_primitive_up(5,2,v,sizeof(T));
    auto pixels=context.readback(gpu.back_texture());check(pixels[(24*64+32)*4]==0x33&&pixels[(24*64+32)*4+1]==0x66&&pixels[(24*64+32)*4+2]==0x99,"Reflection render-to-texture barrier and cube sampling");
    gpu.set_texture(0,0);gpu.release(face);gpu.release(depth);gpu.release(cube);setup(gpu);
    // Interleaved materials reuse immutable descriptors, including sampler
    // changes. Texture writes still take effect on a cache hit; retiring the
    // command buffer invalidates all cached sets before their pool is reset.
    {
        const auto a=gpu.create_texture(1,1,1,0,21,0),b=gpu.create_texture(1,1,1,0,21,0);
        const auto sa=gpu.get_surface_level(a,0),sb=gpu.get_surface_level(b,0);
        for(auto surface:{sa,sb}){unsigned pitch=0;auto* p=gpu.lock_rect(surface,pitch);
            p[0]=0;p[1]=surface==sb?255:0;p[2]=surface==sa?255:0;p[3]=255;gpu.unlock_rect(surface);}
        gpu.set_texture_stage_state(0,2,2);gpu.set_texture_stage_state(0,5,2);
        gpu.clear(7,0xff000000,1,0);gpu.set_texture(0,a);quad(gpu,0xffffffff);
        gpu.set_texture(0,b);quad(gpu,0xffffffff);
        const auto allocated=context.descriptor_sets_allocated;
        gpu.set_texture(0,a);quad(gpu,0xffffffff);
        check(context.descriptor_sets_allocated==allocated,"Interleaved A B A textures reuse earlier descriptors");
        const auto min_filter=gpu.get_sampler_state(0,SAMP_MINFILTER);
        gpu.set_sampler_state(0,SAMP_MINFILTER,min_filter==2?1:2);quad(gpu,0xffffffff);
        const auto filtered=context.descriptor_sets_allocated;
        check(filtered==allocated+1,"Changed sampler gets a distinct immutable descriptor set");
        gpu.set_sampler_state(0,SAMP_MINFILTER,min_filter);quad(gpu,0xffffffff);
        check(context.descriptor_sets_allocated==filtered,"Returning sampler reuses its earlier descriptor set");
        // Re-upload while A's set exists. Its transition must run before reuse.
        unsigned pitch=0;auto* p=gpu.lock_rect(sa,pitch);p[0]=255;p[1]=0;p[2]=0;p[3]=255;gpu.unlock_rect(sa);
        gpu.set_texture(0,b);quad(gpu,0xffffffff);gpu.set_texture(0,a);quad(gpu,0xffffffff);
        check(context.descriptor_sets_allocated==filtered,"Updated texture content preserves descriptor identity");
        pixels=context.readback(gpu.back_texture());
        check(pixels[(24*64+32)*4+2]==255&&pixels[(24*64+32)*4]==0,"Cached material samples latest uploaded texture contents");
        quad(gpu,0xffffffff);
        check(context.descriptor_sets_allocated==filtered+1,"Retired descriptor pool is never reused in a new recording");
        context.finish();gpu.set_texture(0,0);gpu.release(sa);gpu.release(sb);gpu.release(a);gpu.release(b);setup(gpu);
    }
    // Matrices/material constants move to a new upload slice while texture,
    // buffer and range stay the same. Reuse the set, but bind the new offset.
    gpu.clear(7,0xff000000,1,0);gpu.set_texture_stage_state(0,2,3);gpu.set_texture_stage_state(0,5,3);
    gpu.set_render_state(RS_TEXTUREFACTOR,0xffff0000);quad(gpu,0xffffffff);
    const auto sets_before=context.descriptor_sets_allocated,reused_before=context.descriptor_sets_reused;
    gpu.set_render_state(RS_TEXTUREFACTOR,0xff00ff00);quad(gpu,0xffffffff);
    check(context.descriptor_sets_allocated==sets_before&&context.descriptor_sets_reused>reused_before,"Changed uniform slice reuses dynamic descriptor set");
    // Raw command-buffer users invalidate cached state even if the next D3D
    // draw requests exactly its previously recorded viewport/scissor.
    const auto raw=context.commands();const VkViewport small{0,0,2,2,0,1};const VkRect2D scissor{{0,0},{2,2}};
    vulkan::vkCmdSetViewport(raw,0,1,&small);vulkan::vkCmdSetScissor(raw,0,1,&scissor);
    gpu.set_render_state(RS_TEXTUREFACTOR,0xff0000ff);quad(gpu,0xffffffff);
    pixels=context.readback(gpu.back_texture());check(pixels[(24*64+32)*4+2]==255&&pixels[(24*64+32)*4]==0,"Raw Vulkan state changes restore viewport/scissor and latest dynamic constants");
    setup(gpu);
    gpu.begin_frame();gpu.clear(7,0xff000000,1,0);quad(gpu,0xff00ff00);gpu.end_frame();check(gpu.pixels_shaded>0,"Actual Vulkan occlusion samples counted");
    auto query=gpu.create_occlusion_query();gpu.clear(7,0xff000000,1,0);gpu.query_issue(query,2);quad(gpu,0xffff0000);gpu.query_issue(query,1);
    unsigned samples=0;check(gpu.query_get_data(query,samples)==1,"D3D occlusion results wait for their submission");
    context.finish();check(gpu.query_get_data(query,samples)==0&&samples>0,"D3D occlusion queries use GPU results");
    // Exercise independent back-buffer sizes and the scene/2D resolve boundary.
    const auto resolves_before=gpu.msaa_resolves;
    gpu.resize_back_buffer(128,96);gpu.set_msaa(4);gpu.begin_frame();gpu.clear(7,0xff000000,1,0);scene_quad(gpu,0xff00ff00);gpu.finish_scene();gpu.end_frame();
    check(gpu.msaa_resolves==resolves_before+1,"MSAA scene resolves once");pixels=context.readback(gpu.back_texture());check(pixels[(48*128+64)*4+1]==255,"MSAA resolve preserves scene colour");
    typed_scene_capture(context);
    // Screen-space particles/decal vertices still belong to the 3D scene.
    // They must see the car depth until the explicit scene-to-HUD boundary.
    for(unsigned workers:{0u,2u}){
        vulkan::Context::set_recording_workers(int(workers));
        vulkan::Context depth_context(64,48,false);
        VulkanD3D9Device depth_gpu(depth_context,64,48,false);setup(depth_gpu);depth_gpu.set_msaa(4);
        depth_gpu.set_render_state(RS_ZENABLE,1);depth_gpu.set_render_state(RS_ZWRITEENABLE,1);
        depth_gpu.set_render_state(RS_ZFUNC,2);depth_gpu.begin_frame();depth_gpu.clear(7,0xff000000,1,0);
        scene_quad(depth_gpu,0xff00ff00);
        quad(depth_gpu,0xff0000ff,.8f);   // a projected effect behind the car
        depth_gpu.finish_scene();
        depth_gpu.set_render_state(RS_ZENABLE,0);
        const V hud[]{{0,0,0,1,0xffff0000},{3,0,0,1,0xffff0000},{0,3,0,1,0xffff0000},{3,3,0,1,0xffff0000}};
        depth_gpu.set_fvf(0x44);depth_gpu.draw_primitive_up(5,2,hud,sizeof(V));depth_gpu.end_frame();
        const auto result=depth_context.readback(depth_gpu.back_texture());
        const auto center=(24u*64u+32u)*4u;
        check(result[center+1]==255&&result[center+2]==0,"MSAA projected effects retain car occlusion before the HUD");
        check(result[(1u*64u+1u)*4u]==255,"HUD still draws after the explicit MSAA resolve");
        check(depth_gpu.msaa_resolves==1,"Mixed 3D/RHW/HUD frame resolves MSAA once");
    }
    vulkan::Context::set_recording_workers(-1);
    gpu.set_msaa(1);gpu.set_fxaa(true);gpu.begin_frame();gpu.clear(7,0xff000000,1,0);scene_quad(gpu,0xffff0000);gpu.end_frame();check(gpu.fxaa_passes==1,"FXAA runs over the scene");
    pixels=context.readback(gpu.back_texture());check(pixels[(48*128+64)*4]==255,"FXAA preserves a flat region");
    display.clear();display.pc_frame(gpu.back_texture(),0,0,64,48);check(display.present(error),error.c_str());
    // Menu UI is centred/clipped to 4:3, including an early frontend flush
    // before the car preview. A pretransformed scene pass stays full-width.
    {VulkanD3D9Device ui(context,64,48,false);setup(ui);ui.resize_back_buffer(96,48);ui.set_ui_rect(true,false);
        struct UiVertex {float x,y,z,w;unsigned colour;};
        auto draw_ui=[&](float left,float right){const UiVertex q[]{{left,10,.5f,1,0xffff0000},{right,10,.5f,1,0xffff0000},
            {left,38,.5f,1,0xffff0000},{right,38,.5f,1,0xffff0000}};ui.set_fvf(0x44);ui.draw_primitive_up(5,2,q,sizeof(UiVertex));};
        ui.begin_frame();ui.clear(7,0xff000000,1,0);draw_ui(10,54);
        auto image=context.readback(ui.back_texture());check(image[(24*96+18)*4]==255,"Pretransformed scene retains full viewport before UI boundary");
        ui.begin_frame();ui.clear(7,0xff000000,1,0);ui.finish_scene();draw_ui(10,54);ui.end_frame();
        image=context.readback(ui.back_texture());
        check(image[(24*96+18)*4]==0&&image[(24*96+30)*4]==255,"Early car-menu UI flush preserves centred 4:3 placement");
        ui.set_ui_rect(true,true);ui.begin_frame();ui.clear(7,0xff000000,1,0);ui.finish_scene();draw_ui(-16,0);ui.end_frame();
        image=context.readback(ui.back_texture());check(image[(24*96+4)*4]==255,"Race HUD can occupy the added widescreen margin");
    }
    // The real early car-menu flush is a temporary UI scope, before any
    // finish_scene/MSAA boundary. Hold replay until the caller has left it.
    for(int workers:{0,2})for(unsigned samples:{1u,2u,4u}){
        vulkan::Context::set_recording_workers(workers);
        vulkan::Context menu_context(96,48,false);
        if(!menu_context.samples_available(samples)){std::printf("deferred-menu: MSAA=%u unsupported on this test GPU\n",samples);continue;}
        VulkanD3D9Device menu(menu_context,64,48,false);
        menu.resize_back_buffer(96,48);menu.set_ui_rect(true,false);menu.set_msaa(samples);
        menu.begin_frame();D3D9Relay relay(menu);relay.frame_begun();
        std::promise<void> entered,release;auto go=release.get_future().share();
        relay.enqueue([&]{entered.set_value();go.wait();});entered.get_future().wait();
        relay.clear(7,0xff000000,1,0);relay.set_render_state(RS_CULLMODE,CULL_NONE);relay.set_render_state(RS_ZENABLE,0);
        relay.set_texture_stage_state(0,1,2);relay.set_texture_stage_state(0,2,0);
        relay.set_texture_stage_state(0,4,2);relay.set_texture_stage_state(0,5,0);relay.set_fvf(0x44);
        {outrun::enhancements::UiLayerFlushScope early_ui;
            const V q[]{{10,10,.5f,1,0xffff0000},{54,10,.5f,1,0xffff0000},
                {10,38,.5f,1,0xffff0000},{54,38,.5f,1,0xffff0000}};
            relay.draw_primitive_up(5,2,q,sizeof(V));
        }
        const V scene[]{{0,40,.5f,1,0xff00ff00},{10,40,.5f,1,0xff00ff00},
            {0,46,.5f,1,0xff00ff00},{10,46,.5f,1,0xff00ff00}};
        relay.draw_primitive_up(5,2,scene,sizeof(V));
        relay.enqueue([&]{menu.finish_scene();menu.end_frame();});
        release.set_value();relay.drain();
        const auto pixels=menu_context.readback(menu.back_texture());
        check(pixels[(24*96+18)*4]==0&&pixels[(24*96+30)*4]==255,
            "Deferred early UI preserves centred 4:3 before preview, with MSAA/workers");
        check(pixels[(43*96+4)*4+1]==255,"Scene draw after early UI retains full viewport");
        check(menu.msaa_resolves==(samples>1?1u:0u),"Early UI does not create an extra MSAA resolve");
    }
    vulkan::Context::set_recording_workers(-1);
    // Asymmetric image catches vertical inversion and BGRA/RGBA mistakes.
    const unsigned char image[]{255,0,0,255,0,255,0,255,0,0,255,255,255,255,255,255};display.clear();display.rgba(image,image,2,2,0,0,64,48);
    auto output=context.readback(context.display_target());check(output[(4*64+4)*4]>240&&output[(4*64+4)*4+2]<15,"Display top-left orientation");
    check(output[(43*64+4)*4+2]>240&&output[(43*64+4)*4]<15,"Display bottom-left orientation");check(display.present(error),error.c_str());
    // Native mode omits frame-wide diagnostics while keeping requested game
    // queries functional, including overlaps and a query-reset block boundary.
    VulkanD3D9Device fast(context,64,48,false);setup(fast);setup(cpu);
    fast.begin_frame();fast.clear(7,0xff000000,1,0);quad(fast,0xff00ff00);fast.end_frame();
    cpu.clear(7,0xff000000,1,0);quad(cpu,0xff00ff00);compare(fast,cpu,context);
    check(fast.pixels_shaded==0,"Native mode does not collect frame diagnostic samples");
    fast.begin_frame();fast.clear(7,0xff000000,1,0);quad(fast,0xffff0000);fast.end_frame();
    display.clear();display.pc_frame(fast.back_texture(),0,0,64,48);check(display.present(error),error.c_str());
    output=context.readback(context.display_target());
    check(output[(24*64+32)*4]==255&&output[(24*64+32)*4+1]==0,"Deferred native scene and compositor execute in one submission");
    auto first=fast.create_occlusion_query(),second=fast.create_occlusion_query();
    fast.query_issue(first,2);fast.query_issue(second,2);quad(fast,0xffff0000);fast.query_issue(first,1);
    unsigned a=0,b=0;context.finish();check(fast.query_get_data(first,a)==0&&a>0,"Game query works with frame diagnostics disabled");
    fast.clear(7,0xff000000,1,0);quad(fast,0xff00ff00);fast.query_issue(second,1);
    context.finish();check(fast.query_get_data(second,b)==0&&b>a,"Overlapping query spans submissions");
    const auto counted=context.samples_passed();quad(fast,0xffffffff);context.finish();
    check(context.samples_passed()==counted,"Ending all game queries disables sample counting again");
    fast.query_issue(first,2);fast.query_issue(first,2);for(unsigned k=0;k<300;++k){fast.clear(7,0xff000000,1,0);quad(fast,0xff00ff00);}
    fast.query_issue(first,1);context.finish();check(fast.query_get_data(first,a)==0&&a>0,"Query reset batches span more than 256 draws");
    const auto after=context.samples_passed();quad(fast,0xffffffff);context.finish();
    check(context.samples_passed()==after,"Repeated BEGIN does not keep diagnostic sampling enabled");
    {VulkanD3D9Device particles(context,64,48,false);PcSoftD3D9Device reference(64,48);particle_cases(particles,reference,context);}
    if(std::getenv("OR2_PS5_VK_LINK_ONLY"))check(context.linked_shader_uses()>0,"Directly linked shaders execute the differential rendering cases");
    else if(!vulkan::shaders::prepared_shaders.empty())check(context.prepared_shader_uses()>0,"Offline prepared shaders execute the differential rendering cases");
    std::printf("PS5 Vulkan: differential pixels, particles, pipeline cache, depth/blend/stencil/cull, reflections, occlusion, MSAA, FXAA and display: %u checks passed\n",checks);
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
