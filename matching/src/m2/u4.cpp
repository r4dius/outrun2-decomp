#include "matching.h"

struct Car_4763d0
{
    int id;
    unsigned int flags;
    unsigned int flags8;
    unsigned int fc;
    char pad10[0xb64 - 0x10];
    short wb64;
    char padb66[0xb72 - 0xb66];
    short wb72;
    char padb74[0xbd0 - 0xb74];
    float grip;
    char padbd4[0xc36 - 0xbd4];
    unsigned char rank;
    unsigned char rank2;
    char padc38[0xc3c - 0xc38];
    int fc3c;
    char padc40[0xc5c - 0xc40];
    unsigned int state;
};

struct Me_4763d0
{
    char pad[7];
    unsigned char team;
    char pad8[0x260 - 8];
    unsigned short progress;
};

struct Entry_4763d0
{
    Car_4763d0 *car;
    char pad[0x38];
};

struct Racer_4763d0
{
    char pad[0x20];
    float grip;
    char pad24[0x3c - 0x24];
    int best_lap;
    float best;
    char pad44[0x4c - 0x44];
    int id;
    int ahead;
    int f54;
    int f58;
    char pad5c[0x71 - 0x5c];
    unsigned char bits;
    char pad72[2];
    unsigned char place;
    char pad75[0xa0 - 0x75];
};

extern Racer_4763d0 *g_80fb00;
extern int g_80fb04;
extern Entry_4763d0 g_799b38_e4763d0[];
extern int g_800d98;
extern int g_80a5a0;
void FUN_440200(int);

void FUN_4763d0(int id)
{
    Racer_4763d0 *r = g_80fb00;
    if (!r)
        return;
    int n = g_80fb04;
    for (int i = 0; i < n; i++, r++)
    {
        if (r->id == id)
        {
            Me_4763d0 *me = (Me_4763d0 *)g_799b38_e4763d0[8].car;
            int gap = r->best_lap - me->progress;
            Car_4763d0 *c = g_799b38_e4763d0[id].car;
            r->ahead = gap > 0;
            r->grip = c->grip;
            if (c->fc & 0x40000)
            {
                c->fc3c = 0x19a;
                c->fc &= ~0x40000;
            }
            r->id = -1;
            FUN_440200(id);
            g_800d98 = 0;
            g_80a5a0 = 0;
            return;
        }
    }
}

void FUN_47d970();

// NONMATCHING: the EXE keeps g_80fb00 across FUN_4763d0 (whole-program mod/ref); 3052 reloads it.
void FUN_47da40()
{
    for (int i = 0; i < g_80fb04; i++)
    {
        int id = g_80fb00[i].id;
        if (id != -1)
            FUN_4763d0(id);
    }
    FUN_47d970();
}

KEEP_FUNCTION(FUN_47da40)

void FUN_477430(Racer_4763d0 *r)
{
    int id = r->id;
    r->f54 = 0;
    r->f58 = 1;
    if (id != -1)
        FUN_4763d0(id);
    Car_4763d0 *me = g_799b38_e4763d0[8].car;
    if (r->place < me->rank)
        me->rank--;
    for (int i = 0; i < g_80fb04; i++)
    {
        Racer_4763d0 *o = &g_80fb00[i];
        if (r->place < o->place)
            o->place--;
    }
}

KEEP_FUNCTION(FUN_477430)

extern char g_800d28;
extern char g_800d52;
extern unsigned char g_79fb48[];
extern Entry_4763d0 g_79a2b8_end[];
extern int g_80fb14;
void FUN_4401d0(int);

// NONMATCHING: 3052 spills the out flag and orders the counters differently.
void FUN_478340()
{
    Me_4763d0 *me = (Me_4763d0 *)g_799b38_e4763d0[8].car;
    g_800d28 = 0;
    g_800d52 = 0;
    int i = 8;
    for (Entry_4763d0 *e = &g_799b38_e4763d0[8]; e < &g_799b38_e4763d0[32]; e++, i++)
    {
        Car_4763d0 *c = e->car;
        if ((g_79fb48[i] & 3) != 2)
            continue;
        if (c->flags & 1)
            continue;
        if (c->flags8 & 1)
            continue;
        if (c->state & 1)
        {
            if (c->wb64 > 0)
                continue;
            int out = (c->flags >> 5) & 1;
            if (out)
                c->flags8 &= ~0x40000000;
            if (out && g_80fb14)
                FUN_4763d0(c->id);
            else
                FUN_4401d0(i);
            c->state &= ~0x4001;
        }
        else if (c->flags & 0x20)
            g_800d28++;
        else
        {
            int team = me->team & 3;
            if (team == 2 || team == ((c->flags >> 24) & 3))
                g_800d52++;
        }
    }
}

KEEP_FUNCTION(FUN_478340)

struct Tune_64def0
{
    char pad[0x18];
    float rank_gain;
    float boost_gain;
};

extern Tune_64def0 *g_64def0;
float FUN_4a6cf0(Car_4763d0 *);
void FUN_46c6e0();
char FUN_4957f0();
bool FUN_4960a0(Car_4763d0 *);

// NONMATCHING: draft; FUN_46c6e0 takes the car in esi and needs its other callers defined.
void FUN_477090(Racer_4763d0 *r)
{
    Car_4763d0 *c = g_799b38_e4763d0[r->id].car;
    if (c->flags8 & 1)
    {
        FUN_4763d0(c->id);
        return;
    }
    float t = FUN_4a6cf0(c);
    float v = t - (int)t + ((Me_4763d0 *)c)->progress;
    if (v >= r->best)
    {
        r->best = v;
        r->best_lap = ((Me_4763d0 *)c)->progress;
    }
    signed char d = c->rank - c->rank2;
    Tune_64def0 *tn = g_64def0;
    if (d && (c->flags & 0x20) && g_80fb14)
    {
        float x = d * tn->rank_gain + c->grip;
        if (x > 1.0f)
            x = 1.0f;
        else if (x < 0.0f)
            x = 0.0f;
        c->grip = x;
        FUN_46c6e0();
    }
    if (c->wb72 > 0 && (c->flags & 0x20) && g_80fb14)
    {
        float x = tn->boost_gain + c->grip;
        if (x > 1.0f)
            x = 1.0f;
        else if (x < 0.0f)
            x = 0.0f;
        c->grip = x;
        FUN_46c6e0();
    }
    r->grip = c->grip;
    r->bits = (r->bits & ~2) | (((c->fc >> 20) & 1) << 1);
    r->bits = (r->bits & ~1) | ((c->fc >> 18) & 1);
    r->bits = (r->bits & ~4) | (((c->fc >> 25) & 1) << 2);
    if (FUN_4957f0())
    {
        if (FUN_4960a0(c))
            r->bits |= 8;
        else
            r->bits &= ~8;
    }
}

KEEP_FUNCTION(FUN_477090)
