#pragma once
// PRIVATE source corpus/paired outcome helpers. Add the repository tests
// directory to the private driver's include path; never change runtime paths.
#define main retained_static_material_scene_main
#include "../test_static_material_control_scene.cpp"
#undef main
#include "platform/pc_native_pass_producer.hpp"
#include "enhancements/arcade_models.hpp"
#include <filesystem>
#include <map>

struct PassQueueDevice:Device {
    native_course_api::Transport* transport{};
    native_course_api::Transport* native_course_transport()noexcept override{return transport;}
    void set_indices(unsigned value)override{PcSoftD3D9Device::set_indices(value);}
    bool pass_live_handle(unsigned handle)const{return !handle||object(handle)!=nullptr;}
    unsigned pass_handle_refs(unsigned handle)const{const auto* value=object(handle);return value?value->refs:0u;}
    std::vector<unsigned> vertex_tokens(unsigned handle)const{
        const auto* value=object(handle);return value?pc_shader_program_tokens(value->program):std::vector<unsigned>{};
    }
    std::vector<unsigned> pixel_tokens(unsigned handle)const{
        const auto* value=object(handle);return value?pc_shader_program_tokens(value->program):std::vector<unsigned>{};
    }
};

inline void pass_queue_restore_cpu(PcRenderGlobals& globals,const Cpu& state){
    check(globals.ranges.size()==state.words.size(),"Paired CPU range count changed");
    globals.materialize_pixel_block();
    for(std::size_t k=0;k<state.words.size();++k){check(globals.ranges[k].words.size()==state.words[k].size(),"Paired CPU range size changed");
        std::copy(state.words[k].begin(),state.words[k].end(),globals.ranges[k].words.begin());}
    globals.stack_410dd0=state.stack;globals.arcade_cube_sampler_active=state.cube;
    globals.arcade_combiner_constants=state.combiner;globals.arcade_cube_sampler_saved=state.saved;
    globals.sky_exposure=state.auxiliary[0];globals.sampler_filters_dirty=state.auxiliary[1];
    globals.authored_sampler_mask=state.auxiliary[2];globals.pixel_variant=state.auxiliary[3];
    globals.pixel_program_exposure=bool(state.auxiliary[4]);globals.pixel_program_exposure_known=bool(state.auxiliary[5]);
}

inline void pass_queue_pixel_state_diagnostic(const Cpu& state,const char* label){
    render_state::PixelPipeline pixel;std::memcpy(&pixel,state.words.at(3u).data(),sizeof pixel);
    std::fprintf(stderr,"CPU_PIXEL label=%s mode=%u applied=%u dirty=%u slots=%08x bound_mask=%08x alpha_test=%u colour_write=%08x alpha_ref=%08x alpha_scale=%08x\n",
        label,pixel.mode,pixel.applied_mode,pixel.dirty,pixel.block.slots,pixel.block.bound_mask,pixel.alpha_test,pixel.colour_write,pixel.alpha_ref,pixel.alpha_scale);
    for(unsigned s=0;s<5u;++s){const auto& stage=pixel.stage[s];const auto& first=stage.entry[0];
        std::fprintf(stderr,"CPU_PIXEL_STAGE label=%s stage=%u colours=%u alphas=%u colour_mode=%u alpha_mode=%u bound=%u c0=%08x ca0=%08x a0=%08x aa0=%08x packed_a=%08x packed_b=%08x\n",
            label,s,stage.colour_count,stage.alpha_count,pixel.colour_mode[s],pixel.alpha_mode[s],s<4u?pixel.texture[s].bound:~0u,
            first.colour_op,first.colour_arg,first.alpha_op,first.alpha_arg,first.constant_a,first.constant_b);
        for(unsigned k=0;k<std::min(9u,std::max(stage.colour_count,stage.alpha_count));++k){const auto& entry=stage.entry[k];
            std::fprintf(stderr,"CPU_PIXEL_ACTIVE label=%s stage=%u entry=%u colour_live=%u alpha_live=%u c=%08x ca=%08x a=%08x aa=%08x\n",
                label,s,k,unsigned(k<stage.colour_count),unsigned(k<stage.alpha_count),entry.colour_op,entry.colour_arg,entry.alpha_op,entry.alpha_arg);}
    }
    for(unsigned k=0;k<std::min(9u,pixel.block.slots&15u);++k)
        std::fprintf(stderr,"CPU_PIXEL_BLOCK label=%s slot=%u c=%08x ca=%08x a=%08x aa=%08x packed_a=%08x packed_b=%08x\n",label,k,
            pixel.block.colour_op[k],pixel.block.colour_arg[k],pixel.block.alpha_op[k],pixel.block.alpha_arg[k],pixel.block.constant_a[k],pixel.block.constant_b[k]);
}

