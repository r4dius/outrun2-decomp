#pragma once
#include "platform/pc_native_course_runtime.hpp"
#include "platform/pc_render_state_image.hpp"
#include "platform/pc_render_flush.hpp"
#include "platform/pc_render_cpu_cache.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/sky_glow.hpp"

namespace outrun::platform {
struct PcNativeMaterialPublication:PcNativeCoursePublication {
    std::vector<native_course_api::MaterialProgram> programs;
    std::vector<std::array<std::uint32_t,2>> render_spans;
    std::vector<std::uint8_t> render_fields;
    std::vector<std::vector<std::uint32_t>> program_of;
    std::uint64_t context_key{};
    std::size_t pixel_program_count{};
};
inline std::shared_ptr<PcNativeMaterialPublication> pc_native_material_publish(PcFlushContext& context,PcPmtResources& bank,
        const render_state::PixelPipeline& pipeline,const PcD3D9StateDevice& mirror,unsigned pass){
    auto* transport=context.device.native_course_transport();if(!transport||!bank.native_course)return {};
    auto& globals=context.g;const auto fog=globals.material().saved_fog_enable;
    const auto aniso=enhancements::tweak_anisotropy();
    PcNativePixelContext pixel;pixel.tail={pipeline.stage[3],pipeline.stage[4]};pixel.stage3_bound=pipeline.texture[3].bound;
    pixel.pixel14=globals.pixel_shader_14();pixel.glow=enhancements::glow_exposure_on();pixel.xbox_lighting=enhancements::tweak_on(enhancements::Tweak::XboxLighting);
    pixel.arcade_light_range=enhancements::arcade_light_range();
    std::uint64_t key=0xcbf29ce484222325ull;const auto word=[&](std::uint32_t value){key=(key^value)*0x100000001b3ull;};
    word(pass);word(pixel.pixel14);word(pixel.glow);word(pixel.xbox_lighting);word(pixel.arcade_light_range);
    for(const auto& tail:pixel.tail){word(tail.colour_count);word(tail.alpha_count);
        word(tail.entry[0].colour_op);word(tail.entry[0].colour_arg);word(tail.entry[0].alpha_op);word(tail.entry[0].alpha_arg);}
    const auto& old=bank.native_material_publications[pass];
    if(old&&old->source==bank.native_course&&old->context_key==key&&old->pixel_program_count==globals.pixel_programs.size())return old;
    bank.native_material_publications[pass].reset();
    auto result=std::make_shared<PcNativeMaterialPublication>();result->source=bank.native_course;
    result->context_key=key;result->pixel_program_count=globals.pixel_programs.size();
    result->program_of.resize(result->source->objects.size());
    std::array<std::uint32_t,8> pixels{};unsigned attempted=0;
    const auto tokens_match=[&](std::uint32_t handle,const std::vector<std::uint32_t>& wanted){
        const auto found=globals.pixel_programs.find(handle);
        return found!=globals.pixel_programs.end()&&pc_shader_program_tokens(found->second)==wanted;
    };
    const auto shader=[&](const PcNativeCourseMaterial& material)->std::uint32_t{
        const bool restore=(material.arcade_lighting&&pixel.arcade_light_range)||pixel.xbox_lighting;
        const unsigned slot=unsigned(material.arcade_lighting)|(unsigned(restore)<<1)|(unsigned(restore&&material.shader.keeps_light_state==1u)<<2);
        if(attempted&(1u<<slot))return pixels[slot];attempted|=1u<<slot;
        render_state::PixelPipeline compiled;std::uint32_t variant{};
        if(!pc_native_material_pixel_pipeline(material,pixel,compiled,variant))return 0u;
        const auto wanted=pc_pixel_program_tokens(compiled,variant);
        PcPixelShapeCache::Key shape;
        if(g_render_cpu_shape_fast&&PcPixelShapeCache::key(compiled,variant,false,shape)){
            const auto& warm=globals.pixel_shapes.entry(globals.pixel_shapes.slot(shape));
            if(warm.valid&&warm.key==shape&&tokens_match(warm.shader,wanted))return pixels[slot]=warm.shader;
        }
        if(tokens_match(globals.shader().pixel_shader,wanted))return pixels[slot]=globals.shader().pixel_shader;
        for(auto entry=globals.pixel_shaders_95aeec.rbegin();entry!=globals.pixel_shaders_95aeec.rend();++entry)
            if(tokens_match(entry->shader,wanted))return pixels[slot]=entry->shader;
        return 0u; // Cold families retain ordinary rendering until they are warm.
    };
    const auto textures=pmt_records::pmt_u32(bank.system,8u);
    const auto table=pmt_records::pmt_u32(bank.system,bank.texture_table_24);
    for(std::uint32_t o=0;o<result->source->objects.size();++o){const auto& object=result->source->objects[o];
        auto& mapping=result->program_of[o];mapping.assign(object.materials.size(),~0u);
        for(std::uint32_t m=0;m<object.materials.size();++m){const auto& source=object.materials[m];
            if(!source.material_compiled||!source.colours_valid||source.material_program.material.layer[0].texture>=textures)continue;
            bool layout=false;std::uint32_t declaration_bytes=0;
            if(const auto found=globals.declaration_sizes.find(source.shader.declaration);found!=globals.declaration_sizes.end()){
                declaration_bytes=found->second;layout=true;
            }else if(context.shader_cache)for(unsigned k=0;k<context.shader_cache->count;++k){
                if(context.shader_cache->entries[k].declaration!=source.shader.declaration||context.shader_cache->declarations[k].empty())continue;
                const auto& last=context.shader_cache->declarations[k].back();declaration_bytes=last.offset;
                switch(last.type){case 0:declaration_bytes+=4;break;case 1:declaration_bytes+=8;break;case 2:case 4:declaration_bytes+=12;break;default:break;}
                layout=true;break;
            }
            if(!layout)continue;
            source.declaration_bytes=declaration_bytes;source.declaration_known=true;
            bool drawable=true;
            for(const auto& mesh:object.meshes)for(const auto& pass:mesh.draws)for(const auto& draw:pass)if(draw.material==m&&
                (draw.stride!=declaration_bytes||(draw.stride==36u&&source.material_program.material.unknown44[3]==enhancements::PcHiddenFoliageTag)))drawable=false;
            if(!drawable)continue;
            const auto pixel_shader=shader(source);if(!pixel_shader)continue;
            native_course_api::MaterialProgram program;
            const PcNativeMaterialPolicy policy{fog,aniso,globals.shader().anisotropic_min(),globals.shader().anisotropic_mag(),0};
            if(!pc_native_material_program(source,policy,o,m,pixel_shader,program))continue;
            const auto prepared_sampler=program.samplers[0];
            for(unsigned s=0;s<3;++s)program.samplers[s]=mirror.sampler[s];
            for(const unsigned field:{1u,2u,5u,6u,7u,8u})program.samplers[0][field]=prepared_sampler[field];
            if(aniso>1u&&source.material_program.filter>=2u)program.samplers[0][d3d9::SAMP_MAXANISOTROPY]=aniso;
            program.textures[0]=pc_texture_redirect(pmt_records::pmt_u32(bank.system,table+source.material_program.material.layer[0].texture*4u));
            if(!program.textures[0])continue;
            mapping[m]=std::uint32_t(result->programs.size());result->programs.push_back(program);
            const auto first=std::uint32_t(result->render_fields.size());
            for(unsigned state=0;state<256u;++state)if(program.render_mask[state/32]&(1u<<(state%32)))
                result->render_fields.push_back(std::uint8_t(state));
            result->render_spans.push_back({first,std::uint32_t(result->render_fields.size())-first});
        }
    }
    if(transport->register_owner(result->source,result->programs,result->registration)!=native_course_api::Refusal::None){++pc_native_course_execution_stats().publication_failures;return {};}
    result->transport=transport;
    if(result->registration.mesh_status.size()!=result->source->objects.size())return {};
    for(unsigned o=0;o<result->source->objects.size();++o)
        if(result->registration.mesh_status[o].size()!=result->source->objects[o].meshes.size())return {};
    bank.native_material_publications[pass]=result;++pc_native_course_execution_stats().publications;return result;
}
struct PcNativeMaterialWork {
    using Stage=native_course_api::Stage;
    struct Range {Stage stage{};std::uint32_t first{},count{},offset{};};
    struct Draw {
        std::uint32_t object{},mesh{},draw{},program{},pixel_shader{},animation_frame{};
        std::uint32_t first_range{},ranges{},first_render{},renders{},first_sampler{},samplers{};
        std::array<std::uint32_t,3> textures{};
    };
    struct Entry {std::uint32_t object{},mesh{},first{},count{},animation_frame{};bool native{true};};
    std::shared_ptr<PcNativeMaterialPublication> publication;
    native_course_api::Context context;
    PcRenderStateImage state,replay;
    std::vector<float> values;
    std::vector<Range> ranges;
    std::vector<Draw> draws;
    std::vector<Entry> entries;
    std::vector<native_course_api::RenderOverride> render;
    std::vector<native_course_api::SamplerOverride> samplers;
    std::vector<native_course_api::Constants> views;
    std::vector<native_course_api::DrawInputs> inputs;
    std::vector<native_course_api::Instance> instances;
    bool active{};
    template<class T> static void capacity(std::vector<T>& vector,std::size_t count){
        if(count>vector.capacity())vector.reserve(std::max(count,vector.capacity()*2u));
    }
    void begin(std::shared_ptr<PcNativeMaterialPublication> owner,const PcD3D9StateDevice& mirror,native_course_api::Context pass){
        publication=std::move(owner);context=pass;state.copy(mirror);
        values.clear();ranges.clear();draws.clear();entries.clear();render.clear();samplers.clear();active=true;
    }
    bool prepare(std::uint32_t object,std::uint32_t mesh){
        const auto count=publication->source->objects[object].meshes[mesh].draws[context.pass].size();
        if(draws.size()+count>262144u||values.size()+count*1056u>8388608u)return false;
        // Reserve before running any renderer arithmetic for this entry. No
        // optional packet allocation may fail halfway through a prepared mesh.
        capacity(values,values.size()+count*1056u);capacity(ranges,ranges.size()+count*264u);
        capacity(draws,draws.size()+count);capacity(entries,entries.size()+1u);
        capacity(render,render.size()+count*256u);capacity(samplers,samplers.size()+count*14u);
        entries.push_back({object,mesh,std::uint32_t(draws.size()),0,0,true});return true;
    }
    void capture(std::uint32_t ordinal,std::uint32_t animation_frame){
        auto& entry=entries.back();const auto& geometry=publication->source->objects[entry.object].meshes[entry.mesh].draws[context.pass][ordinal];
        const auto index=publication->program_of[entry.object][geometry.material];const auto& program=publication->programs[index];
        Draw record;record.object=entry.object;record.mesh=entry.mesh;record.draw=ordinal;record.program=index;record.pixel_shader=state.pixel_shader;record.animation_frame=animation_frame;entry.animation_frame=animation_frame;
        for(unsigned s=0;s<3;++s)record.textures[s]=state.textures[s];
        record.first_range=std::uint32_t(ranges.size());
        const auto constants=[&](Stage stage,const auto& constants,auto& pending,std::uint32_t lower,std::uint32_t upper){
            for(std::uint32_t first=lower;first<upper;){
                if(!pending[first]){++first;continue;}
                auto end=first+1u;while(end<upper&&pending[end])++end;
                const auto offset=std::uint32_t(values.size());
                for(auto k=first;k<end;++k)values.insert(values.end(),constants[k].begin(),constants[k].end());
                ranges.push_back({stage,first,end-first,offset});
                auto& counts=pc_native_course_execution_stats();++counts.captured_calls;counts.captured_registers+=end-first;
                first=end;
            }
            if(lower<upper)std::fill(pending.begin()+lower,pending.begin()+upper,false);
        };
        constants(Stage::Vertex,state.vs_constants,state.vertex_pending,state.vertex_pending_first,state.vertex_pending_end);
        state.vertex_pending_first=256u;state.vertex_pending_end=0u;
        constants(Stage::Pixel,state.ps_constants,state.pixel_pending,0u,8u);
        record.ranges=std::uint32_t(ranges.size())-record.first_range;record.first_render=std::uint32_t(render.size());
        // Only changed context words or immutable program words can differ.
        // Untouched, unmasked words are still the incoming context by construction.
        for(unsigned k=0;k<state.render_slot_count;++k){const auto s=state.render_slots[k];
            const auto expected=(program.render_mask[s/32]&(1u<<(s%32)))?program.render[s]:context.render[s];
            if(state.render[s]!=expected)render.push_back({s,state.render[s]});}
        const auto span=publication->render_spans[index];
        for(unsigned k=0;k<span[1];++k){const auto s=publication->render_fields[span[0]+k];
            if(!state.render_changed[s]&&state.render[s]!=program.render[s])render.push_back({s,state.render[s]});}
        record.renders=std::uint32_t(render.size())-record.first_render;record.first_sampler=std::uint32_t(samplers.size());
        for(unsigned s=0;s<14;++s)if(state.sampler[0][s]!=program.samplers[0][s])samplers.push_back({0,s,state.sampler[0][s]});
        record.samplers=std::uint32_t(samplers.size())-record.first_sampler;
        if(record.pixel_shader!=program.pixel_shader||record.textures!=program.textures||
           record.renders>native_course_api::MaximumRenderOverrides||record.samplers>native_course_api::MaximumSamplerOverrides)entry.native=false;
        draws.push_back(record);++entry.count;
    }
    void advance(const Draw& draw){
        const auto& program=publication->programs[draw.program];
        const auto& geometry=publication->source->objects[draw.object].meshes[draw.mesh].draws[context.pass][draw.draw];
        const auto word=[](auto& current,auto value,bool& changed){if(current!=value){current=value;changed=true;}};
        for(unsigned k=0;k<replay.render_slot_count;++k){const auto s=replay.render_slots[k];
            const auto expected=(program.render_mask[s/32]&(1u<<(s%32)))?program.render[s]:context.render[s];
            replay.render_word(s,expected);}
        const auto span=publication->render_spans[draw.program];
        for(unsigned k=0;k<span[1];++k){const auto s=publication->render_fields[span[0]+k];
            if(!replay.render_changed[s])replay.render_word(s,program.render[s]);}
        for(unsigned k=0;k<draw.renders;++k){const auto& value=render[draw.first_render+k];replay.render_word(value.state,value.value);}
        // The None layers leave stages 1/2 samplers alone. Stage zero has the
        // authored record followed by its exact inherited-word overrides.
        for(unsigned s=0;s<14;++s)word(replay.sampler[0][s],program.samplers[0][s],replay.sampler_changed[0][s]);
        for(unsigned k=0;k<draw.samplers;++k){const auto& value=samplers[draw.first_sampler+k];word(replay.sampler[value.stage][value.state],value.value,replay.sampler_changed[value.stage][value.state]);}
        for(unsigned s=0;s<3;++s)word(replay.textures[s],draw.textures[s],replay.texture_changed[s]);
        for(unsigned k=0;k<draw.ranges;++k){const auto& range=ranges[draw.first_range+k];
            if(range.stage==Stage::Vertex)replay.vertex(range.first,values.data()+range.offset,range.count);
            else replay.pixel(range.first,values.data()+range.offset,range.count);
        }
        word(replay.vertex_shader,program.vertex_shader,replay.vertex_shader_changed);
        word(replay.pixel_shader,draw.pixel_shader,replay.pixel_shader_changed);
        word(replay.declaration,program.declaration,replay.declaration_changed);
        word(replay.indices,geometry.index_buffer,replay.indices_changed);
        const auto frame=draw.animation_frame%geometry.frames;
        auto& stream=replay.streams[0];
        if(stream.buffer!=geometry.vertex_buffers[frame]||stream.offset||stream.stride!=geometry.stride){stream={geometry.vertex_buffers[frame],0,geometry.stride};replay.stream_changed[0]=true;}
        if(geometry.frames>1u){auto& next=replay.streams[1];const auto buffer=geometry.vertex_buffers[(frame+1u)%geometry.frames];
            if(next.buffer!=buffer||next.offset||next.stride!=geometry.stride){next={buffer,0,geometry.stride};replay.stream_changed[1]=true;}
        }
    }
};
}
