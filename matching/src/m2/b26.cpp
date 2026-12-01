#include "matching.h"
#include <stdlib.h>
#include <string.h>

void operator delete[](void *);

struct Vec3_b26
{
    float x, y, z;
};

struct Sprite_b26
{
    char data[0xa0];

    void FUN_465250();
};

struct Node_482cf0
{
    void FUN_482980();
    void FUN_482920();
};

struct Slot_482cf0
{
    int a;
    void *data;
    int ready;
    int d;
};

void FUN_4f1860();
void FUN_44bf10();
void FUN_448990(int);

struct Track_482cf0
{
    char pad[0x60];
    int f60;
    char pad64[0x78 - 0x64];
    Node_482cf0 *list;
    Node_482cf0 *list2;
    char pad80[0x88 - 0x80];
    int f88;
    char pad8c[0x90 - 0x8c];
    Slot_482cf0 slots[2];
    char padb0[0x164 - 0xb0];
    int f164;
    char pad168[0x5810 - 0x168];
    int f5810;
    char pad5814[0x5828 - 0x5814];
    Sprite_b26 icons[15];
    Sprite_b26 marks[31];
    Sprite_b26 flag;

    void FUN_481490();
    void FUN_482cf0();
};

void Track_482cf0::FUN_482cf0()
{
    f5810 = 0;
    FUN_4f1860();
    FUN_44bf10();
    int n = 2;
    int i = 0;
    do
    {
        slots[i].a = 0;
        if (slots[i].data)
        {
            operator delete[](slots[i].data);
            slots[i].data = 0;
        }
        slots[i].ready = 1;
        i++;
    } while (--n);
    Node_482cf0 *old = list;
    if (old)
    {
        old->FUN_482980();
        operator delete(old);
        list = 0;
        f88 = 0;
    }
    old = list2;
    if (old)
    {
        old->FUN_482920();
        operator delete(old);
    }
    list2 = 0;
    for (int k = 0; k < 15; k++)
        icons[k].FUN_465250();
    for (int m = 0; m < 31; m++)
        marks[m].FUN_465250();
    flag.FUN_465250();
    f60 = 0;
    f164 = 0;
    FUN_448990(0x1ee);
    FUN_481490();
}

KEEP_METHOD(void, Track_482cf0, FUN_482cf0, ())

extern char g_8303e8[16][0x80];
void FUN_42c360(int);
void FUN_42cc00(int, int);
void FUN_42cdd0(const char *);

struct Text_48f0b0
{
    char pad[0x34];
    float x;
    float y;
    char pad3c[0x480 - 0x3c];
    unsigned int flags;
    int line_height;

    void FUN_48eb60();
    void FUN_48f0b0();
};

// NONMATCHING: EXE keeps this in esi, the line pointer in edi and spills strlen results/counters to three stack slots; 3052 uses edi for this and fewer slots
void Text_48f0b0::FUN_48f0b0()
{
    FUN_48eb60();
    FUN_42c360(flags);
    int offset = 0;
    if (flags & 0x3000)
    {
        int height = 0;
        for (int i = 1; i <= 16; i++)
        {
            int len = strlen(g_8303e8[i - 1]);
            if (len)
                height = line_height * i;
        }
        if (flags & 0x1000)
            offset = height / 2;
        else if (flags & 0x2000)
            offset = height;
    }
    for (int j = 0; j < 16; j++)
    {
        int len = strlen(g_8303e8[j]);
        if (len)
        {
            FUN_42c360(flags);
            FUN_42cc00((int)x, line_height * j + (int)y - offset);
            FUN_42cdd0(g_8303e8[j]);
        }
    }
}

KEEP_METHOD(void, Text_48f0b0, FUN_48f0b0, ())

struct Path_46ba20
{
    void *buf;
    int f4;
};

struct Info_5b2f68
{
    char pad[8];
    int smoke;
    char padc[4];
    int spark;
};

struct Car_46ba20
{
    char pad[0x11];
    signed char course;
    char pad12[0x2b8 - 0x12];
    Path_46ba20 *smoke;
    void *smoke_buf;
    Path_46ba20 *spark;
    void *spark_buf;
};

extern Info_5b2f68 *g_5b2f68[];
void FUN_440d10(int);
void FUN_440d50(int);
void FUN_440d30();
void FUN_440d70();
void FUN_49a650(void *);
int FUN_420e50(int, void *, int);

