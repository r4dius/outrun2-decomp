#include "matching.h"
#include <stdio.h>

char FUN_465f70(int);
int FUN_466190(int);
void FUN_449ac0(unsigned short *, unsigned short *, unsigned short *, unsigned short *, int);
void FUN_42ccb0(int);
void FUN_42ca60(int);
void FUN_42cc60(float, float);
void FUN_42cca0(int);
void FUN_4b9200(char *, int, int, int);

void FUN_497430(int x, int y, int color)
{
    char text[32];
    unsigned short hours = 0;
    unsigned short minutes = 0;
    unsigned short seconds = 0;
    unsigned short millis = 0;
    if (FUN_465f70(2))
        FUN_449ac0(&hours, &minutes, &seconds, &millis, FUN_466190(2));
    FUN_42ccb0(0);
    FUN_42ca60(3);
    FUN_42cc60(1.0f, 1.0f);
    FUN_42cca0(color);
    sprintf(text, "% 2d'%02d\"%03d", minutes, seconds, millis);
    FUN_4b9200(text, x, y, 0x14);
}

KEEP_FUNCTION(FUN_497430)

struct Vec3_495d90
{
    float x, y, z;
};

struct Vec2_495d90
{
    float x, y;
};

struct Cam_495d90
{
    char pad[0xb0];
    int fb0;
    int fb4;
    char padb8[0x140 - 0xb8];
    char matrix[0x20a];
    signed char mode;
};

struct Car_495d90
{
    char pad[0xb0];
    char matrix[0x40];
};

extern Cam_495d90 *g_79f574_c495d90;
extern Car_495d90 *g_799d18_c495d90;
extern Vec3_495d90 g_5e0ac8[];
char FUN_48b140();
void FUN_409f90(void *);
void FUN_40a7d0(Vec3_495d90 *, Vec3_495d90 *);
void FUN_40a170(void *);
float FUN_449940(int, int, Vec3_495d90 *, float *);
void FUN_40a010();

Vec2_495d90 FUN_495d90(char offset)
{
    Vec2_495d90 r;
    Cam_495d90 *cam = g_79f574_c495d90;
    Car_495d90 *car = g_799d18_c495d90;
    if (cam->mode > 1)
    {
        Vec3_495d90 v = g_5e0ac8[FUN_48b140()];
        if (offset)
            v.x -= 0.7f;
        FUN_409f90(car->matrix);
        FUN_40a7d0(&v, &v);
        FUN_40a170(cam->matrix);
        FUN_449940(cam->fb0, cam->fb4, &v, &v.x);
        r.x = v.x;
        r.y = 0.0f - v.y;
        FUN_40a010();
        return r;
    }
    r.x = 234.0f;
    r.y = 108.0f;
    return r;
}

KEEP_FUNCTION(FUN_495d90)

extern int g_84488c;
extern int g_78024c;
extern float g_6890d8;
extern float g_6890dc;
extern int g_8447ac[];
char FUN_48b310();
char FUN_48b350();
char FUN_4957f0();
char FUN_495b00();
int FUN_4ef710();
void FUN_429530(int, float, float, int, int);

void FUN_4b9100()
{
    int icon = 0;
    int mark = 0;
    int other = 0;
    if (FUN_48b310() && FUN_48b350())
        return;
    if (FUN_4957f0() && !FUN_495b00())
        return;
    int self = g_84488c;
    switch (g_78024c)
    {
    case 0:
    case 1:
    case 4:
        icon = 0x2c0078;
        mark = 0x2c0076;
        other = 0x2c0075;
        break;
    case 2:
    case 3:
        icon = 0x2c0074;
        mark = 0x2c0073;
        other = 0x2c0072;
        break;
    }
    FUN_429530(icon, g_6890d8, g_6890dc, 2, 0);
    if (self != -1)
        FUN_429530(mark, g_6890d8, g_6890dc, 3, self);
    for (int i = 0; i <= FUN_4ef710(); i++)
    {
        int v = g_8447ac[i];
        if (v < 0 || self == v)
            break;
        FUN_429530(other, g_6890d8, g_6890dc, 3, v);
    }
}

KEEP_FUNCTION(FUN_4b9100)

