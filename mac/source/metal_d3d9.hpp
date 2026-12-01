#pragma once
#include "enhancements/hud_widescreen.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include <memory>
namespace outrun::mac {
// Translates the recovered vertex/pixel programs to Metal, retaining the
// CPU resource ownership and an explicit reference vertex path for audits.
class MetalD3D9Device final : public platform::PcSoftD3D9Device {
public:
    float diagnostic_side()const override;
    MetalD3D9Device(unsigned width,unsigned height,unsigned render_scale=1);
    ~MetalD3D9Device() override;
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t) override;
    void draw_primitive_up(std::uint32_t,std::uint32_t,const void*,std::uint32_t) override;
    void clear(std::uint32_t,std::uint32_t,float,std::uint32_t) override;
    void set_render_target(std::uint32_t,std::uint32_t) override;
    void set_depth_stencil_surface(std::uint32_t) override;
    void unlock_rect(std::uint32_t) override;
    void release(std::uint32_t) override;
    std::uint8_t* lock(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t) override;
    void begin_frame();
    void end_frame();
    // Occlusion queries (the sun glare, 4114E0) counted by the GPU: the samples of the draws
    // between BEGIN and END, ready once their command buffer has completed (S_FALSE before, as D3D9).
    double occlusion_sample_density()override;
    void query_issue(std::uint32_t,std::uint32_t) override;
    std::uint32_t query_get_data(std::uint32_t,std::uint32_t&) override;
    // Glare (pc_glare): copies between the back buffer and render-target surfaces on the
    // GPU, scaled (filter 2: linear), as IDirect3DDevice9::StretchRect without rectangles.
    void stretch_rect(std::uint32_t,const std::int32_t*,std::uint32_t,const std::int32_t*,std::uint32_t) override;
    void readback();
    std::uint64_t gpu_nanoseconds() const;
    std::string device_name() const;
    unsigned presentation_width() const;
    unsigned presentation_height() const;
    // Port enhancements (Options > Settings): the back buffer at any pixel
    // size (the logical PC screen is stretched to it), the 2D layer kept in the
    // centred 4:3 rectangle of a wider back buffer (pretransformed draws, as
    // the Switch device's UI rectangle), and the 3D scene's antialiasing:
    // MSAA (the back buffer drawn multisampled, resolved when the 2D layer
    // starts) or FXAA over it then (finish_scene, PC 42D710; end_frame when no
    // 2D layer came). The setters apply between frames.
    void resize_back_buffer(unsigned width,unsigned height);
    // `full`: the 2D layer spans the whole width as the PC units [-side, 640 + side]
    // (the 16:9 race HUD, enhancements/hud_widescreen.hpp); otherwise it is clipped to 4:3.
    void set_ui_rect(bool on,bool full=false){ui_rect_=on;ui_full_=on&&full;}
    void set_fxaa(bool on){fxaa_=on;}
    void set_msaa(unsigned samples){msaa_=samples==2||samples==4?samples:1;}   // 1, 2 or 4
    // UPSCALING MetalFX (port enhancement): the 3D scene drawn at the back buffer size / `ratio`
    // (1.5 .. 3; 0 or 1: off), FXAA over it, then MetalFX spatial upscaling into the back
    // buffer when the 2D layer starts; the 2D layer stays at full size. No MSAA / FXAA with it.
    void set_metalfx(float ratio){metalfx_ratio_=ratio>1.f?ratio:0.f;}
    bool metalfx_available()const;
    void finish_scene();
    // Direct presentation: the back buffer is drawn into the SDL Metal
    // renderer's pass on the GPU, with no CPU readback or re-upload. Only when
    // SDL renders with this device; otherwise end_frame keeps the readback.
    struct Presenter {void* layer{};void* (*encoder)(void* user){};void* user{};};   // CAMetalLayer, current pass
    bool bind_presenter(const Presenter& presenter);
    bool direct_present()const{return presenter_.layer!=nullptr;}
    void present_to(float x,float y,float width,float height);
    std::uint32_t fxaa_passes{},msaa_resolves{},metalfx_passes{};
private:
    bool shade_cached_vertex(std::uint32_t,std::int32_t,const platform::pc_shader::V4*,Vertex&);
    void raster(const Vertex*,unsigned) override;
    void flush();
    struct Impl;
    std::unique_ptr<Impl> metal_;
    std::vector<Vertex> batch_;
    std::vector<Vertex> vertex_cache_;
    std::vector<std::uint32_t> vertex_generation_;
    std::uint32_t generation_{};
    bool native_vertices_{};
    std::uint32_t native_type_{},native_start_{},native_count_{};
    std::int32_t native_base_{};
    std::vector<bool> buffer_dirty_;
    unsigned msaa_{1};
    bool msaa_live_{};   // the back buffer is the multisampled scene target (begin_frame .. finish_scene)
    float metalfx_ratio_{};
    bool metalfx_live_{};   // the back buffer is the reduced MetalFX scene target (begin_frame .. finish_scene)
    // The pixel size of the target the back buffer's draws land in: the reduced scene while MetalFX is live.
    unsigned target_width()const;
    unsigned target_height()const;
    Presenter presenter_{};
    bool ui_rect_{},ui_full_{},fxaa_{},scene_finished_{},batch_rhw_{};
    bool layer_2d_{};   // the 2D layer started (finish_scene): pretransformed draws before it belong to the 3D scene
    bool ui_draw()const{return (enhancements::ui_layer_full_frame()||(ui_rect_&&(layer_2d_||enhancements::ui_layer_flush())))&&colour_target_==BackBuffer;}
    // The full-width 2D layer for a pretransformed draw over the whole PC screen: PC units added on each side.
    float ui_side()const;   // batch_rhw_: the batch came from pretransformed vertices
};
}
