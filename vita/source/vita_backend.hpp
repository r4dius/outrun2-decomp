#pragma once
// The two Vita graphics backends behind one interface: vitaGL (gl_display / gl_d3d9) and
// sceGxm used directly (gxm_display / gxm_d3d9). One is chosen at start (the file
// ux0:app/ORUN20060/vita-backend.txt holding "gxm" selects sceGxm; vitaGL otherwise), since
// both own the GPU (vitaGL initialises sceGxm itself).
#include "platform/pc_soft_d3d9.hpp"
#include "platform/mesh_preview_pack.hpp"
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
namespace outrun::vita_runtime {
// Vertex shaders on the GPU (off: every draw takes the CPU vertex path).
inline bool g_vita_native_vertices=true;
// options.ini render_thread=1 (default): the game's D3D9 calls replayed on core 2 (vita_d3d9_relay.hpp), sceGxm only.
inline bool g_render_thread=true;
enum class GraphicsBackend {vitagl,gxm};
GraphicsBackend graphics_backend();
const char* graphics_backend_name();
// The diagnostic mode file, the backend choice, then that backend's start (once, before any
// display or device): memory pools, the run-time shader compiler.
bool vita_graphics_initialize(std::string& error);
// Free GPU-usable memory (KB) of the active backend, for the frame traces.
void graphics_memory_free(unsigned& ram_kb,unsigned& vram_kb);
// The screen: the PC frame, the title movie, the START loading scene and the frontend quads of
// a 1280x720 logical frame (the shared quad helpers' frame), scaled to 960x544.
class VitaDisplay {
public:
    virtual ~VitaDisplay()=default;
    virtual bool open(unsigned width,unsigned height,std::string& error)=0;
    virtual void set_frame(unsigned width,unsigned height)=0;
    virtual void clear()=0;
    virtual unsigned texels(const void*,platform::MeshPreviewTextureFormat,unsigned,unsigned,const std::vector<std::uint8_t>&)=0;
    virtual void quad(const std::array<platform::MeshPreviewVertex,4>&,unsigned texture,unsigned,unsigned)=0;
    virtual void rgba(const void*,const std::uint8_t*,unsigned,unsigned,int,int,int,int)=0;
    // The device's back buffer (VitaD3D9Device::back_texture, stored top row first) into a frame rectangle.
    virtual void pc_frame(unsigned texture,int,int,int,int)=0;
    virtual bool set_fxaa(bool on){return !on;}
    virtual bool present(std::string& error)=0;
};
// The D3D9 device of a backend (the common software device's objects and state, drawn by the GPU).
class VitaD3D9Device: public platform::PcSoftD3D9Device {
public:
    VitaD3D9Device(unsigned width,unsigned height):PcSoftD3D9Device(width,height){}
    virtual void begin_frame()=0;
    virtual void end_frame()=0;
    virtual void resize_back_buffer(unsigned width,unsigned height)=0;
    // The 2D layer starts (PC 42D710).
    virtual void finish_scene(){layer_2d_=true;}
    // The 2D layer's placement: 4:3 in the middle of a wider back buffer; `full`: the race HUD
    // spans the whole width (enhancements/hud_widescreen.hpp), as the Vulkan device.
    void set_ui_rect(bool on,bool full=false){ui_rect_=on;ui_full_=on&&full;}
    virtual unsigned back_texture()const=0;
    virtual unsigned presentation_width()const=0;
    virtual unsigned presentation_height()const=0;
    std::uint64_t submitted_draws{},native_draws{},compiled_programs{};
    std::uint64_t native_rejects[12]{};   // draw_native refusals by reason (the frame trace prints them)
    // Diagnostic modes: CPU time per draw kind (0 indexed on the GPU vertex path, 1 indexed on the CPU
    // vertex path, 2 user-pointer draws, 3 point sprites), traced every 60 frames by end_frame.
    std::uint64_t draw_us_[4]{},draw_count_[4]{};
    std::string last_shader_error;
protected:
    bool layer_2d_{},ui_rect_{},ui_full_{};
};
std::unique_ptr<VitaDisplay> make_vita_display();
std::unique_ptr<VitaD3D9Device> make_vita_device(unsigned width,unsigned height);
}
