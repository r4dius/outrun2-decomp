#pragma once
// Port enhancement (not in the PC game): the arcade version's models (OutRun 2 SP SDX, Sega
// Lindbergh), converted on load from the player's own files (tweak arcade_models). The arcade keeps
// the PC's model records in an Xbox layout: *_xmt.gz = a short header and gzip members mdl.bin (one
// block per object, offsets inside it, vertex normals packed in 4 bytes) and tex.bin (an XPR0
// texture bundle). arcade_model_file rebuilds the PC *_pmt.sz content from it (the layout is
// documented in tools/arcade/arcade_model.py, which this mirrors byte for byte) and the PC's course
// section lists cs_*_bin.sz from the arcade's cs_*_bin.gz (the same format, the PC's has its size
// first). Only the files of arcade_model_table.inc (tools/arcade/arcade_model_table.py): the course
// sections with their arcade section lists as they are (textures in the PC's order), every other model
// merged with the PC's file (per PC object the arcade one at the same place, else the PC's; per texture
// slot the arcade picture when it is the same, else the PC's). Collision, placement, splines and
// lighting stay the PC's.
#include "enhancements/config.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace outrun::enhancements {
// Native converted PMT object +00 (unused by the retail renderer): "OR2A".
// Kept per object, so PC objects retained in a merged bank use their PC shaders.
inline constexpr std::uint32_t ArcadeObjectLightingTag=0x4132524fu;
// Retained PC geometry can opt a single material into arcade lighting.
inline constexpr std::uint32_t ArcadeMaterialLightingTag=0x4d32524fu;
// PC materials drawn with an incompatible declaration in the original.
inline constexpr std::uint32_t PcHiddenFoliageTag=0x4632524fu;
// Converted object info +0x34 tag, +0x38 offset to the original diffuse alphas.
inline constexpr std::uint32_t ArcadeDiffuseAlphaInfoTag=0x4144524fu;
// The gzip member `name` of an arcade *_xmt.gz / *_bin.gz (a short header, then members such as
// mdl.bin and tex.bin), inflated; the first member when `name` is null; empty when absent or damaged.
std::vector<std::uint8_t> arcade_xmt_member(const std::vector<std::uint8_t>& file,const char* name);
// Texture `index` of an arcade tex.bin as the DDS file the PC loads: DXT1/3/5 as stored (rows
// bottom-up like the PC's), the Xbox swizzled A8R8G8B8 / X8R8G8B8 / A4R4G4B4 unswizzled to
// A8R8G8B8; all mip levels; a cube map's six faces. Empty for another format.
std::vector<std::uint8_t> arcade_xpr_dds(const std::vector<std::uint8_t>& tex,unsigned index);
// The PC file `relative` (a game data path such as "Stage/PALM/cs_CS_PALM_pmt.sz"), inflated, built
// from the arcade file of the same name in `dir` (the Lindbergh data folder) and, for a merged one,
// the PC file at `pc_path`; false when the file is not in the table, the arcade has none or it cannot
// be converted.
bool arcade_model_file(const std::string& dir,const std::string& relative,const std::string& pc_path,std::vector<std::uint8_t>& out);
// The PC *_pmt.sz content (inflated) from the members of an arcade *_xmt.gz already in memory (mdl.bin,
// tex.bin), its textures in their own order, nothing taken from a PC file (the OutRun 2 Xbox stages,
// xbox_stages.cpp); false when they cannot be converted.
bool arcade_model_from_members(const std::vector<std::uint8_t>& mdl,const std::vector<std::uint8_t>& tex,std::vector<std::uint8_t>& out);
// The cabinet's projected headlight texture, ETC bank 3, slot 5.
std::vector<std::uint8_t> arcade_headlight_mask(const std::string& arcade_data);
// The PC car file `relative` (cars/*_pmt.sz, at `pc_path`), inflated, with the arcade's lighting as its car
// lighting table (CAR LIGHTING with the PC models; tools/arcade/arcade_model.py pc_lighting); false when it is
// no car of the table, the arcade has none or no material differs.
bool arcade_pc_lighting_file(const std::string& dir,const std::string& relative,const std::string& pc_path,std::vector<std::uint8_t>& out);
// The PC car file `relative` (at `pc_path`), inflated, with the arcade's lighting as its car lighting table from
// the table built into the game (car_lighting_table.inc): arcade_pc_lighting_file's file without the arcade data;
// false when the car is not in the table or the PC file is not the one the table was made from.
bool car_lighting_builtin_file(const std::string& relative,const std::string& pc_path,std::vector<std::uint8_t>& out);
// True when the game has the built-in car lighting table.
bool car_lighting_builtin();
// The Lindbergh data folder inside arcade folder `arcade` (the *_xmt.gz in it, or under its
// data, Jennifer/data, disk0/Jennifer/data or or2g/disk0/Jennifer/data), empty when there is none.
std::string arcade_find_data(const std::string& arcade);
#if OR2_ENHANCEMENTS
// A platform's own arcade folder, searched after <launch folder>/arcade (the PS5: assets/arcade
// beside the game's assets/game). Set before the first lookup.
void arcade_set_extra_folder(const std::string& arcade);
const std::string& arcade_extra_folder();
// A platform's arcade folder searched BEFORE <launch folder>/arcade (the PS5: arcade/ in the title
// folder, beside the game at its root). Set before the first lookup.
void arcade_set_first_folder(const std::string& arcade);
const std::string& arcade_first_folder();
// The player's Lindbergh data folder (<launch folder>/arcade, then the platform's own folder, their
// or2g/disk0/Jennifer/data kept or not), empty when there is none. Found once.
const std::string& arcade_data_dir();
// arcade_model_file for the game's loaders: only with the tweak on and an arcade folder; the PC cars with
// the built-in car lighting table (car_lighting_builtin_file) with or without one.
bool arcade_models_read(const std::string& relative,const std::string& pc_path,std::vector<std::uint8_t>& inflated);
// How the arcade builds the model file `relative`: 0 not at all, 1 merged with the PC's file (its
// objects and texture slots where the PC has them), 2 the arcade file whole, 3 a course section
// (whole, drawn through its own section list cs_*_bin.sz).
int arcade_model_kind(const std::string& relative);
// Bumped when MODELS changes in the menus: the scene renderer then loads the resident banks again
// (PcSceneRenderer::reload_model_banks), in the race.
unsigned arcade_models_generation();
void arcade_models_changed();
// The arcade conversion worker (arcade_textures): each time the game reads a PC model file (it reads
// the course sections ahead, before they are needed), the file's bytes (`compressed`: the .sz as
// read) are queued; one low-priority worker thread, on a core the game barely uses
// (arcade_set_worker_setup), lists the file's textures and converts those with an arcade row (from
// whichever arcade file holds them) into memory, where the texture lookups take them (each once).
// Each read queues them again (a later race). A race section also waits for its own
// (texture_packs.hpp arcade_textures_request); elsewhere a texture not converted yet is converted
// where it is asked for, behind the loading screen. The memory is bounded (the oldest dropped). Any thread.
void arcade_prefetch_textures(const std::string& relative,const std::vector<std::uint8_t>& bytes,bool compressed);
// Port (race intro, 2026-11-06): the background and driver models (BK/*_pmt.sz: the scenery behind a
// course, DRIVER/*_pmt.sz: the drivers; their banks installed as the race car is shown) read by a background thread once the retail tree is open
// and given to that worker as any model read: their arcade textures (some kept in another stage's
// archive: 23 to 38 ms to convert on the game thread there) are converted before. Once; without
// arcade files nothing.
void arcade_prefetch_stage_environments(const std::string& game_root);
// The platform's setup of that worker, run on it before its first conversion (core, priority).
void arcade_set_worker_setup(std::function<void()> setup);
// That setup on the calling thread (the HD pack download thread too).
void arcade_apply_worker_setup();
#else
inline void arcade_set_extra_folder(const std::string&){}
inline void arcade_set_first_folder(const std::string&){}
inline const std::string& arcade_data_dir(){static const std::string none;return none;}
inline bool arcade_models_read(const std::string&,const std::string&,std::vector<std::uint8_t>&){return false;}
inline int arcade_model_kind(const std::string&){return 0;}
inline unsigned arcade_models_generation(){return 0;}
inline void arcade_prefetch_textures(const std::string&,const std::vector<std::uint8_t>&,bool){}
inline void arcade_prefetch_stage_environments(const std::string&){}
inline void arcade_set_worker_setup(std::function<void()>){}
inline void arcade_apply_worker_setup(){}
inline void arcade_models_changed(){}
#endif
}
