// flags: /O2 /Ob1 /Gy /arch:SSE /EHsc
// Text input widget constructor.
#include "matching.h"
#include <string.h>

struct Sprite_465160
{
    Sprite_465160();
    ~Sprite_465160();

    char pad0[0xa0];
};

struct Base_5c1888
{
    Base_5c1888();
    virtual ~Base_5c1888();

    int f4;
    int f8;
    char padc[0x38];
};

struct Input_4690a0 : Base_5c1888
{
    char pad44[0x4c - 0x44];
    Sprite_465160 s4c;
    char padec[4];
    Sprite_465160 slots[7];
    int f550;
    Sprite_465160 s554;
    char name[0x101];
    char pad6f5;
    short w6f6;
    short w6f8;
    short w6fa;
    char b6fc;
    char pad6fd[7];
    int f704;
    int f708;
    char pad70c[0x71c - 0x70c];

    __declspec(dllexport) Input_4690a0();
    virtual ~Input_4690a0();
};

Input_4690a0::Input_4690a0()
{
    b6fc = 0;
    f708 = 0;
    name[0] = 0;
    name[0x100] = 0;
    w6f8 = 0;
    w6fa = 0;
    f8 = 0x12;
    f4 = 0x18;
    f550 = 6;
    f704 = 0xd;
    memset(name, 0, sizeof(name));
    w6f6 = 0;
}
