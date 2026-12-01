// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Screens from 0x4b99e0 upwards (exception handling, thirteenth file).
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct SpriteD_465160
{
    ~SpriteD_465160();
    char data[0xa0];
};

struct ElemD_48e630
{
    virtual ~ElemD_48e630();
    char pad[0x48c - 4];
};

struct BoardD_4cae00
{
    ~BoardD_4cae00();
    int f0;
};

struct Scr_5cade4 : Task_48f480
{
    char pad34[8];
    SpriteD_465160 s3c;
    char paddc[0x150 - 0xdc];
    SpriteD_465160 s150;
    SpriteD_465160 s1f0;
    SpriteD_465160 s290;
    SpriteD_465160 s330;
    SpriteD_465160 s3d0;
    SpriteD_465160 s470;
    char pad510[0xc];
    BoardD_4cae00 board;
    char pad520[0x273c8 - 0x520];
    ElemD_48e630 e1;
    ElemD_48e630 e2;

    virtual ~Scr_5cade4();
};

Scr_5cade4::~Scr_5cade4()
{
}
