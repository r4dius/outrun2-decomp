// flags: /O2 /Ob1 /Gy /arch:SSE
// Game functions from 0x482f20 upwards (thirty-first batch).
#include "matching.h"
#include <stdio.h>

struct Win_ag
{
    virtual void v0();
    virtual void v1();
    virtual void v2();

    bool FUN_48cbb0();
};

struct List_ag
{
    int index;

    void FUN_48dc10(int);
    void FUN_48dc60(int);
};

struct Net_830d48
{
    void FUN_491fe0(int, int);
    void FUN_492520(int, int);
    void FUN_4920e0(int);
    void FUN_492280(int, int, int);
    int FUN_4920d0();
};
extern Net_830d48 g_830d48;
extern int g_830d54;

struct Game_m5j
{
    void FUN_4459f0(int);
    void FUN_442f20(int, int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
    void FUN_441130();
};
Game_m5j *FUN_4035f0_m5j();
int FUN_465eb0(int);
void FUN_492690(int, const char *, int, int);
void FUN_4e5b10(int);

struct Scr_4e58d0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    int f4;
    char pad8[0x34 - 8];
    Win_ag win;
    char pad38[0x12e4 - 0x38];
    char f12e4;
    char pad12e5[3];
    int f12e8;
    List_ag list;
    char pad12f0[0x1764 - 0x12f0];
    int f1764;

    int FUN_4e58d0();
};

int Scr_4e58d0::FUN_4e58d0()
{
    char buf[0x100];
    win.v2();
    if (!win.FUN_48cbb0())
        return 0;
    if (f12e4)
    {
        f12e4 = 0;
        return f12e8;
    }
    switch (v5(1))
    {
    case 0:
        f4 = 0x21;
        f12e4 = 1;
        f12e8 = 4;
        switch (list.index)
        {
        case 0:
            g_830d48.FUN_491fe0(8, 0);
            return 0;
        case 1:
            g_830d48.FUN_491fe0(9, 0);
            return 0;
        case 2:
        {
            const char *fmt = (const char *)FUN_465eb0(0x42c);
            sprintf(buf, fmt, g_830d54);
        }
            FUN_492690(0xf, buf, -1, 10);
            FUN_4035f0_m5j()->FUN_4459f0(0);
            return 0;
        case 4:
            FUN_4e5b10(0x29);
            f12e8 = 4;
            f4 = 0x2a;
            f12e4 = 1;
            return 0;
        }
        return 0;
    case 1:
        f12e8 = 4;
        f4 = 0x21;
        f12e4 = 1;
        return 0;
    case 2:
        list.FUN_48dc10(1);
        f1764 = list.index;
        return 0;
    case 4:
        list.FUN_48dc60(1);
        f1764 = list.index;
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Scr_4e58d0, FUN_4e58d0, ())

struct Item_ag
{
    char pad0[0x3c];

    void FUN_51bfb0();
};

struct Row_4e4100
{
    char used;
    char pad1[0x9e4 - 1];
};

struct Anim_48cb00
{
    void FUN_48cb00(float, float, float);
};

extern float g_699308;
extern float g_699310;

struct Scr_4e4150
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    char pad4[0x34 - 4];
    int f34;
    int f38;
    int f3c;
    Item_ag items[4];
    Win_ag win;
    char pad134[0x1dc0 - 0x134];
    Row_4e4100 rows[2];
    char row2;
    char pad3189[3];
    char f318c;
    char pad318d[3];
    int f3190;
    char pad3194[0x4482 - 0x3194];
    char f4482;

    void FUN_440df0(int);
    void FUN_4e34e0();
    void FUN_4e3460();
    void FUN_4e3760();
    void FUN_4e3d80();
    void FUN_4e3de0();
    int FUN_4e3e70();
    void FUN_4e4100();
    int FUN_4e4150();
};

void Scr_4e4150::FUN_4e4100()
{
    for (int i = 0; i < 3; i++)
        rows[i].used = 0;
    FUN_4035f0_m5j()->FUN_441130();
    ((Anim_48cb00 *)&win)->FUN_48cb00(g_699308, g_699310, 0.15f);
    f318c = 1;
}
KEEP_METHOD(void, Scr_4e4150, FUN_4e4100, ())

