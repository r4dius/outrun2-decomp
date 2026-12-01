// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Screens and nodes from 0x4b99e0 upwards (exception handling, third file).
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct State3_4ed950
{
    ~State3_4ed950();
    int f0;
};

struct Empty3_49a650
{
    ~Empty3_49a650();
};

struct Member3_48c490
{
    ~Member3_48c490();
    int f0;
};

struct Scr_5cdb60 : Task_48f480
{
    State3_4ed950 state;
    char pad38[0x70 - 0x38];
    Empty3_49a650 e70;
    char pad71[0xfc - 0x71];
    Empty3_49a650 efc;
    char padfd[0x18c - 0xfd];
    Member3_48c490 m;

    virtual ~Scr_5cdb60();
};

Scr_5cdb60::~Scr_5cdb60()
{
}

struct Elem3_48e630
{
    virtual ~Elem3_48e630();
    char pad[0x48c - 4];
};

struct Row3_51c000
{
    ~Row3_51c000();
    int f0;
    char pad[0x3c - 4];
};

struct PageD_4e3320
{
    Elem3_48e630 a;
    Elem3_48e630 b;
    char pad918[0x92c - 0x918];
    Row3_51c000 r0;
    Row3_51c000 r1;
    Row3_51c000 r2;

    __declspec(dllexport) ~PageD_4e3320();
};

PageD_4e3320::~PageD_4e3320()
{
}

struct PageD_4e43b0
{
    Elem3_48e630 a;
    Elem3_48e630 b;
    char pad918[0x92c - 0x918];
    Row3_51c000 r0;
    Row3_51c000 r1;
    Row3_51c000 r2;

    __declspec(dllexport) ~PageD_4e43b0();
};

PageD_4e43b0::~PageD_4e43b0()
{
}

struct Unknown_5073d0
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};

struct C3_5ea328
{
    virtual ~C3_5ea328();
    int f4;
    int f8;
};
void FUN_411b20(int);

struct Scr_5e5858 : C3_5ea328
{
    char padc[0x7c - 0xc];
    int handle;
    Unknown_5073d0 *surface;

    virtual ~Scr_5e5858();
    void FUN_49a650();
};

Scr_5e5858::~Scr_5e5858()
{
    FUN_49a650();
    if (surface)
        surface->Release();
    if (handle)
        FUN_411b20(handle);
    surface = 0;
    handle = 0;
}
