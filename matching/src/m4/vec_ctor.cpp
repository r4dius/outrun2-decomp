// Array construction iterator (the compiler's vector constructor helper).
#include "matching.h"

struct Element_4035c0
{
};

void __stdcall FUN_4035c0(void *ptr, unsigned int size, int count, void (Element_4035c0::*ctor)())
{
    while (--count >= 0)
    {
        (((Element_4035c0 *)ptr)->*ctor)();
        ptr = (char *)ptr + size;
    }
}
KEEP_FUNCTION(FUN_4035c0)
