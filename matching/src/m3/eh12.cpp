// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Screens from 0x4b99e0 upwards (exception handling, twelfth file).
#include "matching.h"

struct SpriteC_465160
{
    ~SpriteC_465160();
    char data[0xa0];
};

struct ElemC_48e630
{
    virtual ~ElemC_48e630();
    char pad[0x48c - 4];
};

struct Page_4e0b90
{
    int f0;
    int f4;
    ElemC_48e630 e0;
    ElemC_48e630 e1;
    ElemC_48e630 e2;
    ElemC_48e630 e3;
    ElemC_48e630 e4;
    ElemC_48e630 e5;
    ElemC_48e630 e6;
    SpriteC_465160 s0;
    SpriteC_465160 s1;
    SpriteC_465160 s2;
    SpriteC_465160 s3;

    __declspec(dllexport) ~Page_4e0b90();
};

Page_4e0b90::~Page_4e0b90()
{
}
