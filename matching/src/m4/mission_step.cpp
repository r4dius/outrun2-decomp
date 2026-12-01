// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
#include "matching.h"
// Coast 2 Coast mission transition: loads the next mission's resources step
// by step while the loading lock is held.

struct Info_44cf00
{
    void *f0;
    int f4;
    char pad8[0x4];
    int fc;
    int f10;
    char pad14[0x1c];
    int f30;
    int f34;
    char pad38[0x28];
    void *f60;
};

struct Pose_44cf00
{
    char pad0[0x80];
    float pos[3];
    float rx;
    float ry;
    float rz;
};

struct Mission_44cf00
{
    char pad0[0x4];
    int key;
    char pad8[0xc];
    Pose_44cf00 *pose;
    Info_44cf00 *info;
    char pad1c[0x8];
    int f24;
    int f28;
    int a;
    int b;
    char pad34[0x34];
    int f68;
};

struct Model_44cf00
{
    int id;
    char pad4[0xc];
};

struct Menu_44cf00
{
    int FUN_55a930();
};

extern int g_7d2e80;
extern int g_7d2e88;
extern int g_7d2e84;
extern int g_780258;
extern char g_7d33d0;
extern Mission_44cf00 *g_7d3188;
extern int g_7d3170;
extern int g_7d31d8;
extern int g_7d2e78;
extern int g_7d2e60;
extern int g_7d31e0;
extern void *g_7d3174;
extern int g_7d3064;
extern int g_7d33ac;
extern char g_7d2da0[];
extern char g_7d3190[];
extern char g_7d3178[];
extern const char g_5a42f4[];
extern Model_44cf00 g_5d4fd8[];
extern Menu_44cf00 g_7f9460;

void FUN_440d10(int);
int FUN_440d30();
void FUN_448990(int id);
void FUN_43de50(int i);
void FUN_4f11b0(int i);
void FUN_4f0600(int i);
void FUN_46fc30(int);
char FUN_4957f0();
bool FUN_48b310();
char FUN_495490();
int FUN_44b730();
int FUN_46c500();
void FUN_448ad0(int id, int v);
int FUN_448980();
int FUN_43dba0_s(const void *name, int v);
int FUN_4f10d0(int start, int idx);
int FUN_4f0430(int file, int slot);
int FUN_45aee0();
int FUN_46fe50(int player, int arg);
void FUN_4f0d10(int i);
void FUN_4efd20(int a, int b);
void FUN_440d90();
int FUN_44c9a0();
int FUN_44c9c0();
void FUN_44ca00();
int FUN_450300();
void FUN_450310();
int FUN_44c940(int key);
void FUN_46c360(int v);
void FUN_409f90(void *m);
void FUN_40a2d0(const float *v);
void FUN_40a410(float angle);
void FUN_40a3e0(float angle);
void FUN_40a440(float angle);
void FUN_40a0d0(void *m);
void FUN_449640(void *out, void *m);
void FUN_40a010();

struct Lock_44cf00
{
    Lock_44cf00(int v)
    {
        FUN_440d10(v);
    }
    ~Lock_44cf00()
    {
        FUN_440d30();
    }
};

static __forceinline bool Ready_44cf00()
{
    return g_780258 == 3 || g_780258 == 4 || FUN_4957f0() || FUN_48b310() || FUN_495490() ||
           (FUN_44b730() && FUN_46c500());
}

static __forceinline bool Done_44cf00()
{
    if (g_7d33d0)
        return true;
    if (g_7d3188->a == -1 && g_7d3188->b == -1)
    {
        g_7d33d0 = 1;
        return true;
    }
    return false;
}

// NONMATCHING: 0.76: the EXE keeps the constant 1 in ebx (lock argument, pushes, flag store) and lays out the mission-id choice of state 7 differently
void FUN_44cf00()
{
    Lock_44cf00 lock(1);
    if (g_7d2e80 != 20)
        return;
    switch (g_7d2e88)
    {
    case 1:
        FUN_448990(g_7d3170);
        FUN_448990(g_7d31d8);
        FUN_448990(g_7d2e78);
        g_7d2e88 = 3;
        break;
    case 3:
        FUN_448990(g_7d2e60);
        g_7d2e88 = 4;
        break;
    case 4:
        FUN_43de50(1);
        FUN_4f11b0(1);
        FUN_4f0600(1);
        if (Done_44cf00())
            FUN_46fc30(1);
        g_7d2e88 = g_7d3188->info->f4 == 0x223 ? 20 : 7;
        break;
    case 7:
    {
        FUN_409f90(g_7d2da0);
        FUN_40a2d0(g_7d3188->pose->pos);
        FUN_40a410(g_7d3188->pose->ry);
        FUN_40a3e0(g_7d3188->pose->rx);
        FUN_40a440(g_7d3188->pose->rz);
        FUN_40a0d0(g_7d3190);
        FUN_449640(g_7d3178, g_7d3190);
        FUN_40a010();
        int id;
        if (Ready_44cf00() && (g_7d3188->a != -1 || g_7d3188->b != -1))
            id = g_7d3188->info->f10;
        else
            id = g_7d3188->info->f4;
        g_7d2e78 = id;
        g_7d31e0 = 0x67;
        g_7d3174 = g_7d3188->info->f0;
        g_7d2e60 = (int)g_7d3188->info->f60;
        FUN_448ad0(id, 2);
        FUN_448ad0(g_7d2e60, 2);
        g_7d2e88 = 11;
        break;
    }
    case 11:
        if (FUN_448980())
        {
            g_7d2e88 = 8;
            g_7d3064 = 0;
        }
        break;
    case 8:
    {
        const void *name;
        if (Ready_44cf00() && !Done_44cf00())
            name = g_5a42f4;
        else
            name = (const void *)g_7d3188->info->fc;
        if (FUN_43dba0_s(name, 1))
            break;
        g_7d2e88 = 14;
        Done_44cf00();
    }
    case 14:
        if (FUN_4f10d0(g_7d3188->info->f30, 1))
            break;
        if (FUN_4f0430(g_7d3188->info->f34, 1))
            break;
        if (g_7d3188->a == -1 && g_7d3188->b == -1)
        {
            if (!FUN_45aee0())
                break;
            if (FUN_46fe50(1, 10))
                break;
        }
        else if (!g_7d2e84)
        {
            if (FUN_46fe50(1, 0))
                break;
            g_7d2e84 = 1;
        }
        FUN_4f0d10(1);
        g_7d2e88 = 15;
        break;
    case 15:
        if (g_7d3188->f68)
            FUN_4efd20(g_7d3188->f68, 1);
        g_7d2e88 = 18;
        FUN_440d90();
        break;
    case 18:
        g_7d3170 = g_5d4fd8[FUN_44c9a0()].id;
        g_7d31d8 = g_5d4fd8[FUN_44c9c0()].id;
        FUN_448ad0(g_7d3170, 2);
        FUN_448ad0(g_7d31d8, 2);
        g_7d2e88 = 19;
        break;
    case 19:
        if (FUN_448980())
        {
            FUN_44ca00();
            g_7d2e88 = 20;
        }
        break;
    default:
        if (FUN_450300())
        {
            FUN_450310();
            g_7d33ac = FUN_44c940(g_7d3188->key);
            g_7d2e88 = 1;
            if (g_7f9460.FUN_55a930())
            {
                if (g_7d3188->f24 != -1 && g_7d3188->f28 == -1)
                    FUN_46c360(1);
                else
                    FUN_46c360(0);
            }
        }
        break;
    }
}
KEEP_FUNCTION(FUN_44cf00)
