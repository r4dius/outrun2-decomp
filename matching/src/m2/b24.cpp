#include "matching.h"

struct Vec3_b24
{
    float x, y, z;
};

struct Me_4ace40
{
    char pad[0x260];
    unsigned short last;
};

struct Car_4ace40
{
    int id;
    char pad4[0x14 - 4];
    Vec3_b24 pos;
    char pad20[0x2c - 0x20];
    short rx;
    short ry;
    short rz;
    char pad32[0xf0 - 0x32];
    char matrix[0x16c - 0xf0];
    Vec3_b24 prev_pos;
    int pad178;
    short prev_rx;
    short prev_ry;
    short prev_rz;
    char pad182[0x260 - 0x182];
    unsigned short last;
    char pad262[0x2d8 - 0x262];
    Vec3_b24 vel;
    Vec3_b24 acc;
    char pad2f0[0xb68 - 0x2f0];
    float shade;
    char padb6c[0xc2c - 0xb6c];
    short gear;
    short prev_gear;
    char padc30[0x1034 - 0xc30];
    Vec3_b24 prev_acc;
    Vec3_b24 prev_vel;
};

extern Me_4ace40 *g_799d18_m4ace40;
int FUN_467e30(Car_4ace40 *, int);
void FUN_4401d0(int);
void FUN_4a2650(Car_4ace40 *);
void FUN_40a060(void *);
int FUN_466250(int);

void FUN_4ace40(Car_4ace40 *car)
{
    Me_4ace40 *me = g_799d18_m4ace40;
    car->prev_pos = car->pos;
    car->prev_rx = car->rx;
    car->prev_ry = car->ry;
    car->prev_rz = car->rz;
    car->prev_vel = car->vel;
    car->prev_acc = car->acc;
    int slot = car->id - 9;
    car->prev_gear = car->gear;
    if (!FUN_467e30(car, slot))
        FUN_4401d0(car->id);
    FUN_4a2650(car);
    FUN_40a060(car->matrix);
    if (FUN_466250(slot) == 2)
    {
        if (car->last - me->last <= 2)
        {
            if (car->shade > 0.25f)
            {
                car->shade -= 0.0066445181f;
                if (0.25f > car->shade)
                    car->shade = 0.25f;
            }
            else
                car->shade = 0.25f;
        }
        else
        {
            if (0.75f > car->shade)
            {
                car->shade += 0.0066445181f;
                if (car->shade > 0.75f)
                    car->shade = 0.75f;
            }
            else
                car->shade = 0.75f;
        }
    }
    else
        car->shade = 0.25f;
}

KEEP_FUNCTION(FUN_4ace40)

struct Race_83637c
{
    char pad[0x20];
    int mode;
    char pad24[0x38 - 0x24];
    int low;
    int high;
};

struct Stats_47da80
{
    char pad[0x98];
    int total;
};

struct Car_495c20
{
    char pad[0xc36];
    unsigned char place;
};

extern Race_83637c *g_83637c;
extern int g_67e6b0;
extern int g_836388;
extern float g_67e72c[4];
int FUN_4774a0();
Stats_47da80 *FUN_47da80();

int FUN_4774a0_o();
// NONMATCHING: EXE keeps g_83637c in esi for the whole function (push esi first); 3052 uses ecx and reloads
void FUN_495c20(Car_495c20 *car)
{
    switch ((&g_83637c[0]) ? g_83637c[0].mode : 0)
    {
    case 0:
    {
        int left = 6 - car->place;
        g_67e6b0 = left > 0 ? left : 0;
        if (car->place == FUN_4774a0_o() - 1)
            g_67e6b0 = 0;
        break;
    }
    case 1:
    {
        int left = 6 - car->place;
        g_67e6b0 = left > 0 ? left : 0;
        break;
    }
    case 2:
    case 3:
    {
        int total = FUN_47da80()->total;
        if (g_836388 > total)
        {
            g_67e6b0 = 4;
            if (g_836388 > g_83637c->high)
                g_67e6b0 = 6;
            else if (g_836388 > g_83637c->low)
                g_67e6b0 = 5;
            break;
        }
        float ratio = (float)g_836388 / (float)total;
        for (int i = 0; i < 4; i++)
        {
            if (g_67e72c[i] > ratio)
            {
                g_67e6b0 = i;
                break;
            }
        }
        break;
    }
    case 6:
    {
        int score = (g_836388 + 5) / 6;
        if (score > g_83637c[0].high)
            g_67e6b0 = 6;
        else
            g_67e6b0 = (score > g_83637c[0].low) + 4;
        if (car->place == FUN_4774a0_o() - 1)
            g_67e6b0 = 0;
        break;
    }
    }
}

KEEP_FUNCTION(FUN_495c20)

void FUN_494a70(Vec3_b24 *, Vec3_b24 *, Vec3_b24 *, Vec3_b24 *, Vec3_b24 *, Vec3_b24 *, Vec3_b24 *);
float FUN_40f140(Vec3_b24 *, Vec3_b24 *);
void FUN_40f080(Vec3_b24 *, Vec3_b24 *, float);
extern float g_67d94c;
extern float g_67d950;

