#include "switch_surface_batch.hpp"
#ifdef __SWITCH__
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

namespace outrun::switch_runtime {
namespace {
std::uint32_t aligned(std::uint32_t value,std::uint32_t alignment){return (value+alignment-1u)&~(alignment-1u);}
bool read_module(const char* path,std::vector<std::uint8_t>& bytes,std::string& error){
    std::FILE* f=std::fopen(path,"rb");
    if(!f){error=std::string("missing surface batch shader ")+path;return false;}
    if(std::fseek(f,0,SEEK_END)){std::fclose(f);error="surface batch shader seek";return false;}
    const long length=std::ftell(f);std::rewind(f);
    if(length<=0||std::uint64_t(length)>std::numeric_limits<std::uint32_t>::max()-DK_MEMBLOCK_ALIGNMENT-DK_SHADER_CODE_UNUSABLE_SIZE){
        std::fclose(f);error="surface batch shader size";return false;}
    bytes.resize(std::size_t(length));
    const bool ok=std::fread(bytes.data(),1,bytes.size(),f)==bytes.size();std::fclose(f);
    if(!ok)error="surface batch shader read";
    return ok;
}
}
bool SwitchSurfaceBatch::initialize(DkDevice device,const char* vertex_path,const char* pixel_path,std::string& error,const char* pixel_nd_path){
    if(ready())return true;
    std::vector<std::uint8_t> vertex,pixel,pixel_nd;
    if(!vertex_path||!pixel_path||!read_module(vertex_path,vertex,error)||!read_module(pixel_path,pixel,error)||
       (pixel_nd_path&&!read_module(pixel_nd_path,pixel_nd,error)))return false;
    const auto pixel_at=aligned(std::uint32_t(vertex.size()),DK_SHADER_CODE_ALIGNMENT);
    const std::uint64_t nd_offset=(std::uint64_t(pixel_at)+pixel.size()+DK_SHADER_CODE_ALIGNMENT-1u)&~std::uint64_t(DK_SHADER_CODE_ALIGNMENT-1u);
    const std::uint64_t total=nd_offset+pixel_nd.size()+DK_SHADER_CODE_UNUSABLE_SIZE;
    if(total>std::numeric_limits<std::uint32_t>::max()-DK_MEMBLOCK_ALIGNMENT+1u){error="surface batch code size";return false;}
    DkMemBlockMaker maker;dkMemBlockMakerDefaults(&maker,device,aligned(std::uint32_t(total),DK_MEMBLOCK_ALIGNMENT));
    maker.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached|DkMemBlockFlags_Code;
    auto code=dkMemBlockCreate(&maker);
    if(!code){error="surface batch code allocation";return false;}
    dkMemBlockMakerDefaults(&maker,device,Slots*SlotBytes);
    maker.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached;
    auto ring=dkMemBlockCreate(&maker);
    if(!ring){dkMemBlockDestroy(code);error="surface batch ring allocation";return false;}
    auto* cpu=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(code));
    std::memcpy(cpu,vertex.data(),vertex.size());std::memcpy(cpu+pixel_at,pixel.data(),pixel.size());
    DkShaderMaker shader;dkShaderMakerDefaults(&shader,code,0u);dkShaderInitialize(&vertex_,&shader);
    dkShaderMakerDefaults(&shader,code,pixel_at);dkShaderInitialize(&pixel_,&shader);
    if(pixel_nd_path){std::memcpy(cpu+nd_offset,pixel_nd.data(),pixel_nd.size());
        dkShaderMakerDefaults(&shader,code,std::uint32_t(nd_offset));dkShaderInitialize(&pixel_nd_,&shader);}
    else pixel_nd_=pixel_;
    code_=code;ring_=ring;used_=0;return true;
}
void SwitchSurfaceBatch::shutdown(DkQueue queue){
    if((code_||ring_)&&queue)dkQueueWaitIdle(queue);
    if(code_)dkMemBlockDestroy(code_);
    if(ring_)dkMemBlockDestroy(ring_);
    code_=ring_=nullptr;vertex_={};pixel_={};pixel_nd_={};slot_=0;used_=0;
}
void SwitchSurfaceBatch::begin_frame(unsigned completed_slot){slot_=completed_slot%Slots;used_=0;}
bool SwitchSurfaceBatch::upload(const std::uint32_t* indices,std::uint32_t count,
                               const SwitchSurfaceRecord* records,std::uint32_t record_count,Upload& result){
    result={};
    if(!ready()||!indices||!records||!count||!record_count)return false;
    const std::uint64_t index_bytes=std::uint64_t(count)*4u,record_bytes=std::uint64_t(record_count)*sizeof(*records);
    const std::uint64_t index_at=aligned(used_,256u),record_at=(index_at+index_bytes+255u)&~std::uint64_t(255u);
    const auto end=record_at+record_bytes;
    if(end>SlotBytes)return false;
    const auto slot_at=std::uint32_t(slot_)*SlotBytes;
    auto* cpu=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(ring_))+slot_at;
    std::memcpy(cpu+index_at,indices,std::size_t(index_bytes));std::memcpy(cpu+record_at,records,std::size_t(record_bytes));
    const auto gpu=dkMemBlockGetGpuAddr(ring_)+slot_at;
    result={gpu+index_at,gpu+record_at,count,record_count};used_=std::uint32_t(end);return true;
}
void SwitchSurfaceBatch::record(DkCmdBuf cmd,const Upload& upload,const std::array<Buffer,4>& frames,
                                const std::array<DkResHandle,2>& textures,bool no_discard)const{
    // CPU-uncached writes become shader reads. Keep one invalidate per run;
    // coalescing requires a submission-generation contract with every owner.
    // No ordering wait is needed: this run occupies a new aligned ring span.
    dkCmdBufBarrier(cmd,DkBarrier_None,DkInvalidateFlags_Shader|DkInvalidateFlags_L2Cache);
    for(unsigned i=0;i<frames.size();++i)dkCmdBufBindStorageBuffer(cmd,DkStage_Vertex,i,frames[i].address,frames[i].size);
    dkCmdBufBindStorageBuffer(cmd,DkStage_Vertex,4u,upload.records,upload.record_count*sizeof(SwitchSurfaceRecord));
    dkCmdBufBindVtxAttribState(cmd,nullptr,0u);dkCmdBufBindVtxBufferState(cmd,nullptr,0u);
    const DkShader* shaders[]{&vertex_,no_discard?&pixel_nd_:&pixel_};dkCmdBufBindShaders(cmd,DkStageFlag_GraphicsMask,shaders,2u);
    for(unsigned i=0;i<textures.size();++i)dkCmdBufBindTexture(cmd,DkStage_Fragment,i,textures[i]);
    dkCmdBufBindIdxBuffer(cmd,DkIdxFormat_Uint32,upload.indices);
    dkCmdBufSetPrimitiveRestart(cmd,true,0xffffffffu);
    dkCmdBufDrawIndexed(cmd,DkPrimitive_TriangleStrip,upload.index_count,1u,0u,0,0u);
    dkCmdBufSetPrimitiveRestart(cmd,false,0xffffffffu);
}
std::uint64_t SwitchSurfaceBatch::reserved_bytes()const{
    return (code_?dkMemBlockGetSize(code_):0u)+(ring_?dkMemBlockGetSize(ring_):0u);
}
}
#endif