inline void pass_queue_setup(PcSceneRenderer& scene,PassQueueDevice& device,const QueueInput& input){
    auto& context=scene.flush_context();auto& globals=scene.globals();context.queue_tag=input.tag;
    driving::PcMatrix16 view,projection;std::memcpy(view.data(),input.camera.data(),64u);std::memcpy(projection.data(),input.camera.data()+16u,64u);
    render_set_matrix_410f90(context,view,0u);render_set_matrix_410f90(context,projection,1u);
    std::memcpy(&globals.pass(0u),input.passes.data(),24u);std::memcpy(&globals.pass(1u),input.passes.data()+6u,24u);
    device.set_render_state(d3d9::RS_ZENABLE,input.states[0]);device.set_render_state(d3d9::RS_ZFUNC,input.states[2]);
    device.set_render_state(d3d9::RS_CULLMODE,input.states[7]);
}

inline void pass_queue_load_corpus(PcSceneRenderer& scene,const char* owned_root){
    RetailAssetStore store;std::string error;check(retail_asset_store_open(store,owned_root,&error),"Owned source root unavailable");
    for(const auto& input:scene_capture::banks){std::vector<unsigned char> bytes;
        check(retail_asset_read_relative_inflated(store,input.path,bytes,128u<<20,&error),"Owned captured source bank unavailable");
        check(crc32(0u,bytes.data(),unsigned(bytes.size()))==input.crc,"Owned captured source CRC changed");
        check(scene.load_bank(input.id,std::move(bytes),error),"Owned captured source bank load failed");}
}

