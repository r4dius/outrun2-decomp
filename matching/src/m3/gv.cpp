#include "matching.h"
#include <stdlib.h>

struct Item_m3gv
{
    int f0;
    char pad4[4];
    unsigned short state : 2;
    unsigned short rest8 : 14;
    unsigned char fa0 : 1;
    unsigned char fa1 : 7;
    char padb[0x10 - 0xb];
    short w10;
    char pad12[0x15 - 0x12];
    unsigned char b15;
    char pad16[0x18 - 0x16];
    char b18;
    char sel;
    char prev;
    char pad1b[0x20 - 0x1b];
    char b20;
    char b21;
    char pad22;
    char b23;
    char pad24[0x27 - 0x24];
    char b27;
    char pad28[0x3c - 0x28];
    int f3c;
    int f40;
    int f44;
    char b48;
    char pad49;
    char b4a;
    char b4b;
    char pad4c[0x54 - 0x4c];
    int f54;
};

struct Entry_m3gv
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
};

struct Anim_m3gv
{
    int id;
    int start;
    int end;
};

struct Pad_m3gv
{
    char pad0[0x518];
    int f518;
};

struct Sounds_m3gv
{
    char pad0[0xac];
    unsigned int ids[1];
};

extern int g_8449e8;
extern int g_84a238;
extern char g_84a2a4;
extern char g_84a248;
extern int g_84a21c;
extern int g_8449cc;
extern int g_8449c4;
extern int g_844958;
extern int g_8449bc;
extern int g_8449c0;
extern char g_84a293;
extern char g_84a292;
extern char g_84a291;
extern int g_84a298;
extern float g_84a284;
extern float g_84a280;
extern float g_84a270;
extern float g_84a294;
extern int g_844a00;
extern Sounds_m3gv *g_6898d8;
extern short g_84494c;
extern int g_84a2ac;
extern int g_8449fc;
extern Entry_m3gv *g_5c8d00[];
extern Anim_m3gv g_5c7170[];

Pad_m3gv *FUN_4035f0();
int FUN_4536c0(int);
int FUN_4536f0(int);
int FUN_4bfac0();
int FUN_428460(int id, int a, int b, int c, int d);
int FUN_428440(int id, int a, int b, int c);
void FUN_428800(int h, float v);
void FUN_4285a0(int h);
int FUN_428880(int h);
void FUN_4288c0(int h, int v);
void FUN_4bf970();
void FUN_4c2430();
void FUN_4c0eb0(Item_m3gv *it, int mode, int flag);
int FUN_4bfb20();
int FUN_4493c0();
void FUN_424940(int);
void FUN_43f950(int);
unsigned char FUN_456d60();
unsigned char FUN_455ad0();
void FUN_48b1d0(unsigned char);
unsigned char FUN_48f970(int);
int FUN_45aa50();
void FUN_401000(int, int, int);
void FUN_4c2ac0(int, unsigned char);
void FUN_48b1b0(unsigned char);
char FUN_48b1c0();
void FUN_427b10(char c, int t, int on);

void FUN_4c0340(Item_m3gv *it)
{
    if (!g_8449e8)
        return;
    g_84a238 = 0;
    g_84a2a4 = 0;
    if (FUN_4035f0()->f518 <= 0 && FUN_4536c0(0x10))
    {
        if (g_84a248 < 10)
        {
            g_84a248++;
            return;
        }
        g_84a238 = 1;
        g_84a2a4 = 1;
        int d = FUN_4bfac0();
        if ((FUN_4035f0()->f518 <= 0 && FUN_4536f0(0x400)) || d > 0)
        {
            switch (g_84a21c)
            {
            case 1:
                g_84a21c = 3;
                it->b21 = 2;
                break;
            case 2:
                g_84a21c = 1;
                it->b21 = 0;
                break;
            case 3:
                g_84a21c = 2;
                it->b21 = 1;
                break;
            }
        }
        if ((FUN_4035f0()->f518 <= 0 && FUN_4536f0(0x800)) || d < 0)
        {
            switch (g_84a21c)
            {
            case 1:
                g_84a21c = 2;
                it->b21 = 1;
                break;
            case 2:
                g_84a21c = 3;
                it->b21 = 2;
                break;
            case 3:
                g_84a21c = 1;
                it->b21 = 0;
                break;
            }
        }
        return;
    }
    if (g_84a248 > 0 && g_84a248 < 10)
    {
        switch (g_84a21c)
        {
        case 1:
            g_84a21c = 2;
            it->b21 = 1;
            break;
        case 2:
            g_84a21c = 3;
            it->b21 = 2;
            break;
        case 3:
            g_84a21c = 1;
            it->b21 = 0;
            break;
        }
    }
    g_84a248 = 0;
}

