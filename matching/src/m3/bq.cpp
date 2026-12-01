// Game functions from 0x4b99e0 upwards (sixty-ninth batch).
#include "matching.h"

struct Cfg_m3bq_535ef0
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
};

struct Game_m3bq_4035f0
{
    Cfg_m3bq_535ef0 *FUN_535ef0();
    void FUN_440df0(int);
};
Game_m3bq_4035f0 *FUN_4035f0();
void FUN_48b130(char);

struct Text_m3bq
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    void FUN_48e530(float, float);
    void FUN_48ef30(int);
    char pad4[0x48c - 4];
};
extern float g_69cdd0;
extern float g_69cdd4;

struct Screen_4e7bf0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    char pad4[0x30];
    int sel;
    Text_m3bq texts[30];

    int FUN_4e7bf0();
    void FUN_4e7ca0();
    void FUN_4e7d50();
};

int Screen_4e7bf0::FUN_4e7bf0()
{
    switch (v5(1))
    {
    case 0:
        FUN_48b130(sel);
        FUN_4035f0()->FUN_440df0(3);
        FUN_4035f0()->FUN_535ef0()->mode = 1;
        return 5;
    case 1:
        return 2;
    case 2:
        if (sel > 0)
            sel--;
        else
            sel = 0x1d;
        break;
    case 4:
        if (sel < 0x1d)
            sel++;
        else
            sel = 0;
        break;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4e7bf0, FUN_4e7bf0, ())

// NONMATCHING: vtable pointer for the v3 call lands in edx, EXE uses eax
void Screen_4e7bf0::FUN_4e7ca0()
{
    int i = 0;
    float base = (float)(int)(g_69cdd4 - (float)sel * g_69cdd0);
    for (; i < 30; i++)
    {
        texts[i].FUN_48e530(75.0f, (float)i * g_69cdd0 + base);
        if (i == sel)
            texts[i].FUN_48ef30(0xff80ffff);
        else
            texts[i].FUN_48ef30(0xff808080);
        texts[i].v3();
    }
}
KEEP_METHOD(void, Screen_4e7bf0, FUN_4e7ca0, ())

void Screen_4e7bf0::FUN_4e7d50()
{
    FUN_4e7ca0();
}
KEEP_METHOD(void, Screen_4e7bf0, FUN_4e7d50, ())
