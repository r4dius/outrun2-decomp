// The automatic quit chord must be released before acknowledging the final
// console screen. Holding it forever used to wait for a 32-bit frame wrap.
#include <switch.h>
#include <cstdio>
#include <cstdlib>
int main(){
#if defined(_WIN32)
    _putenv_s("OR2_HOST_FRAMES","10");
#else
    setenv("OR2_HOST_FRAMES","10",1);
#endif
    host_pad::frame()=10;
    if(host_pad::held()!=(HidNpadButton_L|HidNpadButton_R|HidNpadButton_Plus))return 1;
    PadState pad{};
    for(unsigned entered=10;entered<64;++entered){
        host_pad::frame()=entered;
        bool released=false,finished=false;
        for(unsigned i=0;i<8;++i){
            padUpdate(&pad);
            if(!(padGetButtons(&pad)&HidNpadButton_Plus))released=true;
            if(released&&(padGetButtonsDown(&pad)&HidNpadButton_Plus)){finished=true;break;}
        }
        if(!finished){std::fprintf(stderr,"host quit never acknowledged after late entry %u\n",entered);return 1;}
    }
    // A replay may mask the first chord. Once it releases the controller,
    // the actual host script must offer another complete quit edge.
    for(unsigned delay=1;delay<=16;++delay){
        bool requested=false;
        for(unsigned f=10+delay;f<10+delay+16;++f){
            host_pad::frame()=f;
            const auto chord=HidNpadButton_L|HidNpadButton_R|HidNpadButton_Plus;
            if((host_pad::held()&chord)==chord&&(host_pad::down()&chord)){requested=true;break;}
        }
        if(!requested){std::fprintf(stderr,"host quit lost after replay delay %u\n",delay);return 1;}
    }
    std::puts("host exit: quit/release/confirmation also after delayed replay EOF");return 0;
}
