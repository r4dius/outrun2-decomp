#include "matching.h"

struct Vec3_b17
{
    float x, y, z;
};

void FUN_43d130(int, int, float *, float *, float *, float *);
void FUN_43d1d0(int, int, Vec3_b17 *, Vec3_b17 *, Vec3_b17 *, Vec3_b17 *);
void FUN_40efa0(Vec3_b17 *, Vec3_b17 *, Vec3_b17 *);
float FUN_40f0e0(Vec3_b17 *);

struct Car_4a45f0
{
    char pad[0x14];
    Vec3_b17 pos;
    char pad20[0x58 - 0x20];
    float blend;
    int key;
    char pad60[0x1f4 - 0x60];
    unsigned int timer;
    char pad1f8[0x230 - 0x1f8];
    int id;
};

void FUN_4a45f0(Car_4a45f0 *car)
{
    int id = car->id;
    if (id == -1)
    {
        car->blend = 1.0f;
        return;
    }
    float best = 100000.0f;
    int key = car->key;
    Vec3_b17 pos = car->pos;
    Vec3_b17 diff;
    float values[4];
    Vec3_b17 points[4];
    int sel = 0;
    FUN_43d130(id, key, &values[0], &values[1], &values[2], &values[3]);
    FUN_43d1d0(id, key, &points[0], &points[1], &points[2], &points[3]);
    for (int i = 0; i < 4; i++)
    {
        FUN_40efa0(&diff, &points[i], &pos);
        float len = FUN_40f0e0(&diff);
        if (best > len)
        {
            best = len;
            sel = i;
        }
    }
    float v = values[sel];
    float delta = v - car->blend;
    if (car->timer > 200)
        car->blend = v;
    else
        car->blend += delta * 0.4f;
}

KEEP_FUNCTION(FUN_4a45f0)

extern int g_836d08;
extern int g_780258;
extern int g_8367ac;
int FUN_42df90();
int FUN_4299a0();
int FUN_43f960();
void FUN_440110(int, int);
void FUN_4b7630();
int FUN_4bfb20();
void FUN_43f8c0(int);
int FUN_450240();
int FUN_4aef20();
int FUN_43fa90();
int FUN_43f980();
void FUN_43f990(int);

static __forceinline void PlayMusic_49a800()
{
    if (g_780258 == 3 || g_780258 == 4)
        FUN_43f8c0(0x1b);
    if (FUN_450240() - 1 == 0 || (g_780258 == 0 && g_8367ac))
        FUN_43f8c0(0x1a);
    else
        FUN_43f8c0(0x1b);
}

void FUN_49a800()
{
    switch (g_836d08)
    {
    case 0:
        if (!FUN_42df90() || !FUN_4299a0())
            break;
        FUN_440110(0x188, FUN_43f960() ? 0x50 : 0x15);
        FUN_4b7630();
        g_836d08++;
    case 1:
        if (FUN_4bfb20())
            PlayMusic_49a800();
        if (!FUN_4aef20())
            break;
        g_836d08++;
    case 2:
        if (FUN_43fa90() || FUN_4bfb20())
            PlayMusic_49a800();
        break;
    }
    if (FUN_43f980())
        FUN_43f990(0x1d);
}

KEEP_FUNCTION(FUN_49a800)

extern int g_83db18;
void FUN_4f2470();
int FUN_427700(int);
void FUN_42deb0(int, int);
void FUN_429920(int, int);
void FUN_448ab0();
int FUN_448b90();
void FUN_40ed70();

bool FUN_49e580()
{
    switch (g_83db18)
    {
    case 0:
        FUN_4f2470();
        g_83db18 = 1;
    case 1:
        if (FUN_427700(0x45a7))
            return false;
        if (FUN_427700(0xaa4))
            return false;
        if (FUN_427700(0x4ba8))
            return false;
        g_83db18 = 2;
    case 2:
        FUN_42deb0(0x2c, 8);
        FUN_42deb0(0x33, 8);
        FUN_42deb0(0x48, 8);
        g_83db18 = 3;
    case 3:
        if (!FUN_42df90())
            return false;
        FUN_429920(0x2c, 8);
        FUN_429920(0x33, 8);
        FUN_429920(0x48, 8);
        FUN_448ab0();
        g_83db18 = 4;
    case 4:
        if (!FUN_4299a0())
            return false;
        if (FUN_448b90())
            return false;
        g_83db18 = 5;
    case 5:
        FUN_40ed70();
        g_83db18 = 6;
    case 6:
        return true;
    }
    return false;
}

