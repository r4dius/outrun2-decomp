#include "matching.h"
#include <stdlib.h>
extern const float g_62818c;
extern const float g_5a29ec;

struct Rec_4b0110
{
    char pad[0x18];
    int sound;
    char pad2[0x30];
};

extern int g_686254;
extern unsigned int g_8421cc;
extern Rec_4b0110 *g_8421d0;
extern Rec_4b0110 *g_8421d4;
extern int g_686258;
int FUN_44b780();

void FUN_4b0110(int base, int kind)
{
    int index;
    switch (kind)
    {
    case 1:
        index = base + 12;
        break;
    case 2:
        index = base + 21;
        break;
    case 3:
        index = base + 26;
        break;
    default:
        index = base;
        break;
    }
    g_686254 = index;
    if ((unsigned int)index < g_8421cc)
    {
        Rec_4b0110 *r = &g_8421d0[index];
        g_8421d4 = r;
        int sound = r->sound;
        if (sound == -1)
        {
            g_686258 = FUN_44b780() - 10;
            g_8421d4->sound = -1;
        }
        else
        {
            g_686258 = sound;
            r->sound = -1;
        }
    }
    else
        g_8421d4 = 0;
}

KEEP_FUNCTION(FUN_4b0110)

struct Vec3_483e10
{
    float x, y, z;
};

struct Camera_483e10
{
    char pad[0xa4];
    int fa4;
    char pada8[0xd4 - 0xa8];
    Vec3_483e10 target;
    Vec3_483e10 eye;
    Vec3_483e10 up;
    char padf8[0x130 - 0xf8];
    int f130;
};

extern Camera_483e10 *g_79f574;

void FUN_483e10(Vec3_483e10 *eye, Vec3_483e10 *up, int *a, int *b)
{
    Camera_483e10 *c = g_79f574;
    if (eye)
        c->eye = *eye;
    if (up)
        c->up = *up;
    if (a)
        c->f130 = *a;
    if (b)
        c->fa4 = *b;
    c->target = c->eye;
}

KEEP_FUNCTION(FUN_483e10)

extern int g_836350;
extern int g_836354;
extern int g_836358;
extern int g_836378;
extern int g_836380;
extern int g_836384;
extern int g_836388;
extern int g_83638c;
extern int g_836390;
extern int g_836394;
extern char g_836398;
extern char g_67e6ac;
extern int g_67e6b0;
extern int g_8363a0;
extern char g_8363a4;
extern int g_67e6b8;
extern int g_8363a8;
void FUN_4b8de0(int);

void FUN_495b90()
{
    g_836350 = 0;
    g_836354 = 0;
    g_836358 = 1;
    g_836378 = 0;
    g_836380 = 0;
    g_836384 = 0;
    g_836388 = 0;
    g_83638c = 0;
    g_836390 = 0x168;
    g_836394 = 0;
    g_836398 = 0;
    g_67e6ac = 1;
    g_67e6b0 = 0;
    g_8363a0 = 0;
    g_8363a4 = 0;
    g_67e6b8 = -1;
    FUN_4b8de0(0);
    g_8363a8 = 0;
}

KEEP_FUNCTION(FUN_495b90)

struct Key_4a9bd0
{
    int frame;
    float value;
};

struct Anim_4a9bd0
{
    char pad[0x58];
    int track;
    char pad5c[0x74 - 0x5c];
    float time;
    float value;
    int key;
    int f80;
    int f84;
    int f88;
    int f8c;
    char pad90[2];
    short w92;
    char pad94[0xa0 - 0x94];
    char ma0[0xe0 - 0xa0];
    char me0[0x40];
};

Key_4a9bd0 *FUN_4f0650(int);
void FUN_40a060(void *);

void FUN_4a9bd0(Anim_4a9bd0 *a)
{
    a->time = 0.0f;
    a->f80 = 0;
    Key_4a9bd0 *k = FUN_4f0650(a->track);
    if (k)
        a->value = k[a->key].value;
    else
        a->value = 0.0f;
    a->f84 = 1;
    a->f88 = 0;
    a->f8c = 1;
    FUN_40a060(a->ma0);
    a->w92 = 1;
    FUN_40a060(a->me0);
}

KEEP_FUNCTION(FUN_4a9bd0)

struct Packed_46ffc0
{
    short x;
    short y;
    short z : 15;
    unsigned short flag : 1;
};

struct Out_46ffc0
{
    float x, y, z, w;
    int f10;
};