static __forceinline Entry_m3gv *Entry_m3gv_get(Item_m3gv *it)
{
    if (!it->b48)
        return g_5c8d00[it->sel];
    return g_5c8d00[it->sel + g_84a291];
}

// NONMATCHING: EXE keeps 1 in edi as a constant register; argument registers differ
void FUN_4c4880(Item_m3gv *it)
{
    if (it->state <= 1 && g_8449cc >= 0 && FUN_428880(g_8449cc) == 3)
    {
        FUN_4285a0(g_8449cc);
        Anim_m3gv *a = &g_5c7170[Entry_m3gv_get(it)->fc];
        g_8449cc = FUN_428460(a->id, 4, 0, a->start, a->end);
        FUN_428800(g_8449cc, 1.0f);
        if (g_844958)
        {
            FUN_4285a0(g_8449c4);
            g_8449c4 = FUN_428460(0x2e0028, 7, 2, (int)g_84a280, (int)g_84a284);
        }
        g_8449e8 = 1;
        g_844958 = 0;
    }
    g_8449bc = -1;
    g_8449c0 = -1;
    FUN_4bf970();
    if (g_844958)
        return;
    if (it->state <= 1)
    {
        FUN_4c2430();
        it->b18 = 0;
        if (!g_84a293)
        {
            FUN_4c0eb0(it, it->b4a, 1);
            if (FUN_4035f0()->f518 <= 0 && FUN_4536f0(0x40000) && !g_84a292)
            {
                g_84a292 = 9;
                it->b4a ^= 1;
                if (!it->b4a)
                {
                    it->b18 = 4;
                    it->b48 = 0;
                }
                else
                {
                    it->b18 = 3;
                    it->b48 = 1;
                }
            }
        }
        else if (g_8449c4 >= 0 && FUN_428880(g_8449c4) == 3)
        {
            FUN_4285a0(g_8449c4);
            g_8449c4 = FUN_428460(g_84a298, 7, 2, (int)g_84a280, (int)g_84a284);
            if (!it->b48)
                FUN_4288c0(g_8449c4, (int)(g_84a270 + g_84a280));
            else
                FUN_4288c0(g_8449c4, (int)(g_84a294 + g_84a270 + g_84a280));
            g_84a293 = 0;
        }
        if (it->b18)
        {
            switch (it->b18)
            {
            case 1:
            case 2:
            {
                Anim_m3gv *a = &g_5c7170[Entry_m3gv_get(it)->f8];
                FUN_4285a0(g_8449cc);
                g_8449cc = FUN_428460(a->id, 4, 1, a->start, a->end);
                FUN_428800(g_8449cc, 1.0f);
                break;
            }
            case 3:
                FUN_4285a0(g_8449c4);
                FUN_4285a0(g_8449cc);
                g_8449c4 = FUN_428460(g_84a298, 7, 1, 0x30c, 0x31f);
                g_8449cc = FUN_428460(0x2e0027, 4, 1, 0x30c, 0x31f);
                FUN_428800(g_8449c4, 1.0f);
                FUN_428800(g_8449cc, 1.0f);
                g_84a293 = 1;
                g_8449e8 = 0;
                break;
            case 4:
                FUN_4285a0(g_8449c4);
                FUN_4285a0(g_8449cc);
                g_8449c4 = FUN_428460(g_84a298, 7, 1, 0x5f0, 0x603);
                g_8449cc = FUN_428460(0x2e0027, 4, 1, 0x5f0, 0x603);
                FUN_428800(g_8449c4, 1.0f);
                g_84a293 = 1;
                g_8449e8 = 0;
                break;
            }
            g_844a00 = Entry_m3gv_get(it)->f4;
            FUN_4493c0();
            FUN_424940(3);
        }
        if (it->w10 <= 0 && it->state == 0)
            it->state = 1;
        if ((FUN_4035f0()->f518 <= 0 && FUN_4536f0(8)) || FUN_4bfb20() || it->state == 1)
        {
            FUN_4285a0(g_8449c4);
            FUN_4285a0(g_8449cc);
            g_8449cc = -1;
            char s = it->sel;
            Entry_m3gv *e;
            if (!it->b48)
            {
                it->b20 = s;
                e = g_5c8d00[s];
            }
            else
            {
                it->b20 = s + g_84a291;
                e = g_5c8d00[s + g_84a291];
            }
            Anim_m3gv *a = &g_5c7170[e->f10];
            g_8449c4 = FUN_428460(a->id, 4, 1, a->start, a->end);
            g_8449e8 = 0;
            if (FUN_4035f0()->f518 <= 0 && FUN_4536f0(8))
            {
                it->state = 3;
                it->f54 = 0;
            }
            else
            {
                unsigned int snd = g_6898d8->ids[it->b20];
                if (!FUN_4493c0() || snd < 6 || snd > 0x3f)
                    FUN_424940(snd);
                it->state = 2;
            }
            it->w10 = 0;
            FUN_4493c0();
            FUN_424940(0x40);
            FUN_43f950(it->b27);
        }
    }
    else if (it->b4b == 0)
    {
        if (g_8449c4 >= 0 && FUN_428880(g_8449c4) != 3)
            return;
        g_8449bc = -1;
        g_8449c0 = -1;
        g_84494c = 1;
        FUN_4285a0(g_8449c4);
        g_8449c4 = -1;
        Anim_m3gv *a = &g_5c7170[it->sel >= 8 ? 0x178 : 0x16f];
        g_8449c4 = FUN_428460(a->id, 4, 1, a->start, a->end);
        it->b4b++;
    }
    else if (it->b4b == 1)
    {
        if (g_8449c4 >= 0)
        {
            if (FUN_428880(g_8449c4) != 3)
                return;
            FUN_4285a0(g_8449c4);
            g_8449c4 = -1;
        }
        if (FUN_456d60() > 1)
        {
            FUN_48b1d0(it->b20);
            if (g_84a2ac)
            {
                g_84a2ac = 0;
                for (int i = 0; i < FUN_456d60(); i++)
                {
                    if (i != FUN_455ad0() && FUN_48f970(i) == 0xff)
                        break;
                    if (i == FUN_456d60() - 1)
                    {
                        it->f3c = 2;
                        break;
                    }
                }
            }
            switch (it->f3c)
            {
            case 0:
                it->f40 = FUN_428460(0x2e004b, 0xc, 1, 0, 0x1e);
                it->f3c++;
                return;
            case 1:
                if (it->f44 == 30)
                {
                    it->f3c++;
                    FUN_4285a0(it->f40);
                    it->f40 = FUN_428440(0x2e004b, 0xc, 0x1f, 0x3c);
                    it->f44 = 0;
                }
                it->f44++;
                return;
            case 2:
                if (!FUN_45aa50())
                    return;
                it->f3c++;
                it->f44 = 0;
                return;
            case 3:
                if (it->f44 == 30)
                {
                    it->f3c++;
                    it->f40 = -1;
                }
                it->f44++;
                return;
            }
        }
        else
        {
            FUN_4285a0(g_8449cc);
            g_8449cc = -1;
        }
        it->fa0 = 1;
        if (it->state == 3)
        {
            it->b20 = -1;
            it->b23 = -1;
            it->b15 -= 2;
        }
        else
            it->b15 += 2;
        g_8449fc = 30;
        FUN_401000(0, 30, 1);
        FUN_4c2ac0(it->f0, it->b15);
    }
    FUN_4c0340(it);
    FUN_48b1b0(it->b21);
    if (g_84a238 && it->state <= 1)
        FUN_427b10(FUN_48b1c0(), g_8449fc, 1);
    else
        FUN_427b10(FUN_48b1c0(), g_8449fc, 0);
}

