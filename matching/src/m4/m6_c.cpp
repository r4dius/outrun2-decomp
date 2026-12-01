// Race HUD: lap times, gear display and hint sounds.
#include "matching.h"
#include <string.h>

struct Slot_44f920
{
    int used;
    int data[11];
};

extern Slot_44f920 g_7d34d0_slots[8];

// NONMATCHING: the EXE keeps the loop unrotated (test at the top); ours rotates it
Slot_44f920 *FUN_44f920()
{
    Slot_44f920 *s;
    for (s = g_7d34d0_slots; s < &g_7d34d0_slots[8]; s++)
    {
        if (!s->used)
        {
            memset(s, 0, sizeof(*s));
            s->used = 1;
            return s;
        }
    }
    return 0;
}

// NONMATCHING: the EXE keeps the search loop unrotated (test at the top); ours rotates it
void FUN_44f950(Slot_44f920 *p)
{
    Slot_44f920 *s;
    for (s = g_7d34d0_slots; s < &g_7d34d0_slots[8]; s++)
    {
        if (s == p)
        {
            if (s)
            {
                p->used = 0;
                memset(p, 0, sizeof(*p));
            }
            return;
        }
    }
}

void FUN_440cd0(int *handle);
int FUN_423bd0(int handle);

void FUN_44fbe0(Slot_44f920 *s)
{
    if (!s || !s->used)
        return;
    switch (s->data[0])
    {
    case 1:
    case 2:
        if (s->data[4])
            FUN_440cd0(&s->data[4]);
    case 4:
        if (s->data[4])
            FUN_440cd0(&s->data[4]);
        s->data[8] = 0;
        s->data[9] = 0;
        if (s->data[1])
            FUN_423bd0(s->data[1]);
        break;
    }
    FUN_44f950(s);
}
KEEP_FUNCTION(FUN_44fbe0)

struct Task_830bf0
{
    int state;

    void FUN_48f8e0();
};

extern Task_830bf0 g_830bf0_task[1];
extern char g_830c00;

struct Obj_453da0
{
    int f0;
    char b4;

    void FUN_453da0();
};

void Obj_453da0::FUN_453da0()
{
    b4 = 1;
    g_830c00 = 1;
    g_830bf0_task[0].FUN_48f8e0();
    g_830bf0_task[0].state = 1;
}
KEEP_METHOD(void, Obj_453da0, FUN_453da0, ())

struct Item_453dc0
{
    void FUN_4f4580();
};

struct List_453dc0
{
    char pad0[0x14];
    int count;
    Item_453dc0 *items[1];

    void FUN_453dc0();
};

void List_453dc0::FUN_453dc0()
{
    int i;
    for (i = 0; i < count; i++)
        items[i]->FUN_4f4580();
}
KEEP_METHOD(void, List_453dc0, FUN_453dc0, ())

extern int g_78024c;
extern int g_8448a8;
int FUN_428320(int, int, int);
void FUN_4285a0(int index);

struct Car_4bb890
{
    char pad0[0x68];
    int view;
    char pad6c[0x102c - 0x6c];
    float progress;
};

// NONMATCHING: register for the view field (eax in the EXE)
void FUN_4bb890(Car_4bb890 *c)
{
    int course = g_78024c;
    int h;
    if (course < 0)
        return;
    if (course > 1 && course != 4)
        return;
    h = g_8448a8;
    if (!c->view)
    {
        if (c->progress >= 0.65f && h < 0)
            g_8448a8 = h = FUN_428320(0x2b0000, 0, 0);
        if (c->progress >= 0.72f && h >= 0)
        {
            FUN_4285a0(h);
            h = -1;
            g_8448a8 = h;
        }
    }
    if (c->view == 1)
    {
        if (c->progress >= 0.7f && h < 0)
            g_8448a8 = h = FUN_428320(0x2b0000, 0, 0);
        if (c->progress >= 0.75f && h >= 0)
        {
            FUN_4285a0(h);
            g_8448a8 = -1;
        }
    }
}

struct Time_4ba2c0
{
    unsigned int total;
    unsigned short h;
    unsigned short m;
    unsigned short s;
    unsigned short ms;
    char neg;
    char pad[3];
};

extern Time_4ba2c0 g_844710_lap[];
extern Time_4ba2c0 g_844780_diff[];
unsigned int FUN_47fbd0(int, int, int);
void FUN_449ac0(unsigned short *h, unsigned short *m, unsigned short *s, unsigned short *ms, unsigned int t);

