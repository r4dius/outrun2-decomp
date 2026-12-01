#include "matching.h"

struct Range_476ca0
{
    float v[4];
};

struct Cfg_80fb0c
{
    char pad0[0x30];
    unsigned char flags;
    char pad31[0x44 - 0x31];
    Range_476ca0 *range;
    Range_476ca0 *range2;
};

struct Lamp_476ca0
{
    char pad0[0x24];
    float period;
    float timer;
    float pad2c;
    float timer2;
    char pad34[0x3c - 0x34];
    unsigned int dist;
    float f40;
    float f44;
    int f48;
    int owner;
    int pad50;
    int active;
    char pad58[0x64 - 0x58];
    int on;
    int on2;
    int off;
    char pad70;
    unsigned char lit;
    char pad72[0x9c - 0x72];
    int heat;
    char padA0[0];
};

extern Cfg_80fb0c *g_80fb0c;
extern unsigned int g_803710;
float FUN_46c570(int i, float scale);

void FUN_476ca0(Lamp_476ca0 *o)
{
    if (o->off || o->dist > g_803710)
    {
        o->lit &= ~1;
        return;
    }
    float lo = 0.333333343f;
    float mid = 1.0f;
    float hi = 7.0f;
    if (g_80fb0c && g_80fb0c->range)
    {
        Range_476ca0 *r = g_80fb0c->range;
        if (r->v[0] != 0.0f)
            lo = r->v[0];
        if (r->v[1] != 0.0f)
            mid = r->v[1];
        if (r->v[2] != 0.0f)
            hi = r->v[2];
    }
    if (o->on)
    {
        if (o->timer > 0.0f)
        {
            o->timer -= 2.0f;
            o->lit |= 1;
            return;
        }
        o->timer = 0.0f;
        o->period = (FUN_46c570(0, hi - mid) + mid) * 60.0f;
        o->on = 0;
    }
    else if (o->timer >= o->period)
    {
        o->on = 1;
        return;
    }
    if (lo >= 0.5f)
        o->timer += 2.0f / lo;
    else
        o->timer += lo * 2.0f;
    o->lit &= ~1;
}

void FUN_476df0(Lamp_476ca0 *o)
{
    if (o->off || o->dist > g_803710)
    {
        o->lit &= ~2;
        return;
    }
    float lo = 0.4f;
    float mid = 2.0f;
    float hi = 6.0f;
    if (g_80fb0c && g_80fb0c->range)
    {
        Range_476ca0 *r = g_80fb0c->range;
        if (r->v[1] != 0.0f)
            lo = r->v[1];
        if (r->v[2] != 0.0f)
            mid = r->v[2];
        if (r->v[3] != 0.0f)
            hi = r->v[3];
    }
    if (o->on)
    {
        if (o->timer > 0.0f)
        {
            o->timer -= 2.0f;
            o->lit |= 2;
            return;
        }
        o->timer = 0.0f;
        o->period = (FUN_46c570(0, hi - mid) + mid) * 60.0f;
        o->on = 0;
    }
    else if (o->timer >= o->period)
    {
        o->on = 1;
        return;
    }
    if (lo >= 0.5f)
        o->timer += 2.0f / lo;
    else
        o->timer += lo * 2.0f;
    o->lit &= ~2;
}

void FUN_476f40(Lamp_476ca0 *o)
{
    if (o->off || o->dist > g_803710)
    {
        o->lit &= ~8;
        return;
    }
    Range_476ca0 *r = g_80fb0c->range2;
    if (!r)
        return;
    float lo = 0.4f;
    float mid = 2.0f;
    float hi = 6.0f;
    if (g_80fb0c->range)
    {
        if (r->v[0] != 0.0f)
            lo = r->v[0];
        if (r->v[1] != 0.0f)
            mid = r->v[1];
        if (r->v[2] != 0.0f)
            hi = r->v[2];
    }
    if (o->on2)
    {
        if (o->timer2 > 0.0f)
        {
            o->timer2 -= 2.0f;
            o->lit |= 8;
            return;
        }
        o->timer2 = 0.0f;
        o->period = (FUN_46c570(0, hi - mid) + mid) * 60.0f;
        o->on2 = 0;
    }
    else if (o->timer >= o->period)
    {
        o->on2 = 1;
        return;
    }
    if (lo >= 0.5f)
        o->timer2 += 2.0f / lo;
    else
        o->timer2 += lo * 2.0f;
    o->lit &= ~8;
}

struct Car_47c8a0
{
    char pad0[0x1c4];
    float speed;
    char pad1c8[0xc36 - 0x1c8];
    unsigned char pos;
};

struct Stats_64df64
{
    char pad0[0x10];
    float f10;
    float f14;
};

extern Lamp_476ca0 *g_80fb00;
extern int g_80fb04;
extern unsigned int g_800d98;
extern unsigned int g_80a5a0;
extern int g_8037b8;
extern Car_47c8a0 *g_799d18_l;
extern Stats_64df64 *g_64df64;
extern const float g_5b4328;
extern const float g_6282e8;
unsigned int FUN_44fdf0();
void FUN_477090(Lamp_476ca0 *o);
void FUN_47bc90(Lamp_476ca0 *o, Car_47c8a0 *car, float scale, float fade);

