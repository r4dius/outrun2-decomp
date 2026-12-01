// Game functions of the m3 share (batch fx).
#include "matching.h"

struct Vec3_m3fx
{
    float x, y, z;
};

struct Setup_m3fx
{
    short w0[7];
    short first[7];
    short second[7];
    short rest[14];
};

struct Player_m3fx
{
    int id;
    char pad4[4];
    signed char color;
    char pad9[7];
    Setup_m3fx setup;
    char pad56[0xe];
    short w64;
    short w66;
    char pad68[0xc];
    float bonus;
    char pad78;
    unsigned char hits;
    unsigned short marks[3];
    int voice[6];
    unsigned char lo;
    unsigned char hi;
    unsigned char count;
};

struct Car_m3fx
{
    char pad0[8];
    int state;
    char padc[0x18];
    int grade;
    float score;
    float extra;
    char pad30[4];
    int points;
    char pad38[0x20];
    Player_m3fx *player;
    float a;
    float b;
};

struct Speedo_m3fx
{
    char pad0[0x14];
    Vec3_m3fx pos;
    char pad20[0x3c];
    char f5c[8];
    short dist;
    char pad66[0x28e];
    int f2f4;
    char pad2f8[0x874];
    char bb6c;
    char padb6d[0x1a7];
    int kind;
    int lane;
};

struct Slot_m3fx
{
    Speedo_m3fx *obj;
    char pad4[0x38];
};
extern Slot_m3fx g_799b38[];
extern unsigned char g_79fb48[];
extern int g_5e5ee0[];
extern int g_5e5e98[];
extern unsigned short g_5e5f70[];
extern unsigned short g_5e5f58[];
extern unsigned short g_8572b8;
extern unsigned short g_8572b4;
extern float g_6addc4;

struct Race_m3fx
{
    void FUN_4fc460(int);
    void FUN_4fe6c0(int, int, float, int, int);
    float FUN_4ff610(float, float);
    char pad0[0x80];
    Car_m3fx *car;
    char pad84[0x194 - 0x84];
    int f194;
    char pad198[4];
    int f19c;
    char pad1a0[0x758c - 0x1a0];
    int lost;
    int gained;
    char pad7594[0x75f4 - 0x7594];
    int f75f4;
    char pad75f8[0x7644 - 0x75f8];
    int f7644;
    char pad7648[0x18];
    Speedo_m3fx *speedo;
};

Setup_m3fx *FUN_4f0030(void *, int);
void FUN_4ef870(Setup_m3fx *);
void FUN_424940(unsigned int);
void FUN_45bd30(int, int, int);
void FUN_4401d0(int);
float FUN_40f140(const Vec3_m3fx *, const Vec3_m3fx *);

struct Hook_510020
{
    char pad0[4];
    Race_m3fx *race;
    int id;
    char padc[4];
    int f10;
    int seen[2];
    unsigned char cur;
    unsigned char prev;
    unsigned char ticks;
    char pad1f[0x19];
    int misses;
    int f3c;
    int color;

    void FUN_521930();
    void FUN_50fd40();
    void FUN_50fd80(Car_m3fx *);
    void FUN_50fee0(int);
    void FUN_510020();
};

