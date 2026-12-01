#include "matching.h"
#include <math.h>

struct Vec3_40f480
{
    float x, y, z;
};

struct Vec4_449e70
{
    Vec3_40f480 v;
    float w;
};

float FUN_449390(float);
void FUN_40a7d0(Vec3_40f480 *, const Vec3_40f480 *);

// NONMATCHING: the EXE multiplies inv by t.x from a register copy (operand order)
float FUN_449e70(float scale, const Vec4_449e70 *in, Vec4_449e70 *out)
{
    Vec3_40f480 l = in->v;
    Vec3_40f480 t;
    FUN_40a7d0(&t, &l);
    Vec3_40f480 o;
    float inv;
    if (1.1920929e-07f > fabs(t.z))
    {
        inv = 0.0f;
        o.z = inv;
        o.y = inv;
        o.x = inv;
    }
    else
    {
        inv = scale / (0.0f - t.z);
        o.x = t.x * inv;
        o.y = t.y * inv;
        o.z = t.z;
    }
    out->v = o;
    out->w = FUN_449390(in->w * inv);
    return inv;
}

KEEP_FUNCTION(FUN_449e70)

extern float g_62812c;

void FUN_449b30(unsigned short *h, unsigned short *m, unsigned short *s, unsigned short *ms, unsigned int frames, float frac)
{
    float t = ((float)frames + frac) * g_62812c;
    unsigned short sec = (unsigned short)(int)t;
    t -= (float)sec;
    float k = 1e+03f;
    *s = sec;
    t *= k;
    if (0.0f > t)
    {
        sec--;
        t = k + t;
        *s = sec;
    }
    unsigned short milli = (unsigned short)(int)t;
    *ms = milli;
    if (milli >= 1000)
    {
        *ms = milli - 1000;
        (*s)++;
    }
    *m = *s / 60;
    *s = *s % 60;
    *h = *m / 60;
    *m = *m % 60;
}

KEEP_FUNCTION(FUN_449b30)

struct Entry_7b11d8
{
    int id;
    int (*fn)();
};

struct Stack_44651c
{
    void FUN_446fc0();
    void FUN_446ea0(int);
};

struct Game_443eb0
{
    char pad[0x218];
    int mode;
    int next;
    char depth;
    char a[32];
    char b[32];
    char pad261[0x51c - 0x261];
    Stack_44651c stack;

    void FUN_442f50(int);
    char FUN_443060();
    int FUN_443eb0(int id);
};

extern Entry_7b11d8 g_7b11d8[0x53];
extern int g_780258;
extern int g_78026c;
char FUN_43f9c0();
void FUN_43f9e0(int);
void FUN_440930();
int FUN_43f8e0();

int Game_443eb0::FUN_443eb0(int id)
{
    int i;
    for (i = 0; i < 0x53; i++)
    {
        if (g_7b11d8[i].id == id)
            break;
    }
    if (i == 0x53)
        return 0;
    if (depth < 32)
    {
        depth++;
        a[depth] = a[depth - 1];
        b[depth] = b[depth - 1];
        stack.FUN_446fc0();
    }
    stack.FUN_446ea0(id);
    FUN_442f50(id);
    if (mode == 3 && !FUN_43f9c0() && !FUN_443060())
    {
        if (g_780258 != 4)
        {
            FUN_43f9e0(1);
            FUN_440930();
        }
        if (g_78026c == 16 || FUN_43f8e0() == 16)
            next = 18;
    }
    return g_7b11d8[i].fn();
}

KEEP_METHOD(int, Game_443eb0, FUN_443eb0, (int))

struct Slot_440240
{
    char pad[0x2c];
    int busy;
    char pad30[0x3c - 0x30];
};

extern Slot_440240 g_799b30_s440240[];
extern unsigned char g_79fb48[];

// NONMATCHING: the EXE keeps the slot index in eax and the flags in cl
void FUN_440240()
{
    for (int i = 0; i < 410; i++)
    {
        if (g_799b30_s440240[i].busy != 0)
            continue;
        char c = g_79fb48[i];
        if (c & 1)
            c &= ~1;
        else if (c & 2)
            c = (c & ~2) | 4;
        else
            continue;
        g_79fb48[i] = c;
    }
}

KEEP_FUNCTION(FUN_440240)
