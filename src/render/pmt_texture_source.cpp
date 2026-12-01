#include "render/pmt_texture_source.hpp"
#include "platform/pc_pmt_records.hpp"
#include "platform/load_operation_trace.hpp"
#include "system/dev_hooks.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <stdexcept>

namespace outrun::render {
namespace {

std::uint32_t word(MeshSourceBytes data, std::uint64_t offset){
    if(offset > data.size || sizeof(std::uint32_t) > data.size - offset)
        throw std::out_of_range("PMT texture source word outside section");
    std::uint32_t value;
    std::memcpy(&value, data.data + offset, sizeof(value));
    return value;
}

std::uint32_t size32(std::size_t size){
    if(size > std::numeric_limits<std::uint32_t>::max())
        throw std::length_error("PMT texture source exceeds the decode size limit");
    return static_cast<std::uint32_t>(size);
}

}

PmtTextureBankSource PmtTextureBankSource::from_mesh(const NativeMeshSource& source){
    PmtTextureBankSource bank;
    bank.system = source.bytes({MeshSourceSection::System, 0u, source.system_size()});
    bank.video = source.bytes({MeshSourceSection::Video, 0u, source.video_size()});
    // Object records, one texture-table pointer, table slots, then the
    // 12-byte texture record header. See pmt_textures_begin_42e850.
    bank.records = 0x18u + std::uint64_t(source.objects().size()) * sizeof(platform::pmt_records::PmtObject)
        + 4u + std::uint64_t(bank.count()) * 4u + 12u;
    bank.mesh = &source;
    return bank;
}

std::uint32_t PmtTextureBankSource::count() const { return word(system, 8u); }

MeshSourceBytes PmtTextureBankSource::texture(std::uint32_t index) const {
    const auto record = records + std::uint64_t(index) * 0x14u;
    const auto offset = word(system, record + 4u);
    const auto size = std::uint64_t(word(system, record + 0x10u)) + 0x80u;
    if(offset > video.size || size > video.size - offset)
        throw std::out_of_range("PMT texture DDS outside video section");
    return {video.data + offset, static_cast<std::size_t>(size)};
}

MeshSourceBytes PmtTextureBankSource::pc_picture(MeshSourceBytes dds) const {
    if(dds.size < 0x80u || std::memcmp(dds.data + 0x20u, "OR2AOR2P", 8u) != 0) return {};
    const auto offset = word(dds, 0x28u);
    const auto size = word(dds, 0x2cu);
    if(size < 0x80u || offset > video.size || size > video.size - offset) return {};
    return {video.data + offset, size};
}

namespace {
template<class Found>
bool find_water_bump_slots(const PmtTextureBankSource& bank,Found found){
    using namespace platform::pmt_records;
    const auto objects = word(bank.system, 4u);
    if(objects > 4096u) return false;
    for(std::uint32_t object = 0; object < objects; ++object){
        const std::uint64_t record = 0x18u + std::uint64_t(object) * sizeof(PmtObject);
        if(record + sizeof(PmtObject) > bank.system.size) return false;
        const auto info = word(bank.system, record + 0x18u);
        const auto materials = word(bank.system, record + 0x34u);
        if(std::uint64_t(info) + 0x30u > bank.system.size) continue;
        const auto count = word(bank.system, std::uint64_t(info) + 0x2cu);
        if(count > 4096u || std::uint64_t(materials) + std::uint64_t(count) * sizeof(PmtMaterial) > bank.system.size) continue;
        for(std::uint32_t material = 0; material < count; ++material){
            const auto offset = std::uint64_t(materials) + std::uint64_t(material) * sizeof(PmtMaterial);
            const auto row = bank.mesh ? bank.mesh->material(object, material, bank.pc_car_lighting)
                : MeshSourceBytes{bank.system.data + offset, sizeof(PmtMaterial)};
            if(((word(row, 4u) >> 19u) & 15u) == 5u && found(word(row, 0x18u)))return true;
        }
    }
    return false;
}
bool pmt_water_bump_texture(const PmtTextureBankSource& bank,std::uint32_t index,std::vector<bool>* cached){
    if(!cached)return find_water_bump_slots(bank,[index](auto slot){return slot==index;});
    if(cached->empty()){
        std::vector<bool> slots(bank.count());
        find_water_bump_slots(bank,[&slots](auto slot){
            if(slot<slots.size())slots[slot]=true;
            return false;
        });
        *cached=std::move(slots);
    }
    return index<cached->size()&&(*cached)[index];
}
}

TextureDecodeRequest PmtTextureSelection::decode_request() const {
    const auto bytes = replacement ? MeshSourceBytes{replacement->dds.data(), replacement->dds.size()} : authored;
    return {bytes.data, size32(bytes.size), cube, mip_levels, cube ? TextureMipFilter::Copy : TextureMipFilter::Box};
}

std::string PmtTextureSelection::source_name() const {
    if(replacement) return replacement->path;
    return pc_picture ? std::string("OR2P") : std::string();
}

PmtTextureSelection select_pmt_texture(const PmtTextureBankSource& bank, std::uint32_t index, bool water_mipmaps,
        std::vector<bool>* water_bump_slots){
    PmtTextureSelection result;
    result.authored = bank.texture(index);
    const auto pc = bank.pc_picture(result.authored);
    result.pc_picture = pc.data && !enhancements::texture_packs_arcade_chosen();
    if(result.pc_picture) result.authored = pc;
    const auto dds = result.authored;
    result.cube = word(dds, 0x70u) != 0u;
    result.mip_levels = result.cube ? ~0u : 4u;

    static const bool mip4 = std::getenv("OR2_ARCADE_MIP4") != nullptr;
    static const bool pc_mip_cap = platform::DevSwitches && std::getenv("OR2_ARCADE_PC_MIP_CAP") != nullptr;
    static const bool generate_mips = platform::DevSwitches && std::getenv("OR2_ARCADE_GENERATE_MIPS") != nullptr;
    const bool arcade_picture = std::memcmp(dds.data + 0x20u, "OR2A", 4u) == 0;
    if(!mip4 && arcade_picture){
        result.mip_levels = generate_mips || pc_mip_cap ? ~0u : std::max(1u, word(dds, 0x1cu));
        if(pc_mip_cap && !result.cube && pc.data){
            const auto pc_width = word(pc, 0x10u);
            const auto arcade_width = word(dds, 0x10u);
            const auto stop = std::max(1u, pc_width / 8u);
            if(arcade_width >= stop && pc_width){
                std::uint32_t levels = 1;
                for(auto width = arcade_width; width > stop; width /= 2u) ++levels;
                result.mip_levels = std::max(4u, levels);
            }
        }
    }
    if((!arcade_picture || generate_mips || pc_mip_cap) && !result.cube &&
        water_mipmaps && pmt_water_bump_texture(bank, index, water_bump_slots))
        result.mip_levels = ~0u;

    if(index == 0) enhancements::texture_packs_use_launch_folder();
    {
        platform::LoadOperationTrace timing("texture pack lookup");
        if(enhancements::texture_packs_file_count())
            result.replacement = enhancements::texture_pack_find_any(dds.data, dds.size);
        if(result.replacement && !result.cube) result.mip_levels = ~0u;
    }
#if OR2_ENHANCEMENTS
    if(static const bool trace = std::getenv("OR2_TEXTURE_PACK_TRACE") != nullptr; trace && !result.replacement)
        std::fprintf(stderr, "[texture_packs] 3D %s\n", enhancements::texture_pack_name(
            enhancements::xxh32(dds.data, dds.size), word(dds, 0x10u), word(dds, 0x0cu)).c_str());
#endif
    return result;
}

PreparedPmtMip::~PreparedPmtMip(){
    if(budget_)budget_->retained.fetch_sub(charge_,std::memory_order_relaxed);
}

std::shared_ptr<const PreparedPmtMip> PreparedPmtMip::retain(std::uint32_t slot,TextureDecodeRequest request,
        std::shared_ptr<const std::vector<std::uint8_t>> bytes,const TextureImage& image,
        std::shared_ptr<PreparedPmtMipBudget> budget) noexcept{
    constexpr std::size_t limit=8u*1024u*1024u;
    if(!budget||!bytes||bytes->size()!=request.size||bytes->data()!=request.data||bytes->size()>limit)return {};
    auto charge=bytes->size();
    for(const auto& face:image.faces)for(const auto& level:face){
        if(level.data.size()>limit-charge)return {};
        charge+=level.data.size();
    }
    try{
        auto entry=std::shared_ptr<PreparedPmtMip>(new PreparedPmtMip);
        auto used=budget->retained.load(std::memory_order_relaxed);
        do{if(charge>limit-used)return {};}
        while(!budget->retained.compare_exchange_weak(used,used+charge,std::memory_order_relaxed));
        entry->budget_=std::move(budget);
        entry->charge_=charge;
        entry->bytes_=std::move(bytes);
        entry->request_=request;
        entry->slot_=slot;
        entry->image_=image;
        return entry;
    }catch(...){return {};}
}

const TextureImage* PreparedPmtMip::match(const TextureDecodeRequest& request)const noexcept{
    if(!request.data||request_.size!=request.size||request_.cube!=request.cube||request_.mip_levels!=request.mip_levels||
        request_.mip_filter!=request.mip_filter||request_.omit_generated_levels!=request.omit_generated_levels)return nullptr;
    return std::memcmp(request_.data,request.data,request.size)==0?&image_:nullptr;
}

}
