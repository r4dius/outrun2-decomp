#include "platform/psp_stage_runtime.hpp"
#include "platform/pc_render_queue.hpp"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <zlib.h>
using namespace outrun::platform;
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
int main(int argc,char** argv){
    namespace fs=std::filesystem;
    try{
        require(argc==3,"usage: psp_runtime_check ALL.PSP scratch-directory");
        fs::path scratch=fs::absolute(argv[2]);require(!fs::exists(scratch),"scratch must be new");fs::create_directories(scratch);
        // The launch working directory has no data: all paths are resolved explicitly.
        {std::ofstream out(scratch/"options.ini");out<<"psp_archive="<<fs::absolute(argv[1]).generic_string()<<"\npsp_native_stages=palm\n";}
        std::string error;require(psp::configure(scratch.string(),scratch.string(),true,error),error.c_str());
        psp::set_sink([](std::vector<psp::Submission>){});
        std::vector<std::uint8_t> bytes,section,compressed;
        require(psp::read_asset("\\Stage\\PALM\\cs_CS_PALM_pmt.sz",false,bytes,error)==psp::ReadResult::ready,error.c_str());
        auto model=psp::parse_pmt(bytes,error);require(bool(model),error.c_str());
        require(psp::read_asset("Stage/PALM/cs_CS_PALM_bin.sz",true,section,error)==psp::ReadResult::ready,error.c_str());
        require(psp::read_asset("Stage/PALM/cs_CS_PALM_bin.sz",false,compressed,error)==psp::ReadResult::ready,error.c_str());
        std::vector<std::uint8_t> uncompressed(section.size());uLongf size=uncompressed.size();require(uncompress(uncompressed.data(),&size,compressed.data(),compressed.size())==Z_OK&&section==uncompressed,"section compressed transport changed bytes");
        require(psp::read_asset("Stage/BEAC/cs_CS_BEAC_pmt.sz",true,bytes,error)==psp::ReadResult::unhandled,"native whitelist ignored");
        PcRenderQueue opaque,alpha;PcRenderView view;view.frustum_95bf40={-1,1,-1,1,1,1e8f};
        auto camera=psp::Identity;camera[14]=-1e6f;std::memcpy(view.view_95d860.data(),camera.data(),64);
        std::array<std::uint8_t,64> storage;std::memcpy(storage.data(),psp::Identity.data(),64);
        outrun::driving::PcMatrixStack stack{outrun::driving::Bytes(storage.data(),64),0,0,1};
        PcRenderContext context{opaque,alpha,view,stack,{},100};
        outrun::driving::Bytes owner(section.data()+4,section.size()-4);unsigned selections=0,marked=0;
        for(unsigned oi=0;oi<6;++oi){const auto table=owner.u32(8+oi*4);if(!table)continue;
            const auto entries=owner.u32(table)/4;
            for(unsigned i=0;i<entries;++i){const auto at=table+owner.u32(table+i*4);unsigned count=0;while(std::uint16_t(owner.i16(at+count*2))!=65535)++count;
                opaque.count=opaque.matrix_count=0;
                psp::queue_object(context,*model,123,oi,owner.sub(at,count*2+2),1,0);
                require(opaque.count==count,"native section node omitted or expanded");
                for(unsigned n=0;n<count;++n){const auto id=std::uint16_t(owner.i16(at+n*2));const auto& entry=opaque.entries[n];require(entry[6]==(id&32767),"node index differs");require(bool(entry[13]&0x40000000u)==bool(id&32768),"section flag lost");++selections;marked+=(id>>15);}
            }
        }
        // Culling is exercised independently of the archive lists.
        auto culled=psp::Model{};culled.objects.resize(1);auto& object=culled.objects[0];object.nodes.resize(1);object.meshes.resize(1);object.nodes[0].mesh[0]=0;object.nodes[0].centre={0,0,1e7f};object.nodes[0].radius=1;
        opaque.count=opaque.matrix_count=0;psp::queue_object(context,culled,1,0,outrun::driving::Bytes(nullptr,0),1,0);require(opaque.count==0,"behind-camera sphere not culled");
        psp::set_sink({});require(psp::read_asset("Stage/PALM/cs_CS_PALM_pmt.sz",true,bytes,error)==psp::ReadResult::failed,"native assets served without renderer");
        fs::remove(scratch/"options.ini");fs::remove(scratch);
        std::printf("Palm sections: %u exact selections, %u high-bit flags; relocation, transport, whitelist and culling OK\n",selections,marked);return 0;
    }catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}
}
