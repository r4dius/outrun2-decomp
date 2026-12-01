#include "platform/psp_stage_data.hpp"
#include <cstdio>
#include <cstring>
#include <stdexcept>
using namespace outrun::platform::psp;
int main(int argc,char** argv){
    try{
        if(argc<3){std::fprintf(stderr,"usage: psp_stage_check ALL.PSP STAGE...\n");return 2;}
        Archive archive;std::string error;
        if(!archive.open(argv[1],error))throw std::runtime_error(error);
        if(Archive::hash_path("Stage/PALM/cs_CS_PALM_pmt")!=Archive::hash_path("\\STAGE\\PALM\\CS_CS_PALM_PMT"))throw std::runtime_error("archive hash normalization");
        for(int i=2;i<argc;++i){const std::string stem=std::string("Stage/")+argv[i]+"/cs_CS_"+argv[i];std::vector<std::uint8_t> bytes;
            if(!archive.read(stem+"_pmt",bytes,error))throw std::runtime_error(error);
            auto model=parse_pmt(bytes,error);if(!model)throw std::runtime_error(std::string(argv[i])+": "+error);
            auto bad=bytes;bad.resize(31);if(parse_pmt(bad,error))throw std::runtime_error("accepted truncated model");
            bad=bytes;std::fill(bad.begin()+20,bad.begin()+24,0xff);if(parse_pmt(bad,error))throw std::runtime_error("accepted invalid node offset");
            std::vector<std::uint8_t> section,owner;
            if(!archive.read(stem+"_bin",section,error)||!section_owner_image(section,owner,error))throw std::runtime_error(error);
            if(owner.size()!=section.size()+4||std::memcmp(owner.data()+4,section.data(),section.size()))throw std::runtime_error("section flags or bytes changed");
            bad=section;bad.resize(32);if(section_owner_image(bad,owner,error))throw std::runtime_error("accepted truncated sections");
            std::printf("%s objects=%zu draws=%zu textures=%zu packed=%llu texture=%llu bbox=%u projection=%u animation=%u OK\n",argv[i],model->objects.size(),model->draws.size(),model->textures.size(),(unsigned long long)model->packed_vertex_bytes,(unsigned long long)model->texture_bytes,model->bbox_commands,model->runtime_projections,model->animated_nodes);
        }
        return 0;
    }catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}
}