KEEP_FUNCTION(FUN_4c4880)

extern float g_84a264;
extern float g_84a268;
extern float g_84a26c;
extern float g_84a274;
extern float g_84a278;
extern float g_84a27c;
extern float g_84a288;
extern char g_84a260;
extern char g_84a261;
extern char g_84a28c;
extern char g_84a28d;
extern char g_84a28e;
extern char g_84a28f;
extern char g_84a290;
extern int g_84a29c;
extern int g_84a2a0;
extern float g_689aa0;
extern float g_689aa4;
extern float g_689aa8;
extern float g_689fbc;
extern float g_689fc4;
extern char g_689fc0;
extern char g_84a9fc;
extern int g_780258;

int FUN_453720(int);
int FUN_4c0bd0(int mode);
void FUN_4befe0(float limit, float reset);
int FUN_428320(int id, int a, int b);

float FUN_4bef90(int i)
{
    if (i < 0)
        i = 0;
    else if (i >= g_84a291)
        i = g_84a291 - 1;
    return i * g_84a278 + g_84a274 * 2.0f + g_689aa0 + g_689aa4 - g_84a264;
}

static __forceinline char Zone_m3gv(float rel, float m, float x0)
{
    char z = 2;
    if (m > rel)
        z = 0;
    else if (m + g_689aa4 > rel)
        z = 1;
    else
    {
        float t = x0 * 2.0f;
        if (t + m + g_689aa4 >= rel)
            z = 2;
        else if (g_689aa4 * 2.0f + t + m >= rel)
            z = 3;
        else if ((m + g_689aa4) * 2.0f + t >= rel)
            z = 4;
    }
    return z;
}

