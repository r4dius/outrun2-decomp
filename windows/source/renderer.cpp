// The Windows renderer: one implementation per graphics API (renderer_backend.inc,
// compiled by renderer_d3d11.cpp, renderer_vulkan.cpp and renderer_d3d12.cpp), selected at launch.
#include "renderer.hpp"
#ifdef OR2_WINDOWS_VULKAN
#include "render/vulkan/vk_api.hpp"
#endif
#ifdef OR2_WINDOWS_D3D12
#include "render/d3d12/d3d12_context.hpp"
#endif
#include "native_window.hpp"
#include "render/d3d11/d3d11_display.hpp"
#include "pc_device_proxy.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "render/d3d9_relay.hpp"
#include "render/typed_policy.hpp"
#include <cstdio>
#include <exception>
#include <optional>
namespace outrun::windows_runtime {
// The backend entry points (same signatures as the windows_renderer_* functions).
#define OR2_RENDERER_DECLARE(ns) namespace ns { \
    bool renderer_frame_generation_available(const WindowsRenderer&); \
    unsigned renderer_dlss_generation_max(const WindowsRenderer&); \
    std::vector<enhancements::FsrVersion> renderer_fsr_versions(const WindowsRenderer&); \
    bool renderer_set_fsr(WindowsRenderer&,const enhancements::FsrSettings&); \
    void renderer_set_fsr_camera(WindowsRenderer&,float,float,float,bool); \
    void renderer_set_video(WindowsRenderer&,unsigned,unsigned,bool,unsigned,bool); \
    void renderer_scene_to_frame(WindowsRenderer&); \
    bool renderer_attach_frontend_sprites(WindowsRenderer&,platform::FrontendSprites&); \
    void renderer_set_pc_sprites(WindowsRenderer&,bool); \
    void renderer_set_pc_text(WindowsRenderer&,bool); \
    bool renderer_initialize(WindowsRenderer&,const char*,std::string&,const std::vector<std::uint8_t>*,const char*,const char*,const char*); \
    bool renderer_set_frontend_glyphs(WindowsRenderer&,const std::vector<platform::FrontendGlyph>&); \
    bool renderer_set_frontend_images(WindowsRenderer&,const std::vector<platform::FrontendListImage>&); \
    bool renderer_set_frontend_icons(WindowsRenderer&,const std::vector<platform::FrontendWindowIcon>&); \
    bool renderer_set_frontend_game_backdrop(WindowsRenderer&,bool); \
    const platform::FrontendFontPack* renderer_frontend_fonts(const WindowsRenderer&); \
    bool renderer_set_frontend_visible(WindowsRenderer&,bool); \
    bool renderer_set_movie_frame(WindowsRenderer&,const std::uint8_t*,unsigned,unsigned); \
    bool renderer_set_start_loading_visible(WindowsRenderer&,bool); \
    bool renderer_set_start_loading_scene(WindowsRenderer&,std::uint32_t); \
    bool renderer_set_frontend_token(WindowsRenderer&,std::uint32_t); \
    bool renderer_set_frontend_overlay(WindowsRenderer&,std::uint32_t,float); \
    platform::PcD3D9Device* renderer_pc_device(WindowsRenderer&); \
    platform::PcSoftD3D9Device* renderer_soft_device(WindowsRenderer&); \
    render::D3D9Relay* renderer_relay(WindowsRenderer&); \
    bool renderer_set_pc_scene(WindowsRenderer&,std::function<void()>); \
    std::string renderer_pc_error(const WindowsRenderer&); \
    bool renderer_draw(WindowsRenderer&); \
    WindowsRendererStats renderer_stats(const WindowsRenderer&); \
    void renderer_shutdown(WindowsRenderer&);     void renderer_settle(const WindowsRenderer&); }