struct Vec4_459aa0
{
    int v[4];
};

struct Line_459aa0
{
    int id;
    Vec4_459aa0 color;
    char done;
    char pad[3];
};

void FUN_42c360(int);
int FUN_42c370(void *);
int FUN_465eb0(int);

struct Log_459aa0
{
    Line_459aa0 lines[16];
    int head;
    int tail;
    int timer;
    int width;
    int width2;
    int count;

    void FUN_459aa0(int id, Vec4_459aa0 *color);
};

void Log_459aa0::FUN_459aa0(int id, Vec4_459aa0 *color)
{
    if (count == 16)
    {
        head = (head + 1) % 16;
        timer = 0xf0;
        count = 15;
    }
    lines[tail].id = id;
    lines[tail].color = *color;
    lines[tail].done = 0;
    FUN_42ca60(9);
    FUN_42c360(0x100);
    width = FUN_42c370(&lines[tail].color);
    width2 = FUN_42c370((void *)FUN_465eb0(lines[head].id));
    tail = (tail + 1) % 16;
    if (count == 0)
        timer = 0xf0;
    count++;
}

KEEP_METHOD(void, Log_459aa0, FUN_459aa0, (int, Vec4_459aa0 *))

struct Obj_45e8a0
{
    char pad[0x5c];
    int type;
    char pad60[0x3f8 - 0x60];
    int done;
    int state;
};

struct Entry_45e8a0
{
    Obj_45e8a0 *obj;
    char pad[0x38];
};

struct Me_45e8a0
{
    char pad[0xd36];
    signed char boost;
};

extern Me_45e8a0 *g_799d18_m45e8a0;
extern unsigned char g_79fb68[];
extern Entry_45e8a0 g_79a2b8_e45e8a0[276];
extern int g_7f1c90;
extern int g_7f2428;
extern signed char g_7f1c8e;
extern signed char g_7f1c8f;
extern short g_7f1c8c;
extern int g_7f8afc;
extern int g_7f24e8;
void FUN_487d90(int, int);
void FUN_487dd0(int);

void FUN_45e8a0()
{
    Me_45e8a0 *me = g_799d18_m45e8a0;
    for (int i = 0; i < 276; i++)
    {
        Entry_45e8a0 *e = &g_79a2b8_e45e8a0[i];
        if ((g_79fb68[i] & 3) != 2)
            continue;
        Obj_45e8a0 *o = e->obj;
        if (o->type == g_7f1c90)
        {
            if (!o->done || o->state != 8)
                continue;
            if (g_7f2428 == 0x18 && me->boost <= 0)
                continue;
            g_7f1c8e++;
            FUN_487d90(1, 3);
            FUN_487dd0(1);
        }
        else if (o->type == 6 && o->done && o->state == 8)
            g_7f1c8f++;
    }
    int score = g_7f1c8e - g_7f1c8f * 3;
    int points;
    if (score >= g_7f1c8c)
        points = 800000;
    else
    {
        float k = 800000.0f / (float)g_7f1c8c;
        points = (int)(k * (float)score);
    }
    g_7f8afc = points - g_7f24e8;
}

KEEP_FUNCTION(FUN_45e8a0)

struct Car_45d190
{
    char pad[4];
    unsigned char flags;
    char pad5[0x14 - 5];
    float pos[3];
    char pad20[0x64 - 0x20];
    short progress;
    char pad66[0x2c8 - 0x66];
    float hit;
    char pad2cc[0xb66 - 0x2cc];
    short smoke;
    char padb68[0xb6c - 0xb68];
    char busy;
};

struct Entry_45d190
{
    Car_45d190 *car;
    char pad[0x38];
};

extern Entry_45d190 g_799d18_e45d190[24];
extern unsigned char g_79fb50[];
extern int g_7f1984;
void FUN_4295d0(int, float *, int, int, float, float, int, int, int);