// NONMATCHING: EXE reads g_67d94c/g_67d950 into a stack temp before each FUN_40f140 call and fmuls the temp; 3052 fmuls the global after the call
void FUN_4951d0(Vec3_b24 *out, Vec3_b24 *q, Vec3_b24 *b, Vec3_b24 *a, Vec3_b24 *c, Vec3_b24 *d)
{
    Vec3_b24 n0[4];
    Vec3_b24 n1[4];
    FUN_494a70(n0, n1, q, b, a, c, d);
    float k = g_67d94c;
    float len = FUN_40f140(&q[0], &q[1]) * k;
    FUN_40f080(&out[0], &n0[0], len);
    FUN_40f080(&out[1], &n0[1], len);
    k = g_67d94c;
    len = FUN_40f140(&q[3], &q[2]) * k;
    FUN_40f080(&out[2], &n0[3], len);
    FUN_40f080(&out[3], &n0[2], len);
    k = g_67d950;
    len = FUN_40f140(&q[0], &q[3]) * k;
    FUN_40f080(&out[4], &n1[0], len);
    FUN_40f080(&out[5], &n1[3], len);
    k = g_67d950;
    len = FUN_40f140(&q[1], &q[2]) * k;
    FUN_40f080(&out[6], &n1[1], len);
    FUN_40f080(&out[7], &n1[2], len);
}

KEEP_FUNCTION(FUN_4951d0)


struct Rect_492520
{
    int x0, y0, x1, y1;
};

struct Item_989330
{
    char pad[0x10];
    Rect_492520 rect;
    char pad20[0x30 - 0x20];
};

struct Elem_492520
{
    char pad[0x18];
    Rect_492520 rect;
};

extern int g_98a5f0;
extern Item_989330 g_989330[];
extern void *g_7d68ac_v492520;
int FUN_454800(void *, void *, int, int);

struct Panel_492520
{
    char pad[0x4898];
    void *items[100];
    void *groups[100];
    Elem_492520 *elems[100];
    Rect_492520 rects[100];
    int count;

    void FUN_492410(Rect_492520, void **, Elem_492520 **);
    void FUN_491f80(Rect_492520, void **);
    void FUN_492520(char refresh, int mode);
};

// NONMATCHING: EXE tail-merges the two FUN_454800 calls and walks the second loop from &items[j]; 3052 keeps both calls and walks elems
void Panel_492520::FUN_492520(char refresh, int mode)
{
    int n;
    if (refresh)
    {
        for (int i = 0; i < g_98a5f0; i++)
        {
            items[i] = &g_989330[i];
            rects[i] = g_989330[i].rect;
            FUN_492410(g_989330[i].rect, &groups[i], &elems[i]);
        }
        return;
    }
    if (g_7d68ac_v492520)
    {
        switch (mode)
        {
        case 0:
            n = FUN_454800(elems, groups, 3, 0);
            break;
        case 1:
            n = FUN_454800(elems, groups, 4, 0);
            break;
        }
    }
    else
        n = 0;
    count = n;
    for (int j = 0; j < n; j++)
    {
        rects[j] = elems[j]->rect;
        FUN_491f80(elems[j]->rect, &items[j]);
    }
}

KEEP_METHOD(void, Panel_492520, FUN_492520, (char, int))

struct Me_49d2f0
{
    char pad[0x5c];
    int state;
    char pad60[4];
    short progress;
    char pad66[2];
    int course;
};

extern int g_780258;
extern Me_49d2f0 *g_799d18_m49d2f0;
extern int g_7c24c0;
extern short g_8367b0;
extern short g_8367bc;
int FUN_4b99d0(Me_49d2f0 *);
void FUN_4b9770(Me_49d2f0 *, int, int, int);
short FUN_44dd60(int, int);
int FUN_44dc70(int, int, int);
int FUN_44c940(int);
void FUN_450600(int);
void FUN_44fe30(int);
void FUN_44fe50(int);
void FUN_450110(int);
void FUN_450140(int);
void FUN_44fef0(int);
void FUN_450230(int);
void FUN_43f900(int);
float FUN_401070(int);
void FUN_42e020(int, float, int);
void FUN_401030(int);
void FUN_49a650();
void FUN_4871a0(int);

void FUN_49d2f0()
{
    int mode = g_780258;
    Me_49d2f0 *me = g_799d18_m49d2f0;
    FUN_4b9770(me, 0, -FUN_4b99d0(me), -1);
    short total = FUN_44dd60(me->course, 1) + FUN_44dd60(me->course, 0);
    short pos;
    if (me->state == 0)
        pos = me->progress;
    else
        pos = FUN_44dd60(me->course, 0) + me->progress;
    float frac = 1.0f - (float)pos / (float)total;
    if (0.0f > frac)
        frac = 0.0f;
    int t = (int)(FUN_44dc70(mode, me->course, g_7c24c0) * frac) + 60;
    if (FUN_44c940(me->course) == 4)
        t += 600;
    if (t < 1200)
    {
        FUN_450600(1200 - t);
        t = 1200;
    }
    else
        FUN_450600(0);
    FUN_44fe30(t + 600);
    FUN_44fe50(0);
    FUN_450110(0);
    FUN_450140(0);
    FUN_44fef0(0);
    FUN_450230(0);
    FUN_43f900(0xf0);
    g_8367b0++;
    g_8367bc = 300;
    FUN_42e020(0, FUN_401070(0), 0x3c);
    FUN_401030(1);
    FUN_49a650();
    FUN_4871a0(7);
}

KEEP_FUNCTION(FUN_49d2f0)
