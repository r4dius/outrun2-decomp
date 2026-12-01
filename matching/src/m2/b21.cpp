#include "matching.h"
#include <string.h>

struct Vec3_b21
{
    float x, y, z;
};

extern int g_7c2400;
extern int g_780258;
extern int g_78026c;
extern int g_6549c8[];
int FUN_455c10();
char FUN_43f860();
int FUN_46c520();
int FUN_505340(int, int);

int FUN_487f50()
{
    FUN_455c10();
    int map[6];
    map[0] = 0;
    map[1] = 1;
    map[2] = 2;
    map[3] = 4;
    map[4] = 3;
    map[5] = 5;
    int course = map[g_7c2400];
    if (FUN_43f860())
    {
        int idx = 6;
        switch (g_780258)
        {
        case 2:
            idx = FUN_505340(course, 1);
            break;
        case 9:
            idx = FUN_505340(course, 2);
            break;
        case 5:
            switch (FUN_46c520())
            {
            case 0:
                idx = 3;
                break;
            case 1:
                idx = 4;
                break;
            case 2:
                idx = 5;
                break;
            }
            break;
        case 1:
            idx = FUN_505340(course, 0);
            break;
        case 3:
            idx = FUN_505340(course, 0);
            break;
        case 4:
            idx = FUN_505340(course, 0);
            break;
        case 6:
            idx = FUN_505340(course, 0);
            break;
        case 7:
            idx = FUN_505340(course, 0);
            break;
        case 8:
            idx = FUN_505340(course, 0);
            break;
        default:
            idx = FUN_505340(course, 0);
            break;
        }
        return g_6549c8[idx];
    }
    if (g_78026c != 3)
    {
        switch (g_780258)
        {
        case 1:
            return 9;
        case 2:
            return 6;
        case 3:
            return 9;
        case 4:
            return 9;
        case 5:
            return 9;
        default:
            return 6;
        }
    }
    return 8;
}

KEEP_FUNCTION(FUN_487f50)

struct Peer_459e10
{
    unsigned short id;
    char pad2[6];
    int type;
};

struct Entry_459e10
{
    char pad0[4];
    Peer_459e10 *peer;
    int id;
    char padc[0x58 - 0xc];
    int time;
    char dead;
    char pad5d[0x68 - 0x5d];
    float score;
};

extern int g_7f1938;
char FUN_4f53b0();

struct List_459e10
{
    unsigned int count;

    Entry_459e10 *entries()
    {
        return (Entry_459e10 *)this;
    }
    float best(int i)
    {
        return *(float *)((char *)this + i * 0x6c + 0x6c);
    }
    int FUN_459d10(int);
    int FUN_459e10(int idx);
};

// NONMATCHING: only stack slots differ: EXE puts rank at [esp+0xc] and mine above v; 3052 orders them differently whatever the declaration order
int List_459e10::FUN_459e10(int idx)
{
    float v;
    float mine;
    int rank;
    rank = 0;
    mine = 0.0f;
    if (entries()[idx].dead)
        return FUN_459d10(idx);
    int age = g_7f1938 - entries()[idx].time;
    if (!FUN_4f53b0())
        age = 0;
    if (entries()[idx].peer->id == entries()[idx].id && (entries()[idx].peer->type == 3 || entries()[idx].peer->type == 4) && age < 0xff)
    {
        mine = entries()[idx].score;
        if (mine == 0.0f)
            mine = best(idx);
    }
    for (unsigned int j = 0; j < count; j++)
    {
        Entry_459e10 *e = &entries()[j];
        v = 0.0f;
        int left = g_7f1938 - e->time;
        if (!FUN_4f53b0())
            left = 0;
        if (e->peer->id == e->id && (e->peer->type == 3 || e->peer->type == 4) && left < 0xff)
        {
            v = e->score;
            if (v == 0.0f)
                v = best(j);
        }
        if (v > mine || e->dead || (v == mine && (int)j < idx))
            ++rank;
    }
    return rank;
}

KEEP_METHOD(int, List_459e10, FUN_459e10, (int))

struct Car_46cc10
{
    char pad[0x5c];
    int state;
    char pad60[0x66 - 0x60];
    signed char side;
    char pad67[0x324 - 0x67];
    int kind;
    char pad328[0xc5c - 0x328];
    unsigned int status;
};

struct Entry_46cc10
{
    Car_46cc10 *car;
    char pad[0x38];
};

extern short g_800d2c[6];
extern unsigned char g_79fb50[];
extern Entry_46cc10 g_799d18_e46cc10[24];
extern short g_5b3de4[];

// NONMATCHING: EXE unrolls the 24-entry loop 4x; 3052 unrolls this body 6x (a larger body such as a ternary side gives 4x but sub al,6 and other registers)
void FUN_46cc10()
{
    memset(g_800d2c, 0, sizeof(g_800d2c));
    for (int i = 0; i < 24; i++)
    {
        Car_46cc10 *c = g_799d18_e46cc10[i].car;
        if (((g_79fb50[i] & 3) == 2 || (c->status & 0x4000)) && !c->state)
        {
            signed char side = c->side;
            if (side >= 6)
                side -= 6;
            g_800d2c[side] += g_5b3de4[c->kind];
        }
    }
}

KEEP_FUNCTION(FUN_46cc10)

struct Mat_b21
{
    float rot[12];
    Vec3_b21 pos;
    float w;
};

struct Obj_4a9df0
{
    Mat_b21 mat;
    char pad40[0x54 - 0x40];
    unsigned int flags;
    char pad58[0x64 - 0x58];
    void *model;
    char pad68[0x90 - 0x68];
    short glow;
    char pad92[0xe0 - 0x92];
    Mat_b21 saved;
};

extern char g_570021[];
float FUN_4493e0();
void FUN_40f180(Vec3_b21 *, Vec3_b21 *, float, Vec3_b21 *, float);
void FUN_449640(Vec3_b21 *, Mat_b21 *);
void FUN_40f480(Vec3_b21 *, Vec3_b21 *, Vec3_b21 *, float);
void FUN_409f30();
void FUN_40a2d0(Vec3_b21 *);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_4044a0();
void FUN_4044e0(int);
void FUN_405360(void *, int, int, int, int, int);
void FUN_4044c0();
void FUN_40a010();

void FUN_4a9df0(Obj_4a9df0 *o)
{
    if ((o->flags & 2) || !(o->flags & 1))
        return;
    float t = FUN_4493e0();
    Vec3_b21 a = o->mat.pos;
    Vec3_b21 rot;
    Vec3_b21 b = o->saved.pos;
    Vec3_b21 rot2;
    FUN_40f180(&a, &a, t, &b, 1.0f - t);
    FUN_449640(&rot, &o->mat);
    FUN_449640(&rot2, &o->saved);
    FUN_40f480(&rot, &rot2, &rot, t);
    FUN_409f30();
    FUN_40a2d0(&a);
    FUN_40a410(rot.y);
    FUN_40a3e0(rot.x);
    FUN_40a440(rot.z);
    o->saved = o->mat;
    FUN_4044a0();
    if (o->model == g_570021)
        FUN_4044e0(9);
    else
        FUN_4044e0(8);
    if (o->glow)
        FUN_405360(o->model, 0, 0, 0, -1, 1);
    else
        FUN_405360(o->model, 0, 0, 0, -1, 0);
    FUN_4044c0();
    FUN_40a010();
}

KEEP_FUNCTION(FUN_4a9df0)
