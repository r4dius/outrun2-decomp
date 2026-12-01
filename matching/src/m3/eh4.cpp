// flags: /O2 /Ob1 /Gy /arch:SSE /EHsc
// Screens from 0x4b99e0 upwards (exception handling, fourth file).
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct State4_4ed950
{
    ~State4_4ed950();
    int f0;
};

struct Elem4_48e630
{
    virtual ~Elem4_48e630();
    char pad[0x48c - 4];
};

struct Member4_48c490
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    ~Member4_48c490();
};

struct Plain4_48c490
{
    ~Plain4_48c490();
    int f0;
};

struct Scr_5cda88 : Task_48f480
{
    int f34;
    State4_4ed950 state;
    char pad3c[0x74 - 0x3c];
    Elem4_48e630 elem;
    Member4_48c490 m;

    virtual ~Scr_5cda88();
};

Scr_5cda88::~Scr_5cda88()
{
    m.v4();
}

struct Pair_5cdadc
{
    State4_4ed950 state;
    char pad4[0x3c - 4];
    Plain4_48c490 m;
};

struct Scr_5cdadc : Task_48f480
{
    State4_4ed950 state;
    char pad38[0x74 - 0x38];
    Plain4_48c490 m;
    char pad78[0x1324 - 0x78];
    Pair_5cdadc pair;

    virtual ~Scr_5cdadc();
};

Scr_5cdadc::~Scr_5cdadc()
{
}
