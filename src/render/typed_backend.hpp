#pragma once
// Where the common producers find the platform's typed renderer (render/typed_renderer.hpp). Each platform renderer
// publishes its Resources and Frame once they are ready and withdraws them before destroying them; null means the
// platform has no typed backend (yet). Producers must treat a null backend as "not available", never as a reason to
// replay the work through another renderer silently: the decision and its report belong to the producer.
#include "render/typed_renderer.hpp"
#include "render/native_texture_tokens.hpp"
#include <atomic>

namespace outrun::render::typed {
struct ImportedTexture {
    TextureHandle handle;
    std::uint32_t width{},height{},faces{};
    std::uint32_t levels{};
};
// A compatibility render target (a texture, a cube for the car reflection, and a depth surface) as a typed target:
// both images stay the device's, leased while the typed target exists.
struct ImportedTarget {
    TargetHandle handle;
    std::uint32_t width{},height{},faces{};
};
struct ReflectionAliases {
    std::uint32_t cube{},depth{};
    explicit operator bool()const noexcept{return cube&&depth;}
};

struct Backend {
    std::atomic<Resources*> resources{nullptr};
    std::atomic<Frame*> frame{nullptr};
    // Which platform published it (for reports): "switch", "vulkan", ...
    std::atomic<const char*> name{nullptr};
    NativeTextureTokens texture_tokens;
    struct Withdrawal {
        void* owner{};
        void (*retire)(void*) noexcept{};
    } withdrawal;
    // Compatibility import for runtime PMT substitutions during the
    // migration. The backend returns a retained alias of its GPU image.
    struct TextureImport {
        void* owner{};
        ImportedTexture (*retain)(void*,std::uint32_t){};
    } texture_import;
    // The same for a render target: a device texture's colour (every face) and a depth surface (0: none).
    struct TargetImport {
        void* owner{};
        ImportedTarget (*retain)(void*,std::uint32_t colour_texture,std::uint32_t depth_surface){};
    } target_import;
    // Temporary aliases for compatibility draws that share a native reflection
    // target. Both returned handles own references to the actual allocations.
    struct ReflectionExport {
        void* owner{};
        ReflectionAliases (*retain)(void*,TargetHandle){};
    } reflection_export;
};
inline Backend& backend(){static Backend b;return b;}
// Obtain a sampled view owned by the caller. Archive-backed native tokens
// can resolve on first use without consulting the compatibility device.
inline ImportedTexture retain_game_texture(std::uint32_t token){
    auto& b=backend();
    if(NativeTextureTokens::contains(token)){
        const auto view=b.texture_tokens.retain_view(token);
        return view?ImportedTexture{view->handle,view->width,view->height,view->faces,view->levels}:ImportedTexture{};
    }
    return b.texture_import.retain?b.texture_import.retain(b.texture_import.owner,token):ImportedTexture{};
}
inline void publish_backend(Resources* resources,Frame* frame,const char* name,Backend::TextureImport import={},
                            Backend::TargetImport target_import={},Backend::ReflectionExport reflection_export={}){
    auto& b=backend();b.name.store(name,std::memory_order_relaxed);
    b.texture_import=import;b.target_import=target_import;b.reflection_export=reflection_export;
    b.resources.store(resources,std::memory_order_release);b.frame.store(frame,std::memory_order_release);
}
// Registration and withdrawal run on the renderer owner thread. The scene
// releases its publications while the retiring device still owns Resources.
inline bool register_backend_withdrawal(Resources& resources,void* owner,void (*retire)(void*) noexcept){
    auto& b=backend();
    if(b.resources.load(std::memory_order_acquire)!=&resources||
        (b.withdrawal.owner&&b.withdrawal.owner!=owner))return false;
    b.withdrawal={owner,retire};
    return true;
}
inline void unregister_backend_withdrawal(void* owner){
    auto& b=backend();
    if(b.withdrawal.owner==owner)b.withdrawal={};
}
inline void withdraw_backend(){
    auto& b=backend();
    b.frame.store(nullptr,std::memory_order_release);
    const auto withdrawal=b.withdrawal;
    b.withdrawal={};
    b.texture_import={};b.target_import={};b.reflection_export={};
    if(withdrawal.retire)withdrawal.retire(withdrawal.owner);
    b.texture_tokens.retire();
    b.resources.store(nullptr,std::memory_order_release);
}
}
