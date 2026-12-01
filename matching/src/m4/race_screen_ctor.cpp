// flags: /O2 /Ob1 /Gy /arch:SSE /EHsc
// Race result screen: constructor and destructor (music volume restore).
#include "matching.h"

struct Task_48f480
{
    Task_48f480();
    virtual ~Task_48f480();

    int f4;
    int f8;
    char padc[0x28];
};

struct Sprite_465160
{
    Sprite_465160();
    ~Sprite_465160();

    char pad0[0xa0];
};

struct Part_570ac0
{
    Part_570ac0();
    ~Part_570ac0();

    char pad0[0x8c];
};

struct Member_48e310
{
    Member_48e310();
    ~Member_48e310();

    char pad0[0x478];
};

struct Menu_4c63f0
{
    void FUN_4ee6c0();
};

void FUN_42fc90(float level);
extern int g_7c24b0;

struct Screen_4ee5d0 : Task_48f480
{
    char pad34[4];
    Sprite_465160 back;
    Part_570ac0 parts[7];
    char pad4ac[0x1c];
    Sprite_465160 frame;
    int pad568;
    int f56c;
    char b570;
    char pad571[3];
    Member_48e310 panel;
    Sprite_465160 cursor;
    char ba8c;
    char pada8d[3];
    int fa90;

    __declspec(dllexport) Screen_4ee5d0();
    virtual ~Screen_4ee5d0();
};

Screen_4ee5d0::Screen_4ee5d0()
{
    b570 = 0;
    ba8c = 0;
    f56c = 0;
    if (g_7c24b0 > 10 || g_7c24b0 < 0)
        g_7c24b0 = 0;
    FUN_42fc90(g_7c24b0 * 0.02f);
}

Screen_4ee5d0::~Screen_4ee5d0()
{
    if (g_7c24b0 > 10 || g_7c24b0 < 0)
        g_7c24b0 = 0;
    FUN_42fc90(g_7c24b0 * 0.1f);
    ((Menu_4c63f0 *)this)->FUN_4ee6c0();
}
