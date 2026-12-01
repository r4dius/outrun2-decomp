#include "platform/scud_f40_startup.hpp"
#include "platform/scud_f40_convert.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/extra_vehicle.hpp"
#include "system/files.hpp"
#include <cstdio>
#include <memory>
#include <stdexcept>
namespace outrun::platform {
namespace {
bool present(const std::string& path){if(path.empty())return false;std::FILE* f=std::fopen(path.c_str(),"rb");if(!f)return false;std::fclose(f);return true;}
std::vector<std::uint8_t> read_donor(const std::string& path){
    std::unique_ptr<std::FILE,decltype(&std::fclose)> file(std::fopen(path.c_str(),"rb"),&std::fclose);
    if(!file||std::fseek(file.get(),0,SEEK_END)!=0)throw std::runtime_error("Cannot read original F40 donor");
    const auto size=std::ftell(file.get());if(size<=0||size>8*1024*1024)throw std::runtime_error("Original F40 donor size");
    std::rewind(file.get());std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    if(std::fread(bytes.data(),1,bytes.size(),file.get())!=bytes.size())throw std::runtime_error("Original F40 donor read failed");return bytes;
}
}
bool prepare_scud_f40_archive(const RetailAssetStore& store,std::string& message){
    message.clear();
    // The normal loader resolves an existing archive before any ROM work.
    if(present(retail_asset_path(store,ScudF40Path)))return false;
    std::string rom;
    if(!store.optional_asset_root.empty()&&present(store.optional_asset_root+"/extra/scud.zip"))rom=store.optional_asset_root+"/extra/scud.zip";
    else{const auto candidate=retail_asset_path(store,"extra/scud.zip");if(present(candidate))rom=candidate;}
    if(rom.empty())return false;
    std::string temporary;
    try{
        if(store.optional_asset_root.empty())throw std::runtime_error("Game user directory is unresolved");
        const auto directory=store.optional_asset_root+"/extra",destination=directory+"/scud_f40_gte_pmt.sz";
        if(!make_directory(directory)||!is_directory(directory))throw std::runtime_error("Cannot create game extra directory");
        std::vector<std::uint8_t> archive;std::string error;
        if(!convert_scud_f40(rom,read_donor(retail_asset_path(store,"Cars/obj_plcar_f40_pmt.sz")),archive,error))throw std::runtime_error(error);
        temporary=destination+".part";std::FILE* file=std::fopen(temporary.c_str(),"wb");if(!file)throw std::runtime_error("Cannot write converted Scud archive");
        const bool written=std::fwrite(archive.data(),1,archive.size(),file)==archive.size();const bool closed=std::fclose(file)==0;
        if(!written||!closed)throw std::runtime_error("Converted Scud archive write failed");
        if(present(destination)){std::remove(temporary.c_str());return false;}
        if(std::rename(temporary.c_str(),destination.c_str())!=0)throw std::runtime_error("Cannot publish converted Scud archive");
        message="Created extra/scud_f40_gte_pmt.sz from the Scud ROM.";return true;
    }catch(const std::exception& e){if(!temporary.empty())std::remove(temporary.c_str());message="Optional Scud conversion failed: "+std::string(e.what());return false;}
}
}
