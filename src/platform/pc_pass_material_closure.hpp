#pragma once
// Load/publication only: finite source-program closure across ALL supplied
// owners. No shader creation or closure expansion is allowed in a frame pass.
#include "platform/pc_pass_material_program.hpp"
#include "platform/pc_native_scene_runtime.hpp"
#include <unordered_map>

namespace outrun::platform {
struct PcPassClosureUnit {
    const PcNativeScenePublication* owner{};
    std::uint32_t object{},mesh{},pass{};
};
struct PcPassClosureSeed {native_course_api::SceneHistory history;PcPassMaterialState material;};
struct PcPassClosureLimits {std::uint64_t states{},programs{},transitions{};};
enum class PcPassClosureUnitStatus {InvalidMesh,MissingMaterial,WrongPass};
struct PcPassClosureUnitRefusal {
    native_course_api::Owner owner;
    std::uint32_t resource{},object{},mesh{},pass{},material{~0u};
    PcPassClosureUnitStatus reason{PcPassClosureUnitStatus::MissingMaterial};
};
enum class PcPassClosureStatus {Complete,InvalidLimits,InvalidSeed,UnsupportedMaterial,UnsupportedShape,Capacity};
struct PcPassClosureReport {
    PcPassClosureStatus status{PcPassClosureStatus::InvalidLimits};
    std::uint64_t states{},programs{},stage_programs{},transitions{},material_steps{},units{},unique_units{},refused_units{},queue_cuts{},light_cuts{};
    std::uint64_t failure_state{~std::uint64_t{0}},failure_unit{~std::uint64_t{0}};
    std::uint32_t failure_material{~0u};
};
inline const char* pc_pass_closure_status_name(PcPassClosureStatus status)noexcept{
    switch(status){
    case PcPassClosureStatus::Complete:return "complete";
    case PcPassClosureStatus::InvalidLimits:return "invalid_limits";
    case PcPassClosureStatus::InvalidSeed:return "invalid_seed";
    case PcPassClosureStatus::UnsupportedMaterial:return "unsupported_material";
    case PcPassClosureStatus::UnsupportedShape:return "unsupported_shape";
    case PcPassClosureStatus::Capacity:return "capacity";
    }
    return "unknown";
}
struct PcPassClosureResult {
    std::vector<PcPassProgramDescriptor> descriptor;
    PcPassClosureReport report;
    bool complete()const noexcept{return report.status==PcPassClosureStatus::Complete;}
};
namespace pass_closure_detail {
// Exactly the future program predicates. No matrices, sampler data, derived
// vectors, colour values, pixel register image or logical shader handle is a key.
using Key=std::array<std::uint32_t,23>;
using StageKey=std::array<std::uint32_t,18>;
struct KeyHash {std::size_t operator()(const Key& key)const noexcept{
    std::uint64_t hash=0xcbf29ce484222325ull;for(auto word:key)hash=(hash^word)*0x100000001b3ull;return std::size_t(hash);
}};
struct ProgramHash {std::size_t operator()(const PcPassProgramDescriptor& p)const noexcept{return std::size_t(pc_pass_program_hash(p));}};
struct StageHash {std::size_t operator()(const StageKey& key)const noexcept{
    std::uint64_t hash=0xcbf29ce484222325ull;for(auto word:key)hash=(hash^word)*0x100000001b3ull;return std::size_t(hash);
}};
struct RecipeHash {std::size_t operator()(const std::vector<std::uint32_t>& key)const noexcept{
    std::uint64_t hash=0xcbf29ce484222325ull;for(auto word:key)hash=(hash^word)*0x100000001b3ull;return std::size_t(hash);
}};
struct StagePool {
    std::vector<PcPassSourceStage> stages;
    std::unordered_map<StageKey,unsigned,StageHash> index;
    bool intern(const PcPassSourceStage& source,unsigned& id){
        if(source.colour_count>4u||source.alpha_count>4u)return false;
        StageKey key{};unsigned n=0u;key[n++]=source.colour_count;key[n++]=source.alpha_count;
        PcPassSourceStage canonical;canonical.colour_count=source.colour_count;canonical.alpha_count=source.alpha_count;
        for(unsigned k=0;k<4u;++k){const auto& e=source.instruction[k];auto& c=canonical.instruction[k];
            c.colour_op=k<source.colour_count?e.colour_op:0u;c.colour_arg=k<source.colour_count?e.colour_arg:0u;
            c.alpha_op=k<source.alpha_count?e.alpha_op:0u;c.alpha_arg=k<source.alpha_count?e.alpha_arg:0u;
            key[n++]=c.colour_op;key[n++]=c.colour_arg;key[n++]=c.alpha_op;key[n++]=c.alpha_arg;}
        const auto found=index.find(key);if(found!=index.end()){id=found->second;return true;}
        if(stages.size()>=0xffffffffu)return false;
        id=unsigned(stages.size());index.emplace(key,id);stages.push_back(canonical);return true;
    }
};
inline bool key(const native_course_api::SceneHistory& h,const PcPassMaterialState& state,Key& out,StagePool& pool){
    if(!state.valid)return false;out={};unsigned n=0u;
    out[n++]=h.material_flags&0x780000u;out[n++]=state.pixel_mode;out[n++]=h.specular_request;
    out[n++]=h.specular_variant;out[n++]=unsigned(state.restore_light_range);
    for(unsigned s=0;s<3u;++s){
        if(h.pixel_texture_bound[s]>1u)return false;
        auto texture_key=h.texture_keys[s];
        if(texture_key!=PcSceneNone&&texture_key!=PcSceneUnknown){
            // For a present key, equality can affect binding only if bound=0.
            // That anomalous incoming seed requires exact external provenance;
            // it is not merged into this closed queue domain.
            if(h.pixel_texture_bound[s]!=1u)return false;texture_key=0u;
        }
        out[n++]=h.layer_flags[s]&0x3e003ffu;out[n++]=texture_key;
        out[n++]=h.pixel_colour_mode[s];out[n++]=h.pixel_alpha_mode[s];out[n++]=h.pixel_texture_bound[s];
    }
    for(const auto& stage:state.source_stage){unsigned id;if(!pool.intern(stage,id))return false;out[n++]=id;}
    return n==out.size();
}
inline void restore(const Key& in,native_course_api::SceneHistory& h,PcPassMaterialState& state,const StagePool& pool)noexcept{
    h={};state={};state.valid=true;unsigned n=0u;
    h.material_flags=in[n++];state.pixel_mode=in[n++];h.specular_request=in[n++];h.specular_variant=in[n++];state.restore_light_range=in[n++]!=0u;
    for(unsigned s=0;s<3u;++s){h.layer_flags[s]=in[n++];h.texture_keys[s]=in[n++];
        h.pixel_colour_mode[s]=in[n++];h.pixel_alpha_mode[s]=in[n++];h.pixel_texture_bound[s]=in[n++];}
    for(auto& stage:state.source_stage)stage=pool.stages[in[n++]];
}
}
inline PcPassClosureResult pc_pass_collect_program_closure(const std::vector<PcPassClosureUnit>& units,
        const std::vector<PcPassClosureSeed>& seeds,const PcPassClosureLimits& limits){
    using namespace native_course_api;using namespace pass_closure_detail;
    PcPassClosureResult result;auto& report=result.report;report.units=units.size();
    if(!limits.states||!limits.programs||!limits.transitions||limits.states>0xffffffffu||limits.programs>0xffffffffu)return result;
    // Many actual meshes share the same program transition recipe. Intern
    // ONLY exact future-predicate recipes from supplied owned units, retaining
    // one representative original unit for witnesses. No invented flag tuples.
    std::unordered_map<std::vector<std::uint32_t>,std::size_t,RecipeHash> recipes;
    std::vector<std::size_t> work_units;bool queue_policy[2]{};
    for(std::size_t u=0;u<units.size();++u){const auto& unit=units[u];report.failure_unit=u;
        if(!unit.owner||!unit.owner->source||unit.pass>1u||unit.object>=unit.owner->source->objects.size()||
                unit.mesh>=unit.owner->source->objects[unit.object].meshes.size()){
            report.status=PcPassClosureStatus::UnsupportedMaterial;return result;}
        const auto& pixel=unit.owner->policy.pixel;queue_policy[unsigned(pixel.xbox_lighting)]=true;
        std::vector<std::uint32_t> recipe{unsigned(pixel.xbox_lighting),pixel.stage3_bound};
        for(const auto& tail:pixel.tail){recipe.push_back(tail.colour_count);recipe.push_back(tail.alpha_count);
            for(unsigned k=0;k<std::max(tail.colour_count,tail.alpha_count)&&k<9u;++k){const auto& e=tail.entry[k];
                recipe.push_back(k<tail.colour_count?e.colour_op:0u);recipe.push_back(k<tail.colour_count?e.colour_arg:0u);
                recipe.push_back(k<tail.alpha_count?e.alpha_op:0u);recipe.push_back(k<tail.alpha_count?e.alpha_arg:0u);}}
        for(const auto& draw:unit.owner->source->objects[unit.object].meshes[unit.mesh].draws[unit.pass]){
            report.failure_material=draw.material;
            if(unit.object>=unit.owner->material_of.size()||draw.material>=unit.owner->material_of[unit.object].size()){
                report.status=PcPassClosureStatus::UnsupportedMaterial;return result;}
            const auto index=unit.owner->material_of[unit.object][draw.material];
            if(index>=unit.owner->materials.size()||unit.owner->materials[index].pass!=unit.pass){
                report.status=PcPassClosureStatus::UnsupportedMaterial;return result;}
            const auto& m=unit.owner->materials[index];recipe.push_back(m.source_flags&0x780000u);recipe.push_back(m.light_request);
            recipe.push_back(m.policy_flags&(ArcadeLighting|RestoreLightRange|Pixel14|Glow|SkipFinalAlpha));
            for(const auto& layer:m.layers){recipe.push_back(layer.texture_slot==PcSceneNone?0u:1u);recipe.push_back(layer.source_flags&0x3e003ffu);}
        }
        if(recipes.emplace(std::move(recipe),u).second)work_units.push_back(u);
    }
    report.unique_units=work_units.size();
    std::vector<Key> states;std::unordered_map<Key,unsigned,KeyHash> seen;
    StagePool stage_pool;
    std::unordered_map<PcPassProgramDescriptor,unsigned,ProgramHash> programs;
    const auto add_state=[&](const SceneHistory& h,const PcPassMaterialState& m){
        Key candidate;if(!key(h,m,candidate,stage_pool)){report.status=PcPassClosureStatus::InvalidSeed;return false;}
        report.stage_programs=stage_pool.stages.size();
        if(seen.find(candidate)!=seen.end())return true;
        if(states.size()>=limits.states){report.status=PcPassClosureStatus::Capacity;return false;}
        const auto index=unsigned(states.size());seen.emplace(candidate,index);states.push_back(candidate);report.states=states.size();return true;
    };
    const auto add_program=[&](const PcPassProgramDescriptor& descriptor){
        if(programs.find(descriptor)!=programs.end())return true;
        if(result.descriptor.size()>=limits.programs){report.status=PcPassClosureStatus::Capacity;return false;}
        programs.emplace(descriptor,unsigned(result.descriptor.size()));result.descriptor.push_back(descriptor);report.programs=result.descriptor.size();return true;
    };
    if(seeds.empty()){report.status=PcPassClosureStatus::InvalidSeed;return result;}
    for(const auto& seed:seeds)if(!add_state(seed.history,seed.material))return result;
    SceneInputs unused_inputs;
    for(std::size_t cursor=0;cursor<states.size();++cursor){
        report.failure_state=cursor;report.failure_unit=~std::uint64_t{0};report.failure_material=~0u;
        // Copy before enqueue: vector growth must not invalidate this node.
        const auto current=states[cursor];
        // Source queue begin preserves stage programs/material mode, resets
        // keys, forces the next stage-mode checks, and resets Flush's local
        // restore policy. Both actual owned policies are represented below.
        for(bool xbox:{false,true}){
            if(!queue_policy[unsigned(xbox)])continue;
            SceneHistory h;PcPassMaterialState state;restore(current,h,state,stage_pool);
            for(unsigned s=0;s<3u;++s){h.texture_keys[s]=PcSceneUnknown;h.layer_flags[s]|=0x3e00000u;}
            state.restore_light_range=xbox;++report.queue_cuts;
            if(!add_state(h,state))return result;
            // The actual lights-reset API clears these latches before source
            // queues. It does not rewrite stage program/cache descriptors.
            h.specular_request=h.specular_variant=0u;++report.light_cuts;
            if(!add_state(h,state))return result;
        }
        for(const auto u:work_units){const auto& unit=units[u];report.failure_unit=u;
            if(report.transitions>=limits.transitions){report.status=PcPassClosureStatus::Capacity;return result;}
            ++report.transitions;
            if(!unit.owner||!unit.owner->source||unit.pass>1u||unit.object>=unit.owner->source->objects.size()){
                report.status=PcPassClosureStatus::UnsupportedMaterial;return result;}
            const auto& object=unit.owner->source->objects[unit.object];
            if(unit.mesh>=object.meshes.size()){report.status=PcPassClosureStatus::UnsupportedMaterial;return result;}
            SceneHistory h;PcPassMaterialState state;restore(current,h,state,stage_pool);
            for(const auto& draw:object.meshes[unit.mesh].draws[unit.pass]){
                report.failure_material=draw.material;
                ++report.material_steps;
                if(unit.object>=unit.owner->material_of.size()||draw.material>=unit.owner->material_of[unit.object].size()){
                    report.status=PcPassClosureStatus::UnsupportedMaterial;return result;}
                const auto index=unit.owner->material_of[unit.object][draw.material];
                if(index>=unit.owner->materials.size()){report.status=PcPassClosureStatus::UnsupportedMaterial;return result;}
                const auto& material=unit.owner->materials[index];
                if(material.pass!=unit.pass){report.status=PcPassClosureStatus::UnsupportedMaterial;return result;}
                bool dirty=false;pc_pass_shader_request(state,h,material,dirty,nullptr);
                pc_pass_material_modes(state,h,material,unused_inputs,0u,nullptr);
                for(unsigned s=0;s<3u;++s){const auto key=material.layers[s].texture_slot==PcSceneNone?PcSceneNone:0u;
                    pc_pass_material_layer(state,h,material,s,0u,key,unused_inputs,s==0u&&bool(material.policy_flags&ArcadeWater),dirty,nullptr);}
                if(!state.valid){report.status=PcPassClosureStatus::UnsupportedShape;return result;}
                if(!state.pixel_mode){
                    const auto variant=(material.policy_flags&Pixel14?1u:0u)|(material.policy_flags&Glow?2u:0u)|
                        (state.restore_light_range?4u:0u)|(material.policy_flags&ArcadeLighting?8u:0u);
                    PcPassProgramDescriptor descriptor;
                    if(!pc_pass_program_descriptor(state,h,unit.owner->policy.pixel,bool(material.policy_flags&SkipFinalAlpha),variant,descriptor)){
                        report.status=PcPassClosureStatus::UnsupportedShape;return result;}
                    if(!add_program(descriptor))return result;
                }
            }
            if(!add_state(h,state))return result;
        }
    }
    report.failure_state=report.failure_unit=~std::uint64_t{0};report.failure_material=~0u;
    report.status=PcPassClosureStatus::Complete;return result;
}
}
