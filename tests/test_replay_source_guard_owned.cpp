#include "platform/pc_replay_source_guard.hpp"
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/retail_asset_store.hpp"
#include "enhancements/tweaks.hpp"
#include "system/exe_image.hpp"
#include <cstdio>
#include <stdexcept>
using namespace outrun;
using namespace platform;
using namespace platform::pmt_records;
unsigned checks;
void check(bool value,const char* text){++checks;if(!value)throw std::runtime_error(text);}
int main(int argc,char** argv){try{
    check(argc==2&&exe_image_autoload(),"Owned input missing");
    enhancements::set_tweak(enhancements::Tweak::ArcadeModels,false);
    enhancements::set_tweak(enhancements::Tweak::XboxLighting,true);
    RetailAssetStore store;std::string error;check(retail_asset_store_open(store,argv[1],&error),"Owned root unavailable");
    std::vector<std::uint8_t> data;check(retail_asset_read_relative_inflated(store,"Stage/BEAC/cs_CS_BEAC_pmt.sz",data,128u<<20,&error),"Owned bank unavailable");
    PcSoftD3D9Device device(8,8);device.count_only=true;auto scene=std::make_unique<PcSceneRenderer>(device);
    check(scene->load_bank(219,std::move(data),error),"Owned bank load failed");auto* bank=scene->bank_resources(219);
    const auto object=pmt<pmt_records::PmtObject>(bank->system,324);
    std::fprintf(stderr,"Actual object info=%x nodes=%x matrices=%x meshes=%x materials=%x colours=%x; info first=%x matrix=%x mesh=%x material-count=%u colour-count=%u\n",object.info,object.nodes,object.matrices,object.meshes,object.materials,object.colours,
        pmt_u32(bank->system,object.info),pmt_u32(bank->system,object.info+4),pmt_u32(bank->system,object.info+8),pmt_u32(bank->system,object.info+0x2c),pmt_u32(bank->system,object.info+0x30));
    ordinary_replay::SourceBankRefs source;check(ordinary_replay::capture_coastal_dependencies(source,219,*bank,324),"Actual coastal dependency capture failed");
    auto current=[&](unsigned resource){return scene->bank_resources(resource);};check(source.reacquire_and_match(current)==bank,"Actual source mismatch");
    bank->system[324]^=1;check(!source.reacquire_and_match(current),"Object mutation escaped dependency proof");bank->system[324]^=1;
    bank->system[bank->texture_table_24]^=1;check(!source.reacquire_and_match(current),"Texture-table indirection mutation escaped dependency proof");bank->system[bank->texture_table_24]^=1;
    check(source.reacquire_and_match(current)==bank,"Restored dependency source failed");
    PcPmtResources replacement;check(!source.reacquire_and_match([&](unsigned){return &replacement;}),"Replacement bank identity accepted");
    
    const auto nodes=pmt_node_count(bank->system.data(),bank->system.size(),object);
    unsigned selected=0;PmtNode chosen{};
    for(unsigned n=0;n<nodes;++n){const auto node=pmt<PmtNode>(bank->system,object.nodes+n*sizeof(PmtNode));
        if(node.flags==0x2au&&node.matrix>=0&&node.mesh[0]>=0){if(!selected)chosen=node;++selected;}}
    check(nodes==311&&selected>0,"Actual node-count contract changed");
    const auto mesh=pmt<PmtMesh>(bank->system,object.meshes+unsigned(chosen.mesh[0])*sizeof(PmtMesh));
    const auto primitive=pmt<PmtPrimitive>(bank->system,object.primitives+mesh.first_primitive*sizeof(PmtPrimitive));
    const auto draw=pmt<PmtDraw>(bank->system,object.draws+primitive.first_draw[1]*sizeof(PmtDraw));
    const auto material=pmt<PmtMaterial>(bank->system,object.materials+draw.material*sizeof(PmtMaterial));
    const auto material_count=pmt_u32(bank->system,object.info+0x2c);
    const unsigned offsets[]{object.info,object.nodes,object.matrices+unsigned(chosen.matrix)*64u,
        object.meshes+unsigned(chosen.mesh[0])*unsigned(sizeof(PmtMesh)),object.primitives+mesh.first_primitive*unsigned(sizeof(PmtPrimitive)),
        object.draws+primitive.first_draw[1]*unsigned(sizeof(PmtDraw)),object.ranges+draw.range*unsigned(sizeof(PmtRange)),
        object.groups+primitive.group*unsigned(sizeof(PmtGroup)),object.materials+draw.material*unsigned(sizeof(PmtMaterial)),
        object.colours+material.colour_index*0x48u,object.shader_records+primitive.group*material_count*unsigned(sizeof(PmtShaderRecord)),
        object.vertex_buffers+primitive.group*16u,object.index_buffers+primitive.group*4u,
        pmt_u32(bank->system,bank->texture_table_24)+material.layer[0].texture*4u};
    for(const auto at:offsets){bank->system.at(at)^=1u;check(!source.reacquire_and_match(current),"Actual dependency mutation escaped");
        bank->system.at(at)^=1u;check(source.reacquire_and_match(current)==bank,"Restored actual dependency rejected");}
    const auto bytes=source.bytes();scene.reset();check(!source.reacquire_and_match([](unsigned)->const PcPmtResources*{return nullptr;}),"Dead retained bank was consumed");
    std::printf("Owned source guard: %u checks; nodes=%u selected=%u dependency-bytes=%zu;14 dependency-family mutations +object/texture/replacement/dead-source refusals passed\n",checks,nodes,selected,bytes);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Source guard probe: %s\n",e.what());return 1;}}
