#include "render/native_sprite_geometry.hpp"
#include "driving/pc_d3dx.hpp"
#include "driving/pc_x87.hpp"
#include <stdexcept>

namespace outrun::render {
namespace {
using driving::X87;
X87 unsigned_float(std::uint32_t value){
    X87 result{std::int32_t(value)};if(std::int32_t(value)<0)result+=X87(4294967296.0f);return result;
}
std::array<float,4> transform_corner(const std::array<float,3>& corner,const std::array<float,16>& matrix){
    const X87 x(corner[0]),y(corner[1]),z(corner[2]),w(1.f);
    const auto element=[&](unsigned index){return X87(matrix[index]);};
    return {driving::x87_float(((element(12)*w+element(4)*y)+element(8)*z)+x*element(0)),
        driving::x87_float(((element(13)*w+element(5)*y)+element(1)*x)+element(9)*z),
        driving::x87_float(((element(14)*w+element(6)*y)+element(2)*x)+element(10)*z),
        driving::x87_float(((element(15)*w+element(7)*y)+element(3)*x)+element(11)*z)};
}
}
std::array<NativeSpriteVertex,4> native_sprite_quad_geometry(const NativeSpriteQuadInput& input){
    if(!input.texture_width||!input.texture_height)throw std::invalid_argument("Native sprite needs logical texture dimensions");
    constexpr float SampleOffset=0.509999990463256835937500f;
    const auto half_u=driving::x87_float(X87(SampleOffset)/unsigned_float(input.texture_width));
    const auto half_v=driving::x87_float(X87(SampleOffset)/unsigned_float(input.texture_height));
    const auto left_u=input.repeat_u_uses_height?driving::x87_float(unsigned_float(input.texture_height)):-half_u;
    const X87 scale_x(input.screen_scale_x),scale_y(input.screen_scale_y),half(0.5f);
    std::array<NativeSpriteVertex,4> output;
    for(unsigned index=0;index<4u;++index){
        const auto& corner=input.corners[index];
        const auto position=transform_corner(corner,input.transform);
        auto& vertex=output[index];
        // The fourth source vertex stores the product before adding the pixel
        // offset. Keeping that rounding boundary preserves authored geometry.
        if(index==3u){
            const auto x=driving::x87_float(scale_x*X87(position[0]));
            const auto y=driving::x87_float(scale_y*X87(position[1]));
            vertex.position={driving::x87_float(X87(x)+half),driving::x87_float(X87(y)+half),position[2],1.f};
        }else vertex.position={driving::x87_float(scale_x*X87(position[0])+half),
            driving::x87_float(scale_y*X87(position[1])+half),position[2],1.f};
        const auto u=index<2u?half_u:left_u;const auto v=index&1u?half_v:-half_v;
        vertex.colour=input.colour;
        vertex.uv[0]={driving::x87_float(X87(u)+X87(input.uv[index][0])),
            driving::x87_float(X87(v)+X87(input.uv[index][1]))};
    }
    return output;
}
std::array<NativeSpriteVertex,4> native_masked_sprite_quad_geometry(
        const std::array<NativeSpriteQuadInput,4>& layers,unsigned count){
    if(count<2u||count>4u)throw std::invalid_argument("Native masked sprite needs 2..4 layers");
    constexpr float SampleOffset=0.509999990463256835937500f;
    std::array<std::array<float,4>,4> positions;
    for(unsigned vertex=0;vertex<4u;++vertex)positions[vertex]=transform_corner(layers[0].corners[vertex],layers[0].transform);
    std::array<NativeSpriteVertex,4> output;
    const X87 scale_x(layers[0].screen_scale_x),scale_y(layers[0].screen_scale_y),half(.5f);
    std::uint32_t colour=~0u;
    for(unsigned layer=0;layer<count;++layer){
        const auto& input=layers[layer];
        if(!input.texture_width||!input.texture_height)throw std::invalid_argument("Native mask needs logical texture dimensions");
        colour&=input.colour;
        const X87 sample_u=X87(SampleOffset)/unsigned_float(input.texture_width);
        const X87 sample_v=X87(SampleOffset)/unsigned_float(input.texture_height);
        const float u_positive=driving::x87_float(sample_u),u_negative=driving::x87_float(-sample_u);
        const float v_positive=driving::x87_float(sample_v),v_negative=driving::x87_float(-sample_v);
        driving::PcMatrix16 inverse{};float u_origin{},v_origin{},u_scale{},v_scale{};
        if(layer){
            u_origin=input.uv[0][0];v_origin=input.uv[2][1];
            u_scale=driving::x87_float((X87(input.uv[3][0])-X87(u_origin))/(X87(input.corners[2][0])-X87(input.corners[0][0])));
            v_scale=driving::x87_float((X87(input.uv[3][1])-X87(v_origin))/(X87(input.corners[1][1])-X87(input.corners[0][1])));
            if(!driving::pc_d3dx_matrix_inverse(inverse,input.transform))throw std::invalid_argument("Native mask transform is singular");
        }
        for(unsigned vertex=0;vertex<4u;++vertex){
            auto uv=input.uv[vertex];
            if(layer){
                const auto& position=positions[vertex];
                const auto mask=transform_corner({position[0],position[1],position[2]},inverse);
                uv={driving::x87_float(X87(mask[0])*X87(u_scale)+X87(u_origin)),
                    driving::x87_float(X87(mask[1])*X87(v_scale)+X87(v_origin))};
            }
            output[vertex].uv[layer]={driving::x87_float(X87(vertex<2u?u_positive:u_negative)+X87(uv[0])),
                driving::x87_float(X87(vertex&1u?v_positive:v_negative)+X87(uv[1]))};
        }
    }
    for(unsigned vertex=0;vertex<4u;++vertex){const auto& position=positions[vertex];
        output[vertex].position={driving::x87_float((X87(position[0])+half)*scale_x),
            driving::x87_float((X87(position[1])+half)*scale_y),position[2],1.f};
        output[vertex].colour=colour;
    }
    return output;
}
}