OR2_RENDERER_DECLARE(d3d11_backend)
#ifdef OR2_WINDOWS_VULKAN
OR2_RENDERER_DECLARE(vulkan_backend)
#define OR2_VULKAN_CASE(r,call) (r).api==RenderApi::Vulkan?vulkan_backend::call:
#else
#define OR2_VULKAN_CASE(r,call)
#endif
#ifdef OR2_WINDOWS_D3D12
OR2_RENDERER_DECLARE(d3d12_backend)
#define OR2_D3D12_CASE(r,call) (r).api==RenderApi::D3D12?d3d12_backend::call:
#else
#define OR2_D3D12_CASE(r,call)
#endif
#define OR2_DISPATCH(r,call) (OR2_VULKAN_CASE(r,call) OR2_D3D12_CASE(r,call) d3d11_backend::call)
#undef OR2_RENDERER_DECLARE
const char* render_api_name(RenderApi api){return api==RenderApi::Vulkan?"Vulkan":api==RenderApi::D3D12?"Direct3D 12":"Direct3D 11";}
const char* render_api_key(RenderApi api){return api==RenderApi::Vulkan?"vulkan":api==RenderApi::D3D12?"d3d12":"d3d11";}
std::vector<RenderApi> render_apis_available(){
    std::vector<RenderApi> apis;
#ifdef OR2_WINDOWS_VULKAN
    // Vulkan when the system has a loader (vulkan-1.dll); the device is checked at start.
    try{render::vulkan::load_global();apis.push_back(RenderApi::Vulkan);}catch(const std::exception&){}
#endif
    if(render::typed::native_renderer_required)return apis;
#ifdef OR2_WINDOWS_D3D12
    // Direct3D 12 when an adapter creates a feature level 11.0 device.
    if(render::d3d12::available())apis.push_back(RenderApi::D3D12);
#endif
    apis.push_back(RenderApi::D3D11);
    return apis;
}
// What the renderer was given that outlives a frame: a live API switch
// (windows_renderer_switch_api) gives it again to the new API's renderer.
struct RendererState {
    bool initialized{};std::string frontend,shared_ui,font,image;bool has_frontend{},has_shared_ui{},has_font{},has_image{};
    const std::vector<std::uint8_t>* start_loading{};
    platform::FrontendSprites* sprites{};
    std::optional<bool> pc_sprites,pc_text,frontend_visible,backdrop,loading_visible;
    std::optional<std::uint32_t> loading_scene,frontend_token;
    std::optional<std::pair<std::uint32_t,float>> overlay;
    struct Video {unsigned width,height;bool widescreen;unsigned msaa;bool fxaa;};std::optional<Video> video;
    std::optional<enhancements::FsrSettings> fsr;
    std::function<void()> scene;bool has_scene{};
    std::unique_ptr<PcDeviceProxy> device;   // the game's device: fixed address over the API's
};
namespace {
RendererState& state(WindowsRenderer& r){if(!r.state)r.state=std::make_shared<RendererState>();return *r.state;}
const char* path_or_null(bool has,const std::string& s){return has?s.c_str():nullptr;}
// Calls that change or query the API's device or display directly: the last race frame's
// present, pipelined on the render thread, finishes first.
void settle(const WindowsRenderer& r){OR2_DISPATCH(r,renderer_settle(r));}
}
bool windows_renderer_frame_generation_available(const WindowsRenderer& r){return OR2_DISPATCH(r,renderer_frame_generation_available(r));}
unsigned windows_renderer_dlss_generation_max(const WindowsRenderer& r){return OR2_DISPATCH(r,renderer_dlss_generation_max(r));}
std::vector<enhancements::FsrVersion> windows_renderer_fsr_versions(const WindowsRenderer& r){return OR2_DISPATCH(r,renderer_fsr_versions(r));}
bool windows_renderer_set_fsr(WindowsRenderer& r,const enhancements::FsrSettings& s){settle(r);state(r).fsr=s;return OR2_DISPATCH(r,renderer_set_fsr(r,s));}
void windows_renderer_set_fsr_camera(WindowsRenderer& r,float near_z,float far_z,float fov,bool cut){OR2_DISPATCH(r,renderer_set_fsr_camera(r,near_z,far_z,fov,cut));}
void windows_renderer_set_video(WindowsRenderer& r,unsigned width,unsigned height,bool widescreen,unsigned msaa,bool fxaa){
    settle(r);
    state(r).video=RendererState::Video{width,height,widescreen,msaa,fxaa};OR2_DISPATCH(r,renderer_set_video(r,width,height,widescreen,msaa,fxaa));}
void windows_renderer_scene_to_frame(WindowsRenderer& r){OR2_DISPATCH(r,renderer_scene_to_frame(r));}
bool windows_renderer_attach_frontend_sprites(WindowsRenderer& r,platform::FrontendSprites& sprites){
    const bool ok=OR2_DISPATCH(r,renderer_attach_frontend_sprites(r,sprites));if(ok)state(r).sprites=&sprites;return ok;}
