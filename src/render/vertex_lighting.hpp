#pragma once
#include "render/typed_renderer.hpp"
#include <cmath>

namespace outrun::render {
enum class VertexColourSource : std::uint8_t { Material, Diffuse, Specular };

struct VertexLightingOptions {
    typed::Vector ambient{};
    VertexColourSource diffuse{},specular{},ambient_source{},emissive{};
    bool normalize_normals{},local_viewer{},enable_specular{};
};

struct VertexLighting {
    typed::MaterialColours material;
    std::array<typed::Light,8> lights{};

    void shade(const typed::Matrix& view,const typed::Matrix& world_view,const VertexLightingOptions& options,
               const float position[3],const float normal[3],const float* vertex_diffuse,
               const float* vertex_specular,float diffuse_out[4],float specular_out[4]) const{
        float p[3],n[3];
        for(unsigned j=0;j<3;++j){
            p[j]=position[0]*world_view[j]+position[1]*world_view[4+j]+position[2]*world_view[8+j]+world_view[12+j];
            n[j]=normal[0]*world_view[j]+normal[1]*world_view[4+j]+normal[2]*world_view[8+j];
        }
        if(options.normalize_normals){
            const float length=std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
            if(length>0.f)for(auto& value:n)value/=length;
        }
        auto source=[&](VertexColourSource input,const typed::Vector& fallback){
            if(input==VertexColourSource::Diffuse&&vertex_diffuse)
                return typed::Vector{vertex_diffuse[0],vertex_diffuse[1],vertex_diffuse[2],vertex_diffuse[3]};
            if(input==VertexColourSource::Specular&&vertex_specular)
                return typed::Vector{vertex_specular[0],vertex_specular[1],vertex_specular[2],vertex_specular[3]};
            return fallback;
        };
        const auto md=source(options.diffuse,material.diffuse),ms=source(options.specular,material.specular);
        const auto ma=source(options.ambient_source,material.ambient),me=source(options.emissive,material.emissive);
        float dr=me[0]+ma[0]*options.ambient[0],dg=me[1]+ma[1]*options.ambient[1],db=me[2]+ma[2]*options.ambient[2];
        float sr=0.f,sg=0.f,sb=0.f;
        for(const auto& light:lights){
            if(!light.enabled)continue;
            float direction[3],attenuation=1.f,spot=1.f;
            const auto view_direction=[&](float out[3]){
                for(unsigned j=0;j<3;++j)
                    out[j]=light.direction[0]*view[j]+light.direction[1]*view[4+j]+light.direction[2]*view[8+j];
            };
            if(light.kind==typed::LightKind::Directional){
                float d[3];view_direction(d);
                const float length=std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);
                for(unsigned j=0;j<3;++j)direction[j]=length>0.f?-d[j]/length:0.f;
            }else{
                float lp[3];
                for(unsigned j=0;j<3;++j)
                    lp[j]=light.position[0]*view[j]+light.position[1]*view[4+j]+light.position[2]*view[8+j]+view[12+j];
                const float d[3]{lp[0]-p[0],lp[1]-p[1],lp[2]-p[2]};
                const float distance=std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);
                if(distance>light.range)continue;
                for(unsigned j=0;j<3;++j)direction[j]=distance>0.f?d[j]/distance:0.f;
                const auto& a=light.attenuation;
                const float denominator=a[0]+a[1]*distance+a[2]*distance*distance;
                attenuation=denominator>0.f?1.f/denominator:1.f;
                if(light.kind==typed::LightKind::Spot){
                    float sd[3];view_direction(sd);
                    const float length=std::sqrt(sd[0]*sd[0]+sd[1]*sd[1]+sd[2]*sd[2]);
                    const float rho=length>0.f?-(sd[0]*direction[0]+sd[1]*direction[1]+sd[2]*direction[2])/length:0.f;
                    const float ct=std::cos(light.theta*0.5f),cp=std::cos(light.phi*0.5f);
                    if(rho<=cp)spot=0.f;
                    else if(rho<ct)spot=std::pow((rho-cp)/(ct-cp),light.falloff);
                }
            }
            const float k=attenuation*spot;
            dr+=ma[0]*light.ambient[0]*k;dg+=ma[1]*light.ambient[1]*k;db+=ma[2]*light.ambient[2]*k;
            const float ndl=n[0]*direction[0]+n[1]*direction[1]+n[2]*direction[2];
            if(ndl>0.f){
                dr+=md[0]*light.diffuse[0]*ndl*k;dg+=md[1]*light.diffuse[1]*ndl*k;db+=md[2]*light.diffuse[2]*ndl*k;
            }
            if(options.enable_specular&&ndl>0.f){
                float v[3]{0.f,0.f,-1.f};
                if(options.local_viewer){
                    const float length=std::sqrt(p[0]*p[0]+p[1]*p[1]+p[2]*p[2]);
                    if(length>0.f)for(unsigned j=0;j<3;++j)v[j]=-p[j]/length;
                }
                const float h[3]{direction[0]+v[0],direction[1]+v[1],direction[2]+v[2]};
                const float length=std::sqrt(h[0]*h[0]+h[1]*h[1]+h[2]*h[2]);
                if(length>0.f){
                    const float ndh=(n[0]*h[0]+n[1]*h[1]+n[2]*h[2])/length;
                    if(ndh>0.f){
                        const float s=std::pow(ndh,material.power)*k;
                        sr+=ms[0]*light.specular[0]*s;sg+=ms[1]*light.specular[1]*s;sb+=ms[2]*light.specular[2]*s;
                    }
                }
            }
        }
        auto clamp=[](float value){return value<0.f?0.f:value>1.f?1.f:value;};
        diffuse_out[0]=clamp(dr);diffuse_out[1]=clamp(dg);diffuse_out[2]=clamp(db);diffuse_out[3]=clamp(md[3]);
        specular_out[0]=clamp(sr);specular_out[1]=clamp(sg);specular_out[2]=clamp(sb);
        specular_out[3]=vertex_specular?vertex_specular[3]:1.f;
    }
};
}