void FUN_46ba20(Car_46ba20 *car)
{
    Info_5b2f68 *info = g_5b2f68[car->course];
    if (info->smoke != -1)
    {
        FUN_440d10(0);
        FUN_440d50(0);
        char *mem = (char *)malloc(0xa8);
        Path_46ba20 *p = (Path_46ba20 *)(mem + 0xa0);
        p->buf = mem;
        p->f4 = 0;
        car->smoke = p;
        FUN_440d30();
        FUN_440d70();
        FUN_49a650(car->smoke);
        FUN_49a650(car->smoke);
        car->smoke_buf = car->smoke->buf;
        FUN_420e50(info->smoke, car->smoke_buf, 3);
    }
    if (info->spark != -1)
    {
        FUN_440d10(0);
        FUN_440d50(0);
        char *mem = (char *)malloc(0xa8);
        Path_46ba20 *p = (Path_46ba20 *)(mem + 0xa0);
        p->buf = mem;
        p->f4 = 0;
        car->spark = p;
        FUN_440d30();
        FUN_440d70();
        FUN_49a650(car->spark);
        FUN_49a650(car->spark);
        car->spark_buf = car->spark->buf;
        FUN_420e50(info->spark, car->spark_buf, 3);
    }
}

KEEP_FUNCTION(FUN_46ba20)

struct Text_48ea50
{
    char pad[0x45c];
    int width;

    void FUN_48ea50(const char *text);
};

// NONMATCHING: EXE keeps text in ebp and clamps k with cmovl; 3052 swaps ebx/ebp and branches
void Text_48ea50::FUN_48ea50(const char *text)
{
    const char *end = text + strlen(text);
    if (width > 0x80)
        width = 0x80;
    for (int i = 0; i < 16; i++)
    {
        char *line = g_8303e8[i];
        memset(line, 0, 0x80);
        if (text >= end)
            continue;
        int n = width - 1;
        int skip = 0;
        const char *nl = strstr(text, "<newline>");
        if (nl && (unsigned int)(nl - text) < 0x1f)
        {
            skip = 9;
            n = nl - text;
        }
        else
        {
            int lim = width - 1;
            int k = lim < end - text ? lim : end - text;
            if (k >= lim)
            {
                for (; k > 0; k--)
                {
                    if (text[k] == ' ')
                    {
                        skip = 1;
                        n = k;
                        break;
                    }
                }
            }
        }
        memcpy(line, text, n);
        text += skip + n;
    }
}

KEEP_METHOD(void, Text_48ea50, FUN_48ea50, (const char *))

void FUN_4285a0(int);
float FUN_449e30();
void FUN_40f050(Vec3_b26 *, Vec3_b26 *, float);
void FUN_40ef10(Vec3_b26 *, Vec3_b26 *);

struct Size_465860
{
    int w;
    int h;
};

struct Sprite_465860
{
    int id;
    int f4;
    int handle;
    int fc;
    Size_465860 size;
    int f18;
    int f1c;
    int f20;
    int shared;
    int f28;
    int f2c;
    int f30;
    int f34;
    char pad38[4];
    float alpha;
    Vec3_b26 pos;
    Vec3_b26 target;
    Vec3_b26 vel;
    Vec3_b26 scale;
    Vec3_b26 scale_target;
    Vec3_b26 scale_vel;
    int moving;
    int scaling;
    int done_move;
    int done_scale;
    int f98;
    int f9c;

    void FUN_465250();
    void FUN_465860(int id, int a1, int a2, int a3, int mode, float x, float y, float sx, float sy, float alpha, int shared);
    void FUN_465590();
    void FUN_465460();
};

// NONMATCHING: EXE stores fc after f10/f14/f4 (loads arg0, arg3, arg1, arg2); 3052 stores fc first
void Sprite_465860::FUN_465860(int id, int a1, int a2, int a3, int mode, float x, float y, float sx, float sy, float alpha, int shared)
{
    if (handle != -1)
    {
        if (!this->shared)
            FUN_4285a0(handle);
        handle = -1;
        f2c = 0;
        f28 = 0;
    }
    this->id = id;
    size.w = a2;
    size.h = a3;
    f4 = -1;
    fc = a1;
    f1c = 0;
    f18 = mode;
    f20 = 0;
    this->shared = shared;
    f28 = 0;
    f2c = 0;
    f30 = 0;
    f34 = 0;
    if (mode == 3)
    {
        f18 = 1;
        f1c = 1;
    }
    pos.x = x;
    pos.y = y;
    pos.z = 0.0f;
    target = pos;
    scale.x = sx;
    scale.y = sy;
    scale.z = 1.0f;
    scale_target = scale;
    scaling = 0;
    moving = 0;
    f98 = 0;
    f9c = 0;
    this->alpha = alpha;
}

KEEP_METHOD(void, Sprite_465860, FUN_465860, (int, int, int, int, int, float, float, float, float, float, int))

