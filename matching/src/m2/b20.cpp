#include "matching.h"
#include <stdio.h>

struct Vec3_b20
{
    float x, y, z;
};

struct Sound_5b3cb8
{
    int id;
    int sound;
};

extern int g_802e08;
extern float g_803714;
extern char g_803739;
extern char g_80373b;
extern char g_800d28;
extern char g_800d41;
extern unsigned char g_800d4c;
extern char g_803744;
extern char g_800d52;
extern int g_64e08c;
extern float g_80434c;
extern int g_78026c;
extern int g_780258;
extern int g_804350;
extern int g_80fb14;
extern Sound_5b3cb8 g_5b3cb8[];
void FUN_46c9d0();
void FUN_4ef870(int);
void FUN_4ef890();
int FUN_499ba0(int);
int FUN_414040();
void FUN_406630(int, int);
char FUN_4962a0();
char FUN_4957f0();
char FUN_495b00();
int FUN_495b20();
void FUN_47d8b0();

void FUN_47dac0()
{
    g_802e08 = 0;
    FUN_46c9d0();
    g_803714 = 24.0f;
    g_803739 = 0;
    g_80373b = 0;
    g_800d28 = 0;
    g_800d41 = 0x2c;
    g_800d4c = 0xff;
    g_803744 = 0;
    g_800d52 = 0;
    g_64e08c = 1;
    g_80434c = 50.0f;
    FUN_4ef870(0);
    FUN_4ef890();
    if (g_78026c == 3)
        return;
    int mode = g_780258;
    for (int i = 0; i < 0x2c; i++)
    {
        if (!FUN_499ba0(i))
            continue;
        int k;
        for (k = 0;; k++)
        {
            if (g_5b3cb8[k].id >= 0 && g_5b3cb8[k].id == (char)i)
                break;
        }
        int sound = g_5b3cb8[k].sound;
        FUN_406630(sound, FUN_414040());
    }
    if (mode && !FUN_4962a0() && mode != 7 && mode != 8 && mode != 9)
        FUN_406630(0xe0014, FUN_414040());
    g_804350 = 0;
    if (g_80fb14 || (FUN_4957f0() && !FUN_495b00() && FUN_495b20() != 4))
        FUN_47d8b0();
}

KEEP_FUNCTION(FUN_47dac0)

struct Info_480990
{
    char pad[8];
    float length;
    char padc[0x18 - 0xc];
    float radius;
};

struct Me_480990
{
    char pad[4];
    unsigned int low : 24;
    unsigned int team : 2;
    unsigned int high : 6;
    char pad8[0x25e - 8];
    short laps;
};

struct Car_480990
{
    char pad[4];
    unsigned int low : 24;
    unsigned int team : 2;
    unsigned int high : 6;
    char pad8[0x11 - 8];
    signed char course;
    char pad12[0x14 - 0x12];
    Vec3_b20 pos;
    Vec3_b20 vel;
    short rx;
    short ry;
    short rz;
    char pad32[0x40 - 0x32];
    short turn_a;
    char pad42[2];
    short turn_b;
    char pad46[0x64 - 0x46];
    short progress;
    char pad66[0x16c - 0x66];
    Vec3_b20 prev_pos;
    int pad178;
    short prev_rx;
    short prev_ry;
    short prev_rz;
    char pad182[0x260 - 0x182];
    short last;
    short prev;
};

struct Slot_80fbe8
{
    int used;
    char pad[0xa4 - 4];
};

extern Slot_80fbe8 g_80fbe8[];
extern Me_480990 *g_799d18_m480990;
int FUN_480220(Car_480990 *, int);
float FUN_40f140(Vec3_b20 *, Vec3_b20 *);
Info_480990 *FUN_4866c0(int);
short __stdcall FUN_4493b0(float);
short FUN_43f370(Vec3_b20 *);

int FUN_480990(Car_480990 *car, int slot)
{
    if (g_80fbe8[slot].used)
    {
        Me_480990 *me = g_799d18_m480990;
        car->team = me->team;
        car->prev_pos = car->pos;
        car->pos.x = car->vel.x + car->prev_pos.x;
        car->pos.y = car->prev_pos.y + car->vel.y;
        car->pos.z = car->prev_pos.z + car->vel.z;
        car->rx = car->prev_rx;
        car->ry = car->prev_ry;
        car->rz = car->prev_rz;
        float d = FUN_40f140(&car->pos, &car->prev_pos);
        Info_480990 *info = FUN_4866c0(car->course);
        car->turn_a += FUN_4493b0(d / info->length * 10430.378f);
        car->turn_b += FUN_4493b0(d / info->length * 10430.378f);
        short p = FUN_43f370(&car->pos);
        car->progress = p;
        car->prev = car->last;
        car->last = me->laps + p;
        return 1;
    }
    return FUN_480220(car, slot);
}

KEEP_FUNCTION(FUN_480990)

extern char g_64bfed;

