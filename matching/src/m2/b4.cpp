#include "matching.h"
#include <string.h>

extern int g_780258;
void FUN_4278c0(int);

void FUN_49a130()
{
    if (g_780258 == 5 || g_780258 == 6 || g_780258 == 4)
    {
        FUN_4278c0(0x800);
        FUN_4278c0(0x700);
        FUN_4278c0(0x600);
    }
    FUN_4278c0(0x300);
    FUN_4278c0(0x400);
    FUN_4278c0(0x100);
    FUN_4278c0(0);
}

KEEP_FUNCTION(FUN_49a130)

void *FUN_5231d0(unsigned int);
void FUN_523200(void *);

struct Ref_523df0
{
    int p;

    void FUN_523df0();
    void FUN_524cf0();
};

struct Vec_45aae0
{
    Ref_523df0 *data;
    unsigned int capacity;
    unsigned int count;

    void FUN_458710(Ref_523df0 *, Ref_523df0 *, unsigned int);
    void FUN_458790(Ref_523df0 *, Ref_523df0 *, unsigned int);
    void FUN_45aae0(unsigned int extra);
    void FUN_45ab50(unsigned int extra);
};

void Vec_45aae0::FUN_45aae0(unsigned int extra)
{
    unsigned int n = capacity + (extra > capacity ? extra : capacity);
    Ref_523df0 *p = (Ref_523df0 *)FUN_5231d0(n * 4);
    FUN_458710(p, data, count);
    Ref_523df0 *e = data;
    unsigned int n2 = count;
    for (unsigned int i = 0; i < n2; i++)
        e[i].FUN_523df0();
    FUN_523200(data);
    data = p;
    capacity = n;
}

void Vec_45aae0::FUN_45ab50(unsigned int extra)
{
    unsigned int n = capacity + (extra > capacity ? extra : capacity);
    Ref_523df0 *p = (Ref_523df0 *)FUN_5231d0(n * 4);
    FUN_458790(p, data, count);
    Ref_523df0 *e = data;
    unsigned int n2 = count;
    for (unsigned int i = 0; i < n2; i++)
        e[i].FUN_524cf0();
    FUN_523200(data);
    data = p;
    capacity = n;
}

KEEP_METHOD(void, Vec_45aae0, FUN_45aae0, (unsigned int))
KEEP_METHOD(void, Vec_45aae0, FUN_45ab50, (unsigned int))

struct Vec3_4a8ba0
{
    float x, y, z;
};

struct Obj_4a8ba0
{
    char pad[0x40];
    Vec3_4a8ba0 pos;
    char pad2[0x54 - 0x4c];
    unsigned char flags;
};

extern char *g_79f574;
void FUN_40efa0(Vec3_4a8ba0 *, Vec3_4a8ba0 *, Vec3_4a8ba0 *);
void FUN_449800(Vec3_4a8ba0 *, Vec3_4a8ba0 *);
void FUN_409f30();
void FUN_40a2d0(Vec3_4a8ba0 *);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_40a0d0(Obj_4a8ba0 *);
void FUN_40a010();

void FUN_4a8ba0(Obj_4a8ba0 *o)
{
    if (o->flags & 1)
    {
        Vec3_4a8ba0 angles;
        Vec3_4a8ba0 dir;
        FUN_40efa0(&dir, (Vec3_4a8ba0 *)(g_79f574 + 0xf8), &o->pos);
        FUN_449800(&angles, &dir);
        FUN_409f30();
        FUN_40a2d0(&o->pos);
        FUN_40a410(angles.y);
        FUN_40a3e0(angles.x);
        FUN_40a440(angles.z);
        FUN_40a0d0(o);
        FUN_40a010();
    }
}

KEEP_FUNCTION(FUN_4a8ba0)

// NONMATCHING: the EXE keeps a separate reload of a for the default case; 3052 shares one return.
int FUN_46efc0(int a, int b)
{
    int r = a;
    switch (a)
    {
    case 1:
        break;
    case 2:
        if (b <= 3)
            r = 1;
        break;
    case 3:
        if (b <= 3)
            r = 1;
        else if (b < 5)
            r = 2;
        break;
    case 4:
        if (b <= 2)
            r = 1;
        else if (b < 5)
            r = b - 1;
        break;
    case 5:
        if (b <= 2)
            r = 1;
        else
            r = b - 1;
        break;
    case 6:
        r = b;
        break;
    default:
        return a;
    }
    return r;
}