// NONMATCHING: the EXE keeps both scale globals in xmm0/xmm1 (0.93 with them in globals_unaliased.txt)
void FUN_46ffc0(Packed_46ffc0 *p, Out_46ffc0 *out)
{
    out->x = p->x * g_62818c * g_5a29ec;
    out->y = p->z * g_62818c * g_5a29ec;
    out->z = p->y * g_62818c * g_5a29ec;
    out->f10 = 0;
    out->w = p->flag ? (-3.691162f) : 1.3840332f;
}

KEEP_FUNCTION(FUN_46ffc0)

struct Vec3_4acd50
{
    float x, y, z;
};

struct Mat_4acd50
{
    float m[12];
    Vec3_4acd50 t;
    float w;
};

struct Obj_4acd50
{
    Mat_4acd50 world;
    Vec3_4acd50 pos;
    char pad4c[8];
    unsigned char flags;
    char pad55[0x64 - 0x55];
    int kind;
    char pad68[0x90 - 0x68];
    Mat_4acd50 next_world;
    char padd0[0x3f0 - 0xd0];
    int count;
    int pad3f4;
    int f3f8;
};

int FUN_4a9410(Obj_4acd50 *);
void FUN_4acbc0();
void FUN_440b90(void (*)());
void FUN_4abce0(Obj_4acd50 *);

void FUN_4acd50(Obj_4acd50 *o)
{
    if ((o->flags & 1) || o->kind == 0x1ee0001 || o->kind == 0x1ee000d)
    {
        if (FUN_4a9410(o))
        {
            o->f3f8 = 1;
            FUN_440b90(FUN_4acbc0);
            FUN_4abce0(o);
            o->pos = o->next_world.t;
            o->world = o->next_world;
            o->count++;
        }
    }
}

KEEP_FUNCTION(FUN_4acd50)

extern int g_8421c8;
extern int g_8421d4_n;
extern int g_8421a0;
extern int g_8421a4;
extern int g_8421b0_n;
extern int g_8421b4;
extern int g_8421d8;
extern char g_8421c4;
extern int g_8421c0;
extern int g_8421a8;
extern int g_8421b8;
extern int g_68625c;
extern int g_686260;
extern int g_686264;
extern int g_686268;
extern int g_68626c;
extern int g_686270;
extern unsigned int g_8421cc_n;
extern int g_8421d0_n;
void FUN_43f940(int);

// NONMATCHING: 3052 builds the constant 1 in eax; the EXE uses ecx.
void FUN_4b0040()
{
    g_8421c8 = 0;
    g_8421cc_n = 0;
    g_8421d0_n = 0;
    g_8421d4_n = 0;
    g_8421a0 = 0;
    g_8421a4 = 0;
    g_8421b0_n = 0;
    g_8421b4 = 0;
    g_8421d8 = 0;
    g_8421c4 = 0;
    g_8421c0 = 1;
    g_686254 = -1;
    g_8421a8 = 1;
    g_8421b8 = 1;
    g_68625c = 7;
    g_686260 = 7;
    g_686264 = 7;
    g_686268 = 7;
    g_68626c = 7;
    g_686270 = 7;
    FUN_43f940(9);
}

KEEP_FUNCTION(FUN_4b0040)

struct Car_49a370
{
    char pad[4];
    unsigned int flags;
};

struct Game_49a370
{
    void FUN_443ea0();
};

extern Car_49a370 *g_799d18;
extern char g_836ce1;
Game_49a370 *FUN_4035f0_m2b();
void FUN_427630();
void FUN_43f900(int);
void FUN_440a10(int, int);
void FUN_45aef0();

void FUN_49a370()
{
    Car_49a370 *c = g_799d18;
    FUN_4035f0_m2b()->FUN_443ea0();
    FUN_427630();
    FUN_43f900(0x294);
    FUN_440a10(8, 0x18);
    FUN_440a10(0x186, 1);
    FUN_440a10(0x187, 1);
    FUN_440a10(0x20, 0xfa);
    FUN_440a10(0x11a, 0x1a);
    if ((c->flags & 0x80000000) == 0x80000000)
        FUN_440a10(0x16a, 0x15);
    FUN_45aef0();
}

KEEP_FUNCTION(FUN_49a370)

void FUN_49a2e0()
{
    Car_49a370 *c = g_799d18;
    FUN_4035f0_m2b()->FUN_443ea0();
    FUN_427630();
    FUN_43f900(0x294);
    FUN_440a10(8, 0x18);
    FUN_440a10(0x186, 1);
    FUN_440a10(0x187, 1);
    FUN_440a10(0x20, 0xfa);
    FUN_440a10(0x11a, 0x1a);
    if ((c->flags & 0x80000000) == 0x80000000)
        FUN_440a10(0x16a, 0x15);
    FUN_45aef0();
    g_836ce1 = 0;
}

