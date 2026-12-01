#pragma once
// Temporal reconstruction shared by ports; no game/decomp or GPU API types.
#include "enhancements/config.hpp"
#include "enhancements/video.hpp"
#include <cstdint>
#include <string>

namespace outrun::enhancements {
FsrVersion fsr_version(Antialiasing);
Antialiasing fsr_antialiasing(FsrVersion);
const char* fsr_version_key(FsrVersion);
const char* fsr_quality_key(FsrQuality);
const char* fsr_quality_label(FsrQuality);
const char* fsr_quality_label(FsrQuality,FsrVersion);   // DLSS: Native AA is "DLAA"
bool parse_fsr_option(const std::string& key,const std::string& value,FsrSettings&);
Resolution fsr_processing_resolution(Resolution output,const FsrSettings&);
Resolution fsr_render_resolution(Resolution output,FsrQuality);
// The render size of a version's preset (DLSS Balanced 1.72x, FSR 1.7x).
Resolution fsr_render_resolution(Resolution output,FsrQuality,FsrVersion);
unsigned fsr_jitter_phase_count(Resolution render,Resolution output);
struct FsrJitter { float x{},y{}; }; // render pixels, not normalized coordinates
FsrJitter fsr_jitter(unsigned index,unsigned phase_count);

struct FsrFrameInfo {
    std::uint64_t sequence{}; // rendered frames, not 60 Hz simulation ticks
    Resolution render{},output{};
    float delta_ms{1000.f/60.f},camera_near{0.1f},camera_far{1000.f},vertical_fov{1.f};
    float pre_exposure{1.f},world_to_meters{1.f};
    bool camera_cut{},motion_vectors_valid{};
};
struct FsrPreparedFrame {
    FsrFrameInfo info;
    FsrJitter jitter;
    bool reset{};
    std::uint64_t ticket{};
};
// prepare() supplies the camera jitter before drawing. Motion vectors must be
// current-to-previous *object and camera* displacement in render pixels, with
// no jitter. The platform translates signs to its API convention.
// commit() advances history only after a successful GPU dispatch. A failed or
// skipped frame, resize, camera cut or explicit invalidation resets history.
class FsrTemporal {
public:
    bool prepare(const FsrFrameInfo&,FsrPreparedFrame&,std::string& error);
    bool commit(const FsrPreparedFrame&);
    void invalidate();
private:
    Resolution render_{},output_{};
    std::uint64_t sequence_{},ticket_{};
    unsigned phase_{};
    bool valid_{};
};
#if !OR2_ENHANCEMENTS || defined(__SWITCH__)
// These builds have no temporal reconstruction backend or frame generation.
inline FsrVersion fsr_version(Antialiasing){return FsrVersion::Off;}
inline Antialiasing fsr_antialiasing(FsrVersion){return Antialiasing::Off;}
inline const char* fsr_version_key(FsrVersion){return "off";}
inline const char* fsr_quality_key(FsrQuality){return "native-aa";}
inline const char* fsr_quality_label(FsrQuality){return "";}
inline const char* fsr_quality_label(FsrQuality,FsrVersion){return "";}
inline bool parse_fsr_option(const std::string&,const std::string&,FsrSettings&){return false;}
inline Resolution fsr_processing_resolution(Resolution output,const FsrSettings&){return output;}
inline Resolution fsr_render_resolution(Resolution output,FsrQuality){return output;}
inline Resolution fsr_render_resolution(Resolution output,FsrQuality,FsrVersion){return output;}
inline unsigned fsr_jitter_phase_count(Resolution,Resolution){return 0u;}
inline FsrJitter fsr_jitter(unsigned,unsigned){return {};}
inline bool FsrTemporal::prepare(const FsrFrameInfo&,FsrPreparedFrame&,std::string& error){error="FSR is not built";return false;}
inline bool FsrTemporal::commit(const FsrPreparedFrame&){return false;}
inline void FsrTemporal::invalidate(){}
#endif
}
