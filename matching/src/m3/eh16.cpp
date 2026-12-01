// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Screens from 0x4b99e0 upwards (exception handling, sixteenth file).
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct Member_48e310
{
    ~Member_48e310();
    char data[0x478];
};

struct Sprite5_465160
{
    ~Sprite5_465160();
    char data[0xa0];
};

struct Empty5_49a650
{
    ~Empty5_49a650();
};

struct Member5_48c490
{
    ~Member5_48c490();
    int f0;
};

struct Elem5_48e630
{
    virtual ~Elem5_48e630();
    char pad[0x48c - 4];
};

struct Scr_5cbee8 : Task_48f480
{
    char pad34[0x37c - 0x34];
    int f37c;
    Member_48e310 m380;
    Sprite5_465160 s7f8;
    Sprite5_465160 s898;
    Sprite5_465160 s938;
    char pad9d8[0x18];
    Sprite5_465160 s9f0;
    char pada90[0xaa4 - 0xa90];
    Empty5_49a650 eaa4;
    char padaa5[0xb3c - 0xaa5];
    Sprite5_465160 sb3c;
    char padbdc[0xbec - 0xbdc];
    Member5_48c490 mbec;
    char padbf0[0x1e9c - 0xbf0];
    Sprite5_465160 s1e9c;
    char pad1f3c[4];
    Sprite5_465160 s1f40;
    Elem5_48e630 e1fe0;
    Elem5_48e630 e246c;

    void FUN_4d4b70();
    virtual ~Scr_5cbee8();
};

Scr_5cbee8::~Scr_5cbee8()
{
    f37c = 2;
    FUN_4d4b70();
}
