// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Screens from 0x4b99e0 upwards (exception handling, ninth file).
#include "matching.h"

struct Base9_4ee850
{
    virtual ~Base9_4ee850();
    char pad[0x34];
};

struct Sprite9_465250
{
    void FUN_465250();
    char data[0xa0];
};

struct Member9_48c490
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    ~Member9_48c490();
};

struct State9_4ed950
{
    ~State9_4ed950();
    void FUN_4eda60();
    int f0;
};

struct Part9_48e310
{
    ~Part9_48e310();
    void FUN_48e440();
    int f0;
};
extern char g_84aa00;

struct Scr_5c97fc : Base9_4ee850
{
    Sprite9_465250 sprite;
    char pad[0xa8c - 0xd8];
    char busy;
    char pada8d[0xa94 - 0xa8d];
    Member9_48c490 m;
    char pada98[0x1d44 - 0xa98];
    State9_4ed950 state;
    char pad1d48[0x1d80 - 0x1d48];
    Part9_48e310 part;
    char pad1d84[0x21fd - 0x1d84];
    char b21fd;

    virtual ~Scr_5c97fc();
    void FUN_4ee6c0();
};

Scr_5c97fc::~Scr_5c97fc()
{
    FUN_4ee6c0();
    sprite.FUN_465250();
    busy = 0;
    part.FUN_48e440();
    state.FUN_4eda60();
    m.v4();
    g_84aa00 = 0;
    b21fd = 0;
}
