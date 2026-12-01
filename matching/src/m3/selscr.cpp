// Selection screen update (FUN_4c3dc0) and its label refresh helper FUN_4bf400.
#include "matching.h"

struct Label_m3ss
{
    int id;
    int a;
    int b;
};

struct Row_m3ss
{
    int lab[5][3];
    int pick[5];
    int done;
};

struct Snd_m3ss
{
    char pad0[0x30];
    int s30;
    int s34;
    char pad38[0x3c - 0x38];
    int s3c;
    int s40;
    int s44;
};

struct Pad_m3ss
{
    char pad0[0x518];
    int f518;
};

struct Sel_m3ss
{
    int *list;
    char pad4[4];
    unsigned short w8;
    unsigned char ba;
    char padb[0x10 - 0xb];
    short w10;
    char pad12[0x15 - 0x12];
    unsigned char b15;
    char pad16[0x18 - 0x16];
    char b18;
    char b19;
    char b1a;
    char pad1b[0x1d - 0x1b];
    char b1d;
    char pad1e;
    char b1f;
    char pad20[0x22 - 0x20];
    unsigned char b22;
    char b23;
    char pad24[0x27 - 0x24];
    char b27;
    char pad28[0x3e - 0x28];
    char b3e;
    char pad3f;
    char b40;
    char b41;
    char pad42[0x48 - 0x42];
    char b48;
    char pad49[0x58 - 0x49];
    int f58;
    int f5c;
    int f60;
};

extern int g_8449cc;
extern int g_8449d8;
extern int g_8449c4;
extern int g_8449bc;
extern int g_8449c0;
extern int g_8449e0;
extern int g_844944;
extern int g_844958;
extern short g_84494c;
extern int g_84a214;
extern int g_84a23c;
extern int g_84a24c[][2];
extern float g_84a270;
extern float g_84a280;
extern float g_84a284;
extern char g_84a291;
extern char g_84a292;
extern char g_84a293;
extern float g_84a294;
extern int g_84a298;
extern int g_689e50[];
extern int g_689e58[];
extern Row_m3ss g_689da8[];
extern Label_m3ss g_5c7170[];
extern Snd_m3ss *g_6898d8;
extern int g_844990;
extern int g_84498c;
extern int g_844984;
extern char g_844940;
extern float g_6898d0;
extern int g_780258;
extern int g_689abc[];

struct Car_m3ss
{
    char pad0[0x14];
    int label;
};

extern Car_m3ss *g_5c91dc[];

void FUN_4285a0(int);
int FUN_428460(int, int, int, int, int);
int FUN_428880(int);
void FUN_428800(int, float);
void FUN_4288c0(int, int);
int FUN_4493c0();
void FUN_424940(int);
Pad_m3ss *FUN_4035f0();
int FUN_4536f0(int);
int FUN_4bfb20();
void FUN_4c0eb0(Sel_m3ss *, int, int);
void FUN_4c2430();
void FUN_48b170(unsigned char);
void FUN_4c2ac0(int *, unsigned char);
void FUN_43f940(int);
void FUN_43f950(int);
void FUN_44da00(int, int);
void FUN_44c0b0();
void FUN_453720(int);
void FUN_453750(int);
int FUN_4c0bd0(int);
void FUN_4bee60(unsigned int);
unsigned char FUN_455ad0();
unsigned char FUN_455b00(unsigned char);
unsigned char FUN_456d60();

void FUN_4bf400(Sel_m3ss *x)
{
    int i = x->b3e;
    FUN_4285a0(g_8449cc);
    FUN_4285a0(g_8449d8);
    switch (x->b19)
    {
    case 0:
        i = g_689da8[i].lab[0][1];
        break;
    case 1:
        i = g_689da8[i].lab[1][1];
        break;
    case 2:
        i = g_689da8[i].lab[2][1];
        break;
    case 3:
        i = g_689da8[i].lab[3][1];
        break;
    default:
        i = g_689da8[i].lab[4][1];
        break;
    }
    Label_m3ss *p = &g_5c7170[i];
    g_8449cc = FUN_428460(g_84a23c, 4, 0, p->a, p->b);
    g_8449d8 = FUN_428460(0x2e0024, 9, 1, p->a, p->b);
}

