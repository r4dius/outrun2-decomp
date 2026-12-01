// Owned PMT archives streamed from the host, without retaining another corpus.
#include "platform/pc_pmt_loader.hpp"
#include "support/pmt_node_bounds_reference.hpp"
#include <cstdio>
#include <cstring>
#include <stdexcept>
int main(){try{
    using namespace outrun::platform;
    unsigned banks=0,radii=0;
    for(;;){
        std::uint32_t size=0;
        const auto read=std::fread(&size,1,4,stdin);
        if(!read&&std::feof(stdin))break;
        if(read!=4||size<16||size>128u*1024u*1024u)throw std::runtime_error("Invalid PMT stream header");
        std::vector<std::uint8_t> bytes(size);
        if(std::fread(bytes.data(),1,size,stdin)!=size)throw std::runtime_error("Truncated PMT stream");
        outrun::driving::Bytes archive(bytes.data(),bytes.size());
        const auto system=archive.u32(8),video=archive.u32(12);
        if(16ull+system+video>size)throw std::runtime_error("Invalid PMT section sizes");
        PcPmtResources r;r.system.assign(bytes.begin()+16,bytes.begin()+16+system);
        r.video=bytes.data()+16+system;r.video_size=video;
        for(unsigned i=0;i<archive.u32(20);++i){
            const auto expected=test_reference::node_bounds(r,0x18u+i*0x3cu);
            const auto actual=pmt_node_bounds(r,0x18u+i*0x3cu);
            if(expected.size()!=actual.size()||(!actual.empty()&&std::memcmp(expected.data(),actual.data(),actual.size()*sizeof(float))))
                throw std::runtime_error("Node radius differs from retained reference");
            radii+=unsigned(actual.size());
        }
        ++banks;
    }
    if(!banks||!radii)throw std::runtime_error("Owned PMT input is required");
    std::printf("Node bounds stream: %u banks, %u bit-exact radii\n",banks,radii);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
