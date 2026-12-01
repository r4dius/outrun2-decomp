#pragma once
#include "platform/native_runtime.hpp"
#include "platform/race_end_runtime.hpp"
#include <array>
#include <memory>
namespace end_query_fixture {
// Nonzero variants are declared storage inputs to pure getter contracts, not mode,
// ready/work flags or an attempt to advance a race lifecycle.
constexpr std::array<unsigned,11> PCs{0x453300,0x455b20,0x453301,0x455b21,0x44c2c0,0x49eed0,0x49eee0,0x49eef0,0x44c2d0,0x49ef40,0x49eed1};
constexpr std::array<unsigned,5> Seeds{0,0xa5c3f17e,0xffffffff,0x80000000,0x7f7f7f7f};
constexpr std::array<unsigned,5> Selected{0,1,0x80000001,0xf1234567,0xffffffff};
constexpr std::array<unsigned,5> Rounds{0,1,4,0x80000003,0x12345678};
constexpr std::array<unsigned char,5> Courses{0,1,0x7f,0xff,0x80};
constexpr std::array<unsigned,5> AudioGate{1,0,0x80000001,0xf1234567,0xffffffff};
constexpr std::array<unsigned,5> Managers{0,0,0x80000001,0xffffffff,1};
constexpr std::array<unsigned char,5> Waiting{0,0xff,0x80,0xff,0};
struct Fixture {
    std::unique_ptr<outrun::platform::NativeRuntimeContext> owner;
    unsigned variant;
    explicit Fixture(unsigned index):owner(std::make_unique<outrun::platform::NativeRuntimeContext>()),variant(index) {
        auto& selected=owner->game_mode.course_runtime.selected_7d30a8;
        auto& boot=outrun::platform::native_race_end(*owner).state.boot_83dae0;
        auto& stats=outrun::platform::native_race_end(*owner).state.stats_7d6720;
        auto& commrace=owner->race.car_world.commrace_7de418;
        // Variant0 retains natural constructor state as its separate cold control.
        if(index) {
            for(unsigned i=0;i<selected.size();++i)selected[i]=static_cast<unsigned char>(0x71+index*13+i*7);
            for(unsigned i=0;i<boot.size();++i)boot[i]=static_cast<unsigned char>(0x39+index*11+i*5);
            for(unsigned i=0;i<stats.size();++i)stats[i]=static_cast<unsigned char>(0x5d+index*7+i*11);
            for(unsigned i=0;i<commrace.size();++i)commrace[i]=static_cast<unsigned char>(0x89+index*17+i*3);
            outrun::driving::Bytes config(stats.data(),stats.size()),network(commrace.data(),commrace.size());
            config.put32(0x14,AudioGate[index]);network.put32(0x7df34c - 0x7de418,Managers[index]);network.put8(0x7df10e - 0x7de418,Waiting[index]);
            outrun::driving::Bytes record(selected.data(),selected.size()),state(boot.data(),boot.size());
            record.put32(4,Selected[index]);state.put32(0x14,Rounds[index]);state.put8(9,Courses[index]);
        }
    }
    unsigned expected(unsigned pc) const {
        const unsigned seed=Seeds[variant];
        if(pc==0x453300)return AudioGate[variant];
        if(pc==0x455b20)return Managers[variant]?Waiting[variant]:0;
        if(pc==0x44c2c0)return Selected[variant];
        if(pc==0x49eed0)return Rounds[variant];
        if(pc==0x49eee0)return(seed&0xffffff00u)|Courses[variant];
        if(pc==0x49eef0) {
            const unsigned byte=variant?static_cast<unsigned char>(0x39+variant*11+0x21*5):0;
            return(seed&0xffffff00u)|byte;
        }
        return 0;
    }
    bool positive(unsigned pc) const {return pc==0x453300||pc==0x455b20||pc==0x44c2c0||pc==0x49eed0||pc==0x49eee0||pc==0x49eef0;}
};
}
