// Pixel-combiner linker shared by runtime selection and token equivalence checks.
#include "platform/pc_pixel_program.hpp"
#include "platform/pc_render_state.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include "platform/pc_shader_programs.hpp"
#include "enhancements/sky_glow.hpp"
#include "system/dev_hooks.hpp"
#include <stdexcept>
namespace outrun::platform {
namespace {
using render_state::u32;
u32 exe_u(u32 address){return pc_shader_data_u32(address);}
struct PixelLinker {
    const render_state::PixelPipeline& px;
    bool restore_light_range{},arcade_combiner{};
    u32 pipeline_word(const u32* field,u32 index)const{
        const auto* base=reinterpret_cast<const u32*>(&px);
        const std::size_t at=std::size_t(field-base)+index;
        if(at>=sizeof(render_state::PixelPipeline)/4u)throw std::out_of_range("PC renderer global outside the modelled ranges");
        return base[at];
    }
    void append_fragment(std::vector<u32>& out,u32 fragment)const{
        // The retail PC entries omit the shift on the first texture stage.
        if(restore_light_range&&(fragment==0x61eb38u||fragment==0x61ef8cu)){
            const auto tokens=pc_shader_tokens(fragment==0x61eb38u?0x7f000040u:0x7f000060u);
            out.insert(out.end(),tokens.begin()+1,tokens.end()-1);
            return;
        }
        for(u32 k=1;;++k){const auto t=exe_u(fragment+k*4);if(t==0xffffu)return;out.push_back(t);}
    }
    // Appends the fragment of the first {key, key2, fragment} table entry
    // whose keys match (key2 not compared when null).
    void append_matching(std::vector<u32>& out,u32 table,unsigned count,u32 key,const u32* key2)const{
        for(unsigned k=0;k<count;++k)
            if(exe_u(table+k*12)==key&&(!key2||exe_u(table+k*12+4)==*key2)){append_fragment(out,exe_u(table+k*12+8));return;}
    }
    std::vector<u32> compile(bool v14,bool glow)const{
        auto& b=px.block;
        std::vector<u32> t;
        // Port: sky_glow links the exposure fragment, unless the program would pass 16 blobs.
        for(bool port:{glow,false}){
        t.assign(1,v14?0xffff0104u:0xffff0101u);
        if(!v14){t.push_back(0x51);for(u32 k=1;;++k){const auto v=exe_u(0x61e9c8+k*4);if(v==0xffffu)break;t.push_back(v);}}
        append_matching(t,v14?0x61f5d0u:0x61f560u,9,b.bound_mask,nullptr);
        const u32 n=b.slots&0xfu;
        bool paint_specular=false;
        bool clear_secondary=false;
        for(u32 i=0;i<n;++i){
            const auto colour_arg=pipeline_word(b.colour_arg,i);
            // Lindbergh's paint combiner writes back to secondary RGB twice:
            // tint by the base texture, then mask by its inverse alpha and scale by four.
            if(arcade_combiner&&(b.bound_mask&1u)&&colour_arg==0x50u&&
               pipeline_word(b.colour_op,i)==0x5080000u&&i+1u<n&&
               pipeline_word(b.colour_op,i+1u)==0x5380000u&&pipeline_word(b.colour_arg,i+1u)==0x20050u)
                paint_specular=true;
            // The stage-zero reflection (glass) explicitly clears secondary
            // RGB in Lindbergh. The PC linker's generic final adds it back.
            if(arcade_combiner&&(b.bound_mask&1u)&&colour_arg==0x50u&&
               pipeline_word(b.colour_op,i)==0u)
                clear_secondary=true;
            if((colour_arg&0xf0u)==0x50u)continue;
            append_matching(t,v14?0x61f440u:0x61f320u,0x18,pipeline_word(b.colour_op,i),&colour_arg);
            const auto alpha_arg=pipeline_word(b.alpha_arg,i);
            if(port&&enhancements::sky_glow_exposure_op(pipeline_word(b.alpha_op,i),alpha_arg))
                enhancements::sky_glow_exposure_fragment(t,v14,arcade_combiner&&!OR2_ENV_ON("OR2_ARCADE_LEGACY_HDR_ALPHA"));
            else append_matching(t,v14?0x61f2b0u:0x61f240u,9,pipeline_word(b.alpha_op,i),&alpha_arg);
        }
        if(paint_specular){
            const auto tokens=pc_shader_tokens(v14?0x7f000160u:0x7f000140u);
            t.insert(t.end(),tokens.begin()+1,tokens.end());
        }else if(clear_secondary){
            const auto tokens=pc_shader_tokens(v14?0x7f0001a0u:0x7f000180u);
            t.insert(t.end(),tokens.begin()+1,tokens.end());
        }else{
            for(u32 a=v14?0x61f21cu:0x61edc8u;;a+=4){const auto v=exe_u(a);t.push_back(v);if(v==0xffffu)break;}
        }
        if(!port)break;
        PcShaderProgram split;
        if(pc_shader_split(t.data(),split)&&split.blobs.size()<=16u)break;
        }
        return t;
    }
};
}
std::vector<std::uint32_t> pc_pixel_program_tokens(const render_state::PixelPipeline& pipeline,std::uint32_t variant){
    return PixelLinker{pipeline,bool(variant&4u),bool(variant&8u)}.compile(bool(variant&1u),bool(variant&2u));
}
void pc_pixel_program_build_block(render_state::PixelPipeline& px,bool skip_final){
    const auto word=[&](const u32* field,u32 index)->u32&{
        auto* base=reinterpret_cast<u32*>(&px);const std::size_t at=std::size_t(field-base)+index;
        if(at>=sizeof(render_state::PixelPipeline)/4u)throw std::out_of_range("PC renderer global outside the modelled ranges");
        return base[at];};
    auto& b=px.block;const auto at=[&](u32 (&array)[9],u32 index)->u32&{return word(array,index);};
    u32 slot=0;
    for(u32 s=0;s<5;++s){
        if(skip_final&&s==4u)continue;
        const auto& stage=px.stage[s];const auto colours=std::int32_t(stage.colour_count),alphas=std::int32_t(stage.alpha_count);
        const auto count=colours>alphas?colours:alphas;if(count<=0)continue;
        for(std::int32_t k=0;;){
            auto& first=word(&px.stage[s].entry[0].colour_op,u32(k)*8u);(void)word(&first,7);
            const auto& entry=*reinterpret_cast<const render_state::CombinerEntry*>(&first);
            if(k<colours){at(b.colour_op,slot)=entry.colour_op;at(b.colour_arg,slot)=entry.colour_arg;}
            else{at(b.colour_op,slot)=0xc200000;at(b.colour_arg,slot)=0xc0;}
            if(k<alphas){at(b.alpha_op,slot)=entry.alpha_op;at(b.alpha_arg,slot)=entry.alpha_arg;}
            else{at(b.alpha_op,slot)=0x1c301010;at(b.alpha_arg,slot)=0xc0;}
            at(b.constant_a,slot)=stage.entry[0].constant_a;at(b.constant_b,slot)=stage.entry[0].constant_b;
            ++slot;if(slot==9u)break;if(++k>=count)break;
        }
    }
    for(u32 s=slot;s<9u;++s){b.constant_a[s]=0;b.constant_b[s]=0;b.colour_op[s]=0;b.colour_arg[s]=0;b.alpha_op[s]=0;b.alpha_arg[s]=0;}
    b.slots=slot|0x11100u;
    b.bound_mask=(((((px.texture[3].bound<<5)|px.texture[2].bound)<<5)|px.texture[1].bound)<<5)|px.texture[0].bound;
}
}
