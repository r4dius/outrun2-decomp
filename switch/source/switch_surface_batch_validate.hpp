#pragma once
#include "platform/pc_surface_batch_indices.hpp"
namespace outrun::switch_runtime {
inline bool switch_surface_indices_match(const platform::PcSurfaceBatch& batch,const std::uint8_t* original,std::uint32_t bytes){
    return platform::pc_surface_batch_indices_match(batch,original,bytes);
}
}
