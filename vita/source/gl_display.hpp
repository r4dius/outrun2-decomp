#pragma once
// The Vita screen (960x544, vitaGL): composes the PC frame, the title movie,
// the START loading scene and the frontend quads of a 1280x720 logical frame
// (the shared quad helpers' frame), scaled to the screen.
#include "vita_backend.hpp"
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
namespace outrun::vita_runtime {
constexpr unsigned ScreenWidth=960u,ScreenHeight=544u;
class GlDisplay final: public VitaDisplay {
public:
    ~GlDisplay()override;
    bool open(unsigned width,unsigned height,std::string& error)override;
    void set_frame(unsigned width,unsigned height)override{width_=width;height_=height;}
    void clear()override;
    unsigned texels(const void*,platform::MeshPreviewTextureFormat,unsigned,unsigned,const std::vector<std::uint8_t>&)override;
    void quad(const std::array<platform::MeshPreviewVertex,4>&,unsigned texture,unsigned,unsigned)override;
    void rgba(const void*,const std::uint8_t*,unsigned,unsigned,int,int,int,int)override;
    // The PC back buffer (stored top row first, gl_d3d9.cpp) into a frame rectangle.
    void pc_frame(unsigned texture,int,int,int,int)override;
    bool present(std::string& error)override;
private:
    unsigned upload(const void*,const std::uint8_t*,unsigned,unsigned,bool);
    void draw(const std::array<platform::MeshPreviewVertex,4>&,unsigned texture,bool blend,bool flip_v);
    void rectangle(unsigned texture,int,int,int,int,bool blend,bool flip_v);
    struct Image {unsigned id{},width{},height{};};
    std::map<const void*,Image> images_;
    unsigned program_{};int position_{-1},colour_{-1},uv_{-1};
    unsigned width_{},height_{};
};
// Frames shown per second: 30 (every second vertical blank) or 60.
void set_display_frame_rate(unsigned rate);
unsigned display_frame_rate();
// Start-up trace (the game folder's outrun2-trace.txt and the system TTY), the first messages only.
void vita_trace(const char* what);
// Diagnostic mode (ux0:app/ORUN20060/vita-debug.txt, one number; 0 = none): 1 screen cleared red,
// 2 the PC picture cleared green after the scene, 3 no y flip in the vertex stage, 4 no cull /
// depth / alpha test / blending in the device, 5 every draw magenta with the mode 4 state, 6 the vertex colour only,
// 7 nothing changed. Every mode writes the PC picture each 300 frames (vita-frame-N.ppm).
extern unsigned g_vita_debug;
extern bool g_vita_timing_log;   // explicit vita-profile.txt; periodic file I/O is off during normal play
// vitaGL start (once, before any display or device): memory pools and the run-time shader compiler.
bool vita_gl_initialize(std::string& error);
}