KEEP_FUNCTION(FUN_46efc0)

struct Member_48d570
{
    char b0;
    char pad1[0x400 - 1];
    int f400;
    int f404;
    int f408;
    int f40c;
    int f410;
    int f414;
    int f418;
    char b41c;
    char pad41d[3];
    unsigned int f420;
    float f424;
    float f428;
    float f42c;
    float f430;
    int f434;

    __declspec(dllexport) Member_48d570();
};

Member_48d570::Member_48d570()
{
    b41c = 1;
    f434 = 1;
    f400 = 9;
    f404 = 4;
    f408 = 0x400;
    f420 = 0xff3f474a;
    b0 = 0;
    f424 = 1.0f;
    f428 = 1.0f;
    f42c = 1.0f;
    f430 = 1.0f;
    f410 = 0;
    f418 = 0x280;
    f40c = 0;
    f414 = 0x1e0;
}

struct Panel_48e310
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    char b18;
    char b19;
    char b1a;
    char b1b;
    char b1c;
    char b1d;
    char pad1e[2];
    float f20;
    float f24;
    float f28;
    int f2c;
    Member_48d570 m30;
    int f468;
    char b46c;
    char pad46d[3];
    int f470;
    int f474;

    __declspec(dllexport) Panel_48e310();
    void FUN_48d970(int a, char b, int c, int d, char e, int f, Member_48d570 *g, char h);
};

void Panel_48e310::FUN_48d970(int a, char b, int c, int d, char e, int f, Member_48d570 *g, char h)
{
    fc = a;
    f4 = 0;
    f0 = -1;
    f10 = c;
    f14 = d;
    b18 = 1;
    if (c == -1 || d == -1)
        b18 = 0;
    b19 = b;
    b46c = e;
    f20 = 16.0f;
    b1a = 0;
    b1b = 0;
    f24 = 0.0f;
    f28 = 0.0f;
    f2c = 12;
    f468 = 0;
    f470 = 0;
    f474 = f;
    f8 = 0;
    b1c = 0;
    if (g)
    {
        b1c = h;
        m30 = *g;
    }
    b1d = 0;
}

KEEP_METHOD(void, Panel_48e310, FUN_48d970, (int, char, int, int, char, int, Member_48d570 *, char))

// NONMATCHING: 3052 delays the 16.0f store and builds -1 in eax; the EXE uses ecx.
Panel_48e310::Panel_48e310()
{
    f20 = 16.0f;
    f4 = 0;
    fc = 0;
    b18 = 0;
    b1a = 0;
    b1b = 0;
    f468 = 0;
    b46c = 0;
    f470 = 0;
    f8 = 0;
    b1c = 0;
    b1d = 0;
    f0 = -1;
    f10 = -1;
    f14 = -1;
    b19 = 1;
    f24 = 0.0f;
    f28 = 0.0f;
    f2c = 12;
    f474 = 0x60;
}

struct Car_4874f0
{
    char pad[4];
    unsigned int flags;
    char pad8[0x13 - 8];
    char b13;
    char pad14[0x300 - 0x14];
    float f300;
    char pad304[0x329 - 0x304];
    unsigned char b329;
    char pad32a[0xc60 - 0x32a];
    int fc60;
    char padc64[0xda0 - 0xc64];
    int fda0;
    char padda4[0xdbc - 0xda4];
    float fdbc;
    float fdc0;
    float fdc4;
    char paddc8[0x10f0 - 0xdc8];
};

void FUN_4874f0(Car_4874f0 *c, int clear)
{
    if (clear)
        memset(c, 0, sizeof(*c));
    c->fc60 = 0x19a;
    c->fda0 = 0x19a;
    c->f300 = 10000.0f;
    c->b13 = 0;
    c->b329 = 0xff;
    c->fdbc = 1.0f;
    c->fdc0 = 1.0f;
    c->fdc4 = 1.0f;
    c->flags = (c->flags & ~0x1000000) | 0x2000000;
}

KEEP_FUNCTION(FUN_4874f0)

