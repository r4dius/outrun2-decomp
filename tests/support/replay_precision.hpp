#pragma once
#include "driving/pc_x87.hpp"
#include <stdexcept>
namespace outrun::testing {
// Retained corpora declare their x87 precision. Set BOTH the portable model
// and the host x87 control; changing only FLDCW does not change our model.
class ReplayPrecision {
    driving::X87Precision old_=driving::x87_precision();
#if defined(__i386__) || defined(__x86_64__)
    unsigned short old_cw_{};
#endif
public:
    explicit ReplayPrecision(unsigned cw){
        if(cw!=0x37f&&cw!=0x27f&&cw!=0x7f)throw std::runtime_error("invalid replay precision");
#if OR2_X87_FAST
        if(cw!=0x7f)throw std::runtime_error("fast replay requires Single24 corpus");
#endif
        driving::x87_precision()=cw==0x37f?driving::X87Precision::Extended64:cw==0x27f?driving::X87Precision::Double53:driving::X87Precision::Single24;
#if defined(__i386__) || defined(__x86_64__)
        const auto selected=static_cast<unsigned short>(cw);
        __asm__ volatile("fnstcw %0":"=m"(old_cw_));__asm__ volatile("fldcw %0"::"m"(selected));
#endif
    }
    ~ReplayPrecision(){
        driving::x87_precision()=old_;
#if defined(__i386__) || defined(__x86_64__)
        __asm__ volatile("fldcw %0"::"m"(old_cw_));
#endif
    }
    ReplayPrecision(const ReplayPrecision&)=delete;
};
}
