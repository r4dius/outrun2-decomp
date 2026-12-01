// Independent equations from the bound Lindbergh VP266 / FP342 programs.
// The vertices come from the player's actual Lake bank, never a shared shader.
#include "enhancements/arcade_models.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/pc_shader_programs.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/pc_d3d9_state.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
using namespace outrun;
using namespace platform;
using namespace platform::pc_shader;
static unsigned checks;
static void check(bool b,const char* m){++checks;if(!b){std::fprintf(stderr,"FAIL %s\n",m);std::exit(1);}}
static bool close(float a,float b){return std::isfinite(a)&&std::isfinite(b)&&std::fabs(a-b)<2e-5f*std::max(1.f,std::max(std::fabs(a),std::fabs(b)));}
static void equal(V4 a,V4 b,const char* m){for(unsigned j=0;j<4;++j)check(close(a[j],b[j]),m);}
static float dot(V4 a,V4 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V4 cross(V4 a,V4 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x,0};}
static V4 normalized(V4 a){const float n=std::sqrt(dot(a,a));return {a.x/n,a.y/n,a.z/n,0};}
static unsigned word(const std::vector<unsigned char>& b,unsigned p){unsigned x;check(p+4<=b.size(),"Asset bounds");std::memcpy(&x,b.data()+p,4);return x;}
static float scalar(const std::vector<unsigned char>& b,unsigned p){const auto x=word(b,p);float f;std::memcpy(&f,&x,4);return f;}
int main(int argc,char** argv){try{
    check(argc==3,"Provide owned PC and arcade data roots");
    std::ifstream f(std::string(argv[2])+"/cs_cs_lake_xmt.gz",std::ios::binary);
    const std::vector<unsigned char> archive{std::istreambuf_iterator<char>(f),{}};
    const auto raw=enhancements::arcade_xmt_member(archive,"mdl.bin");
    std::vector<unsigned char> converted;
    check(enhancements::arcade_model_file(argv[2],"stage/lake/cs_cs_lake_pmt.sz",std::string(argv[1])+"/STAGE/LAKE/cs_cs_lake_pmt.sz",converted),"Convert the genuine Lake course");
    const unsigned ro=word(raw,word(raw,8)+7*4),rg=ro+word(raw,ro+24),rv=ro+word(raw,rg+8);
    const unsigned count=word(raw,rg+28)/word(raw,rg+36),stride=word(raw,rg+36);
    const unsigned co=16+24+7*60,cg=16+word(converted,co+48);
    const unsigned slot=16+word(converted,16+word(converted,co+8));
    const unsigned cv=16+word(converted,8)+word(converted,slot+4),cs=word(converted,cg+36);
    check(count==770&&stride==44&&cs==52,"Nonempty independently observed water declaration");
    PcShaderProgram vs,ps;
    const auto vt=pc_shader_tokens(0x7f0000e0),pt=pc_shader_tokens(0x623c88);
    check(pc_shader_split(vt.data(),vs)&&pc_shader_split(pt.data(),ps),"Link the production water shaders");
    std::array<V4,256> constants{};auto& c=constants;
    c[0]={0,0,0,1};c[17]={0,2.0288f,-10.5f,1};
    c[18]={.003316f,.004f,.0038935f,.4f};c[19]={.003316f,.004f,.0038935f,0};
    c[21]={2.3f,2.15f,2.f,1};c[26]={-.175f,-.2f,-.25f,0};c[27]={.175f,.2f,.25f,0};
    c[32]={.4f,.3f,.2f,12};c[37]={-.7544066f,-.6427876f,-.1330223f,0};
    c[64]={1,0,0,0};c[65]={0,1,0,0};c[66]={0,0,1,0};c[67]={0,0,0,1};
    c[72]={1,0,0,0};c[73]={0,1,0,0};c[74]={0,0,-1,0};
    unsigned pixels=0;
    for(unsigned k=0;k<count;++k){
        const auto r=rv+k*stride,v=cv+k*cs;
        VsState s;s.C=c.data();
        s.V[0]={scalar(converted,v),scalar(converted,v+4),scalar(converted,v+8),1};
        s.V[3]={scalar(converted,v+12),scalar(converted,v+16),scalar(converted,v+20),0};
        s.V[7]={scalar(converted,v+24),scalar(converted,v+28),0,1};
        s.V[9]={scalar(converted,v+32),scalar(converted,v+36),scalar(converted,v+40),0};
        const V4 b{scalar(raw,r+32),scalar(raw,r+36),scalar(raw,r+40),0},n=s.V[3];
        equal(s.V[9],b,"Production declaration preserves the actual arcade GPU basis");
        const V4 u=cross(b,n),w=cross(u,b),eye{c[17].x-s.V[0].x,c[17].y-s.V[0].y,c[17].z-s.V[0].z,0};
        pc_shader_run_vs(vs,s);
        for(unsigned j=0;j<3;++j)equal(s.oT[1+j],{dot(u,c[72+j]),dot(b,c[72+j]),dot(w,c[72+j]),eye[j]},"Independent original tangent matrix and eye vector");
        equal(s.oT[5],{-16,-16,-16,-16},"Water convention is scoped to the private shader");
        const float front=-dot(n,c[37]),back=dot(n,c[37]);
        V4 fd{},bd{};
        for(unsigned j=0;j<4;++j){const float ambient=(front*c[26][j]+c[27][j])*c[19][j]+c[20][j];
            fd[j]=std::max(front,c[0][j])*c[18][j]*c[21][j]+ambient;
            bd[j]=std::max(back,c[0][j])*c[18][j]*c[21][j]+ambient;}
        equal(s.oD[0],fd,"Original front diffuse lighting");equal(s.oT[6],bd,"Original back diffuse lighting");
        const auto e=normalized({-eye.x,-eye.y,-eye.z,0});
        const auto h=normalized({e.x+c[37].x,e.y+c[37].y,e.z+c[37].z,0});
        const float fs=front>0?std::pow(std::max(0.f,-dot(n,h)),c[32].w):0.f;
        const float bs=back>0?std::pow(std::max(0.f,dot(n,h)),c[32].w):0.f;
        equal(s.oD[1],{fs*c[32].x,fs*c[32].y,fs*c[32].z,1},"Original front specular lighting");
        equal(s.oT[7],{bs*c[32].x,bs*c[32].y,bs*c[32].z,1},"Original back specular lighting");
        for(unsigned sample=0;sample<4;++sample){
            const V4 image{(.2f+sample*.13f),(.3f+sample*.09f),.82f,1};
            // Conversion stores G'=254-G. The arcade branch must undo it once.
            const V4 native{image.x,254.f/255.f-image.y,image.z,1};
            V4 observed{};PsSampling io;io.arcade_water=true;
            io.sample=[&](int stage,const V4& q){if(stage==0)return native;check(stage==3,"Original two water texture reads");observed=q;return V4{.4f,.5f,.6f,.3f};};
            Ps11State p;p.io=&io;p.PC=c.data();for(unsigned j=0;j<4;++j)p.TC[j]=s.oT[j];p.VC[0]=sat(fd);p.VC[1]={.2f,.1f,.3f,1};
            pc_shader_run_ps11(ps,p);
            const float a=2*image.x-1,bn=2*image.y-1,z=2*image.z-1;
            V4 normal{};for(unsigned j=0;j<3;++j)normal[j]=s.oT[j+1].x*a+s.oT[j+1].y*bn+s.oT[j+1].z*z;
            const float nn=dot(normal,normal),ee=dot(eye,eye);
            for(unsigned j=0;j<3;++j){normal[j]/=nn;}
            V4 ev{eye.x/ee,eye.y/ee,eye.z/ee,0},reflection{};const float d=dot(normal,ev);
            for(unsigned j=0;j<3;++j)reflection[j]=2*normal[j]*d-ev[j];
            equal(normalized(observed),normalized(reflection),"Independent FP342 reciprocal-square cube direction");
            const auto front_color=sat(fd);
            equal(p.R[0],{front_color.x*.7f+.4f*.3f,front_color.y*.7f+.5f*.3f,front_color.z*.7f+.6f*.3f,front_color.w},"Original water colour and alpha equation");++pixels;
            equal(p.secondary_after_fog,{.2f,.1f,.3f,0},"Original FP342 adds the secondary highlight after fog, including at zero visibility");
        }
    }
    PcSoftD3D9Device device(16,16);PcSceneRenderer scene(device);
    std::array<unsigned char,0x960> lights{};std::array<unsigned char,0x54> fog{};
    driving::Bytes fog_view(fog.data(),fog.size());fog_view.put32(0,1);fog_view.putf(0x10,.0004f);fog_view.put32(0x14,0xfaf8f4);
    const bool prior=enhancements::tweak_on(enhancements::Tweak::ArcadeModels);
    for(unsigned mode=1;mode<=2;++mode){fog_view.put32(4,mode);
        PcEnvironmentRenderTables tables{driving::Bytes(lights.data(),lights.size()),fog_view,0};
        enhancements::set_tweak(enhancements::Tweak::ArcadeModels,false);render_environment_40d840(scene.flush_context(),0,2,tables);
        check(device.get_render_state(d3d9::RS_FOGTABLEMODE)==3,"PC linear approximation remains unchanged");
        enhancements::set_tweak(enhancements::Tweak::ArcadeModels,true);render_environment_40d840(scene.flush_context(),0,2,tables);
        check(device.get_render_state(d3d9::RS_FOGTABLEMODE)==0,"Arcade uses interpolated vertex fog");
        const auto& words=device.vs_constants[12];const V4 parameters{words[0],words[1],words[2],words[3]};
        check(parameters.w==float(mode)&&parameters.x==.0004f,"Arcade vertex program receives the authored density and mode");
        for(float depth:{1.f,100.f,1000.f,5000.f})
            check(close(arcade_vertex_fog(1,parameters,{0,0,depth,depth}),std::exp2(mode==1?-.0004f*depth:-std::pow(.0004f*depth,2))),"Original vertex fog at near and distant depths");
        enhancements::set_tweak(enhancements::Tweak::ArcadeModels,false);render_environment_40d840(scene.flush_context(),0,2,tables);
        check(device.vs_constants[12][3]==0,"Returning to PC clears the arcade vertex-fog mode");
    }
    enhancements::set_tweak(enhancements::Tweak::ArcadeModels,prior);
    std::printf("arcade_water_shader: %u checks; %u genuine vertices; %u original-equation pixel cases\n",checks,count,pixels);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Water shader exception: %s\n",e.what());return 2;}}
