#pragma once
#include "platform/pc_d3d9_state.hpp"
#include "enhancements/hud_widescreen.hpp"

namespace outrun::platform {
namespace diagnostic_wire_detail { inline thread_local unsigned nesting{}; }

// Replay one unchanged draw with temporary raster states. The solid black pass
// preserves the original shader's alpha rejection and depth visibility. Writing
// black (rather than disabling colour writes) removes previously drawn hidden
// edges when an occluder arrives later. Non-depth-writing transparency does not
// create an opaque occluder. No animation, geometry preparation or callbacks repeat.
template<class Emit>
bool diagnostic_wire_draw(PcD3D9StateDevice& device, bool main_scene_geometry, Emit&& emit) {
    if constexpr (!gameplay_diag::Built) return false;
    const unsigned mode=gameplay_diag::wireframe_applied.load(std::memory_order_relaxed);
    if (!mode || !main_scene_geometry || !gameplay_diag::race_mode(gameplay_diag::mode.load()) ||
        diagnostic_wire_detail::nesting || gameplay_diag::preserve_ui ||
        enhancements::ui_layer_context() || device.render[d3d9::RS_STENCILENABLE] || !device.render[d3d9::RS_COLORWRITEENABLE]) return false;
    using namespace d3d9;
    static constexpr unsigned keys[]{RS_FILLMODE,RS_ZENABLE,RS_ZWRITEENABLE,RS_ZFUNC,RS_CULLMODE,
        RS_ALPHABLENDENABLE,RS_SRCBLEND,RS_DESTBLEND,RS_BLENDOP,RS_SEPARATEALPHABLENDENABLE,
        RS_ALPHATESTENABLE,RS_FOGENABLE,RS_TEXTUREFACTOR};
    struct Restore {
        PcD3D9StateDevice& device;
        std::array<std::uint32_t,std::size(keys)> values{};
        std::array<std::array<std::uint32_t,4>,8> stages{};
        std::uint32_t shader{};
        explicit Restore(PcD3D9StateDevice& d):device(d){
            for(unsigned i=0;i<std::size(keys);++i)values[i]=device.get_render_state(keys[i]);
            for(unsigned i=0;i<8;++i)stages[i]={device.get_texture_stage_state(i,1),device.get_texture_stage_state(i,2),device.get_texture_stage_state(i,4),device.get_texture_stage_state(i,5)};
            shader=device.pixel_shader;
            ++diagnostic_wire_detail::nesting;
        }
        ~Restore(){
            for(unsigned i=0;i<std::size(keys);++i)device.set_render_state(keys[i],values[i]);
            for(unsigned i=0;i<8;++i){device.set_texture_stage_state(i,1,stages[i][0]);device.set_texture_stage_state(i,2,stages[i][1]);device.set_texture_stage_state(i,4,stages[i][2]);device.set_texture_stage_state(i,5,stages[i][3]);}
            device.set_pixel_shader(shader);--diagnostic_wire_detail::nesting;
        }
    } restore(device);
    const bool occluder=mode==1u && device.render[RS_ZENABLE] && device.render[RS_ZWRITEENABLE] &&
        device.render[RS_COLORWRITEENABLE];
    if(occluder){
        device.set_render_state(RS_FILLMODE,3);
        device.set_render_state(RS_ALPHABLENDENABLE,1);
        device.set_render_state(RS_SRCBLEND,1); // ZERO
        device.set_render_state(RS_DESTBLEND,1);
        device.set_render_state(RS_BLENDOP,1);
        device.set_render_state(RS_SEPARATEALPHABLENDENABLE,0);
        emit();
    }
    device.set_render_state(RS_FILLMODE,2);
    device.set_render_state(RS_ZWRITEENABLE,0);
    device.set_render_state(RS_ALPHABLENDENABLE,0);
    if(mode==2u){
        device.set_render_state(RS_ZENABLE,0);
        device.set_render_state(RS_CULLMODE,CULL_NONE);
        device.set_render_state(RS_ALPHATESTENABLE,0);
        device.set_render_state(RS_FOGENABLE,0);
        // The complete view uses a flat unlit fragment path: material colour,
        // texture alpha and embedded shader discard cannot conceal an edge.
        device.set_pixel_shader(0);
        device.set_render_state(RS_TEXTUREFACTOR,0xff60ff90u);
        for(unsigned i=0;i<8;++i){device.set_texture_stage_state(i,1,i?1:2);device.set_texture_stage_state(i,4,i?1:2);}
        device.set_texture_stage_state(0,2,3);device.set_texture_stage_state(0,5,3);
    }else if(device.render[RS_ZFUNC]==CMP_LESS){
        device.set_render_state(RS_ZFUNC,CMP_LESSEQUAL);
    }else if(device.render[RS_ZFUNC]==CMP_GREATER){
        device.set_render_state(RS_ZFUNC,CMP_GREATEREQUAL);
    }
    emit();
    return true;
}
}
