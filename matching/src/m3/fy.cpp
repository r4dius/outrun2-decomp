// Course setup tables of the m3 share (register-convention cluster 4efaf0).
#include "matching.h"

struct Setup_m3fy
{
    short w0;
    char b2;
    char b3;
    short w4;
    short w6;
    short w8;
    short wa;
    short wc;
    short we[6];
    short w1a[4];
    short w22[3];
    short w28;
    short w2a[5];
    short w34[2];
    short w38[4];
    short w40;
    short w42[2];
};

struct Opts_m3fy
{
    char pad0[4];
    signed char level;
};

struct Spot_m3fy
{
    int f0;
    char pad4[4];
    short w8;
};

extern Setup_m3fy g_84bf60[5];
extern Setup_m3fy g_84c6f8;
extern short g_84bfa6;
extern int g_84ce6c;
extern Setup_m3fy *g_84cc18;
extern int g_780258;

void FUN_449a60(void *, const void *, unsigned int);
int FUN_45c440();
int FUN_44be30();
Opts_m3fy *FUN_4efb90(Spot_m3fy *);

void FUN_4ef730(Setup_m3fy *s)
{
    s->b2 = 2;
    s->b3 = 2;
    s->w0 = 0;
    s->w4 = 10;
    s->w6 = 1;
    s->w8 = 0x32;
    s->wa = 6;
    s->wc = 0x64;
    s->we[0] = 0xfa;
    s->we[1] = 0xfa;
    s->we[2] = 0xfa;
    s->we[3] = 0xfa;
    s->we[4] = 0xfa;
    s->we[5] = 0xfa;
    s->w1a[0] = 0x12c;
    s->w1a[1] = 0x140;
    s->w1a[2] = 0x15e;
    s->w1a[3] = 0x17c;
    s->w22[0] = 0x1ae;
    s->w22[1] = 0x1ae;
    s->w22[2] = 0x1ae;
    s->w28 = 0x208;
    s->w2a[0] = 0x46;
    s->w2a[1] = 0x4b;
    s->w2a[2] = 0x50;
    s->w2a[3] = 0x55;
    s->w2a[4] = 0x5a;
    s->w34[0] = 0x5f;
    s->w34[1] = 0x5f;
    s->w38[0] = 0x4b;
    s->w38[1] = 0x50;
    s->w38[2] = 0x55;
    s->w38[3] = 0x5a;
    s->w40 = 0x5f;
    s->w42[0] = 0x62;
    s->w42[1] = 0x62;
}

int FUN_4efaf0(const void *src)
{
    if (!g_84ce6c)
    {
        if (!src)
        {
            FUN_4ef730(g_84bf60);
            g_84bfa6 = -1;
            g_84ce6c = 1;
            return 0;
        }
        FUN_449a60(g_84bf60, src, 0x15e);
        g_84ce6c = 1;
    }
    return 0;
}
KEEP_FUNCTION(FUN_4efaf0)

// NONMATCHING: the EXE keeps g_780258 in esi from the scale test to the final mode-2 check and uses edi for the conversions; ours re-reads it; frame is one slot larger in the EXE
Setup_m3fy *FUN_4f0030(Spot_m3fy *o, Opts_m3fy *opts)
{
    if (g_84cc18)
        return g_84cc18;
    if (g_780258 == 2 && FUN_45c440() == 0xe)
    {
        FUN_4ef730(&g_84c6f8);
        return &g_84c6f8;
    }
    Setup_m3fy *src;
    short i;
    if (o->f0)
    {
        if (o->w8 >= 0x78 && FUN_44be30())
        {
            src = &g_84bf60[0];
            goto copy;
        }
        for (i = 0; i < 5; i++)
        {
            if (g_84bf60[i].w0 == -1)
            {
                src = &g_84bf60[4];
                goto copy;
            }
        }
        goto done;
    }
    else
    {
        short w = o->w8;
        g_84c6f8 = g_84bf60[0];
        for (i = 0; i < 5; i++)
        {
            if (g_84bf60[i].w0 == -1)
                goto done;
            if ((unsigned short)g_84bf60[i].w0 <= w && (unsigned short)g_84bf60[i + 1].w0 > w)
            {
                src = &g_84bf60[i];
                goto copy;
            }
        }
        goto done;
    }
copy:
    g_84c6f8 = *src;
done:
    if (!opts)
        opts = FUN_4efb90(o);
    g_84c6f8.w4 = opts->level < 10 ? 10 : 7;
    int mode = g_780258;
    float scale;
    if (mode == 3 || mode == 4)
        scale = 0.8f;
    else
        scale = 1.0f;
    volatile float f[6];
    int k;
    short *sp = &g_84c6f8.w1a[1];
    volatile float *fp = f;
    for (k = 6; k; k--)
        *fp++ = (float)*sp++;
    f[5] = 473.0f;
    f[4] = 408.5f;
    f[3] = 387.0f;
    f[0] = 270.8999938964844f;
    f[1] = 309.6000061035156f;
    f[2] = 309.6000061035156f;
    sp = &g_84c6f8.w1a[1];
    fp = f;
    for (k = 6; k; k--)
        *sp++ = (short)(int)(*fp++ * scale);
    g_84c6f8.we[0] = 0xfa;
    g_84c6f8.we[1] = 0xfa;
    g_84c6f8.we[2] = 0xfa;
    g_84c6f8.we[3] = 0x122;
    g_84c6f8.we[4] = 0x122;
    g_84c6f8.w2a[0] = 0x23;
    g_84c6f8.w2a[2] = 0x23;
    g_84c6f8.we[5] = 0x136;
    g_84c6f8.w6 = 1;
    g_84c6f8.w2a[1] = 0x28;
    g_84c6f8.w2a[3] = 0x32;
    g_84c6f8.w2a[4] = 0x3c;
    g_84c6f8.w34[0] = 0x5e;
    g_84c6f8.w38[0] = 0x46;
    g_84c6f8.w38[2] = 0x4b;
    g_84c6f8.w38[1] = 0x4b;
    g_84c6f8.w38[3] = 0x5d;
    g_84c6f8.w40 = 0x5f;
    g_84c6f8.w42[0] = 0x61;
    if (mode == 2)
    {
        g_84c6f8.b2 = 10;
        g_84c6f8.b3 = 10;
        g_84c6f8.w4 = 8;
    }
    return &g_84c6f8;
}
KEEP_FUNCTION(FUN_4f0030)
