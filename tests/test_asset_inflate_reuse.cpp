#include "platform/retail_asset_store.hpp"
#include "platform/performance_trials.hpp"
#include <zlib.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <random>
#include <thread>
#include <atomic>
#include <cctype>
#include <iterator>
using namespace outrun::platform;
namespace {
unsigned checks;
void check(bool value){++checks;if(!value){std::fprintf(stderr,"FAIL: reusable inflate context\n");std::exit(1);}}
std::vector<std::uint8_t> compressed(const std::vector<std::uint8_t>& input){
    uLongf size=compressBound(uLong(input.size()));std::vector<std::uint8_t> output(size);
    check(compress2(output.data(),&size,input.data(),uLong(input.size()),Z_BEST_SPEED)==Z_OK);output.resize(size);return output;
}
void compare(const std::vector<std::uint8_t>& input,bool expected){
    std::vector<std::uint8_t> a{1,2,3},b=a;std::string ea,eb;
    g_inflate_reuse.store(false);const bool ra=retail_asset_inflate_sz(input,a,&ea);
    g_inflate_reuse.store(true);const bool rb=retail_asset_inflate_sz(input,b,&eb);
    check(ra==expected&&rb==expected&&a==b&&ea==eb);if(!expected)check(a.empty());
}
}
int main(int argc,char** argv){
    std::mt19937 random(0x1f1a7eu);std::vector<std::vector<std::uint8_t>> streams,payloads;
    for(unsigned size:{0u,1u,63u,65535u,65536u,65537u,1048579u}){
        std::vector<std::uint8_t> bytes(size);for(auto& byte:bytes)byte=std::uint8_t(random()%17u);
        payloads.push_back(bytes);streams.push_back(compressed(bytes));compare(streams.back(),true);
        auto trailing=streams.back();trailing.push_back(0);compare(trailing,false);compare(streams.back(),true);
        auto truncated=streams.back();truncated.pop_back();compare(truncated,false);compare(streams.back(),true);
    }
    compare({},false);compare({1,2,3,4},false);compare(streams.back(),true);
    {const auto bomb=compressed(std::vector<std::uint8_t>((128u<<20)+1u,0));compare(bomb,false);compare(streams.back(),true);}
    g_inflate_reuse.store(true);std::atomic<unsigned> failures{0};std::vector<std::thread> workers;
    for(unsigned worker=0;worker<8;++worker)workers.emplace_back([&,worker]{
        for(unsigned run=0;run<32;++run){const auto index=(run+worker)%streams.size();std::vector<std::uint8_t> output;
            if(!retail_asset_inflate_sz(streams[index],output,nullptr)||output!=payloads[index])++failures;
        }
    });
    for(auto& worker:workers)worker.join();check(failures.load()==0);
    unsigned files=0,valid_files=0;double fresh_ms=0,reuse_ms=0;
    if(argc>1){namespace fs=std::filesystem;
        for(const auto* directory:{"Stage","Cars","BK","OBJ"}){
            const auto base=fs::path(argv[1])/directory;if(!fs::is_directory(base))continue;
            for(const auto& entry:fs::recursive_directory_iterator(base)){
                if(!entry.is_regular_file())continue;auto extension=entry.path().extension().string();
                std::transform(extension.begin(),extension.end(),extension.begin(),[](unsigned char c){return char(std::tolower(c));});if(extension!=".sz")continue;
                std::ifstream source(entry.path(),std::ios::binary);check(bool(source));std::vector<std::uint8_t> input((std::istreambuf_iterator<char>(source)),{}),a,b;
                bool good[2]{};std::string errors[2];
                for(unsigned order=0;order<2;++order){const unsigned mode=(files&1u)^order;g_inflate_reuse.store(mode!=0);
                    const auto start=std::chrono::steady_clock::now();good[mode]=retail_asset_inflate_sz(input,mode?b:a,&errors[mode]);
                    const auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();(mode?reuse_ms:fresh_ms)+=elapsed;
                }
                check(good[0]==good[1]&&a==b&&errors[0]==errors[1]);++files;valid_files+=unsigned(good[0]);
            }
        }
    }
    g_inflate_reuse.store(false);
    std::printf("Inflate reuse: %u checks, 8 independent threads, invalid/truncated/trailing streams and size-limit recovery\n",checks);
    std::printf("Owned compressed assets: %u files (%u valid); fresh %.3f ms, reused %.3f ms (host diagnostic only)\n",files,valid_files,fresh_ms,reuse_ms);
}