KEEP_FUNCTION(FUN_49e580)

extern int g_836658[15];
extern int g_836640[5];
extern float g_8366c4;
extern void *g_83669c;
extern char g_5c1e00[];
extern short g_836630;
extern short g_836698;
extern int g_8366e8;
extern float g_8366cc;
extern float g_8366c8;
extern int g_8366d0;
extern float g_8366d4;
extern float g_8366dc;
extern float g_8366d8;
extern int g_8366e0;
extern int g_8366a0;
extern int g_836694;
extern int g_836654;
extern int g_8366a4;
extern int g_836638;
extern char g_67ee3a;
extern int g_83670c;

// NONMATCHING: EXE copies -1 into edx for the 15-entry table and stores its last entry late; 3052 uses eax
void FUN_4970f0()
{
    for (int i = 0; i < 15; i++)
        g_836658[i] = -1;
    g_8366c4 = 520.0f;
    g_83669c = g_5c1e00;
    g_836630 = 0;
    g_836698 = 0;
    for (int j = 0; j < 5; j++)
        g_836640[j] = -1;
    g_8366e8 = 0;
    g_8366cc = -20.0f;
    g_8366c8 = 3.0f;
    g_8366d0 = 0;
    g_8366d4 = 500.0f;
    g_8366dc = -20.0f;
    g_8366d8 = 3.0f;
    g_8366e0 = 0;
    g_8366a0 = 0;
    g_836694 = -1;
    g_836654 = 0;
    g_8366a4 = 0;
    g_836638 = 0;
    g_67ee3a = 1;
    g_83670c = 0;
}

KEEP_FUNCTION(FUN_4970f0)

struct Spot_470240
{
    int block;
    int f4;
    short line;
    signed char side;
    char padb;
    int fc;
};

struct Hit_470240
{
    Vec3_b17 pos;
    float w;
    int f10;
};

bool FUN_470120(int, int, int, int, Hit_470240 *);
unsigned short FUN_43d470(int);
int FUN_44bdd0();
int FUN_44c940(int);
char FUN_44be00();
int FUN_44be50(int);
int FUN_451350(int);

int FUN_46fe70(Spot_470240 *spot, short step)
{
    int ok = 1;
    unsigned short len = FUN_43d470(spot->block);
    if ((spot->line += step) < 0)
        spot->line = 0;
    if (spot->line <= len)
        return 1;
    char lap = FUN_44c940(FUN_44bdd0());
    char last = FUN_44be00();
    if (spot->block == 0)
    {
        spot->block = 1;
        if (spot->side >= 6)
            spot->side -= 6;
        if (lap > last)
            ok = 0;
    }
    else
    {
        spot->block = 0;
        if (!FUN_44be50(0))
            ok = 0;
        int fork = FUN_451350(FUN_44c940(spot->fc));
        spot->fc = FUN_44bdd0();
        if (spot->side <= 2)
        {
            if (fork == 0)
                spot->side += 3;
            else
                ok = 0;
        }
        else if (spot->side <= 5)
        {
            if (fork == 1)
                spot->side -= 3;
            else
                ok = 0;
        }
        else if (spot->side <= 8)
        {
            if (fork == 0)
                spot->side -= 6;
            else
                ok = 0;
        }
        else
        {
            if (fork == 1)
                spot->side -= 6;
            else
                ok = 0;
        }
    }
    spot->line -= len + 1;
    return ok;
}

KEEP_FUNCTION(FUN_46fe70)
void *FUN_44bed0(int);
void FUN_409f90(void *);
void FUN_40a170(void *);
void FUN_40a7d0(Vec3_b17 *, Vec3_b17 *);
void FUN_40a010();
void FUN_449800(Vec3_b17 *, Vec3_b17 *);

