#pragma once
// Host command/lifetime mock for switch_post_aa.cpp. This does not simulate
// deko3d rendering, synchronization latency, image layout or shader execution.
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <set>
#include <vector>
using DkDevice=void*;using DkQueue=void*;using DkCmdBuf=void*;using DkGpuAddr=std::uintptr_t;
constexpr unsigned DK_MEMBLOCK_ALIGNMENT=4096,DK_UNIFORM_BUF_ALIGNMENT=256;
enum DkImageFormat {DkImageFormat_RGBA8_Unorm,DkImageFormat_RG8_Unorm,DkImageFormat_R8_Unorm,DkImageFormat_R8_Uint,DkImageFormat_R32_Uint};
enum {DkBarrier_Full=1,DkInvalidateFlags_Image=1,DkInvalidateFlags_L2Cache=2,DkInvalidateFlags_Descriptors=4,
      DkBlitFlag_FilterNearest=1,DkFace_None=0,DkFilter_Linear=1,DkWrapMode_ClampToEdge=2,
      DkImageFlags_UsageRender=1,DkImageFlags_Usage2DEngine=2,DkImageFlags_UsageLoadStore=4,
      DkMemBlockFlags_GpuCached=1,DkMemBlockFlags_Image=2,DkMemBlockFlags_CpuUncached=4,
      DkColorMask_RGBA=15,DkStage_Fragment=1,DkStage_Compute=2,DkStageFlag_GraphicsMask=3,DkStageFlag_Compute=4,DkPrimitive_Triangles=3};
