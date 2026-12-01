#include "vk_display.hpp"
#include "system/port_fault.hpp"
#include "platform/pc_dds.hpp"
#include "platform/pc_d3d9_state.hpp"
#ifdef OR2_VK_TEST_HOOKS
#include "platform/goal_render_trace.hpp"
#endif
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <stdexcept>
namespace outrun::render {
using namespace vulkan;
using namespace platform::d3d9;
VulkanDisplay::~VulkanDisplay(){if(context_){try{context_->finish();}catch(...){OR2_PORT_FAULT();}images_.clear();output_.reset();}}
bool VulkanDisplay::open(unsigned w,unsigned h,std::string& error){
    try{
#ifdef OR2_PS5_PAYLOAD
        constexpr bool native=true;
#else
        // The game window when the platform gave one (Context::set_window), else off screen.
        const bool native=Context::has_window()
#ifdef OR2_VK_TEST_HOOKS
            &&!vulkan::env("SCREENSHOT_OFFSCREEN")
#endif
            ;
#endif
        unsigned output_width=w,output_height=h;
#ifdef OR2_VK_TEST_HOOKS
        if(!native)if(const char* size=vulkan::env("SCREENSHOT_SIZE")){
            unsigned requested_width{},requested_height{};
            if(std::sscanf(size,"%ux%u",&requested_width,&requested_height)==2&&requested_width>=320&&requested_width<=4096&&requested_height>=240&&requested_height<=2160){
                output_width=requested_width;output_height=requested_height;}
        }
#endif
        context_=std::make_unique<Context>(output_width,output_height,native);width_=w;height_=h;return true;
    }catch(const std::exception& e){OR2_PORT_FAULT();error=e.what();return false;}
}
void VulkanDisplay::clear(){output_=context_->display_target();context_->clear({output_,{}},1,0xff000000,1,0);}
Texture VulkanDisplay::upload(const void* key,const std::uint8_t* rgba,unsigned w,unsigned h,bool update){
    if(!rgba||!w||!h)throw std::runtime_error("Invalid Vulkan display image");
    auto& t=images_[key];const bool fresh=!t||t->width!=w||t->height!=h;
    if(fresh)t=context_->image(w,h);if(fresh||update)context_->upload(t,0,0,rgba,std::size_t(w)*h*4);return t;
}
Texture VulkanDisplay::texels(const void* key,platform::MeshPreviewTextureFormat format,unsigned w,unsigned h,const std::vector<std::uint8_t>& bytes){
    if(auto it=images_.find(key);it!=images_.end())return it->second;
    platform::PcDdsTexture t{};t.width=w;t.height=h;t.levels=1;
    t.format=format==platform::MeshPreviewTextureFormat::bc1?platform::PcDdsTexture::Format::bc1:
        format==platform::MeshPreviewTextureFormat::bc2?platform::PcDdsTexture::Format::bc2:
        format==platform::MeshPreviewTextureFormat::bc3?platform::PcDdsTexture::Format::bc3:platform::PcDdsTexture::Format::rgba8;
    t.faces.resize(1);t.faces[0].push_back({w,h,bytes});const auto rgba=platform::pc_dds_rgba(t,0,0);
    if(rgba.size()!=std::size_t(w)*h*4)throw std::runtime_error("Vulkan display DDS size mismatch");return upload(key,rgba.data(),w,h,false);
}
void VulkanDisplay::draw(const std::array<platform::MeshPreviewVertex,4>& q,const Texture& image,bool blend){
    if(!output_)throw std::runtime_error("Clear Vulkan display before drawing");
    float vertices[6][8];const unsigned order[]{0,1,2,2,3,0};
    for(unsigned k=0;k<6;++k){const auto& v=q[order[k]];vertices[k][0]=v.position[0];vertices[k][1]=v.position[1];
        for(unsigned c=0;c<4;++c)vertices[k][2+c]=v.color[c];vertices[k][6]=v.uv[0];vertices[k][7]=v.uv[1];}
    std::array<Texture,12> textures{};textures[0]=image;std::array<VkSampler,12> samplers{};
    std::array<std::uint32_t,14> sampler{};sampler[1]=sampler[2]=sampler[3]=3;sampler[5]=sampler[6]=2;
    samplers[0]=context_->sampler(sampler,image->levels);const auto descriptors=context_->descriptors({},textures,samplers);
    const auto vertex=context_->allocate(vertices,sizeof vertices);context_->target({output_,{}});
    PipelineState p{};p.layout=1;p.format=output_->format;p.render[RS_CULLMODE]=CULL_NONE;p.render[RS_COLORWRITEENABLE]=15;
    p.render[RS_ALPHABLENDENABLE]=blend;p.render[RS_SRCBLEND]=5;p.render[RS_DESTBLEND]=6;p.render[RS_BLENDOP]=1;
    p.render[RS_SEPARATEALPHABLENDENABLE]=1;p.render[RS_SRCBLENDALPHA]=2;p.render[RS_DESTBLENDALPHA]=6;p.render[RS_BLENDOPALPHA]=1;
    // Both variants (blended overlays, the opaque PC frame) at the first draw on this output, as a
    // warm-up: the one first used later (a race overlay) is then not built during play.
    if(warmed_format_!=output_->format){warmed_format_=output_->format;context_->set_warming(true);
        for(const bool b:{false,true}){auto v=p;v.render[RS_ALPHABLENDENABLE]=b;context_->pipeline(v);}context_->set_warming(false);}
    DrawBindings bindings{};bindings.pipeline=context_->pipeline(p);bindings.descriptors=descriptors;
    // The composed frame keeps its aspect: black bars on an output of another shape.
    float vw=float(output_->width),vh=float(output_->height);
    if(width_&&height_){const float a=float(width_)/float(height_);if(vw>vh*a)vw=vh*a;else vh=vw/a;}
    bindings.viewport={(float(output_->width)-vw)*0.5f,(float(output_->height)-vh)*0.5f,vw,vh,0,1};bindings.scissor={{0,0},{output_->width,output_->height}};
    bindings.vertex_count=1;bindings.vertices[0]=vertex.buffer;bindings.offsets[0]=vertex.offset;
    context_->record_draw(bindings,false,6);
}
void VulkanDisplay::quad(const std::array<platform::MeshPreviewVertex,4>& q,const Texture& texture,unsigned,unsigned){draw(q,texture,true);}
void VulkanDisplay::rectangle(const Texture& texture,int x,int y,int w,int h,bool blend){
    std::array<platform::MeshPreviewVertex,4> q{};const float px[]{float(x),float(x+w),float(x+w),float(x)},py[]{float(y),float(y),float(y+h),float(y+h)};
    for(unsigned k=0;k<4;++k){q[k].position={2*px[k]/width_-1,1-2*py[k]/height_,0};q[k].color={1,1,1,1};q[k].uv={k==1||k==2?1.f:0.f,k>=2?1.f:0.f};}draw(q,texture,blend);
}
void VulkanDisplay::rgba(const void* key,const std::uint8_t* rgba,unsigned w,unsigned h,int x,int y,int ow,int oh){rectangle(upload(key,rgba,w,h,true),x,y,ow,oh,true);}
void VulkanDisplay::pc_frame(const Texture& texture,int x,int y,int w,int h){rectangle(texture,x,y,w,h,false);}
bool VulkanDisplay::present(std::string& error){
    try{
#ifdef OR2_VK_TEST_HOOKS
        // Development captures may use either off-screen rendering or the real
        // window/present path. Never read back an acquired swapchain directly:
        // that would submit it before its transition to PRESENT_SRC_KHR.
        static unsigned frame=0;++frame;
        static const unsigned every=vulkan::env("SCREENSHOT_EVERY")?std::max(1u,unsigned(std::strtoul(vulkan::env("SCREENSHOT_EVERY"),nullptr,10))):1u;
        // OR2_VK_SCREENSHOT_FROM / _TO: only the frames in that range (the file index stays frame / every).
        static const unsigned from=vulkan::env("SCREENSHOT_FROM")?unsigned(std::strtoul(vulkan::env("SCREENSHOT_FROM"),nullptr,10)):0u;
        static const unsigned to=vulkan::env("SCREENSHOT_TO")?unsigned(std::strtoul(vulkan::env("SCREENSHOT_TO"),nullptr,10)):~0u;
        static const bool goal_only=vulkan::env("SCREENSHOT_GOAL_ONLY")!=nullptr;
        const bool capture=(frame-1u)%every==0u&&frame>=from&&frame<=to&&
            (!goal_only||platform::g_goal_render_capture_active.load(std::memory_order_relaxed));
        if(const char* directory=vulkan::env("SCREENSHOT_DIR");directory&&capture){
            std::filesystem::create_directories(directory);char name[48];std::snprintf(name,sizeof name,"/vulkan-%04u.ppm",(frame-1u)/every+1u);
            auto capture_image=output_;
            const bool window=Context::has_window()&&!vulkan::env("SCREENSHOT_OFFSCREEN");
            if(window){capture_image=context_->image(output_->width,output_->height,1,1,output_->format);
                context_->copy(output_,capture_image);context_->present();}
            const auto pixels=context_->readback(capture_image);auto* file=std::fopen((std::string(directory)+name).c_str(),"wb");
            if(!file)throw std::runtime_error("Cannot write Vulkan screenshot");std::fprintf(file,"P6\n%u %u\n255\n",output_->width,output_->height);
            std::vector<std::uint8_t> rgb(pixels.size()/4*3);
            for(std::size_t i=0,j=0;i<pixels.size();i+=4,j+=3)std::memcpy(rgb.data()+j,pixels.data()+i,3);
            const bool written=std::fwrite(rgb.data(),1,rgb.size(),file)==rgb.size();std::fclose(file);
            if(!written)throw std::runtime_error("Cannot complete Vulkan screenshot");
            if(window)return true;
        }
#endif
        context_->present();return true;
    }catch(const std::exception& e){OR2_PORT_FAULT();error=e.what();return false;}
}
}
