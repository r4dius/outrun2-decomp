#pragma once
// Port: the replay of one native course batch (platform/pc_native_submission.hpp) on a device with
// the PcD3D9StateDevice logical state. The Switch device runs it on the render thread
// (switch_native_course.cpp); the host test (tests/test_switch_native_course_replay.cpp) runs the
// same body on a recording software device. Per draw: program record when the program changes
// (a stage's sampler record only when it is textured), the previous draw's render / sampler
// overrides back to the program or context words, this draw's constants and overrides, streams
// (stream 1 only for animated draws), indices, the draw. At the end every logical word the batch
// changed is put back; `restored` then lets the device drop its physical bindings.
#include "switch_native_course.hpp"
#include <algorithm>
#include <cstdint>
#include <vector>

namespace outrun::switch_runtime {
template<class Device,class Restored>
std::uint64_t native_course_replay(Device& d,const NativeCourseOwner& owner,const NativeCourseBatch& batch,Restored restored){
    const auto saved_render=d.render;const auto saved_textures=d.textures;const auto saved_sampler=d.sampler;
    const auto saved_vs=d.vertex_shader,saved_ps=d.pixel_shader,saved_declaration=d.declaration,saved_indices=d.indices;
    const auto saved_stream=d.streams[0];const auto saved_stream1=d.streams[1];
    const auto saved_vs_constants=d.vs_constants;const auto saved_ps_constants=d.ps_constants;
    auto masked=[](const std::array<std::uint32_t,8>& mask,unsigned s){return (mask[s>>5]>>(s&31u))&1u;};
    for(unsigned s=0;s<256u;++s)if(masked(batch.context_mask,s))d.set_render_state(s,batch.context_render[s]);
    auto apply=[&](NativeCourseRange range){
        for(auto k=range.begin;k<range.end&&k<batch.constants.size();++k){
            const auto& c=batch.constants[k];
            if(std::size_t(c.offset)+std::size_t(c.count)*4u>batch.values.size())continue;
            const float* values=batch.values.data()+c.offset;
            if(c.stage==0u)d.set_vertex_shader_constant_f(c.first,values,c.count);
            else d.set_pixel_shader_constant_f(c.first,values,c.count);
        }
    };
    std::uint64_t drawn=0;
    std::uint32_t bound_program=~0u;
    NativeCourseRange sampler_overridden{},overridden{};   // the previous draw's sampler / render overrides
    for(const auto& instance:batch.instances){
        if(instance.object>=owner.meshes.size()||instance.mesh>=owner.meshes[instance.object].size())continue;
        apply(instance.constants);
        const auto& draws=owner.meshes[instance.object][instance.mesh][batch.pass];
        auto cursor=instance.draws.begin;   // ascending draw order (checked at commit)
        const auto inputs_end=std::min<std::size_t>(instance.draws.end,batch.inputs.size());
        for(std::uint32_t di=0;di<draws.size();++di){
            const auto& draw=draws[di];
            if(draw.program>=owner.programs.size())continue;
            const auto& p=owner.programs[draw.program];
            if(draw.program!=bound_program){
                d.set_vertex_shader(p.vertex_shader);d.set_pixel_shader(p.pixel_shader);d.set_vertex_declaration(p.declaration);
                for(unsigned s=0;s<256u;++s)if(masked(p.render_mask,s))d.set_render_state(s,p.render[s]);
                for(unsigned t=0;t<3u;++t){
                    d.set_texture(t,p.textures[t]);
                    // A stage without a texture keeps its sampler history, as the original None layer.
                    if(p.textures[t])for(unsigned k=0;k<14u;++k)d.set_sampler_state(t,k,p.samplers[t][k]);
                }
                bound_program=draw.program;
            }
            for(auto k=overridden.begin;k<overridden.end;++k){const auto s=batch.render[k].first;
                if(s<256u)d.set_render_state(s,masked(p.render_mask,s)?p.render[s]:batch.context_render[s]);}
            overridden={};
            // On an inactive stage the word stays, as the original None layer keeps its history.
            for(auto k=sampler_overridden.begin;k<sampler_overridden.end;++k){const auto& o=batch.samplers[k];
                if(o[0]<3u&&o[1]<14u&&p.textures[o[0]])d.set_sampler_state(o[0],o[1],p.samplers[o[0]][o[1]]);}
            sampler_overridden={};
            while(cursor<inputs_end&&batch.inputs[cursor].draw<di)++cursor;
            if(cursor<inputs_end&&batch.inputs[cursor].draw==di){
                const auto& in=batch.inputs[cursor];
                apply(in.constants);
                if(in.render.end<=batch.render.size()){overridden=in.render;
                    for(auto k=in.render.begin;k<in.render.end;++k){const auto& o=batch.render[k];if(o.first<256u)d.set_render_state(o.first,o.second);}}
                if(in.samplers.end<=batch.samplers.size()){sampler_overridden=in.samplers;
                    for(auto k=in.samplers.begin;k<in.samplers.end;++k){const auto& o=batch.samplers[k];if(o[0]<3u&&o[1]<14u)d.set_sampler_state(o[0],o[1],o[2]);}}
            }
            if(draw.frames<=1u)d.set_stream_source(0,draw.vertex_buffers[0],0,draw.stride);
            else{const auto frame=instance.animation_frame%draw.frames;
                d.set_stream_source(0,draw.vertex_buffers[frame],0,draw.stride);
                d.set_stream_source(1,draw.vertex_buffers[(frame+1u)%draw.frames],0,draw.stride);}
            d.set_indices(draw.index_buffer);
            (void)d.draw_indexed_primitive(5,std::int32_t(draw.base_vertex),0,draw.vertices,draw.start,draw.count);
            ++drawn;
        }
    }
    // Back to the logical state the relay's mirror holds; the next ordinary draw binds it again.
    d.render=saved_render;d.textures=saved_textures;d.sampler=saved_sampler;
    d.vertex_shader=saved_vs;d.pixel_shader=saved_ps;d.declaration=saved_declaration;d.indices=saved_indices;
    d.streams[0]=saved_stream;d.streams[1]=saved_stream1;
    // VS upload: the pending interval stays (writes not yet drawn), widened by the registers whose
    // restored value differs from the batch's last one (what the uniform buffer holds now). The
    // registers the batch left equal need no upload.
    std::uint32_t lo=d.vs_dirty_lo,hi=d.vs_dirty_hi;
    for(std::uint32_t k=0;k<std::uint32_t(saved_vs_constants.size());++k)
        if(d.vs_constants[k]!=saved_vs_constants[k]){lo=std::min(lo,k);hi=std::max(hi,k+1u);}
    d.vs_constants=saved_vs_constants;d.ps_constants=saved_ps_constants;
    d.vs_dirty_lo=lo;d.vs_dirty_hi=hi;
    restored();
    return drawn;
}
}