// NONMATCHING: the EXE loads ecx before pushing the FUN_440df0 argument
int Scr_4e4150::FUN_4e4150()
{
    FUN_4035f0_m5j()->FUN_442f20(0, 0);
    FUN_4035f0_m5j()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
    FUN_4e34e0();
    win.v2();
    if (!win.FUN_48cbb0())
        return 0;
    if (f318c)
        return f3190;
    if (f4482)
    {
        int r = FUN_4e3e70();
        if (r == 2)
        {
            FUN_4e3760();
            return 0;
        }
        return r;
    }
    FUN_4e3460();
    FUN_4e3d80();
    items[3].FUN_51bfb0();
    switch (v5(1))
    {
    case 6:
    case 8:
    {
        const char *msg = (const char *)FUN_465eb0(0x375);
        FUN_492690(3, msg, -1, 10);
    }
        FUN_4035f0_m5j()->FUN_4459f0(0);
        return 0;
    case 0:
        if (f38 > 0)
        {
            g_830d48.FUN_492520(0, 1);
            g_830d48.FUN_4920e0(1);
            g_830d48.FUN_492280(f34, 1, 1);
            FUN_4e3de0();
        }
        return 0;
    case 1:
        f3190 = 2;
        FUN_4e4100();
        return 0;
    case 2:
        if (f34 > 0)
        {
            f34--;
            if (f34 < f3c && f34 >= 0)
                f3c--;
        }
        return 0;
    case 4:
        if (f34 < f38 - 1)
        {
            f34++;
            if (f34 >= 3 && f3c < f38 - 3)
                f3c++;
        }
        return 0;
    case 3:
    case 5:
        f3190 = 4;
        FUN_440df0(0x21);
        FUN_4e4100();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Scr_4e4150, FUN_4e4150, ())

struct Ctrl_988f40
{
    void FUN_434b10(int);
};
extern Ctrl_988f40 g_988f40;
extern int g_989318;
extern char g_8360d4;
extern char g_7d68bc;
extern float g_699abc;
extern float g_699ac4;

struct Scr_4e5330
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    char pad4[0x34 - 4];
    int f34;
    int f38;
    int f3c;
    Item_ag items[4];
    Win_ag win;
    char pad134[0x1dc0 - 0x134];
    Row_4e4100 rows[2];
    char row2;
    char pad3189[3];
    char f318c;
    char pad318d[3];
    int f3190;
    char pad3194[0x444c - 0x3194];
    char f444c;
    char pad444d[0x4494 - 0x444d];
    int f4494;
    char f4498;

    void FUN_440df0(int);
    void FUN_4e4770();
    void FUN_4e44f0();
    void FUN_4e4f00();
    int FUN_4e4f80();
    void FUN_4e52e0();
    int FUN_4e5330();
};

void Scr_4e5330::FUN_4e52e0()
{
    for (int i = 0; i < 3; i++)
        rows[i].used = 0;
    FUN_4035f0_m5j()->FUN_441130();
    ((Anim_48cb00 *)&win)->FUN_48cb00(g_699abc, g_699ac4, 0.15f);
    f318c = 1;
}
KEEP_METHOD(void, Scr_4e5330, FUN_4e52e0, ())

// NONMATCHING: the EXE loads ecx before pushing the FUN_440df0 argument (as in FUN_4e4150)
int Scr_4e5330::FUN_4e5330()
{
    FUN_4035f0_m5j()->FUN_442f20(0, 0);
    FUN_4035f0_m5j()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
    FUN_4e4770();
    if (!g_989318)
    {
        if (g_8360d4)
        {
            g_830d48.FUN_492520(1, 2);
            g_830d48.FUN_4920e0(2);
            g_8360d4 = 0;
        }
        f38 = g_830d48.FUN_4920d0();
    }
    win.v2();
    if (!win.FUN_48cbb0())
        return 0;
    if (f318c)
        return f3190;
    items[3].FUN_51bfb0();
    if (f4498)
    {
        f4498 = 0;
        FUN_4e44f0();
    }
    FUN_4e4f00();
    if (f444c)
    {
        int r = FUN_4e4f80();
        if (r == 2)
        {
            f444c = 0;
            return 0;
        }
        return r;
    }
    if (++f4494 > 300)
    {
        if (g_7d68bc)
        {
            g_8360d4 = 1;
            g_988f40.FUN_434b10(1);
        }
        f4494 = 0;
    }
    switch (v5(1))
    {
    case 6:
    case 8:
    {
        const char *msg = (const char *)FUN_465eb0(0x375);
        FUN_492690(3, msg, -1, 10);
    }
        FUN_4035f0_m5j()->FUN_4459f0(0);
        return 0;
    case 0:
        if (f38 > 0)
        {
            g_830d48.FUN_492520(1, 2);
            g_830d48.FUN_4920e0(2);
            g_830d48.FUN_492280(f34, 0, 2);
            f4498 = 1;
        }
        return 0;
    case 1:
        f3190 = 2;
        FUN_4e52e0();
        return 0;
    case 2:
        if (f34 > 0)
        {
            f34--;
            if (f34 < f3c && f34 >= 0)
                f3c--;
        }
        return 0;
    case 4:
        if (f34 < f38 - 1)
        {
            f34++;
            if (f34 >= 3 && f3c < f38 - 3 && f3c < 100)
                f3c++;
        }
        return 0;
    case 3:
    case 5:
        f3190 = 4;
        FUN_440df0(0x20);
        FUN_4e52e0();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Scr_4e5330, FUN_4e5330, ())
