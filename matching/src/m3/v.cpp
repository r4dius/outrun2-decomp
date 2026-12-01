// Game functions from 0x4b99e0 upwards (twenty-second batch).
#include "matching.h"

const char *FUN_465eb0(int);

struct Options_4d6790
{
    const char *FUN_4d6790(int);
};

const char *Options_4d6790::FUN_4d6790(int k)
{
    switch (k)
    {
    case 0:
        return FUN_465eb0(0x498);
    case 1:
        return FUN_465eb0(0x499);
    case 2:
        return FUN_465eb0(0x49a);
    case 3:
        return FUN_465eb0(0x49b);
    case 4:
        return FUN_465eb0(0x49c);
    case 5:
        return FUN_465eb0(0x49d);
    case 6:
        return FUN_465eb0(0x49e);
    case 7:
        return FUN_465eb0(0x49f);
    case 8:
        return FUN_465eb0(0x496);
    }
    return 0;
}
KEEP_METHOD(const char *, Options_4d6790, FUN_4d6790, (int))

struct Text_m3v_48e530
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    void FUN_48e530(float, float);
    void FUN_48ef30(int);
    char pad[0x48c - 4];
};
extern float g_69c6a4;
extern float g_69c6a8;

struct List_4e7980
{
    char pad0[0x34];
    int selected;
    Text_m3v_48e530 texts[66];
    Text_m3v_48e530 bar;
    char pad12c54[0x130e4 - 0x12c54 - 0x488];
    char hasBar;

    void FUN_4e7980();
};

// NONMATCHING: the EXE clears the counter before spilling the base and pushes y through eax.
void List_4e7980::FUN_4e7980()
{
    float base = (float)(int)(g_69c6a8 - (float)selected * g_69c6a4);
    int i;
    Text_m3v_48e530 *t = texts;
    for (i = 0; i < 66; i++, t++)
    {
        float y = (float)i * g_69c6a4 + base;
        if (!(0.0f - g_69c6a4 >= y) && !(y > 480.0f))
        {
            t->FUN_48e530(75.0f, y);
            if (i == selected)
                t->FUN_48ef30(0xff80ffff);
            else
                t->FUN_48ef30(0xff808080);
            t->v3();
        }
    }
    if (hasBar)
        bar.v3();
}
KEEP_METHOD(void, List_4e7980, FUN_4e7980, ())

struct Sprite_m3v_465250
{
    void FUN_465250();
    char data[0xa0];
};

struct Part_m3v_48e440
{
    void FUN_48e440();
};

struct Net_m3v_48c360
{
    int FUN_48c360();
    void FUN_48c450();
};

struct Bar_m3v_446830
{
    void FUN_446830();
};

struct Text_m3v_48ef30
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};
void FUN_482e70(int);
void FUN_4c5110();
void FUN_401030(int);

struct Screen2_4d4b70
{
    char pad0[0x37c];
    int count;
    Part_m3v_48e440 part;
    char pad381[0x7f8 - 0x381];
    Sprite_m3v_465250 s7f8;
    Sprite_m3v_465250 s898;
    Sprite_m3v_465250 s938;
    Bar_m3v_446830 bar;
    char pad9d9[0xaa4 - 0x9d9];
    Net_m3v_48c360 net;
    char padaa5[0xb3c - 0xaa5];
    Sprite_m3v_465250 sb3c;
    char padbdc[0x1e9c - 0xbdc];
    Sprite_m3v_465250 s1e9c;
    char pad1f3c[4];
    Sprite_m3v_465250 s1f40;
    Text_m3v_48ef30 score;
    char pad1fe4[0x246c - 0x1fe4];
    Text_m3v_48ef30 money;

    void FUN_4d4630();
    void FUN_4d4b70();
};

void Screen2_4d4b70::FUN_4d4b70()
{
    FUN_482e70(0);
    count = 2;
    part.FUN_48e440();
    if (net.FUN_48c360())
        net.FUN_48c450();
    FUN_4d4630();
    s898.FUN_465250();
    s938.FUN_465250();
    s7f8.FUN_465250();
    sb3c.FUN_465250();
    s1f40.FUN_465250();
    s1e9c.FUN_465250();
    FUN_401030(0);
    sb3c.FUN_465250();
    part.FUN_48e440();
    bar.FUN_446830();
    score.v4();
    money.v4();
    FUN_4c5110();
}
KEEP_METHOD(void, Screen2_4d4b70, FUN_4d4b70, ())

struct Label_m3v_4edaf0
{
    void FUN_4edaf0(const char *, int, int, int, int);
    char data[0x8c];
};

struct Cfg_m3v_535ef0
{
    char pad[0x208];
    unsigned int flags;
};