// NONMATCHING: EXE keeps 0 in ebx and the scroll bounds in other xmm registers; float constants not CSE'd the same way
void FUN_4c0eb0(Item_m3gv *it, int mode, int flag)
{
    int dir;
    if (FUN_4035f0()->f518 <= 0)
        dir = FUN_453720(0);
    else
        dir = 0;
    int mag = abs(dir);
    it->b18 = 0;
    int step;
    if (g_84a292)
    {
        g_84a292--;
        step = 0;
    }
    else
    {
        step = FUN_4c0bd0(0);
        if (!step)
        {
            if (!flag || (!(FUN_4035f0()->f518 <= 0 && FUN_453720(2) > 0x80) && g_780258 != 3 && g_780258 != 4))
            {
                if (g_84a2a4)
                    g_84a2a4 = 0;
            }
        }
    }
    int sel = it->sel;
    float x0 = g_84a274;
    float w = g_84a278;
    float fs = (float)sel;
    float c = (fs + 0.5f) * w;
    float a = g_689aa4 + x0;
    float lo = c - a;
    float hi = a + c;
    float left = c - x0;
    float right = c + x0;
    float vel = g_84a268;
    float m = g_689aa0;
    float pos;
    if (step > 0)
    {
        if (g_84a28c)
        {
            if (0.0f >= vel)
                g_84a26c = g_689fc4;
            if (g_84a290 == 2)
            {
                vel = g_84a278 - m * 2.0f + vel;
                g_84a268 = vel;
            }
            else if (g_84a290 != 3 && g_84a290 != 1)
            {
                vel = FUN_4bef90(sel + 1);
                g_84a268 = vel;
            }
            else if (9.9999997e-05f > vel && vel > -9.9999997e-05f)
            {
                g_84a270 += 1.0f;
                if (g_84a270 >= right)
                    g_84a270 = left;
            }
            g_84a28e = 0;
            if (!(vel <= 0.0f))
                g_84a28c = 0;
        }
        if (g_689aa8 > (float)mag)
            g_84a288 = g_689fc0;
        else
            g_84a288 = g_84a9fc;
        pos = g_84a264;
    }
    else if (step < 0)
    {
        if (g_84a28c)
        {
            if (vel >= 0.0f)
                g_84a26c = g_689fc4;
            if (g_84a28f == 2)
            {
                vel = (w - m * 2.0f) * -1.0f;
                g_84a268 = vel;
            }
            else if (g_84a28f != 3 && g_84a28f != 1)
            {
                vel = FUN_4bef90(sel - 1);
                g_84a268 = vel;
            }
            else
            {
                FUN_4befe0(right, left);
                vel = g_84a268;
                x0 = g_84a274;
            }
            g_84a28d = 0;
            if (!(0.0f <= vel))
                g_84a28c = 0;
        }
        if (g_689aa8 > (float)mag)
            g_84a288 = g_689fc0;
        else
            g_84a288 = g_84a9fc;
        pos = g_84a264;
    }
    else
    {
        g_84a26c = 1.0f;
        if (9.9999997e-05f > vel && vel > -9.9999997e-05f)
        {
            g_84a270 += 1.0f;
            if (g_84a270 >= right)
                g_84a270 = left;
        }
        if (g_84a28d)
        {
            pos = right;
            vel = 0.0f;
            g_84a264 = pos;
            g_84a270 = right;
            g_84a268 = vel;
            g_84a28d = 0;
        }
        else
            pos = g_84a264;
        if (g_84a28e)
        {
            pos = right;
            vel = 0.0f;
            g_84a264 = pos;
            g_84a270 = right;
            g_84a268 = vel;
            g_84a28e = 0;
        }
    }
    float spd;
    char z = g_84a260;
    if (z == 0 || z == 4)
        spd = g_84a26c;
    else if (z == 1 || z == 3)
        spd = g_689fbc;
    else
        spd = 1.0f;
    float rel = pos - fs * g_84a278;
    g_84a261 = z;
    char nz = Zone_m3gv(rel, m, x0);
    g_84a260 = nz;
    if (!(vel <= 0.0f))
        rel += spd;
    else
        rel -= spd;
    char nz2 = Zone_m3gv(rel, m, x0);
    char cnt = g_84a291;
    g_84a290 = sel == cnt - 1;
    g_84a28f = it->sel == 0;
    if (!(vel <= 0.0f))
    {
        if (!g_84a28d)
        {
            vel -= spd;
            g_84a268 = vel;
            if (0.0f >= vel)
            {
                pos = vel + spd + pos;
                vel = 0.0f;
                g_84a268 = vel;
                g_84a28c = 1;
            }
            else
                pos += spd;
            g_84a264 = pos;
        }
        if (pos >= left && right > pos)
        {
            vel -= right - left;
            pos = pos - left + right;
            g_84a264 = pos;
            g_84a268 = vel;
            if (0.0f >= vel)
            {
                vel = 0.0f;
                g_84a268 = vel;
                g_84a28c = 1;
            }
        }
        if (g_84a290 == 3)
        {
            float lim = g_84a27c - m;
            if (pos > lim)
            {
                pos = pos - lim + m;
                g_84a264 = pos;
            }
        }
        else if (sel != cnt - 1)
        {
            if ((vel >= g_84a278 && nz == 1 && !g_84a261) || g_84a28d > 0)
            {
                if (pos >= lo && hi > pos)
                {
                    g_84a28d++;
                    if ((float)g_84a28d > g_84a288)
                    {
                        pos = pos - lo + hi;
                        g_84a264 = pos;
                        vel = FUN_4bef90(sel + 1);
                        g_84a268 = vel;
                        g_84a28d = 0;
                    }
                }
            }
            float lim = g_84a27c - (m + g_689aa4);
            if (pos >= lim)
            {
                pos = lim;
                g_84a264 = pos;
            }
        }
        if (g_84a28d > 0)
        {
            g_84a270 += spd;
            if (g_84a270 >= right)
                g_84a270 = left;
        }
        else
            g_84a270 = pos;
        if (nz2 == 1)
            g_84a28c = 1;
    }
    else if (!(0.0f <= vel))
    {
        if (!g_84a28e)
        {
            vel += spd;
            g_84a268 = vel;
            if (vel >= 0.0f)
            {
                spd -= vel;
                vel = 0.0f;
                g_84a268 = vel;
                g_84a28c = 1;
            }
            pos -= spd;
            g_84a264 = pos;
        }
        if (pos >= left && right > pos)
        {
            pos = left - (right - pos);
            vel = right - left + vel;
            g_84a264 = pos;
            g_84a268 = vel;
            if (vel >= 0.0f)
            {
                vel = 0.0f;
                g_84a268 = vel;
                g_84a28c = 1;
            }
        }
        if (g_84a28f == 3)
        {
            if (m > pos)
            {
                pos = g_84a27c - (m - pos) - m;
                g_84a264 = pos;
            }
        }
        else if (it->sel)
        {
            if ((0.0f - g_84a278 >= vel && nz == 3 && g_84a261 == 4) || g_84a28e > 0)
            {
                if (pos >= lo && hi > pos)
                {
                    g_84a28e++;
                    if ((float)g_84a28e > g_84a288)
                    {
                        pos = lo - (hi - pos);
                        g_84a264 = pos;
                        vel = FUN_4bef90(sel - 1);
                        g_84a268 = vel;
                        g_84a28e = 0;
                    }
                }
            }
            float lim = x0 * 2.0f + m + g_689aa4;
            if (lim > pos)
            {
                pos = lim;
                g_84a264 = pos;
            }
        }
        if (g_84a28e > 0)
        {
            g_84a270 -= spd;
            if (left > g_84a270)
                g_84a270 = right - 1.0f;
        }
        else
            g_84a270 = pos;
        if (nz2 == 3)
            g_84a28c = 1;
    }
    if ((int)(pos / g_84a278) != sel)
    {
        if (!(vel <= 0.0f))
        {
            it->prev = it->sel;
            it->sel++;
            if (it->sel >= cnt)
            {
                if (g_84a290 == 3)
                    it->sel = 0;
                else
                    it->sel = cnt - 1;
            }
            else
                g_84a28f = 0;
            it->b18 = 1;
        }
        else if (!(0.0f <= vel))
        {
            it->prev = it->sel;
            it->sel--;
            if (it->sel < 0)
            {
                if (g_84a28f == 3)
                    it->sel = cnt - 1;
                else
                    it->sel = 0;
            }
            else
                g_84a290 = 0;
            it->b18 = 2;
        }
    }
    if (g_84a298 != g_84a29c)
    {
        FUN_4285a0(g_8449c4);
        g_8449c4 = FUN_428320(g_84a298, g_84a2a0, 2);
        g_84a29c = g_84a298;
    }
    if (!mode)
        FUN_4288c0(g_8449c4, (int)(g_84a280 + g_84a270));
    else
        FUN_4288c0(g_8449c4, (int)(g_84a294 + g_84a280 + g_84a270));
}

