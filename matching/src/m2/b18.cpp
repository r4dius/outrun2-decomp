#include "matching.h"
#include <stdio.h>

struct Timer_7f1930
{
    char pad[0x10];
    short left;
};

struct Hud_7f1888
{
    char pad[0x4e];
    char flash;
};

struct Rules_7dece0
{
    char pad[0x17];
    unsigned char laps;
};

extern int g_7df34c;
extern int g_7df1ac;
extern Hud_7f1888 *g_7f1888;
extern Timer_7f1930 *g_7f1930;
extern Timer_7f1930 *g_7f1884;
extern short g_7df198;
extern char g_7df10f;
extern Rules_7dece0 *g_7dece0;
void FUN_458a60();
int FUN_4536f0(int);
int FUN_455680();
int FUN_453720(int);
int FUN_4553a0();
int FUN_455480();
int FUN_455420();
int FUN_455350();

// NONMATCHING: EXE keeps constant 1 as immediates and reloads g_7df1ac after storing it; 3052 caches 1 in ebx
int FUN_45a920()
{
    if (!g_7df34c)
        return 1;
    if (g_7df1ac)
        return 1;
    FUN_458a60();
    if (FUN_4536f0(1) || FUN_4536f0(4))
        g_7f1888->flash = 1;
    else
        g_7f1888->flash = 0;
    if (g_7f1930 == g_7f1884)
    {
        g_7df198--;
        if (FUN_455680())
            g_7df198 -= g_7df198 % 60;
        if (g_7df10f == 1 && FUN_453720(2) > 0x80 && g_7df198 > 5)
            g_7df198 = 5;
        if (FUN_4553a0() == g_7dece0->laps && !FUN_455480() && !FUN_455420() && (g_7df198 <= 0 || !FUN_455350()))
        {
            g_7df1ac = 1;
            g_7df198 = 0;
            return g_7df1ac;
        }
    }
    else if (g_7f1930->left <= 0)
        g_7df1ac = 1;
    return g_7df1ac;
}

KEEP_FUNCTION(FUN_45a920)

extern float *g_64deec;

void FUN_46c5b0(float x, int keep, int, int *count, int *in0, int *in1, float *t1, int *in2, float *t2)
{
    *count = 0;
    float *th = g_64deec;
    if (x >= th[0])
    {
        *in0 = 1;
        (*count)++;
    }
    else
        *in0 = 0;
    if (x >= th[1])
    {
        *in1 = 1;
        *t1 = (x - th[1]) / (th[2] - th[1]);
        if (*t1 < 0.1f)
            *t1 = 0.1f;
        else if (*t1 > 1.0f)
            *t1 = 1.0f;
        (*count)++;
    }
    else
    {
        *in1 = 0;
        *t1 = 0.0f;
    }
    if (x >= th[2])
    {
        *in2 = 1;
        (*count)++;
        *t1 = 1.0f;
        *t2 = (x - th[2]) / (1.0f - th[2]);
        if (*t2 < 0.1f)
            *t2 = 0.1f;
        else if (*t2 > 1.0f)
            *t2 = 1.0f;
    }
    else
    {
        *in2 = 0;
        *t2 = 0.0f;
    }
    if (keep == 0 && th[2] > x)
    {
        *in0 = 1;
        *in1 = 1;
        if (0.5f > *t1)
            *t1 = 0.5f;
    }
}

KEEP_FUNCTION(FUN_46c5b0)

struct Racer_80fb00
{
    char pad[0x6c];
    int busy;
    char pad70;
    unsigned char flags;
    char pad72[2];
    unsigned char lap;
    char pad75;
    unsigned char slot;
    char pad77[0x98 - 0x77];
    int countdown;
    int streak;
};

extern int g_80fb04;
extern Racer_80fb00 *g_80fb00;
extern int g_80fb2c;
char FUN_4957f0();
int FUN_495b20();
void FUN_496230(Racer_80fb00 *);
void FUN_495a20();
void FUN_450230(int);
void FUN_495810(int);
void FUN_495840(int);
void FUN_477430(Racer_80fb00 *);

// NONMATCHING: EXE iterates with esi = &g_80fb00[i].countdown (+0x98), hoists g_80fb00 and places case 3/2 after case 6
void FUN_477b60()
{
    for (int i = 0; i < g_80fb04; i++)
    {
        Racer_80fb00 *r = &g_80fb00[i];
        if (!FUN_4957f0())
            continue;
        int mode = FUN_495b20();
        switch (mode)
        {
        case 6:
            if (r->lap == g_80fb2c - 1)
            {
                if (r->countdown > 0)
                    r->countdown--;
                if (r->countdown == 0)
                {
                    FUN_496230(r);
                    if (g_80fb2c == 2)
                    {
                        FUN_495a20();
                        FUN_450230(1);
                        FUN_495810(1);
                        FUN_495840(r->slot);
                    }
                    FUN_477430(r);
                }
            }
            break;
        case 3:
            if (!(r->flags & 1))
                continue;
            goto bonus;
        case 2:
            if (!(r->flags & 2))
                continue;
        bonus:
            if (r->busy)
                continue;
            if (r->flags & 8)
                r->countdown += 20;
            else
                r->countdown += 10;
            continue;
        }
        if (mode == 6 || mode == 1)
        {
            int streak = r->streak;
            if (r->lap == g_80fb2c - 1)
            {
                if (++streak >= 600)
                    streak = 600;
            }
            else
            {
                streak--;
                if (streak > 0)
                    streak = streak;
                else
                    streak = 0;
            }
            r->streak = streak;
        }
    }
}

