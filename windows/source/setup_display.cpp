#include "setup_display.hpp"
#include "render/d3d11/d3d11_display.hpp"
#ifdef OR2_WINDOWS_VULKAN
#include "render/vulkan/vk_display.hpp"
#endif
#ifdef OR2_WINDOWS_D3D12
#include "render/d3d12/d3d12_display.hpp"
#endif
#include <string>
namespace outrun::windows_runtime {
// The setup screen on the API the game will use: a window keeps one swap chain owner.
struct SetupDisplay::Impl {
    virtual ~Impl()=default;
    virtual bool open(unsigned w,unsigned h,std::string& error)=0;
    virtual void show(const platform::SetupScreen& screen)=0;
};
namespace {
template<class Display> struct DisplayImpl final:SetupDisplay::Impl {
    Display display;
    bool open(unsigned w,unsigned h,std::string& error)override{return display.open(w,h,error);}
    void show(const platform::SetupScreen& screen)override{
        display.clear();
        display.rgba(this,reinterpret_cast<const std::uint8_t*>(screen.pixels()),unsigned(screen.width()),unsigned(screen.height()),
                     0,0,screen.width(),screen.height());
        std::string error;display.present(error);
    }
};
}
SetupDisplay::SetupDisplay(RenderApi api):api_(api){}
SetupDisplay::~SetupDisplay(){close();}
void SetupDisplay::show(const platform::SetupScreen& screen){
    if(!impl_&&!failed_){
#ifdef OR2_WINDOWS_VULKAN
        if(api_==RenderApi::Vulkan)impl_=std::make_unique<DisplayImpl<render::VulkanDisplay>>();else
#endif
#ifdef OR2_WINDOWS_D3D12
        if(api_==RenderApi::D3D12)impl_=std::make_unique<DisplayImpl<render::D3D12Display>>();else
#endif
        impl_=std::make_unique<DisplayImpl<render::D3D11Display>>();
        std::string error;
        if(!impl_->open(unsigned(screen.width()),unsigned(screen.height()),error)){impl_.reset();failed_=true;return;}
    }
    if(impl_)impl_->show(screen);
}
void SetupDisplay::close(){impl_.reset();}
platform::SetupPlatform SetupDisplay::platform(){
    platform::SetupPlatform p;
    p.present=[this](const platform::SetupScreen& s){show(s);};
    p.keep_running=[]{return true;};
    p.exit_hint="Press Enter or Start to exit.";
    return p;
}
}
