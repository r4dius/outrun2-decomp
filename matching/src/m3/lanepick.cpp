// AI lane choice: rates the six lanes from the traffic around the car and picks the free one.
#include "matching.h"
#include <stdlib.h>

struct Car_m3ln
{
    int idx;
    unsigned int f4;
    char pad8[0xc - 0x8];
    unsigned int fc;
    char pad10[0x5c - 0x10];
    int f5c;
    char pad60[0x64 - 0x60];
    short w64;
    signed char c66;
    char pad67[0x1c4 - 0x67];
    float z;
    char pad1c8[0x314 - 0x1c8];
    Car_m3ln *next;
    Car_m3ln *prev;
    char pad31c[0x324 - 0x31c];
    int mode;
    char pad328[0xbf0 - 0x328];
    float lanes[6];
    char padc08[0xc32 - 0xc08];
    signed char lane;
    unsigned char mask;
    char padc34[0xd20 - 0xc34];
    unsigned char seg;
    char padd21[0xd24 - 0xd21];
};

struct Ent_m3ln
{
    unsigned short a;
    unsigned short b;
    unsigned short c;
};

struct Tab6_m3ln
{
    char data[0x1030];
};

struct Tab12_m3ln
{
    char data[0x70c];
};

float FUN_449390(float v);

extern const float g_59943c;
extern const float g_802af0[][24];
extern float g_628064;
extern float g_62806c;
extern float g_628244;
extern Tab6_m3ln g_804480[][6];
extern Tab12_m3ln g_80a670[][12];

static __forceinline char *Tab_m3ln(Car_m3ln *o, int l, int seg)
{
    if (!o->f5c)
    {
        if (l >= 6)
            return 0;
        return g_804480[seg][l].data;
    }
    return g_80a670[seg][l].data;
}

static __forceinline void Spread_m3ln(Car_m3ln *o, int l, int seg, float w, float *lanes)
{
    char *base = Tab_m3ln(o, l, seg);
    for (int j = 0; j < 6; j++)
    {
        if (j == l)
            continue;
        char *t = Tab_m3ln(o, j, seg);
        if (((Ent_m3ln *)(o->w64 * 6 + t + 4))[0].a == ((Ent_m3ln *)(o->w64 * 6 + base + 4))[0].a
            && !((unsigned short)(((Ent_m3ln *)(o->w64 * 6 + t + 4))[0].c ^ ((Ent_m3ln *)(o->w64 * 6 + base + 4))[0].c) & 0x7fff)
            && ((Ent_m3ln *)(o->w64 * 6 + t + 4))[0].b == ((Ent_m3ln *)(o->w64 * 6 + base + 4))[0].b
            && w > lanes[j])
            lanes[j] = w;
    }
}

static __forceinline signed char Near_m3ln(float *lanes, signed char cur, int curi, int d)
{
    signed char lo = cur - d;
    if (lo < 0)
        lo = 0;
    signed char hi = cur + d;
    if (hi > 5)
        hi = 5;
    if (lanes[hi] > lanes[lo])
        return lo;
    if (lanes[lo] == lanes[hi])
    {
        int dh = abs(curi - hi);
        if (abs(curi - lo) < dh)
            return lo;
    }
    return hi;
}