struct Car_46ef40
{
    char pad[0xc5c];
    unsigned int flags;
};

struct Entry_46ef40
{
    Car_46ef40 *car;
    char pad[0x38];
};

extern int g_680ad4;
extern unsigned char g_79fb48[];
extern Entry_46ef40 g_799b38_e46ef40[];
unsigned char FUN_456d60();
int FUN_4551c0(int);

// NONMATCHING: the car pointer is loaded into ecx; the EXE reuses eax.
int FUN_46ef40()
{
    for (int i = g_680ad4; i < 24; i++)
    {
        int id = i + 8;
        if (!(g_79fb48[i + 8] & 3))
        {
            if (FUN_456d60() <= 1)
                return id;
            if (!FUN_4551c0(i - g_680ad4))
            {
                if (!(g_799b38_e46ef40[i + 8].car->flags & 0x4000) && !(g_799b38_e46ef40[i + 8].car->flags & 1))
                    return id;
            }
        }
    }
    return 0x19a;
}

KEEP_FUNCTION(FUN_46ef40)

struct Ghost_47fbd0
{
    int magic;
    char pad[0x10];
    int times[4];
    short version;
};

struct Slot_81373c
{
    char pad[0x2f];
    char ghost;
    char pad2[0xfd4 - 0x30];
};

extern Slot_81373c *g_81373c;
extern char *g_813740;
int FUN_467840(int, int, int);

// NONMATCHING: 3052 places the shared return 0 last; the EXE puts it after the version test.
int FUN_47fbd0(int course, int lap, int slot)
{
    if (!g_81373c)
    {
        if (g_780258 == 7 && slot == 1)
            return FUN_467840(1, course, lap);
    }
    else
    {
        Ghost_47fbd0 *g = (Ghost_47fbd0 *)(g_813740 + (slot + (g_81373c + course)->ghost * 2) * 0xfd4);
        if (g && g->magic == 0x544f4851 && g->version == 0x132)
            return g->times[lap];
    }
    return 0;
}

KEEP_FUNCTION(FUN_47fbd0)

struct Car_47eb20
{
    int id;
    unsigned int flags;
    char pad[0x66 - 8];
    char state;
};

struct Entry_47eb20
{
    Car_47eb20 *car;
    char pad[0x38];
};

extern char g_800d4d;
extern char g_80373a;
extern Entry_47eb20 g_799b38_e47eb20[];
void FUN_47e780();
void FUN_440bb0(int, void (*)());

void FUN_47eb20()
{
    g_800d4d = FUN_456d60();
    if (g_800d4d != g_80373a)
    {
        Entry_47eb20 *e = &g_799b38_e47eb20[9];
        for (int i = 1; i < 24; e++, i++)
        {
            if ((g_79fb48[i + 8] & 3) == 2)
            {
                Car_47eb20 *c = e->car;
                if (c->flags & 2)
                {
                    if (c->flags & 1)
                    {
                        c->state = 3;
                        c->flags = (c->flags & ~1) | 0x20;
                    }
                    FUN_440bb0(c->id, FUN_47e780);
                    c->flags &= ~2;
                }
            }
        }
    }
    g_80373a = g_800d4d;
}

KEEP_FUNCTION(FUN_47eb20)

extern int g_84b370;
extern int g_84b374;
extern int g_84b384;
extern int g_84b37c;
extern int g_84b388;
extern int g_84b38c;
extern int g_84b394;
extern int g_84b390;
extern int g_84b398;
extern int g_84b39c;
extern int g_84b380;
extern char g_84b3a0[];

struct Setup_490f50
{
    char v[0x14];
    char name[0x10];

    void FUN_490f50();
};

void Setup_490f50::FUN_490f50()
{
    g_84b370 = v[0];
    g_84b374 = v[1];
    g_84b384 = v[2];
    g_84b37c = v[3];
    g_84b388 = v[4];
    g_84b38c = v[5];
    g_84b394 = v[7];
    g_84b390 = v[8];
    g_84b398 = v[9];
    g_84b39c = v[0xb];
    g_84b380 = v[0xe];
    strncpy(g_84b3a0, name, 0x10);
}

KEEP_METHOD(void, Setup_490f50, FUN_490f50, ())

