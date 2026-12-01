// Small helpers from 0x48d950 upwards.
#include "matching.h"
#include <stdio.h>
#include <string.h>

struct Base_48f5d0
{
    virtual ~Base_48f5d0()
    {
    }
};

void *matching_new_48f5d0()
{
    return new Base_48f5d0;
}

struct B_48f910
{
    B_48f910();
    virtual ~B_48f910();

    int f4;
    int f8;
    int fc;
    int f10;
};

struct Task_494220 : B_48f910
{
    int f14;
    char b18;
    char b19;
    char b1a;
    char pad1b[0x24 - 0x1b];
    int f24;

    __declspec(dllexport) Task_494220();
    virtual ~Task_494220();
};

Task_494220::Task_494220()
{
    f14 = 0;
    b1a = 0;
    b18 = 0;
    f24 = 0;
}

int FUN_4999a0(int kind)
{
    if (kind == 7 || kind == 0 || kind == 8)
        return 1;
    return 0;
}

extern int g_83679c;
extern int g_836958[];
extern int g_8369ac;
extern int g_8367f8[];
extern int g_836798;
extern int g_836850[];
extern int g_8369b0;
extern int g_836720[];
void FUN_42deb0(int, int);
void FUN_429920(int, int);
void FUN_448ad0(int, int);
void FUN_4f2020(int, int);

void FUN_49b390(int arg, int id)
{
    g_836958[g_83679c++] = id;
    FUN_42deb0(id, arg);
}

void FUN_49b3c0(int arg, int id)
{
    g_8367f8[g_8369ac++] = id;
    FUN_429920(id, arg);
}

void FUN_49b3f0(int arg, int id)
{
    g_836850[g_836798++] = id;
    FUN_448ad0(id, arg);
}

void FUN_49b420(int arg, int id)
{
    g_836720[g_8369b0++] = id;
    FUN_4f2020(id, arg);
}

struct Opts_490f10
{
    char b0;
    char b1;
    char b2;
    char b3;
    char b4;
    char b5;
    char b6;
    char b7;
    char b8;
    char b9;
    char ba;
    char bb;
    char bc;
    char bd;
    char be;

    __declspec(dllexport) Opts_490f10(int unused);
};

// NONMATCHING: the EXE reloads b3 from memory to compute bd (b3 + 2); 3052 folds it to 6
Opts_490f10::Opts_490f10(int unused)
{
    b0 = 0;
    b1 = 0;
    b8 = 0;
    b4 = 0;
    b5 = 1;
    bc = 1;
    b2 = 0;
    b9 = 0;
    ba = 1;
    b3 = 4;
    b6 = 0;
    bd = b3 + 2;
    b7 = 0;
    bb = 0;
    be = 0;
}

int FUN_4b99d0(int);
void FUN_42ccb0(int);
void FUN_42ca60(int);
void FUN_42cc60(float, float);
void FUN_42cca0(int);
void FUN_4b9200(char *, int, int, int);
extern const char g_5c20f4[];

void FUN_4974e0(int x, int y, int color, int value)
{
    char text[32];
    int n = FUN_4b99d0(value);
    if (n > 9999999)
        n = 9999999;
    FUN_42ccb0(0);
    FUN_42ca60(3);
    FUN_42cc60(1.0f, 1.0f);
    FUN_42cca0(color);
    sprintf(text, g_5c20f4, n);
    FUN_4b9200(text, x, y, 0x14);
}

int FUN_4505a0(int);
void FUN_449ac0(unsigned short *, unsigned short *, unsigned short *, unsigned short *, int);
extern const char g_5c20e4[];

void FUN_497330(int x, int y, int color, int time)
{
    unsigned short h;
    unsigned short m;
    unsigned short s;
    unsigned short ms;
    char text[32];
    FUN_449ac0(&h, &m, &s, &ms, FUN_4505a0(time));
    FUN_42ccb0(0);
    FUN_42ca60(3);
    FUN_42cc60(1.0f, 1.0f);
    FUN_42cca0(color);
    sprintf(text, g_5c20e4, m, s, ms);
    FUN_4b9200(text, x, y, 0x14);
}

int FUN_4e82a0(int course, int arg);
void FUN_4e86e0();
void FUN_4961b0();
extern unsigned int g_7c24fc;
extern unsigned char g_7c27d4;
extern int g_67ee4c;
extern int g_780258;

static __forceinline bool Cleared_499730(int course)
{
    int rank = FUN_4e82a0(course, 0);
    return rank != 7 && rank >= 4;
}

int FUN_499730()
{
    int sel = -1;
    int sum = 0;
    for (int i = 0; i < 7; i++)
    {
        int rank = FUN_4e82a0(i, 0);
        if (rank != 7)
            sum += rank + 1;
    }
    int avg = sum / 7;
    if (avg && avg - 1 == 6)
        sel = 8;
    else if (Cleared_499730(6))
        sel = 6;
    else if (Cleared_499730(5))
        sel = 5;
    else if (Cleared_499730(4))
        sel = 4;
    else if (Cleared_499730(3))
        sel = 3;
    else if (Cleared_499730(2))
        sel = 2;
    else if (Cleared_499730(1))
        sel = 1;
    else if (Cleared_499730(0))
        sel = 0;
    FUN_4e86e0();
    FUN_4961b0();
    unsigned int bit = 1 << sel;
    if (g_7c24fc & bit)
        return -1;
    g_7c24fc |= bit;
    g_7c27d4 |= 2;
    return sel;
}

