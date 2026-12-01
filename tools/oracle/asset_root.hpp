#pragma once
#include "platform/retail_gpu_cache.hpp"
#include "platform/retail_asset_store.hpp"
#include <cstdlib>
#include <stdexcept>
#include <string>
// Diagnostic input selected explicitly by the audit. No workstation path or
// silently preferred modded copy: every retail comparison uses this one tree.
inline std::string oracle_asset_path(const char* relative){
    const char* root=std::getenv("OR2_GAME_DIR");
    if(!root||!*root)throw std::runtime_error("oracle requires OR2_GAME_DIR (owned retail asset tree)");
    return std::string(root)+"/"+relative;
}

// Read font metrics from the selected owned game, rather than an absent
// generated Switch pack at a workstation-relative path.
inline void oracle_font_pack(outrun::platform::FrontendFontPack& fonts){
    outrun::platform::RetailAssetStore store;std::string error;
    if(!outrun::platform::retail_asset_store_open(store,oracle_asset_path("").c_str(),&error)||
       !outrun::platform::build_retail_font_pack(store,fonts,&error))
        throw std::runtime_error("oracle retail font input: "+error);
}
