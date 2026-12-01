#pragma once
#include "platform/pc_scene_services.hpp"
#include "platform/pc_surface_batch_plan.hpp"
#include "platform/pc_surface_batch_reference.hpp"
#include "platform/pc_ordered_material_program.hpp"

namespace outrun::platform {
// A deferred run owns one shared-state anchor. A split may occur after the next
// material has changed the mirror, so restore the accepted prefix for execution
// and then put the caller's complete live state back. No per-draw snapshots.
struct PcSurfaceDeviceSnapshot {
    PcMaterialDeviceState material;
    decltype(PcD3D9StateDevice::vs_constants) constants{};
    decltype(PcD3D9StateDevice::streams) streams{};
    std::uint32_t vertex_shader{},declaration{},indices{};
    void capture(const PcD3D9StateDevice& state){
        material.capture(state);constants=state.vs_constants;streams=state.streams;
        vertex_shader=state.vertex_shader;declaration=state.declaration;indices=state.indices;
    }
    void apply(PcSceneServices& device)const{
        const auto* state=device.state_mirror();
        for(unsigned i=0;i<material.render.size();++i)if(state->render[i]!=material.render[i])device.set_render_state(i,material.render[i]);
        for(unsigned s=0;s<material.sampler.size();++s)for(unsigned i=0;i<material.sampler[s].size();++i)
            if(state->sampler[s][i]!=material.sampler[s][i])device.set_sampler_state(s,i,material.sampler[s][i]);
        for(unsigned s=0;s<material.stage.size();++s)for(unsigned i=0;i<material.stage[s].size();++i)
            if(state->stage[s][i]!=material.stage[s][i])device.set_texture_stage_state(s,i,material.stage[s][i]);
        for(unsigned i=0;i<material.textures.size();++i)if(state->textures[i]!=material.textures[i])device.set_texture(i,material.textures[i]);
        for(unsigned i=0;i<material.constants.size();++i)if(std::memcmp(state->ps_constants[i].data(),material.constants[i].data(),16))
            device.set_pixel_shader_constant_f(i,material.constants[i].data(),1);
        for(unsigned i=0;i<constants.size();++i)if(std::memcmp(state->vs_constants[i].data(),constants[i].data(),16))
            device.set_vertex_shader_constant_f(i,constants[i].data(),1);
        if(state->pixel_shader!=material.shader)device.set_pixel_shader(material.shader);
        if(state->vertex_shader!=vertex_shader)device.set_vertex_shader(vertex_shader);
        if(state->declaration!=declaration)device.set_vertex_declaration(declaration);
        if(state->indices!=indices)device.set_indices(indices);
        for(unsigned i=0;i<streams.size();++i){const auto& a=streams[i];const auto& b=state->streams[i];
            if(a.buffer!=b.buffer||a.offset!=b.offset||a.stride!=b.stride)device.set_stream_source(i,a.buffer,a.offset,a.stride);
        }
    }
};
inline void pc_surface_batch_last_state(PcSceneServices& device,const PcSurfaceBatch& batch){
    const auto& last=batch.records[batch.record_count-1u];
    device.set_vertex_shader_constant_f(7,last.blend.data(),1);
    device.set_vertex_shader_constant_f(37,last.light_direction.data(),1);
    device.set_vertex_shader_constant_f(64,last.wvp.data(),4);
    device.set_stream_source(0,batch.vertex_buffers[last.frame0],batch.vertex_offsets[last.frame0],batch.stride);
    device.set_stream_source(1,batch.vertex_buffers[last.frame1],batch.vertex_offsets[last.frame1],batch.stride);
    device.set_texture(0,batch.textures[last.material]);
    for(unsigned i=0;i<14;++i)device.set_sampler_state(0,i,batch.samplers[last.material][i]);
    device.set_indices(batch.index_buffer);device.set_vertex_shader(batch.vertex_shader);
    device.set_pixel_shader(batch.pixel_shader);device.set_vertex_declaration(batch.declaration);
}
struct PcSurfaceBatchRuntime {
    struct Verification {
        std::vector<std::vector<std::uint32_t>> before,after;
        PcOrderedMaterialBatch::Cpu aux_before{},aux_after{};
        PcSurfaceDeviceSnapshot device_before,device_after;
        std::array<float,4> stack_before{},stack_after{};
        bool cube_before{},cube_after{},combiner_before{},combiner_after{};
        std::array<std::uint32_t,6> cube_saved_before{},cube_saved_after{};
        std::vector<PcSurfaceRecord> records;
        std::vector<PcSurfaceRange> ranges;
        std::vector<std::uint32_t> indices;
        PcSurfaceBatch packet;
    };
    std::unique_ptr<Verification> verification;
    struct SourceDraw {
        pmt_records::PmtDraw draw;
        pmt_records::PmtRange range;
        pmt_records::PmtShaderRecord shader;
        std::uint32_t material{};
        PcSurfaceIndexProof indices;
        const PcSurfaceCompactStrip* compact{};
    };
    struct SourceEntry {
        std::uint32_t position{},first{},end{},animation{};
        std::array<float,16> world{},inverse{};
        bool same_world{};
        PcSurfaceRecord record{};
    };
    struct SourceMaterial {std::uint32_t offset{};pmt_records::PmtMaterial source;std::uint32_t texture{};};
    std::vector<SourceDraw> source_draws;
    std::vector<SourceEntry> source_entries;
    std::array<SourceMaterial,2> source_materials;
    unsigned source_material_count{};
    struct AnimationSample {std::uint32_t index{},frame{};std::array<float,4> blend{};};
    std::vector<AnimationSample> source_animations;
    const PcPmtResources* source_bank{};
    pmt_records::DrawEntry source_key{};
    pmt_records::PmtObject source_object{};
    pmt_records::PmtGroup source_group{};
    pmt_records::PmtShaderRecord source_shader{};
    std::uint32_t source_group_id{};
    PcSurfaceIndexSource source_index;
    PcSurfaceIndexProofSet source_index_proofs;
    PcSurfaceBatchPlan plan;
    PcSurfaceDeviceSnapshot anchor,live;
    std::vector<std::uint32_t> vertex_tokens,pixel_tokens,declaration_words;
    std::uint32_t vertex_shader{},pixel_shader{},declaration{},vertex_signature{},pixel_signature{};
    bool family_known{},family_supported{};
    void clear(){plan.clear();source_index_proofs.end();family_known=false;}
    // Returns whether a native packet executed, irrespective of record count.
    bool execute(PcSceneServices& device,bool native){
        if(!plan.size())return false;
        const auto packet=plan.packet();live.capture(*device.state_mirror());
        anchor.apply(device);pc_surface_batch_last_state(device,packet);
        bool accepted=false;
        if(packet.record_count==1u){const auto& range=packet.ranges[0];
            device.draw_indexed_primitive(5,range.base_vertex,0,range.vertices,range.start,range.primitives);
        }else{
            accepted=native&&device.try_draw_surface_batch(packet);
            if(!accepted&&!pc_draw_surface_batch_reference(device,packet))
                throw std::logic_error("Surface packet failed its complete replay preflight");
        }
        live.apply(device);plan.clear();return accepted;
    }
    bool execute_trusted(PcSceneServices& device,bool native){
        const auto packet=plan.packet();
        const bool accepted=native&&device.try_draw_surface_batch(packet);
        if(!accepted&&!pc_draw_surface_batch_reference(device,packet))
            throw std::logic_error("Trusted surface packet failed its complete replay preflight");
        plan.clear();return accepted;
    }
};
}
