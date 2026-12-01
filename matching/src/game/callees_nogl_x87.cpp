// flags: /O2 /Ob1 /Gy
// Small x87 callees from modules built without whole program optimisation.
#include "matching.h"
#include <string.h>
#include <math.h>

struct Style_956ba0
{
    int f0;
    char pad4[0x18];
    short w1c;
    short w1e;
    int pad20;
    float f24;
    float f28;
    unsigned int color;
    int f30;
};
extern Style_956ba0 g_956ba0_style;

void FUN_42ca00()
{
    memset(&g_956ba0_style, 0, 0x4c);
    g_956ba0_style.w1c = 16;
    g_956ba0_style.w1e = 16;
    g_956ba0_style.f24 = 1.0f;
    g_956ba0_style.f28 = 1.0f;
    g_956ba0_style.f0 = 0;
    g_956ba0_style.color = 0xffc0c0c0;
    g_956ba0_style.f30 = 4;
}

KEEP_FUNCTION(FUN_42ca00)

float FUN_449380(float x)
{
    return (float)sqrt(x);
}

float FUN_449370(float x)
{
    return (float)cos(x);
}

float FUN_449390(float x)
{
    return (float)fabs(x);
}

float FUN_449360(float x)
{
    return (float)sin(x);
}

int FUN_4872e0();
int FUN_4b5fd0();
extern float g_634b34;

float __fastcall FUN_4493a0(int v)
{
    return (float)v;
}

float FUN_4493e0()
{
    if (!FUN_4872e0() && FUN_4b5fd0() != 3)
        return g_634b34;
    return 1.0f;
}

KEEP_FUNCTION(FUN_4493a0)
KEEP_FUNCTION(FUN_4493e0)

float FUN_449320(float x)
{
    return (float)tan(x);
}

float FUN_449350(float x)
{
    return (float)atan(x);
}

extern int g_6a4e2c[];

// NONMATCHING: the EXE zero-extends with xor + mov (index in ecx).
float FUN_46c570(int i, float scale)
{
    int s = (unsigned short)((unsigned short)g_6a4e2c[i] * 0x5e5 + 0x29);
    g_6a4e2c[i] = s;
    return s * scale * (1.0f / 65536.0f);
}

KEEP_FUNCTION(FUN_46c570)

// Moved out of accessors_x87.cpp (renamed copies stay there to keep its layout).
struct Obj_48cad0
{
    char pad[0x1280];
    float a;
    float b;

    float FUN_48cae0();
};

float Obj_48cad0::FUN_48cae0()
{
    return b + 38.0f;
}

struct Vec3_40f480
{
    float x, y, z;
};

float FUN_40f110(const Vec3_40f480 *v)
{
    return v->x * v->x + v->y * v->y + v->z * v->z;
}

void FUN_40f050(Vec3_40f480 *out, const Vec3_40f480 *v, float s)
{
    out->x = s * v->x;
    out->y = s * v->y;
    out->z = s * v->z;
}

KEEP_METHOD(float, Obj_48cad0, FUN_48cae0, ())
KEEP_FUNCTION(FUN_40f110)
KEEP_FUNCTION(FUN_40f050)

struct Entry_5e0988
{
    float f;
    int pad;
    char c;
    char pad2[3];
};
extern Entry_5e0988 g_5e0988[];

extern Entry_5e0988 g_5e0988[];

float FUN_4f6590(signed char i)
{
    return g_5e0988[i].f;
}
