#include "platform/pc_scene_services.hpp"
#include "platform/pc_effect_pipeline.hpp"
#include "platform/pc_pmt_loader.hpp"
#include "render/pmt_texture_source.hpp"
#include "render/typed_policy.hpp"
#include "platform/pc_static_material_control.hpp"
#include "platform/pc_native_course.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "platform/render_worker.hpp"
#include "enhancements/texture_packs.hpp"
#include "enhancements/arcade_models.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/pc_pmt_records.hpp"
#include "platform/pmt_bounds_task.hpp"
#include "platform/pc_surface_batch_family.hpp"
#include "platform/performance_trials.hpp"
#include "platform/load_operation_trace.hpp"
#include "platform/pc_file_texture.hpp"   // PcDecodedTextureFile (deferred texture parses)
#include "platform/retail_asset_store.hpp"   // retail_asset_background_job
#include "system/dev_hooks.hpp"
#include "system/port_fault.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <stdexcept>
namespace outrun::platform {
namespace {
using driving::Bytes;
const std::uint8_t* video_bytes(const PcPmtResources& r,std::uint32_t source,std::uint32_t length){
    if(source>r.video_size||length>r.video_size-source)throw std::out_of_range("PMT video section");
    return r.video+source;
}
// Port (DRAW DISTANCE view culling, pc_render_queue.cpp): the farthest vertex from each node's centre
// over every mesh it can draw (all LODs, both passes, every animation frame), read while the buffers'
// sources are still in the object (the loop below replaces them with device handles). 0: unknown.
std::vector<float> node_bounds(const PcPmtResources& r,std::uint32_t o){
    PmtBoundsTask task(r,o);
    while(!task.step(0xffffffffu)){}
    return task.take();
}
std::uint32_t upload(PcSceneServices& device,std::uint32_t buffer,const std::uint8_t* from,std::uint32_t length){
    auto* p=device.lock(buffer,0,length,0);
    if(!p)throw std::runtime_error("PMT buffer Lock failed (the PC would copy through an invalid pointer)");
    std::memcpy(p,from,length);
    device.unlock(buffer);
    return buffer;
}
std::uint32_t immutable_geometry(PcPmtResources& bank,PcSceneServices& device,const std::uint8_t* source,
                                  std::uint32_t length,bool index){
    if(!bank.compatibility_buffer_source||!source||!length)return 0u;
    const auto handle=device.create_immutable_geometry(
        {bank.compatibility_buffer_source,std::size_t(source-bank.source),length},index);
    if(handle){
        ++bank.immutable_buffer_count;
        bank.immutable_buffer_bytes+=length;
    }
    return handle;
}
}
std::vector<float> pmt_node_bounds(const PcPmtResources& r,std::uint32_t object){
    return node_bounds(r,object);
}
namespace {
void prepare_object(PcPmtResources& r,std::uint32_t index,const PcShaderCache* cache){
    using namespace pmt_records;
    if(r.prepared_objects.size()<r.object_count_0c)r.prepared_objects.resize(r.object_count_0c);
    auto& out=r.prepared_objects.at(index).primitives;
    out.clear();
    const auto& s=r.system;
    const auto obj=pmt<PmtObject>(s,0x18u+index*0x3cu);
    const auto nodes=pmt_node_count(s.data(),s.size(),obj);
    u32 count=0;
    for(u32 n=0;n<nodes;++n){
        const auto node=pmt<PmtNode>(s,obj.nodes+n*sizeof(PmtNode));
        for(const auto m:node.mesh)if(m>=0){
            const auto mesh=pmt<PmtMesh>(s,obj.meshes+u32(m)*sizeof(PmtMesh));
            if(mesh.primitives>0){
                const std::uint64_t end=std::uint64_t(mesh.first_primitive)+u32(mesh.primitives);
                if(obj.primitives>s.size()||end>(s.size()-obj.primitives)/sizeof(PmtPrimitive))
                    throw std::out_of_range("PMT prepared primitive span");
                count=std::max(count,u32(end));
            }
        }
    }
    out.reserve(count);
    const auto materials=count?pmt_u32(s,obj.info+0x2cu):0u;
    u32 last_shader=~0u,last_declaration=~0u;bool last_consumer=false;
    auto compact_consumer=[&](u32 record){
        if(!cache||cache->count>cache->entries.size())return false;
        const auto shader=pmt_u32(s,record),declaration=pmt_u32(s,record+4u);
        if(shader==last_shader&&declaration==last_declaration)return last_consumer;
        last_shader=shader;last_declaration=declaration;last_consumer=false;
        const auto program=cache->programs.find(shader);
        if(program==cache->programs.end())return false;
        for(u32 i=0;i<cache->count;++i)if(cache->entries[i].shader==shader&&cache->entries[i].declaration==declaration){
            last_consumer=pc_surface_batch_vertex_family_supported(program->second,cache->declarations[i]);break;
        }
        return last_consumer;
    };
    for(u32 i=0;i<count;++i){
        PcPmtResources::PreparedPrimitive plan{};
        plan.primitive=pmt<PmtPrimitive>(s,obj.primitives+i*sizeof(PmtPrimitive));
        const auto& prim=plan.primitive;
        plan.group=pmt<PmtGroup>(s,obj.groups+prim.group*sizeof(PmtGroup));
        for(u32 pass=0;pass<2;++pass){
            const auto draws=std::max(prim.draws[pass],0);
            if(draws&&(obj.draws>s.size()||std::uint64_t(prim.first_draw[pass])+draws>(s.size()-obj.draws)/sizeof(PmtDraw)))
                throw std::out_of_range("PMT prepared draw span");
            plan.draws[pass].reserve(draws);
            for(int k=0;k<draws;++k){
                const auto dr=pmt<PmtDraw>(s,obj.draws+(prim.first_draw[pass]+u32(k))*sizeof(PmtDraw));
                const auto range=pmt<PmtRange>(s,obj.ranges+dr.range*sizeof(PmtRange));
                const auto shader=obj.shader_records+(materials*prim.group+dr.material)*sizeof(PmtShaderRecord);
                const auto material=obj.materials+dr.material*sizeof(PmtMaterial);
                const auto vertices=plan.group.stride?plan.group.vertex_bytes/plan.group.stride-dr.base_vertex:0u;
                PcPmtResources::PreparedDraw prepared{dr,range,u32(shader),u32(material),vertices};
                if(pass==1u&&plan.group.frames==4&&plan.group.stride==36u&&plan.group.unknown20==0x152u&&
                   plan.group.unknown28==2u&&plan.group.vertex_bytes&&plan.group.vertex_bytes%36u==0u&&
                   plan.group.vertex_bytes/36u<=PcSurfaceBatch::MaxVertices&&index<r.index_sources.size()&&
                   prim.group<r.index_sources[index].size()&&compact_consumer(u32(shader))){
                    auto& source=r.index_sources[index][prim.group];
                    if(source.handle&&source.handle==pmt_u32(s,obj.index_buffers+prim.group*4u)&&source.data&&r.source&&
                       std::uint64_t(16u)+source.offset+source.bytes<=r.source_bytes&&source.data==r.source+16u+source.offset){
                        const PcSurfaceRange original{std::int32_t(dr.base_vertex),vertices,range.start,range.count};
                        const auto domain=plan.group.vertex_bytes/36u;
                        for(std::size_t c=0;c<source.compact.size();++c)if(source.compact[c].matches(source.data,source.bytes,original,domain)){
                            prepared.compact_range=u32(c);break;
                        }
                        if(prepared.compact_range==~0u){
                            PcSurfaceCompactStrip compact;
                            if(compact.initialize(source.data,source.bytes,original,domain)){
                                try{source.compact.push_back(std::move(compact));prepared.compact_range=u32(source.compact.size()-1u);}
                                catch(const std::bad_alloc&){/* Optional preparation retains the original range. */}
                            }
                        }
                    }
                }
                plan.draws[pass].push_back(std::move(prepared));
            }
        }
        out.push_back(std::move(plan));
    }
    if(g_static_material_control&&r.static_material_control)pc_static_material_refresh_links(r,index);
}
}
void pmt_prepare_object(PcPmtResources& r,std::uint32_t index){
    render_worker_fence();pc_native_course_invalidate(r);prepare_object(r,index,nullptr);
}
void pmt_objects_begin_42e490(PcPmtResources& r,PcPmtLoadCursor& c){
    pc_native_course_invalidate(r);
    auto s=r.view();
    r.prepared_objects.clear();
    r.index_sources.clear();
    r.immutable_buffer_count=r.immutable_buffer_bytes=0u;
    r.object_table_20=0x14;
    s.put32(0x14,0x18);        // the PC stores the absolute pointer system+0x18
    r.object_count_0c=s.u32(4);
    c.object_95b230=0;c.offset_95b234=0x18;
    c.object_phase=c.object_group=c.object_frame=c.object_material=0;
    c.bounds_task.reset();
    r.texture_table_24=0;
}
bool pmt_objects_step_sliced(PcPmtResources& r,PcPmtLoadCursor& c,PcSceneServices& device,PcShaderCache& cache,
    const PcShaderGlobals& globals){
    auto s=r.view();
    if(c.object_95b230>=r.object_count_0c)return true;
    const auto o=c.offset_95b234+c.object_95b230*0x3cu;
    s.check(o,0x3c); // fields +04..+38 are relocated by the PC; they stay offsets here
    if(c.object_phase==0u){
        if(r.node_bounds.size()<r.object_count_0c)r.node_bounds.resize(r.object_count_0c);
        try{
            if(g_pmt_bounds_sliced||c.bounds_task){
                if(!c.bounds_task)c.bounds_task=std::make_shared<PmtBoundsTask>(r,o);
                if(!c.bounds_task->step(g_pmt_bounds_sliced?4096u:0xffffffffu))return false;
                r.node_bounds[c.object_95b230]=c.bounds_task->take();c.bounds_task.reset();
            }else{c.bounds_task.reset();r.node_bounds[c.object_95b230]=node_bounds(r,o);}
        }catch(const std::exception&){OR2_PORT_FAULT();c.bounds_task.reset();r.node_bounds[c.object_95b230].clear();}
        c.object_group=c.object_frame=c.object_material=0;c.object_phase=1u;
        return false;
    }
    const auto info=s.u32(o+0x18);
    const auto groups=s.i32(info+0x24);
    while(c.object_group<std::uint32_t(std::max(groups,0))){
        const auto g=c.object_group,group=s.u32(o+0x30)+g*0x2cu;
        if constexpr(render::typed::native_renderer_required){
            // Native draws and shadow casters open the immutable archive. The mutable slots are device handle fields.
            const auto vertex_slots=s.u32(o+0x08)+g*16u;
            for(std::int32_t frame=0,frames=s.i32(group);frame<frames;++frame)s.put32(vertex_slots+std::uint32_t(frame)*4u,0u);
            s.put32(s.u32(o+0x04)+g*4u,0u);
            ++c.object_group;
            continue;
        }
        if(c.object_phase==1u){
            if(c.object_frame<std::uint32_t(std::max(s.i32(group),0))){
                const auto slot=s.u32(o+0x08)+g*16u+c.object_frame*4u;
                const auto source=s.u32(s.u32(slot)+4);
                const auto length=s.u32(group+0x1c);
                auto vb=r.compatibility_buffer_source?immutable_geometry(r,device,video_bytes(r,source,length),length,false):0u;
                if(!vb){
                    vb=device.create_vertex_buffer(length,0,0,1);
                    if(vb)upload(device,vb,video_bytes(r,source,length),length);
                }
                s.put32(slot,vb);
                ++c.object_frame;return false;
            }
            c.object_phase=2u;
        }
        if(c.object_phase==2u){
            const auto slot=s.u32(o+0x04)+g*4u;
            const auto source=s.u32(s.u32(slot)+4);
            const auto length=s.u32(group+0x18);
            s.check(source,length);
            // Some retail index spans alias shader-record storage overwritten
            // later in this same load. Borrow immutable owned source bytes only
            // when they match the exact bytes uploaded now; a changed pre-load
            // source remains an ordinary draw, without another geometry copy.
            const std::uint8_t* immutable=nullptr;
            if(r.source&&std::uint64_t(16u)+source+length<=r.source_bytes&&
                (!length||!std::memcmp(r.source+16u+source,r.system.data()+source,length)))immutable=r.source+16u+source;
            try{
                if(r.index_sources.size()<r.object_count_0c)r.index_sources.resize(r.object_count_0c);
                auto& sources=r.index_sources[c.object_95b230];if(sources.size()<std::size_t(groups))sources.resize(std::size_t(groups));
                sources[g]={0,source,length,immutable};
            }catch(const std::bad_alloc&){r.index_sources.clear();}
            auto ib=immutable_geometry(r,device,immutable,length,true);
            if(!ib){
                ib=device.create_index_buffer(length,0,0x65,1); // D3DFMT_INDEX16, D3DPOOL_MANAGED
                if(ib)upload(device,ib,r.system.data()+source,length);
            }
            s.put32(slot,ib);
            if(c.object_95b230<r.index_sources.size()&&g<r.index_sources[c.object_95b230].size())r.index_sources[c.object_95b230][g].handle=ib;
            c.object_phase=3u;return false;
        }
        if constexpr(!render::typed::native_renderer_required){
            const auto count=s.i32(s.u32(o+0x18)+0x2c);
            if(c.object_material<std::uint32_t(std::max(count,0))){
                const auto k=c.object_material;
                const auto rec=s.u32(o+0x0c)+(std::uint32_t(count)*g+k)*0x18u;
                const auto material=s.u32(o+0x34)+std::uint32_t(k)*0x58u;
                auto object_globals=globals;
                object_globals.arcade_lighting=s.u32(o)==enhancements::ArcadeObjectLightingTag;
                material_setup_40fd70(s.sub(rec,0x18),s.sub(material,0x58),s.sub(group,0x2c),device,cache,object_globals);
                ++c.object_material;return false;
            }
        }
        ++c.object_group;c.object_frame=c.object_material=0;c.object_phase=1u;
    }
    // Only immutable geometry is prepared; live lighting and group shader
    // changes cannot stale this plan. Unsupported legacy fixtures keep decoding.
    if constexpr(!render::typed::native_renderer_required){
        try{prepare_object(r,c.object_95b230,&cache);}
        catch(const std::out_of_range&){OR2_PORT_FAULT();r.prepared_objects[c.object_95b230].primitives.clear();}
    }
    ++c.object_95b230;
    c.object_phase=c.object_group=c.object_frame=c.object_material=0;
    if(c.object_95b230<r.object_count_0c)return false;
    c.offset_95b234+=r.object_count_0c*0x3cu;
    return true;
}
bool pmt_objects_step_42e4f0(PcPmtResources& r,PcPmtLoadCursor& c,PcSceneServices& device,PcShaderCache& cache,
    const PcShaderGlobals& globals){
    const auto object=c.object_95b230;
    do{if(pmt_objects_step_sliced(r,c,device,cache,globals))return true;}
    while(c.object_95b230==object);
    return false;
}
namespace {
bool car_lighting_table(const PcPmtResources& r,std::uint32_t& count,std::uint32_t& start){
    constexpr std::size_t Entry=4u+0x58u+0x58u;
    if(!r.video||r.video_size<12u||std::memcmp(r.video+r.video_size-4u,"OR2L",4)!=0)return false;
    std::memcpy(&count,r.video+r.video_size-12u,4);std::memcpy(&start,r.video+r.video_size-8u,4);
    if(start>r.video_size-12u||std::uint64_t(count)*Entry>r.video_size-12u-start)return false;
    return true;
}
}
bool pmt_has_car_lighting(const PcPmtResources& r){
    std::uint32_t count{},start{};return car_lighting_table(r,count,start);
}
bool pmt_car_lighting(PcPmtResources& r,bool pc){
    pc_native_course_invalidate(r);
    constexpr std::size_t Entry=4u+0x58u+0x58u;
    std::uint32_t count{},start{};if(!car_lighting_table(r,count,start))return false;
    for(std::uint32_t i=0;i<count;++i){
        const std::uint8_t* e=r.video+start+std::size_t(i)*Entry;
        std::uint32_t at;std::memcpy(&at,e,4);
        if(std::size_t(at)+0x58u>r.system.size())continue;
        std::memcpy(r.system.data()+at,e+4u+(pc?0x58u:0u),0x58);
    }
    return true;
}
void pmt_material_shaders_again(PcPmtResources& r,std::uint32_t objects,PcSceneServices& device,PcShaderCache& cache,const PcShaderGlobals& globals){
    pc_native_course_invalidate(r);
    if constexpr(render::typed::native_renderer_required)return;
    auto s=r.view();
    for(std::uint32_t i=0;i<objects&&i<r.object_count_0c;++i){
        const auto o=0x18u+i*0x3cu;
        auto object_globals=globals;
        object_globals.arcade_lighting=s.u32(o)==enhancements::ArcadeObjectLightingTag;
        const auto info=s.u32(o+0x18);
        const std::int32_t groups=s.i32(info+0x24),count=s.i32(info+0x2c);
        for(std::int32_t g=0;g<groups;++g){
            const auto group=s.u32(o+0x30)+std::uint32_t(g)*0x2cu;
            for(std::int32_t k=0;k<count;++k){
                const auto rec=s.u32(o+0x0c)+std::uint32_t(count*g+k)*0x18u;
                const auto material=s.u32(o+0x34)+std::uint32_t(k)*0x58u;
                material_setup_40fd70(s.sub(rec,0x18),s.sub(material,0x58),s.sub(group,0x2c),device,cache,object_globals);
            }
        }
    }
}
void pmt_objects_release(PcPmtResources& r,PcSceneServices& device){
    pc_native_course_invalidate(r);
    r.prepared_objects.clear();
    r.index_sources.clear();
    auto s=r.view();
    for(std::uint32_t k=0;k<r.object_count_0c;++k){
        const auto o=0x18u+k*0x3cu;
        const auto groups=s.i32(s.u32(o+0x18)+0x24);
        for(std::int32_t g=0;g<groups;++g){
            const auto group=s.u32(o+0x30)+std::uint32_t(g)*0x2cu;
            for(std::int32_t m=0;m<s.i32(group);++m){
                const auto slot=s.u32(o+0x08)+std::uint32_t(g)*16u+std::uint32_t(m)*4u;
                if(const auto vb=s.u32(slot)){device.release(vb);s.put32(slot,0);}
            }
            const auto slot=s.u32(o+0x04)+std::uint32_t(g)*4u;
            if(const auto ib=s.u32(slot)){device.release(ib);s.put32(slot,0);}
        }
    }
}
void pmt_textures_begin_42e850(PcPmtResources& r,PcPmtLoadCursor& c){
    auto s=r.view();
    const auto header=c.offset_95b234;
    r.texture_table_24=header;
    s.put32(header,header+4); // absolute pointer on the PC
    c.offset_95b234=header+s.u32(8)*4u+4u;
    r.texture_records_04=c.offset_95b234+0xc;
    c.texture_record_957be0=r.texture_records_04;
    c.texture_95b22c=0;
}
namespace {
render::PmtTextureBankSource texture_bank_source(const PcPmtResources& bank){
    return {{bank.system.data(), bank.system.size()}, {bank.video, bank.video_size}, bank.texture_records_04};
}
// Deferred texture parses (PcPmtResources::deferred_decode) run on the background reader (the Switch: core 1,
// above the arcade texture worker, which could keep a thread of its own priority waiting).
void deferred_decode_queue(std::shared_ptr<PcDecodedTextureFile> f,std::uint32_t slot,
                           std::shared_ptr<render::PreparedPmtMipBudget> budget,render::TextureDecodeRequest request,
                           bool native_file){
    retail_asset_background_job([f,slot,budget=std::move(budget),request,native_file]{
        {std::unique_lock<std::mutex> g(f->lock);if(f->state!=0)return;f->state=1;}
        try{pc_decode_texture_file(*f,!native_file);}catch(...){OR2_PORT_FAULT();f->ok=false;f->error="texture decode failed";}
        if(f->ok&&budget){
            f->native_mip=render::PreparedPmtMip::retain(slot,request,f->bytes,f->texture,budget);
            if(f->native_mip&&OR2_ENV_ON("OR2_TYPED_PMT_MIP_REUSE_CENSUS"))
                std::fprintf(stderr,"[typed pmt prepared mip] cached resource=%u slot=%u\n",f->trace.resource,slot);
        }
        {std::lock_guard<std::mutex> g(f->lock);f->state=2;}f->done.notify_all();});
}
// Whether the D3DX load of this request makes mip levels its file does not have.
bool makes_mip_levels(const PcTextureFileRequest& q){
    if(q.cube||!q.data||q.size<0x80u)return false;
    std::uint32_t height,width,file_levels;std::memcpy(&height,q.data+12,4);std::memcpy(&width,q.data+16,4);std::memcpy(&file_levels,q.data+28,4);
    std::uint32_t chain=1;for(std::uint32_t w=width,h=height;w>1||h>1;w=std::max(1u,w/2),h=std::max(1u,h/2))++chain;
    const std::uint32_t wanted=(q.mip_levels==0u||q.mip_levels==0xffffffffu)?chain:std::min(q.mip_levels,chain);
    return std::max(1u,file_levels)<wanted&&width*height>=256u*256u;
}
}
std::uint32_t pmt_texture_create(PcPmtResources& r,std::uint32_t index,PcSceneServices& device,std::string* source_file,
                                 bool* deferred,bool* native_file){
    auto selected = render::select_pmt_texture(texture_bank_source(r), index,
        enhancements::tweak_on(enhancements::Tweak::WaterMipmaps));
    const auto request = selected.decode_request();
    PcTextureFileRequest q{};
    q.data = request.data;
    q.size = request.size;
    q.width = q.height = ~0u;
    q.pool = q.filter = 1u;
    q.cube = request.cube;
    q.mip_levels = request.mip_levels;
    q.mip_filter = request.mip_filter == render::TextureMipFilter::Copy ? 1u : 3u;
    if(source_file) *source_file = selected.source_name();
    if(r.compatibility_texture_source&&!selected.replacement&&!q.cube&&!makes_mip_levels(q))
        q.archive=r.compatibility_texture_source;
    if constexpr(render::typed::native_renderer_required){
        // The model producer still selects the cube's mip policy for each material.
        // Keep the selected source for explicit live aliases that need the full chain.
        if(q.cube){
            if(selected.replacement){
                q.archive=std::make_shared<const std::vector<std::uint8_t>>(std::move(selected.replacement->dds));
                q.data=q.archive->data();
            }else q.archive=r.compatibility_texture_source;
        }
    }
    PcAuthoredTextureInfo authored;
    const bool native=render::typed::native_renderer_required&&!pc_native_archive_texture(q,authored);
    if(native_file)*native_file=native&&!q.cube;
    if(deferred&&!q.decoded){
        if(r.deferred_decode&&r.deferred_index==index){
            {std::lock_guard<std::mutex> g(r.deferred_decode->lock);if(r.deferred_decode->state!=2u){*deferred=true;return 0u;}}
            if(r.deferred_decode->native_mip)try{r.native_prepared_mips.push_back(std::move(r.deferred_decode->native_mip));}
            catch(const std::bad_alloc&){r.deferred_decode->native_mip.reset();}
            q.decoded=std::move(r.deferred_decode);r.deferred_index=~0u;
        }else if(makes_mip_levels(q)){
            auto f=std::make_shared<PcDecodedTextureFile>();f->trace=load_trace_context();
            f->bytes=std::make_shared<const std::vector<std::uint8_t>>(q.data,q.data+q.size);
            f->request=q;f->request.data=f->bytes->data();
            auto decode_request=request;decode_request.data=f->bytes->data();
            r.deferred_decode=f;r.deferred_index=index;
            deferred_decode_queue(std::move(f),index,native?nullptr:r.native_mip_budget,decode_request,native);
            *deferred=true;return 0u;
        }
    }
    LoadOperationTrace timing("texture creation request");
    if constexpr(render::typed::native_renderer_required)return pc_create_sampled_file_texture(device,q);
    return device.create_texture_from_file(q);
}
std::string pmt_texture_pack_source(PcPmtResources& r,std::uint32_t index){
    auto s=r.view();
    const auto record=r.texture_records_04+index*0x14u;
    const auto source=s.u32(record+4),size=s.u32(record+0x10)+0x80u;
    if(source>r.video_size||size>r.video_size-source||size<128)return {};
    const auto* dds=r.video+source;
    const auto pc = texture_bank_source(r).pc_picture({dds, size});
    if(pc.data && !enhancements::texture_packs_arcade_chosen()){
#if OR2_ENHANCEMENTS
        if(index>=r.pc_picture_hashes.size())r.pc_picture_hashes.resize(index+1,0u);
        auto& hash=r.pc_picture_hashes[index];if(!hash)hash=enhancements::xxh32(pc.data,pc.size);
        const auto* picture = pc.data;
        auto hd=enhancements::texture_pack_source(hash,std::uint32_t(picture[16]|picture[17]<<8|picture[18]<<16|picture[19]<<24),
            std::uint32_t(picture[12]|picture[13]<<8|picture[14]<<16|picture[15]<<24));
        return hd.empty()?std::string("OR2P"):hd;
#else
        return "OR2P";
#endif
    }
#if OR2_ENHANCEMENTS
    if(index>=r.texture_hashes.size())r.texture_hashes.resize(index+1,0u);
    auto& hash=r.texture_hashes[index];if(!hash)hash=enhancements::xxh32(dds,size);
    return enhancements::texture_pack_source(hash,std::uint32_t(dds[16]|dds[17]<<8|dds[18]<<16|dds[19]<<24),std::uint32_t(dds[12]|dds[13]<<8|dds[14]<<16|dds[15]<<24));
#else
    return {};
#endif
}
bool pmt_texture_converted(PcPmtResources& r,std::uint32_t index){
#if OR2_ENHANCEMENTS
    auto s=r.view();
    const auto record=r.texture_records_04+index*0x14u;
    const auto source=s.u32(record+4),size=s.u32(record+0x10)+0x80u;
    if(source>r.video_size||size>r.video_size-source||size<128)return true;
    const auto* dds=r.video+source;
    if(index>=r.texture_hashes.size())r.texture_hashes.resize(index+1,0u);
    auto& hash=r.texture_hashes[index];if(!hash)hash=enhancements::xxh32(dds,size);
    return enhancements::arcade_texture_converted(hash,std::uint32_t(dds[16]|dds[17]<<8|dds[18]<<16|dds[19]<<24),std::uint32_t(dds[12]|dds[13]<<8|dds[14]<<16|dds[15]<<24));
#else
    (void)r;(void)index;return true;
#endif
}
std::vector<std::pair<const std::uint8_t*,std::size_t>> pmt_texture_sources(const PcPmtResources& r){
    std::vector<std::pair<const std::uint8_t*,std::size_t>> out;
    auto s=const_cast<PcPmtResources&>(r).view();
    const auto count=s.u32(8);
    for(std::uint32_t i=0;i<count;++i){
        const auto record=r.texture_records_04+i*0x14u;
        const auto source=s.u32(record+4),size=s.u32(record+0x10)+0x80u;
        if(source>r.video_size||size>r.video_size-source)continue;
        out.emplace_back(r.video+source,size);
    }
    return out;
}
bool pmt_textures_step_42e8c0(PcPmtResources& r,PcPmtLoadCursor& c,PcSceneServices& device){
    auto s=r.view();
    const auto count=s.u32(8);
    if(c.texture_95b22c>=count)return true;
    const auto table=s.u32(r.texture_table_24);
    const auto slot=table+c.texture_95b22c*4u;
    s.put32(slot,0);
    std::string source;bool deferred=false,native_file=false;
    const auto made=pmt_texture_create(r,c.texture_95b22c,device,&source,&deferred,&native_file);
    if(deferred)return false;   // its parse on the decode worker: the next step takes it
    s.put32(slot,made);
    if(r.made_textures.size()<count){r.made_textures.resize(count,0u);r.replacements.resize(count,0u);r.made_sources.resize(count);
        r.replacement_sources.resize(count);r.texture_hashes.resize(count,0u);}
    r.made_textures[c.texture_95b22c]=made;r.made_sources[c.texture_95b22c]=std::move(source);
    if constexpr(render::typed::native_renderer_required)r.record_native_file_texture(c.texture_95b22c,false,native_file?made:0u);
    c.texture_record_957be0+=0x14;
    ++c.texture_95b22c;
    return c.texture_95b22c>=s.u32(8);
}
std::uint32_t pmt_object_shaders_4103f0(PcPmtResources& r,std::uint32_t index,std::uint32_t kind,PcSceneServices& device,
    PcShaderCache& cache,const PcShaderGlobals& globals){
    pc_native_course_invalidate(r);
    pc_set_effect_vertex_shader(device,0);
    if constexpr(render::typed::native_renderer_required)return index<r.object_count_0c?1u:0u;
    if(index>=r.object_count_0c)return 0u;
    auto s=r.view();
    const auto o=s.u32(r.object_table_20)+index*0x3cu;
    auto object_globals=globals;
    object_globals.arcade_lighting=s.u32(o)==enhancements::ArcadeObjectLightingTag;
    const auto info=s.u32(o+0x18);
    const std::int32_t groups=s.i32(info+0x24),count=s.i32(info+0x2c);
    for(std::int32_t g=0;g<groups;++g){
        const auto group=s.u32(o+0x30)+std::uint32_t(g)*0x2cu;
        for(std::int32_t k=0;k<count;++k){
            const auto rec=s.u32(o+0x0c)+std::uint32_t(count*g+k)*0x18u;
            const auto material=s.u32(o+0x34)+std::uint32_t(k)*0x58u;
            material_kind_setup_4104d0(s.sub(rec,0x18),s.sub(material,0x58),s.sub(group,0x2c),kind,device,cache,object_globals);
        }
    }
    return 1u;
}
std::uint32_t pmt_object_group_type_4066d0(PcPmtResources& r,std::uint32_t index,std::uint32_t type){
    render_worker_fence();   // Port: render_worker.hpp
    if(index>=r.object_count_0c)return 0u;
    auto s=r.view();
    const auto o=s.u32(r.object_table_20)+index*0x3cu;
    const std::int32_t groups=s.i32(s.u32(o+0x18)+0x24);
    bool changed=false;
    for(std::int32_t g=0;g<groups;++g){
        const auto slot=s.u32(o+0x30)+std::uint32_t(g)*0x2cu+0x28u;
        if(s.u32(slot)!=type&&!changed){pc_native_course_invalidate(r);changed=true;}
        s.put32(slot,type);
    }
    return 1u;
}
std::uint32_t pmt_object_mesh_flags_406730(PcPmtResources& r,std::uint32_t index,std::uint32_t and_mask,std::uint32_t or_mask){
    render_worker_fence();   // Port: render_worker.hpp
    if(index>=r.object_count_0c)return 0u;
    auto s=r.view();
    const auto mesh=s.u32(s.u32(r.object_table_20)+index*0x3cu+0x1c);
    const auto flags=s.u32(mesh),updated=(flags&and_mask)|or_mask;
    if(flags!=updated)pc_native_course_invalidate(r);
    s.put32(mesh,updated);
    return 1u;
}
}