struct Game_m3v_4035f0
{
    void FUN_442f20(int, int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
    void FUN_440df0(int);
    Cfg_m3v_535ef0 *FUN_535ef0();
};
Game_m3v_4035f0 *FUN_4035f0();
extern char g_6255d5[];

struct Obj_m3v_65f0c0
{
    void FUN_4940d0();
};
extern Obj_m3v_65f0c0 g_65f0c0;

struct Screen_4c8710
{
    int f0;
    int state;
    char pad8[0x56c - 8];
    int f56c;
    char b570;
    char pad571[0xa8c - 0x571];
    char busy;
    char pada8d[0x173c - 0xa8d];
    Label_m3v_4edaf0 rows[6];

    void FUN_4c8140();
    bool FUN_4c8710();
};

bool Screen_4c8710::FUN_4c8710()
{
    Label_m3v_4edaf0 *row;
    int n;
    unsigned int *flags;
    b570 = 0;
    busy = 0;
    f56c = 0;
    row = rows;
    for (n = 6; n; n--)
    {
        row->FUN_4edaf0(g_6255d5, 0, 0, 0x98, -1);
        row++;
    }
    state = 0x53;
    FUN_4c8140();
    FUN_4035f0()->FUN_442f20(1, 0);
    FUN_4035f0()->FUN_440ea0(4, 0x295, 0x8000, 0x297, -1, -1, 8, 0x296);
    FUN_4035f0()->FUN_440df0(1);
    flags = &FUN_4035f0()->FUN_535ef0()->flags;
    *flags = (*flags & ~0x18) | 4;
    g_65f0c0.FUN_4940d0();
    return true;
}
KEEP_METHOD(bool, Screen_4c8710, FUN_4c8710, ())

struct Wheel_m3v_48d970
{
    void FUN_48d970(void *, int, int, int, int, int, int, int);
    void FUN_48e250(float);
    void FUN_48e260(float, float);
    void FUN_48e2a0(int);
    void FUN_48e390(int);
};

struct Bar_m3v_446710
{
    void FUN_446710(int, int, int, int, int);
};
extern char g_5cae00[];
extern int g_68f38c;
void FUN_401000(int, int, int);
void FUN_42e020(int, float, int);

struct Screen_4d5130
{
    char pad0[0x37c];
    int count;
    Wheel_m3v_48d970 wheel;
    char pad381[0x9d8 - 0x381];
    Bar_m3v_446710 bar;
    char pad9d9[0xaa0 - 0x9d9];
    char baa0;
    char baa1;
    char padaa2[0xbe0 - 0xaa2];
    int offset;

    void FUN_4d3de0(int);
    void FUN_4d4430();
    bool FUN_4d5130();
};

bool Screen_4d5130::FUN_4d5130()
{
    int i;
    baa1 = 0;
    baa0 = 0;
    FUN_401000(0, g_68f38c + 0x21, 1);
    FUN_42e020(0, 1.0f, 1);
    offset = 0xac;
    wheel.FUN_48d970(g_5cae00, 1, 2, 1, 1, 7, 0, 0);
    wheel.FUN_48e250(19.0f);
    wheel.FUN_48e260(-180.0f, -50.0f);
    wheel.FUN_48e2a0(1);
    for (i = 0xd9; i <= 0xed; i++)
        wheel.FUN_48e390(i);
    bar.FUN_446710(0x44008a, 0x14, 10, 9, 1);
    FUN_4d3de0(0x1c);
    count++;
    FUN_4d4430();
    return true;
}
KEEP_METHOD(bool, Screen_4d5130, FUN_4d5130, ())

struct Text_m3v_48d0c0
{
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
};
extern int g_84b208;
extern int g_780258;
extern int g_692b28;
extern int g_692c10;
extern int g_692c20;
extern int g_692c24;
extern int g_692c44;

struct Options_4d6430
{
    char pad0[0x9ac];
    int step;
    char pad9b0[0x9bc - 0x9b0];
    Text_m3v_48d0c0 text;

    bool FUN_4d6430();
};

bool Options_4d6430::FUN_4d6430()
{
    step++;
    g_84b208 = 0;
    if (g_780258 == 0 || g_780258 == 7)
        text.FUN_48d0c0(g_6255d5, FUN_465eb0(0x3d2), 3, (float)g_692c20, (float)g_692c10, (float)g_692c24,
                        (float)g_692c44, g_692b28, 0);
    else
        text.FUN_48d0c0(g_6255d5, FUN_465eb0(0x3a7), 3, (float)g_692c20, (float)g_692c10, (float)g_692c24,
                        (float)g_692c44, g_692b28, 0);
    return true;
}
KEEP_METHOD(bool, Options_4d6430, FUN_4d6430, ())
