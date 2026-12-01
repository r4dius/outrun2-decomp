#pragma once
// Port enhancement (not in the PC game): HD texture packs in OutRun2006Tweaks' format, for the 2D
// banks (menus, HUD, loading screens). A pack is a folder tree of DDS files under
// <launch folder>/textures/load/ (beside options.ini; else the Steam game's pc/textures/load/), each
// named after the texture it replaces (any DDS format a pack uses, normalize_pack_dds):
//   [<xst>/][<pad>/]<index>_<HASH>_<W>x<H>.dds   or without the "<index>_" (any language)
// HASH is the XXH32 (seed 0, uppercase hex) of the original DDS, W x H its original size, <xst>
// the sprite file's stem (spr_SPRANI_SUMO_FE_CVT_Exst), <pad> a pad family folder (Xbox,
// PlayStation, Switch) for the six button textures. Names are matched without case. The
// replacement may be any size: it is drawn where the original was, the 2D code keeps addressing it
// in the original's texels (pc_texture_logical_size). Lookup order as OutRun2006Tweaks
// (hooks_textures.cpp): pad folders first, then <xst>/, then the root; "<index>_" first.
// Packs are made from PNG masters with work/enhancements/hd/make_pack.py.
// Arcade HUD (tweak arcade_hud): whole compatible fonts and meters plus reviewed HUD rectangles
// read from owned *_xst.gz files after the HD-pack lookup. The PC sprite layout and unmatched art stay intact.
// Arcade textures (tweak arcade_textures), looked up after textures/load: a DDS pack in
// <launch folder>/textures/arcade/ (named after the PC textures they replace), else the player's own
// OutRun 2 SP SDX (Lindbergh) files in <launch folder>/arcade/ (the *_xmt.gz of
// or2g/disk0/Jennifer/data), read on the fly through arcade_texture_table.inc.
#include "enhancements/config.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace outrun::enhancements {
std::uint32_t xxh32(const std::uint8_t* data,std::size_t size,std::uint32_t seed=0);
// The file name a pack uses for an original DDS: "<HASH>_<W>x<H>.dds" (no index).
std::string texture_pack_name(std::uint32_t hash,std::uint32_t width,std::uint32_t height);
struct TexturePackHit { std::vector<std::uint8_t> dds; std::string path; };
struct TexturePackSnapshot;
using TexturePackSnapshotPtr=std::shared_ptr<const TexturePackSnapshot>;
// arcade_textures: the DDS (whole mip chain, the PC's row order) that replaces the PC texture with
// XXH32 `hash` and that size, read from the player's Lindbergh <stem>_xmt.gz files in `dir`
// (arcade_texture_table.inc says which file and texture); empty when the table has no entry or the
// file is missing or damaged.
std::vector<std::uint8_t> arcade_texture_dds(const std::string& dir,std::uint32_t hash,std::uint32_t width,std::uint32_t height);
#if OR2_ENHANCEMENTS
// The packs' root (<dir>/textures/load); its files are listed once, again after a new root.
void texture_packs_set_root(const std::string& dir);
// The replacement of texture `index` (the bank's created textures, in order) of sprite file
// `xst`, whose original DDS is `dds` (header + payload); none when no pack has it. `pad`: the pad
// family folder for the button textures ("Xbox", "PlayStation", "Switch"), nullptr for the PC.
std::optional<TexturePackHit> texture_pack_find(const std::string& xst,unsigned index,const std::uint8_t* dds,std::size_t size,const char* pad);
// Capture on the game thread; workers use only this immutable index, even across a pack switch.
TexturePackSnapshotPtr texture_pack_snapshot();
std::optional<TexturePackHit> texture_pack_find(const TexturePackSnapshotPtr&,const std::string& xst,unsigned index,const std::uint8_t* dds,std::size_t size,const char* pad);
// A 3D (stage / car .pmt) texture: "<HASH>_<W>x<H>.dds" in any folder of the packs (OutRun2006Tweaks
// keeps them in <pmt stem>/ folders; the bank loader does not know that name, the hash is enough).
std::optional<TexturePackHit> texture_pack_find_any(const std::uint8_t* dds,std::size_t size);
// The source texture_pack_find_any would give that texture now (TexturePackHit::path; "" none),
// without reading or converting it: the TEXTURES switch keeps both versions of a bank's textures.
std::string texture_pack_source(std::uint32_t hash,std::uint32_t width,std::uint32_t height);
// The lookups above as with TEXTURES arcade (1) or PC (0), -1 the tweak again: the scene renderer
// makes the other version of a bank's textures ahead, a few each frame (game thread only).
void texture_packs_choose_arcade(int choice);
// TEXTURES as the lookups above take it now (texture_packs_choose_arcade, else the tweak): an arcade
// model's texture that also carries the PC picture of its slot (pc_pmt_loader) follows it too.
bool texture_packs_arcade_chosen();
// That arcade texture is ready to take (converted by the worker, or a DDS pack): no conversion where asked.
bool arcade_texture_converted(std::uint32_t hash,std::uint32_t width,std::uint32_t height);
// A race section's textures (DDS header + payload each) asked of the arcade worker before its
// texture step: the names of those with an arcade row still to convert (queued now or earlier).
// The section waits until arcade_textures_ready: the game thread converts nothing in a race and the
// section never shows its PC textures first (r4dius 2026-10-21).
std::vector<std::string> arcade_textures_request(const std::vector<std::pair<const std::uint8_t*,std::size_t>>& textures);
bool arcade_textures_ready(const std::vector<std::string>& names);
// The same for a whole PMT file (inflated), from any thread (a MODELS switch read ahead).
std::vector<std::string> arcade_textures_request_pmt(const std::vector<std::uint8_t>& pmt);
// The packs beside options.ini (tweaks_options_path), listed once.
void texture_packs_use_launch_folder();
// Stop and join background readers/converters before a homebrew loader unmaps the application.
void texture_packs_shutdown();
// HD PACK (ENHANCEMENTS > GRAPHICS, options.ini hd_pack): "off", "load" (the game's textures/load,
// the default) or a folder of <launch folder>/packs/ holding a pack's own tree as it came
// (textures/load/..., load/..., or the files themselves). A change is listed on a thread and put
// in place at once by texture_packs_poll (game thread, each frame): true then, the 2D banks are
// to be loaded again (the 3D textures follow texture_packs_generation).
void texture_packs_select(const std::string& pack);
bool texture_packs_poll();
const std::string& texture_packs_selected();
const std::vector<std::string>& texture_packs_names();   // <launch folder>/packs/*, sorted
bool texture_packs_load_available();                      // the game's textures/load exists
void texture_packs_refresh_names();                       // packs/ listed again (a pack downloaded)
// Bumped when the 3D texture choice changes in the menus (TEXTURES: arcade / PC): the scene
// renderer then makes the loaded banks' textures again, in the race, without a reload.
unsigned texture_packs_generation();
void texture_packs_changed();
std::size_t texture_packs_file_count();
// The player has arcade textures: a DDS pack in textures/arcade or the Lindbergh files in arcade/
// (the ENHANCEMENTS > GRAPHICS > TEXTURES row is shown only then).
bool arcade_textures_available();
bool arcade_models_available();
bool arcade_hud_available();
#else
inline bool arcade_textures_available(){return false;}
inline bool arcade_models_available(){return false;}
inline bool arcade_hud_available(){return false;}
inline void texture_packs_set_root(const std::string&){}
inline std::optional<TexturePackHit> texture_pack_find(const std::string&,unsigned,const std::uint8_t*,std::size_t,const char*){return std::nullopt;}
inline TexturePackSnapshotPtr texture_pack_snapshot(){return {};}
inline std::optional<TexturePackHit> texture_pack_find(const TexturePackSnapshotPtr&,const std::string&,unsigned,const std::uint8_t*,std::size_t,const char*){return std::nullopt;}
inline std::optional<TexturePackHit> texture_pack_find_any(const std::uint8_t*,std::size_t){return std::nullopt;}
inline std::string texture_pack_source(std::uint32_t,std::uint32_t,std::uint32_t){return {};}
inline void texture_packs_choose_arcade(int){}
inline bool texture_packs_arcade_chosen(){return false;}
inline bool arcade_texture_converted(std::uint32_t,std::uint32_t,std::uint32_t){return true;}
inline std::vector<std::string> arcade_textures_request(const std::vector<std::pair<const std::uint8_t*,std::size_t>>&){return {};}
inline bool arcade_textures_ready(const std::vector<std::string>&){return true;}
inline std::vector<std::string> arcade_textures_request_pmt(const std::vector<std::uint8_t>&){return {};}
inline void texture_packs_use_launch_folder(){}
inline void texture_packs_shutdown(){}
inline void texture_packs_select(const std::string&){}
inline bool texture_packs_poll(){return false;}
inline const std::string& texture_packs_selected(){static const std::string off{"off"};return off;}
inline const std::vector<std::string>& texture_packs_names(){static const std::vector<std::string> none;return none;}
inline bool texture_packs_load_available(){return false;}
inline void texture_packs_refresh_names(){}
inline unsigned texture_packs_generation(){return 0;}
inline void texture_packs_changed(){}
inline std::size_t texture_packs_file_count(){return 0;}
#endif
}
