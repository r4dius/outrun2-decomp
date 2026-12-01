#pragma once
// Port enhancement (not in the PC game): the two bonus courses of OutRun 2 (Xbox, 2004), Scud Race
// (stages 6A..6D) and Daytona USA 2 (7A..7C), read from the player's own disc file media/data2.cvm put
// in <launch folder>/xbox/, converted in memory to the PC's formats when the game reads them:
//   data2.cvm: a CRI CVM ("CVMH" header), an ISO 9660 image from +0x1800, flat root directory;
//   its files are "or2 <size> " + a gzip member, or a zlib stream.
//   coli_CS_*_bin   COLI0105 -> COLI0200: the same tables; the polygons (0x50 bytes) lose their last four
//                   floats, which become a table of bytes (int(f * 255)) after the others.
//   cs_*_sin        the PC's cs_*_bin.sz content as is (its size first).
//   scn_env_fog/sun, maya_spl: the PC's content, which has the size first.
//   *_smt           the PC's model container with Xbox records: rebuilt as the arcade's mdl.bin / tex.bin
//                   (draw records with their bounding sphere, colours with their exposure, the sampler
//                   words of the later layout) and converted by arcade_model_from_members.
// The course descriptors are the disc's CscData.bin entries (xbox_stage_descriptor).
// tools/xbox/ (work/xbox-bonus) holds the scripts the rules were checked with against the 15 OutRun 2
// stages both games have.
#include "enhancements/config.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace outrun::enhancements {
#if OR2_ENHANCEMENTS
// Optional data beside the application, then beside the resolved retail data.
// Set before the first disc lookup; no current-working-directory fallback.
void xbox_stages_set_data_root(const std::string& root);
// The bonus sections: 0..3 Scud Race (6A..6D), 4..6 Daytona USA 2 (7A..7C).
constexpr int XboxSectionCount=7;
const char* xbox_section_code(int section);       // "6A" .. "7C"
// data2.cvm in <launch folder>/xbox/ (any case), empty when there is none. Found once.
const std::string& xbox_cvm_path();
inline bool xbox_stages_available(){return !xbox_cvm_path().empty();}
// A file of the disc image by name (any case), inflated; false when absent or damaged.
bool xbox_disc_file(const std::string& name,std::vector<std::uint8_t>& out);

enum class XboxStageFile{Collision,Sections,Fog,Sun,Spline,CourseModel,EnvironmentModel,EnvironmentSections,ObjectModel,SkyModel};
// The PC file content (inflated, as the PC's *.sz holds it) of `kind` for bonus section `section`;
// false when the disc has none (ObjectModel: only 6A and 7B have objects).
bool xbox_stage_file(int section,XboxStageFile kind,std::vector<std::uint8_t>& out);
// The section's CscData.bin entry (pointers relative to its start), false when unreadable.
bool xbox_stage_descriptor(int section,std::vector<std::uint8_t>& entry);

// A bonus section is raced in the slot of a PC course (platform/xbox_course_slot.hpp): its descriptor
// is the host's (index, file ids, file names, stage-17 tables) with the section's values from the
// CscData.bin entry (mapping checked on the 15 shared stages): +14..+1C, +3C/+40 (X+44/+48), +5C (X+6C),
// +7C both halves (X+C0), +80..+94 (X+DC..), +30/+34 (the object lists) cleared when the section has
// none, +70/+78 cleared, +74 = route_va where `route` goes (X+B8: {u16,u16,f32,u32} -> {u16,u16}).
bool xbox_stage_host_descriptor(int section,const std::uint8_t (&host)[0x98],std::uint32_t route_va,
                                std::vector<std::uint8_t>& descriptor,std::vector<std::uint8_t>& route);
// A host's files read as a section's: `folder` is the host's stage folder ("stage/lake/", any case).
// Clear ends them all. The generation changes with each call (caches keyed by it).
void xbox_stage_redirect_add(const std::string& folder,int section);
void xbox_stage_redirect_clear();
std::uint32_t xbox_stage_redirect_generation();
// The section's content (inflated) for a file of the redirected folder: false when `relative` is not
// one of its files or the section has no such file (the host's own is read then).
bool xbox_stage_redirect_read(const std::string& relative,std::vector<std::uint8_t>& inflated);
// Whether `relative` is in the redirected folder, or is that file (its cached copies are stale after a change).
bool xbox_stage_redirect_folder(const std::string& relative,const std::string& folder);

// The bonus course the player chose in the OutRun course carousel (0 Scud Race, 1 Daytona USA 2), -1 for
// the PC's courses: the next OutRun race runs it (platform/xbox_course_slot.hpp).
int xbox_course_choice();
void set_xbox_course_choice(int course);

// The junctions between bonus sections (CscData.bin's second table, entries 22 and 27): BK_1N bends
// to the right, BK_1Q to the left; each has one way on (its two end transforms are the same).
constexpr int XboxJunctionCount=2;
enum class XboxJunctionFile{Collision,Model};
// The PC file content (inflated) of a junction's collision (COLI0200) or model (PMT).
bool xbox_junction_file(int junction,XboxJunctionFile kind,std::vector<std::uint8_t>& out);
// The junction's end in its frame: x, y, z, rot_x, rot_y, rot_z (the layout of the fork ends 636048 /
// 636060), and its +C0 word (the descriptor's +7C low half).
bool xbox_junction_end(int junction,float (&end)[6],std::uint32_t& length);
// The secondary descriptor (a course record's +18 token) a junction is raced as, 0 for none: the fork
// ends' readers (636048 / 636060: the next section's place, the goal side) take the junction's end for
// it, for either side. Null for any other token.
void xbox_junction_set_token(int junction,std::uint32_t token,const float (&end)[6]);
const float* xbox_junction_end_of(std::uint32_t token);
// Xbox goals have collision and endpoint objects, but no separate backdrop model.
void xbox_goal_set_token(std::uint32_t token);
bool xbox_goal_token(std::uint32_t token);
// A file read as a junction's: `relative` is its exact path ("\BK\cs_BK_TULI_pmt.sz", any case). Ended by
// xbox_stage_redirect_clear.
void xbox_stage_redirect_file(const std::string& relative,int junction,XboxJunctionFile kind);

// Converters, exposed for the checks (tests/xbox_stages_test.cpp).
bool xbox_collision_to_pc(const std::vector<std::uint8_t>& coli0105,std::vector<std::uint8_t>& out);
bool xbox_model_to_arcade(const std::vector<std::uint8_t>& smt,std::vector<std::uint8_t>& mdl,std::vector<std::uint8_t>& tex);
#else
constexpr int XboxSectionCount=7, XboxJunctionCount=2;
enum class XboxStageFile{Collision,Sections,Fog,Sun,Spline,CourseModel,EnvironmentModel,EnvironmentSections,ObjectModel,SkyModel};
enum class XboxJunctionFile{Collision,Model};
inline void xbox_stages_set_data_root(const std::string&){}
inline bool xbox_stages_available(){return false;}
inline int xbox_course_choice(){return -1;}
inline void set_xbox_course_choice(int){}
inline std::uint32_t xbox_stage_redirect_generation(){return 0;}
inline bool xbox_stage_redirect_read(const std::string&,std::vector<std::uint8_t>&){return false;}
inline bool xbox_stage_redirect_folder(const std::string&,const std::string&){return false;}
inline const float* xbox_junction_end_of(std::uint32_t){return nullptr;}
inline bool xbox_goal_token(std::uint32_t){return false;}
#endif

}
