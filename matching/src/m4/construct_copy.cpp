// flags: /O2 /Ob1 /Gy /EHsc
#include "matching.h"
#include <new>
// Copy-constructs an array of 8-byte network records into raw storage.

struct Record_433a40
{
    Record_433a40(const Record_433a40 &other);

    int a;
    int b;
};

void __stdcall FUN_433a40(Record_433a40 *dst, const Record_433a40 *src, unsigned int count)
{
    for (unsigned int i = 0; i < count; i++)
        new (&dst[i]) Record_433a40(src[i]);
}
KEEP_FUNCTION(FUN_433a40)
