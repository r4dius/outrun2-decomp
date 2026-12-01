#include "enhancements/fsr_motion.hpp"
#if OR2_ENHANCEMENTS && !defined(__SWITCH__)
#include <unordered_map>
#include <array>
#include <cstring>

namespace outrun::enhancements {
namespace {
thread_local bool enabled{};
thread_local std::uint64_t owner{},draw{};
struct Entry {
    std::uint64_t key{},frame{},owner{};
    std::array<std::uint32_t,4> fields{};
    std::array<std::uint8_t,64> matrix{};
};
thread_local std::uint64_t frame{};
thread_local std::unordered_map<const void*,Entry> entries;
std::uint64_t hash(const void* p,unsigned size,std::uint64_t value=0xcbf29ce484222325ull){
    const auto* bytes=static_cast<const unsigned char*>(p);
    for(unsigned i=0;i<size;++i)value=(value^bytes[i])*0x100000001b3ull;
    return value?value:1;
}
}
void fsr_begin_capture(bool on){
    const bool was=enabled;enabled=on;owner=draw=0;
    if(on){if(!++frame){entries.clear();++frame;}}
    else if(was){
        // Keep queue slots used this frame. Stable queues no longer allocate
        // and free one hash node per draw every frame; removed slots are pruned.
        for(auto it=entries.begin();it!=entries.end();)if(it->second.frame!=frame)it=entries.erase(it);else ++it;
    }else if(!entries.empty())entries.clear(); // FSR disabled: release cached metadata
}
void fsr_queue_entry(const void* entry,const void* matrix,std::uint32_t resource,std::uint32_t object,std::uint32_t node,std::uint32_t mesh){
    if(!enabled)return;
    const std::array<std::uint32_t,4> fields{resource,object,node,mesh};
    auto [it,created]=entries.try_emplace(entry);auto& cached=it->second;
    // Static scenery often repeats the same slot and transform. Moving
    // entities are identified by their owner, independently of their pose.
    if(created||cached.owner!=owner||cached.fields!=fields||(!owner&&std::memcmp(cached.matrix.data(),matrix,64))){
        auto key=hash(fields.data(),sizeof fields);cached.key=owner?hash(&owner,sizeof owner,key):hash(matrix,64,key);
        cached.owner=owner;cached.fields=fields;if(!owner)std::memcpy(cached.matrix.data(),matrix,64);
    }
    cached.frame=frame;
}
std::uint64_t fsr_draw_identity(){return enabled?draw:0;}
bool fsr_capture_active(){return enabled;}
FsrOwnerScope::FsrOwnerScope(const void* value):previous_(owner){if(enabled)owner=std::uint64_t(reinterpret_cast<std::uintptr_t>(value));}
FsrOwnerScope::~FsrOwnerScope(){owner=previous_;}
FsrDrawScope::FsrDrawScope(const void* entry,unsigned pass,unsigned primitive,unsigned subdraw):previous_(draw){
    if(!enabled)return;
    const auto found=entries.find(entry);draw=0;
    if(found!=entries.end()&&found->second.frame==frame){const std::uint32_t fields[]{pass,primitive,subdraw};draw=hash(fields,sizeof fields,found->second.key);}
}
FsrDrawScope::~FsrDrawScope(){draw=previous_;}
FsrReplayIdentity::FsrReplayIdentity(std::uint64_t identity):previous_(draw),was_(enabled){enabled=identity!=0;draw=identity;}
FsrReplayIdentity::~FsrReplayIdentity(){draw=previous_;enabled=was_;}
}
#endif