int FUN_499890()
{
    if (g_780258 == 5 || g_780258 == 6)
    {
        if (g_67ee4c == -1 && (g_67ee4c = FUN_499730()) == -1)
            return 0;
        return 1;
    }
    return 0;
}

struct Glyphs_493c10
{
    int FUN_493c10(bool sel, int mode, int base, int flag, int extra, unsigned char alt);
};

int Glyphs_493c10::FUN_493c10(bool sel, int mode, int base, int flag, int extra, unsigned char alt)
{
    int r = 0;
    int idx;
    if (sel)
    {
        switch (mode)
        {
        case 1:
            idx = 0;
            break;
        case 2:
            idx = 1;
            break;
        case 9:
            idx = 2;
            break;
        case 7:
            idx = 3;
            break;
        case 8:
            idx = 4;
            break;
        }
    }
    else
    {
        switch (mode)
        {
        case 2:
            idx = 6;
            break;
        case 1:
            idx = 5;
            break;
        case 0:
            idx = 7;
            break;
        }
    }
    switch (idx)
    {
    case 0:
        r = 1;
        break;
    case 1:
        r = 0xd;
        break;
    case 2:
        r = 0x17;
        break;
    case 3:
        r = 0x21;
        break;
    case 4:
        r = 0x75;
        break;
    case 5:
        r = 0xc5;
        break;
    case 6:
        r = 0xd1;
        break;
    case 7:
        r = 0xdb;
        break;
    }
    switch (idx)
    {
    case 0:
    case 5:
    case 7:
        r += flag ? base + 6 : base;
        break;
    case 1:
    case 2:
    case 6:
        r += flag ? base + 5 : base;
        break;
    case 3:
        if (extra >= 0)
        {
            if (flag == 1)
                r += 0x2a;
            r += 0xc;
            r += alt ? extra + 0xf : extra;
        }
        else
        {
            if (flag == 1)
                r += 0x2a;
            r += alt ? base + 6 : base;
        }
        break;
    case 4:
        if (extra >= 0)
        {
            if (flag == 1)
                r += 0x28;
            r += 0xa;
            r += alt ? extra + 0xf : extra;
        }
        else
        {
            if (flag == 1)
                r += 0x28;
            r += alt ? base + 6 : base;
        }
        break;
    }
    return r;
}
KEEP_METHOD(int, Glyphs_493c10, FUN_493c10, (bool, int, int, int, int, unsigned char))

struct Vec3_494b90
{
    float x, y, z;
};

float FUN_40f110(const Vec3_494b90 *v);
float FUN_449380(float);

void FUN_494b90(const Vec3_494b90 *a, const Vec3_494b90 *b, const Vec3_494b90 *n, const Vec3_494b90 *m, float k, Vec3_494b90 *o1, Vec3_494b90 *o2)
{
    float dx = a->x - b->x;
    float dz = b->z - a->z;
    float s = (dz * dz + dx * dx) * k * k;
    Vec3_494b90 c1;
    c1.x = 0.0f - n->y * dx;
    c1.y = n->x * dx - n->z * dz;
    c1.z = n->y * dz;
    Vec3_494b90 c2;
    c2.x = 0.0f - dx * m->y;
    c2.y = m->x * dx - m->z * dz;
    c2.z = dz * m->y;
    float l1 = FUN_40f110(&c1);
    float l2 = FUN_40f110(&c2);
    if (l1 > 0.0f)
        l1 = FUN_449380(s / l1);
    if (l2 > 0.0f)
        l2 = FUN_449380(s / l2);
    o1->x = l1 * c1.x;
    o1->y = l1 * c1.y;
    o1->z = l1 * c1.z;
    o2->x = l2 * c2.x;
    o2->y = l2 * c2.y;
    o2->z = l2 * c2.z;
}
KEEP_FUNCTION(FUN_494b90)

struct Vec3_4a0f90
{
    float x, y, z;
};

void FUN_40a020();
void FUN_40eff0(Vec3_4a0f90 *out, const Vec3_4a0f90 *a, const Vec3_4a0f90 *b);
float FUN_40f110(const Vec3_4a0f90 *v);
float FUN_40eeb0(Vec3_4a0f90 *v);
float FUN_449330(float y, float x);
void FUN_40a550(const Vec3_4a0f90 *axis, float angle);
void FUN_40a8a0(Vec3_4a0f90 *out, const Vec3_4a0f90 *v);

