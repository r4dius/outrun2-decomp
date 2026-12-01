// flags: /O2 /Ob1 /Gy /arch:SSE
#include "matching.h"
#include <string.h>

struct Ghost_7f2038
{
    int used;
    char pad4[0x24 - 4];
    int id;
    char pad28[0x38 - 0x28];
};

struct Timer_7f1a08
{
    int used;
    char pad4[0x14 - 4];
    int target;
    short slot;
    char pad1a[2];
};

struct Stage_7f2548
{
    unsigned char flag;
    char pad1[3];
    int kind;
    int ids[5];
    int f1c;
    char pad20[0x38 - 0x20];
    int f38;
    int f3c;
    char done;
    char pad41[3];
};

extern int g_7f1c94;
extern int g_7f23dc;
extern int g_7f1cac;
extern int g_7f23c4;
extern int g_7f1c80;
extern Ghost_7f2038 g_7f2038[16];
extern int g_7f8b20;
extern int g_7f8b24;
extern int g_7f1c64;
extern int g_7f1994;
extern int g_7f8b28;
extern short g_7f8b2c;
extern int g_7f8b30;
extern int g_7f2988;
extern float g_7f1c38;
extern float g_7f1c40;
extern int g_7f8b4c;
extern int g_7f8b50;
extern int g_7f8b54;
extern int g_7f8b58;
extern short g_7f8b5c;
extern int g_7f8b60;
extern int g_7f8b64;
extern float g_7f8b6c;
extern float g_7f8b70;
extern short g_7f8bb4;
extern short g_7f8bb6;
extern int g_7f8b68;
extern int g_7f1978;
extern int g_7f8afc;
extern int g_7f19f8;
extern Timer_7f1a08 g_7f1a08[20];
extern int g_7f1c54[4];
extern int g_7f1c3c;
extern short g_7f1ca8;
extern short g_7f1c5a;
extern int g_7f24b8;
extern int g_7f24bc;
extern Stage_7f2548 g_7f2548_s45e0f0[15];
extern int g_7f8b34;
void FUN_45c010();
void FUN_45db70();
void FUN_45e050();

// NONMATCHING: 3052 hoists the -1 constant into ebp before the first ghost loop; EXE stores it as an immediate there and loads ebp after the loop
void FUN_45e0f0()
{
    g_7f1c94 = 0;
    g_7f23dc = 0;
    g_7f1cac = 0;
    g_7f23c4 = 0;
    g_7f1c80 = 0;
    for (int i = 0; i < 16; i++)
    {
        g_7f2038[i].used = 0;
        g_7f2038[i].id = -1;
    }
    g_7f8b20 = 0;
    g_7f8b24 = 0;
    g_7f1c64 = 0;
    g_7f1994 = 0;
    g_7f8b28 = 0;
    g_7f8b2c = 0;
    g_7f8b30 = 0;
    g_7f2988 = 0;
    g_7f1c38 = 0.0f;
    g_7f1c40 = 0.0f;
    g_7f8b4c = 0;
    g_7f8b50 = 0;
    g_7f8b54 = -1;
    g_7f8b58 = -1;
    g_7f8b5c = 0;
    g_7f8b60 = 0;
    g_7f8b64 = 0;
    g_7f8b6c = 0.0f;
    g_7f8b70 = 0.0f;
    g_7f8bb4 = 0;
    g_7f8bb6 = 0;
    g_7f8b68 = -1;
    FUN_45c010();
    g_7f1978 = 0;
    g_7f8afc = 0;
    g_7f19f8 = 0;
    for (int j = 0; j < 20; j++)
    {
        g_7f1a08[j].used = 0;
        g_7f1a08[j].target = -1;
        g_7f1a08[j].slot = -1;
    }
    memset(g_7f1c54, 0, sizeof(g_7f1c54));
    g_7f1c3c = 0;
    g_7f1ca8 = 0;
    g_7f1c5a = -1;
    FUN_45db70();
    FUN_45e050();
    g_7f24b8 = 0;
    g_7f24bc = 0;
    for (int k = 0; k < 15; k++)
    {
        Stage_7f2548 *s = &g_7f2548_s45e0f0[k];
        memset(s, 0, sizeof(Stage_7f2548));
        s->kind = 0x29;
        s->ids[0] = -1;
        s->ids[1] = -1;
        s->ids[2] = -1;
        s->ids[3] = -1;
        s->ids[4] = -1;
        s->flag = 0xff;
        memset(&s->f38, 0, 8);
        s->f1c = 0;
        s->done = 0;
    }
    g_7f8b34 = 0;
}

KEEP_FUNCTION(FUN_45e0f0)

struct Rank_46f990
{
    int team;
    int pad4;
    short pos;
    short pad;
    int key;
};

struct Car_4791b0
{
    char pad[0x5c];
    Rank_46f990 rank;
    char pad6c[0x184 - 0x6c];
    Rank_46f990 lap_rank;
    char pad194[0x32a - 0x194];
    unsigned char passes;
    char pad32b;
    signed char streak;
    char pad32d[0xc5c - 0x32d];
    unsigned int status;
};