void FUN_40ef10_o(Vec3_b26 *, Vec3_b26 *);
// NONMATCHING: EXE keeps done_x in a stack slot ([esp+0x10]) and done_y in ebp; 3052 keeps done_x in eax
void Sprite_465860::FUN_465590()
{
    if (handle == -1)
        return;
    if (!moving)
        return;
    int done_x = 1;
    if (vel.x != 0.0f)
        done_x = 0;
    int done_y = 0;
    if (vel.y == 0.0f)
        done_y = 1;
    Vec3_b26 step;
    FUN_40f050(&step, &vel, FUN_449e30() * 0.001f);
    FUN_40ef10(&pos, &step);
    if ((0.0f > vel.x && target.x >= pos.x) || (vel.x > 0.0f && pos.x >= target.x))
        done_x = 1;
    if ((0.0f > vel.y && target.y >= pos.y) || (vel.y > 0.0f && pos.y >= target.y))
        done_y = 1;
    if (done_x && done_y)
    {
        pos = target;
        moving = 0;
        if (done_move)
            FUN_465250();
    }
}

KEEP_METHOD(void, Sprite_465860, FUN_465590, ())

void FUN_40ef10_o(Vec3_b26 *, Vec3_b26 *);
// NONMATCHING: same as FUN_465590 (done_x kept on the stack in the EXE)
void Sprite_465860::FUN_465460()
{
    if (handle == -1)
        return;
    if (!scaling)
        return;
    int done_x = 1;
    if (scale_vel.x != 0.0f)
        done_x = 0;
    int done_y = 0;
    if (scale_vel.y == 0.0f)
        done_y = 1;
    FUN_449e30();
    Vec3_b26 step;
    FUN_40f050(&step, &scale_vel, FUN_449e30() * 0.001f);
    FUN_40ef10(&scale, &step);
    if ((0.0f > scale_vel.x && scale_target.x >= scale.x) || (scale_vel.x > 0.0f && scale.x >= scale_target.x))
        done_x = 1;
    if ((0.0f > scale_vel.y && scale_target.y >= scale.y) || (scale_vel.y > 0.0f && scale.y >= scale_target.y))
        done_y = 1;
    if (done_x && done_y)
    {
        scale = scale_target;
        scaling = 0;
        if (done_scale)
            FUN_465250();
    }
}

KEEP_METHOD(void, Sprite_465860, FUN_465460, ())

struct Pair_80fb30
{
    int score;
    int index;
};

struct Racer_477c90
{
    char pad[0x4c];
    int car;
    char pad50[0x54 - 0x50];
    int active;
    char pad58[0x75 - 0x58];
    unsigned char place;
    char pad76[0x98 - 0x76];
    int score;
    char pad9c[0xa0 - 0x9c];
};

struct Car_477c90
{
    char pad[0xc40];
    char place;
    char prev_place;
};

struct Entry_477c90
{
    Car_477c90 *car;
    char pad[0x38];
};

extern Racer_477c90 *g_80fb00_r477c90;
extern Pair_80fb30 *g_80fb30;
extern int g_80fb04;
extern Car_477c90 *g_799d18_c477c90;
extern Entry_477c90 g_799b38_e477c90[];
int FUN_44ff10();
int FUN_495b20();
int FUN_495800();
int FUN_477310(const void *, const void *);

// NONMATCHING: EXE keeps the output pointer in esi and reloads g_80fb04 into edx each pass; 3052 uses ecx and spills ebx
void FUN_477c90()
{
    if (FUN_44ff10() || !g_80fb00_r477c90 || !g_80fb30 || !FUN_495b20())
        return;
    Car_477c90 *me = g_799d18_c477c90;
    Pair_80fb30 *out = g_80fb30;
    out->score = FUN_495800();
    out->index = -1;
    out++;
    int n = 1;
    Racer_477c90 *list = g_80fb00_r477c90;
    for (int i = 0; i < g_80fb04; i++)
    {
        if (list[i].active)
        {
            out->score = list[i].score;
            out->index = i;
            out++;
            n++;
        }
    }
    if (n > 1)
    {
        qsort(g_80fb30, n, 8, FUN_477310);
        list = g_80fb00_r477c90;
    }
    for (int j = 0; j < n; j++)
    {
        Pair_80fb30 *p = &g_80fb30[j];
        if (p->index < 0)
        {
            me->prev_place = me->place;
            me->place = j;
        }
        else
        {
            list[p->index].place = j;
            if (list[p->index].car >= 0)
            {
                Car_477c90 *c = g_799b38_e477c90[list[p->index].car].car;
                c->prev_place = c->place;
                c->place = j;
            }
        }
    }
}

KEEP_FUNCTION(FUN_477c90)
