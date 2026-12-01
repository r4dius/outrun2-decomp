// Game functions of the m7 share (eleventh batch).
#include "matching.h"
#include <math.h>

struct Vec3_m7k
{
    float x, y, z;
};

// ---------------------------------------------------------------- 511760

struct Car_511760
{
    char pad0[0x40];
    Vec3_m7k pos;
    char pad4c[0x90 - 0x4c];
    float lift;
    int f94;
};

struct Rec_511760
{
    Car_511760 *car;
    char pad[0x38];
};

struct Hook_511760
{
    float time;
    int value;
    int f8;
    int fc;
    int type;
    int slot;
    int f18;
    char pad[0x10];
};

struct Clock_511760
{
    char pad[0x64];
    short time;
    char pad66[0x1f8 - 0x66];
    float speed;
};

struct Race_511760
{
    char pad[0x7660];
    Clock_511760 *clock;
};

struct Item_511760
{
    int state;
    unsigned short t;
    char bounces;
    char pad;
    Vec3_m7k pos;
};

extern int g_85b350;
extern Hook_511760 g_85b358_h[];
extern unsigned char g_79fb48[];
extern Rec_511760 g_799b38_r[];

struct Hooks_511760
{
    int f0;
    Race_511760 *race;
    char pad8[0xc];
    Item_511760 items[1];

    void FUN_511760();
};

__forceinline void copy3_511760(Vec3_m7k *d, const Vec3_m7k *s)
{
    *d = *s;
}

void Hooks_511760::FUN_511760()
{
    float k = 300.0f - race->clock->speed;
    if (0.0f > k)
        k = 0.0f;
    float lead = k * 0.1f;
    for (int i = 0; i < g_85b350; i++)
    {
        int slot = g_85b358_h[i].slot;
        if (slot == -2)
        {
            items[i].state = 3;
            continue;
        }
        if ((g_79fb48[slot] & 3) != 2 || g_85b358_h[i].type != 7)
            continue;
        Car_511760 *car = g_799b38_r[slot].car;
        copy3_511760(&items[i].pos, &car->pos);
        float y = items[i].pos.y + 2.0f;
        items[i].pos.y = y;
        switch (items[i].state)
        {
        case 2:
            car->lift = car->lift + 0.5f;
            items[i].t++;
            if (items[i].t > 30)
            {
                items[i].state = 3;
                items[i].t = 0;
                car->f94 = 0;
                g_85b358_h[i].slot = -2;
            }
            break;
        case 1:
        {
            float s = (float)(sin((float)items[i].t * 0.2f) * 0.25f);
            items[i].pos.y = y + s;
            car->lift = s + 2.0f;
            unsigned short n = items[i].t + 1;
            items[i].t = n;
            if (n % 10 == 0)
                items[i].bounces++;
            if (n > 0x50)
            {
                items[i].state = 2;
                items[i].t = 0;
                car->lift = 0.0f;
            }
            break;
        }
        case 0:
            items[i].pos.y = (float)(sin((float)items[i].t * 0.2f) * 0.25f + y);
            car->lift = 2.0f;
            items[i].t++;
            if ((float)race->clock->time > (float)(g_85b358_h[i].value - 30) + lead)
            {
                items[i].state = 1;
                items[i].t = 0;
                items[i].bounces = 0;
            }
            break;
        }
    }
}
KEEP_METHOD(void, Hooks_511760, FUN_511760, ())

// ---------------------------------------------------------------- 4cab60

struct Row_4cab60
{
    char pad0[0x39c];
    int ready;
    char pad3a0[0x144c - 0x3a0];
};

struct Board_4cab60
{
    void FUN_51cb70(int, int);
};

extern char g_7d68bc;
extern int g_68fa84;

struct Menu_4cab60
{
    char pad0[0x34];
    int top;
    char pad38[0x331 - 0x38];
    char sel;
    char pad332[0x33c - 0x332];
    Board_4cab60 board;
    char pad33d[0x13078 - 0x33d];
    Row_4cab60 rows2[14];
    char pad[0x26458 - 0x13078 - 14 * 0x144c];
    char f26458;
    char state;
    char pad2645a[0x26988 - 0x2645a];
    int mode;

    void FUN_4cab60(char a, int b, int c, int d);
};

// NONMATCHING: 0.53: EXE keeps the done flag in a stack byte (push ecx frame) and 1 in ebx, pushes ebp/edi only on the second path; ours keeps done in bl
void Menu_4cab60::FUN_4cab60(char a, int b, int c, int d)
{
    char done = 0;
    if (!a)
    {
        if (g_7d68bc)
            goto clear;
        if (state != 3 && state != 0)
            return;
        if (!sel)
            return;
        if (d == 1)
        {
            if (sel == 1)
            {
                f26458 = 1;
                top = b;
                g_68fa84 = 5;
                return;
            }
            if (sel == 7)
            {
                sel = 7;
                f26458 = 2;
                top = b;
                g_68fa84 = 0;
                return;
            }
        }
        rows2[b + c].ready = 1;
        top = b;
        g_68fa84 = c;
        return;
    }
    if (g_7d68bc && state != 3)
    {
    clear:
        sel = 0;
        f26458 = 0;
        g_68fa84 = 5;
        return;
    }
    if (state != 3 && (state != 0 || g_7d68bc))
        return;
    if (!sel)
        return;
    if (d == 6)
    {
        int m = mode;
        if (m == 5 && c == 5)
        {
            c = 4;
            sel = 1;
        }
        if (m == 1)
        {
            sel = 0;
            f26458 = 0;
            return;
        }
    }
    else if (d == 1)
    {
        int m = mode;
        if (m == 6)
        {
            sel = 0;
            f26458 = 0;
            return;
        }
        if (m == 1)
        {
            if (sel == 1)
            {
                c = 5;
                f26458 = 1;
                done = 1;
            }
            else if (sel == 7)
            {
                c = 0;
                sel = 7;
                f26458 = 2;
                done = 1;
            }
        }
        if (m == 5)
        {
            b = 0;
            if (sel == 1)
                c = 4;
            else if (sel == 7)
            {
                c = 0;
                sel = 5;
            }
        }
        if (m == 1)
            board.FUN_51cb70(b, b);
        if (done)
        {
            g_68fa84 = c;
            top = b;
            return;
        }
    }
    rows2[c + b].ready = 1;
    g_68fa84 = c;
    top = b;
}
KEEP_METHOD(void, Menu_4cab60, FUN_4cab60, (char, int, int, int))