// NONMATCHING: stack layout: the EXE has a 0x44 frame with the copies of *to and *from at +0x2c/+0x20 and keeps the zero for the axis reset late (0.55)
void FUN_4a0f90(const Vec3_4a0f90 *from, const Vec3_4a0f90 *to)
{
    float n1;
    float n2;
    Vec3_4a0f90 axis;
    Vec3_4a0f90 h;
    Vec3_4a0f90 b;
    Vec3_4a0f90 a;
    Vec3_4a0f90 d;
    FUN_40a020();
    b = *from;
    a = *to;
    FUN_40eff0(&d, &a, &b);
    if (FUN_40f110(&d) != 0.0f)
    {
        h.x = 0.0f;
        h.y = 0.0f;
        h.z = -1.0f;
        FUN_40eff0(&axis, &h, &a);
        n1 = FUN_40eeb0(&axis);
        if (n1 == 0.0f)
        {
            axis.x = 0.0f;
            axis.y = 1.0f;
            axis.z = 0.0f;
        }
        FUN_40a550(&axis, FUN_449330(n1, -a.z));
        FUN_40a8a0(&b, &b);
        h.x = 0.0f;
        h.y = 1.0f;
        h.z = 0.0f;
        FUN_40eff0(&axis, &h, &b);
        n2 = FUN_40eeb0(&axis);
        if (n2 == 0.0f)
        {
            axis.x = 0.0f;
            axis.y = 1.0f;
            axis.z = 0.0f;
        }
        FUN_40a550(&axis, FUN_449330(n2, b.y));
    }
}

struct Vec3_49f860
{
    float x, y, z;
};

struct Car_49f860
{
    char pad0[0x14];
    Vec3_49f860 pos;
    Vec3_49f860 vel;
    char pad2c[0x5c - 0x2c];
    int f5c;
    char pad60[0x68 - 0x60];
    int f68;
    char pad6c[0x16c - 0x6c];
    Vec3_49f860 v16c;
    char pad178[0xdbc - 0x178];
    float fdbc;
    char padc0[0xdd8 - 0xdc0];
    float fdd8;
    float fddc;
    Vec3_49f860 vde0;
};

extern Car_49f860 *g_799d18_c49f860;
float FUN_40f0e0(const Vec3_49f860 *v);
void FUN_40efa0(Vec3_49f860 *out, const Vec3_49f860 *a, const Vec3_49f860 *b);
void FUN_40ef70(Vec3_49f860 *a, const Vec3_49f860 *b);
float FUN_40efd0(const Vec3_49f860 *a, const Vec3_49f860 *b);
void FUN_40f050(Vec3_49f860 *out, const Vec3_49f860 *v, float s);
void FUN_40ef10(Vec3_49f860 *a, const Vec3_49f860 *b);
void FUN_43eb60(int mask, Vec3_49f860 *p, int a, int b, int *hit);

void FUN_49f860(Car_49f860 *c)
{
    Car_49f860 *player = g_799d18_c49f860;
    int hit;
    Vec3_49f860 p;
    Vec3_49f860 t;
    Vec3_49f860 v;
    v.x = c->vel.x;
    v.y = c->vel.y;
    v.z = c->vel.z;
    float speed = FUN_40f0e0(&v);
    if (speed > 0.0001f)
    {
        FUN_40efa0(&t, &c->v16c, &c->vde0);
        FUN_40efa0(&t, &c->pos, &t);
        FUN_40ef70(&t, &v);
        int k = (int)(FUN_40f0e0(&t) / speed + 0.5f);
        if (FUN_40efd0(&v, &t) < 0.0f)
            k = -k;
        float d = c->fddc - c->fdd8;
        if (-0.02f > d)
            d = -0.02f;
        else if (d > 0.02f)
            d = 0.02f;
        c->fddc = c->fddc - d;
        if (speed > 0.06921373f)
            c->fddc = c->fddc - (float)k;
        c->fddc = -8.0f > c->fddc ? -8.0f : (c->fddc > 8.0f ? 8.0f : c->fddc);
    }
    FUN_40f050(&c->vde0, &v, c->fddc * c->fdbc);
    FUN_40ef10(&c->pos, &c->vde0);
    if (c->f68 == player->f68 && c->f5c == player->f5c)
    {
        p = c->pos;
        FUN_43eb60(0x400, &p, 0, 0, &hit);
        if (hit != 1)
            c->pos = p;
    }
}
KEEP_FUNCTION(FUN_49f860)

struct Bank_5c2258
{
    int key;
    int id;
};

unsigned char FUN_456d60();
unsigned char FUN_455ad0();
signed char FUN_4591f0(int);
int FUN_46c840(signed char key);
void FUN_4b0390(unsigned char *used);
char FUN_4962a0();
void FUN_4961e0(unsigned char *used);
signed char FUN_48b140();
signed char FUN_465f40(int i);
extern unsigned char g_5c2350[];
extern unsigned char g_8367c0[];
extern Bank_5c2258 g_5c2258[];