struct MockBlock{std::vector<std::uint8_t> bytes;};using DkMemBlock=MockBlock*;
namespace post_aa_mock {
inline unsigned attempts{},allocations{},destroys{},waits{},draws{},dispatches{},indirects{},blits{},uploads{},barriers{},commands{};
inline unsigned fail_attempt{},fail_from_attempt{},pending{};inline std::set<DkMemBlock> live;
inline void command(){++commands;++pending;}
inline void reset(){assert(live.empty());attempts=allocations=destroys=waits=draws=dispatches=indirects=blits=uploads=barriers=commands=fail_attempt=fail_from_attempt=pending=0;}
}
struct DkShader{};struct DkImage{DkMemBlock block{};std::uint32_t offset{};};
struct DkImageLayoutMaker{DkImageFormat format{};unsigned flags{},dimensions[3]{};};
struct DkImageLayout{std::uint64_t size{};};
inline void dkImageLayoutMakerDefaults(DkImageLayoutMaker* m,DkDevice){*m={};}
inline void dkImageLayoutInitialize(DkImageLayout* l,const DkImageLayoutMaker* m){const unsigned bytes=m->format==DkImageFormat_RGBA8_Unorm||m->format==DkImageFormat_R32_Uint?4:m->format==DkImageFormat_RG8_Unorm?2:1;l->size=std::uint64_t(m->dimensions[0])*m->dimensions[1]*bytes;}
inline unsigned dkImageLayoutGetAlignment(const DkImageLayout*){return 4096;}
inline std::uint64_t dkImageLayoutGetSize(const DkImageLayout* l){return l->size;}
inline void dkImageInitialize(DkImage* i,const DkImageLayout* l,DkMemBlock b,unsigned o){assert(b&&std::uint64_t(o)+l->size<=b->bytes.size());*i={b,o};}
struct DkMemBlockMaker{unsigned size{},flags{};};
inline void dkMemBlockMakerDefaults(DkMemBlockMaker* m,DkDevice,unsigned size){*m={size,0};}
inline DkMemBlock dkMemBlockCreate(const DkMemBlockMaker* m){using namespace post_aa_mock;++attempts;if(fail_attempt==attempts||(fail_from_attempt&&attempts>=fail_from_attempt))return nullptr;auto* b=new MockBlock;b->bytes.resize(m->size);live.insert(b);++allocations;return b;}
inline void dkMemBlockDestroy(DkMemBlock b){using namespace post_aa_mock;assert(!pending&&live.erase(b)==1);delete b;++destroys;}
inline void* dkMemBlockGetCpuAddr(DkMemBlock b){assert(b&&post_aa_mock::live.count(b));return b->bytes.data();}
inline DkGpuAddr dkMemBlockGetGpuAddr(DkMemBlock b){return reinterpret_cast<DkGpuAddr>(dkMemBlockGetCpuAddr(b));}
inline void dkQueueWaitIdle(DkQueue){++post_aa_mock::waits;post_aa_mock::pending=0;}
struct DkImageView{const DkImage* image{};};inline void dkImageViewDefaults(DkImageView* v,const DkImage* i){v->image=i;}
struct DkImageDescriptor{std::array<std::uint8_t,32> bytes{};};
inline void dkImageDescriptorInitialize(DkImageDescriptor* d,const DkImageView* v,bool,bool){assert(v->image->block);*d={};}
struct DkSampler{unsigned minFilter{},magFilter{},wrapMode[3]{};};inline void dkSamplerDefaults(DkSampler* s){*s={};}
struct DkSamplerDescriptor{std::array<std::uint8_t,32> bytes{};};inline void dkSamplerDescriptorInitialize(DkSamplerDescriptor* d,const DkSampler*){*d={};}
struct DkImageRect{unsigned x,y,z,width,height,depth;};struct DkViewport{float x,y,width,height,near,far;};struct DkScissor{unsigned x,y,width,height;};
struct DkRasterizerState{unsigned cullMode;};inline void dkRasterizerStateDefaults(DkRasterizerState* v){*v={};}
struct DkColorState{};inline void dkColorStateDefaults(DkColorState*){}
struct DkColorWriteState{};inline void dkColorWriteStateDefaults(DkColorWriteState*){}
struct DkDepthStencilState{bool depthTestEnable{},depthWriteEnable{},stencilTestEnable{};};inline void dkDepthStencilStateDefaults(DkDepthStencilState* v){*v={};}
struct DkCopyBuf{DkGpuAddr address;unsigned rowLength,imageHeight;};
inline unsigned dkMakeTextureHandle(unsigned a,unsigned b){return a|(b<<16);}inline unsigned dkMakeImageHandle(unsigned a){return a;}
#define POST_AA_NOOP(name) template<class... T>inline void name(T...){post_aa_mock::command();}
POST_AA_NOOP(dkCmdBufBindRenderTargets) POST_AA_NOOP(dkCmdBufSetViewports) POST_AA_NOOP(dkCmdBufSetScissors)
POST_AA_NOOP(dkCmdBufBindRasterizerState) POST_AA_NOOP(dkCmdBufBindColorState) POST_AA_NOOP(dkCmdBufBindColorWriteState)
POST_AA_NOOP(dkCmdBufBindDepthStencilState) POST_AA_NOOP(dkCmdBufBindVtxAttribState) POST_AA_NOOP(dkCmdBufBindVtxBufferState)
POST_AA_NOOP(dkCmdBufBindImageDescriptorSet) POST_AA_NOOP(dkCmdBufBindSamplerDescriptorSet) POST_AA_NOOP(dkCmdBufBindTexture)
POST_AA_NOOP(dkCmdBufBindImage) POST_AA_NOOP(dkCmdBufBindStorageBuffer) POST_AA_NOOP(dkCmdBufBindUniformBuffer)
POST_AA_NOOP(dkCmdBufPushConstants) POST_AA_NOOP(dkCmdBufClearColorFloat) POST_AA_NOOP(dkCmdBufBindShaders)
#undef POST_AA_NOOP
template<class... T>inline void dkCmdBufBarrier(T...){++post_aa_mock::barriers;post_aa_mock::command();}
template<class... T>inline void dkCmdBufBlitImage(T...){++post_aa_mock::blits;post_aa_mock::command();}
template<class... T>inline void dkCmdBufDraw(T...){++post_aa_mock::draws;post_aa_mock::command();}
template<class... T>inline void dkCmdBufCopyBufferToImage(T...){++post_aa_mock::uploads;post_aa_mock::command();}
template<class... T>inline void dkCmdBufDispatchCompute(T...){++post_aa_mock::dispatches;post_aa_mock::command();}
template<class... T>inline void dkCmdBufDispatchComputeIndirect(T...){++post_aa_mock::indirects;post_aa_mock::command();}
inline void dkCmdBufPushData(DkCmdBuf,DkGpuAddr address,const void* p,unsigned size){std::memcpy(reinterpret_cast<void*>(address),p,size);post_aa_mock::command();}
