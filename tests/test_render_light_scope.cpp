#include "platform/pc_render_light_scope.hpp"
#include <cstdio>
#include <initializer_list>
#include <stdexcept>
namespace {
unsigned checks;
void check(bool value){++checks;if(!value)throw std::runtime_error("Native light Scene authorization mismatch");}
}
int main(){
    using outrun::platform::PcRenderLightContextScope;
    for(unsigned mode:{0u,13u,16u,18u,32u})for(bool photo:{false,true})
        for(bool worker:{false,true})for(bool requested:{false,true})for(bool inherited:{false,true}){
            bool authority=inherited;
            try{
                PcRenderLightContextScope scope(authority,mode,photo,worker,requested);
                const bool allowed=requested&&!photo&&!worker&&(mode==16u||mode==18u);
                check(authority==allowed);
                {PcRenderLightContextScope nested_photo(authority,16u,true,false,true);check(!authority);}
                check(authority==allowed);
                {PcRenderLightContextScope nested_menu(authority,32u,false,false,true);check(!authority);}
                check(authority==allowed);
                throw 1;
            }catch(int){check(authority==inherited);}
        }
    std::printf("Native light Scene scope: %u mode/photo/worker/request/nesting/throw checks\n",checks);
}