struct Entry_4791b0
{
    Car_4791b0 *car;
    char pad[0x38];
};

struct Net_7f9460
{
    int FUN_55a930();
};

extern int g_680ad8;
extern int g_680ad4;
extern Car_4791b0 *g_799d18_c4791b0;
extern Entry_4791b0 g_799b38_e4791b0[];
extern unsigned char g_79fb48[];
extern Net_7f9460 g_7f9460_n4791b0;
int FUN_46f990(Rank_46f990 *, Rank_46f990 *);
unsigned short FUN_43d470(int);

void FUN_4791b0()
{
    Car_4791b0 *me = g_799d18_c4791b0;
    for (int i = 0; i < g_680ad8; i++)
    {
        int idx;
        if (g_7f9460_n4791b0.FUN_55a930())
            idx = g_680ad4 + i + 8;
        else
            idx = i + 8;
        if ((g_79fb48[idx] & 3) != 2)
            continue;
        Car_4791b0 *c = g_799b38_e4791b0[idx].car;
        if (me == c)
            continue;
        Rank_46f990 *cr = &c->rank;
        Rank_46f990 *mr = &me->rank;
        int d = FUN_46f990(mr, cr);
        if (d >= 1 || d <= -1)
            c->status &= ~8;
        if (c->status & 2)
        {
            if (FUN_46f990(&me->lap_rank, &c->lap_rank) >= 1)
                continue;
            if (FUN_46f990(mr, cr) < 1)
                continue;
            if (mr->team && me->rank.pos > 0x3c && me->rank.pos <= FUN_43d470(cr->team) - 5)
            {
                if (!((me->rank.pad4 == 100 && c->rank.pad4 == 100) || (me->rank.pad4 == 101 && c->rank.pad4 == 101)))
                    continue;
            }
            c->status |= 8;
            if (me->passes < 0xff)
                me->passes++;
            if (me->streak < 0x7f)
                me->streak++;
            c->status &= ~2;
        }
        else
        {
            if (FUN_46f990(&me->lap_rank, &c->lap_rank) <= -1)
                continue;
            if (FUN_46f990(mr, cr) > -1)
                continue;
            if (me->passes > 0)
                me->passes--;
            c->status |= 2;
        }
    }
}

KEEP_FUNCTION(FUN_4791b0)

struct Vec3_b30
{
    float x, y, z;
};

struct Spark_46db60
{
    int id;
    Vec3_b30 local[2];
    char pad1c[0x28 - 0x1c];
    Vec3_b30 world[2];
    char pad40[0x4c - 0x40];
    int shown[2];
    char pad54[0x58 - 0x54];
    short age;
    char pad5a[2];
};

struct Car_46db60
{
    char pad[0xb0];
    char matrix[0xc5c - 0xb0];
    unsigned int status;
};

struct Entry_46db60
{
    Car_46db60 *car;
    char pad[0x38];
};

extern Entry_46db60 g_799b38_e46db60[32];
extern Vec3_b30 g_5b3dc0[2];
extern int g_8037b4;
extern Spark_46db60 g_8037c8[32];
int FUN_45c440();
Spark_46db60 *FUN_46db10();
void FUN_409f90(void *);
void FUN_40a7d0(Vec3_b30 *, Vec3_b30 *);
void FUN_40a010();

void FUN_46db60()
{
    int count = 0;
    if (FUN_45c440() != 0xb)
        return;
    Entry_46db60 *e;
    int id;
    for (id = 9, e = &g_799b38_e46db60[9]; (int)e < (int)&g_799b38_e46db60[32]; e++, id++)
    {
        if ((g_79fb48[id] & 3) != 2)
            continue;
        Car_46db60 *c = e->car;
        if (c->status & 0x20000)
            continue;
        Spark_46db60 *s = FUN_46db10();
        if (!s)
            continue;
        s->id = id;
        for (int k = 0; k < 2; k++)
        {
            s->local[k] = g_5b3dc0[k];
            s->shown[k] = 1;
        }
        c->status |= 0x20000;
    }
    int n = g_8037b4;
    for (int j = 0; j < 32; j++)
    {
        Spark_46db60 *s = &g_8037c8[j];
        int sid = s->id;
        if (sid == 0x19a)
            continue;
        if ((g_79fb48[sid] & 3) == 2)
        {
            int visible = 0;
            FUN_409f90(g_799b38_e46db60[sid].car->matrix);
            for (int k = 0; k < 2; k++)
            {
                if (s->shown[k])
                {
                    FUN_40a7d0(&s->world[k], &s->local[k]);
                    visible++;
                }
            }
            FUN_40a010();
            if (!visible)
            {
                g_8037b4--;
                s->id = 0x19a;
            }
            s->age++;
            if (++count >= n)
                return;
        }
        else
        {
            g_8037b4--;
            s->id = 0x19a;
        }
    }
}

KEEP_FUNCTION(FUN_46db60)