// NONMATCHING: written, not compared in detail yet
void FUN_4c3dc0(Sel_m3ss *x)
{
    int i = x->b3e;
    Label_m3ss *p = 0;
    int h;
    if (g_8449e0 == 1)
    {
        g_84a291 = 5;
        g_84a298 = g_689e50[g_844944];
    }
    if ((*(unsigned char *)&x->w8 & 3) <= 1 && g_8449cc >= 0 && FUN_428880(g_8449cc) == 3)
    {
        FUN_4bf400(x);
        if (g_844958)
        {
            FUN_4285a0(g_8449c4);
            g_8449c4 = FUN_428460(g_689e50[g_844944], 7, 2, (int)g_84a280, (int)g_84a284);
            FUN_48b170(x->b22);
        }
        g_844958 = 0;
    }
    switch (x->b19)
    {
    case 0:
    case 1:
    case 2:
        g_84a214 = 12;
        break;
    case 3:
    case 4:
        g_84a214 = 11;
        break;
    }
    FUN_4c2430();
    g_8449bc = -1;
    g_8449c0 = -1;
    if (g_844958)
        return;
    unsigned short fl = x->w8;
    if ((fl & 3) <= 1)
    {
        if (x->w10 <= 0 && (fl & 3) == 0)
            x->w8 = (fl & ~2) | 1;
        if ((FUN_4035f0()->f518 <= 0 && FUN_4536f0(8)) || FUN_4bfb20() || (*(unsigned char *)&x->w8 & 3) == 1)
        {
            int snd;
            x->b23 = -1;
            switch (x->b19)
            {
            case 0:
                p = &g_5c7170[g_689da8[i].pick[0]];
                snd = g_6898d8->s3c;
                break;
            case 1:
                p = &g_5c7170[g_689da8[i].pick[1]];
                snd = g_6898d8->s40;
                break;
            case 2:
                snd = g_6898d8->s44;
                p = &g_5c7170[g_689da8[i].pick[2]];
                break;
            case 3:
                p = &g_5c7170[g_689da8[i].pick[3]];
                snd = g_6898d8->s3c;
                break;
            case 4:
                p = &g_5c7170[g_689da8[i].pick[4]];
                snd = g_6898d8->s44;
                break;
            }
            FUN_4285a0(g_8449cc);
            FUN_4285a0(g_8449d8);
            FUN_4285a0(g_8449c4);
            g_8449cc = FUN_428460(g_84a24c[g_844944][i], 4, 1, p->a, p->b);
            g_8449d8 = FUN_428460(g_689e58[i], 9, 1, p->a, p->b);
            FUN_4493c0();
            FUN_424940(0x40);
            if (FUN_4035f0()->f518 <= 0 && FUN_4536f0(8))
            {
                *(unsigned char *)&x->w8 |= 3;
                x->b22 = 0xff;
                x->b1f = -1;
                x->b27 = -1;
                x->w10 = 0;
                return;
            }
            if (!FUN_4493c0() || (unsigned int)snd < 6 || (unsigned int)snd > 0x3f)
                FUN_424940(snd);
            x->w10 = 0;
            x->w8 = (x->w8 & ~1) | 2;
            return;
        }
        x->b18 = 0;
        if (!g_84a293)
        {
            FUN_4c0eb0(x, x->b40, 0);
            if (FUN_4035f0()->f518 <= 0 && FUN_4536f0(0x40000) && !g_84a292)
            {
                char n = x->b40 ^ 1;
                char a = (n == 0) + 3;
                g_84a292 = 9;
                x->b40 = n;
                x->b18 = a;
            }
        }
        else if (g_8449c4 >= 0 && FUN_428880(g_8449c4) == 3)
        {
            FUN_4285a0(g_8449c4);
            h = FUN_428460(g_84a298, 7, 2, (int)g_84a280, (int)g_84a284);
            g_8449c4 = h;
            if (!x->b48)
                FUN_4288c0(h, (int)(g_84a270 + g_84a280));
            else
                FUN_4288c0(h, (int)(g_84a294 + g_84a270 + g_84a280));
            FUN_4bf400(x);
            g_84a293 = 0;
        }
        if (x->b18)
        switch (x->b18)
        {
        case 1:
            FUN_4285a0(g_8449cc);
            switch (x->b19)
            {
            case 0:
                p = &g_5c7170[g_689da8[i].lab[0][0]];
                break;
            case 1:
                p = &g_5c7170[g_689da8[i].lab[1][0]];
                break;
            case 2:
                p = &g_5c7170[g_689da8[i].lab[2][0]];
                break;
            case 3:
                p = &g_5c7170[g_689da8[i].lab[3][0]];
                break;
            case 4:
                p = &g_5c7170[g_689da8[i].lab[4][0]];
                break;
            }
            h = FUN_428460(g_84a23c, 4, 1, p->a, p->b);
            g_8449cc = h;
            FUN_428800(h, 1.0f);
            FUN_4493c0();
            FUN_424940(1);
            return;
        case 2:
            FUN_4285a0(g_8449cc);
            switch (x->b19)
            {
            case 0:
                p = &g_5c7170[g_689da8[i].lab[0][2]];
                break;
            case 1:
                p = &g_5c7170[g_689da8[i].lab[1][2]];
                break;
            case 2:
                p = &g_5c7170[g_689da8[i].lab[2][2]];
                break;
            case 3:
                p = &g_5c7170[g_689da8[i].lab[3][2]];
                break;
            case 4:
                p = &g_5c7170[g_689da8[i].lab[4][2]];
                break;
            }
            h = FUN_428460(g_84a23c, 4, 1, p->b, p->a);
            g_8449cc = h;
            FUN_428800(h, -1.0f);
            FUN_4493c0();
            FUN_424940(1);
            return;
        case 3:
            x->b3e = 1;
            FUN_4285a0(g_8449cc);
            FUN_4285a0(g_8449d8);
            FUN_4285a0(g_8449c4);
            g_8449cc = FUN_428460(g_84a23c, 4, 1, 0x456, 0x473);
            g_8449d8 = FUN_428460(0x2e0024, 9, 1, 0x456, 0x473);
            g_8449c4 = FUN_428460(g_689e50[g_844944], 7, 1, 0x456, 0x473);
            FUN_428800(g_8449cc, 1.0f);
            FUN_428800(g_8449d8, 1.0f);
            FUN_4493c0();
            FUN_424940(1);
            g_84a293 = 1;
            break;
        case 4:
            x->b3e = 0;
            FUN_4285a0(g_8449cc);
            FUN_4285a0(g_8449d8);
            FUN_4285a0(g_8449c4);
            g_8449cc = FUN_428460(g_84a23c, 4, 1, 0x473, 0x456);
            g_8449d8 = FUN_428460(0x2e0024, 9, 1, 0x473, 0x456);
            g_8449c4 = FUN_428460(g_689e50[g_844944], 7, 1, 0x456, 0x473);
            FUN_428800(g_8449cc, -1.0f);
            FUN_428800(g_8449d8, -1.0f);
            FUN_4493c0();
            FUN_424940(1);
            g_84a293 = 1;
            break;
        }
        return;
    }
    if (!x->b41)
    {
        h = g_8449cc;
        if (h >= 0)
        {
            if (FUN_428880(h) != 3)
                return;
            h = g_8449cc;
        }
        g_84494c = 1;
        if (x->b19 == 0 || x->b19 == 1 || x->b19 == 3)
        {
            g_8449bc = -1;
            g_8449c0 = -1;
        }
        if (x->b19 != 2 && x->b19 != 4)
        {
            FUN_4285a0(h);
            FUN_4285a0(g_8449d8);
            p = &g_5c7170[g_689da8[i].done];
            g_8449cc = -1;
            g_8449d8 = -1;
            g_8449cc = FUN_428460(g_84a24c[g_844944][i], 4, 1, p->a, p->b);
            g_8449d8 = FUN_428460(g_689e58[i], 9, 1, p->a, p->b);
            x->b41++;
            return;
        }
        FUN_4285a0(h);
        g_8449cc = -1;
        x->f58 = g_689da8[i].done;
        x->f5c = g_84a24c[g_844944][i];
        x->f60 = g_689e58[i];
        switch (x->b19)
        {
        case 2:
            p = &g_5c7170[g_689da8[i].lab[2][1]];
            break;
        case 4:
            p = &g_5c7170[g_689da8[i].lab[4][1]];
            break;
        }
        g_8449cc = FUN_428460(g_84a23c, 4, 0, p->a, p->b);
        x->b41++;
        return;
    }
    if (x->b41 != 1)
        return;
    if (x->b19 == 0 || x->b19 == 1 || x->b19 == 3)
    {
        h = g_8449cc;
        if (h >= 0)
        {
            if (FUN_428880(h) != 3)
                return;
            h = g_8449cc;
        }
        FUN_4285a0(h);
        FUN_4285a0(g_8449d8);
        h = -1;
        g_8449cc = h;
        g_8449d8 = -1;
    }
    else
        h = g_8449cc;
    switch (x->b19)
    {
    case 0:
        switch (x->b3e)
        {
        case 0:
            x->b27 = 0;
            break;
        case 1:
            x->b27 = 1;
            break;
        }
        x->b1f = 1;
        break;
    case 1:
        switch (x->b3e)
        {
        case 0:
            x->b27 = 0;
            break;
        case 1:
            x->b27 = 1;
            break;
        }
        x->b1f = 2;
        break;
    case 2:
        FUN_4285a0(h);
        FUN_4285a0(g_8449d8);
        g_8449cc = -1;
        g_8449d8 = -1;
        switch (x->b3e)
        {
        case 0:
            x->b27 = 0;
            break;
        case 1:
            x->b27 = 1;
            break;
        }
        x->b1f = 0;
        break;
    case 3:
        switch (x->b3e)
        {
        case 0:
            x->b27 = 2;
            break;
        case 1:
            x->b27 = 3;
            break;
        }
        x->b1f = 1;
        break;
    case 4:
        FUN_4285a0(h);
        FUN_4285a0(g_8449d8);
        g_8449cc = -1;
        g_8449d8 = -1;
        switch (x->b3e)
        {
        case 0:
            x->b27 = 2;
            break;
        case 1:
            x->b27 = 3;
            break;
        }
        x->b1f = 0;
        break;
    }
    x->ba |= 1;
    short st = *(short *)&x->w8 & 3;
    if (st == 2)
        x->b15++;
    else if (st == 3)
    {
        x->b15--;
        if (x->list[(char)x->b15] == -1)
            x->b15--;
    }
    FUN_4c2ac0(x->list, x->b15);
    FUN_43f940(x->b1f);
    FUN_43f950(x->b27);
    switch (x->b27)
    {
    case 0:
        FUN_44da00(0, 0);
        break;
    case 1:
        FUN_44da00(1, 0);
        break;
    case 2:
        FUN_44da00(5, 0);
        break;
    case 3:
        FUN_44da00(6, 0);
        break;
    }
    FUN_44c0b0();
}
KEEP_FUNCTION(FUN_4c3dc0)

