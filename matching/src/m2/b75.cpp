#include "matching.h"

struct Vec3_462410
{
    float x, y, z;
};

struct Obj_462410
{
    char pad0[0x40];
    Vec3_462410 pos;
    char pad4c[0x5c - 0x4c];
    int kind;
};

struct Slot_462410
{
    Obj_462410 *obj;
    char pad4[0x3c - 4];
};

struct Car_462410
{
    char pad0[4];
    unsigned int low : 17;
    unsigned int jumping : 1;
    unsigned int b18 : 1;
    unsigned int crashed : 1;
    unsigned int b20 : 6;
    unsigned int ghost : 1;
    unsigned int high : 5;
    char pad8[0x14 - 8];
    Vec3_462410 pos;
    char pad20[0x64 - 0x20];
    short line;
    char pad66[0x1c4 - 0x66];
    float speed;
    char pad1c8[0x2f0 - 0x1c8];
    unsigned int state;
    char pad2f4[0xdd4 - 0x2f4];
    int target;
};

extern Car_462410 *g_799d18_t;
extern Slot_462410 g_799b38_t[];
extern Slot_462410 g_79a2b8_t[];
extern unsigned char g_79fb68[];
extern signed char g_7f8ad2;
extern float g_7f8abc;
extern short g_7f8ad0;
extern int g_7f8ac0;
extern int g_7f8ac4;
extern short g_7f8ac8;
extern short g_7f8aca;
extern short g_7f8acc;
extern short g_7f8ace;
extern int g_7f23c4;
extern int g_7f8afc;
int FUN_453720(int);
float FUN_40f140(const Vec3_462410 *, const Vec3_462410 *);
void FUN_45bd30(int, int, int);

// NONMATCHING: 3052 keeps the car flags in a register and does the short counters in 32 bits
void FUN_462410()
{
    Car_462410 *car = g_799d18_t;
    int jumping = car->jumping;
    int score;
    switch (g_7f8ad2)
    {
    case 1:
        g_7f8abc += 0.1f;
        if (g_7f8abc >= 1.0f)
        {
            g_7f8abc = 1.0f;
            g_7f8ad0 = 0x78;
            g_7f8ad2 = 2;
            goto check;
        }
        break;
    case 2:
        if (g_7f8ad0-- <= 0)
            g_7f8ad2 = 3;
        break;
    case 3:
        g_7f8abc -= 0.02f;
        if (0.0f >= g_7f8abc)
        {
            g_7f8abc = 0.0f;
            g_7f8ad2 = 0;
            goto scan;
        }
        break;
    case 0:
        g_7f8abc = 0.0f;
        goto scan;
    }
    if (g_7f8abc > 0.0f)
    {
    check:
        if (car->crashed || (car->state & 1) || FUN_453720(2))
            g_7f8ad2 = 3;
    }
    else
    {
    scan:
        for (int i = 0; i < 250; i++)
        {
            if ((g_79fb68[i] & 3) == 2 && g_79a2b8_t[i].obj->kind == 0x10 &&
                2.0f > FUN_40f140(&g_79a2b8_t[i].obj->pos, &car->pos))
                g_7f8ad2 = 1;
        }
    }
    if (g_7f8abc > 0.5f)
    {
        float r = (float)g_7f8ac8 / ((g_7f8ace - g_7f8acc) * 0.8f);
        if (r > 1.0f)
            r = 1.0f;
        score = (int)(r * 560000.0f);
        g_7f8ac0 = score;
        if (car->line > g_7f8aca)
            g_7f8ac8 += car->line - g_7f8aca;
    }
    else
        score = g_7f8ac0;
    g_7f8aca = car->line;
    if (jumping)
        g_7f8ac4 += 0x9c4;
    else if (car->crashed || (car->state & 1))
        g_7f8ac4 += 0x186a0;
    else if (car->target != 0x19a)
    {
        float mine = car->speed;
        float other = ((Car_462410 *)g_799b38_t[car->target].obj)->speed;
        if (car->ghost)
        {
            if (other > mine)
            {
                g_7f8ac4 += 0x7530;
                g_7f23c4 -= 0x186a0;
                FUN_45bd30(0x14a, 0x3c, 5);
            }
        }
        else if (mine > other)
            g_7f8ac4 += 0xd05;
    }
    g_7f8afc = score - g_7f8ac4;
}

KEEP_FUNCTION(FUN_462410)
