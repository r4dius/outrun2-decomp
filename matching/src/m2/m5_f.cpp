// Game functions from 0x482f20 upwards (sixth batch).
#include "matching.h"

struct Game_m5c
{
    char pad0[0x218];
    int f218;
};
Game_m5c *FUN_4035f0_m5c();
void FUN_4249f0(int);

struct Part_48d420
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
};

struct Scr_48d420
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    char pad4[0x30];
    char f34;
    char pad35[0xb];
    char f40;
    char f41;
    char f42;
    char pad43;
    char f44;
    char pad45[3];
    Part_48d420 f48;
    char pad4c[0x4d4 - 0x4c];
    Part_48d420 f4d4;
    char pad4d8[0x12a5 - 0x4d8];
    char f12a5;

    void FUN_48cc00();
    int FUN_48d420();
};

int Scr_48d420::FUN_48d420()
{
    if (!f34)
        return 0;
    FUN_48cc00();
    int r = 0xc;
    if (!f40)
    {
        FUN_4035f0_m5c();
        if (FUN_4035f0_m5c()->f218 == 2 && f42 != 1 && f41 != 1 && !f12a5)
            r = v5(1);
        else
            r = v5(-1);
    }
    f40 = 0;
    switch (r)
    {
    case 1:
        if (f41)
        {
            f44 = 0;
            FUN_4249f0(0);
            return 2;
        }
        break;
    case 0:
        if (f42)
        {
            f44 = 1;
            FUN_4249f0(0x40);
            return 1;
        }
        break;
    }
    f48.v2();
    f4d4.v2();
    return 0;
}
KEEP_METHOD(int, Scr_48d420, FUN_48d420, ())

extern int g_780258;
extern int g_844774;
extern short g_8447f4;
extern char g_84490c;
extern short g_8447a4;
void FUN_428460(int, int, int, int, int);
char FUN_43f9c0();
short FUN_43fa00();
unsigned char FUN_456d60();
char FUN_45a2b0(int);
unsigned char FUN_455b00(int);

// NONMATCHING: register choice: the EXE keeps the mode in ecx and the counters in eax
void FUN_4b9630()
{
    int v = g_780258;
    if (v == 2 && g_844774 == 1)
        return;
    if (g_8447f4 > 0)
    {
        if (g_8447f4 == 0xb4)
            FUN_428460(0x2c00b2, 6, 3, 0, 0xf0);
        if (!FUN_43f9c0())
            g_8447f4 -= FUN_43fa00();
        return;
    }
    if (!g_84490c)
        return;
    g_84490c = 0;
    g_8447f4 = 0xb4;
    if (v == 3 || v == 4)
    {
        unsigned short i;
        for (i = 0; i < FUN_456d60(); i++)
        {
            if (!FUN_45a2b0(i))
                break;
        }
        g_8447a4 = FUN_455b00(i);
    }
}
KEEP_FUNCTION(FUN_4b9630)

struct Row_837fe0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();

    char pad4[0x48c - 4];

    void FUN_48ef30(unsigned int);
    void FUN_48e530(float, float);
};
extern Row_837fe0 g_837fe0_rows[][10];
extern char g_67f628;
extern int g_836cf4;
extern int g_836d00;
extern int g_836cf0;
extern int g_8367b4[];
extern int g_836cf8[];
void FUN_4289b0(int, int, int, int);

void FUN_49a060()
{
    if (!g_67f628)
        return;
    FUN_4289b0(0x2c00e3, 0xc, 0, g_836cf4);
    if (g_836d00 != 1)
        return;
    int idx = g_836cf0;
    Row_837fe0 *r = g_837fe0_rows[idx];
    if (!r)
        return;
    float y = 150.0f;
    int n = g_8367b4[idx];
    int sel = g_836cf8[idx];
    int i;
    for (i = 0; i < n; i++, r++)
    {
        if (i == sel)
            r->FUN_48ef30(0xffffffff);
        else
            r->FUN_48ef30(0xff808080);
        r->FUN_48e530(150.0f, y);
        r->v3();
        y += 40.0f;
    }
}
KEEP_FUNCTION(FUN_49a060)

struct Obj_4aa070
{
    char pad0[0x40];
    char f40[0x18];
    int f58;
    char pad5c[0x14];
    float f70;
    char pad74[4];
    char f78[0xc];
    float f84;
    float f88;
    float f8c;
    float f90;
    float f94;
};
int FUN_44bea0();
int FUN_44bec0();
float FUN_4493e0();
void FUN_409f90(int);
float FUN_44c670();
void FUN_40a360(float, float, float);
void FUN_40a2d0(void *);
void FUN_40a440(float);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a250(void *);
void FUN_40a0d0(void *);
void FUN_40a010();

void FUN_4aa070(Obj_4aa070 *o)
{
    int h;
    if (!o->f58)
        h = FUN_44bea0();
    else
        h = FUN_44bec0();
    o->f70 += o->f90;
    float t = FUN_4493e0() * (o->f70 - o->f94) + o->f94;
    o->f94 = o->f70;
    FUN_409f90(h);
    FUN_40a360(1.0f, FUN_44c670(), 1.0f);
    FUN_40a2d0(o->f78);
    FUN_40a440(o->f8c);
    FUN_40a410(o->f88);
    FUN_40a3e0(o->f84);
    FUN_40a440(t);
    FUN_40a250(o->f40);
    FUN_40a0d0(o);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_4aa070)

struct Ent_65f0c0
{
    int f0;
    char pad4[0x3c];
};
extern Ent_65f0c0 g_65f0c0_ents[5];
extern int g_65f0c0_n;
extern int g_65f0d4;
extern int g_672e00;
extern char g_672df8;
int FUN_465eb0(int);
void FUN_48ee80(void *, int, int);

struct List_51e140
{
    void FUN_51e140(int, int, int, int, int, int, int, int, int, int, int, int);
    void FUN_51f280(int, int, int);
};

struct Menu_4d9360
{
    char pad0[0x33c];
    List_51e140 list;
    char pad33d[0x26459 - 0x33d];
    char f26459;
    char pad2645a[0x264fc - 0x2645a];
    char f264fc[4];
    char pad26500[0x271e0 - 0x26500];
    int f271e0;

    void FUN_4d9360();
};

void Menu_4d9360::FUN_4d9360()
{
    int i;
    for (i = 0; i < 5; i++)
    {
        if (f26459 == 5)
            g_65f0c0_ents[i].f0 = f271e0 + i + 1;
        list.FUN_51e140(0, f271e0 + i, 0, 0, 0, 0, 1, i, 0, 1, 0, -1);
    }
    list.FUN_51f280(0, 0, 1);
    int text = FUN_465eb0(0x343);
    FUN_48ee80(f264fc, text, g_672e00);
    if (g_672df8)
    {
        g_672df8 = 0;
        if (g_65f0d4 != -1)
            f271e0 = g_65f0c0_n - 1;
        else
            f271e0 = 0;
    }
}
KEEP_METHOD(void, Menu_4d9360, FUN_4d9360, ())
