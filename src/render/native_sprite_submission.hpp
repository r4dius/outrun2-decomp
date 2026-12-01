#pragma once
#include "render/typed_renderer.hpp"

namespace outrun::render {
// Collect authored sprite order into one native submission. No device state is
// touched during traversal; the backend receives the complete immutable batch.
class NativeSpriteSubmission final {
    std::shared_ptr<typed::SpriteSubmission> batch_;
    void append(typed::MaterialHandle,const typed::TextureBindings&,
        const std::array<NativeSpriteVertex,4>&,unsigned uv_count);
public:
    explicit NativeSpriteSubmission(typed::Family family=typed::Family::Hud);
    void reserve_quads(std::size_t count);
    void quad(typed::MaterialHandle,const typed::TextureBindings&,const NativeSpriteQuadInput&);
    void mask(typed::MaterialHandle,const typed::TextureBindings&,const std::array<NativeSpriteQuadInput,4>&,unsigned count);
    std::shared_ptr<const typed::SpriteSubmission> close();
    typed::SubmitResult submit(typed::Frame&);
};
}