void windows_renderer_set_pc_sprites(WindowsRenderer& r,bool on){state(r).pc_sprites=on;OR2_DISPATCH(r,renderer_set_pc_sprites(r,on));}
void windows_renderer_set_pc_text(WindowsRenderer& r,bool on){state(r).pc_text=on;OR2_DISPATCH(r,renderer_set_pc_text(r,on));}
bool windows_renderer_initialize(WindowsRenderer& r,const char* frontend_path,std::string& error,
                         const std::vector<std::uint8_t>* start_loading,const char* shared_ui_path,
                         const char* font_path,const char* image_path){
    if(render::typed::native_renderer_required)r.api=RenderApi::Vulkan;
    settle(r);auto& s=state(r);
    s.has_frontend=frontend_path;s.frontend=frontend_path?frontend_path:"";s.has_shared_ui=shared_ui_path;s.shared_ui=shared_ui_path?shared_ui_path:"";
    s.has_font=font_path;s.font=font_path?font_path:"";s.has_image=image_path;s.image=image_path?image_path:"";s.start_loading=start_loading;
    s.initialized=OR2_DISPATCH(r,renderer_initialize(r,frontend_path,error,start_loading,shared_ui_path,font_path,image_path));
    return s.initialized;
}
bool windows_renderer_set_frontend_glyphs(WindowsRenderer& r,const std::vector<platform::FrontendGlyph>& g){return OR2_DISPATCH(r,renderer_set_frontend_glyphs(r,g));}
bool windows_renderer_set_frontend_images(WindowsRenderer& r,const std::vector<platform::FrontendListImage>& i){return OR2_DISPATCH(r,renderer_set_frontend_images(r,i));}
bool windows_renderer_set_frontend_icons(WindowsRenderer& r,const std::vector<platform::FrontendWindowIcon>& i){return OR2_DISPATCH(r,renderer_set_frontend_icons(r,i));}
bool windows_renderer_set_frontend_game_backdrop(WindowsRenderer& r,bool v){state(r).backdrop=v;return OR2_DISPATCH(r,renderer_set_frontend_game_backdrop(r,v));}
const platform::FrontendFontPack* windows_renderer_frontend_fonts(const WindowsRenderer& r){return OR2_DISPATCH(r,renderer_frontend_fonts(r));}
bool windows_renderer_set_frontend_visible(WindowsRenderer& r,bool v){state(r).frontend_visible=v;return OR2_DISPATCH(r,renderer_set_frontend_visible(r,v));}
bool windows_renderer_set_movie_frame(WindowsRenderer& r,const std::uint8_t* rgba,unsigned width,unsigned height){return OR2_DISPATCH(r,renderer_set_movie_frame(r,rgba,width,height));}
bool windows_renderer_set_start_loading_visible(WindowsRenderer& r,bool v){const bool ok=OR2_DISPATCH(r,renderer_set_start_loading_visible(r,v));if(ok)state(r).loading_visible=v;return ok;}
bool windows_renderer_set_start_loading_scene(WindowsRenderer& r,std::uint32_t scene){const bool ok=OR2_DISPATCH(r,renderer_set_start_loading_scene(r,scene));if(ok)state(r).loading_scene=scene;return ok;}
bool windows_renderer_set_frontend_token(WindowsRenderer& r,std::uint32_t token){const bool ok=OR2_DISPATCH(r,renderer_set_frontend_token(r,token));if(ok)state(r).frontend_token=token;return ok;}
bool windows_renderer_set_frontend_overlay(WindowsRenderer& r,std::uint32_t token,float frame){
    const bool ok=OR2_DISPATCH(r,renderer_set_frontend_overlay(r,token,frame));if(ok)state(r).overlay=std::make_pair(token,frame);return ok;}
platform::PcD3D9Device* windows_renderer_pc_device(WindowsRenderer& r){
    auto* device=OR2_DISPATCH(r,renderer_pc_device(r));if(!device)return nullptr;
    auto& s=state(r);
    if(!s.device)s.device=std::make_unique<PcDeviceProxy>(*device);else s.device->set_inner(*device);
    return s.device.get();
}
bool windows_renderer_set_pc_scene(WindowsRenderer& r,std::function<void()> scene){
    auto& s=state(r);s.scene=scene;s.has_scene=true;return OR2_DISPATCH(r,renderer_set_pc_scene(r,std::move(scene)));}
platform::PcSoftD3D9Device* windows_renderer_api_device(WindowsRenderer& r){settle(r);return OR2_DISPATCH(r,renderer_soft_device(r));}
std::string windows_renderer_pc_error(const WindowsRenderer& r){return OR2_DISPATCH(r,renderer_pc_error(r));}
bool windows_renderer_draw(WindowsRenderer& r){return OR2_DISPATCH(r,renderer_draw(r));}
WindowsRendererStats windows_renderer_stats(const WindowsRenderer& r){return OR2_DISPATCH(r,renderer_stats(r));}
void windows_renderer_shutdown(WindowsRenderer& r){OR2_DISPATCH(r,renderer_shutdown(r));}

