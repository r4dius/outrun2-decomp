#pragma once
#include "platform/pc_scene_services.hpp"
#include "platform/pc_d3d9_state.hpp"
#include "platform/pc_render_state.hpp"
#include "platform/pc_pmt_records.hpp"
#include <memory>
#include <vector>

namespace outrun::platform {
// Material-owned device state only. Object transforms, animation streams,
// viewport, targets and vertex constants remain live for every original draw.
struct PcMaterialDeviceState {
    decltype(PcD3D9StateDevice::render) render{};
    decltype(PcD3D9StateDevice::sampler) sampler{};
    decltype(PcD3D9StateDevice::stage) stage{};
    decltype(PcD3D9StateDevice::textures) textures{};
    decltype(PcD3D9StateDevice::ps_constants) constants{};
    std::uint32_t shader{};
    void capture(const PcD3D9StateDevice& d){render=d.render;sampler=d.sampler;stage=d.stage;textures=d.textures;constants=d.ps_constants;shader=d.pixel_shader;}
    bool operator==(const PcMaterialDeviceState& b)const{
        return render==b.render&&sampler==b.sampler&&stage==b.stage&&textures==b.textures&&shader==b.shader&&
            std::memcmp(constants.data(),b.constants.data(),sizeof constants)==0;
    }
};
struct PcMaterialDeviceProgram {
    enum Kind:std::uint32_t {Render,Sampler,Stage,Texture,Constant,Shader};
    struct Command {Kind kind;std::uint32_t slot,key,value;};
    std::vector<Command> commands;
    PcMaterialDeviceState target;
    void compile(const PcMaterialDeviceState& from,const PcMaterialDeviceState& to){
        commands.clear();target=to;
        for(unsigned i=0;i<to.render.size();++i)if(from.render[i]!=to.render[i])commands.push_back({Render,0,i,to.render[i]});
        for(unsigned s=0;s<to.sampler.size();++s)for(unsigned i=0;i<to.sampler[s].size();++i)
            if(from.sampler[s][i]!=to.sampler[s][i])commands.push_back({Sampler,s,i,to.sampler[s][i]});
        for(unsigned s=0;s<to.stage.size();++s)for(unsigned i=0;i<to.stage[s].size();++i)
            if(from.stage[s][i]!=to.stage[s][i])commands.push_back({Stage,s,i,to.stage[s][i]});
        for(unsigned i=0;i<to.textures.size();++i)if(from.textures[i]!=to.textures[i])commands.push_back({Texture,i,0,to.textures[i]});
        for(unsigned i=0;i<to.constants.size();++i)if(std::memcmp(from.constants[i].data(),to.constants[i].data(),16))commands.push_back({Constant,i,0,0});
        if(from.shader!=to.shader)commands.push_back({Shader,0,0,to.shader});
    }
    void apply(PcSceneServices& d)const{
        for(const auto& c:commands)switch(c.kind){
        case Render:d.set_render_state(c.key,c.value);break;
        case Sampler:d.set_sampler_state(c.slot,c.key,c.value);break;
        case Stage:d.set_texture_stage_state(c.slot,c.key,c.value);break;
        case Texture:d.set_texture(c.slot,c.value);break;
        case Constant:d.set_pixel_shader_constant_f(c.slot,target.constants[c.slot].data(),1);break;
        case Shader:d.set_pixel_shader(c.value);break;
        }
    }
};
struct PcPmtResources;
// Scratch belongs to one renderer. A nested flush borrows a separate instance;
// completed flushes retain storage but never reuse source bindings next frame.
struct PcOrderedMaterialBatch {
    static constexpr unsigned Words=(sizeof(render_state::MaterialCache)+sizeof(render_state::PixelPipeline)+sizeof(render_state::ShaderState))/4+24;
    using Cpu=std::array<std::uint32_t,Words>;
    struct Variant {
        std::uint32_t offset{},flags{},colour{},layer_flags{},lod_bias{},texture_key{},texture{};
    };
    struct Verification {
        Cpu before{},fast{},reference{};
        PcMaterialDeviceState gpu_before,gpu_fast,gpu_reference;
        decltype(PcD3D9StateDevice::vs_constants) vs_fast;
        PcMaterialDeviceProgram restore;
    };
    std::array<Variant,2> variants;
    const PcPmtResources* bank{};
    std::array<std::uint32_t,8> key{};
    std::unique_ptr<Verification> verification;
    unsigned count{},current{};
    bool active{};
};
}
