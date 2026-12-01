// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Screens from 0x4b99e0 upwards (exception handling, tenth file).
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct SpriteA_465160
{
    ~SpriteA_465160();
    char data[0xa0];
};

struct ElemA_48e630
{
    virtual ~ElemA_48e630();
    char pad[0x48c - 4];
};

struct BoardA_4cae00
{
    ~BoardA_4cae00();
    int f0;
};

struct Scr_5ca074 : Task_48f480
{
    char pad34[8];
    SpriteA_465160 s3c;
    char paddc[0x150 - 0xdc];
    SpriteA_465160 s150;
    SpriteA_465160 s1f0;
    SpriteA_465160 s290;
    char pad330[0xc];
    BoardA_4cae00 board;
    char pad340[0x271e4 - 0x340];
    ElemA_48e630 e1;
    ElemA_48e630 e2;
    ElemA_48e630 e3;

    virtual ~Scr_5ca074();
};

Scr_5ca074::~Scr_5ca074()
{
}

struct Scr_5ca17c : Task_48f480
{
    char pad34[8];
    SpriteA_465160 s3c;
    char paddc[0x150 - 0xdc];
    SpriteA_465160 s150;
    SpriteA_465160 s1f0;
    SpriteA_465160 s290;
    char pad330[0xc];
    BoardA_4cae00 board;
    char pad340[0x271e4 - 0x340];
    ElemA_48e630 e1;
    ElemA_48e630 e2;
    ElemA_48e630 e3;

    virtual ~Scr_5ca17c();
};

Scr_5ca17c::~Scr_5ca17c()
{
}

struct Scr_5ca6cc : Task_48f480
{
    char pad34[8];
    SpriteA_465160 s3c;
    char paddc[0x150 - 0xdc];
    SpriteA_465160 s150;
    SpriteA_465160 s1f0;
    SpriteA_465160 s290;
    SpriteA_465160 s330;
    char pad3d0[0xc];
    BoardA_4cae00 board;
    char pad3e0[0x27288 - 0x3e0];
    ElemA_48e630 e1;
    ElemA_48e630 e2;

    virtual ~Scr_5ca6cc();
};

Scr_5ca6cc::~Scr_5ca6cc()
{
}
