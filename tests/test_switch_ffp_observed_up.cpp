#ifdef NDEBUG
#undef NDEBUG
#endif
#ifndef __SWITCH__
#define __SWITCH__
#endif
#include "../switch/source/switch_ffp_observed_up.cpp"
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <new>
#include <stdexcept>
#include <string>

using namespace outrun::switch_runtime;
namespace {
unsigned checks;bool reject_new{};
void need(bool condition,const char* message){++checks;if(!condition)throw std::runtime_error(message);}
constexpr std::array<std::array<std::uint32_t,47>,2> Keys{{
#include "../switch/source/pc_ffp_observed_up_states.inc"
}};
bool passes(unsigned alpha,unsigned function,unsigned reference){
    reference&=255u;
    switch(function){case 2:return alpha<reference;case 3:return alpha==reference;case 4:return alpha<=reference;
    case 5:return alpha>reference;case 6:return alpha!=reference;case 7:return alpha>=reference;case 8:return true;default:return false;}
}
std::vector<std::uint8_t> module(){
    std::vector<std::uint8_t> bytes(512);
    const auto word=[&](unsigned at,unsigned value){std::memcpy(bytes.data()+at,&value,4);};
    word(0,0x48534b44u);word(4,24);word(8,256);word(12,256);word(16,24);word(20,1);
    word(24,1);word(28,48);word(32,7);return bytes;
}
void write(const std::filesystem::path& path,const std::vector<std::uint8_t>& bytes){
    std::ofstream file(path,std::ios::binary);file.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
    need(bool(file),"Module fixture write failed");
}
}
void* operator new(std::size_t size){if(reject_new)throw std::bad_alloc();if(auto* p=std::malloc(size?size:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t size){return ::operator new(size);}
void operator delete(void* p)noexcept{std::free(p);}void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}void operator delete[](void* p,std::size_t)noexcept{std::free(p);}
int main(){try{
    for(auto key:Keys){
        const bool enabled=key[45]!=0u;
        need(switch_ffp_observed_up_matches(key.data(),47,enabled,enabled?7u:8u,0,true),"Exact observed state declined");
        for(unsigned word=0;word<47;++word){auto changed=key;changed[word]^=0x100u;
            need(!switch_ffp_observed_up_matches(changed.data(),47,enabled,enabled?7u:8u,0,true),"Changed state word admitted");}
        need(!switch_ffp_observed_up_matches(nullptr,47,enabled,7,0,true),"Null state admitted");
        need(!switch_ffp_observed_up_matches(key.data(),46,enabled,7,0,true),"Short state admitted");
        need(!switch_ffp_observed_up_matches(key.data(),48,enabled,7,0,true),"Different state extent admitted");
        for(unsigned enabled=0;enabled<2;++enabled)for(unsigned function=0;function<10;++function)for(unsigned reference=0;reference<512;++reference){
            bool can_reject=false;for(unsigned alpha=0;alpha<256;++alpha)can_reject|=enabled&&!passes(alpha,function,reference);
            key[45]=enabled&&function!=8u?function:0u;
            need(switch_ffp_observed_up_matches(key.data(),47,enabled!=0u,function,reference,true)==!can_reject,"Live rounded alpha rejection proof disagrees");
            need(!switch_ffp_observed_up_matches(key.data(),47,enabled!=0u,function,reference,false),"Multisample path changed");
        }
        key[45]=7u;
        for(unsigned reference=1;reference<256;++reference)
            need(!switch_ffp_observed_up_matches(key.data(),47,true,7,reference,true),"Rejecting GEQUAL alpha test lost");
    }
    auto bytes=module();need(switch_ffp_observed_up_module_valid(bytes.data(),bytes.size()),"Valid fragment module declined");
    need(!switch_ffp_observed_up_module_valid(nullptr,512)&&!switch_ffp_observed_up_module_valid(bytes.data(),87),"Truncated module admitted");
    for(auto at:{0u,4u,8u,12u,16u,20u,24u,28u,32u,36u,40u}){auto bad=bytes;unsigned value=~0u;std::memcpy(bad.data()+at,&value,4);
        need(!switch_ffp_observed_up_module_valid(bad.data(),bad.size()),"Malformed program header admitted");}
    for(auto at:{49u,50u,51u}){auto bad=bytes;bad[at]=1;
        need(!switch_ffp_observed_up_module_valid(bad.data(),bad.size()),"Early/sample/depth export admitted");}
    auto extra=bytes;extra.push_back(0);need(!switch_ffp_observed_up_module_valid(extra.data(),extra.size()),"Trailing invalid module bytes admitted");

    namespace mock=post_aa_mock;mock::reset();SwitchFfpObservedUp owner;
    auto key=Keys[1];key[45]=7;
    need(!owner.ready()&&!owner.attempted()&&owner.reserved_bytes()==0&&mock::attempts==0,"Default owner prepared resources");
    need(!owner.select(nullptr,key.data(),47,true,7,1,true)&&!owner.attempted(),"Rejecting alpha state loaded optional module");
    need(!owner.select(nullptr,key.data(),47,true,7,0,false)&&!owner.attempted(),"Multisample state loaded optional module");
    auto unknown=key;unknown[46]=3;need(!owner.select(nullptr,unknown.data(),47,true,7,0,true)&&!owner.attempted(),"Unknown fog state loaded code");
    const auto directory=std::filesystem::temp_directory_path()/("or2-ffp-observed-owner-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(directory);const auto file=directory/"optional.dksh";const auto path=file.string();
    need(!owner.initialize(nullptr,path.c_str())&&!owner.ready()&&owner.attempted()&&mock::attempts==0,"Missing optional file changed fallback");
    write(file,bytes);need(!owner.initialize(nullptr,path.c_str())&&mock::attempts==0,"Missing-file failure retried every draw");owner.shutdown(nullptr);
    auto bad=bytes;bad[49]=1;write(file,bad);
    need(!owner.initialize(nullptr,path.c_str())&&!owner.ready()&&mock::attempts==0,"Malformed optional file allocated code");owner.shutdown(nullptr);write(file,bytes);
    reject_new=true;const bool allocated=owner.initialize(nullptr,path.c_str());reject_new=false;
    need(!allocated&&!owner.ready()&&mock::live.empty(),"Host allocation failure escaped fallback");owner.shutdown(nullptr);
    mock::fail_attempt=mock::attempts+1u;
    need(!owner.initialize(nullptr,path.c_str())&&!owner.ready()&&mock::live.empty(),"GPU allocation failure published code");
    need(!owner.initialize(nullptr,path.c_str()),"GPU allocation failure was not latched");owner.shutdown(nullptr);mock::fail_attempt=0;
    need(owner.initialize(nullptr,path.c_str())&&owner.ready()&&owner.attempted(),"Valid optional module refused");
    need(owner.reserved_bytes()==DK_MEMBLOCK_ALIGNMENT&&mock::live.size()==1u&&mock::commands==0u&&mock::waits==0u,"Optional program used extra code blocks or commands");
    const auto* selected=owner.select(nullptr,key.data(),47,true,7,0,true);need(selected!=nullptr,"Ready module not selected");
    const auto allocations=mock::allocations;
    reject_new=true;
    for(unsigned n=0;n<1024;++n){auto first=Keys[0];
        need(owner.select(nullptr,first.data(),47,false,8,255,true)==selected,"First key did not share the immutable program");
        need(owner.select(nullptr,key.data(),47,true,7,0,true)==selected,"Second key rebuilt the program");
        need(owner.select(nullptr,key.data(),47,true,7,128,true)==nullptr,"Warm owner lost GEQUAL alpha rejection");
    }
    reject_new=false;
    need(mock::allocations==allocations&&mock::commands==0&&mock::waits==0,"Warm match allocated, waited or recorded driver state");
    mock::command();owner.shutdown(reinterpret_cast<DkQueue>(1));
    need(mock::live.empty()&&mock::waits==1&&!owner.ready()&&!owner.attempted(),"Shutdown freed code before queue completion");
    owner.shutdown(nullptr);need(mock::waits==1&&mock::live.empty(),"Empty shutdown waited or freed twice");
    need(owner.initialize(nullptr,path.c_str()),"Reinitialization did not clear unavailable latch");
    mock::command();dkQueueWaitIdle(reinterpret_cast<DkQueue>(1));owner.shutdown(nullptr);
    need(mock::live.empty()&&mock::waits==2,"Enclosing idle shutdown contract failed");
    std::filesystem::remove(file);std::filesystem::remove(directory);
    std::printf("Observed UP FFP: %u exact-key/alpha/module/owner checks; no GPU rendering simulated\n",checks);return 0;
}catch(const std::exception& error){reject_new=false;std::fprintf(stderr,"FAIL: %s\n",error.what());return 1;}}