void FUN_49b870()
{
    unsigned char banks[44];
    unsigned char used[44];
    int i;
    memset(banks, 0, sizeof(banks));
    memset(used, 0, sizeof(used));
    switch (g_780258)
    {
    case 3:
    case 4:
        for (i = 0; i < FUN_456d60(); i++)
        {
            if (FUN_455ad0() != i)
                used[FUN_46c840(FUN_4591f0(i))] = 1;
        }
        break;
    case 0:
        used[1] = 1;
    case 1:
        used[4] = 1;
        used[2] = 1;
        used[6] = 1;
        used[8] = 1;
        used[0] = 1;
        used[7] = 1;
        used[5] = 1;
        used[3] = 1;
        used[9] = 1;
        break;
    case 2:
        used[2] = 1;
        used[8] = 1;
        used[5] = 1;
        break;
    case 9:
        FUN_4b0390(used);
        break;
    case 6:
        if (!FUN_4962a0())
        {
            FUN_4961e0(used);
            break;
        }
    case 7:
        used[(signed char)FUN_46c840(FUN_48b140())] = 1;
        for (i = 0; i < 3; i++)
        {
            signed char k = FUN_465f40(i);
            if (k >= 0)
                used[(signed char)FUN_46c840(k)] = 1;
        }
        break;
    }
    for (i = 0; i < 44; i++)
    {
        if (used[i])
        {
            g_8367c0[i] = 1;
            banks[g_5c2350[i]] = 1;
        }
    }
    for (int b = 0; b < 44; b++)
    {
        if (!banks[b])
            continue;
        signed char slot = 0x1e;
        for (int j = 0; j < 0x1e; j++)
        {
            if ((unsigned char)b == g_5c2350[j])
            {
                slot = (signed char)j;
                break;
            }
        }
        int e = 0;
        while (g_5c2258[e].key < 0 || g_5c2258[e].key != slot)
            e++;
        int id = g_5c2258[e].id;
        g_836850[g_836798++] = id;
        FUN_448ad0(id, 0);
    }
}
KEEP_FUNCTION(FUN_49b870)

struct Spring_497220
{
    float pos;
    float scale;
    float vel;
    int phase;
};

extern float g_67ee54;

// NONMATCHING: LTCG register parameters: the EXE passes rest in xmm3 and the bounce factor on the stack; 3052 swaps them (0.54)
void FUN_497220(Spring_497220 *s, float t, float a0, float a1, float a2, float a3, float a4, float k, float rest)
{
    if (t > s->pos && !s->phase)
        s->phase = 1;
    if (a0 > s->pos && s->phase == 1)
        s->phase = 2;
    float v = s->vel;
    if (s->phase == 0)
        v *= a1;
    else if (s->phase == 1)
        v *= a2;
    else
        v *= a3;
    s->vel = v;
    if (rest > s->pos && 0.0f > s->vel)
    {
        s->vel = 0.0f - s->vel * k;
        s->scale = a4 * s->scale;
    }
    if (s->pos > rest + s->scale && s->vel > 0.0f)
    {
        s->scale = a4 * s->scale;
        s->vel = 0.0f - s->vel * k;
    }
    float g = g_67ee54;
    s->pos = s->vel + s->pos;
    if (s->vel > 0.0f - g && g > s->vel && s->pos > rest - g && rest + g > s->pos)
    {
        s->pos = rest;
        s->vel = 0.0f;
    }
}

struct Rep_48f4f0
{
    char up;
    char down;
};

struct Pad_48f4f0
{
    char pad0[0xc];
    short cur[4];
    short prev[4];
    int timer[4];
    Rep_48f4f0 rep[4];

    void FUN_48f4f0();
    int FUN_48f5f0(int snd);
};

struct Raw_407930
{
    int f0;
    int f4;
    unsigned int buttons;
};

struct Game_440ed0
{
    char FUN_440ed0(int a, int b);
};

Raw_407930 *FUN_407930_48f5f0();
unsigned int FUN_4536f0(unsigned int bits);
Game_440ed0 *FUN_4035f0_48f5f0();
extern int g_6591e4;

// NONMATCHING: block placement of the shared r = 0 block for buttons 1/4 (the EXE puts it after the second test) (0.99)
int Pad_48f4f0::FUN_48f5f0(int snd)
{
    FUN_48f4f0();
    Raw_407930 *raw = FUN_407930_48f5f0();
    int r = 0xc;
    if (FUN_4536f0(1))
        r = 0;
    else if (FUN_4536f0(4))
        r = 0;
    else if (FUN_4536f0(8))
        r = 1;
    else if (FUN_4536f0(0x400) || rep[1].down)
        r = 2;
    else if (FUN_4536f0(0x1000) || rep[0].down)
        r = 3;
    else if (FUN_4536f0(0x800) || rep[1].up)
        r = 4;
    else if (FUN_4536f0(0x2000) || rep[0].up)
        r = 5;
    else
    {
        unsigned int b = raw->buttons;
        if (b & 0x1000)
            r = 0xa;
        else if (b & 0x2000)
            r = 0xb;
        else if (FUN_4536f0(0x10))
            r = 6;
        else if (FUN_4536f0(0x20))
            r = 7;
        else if (FUN_4536f0(0x8000))
            r = 8;
        else if (FUN_4536f0(0x4000))
            r = 9;
    }
    if (g_6591e4 == r || r == 0xc)
    {
        g_6591e4 = r;
        return r;
    }
    g_6591e4 = r;
    if (r == 0)
        FUN_4035f0_48f5f0()->FUN_440ed0(4, snd);
    else if (r == 1)
        FUN_4035f0_48f5f0()->FUN_440ed0(8, snd);
    else if (r == 2)
        FUN_4035f0_48f5f0()->FUN_440ed0(0x400, snd);
    else if (r == 3)
        FUN_4035f0_48f5f0()->FUN_440ed0(0x1000, snd);
    else if (r == 4)
        FUN_4035f0_48f5f0()->FUN_440ed0(0x800, snd);
    else if (r == 5)
        FUN_4035f0_48f5f0()->FUN_440ed0(0x2000, snd);
    else if (r != 0xa && r != 0xb)
    {
        if (r == 6)
            FUN_4035f0_48f5f0()->FUN_440ed0(0x10, snd);
        else if (r == 7)
            FUN_4035f0_48f5f0()->FUN_440ed0(0x20, snd);
        else if (r == 8)
            FUN_4035f0_48f5f0()->FUN_440ed0(0x8000, snd);
        else if (r == 9)
            FUN_4035f0_48f5f0()->FUN_440ed0(0x4000, snd);
    }
    return r;
}
KEEP_METHOD(int, Pad_48f4f0, FUN_48f5f0, (int))