void FUN_47c8a0()
{
    if (!g_80fb00)
        return;
    if (g_800d98 > 0)
        g_800d98--;
    if (g_80a5a0 > 0)
        g_80a5a0--;
    Car_47c8a0 *car = g_799d18_l;
    float scale = 2.0f;
    if (g_8037b8)
        scale = g_64df64->f14 * 2.0f;
    else if (0.738279819f > car->speed && FUN_44fdf0() >= 0x5e1)
        scale = g_64df64->f10 * 2.0f;
    float fade = 1.0f;
    unsigned int t = FUN_44fdf0();
    if (t < 0x5e1)
        fade = t * 0.000664451800f;
    int on1 = g_80fb0c && (g_80fb0c->flags & 8);
    int on2 = g_80fb0c && (g_80fb0c->flags & 0x10);
    Lamp_476ca0 *o = g_80fb00;
    for (int i = 0; i < g_80fb04; i++, o = (Lamp_476ca0 *)((char *)o + 0xa0))
    {
        if (o->owner >= 0)
            FUN_477090(o);
        else if (o->active)
        {
            if (on1)
                FUN_476ca0(o);
            if (on2)
                FUN_476df0(o);
            FUN_476f40(o);
            FUN_47bc90(o, car, ((float)o->heat * g_6282e8 * g_5b4328 + 1.0f) * scale, fade);
        }
    }
}

KEEP_FUNCTION(FUN_47c8a0)

struct Slot_47ca40
{
    char pad0[0x10];
    int lamp;
};

extern Slot_47ca40 *g_80fb1c;
extern unsigned char g_80fb08;
extern unsigned char g_80fb09;

// NONMATCHING: lamp base and slot pointer get swapped registers (edi/ebx) (0.85)
void FUN_47ca40()
{
    if (!g_80fb00)
        return;
    if (g_800d98 > 0)
        g_800d98--;
    if (g_80a5a0 > 0)
        g_80a5a0--;
    Car_47c8a0 *car = g_799d18_l;
    float scale = 2.0f;
    if (g_8037b8)
        scale = g_64df64->f14 * 2.0f;
    else if (0.738279819f > car->speed && FUN_44fdf0() >= 0x5e1)
        scale = g_64df64->f10 * 2.0f;
    float fade = 1.0f;
    unsigned int t = FUN_44fdf0();
    if (t < 0x5e1)
        fade = t * 0.000664451800f;
    int on1 = g_80fb0c && (g_80fb0c->flags & 8);
    int on2 = g_80fb0c && (g_80fb0c->flags & 0x10);
    int pos = car->pos;
    int i = pos + 1;
    Slot_47ca40 *s = &g_80fb1c[i];
    Lamp_476ca0 *base = g_80fb00;
    Lamp_476ca0 *o;
    for (; i <= g_80fb04; i++, s++)
    {
        o = &base[s->lamp];
        if (o->owner >= 0)
        {
            FUN_477090(o);
            base = g_80fb00;
        }
        else if (o->active)
        {
            if (o->f48 < -0x14 && g_80fb09)
            {
                scale *= fade;
                if (g_80fb08)
                {
                    do
                    {
                        o = &base[s->lamp];
                        o->f40 += ((float)o->heat * g_5b4328 * g_6282e8 + 1.0f) * o->f44 * scale;
                        o->dist = (unsigned short)(int)o->f40;
                        i++;
                        s++;
                    } while (i <= g_80fb04);
                }
                else
                {
                    do
                    {
                        o = &base[s->lamp];
                        if (on1)
                        {
                            FUN_476ca0(o);
                            FUN_476f40(o);
                        }
                        if (on2)
                            FUN_476df0(o);
                        o->f40 += ((float)o->heat * g_5b4328 * g_6282e8 + 1.0f) * o->f44 * scale;
                        o->dist = (unsigned short)(int)o->f40;
                        i++;
                        s++;
                    } while (i <= g_80fb04);
                }
                break;
            }
            if (on1)
            {
                FUN_476ca0(o);
                FUN_476f40(o);
            }
            if (on2)
                FUN_476df0(o);
            FUN_47bc90(o, car, ((float)o->heat * g_5b4328 * g_6282e8 + 1.0f) * scale, fade);
            base = g_80fb00;
        }
    }
    i = pos - 1;
    s = &g_80fb1c[i];
    if (i < 0)
        return;
    do
    {
        o = &base[s->lamp];
        if (o->owner >= 0)
        {
            FUN_477090(o);
            base = g_80fb00;
        }
        else if (o->active)
        {
            if (o->f48 > 0x50 && g_80fb09)
            {
                scale *= fade;
                if (g_80fb08)
                {
                    do
                    {
                        o = &base[s->lamp];
                        o->f40 += ((float)o->heat * g_5b4328 * g_6282e8 + 1.0f) * o->f44 * scale;
                        o->dist = (unsigned short)(int)o->f40;
                        s--;
                    } while (--i >= 0);
                }
                else
                {
                    do
                    {
                        o = &base[s->lamp];
                        if (on1)
                        {
                            FUN_476ca0(o);
                            FUN_476f40(o);
                        }
                        if (on2)
                            FUN_476df0(o);
                        o->f40 += ((float)o->heat * g_5b4328 * g_6282e8 + 1.0f) * o->f44 * scale;
                        o->dist = (unsigned short)(int)o->f40;
                        s--;
                    } while (--i >= 0);
                }
                return;
            }
            if (on1)
                FUN_476ca0(o);
            if (on2)
                FUN_476df0(o);
            FUN_476f40(o);
            FUN_47bc90(o, car, ((float)o->heat * g_5b4328 * g_6282e8 + 1.0f) * scale, fade);
            base = g_80fb00;
        }
        s--;
    } while (--i >= 0);
}

KEEP_FUNCTION(FUN_47ca40)