void FUN_45d190()
{
    Car_45d190 *me = g_799d18_e45d190[0].car;
    Entry_45d190 *e = &g_799d18_e45d190[1];
    for (int i = 1; i < 24; e++, i++)
    {
        if ((g_79fb50[i] & 3) != 2)
            continue;
        Car_45d190 *c = e->car;
        if (c->flags & 1)
            continue;
        if (c->busy)
            continue;
        if (c->hit != 0.0f)
            continue;
        if (c->progress - me->progress >= 10)
            continue;
        short t = c->smoke;
        float size;
        if (t <= 0x19)
            size = 1.68f;
        else
            size = 1.68f - (t - 0x19) * 0.2f;
        FUN_4295d0(0x2c00e5, c->pos, -1, t, size, -0.02f, 0, 0, 0);
        if (++c->smoke >= g_7f1984)
            c->smoke = g_7f1984 - 1;
    }
}

KEEP_FUNCTION(FUN_45d190)

struct Slot_82f120
{
    int a;
    int b;
    int pad8;
    int padc;
    int id;
    int f14;
    short w18;
    short pad1a;
    int f1c;
};

extern int g_780258;
extern int g_82f248;
extern int g_82f24c;
extern int g_82f348;
extern Slot_82f120 g_82f120[8];
extern int g_82f254;
extern int g_680ad4;
extern int g_82f250;
extern int g_82f224;
extern int g_82f110;
extern int g_82f5c8;
extern int g_82f5c4;
extern short g_82f230;
extern short g_82f22c;
extern char g_82f118;
extern short g_82f2f0;
extern short g_82f260;
extern int g_82f5d0;
extern int g_82f25c;
extern int g_82f220;
extern int g_82f338;
extern int g_82f114;
extern int g_82f0f0[];
extern float g_82f33c;
extern int g_82f244;
extern int g_82f370;
extern float g_82f340;
int FUN_455c10();

void FUN_488340()
{
    if (g_780258 != 3 && g_780258 != 4)
        return;
    int course = FUN_455c10();
    if (course == 1 || (g_82f248 = 1, course == 4))
        g_82f248 = 0;
    g_82f24c = 0;
    g_82f348 = 0;
    for (int i = 0; i < 8; i++)
    {
        g_82f120[i].a = 0;
        g_82f120[i].b = 0;
        g_82f120[i].id = -1;
        g_82f120[i].f14 = 0;
        g_82f120[i].w18 = 0;
        g_82f120[i].f1c = 0;
    }
    g_82f254 = -1;
    g_82f250 = 0;
    g_82f224 = 0;
    g_82f110 = 0;
    g_82f5c8 = 0;
    g_82f5c4 = 0;
    g_82f230 = 0;
    g_82f22c = 0;
    g_82f118 = 0;
    g_82f2f0 = 0;
    g_82f260 = 0;
    g_82f5d0 = 0;
    g_82f25c = 0;
    g_82f220 = 0;
    g_82f338 = 600;
    g_82f114 = 0;
    for (int i = 0; i < g_680ad4; i++)
        g_82f0f0[i] = 0;
    g_82f33c = 300.0f;
    g_82f244 = 0;
    g_82f370 = 0;
    g_82f340 = -10.0f;
}

KEEP_FUNCTION(FUN_488340)

extern unsigned int g_842108;
int FUN_43f910();

void FUN_4aef80(float *level)
{
    int t = FUN_43f910();
    float d = 0.0f;
    if (t >= 0x492)
        d = 8.5f;
    else if (t >= 0x3de)
        d = 255.0f;
    else if (t >= 0x3c0)
        d = -8.5f;
    else if (t >= 0x3a2)
        d = 8.5f;
    else if (t >= 0x2ee)
        d = 255.0f;
    else if (t >= 0x2d0)
        d = -8.5f;
    else if (t >= 0x2b2)
        d = 8.5f;
    else if (t >= 0x1fe)
        d = 255.0f;
    else if (t >= 0x1e0)
        d = -8.5f;
    else if (t >= 0x1c2)
        d = 8.5f;
    else if (t >= 0x10e)
        d = 255.0f;
    else if (t >= 0xf0)
        d = -8.5f;
    *level += d;
    if (*level >= 254.0f)
        *level = 254.0f;
    else if (0.0f > *level)
        *level = 0.0f;
    if (t >= 0x492 || (t < 0x2ee && t >= 0x2d0))
        g_842108 = (unsigned int)*level << 24;
}

KEEP_FUNCTION(FUN_4aef80)
