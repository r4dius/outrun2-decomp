#include "platform/scud_f40_convert.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <chrono>
#include <zlib.h>
using Buffer=std::vector<std::uint8_t>;
Buffer read(const char* path){std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){Buffer output;std::string error;
    if(outrun::platform::convert_scud_f40("missing.zip",{0},output,error)||!output.empty()||error.empty())return 1;
    if(argc==1){std::cout<<"Invalid conversion input rejected\n";return 0;}
    if(argc!=4)return 2;
    const auto donor=read(argv[2]),packed=read(argv[3]);const auto start=std::chrono::steady_clock::now();
    if(!outrun::platform::convert_scud_f40(argv[1],donor,output,error)){std::cerr<<error<<"\n";return 1;}
    Buffer expected(16*1024*1024),actual(expected.size());uLongf a=actual.size(),b=expected.size();
    if(uncompress(actual.data(),&a,output.data(),uLong(output.size()))!=Z_OK||uncompress(expected.data(),&b,packed.data(),uLong(packed.size()))!=Z_OK)return 1;
    actual.resize(a);expected.resize(b);if(actual!=expected){std::cerr<<"Native payload differs from golden archive\n";return 1;}
    std::cout<<"Exact native payload: "<<a<<" bytes; conversion "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<" s\n";return 0;
}
