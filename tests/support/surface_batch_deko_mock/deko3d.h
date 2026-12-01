#pragma once
// Extends the resource/command lifetime mock; no GPU execution is simulated.
#include "../post_aa_deko_mock/deko3d.h"
using DkResHandle=std::uint32_t;
constexpr unsigned DK_SHADER_CODE_ALIGNMENT=256,DK_SHADER_CODE_UNUSABLE_SIZE=256;
enum {DkMemBlockFlags_Code=8,DkStage_Vertex=3,DkBarrier_None=0,DkInvalidateFlags_Shader=8,
      DkIdxFormat_Uint32=4,DkPrimitive_TriangleStrip=5};
struct DkShaderMaker {DkMemBlock block{};unsigned offset{};};
inline void dkShaderMakerDefaults(DkShaderMaker* m,DkMemBlock block,unsigned offset){*m={block,offset};}
inline void dkShaderInitialize(DkShader*,const DkShaderMaker* m){assert(m->block&&m->offset+DK_SHADER_CODE_UNUSABLE_SIZE<m->block->bytes.size());}
inline unsigned dkMemBlockGetSize(DkMemBlock block){assert(block);return unsigned(block->bytes.size());}
namespace surface_batch_mock {inline std::vector<bool> restart;inline const DkShader* pixel{};}
inline void dkCmdBufBindShaders(DkCmdBuf,decltype(DkStageFlag_GraphicsMask),const DkShader** shaders,unsigned count){assert(count==2u);surface_batch_mock::pixel=shaders[1];post_aa_mock::command();}
template<class... T>inline void dkCmdBufBindIdxBuffer(T...){post_aa_mock::command();}
inline void dkCmdBufSetPrimitiveRestart(DkCmdBuf,bool enabled,std::uint32_t index){assert(index==0xffffffffu);surface_batch_mock::restart.push_back(enabled);post_aa_mock::command();}
template<class... T>inline void dkCmdBufDrawIndexed(T...){++post_aa_mock::draws;post_aa_mock::command();}
