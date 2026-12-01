#pragma once
#include "render/typed_renderer.hpp"
#include <functional>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <utility>

namespace outrun::render::typed {
struct SampledTexture {
    TextureHandle handle;
    std::uint32_t width{},height{},levels{},faces{1u};
    bool normalized_samples{};
};

// The game stores texture identifiers in 32-bit records. This reserved range
// names native sampled views and never enters a backend's legacy object table.
class NativeTextureTokens {
public:
    using Loader=std::function<TextureHandle(Resources&)>;
    static constexpr bool contains(std::uint32_t token) noexcept {return (token&0xf0000000u)==Base;}

    // Takes the caller's sampled-view reference, including on refusal.
    std::uint32_t publish(Resources& owner,SampledTexture texture) {
        if(!texture.handle.valid())return 0;
        try{
            if(const auto token=insert(owner,texture,{}))return token;
        }catch(...){
            owner.release(texture.handle);
            throw;
        }
        owner.release(texture.handle);
        return 0;
    }

    // Own the file source until a consumer needs its GPU image.
    std::uint32_t publish_deferred(Resources& owner,SampledTexture description,Loader loader) {
        if(description.handle.valid()||!loader)return 0;
        return insert(owner,description,std::move(loader));
    }

    std::optional<SampledTexture> describe(std::uint32_t token) const {
        if(!contains(token))return std::nullopt;
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it=entries_.find(token);
        if(it==entries_.end())return std::nullopt;
        return it->second.texture;
    }

    // Read while the producer still holds the token. The frame submission
    // takes its own GPU reference before the producer releases that token.
    std::optional<SampledTexture> find(std::uint32_t token) {
        if(!contains(token))return std::nullopt;
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it=entries_.find(token);
        if(it==entries_.end()||!materialize(it->second))return std::nullopt;
        return it->second.texture;
    }

    std::optional<SampledTexture> retain_view(std::uint32_t token) {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it=entries_.find(token);
        if(it==entries_.end()||!materialize(it->second))return std::nullopt;
        auto texture=it->second.texture;
        texture.handle=it->second.owner->retain_sampled_texture(texture.handle);
        if(!texture.handle.valid())return std::nullopt;
        return texture;
    }

    void add_ref(std::uint32_t token) {
        std::lock_guard<std::mutex> lock(mutex_);
        if(const auto it=entries_.find(token);it!=entries_.end())++it->second.references;
    }

    void release(std::uint32_t token) {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it=entries_.find(token);
        if(it==entries_.end()||--it->second.references)return;
        auto released=std::move(it->second);
        entries_.erase(it);
        if(released.texture.handle.valid())released.owner->release(released.texture.handle);
    }

    // Backend withdrawal is ordered after producer use and before destruction
    // of Resources. Stale script identifiers can no longer resolve.
    void retire() {
        std::unordered_map<std::uint32_t,Entry> old;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            old.swap(entries_);
        }
        for(auto& item:old){
            auto& entry=item.second;
            if(entry.texture.handle.valid())entry.owner->release(entry.texture.handle);
        }
    }
private:
    struct Entry {
        Resources* owner{};
        SampledTexture texture;
        std::uint32_t references{};
        Loader load;
    };
    std::uint32_t insert(Resources& owner,SampledTexture texture,Loader loader) {
        std::lock_guard<std::mutex> lock(mutex_);
        if(!contains(next_)||!texture.width||!texture.height||!texture.levels||!texture.faces)return 0;
        const auto token=next_++;
        entries_.emplace(token,Entry{&owner,texture,1u,std::move(loader)});
        return token;
    }

    static bool materialize(Entry& entry) {
        // The decoder runs only on the scene producer. It creates a native
        // image and does not call back into the token registry.
        if(entry.load){
            auto load=std::exchange(entry.load,{});
            entry.texture.handle=load(*entry.owner);
        }
        return entry.texture.handle.valid();
    }
    static constexpr std::uint32_t Base=0xe0000000u;
    std::uint32_t next_{Base};
    mutable std::mutex mutex_;
    std::unordered_map<std::uint32_t,Entry> entries_;
};
}
