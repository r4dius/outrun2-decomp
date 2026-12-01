// flags: /O2 /Ob1 /Gy /arch:SSE
#include "matching.h"

struct Course_44c610
{
    char pad[0x58];
    short *laps;
};

struct Info_44c610
{
    char pad[0x14];
    Course_44c610 *course;
};

extern unsigned char g_79fcce;
extern Info_44c610 *g_7d3188_i44c610;

// NONMATCHING: the EXE keeps the shared return 100 after the first test (mov eax form)
short FUN_44c610()
{
    if ((g_79fcce & 3) != 2)
        return 100;
    short *laps = g_7d3188_i44c610->course->laps;
    if (!laps)
        return 100;
    return *laps;
}

KEEP_FUNCTION(FUN_44c610)

struct Vec3_465160
{
    float x, y, z;
};

struct Sprite_465160
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
    int f1c;
    int f20;
    int f24;
    int f28;
    char pad2c[0x40 - 0x2c];
    Vec3_465160 pos;
    Vec3_465160 pos0;
    char pad58[0x64 - 0x58];
    Vec3_465160 scale;
    Vec3_465160 scale0;
    char pad7c[0x88 - 0x7c];
    int f88;
    int f8c;
    int f90;
    int f94;
    int f98;
    int f9c;

    __declspec(dllexport) Sprite_465160();
    ~Sprite_465160();
};

// NONMATCHING: the EXE copies the vectors through esi and keeps -1 in edx
Sprite_465160::Sprite_465160()
{
    f8 = -1;
    fc = -1;
    f10 = -1;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    pos0 = pos;
    scale.x = 1.0f;
    scale.y = 1.0f;
    scale.z = 1.0f;
    scale0 = scale;
    f0 = 0;
    f4 = 0;
    f18 = 1;
    f1c = 0;
    f20 = 0;
    f24 = 0;
    f28 = 0;
    f8c = 0;
    f88 = 0;
    f90 = 0;
    f94 = 0;
    f98 = 0;
    f9c = 0;
}

inline float Wrap_449580(float a)
{
    while (a > 3.1415927f)
        a -= 6.2831855f;
    while (a < -3.1415927f)
        a += 6.2831855f;
    return a;
}

float FUN_449580(float a, float b, float t)
{
    a = Wrap_449580(a);
    b = Wrap_449580(b);
    float d = Wrap_449580(b - a);
    return d * t + a;
}

KEEP_FUNCTION(FUN_449580)

struct Gauge_48d4e0
{
    char pad[0x36];
    short w36;
    short w38;
    char pad3a[0x1280 - 0x3a];
    float f1280;
    float f1284;
    float f1288;
    float f128c;
    float f1290;
    float f1294;
    float f1298;
    float f129c;
    float f12a0;
    char b12a4;

    void FUN_48d4e0(float a, float b, float c, float d);
};

// NONMATCHING: 3052 assigns the zero and argument registers differently (xmm0/xmm2).
void Gauge_48d4e0::FUN_48d4e0(float a, float b, float c, float d)
{
    f1280 = a;
    f1288 = 0.0f;
    f128c = a;
    f1294 = 0.0f;
    f1298 = 0.0f;
    f129c = 0.0f;
    f12a0 = 0.0f;
    f1284 = b;
    f1290 = b;
    b12a4 = 1;
    if (c < 116.0f)
        c = 116.0f;
    w36 = (short)(int)c;
    w38 = (short)(int)d;
}

KEEP_METHOD(void, Gauge_48d4e0, FUN_48d4e0, (float, float, float, float))
