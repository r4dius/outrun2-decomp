#pragma once
#include <cstdint>
#include <FidelityFX/host/ffx_interface.h>
FfxErrorCode ffxGetPermutationBlobByIndex(FfxEffect,FfxPass,FfxBindStage,std::uint32_t,FfxShaderBlob*);
FfxErrorCode ffxIsWave64(FfxEffect,std::uint32_t,bool&);
