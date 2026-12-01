#include "platform/pc_ffp_alpha_test.hpp"
#include <cstdio>

namespace {
bool passes(unsigned alpha,unsigned function,unsigned reference){
    reference&=255u;
    switch(function){
    case 2:return alpha<reference;case 3:return alpha==reference;
    case 4:return alpha<=reference;case 5:return alpha>reference;
    case 6:return alpha!=reference;case 7:return alpha>=reference;
    case 8:return true;default:return false;
    }
}
}
int main(){
    unsigned checks=0;
    for(unsigned enabled=0;enabled<2;++enabled)for(unsigned function=0;function<10;++function)
        for(unsigned reference=0;reference<512;++reference){
            bool rejects=false;
            for(unsigned alpha=0;alpha<256;++alpha)rejects|=enabled&&!passes(alpha,function,reference);
            if(outrun::platform::ffp_alpha_test_can_reject(enabled!=0,function,reference)!=rejects){
                std::fprintf(stderr,"FFP alpha mismatch: enabled=%u function=%u reference=%u\n",enabled,function,reference);return 1;
            }
            ++checks;
        }
    std::printf("FFP alpha: %u states checked against all 256 rounded alpha values\n",checks);
}
