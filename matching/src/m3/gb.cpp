// Race frame update of the m3 share (register-convention cluster 4f2df0).
#include "matching.h"
#include <stdlib.h>

struct Obj_m3gb
{
    char pad0[4];
    unsigned int flags;
    char pad8[8];
    unsigned char b10;
    char pad11[0x53];
    short dist;
    char pad66[0xfc];
    short steer;
    char pad164[0x28];
    short start;
    char pad18e[0x36];
    float speed;
    char pad1c8[0x7c];
    unsigned int surf;
    char pad248[0x9ee];
    unsigned char rank;
    char padc37[0x22d];
    float limit;
    float grip;
};

struct Slot_m3gb
{
    Obj_m3gb *obj;
    char pad4[0x38];
};

extern Slot_m3gb g_799b38[];
extern Obj_m3gb *g_799d18;
extern unsigned char g_79fb50;
extern int g_780258;
extern int g_78026c;
extern int g_84df04;
extern unsigned char g_84df10;
extern unsigned char g_84df38;

char FUN_4957f0();
char FUN_4b00d0();
void FUN_4f2660();
void FUN_4f2860();
int FUN_44fe40();
int FUN_450570();
void FUN_4f2b20(int);
void FUN_4f2cd0();
unsigned int FUN_44ff10();
bool FUN_4b00e0();
void FUN_4b9770(Obj_m3gb *, int, int, int);
short FUN_49b2d0();
unsigned char FUN_45a2b0(int);

void FUN_4f25e0(int idx)
{
    Obj_m3gb *o = g_799b38[idx].obj;
    o->flags &= ~0x3000;
    if (FUN_49b2d0() > 0x3c)
    {
        unsigned char v = FUN_45a2b0(o->b10);
        g_84df10 = v;
        g_84df38 = v;
        return;
    }
    g_84df38 = g_84df10;
    g_84df10 = FUN_45a2b0(o->b10);
    if (g_84df38 > g_84df10)
        o->flags |= 0x1000;
    else if (g_84df38 < g_84df10)
        o->flags |= 0x2000;
}

extern const float g_5c68e0;
extern const float g_628244;
void FUN_4f2df0()
{
    if (FUN_4957f0())
        return;
    if (FUN_4b00d0())
        FUN_4f2660();
    if ((g_79fb50 & 3) == 2 && (g_780258 == 3 || g_780258 == 4))
        FUN_4f25e0(8);
    FUN_4f2860();
    FUN_44fe40();
    if (g_78026c == 0x13 && !g_84df04)
    {
        g_84df04 = 1;
        FUN_4f2b20((int)(FUN_450570() * 0.016611294820904732f));
    }
    if (g_78026c != 0x13 && g_78026c == 0x1b && !g_84df04)
        g_84df04 = 1;
    FUN_4f2cd0();
    if ((g_79fb50 & 3) == 2 && !FUN_44ff10())
    {
        float scale = 1.0f;
        if (g_78026c != 0x10)
            return;
        Obj_m3gb *o = g_799d18;
        int d = abs(o->dist - o->start);
        if (g_780258 == 9)
        {
            if (FUN_4b00e0())
            {
                switch (o->rank)
                {
                case 0:
                    scale = 4.0f;
                    break;
                case 1:
                    scale = 3.0f;
                    break;
                case 2:
                    scale = 2.0f;
                    break;
                }
            }
            else
                scale = 0.5f;
        }
        if (!(o->surf & 0x9c))
        {
            if (o->grip > 0.18f && abs(o->steer) < 1500 && o->speed > o->limit)
                FUN_4b9770(o, 0, (int)((float)(short)d * g_5c68e0 * scale), 0);
            else if (o->surf & 0x2003f00)
                FUN_4b9770(o, 0, (int)((float)(short)d * g_628244 * scale), 0);
            else
                FUN_4b9770(o, 0, (int)((float)(short)d * g_628244 * scale), 0);
        }
    }
}
KEEP_FUNCTION(FUN_4f2df0)
