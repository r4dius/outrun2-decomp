#include "platform/pc_static_material_control.hpp"
#include "platform/pc_render_flush.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "platform/pc_render_cpu_cache.hpp"
#include "system/perf.hpp"
#include "system/runtime_attribution.hpp"
#include "enhancements/arcade_models.hpp"
#include <cstdio>
#include <cstring>
#include <stdexcept>
using namespace outrun;using namespace platform;using namespace platform::pmt_records;
namespace {
unsigned checks;
void check(bool v,const char* message){++checks;if(!v)throw std::runtime_error(message);}
u32 reader(u32 address){return address>=0x61e750u&&address<0x61e784u?4u:1u;}
u32 throwing_reader(u32){throw std::bad_alloc();}
struct Fixture {
    PcPmtResources bank;std::unique_ptr<PcStaticMaterialBank> owner;
    Fixture(){
        bank.system.resize(8192);bank.object_count_0c=6;bank.object_table_20=0x14;bank.texture_table_24=0x180;
        auto s=bank.view();s.put32(4,6);s.put32(8,1);s.put32(0x14,0x18);s.put32(0x180,0x1800);bank.prepared_objects.resize(6);
        unsigned slot=0;
        for(auto index:PcStaticMaterialObjects){
            PmtObject o{};o.info=0x200+slot*0x80;o.materials=0x600+slot*0x100;std::memcpy(bank.system.data()+0x18+index*sizeof o,&o,sizeof o);s.put32(o.info+0x2c,1);
            PmtMaterial m{};m.flags=0x5400;m.layer[0].flags=(1u<<10)|(3u<<13)|(2u<<16)|(1u<<19);m.layer[0].texture=0;m.layer[1].texture=m.layer[2].texture=~0u;std::memcpy(bank.system.data()+o.materials,&m,sizeof m);
            PcPmtResources::PreparedPrimitive p{};p.group.frames=1;p.group.stride=32;p.group.unknown20=0x112;
            PcPmtResources::PreparedDraw d{};d.draw.material=0;d.material_offset=o.materials;p.draws[0].push_back(d);bank.prepared_objects[index].primitives.push_back(std::move(p));++slot;
        }
    }
    void prepare(){owner=pc_prepare_static_material_bank(219,bank,reader);bank.static_material_control=owner.get();check(owner&&owner->programs.size()==6,"Synthetic source programs prepared");}
};
}
int main(){try{
    check(!g_static_material_control,"Trial defaults Off");g_render_cpu_layers_fast=false;g_object_constants_lazy=false;g_ordered_material_programs=false;g_ordered_material_validate=false;g_surface_batches=false;
    runtime_attribution_set(false);pc_perf_enabled().store(false);
    PcStaticMaterialContext ready{};check(pc_static_material_context_refusal(ready)==PcStaticMaterialRefusal::Ready,"Ready scalar context accepted");
    for(unsigned i=1;i<unsigned(PcStaticMaterialRefusal::Count);++i){if(PcStaticMaterialRefusal(i)==PcStaticMaterialRefusal::AppliedMode)continue;auto c=ready;
        switch(PcStaticMaterialRefusal(i)){
        case PcStaticMaterialRefusal::LayersFast:c.layers_fast=true;break;case PcStaticMaterialRefusal::ArcadeCombiner:c.arcade=true;break;
        case PcStaticMaterialRefusal::ArcadeCubeSampler:c.cube_sampler=true;break;case PcStaticMaterialRefusal::CubeFog:c.cube_fog=true;break;
        case PcStaticMaterialRefusal::IncomingFixedMaterial:c.fixed_material=4;break;case PcStaticMaterialRefusal::PixelMode:c.pixel_mode=12;break;
        case PcStaticMaterialRefusal::UnknownDirty:c.dirty=7;break;
        case PcStaticMaterialRefusal::UnknownSamplerPolicy:c.unknown_sampler=0x80000000u;break;case PcStaticMaterialRefusal::UnknownTextureState:c.unknown_texture=true;break;
        case PcStaticMaterialRefusal::GoalObserver:c.goal=true;break;case PcStaticMaterialRefusal::RuntimeObserver:c.attribution=true;break;default:break;}
        check(pc_static_material_context_refusal(c)==PcStaticMaterialRefusal(i),"Each unknown context has an exact refusal reason");
    }
    ready.dirty=1;check(pc_static_material_context_refusal(ready)==PcStaticMaterialRefusal::Ready,"Ordinary dirty1 remains supported");
    for(auto mode:{5u,12u,~0u})for(auto dirty:{0u,1u}){auto c=ready;c.applied_mode=mode;c.dirty=dirty;check(pc_static_material_context_refusal(c)==PcStaticMaterialRefusal::Ready,"Mode0 accepts AppliedMode history with dirty0 and dirty1");}
    Fixture f;f.prepare();check(f.owner->source.bytes()==1208,"Bounded object/info/material read set only");
    check(f.bank.prepared_objects[0].primitives[0].draws[0][0].static_material_program==0,"Prepared draw has a direct source program link");
    const auto before=f.bank.system;pc_static_material_clear_links(f.bank);check(f.bank.system==before,"Link retirement never mutates source bytes");
    check(!f.bank.static_material_control&&f.bank.prepared_objects[0].primitives[0].draws[0][0].static_material_program==~0u,"Pointers and links cleared together");f.prepare();
    auto& primitive=f.bank.prepared_objects[0].primitives[0];primitive.draws[0][0].static_material_program=~0u;
    pc_static_material_refresh_links(f.bank,0);check(primitive.draws[0][0].static_material_program==0,"Geometry refresh restores direct links");
    primitive.group.stride=36;primitive.group.frames=4;pc_static_material_refresh_links(f.bank,0);check(primitive.draws[0][0].static_material_program==0,"Source material link is independent of geometry format and animation frames");primitive.group.stride=32;primitive.group.frames=1;pc_static_material_refresh_links(f.bank,0);
    PcSoftD3D9Device device(4,4);PcRenderGlobals globals;PcStaticMaterialScratch scratch;
    PcFlushContext c{device,globals,[&](u32 id){return id==219?&f.bank:nullptr;},{},1};c.material_programs_safe=true;c.static_material_control=&scratch;
    auto* active=pc_static_material_begin(c);check(active&&scratch.active,"Serial enabled scratch acquired");
    const auto initial=pc_static_material_stats();check(pc_static_material_program(*active,c,f.bank,0,0x18,0x600)!=nullptr,"Fresh source certificate supplies linked program");
    check(pc_static_material_program(*active,c,f.bank,0,0x18,0x600)!=nullptr&&pc_static_material_stats().source_checks==initial.source_checks+1,"Only one source match per Flush");
    check(!pc_static_material_program(*active,c,f.bank,999,0x18,0x600)&&!pc_static_material_program(*active,c,f.bank,1,0x18,0x600),"Malformed or foreign program links refuse");
    check(!pc_static_material_begin(c)&&scratch.active,"Nested flush cannot reset the active source lease");pc_static_material_end(nullptr);check(scratch.active,"Declined nested scope leaves outer active");pc_static_material_end(active);check(!scratch.active,"Owner releases serial scratch");
    const auto object=pmt<PmtObject>(f.bank.system,0x18);const auto old=pmt_u32(f.bank.system,object.materials+4);f.bank.view().put32(object.materials+4,old^1u);
    active=pc_static_material_begin(c);check(!pc_static_material_program(*active,c,f.bank,0,0x18,0x600)&&!f.owner->source_valid,"Changed source revokes old programs");pc_static_material_end(active);
    f.bank.view().put32(object.materials+4,old);const auto rejected=pc_static_material_stats().source_checks;
    active=pc_static_material_begin(c);check(!pc_static_material_program(*active,c,f.bank,0,0x18,0x600)&&pc_static_material_stats().source_checks==rejected,"Revoked owner never rescans every frame");pc_static_material_end(active);f.prepare();
    {auto replacement=f.bank;c.bank=[&](u32 id){return id==219?&replacement:nullptr;};active=pc_static_material_begin(c);check(!pc_static_material_program(*active,c,f.bank,0,0x18,0x600),"Fresh lookup refuses an old bank identity");pc_static_material_end(active);}c.bank=[&](u32 id){return id==219?&f.bank:nullptr;};f.prepare();
    c.material_programs_safe=false;check(!pc_static_material_begin(c),"Unknown provider stays ordinary");c.material_programs_safe=true;
    auto refused=pc_prepare_static_material_bank(220,f.bank,reader);check(!refused,"Unqualified bank remains ordinary");
    refused=pc_prepare_static_material_bank(219,f.bank,throwing_reader);check(!refused&&!f.bank.static_material_control,"Optional preparation exception publishes no partial owner");f.prepare();
    {const auto old_tag=pmt_u32(f.bank.system,0x18);f.bank.view().put32(0x18,enhancements::ArcadeObjectLightingTag);auto unknown=pc_prepare_static_material_bank(219,f.bank,reader);check(!unknown,"Arcade object tag does not enter PC control scope");f.bank.view().put32(0x18,old_tag);}
    std::unique_ptr<PcStaticMaterialBank> survivor;{Fixture gone;gone.prepare();survivor=std::move(gone.owner);gone.bank.static_material_control=nullptr;}survivor.reset();check(true,"CPU metadata destruction needs no source bank or device");
    std::printf("Static material control: %u checks\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Static material control: %s\n",e.what());return 1;}}