struct Key_486ef0
{
    int used;
    int ptr;
};

struct Car_486ef0
{
    char pad0[0x32];
    short w32;
    char pad34[0x2d8 - 0x34];
    float f2d8;
    float f2dc;
    float f2e0;
    float f2e4;
    float f2e8;
    float f2ec;
};

struct Cam_486ef0
{
    char pad0[0xa4];
    float fa4;
    char pada8[0xac - 0xa8];
    float fac;
    char padb0[0xe0 - 0xb0];
    float fe0;
    float fe4;
    float fe8;
    float fec;
    float ff0;
    float ff4;
    char padf8[0x130 - 0xf8];
    float f130;
};

extern unsigned char g_82e7d4;
extern float g_82e7e8;
extern Car_486ef0 *g_799d18_c486ef0;
extern Cam_486ef0 *g_79f574_c486ef0;
extern int g_78026c;
extern float g_82ea70;
extern short g_82ea7a;
extern short g_82eb6e;
extern short g_82ea78;
extern short g_82eb6c;
extern short g_82ec60;
extern short g_82ed54;
extern short g_82e7cc;
extern int g_82e7d0;
Key_486ef0 *FUN_513730(signed char i);
float FUN_513740(signed char i);
float FUN_513650(const Key_486ef0 *k, float time);
int FUN_44ff10();
short __stdcall FUN_4493b0(float x);
float FUN_449350(float x);

int FUN_486ef0()
{
    Key_486ef0 *k = FUN_513730(g_82e7d4);
    Car_486ef0 *car = g_799d18_c486ef0;
    Cam_486ef0 *cam = g_79f574_c486ef0;
    if (!k)
        return 0;
    float time = g_82e7e8;
    if (time > FUN_513740(g_82e7d4))
        return 0;
    car->f2d8 = FUN_513650(&k[0], time);
    if (g_78026c == 0x10 && !FUN_44ff10())
        car->f2dc = FUN_513650(&k[1], time);
    else
        car->f2dc = g_82ea70;
    car->f2e0 = FUN_513650(&k[2], time);
    car->f2e8 = FUN_513650(&k[3], time);
    car->f2e4 = FUN_513650(&k[4], time);
    car->f2ec = FUN_513650(&k[5], time);
    g_82ea7a = FUN_4493b0(FUN_513650(&k[6], time) * 10430.378f);
    g_82eb6e = FUN_4493b0(FUN_513650(&k[7], time) * 10430.378f);
    g_82ea78 = FUN_4493b0(FUN_513650(&k[8], time) * 10430.378f);
    g_82eb6c = FUN_4493b0(FUN_513650(&k[9], time) * 10430.378f);
    g_82ec60 = FUN_4493b0(FUN_513650(&k[10], time) * 10430.378f);
    g_82ed54 = FUN_4493b0(FUN_513650(&k[11], time) * 10430.378f);
    car->w32 = g_82ea7a;
    g_82e7cc = g_82ea7a;
    if (g_82e7d0 == 1)
    {
        cam->fe0 = FUN_513650(&k[12], time);
        cam->fe4 = FUN_513650(&k[13], time);
        cam->fe8 = FUN_513650(&k[14], time);
        cam->fec = FUN_513650(&k[15], time);
        cam->ff0 = FUN_513650(&k[16], time);
        cam->ff4 = FUN_513650(&k[17], time);
        cam->f130 = FUN_513650(&k[18], time);
        cam->fac = cam->fa4 = FUN_449350(0.70865f / (FUN_513650(&k[19], time) * 0.03937f)) * 2.0f;
        if (g_780258 == 4)
            cam->fe4 += 0.5f;
    }
    return 1;
}
KEEP_FUNCTION(FUN_486ef0)

