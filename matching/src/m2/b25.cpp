#include "matching.h"
#include <string.h>

struct Vec3_b25
{
    float x, y, z;
};

struct Flag_46c8d0
{
    int id;
    int other;
    char pad8[0x38 - 8];
};

extern Flag_46c8d0 g_800af8_f46c8d0[10];
extern short g_8037b0;
extern float g_804384;

void FUN_46c8d0()
{
    for (int i = 0; i < 10; i++)
    {
        g_800af8_f46c8d0[i].id = 0x19a;
        g_800af8_f46c8d0[i].other = 0x19a;
    }
    g_8037b0 = 0;
    g_804384 = 0.0f;
}

KEEP_FUNCTION(FUN_46c8d0)

struct Size_48e550
{
    int w;
    int h;
};

struct Sprite_465250
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, int, int, float, float, float, int);
    void FUN_465970();
};

struct Panel_468fb0
{
    char pad[0x4c];
    Sprite_465250 sprite;
    char pad4d[0x554 - 0x4d];
    Sprite_465250 back;
    char pad555[0x6fc - 0x555];
    char ready;

    void FUN_468e00();
    Size_48e550 FUN_48e550();
    void FUN_468fb0();
};

void Panel_468fb0::FUN_468fb0()
{
    back.FUN_465250();
    FUN_468e00();
    sprite.FUN_465250();
    sprite.FUN_465860(0x2c0110, 0x14, 0, 0xc, 3, FUN_48e550().w, FUN_48e550().h, 1.0f, 1.0f, -1.0f, 0);
    sprite.FUN_465970();
    ready = 1;
}

KEEP_METHOD(void, Panel_468fb0, FUN_468fb0, ())

extern int g_804358[11];
extern int g_804450[11];
extern int g_803718[6];
extern short g_800d50;
extern int g_800d9c;
extern char g_800d38;
extern int g_800d3c;
extern char g_800d40;
extern unsigned char g_80a668[5];

// NONMATCHING: EXE stores six of the zero globals from a second xor ecx,ecx register; no type/memset form found
void FUN_46c950()
{
    memset(g_804358, 0, sizeof(g_804358));
    memset(g_804450, 0, sizeof(g_804450));
    memset(g_803718, 0, sizeof(g_803718));
    g_800d50 = 0;
    g_800d9c = 0;
    g_800d38 = 0;
    g_800d3c = 0;
    g_800d40 = 0;
    g_80a668[0] = 0x78;
    g_80a668[1] = 0x67;
    g_80a668[2] = 0x69;
    g_80a668[3] = 0x5e;
    g_80a668[4] = 0xd4;
}

KEEP_FUNCTION(FUN_46c950)

struct Mat_b25
{
    float m[16];
};

Mat_b25 *__stdcall FUN_4393a6(Mat_b25 *, float, float, float);
Mat_b25 *__stdcall FUN_4393ca(Mat_b25 *, float, float, float);
Mat_b25 *__stdcall FUN_439394(Mat_b25 *, Mat_b25 *, Mat_b25 *);
void FUN_4287b0(int, Mat_b25 *);

struct Model_4656b0
{
    char pad[8];
    int handle;
    char padc[0x24 - 0xc];
    int hidden;
    char pad28[0x40 - 0x28];
    Vec3_b25 pos;
    char pad4c[0x64 - 0x4c];
    Vec3_b25 rot;
    char pad70[0x98 - 0x70];
    Vec3_b25 *follow;
    int following;

    void FUN_4656b0();
};

void Model_4656b0::FUN_4656b0()
{
    if (following)
        pos = *follow;
    if (hidden == 0)
    {
        Mat_b25 r;
        Mat_b25 t;
        Mat_b25 m;
        FUN_4393a6(&t, pos.x, pos.y, pos.z);
        FUN_4393ca(&r, rot.x, rot.y, rot.z);
        FUN_439394(&m, &r, &t);
        FUN_4287b0(handle, &m);
    }
}

KEEP_METHOD(void, Model_4656b0, FUN_4656b0, ())

struct Me_477e00
{
    int id;
    char pad4[0x5c - 4];
    int state;
    char pad60[4];
    short progress;
};

struct Goal_477370
{
    char pad[0x48];
    int offset;
    int left;
};

extern Me_477e00 *g_799d18_m477e00;
int FUN_450380(int);
int FUN_44c940(int);
int FUN_43f960();
char FUN_44be00();
int FUN_451350(int);
Goal_477370 *FUN_477370();
unsigned short FUN_43d470(int);
char FUN_4b00d0();
unsigned char FUN_44b750(int);
void FUN_451140(int, int);

// NONMATCHING: EXE keeps g_799d18 in ebp and the goal pointer in edi; 3052 swaps the register roles
void FUN_477e00()
{
    Me_477e00 *me = g_799d18_m477e00;
    if (me->state)
        return;
    int lap = FUN_44c940(FUN_450380(me->id));
    if (lap == 4)
    {
        if (!FUN_43f960())
            return;
    }
    else if (lap == 14)
    {
        if (FUN_43f960())
            return;
    }
    int cur = FUN_44be00();
    if (cur != lap)
        return;
    if (FUN_451350(cur) != 2)
        return;
    Goal_477370 *goal = FUN_477370();
    if (!goal)
        return;
    unsigned int need = me->progress + goal->offset;
    if (need < (unsigned int)(FUN_43d470(0) + 1))
        return;
    if (goal->left >= 0)
        return;
    if (FUN_4b00d0())
        return;
    if (FUN_44b750(1) & 0x20)
        FUN_451140(cur, 0);
    else
        FUN_451140(cur, 1);
}