bool windows_renderer_switch_api(WindowsRenderer& r,RenderApi api,std::string& error){
    if(render::typed::native_renderer_required&&api!=RenderApi::Vulkan){
        error="this build requires the native Vulkan renderer";return false;
    }
    if(api==r.api)return true;
    auto& s=state(r);
    if(!s.initialized||!r.impl){error="the renderer is not running";return false;}
    // The game's D3D9 objects and states wait in a CPU device while no API runs.
    platform::PcSoftD3D9Device park(640u,480u);
    std::unique_ptr<render::D3D9Relay> park_relay;   // the state the render thread's relay answers the game with
    if(auto* old_relay=OR2_DISPATCH(r,renderer_relay(r))){
        old_relay->retire_prepared_owners();
        old_relay->drain();park_relay=std::make_unique<render::D3D9Relay>(park);park_relay->adopt_state(*old_relay);
    }
    auto* old=OR2_DISPATCH(r,renderer_soft_device(r));
    if(old)park.adopt(*old);
    const auto previous=r.api;
    std::fprintf(stdout,"Graphics API: switching from %s to %s\n",render_api_name(previous),render_api_name(api));
    OR2_DISPATCH(r,renderer_shutdown(r));
#ifdef OR2_WINDOWS_D3D12
    if(previous==RenderApi::D3D12)render::d3d12::Graphics::get().release_output();   // the window for the next API
#endif
    if(previous==RenderApi::D3D11)render::release_d3d11_output();
    auto start=[&](RenderApi a,std::string& e){
        r.api=a;
#ifdef OR2_WINDOWS_VULKAN
        if(a==RenderApi::Vulkan&&!render::vulkan::Context::has_window())render::vulkan::Context::set_window(vulkan_window());
#endif
        return OR2_DISPATCH(r,renderer_initialize(r,path_or_null(s.has_frontend,s.frontend),e,s.start_loading,
            path_or_null(s.has_shared_ui,s.shared_ui),path_or_null(s.has_font,s.font),path_or_null(s.has_image,s.image)));
    };
    bool switched=start(api,error);
    if(!switched){
        std::fprintf(stdout,"Graphics API: %s failed (%s), %s again\n",render_api_name(api),error.c_str(),render_api_name(previous));
        std::string again;
        if(!start(previous,again)&&previous!=RenderApi::D3D11&&!start(RenderApi::D3D11,again)){error+="; "+again;s.initialized=false;return false;}
    }
    if(auto* soft=OR2_DISPATCH(r,renderer_soft_device(r)))soft->adopt(park);
    if(auto* relay=OR2_DISPATCH(r,renderer_relay(r));relay&&park_relay)relay->adopt_state(*park_relay);
    park_relay.reset();
    auto* now=OR2_DISPATCH(r,renderer_pc_device(r));
    if(now&&s.device)s.device->set_inner(*now);
    // Everything the previous renderer was given, in the order the launch gives it.
    if(s.sprites)(void)OR2_DISPATCH(r,renderer_attach_frontend_sprites(r,*s.sprites));
    if(s.video)OR2_DISPATCH(r,renderer_set_video(r,s.video->width,s.video->height,s.video->widescreen,s.video->msaa,s.video->fxaa));
    if(s.pc_sprites)OR2_DISPATCH(r,renderer_set_pc_sprites(r,*s.pc_sprites));
    if(s.pc_text)OR2_DISPATCH(r,renderer_set_pc_text(r,*s.pc_text));
    if(s.has_scene)(void)OR2_DISPATCH(r,renderer_set_pc_scene(r,s.scene));
    if(s.frontend_visible)(void)OR2_DISPATCH(r,renderer_set_frontend_visible(r,*s.frontend_visible));
    if(s.backdrop)(void)OR2_DISPATCH(r,renderer_set_frontend_game_backdrop(r,*s.backdrop));
    if(s.loading_scene)(void)OR2_DISPATCH(r,renderer_set_start_loading_scene(r,*s.loading_scene));
    if(s.loading_visible)(void)OR2_DISPATCH(r,renderer_set_start_loading_visible(r,*s.loading_visible));
    if(s.frontend_token)(void)OR2_DISPATCH(r,renderer_set_frontend_token(r,*s.frontend_token));
    if(s.overlay)(void)OR2_DISPATCH(r,renderer_set_frontend_overlay(r,s.overlay->first,s.overlay->second));
    // An upscaler this API lacks is left off; the caller offers the new API's list.
    if(s.fsr){auto f=*s.fsr;if(!OR2_DISPATCH(r,renderer_set_fsr(r,f))){f.version=enhancements::FsrVersion::Off;(void)OR2_DISPATCH(r,renderer_set_fsr(r,f));}}
    std::fprintf(stdout,"Graphics API: %s (switched live from %s)\n",render_api_name(r.api),render_api_name(previous));
    return switched;
}
}
