#pragma once
// Port addition (not original code): the layout of the game folder, the same on every port.
//   <game folder>/            the port's binary (and the platform's own files), and what the game
//                             writes: options.ini, savegame/, outrun2006.log, crash.txt
//   <game folder>/pc/         the Steam game, unchanged
//   <game folder>/arcade/     the arcade files (optional)
//   <game folder>/psp/        the PSP game (Vita)
//   <game folder>/cache/      what the port prepares: the EXE image, shader and pipeline caches (an
//                             older build's caches elsewhere are not used: built again)
// Older installs keep working: the Steam game at the root (or a platform's older place) is used
// when pc/ has none, and an older SaveGame/ is taken over once; nothing is ever overwritten.
#include "platform/retail_asset_store.hpp"
#include <filesystem>
#include <initializer_list>
#include <string>
#include <system_error>
namespace outrun::platform {
// The Steam game's folder: <folder>/pc, else <folder> itself, else the first of `older` that holds it;
// empty when none does.
inline std::string game_data_folder(const std::string& folder,std::initializer_list<std::string> older={}){
    if(!folder.empty()){
        if(const auto pc=folder+"/pc";retail_asset_store_is_game_root(pc))return pc;
        if(retail_asset_store_is_game_root(folder))return folder;
    }
    for(const auto& o:older)if(!o.empty()&&retail_asset_store_is_game_root(o))return o;
    return {};
}
// <folder>/savegame (lower case), created. An older <folder>/SaveGame is taken over once: renamed
// where names ignore case (the same folder), else copied when savegame/ does not exist yet (the
// older one is kept).
inline std::string save_folder(const std::string& folder){
    namespace fs=std::filesystem;std::error_code ec;
    const fs::path target=fs::path(folder)/"savegame",old=fs::path(folder)/"SaveGame";
    if(fs::is_directory(old,ec)){
        if(fs::exists(target,ec)&&fs::equivalent(old,target,ec)){
            // One folder whose name differs only in case: give it the lower-case name.
            bool upper=false;
            for(const auto& e:fs::directory_iterator(fs::path(folder),ec))if(e.path().filename()=="SaveGame"){upper=true;break;}
            if(upper){const fs::path step=fs::path(folder)/"savegame.rename";
                fs::rename(old,step,ec);if(!ec)fs::rename(step,target,ec);}
        }else if(!fs::exists(target,ec)){
            fs::copy(old,target,fs::copy_options::recursive,ec);
        }
    }
    fs::create_directories(target,ec);
    return target.string();
}
}
