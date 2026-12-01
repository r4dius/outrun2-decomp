// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Panel group constructor.
#include "matching.h"

struct Elem2_48e630
{
    Elem2_48e630();
    virtual ~Elem2_48e630();

    char pad4[0x48c - 4];
};

struct Sprite_465160
{
    Sprite_465160();
    ~Sprite_465160();

    char pad0[0xa0];
};

struct Panels_4e0ab0
{
    int f0;
    int f4;
    Elem2_48e630 p0;
    Elem2_48e630 p1;
    Elem2_48e630 p2;
    Elem2_48e630 p3;
    Elem2_48e630 p4;
    Elem2_48e630 p5;
    Elem2_48e630 p6;
    Sprite_465160 s0;
    Sprite_465160 s1;
    Sprite_465160 s2;
    Sprite_465160 s3;

    __declspec(dllexport) Panels_4e0ab0();
};

Panels_4e0ab0::Panels_4e0ab0()
{
}