// These are explicitly constructed probes from owned converted source records;
// their sequence/frequency is not a recovered arcade gameplay capture.
inline void pass_queue_add_converted(PcSceneRenderer& scene,std::vector<QueueInput>& queues,
        const char* owned_root,const char* arcade_root){
    std::string error;
    for(const auto& source:std::array<std::pair<const char*,unsigned>,2>{{{"BEAC",14u},{"PALM",15u}}}){
        const std::string relative=std::string("Stage/")+source.first+"/cs_CS_"+source.first+"_pmt.sz";
        std::vector<unsigned char> bytes;
        check(enhancements::arcade_model_file(arcade_root,relative,(std::filesystem::path(owned_root)/relative).string(),bytes),"Owned converted source unavailable");
        const auto hash=crc32(0u,bytes.data(),unsigned(bytes.size()));
        check(bytes.size()>=24u,"Converted PMT header truncated");
        driving::Bytes archive(bytes.data(),bytes.size());const auto system_size=archive.u32(8u);
        check(std::uint64_t(system_size)+16u<=bytes.size(),"Converted PMT system outside source");
        driving::Bytes system(bytes.data()+16u,system_size);const auto expected_objects=system.u32(4u);
        std::vector<unsigned> expected_materials;expected_materials.reserve(expected_objects);
        for(unsigned o=0;o<expected_objects;++o){const auto at=0x18u+o*sizeof(pmt_records::PmtObject);
            expected_materials.push_back(system.u32(system.u32(at+0x18u)+0x2cu));}
        const auto expected_bytes=bytes.size();
        check(!scene.bank_resources(source.second),"Converted destination already contains a different source bank");
        check(scene.load_bank(source.second,std::move(bytes),error),"Converted source load failed");
        auto& bank=*scene.bank_resources(source.second);check(pc_prepare_native_pass_source(source.second,bank),"Converted stable source missing");
        check(bank.source&&bank.source_bytes==expected_bytes&&crc32(0u,bank.source,unsigned(bank.source_bytes))==hash,"Actual loaded converted immutable bytes differ");
        check(bank.object_count_0c==expected_objects&&bank.native_pass_source->objects.size()==expected_objects,"Actual converted object count differs");
        check(bank.native_pass_source->identity==&bank&&bank.native_pass_source->resource==source.second&&
            bank.native_pass_source->revision==bank.native_pass_source_revision,"Actual converted stable source identity differs");
        std::uint64_t declared_materials=0,prepared_materials=0;
        for(unsigned o=0;o<expected_objects;++o){const auto object=pmt_records::pmt<pmt_records::PmtObject>(bank.system,0x18u+o*sizeof(pmt_records::PmtObject));
            check(pmt_records::pmt_u32(bank.system,object.info+0x2cu)==expected_materials[o],"Actual converted material header count differs");
            declared_materials+=expected_materials[o];prepared_materials+=bank.native_pass_source->objects[o].materials.size();}
        check(expected_objects&&declared_materials&&prepared_materials,"Actual converted source lacks owned objects/materials");
        QueueInput input;input.id=input.tag=0xa100u+source.second;
        for(unsigned k=0;k<32u;++k)input.camera[k]=render_state::bits(k%16u%5u==0u?1.f:0.f);
        input.passes={1,1,0,8,0,7,1,0,1,8,0,7};input.states[0]=1u;input.states[2]=d3d9::CMP_LESSEQUAL;input.states[7]=d3d9::CULL_CW;
        const native_course_api::SceneMatrix identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        for(unsigned pass=0;pass<2u;++pass)for(unsigned o=0;o<bank.native_pass_source->objects.size()&&input.order.size()<(pass+1u)*64u;++o){
            const auto& object=bank.native_pass_source->objects[o];
            for(unsigned n=0;n<object.nodes.size()&&input.order.size()<(pass+1u)*64u;++n){const auto& node=object.nodes[n];
                if(!node.valid||!(node.flags&(1u<<pass)))continue;
                for(const auto m:node.meshes){if(m==PcSceneNone||m>=object.meshes.size()||!object.meshes[m].valid||object.meshes[m].draws[pass].empty())continue;
                    pmt_records::DrawEntry entry{};entry.resource=source.second;entry.id_high=source.second<<16u;
                    entry.object=unsigned(0x18u+o*sizeof(pmt_records::PmtObject));entry.node=unsigned(object.header.nodes+n*sizeof(pmt_records::PmtNode));
                    entry.mesh=object.meshes[m].offset;entry.palette_count=1u;entry.matrix=unsigned(input.queue.matrices.size());
                    std::array<unsigned,15> words{};std::memcpy(words.data(),&entry,sizeof entry);input.queue.entries.push_back(words);
                    const auto raw=pmt_records::pmt<pmt_records::PmtNode>(bank.system,entry.node);auto world=identity;
                    if(raw.matrix>=0)world=pmt_records::pmt<native_course_api::SceneMatrix>(bank.system,object.header.matrices+unsigned(raw.matrix)*64u);
                    std::array<unsigned char,64> matrix{};std::memcpy(matrix.data(),world.data(),64u);input.queue.matrices.push_back(matrix);
                    input.order.push_back(unsigned(input.order.size()));break;
                }
            }
        }
        input.queue.count=input.queue.capacity=unsigned(input.order.size());input.queue.matrix_count=input.queue.matrix_capacity=unsigned(input.queue.matrices.size());
        check(input.queue.count>0u,"Converted source queue empty");
        std::printf("PASS_SOURCE course=%s resource=%u converted_crc=%08x loaded_crc=%08x objects=%u declared_materials=%llu prepared_materials=%llu entries=%u synthetic_order=1\n",
            source.first,source.second,hash,crc32(0u,bank.source,unsigned(bank.source_bytes)),expected_objects,
            (unsigned long long)declared_materials,(unsigned long long)prepared_materials,input.queue.count);
        queues.push_back(std::move(input));
    }
}

