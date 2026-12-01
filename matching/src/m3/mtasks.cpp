// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Mission task list setup: one task object per mission event type.
#include "matching.h"

struct Mgr_m3ms;

struct Task_m3ms
{
    void *vt;
    Mgr_m3ms *owner;
};

struct Task_512f50 : Task_m3ms
{
    char pad8[0x4];
    Task_512f50();
};

struct Task_512c90 : Task_m3ms
{
    char pad8[0x4];
    Task_512c90();
};

struct Task_512950 : Task_m3ms
{
    char pad8[0x8];
    Task_512950();
};

struct Task_512730 : Task_m3ms
{
    char pad8[0x4];
    Task_512730();
};

struct Task_5124c0 : Task_m3ms
{
    char pad8[0x8];
    Task_5124c0();
};

struct Task_512190 : Task_m3ms
{
    char pad8[0xc];
    Task_512190();
};

struct Task_511ea0 : Task_m3ms
{
    char pad8[0x1c];
    Task_511ea0();
};

struct Task_511ac0 : Task_m3ms
{
    char pad8[0x14];
    Task_511ac0();
};

struct Task_511370 : Task_m3ms
{
    char pad8[0x1394];
    Task_511370();
};

struct Task_510f40 : Task_m3ms
{
    char pad8[0xc];
    Task_510f40();
};

struct Task_5109e0 : Task_m3ms
{
    char pad8[0x14];
    Task_5109e0();
};

struct Task_510600 : Task_m3ms
{
    char pad8[0x8];
    Task_510600();
};

struct Task_50fab0 : Task_m3ms
{
    char pad8[0x3c];
    Task_50fab0();
};

struct Task_50f170 : Task_m3ms
{
    char pad8[0x8];
    Task_50f170();
};

struct Task_50ed70 : Task_m3ms
{
    char pad8[0xc];
    Task_50ed70();
};

struct Task_50dab0 : Task_m3ms
{
    char pad8[0x1858];
    Task_50dab0();
};

struct Task_50b730 : Task_m3ms
{
    char pad8[0x18];
    Task_50b730();
};

struct Task_50b4a0 : Task_m3ms
{
    char pad8[0x8];
    Task_50b4a0();
};

struct Task_50ad70 : Task_m3ms
{
    char pad8[0xc];
    Task_50ad70();
};

struct Task_509cd0 : Task_m3ms
{
    char pad8[0x46c];
    Task_509cd0();
};

struct Task_509670 : Task_m3ms
{
    char pad8[0x14];
    Task_509670();
};

struct Task_508a90 : Task_m3ms
{
    char pad8[0x30];
    Task_508a90();
};

struct Task_508490 : Task_m3ms
{
    char pad8[0x1f50];
    Task_508490();
};

struct Task_5070b0 : Task_m3ms
{
    char pad8[0x7c];
    Task_5070b0();
};

struct TaskList_m3ms
{
    void FUN_4820b0(Task_m3ms *t);
};

struct Mgr_m3ms
{
    char pad0[0x78];
    TaskList_m3ms *list;
    char pad7c[0x88 - 0x7c];
    Task_5070b0 *last;
    void FUN_482340();
};

// NONMATCHING: the EH state reset is repeated in every case instead of once at the join; this/i stack slots swapped
void Mgr_m3ms::FUN_482340()
{
    if (!list)
        return;
    Task_m3ms *t = 0;
    for (int i = 0; i < 0x19; i++)
    {
        switch (i)
        {
        case 1:
            t = new Task_512f50;
            break;
        case 2:
            t = new Task_512c90;
            break;
        case 3:
            t = new Task_512950;
            break;
        case 4:
            t = new Task_512730;
            break;
        case 5:
            t = new Task_5124c0;
            break;
        case 6:
            t = new Task_512190;
            break;
        case 7:
            t = new Task_511ea0;
            break;
        case 8:
            t = new Task_511ac0;
            break;
        case 9:
            t = new Task_511370;
            break;
        case 10:
            t = new Task_510f40;
            break;
        case 11:
            t = new Task_5109e0;
            break;
        case 12:
            t = new Task_510600;
            break;
        case 13:
            t = new Task_50fab0;
            break;
        case 14:
            t = new Task_50f170;
            break;
        case 15:
            t = new Task_50ed70;
            break;
        case 16:
            t = new Task_50dab0;
            break;
        case 17:
            t = new Task_50b730;
            break;
        case 18:
            t = new Task_50b4a0;
            break;
        case 19:
            t = new Task_50ad70;
            break;
        case 20:
            t = new Task_509cd0;
            break;
        case 21:
            t = new Task_509670;
            break;
        case 22:
            t = new Task_508a90;
            break;
        case 23:
            t = new Task_508490;
            break;
        case 24:
            t = last = new Task_5070b0;
            break;
        }
        if (t)
        {
            t->owner = this;
            list->FUN_4820b0(t);
        }
    }
}

KEEP_METHOD(void, Mgr_m3ms, FUN_482340, ())