void FUN_466be0(char *path, char course, unsigned char kind)
{
    g_64bfed = course;
    if (!path)
        return;
    switch (kind)
    {
    case 0:
        sprintf(path, "%sRecordData\\gc_TA_last_r%02d.rec", "\\", course + 1);
        break;
    case 1:
        sprintf(path, "%sRecordData\\gc_TA_fast_r%02d.rec", "\\", course + 1);
        break;
    case 4:
        sprintf(path, "%sConvertGhosts\\gc_default_cvt_nml_%02d_0.rec", "\\", course);
        break;
    case 5:
        sprintf(path, "%sRecordData\\%02d\\default\\gc.rec", "\\", course + 1);
        break;
    case 6:
        sprintf(path, "%sRecordData\\gc_default_%02d_0.rec", "\\", course + 1);
        break;
    case 7:
        sprintf(path, "%sGhosts\\gc_RACE_%02d.rec", "\\", course);
        break;
    case 8:
    case 9:
        sprintf(path, "%sRecordData\\%02d\\XboxLive\\gc.rec", "\\", course + 1);
        break;
    case 10:
        sprintf(path, "%sGhosts\\gc_default_cvt_%02d_0.rec", "\\", course);
        break;
    case 11:
        sprintf(path, "%sGhosts\\gc_default_TA_%02d.rec", "\\", course + 1);
        break;
    }
}

KEEP_FUNCTION(FUN_466be0)

struct Cam_46de10
{
    char pad[0x140];
    char matrix[0x40];
};

struct Info_46de10
{
    char pad[0x18];
    float radius;
};

struct Car_46de10
{
    char pad[4];
    unsigned int flags;
    char pad8[0x11 - 8];
    signed char course;
    char pad12[0x14 - 0x12];
    Vec3_b20 pos;
    char pad20[0x300 - 0x20];
    float depth;
};

struct Entry_46de10
{
    Car_46de10 *car;
    char pad[0x38];
};

struct Sphere_46de10
{
    Vec3_b20 pos;
    float radius;
};

struct View_46de10
{
    float x, y, z, w;
};

extern Cam_46de10 *g_79f574_c46de10;
extern Entry_46de10 g_799b38_e46de10[32];
extern unsigned char g_79fb48[];
void FUN_409f90(void *);
int FUN_4f02d0(Cam_46de10 *, Sphere_46de10 *, float *);
void FUN_40a010();

void FUN_40a7d0(Vec3_b20 *, Vec3_b20 *);

// NONMATCHING: 3052 strength-reduces best*0x3c into extra induction variables; EXE keeps best as an index and multiplies
void FUN_46de10()
{
    Cam_46de10 *cam = g_79f574_c46de10;
    FUN_409f90(cam->matrix);
    int best = 0x19a;
    Entry_46de10 *e = &g_799b38_e46de10[8];
    for (int id = 8; e < &g_799b38_e46de10[32]; e++, id++)
    {
        if ((g_79fb48[id] & 3) != 2)
            continue;
        Car_46de10 *c = e->car;
        Vec3_b20 v;
        FUN_40a7d0(&v, &c->pos);
        c->depth = v.z;
        Sphere_46de10 s;
        s.pos = c->pos;
        s.radius = FUN_4866c0(c->course)->radius;
        float r;
        if (!FUN_4f02d0(cam, &s, &r))
        {
            c->flags &= ~0x80;
            continue;
        }
        c->flags |= 0x80;
        if (!(c->flags & 0x20))
            continue;
        if (best == 0x19a || c->depth >= g_799b38_e46de10[best].car->depth)
            best = id;
    }
    if (best != 0x19a && g_799b38_e46de10[best].car->depth > -40.0f)
        g_799b38_e46de10[best].car->depth = 5.0f;
    FUN_40a010();
}

KEEP_FUNCTION(FUN_46de10)

struct Flag_46ed20
{
    int id;
    int other;
    Vec3_b20 pos;
    Vec3_b20 tip;
    float rx;
    float ry;
    int pad28;
    float rz;
    float wave;
    int pad34;
};

extern Flag_46ed20 g_800af8[10];
extern float g_804384;
extern char g_570038[];
extern char g_57002f[];
int FUN_45c440();
void FUN_409f30();
void FUN_4044a0();
void FUN_4044e0(int);
void FUN_409df0(int);
void FUN_4052b0();
void FUN_4052c0();
void FUN_4044c0();
void FUN_40a020();
void FUN_40a2d0(Vec3_b20 *);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a360(float, float, float);
void FUN_405360(void *, int, int, int, int, int);
void FUN_40f180(Vec3_b20 *, Vec3_b20 *, float, Vec3_b20 *, float);