struct Track_49ba80
{
    char pad0[0x18];
    int *files;
    char pad1c[0x64 - 0x1c];
    int f64;
};

struct Gfx_49ba80
{
    int FUN_55a930();
};

extern int g_836718;
extern int g_78024c;
extern Track_49ba80 *g_7d3188_r;
extern Gfx_49ba80 g_7f9460_g;
void FUN_440d90_s();
void FUN_480fe0_s(int, int, int);
void FUN_481230_s(int, int, int);
unsigned char FUN_48b140_t();
int FUN_48b180_t();
int FUN_48b1a0_t();
void FUN_467ac0_s();
void FUN_4686c0_s();
void FUN_44fce0_t(int);
void FUN_43db00_s(int);
char FUN_4957f0_t();
char FUN_48b310_t();
char FUN_495490_t();
int FUN_43dba0_s(int, int);
char FUN_4b00d0_s();
int FUN_46c520_s();
int FUN_4babe0_s(int);
int FUN_44c2d0_t();
int FUN_42df90_t();
void FUN_4276b0_s();
int FUN_4299a0_t();
int FUN_448980_s();
int FUN_427700_s(int);
int FUN_488090_s(int);
int FUN_4f21b0_s();
char FUN_4962a0_t();
int FUN_477210_s();
int FUN_46bbe0_s(int);
int FUN_44dbb0_s(int);
int FUN_44c220_s(int);
void FUN_44a080_s();
int FUN_44aa80_s(int, int, int);
void FUN_44c2e0_s();
int FUN_44c310_s(int, int);
void FUN_4f0380_s(int);
void FUN_4f0400_s(int);
void FUN_46fc30_s(int);
void FUN_4ef860_s();
void FUN_4ef850_s();
int FUN_44c2c0_t();
int FUN_45c470_s(int);
int FUN_4f10d0_s(int, int);
int FUN_4f0430_s(int, int);
int FUN_46fe50_s(int, int, int);
int FUN_4efb50_s(int, int);
int FUN_4efaf0_s(int, int);
void FUN_4efd20_s(int, int);
void FUN_44fcc0_s(int);
void FUN_49a650_t();
int FUN_47f110_s();
void FUN_452e30_s(int, int);
void FUN_452db0_s(int, int);
void FUN_448ad0_t(int, int);