// NONMATCHING: object loop exits on the slot pointer with a signed compare (jl) in the EXE (ours jb; an index loop changes register use); 16-bit counter increment and call cleanup merging also differ
void Hook_510020::FUN_510020()
{
    FUN_521930();
    Race_m3fx *r = race;
    if (!r)
        return;
    Car_m3fx *car = r->car;
    if (!car)
        return;
    Player_m3fx *p = car->player;
    if (!p || !r->speedo || p->id != id)
        return;
    if (++ticks > 30)
        ticks = 0;
    if (car->state == 1)
    {
        color = p->color;
        f3c = 3;
        misses = 0;
        FUN_50fd40();
        cur = 0;
        prev = 0;
        p->hits = 0;
        f10 = 0;
        seen[0] = 0;
        seen[1] = 0;
        FUN_50fd80(car);
        FUN_50fee0(cur);
        race->f7644 = 1;
        p->setup = *FUN_4f0030(race->speedo->f5c, 0);
        int i;
        for (i = 0; i < 7; i++)
        {
            if (p->w64 == -1)
                p->setup.first[i] = 0x6e;
            else
                p->setup.first[i] = p->w64;
            p->setup.second[i] = p->setup.first[i];
        }
        FUN_4ef870(&p->setup);
        race->f19c = 1;
        if (p->w66 == -1)
            race->FUN_4fc460(5);
        else
            race->FUN_4fc460(p->w66);
        FUN_45bd30(g_5e5ee0[p->voice[cur] + color * 3], 0x3c, 0xb);
        prev = cur;
        race->FUN_4fe6c0(g_5e5e98[p->voice[prev] + color * 3], 0, 0.5f, 1, 0);
    }
    else if (car->state == 3)
    {
        r->f194 = 1;
        p->bonus = g_6addc4 / (float)p->lo;
    }
    else if (car->state == 4)
    {
        int i;
        Slot_m3fx *s;
        for (i = 9, s = &g_799b38[9]; s < &g_799b38[0x29]; s++, i++)
        {
            if ((g_79fb48[i] & 3) != 2)
                continue;
            Speedo_m3fx *o = s->obj;
            Speedo_m3fx *me = race->speedo;
            int near = 4.0f > (float)(me->dist - o->dist) && 3.0f > FUN_40f140(&o->pos, &me->pos);
            if ((o->bb6c && !o->f2f4) || near)
            {
                unsigned short n = g_8572b8 + 1;
                g_8572b8 = n;
                unsigned short k;
                if (n % 4)
                    k = (g_8572b4 + n) % 2;
                else
                {
                    g_8572b4 = (unsigned short)(g_8572b4 + 1) % 4;
                    k = g_8572b4 + 2;
                }
                if (o->kind == 2 && o->lane == p->voice[cur])
                {
                    car->score += p->bonus;
                    race->gained = 1;
                    p->hits++;
                    FUN_45bd30(g_5e5f70[k + p->color % 2 * 6], 0x1e, 9);
                    misses = 0;
                    FUN_4401d0(i);
                }
                else
                {
                    car->extra += p->bonus * 0.5f;
                    race->lost = 1;
                    FUN_45bd30(g_5e5f58[k + p->color % 2 * 6], 0x1e, 9);
                    FUN_4401d0(i);
                }
            }
            else if (o->dist < race->speedo->dist)
            {
                FUN_4401d0(i);
                if (misses > 4)
                {
                    misses = 0;
                    FUN_45bd30(0x1c5, 0x3c, 9);
                }
                misses++;
            }
        }
        int j;
        for (j = 0; j < p->count - 1; j++)
        {
            if (!seen[j] && race->speedo->dist > p->marks[j + 1] - 0x87)
                FUN_50fee0(j + 1);
        }
        for (j = 0; j < p->count; j++)
        {
            if (race->speedo->dist > p->marks[j] - 15 && j > prev)
            {
                prev = j;
                race->FUN_4fe6c0(g_5e5e98[p->voice[prev] + color * 3], 0, 0.5f, 0, 0);
            }
            if (race->speedo->dist > p->marks[j] && j > cur)
            {
                cur = j;
                race->f75f4 = 1;
                FUN_424940(g_5e5ee0[p->voice[cur] + color * 3]);
            }
        }
    }
    else if (car->state == 5)
    {
        r->f19c = 0;
        FUN_4ef870(0);
        if (car->grade == 6)
        {
            int bonus = 0;
            if (p->hits > p->lo)
            {
                if (p->hits < p->hi)
                    bonus = (int)((float)(p->hits - p->lo) / (float)(p->hi - p->lo) * 30.0f);
                else
                    bonus = (p->hits - p->hi + 6) * 5;
            }
            car->points += bonus + (int)(race->FUN_4ff610(car->a, car->b) * 40.0f);
        }
    }
}
KEEP_METHOD(void, Hook_510020, FUN_510020, ())