int FUN_470240(Spot_470240 *spot, int target, Vec3_b17 *out, Vec3_b17 *dir, float *w)
{
    Vec3_b17 d;
    Spot_470240 next;
    Hit_470240 a;
    Hit_470240 b;
    if (!FUN_470120(spot->block, target, spot->side, spot->line, &a))
        return 0;
    next = *spot;
    FUN_46fe70(&next, 1);
    if (!FUN_470120(next.block, target, next.side, next.line, &b))
        return 0;
    FUN_409f90(FUN_44bed0(spot->block));
    FUN_40a7d0(&a.pos, &a.pos);
    if (spot->block != next.block)
        FUN_40a170(FUN_44bed0(next.block));
    FUN_40a7d0(&b.pos, &b.pos);
    FUN_40a010();
    FUN_40efa0(&d, &a.pos, &b.pos);
    FUN_449800(dir, &d);
    *out = a.pos;
    *w = a.w;
    return 1;
}

KEEP_FUNCTION(FUN_470240)

void FUN_494a70(Vec3_b17 *n0, Vec3_b17 *n1, Vec3_b17 *q, Vec3_b17 *b, Vec3_b17 *a, Vec3_b17 *c, Vec3_b17 *d)
{
    if (a)
    {
        FUN_40efa0(&n1[0], &q[3], &a[0]);
        FUN_40efa0(&n1[1], &q[2], &a[1]);
    }
    else
    {
        FUN_40efa0(&n1[0], &q[3], &q[0]);
        FUN_40efa0(&n1[1], &q[2], &q[1]);
    }
    if (b)
    {
        FUN_40efa0(&n1[2], &b[2], &q[1]);
        FUN_40efa0(&n1[3], &b[3], &q[0]);
    }
    else
    {
        FUN_40efa0(&n1[2], &q[2], &q[1]);
        FUN_40efa0(&n1[3], &q[3], &q[0]);
    }
    if (c)
    {
        FUN_40efa0(&n0[0], &q[1], &c[0]);
        FUN_40efa0(&n0[3], &q[2], &c[3]);
    }
    else
    {
        FUN_40efa0(&n0[0], &q[1], &q[0]);
        FUN_40efa0(&n0[3], &q[2], &q[3]);
    }
    if (d)
    {
        FUN_40efa0(&n0[1], &d[1], &q[0]);
        FUN_40efa0(&n0[2], &d[2], &q[3]);
    }
    else
    {
        FUN_40efa0(&n0[1], &q[1], &q[0]);
        FUN_40efa0(&n0[2], &q[2], &q[3]);
    }
}

KEEP_FUNCTION(FUN_494a70)

struct Me_4a8c60
{
    char pad[0x14];
    Vec3_b17 pos;
    char pad20[0x5c - 0x20];
    int state;
    char pad60[0x68 - 0x60];
    int area;
};

struct Cam_4a8c60
{
    char pad[0xf8];
    Vec3_b17 eye;
};

struct Obj_4a8c60
{
    char pad[0x40];
    Vec3_b17 pos;
    char pad4c[0x54 - 0x4c];
    unsigned int flags;
    char pad58[0x74 - 0x58];
    int active;
    float fade;
};

extern Me_4a8c60 *g_799d18_m4a8c60;
extern Cam_4a8c60 *g_79f574_c4a8c60;
extern Vec3_b17 g_5c4014;
void *FUN_44bea0();
void FUN_40a240();
void FUN_40ef10(Vec3_b17 *, Vec3_b17 *);
void FUN_40a2d0(Vec3_b17 *);
void FUN_40a250(Vec3_b17 *);
void FUN_409f30();
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_40a0d0(void *);
int FUN_44dc50(int);

void FUN_4a8c60(Obj_4a8c60 *o)
{
    Me_4a8c60 *me = g_799d18_m4a8c60;
    Vec3_b17 r;
    Vec3_b17 v;
    Vec3_b17 d;
    FUN_409f90(FUN_44bea0());
    FUN_40a240();
    FUN_40a7d0(&v, &me->pos);
    FUN_40ef10(&v, &g_5c4014);
    FUN_40a170(FUN_44bea0());
    FUN_40a2d0(&v);
    FUN_40a250(&o->pos);
    FUN_40a010();
    FUN_40efa0(&d, &g_79f574_c4a8c60->eye, &o->pos);
    FUN_449800(&r, &d);
    FUN_409f30();
    FUN_40a2d0(&o->pos);
    FUN_40a410(r.y);
    FUN_40a3e0(r.x);
    FUN_40a440(r.z);
    FUN_40a0d0(o);
    FUN_40a010();
    o->flags |= 1;
    o->active = 0;
    if (me->state == 0 && FUN_44dc50(me->area) == 0x1c)
        o->active = 1;
    if (o->active == 1)
    {
        if (1.0f > o->fade)
            o->fade = o->fade + 0.033333335f;
        else
            o->fade = 1.0f;
    }
}

