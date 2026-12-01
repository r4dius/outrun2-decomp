#include "enhancements/fsr_build/ffx_names.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
// Simulate a platform whose wide C-runtime ABI cannot consume C++ wchar_t.
extern "C" std::size_t wcslen(const wchar_t*){std::abort();}
extern "C" int wcscmp(const wchar_t*,const wchar_t*){std::abort();}
extern "C" wchar_t* wmemcpy(wchar_t*,const wchar_t*,std::size_t){std::abort();}
static unsigned checks;
static void check(bool value){++checks;if(!value)std::abort();}
int main(){
    using namespace or2_ffx;wchar_t name[64]{};char utf8[128]{};
    for(auto* text:{"r_input_color","r_input_motion_vectors","rw_luma_instability","cbFSR3Upscaler"}){
        check(from_utf8(text,name,64));check(to_utf8(name,utf8,128));check(std::strcmp(text,utf8)==0);
    }
    check(copy(name,64,L"r_input_color")==0);check(compare(name,L"r_input_color")==0);
    check(compare(name,L"r_input_motion_vectors")!=0);check(copy(name,3,L"long")==34&&name[0]==0);
    const char unicode[]="\xc3\xa9\xe6\xbc\xa2\xf0\x9f\x8f\x8e";
    check(from_utf8(unicode,name,64));check(to_utf8(name,utf8,128));check(std::strcmp(utf8,unicode)==0);
    check(!from_utf8("\xc0\x80",name,64)&&name[0]==0);
    check(!from_utf8("\xe2\x82",name,64)&&name[0]==0);
    check(!from_utf8("\xed\xa0\x80",name,64)&&name[0]==0);
    check(!from_utf8("r_input_color",name,8)&&name[0]==0);
    check(from_utf8(unicode,name,64));check(!to_utf8(name,utf8,4)&&utf8[0]==0);
    name[0]=wchar_t(0xdc00);name[1]=0;check(!to_utf8(name,utf8,128));
    std::printf("FSR names (%zu-bit wchar): %u checks passed\n",sizeof(wchar_t)*8,checks);
}
