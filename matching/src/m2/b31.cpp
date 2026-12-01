#include "matching.h"

struct Node_481810
{
    void *data;
    Node_481810 *next;
};

struct List_481810
{
    char pad[0xc];
    Node_481810 *head;
    char pad10[4];
    Node_481810 *cur;

    void *First()
    {
        cur = head;
        if (!cur)
            return 0;
        return cur->data;
    }
    void *Next()
    {
        if (!cur)
            return 0;
        cur = cur->next;
        if (!cur)
            return 0;
        return cur->data;
    }
};

struct Actor_481810
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct Gate_481810
{
    short start;
    short end;
    char pad4[0x58 - 4];
    int *kind;
};

struct Spot_481810
{
    short pos;
    char pad2[6];
    int kind;
};

struct Me_481810
{
    char pad[0x5c];
    int state;
    char pad60[4];
    short progress;
};

extern int g_78026c;
int __stdcall FUN_45af80(int, float, float);
int __stdcall FUN_45af90(int, float, float);

struct Track_481810
{
    char pad[0x78];
    List_481810 *actors;
    List_481810 *gates;
    Spot_481810 *spot;
    char pad84[0x188 - 0x84];
    int paused;
    char pad18c[0x39fc - 0x18c];
    int f39fc;
    int f3a00;
    int f3a04;
    char pad3a08[0x7660 - 0x3a08];
    Me_481810 *me;

    void FUN_505e90(Spot_481810 *, int);
    void FUN_5064e0(Spot_481810 *, int, int);
    void FUN_505ca0(int, int);
    void FUN_481810();
};

void Track_481810::FUN_481810()
{
    if (actors)
    {
        for (Actor_481810 *a = (Actor_481810 *)actors->First(); a; a = (Actor_481810 *)actors->Next())
            a->v4();
    }
    if ((g_78026c == 0x10 || g_78026c == 0x12 || g_78026c == 0x14 || g_78026c == 0x22) && spot && me && !me->state &&
        spot->kind != 5 && spot->kind != 6 && spot->kind != 7 && me->progress > spot->pos - 0x1e)
    {
        FUN_505e90(spot, f39fc);
        FUN_5064e0(spot, f3a00, f3a04);
    }
    if (gates && !paused && me && !me->state)
    {
        for (Gate_481810 *g = (Gate_481810 *)gates->First(); g; g = (Gate_481810 *)gates->Next())
        {
            if (me->progress > g->start - 100 && me->progress < g->start + 2)
                FUN_505ca0(g->start, FUN_45af80(0, 1.0f, 1.0f));
            if (me->progress > g->end - 100 && me->progress < g->end + 2 && g->kind && *g->kind != 0x10)
                FUN_505ca0(g->end, FUN_45af90(0, 1.0f, 1.0f));
        }
    }
}

KEEP_METHOD(void, Track_481810, FUN_481810, ())

struct Vec3_b31
{
    float x, y, z;
};

struct Car_4a7440
{
    char pad[4];
    unsigned int flags;
    char pad8[0x14 - 8];
    Vec3_b31 pos;
    char pad20[0x2c - 0x20];
    short rx;
    short ry;
    short rz;
    char pad32[0x5c - 0x32];
    int state;
    char pad60[0x66 - 0x60];
    char side;
    char pad67[0x160 - 0x67];
    short w160;
    short w162;
    char pad164[0x2d8 - 0x164];
    Vec3_b31 vel;
    Vec3_b31 acc;
    char pad2f0[0x300 - 0x2f0];
    float depth;
    char pad304[0x329 - 0x304];
    unsigned char lane;
    char pad32a[0xb62 - 0x32a];
    short wb62;
    short wb64;
    char padb66[0xd10 - 0xb66];
    int fd10;
    int fd14;
    int fd18;
    char padd1c[0xd24 - 0xd1c];
    float fd24;
    Vec3_b31 start;
};

extern short g_82ea7a;
extern short g_82eb6e;
void FUN_4a6ed0(Car_4a7440 *);
void FUN_46f350(Car_4a7440 *);
int FUN_49eed0();
char FUN_49eee0();

// NONMATCHING: EXE copies the two short globals with 16-bit moves and keeps 0/3 in edi/ebx; 3052 widens the copies and uses ecx/edx
void FUN_4a7440(Car_4a7440 *car)
{
    Vec3_b31 vel = car->vel;
    Vec3_b31 acc = car->acc;
    short a = g_82ea7a;
    short b = g_82eb6e;
    FUN_4a6ed0(car);
    FUN_46f350(car);
    car->vel = vel;
    car->acc = acc;
    g_82eb6e = b;
    g_82ea7a = a;
    car->state = 0;
    car->side = 3;
    if (g_78026c == 3 && (FUN_49eed0() == 2 || FUN_49eed0() == 3 || FUN_49eed0() == 4))
    {
        if (FUN_49eee0())
        {
            car->pos.x = 2.0f;
            car->pos.y = 0.0f;
            car->pos.z = -8.0f;
        }
        else
            car->pos.x = 0.0f;
    }
    else
    {
        car->pos.y = 0.0f;
        car->pos.z = 0.0f;
        car->pos.x = 0.0f;
    }
    car->flags = (car->flags & ~0x42) | 0xa1;
    car->rx = 0;
    car->ry = 0;
    car->rz = 0;
    car->w160 = 0;
    car->w162 = 0;
    car->wb62 = 0;
    car->wb64 = 0;
    car->fd10 = 0;
    car->fd14 = 0;
    car->fd18 = 0;
    car->depth = 10000.0f;
    car->lane = 0xff;
    car->fd24 = 0.0f;
    car->start = car->pos;
}

KEEP_FUNCTION(FUN_4a7440)
