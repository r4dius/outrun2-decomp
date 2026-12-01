#include "platform/pc_identity_world_visibility.hpp"
#include "platform/pc_render_cpu_cache.hpp"
#include "enhancements/fsr_motion.hpp"
#include "driving/pc_x87.hpp"
#include <array>
#include <cfenv>
#include <cstring>
namespace outrun::platform {
namespace {
PcIdentityWorldStats stats;
}
namespace identity_world_detail {
bool overlaps(const void* a,std::size_t as,const void* b,std::size_t bs) noexcept {
    if(!as||!bs)return false;
    const auto x=reinterpret_cast<std::uintptr_t>(a),y=reinterpret_cast<std::uintptr_t>(b);
    if(x>~std::uintptr_t(0)-as||y>~std::uintptr_t(0)-bs)return true;
    return x<y+bs&&y<x+as;
}
bool world(PcRenderContext& c) noexcept {
    try {
        if(enhancements::fsr_capture_active()||!g_render_cpu_fast||driving::pc_d3dx_cpu_profile()!=driving::PcD3dxCpuProfile::ReferenceSse||
           driving::x87_precision()!=driving::X87Precision::Single24||std::fegetround()!=FE_TONEAREST)return false;
        auto& stack=c.matrices;
        if(stack.depth<0||stack.capacity<2||stack.depth>=stack.capacity-1)return false;
        static constexpr std::array<float,16> identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        const auto current=stack.current();current.check(0,64);
        if(overlaps(current.data(),64,&c,sizeof c)||overlaps(current.data(),64,&stack,sizeof stack))return false;
        if(std::memcmp(current.data(),identity.data(),64))return false;
        for(const auto* queue:{&c.opaque,&c.alpha})
            if(overlaps(current.data(),64,queue,sizeof *queue)||overlaps(current.data(),64,queue->entries.data(),queue->entries.size()*sizeof(queue->entries[0]))||
               overlaps(current.data(),64,queue->matrices.data(),queue->matrices.size()*sizeof(queue->matrices[0])))return false;
        return true;
    } catch(...) { return false; }
}
bool centre(const pmt_records::PmtNode& node,driving::CourseProbe& output) noexcept {
    for(float f:node.centre) {
        std::uint32_t bits;std::memcpy(&bits,&f,4);
        const auto magnitude=bits&0x7fffffffu;
        // Zero must be positive; values below twice FLT_MIN could produce a
        // subnormal after the reference reciprocal's final multiply.
        if(bits!=0u&&(magnitude<0x01000000u||magnitude>=0x7f800000u)) {
            return false;
        }
    }
    // Exact ReferenceSse reciprocal seed4094 and its original Newton step
    // for W=1. The scalar value is 0x3f7fffff, not mathematical1.
    constexpr float inverse=0x1.fffffep-1f;
    output={node.centre[0]*inverse,node.centre[1]*inverse,node.centre[2]*inverse};
    return true;
}
Walk::Walk() noexcept {local_.object_checks=1;}
Walk::~Walk(){stats.object_checks+=local_.object_checks;stats.objects+=local_.objects;
    stats.centres_tested+=local_.centres_tested;stats.centres_saved+=local_.centres_saved;stats.centre_fallbacks+=local_.centre_fallbacks;}
bool Walk::admit(PcRenderContext& context) noexcept {
    if(!world(context))return false;
    local_.objects=1;return true;
}
bool Walk::transform(const pmt_records::PmtNode& node,driving::CourseProbe& output) noexcept {
    ++local_.centres_tested;
    if(!centre(node,output)){++local_.centre_fallbacks;return false;}
    ++local_.centres_saved;return true;
}
}
PcIdentityWorldStats pc_identity_world_stats() noexcept {return stats;}
void pc_identity_world_report(std::FILE* file){
    if(!file)return;const auto s=pc_identity_world_stats();
    std::fprintf(file,"[identity world] enabled=%u object_checks=%llu objects=%llu centres_tested=%llu centres_saved=%llu centre_fallbacks=%llu; cumulative original transforms omitted, not milliseconds\n",
        unsigned(g_identity_world_centres),(unsigned long long)s.object_checks,(unsigned long long)s.objects,
        (unsigned long long)s.centres_tested,(unsigned long long)s.centres_saved,(unsigned long long)s.centre_fallbacks);
}
}
