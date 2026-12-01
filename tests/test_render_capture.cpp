#include "platform/render_capture.hpp"
#include <array>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <thread>
#include <vector>
#include <zlib.h>
using namespace outrun::platform;
int main(int argc,char** argv){try{
    unsigned checks=0;auto check=[&](bool b){++checks;if(!b)throw std::runtime_error("Render capture regression");};
    check(argc==2);const std::string path=argv[1];
    check(!take_render_capture_request());std::thread worker([]{request_render_capture();request_render_capture();});worker.join();
    check(take_render_capture_request()&&!take_render_capture_request());
    render_capture_result(true);check(take_render_capture_result()==1&&take_render_capture_result()==0);
    render_capture_result(false);check(take_render_capture_result()==-1);
    const std::array<std::uint8_t,32> pixels{255,0,0,0,0,255,0,11,0,0,255,22,99,99,99,99,
        1,2,3,33,4,5,6,44,7,8,9,55,88,88,88,88};
    check(!write_capture_png(path,3,2,pixels.data(),31,16));
    check(!write_capture_png(path,3,2,pixels.data(),32,11));
    check(write_capture_png(path,3,2,pixels.data(),32,16));
    std::ifstream file(path,std::ios::binary);const std::vector<unsigned char> png{std::istreambuf_iterator<char>(file),{}};
    auto word=[&](std::size_t at){return (std::uint32_t(png.at(at))<<24)|(std::uint32_t(png.at(at+1))<<16)|(std::uint32_t(png.at(at+2))<<8)|png.at(at+3);};
    check(png.size()>32&&word(0)==0x89504e47u&&word(16)==3&&word(20)==2);
    std::vector<std::uint8_t> compressed;
    for(std::size_t at=8;at+12<=png.size();){const auto n=word(at);check(at+n+12<=png.size());
        check(std::uint32_t(crc32(0,png.data()+at+4,n+4))==word(at+n+8));
        if(png[at+4]=='I'&&png[at+5]=='D')compressed.insert(compressed.end(),png.begin()+at+8,png.begin()+at+8+n);
        at+=n+12;
    }
    std::array<std::uint8_t,26> raw{};uLongf size=raw.size();check(uncompress(raw.data(),&size,compressed.data(),compressed.size())==Z_OK&&size==26);
    for(unsigned y=0;y<2;++y){check(raw[y*13]==0);for(unsigned x=0;x<3;++x){
        for(unsigned c=0;c<3;++c)check(raw[y*13+1+x*4+c]==pixels[y*16+x*4+c]);
        check(raw[y*13+1+x*4+3]==255);
    }}
    file.close();check(std::remove(path.c_str())==0);
    std::printf("Render capture: %u request, padded-row, dimensions, CRC and decoded-pixel checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}}
