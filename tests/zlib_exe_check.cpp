// zlib_exe_check FILE...: the EXE's embedded zlib 1.2.1 inflate (43A940 inflateInit_, 43AA80
// inflate and their helpers, translated by x86tr into tests/zlib_exe_tr.cpp) against the zlib
// the port links, on the game's .sz files: the same bytes out, the same end state. The EXE's
// malloc / free (580253 / 580BC2) are a bump arena. Needs OR2_EXE (the .rdata tables).
#include "platform/race_translated.hpp"
#include "system/exe_image.hpp"
#include <zlib.h>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>
namespace outrun::platform {
extern const TranslatedFunction zlibexe_functions[];
}
using namespace outrun::platform;
namespace {
constexpr std::uint32_t InBase=0x20000000u,OutBase=0x30000000u,OutSize=0x10000u,HeapBase=0x31000000u,HeapSize=0x100000u,
    StreamBase=0x32000000u;
std::vector<std::uint8_t> read_file(const char* path){
    std::vector<std::uint8_t> d;std::FILE* f=std::fopen(path,"rb");if(!f)return d;
    std::uint8_t b[65536];std::size_t n;while((n=std::fread(b,1,sizeof b,f))>0)d.insert(d.end(),b,b+n);std::fclose(f);return d;}
bool host_inflate(const std::vector<std::uint8_t>& in,std::vector<std::uint8_t>& out,int& rc){
    z_stream s{};s.next_in=const_cast<Bytef*>(in.data());s.avail_in=uInt(in.size());
    if(inflateInit(&s)!=Z_OK)return false;
    std::vector<std::uint8_t> chunk(OutSize);rc=Z_OK;
    while(rc==Z_OK){s.next_out=chunk.data();s.avail_out=OutSize;rc=inflate(&s,Z_NO_FLUSH);out.insert(out.end(),chunk.data(),chunk.data()+(OutSize-s.avail_out));}
    inflateEnd(&s);return true;}
}
int main(int argc,char** argv){
    if(!exe_image_loaded()&&!exe_image_autoload()){std::fprintf(stderr,"zlib_exe_check: set OR2_EXE\n");return 2;}
    std::vector<std::uint8_t> image(exe_image_bytes(ExeImageBase,ExeImageSize),exe_image_bytes(ExeImageBase,ExeImageSize)+ExeImageSize);
    static const TranslatedPops pops[]={{0,0}};
    const TranslatedModule mod{zlibexe_functions,pops};
    int bad=0,same=0;std::uint64_t bytes=0;
    for(int a=1;a<argc;++a){
        const auto in=read_file(argv[a]);
        if(in.empty()){std::printf("%s: unreadable\n",argv[a]);++bad;continue;}
        std::vector<std::uint8_t> want;int want_rc=0;host_inflate(in,want,want_rc);
        std::vector<std::uint8_t> inbuf=in,out(OutSize),heap(HeapSize),strm(0x38);
        std::uint32_t heap_top=HeapBase;
        PcRaceMemory m;
        m.map(ExeImageBase,image.data(),image.size());m.map(InBase,inbuf.data(),inbuf.size());
        m.map(OutBase,out.data(),out.size());m.map(HeapBase,heap.data(),heap.size());m.map(StreamBase,strm.data(),strm.size());
        PcRaceService service=[&](const PcRaceCall& k)->std::uint32_t{
            if(k.pc==0x580253u){const std::uint32_t r=heap_top;heap_top+=(k.args[0]+15u)&~15u;
                if(heap_top>HeapBase+HeapSize)throw std::runtime_error("arena full");return r;}
            if(k.pc==0x580bc2u)return 0;
            char t[64];std::snprintf(t,sizeof t,"unexpected call %06X",k.pc);throw std::runtime_error(t);};
        std::vector<std::uint8_t> got;int rc=0;std::string error;
        try{
            m.put32(StreamBase,InBase);m.put32(StreamBase+4u,std::uint32_t(in.size()));
            rc=int(translated_call(m,service,mod,0x43a940u,0,{StreamBase,0x625e20u,0x38u}));
            if(rc!=0)throw std::runtime_error("inflateInit_ "+std::to_string(rc));
            while(rc==0){
                m.put32(StreamBase+0xcu,OutBase);m.put32(StreamBase+0x10u,OutSize);
                rc=int(translated_call(m,service,mod,0x43aa80u,0,{StreamBase,0u}));
                const std::uint32_t produced=OutSize-m.u32(StreamBase+0x10u);
                got.insert(got.end(),out.data(),out.data()+produced);
            }
        }catch(const std::exception& e){error=e.what();}
        bytes+=got.size();
        if(!error.empty()||rc!=want_rc||got!=want){
            ++bad;std::size_t at=0;while(at<got.size()&&at<want.size()&&got[at]==want[at])++at;
            std::printf("%s: DIFF exe rc %d (%zu bytes) host rc %d (%zu bytes), first difference at %zu %s\n",argv[a],rc,got.size(),want_rc,want.size(),at,error.c_str());}
        else ++same;
    }
    std::printf("zlib_exe_check: %d same, %d differ, %llu bytes inflated\n",same,bad,(unsigned long long)bytes);
    return bad?1:(!same||!bytes)?2:0;
}