extern int g_80fb48[];
extern int g_810128;
extern int g_81043c;
extern char g_810444;
extern char g_78024c_c;
extern int g_8101bc;
extern int g_8101c0;
extern int g_810258;
extern int g_81025c;
extern int g_8102f4;
extern int g_8102f8;
extern int g_810390;
extern int g_810394;
extern int g_81042c;
extern int g_810430;
extern char g_81044c;
extern int g_810438;
extern int g_810124;

void FUN_47f1e0(int network)
{
    memset(g_80fb48, 0, 0x908);
    g_810128 = 2;
    g_81043c = 0;
    if (network)
        g_810444 = 3;
    else
        g_810444 = g_78024c_c;
    g_8101bc = 0;
    g_8101c0 = 0;
    g_810258 = 0;
    g_81025c = 0;
    g_8102f4 = 0;
    g_8102f8 = 0;
    g_810390 = 0;
    g_810394 = 0;
    g_81042c = 0;
    g_810430 = 0;
    g_81044c = 0;
    g_810438 = 0;
    g_810124 = 0;
}

KEEP_FUNCTION(FUN_47f1e0)

extern int g_83daf4;
int FUN_4532e0();
void FUN_42deb0(int, int);
void FUN_429920(int, int);
int FUN_40ecb0();
void FUN_452c60(int);
void FUN_453330();
void FUN_455730();
void FUN_4b6f80();
void FUN_401050();

void FUN_49e830()
{
    if (FUN_4532e0() == 1)
    {
        FUN_42deb0(0x20, 9);
        FUN_429920(0x20, 9);
    }
    else
    {
        FUN_42deb0(0x21, 9);
        FUN_429920(0x21, 9);
    }
    FUN_42deb0(0x22, 9);
    FUN_429920(0x22, 9);
    FUN_42deb0(0x32, 9);
    FUN_429920(0x32, 9);
    FUN_452c60(FUN_40ecb0());
    FUN_453330();
    FUN_455730();
    FUN_4b6f80();
    FUN_401050();
    g_83daf4 = 1;
}

KEEP_FUNCTION(FUN_49e830)

struct Vec3_488450
{
    float x, y, z;
};

struct Rec_82f5f0
{
    char data[0xa4];

    void FUN_4f2520();
};

struct Obj_488450
{
    int index;
    unsigned int flags;
    char pad[0x40 - 8];
    Vec3_488450 pos;
    char pad4c[4];
    Vec3_488450 cur;
    Vec3_488450 prev;
};

extern Rec_82f5f0 g_82f5f0[];
extern int g_85a714;
void FUN_515040(Obj_488450 *, Rec_82f5f0 *);
void FUN_5147d0(Obj_488450 *);

// NONMATCHING: object and record pointers take swapped registers (esi/edi).
void FUN_488450(Obj_488450 *o)
{
    if (!(o->flags & 0x10000))
    {
        g_82f5f0[o->index].FUN_4f2520();
        if (o->flags & 0x20000)
            o->flags &= ~0x20000;
        if (!g_85a714)
            FUN_515040(o, (&g_82f5f0[o->index]));
        Vec3_488450 *cur = &o->cur;
        o->prev = *cur;
        *cur = o->pos;
        FUN_5147d0(o);
    }
}

KEEP_FUNCTION(FUN_488450)

extern int g_836644;
extern int g_67ee3c;
char FUN_43f860();
int FUN_450240();
int FUN_428320(int, int, int);
void FUN_4b8e20();
void FUN_4249f0(int);

// NONMATCHING: the EXE pushes the shared 0 and 1 arguments before the last test.
void FUN_497960()
{
    if (g_836644 < 0)
    {
        if (FUN_43f860() || FUN_450240() == 7)
            g_836644 = FUN_428320(0x2c0011, 0, 1);
        else
            g_836644 = FUN_428320(0x34001f, 0, 1);
        FUN_4b8e20();
        if (g_67ee3c == 1)
        {
            g_67ee3c = 0;
            if (g_780258 == 6 || g_780258 == 4)
                FUN_4249f0(0x1e4);
            else
                FUN_4249f0(0x154);
        }
    }
}

KEEP_FUNCTION(FUN_497960)
