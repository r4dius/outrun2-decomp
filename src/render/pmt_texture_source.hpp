#pragma once
#include "enhancements/texture_packs.hpp"
#include "render/native_mesh_source.hpp"
#include "render/texture_decode.hpp"
#include <atomic>

namespace outrun::render {

struct PmtTextureBankSource {
    MeshSourceBytes system, video;
    std::uint64_t records{};
    const NativeMeshSource* mesh{};
    bool pc_car_lighting{};

    static PmtTextureBankSource from_mesh(const NativeMeshSource&);
    std::uint32_t count() const;
    MeshSourceBytes texture(std::uint32_t index) const;
    MeshSourceBytes pc_picture(MeshSourceBytes authored) const;
};

// The selected DDS bytes are either borrowed from the bank or owned by the
// replacement. Get the request after the selection reaches its final storage.
struct PmtTextureSelection {
    MeshSourceBytes authored;
    std::optional<enhancements::TexturePackHit> replacement;
    std::uint32_t mip_levels{};
    bool cube{}, pc_picture{};

    TextureDecodeRequest decode_request() const;
    std::string source_name() const;
};

PmtTextureSelection select_pmt_texture(const PmtTextureBankSource&, std::uint32_t index,
    bool water_mipmaps,std::vector<bool>* water_bump_slots=nullptr);

struct PreparedPmtMipBudget {
    std::atomic<std::size_t> retained{};
};

// Immutable CPU data. The native consumer matches the exact selected DDS and
// decode policy even if textures or material settings changed after loading.
class PreparedPmtMip {
    std::shared_ptr<PreparedPmtMipBudget> budget_;
    std::size_t charge_{};
    std::shared_ptr<const std::vector<std::uint8_t>> bytes_;
    TextureDecodeRequest request_;
    TextureImage image_;
    std::uint32_t slot_{};
    PreparedPmtMip()=default;
public:
    ~PreparedPmtMip();
    PreparedPmtMip(const PreparedPmtMip&)=delete;
    PreparedPmtMip& operator=(const PreparedPmtMip&)=delete;
    static std::shared_ptr<const PreparedPmtMip> retain(std::uint32_t slot,TextureDecodeRequest,
        std::shared_ptr<const std::vector<std::uint8_t>> bytes,const TextureImage&,
        std::shared_ptr<PreparedPmtMipBudget>) noexcept;
    std::uint32_t slot()const noexcept{return slot_;}
    const TextureImage* match(const TextureDecodeRequest&)const noexcept;
};

}
