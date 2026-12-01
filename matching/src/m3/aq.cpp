// Game functions from 0x4b99e0 upwards (forty-third batch).
#include "matching.h"
#include <stdio.h>

struct Text_m3aq_48cbb0
{
    bool FUN_48cbb0();
};
extern float g_699314;
extern float g_69930c;
extern float g_699318;
extern float g_699310;
extern float g_699ac8;
extern float g_699ac0;
extern float g_699acc;
extern float g_699ac4;
void FUN_42d280(int, int, int, int, float, int);

struct Arrows_4e34e0
{
    char pad0[0x34];
    int index;
    int count;
    char pad3c[0x130 - 0x3c];
    Text_m3aq_48cbb0 text;

    void FUN_4e34e0();
};

extern const float g_628244;

// NONMATCHING: this spill and register choice of the converted coordinates (0.73)
void Arrows_4e34e0::FUN_4e34e0()
{
    if (!text.FUN_48cbb0())
        return;
    short mid;
    short left;
    short top;
    short bottom;
    short cy;
    short cx;
    float x = g_699314 + g_69930c;
    left = (short)(x - 19.0f);
    float y = g_699318 + g_699310;
    mid = (short)(x - 3e+01f);
    top = (short)(y - g_628244);
    bottom = (short)(y + 8.0f);
    cy = (short)(y - 2.0f);
    cx = (short)(x - 4e+01f);
    FUN_42d280(0x2c0252, cx, cy, 0, 14.0f, -1);
    FUN_42d280(0x2c0251, left, cy, 0, 14.0f, -1);
    if (index > 0)
        FUN_42d280(0x2c0253, mid, top, 0, 14.0f, -1);
    if (index < count - 1)
        FUN_42d280(0x2c0254, mid, bottom, 0, 14.0f, -1);
}
KEEP_METHOD(void, Arrows_4e34e0, FUN_4e34e0, ())

struct Arrows_4e4770
{
    char pad0[0x34];
    int index;
    int count;
    char pad3c[0x130 - 0x3c];
    Text_m3aq_48cbb0 text;

    void FUN_4e4770();
};

// NONMATCHING: this spill and register choice of the converted coordinates (0.73)
void Arrows_4e4770::FUN_4e4770()
{
    if (!text.FUN_48cbb0())
        return;
    short mid;
    short left;
    short top;
    short bottom;
    short cy;
    short cx;
    float x = g_699ac8 + g_699ac0;
    left = (short)(x - 19.0f);
    float y = g_699acc + g_699ac4;
    mid = (short)(x - 3e+01f);
    top = (short)(y - g_628244);
    bottom = (short)(y + 8.0f);
    cy = (short)(y - 2.0f);
    cx = (short)(x - 4e+01f);
    FUN_42d280(0x2c0252, cx, cy, 0, 14.0f, -1);
    FUN_42d280(0x2c0251, left, cy, 0, 14.0f, -1);
    if (index > 0)
        FUN_42d280(0x2c0253, mid, top, 0, 14.0f, -1);
    if (index < count - 1)
        FUN_42d280(0x2c0254, mid, bottom, 0, 14.0f, -1);
}
KEEP_METHOD(void, Arrows_4e4770, FUN_4e4770, ())

struct Text_m3aq_48d0c0
{
    virtual void v0();
    virtual void v1();
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    int FUN_48ca90();
    float FUN_48cae0();
    float FUN_48cad0(float);
};

struct List_m3aq_4ecfb0
{
    void FUN_4ecfb0(char *, float, int, int, int);
    void FUN_4ed880(float);
    void FUN_4ed8a0(float);
    void FUN_4ed9b0(int, int);
    void FUN_4ed360(int);
};

struct Net_m3aq_7d68ac
{
    char pad0[7];
    char b7;
};
extern Net_m3aq_7d68ac *g_7d68ac;
Net_m3aq_7d68ac **g_7d68ac_addr_aq = &g_7d68ac;
extern int g_659940;
extern char g_5ce0ac[];
extern char g_6255d5[];
extern char g_69d480[];
extern float g_69d504;
extern float g_69d508;
extern float g_69d50c;
extern float g_69d510;
const char *FUN_465eb0(int);

struct Screen_4e7dc0
{
    char pad0[0x34];
    char b34;
    char pad35[7];
    List_m3aq_4ecfb0 list;
    char pad3d[0x78 - 0x3d];
    int f78;
    Text_m3aq_48d0c0 text;

    bool FUN_4e7dc0();
};

bool Screen_4e7dc0::FUN_4e7dc0()
{
    char buf[0x400];
    b34 = 0;
    sprintf(buf, FUN_465eb0(0x346), g_5ce0ac);
    text.v1();
    text.FUN_48d0c0(FUN_465eb0(0x348), g_6255d5, 0, g_69d504, g_69d508, g_69d50c, g_69d510, 5, 0);
    list.FUN_4ecfb0(g_69d480, (float)text.FUN_48ca90(), 1, 0, 0);
    list.FUN_4ed880(17.0f);
    list.FUN_4ed8a0(text.FUN_48cad0(text.FUN_48cae0() + 17.0f));
    list.FUN_4ed9b0(0, 0);
    list.FUN_4ed9b0(1, 0);
    list.FUN_4ed9b0(2, 0);
    if ((g_7d68ac && !g_7d68ac->b7) || !g_659940)
        list.FUN_4ed360(1);
    list.FUN_4ed360(2);
    f78 = 0;
    return true;
}
KEEP_METHOD(bool, Screen_4e7dc0, FUN_4e7dc0, ())
