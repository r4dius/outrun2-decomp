// Exercise the actual converted Palm material draws, including sorted nodes.
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/pc_pmt_records.hpp"
#include "platform/retail_asset_store.hpp"
#include "enhancements/arcade_models.hpp"
#include "enhancements/tweaks.hpp"
#include "system/exe_image.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <tuple>
using namespace outrun;
using namespace platform::pmt_records;
static unsigned checks;
static void check(bool ok,const char* text){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",text);std::exit(1);}}
static std::vector<std::uint8_t> read(const std::string& path){std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){try{
    check(argc==3&&platform::exe_image_loaded(),"Provide owned PC/arcade assets and OR2_EXE");
    platform::configure_goal_render_trace({});platform::g_goal_render_trace->trace_materials=true;
    auto frame=std::make_unique<platform::GoalRenderTrace::Frame>();
    const float identity[]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    std::array<std::uint8_t,256> stack{};std::memcpy(stack.data(),identity,64);
    driving::PcMatrixStack matrices{{stack.data(),stack.size()},0,0,4};
    unsigned backing_draws=0,other_draws=0;
    for(bool arcade:{false,true})for(bool trial:{false,true}){
        platform::PcSoftD3D9Device device(8,8);device.count_only=true;
        platform::PcSceneRenderer scene(device);auto& context=scene.flush_context();
        context.goal_trace=frame.get();context.matrices=&matrices;
        const std::string stage=trial?"palm_t":"palm";
        const auto relative="stage/"+stage+"/cs_cs_"+stage+"_pmt.sz";
        std::vector<std::uint8_t> bytes;
        if(arcade&&!trial)check(enhancements::arcade_model_file(argv[2],relative,std::string(argv[1])+"/"+relative,bytes),"Convert owned arcade Palm");
        else check(platform::retail_asset_inflate_sz(read(std::string(argv[1])+"/"+relative),bytes),"Inflate owned PC Palm bank");
        const unsigned resource=trial?0x1f0u:0xfu;
        std::string error;
        check(scene.load_bank(resource,std::move(bytes),error),"Load actual buffers and materials");
        auto* bank=context.bank(resource);auto data=bank->view();const unsigned offset=data.u32(bank->object_table_20)+2*sizeof(PmtObject);
        const auto object=pmt<PmtObject>(bank->system,offset);
        std::map<std::tuple<bool,unsigned,unsigned,unsigned>,float> authored_bias;
        std::map<std::pair<bool,unsigned>,unsigned> restored_bias;
        for(bool fixes:{false,true})for(bool sorted:{false,true}){
            enhancements::set_tweak(enhancements::Tweak::CourseGeometryFixes,fixes);
            for(unsigned n=0;n<pmt_node_count(bank->system.data(),bank->system.size(),object);++n){
                const unsigned at=object.nodes+n*sizeof(PmtNode);const auto node=pmt<PmtNode>(bank->system,at);if(node.mesh[0]<0)continue;
                data.put32(at,sorted?node.flags|0x200u:node.flags&~0x200u);
                platform::PcRenderQueue queue;std::array<std::uint8_t,64> matrix{};std::memcpy(matrix.data(),identity,64);queue.matrices.push_back(matrix);
                DrawEntry entry{};entry.resource=resource;entry.object=offset;entry.node=at;
                entry.mesh=object.meshes+unsigned(node.mesh[0])*sizeof(PmtMesh);entry.palette_count=1;
                std::array<unsigned,15> words{};std::memcpy(words.data(),&entry,sizeof entry);queue.entries.push_back(words);queue.count=1;
                frame->entries=0;platform::render_pass_record_4044f0(scene.globals(),0,0,1,128,15);
                platform::render_queue_flush_405890(context,queue,{0});
                check(frame->entries<=frame->draws.size(),"All inspected material draws fit the trace");
                for(unsigned k=0;k<frame->entries;++k){const auto& draw=frame->draws[k];if(draw.material==~0u)continue;
                    float bias;std::memcpy(&bias,&draw.depth_bias,4);
                    const auto key=std::make_tuple(sorted,n,draw.material,draw.pass);
                    if(!fixes)authored_bias[key]=bias;
                    const bool target=arcade&&!trial&&fixes&&draw.material==55u;
                    if(target){check(bias>authored_bias.at(key),"Window backing stays behind the facade in actual material draws");++backing_draws;}
                    else {if(fixes)check(bias==authored_bias.at(key),"PC, C2C and ordinary materials preserve their authored depth");++other_draws;}
                }
                const auto state=device.get_render_state(platform::d3d9::RS_DEPTHBIAS);
                if(!fixes)restored_bias[{sorted,n}]=state;
                else check(state==restored_bias.at({sorted,n}),"The draw restores depth bias for subsequent scenery");
                data.put32(at,node.flags);
            }
        }
        check(device.errors.empty(),"Actual PMT flushes have no device errors");
    }
    check(backing_draws>=78&&other_draws>1000,"Both flush paths exercise all arcade backing nodes and ordinary facades");
    std::printf("Palm facade depth: %u checks; %u repaired draws; %u ordinary draws\n",checks,backing_draws,other_draws);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 2;}}
