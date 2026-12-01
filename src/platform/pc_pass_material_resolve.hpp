#pragma once
// Pre-emission resolution only. The accepted endpoint consumes prepared records
// and never repeats these owner/slot/row searches for each GPU draw.
#include "platform/pc_native_pass.hpp"
#include "platform/pc_pass_material_evaluate.hpp"

namespace outrun::platform {
struct PcPassMaterialOwnerView {
    const PcNativeScenePublication* publication{};
    const PcPassProgramRef* prepared_of{};
    std::size_t prepared_count{};
};
inline bool pc_pass_resolve_draw_material(const PcNativePassJournal& journal,const native_pass_api::Item& item,
        const PcPassMaterialOwnerView& view,unsigned source_material,
        const native_course_api::SceneMaterial*& material,PcPassResolvedMaterial& resolved)noexcept{
    using namespace native_pass_api;using A=native_pass_detail::Access;
    material=nullptr;resolved={};const auto& owners=A::owners(journal);const auto& rows=A::colours(journal);const auto& bindings=A::bindings(journal);
    if(item.owner>=owners.size()||!view.publication||owners[item.owner].publication.get()!=view.publication)return false;
    const auto& owner=*view.publication;const auto& instance=item.instance;
    if(instance.object>=owner.material_of.size()||source_material>=owner.material_of[instance.object].size())return false;
    const auto index=owner.material_of[instance.object][source_material];
    if(index>=owner.materials.size()||index>=view.prepared_count||!view.prepared_of||!view.prepared_of[index].valid())return false;
    const auto& m=owner.materials[index];
    if(m.object!=instance.object||m.material!=source_material||m.pass!=A::begin(journal).raster.pass||
            !same_owner(view.prepared_of[index].owner,owner.registration.owner))return false;
    if(std::uint64_t(item.texture_bindings.first)+item.texture_bindings.count>bindings.size()||
            std::uint64_t(item.colour_rows.first)+item.colour_rows.count>rows.size())return false;
    const auto texture=[&](OwnerIndex selected,unsigned slot,unsigned& handle){
        if(selected>=owners.size()||!owners[selected].publication||slot>=owners[selected].publication->textures.size())return false;
        for(unsigned k=0;k<item.texture_bindings.count;++k){const auto& b=bindings[item.texture_bindings.first+k];
            if(b.owner==selected&&b.slot==slot){handle=b.handle;return true;}}
        return false; // Stable material epoch does not certify stale table bindings.
    };
    for(unsigned s=0;s<3u;++s){const auto slot=m.layers[s].texture_slot;
        if(slot==None){resolved.source_key[s]=None;continue;}
        resolved.source_key[s]=slot|instance.texture_key_prefix;OwnerIndex selected=item.owner;unsigned selected_slot=slot;
        for(unsigned k=0;k<instance.override_count;++k){const auto& over=instance.overrides[k];
            if(over.material!=source_material||over.stage!=s)continue;
            resolved.source_key[s]=over.source_key;selected_slot=over.texture.slot;
            if(selected_slot==None)continue;
            selected=None;for(unsigned j=0;j<owners.size();++j)
                if(same_owner(owners[j].publication->registration.owner,over.texture.owner)){selected=j;break;}
        }
        if(selected_slot==None)resolved.texture[s]=0u;
        else if(!texture(selected,selected_slot,resolved.texture[s]))return false;
    }
    if(((m.source_flags>>19)&15u)==5u){
        if(item.reflection_override_present)resolved.environment_texture=item.reflection_cube_texture;
        else if(!texture(item.owner,m.environment_texture_slot,resolved.environment_texture))return false;
    }
    resolved.fixed_prepared_program=view.prepared_of[index];
    for(unsigned k=0;k<item.colour_rows.count;++k){const auto& row=rows[item.colour_rows.first+k];
        if(row.owner==item.owner&&row.object==instance.object&&row.colour_index==m.colour_index){
            resolved.effective_colour_words=row.effective_source_words.data();break;}}
    material=&m;return true;
}
}
