// flags: /O2 /Ob1 /Gy
// DemonWare classes whose destructor is inline: the deleting destructor inlines it, and one call
// outside inlining emits the out-of-line copy as well.
#include "matching.h"

#define BD_INLINE_DTOR_CLASS(name)                                                                     \
    struct name                                                                                        \
    {                                                                                                  \
        name();                                                                                        \
        virtual ~name()                                                                                \
        {                                                                                              \
        }                                                                                              \
        static void operator delete(void *p);                                                          \
    };                                                                                                 \
                                                                                                       \
    name::name()                                                                                       \
    {                                                                                                  \
    }

BD_INLINE_DTOR_CLASS(C_534540)
BD_INLINE_DTOR_CLASS(C_56eda0)
BD_INLINE_DTOR_CLASS(C_527e20)
BD_INLINE_DTOR_CLASS(C_5272b0)
BD_INLINE_DTOR_CLASS(Base_5eb7b8)

#pragma inline_depth(0)

void matching_dtor_dw_534540(C_534540 *p)
{
    p->C_534540::~C_534540();
}

void matching_dtor_dw_56eda0(C_56eda0 *p)
{
    p->C_56eda0::~C_56eda0();
}

void matching_dtor_dw_527e20(C_527e20 *p)
{
    p->C_527e20::~C_527e20();
}

void matching_dtor_dw_5272b0(C_5272b0 *p)
{
    p->C_5272b0::~C_5272b0();
}

#pragma inline_depth()