void FUN_46ed20()
{
    if (FUN_45c440() != 9)
        return;
    FUN_409f30();
    FUN_4044a0();
    FUN_4044e0(9);
    FUN_409df0(6);
    FUN_4052b0();
    for (int i = 0; i < 10; i++)
    {
        Flag_46ed20 *f = &g_800af8[i];
        if (f->id == 0x19a || f->other == 0x19a)
            continue;
        FUN_40a020();
        FUN_40a2d0(&f->pos);
        FUN_40a410(f->ry);
        FUN_40a3e0(f->rx);
        FUN_40a360(1.0f, 2.0f, f->rz);
        FUN_405360(g_570038, 0, 0, 0, -1, 0);
        Vec3_b20 m;
        float s;
        FUN_40f180(&m, &f->pos, 0.5f, &f->tip, 0.5f);
        s = (f->wave + 1.0f) * 0.25f;
        m.y += 1.5f;
        FUN_40a020();
        FUN_40a2d0(&m);
        FUN_40a360(s, s, s);
        FUN_40a410(g_804384);
        FUN_405360(g_57002f, 0, 0, 0, -1, 0);
    }
    FUN_4052c0();
    FUN_4044c0();
    FUN_40a010();
}

KEEP_FUNCTION(FUN_46ed20)

// NONMATCHING: EXE shares one 'xor eax,eax; ret' between the online fallback and the offline v==0 test (backward je); 3052 duplicates it
int __stdcall FUN_48fa00(int v, char online, int kind, char flag, int other)
{
    if (online)
    {
        if (flag && kind == 6)
            return other;
        if (v >= 0 && v <= 14)
            return v;
        if (v >= 15 && v <= 29)
            return v - 15;
        if (v >= 30 && v <= 44)
            return v - 30;
        if (v >= 45 && v <= 59)
            return v - 45;
        if (v >= 60 && v <= 64)
            return v - 60;
        if (v >= 65 && v <= 69)
            return v - 65;
        if (v >= 70 && v <= 74)
            return v - 70;
        if (v >= 75 && v <= 79)
            return v - 75;
        if (v >= 80 && v <= 83)
            return 5;
    zero:
        return 0;
    }
    if (v == 0)
        goto zero;
    {
    if (v == 1 || v == 2 || v == 8 || v == 4)
        return 1;
    if (v == 3 || v == 5 || v == 6 || v == 9 || v == 10 || v == 12)
        return 2;
    if (v == 7 || v == 11 || v == 13 || v == 14)
        return 3;
    if (v == 15)
        return 4;
    return v == 16 ? 5 : 0;
    }
}

KEEP_FUNCTION(FUN_48fa00)

struct Group_490530
{
    char pad[8];
    int type;

    void FUN_4f4cd0(int);
};

struct Session_490530
{
    char pad[5];
    char active;
    char pad6;
    char hosting;
    char pad8[0x14 - 8];
    int count;
    Group_490530 *groups[16];
    Group_490530 *local;
    Group_490530 *host;

    void FUN_454bb0(Group_490530 *);
    void FUN_454200();
};

struct Menu_490530
{
    void FUN_431380();
    void FUN_432c60();
    void FUN_4355f0();
    void FUN_48f900();
    void FUN_491cc0();
};

extern Session_490530 *g_7d68ac_s490530;
extern Session_490530 g_98a650_s490530;
extern Session_490530 g_988dc8_s490530;
extern Menu_490530 g_988ed4;
extern Menu_490530 g_988efc;
extern Menu_490530 g_98a628;
extern Menu_490530 g_988e78;
extern Menu_490530 g_988eb4;

struct Screen_490530
{
    virtual void v0();
    virtual void v1();

    void FUN_490530(char all);
};

void Screen_490530::FUN_490530(char all)
{
    if (!g_7d68ac_s490530 || !g_7d68ac_s490530->active)
    {
        v1();
        return;
    }
    if (all)
    {
        if (g_7d68ac_s490530->hosting)
        {
            for (int i = 0; i < g_7d68ac_s490530->count; i++)
            {
                Group_490530 *g = g_7d68ac_s490530->groups[i];
                if (g != g_7d68ac_s490530->local && g->type != 7)
                    g->FUN_4f4cd0(4);
            }
        }
        else if (g_7d68ac_s490530->host->type != 7)
            g_7d68ac_s490530->host->FUN_4f4cd0(0);
    }
    if (g_7d68ac_s490530 == &g_98a650_s490530)
    {
        if (g_7d68ac_s490530->hosting)
        {
            g_988ed4.FUN_431380();
            if (all)
                g_988efc.FUN_432c60();
        }
        else
            g_98a628.FUN_4355f0();
    }
    else if (g_7d68ac_s490530 == &g_988dc8_s490530)
    {
        if (g_7d68ac_s490530->hosting)
            g_988e78.FUN_48f900();
        else
            g_988eb4.FUN_491cc0();
    }
    while (g_7d68ac_s490530->count)
        g_7d68ac_s490530->FUN_454bb0(g_7d68ac_s490530->groups[0]);
    g_7d68ac_s490530->local = 0;
    g_7d68ac_s490530->host = 0;
    g_7d68ac_s490530->FUN_454200();
    v1();
}

KEEP_METHOD(void, Screen_490530, FUN_490530, (char))