// NONMATCHING: FUN_4bee60 takes its argument in esi in the EXE; not compared in detail yet
void FUN_4c30b0(Sel_m3ss *x)
{
    int r = 0;
    int h;
    if ((*(unsigned char *)&x->w8 & 3) <= 1 && g_844990 >= 0 && FUN_428880(g_844990) == 3)
    {
        FUN_4285a0(g_844990);
        g_844990 = -1;
        Label_m3ss *a;
        Label_m3ss *c;
        if (!x->b3e)
        {
            a = &g_5c7170[109];
            c = &g_5c7170[111];
        }
        else
        {
            a = &g_5c7170[110];
            c = &g_5c7170[112];
        }
        if (!g_844940)
        {
            g_844990 = FUN_428460(a->id, 8, 1, a->a, a->b);
            g_844940 = 1;
        }
        else
        {
            g_84498c = FUN_428460(c->id, 8, 0, c->a, c->b);
            g_844958 = 0;
        }
    }
    FUN_4c2430();
    if (g_844958)
        return;
    if ((*(unsigned char *)&x->w8 & 3) <= 1)
    {
        if (FUN_4035f0()->f518 <= 0)
            FUN_453720(0);
        if (FUN_4035f0()->f518 <= 0)
            FUN_453750(0);
        x->b18 = 0;
        if (g_844990 == -1)
            r = FUN_4c0bd0(1);
        g_8449bc = -1;
        g_8449c0 = -1;
        if (x->w10 <= 0)
        {
            unsigned short fl = x->w8;
            if (!(fl & 3))
                x->w8 = (fl & ~2) | 1;
        }
        if ((FUN_4035f0()->f518 <= 0 && FUN_4536f0(8)) || FUN_4bfb20() || (*(unsigned char *)&x->w8 & 3) == 1)
        {
            x->b22 = x->b3e;
            FUN_4285a0(g_84498c);
            g_84498c = -1;
            g_844990 = -1;
            if (FUN_4035f0()->f518 > 0 || !FUN_4536f0(8))
            {
                Label_m3ss *l;
                if (!x->b22)
                {
                    FUN_4bee60(g_6898d8->s30);
                    l = &g_5c7170[114];
                }
                else
                {
                    FUN_4bee60(g_6898d8->s34);
                    l = &g_5c7170[115];
                }
                g_844990 = FUN_428460(l->id, 8, 1, l->a, l->b);
            }
            if (FUN_4035f0()->f518 <= 0 && FUN_4536f0(8))
            {
                *(unsigned char *)&x->w8 |= 3;
                x->b22 = 0xff;
            }
            else
                x->w8 = (x->w8 & ~1) | 2;
            x->w10 = 0;
            FUN_4493c0();
            FUN_424940(0x40);
            g_8449bc = -1;
            g_8449c0 = -1;
            Label_m3ss *p = &g_5c7170[g_5c91dc[x->b1d]->label];
            g_84494c = 1;
            FUN_4285a0(g_8449c4);
            FUN_4285a0(g_844984);
            g_8449c4 = -1;
            g_844984 = -1;
            int id;
            if (g_780258 == 3 || g_780258 == 4)
                id = g_689abc[FUN_455b00(FUN_455ad0())];
            else
                id = 0x2e001a;
            FUN_428460(id, 4, 3, p->a, p->b);
            return;
        }
        if (r == -1)
        {
            if (!x->b3e)
                return;
            char m = x->b19;
            x->b3e = 0;
            x->b1a = m;
            x->b19 = 0;
            x->b18 = 1;
            FUN_4285a0(g_84498c);
            FUN_4285a0(g_844990);
            h = FUN_428460(0x2e004f, 8, 1, 0x77, 0x5a);
            g_844990 = h;
            FUN_428800(h, 0.0f - g_6898d0);
            FUN_4493c0();
            FUN_424940(0x164);
            return;
        }
        if (r == 1 && x->b3e != 1)
        {
            char m = x->b19;
            x->b3e = 1;
            x->b1a = m;
            x->b19 = 1;
            x->b18 = 1;
            FUN_4285a0(g_84498c);
            FUN_4285a0(g_844990);
            h = FUN_428460(0x2e004f, 8, r, 0x5a, 0x77);
            g_844990 = h;
            FUN_428800(h, g_6898d0);
            FUN_4493c0();
            FUN_424940(0x164);
        }
        return;
    }
        h = g_844990;
        if (h >= 0)
        {
            if (FUN_428880(h) != 3)
                return;
            h = g_844990;
        }
        FUN_4285a0(h);
        x->ba |= 1;
        if ((*(unsigned char *)&x->w8 & 3) == 2)
        {
            if (FUN_456d60() > 1)
                x->b15++;
            else
                x->b15 += 2;
        }
        else
            x->b15--;
        FUN_4c2ac0(x->list, x->b15);
}
KEEP_FUNCTION(FUN_4c30b0)
