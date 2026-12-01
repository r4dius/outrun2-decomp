#include "vita_root.hpp"   // R18s
#include "gl_display.hpp"
#include "platform/pc_dds.hpp"
#include <vitaGL.h>
#include <psp2/io/stat.h>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/display.h>
#include <cstring>
#include <cstdio>
#include <stdexcept>
namespace outrun::vita_runtime {
bool g_vita_timing_log=false;
// Start-up trace (the first messages only): where the first frames stop. Each
// line is appended to ux0:app/ORUN20060/outrun2-trace.txt (the game folder) with the file closed again, so
// it survives a crash or a killed emulator; also on the system TTY.
namespace {unsigned g_display_traces=0;}
// Display steps: the first frames only.
void display_trace(const char* what){if(g_display_traces<60){++g_display_traces;vita_trace(what);}}
void vita_trace(const char* what){
    static unsigned n=0;if(n>=(g_vita_debug?40000u:3000u))return;++n;
    char line[200];const int length=std::snprintf(line,sizeof line,"[vita %u %llu ms] %s\n",n,
        (unsigned long long)(sceKernelGetProcessTimeWide()/1000u),what);
    if(length<=0)return;
    const SceSize size=SceSize(length<int(sizeof line)?length:int(sizeof line)-1);
    const int flags=SCE_O_WRONLY|SCE_O_CREAT|(n==1?SCE_O_TRUNC:0);   // appended by seeking: Vita3K ignores SCE_O_APPEND
    const int f=sceIoOpen((std::string(vita_root())+"/outrun2-trace.txt").c_str(),flags,0666);
    if(f>=0){if(n>1)sceIoLseek(f,0,SCE_SEEK_END);sceIoWrite(f,line,size);sceIoClose(f);}
    static int tty=sceIoOpen("tty0:",SCE_O_WRONLY,0);
    if(tty>=0)sceIoWrite(tty,line,size);
}
namespace {
const char* const DisplayVertex=
    "void main(float2 a_position,float4 a_colour,float2 a_uv,out float4 o_pos : POSITION,out float4 o_colour : COLOR0,out float2 o_uv : TEXCOORD0){\n"
    "    o_pos=float4(a_position,0.0,1.0);o_colour=a_colour;o_uv=a_uv;}\n";
const char* const DisplayFragment=
    "uniform sampler2D image;\n"
    "float4 main(float4 v_colour : COLOR0,float2 v_uv : TEXCOORD0) : COLOR {return tex2D(image,v_uv)*v_colour;}\n";
unsigned compile(GLenum type,const char* text){
    const unsigned s=glCreateShader(type==GL_VERTEX_SHADER?GL_CG_VERTEX_SHADER_EXT:GL_CG_FRAGMENT_SHADER_EXT);const GLint n=GLint(std::strlen(text));glShaderSource(s,1,&text,&n);glCompileShader(s);
    GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){glDeleteShader(s);return 0;}return s;
}
}
// The game's own allocations come from the newlib heap reserved at start
// (main.cpp); vitaGL's RAM pool takes the main memory left after it, minus
// this margin for the system modules. Textures go to the 128 MB video memory first.
constexpr int GameRamReserve=8*1024*1024;
unsigned g_vita_debug=0;
bool vita_gl_initialize(std::string& error){
    static bool done=false;if(done)return true;
    SceIoStat st{};
    if(sceIoGetstat("ur0:data/libshacccg.suprx",&st)<0&&sceIoGetstat("ur0:data/external/libshacccg.suprx",&st)<0){
        error="ur0:data/libshacccg.suprx is missing: extract it once with ShaRKBR33D (the shader compiler of the system)";return false;}
    static const std::string shader_cache=std::string(vita_root())+"/cache/shader_cache";   // R18t: cache/vglSetShaderCachePath(shader_cache.c_str());   // the game folder
    vglSetupRuntimeShaderCompiler(SHARK_OPT_UNSAFE,GL_TRUE,GL_FALSE,GL_FALSE);
    // vglInit* return GL_TRUE only when the display size had to fall back (or on a second init): not an error.
    vglInitExtended(0,int(ScreenWidth),int(ScreenHeight),GameRamReserve,SCE_GXM_MULTISAMPLE_NONE);
    done=true;return true;
}
GlDisplay::~GlDisplay(){for(auto& [k,i]:images_)glDeleteTextures(1,&i.id);if(program_)glDeleteProgram(program_);}
bool GlDisplay::open(unsigned w,unsigned h,std::string& error){
    vita_trace("display open");
    if(!vita_gl_initialize(error))return false;
    width_=w;height_=h;
    vita_trace("display gl ready");
    const auto vs=compile(GL_VERTEX_SHADER,DisplayVertex);vita_trace("display vs");
    const auto fs=compile(GL_FRAGMENT_SHADER,DisplayFragment);vita_trace("display fs");
    if(!vs||!fs){error="display shaders did not compile (libshacccg.suprx)";return false;}
    program_=glCreateProgram();glAttachShader(program_,vs);glAttachShader(program_,fs);
    glBindAttribLocation(program_,0,"a_position");glBindAttribLocation(program_,1,"a_colour");glBindAttribLocation(program_,2,"a_uv");
    vita_trace("display link");
    glLinkProgram(program_);vita_trace("display linked");
    glUseProgram(program_);glUniform1i(glGetUniformLocation(program_,"image"),0);
    position_=glGetAttribLocation(program_,"a_position");colour_=glGetAttribLocation(program_,"a_colour");uv_=glGetAttribLocation(program_,"a_uv");
    vita_trace("display program ready");
    return true;
}
void GlDisplay::clear(){
    display_trace("display clear");
    glBindFramebuffer(GL_FRAMEBUFFER,0);glDisable(GL_SCISSOR_TEST);
    glViewport(0,0,GLsizei(ScreenWidth),GLsizei(ScreenHeight));
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glClearColor(g_vita_debug==1u?1.f:0.f,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
}
unsigned GlDisplay::upload(const void* key,const std::uint8_t* rgba,unsigned w,unsigned h,bool update){
    if(!rgba||!w||!h)throw std::runtime_error("Invalid Vita display image");
    auto& i=images_[key];const bool fresh=!i.id||i.width!=w||i.height!=h;
    if(fresh){if(i.id)glDeleteTextures(1,&i.id);glGenTextures(1,&i.id);i.width=w;i.height=h;}
    glBindTexture(GL_TEXTURE_2D,i.id);
    display_trace(fresh?"display upload new":"display upload");
    if(fresh||update){
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,GLsizei(w),GLsizei(h),0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    }
    return i.id;
}
unsigned GlDisplay::texels(const void* key,platform::MeshPreviewTextureFormat format,unsigned w,unsigned h,const std::vector<std::uint8_t>& bytes){
    if(auto it=images_.find(key);it!=images_.end())return it->second.id;
    platform::PcDdsTexture t{};t.width=w;t.height=h;t.levels=1;
    t.format=format==platform::MeshPreviewTextureFormat::bc1?platform::PcDdsTexture::Format::bc1:
        format==platform::MeshPreviewTextureFormat::bc2?platform::PcDdsTexture::Format::bc2:
        format==platform::MeshPreviewTextureFormat::bc3?platform::PcDdsTexture::Format::bc3:platform::PcDdsTexture::Format::rgba8;
    t.faces.resize(1);t.faces[0].push_back({w,h,bytes});const auto rgba=platform::pc_dds_rgba(t,0,0);
    if(rgba.size()!=std::size_t(w)*h*4)throw std::runtime_error("Vita display DDS size mismatch");
    return upload(key,rgba.data(),w,h,false);
}
void GlDisplay::draw(const std::array<platform::MeshPreviewVertex,4>& q,unsigned texture,bool blend,bool flip_v){
    // The logical frame keeps its aspect on the screen (bars on the long side).
    float vw=float(ScreenWidth),vh=float(ScreenHeight);
    if(width_&&height_){const float a=float(width_)/float(height_);if(vw>vh*a)vw=vh*a;else vh=vw/a;}
    glBindFramebuffer(GL_FRAMEBUFFER,0);glDisable(GL_SCISSOR_TEST);
    glViewport(GLint((float(ScreenWidth)-vw)*0.5f),GLint((float(ScreenHeight)-vh)*0.5f),GLsizei(vw),GLsizei(vh));
    glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_STENCIL_TEST);glDisable(GL_POLYGON_OFFSET_FILL);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    if(blend){glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);glBlendEquation(GL_FUNC_ADD);}
    else glDisable(GL_BLEND);
    float vertices[6][8];const unsigned order[]{0,1,2,2,3,0};
    for(unsigned k=0;k<6;++k){const auto& v=q[order[k]];vertices[k][0]=v.position[0];vertices[k][1]=v.position[1];
        for(unsigned c=0;c<4;++c)vertices[k][2+c]=v.color[c];vertices[k][6]=v.uv[0];vertices[k][7]=flip_v?1.f-v.uv[1]:v.uv[1];}
    glUseProgram(program_);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);
    glEnableVertexAttribArray(GLuint(position_));glEnableVertexAttribArray(GLuint(colour_));glEnableVertexAttribArray(GLuint(uv_));
    glVertexAttribPointer(GLuint(position_),2,GL_FLOAT,GL_FALSE,32,&vertices[0][0]);
    glVertexAttribPointer(GLuint(colour_),4,GL_FLOAT,GL_FALSE,32,&vertices[0][2]);
    glVertexAttribPointer(GLuint(uv_),2,GL_FLOAT,GL_FALSE,32,&vertices[0][6]);
    display_trace("display draw");
    glDrawArrays(GL_TRIANGLES,0,6);
    display_trace("display drawn");
}
void GlDisplay::quad(const std::array<platform::MeshPreviewVertex,4>& q,unsigned texture,unsigned,unsigned){draw(q,texture,true,false);}
void GlDisplay::rectangle(unsigned texture,int x,int y,int w,int h,bool blend,bool flip_v){
    std::array<platform::MeshPreviewVertex,4> q{};const float px[]{float(x),float(x+w),float(x+w),float(x)},py[]{float(y),float(y),float(y+h),float(y+h)};
    for(unsigned k=0;k<4;++k){q[k].position={2*px[k]/float(width_)-1,1-2*py[k]/float(height_),0};q[k].color={1,1,1,1};q[k].uv={k==1||k==2?1.f:0.f,k>=2?1.f:0.f};}
    draw(q,texture,blend,flip_v);
}
void GlDisplay::rgba(const void* key,const std::uint8_t* rgba,unsigned w,unsigned h,int x,int y,int ow,int oh){rectangle(upload(key,rgba,w,h,true),x,y,ow,oh,true,false);}
void GlDisplay::pc_frame(unsigned texture,int x,int y,int w,int h){
    // The whole logical frame (16:9): the whole screen, so a 960x544 picture is shown pixel for pixel.
    if(x==0&&y==0&&w==int(width_)&&h==int(height_)){const auto fw=width_,fh=height_;width_=height_=0;
        std::array<platform::MeshPreviewVertex,4> q{};const float px[]{-1,1,1,-1},py[]{1,1,-1,-1};
        for(unsigned k=0;k<4;++k){q[k].position={px[k],py[k],0};q[k].color={1,1,1,1};q[k].uv={k==1||k==2?1.f:0.f,k>=2?1.f:0.f};}
        draw(q,texture,false,false);width_=fw;height_=fh;return;}
    rectangle(texture,x,y,w,h,false,false);}
namespace {unsigned g_frame_rate=30,g_last_vcount=0;}
void set_display_frame_rate(unsigned rate){g_frame_rate=rate==60u?60u:30u;}
unsigned display_frame_rate(){return g_frame_rate;}
// vitaGL flips at the next vertical blank; at 30 fps a frame finished within one
// blank of the last flip waits one more, so frames stay 33.3 ms apart.
bool GlDisplay::present(std::string&){
    if(g_frame_rate==30u)while(int(sceDisplayGetVcount()-g_last_vcount)<1)sceDisplayWaitVblankStart();
    display_trace("display swap");
    vglSwapBuffers(GL_FALSE);display_trace("display swapped");g_last_vcount=sceDisplayGetVcount();return true;}
}
