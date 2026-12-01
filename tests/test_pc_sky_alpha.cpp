#include "platform/pc_sky_alpha.hpp"
#include <cstdio>
#include <cstdlib>
using namespace outrun::platform;
namespace {
unsigned checks;
void check(bool value,const char* message){++checks;if(!value){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
PcSkyAlphaState admitted(){
    PcSkyAlphaState state;state.colour_write=8;state.fill_mode=3;state.shade_mode=2;
    state.source_blend=5;state.destination_blend=6;state.blend_operation=1;
    state.main_target=state.single_sample=state.texture_2d=true;return state;
}
}
int main(){
    PcShaderProgram vertex,pixel;vertex.version=0xfffe0101u;vertex.blobs={70};pixel.version=0xffff0104u;pixel.blobs={2,15,37,43};
    const auto allowed=[&](const PcSkyAlphaState& state){return pc_sky_alpha_only_eligible(vertex,pixel,state);};
    check(allowed(admitted()),"exact sampled-alpha family rejected");
    for(unsigned mask=0;mask<32;++mask){auto state=admitted();state.colour_write=mask;check(allowed(state)==(mask==8),"RGB or unknown write mask admitted");}
    for(unsigned fog=0;fog<9;++fog){auto state=admitted();state.fog_mode=fog;check(allowed(state)==(fog<=4),"alpha-changing or unknown fog admitted");}
    for(unsigned factor=0;factor<=17;++factor){
        const bool expected=(factor>=1&&factor<=11)||factor==14||factor==15;
        auto state=admitted();state.source_blend=factor;check(allowed(state)==expected,"unsupported source alpha factor admitted");
        state=admitted();state.destination_blend=factor;check(allowed(state)==expected,"unsupported destination alpha factor admitted");
    }
    for(unsigned operation=0;operation<8;++operation){auto state=admitted();state.blend_operation=operation;check(allowed(state)==(operation>=1&&operation<=5),"unsupported alpha blend operation admitted");}
    for(unsigned mode=0;mode<6;++mode){auto state=admitted();state.fill_mode=mode;check(allowed(state)==(mode==3),"non-solid mode admitted");
        state=admitted();state.shade_mode=mode;check(allowed(state)==(mode==2),"non-Gouraud mode admitted");}
    for(unsigned flag=0;flag<8;++flag){auto state=admitted();
        switch(flag){case 0:state.main_target=false;break;case 1:state.single_sample=false;break;case 2:state.texture_2d=false;break;
        case 3:state.query_active=true;break;case 4:state.stencil=true;break;case 5:state.diagnostic=true;break;case 6:state.per_sample=true;break;case 7:state.separate_alpha=true;break;}
        check(!allowed(state),"unsupported rendering context admitted");
    }
    const auto saved_vertex=vertex,saved_pixel=pixel;
    for(unsigned part=0;part<7;++part){vertex=saved_vertex;pixel=saved_pixel;
        switch(part){case 0:vertex.version=0;break;case 1:pixel.version=0xffff0101u;break;case 2:vertex.blobs={71};break;
        case 3:vertex.blobs.push_back(70);break;case 4:pixel.blobs.pop_back();break;case 5:pixel.blobs[1]=16;break;case 6:pixel.blobs.push_back(44);break;}
        check(!allowed(admitted()),"different linked shader program admitted");
    }
    vertex=saved_vertex;pixel=saved_pixel;
    // Unrelated exposure metadata cannot authorize a different linked program.
    vertex.exposure_alpha=pixel.exposure_alpha=true;pixel.blobs={2,15,37,44};
    check(!allowed(admitted()),"exposure metadata authorizes different alpha math");
    std::printf("Sky sampled-alpha guard: %u checks; exact programs, alpha-only writes, fog, blend and context fallback\n",checks);
}
