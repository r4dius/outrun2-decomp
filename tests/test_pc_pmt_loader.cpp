// Host checks of the native PMT loader and material shader setup on a
// synthetic PMT. The retail-data comparison against the original code is the
// pmt_loader_probe oracle.
#include "platform/pc_pmt_loader.hpp"
#include "system/exe_image.hpp"
#include "enhancements/arcade_models.hpp"
#include "enhancements/tweaks.hpp"
#include "render/native_material_source.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <filesystem>
#include <algorithm>
#include <cctype>
#include "platform/retail_asset_store.hpp"
#include "platform/pc_scene_renderer.hpp"
#include "support/pmt_node_bounds_reference.hpp"
#include "platform/pmt_bounds_task.hpp"
#include "platform/performance_trials.hpp"
#include <chrono>
#include <new>
namespace {int metadata_failure=-1;bool metadata_allocation_failed{};}
void* operator new(std::size_t size){
    if(metadata_failure>=0&&metadata_failure--==0){metadata_allocation_failed=true;throw std::bad_alloc();}
    if(auto* result=std::malloc(size?size:1))return result;throw std::bad_alloc();
}
void operator delete(void* value)noexcept{std::free(value);}
void operator delete(void* value,std::size_t)noexcept{std::free(value);}
using namespace outrun::platform;
using outrun::driving::Bytes;
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"pmt loader line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
namespace {
struct Device final:PcD3D9Device{
    struct IndexUpload {std::uint32_t object{},group{},offset{},bytes{},handle{};};
    const PcPmtResources* capture_resource{};const PcPmtLoadCursor* capture_cursor{};
    std::uint32_t capture_object{~0u},capture_group{};std::vector<IndexUpload> index_uploads;
    int fail_metadata_after=-1;
    std::vector<std::vector<std::uint8_t>> buffers;std::vector<std::uint32_t> kinds;std::vector<std::uint32_t> calls;
    std::vector<PcTextureFileRequest> textures;
    std::vector<std::vector<std::uint32_t>> shader_tokens;
    std::uint32_t add(std::uint32_t kind){kinds.push_back(kind);buffers.emplace_back();return std::uint32_t(kinds.size());}
    std::uint32_t create_vertex_buffer(std::uint32_t n,std::uint32_t,std::uint32_t,std::uint32_t)override{
        calls.push_back(26);const auto h=add(26);buffers[h-1].resize(n);return h;}
    std::uint32_t create_index_buffer(std::uint32_t n,std::uint32_t,std::uint32_t f,std::uint32_t)override{
        calls.push_back(27);CHECK(f==0x65);const auto h=add(27);buffers[h-1].resize(n);
        if(capture_resource&&capture_cursor){
            const auto object=capture_cursor->object_95b230;if(object!=capture_object){capture_object=object;capture_group=0;}
            const auto base=capture_cursor->offset_95b234+object*0x3cu;
            const auto& data=capture_resource->system;const auto indices=pmt_records::pmt_u32(data,base+4u);
            const auto header=pmt_records::pmt_u32(data,indices+capture_group*4u);
            index_uploads.push_back({object,capture_group++,pmt_records::pmt_u32(data,header+4u),n,h});
        }
        return h;}
    std::uint8_t* lock(std::uint32_t h,std::uint32_t o,std::uint32_t,std::uint32_t)override{calls.push_back(0x100b);return buffers.at(h-1).data()+o;}
    void unlock(std::uint32_t)override{calls.push_back(0x100c);}
    std::uint32_t create_vertex_declaration(const PcVertexElement*)override{calls.push_back(86);return add(86);}
    std::uint32_t create_vertex_shader(const std::uint32_t* t)override{calls.push_back(91);CHECK(t[0]==0xfffe0101u);
        const auto* end=t;while(*end!=0xffffu)++end;shader_tokens.emplace_back(t,end+1);const auto handle=add(91);
        metadata_failure=fail_metadata_after;return handle;}
    void set_vertex_shader_constant_f(std::uint32_t,const float*,std::uint32_t)override{calls.push_back(94);}
    std::uint32_t create_texture_from_file(const PcTextureFileRequest& q)override{calls.push_back(0x5001);textures.push_back(q);return add(0x5001);}
    void release(std::uint32_t)override{calls.push_back(2);}
    std::uint32_t get_render_state(std::uint32_t)override{return 0;}
    void set_render_state(std::uint32_t,std::uint32_t)override{}
    std::uint32_t get_texture(std::uint32_t)override{return 0;}
    void set_texture(std::uint32_t,std::uint32_t)override{}
    std::uint32_t get_texture_stage_state(std::uint32_t,std::uint32_t)override{return 0;}
    void set_texture_stage_state(std::uint32_t,std::uint32_t,std::uint32_t)override{}
    std::uint32_t get_sampler_state(std::uint32_t,std::uint32_t)override{return 0;}
    void set_sampler_state(std::uint32_t,std::uint32_t,std::uint32_t)override{}
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return 0;}
    void set_vertex_declaration(std::uint32_t)override{}
    void set_vertex_shader(std::uint32_t)override{}
    void set_stream_source(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{}
    void set_indices(std::uint32_t)override{}
    std::uint32_t create_pixel_shader(const std::uint32_t*)override{return add(106);}
    void set_pixel_shader(std::uint32_t)override{}
    void set_pixel_shader_constant_f(std::uint32_t,const float*,std::uint32_t)override{}
    std::uint32_t get_declaration(std::uint32_t,PcVertexElement*)override{return 0;}
};
void check_car_lighting_footer(){
    PcPmtResources resource;resource.system.assign(256,0x33);std::vector<std::uint8_t> video(192,0);
    resource.video=video.data();resource.video_size=video.size();Bytes bytes(video.data(),video.size());
    auto footer=[&](std::uint32_t count,std::uint32_t start){bytes.put32(180,count);bytes.put32(184,start);std::memcpy(video.data()+188,"OR2L",4);};
    auto pure=[&](bool expected){const auto before_system=resource.system,before_video=video;
        CHECK(pmt_has_car_lighting(resource)==expected);CHECK(resource.system==before_system&&video==before_video);};
    footer(1,0);bytes.put32(0,32);std::fill(video.begin()+4,video.begin()+92,0xa5);std::fill(video.begin()+92,video.begin()+180,0x5a);
    pure(true);CHECK(pmt_car_lighting(resource,true));CHECK(resource.system[32]==0x5a&&resource.system[32+87]==0x5a);
    CHECK(pmt_car_lighting(resource,false));CHECK(resource.system[32]==0xa5&&resource.system[32+87]==0xa5);
    video[191]='X';pure(false);CHECK(!pmt_car_lighting(resource,true));footer(1,0);
    resource.video_size=11;pure(false);resource.video_size=video.size();resource.video=nullptr;pure(false);resource.video=video.data();
    footer(0,181);pure(false);footer(1,1);pure(false);footer(~0u,0);pure(false);
    footer(0,180);pure(true);const auto empty_before=resource.system;CHECK(pmt_car_lighting(resource,true)&&resource.system==empty_before);
    footer(1,0);bytes.put32(0,0x1000);pure(true);const auto skipped_before=resource.system;
    CHECK(pmt_car_lighting(resource,true)&&resource.system==skipped_before);
}

void check_native_material_exposure(){
    namespace render=outrun::render;
    namespace typed=render::typed;
    namespace en=outrun::enhancements;
    constexpr unsigned Material=0x150u;
    constexpr unsigned Colours=0x1b0u;
    std::vector<std::uint8_t> system(Colours+0x48u);
    Bytes records(system.data(),system.size());
    records.put32(4u,1u);
    records.put32(0x18u+0x04u,0x100u);
    records.put32(0x18u+0x18u,0x80u);
    records.put32(0x18u+0x30u,0xc0u);
    records.put32(0x18u+0x34u,Material);
    records.put32(0x18u+0x38u,Colours);
    records.put32(0x80u+0x24u,1u);
    records.put32(0x80u+0x2cu,1u);
    records.put32(0x80u+0x30u,1u);
    records.put32(0xc0u+0x20u,2u);
    records.put32(0xc0u+0x24u,12u);
    records.put32(0x100u,0x110u);
    records.put32(Material+0x54u,0u);
    for(unsigned layer=0;layer<3u;++layer)records.put32(Material+0x18u+layer*0x14u,~0u);

    render::NativeMaterialTexture cube{};
    cube.texture={1u,1u};
    cube.faces=6u;
    render::NativeMaterialPolicy policy{};
    policy.tables.blend_factors[0]=2u;
    policy.tables.blend_operations[0]=1u;
    policy.normal_cube=cube.texture;
    policy.raster.colour_write=0xfu;
    policy.tail[1].alpha_count=1u;
    policy.tail[1].instructions[0]={0u,0u,0x10101230u,0x4c00u,4u};
    std::vector<std::uint8_t> archive(16u+system.size());
    Bytes header(archive.data(),archive.size());
    header.put32(8u,std::uint32_t(system.size()));
    for(const auto tag:{0u,en::ArcadeObjectLightingTag}){
        records.put32(0x18u,tag);
        for(unsigned mode=0;mode<12u;++mode){
            records.put32(Material+4u,mode<<19u);
            std::memcpy(archive.data()+16u,system.data(),system.size());
            std::string error;
            const auto source=render::NativeMeshSource::open(archive,error);
            if(!source)std::fprintf(stderr,"Native mesh source: %s\n",error.c_str());
            CHECK(source!=nullptr);
            for(const bool glow:{false,true}){
                for(const bool coverage_pass:{false,true}){
                    policy.glow=glow;
                    policy.combiner_alpha_test=coverage_pass;
                    render::typed::MaterialDesc material{};
                    const bool compiled=render::native_model_material(*source,0u,0u,0u,{&cube,1u},policy,material,error);
                    if(!compiled)std::fprintf(stderr,"Native material mode %u: %s\n",mode,error.c_str());
                    CHECK(compiled);
                    CHECK(material.model_function.pixel.fixed_function==mode);
                    CHECK(material.raster.colour_write==(mode&&coverage_pass?7u:15u));
                    if(!mode&&coverage_pass&&glow)
                        CHECK(material.raster.alpha_reference_source==typed::AlphaReferenceSource::GlowExposure);
                }
            }
        }
    }
}
}
int main(int argc,char** argv){
    if(argc==2&&std::strcmp(argv[1],"--native-exposure")==0){
        check_native_material_exposure();
        std::printf("Native material exposure: %u checks\n",checks);
        return 0;
    }
    check_car_lighting_footer();
    // The renderer's data comes from the player's EXE image (OR2_EXE, system/exe_image.hpp).
    if(!outrun::platform::exe_image_loaded()){std::fprintf(stderr,"FAIL: needs the EXE image: set OR2_EXE to OR2006C2C.EXE or OR2006C2C.cache\n");return 1;}
    PcVertexDeclaration d{};
    CHECK(d3dx_declarator_from_fvf(0x152,d)); // XYZ | NORMAL | DIFFUSE | TEX1
    CHECK(d[0].type==2&&d[0].usage==0&&d[0].offset==0);
    CHECK(d[1].type==2&&d[1].usage==3&&d[1].offset==12);
    CHECK(d[2].type==4&&d[2].usage==10&&d[2].offset==24);
    CHECK(d[3].type==1&&d[3].usage==5&&d[3].offset==28&&d[3].usage_index==0);
    CHECK(d[4].stream==PcDeclEndStream&&d[4].type==17);
    CHECK(!d3dx_declarator_from_fvf(0x1,d));
    type2_declaration_4101c0(0x152,d);
    CHECK(d[4].stream==1&&d[4].offset==0&&d[4].type==2&&d[4].usage==0&&d[4].usage_index==1);
    CHECK(d[5].stream==1&&d[5].offset==12&&d[5].usage==3&&d[5].usage_index==1);
    CHECK(d[6].stream==1&&d[6].offset==24&&d[6].type==4&&d[6].usage==10);
    CHECK(d[7].stream==1&&d[7].offset==28&&d[7].type==1&&d[7].usage==5&&d[7].usage_index==4);
    CHECK(d[8].stream==PcDeclEndStream&&d[8].type==0x11);
    const auto shader=link_vertex_shader_40e140(0);
    CHECK(shader.front()==0xfffe0101u&&shader.back()==0xffffu);
    // Arcade authored normals use the material's original sign. Only PC data
    // follows the optional PC double-side correction, including in mixed banks.
    namespace en=outrun::enhancements;
    en::set_tweak(en::Tweak::DoubleSideShadingFix,true);
    const auto pc_direction=link_vertex_shader_40e140(0x40u);
    const auto arcade_direction=link_vertex_shader_40e140(0x40u,true);
    CHECK(pc_direction!=arcade_direction);
    CHECK(link_vertex_shader_40e140(0,true)==shader);
    en::set_tweak(en::Tweak::DoubleSideShadingFix,false);
    CHECK(link_vertex_shader_40e140(0x40u)!=arcade_direction); // PC still has only one colour
    CHECK(link_vertex_shader_40e140(0x40u,true)==arcade_direction);
    en::set_tweak(en::Tweak::DoubleSideShadingFix,true);
    // Shader cache: identical requests share one shader; key3 separates entries.
    {
        Device dev;PcShaderCache cache{};std::uint32_t decl=0;
        CHECK(d3dx_declarator_from_fvf(0x112,d));
        const auto a=shader_cache_40f4e0(cache,dev,1,d.data(),shader.data(),0,decl);
        const auto b=shader_cache_40f4e0(cache,dev,1,d.data(),shader.data(),0,decl);
        const auto c=shader_cache_40f4e0(cache,dev,1,d.data(),shader.data(),5,decl);
        CHECK(a==b&&a!=c&&cache.count==2&&cache.high_water==2&&cache.entries[0].references==2);
        shader_cache_release_40f650(cache,dev);
        CHECK(cache.entries[0].shader==0&&cache.entries[1].declaration==0);
    }
    // Optional metadata may fail after GPU creation. The original shader and
    // declaration must still be published, reusable and released exactly once.
    {
        unsigned failed_sites=0;
        for(int failure=0;failure<16;++failure){
            Device dev;PcShaderCache cache{};std::uint32_t decl=0;
            CHECK(d3dx_declarator_from_fvf(0x112,d));
            dev.fail_metadata_after=failure;metadata_allocation_failed=false;
            const auto handle=shader_cache_40f4e0(cache,dev,1,d.data(),shader.data(),0,decl);
            metadata_failure=-1;failed_sites+=metadata_allocation_failed;
            CHECK(handle&&decl&&cache.count==1&&cache.high_water==1);
            CHECK(cache.entries[0].shader==handle&&cache.entries[0].declaration==decl);
            const auto creations=dev.shader_tokens.size();
            CHECK(shader_cache_40f4e0(cache,dev,1,d.data(),shader.data(),0,decl)==handle);
            CHECK(dev.shader_tokens.size()==creations&&cache.entries[0].references==2);
            const auto releases=std::count(dev.calls.begin(),dev.calls.end(),2u);
            shader_cache_release_40f650(cache,dev);
            CHECK(std::count(dev.calls.begin(),dev.calls.end(),2u)==releases+2);
            CHECK(cache.entries[0].shader==0&&cache.entries[0].declaration==0);
        }
        CHECK(failed_sites>=4);
    }
    // Identical shader arithmetic may consume one UV set from either layout.
    // Skyscrapers arcade foliage uses a 36-byte stream after a 44-byte stream
    // has already linked the same shader. Reusing its declaration drops draws.
    {
        Device dev;PcShaderCache cache{};PcVertexDeclaration wide{},narrow{};
        CHECK(d3dx_declarator_from_fvf(0x252,wide));
        CHECK(d3dx_declarator_from_fvf(0x152,narrow));
        std::uint32_t wide_decl=0,narrow_decl=0,reused_decl=0;
        const auto wide_shader=shader_cache_40f4e0(cache,dev,1,wide.data(),shader.data(),0,wide_decl,true);
        const auto narrow_shader=shader_cache_40f4e0(cache,dev,1,narrow.data(),shader.data(),0,narrow_decl,true);
        CHECK(wide_decl!=narrow_decl&&wide_shader!=narrow_shader&&cache.count==2);
        CHECK(shader_cache_40f4e0(cache,dev,1,narrow.data(),shader.data(),0,reused_decl,true)==narrow_shader);
        CHECK(reused_decl==narrow_decl&&cache.count==2&&cache.entries[1].references==2);
        std::uint32_t pc_wide=0,pc_narrow=0;
        const auto pc_shader=shader_cache_40f4e0(cache,dev,1,wide.data(),shader.data(),0,pc_wide);
        const auto pc_narrow_shader=shader_cache_40f4e0(cache,dev,1,narrow.data(),shader.data(),0,pc_narrow);
#if OR2_ENHANCEMENTS
        // Castle Wall after a live swap: the earlier PC layout has two UV sets.
        // Its cache entry must not replace the declaration of the narrower PC walls.
        CHECK(pc_wide!=pc_narrow&&pc_shader!=pc_narrow_shader&&pc_narrow_shader!=narrow_shader&&cache.count==4);
        CHECK(shader_cache_40f4e0(cache,dev,1,narrow.data(),shader.data(),0,reused_decl)==pc_narrow_shader);
        CHECK(reused_decl==pc_narrow&&cache.count==4);
#else
        CHECK(pc_wide==pc_narrow&&pc_shader==pc_narrow_shader&&pc_shader!=narrow_shader&&cache.count==3);
#endif
        CHECK(shader_cache_40f4e0(cache,dev,1,narrow.data(),shader.data(),0,reused_decl,true)==narrow_shader);
        shader_cache_release_40f650(cache,dev);
    }
    // A bank owns its geometry plan; replacement at the same slot must not reuse
    // old ranges. Neither post-load shader/group changes nor live node flags
    // are frozen by preparation.
    {
        PcPmtResources plan{};plan.system.resize(0x500);plan.object_count_0c=1;
        Bytes b(plan.system.data(),plan.system.size());
        const unsigned obj=0x18,node=0x100,mesh=0x138,prim=0x150,draw=0x180,range=0x1c0,group=0x200,info=0x260;
        b.put32(obj+0x18,info);b.put32(obj+0x1c,node);b.put32(obj+0x20,mesh);b.put32(obj+0x24,prim);
        b.put32(obj+0x28,draw);b.put32(obj+0x2c,range);b.put32(obj+0x30,group);b.put32(obj+0x0c,0x300);b.put32(obj+0x34,0x350);
        b.put32(info+0x2c,1);b.put32(node+0x28,0);
        for(unsigned k=1;k<4;++k)b.puti(node+0x28+k*4,-1);
        b.put32(mesh,0);b.put32(mesh+4,1);b.put32(prim+4,0);b.put32(prim+8,1);b.put32(prim+12,1);b.put32(prim+16,1);
        b.put32(group,2);b.put32(group+0x1c,360);b.put32(group+0x24,36);
        b.put32(draw,2);b.put32(draw+0x20,3);b.put32(draw+0x28,1);
        b.put32(range,5);b.put32(range+4,7);b.put32(range+8,4);b.put32(range+16,5);b.put32(range+20,15);b.put32(range+24,8);
        pmt_prepare_object(plan,0);
        CHECK(plan.prepared_objects.size()==1&&plan.prepared_objects[0].primitives.size()==1);
        const auto& p=plan.prepared_objects[0].primitives[0];
        CHECK(p.group.frames==2&&p.group.stride==36&&p.draws[0].size()==1&&p.draws[1].size()==1);
        CHECK(p.draws[0][0].vertices==8&&p.draws[1][0].vertices==7);
        CHECK(p.draws[0][0].range.start==7&&p.draws[1][0].range.start==15&&p.draws[1][0].range.count==8);
        CHECK(p.draws[1][0].shader_offset==0x300&&p.draws[1][0].material_offset==0x350);
        b.put32(range+24,3);pmt_prepare_object(plan,0);
        CHECK(plan.prepared_objects[0].primitives[0].draws[1][0].range.count==3);
        PcPmtLoadCursor cursor{};pmt_objects_begin_42e490(plan,cursor);
        CHECK(plan.prepared_objects.empty());
    }
    if(argc>1){
        namespace fs=std::filesystem;unsigned banks=0,arcade_banks=0,draws=0,bounds=0,unknown_bounds=0;
        double reference_ms=0,optimized_ms=0,bounded_ms=0;unsigned slices=0,partial_lighting_checks=0,bounds_steps=0;
        unsigned repeated_draw_setup=0,repeated_node_meshes=0,toggle_checks=0,index_proofs=0,index_aliases=0,index_unavailable=0,east_alias_checks=0,reused_index_headers=0;
        unsigned unrelated_pending_checks=0,eligible_pending_checks=0;
        std::string current_resource;
        bool current_arcade{};
        RetailAssetStore store;std::string error;CHECK(retail_asset_store_open(store,argv[1],&error));
        auto validate=[&](const std::vector<std::uint8_t>& pmt){
            using namespace outrun::platform::pmt_records;
            Bytes pb(const_cast<std::uint8_t*>(pmt.data()),pmt.size());const auto size=pb.u32(8);
            CHECK(size+std::uint64_t(pb.u32(12))+16<=pmt.size());
            PcPmtResources r;r.system.assign(pmt.begin()+16,pmt.begin()+16+size);
            r.video=pmt.data()+16+size;r.video_size=pb.u32(12);
            r.source=pmt.data();r.source_bytes=pmt.size();
            PcPmtLoadCursor cursor;pmt_objects_begin_42e490(r,cursor);
            for(unsigned i=0;i<r.object_count_0c;++i){
                std::vector<float> reference,actual;
                bool reference_unknown=false,actual_unknown=false;
                auto begin=std::chrono::steady_clock::now();
                try{reference=test_reference::node_bounds(r,0x18u+i*0x3cu);}
                catch(const std::exception&){reference_unknown=true;}
                auto end=std::chrono::steady_clock::now();
                reference_ms+=std::chrono::duration<double,std::milli>(end-begin).count();begin=end;
                try{actual=pmt_node_bounds(r,0x18u+i*0x3cu);}
                catch(const std::exception&){actual_unknown=true;}
                optimized_ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
                CHECK(reference_unknown==actual_unknown);
                if(reference_unknown)++unknown_bounds;
                else{
                    CHECK(reference.size()==actual.size());
                    begin=std::chrono::steady_clock::now();PmtBoundsTask task(r,0x18u+i*0x3cu);bool complete=false;
                    do{complete=task.step(4096);CHECK(task.last_work()<=4096u);++bounds_steps;}while(!complete);
                    bounded_ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
                    const auto sliced_bounds=task.take();CHECK(sliced_bounds.size()==actual.size());
                    for(unsigned n=0;n<reference.size();++n){
                        CHECK(std::memcmp(&reference[n],&actual[n],sizeof(float))==0);++bounds;
                        CHECK(std::memcmp(&sliced_bounds[n],&actual[n],4)==0);
                    }
                }
                pmt_prepare_object(r,i);const auto obj=pmt_records::pmt<PmtObject>(r.system,0x18u+i*0x3cu);
                for(unsigned n=0;n<actual.size();++n){const auto node=pmt_records::pmt<PmtNode>(r.system,obj.nodes+n*sizeof(PmtNode));
                    for(unsigned lod=0;lod<4;++lod)if(node.mesh[lod]>=0&&std::find(node.mesh,node.mesh+lod,node.mesh[lod])!=node.mesh+lod)++repeated_node_meshes;}
                const auto& prepared=r.prepared_objects[i];
                for(unsigned pi=0;pi<prepared.primitives.size();++pi){
                    const auto& pp=prepared.primitives[pi];const auto primitive=pmt_records::pmt<PmtPrimitive>(r.system,obj.primitives+pi*0x14u);
                    CHECK(std::memcmp(&pp.primitive,&primitive,sizeof(primitive))==0);
                    for(unsigned pass=0;pass<2;++pass)for(unsigned k=0;k<pp.draws[pass].size();++k){
                        const auto& d=pp.draws[pass][k];const auto original=pmt_records::pmt<PmtDraw>(r.system,obj.draws+(primitive.first_draw[pass]+k)*0x20u);
                        const auto range=pmt_records::pmt<PmtRange>(r.system,obj.ranges+original.range*16u);
                        CHECK(std::memcmp(&d.draw,&original,sizeof(original))==0&&std::memcmp(&d.range,&range,sizeof(range))==0);
                        CHECK(d.material_offset==obj.materials+original.material*0x58u);++draws;
                        if(k&&pp.draws[pass][k-1].material_offset==d.material_offset&&
                            pp.draws[pass][k-1].shader_offset==d.shader_offset)++repeated_draw_setup;
                    }
                }
            }
            // Freeze the former whole-object loader as an oracle. The sliced
            // loader must issue exactly the same device calls and bytes, even
            // though a caller may stop after any individual upload/material.
            auto original=r,sliced=r;
            Device reference_device,sliced_device;
            PcShaderCache reference_cache{},sliced_cache{};
            PcPmtLoadCursor original_cursor{},sliced_cursor{};
            pmt_objects_begin_42e490(original,original_cursor);
            pmt_objects_begin_42e490(sliced,sliced_cursor);
            reference_device.capture_resource=&original;reference_device.capture_cursor=&original_cursor;
            while(!test_reference::objects_step(original,original_cursor,reference_device,reference_cache,{})){}
            g_pmt_bounds_sliced=true;bool done=false;
            do{
                const auto at=sliced_device.calls.size();
                done=pmt_objects_step_sliced(sliced,sliced_cursor,sliced_device,sliced_cache,{});
                unsigned buffers=0,shaders=0;
                for(auto k=at;k<sliced_device.calls.size();++k){
                    buffers+=sliced_device.calls[k]==26||sliced_device.calls[k]==27;
                    shaders+=sliced_device.calls[k]==91;
                }
                CHECK(buffers<=1&&shaders<=1&&!(buffers&&shaders));++slices;
            }while(!done);
            g_pmt_bounds_sliced=false;
            CHECK(original.system==sliced.system);
            CHECK(reference_device.calls==sliced_device.calls);
            CHECK(reference_device.buffers==sliced_device.buffers);
            CHECK(reference_device.shader_tokens==sliced_device.shader_tokens);
            for(unsigned object=0;object<sliced.object_count_0c;++object){
                const auto info=pmt_records::pmt<pmt_records::PmtObject>(r.system,0x18u+object*0x3cu);
                const auto groups=pmt_records::pmt_u32(r.system,info.info+0x24u);
                if(groups)CHECK(object<sliced.index_sources.size());
                for(unsigned group=0;group<groups;++group){
                    CHECK(group<sliced.index_sources[object].size());const auto& source=sliced.index_sources[object][group];
                    const auto header=pmt_records::pmt_u32(r.system,info.index_buffers+group*4u);
                    const auto expected=pmt_records::pmt_u32(r.system,header+4u);
                    const auto bytes=pmt_records::pmt_u32(r.system,info.groups+group*0x2cu+0x18u);
                    const auto captured=std::find_if(reference_device.index_uploads.begin(),reference_device.index_uploads.end(),
                        [&](const Device::IndexUpload& upload){return upload.object==object&&upload.group==group;});
                    CHECK(captured!=reference_device.index_uploads.end());
                    CHECK(source.handle==pmt_records::pmt_u32(sliced.system,info.index_buffers+group*4u));
                    // Header/source storage may also be reused before a later
                    // upload. Compare with the frozen loader's live read, not
                    // with an assumed unchanged pointer in the original file.
                    CHECK(source.offset==captured->offset&&source.bytes==captured->bytes&&source.handle==captured->handle);
                    if(source.offset!=expected||source.bytes!=bytes)++reused_index_headers;
                    CHECK(source.handle&&source.handle<=sliced_device.buffers.size());
                    const auto& uploaded=sliced_device.buffers[source.handle-1u];
                    CHECK(uploaded.size()==source.bytes);
                    if(source.data){
                        CHECK(source.data==pmt.data()+16u+source.offset);
                        CHECK(!source.bytes||!std::memcmp(uploaded.data(),source.data,source.bytes));++index_proofs;
                        if(source.bytes&&std::memcmp(source.data,sliced.system.data()+source.offset,source.bytes))++index_aliases;
                    }else ++index_unavailable;
                    if(!current_arcade&&current_resource=="Stage/EAST/cs_BK_EAST_pmt.sz"&&object==0u&&group==0u){
                        // This owned bank aliases IB0 and a later shader
                        // record (group 5/material 7/config +0x0C). The GPU
                        // retains uploaded indices after that CPU write.
                        CHECK(source.offset==0xba74u&&source.bytes==176u&&source.data);
                        CHECK(source.offset==info.shader_records+(5u*pmt_records::pmt_u32(r.system,info.info+0x2cu)+7u)*sizeof(PmtShaderRecord)+0xcu);
                        const auto group_offset=info.groups+5u*sizeof(PmtGroup),material_offset=info.materials+7u*sizeof(PmtMaterial);
                        PcVertexDeclaration elements{};CHECK(d3dx_declarator_from_fvf(pmt_records::pmt_u32(r.system,std::uint32_t(group_offset)+0x20u),elements));
                        const auto expected_config=material_config_40de10(Bytes(r.system.data()+group_offset,sizeof(PmtGroup)),
                            Bytes(r.system.data()+material_offset,sizeof(PmtMaterial)),elements.data());
                        CHECK(pmt_records::pmt_u32(sliced.system,source.offset)==expected_config&&expected_config!=0x10000u);
                        CHECK(pmt_records::pmt<std::uint32_t>(source.data,source.bytes,0)==0x10000u);
                        CHECK(!std::memcmp(uploaded.data(),source.data,source.bytes));++east_alias_checks;
                    }
                }
            }
            if(!toggle_checks){
                auto switched=r;Device device;PcShaderCache shaders{};PcPmtLoadCursor loading;
                pmt_objects_begin_42e490(switched,loading);g_pmt_bounds_sliced=true;
                bool finished=false,changed=false;
                do{
                    const bool cancel=bool(loading.bounds_task)&&!changed;
                    if(cancel)g_pmt_bounds_sliced=false;
                    finished=pmt_objects_step_sliced(switched,loading,device,shaders,{});
                    if(cancel){CHECK(!loading.bounds_task);changed=true;g_pmt_bounds_sliced=true;}
                }while(!finished);
                g_pmt_bounds_sliced=false;
                CHECK(switched.system==original.system&&device.calls==reference_device.calls&&device.buffers==reference_device.buffers&&device.shader_tokens==reference_device.shader_tokens);
                if(changed)++toggle_checks;
            }
            CHECK(original_cursor.object_95b230==sliced_cursor.object_95b230&&
                  original_cursor.offset_95b234==sliced_cursor.offset_95b234&&sliced_cursor.object_phase==0);
            const bool car_lighting=pmt_has_car_lighting(r);
            if(r.object_count_0c&&((partial_lighting_checks==0)||
                (partial_lighting_checks==1&&car_lighting))){
                Device device;PcSceneRenderer scene(device);std::string load_error;
                CHECK(scene.queue_bank(0x300,pmt,load_error));
                scene.step_banks(0.000001,false);
                CHECK(scene.bank_queued(0x300)&&!scene.bank_loaded(0x300));
                const bool saved_lighting=en::tweak_on(en::Tweak::CarLightingPc);
                en::set_tweak(en::Tweak::CarLightingPc,true);
                outrun::driving::PcEventControlState events{};
                const auto calls_before=device.calls;const auto buffers_before=device.buffers;
                scene.render_frame(events,32);
                if(!car_lighting){
                    // Ordinary frame scopes release borrowed surfaces; those
                    // balanced reference operations do not prepare the bank.
                    const bool no_preparation=std::all_of(device.calls.begin()+calls_before.size(),device.calls.end(),[](auto call){return call==2u;});
                    if(!no_preparation||device.buffers!=buffers_before){
                        std::fprintf(stderr,"Pending bank frame changed calls %zu -> %zu, resources %zu -> %zu\n",calls_before.size(),device.calls.size(),buffers_before.size(),device.buffers.size());
                        for(std::size_t i=calls_before.size();i<device.calls.size()&&i<calls_before.size()+24u;++i)std::fprintf(stderr,"Pending frame call: %x\n",device.calls[i]);
                    }
                    CHECK(no_preparation&&device.buffers==buffers_before);
                    CHECK(scene.bank_queued(0x300)&&!scene.bank_loaded(0x300));++unrelated_pending_checks;
                }else{CHECK(device.calls.size()>calls_before.size());++eligible_pending_checks;}
                en::set_tweak(en::Tweak::CarLightingPc,saved_lighting);
                while(scene.bank_queued(0x300))scene.step_banks(1000.,false);
                CHECK(scene.bank_loaded(0x300)&&scene.bank_failures==0);
                ++partial_lighting_checks;
            }
            ++banks;
        };
        for(const auto& directory:{"Stage","Cars","BK","OBJ"})for(const auto& entry:fs::recursive_directory_iterator(fs::path(argv[1])/directory)){
            if(!entry.is_regular_file())continue;
            auto name=entry.path().filename().string();std::transform(name.begin(),name.end(),name.begin(),[](unsigned char c){return char(std::tolower(c));});
            if(name.size()<7||name.substr(name.size()-7)!="_pmt.sz")continue;
            const auto relative=fs::relative(entry.path(),argv[1]).generic_string();std::vector<std::uint8_t> pmt;
            CHECK(retail_asset_read_relative_inflated(store,relative,pmt,128u<<20,&error));
            current_resource=relative;current_arcade=false;
            try{validate(pmt);}catch(const std::exception& e){std::fprintf(stderr,"Geometry preparation failed: %s: %s\n",relative.c_str(),e.what());return 1;}
            if(argc>2&&outrun::enhancements::arcade_model_file(argv[2],relative,entry.path().string(),pmt)){
                current_arcade=true;
                try{validate(pmt);}catch(const std::exception& e){std::fprintf(stderr,"Arcade geometry preparation failed: %s: %s\n",relative.c_str(),e.what());return 1;}++arcade_banks;
            }
        }
        CHECK(banks>100&&draws>1000);
        CHECK(toggle_checks==1u);
        std::printf("Bounds slicing disabled/re-enabled during an active owned load: %u complete byte/call comparisons\n",toggle_checks);
        std::printf("Geometry plan coverage: %u banks (%u arcade conversions), %u draw records\n",banks,arcade_banks,draws);
        std::printf("Repeated node mesh references: %u\n",repeated_node_meshes);
        std::printf("Adjacent identical material/shader setups in one primitive: %u of %u draw records\n",repeated_draw_setup,draws);
        std::printf("Node bounds: %u bit-exact radii, %u matching unknown objects; reference %.3f ms, optimized %.3f ms (host only)\n",
            bounds,unknown_bounds,reference_ms,optimized_ms);
        std::printf("Sliced loading: %u steps; identical device calls, shader programs, buffer bytes and final resource records\n",slices);
        CHECK(partial_lighting_checks>=1);
        CHECK(unrelated_pending_checks>=1&&eligible_pending_checks>=1);
        std::printf("Pending lighting isolation: %u unrelated banks retained sliced preparation, %u eligible car objects completed\n",unrelated_pending_checks,eligible_pending_checks);
        CHECK(index_proofs>0&&index_aliases>0&&east_alias_checks==1u&&reused_index_headers>0);
        std::printf("Immutable index upload sources: %u exact proofs, %u later system aliases, %u unsupported pre-upload changes, %u reused source headers; EAST alias checks %u\n",index_proofs,index_aliases,index_unavailable,reused_index_headers,east_alias_checks);
        std::printf("Settings during partial object preparation: %u owned banks\n",partial_lighting_checks);
        std::printf("Bounds algorithms: sliced %.3f ms, whole %.3f ms; %u bounded steps (host only)\n",bounded_ms,optimized_ms,bounds_steps);
    }
    // Synthetic PMT: one object, one group (1 VB, 1 IB), one material, one texture.
    PcPmtResources r{};r.system.assign(0x1b0,0);Bytes s(r.system.data(),r.system.size());
    std::vector<std::uint8_t> video(0xa0,0);for(unsigned k=0;k<12;++k)video[k]=std::uint8_t(0x40+k);
    r.video=video.data();r.video_size=video.size();
    s.put32(4,1);s.put32(8,1);
    const std::uint32_t rec=0x18;
    s.put32(rec+0x04,0x100);s.put32(rec+0x08,0xe0);s.put32(rec+0x0c,0x130);s.put32(rec+0x18,0x80);
    s.put32(rec+0x30,0xb0);s.put32(rec+0x34,0x150);
    s.put32(0x80+0x24,1);s.put32(0x80+0x2c,1);
    s.put32(0xb0,1);s.put32(0xb0+0x18,6);s.put32(0xb0+0x1c,12);s.put32(0xb0+0x20,0x2);s.put32(0xb0+0x28,0);
    s.put32(0xe0,0xf0);s.put32(0xf0+4,0);
    s.put32(0x100,0x110);s.put32(0x110+4,0x120);for(unsigned k=0;k<6;++k)s.put8(0x120+k,std::uint8_t(k+1));
    for(unsigned l=0;l<3;++l)s.puti(0x150+8+l*0x14+0x10,-1);
    s.put32(0x68+4,0x20);s.put32(0x68+0x10,0);
    std::vector<std::uint8_t> immutable(16u+r.system.size());
    std::memcpy(immutable.data()+16u,r.system.data(),r.system.size());r.source=immutable.data();r.source_bytes=immutable.size();
    const auto initial=r;
    Device dev;PcShaderCache cache{};PcShaderGlobals globals{};PcPmtLoadCursor cur{};
    pmt_objects_begin_42e490(r,cur);
    CHECK(s.u32(0x14)==0x18&&r.object_count_0c==1);
    CHECK(pmt_objects_step_42e4f0(r,cur,dev,cache,globals));
    CHECK(cur.object_95b230==1&&cur.offset_95b234==0x54);
    CHECK(r.index_sources.size()==1&&r.index_sources[0].size()==1);
    CHECK(r.index_sources[0][0].handle==s.u32(0x100)&&r.index_sources[0][0].offset==0x120u&&r.index_sources[0][0].bytes==6u);
    CHECK(r.index_sources[0][0].data==immutable.data()+16u+0x120u);
    const auto* exact_upload=r.index_sources[0][0].data;s.put8(0x120,0xffu);
    CHECK(exact_upload[0]==1u&&dev.buffers[r.index_sources[0][0].handle-1u][0]==1u);s.put8(0x120,1u);
    {
        auto changed=initial;changed.system[0x120]^=0xffu;Device changed_device;PcShaderCache changed_cache;PcPmtLoadCursor loading;
        pmt_objects_begin_42e490(changed,loading);CHECK(pmt_objects_step_42e4f0(changed,loading,changed_device,changed_cache,globals));
        const auto& binding=changed.index_sources[0][0];CHECK(binding.handle&&!binding.data&&binding.offset==0x120u&&binding.bytes==6u);
        CHECK(changed_device.buffers[binding.handle-1u][0]==std::uint8_t(1u^0xffu));
    }
    pmt_textures_begin_42e850(r,cur);
    CHECK(r.texture_table_24==0x54&&s.u32(0x54)==0x58&&r.texture_records_04==0x68);
    CHECK(pmt_textures_step_42e8c0(r,cur,dev));
    const std::vector<std::uint32_t> expected{26,0x100b,0x100c,27,0x100b,0x100c,86,91,0x5001};
    CHECK(dev.calls==expected);
    CHECK(s.u32(0xe0)==1&&s.u32(0x100)==2);
    CHECK(dev.buffers[0][0]==0x40&&dev.buffers[0][11]==0x4b&&dev.buffers[1][0]==1&&dev.buffers[1][5]==6);
    CHECK(s.u32(0x130)==4&&s.u32(0x130+4)==3&&s.u32(0x130+8)==1);
    CHECK(s.u32(0x58)==5);
    CHECK(dev.textures[0].data==video.data()+0x20&&dev.textures[0].size==0x80&&!dev.textures[0].cube&&dev.textures[0].mip_levels==4);
    s.put32(0x150+4,4u); // authored opposite-direction material (Florida rail)
    pmt_material_shaders_again(r,1,dev,cache,globals);
    CHECK(dev.shader_tokens.back()==pc_direction);
    const auto pc_handle=s.u32(0x130);
    s.put32(rec,en::ArcadeObjectLightingTag);
    pmt_material_shaders_again(r,1,dev,cache,globals);
    CHECK(dev.shader_tokens.back()==link_vertex_shader_40e140(0x80000040u,true)&&s.u32(0x130)!=pc_handle);
    const auto arcade_handle=s.u32(0x130);
    // Scene shader-kind switches must retain the provenance too.
    CHECK(pmt_object_shaders_4103f0(r,0,1,dev,cache,globals)==1u);
    CHECK(s.u32(0x130)==arcade_handle);
    s.put32(rec,0u);globals.arcade_lighting=true; // caller cannot turn a PC object into arcade data
    CHECK(pmt_object_shaders_4103f0(r,0,1,dev,cache,globals)==1u);
    CHECK(s.u32(0x130)==pc_handle);
    // A reused owner starting another partial load cannot authorize old IBs.
    pmt_objects_begin_42e490(r,cur);CHECK(r.index_sources.empty());
    std::printf("pc pmt loader: %u checks\n",checks);
    return 0;
}
