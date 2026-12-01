// Game functions from 0x482f20 upwards (eighteenth batch).
#include "matching.h"

struct Ent_841fb0
{
    int id;
    char pad4[4];
    char f8;
    char pad9[3];
    char fc;
    char fd;
    char pade[2];
};
extern Ent_841fb0 g_841fb0_tbl[];
extern signed char g_841fa9;

struct Car_4ad000
{
    int f0;
    unsigned int f4;
    char pad8[8];
    char f10;
    char f11;
    char f12;
    char pad13[0xf0 - 0x13];
    char ff0[0x260 - 0xf0];
    unsigned short f260;
    char pad262[0xb68 - 0x262];
    float fb68;
    char padb6c[0xc5c - 0xb6c];
    unsigned int fc5c;
};
void FUN_4874f0(Car_4ad000 *, int);
void FUN_46f350(Car_4ad000 *);
void FUN_440bd0(int, int);
void FUN_440ba0(int);

void FUN_4ad000(Car_4ad000 *c)
{
    FUN_4874f0(c, 1);
    FUN_46f350(c);
    c->f4 = c->f4 & 0xffffffdc | 0xc0;
    c->fc5c |= 0x2000;
    signed char i = g_841fa9;
    c->f0 = g_841fb0_tbl[i].id;
    c->f10 = g_841fb0_tbl[i].fc;
    c->f11 = g_841fb0_tbl[i].f8;
    g_841fa9 = i + 1;
    c->f12 = g_841fb0_tbl[i].fd;
    FUN_440bd0(c->f0, 0x100);
    FUN_440ba0(0);
}
KEEP_FUNCTION(FUN_4ad000)

extern int g_78026c;
extern int g_780258;
extern Car_4ad000 *g_799d18_car4;
short FUN_49b2d0();
int FUN_47f1a0(int);
int FUN_480220(Car_4ad000 *, int, int);
void FUN_4401d0(int);
void FUN_4a2650(Car_4ad000 *);
void FUN_40a060(void *);
int FUN_47f140(int);

void FUN_4ad080(Car_4ad000 *c)
{
    Car_4ad000 *me = g_799d18_car4;
    if (g_78026c != 0x10 || g_780258 != 0)
        return;
    int lane = c->f0 - 9;
    if (FUN_49b2d0() > 0x3c)
    {
        c->fc5c &= ~0x2000;
        c->fb68 = 0.0f;
        return;
    }
    if (FUN_49b2d0() == 0x3c)
        c->fc5c |= 0x2000;
    if (!FUN_480220(c, lane, FUN_47f1a0(lane)))
        FUN_4401d0(c->f0);
    FUN_4a2650(c);
    FUN_40a060(c->ff0);
    float lim;
    if (FUN_47f140(lane) == 2 && c->f260 - me->f260 > 2)
        lim = 0.75f;
    else
        lim = 0.25f;
    float v = c->fb68;
    if (v > lim)
    {
        v -= 0.006644518114626408f;
        c->fb68 = v;
        if (lim > v)
            c->fb68 = lim;
    }
    else
    {
        v += 0.006644518114626408f;
        c->fb68 = v;
        if (v > lim)
            c->fb68 = lim;
    }
}
KEEP_FUNCTION(FUN_4ad080)
