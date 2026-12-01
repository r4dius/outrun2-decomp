#pragma once
// Cold immutable control flow only. Dynamic bindings/rows remain closed-item
// values; material history/program/raster transitions remain ordered per DIP.
#include "platform/pc_native_course.hpp"
#include "platform/pc_native_submission.hpp"
#include <array>
#include <vector>

namespace outrun::platform {
struct PcNativePassMeshPassSkeleton {
    native_course_api::Refusal status{native_course_api::Refusal::UnsupportedProgram};
    // Each compiled material appears once. SceneMaterial contains its source ID.
    std::vector<std::uint32_t> materials;
    // Index is source draw ordinal. Low bit is source GPU emission eligibility;
    // remaining bits select materials[]. No geometry/range pointers duplicated.
    std::vector<std::uint32_t> draw_codes;
};
using PcNativePassSkeletons=std::vector<std::vector<std::array<PcNativePassMeshPassSkeleton,2>>>;
inline native_course_api::Refusal pc_native_pass_build_skeletons(const PcNativeCourseBank& bank,
        const std::vector<native_course_api::SceneMaterial>& materials,PcNativePassSkeletons& output){
    using R=native_course_api::Refusal;constexpr auto None=~std::uint32_t{0};
    output.clear();output.resize(bank.objects.size());
    for(unsigned o=0;o<bank.objects.size();++o)output[o].resize(bank.objects[o].meshes.size());
    if(materials.empty())return R::None; // Texture/role owner: no geometry admission.
    const auto pass=materials.front().pass;if(pass>1u)return R::UnsupportedProgram;
    std::vector<std::vector<std::uint32_t>> compiled_of(bank.objects.size());
    for(unsigned o=0;o<bank.objects.size();++o)compiled_of[o].assign(bank.objects[o].materials.size(),None);
    for(unsigned k=0;k<materials.size();++k){const auto& m=materials[k];
        if(m.pass!=pass||m.object>=compiled_of.size()||m.material>=compiled_of[m.object].size()||
           compiled_of[m.object][m.material]!=None)return R::UnsupportedProgram;
        compiled_of[m.object][m.material]=k;
    }
    for(unsigned o=0;o<bank.objects.size();++o){const auto& object=bank.objects[o];
        for(unsigned mi=0;mi<object.meshes.size();++mi){const auto& mesh=object.meshes[mi];auto& skel=output[o][mi][pass];
            if(!mesh.valid)continue;
            R failure=R::None;std::uint64_t expected=0u;
            for(const auto& primitive:mesh.primitives){
                if(!primitive.frames||primitive.frames>primitive.vertex_buffers.size()||!primitive.stride||
                   primitive.first_draw[pass]!=expected||
                   std::uint64_t(primitive.first_draw[pass])+primitive.draw_count[pass]>mesh.draws[pass].size()){
                    failure=R::UnsupportedResources;break;}
                expected+=primitive.draw_count[pass];
                for(unsigned k=0;k<primitive.draw_count[pass];++k){const auto& draw=mesh.draws[pass][primitive.first_draw[pass]+k];
                    // Worker stream selection comes from the primitive, while
                    // backend cold bounds use these captured draw fields.
                    if(draw.frames!=primitive.frames||draw.stride!=primitive.stride||draw.vertex_buffers!=primitive.vertex_buffers){
                        failure=R::UnsupportedResources;break;}
                }
                if(failure!=R::None)break;
            }
            if(failure==R::None&&expected!=mesh.draws[pass].size())failure=R::UnsupportedResources;
            std::vector<std::uint32_t> unique_of(object.materials.size(),None);
            if(failure==R::None){skel.draw_codes.reserve(mesh.draws[pass].size());
                for(const auto& draw:mesh.draws[pass]){
                    if(draw.material>=compiled_of[o].size()||compiled_of[o][draw.material]==None){failure=R::UnsupportedProgram;break;}
                    const auto compiled=compiled_of[o][draw.material];const auto& source=object.materials[draw.material];
                    if(!source.declaration_known){failure=R::UnsupportedResources;break;}
                    auto& slot=unique_of[draw.material];
                    if(slot==None){if(skel.materials.size()>=(std::uint32_t{1}<<31)){failure=R::Capacity;break;}
                        slot=std::uint32_t(skel.materials.size());skel.materials.push_back(compiled);}
                    const bool emits=draw.stride==source.declaration_bytes&&
                        !(draw.stride==36u&&source.material_program.material.unknown44[3]==enhancements::PcHiddenFoliageTag);
                    skel.draw_codes.push_back((slot<<1)|unsigned(emits));
                }
            }
            skel.status=failure;
            if(failure!=R::None){skel.materials.clear();skel.draw_codes.clear();}
        }
    }
    return R::None;
}
}
