// Game functions from 0x482f20 upwards (twenty-fifth batch).
#include "matching.h"

struct Anim_48cb00
{
    char pad0[0x1280];
    float f1280;
    float f1284;
    float f1288;
    float f128c;
    float f1290;
    float f1294;
    float f1298;
    float f129c;
    float f12a0;
    char f12a4;

    void FUN_48cb00(float, float, float);
};

// NONMATCHING: SSE register numbering (EXE: zero in xmm0, t in xmm4)
void Anim_48cb00::FUN_48cb00(float x, float y, float t)
{
    f12a4 = 1;
    f12a0 = 0.0f;
    f1294 = 0.0f;
    f1290 = y;
    f128c = x;
    if (t == 0.0f)
    {
        f1280 = x;
        f1284 = y;
        f1288 = 0.0f;
        f1298 = 0.0f;
        f129c = 0.0f;
    }
    else
    {
        float k = 1.0f / t;
        f1298 = (x - f1280) * k;
        f129c = (y - f1284) * k;
    }
}
KEEP_METHOD(void, Anim_48cb00, FUN_48cb00, (float, float, float))

struct Lbl_4eda60
{
    void FUN_4eda60();
};
extern float g_696ff0;
extern float g_696ff4;

struct Scr_4def10
{
    char pad0[0x38];
    Lbl_4eda60 lbl;
    char pad39[0x500 - 0x39];
    Anim_48cb00 anim;
    char pad[0x17b0 - 0x500 - sizeof(Anim_48cb00)];
    char f17b0;

    void FUN_4def10();
};

void Scr_4def10::FUN_4def10()
{
    lbl.FUN_4eda60();
    anim.FUN_48cb00(g_696ff0, g_696ff4, 0.15f);
    f17b0 = 1;
}
KEEP_METHOD(void, Scr_4def10, FUN_4def10, ())

extern float g_699308;
extern float g_699320;
extern float g_699324;
extern float g_699328;
extern float g_69931c;
extern char g_6255d5[];
int FUN_465eb0(int);

struct Win_4e3de0
{
    virtual void v0();
    virtual void v1();

    void FUN_48d0c0(int, const char *, int, float, float, float, float, int, int);
};

struct Scr_4e3760
{
    char pad0[0x3194];
    Win_4e3de0 win;
    char pad[0x4444 - 0x3194 - sizeof(Win_4e3de0)];
    Lbl_4eda60 lbl;
    char pad4445[0x4480 - 0x4445];
    char f4480;
    char f4481;
    char f4482;

    void FUN_4e3610();
    void FUN_4e3760();
    void FUN_4e3de0();
};

void Scr_4e3760::FUN_4e3760()
{
    lbl.FUN_4eda60();
    ((Anim_48cb00 *)&win)->FUN_48cb00(g_699308, g_699320, 0.15f);
    f4480 = 1;
}
KEEP_METHOD(void, Scr_4e3760, FUN_4e3760, ())

void Scr_4e3760::FUN_4e3de0()
{
    f4482 = 1;
    f4480 = 0;
    f4481 = 0;
    win.v1();
    win.FUN_48d0c0(FUN_465eb0(0x3a1), g_6255d5, 0, g_699308, g_699320, g_699324, g_699328, 0xb, 0);
    ((Anim_48cb00 *)&win)->FUN_48cb00(g_69931c, g_699320, 0.15f);
    FUN_4e3610();
}
KEEP_METHOD(void, Scr_4e3760, FUN_4e3de0, ())

struct Fx_4e5db0
{
    char pad0[0xa0];

    void FUN_465250();
};
extern float g_69af88;
extern float g_69af90;

struct Scr_4e5db0
{
    char pad0[4];
    int f4;
    char pad8[0x34 - 8];
    Anim_48cb00 anim;
    char pad[0x12e4 - 0x34 - sizeof(Anim_48cb00)];
    char f12e4;
    char pad12e5[3];
    int f12e8;
    Fx_4e5db0 a[8];
    Fx_4e5db0 b[8];

    void FUN_4e5db0(int);
};

void Scr_4e5db0::FUN_4e5db0(int v)
{
    int i;
    for (i = 0; i < 8; i++)
    {
        a[i].FUN_465250();
        b[i].FUN_465250();
    }
    anim.FUN_48cb00(g_69af88, g_69af90, 0.15f);
    f12e4 = 1;
    f4 = v;
    f12e8 = 4;
}
KEEP_METHOD(void, Scr_4e5db0, FUN_4e5db0, (int))

struct Out_4953f0
{
    float a;
    float b;
    float c;
};

struct Box_4953f0
{
    char data[0x60];
};
struct Vec3_b24;
void FUN_4951d0(Vec3_b24 *out, Vec3_b24 *q, Vec3_b24 *b, Vec3_b24 *a, Vec3_b24 *c, Vec3_b24 *d);
void FUN_495340(Box_4953f0 *, int, int);
void FUN_494ee0(Out_4953f0 *, int, int, int, int, Box_4953f0 *);

float FUN_4953f0(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9)
{
    Out_4953f0 out;
    Box_4953f0 box;
    if (a6 && a7)
        FUN_4951d0((Vec3_b24 *)&box, (Vec3_b24 *)a4, (Vec3_b24 *)a6, (Vec3_b24 *)a7, (Vec3_b24 *)a8, (Vec3_b24 *)a9);
    else
        FUN_495340(&box, a4, a5);
    FUN_494ee0(&out, a1, a2, a3, a4, &box);
    return out.b;
}
KEEP_FUNCTION(FUN_4953f0)

struct Obj_4879d0
{
    int f0;
    unsigned int f4;
};
void FUN_487880(Obj_4879d0 *);
void FUN_409f30();
void FUN_409e00(int);
void FUN_402170();
void FUN_40a010();

void FUN_4879d0(Obj_4879d0 *o)
{
    FUN_487880(o);
    if (o->f4 & 0x8000)
    {
        FUN_409f30();
        FUN_409e00(6);
        FUN_402170();
        FUN_40a010();
    }
}
KEEP_FUNCTION(FUN_4879d0)

struct Seg_82f5f0
{
    char pad0[0xa4];

    void FUN_4f2260();
};
extern Seg_82f5f0 g_82f5f0_segs[];
void FUN_514e80(Obj_4879d0 *);
void FUN_4021a0();

void FUN_487a00(Obj_4879d0 *o)
{
    g_82f5f0_segs[o->f0].FUN_4f2260();
    FUN_514e80(o);
    FUN_4021a0();
}
KEEP_FUNCTION(FUN_487a00)