// NONMATCHING: register allocation through the lane search (lane kept in memory), loop exit layout
signed char FUN_479f50(Car_m3ln *car, signed char lane)
{
    float th;
    if (car->fc & 0x200000)
        th = 3.5f;
    else if ((car->fc & 0x20000) && (car->fc & 0x8000000))
        th = 2.0f;
    else
        th = (-1.5f);
    signed char cur = car->lane;
    unsigned char mask = car->mask;
    int count = 0;
    signed char want = lane;
    float lanes[6];
    lanes[0] = (-3.4028235e+38f);
    if (mask & 0x20)
        lanes[0] = g_59943c;
    lanes[1] = (-3.4028235e+38f);
    if (mask & 0x10)
        lanes[1] = g_59943c;
    lanes[2] = (-3.4028235e+38f);
    if (mask & 0x8)
        lanes[2] = g_59943c;
    lanes[3] = (-3.4028235e+38f);
    if (mask & 0x4)
        lanes[3] = g_59943c;
    lanes[4] = (-3.4028235e+38f);
    if (mask & 0x2)
        lanes[4] = g_59943c;
    lanes[5] = (-3.4028235e+38f);
    if (mask & 0x1)
        lanes[5] = g_59943c;
    Car_m3ln *o = car->prev;
    int first = 1;
    int dir;
    if (o)
    {
        if (o->prev)
            o = o->prev;
        dir = 1;
    }
    else
    {
        o = car->next;
        dir = 0;
    }
    for (int n = 9; o; )
    {
        if (o == car)
            dir = 0;
        else
        {
            float dist = g_802af0[car->idx][o->idx];
            if (dir)
            {
                if (dist > 12.0f)
                    goto next;
            }
            else if (dist > 1e+02f)
                break;
            float dz = car->z - o->z;
            if (dir == 1 || (dir == 0 && first == 1))
            {
                if ((o->f4 & 1) && (car->fc & 0x600) && g_628064 > FUN_449390(dz))
                    break;
            }
            count++;
            first = dir;
            if (dir)
                dz = 0.0f - dz;
            if (dz >= 0.0f)
                dist = 1e+02f - dist;
            if (6.0f > dist)
            {
                dz = 0.0f > dz ? (-1.0f) : g_62806c;
                dist = 1e+02f;
            }
            float w = dz * dist;
            if (o->mode >= 0 && o->mode <= 2 && w > 0.0f)
                w *= g_628244;
            int ol = o->lane;
            if (w > lanes[ol])
                lanes[ol] = w;
            int seg = o->seg;
            Spread_m3ln(o, ol, seg, w, lanes);
            signed char nl = o->c66;
            if (nl < 0 || nl == o->lane)
                goto next;
            int nli = nl;
            if (abs(nli - ol) != 1)
                goto next;
            if (w > lanes[nli])
                lanes[nli] = w;
            Spread_m3ln(o, nli, seg, w, lanes);
        }
    next:
        o = o->next;
        if (++n >= 0x20)
            break;
    }
    car->lanes[0] = lanes[0];
    car->lanes[1] = lanes[1];
    car->lanes[2] = lanes[2];
    car->lanes[3] = lanes[3];
    car->lanes[4] = lanes[4];
    car->lanes[5] = lanes[5];
    signed char b = lane;
    if (count > 0)
    {
        float v = lanes[want];
        if (v > th)
        {
            int curi = cur;
            signed char best = lane;
            signed char step = cur - want >= 0 ? 1 : -1;
            signed char l = lane;
            do
            {
                l += step;
                if (l >= 0 && l <= 5 && v > lanes[l])
                {
                    v = lanes[l];
                    best = l;
                }
            } while (l != cur && l >= 0 && l <= 5);
            b = best;
            if (lanes[b] > th)
            {
                float v2 = lanes[want];
                signed char b2 = want;
                for (l = want - step; l >= 0 && l <= 5; l -= step)
                {
                    if (v2 > lanes[l])
                    {
                        v2 = lanes[l];
                        b2 = l;
                    }
                }
                if (b2 != b && v > v2)
                    b = b2;
                if (lanes[b] > th)
                {
                    float v3 = lanes[cur];
                    signed char b3 = cur;
                    for (l = cur + step; l >= 0 && l <= 5; l += step)
                    {
                        if (v3 > lanes[l])
                        {
                            v3 = lanes[l];
                            b3 = l;
                        }
                    }
                    if (b3 == b || !(v2 > v3))
                        b3 = b;
                    b = b3;
                    if (lanes[b] > lanes[want])
                        b = want;
                    if (!(lanes[b] < lanes[cur]))
                    {
                        b = cur;
                        if (lanes[cur] > th)
                        {
                            signed char p = Near_m3ln(lanes, cur, curi, 1);
                            if (lanes[cur] > lanes[p])
                                b = p;
                            if (!(lanes[b] < lanes[cur]))
                            {
                                b = cur;
                                if (lanes[cur] > th)
                                {
                                    p = Near_m3ln(lanes, cur, curi, 2);
                                    if (lanes[cur] > lanes[p])
                                        b = p;
                                    if (!(lanes[b] < lanes[cur]))
                                    {
                                        b = cur;
                                        if (lanes[cur] > th)
                                        {
                                            p = Near_m3ln(lanes, cur, curi, 3);
                                            if (lanes[cur] > lanes[p])
                                                b = p;
                                            if (lanes[cur] > lanes[b])
                                                b = cur;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        signed char a = cur;
        signed char diff = b - cur;
        if (diff)
        {
            signed char st = diff > 0 ? 1 : -1;
            for (;;)
            {
                a += st;
                if (lanes[a] > 6.0f)
                {
                    a -= st;
                    break;
                }
                if (a == b)
                    break;
            }
            b = a;
        }
        if (b < 0)
            return 0;
        if (b > 5)
            return 5;
    }
    return b;
}
