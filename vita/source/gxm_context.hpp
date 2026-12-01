#pragma once
// The sceGxm backend's shared GPU state (no vitaGL): the context, the shader patcher and
// the run-time Cg compiler (vitashark, with a disk cache of the compiled programs), the
// GPU-mapped memory pools (video memory first, then main memory), a per-frame ring for
// transient data, deferred frees, the scenes on colour/depth surfaces and the display
// buffers with their flip queue. Main thread only.
#include <psp2/gxm.h>
#include <cstddef>
#include <cstdint>
#include <string>
namespace outrun::vita_runtime::gxm {
bool initialize(std::string& error);
void memory_free(unsigned& ram_kb,unsigned& vram_kb);
SceGxmContext* context();
SceGxmShaderPatcher* patcher();

// GPU-mapped memory. `video`: video memory first (textures, surfaces), else main memory first
// (buffers the CPU writes). nullptr when both pools are full.
void* allocate(std::size_t size,std::size_t align,bool video);
void release(void* p);         // the GPU no longer reads it
void release_later(void* p);   // once the frames in flight are done
// Transient data of this frame (vertices, indices): valid until the GPU has finished the frame.
void* temp(std::size_t size,std::size_t align=16);

// A Cg program compiled (or read from ux0:app/ORUN20060/gxm_cache) and registered with the patcher.
struct Program {const SceGxmProgram* gxp{};SceGxmShaderPatcherId id{};};
bool program(const std::string& cg,bool fragment,Program& out,std::string& error);
const SceGxmProgramParameter* parameter(const SceGxmProgram* gxp,const char* name);

// Rendering surfaces and their scenes. Colour is always kept (loaded and stored by each scene);
// depth/stencil are forced to memory, so a surface left and bound again keeps both.
struct Surface {
    SceGxmColorSurface colour{};SceGxmDepthStencilSurface depth{};bool has_depth{};
    unsigned width{},height{};
    SceGxmSyncObject* sync{};   // display buffers only
    void* colour_data{};void* depth_data{};void* stencil_data{};
};
// A linear RGBA8 colour surface over `data` (stride: width rounded up to 8), with its own
// depth/stencil when `depth`.
bool make_surface(Surface& s,void* data,unsigned width,unsigned height,bool depth);
void free_surface(Surface& s);   // its depth/stencil memory (released later)
// Begins a scene on `s` (ending the open one when it is another surface). Returns true when a
// new scene started: the viewport, region clip and every other context state must be set again.
bool bind(Surface* s);
Surface* bound();
// Ends the open scene now; its GPU work then counts towards `fence_value()`.
void end_scene();
// Scene completion: every ended scene gets the next value; fence_done(v) once its fragments are done.
std::uint32_t fence_value();   // the value the open (or next) scene will signal
bool fence_done(std::uint32_t value);
void wait_fence(std::uint32_t value);
void finish();                 // ends the open scene and waits for the GPU

// Cumulative wall waits and work counts, read on the graphics owner thread.
// These are CPU waits on GXM, not GPU execution timestamps. Retire includes
// deferred frees and can overlap notification waits: never add them together.
struct DiagnosticCounters {
    std::uint64_t queue_wait_us{},retire_us{},notification_wait_us{},finish_wait_us{},notification_waits{},scenes{};
};
DiagnosticCounters diagnostic_counters();

// The display: the back display buffer of this frame (a surface without depth), then the flip
// shown for at least `vblanks` vertical blanks (1: 60 fps, 2: 30 fps).
Surface& display_surface();
void present(unsigned vblanks);
std::uint32_t frame_number();

// Occlusion queries: up to MaxQueries visibility counters, summed over the GPU cores.
constexpr unsigned MaxQueries=64;
void query_begin(unsigned index);   // clears the counter, counts the next draws
void query_end();
std::uint32_t query_result(unsigned index);
}
