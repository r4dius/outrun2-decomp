// PC check of the Vita device's generated Cg (vita/source/gl_shaders.cpp):
// writes one program per D3D9 shader blob (vertex, ps 1.1, ps 1.4), the
// fixed-function stage cascade with every D3DTOP / argument, the alpha tests
// and fogs, as files <out>/<name>.vs.cg / .fs.cg. Cg is close enough to HLSL
// shader model 3 for Microsoft's fxc to find syntax and type errors
// (vita/tests/cg_check.sh) before the console's compiler sees them.
#include "gl_shaders.hpp"
#include <cstdio>
#include <string>
using namespace outrun::vita_runtime;
// gl_display.cpp (not linked here): the diagnostic mode the generator reads.
unsigned outrun::vita_runtime::g_vita_debug=0;
namespace {
std::string folder;
unsigned written=0;
void put(const std::string& name,const std::string& text){
    if(std::FILE* f=std::fopen((folder+"/"+name).c_str(),"wb")){std::fputs(text.c_str(),f);std::fclose(f);++written;}
}
}
int main(int argc,char** argv){
    if(argc<4){std::fprintf(stderr,"usage: cg_check <out folder> <vs blob count> <ps11 count> <ps14 count>\n");return 2;}
    folder=argv[1];
    const unsigned vs_count=unsigned(std::stoul(argv[2])),ps11_count=unsigned(std::stoul(argv[3])),ps14_count=unsigned(std::stoul(argv[4]));
    // Every vertex blob alone, all inputs fed (D3DCOLOR on v5), every output.
    for(unsigned b=0;b<vs_count;++b){
        VertexKey k;k.blobs={std::int32_t(b)};k.inputs=0xffffu;k.colours=1u<<5;
        put("vs_"+std::to_string(b)+".vs.cg",vertex_native_cg(k,0x3fu|VarySpecular|VaryFog));
    }
    // Every pixel blob alone, every stage a 2D texture (cubes on stage 1 for a second set).
    for(unsigned kind=1;kind<=2;++kind){
        const unsigned count=kind==1?ps11_count:ps14_count;
        for(unsigned b=0;b<count;++b)for(unsigned cube=0;cube<2;++cube){
            FragmentKey k;k.kind=kind;k.blobs={std::int32_t(b)};k.texture_2d=cube?0x3du:0x3fu;k.texture_cube=cube?0x02u:0u;
            k.alpha_func=4;k.fog_mode=3;k.fog_depth_w=true;
            const auto name=std::string(kind==1?"ps11_":"ps14_")+std::to_string(b)+(cube?"_cube":"");
            put(name+".fs.cg",fragment_cg(k,k.varyings()));
        }
    }
    // The fixed-function cascade: every operation with texture / diffuse / complement / alpha replicate arguments.
    const std::uint32_t ops[]{2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,18,19,20,21,24,25,26};
    for(auto op:ops){
        FragmentKey k;k.kind=0;k.stage_count=2;k.specular_add=true;
        k.stages[0]={op,{2,0,4},op,{2,0,3},1,0,1};
        k.stages[1]={op,{1,2|16,6|32},4,{1,2,5},5,1,2};
        k.alpha_func=op%8+1;k.fog_mode=op%5;k.fog_depth_w=op&1;
        put("ffp_"+std::to_string(op)+".fs.cg",fragment_cg(k,k.varyings()));
    }
    // The CPU-transformed vertex stage for every varying set used above.
    for(std::uint32_t v:{0u,1u,3u,VarySpecular|0x0fu,VarySpecular|0x3fu,VaryFog|1u,VaryDepth|3u,0x3fu|VarySpecular|VaryFog})
        put("cpu_"+std::to_string(v)+".vs.cg",vertex_cg(v));
    std::printf("%u programs written to %s\n",written,folder.c_str());
    return 0;
}
