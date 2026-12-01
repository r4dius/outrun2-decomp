#include "matching.h"
#include <string.h>

struct Car_47d8b0
{
    char pad[0x1c4];
    float speed;
    char pad2[0x1d8 - 0x1c8];
    int f1d8;
    char pad3[0x1f4 - 0x1dc];
    int f1f4;
    char pad4[0x208 - 0x1f8];
    int f208;
};

struct Entry_47d8b0
{
    Car_47d8b0 *car;
    char pad[0x38];
};

extern int g_680ad4;
extern unsigned char g_79fb48[];
extern Entry_47d8b0 g_799b38_e47d8b0[];
extern int g_80fb14;
void FUN_477510();
void FUN_477c90();
void FUN_47c8a0();
char FUN_4b00d0();

// NONMATCHING: the EXE sets up the loop index (edi = 9) before the bound test; 3052 compares with an immediate.
void FUN_47d8b0()
{
    FUN_477510();
    FUN_477c90();
    FUN_47c8a0();
    FUN_477510();
    FUN_477c90();
    FUN_477510();
    FUN_477c90();
    Entry_47d8b0 *e = &g_799b38_e47d8b0[9];
    for (int i = 9; i < g_680ad4 + 8; i++, e++)
    {
        if (g_79fb48[i] & 3)
        {
            Car_47d8b0 *c = e->car;
            c->speed = 0.0f;
            c->f1f4 = 0;
            if (!FUN_4b00d0())
            {
                c->f208 = 1;
                c->f1d8 = 1;
            }
        }
    }
    g_80fb14 = 1;
}

KEEP_FUNCTION(FUN_47d8b0)

extern unsigned char g_79fcce;
extern int g_802e08;
extern int g_780258;
extern int g_78026c;
char FUN_4962a0();
char FUN_4b00e0();
void FUN_47cf00();
void FUN_477e00();
void FUN_47eba0();
void FUN_4791b0();
void FUN_479500();
void FUN_479580();
void FUN_46e460();

void FUN_47ec00()
{
    if ((g_79fcce & 3) == 2)
    {
        g_802e08++;
        if (g_780258 && !FUN_4962a0() && g_780258 != 7 && g_780258 != 8 && g_78026c != 0x13 && g_78026c != 3)
        {
            if (g_80fb14 || (FUN_4b00d0() && FUN_4b00e0()))
            {
                if (g_802e08 & 1)
                    FUN_47cf00();
                else
                {
                    FUN_477510();
                    FUN_477c90();
                }
                FUN_477e00();
            }
            FUN_47eba0();
            FUN_4791b0();
            FUN_479500();
            FUN_479580();
            FUN_46e460();
        }
    }
}

KEEP_FUNCTION(FUN_47ec00)

struct List_446120
{
    void FUN_446120(void *, int, int, int);
};

struct Pad_4461c0
{
    int state;

    int FUN_4461c0();
};

extern char g_65e898[];
extern char g_65e940[];
extern char g_65e968[];
extern char g_65e880[];

struct Screen_4935a0
{
    char pad[0xa28];
    Pad_4461c0 pad_a28;
    char pada2c[0xa3c - 0xa2c];
    List_446120 list;

    void FUN_4935a0();
};

void Screen_4935a0::FUN_4935a0()
{
    char *items;
    int count;
    switch (pad_a28.FUN_4461c0())
    {
    case 2:
        items = g_65e898;
        count = 0x15;
        break;
    case 3:
        items = g_65e940;
        count = 5;
        break;
    case 4:
        items = g_65e968;
        count = 4;
        break;
    case 1:
        items = g_65e880;
        count = 3;
        break;
    default:
        items = g_65e880;
        count = 3;
        break;
    }
    list.FUN_446120(items, count, 0, 10);
}

KEEP_METHOD(void, Screen_4935a0, FUN_4935a0, ())