KEEP_FUNCTION(FUN_477b60)

struct Spot_479a70
{
    int block;
    int f4;
    short line;
};

struct Point_479a70
{
    char pad[4];
    short x;
    short z;
    char pad8;
    unsigned char flags;
};

struct Seg_479a70
{
    short magic;
};

struct Seg_804480
{
    char data[0x1030];
};

struct Seg_80a670
{
    char data[0x70c];
};

extern Seg_804480 g_804480[];
extern Seg_80a670 g_80a670[];
Seg_479a70 *FUN_4700d0(int, int, int);
void FUN_46ffc0(void *, float *);

struct Vec3_479a70
{
    float x, y, z;
};

// NONMATCHING: EXE keeps x/z in xmm3/xmm4 across FUN_4700d0/FUN_46ffc0 calls (IPRA); ours spills
int FUN_479a70(Vec3_479a70 *ref, Spot_479a70 *spot, char side, char side2)
{
    int s = side;
    Seg_479a70 *seg;
    float out[4];
    if (spot->block == 0)
    {
        if (s >= 6)
            seg = 0;
        else
            seg = (Seg_479a70 *)&g_804480[s];
    }
    else
        seg = (Seg_479a70 *)&g_80a670[s];
    if (seg->magic != 0x4f53)
        return 0;
    int at = spot->line * 6;
    Point_479a70 *p = (Point_479a70 *)((char *)seg + at);
    float x = (float)p->x * 0.00024414062f * 1000.0f;
    float z = (float)p->z * 0.00024414062f * 1000.0f;
    if (p->flags & 0x80)
        return 0;
    int ok = 1;
    seg = FUN_4700d0(spot->block, 0, side2);
    if (seg->magic != 0x4f53)
        return 1;
    FUN_46ffc0((char *)seg + at + 4, out);
    if (1.1920929e-07f >= out[3])
        return 1;
    float dz = z - ref->z;
    float dx = x - ref->x;
    float ez = out[2] - ref->z;
    float ex = out[0] - ref->x;
    if (dz * dz + dx * dx > ez * ez + ex * ex)
        ok = 0;
    return ok;
}

KEEP_FUNCTION(FUN_479a70)

struct Mode_535ef0
{
    char pad[0x208];
    unsigned int low : 5;
    unsigned int kind : 3;
};

struct Game_4035f0
{
    Mode_535ef0 *FUN_535ef0();
};

Game_4035f0 *FUN_4035f0();
extern char g_84b0f6;
extern char g_84b20e;
extern char g_7d68bc;

int __stdcall FUN_48fb40(int kind, char alt, char hidden)
{
    switch (kind)
    {
    case 0:
        if (hidden)
            return 0x2a5;
        if (g_84b0f6 == 1 && FUN_4035f0()->FUN_535ef0()->kind == 4)
            return g_84b20e ? 0x297 : 0x2b2;
        return 0x2a6;
    case 1:
        return 0x2a8;
    case 2:
        return 0x2a6;
    case 3:
        return alt ? 0x2a5 : 0x47f;
    case 4:
        return 0x2a9;
    case 5:
        return 0x2aa;
    case 6:
        if (g_84b20e && FUN_4035f0()->FUN_535ef0()->kind == 4 && g_84b0f6 == 1)
            return 0x2b2;
        return 0x47f;
    case 7:
        return 0x2b3;
    case 8:
        return 0x2b5;
    case 9:
        return 0x2b4;
    case 10:
        return g_7d68bc ? 0x47f : 0x2b2;
    }
    return -1;
}

KEEP_FUNCTION(FUN_48fb40)

struct Player_490810
{
    char name[0x80];
    char seen;
    char pad81[0x88 - 0x81];
};

struct Group_490810
{
    char pad[8];
    int type;
    char padc[0x18 - 0xc];
    int count;
    char pad1c[4];
    Player_490810 players[1];
};

struct Session_490810
{
    char pad[0x14];
    int count;
    Group_490810 *groups[16];
    Group_490810 *local;
    Group_490810 *host;
};

struct Net_659930
{
    unsigned char FUN_56ee70();
};

extern Net_659930 g_659930_n490810;
extern int g_7dd130;
extern Player_490810 g_7dcbe0_p490810[];
extern Session_490810 *g_7d68ac_s490810;

void FUN_490810()
{
    char line[0x100];
    if (!(g_659930_n490810.FUN_56ee70() & 2) && !(g_659930_n490810.FUN_56ee70() & 1))
        return;
    for (int i = g_7dd130 - 1; i >= 0; i--)
    {
        Player_490810 *p = &g_7dcbe0_p490810[i];
        if (!p->seen)
        {
            sprintf(line, "%s %s", p->name, "Net_PlayerLeft");
            p->seen = 1;
            return;
        }
    }
    for (int j = 0; j < g_7d68ac_s490810->count; j++)
    {
        Group_490810 *g = g_7d68ac_s490810->groups[j];
        if (g == g_7d68ac_s490810->local || g == g_7d68ac_s490810->host)
            continue;
        if (g->type == 0 || g->type == 7)
            continue;
        for (int k = 0; k < g->count; k++)
        {
            if (!g->players[k].seen)
            {
                sprintf(line, "%s %s", g->players[k].name, "Net_PlayerJoined");
                g->players[k].seen = 1;
                return;
            }
        }
    }
}

KEEP_FUNCTION(FUN_490810)
