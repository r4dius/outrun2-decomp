#include "vita_root.hpp"   // R18s
#include "gl_d3d9.hpp"
#include "gl_display.hpp"
#include "platform/glow_capture.hpp"
#include "platform/pc_dds.hpp"
#include "enhancements/hud_widescreen.hpp"
#include "system/perf.hpp"
#include <vitaGL.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
namespace outrun::vita_runtime {
using namespace platform::d3d9;
using platform::pc_shader::V4;
namespace {
// Diagnostic modes: the CPU time of one draw, added to its kind when the scope ends.
struct DrawTimer {
    std::uint64_t* us;std::uint64_t* count;unsigned kind;std::uint64_t begin;
    DrawTimer(std::uint64_t* u,std::uint64_t* c,unsigned k):us(u),count(c),kind(k),begin(g_vita_debug?sceKernelGetProcessTimeWide():0){}
    ~DrawTimer(){if(g_vita_debug&&kind<4u){us[kind]+=sceKernelGetProcessTimeWide()-begin;++count[kind];}}
};
constexpr std::uint32_t KTexture=5u,KSurface=6u;   // pc_soft_d3d9.cpp object kinds
GLenum compare(std::uint32_t f){
    switch(f){case 1:return GL_NEVER;case 2:return GL_LESS;case 3:return GL_EQUAL;case 4:return GL_LEQUAL;
        case 5:return GL_GREATER;case 6:return GL_NOTEQUAL;case 7:return GL_GEQUAL;default:return GL_ALWAYS;}
}
GLenum blend(std::uint32_t b){
    switch(b){case 1:return GL_ZERO;case 2:return GL_ONE;case 3:return GL_SRC_COLOR;case 4:return GL_ONE_MINUS_SRC_COLOR;
        case 5:return GL_SRC_ALPHA;case 6:return GL_ONE_MINUS_SRC_ALPHA;case 7:return GL_DST_ALPHA;case 8:return GL_ONE_MINUS_DST_ALPHA;
        case 9:return GL_DST_COLOR;case 10:return GL_ONE_MINUS_DST_COLOR;case 11:return GL_SRC_ALPHA_SATURATE;default:return GL_ONE;}
}
GLenum blend_op(std::uint32_t o){
    switch(o){case 2:return GL_FUNC_SUBTRACT;case 3:return GL_FUNC_REVERSE_SUBTRACT;default:return GL_FUNC_ADD;}
}
GLenum stencil_op(std::uint32_t o){
    switch(o){case 2:return GL_ZERO;case 3:return GL_REPLACE;case 4:return GL_INCR;case 5:return GL_DECR;case 6:return GL_INVERT;
        case 7:return GL_INCR_WRAP;case 8:return GL_DECR_WRAP;default:return GL_KEEP;}
}
GLint wrap(std::uint32_t m){
    switch(m){case 2:return GL_MIRRORED_REPEAT;case 3:case 4:case 5:return GL_CLAMP_TO_EDGE;default:return GL_REPEAT;}
}
float unit(float x){return x<0.f?0.f:x>1.f?1.f:x;}
V4 unit(const V4& v){return {unit(v.x),unit(v.y),unit(v.z),unit(v.w)};}
std::uint32_t pack(const V4& c){
    auto b=[](float x){return std::uint32_t(unit(x)*255.f+.5f);};
    return b(c.x)|(b(c.y)<<8)|(b(c.z)<<16)|(b(c.w)<<24);
}
// vitaGL keeps each compiled program in ux0:data/shader_cache (its own cache), so
// a state met again in a later session does not wait for the system compiler.
unsigned compile(GLenum type,const std::string& source,std::string& error){
    // Cg source: the CG shader types (GL_VERTEX_SHADER would run vitaGL's GLSL translator on it).
    const unsigned shader=glCreateShader(type==GL_VERTEX_SHADER?GL_CG_VERTEX_SHADER_EXT:GL_CG_FRAGMENT_SHADER_EXT);
    const char* text=source.c_str();const GLint length=GLint(source.size());
    glShaderSource(shader,1,&text,&length);glCompileShader(shader);
    GLint ok=0;glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if(!ok){char log[1024]{};glGetShaderInfoLog(shader,sizeof log,nullptr,log);error=std::string(log)+"\n"+source;glDeleteShader(shader);return 0;}
    return shader;
}
}
VitaGLD3D9Device::VitaGLD3D9Device(unsigned w,unsigned h):VitaD3D9Device(w,h){resize_back_buffer(w,h);}
VitaGLD3D9Device::~VitaGLD3D9Device(){
    for(auto& [h,t]:textures_)glDeleteTextures(1,&t.id);
    for(auto& [k,t]:surface_targets_){glDeleteFramebuffers(1,&t.fbo);glDeleteRenderbuffers(1,&t.depth);}
    if(back_.fbo){glDeleteFramebuffers(1,&back_.fbo);glDeleteTextures(1,&back_.colour);glDeleteRenderbuffers(1,&back_.depth);}
    for(auto& [k,p]:programs_)glDeleteProgram(p.id);
    for(auto& [k,s]:vertex_shaders_)glDeleteShader(s);
    for(auto& [k,s]:native_vertex_shaders_)glDeleteShader(s);
    for(auto& [k,b]:buffers_)glDeleteBuffers(1,&b.id);
    if(batch_buffer_)glDeleteBuffers(1,&batch_buffer_);
    for(auto b:copy_buffers_)if(b)glDeleteBuffers(1,&b);
    for(auto& [k,q]:gl_queries_)glDeleteQueries(1,&q);
}
void VitaGLD3D9Device::resize_back_buffer(unsigned w,unsigned h){
    vita_trace("device back buffer");
    if(back_.fbo&&back_.width==w&&back_.height==h)return;
    if(back_.fbo){glDeleteFramebuffers(1,&back_.fbo);glDeleteTextures(1,&back_.colour);glDeleteRenderbuffers(1,&back_.depth);}
    back_={};back_.width=w;back_.height=h;
    glGenTextures(1,&back_.colour);glBindTexture(GL_TEXTURE_2D,back_.colour);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,GLsizei(w),GLsizei(h),0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glGenRenderbuffers(1,&back_.depth);glBindRenderbuffer(GL_RENDERBUFFER,back_.depth);
    glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,GLsizei(w),GLsizei(h));
    glGenFramebuffers(1,&back_.fbo);glBindFramebuffer(GL_FRAMEBUFFER,back_.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,back_.colour,0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,back_.depth);
    bound_fbo_=back_.fbo;
}
// The texture goes to the GPU at once; the level data is dropped (only the
// sizes stay for GetLevelDesc), so a loaded stage is held once, by vitaGL.
std::uint32_t VitaGLD3D9Device::create_texture_from_file(const platform::PcTextureFileRequest& q){
    Object o;o.kind=KTexture;std::string error;
    if(!platform::pc_texture_file_parse(q,o.texture,error)){errors.push_back(error);return 0;}   // R102: parsed ahead when it was
    {static unsigned traced=0;if(++traced<=20||g_vita_debug){char t[96];std::snprintf(t,sizeof t,"texture %ux%u levels %u format %d cube %d",o.texture.width,o.texture.height,unsigned(o.texture.faces.empty()?0:o.texture.faces[0].size()),int(o.texture.format),int(o.texture.cube));vita_trace(t);}}
    for(const auto& f:o.texture.faces)for(const auto& l:f)texture_bytes+=l.data.size();
    GlTexture t;t.cube=o.texture.cube;t.width=o.texture.width;t.height=o.texture.height;t.levels=1;
    glGenTextures(1,&t.id);const GLenum target=t.cube?GL_TEXTURE_CUBE_MAP:GL_TEXTURE_2D;glBindTexture(target,t.id);
    using F=platform::PcDdsTexture::Format;
    const GLenum compressed=o.texture.format==F::bc1?GL_COMPRESSED_RGBA_S3TC_DXT1_EXT:o.texture.format==F::bc2?GL_COMPRESSED_RGBA_S3TC_DXT3_EXT:
        o.texture.format==F::bc3?GL_COMPRESSED_RGBA_S3TC_DXT5_EXT:0;
    for(unsigned f=0;f<o.texture.faces.size();++f)for(unsigned l=0;l<o.texture.faces[f].size();++l){
        auto& level=o.texture.faces[f][l];const GLenum face=t.cube?GL_TEXTURE_CUBE_MAP_POSITIVE_X+f:GL_TEXTURE_2D;
        // Level 0 only: vitaGL grows a DXT image for each further level (a reallocation per call) and
        // makes RGBA levels itself with sceGxmTransferDownscale; both crashed Vita3K at the course textures.
        if(l){std::vector<std::uint8_t>().swap(level.data);continue;}
        if(g_vita_debug){char m[96];std::snprintf(m,sizeof m," face %u level %u %ux%u bytes %u",f,l,level.width,level.height,unsigned(level.data.size()));vita_trace(m);}
        if(compressed)glCompressedTexImage2D(face,GLint(l),compressed,GLsizei(level.width),GLsizei(level.height),0,GLsizei(level.data.size()),level.data.data());
        else glTexImage2D(face,GLint(l),GL_RGBA,GLsizei(level.width),GLsizei(level.height),0,GL_RGBA,GL_UNSIGNED_BYTE,level.data.data());
        std::vector<std::uint8_t>().swap(level.data);
    }
    if(g_vita_debug)vita_trace(" texture uploaded");
    // 3 ms per loaded texture: without it Vita3K's OpenGL renderer crashed (a host read of
    // 0xFFFFFFFF) while the race textures loaded; with it, several runs stayed up. Loads only.
    sceKernelDelayThread(3000);
    o.rgba.resize(o.texture.faces.size());
    const auto handle=add_object(std::move(o));   // R18x: the shared handle counter (or the relay's reserved handle)
    textures_[handle]=t;return handle;
}
bool VitaGLD3D9Device::texture_level_size(std::uint32_t handle,std::uint32_t level,std::uint32_t& w,std::uint32_t& h){
    return PcSoftD3D9Device::texture_level_size(handle,level,w,h);
}
// Render-target textures (created empty, PcSoftD3D9Device::empty_texture) get
// their GPU image when first drawn to or sampled.
VitaGLD3D9Device::GlTexture* VitaGLD3D9Device::texture(std::uint32_t handle){
    if(!handle)return nullptr;
    if(auto it=textures_.find(handle);it!=textures_.end())return &it->second;
    auto* o=object(handle);if(!o||o->kind!=KTexture||o->texture.faces.empty())return nullptr;
    GlTexture t;t.cube=o->texture.cube;t.width=o->texture.width;t.height=o->texture.height;t.levels=1;
    if(t.cube&&o->texture.faces.size()==6u){   // the reflection cube: drawn to, so six 2D textures
        t.split=true;glGenTextures(6,t.faces);t.id=t.faces[0];
        for(unsigned f=0;f<6;++f){const auto& level=o->texture.faces[f][0];glBindTexture(GL_TEXTURE_2D,t.faces[f]);
            const void* data=f<o->rgba.size()&&!o->rgba[f].empty()&&!o->rgba[f][0].empty()?o->rgba[f][0].data():nullptr;
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,GLsizei(level.width),GLsizei(level.height),0,GL_RGBA,GL_UNSIGNED_BYTE,data);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);}
        return &(textures_[handle]=t);
    }
    glGenTextures(1,&t.id);const GLenum target=t.cube?GL_TEXTURE_CUBE_MAP:GL_TEXTURE_2D;glBindTexture(target,t.id);
    for(unsigned f=0;f<o->texture.faces.size();++f)for(unsigned l=0;l<1u;++l){   // level 0 only (create_texture_from_file)
        const auto& level=o->texture.faces[f][l];const GLenum face=t.cube?GL_TEXTURE_CUBE_MAP_POSITIVE_X+f:GL_TEXTURE_2D;
        const void* data=f<o->rgba.size()&&l<o->rgba[f].size()&&!o->rgba[f][l].empty()?o->rgba[f][l].data():nullptr;
        glTexImage2D(face,GLint(l),GL_RGBA,GLsizei(level.width),GLsizei(level.height),0,GL_RGBA,GL_UNSIGNED_BYTE,data);
    }
    return &(textures_[handle]=t);
}
void VitaGLD3D9Device::release(std::uint32_t handle){
    if(!object(handle))return;
    const auto kind=object(handle)->kind;
    PcSoftD3D9Device::release(handle);if(object(handle))return;
    if(kind==1u)if(auto it=buffers_.find(handle);it!=buffers_.end()){glDeleteBuffers(1,&it->second.id);buffers_.erase(it);index_ranges_.erase(handle);}
    if(kind==KTexture){
        if(auto it=textures_.find(handle);it!=textures_.end()){if(it->second.split)glDeleteTextures(6,it->second.faces);else glDeleteTextures(1,&it->second.id);textures_.erase(it);}
        for(auto it=surface_targets_.begin();it!=surface_targets_.end();)
            if(std::uint32_t(it->first>>16)==handle){glDeleteFramebuffers(1,&it->second.fbo);glDeleteRenderbuffers(1,&it->second.depth);it=surface_targets_.erase(it);bound_fbo_=~0u;}
            else ++it;
    }
}
void VitaGLD3D9Device::unlock_rect(std::uint32_t handle){
    auto* s=object(handle);const auto parent=s&&s->kind==KSurface?s->parent:0;PcSoftD3D9Device::unlock_rect(handle);
    if(!parent)return;auto* t=texture(parent);s=object(handle);auto* p=object(parent);if(!t||!s||!p)return;
    if(s->level)return;   // the GPU image has level 0 only
    const auto& rgba=p->rgba[s->face][s->level];if(rgba.empty())return;
    if(t->split){glBindTexture(GL_TEXTURE_2D,t->faces[s->face]);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,GLsizei(s->width),GLsizei(s->height),GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());return;}
    const GLenum target=t->cube?GL_TEXTURE_CUBE_MAP:GL_TEXTURE_2D;glBindTexture(target,t->id);
    // The image already exists (texture() made it): the texels are replaced in place (the title movie
    // updates its texture every frame; a new image per frame grew without bound in Vita3K).
    glTexSubImage2D(t->cube?GL_TEXTURE_CUBE_MAP_POSITIVE_X+s->face:GL_TEXTURE_2D,GLint(s->level),0,0,GLsizei(s->width),GLsizei(s->height),GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
}
void VitaGLD3D9Device::set_render_target(std::uint32_t index,std::uint32_t surface){
    if(surface!=colour_target_)flush();
    PcSoftD3D9Device::set_render_target(index,surface);
}
void VitaGLD3D9Device::set_depth_stencil_surface(std::uint32_t surface){
    if(surface!=depth_target_)flush();
    PcSoftD3D9Device::set_depth_stencil_surface(surface);
}
bool VitaGLD3D9Device::ui_draw()const{return ui_rect_&&(layer_2d_||enhancements::ui_layer_flush())&&colour_target_==BackBuffer;}
float VitaGLD3D9Device::ui_side()const{
    if(!ui_full_||!ui_draw()||soft_viewport_.x!=0||soft_viewport_.w!=float(back_width_)||!back_.height)return 0;
    const float s=(float(back_.width)*float(back_height_)/float(back_.height)-float(back_width_))*0.5f;
    return s>0?s:0;
}
void VitaGLD3D9Device::bind_target(bool draw){
    unsigned fbo=back_.fbo;
    if(colour_target_!=BackBuffer){
        auto* s=object(colour_target_);if(!s||!s->parent)throw std::runtime_error("Vita GL: invalid colour surface");
        const std::uint64_t key=(std::uint64_t(s->parent)<<16)|(s->face<<8)|s->level;
        auto it=surface_targets_.find(key);
        if(it==surface_targets_.end()){
            auto* t=texture(s->parent);if(!t)throw std::runtime_error("Vita GL: render target without texture");
            Target r;r.width=s->width;r.height=s->height;
            glGenRenderbuffers(1,&r.depth);glBindRenderbuffer(GL_RENDERBUFFER,r.depth);
            glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,GLsizei(r.width),GLsizei(r.height));
            glGenFramebuffers(1,&r.fbo);glBindFramebuffer(GL_FRAMEBUFFER,r.fbo);
            if(t->split)glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t->faces[s->face],0);
            else glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,t->cube?GL_TEXTURE_CUBE_MAP_POSITIVE_X+s->face:GL_TEXTURE_2D,t->id,GLint(s->level));
            glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,r.depth);
            bound_fbo_=r.fbo;it=surface_targets_.emplace(key,r).first;
        }
        fbo=it->second.fbo;
    }
    if(fbo!=bound_fbo_){glBindFramebuffer(GL_FRAMEBUFFER,fbo);bound_fbo_=fbo;}
    // D3D9 viewport in target pixels; the back buffer may be larger than the PC's 640x480.
    const bool back=colour_target_==BackBuffer;
    float sx=back?float(back_.width)/float(back_width_):1.f,sy=back?float(back_.height)/float(back_height_):1.f,ox=0.f;
    // 16:9: a 2D layer draw keeps the PC's 4:3 in the middle, or spans the width for the race HUD.
    if(draw&&back&&ui_draw()&&batch_rhw_){const float w4=float(back_.height)*4.f/3.f;ox=std::floor((float(back_.width)-w4)*0.5f);sx=w4/float(back_width_);}
    int x=int(std::lround(ox+soft_viewport_.x*sx)),y=int(std::lround(soft_viewport_.y*sy));
    int w=int(std::lround(soft_viewport_.w*sx)),h=int(std::lround(soft_viewport_.h*sy));
    if(draw&&batch_rhw_&&ui_side()>0){x=0;w=int(back_.width);}   // the whole width: PC units [-side, 640 + side]
    std::int32_t zn,zf;std::memcpy(&zn,&soft_viewport_.min_z,4);std::memcpy(&zf,&soft_viewport_.max_z,4);
    const std::array<std::int32_t,6> viewport{x,y,w,h,zn,zf};
    if(applied_viewport_valid_&&viewport==applied_viewport_)return;
    applied_viewport_=viewport;applied_viewport_valid_=true;
    glViewport(x,y,w,h);glScissor(x,y,w,h);glEnable(GL_SCISSOR_TEST);
    glDepthRangef(soft_viewport_.min_z,soft_viewport_.max_z);
}
void VitaGLD3D9Device::clear(std::uint32_t flags,std::uint32_t colour,float z,std::uint32_t stencil){
    flush();bind_target();
    if(g_vita_debug==10u&&(frame_index_%150u==0u||((flags&2u)&&z!=1.f))){char t[140];std::snprintf(t,sizeof t,"clear flags=%x colour=%08x z=%.2f target=%x depth=%x vpz=%.2f..%.2f",flags,colour,z,colour_target_,depth_target_,soft_viewport_.min_z,soft_viewport_.max_z);vita_trace(t);}
    GLbitfield bits=0;
    if(flags&1u){glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        glClearColor(float((colour>>16)&255)/255.f,float((colour>>8)&255)/255.f,float(colour&255)/255.f,float(colour>>24)/255.f);bits|=GL_COLOR_BUFFER_BIT;}
    // D3D9 clears to z itself, whatever the viewport's MinZ / MaxZ; vitaGL's clear goes through the
    // depth range (a 0..0 viewport cleared the menus' depth to 0: no car-select car).
    if((flags&2u)&&depth_target_){glDepthRangef(0.f,1.f);glDepthMask(GL_TRUE);glClearDepthf(z);bits|=GL_DEPTH_BUFFER_BIT;}
    if((flags&4u)&&depth_target_){glStencilMask(0xff);glClearStencil(GLint(stencil&255));bits|=GL_STENCIL_BUFFER_BIT;}
    if(bits)glClear(bits);
    invalidate_gl_state();
}
void VitaGLD3D9Device::stretch_rect(std::uint32_t src,const std::int32_t* src_rect,std::uint32_t dst,const std::int32_t* dst_rect,std::uint32_t filter){
    if(src==dst)return;
    if(src_rect||dst_rect){errors.push_back("StretchRect: rectangles are not supported");return;}
    flush();
    struct Side {unsigned fbo{},w{},h{};};
    auto side=[this](std::uint32_t handle)->Side{
        if(handle==BackBuffer)return {back_.fbo,back_.width,back_.height};
        const auto saved=colour_target_;colour_target_=handle;   // the surface's framebuffer
        Side r{};try{bind_target();r={bound_fbo_,object(handle)->width,object(handle)->height};}catch(...){}
        colour_target_=saved;return r;};
    const auto a=side(src),b=side(dst);
    if(!a.fbo||!b.fbo){errors.push_back("StretchRect: not a colour surface");return;}
    glBindFramebuffer(GL_READ_FRAMEBUFFER,a.fbo);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,b.fbo);
    glDisable(GL_SCISSOR_TEST);
    const bool arcade=filter==platform::ArcadeGlowFilter;
    const auto uv=arcade?platform::ArcadeGlowReduce:platform::GlowSampleRect{0,0,1,1};
    glBlitFramebuffer(platform::glow_sample_pixel(uv.x,a.w),platform::glow_sample_pixel(1.f-uv.y-uv.height,a.h),
                      platform::glow_sample_pixel(uv.x+uv.width,a.w),platform::glow_sample_pixel(1.f-uv.y,a.h),
                      0,0,GLint(b.w),GLint(b.h),GL_COLOR_BUFFER_BIT,filter==2u||arcade?GL_LINEAR:GL_NEAREST);
    bound_fbo_=~0u;invalidate_gl_state();
}
void VitaGLD3D9Device::query_issue(std::uint32_t handle,std::uint32_t flags){
    if(handle<QueryBase||handle-QueryBase>=queries_.size())return;
    flush();
    auto& id=gl_queries_[handle];if(!id)glGenQueries(1,&id);
    if(flags&2u){if(active_query_&&active_query_!=handle)glEndQuery(GL_SAMPLES_PASSED);
        glBeginQuery(GL_SAMPLES_PASSED,id);active_query_=handle;query_pending_[handle]=true;}
    if((flags&1u)&&active_query_==handle){glEndQuery(GL_SAMPLES_PASSED);active_query_=0;}
}
std::uint32_t VitaGLD3D9Device::query_get_data(std::uint32_t handle,std::uint32_t& samples){
    samples=0;if(handle<QueryBase||handle-QueryBase>=queries_.size())return 1;
    auto it=gl_queries_.find(handle);if(it==gl_queries_.end()||!query_pending_[handle])return 0;   // never issued: complete, 0 samples
    if(active_query_==handle)return 1;
    GLuint ready=0;glGetQueryObjectuiv(it->second,GL_QUERY_RESULT_AVAILABLE,&ready);if(!ready)return 1;
    GLuint result=0;glGetQueryObjectuiv(it->second,GL_QUERY_RESULT,&result);samples=result;return 0;
}
// The display binds the screen between frames: the cached framebuffer binding is stale.
void VitaGLD3D9Device::begin_frame(){layer_2d_=false;batch_.clear();bound_fbo_=~0u;enabled_attributes_=0xffffu;invalidate_gl_state();++frame_index_;}   // the display drew in between
void VitaGLD3D9Device::end_frame(){
    flush();
    if(g_vita_debug&&frame_index_%60u==0u){
        char t[240];std::snprintf(t,sizeof t,"draw cpu per frame: gpu-vs %.2fms/%llu cpu-vs %.2fms/%llu up %.2fms/%llu points %.2fms/%llu",
            double(draw_us_[0])/60000.,(unsigned long long)(draw_count_[0]/60u),double(draw_us_[1])/60000.,(unsigned long long)(draw_count_[1]/60u),
            double(draw_us_[2])/60000.,(unsigned long long)(draw_count_[2]/60u),double(draw_us_[3])/60000.,(unsigned long long)(draw_count_[3]/60u));
        vita_trace(t);for(unsigned k=0;k<4u;++k)draw_us_[k]=draw_count_[k]=0;}
    if(g_vita_debug==2u){glBindFramebuffer(GL_FRAMEBUFFER,back_.fbo);bound_fbo_=back_.fbo;glDisable(GL_SCISSOR_TEST);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);invalidate_gl_state();}
    // Any diagnostic mode: the PC picture every 300 frames to ux0:app/ORUN20060/vita-frame-N.ppm (10 at most).
    static unsigned frames=0;
    if(g_vita_debug&&++frames%300u==0u&&frames<=3000u){
        glBindFramebuffer(GL_FRAMEBUFFER,back_.fbo);bound_fbo_=back_.fbo;
        std::vector<std::uint8_t> pixels(std::size_t(back_.width)*back_.height*4u);
        glReadPixels(0,0,GLsizei(back_.width),GLsizei(back_.height),GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        char name[96];std::snprintf(name,sizeof name,"%s/vita-frame-%u.ppm",vita_root(),frames/300u);
        if(std::FILE* f=std::fopen(name,"wb")){
            std::fprintf(f,"P6\n%u %u\n255\n",back_.width,back_.height);
            for(std::size_t k=0;k<pixels.size();k+=4)std::fwrite(&pixels[k],1,3,f);
            std::fclose(f);}
        vita_trace(name);
    }
}
// Transformed vertices to triangles in D3D9 clip space (pretransformed XYZRHW
// pixels too), with the D3D9 half-pixel offset, as the Vulkan device does.
void VitaGLD3D9Device::raster(const Vertex* vertices,unsigned count){
    if(count<3)return;batch_rhw_=pretransformed_;
    const float side=pretransformed_?ui_side():0.f;
    auto push=[&](const Vertex& source){auto v=source;
        if(pretransformed_){const float w=1.f/v.pos[3];v.pos[0]=(2*(v.pos[0]+.5f-(soft_viewport_.x-side))/(soft_viewport_.w+2*side)-1)*w;
            v.pos[1]=(1-2*(v.pos[1]+.5f-soft_viewport_.y)/soft_viewport_.h)*w;v.pos[2]*=w;v.pos[3]=w;}
        else{v.pos[0]+=v.pos[3]/soft_viewport_.w;v.pos[1]-=v.pos[3]/soft_viewport_.h;}
        batch_.push_back(v);};
    for(unsigned i=1;i+1<count;++i){push(vertices[0]);push(vertices[i]);push(vertices[i+1]);++triangles_drawn;}
}
void VitaGLD3D9Device::clipped_triangle(const Vertex& a,const Vertex& b,const Vertex& c){
    auto inside=[](const Vertex& v){return v.pos[2]>=0.f&&v.pos[3]-v.pos[2]>=0.f&&v.pos[3]>1e-6f;};
    if(inside(a)&&inside(b)&&inside(c)){const Vertex vertices[]{a,b,c};raster(vertices,3);return;}
    Vertex first[8],second[8];first[0]=a;first[1]=b;first[2]=c;
    auto* polygon=first;auto* output=second;unsigned count=3;
    auto lerp=[](const Vertex& p,const Vertex& q,float t){Vertex r;
        for(unsigned i=0;i<4;++i)r.pos[i]=p.pos[i]+(q.pos[i]-p.pos[i])*t;
        for(unsigned i=0;i<2;++i)r.d[i]=platform::pc_shader::lrp(platform::pc_shader::v4(t),q.d[i],p.d[i]);
        for(unsigned i=0;i<8;++i)r.t[i]=platform::pc_shader::lrp(platform::pc_shader::v4(t),q.t[i],p.t[i]);
        r.fog=p.fog+(q.fog-p.fog)*t;return r;};
    for(unsigned plane=0;plane<2;++plane){
        unsigned written=0;
        for(unsigned i=0;i<count;++i){const auto& p=polygon[i];const auto& q=polygon[(i+1)%count];
            const float dp=plane==0?p.pos[2]:p.pos[3]-p.pos[2],dq=plane==0?q.pos[2]:q.pos[3]-q.pos[2];
            if(dp>=0.f)output[written++]=p;
            if((dp>=0.f)!=(dq>=0.f))output[written++]=lerp(p,q,dp/(dp-dq));
        }
        count=written;std::swap(polygon,output);if(count<3)return;
    }
    for(unsigned i=0;i<count;++i)if(!(polygon[i].pos[3]>1e-6f))return;
    raster(polygon,count);
}
std::uint32_t VitaGLD3D9Device::draw_indexed_primitive(std::uint32_t type,std::int32_t base,std::uint32_t min,std::uint32_t vertices,std::uint32_t start,std::uint32_t count){
    DrawTimer timer(draw_us_,draw_count_,4u);   // the kind is set once the path is known
    batch_.clear();
    ++native_rejects[8];
    auto* ib=object(indices);if(!ib){++native_rejects[9];return 1;}
    const std::size_t total=type==5?std::size_t(count)+2:type==4?std::size_t(count)*3:0;
    if(!total||(std::size_t(start)+total)*2>ib->bytes.size()){++native_rejects[10];return 1;}
    note_dip_state(count);if(hash_draws)hash_draw(1,{type,std::uint32_t(base),min,vertices,start,count});
    if(count_only||!count){++native_rejects[11];return 0;}
    auto* decl=object(declaration);auto* vs=object(vertex_shader);if(!decl||!vs||vs->kind!=3){++native_rejects[0];return 1;}
    timer.kind=0u;if(draw_native(type,base,start,count))return 0;
    timer.kind=1u;
    // Streams and input registers resolved and constants copied once per draw;
    // the vertex shader runs once per index of the draw (cached by index).
    struct Input {const std::vector<std::uint8_t>* bytes{};std::size_t offset{};std::uint32_t stride{},type{},registers{};};
    std::vector<Input> inputs;
    for(const auto& e:decl->elements){
        if(e.stream==platform::PcDeclEndStream)break;
        const auto& stream=streams.at(e.stream);auto* buffer=object(stream.buffer);if(!buffer)return 1;
        std::uint32_t registers=0;
        for(const auto& input:vs->program.inputs)if(input.usage==e.usage&&input.usage_index==e.usage_index){if(input.reg>=16)return 1;registers|=1u<<input.reg;}
        inputs.push_back({&buffer->bytes,std::size_t(stream.offset)+e.offset,stream.stride,e.type,registers});
    }
    static std::array<V4,256> constants;
    for(unsigned i=0;i<256;++i)constants[i]={vs_constants[i][0],vs_constants[i][1],vs_constants[i][2],vs_constants[i][3]};
    if(indexed_vertices_.empty()){indexed_vertices_.resize(65536);vertex_epochs_.resize(65536);}
    if(++vertex_epoch_==0){std::fill(vertex_epochs_.begin(),vertex_epochs_.end(),0);vertex_epoch_=1;}
    auto index=[&](std::size_t k){std::uint16_t i;std::memcpy(&i,ib->bytes.data()+k*2,2);return i;};
    auto shade=[&](std::uint16_t i,Vertex& out){
        platform::pc_shader::VsState state;state.C=constants.data();for(auto& v:state.V)v={0,0,0,1};
        const auto address=std::int64_t(base)+i;if(address<0)return false;
        for(const auto& binding:inputs){
            const auto at=std::uint64_t(address)*binding.stride+binding.offset;
            const unsigned need=binding.type<=3?4u*(binding.type+1):4u;
            if(at>binding.bytes->size()||need>binding.bytes->size()-at)return false;
            if(!binding.registers)continue;
            const auto* data=binding.bytes->data()+std::size_t(at);V4 value{0,0,0,1};
            if(binding.type<=3)std::memcpy(&value,data,need);
            else if(binding.type==4)value={data[2]/255.f,data[1]/255.f,data[0]/255.f,data[3]/255.f};
            else if(binding.type==5)value={float(data[0]),float(data[1]),float(data[2]),float(data[3])};
            for(unsigned mask=binding.registers;mask;mask&=mask-1)state.V[unsigned(__builtin_ctz(mask))]=value;
        }
        platform::pc_shader_run_vs(vs->program,state);std::memcpy(out.pos,&state.oPos,16);
        out.d[0]=unit(state.oD[0]);out.d[1]=unit(state.oD[1]);
        for(unsigned k=0;k<8;++k)out.t[k]=state.oT[k];
        out.fog=unit(state.oFog.x);return true;};
    auto vertex=[&](std::uint16_t i)->const Vertex*{
        if(vertex_epochs_[i]!=vertex_epoch_){
            if(!shade(i,indexed_vertices_[i]))return nullptr;
            vertex_epochs_[i]=vertex_epoch_;
        }return &indexed_vertices_[i];};
    batch_.reserve(std::size_t(count)*3);
    OR2_PERF_ZONE("vita CPU vertex shader (indexed)");
    for(std::uint32_t p=0;p<count;++p){
        const auto at=std::size_t(start)+(type==5?p:std::size_t(p)*3);
        auto a=index(at),b=index(at+1),c=index(at+2);if(type==5&&(p&1))std::swap(a,b);
        const auto* va=vertex(a);const auto* vb=vertex(b);const auto* vc=vertex(c);
        if(!va||!vb||!vc)return 1;
        pretransformed_=false;clipped_triangle(*va,*vb,*vc);
    }
    flush();return 0;
}
void VitaGLD3D9Device::draw_primitive_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    DrawTimer timer(draw_us_,draw_count_,type==1u?3u:2u);
    batch_.clear();
    if(type==1){
        // Point sprites (particles 41A6F0 / 41AE40): quads, as the Vulkan device draws them.
        if(!data||!count||count_only)return;
        if(fvf_!=0x42||stride<16||vertex_shader){errors.push_back("Vita point sprite: unsupported vertex layout");return;}
        const auto wvp=transform_wvp();
        auto transform=[](const float* v,const std::array<float,16>& m){std::array<float,4> out{};
            for(unsigned k=0;k<4;++k)out[k]=v[0]*m[k]+v[1]*m[4+k]+v[2]*m[8+k]+v[3]*m[12+k];return out;};
        const float minimum=f(render[155]),maximum=render[166]?f(render[166]):64.f;
        const auto* bytes=static_cast<const std::uint8_t*>(data);pretransformed_=false;
        for(unsigned i=0;i<count;++i){
            float xyz[4]{0,0,0,1};std::uint32_t colour;
            std::memcpy(xyz,bytes+std::size_t(i)*stride,12);std::memcpy(&colour,bytes+std::size_t(i)*stride+12,4);
            const auto clip=transform(xyz,wvp);
            if(!(clip[3]>0)||clip[2]<0||clip[2]>clip[3]||std::abs(clip[0])>clip[3]||std::abs(clip[1])>clip[3])continue;
            float size=render[154]?f(render[154]):1.f;
            if(render[157]){const auto world=transform(xyz,transform_world);const auto eye=transform(world.data(),transform_view);
                const float distance=std::sqrt(eye[0]*eye[0]+eye[1]*eye[1]+eye[2]*eye[2]);
                const float denominator=f(render[158])+f(render[159])*distance+f(render[160])*distance*distance;
                size=denominator>0?soft_viewport_.h*size/std::sqrt(denominator):maximum;}
            if(!std::isfinite(size))continue;
            size=std::clamp(size,minimum,maximum);
            const float dx=size*clip[3]/soft_viewport_.w,dy=size*clip[3]/soft_viewport_.h;
            Vertex q[4]{};
            for(unsigned k=0;k<4;++k){auto& v=q[k];std::copy(clip.begin(),clip.end(),v.pos);
                v.pos[0]+=(k&1)?dx:-dx;v.pos[1]+=(k&2)?-dy:dy;
                v.d[0]={float((colour>>16)&255)/255.f,float((colour>>8)&255)/255.f,float(colour&255)/255.f,float(colour>>24)/255.f};v.fog=1;
                for(auto& uv:v.t)uv=render[156]?V4{float(k&1),float((k>>1)&1),0,1}:V4{0,0,0,1};}
            const Vertex a[]{q[0],q[1],q[2]},b[]{q[2],q[1],q[3]};raster(a,3);raster(b,3);
        }
        const auto cull=render[RS_CULLMODE];render[RS_CULLMODE]=CULL_NONE;
        try{flush();}catch(...){render[RS_CULLMODE]=cull;throw;}
        render[RS_CULLMODE]=cull;return;
    }
    // The CPU vertex path costs a few microseconds a vertex here: a draw through a vertex shader goes
    // to the GPU like the indexed draws, and a fixed-function one entirely off screen is dropped first.
    if(!hash_draws&&data&&count&&!count_only&&targets_consistent()){
        if(draw_native_up(type,count,data,stride)){timer.kind=0u;return;}
        if(up_offscreen(type,count,data,stride))return;
    }
    const std::uint64_t up_begin=g_vita_debug?sceKernelGetProcessTimeWide():0;
    {OR2_PERF_ZONE("vita CPU vertices (user pointer)");PcSoftD3D9Device::draw_primitive_up(type,count,data,stride);}
    const std::uint64_t up_raster=g_vita_debug?sceKernelGetProcessTimeWide():0;
    const auto up_triangles=batch_.size()/3u;
    flush();
    // Diagnostic modes: the slow user-pointer draws (their layout and where the time goes).
    if(g_vita_debug&&frame_index_>2600u){static unsigned traced=0;const auto end=sceKernelGetProcessTimeWide();
        if(end-up_begin>300u&&traced<60u){++traced;char t[200];std::snprintf(t,sizeof t,"slow up draw type=%u count=%u stride=%u fvf=%x vs=%x rhw=%u tris=%u raster=%lluus flush=%lluus",
            unsigned(type),unsigned(count),unsigned(stride),unsigned(fvf_),unsigned(vertex_shader),unsigned(batch_rhw_),unsigned(up_triangles),(unsigned long long)(up_raster-up_begin),(unsigned long long)(end-up_raster));vita_trace(t);}}
}
void VitaGLD3D9Device::apply_state(){
    {const std::array<std::uint32_t,24> words{render[RS_CULLMODE],depth_target_!=0u,render[RS_ZENABLE],render[RS_ZFUNC],render[RS_ZWRITEENABLE],
        render[RS_ALPHABLENDENABLE],render[RS_SRCBLEND],render[RS_DESTBLEND],render[RS_SEPARATEALPHABLENDENABLE],render[RS_SRCBLENDALPHA],
        render[RS_DESTBLENDALPHA],render[RS_BLENDOPALPHA],render[RS_BLENDOP],render[RS_COLORWRITEENABLE],render[RS_STENCILENABLE],
        render[53],render[54],render[55],render[56],render[57],render[58],render[59],render[RS_DEPTHBIAS]^(render[RS_SLOPESCALEDEPTHBIAS]*2654435761u),g_vita_debug};
     if(applied_state_valid_&&words==applied_state_){
         if(render[RS_DEPTHBIAS]==applied_bias_&&render[RS_SLOPESCALEDEPTHBIAS]==applied_slope_)return;}
     applied_state_=words;applied_state_valid_=true;applied_bias_=render[RS_DEPTHBIAS];applied_slope_=render[RS_SLOPESCALEDEPTHBIAS];}
    if(g_vita_debug==4u||g_vita_debug==5u){glDisable(GL_CULL_FACE);glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glDisable(GL_BLEND);glDisable(GL_STENCIL_TEST);
        glDisable(GL_POLYGON_OFFSET_FILL);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);return;}
    // Rasteriser / output merger (the pipeline state of the Vulkan device's cache key).
    const auto cull=render[RS_CULLMODE];
    if(cull==CULL_NONE)glDisable(GL_CULL_FACE);
    else{glEnable(GL_CULL_FACE);glFrontFace(GL_CCW);glCullFace(cull==CULL_CW?GL_FRONT:GL_BACK);}   // y is negated: D3D9 clockwise is GL counter-clockwise
    const bool depth=depth_target_!=0u&&render[RS_ZENABLE]!=0u&&g_vita_debug!=13u;   // 13: diagnostic, no depth test
    if(depth){glEnable(GL_DEPTH_TEST);glDepthFunc(compare(render[RS_ZFUNC]));glDepthMask(render[RS_ZWRITEENABLE]?GL_TRUE:GL_FALSE);}
    else{glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);}
    if(render[RS_ALPHABLENDENABLE]){
        glEnable(GL_BLEND);
        auto src=render[RS_SRCBLEND],dst=render[RS_DESTBLEND];
        if(src==12u){src=5u;dst=6u;}else if(src==13u){src=6u;dst=5u;}
        auto srca=src,dsta=dst,opa=render[RS_BLENDOP];
        if(render[RS_SEPARATEALPHABLENDENABLE]){srca=render[RS_SRCBLENDALPHA];dsta=render[RS_DESTBLENDALPHA];opa=render[RS_BLENDOPALPHA];}
        glBlendFuncSeparate(blend(src),blend(dst),blend(srca),blend(dsta));
        glBlendEquationSeparate(blend_op(render[RS_BLENDOP]),blend_op(opa));
    }else glDisable(GL_BLEND);
    const auto mask=render[RS_COLORWRITEENABLE];
    // No colour at all (the car's shadow volumes, depth/stencil only): all channels on, blended (ZERO, ONE)
    // instead. A zero mask makes vitaGL disable the fragment program, which Vita3K draws in grey (the
    // light "fins" behind the car); the blend leaves the target as it is on both.
    if((mask&15u)==0u){glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glEnable(GL_BLEND);glBlendFunc(GL_ZERO,GL_ONE);glBlendEquation(GL_FUNC_ADD);}
    else glColorMask(mask&1u?GL_TRUE:GL_FALSE,mask&2u?GL_TRUE:GL_FALSE,mask&4u?GL_TRUE:GL_FALSE,mask&8u?GL_TRUE:GL_FALSE);
    if(render[RS_STENCILENABLE]&&depth_target_){
        glEnable(GL_STENCIL_TEST);
        glStencilFunc(compare(render[56]),GLint(render[57]&255),render[58]&255);glStencilMask(render[59]&255);
        glStencilOp(stencil_op(render[53]),stencil_op(render[54]),stencil_op(render[55]));
    }else glDisable(GL_STENCIL_TEST);
    const float bias=f(render[RS_DEPTHBIAS]),slope=f(render[RS_SLOPESCALEDEPTHBIAS]);
    if(bias!=0.f||slope!=0.f){glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(slope,bias*16777215.f);}
    else glDisable(GL_POLYGON_OFFSET_FILL);
}
const VitaGLD3D9Device::Program& VitaGLD3D9Device::program(const FragmentKey& key,const VertexKey* native){
    // Fast path: every field of both keys (as their text() has them) in words, FNV-1a hashed.
    auto& w=key_words_;w.clear();
    if(native){w.push_back(1u);w.push_back(native->inputs);w.push_back(native->colours);w.push_back(std::uint32_t(native->blobs.size()));
        for(auto b:native->blobs)w.push_back(std::uint32_t(b));}
    else w.push_back(0u);
    w.push_back(key.kind);w.push_back(key.alpha_func);w.push_back(key.fog_mode);w.push_back(key.fog_depth_w);w.push_back(key.split_cube);
    if(key.kind==0){w.push_back(key.stage_count);w.push_back(key.specular_add);
        for(unsigned i=0;i<key.stage_count;++i){const auto& t=key.stages[i];
            w.push_back(t.colour_op);w.push_back(t.colour_arg[0]);w.push_back(t.colour_arg[1]);w.push_back(t.colour_arg[2]);
            w.push_back(t.alpha_op);w.push_back(t.alpha_arg[0]);w.push_back(t.alpha_arg[1]);w.push_back(t.alpha_arg[2]);
            w.push_back(t.result);w.push_back(t.coord);w.push_back(t.texture);}}
    else{w.push_back(key.texture_2d);w.push_back(key.texture_cube);w.push_back(std::uint32_t(key.blobs.size()));
        for(auto b:key.blobs)w.push_back(std::uint32_t(b));}
    std::uint64_t hash=1469598103934665603ull;for(auto v:w){hash^=v;hash*=1099511628211ull;}
    auto& bucket=fast_programs_[hash];
    for(const auto& e:bucket)if(e.words==w)return *e.program;
    const auto text=(native?native->text():std::string("cpu"))+"#"+key.text();
    if(auto it=programs_.find(text);it!=programs_.end()){bucket.push_back({w,&it->second});return it->second;}
    const auto varyings=key.varyings();
    unsigned vs=0;
    if(native){
        auto& cached=native_vertex_shaders_[native->text()+"#"+std::to_string(varyings)];
        if(!cached){cached=compile(GL_VERTEX_SHADER,vertex_native_cg(*native,varyings),last_shader_error);
            if(!cached)throw std::runtime_error("Vita vertex shader: "+last_shader_error);}
        vs=cached;
    }else{
        auto& cached=vertex_shaders_[varyings];
        if(!cached){cached=compile(GL_VERTEX_SHADER,vertex_cg(varyings),last_shader_error);
            if(!cached)throw std::runtime_error("Vita vertex program: "+last_shader_error);}
        vs=cached;
    }
    vita_trace(native?"program native":"program cpu");
    const auto fs=compile(GL_FRAGMENT_SHADER,fragment_cg(key,varyings),last_shader_error);
    if(!fs)throw std::runtime_error("Vita pixel program: "+last_shader_error);
    Program p;p.id=glCreateProgram();glAttachShader(p.id,vs);glAttachShader(p.id,fs);
    static const char* const names[12]{"a_pos","a_d0","a_d1","a_t0","a_t1","a_t2","a_t3","a_t4","a_t5","a_t6","a_t7","a_fog"};
    if(native)for(unsigned r=0;r<16;++r)glBindAttribLocation(p.id,r,("a_v"+std::to_string(r)).c_str());
    else for(unsigned i=0;i<12;++i)glBindAttribLocation(p.id,i,names[i]);
    glLinkProgram(p.id);glDeleteShader(fs);
    GLint ok=0;glGetProgramiv(p.id,GL_LINK_STATUS,&ok);
    if(!ok){glDeleteProgram(p.id);throw std::runtime_error("Vita program link failed: "+text);}
    glUseProgram(p.id);
    if(native)for(unsigned r=0;r<16;++r)p.inputs[r]=glGetAttribLocation(p.id,("a_v"+std::to_string(r)).c_str());
    else for(unsigned i=0;i<12;++i)p.attributes[i]=glGetAttribLocation(p.id,names[i]);
    p.constants=glGetUniformLocation(p.id,"C");p.clip_fix=glGetUniformLocation(p.id,"clip_fix");
    p.fog_colour=glGetUniformLocation(p.id,"fog_colour");p.fog_params=glGetUniformLocation(p.id,"fog_params");p.alpha_ref=glGetUniformLocation(p.id,"alpha_ref");
    p.tfactor=glGetUniformLocation(p.id,"tfactor");p.pc=glGetUniformLocation(p.id,"PC");p.bump=glGetUniformLocation(p.id,"bump");p.lum=glGetUniformLocation(p.id,"lum");
    for(unsigned s=0;s<4;++s)p.konst[s]=glGetUniformLocation(p.id,("konst"+std::to_string(s)).c_str());
    for(unsigned s=0;s<6;++s){
        const std::string a=key.kind==0?"tex"+std::to_string(s):"tex2d"+std::to_string(s),b=key.kind==0?"cube"+std::to_string(s):"texcube"+std::to_string(s);
        int location=glGetUniformLocation(p.id,a.c_str());if(location<0)location=glGetUniformLocation(p.id,b.c_str());
        if(location>=0)glUniform1i(location,GLint(s));p.samplers[s]=location;
    }
    for(unsigned s=0;s<6;++s)if(key.split_cube&(1u<<s)){p.split_stage=int(s);
        for(unsigned f=0;f<6;++f){const auto name="cf"+std::to_string(s)+"_"+std::to_string(f);
            p.face_samplers[f]=glGetUniformLocation(p.id,name.c_str());if(p.face_samplers[f]>=0)glUniform1i(p.face_samplers[f],GLint(10+f));}}
    p.varyings=varyings;
    ++compiled_programs;
    auto& stored=programs_[text]=p;bucket.push_back({w,&stored});   // node-based map: the pointer stays valid
    return stored;
}
// The target, pipeline state, pixel program, its uniforms and textures of a draw.
const VitaGLD3D9Device::Program& VitaGLD3D9Device::prepare(const VertexKey* native){
    OR2_PERF_ZONE("vita prepare (state, program, uniforms)");
    {OR2_PERF_ZONE("vita bind_target + apply_state");bind_target(true);apply_state();}
    {auto blobs=std::move(fragment_key_.blobs);blobs.clear();fragment_key_=FragmentKey{};fragment_key_.blobs=std::move(blobs);}
    auto& key=fragment_key_;
    auto* ps=object(pixel_shader);
    if(ps&&ps->kind==4){
        key.kind=ps->program.version==0xffff0101u?1u:2u;
        for(auto b:ps->program.blobs)key.blobs.push_back(std::int32_t(b));
        for(unsigned s=0;s<6;++s){auto* t=texture(textures[s]);if(!t)continue;if(t->cube)key.texture_cube|=1u<<s;else key.texture_2d|=1u<<s;
            if(t->split&&!key.split_cube)key.split_cube=1u<<s;}
    }else{
        key.kind=0;
        for(unsigned s=0;s<4;++s){const auto& t=stage[s];if(t[1]<=1u)break;
            auto& st=key.stages[s];st.colour_op=t[1];st.colour_arg[0]=t[2];st.colour_arg[1]=t[3];st.colour_arg[2]=t[26];
            st.alpha_op=t[4];st.alpha_arg[0]=t[5];st.alpha_arg[1]=t[6];st.alpha_arg[2]=t[27];st.result=t[28];st.coord=t[11]&3u;
            if(auto* tx=texture(textures[s])){st.texture=tx->cube?2:1;if(tx->split&&!key.split_cube)key.split_cube=1u<<s;}
            key.stage_count=s+1;}
        key.specular_add=render[RS_SPECULARENABLE]!=0u;
    }
    key.alpha_func=render[RS_ALPHATESTENABLE]&&g_vita_debug!=4u&&g_vita_debug!=12u?render[RS_ALPHAFUNC]:8u;
    if(render[RS_FOGENABLE]){key.fog_mode=render[RS_FOGTABLEMODE]?render[RS_FOGTABLEMODE]:4u;key.fog_depth_w=true;}
    const Program* program_found;
    {OR2_PERF_ZONE("vita program lookup");program_found=&program(key,native);}
    const auto& p=*program_found;
    OR2_PERF_ZONE("vita uniforms + textures");
    glUseProgram(p.id);
    const auto c=render[RS_FOGCOLOR];
    if(p.fog_colour>=0)glUniform4f(p.fog_colour,float((c>>16)&255)/255.f,float((c>>8)&255)/255.f,float(c&255)/255.f,f(render[RS_FOGEND]));
    if(p.fog_params>=0)glUniform4f(p.fog_params,float(key.fog_mode),f(render[RS_FOGSTART]),f(render[RS_FOGDENSITY]),1.f);
    if(p.alpha_ref>=0)glUniform1f(p.alpha_ref,float(render[RS_ALPHAREF]&255));
    auto colour=[](std::uint32_t v,float out[4]){out[0]=float((v>>16)&255)/255.f;out[1]=float((v>>8)&255)/255.f;out[2]=float(v&255)/255.f;out[3]=float(v>>24)/255.f;};
    if(p.tfactor>=0){float t[4];colour(render[RS_TEXTUREFACTOR],t);glUniform4fv(p.tfactor,1,t);}
    for(unsigned s=0;s<4;++s)if(p.konst[s]>=0){float t[4];colour(stage[s][32],t);glUniform4fv(p.konst[s],1,t);}
    if(p.pc>=0)glUniform4fv(p.pc,8,&ps_constants[0][0]);
    if(p.bump>=0){float b[4][4];for(unsigned s=0;s<4;++s)for(unsigned k=0;k<4;++k)b[s][k]=f(stage[s][7+k]);glUniform4fv(p.bump,4,&b[0][0]);}
    if(p.lum>=0){float l[2][4];for(unsigned s=0;s<4;++s){l[s>>1][(s&1)*2]=f(stage[s][22]);l[s>>1][(s&1)*2+1]=f(stage[s][23]);}glUniform4fv(p.lum,2,&l[0][0]);}
    if(p.constants>=0)glUniform4fv(p.constants,GLsizei(NativeVertexConstants),&vs_constants[0][0]);
    // z 1 with Z off: the vertices at the far plane (Vita3K writes depth for draws without the test).
    if(p.clip_fix>=0)glUniform4f(p.clip_fix,1.f/soft_viewport_.w,1.f/soft_viewport_.h,depth_target_&&render[RS_ZENABLE]?0.f:1.f,0.f);
    // Textures and their sampler state (D3DSAMP_*).
    for(unsigned s=0;s<6;++s){
        if(p.samplers[s]<0)continue;
        auto* t=texture(textures[s]);if(!t)continue;
        const GLenum target=t->cube?GL_TEXTURE_CUBE_MAP:GL_TEXTURE_2D;
        glActiveTexture(GL_TEXTURE0+s);glBindTexture(target,t->id);
        const auto& st=sampler[s];
        if(!t->sampler_set||t->sampler!=st){
            t->sampler=st;t->sampler_set=true;
            glTexParameteri(target,GL_TEXTURE_WRAP_S,wrap(st[SAMP_ADDRESSU]));glTexParameteri(target,GL_TEXTURE_WRAP_T,wrap(st[SAMP_ADDRESSV]));
            const bool linear=st[SAMP_MAGFILTER]>=2u,min_linear=st[SAMP_MINFILTER]>=2u;
            glTexParameteri(target,GL_TEXTURE_MAG_FILTER,linear?GL_LINEAR:GL_NEAREST);
            GLint min=min_linear?GL_LINEAR:GL_NEAREST;
            if(t->levels>1){const auto mip=st[SAMP_MIPFILTER];
                if(mip==1u)min=min_linear?GL_LINEAR_MIPMAP_NEAREST:GL_NEAREST_MIPMAP_NEAREST;
                else if(mip>=2u)min=min_linear?GL_LINEAR_MIPMAP_LINEAR:GL_NEAREST_MIPMAP_LINEAR;}
            glTexParameteri(target,GL_TEXTURE_MIN_FILTER,min);
        }
    }
    if(p.split_stage>=0)if(auto* t=texture(textures[p.split_stage]))if(t->split)
        for(unsigned f=0;f<6;++f)if(p.face_samplers[f]>=0){glActiveTexture(GL_TEXTURE0+10+f);glBindTexture(GL_TEXTURE_2D,t->faces[f]);}
    glActiveTexture(GL_TEXTURE0);
    return p;
}
void VitaGLD3D9Device::flush(){
    OR2_PERF_ZONE("vita flush (CPU-path batch)");
    if(batch_.empty()||count_only||(g_vita_debug==14u&&batch_rhw_)||(g_vita_debug==18u&&!batch_rhw_)||(g_vita_debug==16u&&(render[RS_COLORWRITEENABLE]&15u)==0u)){batch_.clear();return;}   // 14: diagnostic, no 2D draws
    // D3DBLEND_BLENDFACTOR / INVBLENDFACTOR as the destination factor (the glare blur): sceGxm has no
    // constant blend colour, so the batch is drawn twice, first outputting the factor colour with the
    // blend (ZERO, SRC_COLOR) (dst *= factor), then with the destination factor ONE.
    const auto dest=render[RS_DESTBLEND];
    if(render[RS_ALPHABLENDENABLE]&&(dest==14u||dest==15u)&&!blend_factor_pass_){
        auto factor=render[193];if(dest==15u)factor=~factor;
        const auto saved_render=render;const auto saved_stage=stage;const auto saved_shader=pixel_shader;
        const auto vertices=batch_;
        pixel_shader=0;render[RS_SRCBLEND]=1u;render[RS_DESTBLEND]=3u;render[RS_SEPARATEALPHABLENDENABLE]=0;render[RS_BLENDOP]=1u;
        render[RS_ALPHATESTENABLE]=0;render[RS_FOGENABLE]=0;render[RS_TEXTUREFACTOR]=factor;
        stage[0][1]=2u;stage[0][2]=3u;stage[0][4]=2u;stage[0][5]=3u;stage[1][1]=1u;stage[1][4]=1u;
        blend_factor_pass_=true;flush();blend_factor_pass_=false;
        render=saved_render;stage=saved_stage;pixel_shader=saved_shader;
        batch_=vertices;render[RS_DESTBLEND]=2u;
        flush();
        render[RS_DESTBLEND]=dest;return;
    }
    const auto& p=prepare(nullptr);
    if(g_vita_debug==17u&&((render[RS_COLORWRITEENABLE]&15u)==0u||render[RS_STENCILENABLE])){static unsigned n=0;if(n<40){++n;const auto& v=batch_[0];char t[220];std::snprintf(t,sizeof t,
        "cpu volume n=%u rhw=%u cull=%u z=%u/%u/%u st=%u op=%u/%u/%u f=%u ref=%u m=%x/%x two=%u ccw=%u/%u/%u/%u pos=%.2f,%.2f,%.3f,%.3f",unsigned(batch_.size()),unsigned(batch_rhw_),render[RS_CULLMODE],render[RS_ZENABLE],render[RS_ZWRITEENABLE],render[RS_ZFUNC],
        render[RS_STENCILENABLE],render[53],render[54],render[55],render[56],render[57],render[58],render[59],render[185],render[186],render[187],render[188],render[189],v.pos[0],v.pos[1],v.pos[2],v.pos[3]);vita_trace(t);}}
    if(g_vita_debug==19u&&!batch_rhw_){static unsigned n=0;if(n<60){++n;char t[260];int k=0;
        k+=std::snprintf(t+k,sizeof t-k,"cpu3d n=%u b=%u:%u/%u z=%u/%u cull=%u ps=%x tex0=%x:",unsigned(batch_.size()),render[RS_ALPHABLENDENABLE],render[RS_SRCBLEND],render[RS_DESTBLEND],render[RS_ZENABLE],render[RS_ZWRITEENABLE],render[RS_CULLMODE],pixel_shader,textures[0]);
        for(unsigned i=0;i<3&&i<batch_.size()&&k<200;++i)k+=std::snprintf(t+k,sizeof t-k," (%.1f,%.1f,%.2f,%.2f)",batch_[i].pos[0],batch_[i].pos[1],batch_[i].pos[2],batch_[i].pos[3]);
        vita_trace(t);}}
    if(g_vita_debug==15u&&batch_rhw_&&render[RS_ZENABLE]){static unsigned n=0;if(n<40){++n;const auto& v=batch_[0];char t[160];
        std::snprintf(t,sizeof t,"2D with Z: n=%u zf=%u zw=%u pos z=%.4f w=%.4f frame=%u",unsigned(batch_.size()),render[RS_ZFUNC],render[RS_ZWRITEENABLE],v.pos[2],v.pos[3],frame_index_);vita_trace(t);}}
    if(g_vita_debug){static unsigned traced=0;if(traced<12||(g_vita_debug==10u&&frame_index_%150u==0u)){++traced;const auto& v=batch_[0];char t[240];
        std::snprintf(t,sizeof t,"flush n=%u b=%u:%u/%u st=%u z=%u/%u/%u target=%x vp=%.0f,%.0f,%.0f,%.0f z=%.2f..%.2f rhw=%u pos=%.3f,%.3f,%.3f,%.3f d0=%.2f,%.2f,%.2f,%.2f t0=%.3f,%.3f cw=%x program=%u",
            unsigned(batch_.size()),render[RS_ALPHABLENDENABLE],render[RS_SRCBLEND],render[RS_DESTBLEND],render[RS_STENCILENABLE],render[RS_ZENABLE],render[RS_ZWRITEENABLE],render[RS_ZFUNC],colour_target_,soft_viewport_.x,soft_viewport_.y,soft_viewport_.w,soft_viewport_.h,soft_viewport_.min_z,soft_viewport_.max_z,
            unsigned(batch_rhw_),v.pos[0],v.pos[1],v.pos[2],v.pos[3],v.d[0].x,v.d[0].y,v.d[0].z,v.d[0].w,v.t[0].x,v.t[0].y,render[RS_COLORWRITEENABLE],p.id);
        vita_trace(t);}}
    // The vertices packed with only the attributes this program reads.
    const auto varyings=p.varyings;
    std::size_t stride=16+4;const std::size_t d1_at=stride;if(varyings&VarySpecular)stride+=4;
    std::size_t t_at[8]{};for(unsigned i=0;i<8;++i)if(varyings&(1u<<i)){t_at[i]=stride;stride+=16;}
    const std::size_t fog_at=stride;if(varyings&VaryFog)stride+=4;
    static std::vector<std::uint8_t> packed;packed.resize(batch_.size()*stride);
    // Z off: the vertices go at the far plane. Vita3K writes depth for them anyway (the menus' 2D
    // background at z 0 hid the car-select car); the real GPU ignores z there, as D3D9 does.
    const bool far_z=!(depth_target_&&render[RS_ZENABLE])&&!(varyings&VaryDepth);
    for(std::size_t k=0;k<batch_.size();++k){
        const auto& v=batch_[k];auto* o=packed.data()+k*stride;
        std::memcpy(o,v.pos,16);const auto d0=pack(v.d[0]);std::memcpy(o+16,&d0,4);
        if(far_z){const float z=v.pos[3]*0.99999f;std::memcpy(o+8,&z,4);}
        if(varyings&VarySpecular){const auto d1=pack(v.d[1]);std::memcpy(o+d1_at,&d1,4);}
        for(unsigned i=0;i<8;++i)if(varyings&(1u<<i))std::memcpy(o+t_at[i],&v.t[i],16);
        if(varyings&VaryFog)std::memcpy(o+fog_at,&v.fog,4);
    }
    // A buffer object, not client arrays: vitaGL draws large client arrays (32 KB and more) in place,
    // so the GPU read this vector after the next batches had rewritten or moved it (torn 3D models).
    // GL_STATIC_DRAW: a heap block per upload, freed frames later; vitaGL's stream/dynamic buffers share
    // a circular scratch pool that wrapped within a frame (stretched triangles behind the car).
    if(!batch_buffer_)glGenBuffers(1,&batch_buffer_);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,0);glBindBuffer(GL_ARRAY_BUFFER,batch_buffer_);
    glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(packed.size()),packed.data(),GL_STATIC_DRAW);
    for(unsigned i=0;i<16;++i)glDisableVertexAttribArray(i);
    enabled_attributes_=0xffffu;   // unknown after this draw: the next GPU-shader draw switches them all
    auto attribute=[&](unsigned which,GLint size,GLenum type,bool normalized,std::size_t at){
        const int location=p.attributes[which];if(location<0)return;
        glEnableVertexAttribArray(GLuint(location));
        glVertexAttribPointer(GLuint(location),size,type,normalized?GL_TRUE:GL_FALSE,GLsizei(stride),reinterpret_cast<const void*>(at));};
    attribute(0,4,GL_FLOAT,false,0);attribute(1,4,GL_UNSIGNED_BYTE,true,16);
    if(varyings&VarySpecular)attribute(2,4,GL_UNSIGNED_BYTE,true,d1_at);
    for(unsigned i=0;i<8;++i)if(varyings&(1u<<i))attribute(3+i,4,GL_FLOAT,false,t_at[i]);
    if(varyings&VaryFog)attribute(11,1,GL_FLOAT,false,fog_at);
    if(submitted_draws<20)vita_trace("draw cpu");
    {OR2_PERF_ZONE("vita glDrawArrays");glDrawArrays(GL_TRIANGLES,0,GLsizei(batch_.size()));}
    glBindBuffer(GL_ARRAY_BUFFER,0);
    ++submitted_draws;batch_.clear();batch_rhw_=false;
}
// A D3D9 vertex or index buffer on the GPU, uploaded again after an Unlock.
unsigned VitaGLD3D9Device::gl_buffer(std::uint32_t handle){
    auto* o=object(handle);if(!o||o->bytes.empty())return 0;
    auto& b=buffers_[handle];
    if(!b.id)glGenBuffers(1,&b.id);
    if(!b.uploaded){glBindBuffer(GL_ARRAY_BUFFER,b.id);glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(o->bytes.size()),o->bytes.data(),GL_STATIC_DRAW);b.uploaded=true;}
    return b.id;
}
void VitaGLD3D9Device::unlock(std::uint32_t handle){
    if(auto it=buffers_.find(handle);it!=buffers_.end())it->second.uploaded=false;
    index_ranges_.erase(handle);
}
// DrawIndexedPrimitive with the D3D9 vertex shader on the GPU (as the Vulkan
// device's native path): false when the draw needs the CPU path.
bool VitaGLD3D9Device::draw_native_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    if(!g_vita_native_vertices||g_vita_debug==8u||(type!=4&&type!=5&&type!=6))return false;
    const std::uint32_t fvf=fvf_;
    if((fvf&0x400eu)!=0x002u)return false;   // untransformed XYZ positions only
    auto* vs=object(vertex_shader);if(!vs||vs->kind!=3||vs->program.blobs.size()>32)return false;
    // The FVF layout as PcSoftD3D9Device::draw_primitive_up reads it: position, [normal], [point size],
    // [diffuse], [specular], texture sets; the shader inputs by usage (POSITION 0, NORMAL 3, COLOR 10, TEXCOORD 5).
    struct Element {std::uint8_t usage,index;unsigned type,offset;};
    std::vector<Element> elements{{0,0,2u,0u}};unsigned off=12;
    if(fvf&0x010u){elements.push_back({3,0,2u,off});off+=12;}
    if(fvf&0x020u)off+=4;
    if(fvf&0x040u){elements.push_back({10,0,4u,off});off+=4;}
    if(fvf&0x080u){elements.push_back({10,1,4u,off});off+=4;}
    const unsigned sets=std::min(8u,(fvf>>8)&0xfu);
    for(unsigned k=0;k<sets;++k){const unsigned f=(fvf>>(16+2*k))&3u;const unsigned n=f==0?2:f==1?3:f==2?4:1;
        elements.push_back({5,std::uint8_t(k),n-1u,off});off+=4u*n;}
    if(stride<off)return false;
    const std::size_t total=type==4?std::size_t(count)*3:std::size_t(count)+2;
    VertexKey key;for(auto b:vs->program.blobs)key.blobs.push_back(std::int32_t(b));
    struct Attribute {unsigned reg,type,offset;};
    std::vector<Attribute> attributes;
    for(const auto& e:elements)for(const auto& input:vs->program.inputs)if(input.usage==e.usage&&input.usage_index==e.index){
        if(input.reg>=16)return false;
        key.inputs|=1u<<input.reg;if(e.type==4)key.colours|=1u<<input.reg;
        attributes.push_back({input.reg,e.type,e.offset});
    }
    flush();
    if(g_vita_debug==16u&&(render[RS_COLORWRITEENABLE]&15u)==0u)return true;   // 16: diagnostic, no colourless draws
    const auto& p=prepare(&key);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,0);
    for(unsigned i=0;i<16;++i)glDisableVertexAttribArray(i);
    enabled_attributes_=0xffffu;   // unknown after this draw: the next GPU-shader draw switches them all
    // GL_STATIC_DRAW: a heap block per upload, as the CPU batches (flush).
    auto& id=copy_buffers_[17];if(!id)glGenBuffers(1,&id);glBindBuffer(GL_ARRAY_BUFFER,id);
    glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(total*stride),data,GL_STATIC_DRAW);
    for(const auto& a:attributes){
        const int location=p.inputs[a.reg];if(location<0)continue;
        glEnableVertexAttribArray(GLuint(location));
        const auto* pointer=reinterpret_cast<const void*>(std::uintptr_t(a.offset));
        if(a.type<=3)glVertexAttribPointer(GLuint(location),GLint(a.type+1),GL_FLOAT,GL_FALSE,GLsizei(stride),pointer);
        else glVertexAttribPointer(GLuint(location),4,GL_UNSIGNED_BYTE,GL_TRUE,GLsizei(stride),pointer);
    }
    glDrawArrays(type==4?GL_TRIANGLES:type==5?GL_TRIANGLE_STRIP:GL_TRIANGLE_FAN,0,GLsizei(total));
    glBindBuffer(GL_ARRAY_BUFFER,0);
    ++submitted_draws;++native_draws;triangles_drawn+=count;
    return true;
}
bool VitaGLD3D9Device::up_offscreen(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    if((type!=4&&type!=5&&type!=6)||(fvf_&0x400eu)!=0x002u||stride<12)return false;
    if(auto* vs=object(vertex_shader);vs&&vs->kind==3)return false;   // the fixed function only (its positions are known)
    const auto m=transform_wvp();
    const std::size_t total=type==4?std::size_t(count)*3:std::size_t(count)+2;
    const auto* bytes=static_cast<const std::uint8_t*>(data);
    unsigned outside=63u;   // the clip planes every vertex is beyond: -x, +x, -y, +y, near, far
    for(std::size_t i=0;i<total&&outside;++i){
        float v[3];std::memcpy(v,bytes+i*stride,12);
        float c[4];for(unsigned k=0;k<4;++k)c[k]=v[0]*m[k]+v[1]*m[4+k]+v[2]*m[8+k]+m[12+k];
        unsigned o=0;
        if(c[0]<-c[3])o|=1u;if(c[0]>c[3])o|=2u;if(c[1]<-c[3])o|=4u;if(c[1]>c[3])o|=8u;if(c[2]<0)o|=16u;if(c[2]>c[3])o|=32u;
        outside&=o;
    }
    return outside!=0u;
}
bool VitaGLD3D9Device::draw_native(std::uint32_t type,std::int32_t base,std::uint32_t start,std::uint32_t count){
    OR2_PERF_ZONE("vita draw_native (GPU vertex shader)");
    if(!g_vita_native_vertices||g_vita_debug==8u||!count||(type!=4&&type!=5))return false;
    auto* ib=object(indices);auto* decl=object(declaration);auto* vs=object(vertex_shader);
    const std::size_t total=type==5?std::size_t(count)+2:std::size_t(count)*3;
    if(!ib||!decl||!vs||vs->kind!=3||vs->program.blobs.size()>32||(std::size_t(start)+total)*2>ib->bytes.size()){++native_rejects[1];return false;}
    // Index bounds of the range (cached until the index buffer is unlocked).
    auto& ranges=index_ranges_[indices];const auto range_key=(std::uint64_t(start)<<32)|total;
    auto range=ranges.find(range_key);
    if(range==ranges.end()){
        std::pair<unsigned,unsigned> bounds{65535u,0u};
        for(std::size_t k=start;k<std::size_t(start)+total;++k){std::uint16_t i;std::memcpy(&i,ib->bytes.data()+k*2,2);bounds.first=std::min(bounds.first,unsigned(i));bounds.second=std::max(bounds.second,unsigned(i));}
        if(ranges.size()>=256)ranges.clear();
        range=ranges.emplace(range_key,bounds).first;
    }
    const auto low=range->second.first,high=range->second.second;
    if(std::int64_t(base)+low<0){++native_rejects[2];return false;}
    auto& key=vertex_key_;key.blobs.clear();key.inputs=key.colours=0;
    for(auto b:vs->program.blobs)key.blobs.push_back(std::int32_t(b));
    struct Attribute {unsigned reg,stream,type,offset;};
    struct Attributes {Attribute items[16];unsigned n{};
        const Attribute* begin()const{return items;}const Attribute* end()const{return items+n;}} attributes;
    for(const auto& e:decl->elements){
        if(e.stream==platform::PcDeclEndStream)break;
        if(e.type>5||e.stream>=streams.size()){++native_rejects[3];return false;}
        const auto& stream=streams[e.stream];auto* buffer=object(stream.buffer);if(!buffer){++native_rejects[4];return false;}
        const unsigned need=e.type<=3?4u*(e.type+1):4u;
        if(std::uint64_t(stream.offset)+std::uint64_t(std::int64_t(base)+high)*stream.stride+e.offset+need>buffer->bytes.size()){++native_rejects[5];return false;}
        for(const auto& input:vs->program.inputs)if(input.usage==e.usage&&input.usage_index==e.usage_index){
            if(input.reg>=16){++native_rejects[6];return false;}
            key.inputs|=1u<<input.reg;if(e.type==4)key.colours|=1u<<input.reg;
            if(attributes.n<16u)attributes.items[attributes.n++]={input.reg,e.stream,e.type,e.offset};
        }
    }
    // vitaGL draws attributes of one buffer as one GXM stream with 16-bit attribute offsets: an attribute
    // more than 64 KB into its buffer (a stream offset or base vertex) read the wrong vertices (torn,
    // stretched course textures). Those draws get a copy of their vertex range and rebased indices.
    // (glDrawElementsBaseVertex is not used either: vitaGL adds the base to the sceGxmDraw index format,
    // which Vita3K reads as a 32-bit index buffer.)
    bool copy=false;
    for(const auto& a:attributes){const auto at=std::int64_t(streams[a.stream].offset)+a.offset+std::int64_t(base)*streams[a.stream].stride;
        if(at<0){++native_rejects[7];return false;}if(at>0xffff)copy=true;}
    // Two D3D streams on one vertex buffer would also become one GXM stream (one stride): copied apart.
    for(const auto& a:attributes)for(const auto& b:attributes)
        if(a.stream!=b.stream&&streams[a.stream].buffer==streams[b.stream].buffer)copy=true;
    flush();
    if(g_vita_debug==16u&&(render[RS_COLORWRITEENABLE]&15u)==0u)return true;   // 16: diagnostic, no colourless draws
    if(g_vita_debug==17u&&((render[RS_COLORWRITEENABLE]&15u)==0u||render[RS_STENCILENABLE])){static unsigned n=0;if(n<40){++n;char t[200];std::snprintf(t,sizeof t,
        "volume tris=%u type=%u cull=%u z=%u/%u/%u st=%u op=%u/%u/%u f=%u ref=%u m=%x/%x two=%u ccw=%u/%u/%u/%u",count,type,render[RS_CULLMODE],render[RS_ZENABLE],render[RS_ZWRITEENABLE],render[RS_ZFUNC],
        render[RS_STENCILENABLE],render[53],render[54],render[55],render[56],render[57],render[58],render[59],render[185],render[186],render[187],render[188],render[189]);vita_trace(t);}}
    const auto& p=prepare(&key);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,0);
    std::uint32_t wanted=0;for(const auto& a:attributes)if(p.inputs[a.reg]>=0)wanted|=1u<<unsigned(p.inputs[a.reg]);
    for(std::uint32_t off=enabled_attributes_&~wanted;off;off&=off-1u)glDisableVertexAttribArray(GLuint(__builtin_ctz(off)));
    std::uint32_t copied=0;
    for(const auto& a:attributes){
        const int location=p.inputs[a.reg];if(location<0)continue;
        const auto& stream=streams[a.stream];
        std::int64_t at=std::int64_t(stream.offset)+a.offset+std::int64_t(base)*stream.stride;
        if(copy){
            auto& id=copy_buffers_[a.stream];if(!id)glGenBuffers(1,&id);glBindBuffer(GL_ARRAY_BUFFER,id);
            if(!(copied&(1u<<a.stream))){copied|=1u<<a.stream;
                const auto* bytes=object(stream.buffer)->bytes.data();const auto size=object(stream.buffer)->bytes.size();
                const std::size_t from=std::size_t(std::int64_t(stream.offset)+(std::int64_t(base)+low)*stream.stride);
                const std::size_t length=std::min<std::size_t>(std::size_t(high-low+1u)*stream.stride,size-from);
                glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(length),bytes+from,GL_STATIC_DRAW);}
            at=a.offset;
        }else glBindBuffer(GL_ARRAY_BUFFER,gl_buffer(stream.buffer));
        if(!(enabled_attributes_&(1u<<unsigned(location))))glEnableVertexAttribArray(GLuint(location));
        const auto* pointer=reinterpret_cast<const void*>(std::uintptr_t(at));
        if(a.type<=3)glVertexAttribPointer(GLuint(location),GLint(a.type+1),GL_FLOAT,GL_FALSE,GLsizei(stream.stride),pointer);
        else glVertexAttribPointer(GLuint(location),4,GL_UNSIGNED_BYTE,a.type==4?GL_TRUE:GL_FALSE,GLsizei(stream.stride),pointer);
    }
    std::uintptr_t first=std::uintptr_t(start)*2u;
    if(copy){
        static std::vector<std::uint16_t> rebased;rebased.resize(total);
        std::memcpy(rebased.data(),ib->bytes.data()+std::size_t(start)*2,total*2);for(auto& i:rebased)i=std::uint16_t(i-low);
        auto& id=copy_buffers_[16];if(!id)glGenBuffers(1,&id);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,id);glBufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(total*2),rebased.data(),GL_STATIC_DRAW);first=0;
    }else glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,gl_buffer(indices));
    if(native_draws<20)vita_trace(copy?"draw native copy":"draw native");
    if(g_vita_debug==10u&&frame_index_%150u==0u){char t[200];std::snprintf(t,sizeof t,"native st=%u target=%x depth=%x vp=%.0f,%.0f,%.0f,%.0f %.2f..%.2f zf=%u z=%u zw=%u cull=%u cw=%x blend=%u %u/%u atest=%u ps=%x tris=%u",
        render[RS_STENCILENABLE],colour_target_,depth_target_,soft_viewport_.x,soft_viewport_.y,soft_viewport_.w,soft_viewport_.h,soft_viewport_.min_z,soft_viewport_.max_z,render[RS_ZFUNC],render[RS_ZENABLE],render[RS_ZWRITEENABLE],render[RS_CULLMODE],
        render[RS_COLORWRITEENABLE],render[RS_ALPHABLENDENABLE],render[RS_SRCBLEND],render[RS_DESTBLEND],render[RS_ALPHATESTENABLE],pixel_shader,count);vita_trace(t);}
    OR2_PERF_ZONE("vita glDrawElements");
    glDrawElements(type==5?GL_TRIANGLE_STRIP:GL_TRIANGLES,GLsizei(total),GL_UNSIGNED_SHORT,reinterpret_cast<const void*>(first));
    enabled_attributes_=wanted;
    glBindBuffer(GL_ARRAY_BUFFER,0);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,0);
    ++submitted_draws;++native_draws;triangles_drawn+=type==5?count:count;
    return true;
}
}