KEEP_FUNCTION(FUN_49a2e0)

struct Slot_80fb20
{
    int f0;
    int f4;
    int f8;
    int fc;
    char key;
    char b11;
    char b12;
    char b13;
    int f14;
    int f18;
};

extern int g_80fb04;
extern Slot_80fb20 *g_80fb20;
extern char g_80fb24;

// NONMATCHING: register allocation of the key and slot pointer differs.
int FUN_4765f0(unsigned char key, char b, char c, char d, int f0, int f4, int f14, int f18, int f8)
{
    int i;
    int n = g_80fb04 + 1;
    Slot_80fb20 *slots = g_80fb20;
    for (i = 0; i < n; i++)
    {
        char k = slots[i].key;
        if (k == key)
            break;
        if (k == -1)
        {
            Slot_80fb20 *s = &slots[i];
            s->key = key;
            s->f0 = f0;
            s->f4 = f4;
            s->b11 = b;
            s->b12 = c;
            s->b13 = d;
            s->f8 = f8;
            s->f14 = f14;
            s->f18 = f18;
            break;
        }
    }
    return i;
}

KEEP_FUNCTION(FUN_4765f0)

int FUN_495b20();
int __cdecl FUN_4765d0(const void *, const void *);
int __cdecl FUN_4765a0(const void *, const void *);

void FUN_476680()
{
    int i;
    for (i = 0; i < g_80fb04 + 1; i++)
    {
        if (g_80fb20[i].key == -1)
            break;
    }
    if (i > 1 && !g_80fb24)
    {
        int mode = FUN_495b20();
        if (mode >= 2 && mode <= 3)
            qsort(g_80fb20, i, sizeof(Slot_80fb20), FUN_4765d0);
        else
            qsort(g_80fb20, i, sizeof(Slot_80fb20), FUN_4765a0);
        if (!g_80fb24 && i >= g_80fb04 + 1)
            g_80fb24 = 1;
    }
}

KEEP_FUNCTION(FUN_476680)

struct Map_5b3cb8
{
    int id;
    int value;
};

extern int g_780258;
extern Map_5b3cb8 g_5b3cb8[];
int FUN_499ba0(int);
int FUN_414040();
void FUN_406680(int, int);
char FUN_4962a0();

void FUN_477ed0()
{
    int mode = g_780258;
    for (int i = 0; i < 0x2c; i++)
    {
        if (FUN_499ba0(i))
        {
            int j;
            for (j = 0;; j++)
            {
                if (g_5b3cb8[j].id >= 0 && g_5b3cb8[j].id == (char)i)
                    break;
            }
            int v = g_5b3cb8[j].value;
            FUN_406680(v, FUN_414040());
        }
    }
    if (mode && !FUN_4962a0() && mode != 7 && mode != 8 && mode != 9)
        FUN_406680(0xe0014, FUN_414040());
}

KEEP_FUNCTION(FUN_477ed0)

extern int g_83daf4;
extern char g_83daf8;
extern char g_83daea;
extern char g_83db00;
extern char g_83db09;
extern char g_83daeb;
extern char g_83dae9;
extern char g_83db08;
extern char g_83db01;
extern char g_83dae8;
extern char g_83daec;
extern int g_83daf0;
extern int g_83db04;
extern int g_7d2d90;
extern int g_7d2d84;
extern int g_7d2d88;
extern int g_7d2d8c;
void FUN_4b6f60();
void FUN_4b6f80();

void FUN_49e4f0()
{
    g_83daf4 = 1;
    g_83daf8 = 0;
    g_83daea = 0;
    g_83db00 = 0;
    g_83db09 = 0;
    g_83daeb = 0;
    g_83dae9 = 0;
    g_83db08 = 0;
    g_83db01 = 1;
    g_83dae8 = 1;
    g_83daec = 0;
    g_83daf0 = 0;
    g_83db04 = 2;
    FUN_4b6f60();
    FUN_4b6f80();
    g_7d2d90 = 0;
    g_7d2d84 = 0;
    g_7d2d88 = 0;
    g_7d2d8c = 1;
}

KEEP_FUNCTION(FUN_49e4f0)

struct Pair_800af8
{
    int a;
    int b;
    char pad[0x30];
};

struct Car_46ee60
{
    char pad[0xc5c];
    unsigned int flags;
};

struct Entry_46ee60
{
    Car_46ee60 *car;
    char pad[0x38];
};

