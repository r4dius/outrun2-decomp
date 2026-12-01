// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Screens from 0x4b99e0 upwards (exception handling, fourteenth file).
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct Part5_468e40
{
    ~Part5_468e40();
    int f0;
};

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

struct Scr_5cd9f8 : Task_48f480
{
    char pad34[0x4c - 0x34];
    Sprite5_465160 s4c;
    Sprite5_465160 sec;
    Sprite5_465160 s18c;
    Sprite5_465160 s22c;
    Sprite5_465160 s2cc;
    Sprite5_465160 s36c;
    Sprite5_465160 s40c;
    Sprite5_465160 s4ac;
    Sprite5_465160 s54c;
    Elem5_48e630 elem;
    Part5_468e40 part;

    virtual ~Scr_5cd9f8();
};

Scr_5cd9f8::~Scr_5cd9f8()
{
}
