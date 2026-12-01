#ifdef NDEBUG
#undef NDEBUG
#endif
#include "platform/pc_world_readonly_early.hpp"
#ifndef __SWITCH__
#define __SWITCH__
#endif
#include "../switch/source/switch_world_early.cpp"
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <new>
#include <stdexcept>
using namespace outrun::platform;
using namespace outrun::switch_runtime;
namespace {
unsigned checks;bool reject_new{};
void need(bool condition,const char* message){++checks;if(!condition)throw std::runtime_error(message);}
PcWorldEarlyState positive(){PcWorldEarlyState s;s.depth_enable=1;s.fill_mode=3;s.shade_mode=2;s.colour_mask=7;
    s.gameplay=s.indexed=s.main_target=s.single_sample=true;return s;}
std::vector<std::uint8_t> module(){std::vector<std::uint8_t> bytes(512);
    const auto word=[&](unsigned at,unsigned value){std::memcpy(bytes.data()+at,&value,4);};
    word(0,0x48534b44u);word(4,24);word(8,256);word(12,256);word(16,24);word(20,1);
    word(24,1);word(28,48);word(32,7);bytes[49]=1;return bytes;}
void write(const std::filesystem::path& path,const std::vector<std::uint8_t>& bytes){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));need(bool(f),"Module fixture write failed");}
}
void* operator new(std::size_t size){if(reject_new)throw std::bad_alloc();if(auto* p=std::malloc(size?size:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t size){return ::operator new(size);}
void operator delete(void* p)noexcept{std::free(p);}void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}void operator delete[](void* p,std::size_t)noexcept{std::free(p);}
int main(){try{
    PcShaderProgram program;program.version=0xffff0104u;program.blobs={2,45,37,43};
    const auto allowed=[&](const PcWorldEarlyState& s){return pc_world_readonly_early_eligible(program,s);};
    need(!allowed({}),"Unknown context admitted");need(allowed(positive()),"Exact readonly context declined");
    for(unsigned n=0;n<6;++n){auto s=positive();s.depth_enable=n;need(allowed(s)==(n==1),"Unknown depth enable admitted");
        s=positive();s.depth_write=n;need(allowed(s)==(n==0),"Depth writes admitted");s=positive();s.stencil_enable=n;need(allowed(s)==(n==0),"Stencil admitted");
        s=positive();s.fill_mode=n;need(allowed(s)==(n==3),"Non-solid mode admitted");s=positive();s.shade_mode=n;need(allowed(s)==(n==2),"Non-Gouraud mode admitted");}
    for(unsigned mask=0;mask<32;++mask){auto s=positive();s.colour_mask=mask;need(allowed(s)==(mask<16),"Unknown colour mask admitted");}
    for(unsigned n=0;n<7;++n){auto s=positive();switch(n){case 0:s.gameplay=false;break;case 1:s.indexed=false;break;case 2:s.main_target=false;break;
        case 3:s.single_sample=false;break;case 4:s.query_active=true;break;case 5:s.per_sample=true;break;case 6:s.diagnostic=true;break;}
        need(!allowed(s),"Unsupported context admitted");}
    const auto saved=program;for(unsigned n=0;n<6;++n){program=saved;switch(n){case 0:program.version=0;break;case 1:program.blobs.pop_back();break;
        case 2:program.blobs.push_back(44);break;case 3:program.blobs[0]=3;break;case 4:program.blobs[1]=15;break;case 5:program.blobs.clear();break;}
        need(!allowed(positive()),"Different pixel program admitted");}program=saved;
    auto bytes=module();need(pc_world_early_module_valid(bytes.data(),bytes.size()),"Valid module declined");
    need(!pc_world_early_module_valid(nullptr,bytes.size())&&!pc_world_early_module_valid(bytes.data(),87),"Truncated module admitted");
    for(auto at:{0u,4u,8u,12u,16u,20u,24u,28u,32u,36u,40u}){auto changed=bytes;unsigned bad=0xffffffffu;std::memcpy(changed.data()+at,&bad,4);
        need(!pc_world_early_module_valid(changed.data(),changed.size()),"Malformed module word admitted");}
    for(auto at:{49u,50u,51u}){auto changed=bytes;changed[at]^=1;
        need(!pc_world_early_module_valid(changed.data(),changed.size()),"Wrong early/sample semantics admitted");}
    namespace mock=post_aa_mock;mock::reset();SwitchWorldEarly owner;DkShader generic{},variant{},unknown{};
    const auto sources=std::array<const DkShader*,2>{&generic,&variant};
    const auto directory=std::filesystem::temp_directory_path()/("or2-world-early-owner-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(directory);const auto a=directory/"generic.dksh",b=directory/"variant.dksh";
    write(a,bytes);write(b,bytes);const auto sa=a.string(),sb=b.string();const auto paths=std::array<const char*,2>{sa.c_str(),sb.c_str()};std::string error;
    need(!owner.attempted()&&!owner.ready()&&!owner.reserved_bytes()&&mock::attempts==0,"Default path prepared resources");
    need(owner.select(&generic)==&generic&&owner.select(nullptr)==nullptr,"Unknown owner changed original pointer");
    need(!owner.initialize(nullptr,{&generic,nullptr},paths,error)&&!owner.ready()&&mock::attempts==0,"Partial source identities admitted");
    need(!owner.initialize(nullptr,sources,paths,error)&&mock::attempts==0,"Failed attempt not latched");owner.shutdown(nullptr);
    need(!owner.initialize(nullptr,sources,{"missing",sb.c_str()},error)&&!owner.ready()&&mock::attempts==0,"Missing module allocated resources");owner.shutdown(nullptr);
    auto malformed=bytes;malformed[49]=0;write(b,malformed);
    need(!owner.initialize(nullptr,sources,paths,error)&&!owner.ready()&&mock::attempts==0,"Partial module set published");owner.shutdown(nullptr);write(b,bytes);
    reject_new=true;const bool allocated=owner.initialize(nullptr,sources,paths,error);reject_new=false;
    need(!allocated&&!owner.ready()&&mock::live.empty(),"Host allocation failure escaped fallback");owner.shutdown(nullptr);
    mock::fail_attempt=mock::attempts+1u;need(!owner.initialize(nullptr,sources,paths,error)&&!owner.ready()&&mock::live.empty(),"GPU allocation failure published modules");
    owner.shutdown(nullptr);mock::fail_attempt=0;
    need(owner.initialize(nullptr,sources,paths,error)&&owner.ready()&&owner.attempted(),"Lazy owner failed valid modules");
    need(mock::live.size()==1&&mock::commands==0&&mock::waits==0,"Initialization recorded rendering commands or waits");
    const auto reserved=owner.reserved_bytes();const auto allocations=mock::allocations;const auto* selected=owner.select(&generic);
    need(selected!=&generic&&owner.select(&variant)!=&variant&&owner.select(&unknown)==&unknown&&owner.select(nullptr)==nullptr,"Exact original pointer mapping failed");
    for(unsigned n=0;n<512;++n)need(owner.initialize(nullptr,sources,paths,error)&&owner.select(&generic)==selected&&owner.reserved_bytes()==reserved,"Warm owner rebuilt its resources");
    need(mock::allocations==allocations&&mock::commands==0,"Warm selection allocated or emitted state commands");
    mock::command();owner.shutdown(reinterpret_cast<DkQueue>(1));
    need(mock::live.empty()&&mock::waits==1&&!owner.ready()&&!owner.attempted()&&owner.select(&generic)==&generic,"Shutdown left pending resources or stale maps");
    owner.shutdown(nullptr);need(mock::waits==1&&mock::live.empty(),"Empty shutdown waited or freed twice");
    need(owner.initialize(nullptr,sources,paths,error),"Owner could not retry after reinitialization");owner.shutdown(nullptr);
    std::filesystem::remove(a);std::filesystem::remove(b);std::filesystem::remove(directory);
    std::printf("World readonly early: %u guard/module/actual-owner lifecycle checks; no shader rendering simulated\n",checks);return 0;
}catch(const std::exception& error){reject_new=false;std::fprintf(stderr,"FAIL: %s\n",error.what());return 1;}}
