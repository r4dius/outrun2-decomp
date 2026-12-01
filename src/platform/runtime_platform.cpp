#include "platform/runtime_platform.hpp"
#include "enhancements/config.hpp"
#include <algorithm>
#include <cmath>
#include <limits>


namespace outrun::platform {
namespace {
std::uint64_t ceil_div_u128(std::uint64_t n,std::uint64_t mul,std::uint64_t d){
    // ceil(n * mul / d) without 128-bit integers (none on 32-bit targets, no __udivti3 on Windows):
    // n = q*d + r, so n*mul/d = q*mul + r*mul/d, the second term by long division on 32-bit digits.
    const auto q=n/d;
    const auto r=n%d;
    if(q!=0u && mul>std::numeric_limits<std::uint64_t>::max()/q)
        return std::numeric_limits<std::uint64_t>::max();
    const auto a=q*mul;
    // r*mul (r < d) as hi:lo, then (hi:lo + d - 1) / d bit by bit.
    const std::uint64_t r0=r&0xffffffffu,r1=r>>32,m0=mul&0xffffffffu,m1=mul>>32;
    const std::uint64_t p00=r0*m0,p01=r0*m1,p10=r1*m0,p11=r1*m1;
    const std::uint64_t mid=(p00>>32)+(p01&0xffffffffu)+(p10&0xffffffffu);
    std::uint64_t lo=(p00&0xffffffffu)|(mid<<32),hi=p11+(p01>>32)+(p10>>32)+(mid>>32);
    {const std::uint64_t add=d-1u;const std::uint64_t s=lo+add;hi+=s<lo?1u:0u;lo=s;}
    std::uint64_t quot=0,rem=0;
    for(int i=127;i>=0;--i){
        const bool top=(rem>>63)!=0u;
        rem=(rem<<1)|(((i>=64?hi>>(i-64):lo>>i))&1u);
        quot<<=1;
        if(top||rem>=d){rem-=d;quot|=1u;}
    }
    return (a>std::numeric_limits<std::uint64_t>::max()-quot)?std::numeric_limits<std::uint64_t>::max():a+quot;
}

}

bool runtime_platform_ready(const NativeRuntimePlatform& p){
    return p.ticks!=nullptr&&p.frequency!=nullptr&&p.sleep_ns!=nullptr&&p.main_loop!=nullptr;
}

void runtime_platform_begin_frame(NativeRuntimePlatform& p){
    if(!runtime_platform_ready(p))return;
    p.cached_frequency=p.frequency(p.user);
    p.frame_start_tick=p.ticks(p.user);
}

float runtime_platform_elapsed_ms(NativeRuntimePlatform& p){
    if(!runtime_platform_ready(p))return 0.0f;
    if(p.cached_frequency==0u)p.cached_frequency=p.frequency(p.user);
    if(p.cached_frequency==0u)return 0.0f;
    const auto now=p.ticks(p.user);
    const auto delta=now-p.frame_start_tick; // intentional unsigned wrap, matching timer-tick arithmetic
    // Host timer (not PC arithmetic): double, no software-quad long double on AArch64.
    const double ms=static_cast<double>(delta)*1000.0/static_cast<double>(p.cached_frequency);
    return static_cast<float>(ms);
}

std::int64_t runtime_platform_clock_query(NativeRuntimePlatform& p,std::uint32_t import_address){
    if(!runtime_platform_ready(p))return 0;
    if(import_address==0x596104u){
        p.cached_frequency=p.frequency(p.user);
        return static_cast<std::int64_t>(p.cached_frequency);
    }
    if(import_address==0x5960fcu){
        const std::uint64_t now=p.ticks(p.user);
#if OR2_ENHANCEMENTS
        // Port enhancement: 417890 runs every 1/60 s that passed since the last frame, so after a
        // stall of the port's own work (a MODELS / TEXTURES swap, a load) the next frame ran six or
        // more ticks at once and the car jumped ahead (user 2026-10-22). A frame gap above 100 ms
        // counts as one tick; the game clock leaves the rest out. Normal frames are untouched.
        if(p.cached_frequency==0u)p.cached_frequency=p.frequency(p.user);
        const std::uint64_t f=p.cached_frequency;
        if(f&&p.last_counter&&now-p.last_counter>f/10u)p.skipped_ticks+=now-p.last_counter-f/60u;
        p.last_counter=now;
        return static_cast<std::int64_t>(now-p.skipped_ticks);
#else
        return static_cast<std::int64_t>(now);
#endif
    }
    return 0;
}

void runtime_platform_wait_pc_guard(NativeRuntimePlatform& p){
    if(!runtime_platform_ready(p))return;
    ++p.wait_calls;
    if(p.cached_frequency==0u)p.cached_frequency=p.frequency(p.user);
    if(p.cached_frequency==0u)return;

    // threshold = (1/60 ms) = 1/60000 s.  Round the tick target upward so the
    // post-wait elapsed time cannot remain below the PC comparison boundary.
    const auto guard_ticks=(p.cached_frequency+59999u)/60000u;
    const auto deadline=p.frame_start_tick+guard_ticks;
    auto now=p.ticks(p.user);
    if(static_cast<std::int64_t>(deadline-now)<=0)return;

    auto remaining=deadline-now;
    const auto ns=ceil_div_u128(remaining,1000000000ull,p.cached_frequency);
    if(ns!=0u)p.sleep_ns(p.user,ns);

    // A sleep of only a few microseconds may return slightly early on some
    // schedulers.  Yield until the exact tick boundary is reached.  The loop is
    // bounded by time progression supplied by the platform backend.
    for(unsigned spins=0;spins<64u;++spins){
        now=p.ticks(p.user);
        if(static_cast<std::int64_t>(deadline-now)<=0)break;
        p.sleep_ns(p.user,0u);
    }
}

bool runtime_platform_poll(NativeRuntimePlatform& p){
    if(!runtime_platform_ready(p))return true;
    ++p.poll_calls;
    return p.main_loop(p.user);
}


} // namespace outrun::platform