// NONMATCHING: LTCG passes three parameters in registers; the EXE keeps a on the stack (only lap in eax, car in ecx)
void FUN_4ba2c0(int a, unsigned int best, int lap, int car)
{
    unsigned int t = FUN_47fbd0(car, a, lap);
    g_844710_lap[lap].total = t;
    g_844710_lap[lap].neg = 0;
    FUN_449ac0(&g_844710_lap[lap].h, &g_844710_lap[lap].m, &g_844710_lap[lap].s, &g_844710_lap[lap].ms, t);
    if (t)
    {
        if (best >= t)
        {
            g_844780_diff[lap].total = best - t;
            g_844780_diff[lap].neg = 0;
        }
        else
        {
            g_844780_diff[lap].total = t - best;
            g_844780_diff[lap].neg = 1;
        }
        FUN_449ac0(&g_844780_diff[lap].h, &g_844780_diff[lap].m, &g_844780_diff[lap].s, &g_844780_diff[lap].ms,
            g_844780_diff[lap].total);
    }
    else
    {
        g_844780_diff[lap].total = 0;
        g_844780_diff[lap].ms = 0;
        g_844780_diff[lap].s = 0;
        g_844780_diff[lap].m = 0;
        g_844780_diff[lap].h = 0;
        g_844780_diff[lap].neg = 0;
    }
}

struct Info_4b9010
{
    char pad0[0x10a0];
    unsigned int laps;
};

struct Car_4b9010
{
    char pad0[0x13];
    char b13;
    char pad14[0x48 - 0x14];
    unsigned int f48;
    char pad4c[0x208 - 0x4c];
    unsigned int lap;
    char pad20c[0x2b4 - 0x20c];
    Info_4b9010 *info;
};

extern int g_5c6da8[];
void FUN_429530(int id, float x, float y, int a, int b);
void FUN_42d280(int, int, int, int, float, int);
char FUN_40ecb0_c();
void FUN_42d5f0(int, int, int, float, int, int);

void FUN_4b9010(Car_4b9010 *c)
{
    unsigned int n;
    if (c->lap < 1)
        n = 1;
    else if (c->lap > 6)
        n = 6;
    else
        n = c->lap;
    if (c->info->laps == 5)
        FUN_429530(0x2c00a1, 0.0f, 0.0f, 8, 0);
    else
        FUN_429530(0x2c00a2, 0.0f, 0.0f, 8, 0);
    FUN_429530(g_5c6da8[n], 0.0f, 0.0f, 9, 0);
    if (c->b13 == 1)
    {
        FUN_42d280(0x2c00d3, 0x95, 0x132, 0, 4.0f, -1);
        FUN_42d280(0x2c0115, 0x95, 0x146, 0, 4.0f, -1);
        if ((FUN_40ecb0_c() & 8) && c->f48 > 0x1edc && c->lap < c->info->laps)
            FUN_42d5f0(0x30002, 0x28, 0x12, 5.0f, -1, 0x8000);
    }
}

struct Mat_4b8f30
{
    float m[16];
};

Mat_4b8f30 *__stdcall FUN_4393a6(Mat_4b8f30 *out, float x, float y, float z);
void FUN_4289b0_m(int, int, Mat_4b8f30 *, int);
extern int g_5c6c00[];
extern const float g_5a29e0;

struct Car_4b8f30
{
    char pad0[0x11];
    char kind;
    char pad12[0x20c - 0x12];
    unsigned int rpm;
};

void FUN_4b8f30(Car_4b8f30 *c)
{
    Mat_4b8f30 m;
    int angle;
    char kind = c->kind;
    m.m[1] = m.m[2] = m.m[3] = m.m[4] = m.m[6] = m.m[7] = m.m[8] = m.m[9] = m.m[11] = m.m[12] = m.m[13] = m.m[14] = 0.0f;
    m.m[0] = m.m[5] = m.m[10] = m.m[15] = 1.0f;
    FUN_4393a6(&m, -219.0f, 127.0f, 0.0f);
    angle = (int)((float)c->rpm * g_5a29e0 * 180.0f);
    if (angle >= 0xb4)
        angle = 0xb3;
    FUN_4289b0_m(g_5c6c00[kind], 2, &m, angle);
}
