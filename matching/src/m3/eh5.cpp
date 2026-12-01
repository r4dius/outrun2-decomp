// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Screens from 0x4b99e0 upwards (exception handling, fifth file).
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct State5_4ed950
{
    ~State5_4ed950();
    int f0;
};

struct Part5_468e40
{
    ~Part5_468e40();
    int f0;
};

struct Member5_48c490
{
    ~Member5_48c490();
    int f0;
};

struct Empty5_49a650
{
    ~Empty5_49a650();
};

struct Sprite5_465160
{
    ~Sprite5_465160();
    int f0;
};

struct Elem5_48e630
{
    virtual ~Elem5_48e630();
    char pad[0x48c - 4];
};

struct Board5_4cae00
{
    ~Board5_4cae00();
    int f0;
};

struct Scr_5cdb44 : Task_48f480
{
    int f34;
    State5_4ed950 state;
    char pad3c[0x74 - 0x3c];
    Part5_468e40 part;
    char pad78[0x780 - 0x78];
    Member5_48c490 m;
    char pad784[0x1a30 - 0x784];
    Empty5_49a650 list1;
    char pad1a31[0x1abc - 0x1a31];
    Empty5_49a650 list2;

    virtual ~Scr_5cdb44();
};

Scr_5cdb44::~Scr_5cdb44()
{
}

struct Scr_5ca2bc : Task_48f480
{
    int f34;
    Sprite5_465160 s38;
    char pad3c[0x14c - 0x3c];
    Sprite5_465160 s14c;
    char pad150[0x1f4 - 0x150];
    Board5_4cae00 board;
    char pad1f8[0x270a0 - 0x1f8];
    Elem5_48e630 e1;
    Elem5_48e630 e2;

    virtual ~Scr_5ca2bc();
};

Scr_5ca2bc::~Scr_5ca2bc()
{
}