KEEP_FUNCTION(FUN_4a8c60)

extern int g_830c34;
extern char g_659951;
void FUN_49e4d0(int);
const char *FUN_465eb0(int);
int FUN_47f110();
void FUN_492690(int, const char *, int, int);

struct Sound_48fc70
{
    void FUN_4459f0(int);
};

Sound_48fc70 *FUN_4035f0();

bool __stdcall FUN_48fc70(int flag)
{
    const char *text;
    if (g_830c34 == 6)
    {
        g_659951 = 0;
        FUN_49e4d0(0x46);
        return false;
    }
    switch (g_830c34)
    {
    case 1:
        text = FUN_465eb0(0x441);
        break;
    case 3:
        if (FUN_47f110() == 1)
            text = FUN_465eb0(0x435);
        else
            text = FUN_465eb0(0x26b);
        break;
    case 2:
        if ((char)flag)
            text = FUN_465eb0(0x46b);
        else
            text = FUN_465eb0(0x26c);
        break;
    case 4:
        if (FUN_47f110() == 1)
            text = FUN_465eb0(0x437);
        else
            text = FUN_465eb0(0x436);
        break;
    case 5:
        text = FUN_465eb0(0x483);
        break;
    case 7:
        text = FUN_465eb0(0x479);
        break;
    default:
        text = (const char *)flag;
        break;
    }
    FUN_492690(0x18, text, -1, 10);
    FUN_4035f0()->FUN_4459f0(0);
    return true;
}

KEEP_FUNCTION(FUN_48fc70)

struct Info_4a60d0
{
    char pad[8];
    float length;
};

struct State_4a60d0
{
    int v[4];
};

struct Car_4a60d0
{
    char pad[0x11];
    signed char course;
    char pad12[0x14 - 0x12];
    Vec3_b17 pos;
    char pad20[0x2c - 0x20];
    short rx;
    short ry;
    short rz;
    char pad32[0x40 - 0x32];
    short turn_a;
    char pad42[2];
    short turn_b;
    char pad46[0x5c - 0x46];
    State_4a60d0 state;
    char pad6c[0x16c - 0x6c];
    Vec3_b17 prev_pos;
    int pad178;
    short prev_rx;
    short prev_ry;
    short prev_rz;
    char pad182[2];
    State_4a60d0 prev_state;
    char pad194[0x1c4 - 0x194];
    float speed;
    char pad1c8[0x2d8 - 0x1c8];
    Vec3_b17 vel;
    Vec3_b17 acc;
    char pad2f0[0x1034 - 0x2f0];
    Vec3_b17 prev_acc;
    Vec3_b17 prev_vel;
};

void FUN_457db0(Car_4a60d0 *);
Info_4a60d0 *FUN_4866c0(int);
short __stdcall FUN_4493b0(float);
void FUN_4a4010(Car_4a60d0 *);
void FUN_504e70(Car_4a60d0 *);
void FUN_4a2400(Car_4a60d0 *);
void FUN_4a2650(Car_4a60d0 *);
void FUN_4a2910(Car_4a60d0 *);
void FUN_4a2ee0(Car_4a60d0 *);

void FUN_4a60d0(Car_4a60d0 *car)
{
    car->prev_pos = car->pos;
    car->prev_rx = car->rx;
    car->prev_ry = car->ry;
    car->prev_rz = car->rz;
    car->prev_state = car->state;
    car->prev_vel = car->vel;
    car->prev_acc = car->acc;
    FUN_457db0(car);
    Info_4a60d0 *info = FUN_4866c0(car->course);
    car->turn_a += FUN_4493b0(car->speed / info->length * 10430.378f);
    car->turn_b += FUN_4493b0(car->speed / info->length * 10430.378f);
    FUN_4a4010(car);
    FUN_504e70(car);
    FUN_4a2400(car);
    FUN_4a2650(car);
    FUN_4a2910(car);
    FUN_4a2ee0(car);
}

KEEP_FUNCTION(FUN_4a60d0)