KEEP_FUNCTION(FUN_477e00)

struct Car_4a4710
{
    char pad[0x32];
    short steer;
    char pad34[0x202 - 0x34];
    short override;
    short average;
};

extern short g_83db30[30];
extern int g_78026c;
int FUN_487310();
int FUN_487490();
short __stdcall FUN_4493b0(float);

// NONMATCHING: EXE loads the car argument into edi before the first branch; 3052 loads it per path
void FUN_4a4710(Car_4a4710 *car)
{
    int sum = 0;
    for (int i = 29; i > 0; i--)
    {
        g_83db30[i] = g_83db30[i - 1];
        sum += g_83db30[i];
    }
    short v;
    if (FUN_487310())
        g_83db30[0] = -FUN_487490();
    else if (g_78026c != 0x10)
        g_83db30[0] = -car->steer;
    else
    {
        v = car->override;
        goto done;
    }
    if (g_83db30[0] < FUN_4493b0(-5461.3335f))
        v = FUN_4493b0(-5461.3335f) * 6;
    else if (g_83db30[0] > FUN_4493b0(5461.3335f))
        v = FUN_4493b0(5461.3335f) * 6;
    else
        v = g_83db30[0] * 6;
done:
    g_83db30[0] = v;
    car->average = (v + sum) / 30;
}

KEEP_FUNCTION(FUN_4a4710)

struct Menu_98a708_b25
{
    void FUN_437110(int, int, int, int, int, int);
};

extern Menu_98a708_b25 g_98a708_b25;
extern int g_98ab20;
extern int g_98ab24;

struct Lobby_494140
{
    char pad[0x14];
    int f14;
    char pad18[0x13d34 - 0x18];
    char hosted;
    char pad13d35[0x13d44 - 0x13d35];
    int timer;
    char pad13d48[0x1db24 - 0x13d48];
    int mode;
    int a1;
    int a2;
    int a3;
    int a4;
    int a5;
    int a6;

    void FUN_493fc0(int);
    void FUN_4940d0();
    void FUN_494140(int mode, int a1, int a2, int a3, int a4, int a5, int a6, int time, int elapsed);
};

// NONMATCHING: EXE keeps a redundant second compare with 0x43c920 after the t >= 0 test; 3052 folds it
void Lobby_494140::FUN_494140(int mode, int a1, int a2, int a3, int a4, int a5, int a6, int time, int elapsed)
{
    int t = time;
    if (t == -1)
    {
        if (elapsed < 0)
            t = elapsed;
        else
        {
            t = 0x43c920 - elapsed;
            t = t >= 0x43c920 ? 0x43c920 : t; t = t < 0 ? 0 : (t >= 0x43c920 ? 0x43c920 : t);
        }
    }
    this->a1 = a1;
    this->a2 = a2;
    this->a3 = a3;
    this->a4 = a4;
    this->a5 = a5;
    this->mode = mode;
    this->a6 = a6;
    timer = t;
    if (mode >= 0xe7)
    {
        hosted = 0;
        f14 = 0;
        FUN_493fc0(1);
        return;
    }
    FUN_4940d0();
    hosted = 1;
    g_98a708_b25.FUN_437110(2, this->mode, g_98ab20, g_98ab24, 0, 1);
}

KEEP_METHOD(void, Lobby_494140, FUN_494140, (int, int, int, int, int, int, int, int, int))

struct Spot_470240
{
    int block;
    int f4;
    short line;
    signed char side;
    char padb;
    int fc;
};

struct Probe_43e6c0
{
    char pad[0x54];
    float height;
    char pad58[0xc];
};

struct Me_479580
{
    char pad[0x5c];
    Spot_470240 spot;
    char pad6c[0x1c0 - 0x6c];
    int area;
};

extern Me_479580 *g_799d18_m479580;
extern float g_803714;
int FUN_43e6c0(Probe_43e6c0 *, Spot_470240 *, int);
int FUN_46fe70(Spot_470240 *, short);

// NONMATCHING: only the FLT_MAX store to g_803714 is scheduled inside the spot copy in the EXE
void FUN_479580()
{
    Me_479580 *me = g_799d18_m479580;
    g_803714 = 3.4028235e+38f;
    Spot_470240 s = me->spot;
    Probe_43e6c0 probe;
    int found = 0;
    for (int i = 0; i < 50; i++)
    {
        if (s.block)
        {
            if (s.line < 0xae && s.line >= 8)
                probe.height = 12.0f;
            else
                probe.height = 24.0f;
        }
        else if (!FUN_43e6c0(&probe, &s, me->area))
            break;
        if (g_803714 > probe.height)
            g_803714 = probe.height;
        found++;
        if (!FUN_46fe70(&s, 1))
            break;
    }
    if (!found)
        g_803714 = 24.0f;
}

KEEP_FUNCTION(FUN_479580)
