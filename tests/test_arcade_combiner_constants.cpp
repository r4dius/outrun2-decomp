// Packed arcade constants must follow the original byte table, including
// transitions through retained PC objects with identical cached words.
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/pc_pmt_records.hpp"
#include "platform/retail_asset_store.hpp"
#include "enhancements/arcade_models.hpp"
#include "enhancements/tweaks.hpp"
#include "system/exe_image.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace outrun;
using namespace platform::pmt_records;
static unsigned checks;
static void check(bool ok,const char* text){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",text);std::exit(1);}}
struct Device:platform::PcSoftD3D9Device {
    Device():PcSoftD3D9Device(32,24){count_only=true;}
    platform::PcRenderGlobals* globals{};
    bool arcade{};unsigned draws{},maximum_exposures{},ordinary_exposures{};
    std::uint32_t draw_indexed_primitive(std::uint32_t type,std::int32_t base,std::uint32_t first,
        std::uint32_t vertices,std::uint32_t start,std::uint32_t count)override{
        const auto exposure=globals->sky_exposure;
        const float expected=arcade&&exposure==255u?0.f:float(exposure)/255.f;
        check(std::abs(ps_constants[7][3]-expected)<1e-6f,"Actual queued draw receives the original material exposure");
        maximum_exposures+=exposure==255u;ordinary_exposures+=exposure>1u&&exposure<255u;++draws;
        return PcSoftD3D9Device::draw_indexed_primitive(type,base,first,vertices,start,count);
    }
};
int main(int argc,char** argv){try{
    check(argc==2&&platform::exe_image_loaded(),"Provide owned PC assets and OR2_EXE");
    platform::RetailAssetStore store;std::string error;std::vector<std::uint8_t> bytes;
    check(platform::retail_asset_store_open(store,argv[1],&error),"Open owned assets");
    check(platform::retail_asset_read_relative_inflated(store,"STAGE/LAKE/cs_cs_lake_pmt.sz",bytes,128u<<20,&error),"Read actual lake materials");
    Device device;platform::PcSceneRenderer scene(device);device.globals=&scene.globals();
    check(scene.load_bank(0xda,std::move(bytes),error),"Load real PMT buffers and shaders");
    auto& context=scene.flush_context();auto* bank=context.bank(0xda);auto data=bank->view();
    platform::PcRenderQueue queue;std::vector<unsigned> order;
    std::array<std::uint8_t,64> matrix{};const float identity[]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    std::memcpy(matrix.data(),identity,64);queue.matrices.push_back(matrix);
    std::vector<unsigned> objects,colours;
    for(unsigned i=0;i<bank->object_count_0c;++i){
        const auto offset=data.u32(bank->object_table_20)+i*sizeof(PmtObject);
        const auto object=pmt<PmtObject>(bank->system,offset);objects.push_back(offset);
        for(unsigned c=0;c<data.u32(object.info+0x30);++c)colours.push_back(object.colours+c*0x48u+0x44u);
        for(unsigned n=0;n<pmt_node_count(bank->system.data(),bank->system.size(),object);++n){
            const auto node=pmt<PmtNode>(bank->system,object.nodes+n*sizeof(PmtNode));if(node.mesh[0]<0)continue;
            DrawEntry entry{};entry.resource=0xda;entry.object=offset;entry.node=object.nodes+n*sizeof(PmtNode);
            entry.mesh=object.meshes+unsigned(node.mesh[0])*sizeof(PmtMesh);entry.palette_count=1;
            std::array<unsigned,15> words{};std::memcpy(words.data(),&entry,sizeof entry);
            order.push_back(unsigned(queue.entries.size()));queue.entries.push_back(words);
        }
    }
    queue.count=unsigned(queue.entries.size());check(queue.count&&!colours.empty(),"Nonempty real queued-draw fixture");
    enhancements::set_tweak(enhancements::Tweak::SkyGlow,true);
    const float full_alpha=1.f;std::memcpy(&scene.globals().reflection().alpha,&full_alpha,sizeof full_alpha);
    platform::PcRenderStageOps stages{context};
    for(float alpha:{3.f,.5f,3.f}){
        for(auto offset:colours)data.putf(offset,alpha);
        for(bool arcade:{false,true,false,true,false}){
            device.arcade=arcade;
            for(auto offset:objects)data.put32(offset,arcade?enhancements::ArcadeObjectLightingTag:0u);
            platform::render_pass_record_4044f0(scene.globals(),0,0,1,128,15);
            platform::render_pass_record_4044f0(scene.globals(),1,0,1,128,15);
            const auto before=device.draws;
            platform::render_queue_flush_405890(context,queue,order);
            check(device.draws>before,"Every ownership transition executes actual material draws");
            stages.constants_40b4b0(0xfffe80ffu,2,0xff00feffu);
            const auto& a=device.ps_constants[4];const auto& b=device.ps_constants[5];
            const auto equal=[](float a,float b){return std::abs(a-b)<1e-6f;};
            check(equal(a[0],254.f/255.f)&&equal(a[1],128.f/255.f)&&equal(a[2],arcade?0.f:1.f)&&equal(a[3],arcade?0.f:1.f),"Packed conversion preserves 254 and changes only arcade 255");
            check(b[0]==0.f&&equal(b[1],254.f/255.f)&&equal(b[2],arcade?0.f:1.f)&&equal(b[3],arcade?0.f:1.f),"Second packed constant follows the same ownership");
            for(unsigned byte=0;byte<256;++byte){
                const auto word=byte*0x01010101u;stages.constants_40b4b0(word,2,word);
                const float expected=arcade&&byte==255u?0.f:float(byte)/255.f;
                for(unsigned c=0;c<4;++c)
                    check(arcade?device.ps_constants[4][c]==expected:equal(device.ps_constants[4][c],expected),
                          "All arcade table entries match float division exactly; PC retains its normalization");
            }
        }
    }
    check(device.maximum_exposures&&device.ordinary_exposures,"Both saturated and ordinary exposures were exercised");
    check(device.errors.empty(),"Queued material transitions introduce no device errors");
    std::printf("arcade_combiner_constants: %u checks, %u real draws passed\n",checks,device.draws);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 2;}}
