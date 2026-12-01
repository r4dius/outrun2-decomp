#pragma once
// PC PMT device-resource loader: 42E490 / 42E4F0 (objects: vertex and index
// buffers, material shaders) and 42E850 / 42E8C0 (textures). The PC runs the
// step functions once per frame until they return 1; the native port keeps the
// same steps. System-section pointer fields stay offsets natively (the PC
// relocation of object fields +04..+38 adds the system base); every device
// object pointer the PC stores is a PcSceneServices handle here.
#include "platform/pc_scene_services.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include "platform/pc_pmt_records.hpp"
#include "platform/pc_surface_strip_compact.hpp"
#include <array>
#include <string>
#include <utility>
#include <vector>
#include <memory>
namespace outrun::render {class PreparedPmtMip;struct PreparedPmtMipBudget;}
namespace outrun::platform {
struct PcStaticMaterialBank;
struct PcNativeCourseBank;
struct PcNativeMaterialPublication;
struct PcNativeScenePublication;
struct PcPmtResources {
    std::vector<std::uint8_t> system;   // PMT system section (mutable)
    // Port: per object, per node, the farthest vertex of the node's meshes from its centre (42E4F0's
    // step; DRAW DISTANCE High / Max view culling, pc_render_queue.cpp); empty when unknown.
    std::vector<std::vector<float>> node_bounds;
    struct PreparedDraw {
        pmt_records::PmtDraw draw;
        pmt_records::PmtRange range;
        std::uint32_t shader_offset{},material_offset{},vertices{};
        mutable std::uint32_t declaration_handle{},declaration_bytes{};
        mutable bool declaration_known{};
        std::uint32_t compact_range{~0u};
        std::uint32_t static_material_program{~0u}; // direct current-owner program index; Scene-owned
    };
    struct PreparedPrimitive {
        pmt_records::PmtPrimitive primitive;
        pmt_records::PmtGroup group;
        std::array<std::vector<PreparedDraw>,2> draws;
    };
    struct PreparedObject {std::vector<PreparedPrimitive> primitives;};
    // Geometry-only plans belong to this loaded bank. Materials, shader/stream
    // handles, animation, visibility and transforms are deliberately read live.
    std::vector<PreparedObject> prepared_objects;
    const PcStaticMaterialBank* static_material_control{};
    // Original 16-bit upload source, tied to the exact created IB handle.
    // Optional metadata: absent/stale bindings retain ordinary device draws.
    struct IndexSource {
        std::uint32_t handle{},offset{},bytes{};const std::uint8_t* data{};
        // Optional exact index-only preparation; stable numeric links in the
        // prepared draws survive vector growth and bank copies.
        std::vector<PcSurfaceCompactStrip> compact;
    };
    std::vector<std::vector<IndexSource>> index_sources;
    const std::uint8_t* video{};         // PMT video section (buffer/texture sources)
    std::size_t video_size{};
    // Bank fields (PC 7C2800 + id*0x48) as system offsets.
    std::uint32_t object_count_0c{};    // [system+4]
    std::uint32_t object_table_20{};    // system+0x14
    std::uint32_t texture_table_24{};   // header of the texture handle table
    std::uint32_t texture_records_04{}; // 0x14-byte texture records
    // Port (TEXTURES changed in a race, PcSceneRenderer::remake_bank_textures): per texture slot,
    // the handle the loader made, where it came from ("" the bank's own, else the pack / arcade
    // file), and the handle it is drawn as now (pc_texture_redirect; 0 itself).
    std::vector<std::uint32_t> made_textures,replacements;
    // Native file-backed handles, for the installed and alternate texture in each slot.
    std::vector<std::array<std::uint32_t,2>> native_file_textures;
    void record_native_file_texture(std::uint32_t slot,bool alternate,std::uint32_t handle){
        if(slot>=native_file_textures.size()){
            if(!handle)return;
            native_file_textures.resize(std::size_t(slot)+1u);
        }
        native_file_textures[slot][alternate]=handle;
    }
    // Port (fork stutters, 2026-11-21): a texture whose missing mip levels the D3DX load makes (box filter
    // over decoded levels, 31 ms on the Switch for one arcade texture at a C2C fork) is parsed on the
    // decode worker; the bank's texture step waits for it a frame or more instead (pmt_textures_step_42e8c0).
    std::shared_ptr<PcDecodedTextureFile> deferred_decode;std::uint32_t deferred_index{~0u};
    std::shared_ptr<render::PreparedPmtMipBudget> native_mip_budget;
    std::vector<std::shared_ptr<const render::PreparedPmtMip>> native_prepared_mips;
    std::vector<std::string> made_sources;
    // The other version made by a switch (replacements) stays made: where it came from, and the
    // texture's XXH32 (0 not computed yet), so a later switch only moves the redirect.
    std::vector<std::string> replacement_sources;std::vector<std::uint32_t> texture_hashes;
    // The XXH32 of an arcade model texture's PC picture ('OR2P', 0 not computed yet).
    std::vector<std::uint32_t> pc_picture_hashes;
    // Same owner/lifetime as video: the immutable original PMT held by Bank.
    // Borrowed by immutable index-upload proofs and explicit source checksums.
    const std::uint8_t* source{};
    std::size_t source_bytes{};
    std::shared_ptr<const std::vector<std::uint8_t>> compatibility_buffer_source;
    std::shared_ptr<const std::vector<std::uint8_t>> compatibility_texture_source;
    std::size_t immutable_buffer_count{},immutable_buffer_bytes{};
    // Owned persistent metadata; only the scene lifecycle authorizes it.
    std::shared_ptr<const PcNativeCourseBank> native_course;
    std::array<std::shared_ptr<PcNativeMaterialPublication>,2> native_material_publications;
    std::array<std::shared_ptr<PcNativeScenePublication>,2> native_scene_publications;
    std::array<std::vector<std::shared_ptr<PcNativeScenePublication>>,2> native_scene_families;
    std::uint64_t native_course_revision{1};
    // Private pass source excludes mutable texture-table bindings.
    std::shared_ptr<const PcNativeCourseBank> native_pass_source;
    std::uint64_t native_pass_source_revision{1};
    bool native_course_attempted{};
    driving::Bytes view(){return driving::Bytes(system.data(),system.size());}
};
// Immutable geometry bounds, before buffer source offsets are replaced with
// device handles. Exposed separately for owned-data verification/preparation.
std::vector<float> pmt_node_bounds(const PcPmtResources&,std::uint32_t object_offset);
class PmtBoundsTask;
struct PcPmtLoadCursor {
    std::uint32_t object_95b230{},offset_95b234{},texture_95b22c{},texture_record_957be0{};
    // Native background loader: allow the frame budget between individual
    // buffer uploads and material setups, retaining original submission order.
    std::uint32_t object_phase{},object_group{},object_frame{},object_material{};
    std::shared_ptr<PmtBoundsTask> bounds_task;
};
void pmt_prepare_object(PcPmtResources&,std::uint32_t index);
void pmt_objects_begin_42e490(PcPmtResources&,PcPmtLoadCursor&);
// One object per call; true when every object is done.
bool pmt_objects_step_42e4f0(PcPmtResources&,PcPmtLoadCursor&,PcSceneServices&,PcShaderCache&,const PcShaderGlobals&);
// Same final resources as 42E4F0, with at most one buffer upload or material
// setup per call. A bounds/geometry preparation step can still exceed a budget.
bool pmt_objects_step_sliced(PcPmtResources&,PcPmtLoadCursor&,PcSceneServices&,PcShaderCache&,const PcShaderGlobals&);
void pmt_textures_begin_42e850(PcPmtResources&,PcPmtLoadCursor&);
// One texture per call; true when every texture is done.
bool pmt_textures_step_42e8c0(PcPmtResources&,PcPmtLoadCursor&,PcSceneServices&);
// Texture `index` of a bank whose texture table is set up, made from its record as 42E8C0 does
// (with the port's HD pack / arcade replacement): a new device handle (one reference). `source`:
// "" for the bank's own texture, else the replacement's file.
std::uint32_t pmt_texture_create(PcPmtResources&,std::uint32_t index,PcSceneServices&,std::string* source=nullptr,
                                 bool* deferred=nullptr,bool* native_file=nullptr);
// Port: the DDS (header + payload) of each texture, after pmt_textures_begin_42e850 (the arcade
// worker's request for a race section, enhancements/texture_packs.hpp).
std::vector<std::pair<const std::uint8_t*,std::size_t>> pmt_texture_sources(const PcPmtResources&);
// Port (enhancements car_lighting_pc): an arcade car model's materials with the arcade's or the PC's
// lighting, from the converter's table at the end of the video section ('OR2L': per material its
// system offset, the arcade record and the PC one; arcade_models.cpp). False: the model has none.
// Pure bounded footer/table eligibility, identical to the mutator below.
// It does not finish preparation, inspect device resources or modify a bank.
bool pmt_has_car_lighting(const PcPmtResources&);
bool pmt_car_lighting(PcPmtResources&,bool pc);
// The (group, material) shader records of every loaded object made again from their materials
// (40FD70 as 42E4F0 does): after pmt_car_lighting changed the materials of a loaded bank.
void pmt_material_shaders_again(PcPmtResources&,std::uint32_t objects,PcSceneServices&,PcShaderCache&,const PcShaderGlobals&);
// Port: the source pmt_texture_create would take texture `index` from now (enhancements::texture_pack_source).
std::string pmt_texture_pack_source(PcPmtResources&,std::uint32_t index);
// Port: its arcade version is converted already (enhancements::arcade_texture_converted).
bool pmt_texture_converted(PcPmtResources&,std::uint32_t index);
// Port: the vertex and index buffers 42E4F0 made for a loaded bank, released (a bank replaced in
// the race, PcSceneRenderer::reload_model_banks).
void pmt_objects_release(PcPmtResources&,PcSceneServices&);
// PC 4103F0 on a loaded bank: SetVertexShader(NULL), then the shader record
// of every material of object `index` for `kind` (4104D0). 0 when the
// index is not below the object count.
// PC 4066D0 / 406730 bodies on a loaded bank (0 when index >= count).
std::uint32_t pmt_object_group_type_4066d0(PcPmtResources&,std::uint32_t index,std::uint32_t type);
std::uint32_t pmt_object_mesh_flags_406730(PcPmtResources&,std::uint32_t index,std::uint32_t and_mask,std::uint32_t or_mask);
std::uint32_t pmt_object_shaders_4103f0(PcPmtResources&,std::uint32_t index,std::uint32_t kind,PcSceneServices&,PcShaderCache&,const PcShaderGlobals&);
}
