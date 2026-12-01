#include "storage.hpp"
#include <csetjmp>
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern "C" [[noreturn]] void catchReturnFromMain(int status);
int or2_test_native_entry(int argc,char** argv);
namespace {
std::jmp_buf after_wait;
unsigned checks{},shutdowns{},requests{},waits{},sequence{};
int request_rc{};
void require(bool ok){++checks;if(!ok){std::fprintf(stderr,"native exit check %u failed\n",checks);std::exit(1);}}
}
namespace outrun::ps5_runtime {
bool prepare_native_storage(int,char**,std::string&) noexcept{return false;}
}
int or2_ps5_main(int,char**){require(false);return 9;}
void application_shutdown(){require(sequence++==0u);++shutdowns;}
extern "C" int sceSystemServiceLoadExec(const char* path,const char* argv[]){
    require(sequence++==1u);require(shutdowns==1u);require(std::strcmp(path,"exit")==0);require(argv==nullptr);
    ++requests;return request_rc;
}
extern "C" int sceKernelUsleep(unsigned int microseconds){
    require(sequence>=2u);require(requests==1u);require(microseconds==100000u);
    if(++waits==3u)std::longjmp(after_wait,1); // emulate the shell taking ownership; the hook must not return
    return 0;
}
int main(){
    require(or2_test_native_entry(0,nullptr)==1); // an early storage failure still reaches the CRT's hook
    for(int status:{0,1,3})for(int rc:{0,-1}){
        shutdowns=requests=waits=sequence=0;request_rc=rc;
        if(setjmp(after_wait)==0){catchReturnFromMain(status);}
        require(shutdowns==1u);require(requests==1u);require(waits==3u);require(sequence==2u);
    }
    std::printf("ps5_native_exit: %u checks; cleanup before shell close, success/refusal, no CRT fallthrough\n",checks);
}
