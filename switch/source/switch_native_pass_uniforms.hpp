#pragma once
// PRIVATE GPU ABI packing. The byte arrays below are shader-upload storage,
// not a D3D logical image, public packet, setter stream or source-state oracle.
#include "platform/pc_native_pass_endpoint.hpp"
// (Switch copy of render/vulkan/vk_native_pass_uniforms.hpp: same GPU ABI blocks, see work/switch-native-pass/PLAN.md)
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace outrun::switch_runtime {
inline constexpr unsigned NativeVertexConstantCount=96;
class SwitchNativePassUniforms final {
    using Vector=platform::native_course_api::SceneVector;
    using Matrix=platform::native_course_api::SceneMatrix;
    using Begin=platform::native_pass_api::Begin;
    struct ProgramBlock {
        std::array<std::int32_t,16> program;
        std::array<std::int32_t,4> info;
        std::array<std::int32_t,8> kinds;
        std::array<Vector,8> bump;
        std::array<Vector,2> luminance;
    } program_{};
    static_assert(sizeof(ProgramBlock)==272);
    static_assert(offsetof(ProgramBlock,info)==64&&offsetof(ProgramBlock,kinds)==80&&
        offsetof(ProgramBlock,bump)==112&&offsetof(ProgramBlock,luminance)==240);
    std::array<Vector,8> pixel_{};
    std::array<float,12> fixed_{};
    std::array<Vector,NativeVertexConstantCount> vertex_{};
    Vector viewport_fix_{};
    // Source environment values needed by subsequent conditional writes.
    std::array<platform::native_course_api::SceneLight,5> lights_{};
    std::array<Vector,2> light_scale_{};
    bool alpha_test_{};
    bool constants_ready_{};
    unsigned transparency_{};
    std::uint32_t dirty_{31u};

    template<class T> void write(T& to,const T& from,unsigned block)noexcept{
        if(std::memcmp(&to,&from,sizeof(T))){std::memcpy(&to,&from,sizeof(T));dirty_|=1u<<block;}
    }
    void vertex(unsigned reg,const Vector& value)noexcept{write(vertex_[reg],value,3);}
    void matrix(unsigned reg,const Matrix& value)noexcept{
        if(std::memcmp(vertex_[reg].data(),value.data(),64)){std::memcpy(vertex_[reg].data(),value.data(),64);dirty_|=8u;}
    }
    void bump(unsigned stage,const platform::PcPassBumpMatrix& value)noexcept{
        const Vector words{platform::render_state::f32(value.m00),platform::render_state::f32(value.m01),
            platform::render_state::f32(value.m10),platform::render_state::f32(value.m11)};
        write(program_.bump[stage],words,1);
    }
    void alpha_enable()noexcept{write(fixed_[8],alpha_test_&&transparency_!=2u?1.f:0.f,2);}
public:
    struct ByteRange {const void* data{};std::size_t size{};};
    SwitchNativePassUniforms()noexcept{program_.program.fill(-1);}
    // Call at fallible cold owner publication after the player's image is
    // installed. Early Device/Holder construction never reads EXE data.
    // Failed preparation leaves this owner unready and admission must refuse.
    bool prepare_constants()noexcept{
        if(constants_ready_)return true;
        try{std::array<Vector,2> values;
            for(unsigned half=0;half<2;++half)for(unsigned k=0;k<4;++k)
                values[half][k]=platform::render_state::f32(platform::pc_shader_data_u32((half?0x6222dcu:0x6222ccu)+4u*k));
            light_scale_=values;constants_ready_=true;return true;
        }catch(...){return false;}
    }
    bool constants_ready()const noexcept{return constants_ready_;}
    // Only these source registers have named seed/transition provenance. The
    // backend must reject every external shader read outside this set, except a
    // shader-local DEF that provably dominates that read. Zeroed gaps are not a
    // certificate and must never be admitted merely because storage exists.
    static constexpr bool knows_register(unsigned reg)noexcept{
        return reg==0||reg==1||reg==7||reg==9||reg==10||reg==12||
            (reg>=16&&reg<=27)||(reg>=32&&reg<=49)||(reg>=64&&reg<96);
    }
    static constexpr std::array<std::uint32_t,3> known_read_mask()noexcept{
        std::array<std::uint32_t,3> mask{};
        for(unsigned k=0;k<96;++k)if(knows_register(k))mask[k/32]|=1u<<(k%32);
        return mask;
    }
    void seed(const Begin& begin)noexcept{
        const auto& in=begin.inputs;const auto& h=begin.raster.incoming;const auto& s=begin.uniform_seed;
        vertex(0,in.arithmetic_terms[0]);vertex(1,in.arithmetic_terms[1]);vertex(7,h.animation.blend);
        vertex(9,h.raster.reflection_colour);vertex(10,in.reflection_projection);vertex(12,in.fog.vertex);
        vertex(16,s.light_scale);vertex(17,h.eye_object);
        vertex(18,s.material_diffuse);vertex(19,s.material_ambient);vertex(20,s.material_emissive);
        for(unsigned k=0;k<5;++k){vertex(21u+k,s.light_colours[k]);vertex(32u+k,s.material_specular[k]);}
        vertex(26,in.environment_diffuse);vertex(27,in.environment_ambient);
        for(unsigned k=0;k<7;++k)vertex(37u+k,h.light_vectors[k]);
        for(unsigned k=1;k<5;++k)vertex(43u+k,in.lights[k].attenuation_terms);
        vertex(48,in.lights[1].cone_terms);vertex(49,in.lights[2].cone_terms);
        matrix(64,h.clip_transform);
        for(unsigned k=0;k<4;++k)matrix(68u+4u*k,s.texture_matrices[k]);
        for(unsigned k=0;k<3;++k)matrix(84u+4u*k,begin.palette_seed.object_relative[k]);
        for(unsigned k=0;k<8;++k)write(pixel_[k],begin.colours.value[k],0);
        for(unsigned k=0;k<3;++k)bump(k,begin.material_seed.bump[k]);
        prologue(begin);dirty_=31u;
    }
    void prologue(const Begin& begin)noexcept{
        const auto& in=begin.inputs;const auto& pass=begin.raster;const auto& fog=in.fog;
        lights_=in.lights;alpha_test_=pass.alpha_test;fixed_fog_mode_=fog.mode;
        const auto colour=fog.colour_rgba;
        const std::array<float,12> fixed{
            float((colour>>16)&255u)/255.f,float((colour>>8)&255u)/255.f,float(colour&255u)/255.f,fog.end,
            pass.fog_enabled?(fog.mode?float(fog.mode):4.f):0.f,fog.start,fog.density,1.f,
            alpha_test_&&transparency_!=2u?1.f:0.f,float(pass.alpha_reference&255u),float(pass.alpha_compare),diag_};
        write(fixed_,fixed,2);
        // Switch apply_viewport: the viewport in output pixels (render scale sx, sy) and the diagnostic mode.
        const float w=float(pass.viewport[2])*scale_[0],h=float(pass.viewport[3])*scale_[1];
        const Vector fix{1.f/w,1.f/h,0.f,diag_};write(viewport_fix_,fix,4);
        for(unsigned k=0;k<5;++k)bump(k+3u,begin.foreign_pixel.bump_stage3_to7[k]);
        for(unsigned k=0;k<4;++k){const auto& l=begin.foreign_pixel.luminance_stage0_to3[k];
            write(program_.luminance[k>>1][(k&1)*2],platform::render_state::f32(l.scale),1);
            write(program_.luminance[k>>1][(k&1)*2+1],platform::render_state::f32(l.offset),1);}
    }
    // The device's render scale (backbuffer / 640x480 logical) and diag_mode, set at begin_frame.
    void set_output(float sx,float sy,float diag)noexcept{scale_={sx,sy};diag_=diag;}
    void set_transparency_mode(unsigned mode)noexcept{transparency_=mode;alpha_enable();}
    void set_program(const std::array<std::int32_t,16>& blobs,std::uint32_t count,std::uint32_t cube_mask)noexcept{
        // Registration certifies count<=16 and canonical -1 padding, matching
        // legacy flush's exact stack block. This is prepared metadata, not code
        // creation or a shader-state lookup during emission.
        if(count>16)std::terminate();
        write(program_.program,blobs,1);write(program_.info[0],std::int32_t(count),1);
        for(unsigned k=0;k<8;++k)write(program_.kinds[k],std::int32_t((cube_mask>>k)&1u),1);
    }
    void apply(const platform::PcNativePassDrawView& view)noexcept{
        const auto& h=view.history;const auto& result=view.material_writes;const auto& object=view.object_writes;
        if(object.world){matrix(64,h.clip_transform);vertex(17,h.eye_object);}
        if(object.animation)vertex(7,h.animation.blend);
        for(unsigned k=0;k<7;++k)if(object.light_vector_mask&(1u<<k))vertex(37u+k,h.light_vectors[k]);
        for(unsigned k=0;k<3;++k)if(object.additional_matrix_mask&(1u<<k))matrix(84u+4u*k,view.palette.object_relative[k]);
        if(result.reflection_written)vertex(9,h.raster.reflection_colour);
        if(result.colour_written){const auto& c=result.colour;vertex(18,c.diffuse);vertex(19,c.ambient);vertex(20,c.emissive);
            for(unsigned k=0;k<5;++k)if(c.light_mask&(1u<<k))vertex(32u+k,c.specular[k]);}
        if(result.pixel.light_colours){if(!constants_ready_)std::terminate();const bool half=result.pixel.half_light;vertex(16,light_scale_[half?1:0]);
            for(unsigned k=0;k<5;++k)if(lights_[k].enabled)vertex(21u+k,half?lights_[k].scaled_specular:lights_[k].diffuse);}
        for(unsigned k=0;k<8;++k)if(result.pixel_colour_mask&(1u<<k))write(pixel_[k],view.colours.value[k],0);
        for(unsigned k=0;k<4;++k)if(result.source.texture_matrix_mask&(1u<<k))matrix(68u+4u*k,result.source.texture_matrix[k]);
        for(unsigned k=0;k<3;++k)if(result.source.bump_mask&(1u<<k))bump(k,view.material_state.bump[k]);
        write(fixed_[4],h.raster.fog_enable?(fixed_fog_mode_?float(fixed_fog_mode_):4.f):0.f,2);
        if(result.pixel.alpha_state)write(fixed_[9],float(result.pixel.alpha_reference&255u),2);
    }
    std::array<ByteRange,5> ranges(unsigned native_vs_count)const noexcept{
        if(!native_vs_count||native_vs_count>NativeVertexConstantCount)return {};
        return {{{pixel_.data(),sizeof pixel_},{&program_,sizeof program_},{fixed_.data(),sizeof fixed_},
            {vertex_.data(),std::size_t(native_vs_count)*sizeof(Vector)},{viewport_fix_.data(),sizeof viewport_fix_}}};
    }
    std::uint32_t dirty_mask()const noexcept{return dirty_;}
    // c0.w as the draw's vertex program reads it (the arcade material marker, pixel_state_key).
    float vertex_c0w()const noexcept{return vertex_[0][3];}
    void uploads_consumed(std::uint32_t mask)noexcept{dirty_&=~(mask&31u);}
private:
    std::uint32_t fixed_fog_mode_{};
    std::array<float,2> scale_{1.f,1.f};float diag_{};
};
}
