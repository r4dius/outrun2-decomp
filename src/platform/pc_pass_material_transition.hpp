#pragma once
// Source-defined transitions from Flush, without invoking its VM or setters.
#include "platform/pc_pass_material_state.hpp"
#include "platform/pc_native_scene_history.hpp"
#include "platform/pc_render_state.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include "driving/pc_d3dx.hpp"
#include <algorithm>
#include <cstring>

namespace outrun::platform {
inline native_course_api::SceneMatrix pc_pass_identity()noexcept{
    return {1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
}
inline void pc_pass_texture_matrix(PcPassMaterialState& state,const native_course_api::SceneHistory& h,
        unsigned stage,unsigned mode,PcPassMaterialWrites* writes){
    auto& t=state.texture_transform[stage];t.mode=mode;t.eye=0u;state.transform_write_mask|=1u<<stage;
    auto value=pc_pass_identity();
    if(mode){
        if(t.type==0x10000u||t.type==0x30000u){
            t.eye=1u;
            if(writes){auto world_view=h.world_view;world_view[12]=world_view[13]=world_view[14]=0.f;
                value=driving::pc_d3dx_matrix_transpose(driving::render_math::matrix_multiply(world_view,t.source_slot));}
        }else if(t.type==0x20000u){
            t.eye=1u;if(writes)value=driving::pc_d3dx_matrix_transpose(driving::render_math::matrix_multiply(h.world_view,t.source_slot));
        }else if(writes)value=driving::pc_d3dx_matrix_transpose(t.source_slot);
    }
    if(writes){writes->texture_matrix[stage]=value;writes->texture_matrix_mask|=1u<<stage;}
}
inline void pc_pass_texture_world(PcPassMaterialState& state,const native_course_api::SceneHistory& h,PcPassMaterialWrites* writes){
    // Caller performs the original world operation first, including singular
    // inverse carry. Do not call on KeepWorld or refresh WV from the new view.
    for(unsigned s=0;s<4u;++s)if(state.texture_transform[s].eye)
        pc_pass_texture_matrix(state,h,s,state.texture_transform[s].mode,writes);
}
inline void pc_pass_alpha_default(PcPassMaterialState& state,native_course_api::SceneHistory& h,
        unsigned s,unsigned mode,unsigned op,bool& dirty){
    if(h.pixel_alpha_mode[s]==mode)return;
    h.pixel_alpha_mode[s]=mode;dirty=true;state.source_stage_write_mask|=1u<<s;auto& st=state.source_stage[s];
    st.alpha_count=1u;st.instruction[0].alpha_op=op;st.instruction[0].alpha_arg=0xc0u;
}
inline void pc_pass_alpha(PcPassMaterialState& state,native_course_api::SceneHistory& h,
        unsigned s,unsigned op,unsigned arg,bool& dirty){
    auto& st=state.source_stage[s];auto& e=st.instruction[0];
    if(st.alpha_count==1u&&e.alpha_op==op&&e.alpha_arg==arg)return;
    st.alpha_count=1u;e.alpha_op=op;e.alpha_arg=arg;dirty=true;h.pixel_alpha_mode[s]=0x1bu;state.source_stage_write_mask|=1u<<s;
}
inline void pc_pass_colour(PcPassMaterialState& state,native_course_api::SceneHistory& h,
        unsigned s,unsigned op,unsigned arg,bool& dirty){
    auto& st=state.source_stage[s];auto& e=st.instruction[0];
    if(st.colour_count==1u&&e.colour_op==op&&e.colour_arg==arg)return;
    st.colour_count=1u;e.colour_op=op;e.colour_arg=arg;dirty=true;h.pixel_colour_mode[s]=0x1bu;state.source_stage_write_mask|=1u<<s;
}
inline void pc_pass_append(PcPassMaterialState& state,native_course_api::SceneHistory& h,
        unsigned s,unsigned op,unsigned arg,bool& dirty){
    auto& st=state.source_stage[s];
    // All callers reset to one before appending at most three instructions.
    if(st.colour_count>=st.instruction.size()){state.valid=false;return;}
    auto& e=st.instruction[st.colour_count++];e.colour_op=op;e.colour_arg=arg;
    dirty=true;h.pixel_colour_mode[s]=0x1bu;state.source_stage_write_mask|=1u<<s;
}
inline void pc_pass_stage_mode(PcPassMaterialState& state,native_course_api::SceneHistory& h,
        unsigned s,unsigned mode,bool& dirty){
    if(state.restore_light_range&&s==0u){
        const bool half=mode==4u&&h.specular_request==1u;if(half)mode=5u;
        if(h.specular_variant!=unsigned(half)){h.specular_variant=unsigned(half);dirty=true;}
    }
    if(h.pixel_colour_mode[s]==mode)return;
    h.pixel_colour_mode[s]=mode;dirty=true;state.source_stage_write_mask|=1u<<s;
    if(s==0u&&!state.restore_light_range){h.specular_variant=0u;
        if(mode==4u&&h.specular_request==1u){mode=5u;h.specular_variant=1u;}}
    auto& st=state.source_stage[s];auto& e0=st.instruction[0];
    const auto set=[&](unsigned op,unsigned arg){e0.colour_op=op;e0.colour_arg=arg;st.colour_count=1u;};
    const auto bridge=[&](unsigned op){set(op,0xc00u);};
    const unsigned t=(s+8u)<<24,q=s?12u:4u,e=s+8u;
    switch(mode){
    case 1:set(0u,0xc0u);break;
    case 2:set(t|0x200000u,0xc0u);break;
    case 4:set((q<<16)|t,0xc0u);break;
    case 5:set((q<<16)|t,0x100c0u);break;
    case 6:set((q<<16)|t,0x200c0u);break;
    case 7:bridge((q<<8)|t|0x200020u);break;
    case 8:set((q<<8)|t|0x200020u,0x8c00u);break;
    case 9:set((q<<8)|t|0x200020u,0x18c00u);break;
    case 10:bridge((q<<8)|t|0x20e020u);break;
    case 11:bridge((e<<24)|(q<<8)|e|0x200020u);break;
    case 12:bridge(t|(q<<8)|0x140034u);break;
    case 13:bridge((e<<24)|(q<<8)|(e<<16)|e|0x100030u);break;
    case 14:bridge(t|(q<<8)|0x110031u);break;
    case 15:bridge((e<<24)|(q<<8)|e|0x300030u);break;
    case 16:bridge((q<<16)|(q<<8)|t|q|0x100030u);break;
    case 17:set(s>=3u?t|((s+8u)<<16):t|((s+9u)<<16),0xc0u);break;
    case 18:bridge((e<<24)|(q<<8)|e|0x200010u);break;
    case 19:bridge((e<<24)|(q<<16)|e|0x2010u);break;
    case 20:bridge((q<<16)|(e<<24)|(e<<8)|0x30000020u);break;
    case 21:bridge((q<<16)|(e<<24)|(e<<8)|0x20001020u);break;
    case 24:set((q<<16)|t,0x20c0u);break;
    case 25:bridge((e<<8)|q|0x1200000u);break;
    case 26:bridge((e<<16)|q|0x1002100u);break;
    default:if(s)st.colour_count=0u;else set((q<<24)|0x200000u,0xc0u);break;
    }
}
inline void pc_pass_shader_request(PcPassMaterialState& state,native_course_api::SceneHistory& h,
        const native_course_api::SceneMaterial& m,bool& dirty,PcPassMaterialWrites* writes){
    const bool restore=bool(m.policy_flags&native_course_api::RestoreLightRange);
    const auto request=restore?m.light_request:0u;
    if(state.restore_light_range!=restore||h.specular_request!=request){
        state.restore_light_range=restore;h.specular_request=request;h.specular_variant=0u;
        h.pixel_colour_mode[0]=PcSceneUnknown;h.layer_flags[0]|=0x3e00000u;dirty=true;
    }
    if(!m.light_request&&writes)writes->clear_animation_latches=true;
}
inline void pc_pass_material_modes(PcPassMaterialState& state,native_course_api::SceneHistory& h,
        const native_course_api::SceneMaterial& m,const native_course_api::SceneInputs& in,unsigned environment_texture,
        PcPassMaterialWrites* writes){
    const bool changed=bool((h.material_flags^m.source_flags)&0x780000u);
    const auto effects=pc_scene_material_modes(h,m,in,environment_texture);
    if(effects.identity_texture_matrices&2u)pc_pass_texture_matrix(state,h,1u,0u,writes);
    if(effects.environment_texture_matrices&2u){auto& t=state.texture_transform[1];
        t.source_slot=in.environment;t.type=0x30000u;pc_pass_texture_matrix(state,h,1u,3u,writes);}
    if(changed)state.pixel_mode=(m.source_flags>>19)&15u;
}
inline void pc_pass_material_layer(PcPassMaterialState& state,native_course_api::SceneHistory& h,
        const native_course_api::SceneMaterial& m,unsigned s,unsigned texture,unsigned key,
        const native_course_api::SceneInputs& in,bool authored,bool& dirty,PcPassMaterialWrites* writes){
    const auto& l=m.layers[s];const auto previous=h.texture_keys[s];const unsigned q=s?12u:4u,e=s+8u;
    const auto alpha3=[&]{pc_pass_alpha_default(state,h,s,3u,(q<<24)|0x10301010u,dirty);};
    const auto alpha4=[&]{pc_pass_alpha_default(state,h,s,4u,(q<<16)|(e<<24)|0x10101010u,dirty);};
    if(l.texture_slot==PcSceneNone){
        if(previous!=PcSceneNone){
            if(h.pixel_texture_bound[s]){h.pixel_texture_bound[s]=0u;dirty=true;}
            pc_pass_stage_mode(state,h,s,3u,dirty);alpha3();pc_pass_texture_matrix(state,h,s,0u,writes);
        }
        pc_scene_material_layer(h,l,s,0u,PcSceneNone,in,authored);return;
    }
    if(previous!=key&&h.pixel_texture_bound[s]!=1u){h.pixel_texture_bound[s]=1u;dirty=true;}
    auto changed=h.layer_flags[s]^l.source_flags;
    if(h.filter_dirty_mask&(1u<<s))changed|=0x1f0000u;
    if(bool(h.authored_filter_mask&(1u<<s))!=authored)changed|=0x70000u;
    pc_scene_material_layer(h,l,s,texture,key,in,authored);
    if(!changed)return;
    const auto mode_index=pc_shader_data_u32(0x61e750u+((l.source_flags>>21)&31u)*4u);
    const auto load=[&](const native_course_api::SceneMatrix& slot,unsigned type,unsigned mode){
        auto& t=state.texture_transform[s];t.source_slot=slot;t.type=type;pc_pass_texture_matrix(state,h,s,mode,writes);};
    auto high=changed;
    if(changed&0x3ffu){
        const auto now=l.source_flags&0x3ffu,off=~now&(changed&0x3ffu);high&=0xfffffc00u;
        if(off&0x20u){pc_pass_stage_mode(state,h,s,mode_index,dirty);alpha4();}
        if(off&1u)pc_pass_stage_mode(state,h,s,mode_index,dirty);
        if(off&0x8eu){pc_pass_stage_mode(state,h,s,mode_index,dirty);alpha4();
            state.texture_transform[s].type=0u;pc_pass_texture_matrix(state,h,s,0u,writes);}
        if(now&4u){native_course_api::SceneMatrix slot;
            for(unsigned k=0;k<16u;++k)slot[k]=render_state::f32(pc_shader_data_u32(0x61e710u+k*4u));
            load(slot,0x10000u,2u);pc_pass_stage_mode(state,h,s,13u,dirty);alpha3();}
        if(now&8u){load(in.environment,0x30000u,3u);pc_pass_stage_mode(state,h,s,13u,dirty);alpha3();}
        if(now&0x80u){
            load(in.environment,0x30000u,3u);pc_pass_colour(state,h,s,e|0x15203510u,0xd00u,dirty);
            pc_pass_append(state,h,s,(q<<8)|(e<<24)|0xd0020u,0xc00u,dirty);
            if(s){pc_pass_append(state,h,s,0x5080000u,0x50u,dirty);pc_pass_append(state,h,s,0x5380000u,0x20050u,dirty);
                pc_pass_alpha(state,h,s,0x14301010u,0xc0u,dirty);}
            else{pc_pass_append(state,h,s,0u,0x50u,dirty);alpha3();}
        }
        if(now&2u){load(in.environment,0x30000u,3u);
            pc_pass_colour(state,h,s,(((q<<16)|q|0x2010u)<<8)|e,0xc00u,dirty);
            pc_pass_alpha_default(state,h,s,2u,(e<<24)|0x10301010u,dirty);}
        if(now&1u){pc_pass_colour(state,h,s,(e<<24)|0x50000u,0x50u,dirty);alpha4();}
        if(now&0x20u){std::uint32_t word;std::memcpy(&word,&l.bump_matrix,4u);
            state.bump[s]={word,0u,0u,word};state.bump_write_mask|=1u<<s;if(writes)writes->bump_mask|=1u<<s;}
    }
    if((high&0x3e00000u)&&!(l.source_flags&0xafu)){pc_pass_stage_mode(state,h,s,mode_index,dirty);alpha4();}
    if((high&0xf0000000u)&&!(l.source_flags&0x8eu)){state.texture_transform[s].type=0u;state.transform_write_mask|=1u<<s;}
}
}