struct Anim_48bc00
{
    char pad[0x18];
    float values[6];
    int curves[6];
    char pad48;
    unsigned char mask;
};

float FUN_48b970(int, int);

void FUN_48bc00(Anim_48bc00 *a, int t)
{
    if (a && a->mask)
    {
        if (a->mask & 1)
            a->values[0] = FUN_48b970(a->curves[0], t);
        if (a->mask & 2)
            a->values[1] = FUN_48b970(a->curves[1], t);
        if (a->mask & 4)
            a->values[2] = FUN_48b970(a->curves[2], t);
        if (a->mask & 8)
            a->values[3] = FUN_48b970(a->curves[3], t);
        if (a->mask & 0x10)
            a->values[4] = FUN_48b970(a->curves[4], t);
        if (a->mask & 0x20)
            a->values[5] = FUN_48b970(a->curves[5], t);
    }
}

KEEP_FUNCTION(FUN_48bc00)

extern char g_8303e8[16][0x80];
void FUN_42ca60(int);
void FUN_42cc60(float, float);

struct Text_48ef90
{
    char pad[0x4d];
    char custom;
    char pad4e[0x450 - 0x4e];
    int font;
    char pad454[4];
    int timer;
    int limit;
    char pad460[0x478 - 0x460];
    float scale_x;
    float scale_y;
    char pad480[4];
    int line_height;

    void FUN_48eb60();
    int FUN_48ef90();
};

// NONMATCHING: the EXE calls FUN_48eb60 before saving ebx/ebp/edi; 3052 saves them first.
int Text_48ef90::FUN_48ef90()
{
    if (custom)
    {
        FUN_42ca60(font);
        FUN_42cc60(scale_x, scale_y);
    }
    else if (timer > 0 && (!limit || timer < limit))
        return line_height;
    FUN_48eb60();
    int step = line_height;
    int height = step;
    int y = step;
    char *s = g_8303e8[0];
    for (int n = 16; n; n--)
    {
        int len = strlen(s);
        if (len)
            height = y;
        y += step;
        s += 0x80;
    }
    return height;
}

KEEP_METHOD(int, Text_48ef90, FUN_48ef90, ())

struct Box_48e6d0
{
    void FUN_48e6d0(int, int, int, int, int, int);
};

double FUN_4af500();

struct Gauge_48ce20
{
    char pad[0x36];
    short w36;
    unsigned short w38;
    char pad3a[0x41 - 0x3a];
    char b41;
    char b42;
    char pad43[0x4d4 - 0x43];
    Box_48e6d0 box;
    char pad4d8[0x954 - 0x4d8];
    int f954;
    char pad958[0x1280 - 0x958];
    float x;
    float y;
    char pad1288[0x12a8 - 0x1288];
    int f12a8;

    void FUN_48ce20(int a, int b, char c);
};

void Gauge_48ce20::FUN_48ce20(int a, int b, char c)
{
    int px = (int)(x + 17.0f);
    int left = w36 + px - 0x25;
    int py = (int)(y + 38.0f);
    short h = w38;
    if (b42 || b41)
        h -= 0x20;
    int top = h - f12a8 + py - 0x50;
    FUN_4af500();
    if (c)
        left -= 12;
    f954 = 1;
    box.FUN_48e6d0(a, px, py, left, top, b);
}

KEEP_METHOD(void, Gauge_48ce20, FUN_48ce20, (int, int, char))

struct Car_49f410
{
    char pad[4];
    unsigned int flags;
    char pad8[0x11 - 8];
    char b11;
    char b12;
    char pad13;
    float v14;
    float v18;
    float v1c;
    char pad20[0x2c - 0x20];
    short w2c;
    short w2e;
    short w30;
    char pad32[0xb0 - 0x32];
    char mb0[0xf0 - 0xb0];
    char mf0[0x160 - 0xf0];
    short w160;
    short w162;
    short w164;
    short w166;
    char pad168[0x1c4 - 0x168];
    float f1c4;
    char pad1c8[0x30c - 0x1c8];
    float f30c;
};