// NONMATCHING: resource loading state machine, first pass
int FUN_49ba80()
{
    int done = 0;
    FUN_440d90_s();
    int v = g_780258;
    switch (g_836718)
    {
    case 5:
        g_836718 = 6;
    case 6:
        if (v == 0)
        {
            unsigned char car = FUN_48b140_t();
            FUN_480fe0_s(car, FUN_48b1a0_t(), FUN_48b180_t());
        }
        else if (v == 7)
            FUN_467ac0_s();
        else
        {
            g_836718 = 8;
            return 0;
        }
        g_836718 = 7;
    case 7:
        if (g_780258 == 0)
        {
            unsigned char car = FUN_48b140_t();
            FUN_481230_s(car, FUN_48b1a0_t(), FUN_48b180_t());
        }
        else if (g_780258 == 7)
            FUN_4686c0_s();
        FUN_440d90_s();
        g_836718 = 8;
    case 8:
        FUN_44fce0_t(1);
        FUN_43db00_s(0);
        FUN_43db00_s(1);
        g_836718 = 0x3d;
    case 0x3d:
        if (v == 3 || v == 4 || FUN_4957f0_t() || FUN_48b310_t() || FUN_495490_t())
        {
            if (!g_7d3188_r)
                return 0;
            if (FUN_43dba0_s(g_7d3188_r->files[6], 2))
                return 0;
            if (FUN_43dba0_s(g_7d3188_r->files[7], 3))
                return 0;
        }
        FUN_49b390(8, 0x2b);
        if (v == 3 || v == 4 || FUN_4957f0_t() || FUN_4b00d0_s())
            FUN_49b390(8, 0x2d);
        if (FUN_4957f0_t())
            FUN_49b390(8, 0x3e);
        if (g_7f9460_g.FUN_55a930())
        {
            FUN_49b390(8, 0x46);
            switch (FUN_46c520_s())
            {
            case 0:
                FUN_49b390(8, 0x40);
                break;
            case 1:
                FUN_49b390(8, 0x3f);
                break;
            case 2:
                FUN_49b390(8, 0x41);
                break;
            }
        }
        if (v == 7)
            FUN_49b390(8, 0x4a);
        FUN_49b390(8, FUN_4babe0_s(FUN_48b140_t()));
        if (FUN_44c2d0_t() == 0x1c)
            FUN_49b390(9, 0x3c);
        g_836718 = 0x3e;
    case 0x3e:
        if (!FUN_42df90_t())
            return 0;
        FUN_49b3c0(8, 0x2b);
        if (v == 3 || v == 4 || FUN_4957f0_t() || FUN_4b00d0_s())
            FUN_49b3c0(8, 0x2d);
        if (FUN_4957f0_t())
            FUN_49b3c0(8, 0x3e);
        if (g_7f9460_g.FUN_55a930())
        {
            FUN_49b3c0(8, 0x46);
            switch (FUN_46c520_s())
            {
            case 0:
                FUN_49b3c0(8, 0x40);
                break;
            case 1:
                FUN_49b3c0(8, 0x3f);
                break;
            case 2:
                FUN_49b3c0(8, 0x41);
                break;
            }
        }
        if (v == 7)
            FUN_49b3c0(8, 0x4a);
        FUN_49b3c0(8, FUN_4babe0_s(FUN_48b140_t()));
        if (FUN_44c2d0_t() == 0x1c)
            FUN_49b3c0(9, 0x3c);
        g_836718 = 0x14;
    case 0x14:
        if (!FUN_42df90_t())
            return 0;
        FUN_4276b0_s();
        g_836718 = 0x15;
    case 0x15:
        if (!FUN_42df90_t())
            return 0;
        if (!FUN_4299a0_t())
            return 0;
        if (!FUN_448980_s())
            return 0;
        if (FUN_427700_s(0x45a7))
            return 0;
        if (FUN_427700_s(1))
            return 0;
        g_836718 = 0x16;
    case 0x16:
        if (!FUN_4299a0_t())
            return 0;
        FUN_49b3f0(8, 0xba);
        FUN_49b3f0(8, 0x57);
        FUN_49b3f0(8, 0x1ef);
        FUN_49b3f0(8, 0xbb);
        FUN_49b3f0(8, FUN_488090_s(0));
        FUN_49b420(0, 6);
        FUN_49b420(0, 0x20);
        g_836718 = 0x17;
    case 0x17:
        if (!FUN_448980_s())
            return 0;
        if (!FUN_4f21b0_s())
            return 0;
        g_836718 = 0x1a;
    case 0x1a:
        if (!FUN_4999a0(g_780258) && !FUN_4962a0_t())
            FUN_49b3f0(8, 0xbc);
        g_836718 = 0x1b;
    case 0x1b:
        if (!FUN_448980_s())
            return 0;
        if (!FUN_4f21b0_s())
            return 0;
        g_836718 = 0x1c;
    case 0x1c:
        if (FUN_477210_s())
            FUN_49b3f0(8, 0xc8);
        g_836718 = 0x1d;
    case 0x1d:
        if (!FUN_448980_s())
            return 0;
        if (!FUN_4f21b0_s())
            return 0;
        g_836718 = 0x18;
    case 0x18:
        FUN_49b3f0(8, FUN_46bbe0_s(FUN_48b140_t()));
        FUN_49b870();
        g_836718 = 0x19;
    case 0x19:
        if (!FUN_448980_s())
            return 0;
        g_836718 = 0x20;
    case 0x20:
        if (!FUN_4999a0(g_780258) && !FUN_4962a0_t())
            FUN_49b3f0(8, 0xe);
        g_836718 = 0x21;
    case 0x21:
        if (!FUN_448980_s())
            return 0;
        if (!FUN_4f21b0_s())
            return 0;
        g_836718 = 0x22;
    case 0x22:
        if (!FUN_4999a0(g_780258) && !FUN_4962a0_t())
            FUN_49b420(1, 0x23);
        g_836718 = 0x23;
    case 0x23:
        if (!FUN_448980_s())
            return 0;
        if (!FUN_4f21b0_s())
            return 0;
        g_836718 = 0x24;
    case 0x24:
        if (!FUN_4999a0(g_780258) && !FUN_4962a0_t())
            FUN_49b420(1, 0x24);
        g_836718 = 0x25;
    case 0x25:
        if (!FUN_448980_s())
            return 0;
        if (!FUN_4f21b0_s())
            return 0;
        g_836718 = 0x26;
    case 0x26:
        if (!FUN_4999a0(g_780258) && !FUN_4962a0_t())
            FUN_49b420(1, 0x25);
        g_836718 = 0x27;
    case 0x27:
        if (!FUN_448980_s())
            return 0;
        if (!FUN_4f21b0_s())
            return 0;
        g_836718 = 0x28;
    case 0x28:
        if (!FUN_4999a0(g_780258) && !FUN_4962a0_t())
            FUN_49b420(1, 0x26);
        g_836718 = 0x29;
    case 0x29:
        if (!FUN_448980_s())
            return 0;
        if (!FUN_4f21b0_s())
            return 0;
        g_836718 = 0x2a;
    case 0x2a:
        if (!FUN_4999a0(g_780258) && !FUN_4962a0_t())
            FUN_49b420(1, 0x27);
        g_836718 = 0x2b;
    case 0x2b:
        if (!FUN_448980_s())
            return 0;
        if (!FUN_4f21b0_s())
            return 0;
        g_836718 = 0x2e;
    case 0x2e:
        if (!FUN_4999a0(g_780258) && !FUN_4962a0_t())
            FUN_49b420(1, 0x22);
        g_836718 = 0x2f;
    case 0x2f:
        if (!FUN_448980_s())
            return 0;
        if (!FUN_4f21b0_s())
            return 0;
        g_836718 = 0x30;
    case 0x30:
        if (v < 0)
            return 0;
        if (!FUN_4999a0(g_780258) && !FUN_4962a0_t())
            FUN_49b3f0(0, FUN_488090_s(1));
        if (g_78024c == 1 || g_78024c == 3)
        {
            FUN_49b3f0(9, 0xc3);
            FUN_49b420(9, 0x17);
        }
        else
        {
            FUN_49b3f0(9, 0x12b);
            FUN_49b420(9, 0x21);
        }
        FUN_448ad0_t(0x67, 0);
        g_836718 = 0x31;
    case 0x31:
        if (!FUN_448980_s())
            return 0;
        if (!FUN_4f21b0_s())
            return 0;
        g_836718 = 0x33;
    case 0x33:
        FUN_49b3f0(9, FUN_44dbb0_s(0));
        FUN_49b3f0(9, FUN_44dbb0_s(2));
        FUN_49b3f0(9, FUN_44dbb0_s(6));
        g_836718 = 0x34;
    case 0x34:
        if (!FUN_448980_s())
            return 0;
        if (!FUN_4f21b0_s())
            return 0;
        if (!FUN_42df90_t())
            return 0;
        if (!FUN_4299a0_t())
            return 0;
        g_836718 = 9;
    case 9:
        if (FUN_43dba0_s(FUN_44c220_s(0), 0))
            return 0;
        g_836718 = 0xc;
    case 0xc:
        FUN_44a080_s();
        g_836718 = 0xd;
    case 0xd:
        if (FUN_44aa80_s(FUN_44c220_s(5), FUN_44c220_s(6), FUN_44c220_s(7)))
            return 0;
        g_836718 = 0xe;
    case 0xe:
        FUN_44c2e0_s();
        g_836718 = 0xf;
    case 0xf:
        if (FUN_44c310_s(FUN_44c220_s(4), 0))
            return 0;
        if (FUN_44c310_s(FUN_44c220_s(0xc), 1))
            return 0;
        g_836718 = 0x10;
    case 0x10:
        FUN_4f0380_s(0);
        FUN_4f0400_s(0);
        if (!FUN_4999a0(g_780258) && !FUN_4962a0_t())
        {
            FUN_46fc30_s(0);
            FUN_4ef860_s();
            FUN_4ef850_s();
        }
        FUN_4f0380_s(1);
        FUN_4f0400_s(1);
        if (!FUN_4999a0(g_780258) && !FUN_4962a0_t())
            FUN_46fc30_s(1);
        FUN_440d90_s();
        g_836718 = 0x11;
    case 0x11:
    {
        int id;
        if (!(v == 2 && FUN_45c470_s(FUN_44c2c0_t())))
            id = FUN_44c220_s(8);
        else
            id = FUN_44c220_s(8);
        if (FUN_4f10d0_s(id, 0))
            return 0;
        FUN_440d90_s();
        if (FUN_4f0430_s(FUN_44c220_s(0xa), 0))
            return 0;
        FUN_440d90_s();
        if (v && !FUN_4962a0_t())
        {
            if (FUN_46fe50_s(0, FUN_44dbb0_s(0xb), 0))
                return 0;
            FUN_440d90_s();
            if (FUN_4efb50_s(FUN_44c220_s(0xd), 0))
                return 0;
            FUN_440d90_s();
            if (FUN_4efaf0_s(FUN_44c220_s(0xf), 0))
                return 0;
            FUN_440d90_s();
        }
        if (g_7d3188_r->f64)
            FUN_4efd20_s(g_7d3188_r->f64, 0);
        FUN_440d90_s();
        FUN_44fcc0_s(0);
        FUN_49b3f0(0xa, FUN_44dbb0_s(0xa));
        FUN_440d90_s();
        g_836718 = 0x32;
    }
    case 0x32:
        if (!FUN_448980_s())
            return 0;
        g_836718 = 0x35;
    case 0x35:
        FUN_49a650_t();
        g_836718 = 0x36;
    case 0x36:
        if (FUN_47f110_s())
            return 0;
        g_836718 = 0x37;
    case 0x37:
        FUN_452e30_s(v, g_78024c);
        FUN_452db0_s(v, g_78024c);
        g_836718 = 0x3f;
    case 0x3f:
        if (FUN_427700_s(1))
            return 0;
        if (g_780258 == 2)
        {
            if (FUN_427700_s(0x899f))
                return 0;
            if (FUN_427700_s(0x8102))
                return 0;
        }
        else if (g_780258 == 5)
        {
            if (FUN_427700_s(0x899f))
                return 0;
            if (FUN_427700_s(0x8196))
                return 0;
        }
        else if (g_780258 == 6 || g_780258 == 4)
        {
            if (FUN_427700_s(0x89a0))
                return 0;
            if (FUN_427700_s(0x869b))
                return 0;
        }
        else if (FUN_427700_s(0x899e) || FUN_427700_s(0x8103))
            return 0;
        if (FUN_427700_s(0x207))
            return 0;
        g_836718 = 0x38;
    case 0x38:
        done = 1;
        break;
    }
    return done;
}
KEEP_FUNCTION(FUN_49ba80)
