#include "platform/pc_static_material_control.hpp"
#include "platform/pc_render_flush.hpp"
#include "platform/pc_render_cpu_cache.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "platform/gameplay_diagnostics.hpp"
#include "platform/draw_workload_census.hpp"
#include "platform/render_worker.hpp"
#include "enhancements/arcade_models.hpp"
#include "enhancements/fsr_motion.hpp"
#include "system/perf.hpp"
#include "system/runtime_attribution.hpp"
#include <algorithm>
#include <cstring>

namespace outrun::platform {
namespace {
using namespace pmt_records;
PcStaticMaterialStats stats;
unsigned link_object(PcPmtResources& bank,u32 index,const PcStaticMaterialBank& owner){
    if(index>=bank.prepared_objects.size())return 0;
    const auto at=0x18u+index*sizeof(PmtObject);const PcStaticMaterialBank::ObjectLinks* links=nullptr;
    for(const auto& object:owner.objects)if(object.at==at){links=&object;break;}
    unsigned linked=0;
    for(auto& primitive:bank.prepared_objects[index].primitives)for(auto& pass:primitive.draws)for(auto& draw:pass){
        draw.static_material_program=~0u;
        if(!links||draw.draw.material>=links->count||draw.material_offset!=links->materials+draw.draw.material*sizeof(PmtMaterial))continue;
        draw.static_material_program=links->programs[draw.draw.material];linked+=draw.static_material_program!=~0u;
    }
    return linked;
}
}
void pc_static_material_clear_links(PcPmtResources& bank)noexcept{
    bank.static_material_control=nullptr;
    for(auto& object:bank.prepared_objects)for(auto& primitive:object.primitives)
        for(auto& pass:primitive.draws)for(auto& draw:pass)draw.static_material_program=~0u;
}
void pc_static_material_refresh_links(PcPmtResources& bank,u32 object)noexcept{
    if(const auto* owner=bank.static_material_control;owner&&owner->source_valid)(void)link_object(bank,object,*owner);
}
std::unique_ptr<PcStaticMaterialBank> pc_prepare_static_material_bank(u32 resource,PcPmtResources& bank,PcStaticMaterialExeReader reader)noexcept{
    if(resource!=PcStaticMaterialResource)return {};
    ++stats.preparations;
    try{
        pc_static_material_clear_links(bank);
        if(bank.object_count_0c<=PcStaticMaterialObjects.back()||bank.object_count_0c>256||bank.prepared_objects.size()!=bank.object_count_0c)return {};
        const auto table=pmt_u32(bank.system,bank.object_table_20);if(table!=0x18u)return {};
        for(auto index:PcStaticMaterialObjects)if(pmt_u32(bank.system,table+index*sizeof(PmtObject))==enhancements::ArcadeObjectLightingTag)return {};
        if(!reader)reader=pc_shader_data_u32;
        auto owner=std::make_unique<PcStaticMaterialBank>();owner->identity=&bank;owner->source.begin(resource,bank);
        if(!owner->source.retain(bank,bank.object_table_20,4)||!owner->source.retain(bank,4,4))return {};
        unsigned linked=0;
        unsigned object_slot=0;
        for(auto index:PcStaticMaterialObjects){
            const auto at=table+index*sizeof(PmtObject);const auto object=pmt<PmtObject>(bank.system,at);
            if(!object.info||!owner->source.retain(bank,at,sizeof object)||!owner->source.retain(bank,object.info,0x34))return {};
            const auto materials=pmt_u32(bank.system,object.info+0x2c);
            if(!materials||materials>256||!owner->source.retain(bank,object.materials,std::size_t(materials)*sizeof(PmtMaterial)))return {};
            auto& links=owner->objects[object_slot++];links.at=at;links.materials=object.materials;links.count=materials;links.programs.fill(~0u);
            for(u32 material=0;material<materials;++material){
                PcStaticMaterialProgram p;p.object=at;p.offset=object.materials+material*sizeof(PmtMaterial);p.material=pmt<PmtMaterial>(bank.system,p.offset);
                const auto& m=p.material;const auto& layer=m.layer[0];
                // Material interpretation is independent of vertex format and
                // frame count. Fixed/reflection modes still use the original.
                if(((m.flags>>19)&15u)||(layer.flags&0xafu)||layer.texture==~0u||m.layer[1].texture!=~0u||m.layer[2].texture!=~0u)continue;
                p.stage_mode=reader(0x61e750u+((layer.flags>>21)&31u)*4u);if(p.stage_mode!=4u)continue;
                p.source_blend=reader(0x61e784u+((m.flags>>8)&15u)*4u);p.destination_blend=reader(0x61e784u+((m.flags>>12)&15u)*4u);p.blend_operation=reader(0x61e7b0u+((m.flags>>16)&7u)*4u);
                p.address_u=(layer.flags>>10)&7u;if(p.address_u==5u)p.address_u=2u;
                p.address_v=(layer.flags>>13)&7u;if(p.address_v==5u)p.address_v=2u;
                p.filter=(layer.flags>>16)&7u;p.mip_filter=(layer.flags>>19)&3u;if(p.mip_filter>2u)p.mip_filter=1u;
                if(owner->programs.size()==256)return {};
                links.programs[material]=u32(owner->programs.size());owner->programs.push_back(p);
            }
            linked+=link_object(bank,index,*owner);
        }
        if(!linked||owner->source.reacquire_and_match([&](u32 r){return r==resource?&bank:nullptr;})!=&bank){pc_static_material_clear_links(bank);return {};}
        ++stats.prepared_banks;stats.prepared_programs+=owner->programs.size();return owner;
    }catch(...){pc_static_material_clear_links(bank);++stats.preparation_failures;return {};}
}
PcStaticMaterialScratch* pc_static_material_begin(PcFlushContext& c)noexcept{
    auto* scratch=c.static_material_control;
    if(!scratch||scratch->active||!c.material_programs_safe||c.goal_trace||render_worker_running()||g_render_cpu_layers_fast||g_object_constants_lazy||
       g_ordered_material_programs||g_ordered_material_validate||g_surface_batches||pc_perf_zone_needed()||cpu_attribution::active()||runtime_attribution_enabled()||
       draw_census::active()||gameplay_diag::wireframe_applied.load(std::memory_order_relaxed)||gameplay_diag::track_resources.load(std::memory_order_relaxed)||
       !gameplay_diag::surface_batch_diagnostics_allowed()||enhancements::fsr_capture_active()){
        ++stats.unavailable_flushes;return nullptr;
    }
    scratch->active=true;scratch->checked=false;scratch->valid=false;scratch->bank=nullptr;scratch->owner=nullptr;return scratch;
}
void pc_static_material_end(PcStaticMaterialScratch* scratch)noexcept{if(scratch)scratch->active=false;}
const PcStaticMaterialProgram* pc_static_material_program(PcStaticMaterialScratch& scratch,PcFlushContext& c,const PcPmtResources& bank,u32 id,u32 object,u32 material)noexcept{
    ++stats.dispatches;const auto* owner=bank.static_material_control;if(!owner||!owner->source_valid)return nullptr;
    if(!scratch.checked){
        scratch.checked=true;scratch.bank=&bank;scratch.owner=owner;++stats.source_checks;stats.source_bytes+=owner->source.bytes();
        scratch.valid=owner->source.reacquire_and_match([&](u32 r){return c.bank(r);})==&bank;
        if(!scratch.valid){owner->source_valid=false;++stats.source_fallbacks;}
    }
    if(!scratch.valid||scratch.bank!=&bank||scratch.owner!=owner)return nullptr;
    if(id>=owner->programs.size()){++stats.program_fallbacks;return nullptr;}
    const auto& program=owner->programs[id];if(program.object!=object||program.offset!=material){++stats.program_fallbacks;return nullptr;}
    ++stats.guards;return &program;
}
void pc_static_material_note_refusal(PcStaticMaterialRefusal reason)noexcept{const auto i=std::size_t(reason);if(i&&i<stats.refusals.size())++stats.refusals[i];}
void pc_static_material_note_direct()noexcept{++stats.direct_calls;}
void pc_static_material_note_empty(bool cleanup)noexcept{++(cleanup?stats.empty_cleanups:stats.empty_guards);}
PcStaticMaterialStats pc_static_material_stats()noexcept{return stats;}
void pc_static_material_report(std::FILE* file,bool enabled){
    if(!file)return;const auto s=stats;
    std::fprintf(file,"[material control] enabled=%u scope=BEAC219:0-5-mode0 preparations=%llu prepared_banks=%llu prepared_programs=%llu preparation_failures=%llu source_checks=%llu source_bytes=%llu source_fallbacks=%llu program_fallbacks=%llu unavailable_flushes=%llu dispatches=%llu guards=%llu direct_calls=%llu empty_guards=%llu empty_cleanups=%llu\n",
        unsigned(enabled),(unsigned long long)s.preparations,(unsigned long long)s.prepared_banks,(unsigned long long)s.prepared_programs,(unsigned long long)s.preparation_failures,
        (unsigned long long)s.source_checks,(unsigned long long)s.source_bytes,(unsigned long long)s.source_fallbacks,(unsigned long long)s.program_fallbacks,(unsigned long long)s.unavailable_flushes,
        (unsigned long long)s.dispatches,(unsigned long long)s.guards,(unsigned long long)s.direct_calls,(unsigned long long)s.empty_guards,(unsigned long long)s.empty_cleanups);
    static const char* names[]{"Ready","LayersFast","ArcadeCombiner","ArcadeCubeSampler","CubeFog","IncomingFixedMaterial","PixelMode","AppliedMode","UnknownDirty","UnknownSamplerPolicy","UnknownTextureState","GoalObserver","RuntimeObserver"};
    static_assert(std::size(names)==std::size_t(PcStaticMaterialRefusal::Count));
    for(std::size_t i=1;i<s.refusals.size();++i)if(s.refusals[i])std::fprintf(file,"[material control reason] name=%s count=%llu\n",names[i],(unsigned long long)s.refusals[i]);
}
}
