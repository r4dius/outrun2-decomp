#include "render/native_material_source.hpp"
#include "platform/pc_pmt_records.hpp"
#include "enhancements/arcade_models.hpp"
#include "enhancements/sky_glow.hpp"
#include "driving/pc_x87.hpp"
#include "system/dev_hooks.hpp"
#include <cstdlib>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace outrun::render {
namespace {
using namespace typed;
using namespace platform::pmt_records;
template<class T>T read(MeshSourceBytes bytes,std::uint64_t offset){
    if(offset>bytes.size||sizeof(T)>bytes.size-offset)throw std::out_of_range("Native material source record outside section");
    T value;std::memcpy(&value,bytes.data+offset,sizeof value);return value;
}
float number(std::uint32_t word){float value;std::memcpy(&value,&word,4u);return value;}

bool arcade_wheel_material(std::uint32_t resource,std::uint32_t object,const PmtMaterial& material){
    if(resource>11u||material.flags!=0x5400u||!(material.layer[1].flags&1u)||
       material.layer[2].texture!=~0u)return false;
    struct WheelTextures {
        std::uint32_t resource,first_object,rim,tread,detail;
    };
    // Wheel objects and opaque texture pairs in the matched Arcade and PC car banks.
    static constexpr WheelTextures wheels[]{
        {1u,22u,42u,40u,41u}, // F50
        {2u,10u,37u,38u,39u}, // Dino
        {3u,23u,44u,45u,46u}, // GTO
        {4u,21u,39u,37u,38u}, // Enzo
        {5u,23u,35u,36u,37u}, // Daytona
        {7u,23u,23u,26u,28u}, // Testarossa
        {7u,23u,24u,27u,3u},
        {9u,23u,35u,36u,37u}, // F40
        {10u,23u,42u,43u,44u}, // 512 BB
        {11u,10u,29u,30u,31u}, // 250 GTO
    };
    const auto primary=material.layer[0].texture,secondary=material.layer[1].texture;
    return std::any_of(std::begin(wheels),std::end(wheels),[&](const WheelTextures& wheel){
        return resource==wheel.resource&&object>=wheel.first_object&&object<wheel.first_object+4u&&
            ((primary==wheel.rim&&secondary==wheel.rim)||(primary==wheel.tread&&secondary==wheel.detail));
    });
}

void element(VertexLayout& layout,VertexSemantic semantic,unsigned index,unsigned stream,unsigned offset,
        unsigned components,VertexComponent component=VertexComponent::Float){
    if(layout.count>=layout.elements.size()||offset>65535u)throw std::length_error("Native material vertex layout capacity");
    layout.elements[layout.count++]={semantic,component,std::uint8_t(stream),std::uint8_t(index),std::uint8_t(components),std::uint16_t(offset)};
}
VertexLayout vertex_layout(std::uint32_t fvf,unsigned stride,unsigned kind,bool paired,bool table_pair){
    VertexLayout result;result.strides[0]=stride;
    if(kind==2u||kind==3u){
        element(result,VertexSemantic::Position,0,0,0,3);element(result,VertexSemantic::Normal,0,0,12,3);
        element(result,VertexSemantic::TexCoord,0,0,24,2);
        if(kind==2u){element(result,VertexSemantic::TexCoord,1,0,32u,2);element(result,VertexSemantic::Tangent,0,0,40u,3);}
        else{element(result,VertexSemantic::Tangent,0,0,32u,3);element(result,VertexSemantic::TexCoord,1,0,44u,2);}
    }else{
        if(fvf&0x6001u)throw std::invalid_argument("Invalid authored vertex format reserved bits");
        unsigned offset=0;
        const auto add=[&](VertexSemantic semantic,unsigned index,unsigned components,VertexComponent component=VertexComponent::Float){
            element(result,semantic,index,0,offset,components,component);offset+=component==VertexComponent::Float?components*4u:4u;
        };
        const auto position=fvf&0x400eu;
        if(position){
            add(position==4u?VertexSemantic::ScreenPosition:VertexSemantic::Position,0,(position==4u||position==0x4002u)?4u:3u);
            if((fvf&14u)>=6u){
                unsigned weights=1u+(((fvf&14u)-6u)>>1u);const bool indices=bool(fvf&0x9000u);if(indices)--weights;
                if(weights>4u)throw std::invalid_argument("Invalid authored vertex blend count");
                if(weights)add(VertexSemantic::BlendWeights,0,weights);
                if(indices)add(VertexSemantic::BlendIndices,0,4,(fvf&0x1000u)?VertexComponent::UnsignedByte4:VertexComponent::ColourBgra8);
            }
        }
        if(fvf&0x10u)add(VertexSemantic::Normal,0,3);
        if(fvf&0x20u)add(VertexSemantic::PointSize,0,1);
        if(fvf&0x40u)add(VertexSemantic::Colour,0,4,VertexComponent::ColourBgra8);
        if(fvf&0x80u)add(VertexSemantic::Colour,1,4,VertexComponent::ColourBgra8);
        const unsigned sets=(fvf>>8)&15u;if(sets>8u)throw std::invalid_argument("Invalid authored vertex UV count");
        constexpr unsigned components[4]{2,3,4,1};
        for(unsigned index=0;index<sets;++index)add(VertexSemantic::TexCoord,index,components[(fvf>>(16u+2u*index))&3u]);
        if(paired){
            result.strides[1]=stride;element(result,VertexSemantic::Position,1,1,0,3);element(result,VertexSemantic::Normal,1,1,12,3);
            offset=24u;if(fvf&0x40u){element(result,VertexSemantic::Colour,1,1,24,4,VertexComponent::ColourBgra8);offset=28u;}
            // The two original animation declarations have different UV indices.
            const unsigned paired_sets=sets<=4u?sets:0u;
            for(unsigned index=0;index<paired_sets;++index){element(result,VertexSemantic::TexCoord,(table_pair?paired_sets:4u)+index,1,offset,2);offset+=8u;}
        }
    }
    for(unsigned k=0;k<result.count;++k){const auto& e=result.elements[k];
        const auto bytes=e.component==VertexComponent::Float?e.components*4u:4u;
        if(e.offset>result.strides[e.stream]||bytes>result.strides[e.stream]-e.offset)
            throw std::invalid_argument("Native vertex element exceeds authored stream stride");
    }
    return result;
}
struct VertexInput {
    unsigned kind;
    AuthoredVertexFamily family;
    bool paired;
    VertexLayout layout;
};
VertexInput model_vertex_input(const PmtGroup& group,bool override_kind,unsigned requested_kind){
    unsigned kind=override_kind?requested_kind:group.unknown28==1u?2u:group.unknown28==3u?3u:1u;
    const bool paired=group.unknown28==2u;
    bool table_pair=false;
    if(kind==5u){
        kind=(group.unknown20&0x40u)?(paired?7u:(group.unknown20&0x200u)?6u:13u):(group.unknown20&0x200u)?5u:12u;
        table_pair=paired&&(group.unknown20&0x40u);
    }else if(kind==10u)kind=(group.unknown20&0x100u)?10u:11u;
    if(kind>255u)throw std::invalid_argument("Native material vertex function outside source library");
    const auto family=kind==1u?AuthoredVertexFamily::Linked:
        kind==2u||kind==3u?AuthoredVertexFamily::Fixed:AuthoredVertexFamily::Library;
    return {kind,family,paired,vertex_layout(group.unknown20,group.stride,family==AuthoredVertexFamily::Fixed?kind:0u,
        paired&&(family==AuthoredVertexFamily::Linked||table_pair),table_pair)};
}
PmtGroup model_group(const NativeMeshSource& source,const MeshSourceObject& object,unsigned group,
        std::optional<std::uint32_t> shader_group_type){
    const auto system=source.bytes({MeshSourceSection::System,0u,source.system_size()});
    const auto header=read<PmtObject>(system,object.source_offset);
    auto descriptor=read<PmtGroup>(system,std::uint64_t(header.groups)+std::uint64_t(group)*sizeof(PmtGroup));
    if(shader_group_type)descriptor.unknown28=*shader_group_type;
    return descriptor;
}
bool uv_present(const VertexLayout& layout,unsigned index){
    for(unsigned k=0;k<layout.count;++k)if(layout.elements[k].semantic==VertexSemantic::TexCoord&&layout.elements[k].semantic_index==index)return true;
    return false;
}
std::array<unsigned,2> layer_coordinates(const PmtLayer& layer,const VertexLayout& layout,bool paired){
    if(std::int32_t(layer.texture)<0)return {};
    const auto flags=layer.flags&0x3ffu;
    if(flags&0x8eu)return flags&0x80u?std::array<unsigned,2>{12u,2u}:flags&10u?std::array<unsigned,2>{11u,2u}:std::array<unsigned,2>{9u,1u};
    const auto selector=layer.flags>>28u;const unsigned index=selector>=1u&&selector<=3u?selector:0u;
    return {uv_present(layout,index)?(paired?5u:1u)+index:0u,0u};
}
unsigned vertex_configuration(const PmtGroup& group,const PmtMaterial& material,const VertexLayout& layout){
    const auto format=group.unknown20;const bool paired=group.unknown28==2u;
    const auto blend=format&0x400eu;unsigned result=paired?1u:blend==6u?2u:blend==8u?3u:blend==10u?4u:0u;
    if(format&0x40u)result|=paired?16u:8u;
    const auto flags=material.flags&255u;
    const auto layers=(material.unknown44[0]|material.layer[2].flags|material.layer[0].flags|material.layer[1].flags)&0x3ffu;
    bool lit=bool((flags&1u)||(layers&1u));if((layers&0x80u)&&(material.flags&0x18000000u)==0x18000000u)lit=false;
    if(flags&4u)result|=lit?0x60u:0x40u;else if(lit)result|=0x20u;
    for(unsigned k=0;k<3u;++k){const auto input=layer_coordinates(material.layer[k],layout,paired);result|=(((input[1]&3u)<<4)|(input[0]&15u))<<(9u+6u*k);}
    return result;
}
BlendFactor blend_factor(unsigned value){
    if(value>=1u&&value<=11u)return BlendFactor(value-1u);
    if(value==14u)return BlendFactor::Constant;if(value==15u)return BlendFactor::InverseConstant;
    throw std::invalid_argument("Unsupported authored material blend factor");
}
BlendOperation blend_operation(unsigned value){
    if(value>=1u&&value<=5u)return BlendOperation(value-1u);
    throw std::invalid_argument("Unsupported authored material blend operation");
}
Address address(unsigned value){
    if(value>=1u&&value<=4u)return Address(value-1u);
    if(value==5u)return Address::Mirror;
    throw std::invalid_argument("Unsupported authored texture address mode");
}
struct Stage {std::array<AuthoredLayerInstruction,4> code{};unsigned colours{1u},alphas{1u};bool scaled_specular_lighting{};};
void stage_mode(Stage& stage,unsigned index,unsigned mode,bool half){
    auto& out=stage.code[0];const unsigned q=index?12u:4u,e=index+8u,t=e<<24u;
    out.colour_arguments=0xc0u;
    const auto bridge=[&](unsigned operation){out.colour_operation=operation;out.colour_arguments=0xc00u;};
    stage.scaled_specular_lighting=mode==4u&&half;
    if(stage.scaled_specular_lighting)mode=5u;
    switch(mode){
    case 1:out.colour_operation=0;break;
    case 2:out.colour_operation=t|0x200000u;break;
    case 4:out.colour_operation=(q<<16)|t;break;
    case 5:out.colour_operation=(q<<16)|t;out.colour_arguments=0x100c0u;break;
    case 6:out.colour_operation=(q<<16)|t;out.colour_arguments=0x200c0u;break;
    case 7:bridge((q<<8)|t|0x200020u);break;
    case 8:out.colour_operation=(q<<8)|t|0x200020u;out.colour_arguments=0x8c00u;break;
    case 9:out.colour_operation=(q<<8)|t|0x200020u;out.colour_arguments=0x18c00u;break;
    case 10:bridge((q<<8)|t|0x20e020u);break;
    case 11:bridge(t|(q<<8)|e|0x200020u);break;
    case 12:bridge(t|(q<<8)|0x140034u);break;
    case 13:bridge(t|(q<<8)|(e<<16)|e|0x100030u);break;
    case 14:bridge(t|(q<<8)|0x110031u);break;
    case 15:bridge(t|(q<<8)|e|0x300030u);break;
    case 16:bridge((q<<16)|(q<<8)|t|q|0x100030u);break;
    case 17:out.colour_operation=t|((index>=3u?index+8u:index+9u)<<16);break;
    case 18:bridge(t|(q<<8)|e|0x200010u);break;
    case 19:bridge(t|(q<<16)|e|0x2010u);break;
    case 20:bridge((q<<16)|t|(e<<8)|0x30000020u);break;
    case 21:bridge((q<<16)|t|(e<<8)|0x20001020u);break;
    case 24:out.colour_operation=(q<<16)|t;out.colour_arguments=0x20c0u;break;
    case 25:bridge((e<<8)|q|0x1200000u);break;
    case 26:bridge((e<<16)|q|0x1002100u);break;
    default:if(index)stage.colours=0u;else out.colour_operation=(q<<24)|0x200000u;break;
    }
}
Stage layer_function(const PmtLayer& source,unsigned index,unsigned mode,bool half){
    Stage stage;const unsigned q=index?12u:4u,e=index+8u,t=e<<24u;
    auto& out=stage.code[0];out.alpha_arguments=0xc0u;
    const auto alpha3=[&]{out.alpha_operation=(q<<24)|0x10301010u;};
    const auto alpha4=[&]{out.alpha_operation=(q<<16)|t|0x10101010u;};
    if(source.texture==~0u){stage_mode(stage,index,3u,false);alpha3();return stage;}
    stage_mode(stage,index,mode,half);alpha4();
    const auto flags=source.flags&0x3ffu;
    if(flags&12u){stage_mode(stage,index,13u,false);alpha3();}
    if(flags&0x80u){
        stage.colours=0u;
        const auto add=[&](unsigned operation,unsigned arguments){auto& i=stage.code[stage.colours++];i.colour_operation=operation;i.colour_arguments=arguments;};
        add(e|0x15203510u,0xd00u);add((q<<8)|t|0xd0020u,0xc00u);
        if(index){add(0x5080000u,0x50u);add(0x5380000u,0x20050u);out.alpha_operation=0x14301010u;}
        else{add(0u,0x50u);alpha3();}
    }
    if(flags&2u){stage.colours=1u;out.colour_operation=(((q<<16)|q|0x2010u)<<8)|e;out.colour_arguments=0xc00u;out.alpha_operation=t|0x10301010u;}
    if(flags&1u){stage.colours=1u;out.colour_operation=t|0x50000u;out.colour_arguments=0x50u;alpha4();}
    return stage;
}
void append_function(AuthoredLayerFunction& out,const AuthoredLayerInstruction* code,unsigned colours,unsigned alphas,unsigned layer){
    const unsigned count=std::max(colours,alphas);
    if(count>out.instructions.size()-out.count)throw std::length_error("Authored material exceeds nine combiner operations");
    for(unsigned k=0;k<count;++k){auto& target=out.instructions[out.count++];target.constant_layer=std::uint8_t(layer);
        if(k<colours){target.colour_operation=code[k].colour_operation;target.colour_arguments=code[k].colour_arguments;}
        else{target.colour_operation=0xc200000u;target.colour_arguments=0xc0u;}
        if(k<alphas){target.alpha_operation=code[k].alpha_operation;target.alpha_arguments=code[k].alpha_arguments;}
        else{target.alpha_operation=0x1c301010u;target.alpha_arguments=0xc0u;}
    }
}
}
typed::VertexLayout native_model_vertex_layout(const NativeMeshSource& source,std::uint32_t object_index,
        std::uint32_t group,bool override_kind,std::uint32_t kind,
        std::optional<std::uint32_t> shader_group_type){
    const auto& object=source.objects().at(object_index);
    if(group>=object.groups.size())throw std::out_of_range("Native vertex group outside object");
    return model_vertex_input(model_group(source,object,group,shader_group_type),override_kind,kind).layout;
}
bool native_model_material(const NativeMeshSource& source,std::uint32_t object_index,std::uint32_t group_index,
        std::uint32_t material_index,View<NativeMaterialTexture> textures,const NativeMaterialPolicy& policy,
        MaterialDesc& output,std::string& error)noexcept{
    try{
        if(object_index>=source.objects().size())throw std::out_of_range("Native material object outside source");
        const auto& object=source.objects()[object_index];
        if(group_index>=object.groups.size()||material_index>=object.material_count)throw std::out_of_range("Native material group or material outside object");
        const auto group=model_group(source,object,group_index,policy.shader_group_type);
        const auto material=read<PmtMaterial>(source.material(object_index,material_index,policy.pc_car_lighting),0u);
        if(material.colour_index>=object.colour_count)throw std::out_of_range("Native material colour outside object");
        const auto colours=read<std::array<float,18>>(source.bytes(object.colours),std::uint64_t(material.colour_index)*72u);
        MaterialDesc result;result.raster=policy.raster;
        std::copy_n(colours.begin(),4u,result.colours.diffuse.begin());std::copy_n(colours.begin()+4u,4u,result.colours.ambient.begin());
        std::copy_n(colours.begin()+8u,4u,result.colours.specular.begin());std::copy_n(colours.begin()+12u,4u,result.colours.emissive.begin());
        result.colours.power=colours[16];result.colours.exposure_alpha=colours[17];
        auto& vertex=result.model_function.vertex;
        const auto input=model_vertex_input(group,policy.override_vertex_kind,policy.vertex_kind);
        const bool paired=input.paired;
        vertex.family=input.family;
        vertex.function=std::uint8_t(input.kind);
        const bool arcade_object=object.source_tag==enhancements::ArcadeObjectLightingTag;
        const bool arcade_material=material.unknown44[3]==enhancements::ArcadeMaterialLightingTag;
        // Use the PC specular orientation for these matched wheel materials.
        // The reversed arcade normal can light shaded tire faces.
        const bool wheel=arcade_object&&vertex.family==AuthoredVertexFamily::Linked&&input.kind==1u&&
            arcade_wheel_material(policy.resource,object_index,material);
        vertex.arcade_lighting=!wheel&&(arcade_object||
            (vertex.family==AuthoredVertexFamily::Linked&&arcade_material));
        vertex.double_side_fix=policy.double_side_fix;
        result.layout=input.layout;
        if(vertex.family==AuthoredVertexFamily::Linked){vertex.configuration=vertex_configuration(group,material,result.layout);
            if(vertex.arcade_lighting&&((material.flags>>19)&15u)==0u)vertex.configuration|=0x80000000u;}
        auto& variant=result.variant;
        variant.arcade_lighting=(arcade_object||arcade_material)&&!wheel;
        variant.restore_light_range=((arcade_object||arcade_material)&&policy.arcade_light_range)||policy.xbox_lighting;
        variant.morph=paired;const auto deformation=vertex.configuration&7u;variant.palette=deformation>=2u&&deformation<=4u;
        variant.vertex_colours=bool(group.unknown20&0x40u);
        variant.fog=!(material.flags&16u)&&!(policy.reflection_sky&&variant.arcade_lighting);
        variant.lighting=(vertex.configuration&0x20u)?Lighting::DiffuseSpecular:Lighting::None;
        result.program=variant.lighting==Lighting::None?ProgramKind::StaticUnlit:ProgramKind::StaticLit;
        result.raster.cull=material.flags&2u?Cull::None:Cull::Clockwise;
        result.raster.source_blend=blend_factor(policy.tables.blend_factors[(material.flags>>8u)&15u]);
        result.raster.destination_blend=blend_factor(policy.tables.blend_factors[(material.flags>>12u)&15u]);
        result.raster.blend_operation=blend_operation(policy.tables.blend_operations[(material.flags>>16u)&7u]);
        if(policy.near_view==NativeNearView::Glass)result.raster.depth_write=false;
        if(policy.near_view==NativeNearView::Body&&!result.raster.blend){
            variant.near_fade_replaces_alpha=true;
            result.raster.blend=true;
            result.raster.source_blend=BlendFactor::One;
            result.raster.destination_blend=BlendFactor::InverseSourceAlpha;
        }
        if(material.flags&8u)result.raster.depth_bias=driving::x87_float(-(driving::X87Render(std::int32_t((material.flags>>23u)&15u))*policy.tables.depth_bias_unit));
        result.reflection_colour=policy.reflection_colour;
        auto& pixel=result.model_function.pixel;pixel.fixed_function=std::uint8_t((material.flags>>19u)&15u);
        if(pixel.fixed_function>=12u)throw std::invalid_argument("Native material fixed pixel function outside source library");
        pixel.extended_precision=policy.extended_precision;pixel.glow=policy.glow;
        pixel.restore_light_range=variant.restore_light_range;pixel.arcade_lighting=variant.arcade_lighting;
        const auto texture_at=[&](unsigned index){
            if(index>=textures.size||!textures.data||!textures.data[index].texture.valid())throw std::out_of_range("Native material texture is unresolved");
            return textures.data[index].texture;
        };
        result.textures[3]=policy.fourth_texture;result.samplers[3]=policy.fourth_sampler;
        if(policy.fourth_texture.valid())pixel.texture_mask|=8u;
        for(unsigned index=0;index<3u;++index){auto layer=material.layer[index];auto& descriptor=result.layers[index];
            if(policy.resource==0x10u&&index==0u&&layer.texture==61u&&material.flags==0x5400u)layer.flags=(layer.flags&~0xe000u)|0x6000u;
            const auto coords=layer_coordinates(layer,result.layout,paired);
            descriptor.coordinates=coords[0]==9u?Coordinates::Normal:coords[0]==11u?Coordinates::Reflection:coords[0]==12u?Coordinates::EyeNormal:Coordinates::Authored;
            descriptor.uv_set=std::uint8_t((layer.flags>>28u)>=1u&&(layer.flags>>28u)<=3u?layer.flags>>28u:0u);
            descriptor.bump={number(layer.bump_matrix),0.f,0.f,number(layer.bump_matrix)};
            if(layer.texture!=~0u){result.textures[index]=texture_at(layer.texture);pixel.texture_mask|=std::uint8_t(1u<<index);
                auto& sampler=result.samplers[index];sampler.u=address((layer.flags>>10u)&7u);sampler.v=address((layer.flags>>13u)&7u);
                sampler.lod_bias=number(layer.lod_bias);
                const unsigned filter=(layer.flags>>16u)&7u;const bool water=index==0u&&pixel.fixed_function==5u&&object.source_tag==enhancements::ArcadeObjectLightingTag;
                const unsigned aniso=water?1u:policy.anisotropy;
                sampler.minimum=filter==1u?Filter::Point:Filter::Linear;sampler.magnification=sampler.minimum;
                if(aniso>1u&&filter>=2u)sampler.anisotropy=std::uint8_t(aniso);
                else if(filter>=3u&&(policy.anisotropic_min||policy.anisotropic_mag))sampler.anisotropy=std::max<std::uint8_t>(1u,policy.anisotropy);
                unsigned mip=(layer.flags>>19u)&3u;if(mip>2u)mip=1u;if(aniso>1u&&mip==1u)mip=2u;sampler.mip=MipFilter(mip);
                // A retail NaN bias requests the base mip. Smaller mips can
                // erase cutouts such as distant signs, foliage and railings.
                if(std::isnan(sampler.lod_bias)){
                    sampler.lod_bias=0.f;
                    sampler.mip=MipFilter::None;
                }
            }
            if(!pixel.fixed_function){const auto stage=layer_function(layer,index,policy.tables.layer_modes[(layer.flags>>21u)&31u],index==0u&&variant.restore_light_range&&input.kind==1u);
                if(index==0u)variant.scaled_specular_lighting=stage.scaled_specular_lighting;
                append_function(pixel,stage.code.data(),stage.colours,stage.alphas,index);}
        }
        if(pixel.fixed_function==4u){if(!policy.normal_cube.valid())throw std::invalid_argument("Native normal cube is unresolved");
            result.textures[2]=result.textures[3]=policy.normal_cube;pixel.texture_mask|=12u;
            for(unsigned index=2;index<4u;++index)result.samplers[index].u=result.samplers[index].v=Address::ClampEdge;
        }else if(pixel.fixed_function==5u){result.textures[3]=texture_at(material.environment_texture);pixel.texture_mask|=8u;
            auto& sampler=result.samplers[3];sampler.u=sampler.v=Address::ClampEdge;sampler.minimum=sampler.magnification=Filter::Linear;
            if(!OR2_ENV_ON("OR2_TYPED_WATER_CUBE_REFERENCE")){
                // The water reflection uses the authored base face. The DDS
                // upload can synthesize smaller levels by copying a corner.
                sampler.mip=MipFilter::None;
                sampler.lod_bias=0.f;
                sampler.anisotropy=1u;
                if(object.source_tag==enhancements::ArcadeObjectLightingTag)sampler.minimum=Filter::Point;
            }
        }
        if(!pixel.fixed_function){for(unsigned index=0;index<2u;++index){
            if(index==1u&&!policy.glow&&(material.layer[0].flags&0x100u))continue;
            const auto& tail=policy.tail[index];if(tail.colour_count>9u||tail.alpha_count>9u)throw std::out_of_range("Native material tail outside source capacity");
            if(pixel.count+policy.omitted_combiner_slots+std::max(tail.colour_count,tail.alpha_count)>pixel.instructions.size())
                throw std::length_error("Native material plus omitted identity operations exceeds the retail combiner capacity");
            append_function(pixel,tail.instructions.data(),tail.colour_count,tail.alpha_count,3u+index);
        }}
        if(policy.combiner_alpha_test&&pixel.fixed_function){
            // Fixed shaders use alpha for coverage or blending. Opaque passes
            // reserve the target's alpha for exposure from the layered shaders.
            result.raster.colour_write&=7u;
        }else if(policy.combiner_alpha_test){
            // The opaque layered program selects a coverage threshold even
            // when its output alpha stores bloom exposure instead of opacity.
            result.raster.alpha_reference=0x80u;
            if(policy.glow){
                const bool writes_exposure=std::any_of(pixel.instructions.begin(),pixel.instructions.begin()+pixel.count,
                    [](const AuthoredLayerInstruction& i){return enhancements::sky_glow_exposure_op(i.alpha_operation,i.alpha_arguments);});
                result.raster.alpha_reference_source=writes_exposure?AlphaReferenceSource::GlowExposure:AlphaReferenceSource::GlowCoverage;
            }
        }
        for(unsigned k=0;k<result.layout.count;++k){const auto& e=result.layout.elements[k];if(e.semantic==VertexSemantic::TexCoord&&e.stream==0u)result.uv_count=std::uint8_t(std::max<unsigned>(result.uv_count,e.semantic_index+1u));}
        if(!policy.glow&&(material.layer[0].flags&0x100u))result.raster.colour_write&=7u;
        if(policy.course_geometry_fixes&&policy.resource==15u&&object_index==2u&&material_index==55u&&object.source_tag==enhancements::ArcadeObjectLightingTag)
            result.raster.depth_bias+=policy.facade_depth_bias;
        output=std::move(result);error.clear();return true;
    }catch(const std::exception& failure){try{error=failure.what();}catch(...){}return false;}
    catch(...){try{error="Native material source compilation failed";}catch(...){}return false;}
}
}