extern Pair_800af8 g_800af8[];
extern unsigned char g_79fb48[];
extern Entry_46ee60 g_799b38_e46ee60[];

void FUN_46ee60(unsigned char index)
{
    if (index < 10)
    {
        Pair_800af8 *p = &g_800af8[index];
        if ((g_79fb48[p->a] & 3) == 2)
        {
            Car_46ee60 *c = g_799b38_e46ee60[p->a].car;
            c->flags = (c->flags & ~0x8000) | 0x10000;
        }
        p->a = 0x19a;
        if ((g_79fb48[p->b] & 3) == 2)
        {
            Car_46ee60 *c = g_799b38_e46ee60[p->b].car;
            c->flags = (c->flags & ~0x8000) | 0x10000;
        }
        p->b = 0x19a;
    }
}

KEEP_FUNCTION(FUN_46ee60)

extern int g_67f63c;
extern int g_836d28;
char FUN_4957f0();
int FUN_496510();
char FUN_495b80();
int FUN_428320(int, int, int);

// NONMATCHING: 3052 does not merge the two FUN_428320 calls of the first branch.
void FUN_49b7e0()
{
    FUN_43f900(1);
    if (FUN_4957f0())
    {
        int m = FUN_496510();
        if ((FUN_495b20() == 1 || FUN_495b80()) && m >= 4 && m != 7)
            g_67f63c = FUN_428320(0x2b0067, 1, 5);
        else
            g_67f63c = FUN_428320(0x2b0066, 1, 5);
        g_836d28 = 0;
    }
    else
    {
        g_67f63c = FUN_428320(0x2b004a, 1, 5);
        g_836d28 = 0;
    }
}

KEEP_FUNCTION(FUN_49b7e0)

extern char g_842828;
extern signed char g_842874;
extern char g_84286c;
extern char g_842850;
int FUN_4536f0(int);

void FUN_4b6fa0()
{
    int left = FUN_4536f0(0x40);
    int right = FUN_4536f0(0x80);
    if (left | right)
    {
        if (!g_842828)
        {
            g_842828 = 1;
            return;
        }
        if (left && --g_842874 < 0)
        {
            g_842874 = 14;
            g_84286c = !g_84286c;
        }
        if (right && ++g_842874 > 14)
        {
            g_842874 = 0;
            g_84286c = !g_84286c;
        }
        g_842850 = 1;
    }
}

KEEP_FUNCTION(FUN_4b6fa0)

struct Info_4960a0
{
    char pad[0x134c];
    float grip;
};

struct Car_4960a0
{
    char pad[0x1c4];
    float speed;
    char pad2[0x2b4 - 0x1c8];
    Info_4960a0 *info;
};

struct Mode_4960a0
{
    char pad[0x20];
    int kind;
};

extern Mode_4960a0 *g_83637c;


// NONMATCHING: car and mode pointers take swapped registers (eax/ecx).
bool FUN_4960a0(Car_4960a0 *c)
{
    float v = c->speed * 216.72f;
    if (g_83637c && g_83637c->kind == 3)
    {
        if (v > (c->info->grip - 2.3f) * (-131.38678f) + 318.0f)
            return true;
    }
    else if (v > ((c->info->grip - 2.3f) * (-131.38678f) + 318.0f) * 0.95f)
        return true;
    return false;
}


struct Car_4ad1f0
{
    int id;
    unsigned int flags;
    char pad8[8];
    char b10;
    char b11;
    char b12;
    char pad13[0xc5c - 0x13];
    unsigned int flags2;
};

struct Spawn_841ff8
{
    int id;
    int pad;
    char b8;
    char pad9[3];
    char bc;
    char bd;
    char pade[2];
};

extern char g_841ff1;
extern char g_841ff0;
extern Spawn_841ff8 g_841ff8[];
void FUN_4874f0(Car_4ad1f0 *, int);
void FUN_46f350(Car_4ad1f0 *);
void FUN_440bd0(int, int);
void FUN_440ba0(int);

void FUN_4ad1f0(Car_4ad1f0 *c)
{
    FUN_4874f0(c, 1);
    FUN_46f350(c);
    char k = g_841ff1;
    c->flags = (c->flags & ~0x23) | 0xc0;
    c->flags2 |= 0x2000;
    c->id = g_841ff8[k].id;
    c->b10 = g_841ff8[g_841ff0].bc;
    c->b11 = g_841ff8[k].b8;
    g_841ff1 = k + 1;
    c->b12 = g_841ff8[k].bd;
    FUN_440bd0(c->id, 0x100);
    FUN_440ba0(0);
}

KEEP_FUNCTION(FUN_4ad1f0)
