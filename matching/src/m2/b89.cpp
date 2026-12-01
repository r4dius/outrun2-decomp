#include "matching.h"
#include <string.h>

struct Car_450e10
{
    char pad0[0x5c];
    int f5c;
    char pad60[0x64 - 0x60];
    short line;
    char pad66[0x68 - 0x66];
    int key;
    char pad6c[0x25c - 0x6c];
    unsigned char b25c;
    char pad25d;
    short w25e;
    short w260;
};

struct Range_5a4590
{
    unsigned short lo;
    unsigned short hi;
};

struct Range_5a4518
{
    unsigned short hi;
    unsigned short lo;
};

extern int g_7d3934;
extern int g_7d3994;
extern int g_7d3998;
extern char g_7d399c;
extern char g_7d399d;
extern Range_5a4590 g_5a4590[];
extern Range_5a4518 g_5a4518[];
extern int g_7d3944;
extern int g_7d3874;
extern int g_7d3650[][4];
extern int g_7d3748[][4];
extern int g_7d3948;
extern int g_7d3930;
extern int g_7d39dc;
extern int g_7d3954[];
extern int g_7d393c;
extern int g_7d387c;
extern int g_7d39f4;
bool FUN_48b310();
bool FUN_48b350();
int FUN_48b330();
void FUN_48b3d0();
void FUN_465f20();
int FUN_44dc50(int);
int FUN_44c940(int);
short FUN_43d470(int i);
struct Car_4506b0;
float FUN_4506b0(Car_4506b0 *car);
void FUN_449b30(unsigned short *h, unsigned short *m, unsigned short *s, unsigned short *ms, unsigned int frames, float frac);
int FUN_449c10(unsigned short h, unsigned short m, unsigned short s, unsigned short ms);
bool FUN_44b7b0(int);

// NONMATCHING: the EXE keeps a pointer to the split slot in eax for the subtraction loops and has a 4-byte larger frame (0.78)
void FUN_450e10(Car_450e10 *car)
{
    g_7d3994 = 0;
    g_7d3998 = 0;
    if (g_7d3934 > 0)
    {
        if (--g_7d3934 == 0 && FUN_48b310() && FUN_48b350())
            FUN_465f20();
    }
    g_7d399c = g_7d399d;
    if (car->f5c)
        g_7d399d = 3;
    else
    {
        int k = FUN_44dc50(car->key);
        unsigned short lo;
        unsigned short hi;
        switch (k)
        {
        case 0x3c:
        case 0x3e:
            lo = 0xd7;
            hi = 0x1d4;
            break;
        case 0x3d:
        case 0x3f:
            lo = 0xb6;
            hi = 0x17a;
            break;
        case 0x41:
        {
            short v = FUN_43d470(0);
            lo = v - 0x17a;
            hi = v - 0xb6;
            break;
        }
        case 0x40:
        {
            short v = FUN_43d470(0);
            lo = v - 0x1d4;
            hi = v - 0xd7;
            break;
        }
        default:
            if (k >= 0x1e)
            {
                short v = FUN_43d470(0);
                lo = v - g_5a4518[k].lo;
                hi = v - g_5a4518[k].hi;
            }
            else
            {
                lo = g_5a4590[k].lo;
                hi = g_5a4590[k].hi;
            }
            break;
        }
        if (car->line < lo)
            g_7d399d = 0;
        else
            g_7d399d = (car->line >= hi) + 1;
    }
    int idx;
    int m;
    if (FUN_48b310() && FUN_48b350())
    {
        idx = 0;
        m = g_7d399d - 1;
        if (m < 0)
        {
            if (!FUN_48b330())
                return;
            m = 3;
        }
    }
    else
    {
        idx = FUN_44c940(car->key);
        m = g_7d399d - 1;
        if (m < 0)
        {
            if (--idx < 0)
                return;
            m = 3;
        }
    }
    g_7d3944 = idx;
    g_7d3874 = m;
    if (g_7d3650[idx][m] != -1)
        return;
    int t;
    if (FUN_48b310() && FUN_48b350())
    {
        if (m == 3)
            t = g_7d3948;
        else
            t = g_7d3930;
    }
    else
        t = g_7d39dc;
    float frac = FUN_4506b0((Car_4506b0 *)car);
    unsigned short h;
    unsigned short mi;
    unsigned short s;
    unsigned short ms;
    FUN_449b30(&h, &mi, &s, &ms, t, frac);
    int lap = FUN_449c10(h, mi, s, ms);
    g_7d3650[idx][m] = lap;
    g_7d3934 = 300;
    g_7d3998 = 1;
    FUN_449b30(&h, &mi, &s, &ms, g_7d3930, frac);
    g_7d3748[idx][m] = FUN_449c10(h, mi, s, ms);
    if (FUN_44b7b0(0) && m == 2)
    {
        int *p = &g_7d3954[idx];
        *p = lap;
        for (int i = 0; i < idx; i++)
            *p -= g_7d3954[i];
        g_7d393c = lap;
        g_7d387c = *p;
        g_7d3994 = 1;
        g_7d39f4 = 1;
        return;
    }
    if (m == 3)
    {
        int *p = &g_7d3954[idx];
        *p = lap;
        for (int i = 0; i < idx; i++)
            *p -= g_7d3954[i];
        g_7d387c = *p;
        g_7d3994 = 1;
        if (FUN_48b310())
            FUN_48b3d0();
    }
    g_7d393c = lap;
}

