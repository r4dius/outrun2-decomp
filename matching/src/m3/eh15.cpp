// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Screens from 0x4b99e0 upwards (exception handling, fifteenth file).
#include "matching.h"

struct Sprite5_465160
{
    ~Sprite5_465160();
    char data[0xa0];
};

struct Elem5_48e630
{
    virtual ~Elem5_48e630();
    char pad[0x48c - 4];
};

struct Panel_4ca300
{
    char pad0[0x68];
    Elem5_48e630 e0;
    Elem5_48e630 e1;
    Elem5_48e630 e2;
    Sprite5_465160 s0;
    Sprite5_465160 s1;
    Sprite5_465160 s2;
    Sprite5_465160 s3;
    Sprite5_465160 s4;
    Sprite5_465160 s5;
    Sprite5_465160 s6;
    Sprite5_465160 s7;
    Sprite5_465160 s8;
    Sprite5_465160 s9;

    __declspec(dllexport) ~Panel_4ca300();
};

Panel_4ca300::~Panel_4ca300()
{
}