char FUN_4523c0();
char FUN_4523d0();
void FUN_40a060(void *);
void FUN_4f6e40(Car_49f410 *);
void FUN_46ba20(Car_49f410 *);
void FUN_46bbc0(Car_49f410 *);

void FUN_49f410(Car_49f410 *c)
{
    c->b11 = FUN_4523c0();
    c->b12 = FUN_4523d0();
    c->w30 = 0;
    c->w2e = 0;
    c->w2c = 0;
    c->w160 = 0;
    c->w162 = 0;
    c->w166 = 0;
    c->w164 = 0;
    c->v1c = 0.0f;
    c->v18 = 0.0f;
    c->v14 = 0.0f;
    c->f1c4 = 0.0f;
    c->flags = (c->flags & ~0x42) | 1;
    c->f30c = 0.01f;
    FUN_40a060(c->mb0);
    FUN_40a060(c->mf0);
    FUN_4f6e40(c);
    FUN_46ba20(c);
    FUN_46bbc0(c);
}

KEEP_FUNCTION(FUN_49f410)

struct Slot_449fa0
{
    void *table;
};

extern int g_68ea10[];
extern int g_8303a0;
extern int g_8303a4;
extern int g_8303a8;
extern char g_844a08[];
extern char g_83039c;
void FUN_40ec60(int);
void FUN_44c0a0(int);
void FUN_49fa60();
void FUN_49a650();
void FUN_44c0d0();
Slot_449fa0 *FUN_449fa0(int);

struct Menu_48c170
{
    int pad;
    int current;
    char ready;
    char pad9[0x90 - 9];
    char mode;

    void FUN_48c170(int index, char mode);
};

// NONMATCHING: the EXE loads the current entry into esi before the stores; 3052 stores it through eax.
void Menu_48c170::FUN_48c170(int index, char m)
{
    current = index;
    mode = m;
    ready = 1;
    FUN_40ec60(0);
    FUN_44c0a0(10);
    FUN_49fa60();
    FUN_49a650();
    FUN_44c0d0();
    FUN_49a650();
    int cur = current;
    int i = cur + 1;
    if (i >= 30)
        i = 0;
    int next = g_68ea10[i];
    i = cur - 1;
    if (i < 0)
        i = 29;
    int now = g_68ea10[cur];
    int prev = g_68ea10[i];
    g_8303a0 = prev;
    g_8303a4 = now;
    g_8303a8 = next;
    FUN_449fa0(1)->table = g_844a08;
    FUN_449fa0(2)->table = g_844a08;
    g_83039c = 0;
}

KEEP_METHOD(void, Menu_48c170, FUN_48c170, (int, char))

struct Vec4_46c090
{
    float x, y, z, w;
};

struct Light_46c090
{
    int pad[2];
    Vec4_46c090 color;
};

struct Car_46c090
{
    char pad[0x11];
    char kind;
    char pad12[0x58 - 0x12];
    float shade;
    char pad5c[0xb0 - 0x5c];
    char matrix[0x40];
};

Light_46c090 *FUN_4082b0(int, int, int);
void FUN_40d840(int);
void FUN_409f90(void *);
void FUN_46a560(Car_46c090 *, int, int);
void FUN_40a010();

void FUN_46c090(Car_46c090 *c)
{
    Light_46c090 *l = FUN_4082b0(2, 0, 0);
    float s = c->shade;
    Vec4_46c090 *col = &l->color;
    Vec4_46c090 saved = *col;
    col->x *= s;
    col->y *= s;
    col->z *= s;
    FUN_40d840(2);
    FUN_409f90(c->matrix);
    FUN_46a560(c, c->kind, 0);
    FUN_40a010();
    *col = saved;
    FUN_40d840(2);
}

KEEP_FUNCTION(FUN_46c090)