KEEP_FUNCTION(FUN_4c0eb0)

struct Pick_m3gv
{
    char cur;
    char old;
    char pad3e[2];
    int f40;
    int f44;
    int f48;
    char wait;
    char pad4d[3];
};

struct Item3_m3gv
{
    int f0;
    char pad4[4];
    unsigned short state : 2;
    unsigned short rest8 : 14;
    unsigned char fa0 : 1;
    unsigned char fa1 : 7;
    char padb[0x10 - 0xb];
    short w10;
    char pad12[0x15 - 0x12];
    unsigned char b15;
    char pad16[0x18 - 0x16];
    char b18;
    char sel;
    char prev;
    char pad1b[0x21 - 0x1b];
    char b21;
    char pad22[0x3c - 0x22];
    Pick_m3gv pick;
};

extern int g_8449a4;
extern int g_8449a8;
extern int g_8449f4;
extern int g_84a2c8;
extern Entry_m3gv *g_5c9328[];
extern float g_6898d0;
extern Pick_m3gv g_84a220;
extern char g_84a234;
extern char g_84a235;

int FUN_453780(int);

// NONMATCHING: EXE keeps -1 in ebp for the handle resets and the case blocks are laid out differently
void FUN_4c26d0(Item3_m3gv *it)
{
    if (it->state <= 1 && g_8449a8 >= 0 && FUN_428880(g_8449a8) == 3)
    {
        FUN_4285a0(g_8449a8);
        g_8449a8 = -1;
        Anim_m3gv *a = &g_5c7170[g_5c9328[it->pick.cur]->fc];
        g_8449a4 = FUN_428460(a->id, 9, 0, a->start, a->end);
        g_844958 = 0;
        if (!it->pick.cur)
            g_8449f4 = 1;
        else
            g_8449f4 = (it->pick.cur != 2) + 2;
    }
    g_8449bc = -1;
    g_8449c0 = -1;
    FUN_4bf970();
    FUN_4c2430();
    if (g_844958)
        return;
    if (it->state <= 1)
    {
        if (it->w10 <= 0 && it->state == 0)
            it->state = 1;
        if (FUN_4bfb20() || (FUN_4035f0()->f518 <= 0 && FUN_453780(2)) || it->state == 1)
        {
            FUN_4285a0(g_8449a8);
            FUN_4285a0(g_8449a4);
            g_8449a4 = -1;
            if (FUN_4035f0()->f518 <= 0 && FUN_453780(2))
            {
                g_8449a8 = FUN_428460(0x2e0050, 9, 1, 0xd, 0);
                FUN_428800(g_8449a8, -1.0f);
            }
            else
            {
                Anim_m3gv *a = &g_5c7170[g_5c9328[it->pick.cur]->f10];
                g_8449a8 = FUN_428460(a->id, 9, 1, a->start, a->end);
                it->b21 = it->pick.cur;
                FUN_4493c0();
                FUN_424940(0x40);
                g_84a2c8 = 1;
            }
            it->state = 2;
            g_8449bc = -1;
            g_8449c0 = -1;
        }
        it->b18 = 0;
        if (it->pick.wait)
        {
            it->pick.wait--;
            return;
        }
        int d = FUN_4c0bd0(1);
        int idx;
        if (d == -1)
        {
            if (!it->pick.cur)
                return;
            it->pick.old = it->pick.cur;
            idx = it->pick.old;
            it->pick.cur--;
            it->prev = it->sel;
            it->sel = it->pick.cur;
            it->b18 = 1;
        }
        else if (d == 1)
        {
            if (it->pick.cur == 2)
                return;
            it->pick.old = it->pick.cur;
            it->pick.cur++;
            it->prev = it->sel;
            it->sel = it->pick.cur;
            it->b18 = 1;
            idx = it->pick.cur;
        }
        else
            return;
        FUN_4285a0(g_8449a8);
        FUN_4285a0(g_8449a4);
        g_8449a4 = -1;
        g_8449a8 = -1;
        if (it->b18 == 1)
        {
            Anim_m3gv *a = &g_5c7170[g_5c9328[idx]->f8];
            if (d < 0)
            {
                g_8449a8 = FUN_428460(a->id, 9, 1, a->end, a->start);
                FUN_428800(g_8449a8, 0.0f - g_6898d0);
            }
            else
            {
                g_8449a8 = FUN_428460(a->id, 9, 1, a->start, a->end);
                FUN_428800(g_8449a8, g_6898d0);
            }
        }
        FUN_4493c0();
        FUN_424940(3);
        return;
    }
    if (g_8449a8 >= 0 && FUN_428880(g_8449a8) == 3)
    {
        if (g_84a2c8)
        {
            g_84a220 = it->pick;
            g_84a234 = it->sel;
            g_84a235 = it->prev;
        }
        FUN_4285a0(g_8449a8);
        it->fa0 = 1;
        it->b15--;
    }
}

KEEP_FUNCTION(FUN_4c26d0)
