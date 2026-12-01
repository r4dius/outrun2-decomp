#pragma once
// PRIVATE, default-Off traversal ownership bridge. This is not a pass API.
#include "platform/render_worker.hpp"
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

namespace outrun::platform {
inline bool pc_native_pass_traversal_enabled()noexcept{
    static const bool on=[]{const auto* value=std::getenv("OR2_NATIVE_PASS_TRAVERSAL");
        return value&&std::strcmp(value,"1")==0;}();
    return on;
}
inline void pc_native_pass_traversal_source_fence(){
    if(pc_native_pass_traversal_enabled()&&render_worker_running()&&!render_worker_thread())
        render_worker_fence();
}
struct PcNativePassTraversalOptions {
    bool glow{},xbox_lighting{},course_geometry_fixes{},legacy_arcade_bytes{};
    unsigned anisotropy{};
};
// Values are captured by the source producer and borrowed ONLY while its owned
// command executes. No pointer escapes into a journal or renderer callback.
inline thread_local const PcNativePassTraversalOptions* pc_native_pass_traversal_options_current=nullptr;
class PcNativePassTraversalOptionsScope {
    const PcNativePassTraversalOptions* previous_;
public:
    explicit PcNativePassTraversalOptionsScope(const PcNativePassTraversalOptions* value)noexcept
        :previous_(pc_native_pass_traversal_options_current){pc_native_pass_traversal_options_current=value;}
    ~PcNativePassTraversalOptionsScope(){pc_native_pass_traversal_options_current=previous_;}
    PcNativePassTraversalOptionsScope(const PcNativePassTraversalOptionsScope&)=delete;
    PcNativePassTraversalOptionsScope& operator=(const PcNativePassTraversalOptionsScope&)=delete;
};
struct PcNativePassTraversalFrame {
    const void* globals{};
    const void* shader_cache{};
    std::uint64_t serial{};
    bool providers_safe{},geometry_safe{};
    PcNativePassTraversalOptions options;
    bool authorizes(const void* owner)const noexcept{
        return pc_native_pass_traversal_enabled()&&serial&&globals==owner&&shader_cache&&
            providers_safe&&geometry_safe;
    }
};
// The main producer may borrow the inner mirror/transport ONLY after the
// traversal producer has relinquished it. Ordinary main-thread discovery stays
// refused. This scope must not enqueue traversal work while it owns the device.
inline thread_local unsigned pc_native_pass_traversal_cold_depth=0u;
inline bool pc_native_pass_traversal_cold_owned()noexcept{
    return pc_native_pass_traversal_cold_depth!=0u&&!render_worker_pending()&&!render_worker_thread();
}
class PcNativePassTraversalColdScope {
    bool held_{};
public:
    explicit PcNativePassTraversalColdScope(bool requested){
        if(!requested)return;
        if(!pc_native_pass_traversal_enabled()||render_worker_thread())
            throw std::logic_error("Invalid native traversal cold owner");
        render_worker_fence(); // Propagate an earlier worker failure before borrowing.
        ++pc_native_pass_traversal_cold_depth;held_=true;
    }
    ~PcNativePassTraversalColdScope(){if(held_)--pc_native_pass_traversal_cold_depth;}
    PcNativePassTraversalColdScope(const PcNativePassTraversalColdScope&)=delete;
    PcNativePassTraversalColdScope& operator=(const PcNativePassTraversalColdScope&)=delete;
};
}