inline void pass_queue_gpu_state_diff(const PcSurfaceDeviceSnapshot& expected,const PcSurfaceDeviceSnapshot& actual,
        std::size_t draw,const char* phase,unsigned max_reported=16u){
    unsigned reported=0u,total=0u;
    const auto word=[&](const char* kind,std::size_t slot,std::size_t key,unsigned a,unsigned b){
        if(a==b)return;++total;if(reported++>=max_reported)return;
        std::fprintf(stderr,"GPU_DIFF phase=%s draw=%zu kind=%s slot=%zu key=%zu expected=%08x actual=%08x\n",phase,draw,kind,slot,key,a,b);
    };
    word("vertex_shader",0,0,expected.vertex_shader,actual.vertex_shader);
    word("declaration",0,0,expected.declaration,actual.declaration);word("indices",0,0,expected.indices,actual.indices);
    word("pixel_shader",0,0,expected.material.shader,actual.material.shader);
    for(std::size_t k=0;k<expected.material.render.size();++k)word("render",0,k,expected.material.render[k],actual.material.render[k]);
    for(std::size_t s=0;s<expected.material.sampler.size();++s)for(std::size_t k=0;k<expected.material.sampler[s].size();++k)
        word("sampler",s,k,expected.material.sampler[s][k],actual.material.sampler[s][k]);
    for(std::size_t s=0;s<expected.material.stage.size();++s)for(std::size_t k=0;k<expected.material.stage[s].size();++k)
        word("texture_stage",s,k,expected.material.stage[s][k],actual.material.stage[s][k]);
    for(std::size_t s=0;s<expected.material.textures.size();++s)word("texture",s,0,expected.material.textures[s],actual.material.textures[s]);
    for(std::size_t r=0;r<expected.constants.size();++r)for(unsigned c=0;c<4u;++c)
        word("vs_constant",r,c,render_state::bits(expected.constants[r][c]),render_state::bits(actual.constants[r][c]));
    for(std::size_t r=0;r<expected.material.constants.size();++r)for(unsigned c=0;c<4u;++c)
        word("ps_constant",r,c,render_state::bits(expected.material.constants[r][c]),render_state::bits(actual.material.constants[r][c]));
    for(std::size_t s=0;s<expected.streams.size();++s){word("stream_buffer",s,0,expected.streams[s].buffer,actual.streams[s].buffer);
        word("stream_offset",s,0,expected.streams[s].offset,actual.streams[s].offset);word("stream_stride",s,0,expected.streams[s].stride,actual.streams[s].stride);}
    std::fprintf(stderr,"GPU_DIFF_TOTAL phase=%s draw=%zu words=%u reported=%u\n",phase,draw,total,std::min(total,max_reported));
}

inline bool pass_queue_same_pixel_identity(PassQueueDevice& device,unsigned expected,unsigned actual,const char* phase,std::size_t draw){
    if(expected==actual)return true;
    if(!expected||!actual||!device.pass_live_handle(expected)||!device.pass_live_handle(actual))return false;
    const auto a=device.pixel_tokens(expected),b=device.pixel_tokens(actual);
    if(a.empty()||b.empty()||a!=b)return false;
    // Exact full vector equality above is the certificate. This ledger only
    // avoids repeating the same literal proof bytecode for each accepted bind.
    struct Evidence {std::uint64_t id{};std::vector<unsigned> tokens;};
    static std::map<std::pair<unsigned,unsigned>,Evidence> evidence;static std::uint64_t sequence=0;
    auto& proof=evidence[{expected,actual}];
    if(proof.tokens!=a){proof.id=++sequence;proof.tokens=a;
        std::fprintf(stdout,"PS_IDENTITY_TOKENS proof=%llu words=%zu",(unsigned long long)proof.id,a.size());
        for(auto word:a)std::fprintf(stdout," %08x",word);std::fprintf(stdout,"\n");}
    std::fprintf(stdout,"PS_IDENTITY phase=%s draw=%zu expected=%u actual=%u words=%zu full_equal=1 live_nonzero=1 proof=%llu\n",
        phase,draw,expected,actual,a.size(),(unsigned long long)proof.id);
    return true;
}