struct Obj_4515b0
{
    char pad0[4];
    unsigned char f4;
};

struct Slot_4515b0
{
    Obj_4515b0 *obj;
    char pad4[0x3c - 4];
};

struct Inner_4515b0
{
    char pad0[0x5c];
    short w5c;
};

struct Race_4515b0
{
    char pad0[0x14];
    Inner_4515b0 *inner;
};

struct Car_451220;
struct Car_44ff20;
struct Car_450cc0;
struct Ctx_4512c0;
extern unsigned int g_7d39f0;
extern unsigned int g_7d38e8;
extern Car_450e10 *g_799d18_c4515b0;
extern int g_80fb14;
extern int g_680ad4;
extern unsigned char g_79fb48[];
extern Slot_4515b0 g_799b38_s4515b0[];
extern int g_7d3884;
extern Race_4515b0 *g_7d3188_r4515b0;
extern int g_780258;
extern int g_7c24c0;
extern int g_7d394c;
void FUN_44fe80();
struct Car_4513c0;
void FUN_4513c0(Car_4513c0 *car);
bool FUN_44ff20(Car_44ff20 *car);
void FUN_451220(Car_451220 *car);
void FUN_4512c0(Ctx_4512c0 *c);
void FUN_476760(Obj_4515b0 *o);
void FUN_450cc0(Car_450cc0 *car);
void FUN_450ac0();
short FUN_49b2d0();
void FUN_450170();
void FUN_47ec00();
void FUN_4f0e40();
void FUN_4f2df0();
void FUN_49a650(...);
void FUN_467e00();
char FUN_43f860();
int FUN_44c2c0();
int FUN_44dc70(int, int, int);
void FUN_48b340();

// NONMATCHING: the EXE loads 8 into ebp before the loop guard and compares count + ebp with ebp (0.98)
void FUN_4515b0()
{
    g_7d39f0 &= ~0xa;
    FUN_44fe80();
    Car_450e10 *car = g_799d18_c4515b0;
    FUN_4513c0((Car_4513c0 *)car);
    bool started = FUN_44ff20((Car_44ff20 *)car);
    FUN_451220((Car_451220 *)car);
    if (g_80fb14)
    {
        for (int i = 8; i < g_680ad4 + 8; i++)
        {
            if ((g_79fb48[i] & 3) != 2)
                continue;
            Obj_4515b0 *o = g_799b38_s4515b0[i].obj;
            if (!(o->f4 & 1))
                FUN_4512c0((Ctx_4512c0 *)o);
            FUN_476760(o);
        }
    }
    FUN_450cc0((Car_450cc0 *)car);
    FUN_450ac0();
    if (FUN_49b2d0() < 1)
        g_7d3884++;
    FUN_450170();
    unsigned int f = g_7d38e8;
    if ((f & 1) && !(f & 2) && (car->b25c & 0x80))
    {
        g_7d39f0 |= 0x20;
        f = (f & ~1) | 2;
        g_7d38e8 = f;
    }
    if ((f & 4) && !(f & 8) && car->f5c != 1 && car->line > g_7d3188_r4515b0->inner->w5c + 1)
    {
        g_7d39f0 |= 0x40;
        f = (f & ~4) | 8;
    }
    if ((f & 0x10) && (f & 1) && !(f & 2))
    {
        g_7d39f0 |= 0x20;
        f = (f & ~1) | 2;
    }
    if ((f & 0x20) && (f & 4) && !(f & 8))
    {
        g_7d39f0 |= 0x40;
        f = (f & ~4) | 8;
    }
    g_7d38e8 = f & ~0x30;
    FUN_47ec00();
    FUN_4f0e40();
    FUN_4f2df0();
    FUN_49a650();
    FUN_450e10(car);
    if (!started || !FUN_48b310() || !FUN_48b350())
        return;
    FUN_467e00();
    car->w260 = car->line;
    car->w25e = 0;
    int mode = g_780258;
    memset(g_7d3650, 0xff, 0x3c * 4);
    int sel;
    if (FUN_43f860())
        sel = 0;
    else if (mode == 4)
        sel = 2;
    else
        sel = g_7c24c0;
    g_7d394c = FUN_44dc70(mode, FUN_44c2c0(), sel);
    if (FUN_48b330())
        FUN_48b340();
}

KEEP_FUNCTION(FUN_4515b0)
