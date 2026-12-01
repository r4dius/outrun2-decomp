#include "render/native_sprite_submission.hpp"
#include <limits>
#include <stdexcept>
#include <algorithm>
#include <utility>

namespace outrun::render {
NativeSpriteSubmission::NativeSpriteSubmission(typed::Family family):batch_(std::make_shared<typed::SpriteSubmission>()){
    batch_->family=family;
}
void NativeSpriteSubmission::reserve_quads(std::size_t count){
    if(!batch_)throw std::logic_error("Native sprite submission is closed");
    if(count>std::numeric_limits<std::uint32_t>::max()/4u)throw std::length_error("Native sprite submission is too large");
    batch_->vertices.reserve(count*4u);batch_->draws.reserve(count);
}
void NativeSpriteSubmission::append(typed::MaterialHandle material,const typed::TextureBindings& bindings,
        const std::array<NativeSpriteVertex,4>& vertices,unsigned uv_count){
    if(!batch_)throw std::logic_error("Native sprite submission is closed");
    if(!material.valid())throw std::invalid_argument("Native sprite material is invalid");
    if(batch_->vertices.size()>std::numeric_limits<std::uint32_t>::max()-4u)throw std::length_error("Native sprite submission is too large");
    const auto first=std::uint32_t(batch_->vertices.size());
    // Fallible growth precedes either content write. A refused append leaves
    // every previously collected draw intact; no GPU command was submitted.
    const auto grow=[](auto& values,std::size_t required,std::size_t maximum){
        if(values.capacity()<required){const auto capacity=values.capacity();
            values.reserve(std::max(required,capacity>maximum/2u?maximum:std::max(std::size_t(16u),capacity*2u)));}
    };
    grow(batch_->vertices,batch_->vertices.size()+4u,std::numeric_limits<std::uint32_t>::max());
    grow(batch_->draws,batch_->draws.size()+1u,std::numeric_limits<std::uint32_t>::max()/4u);
    batch_->vertices.insert(batch_->vertices.end(),vertices.begin(),vertices.end());
    batch_->draws.push_back({material,bindings,typed::Topology::TriangleStrip,first,4u,std::uint8_t(uv_count)});
}
void NativeSpriteSubmission::quad(typed::MaterialHandle material,const typed::TextureBindings& bindings,const NativeSpriteQuadInput& source){
    append(material,bindings,native_sprite_quad_geometry(source),1u);
}
void NativeSpriteSubmission::mask(typed::MaterialHandle material,const typed::TextureBindings& bindings,
        const std::array<NativeSpriteQuadInput,4>& source,unsigned count){
    append(material,bindings,native_masked_sprite_quad_geometry(source,count),count);
}
std::shared_ptr<const typed::SpriteSubmission> NativeSpriteSubmission::close(){
    if(!batch_)throw std::logic_error("Native sprite submission is already closed");
    return std::move(batch_);
}
typed::SubmitResult NativeSpriteSubmission::submit(typed::Frame& frame){return frame.submit_sprites(close());}
}