inline void pass_queue_same_gpu_draws(PassQueueDevice& device,const std::vector<Draw>& expected,const std::vector<Draw>& actual){
    if(expected.size()!=actual.size())std::fprintf(stderr,"GPU_DRAW_COUNT expected=%zu actual=%zu\n",expected.size(),actual.size());
    check(expected.size()==actual.size(),"Whole-pass GPU draw count changed");
    for(std::size_t k=0;k<expected.size();++k){const auto& a=expected[k];const auto& b=actual[k];
        auto device_state=b.device;
        if(a.device.material.shader!=device_state.material.shader&&
            !a.pixel_program.empty()&&a.pixel_program==b.pixel_program&&
            pass_queue_same_pixel_identity(device,a.device.material.shader,device_state.material.shader,"draw_bound_ps",k))
            device_state.material.shader=a.device.material.shader;
        if(a.args!=b.args)for(unsigned n=0;n<a.args.size();++n)if(a.args[n]!=b.args[n])
            std::fprintf(stderr,"GPU_ARGUMENT_DIFF draw=%zu argument=%u expected=%u actual=%u\n",k,n,a.args[n],b.args[n]);
        check(a.args==b.args,"Whole-pass draw order/geometry changed");
        if(!same(a.device,device_state)){
            std::fprintf(stderr,"GPU_PROGRAM_CONTEXT draw=%zu vertex_equal=%u pixel_equal=%u expected_vs=%u actual_vs=%u expected_ps=%u actual_ps=%u\n",
                k,unsigned(a.vertex_program==b.vertex_program),unsigned(a.pixel_program==b.pixel_program),a.device.vertex_shader,b.device.vertex_shader,a.device.material.shader,b.device.material.shader);
            pass_queue_gpu_state_diff(a.device,device_state,k,"draw");
        }
        check(same(a.device,device_state),"Whole-pass GPU-facing state changed");
        const auto tokens=[&](const char* kind,const auto& a,const auto& b){
            if(a==b)return;std::fprintf(stderr,"GPU_PROGRAM_DIFF draw=%zu kind=%s expected_words=%zu actual_words=%zu\n",k,kind,a.size(),b.size());
            for(std::size_t n=0;n<std::min(a.size(),b.size());++n)if(a[n]!=b[n]){
                std::fprintf(stderr,"GPU_PROGRAM_WORD draw=%zu kind=%s word=%zu expected=%08x actual=%08x\n",k,kind,n,a[n],b[n]);break;}
        };
        tokens("vertex",a.vertex_program,b.vertex_program);tokens("pixel",a.pixel_program,b.pixel_program);
        check(a.vertex_program==b.vertex_program&&a.pixel_program==b.pixel_program,"Whole-pass source shader program changed");
        if(a.vertex_outputs!=b.vertex_outputs)std::fprintf(stderr,"GPU_VERTEX_OUTPUT_DIFF draw=%zu expected=%016llx actual=%016llx\n",k,
            (unsigned long long)a.vertex_outputs,(unsigned long long)b.vertex_outputs);
        check(a.vertex_outputs==b.vertex_outputs,"Whole-pass transformed vertex outputs changed");
    }
}

inline void pass_queue_entry_census(const std::vector<QueueInput>& queues){
    std::map<unsigned,std::uint64_t> flags,palettes,morph;std::uint64_t entries=0;
    for(const auto& input:queues)for(unsigned k=0;k<input.queue.count;++k){pmt_records::DrawEntry entry;
        std::memcpy(&entry,input.queue.entries.at(k).data(),sizeof entry);++entries;++flags[entry.flags];++palettes[entry.palette_count];
        if(entry.morph_target)++morph[entry.resource];}
    std::printf("PASS_ENTRY_CENSUS queues=%zu entries=%llu\n",queues.size(),(unsigned long long)entries);
    for(const auto& item:flags)std::printf("PASS_ENTRY_FLAGS flags=%08x instances=%llu\n",item.first,(unsigned long long)item.second);
    for(const auto& item:palettes)std::printf("PASS_ENTRY_PALETTE count=%u instances=%llu\n",item.first,(unsigned long long)item.second);
    for(const auto& item:morph)std::printf("PASS_ENTRY_MORPH resource=%u instances=%llu\n",item.first,(unsigned long long)item.second);
}
