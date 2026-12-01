#include "matching.h"
#include <stdio.h>
#include <string.h>

struct D3DXMATRIX
{
    float m[16];
};

extern "C" D3DXMATRIX *__stdcall D3DXMatrixTranslation(D3DXMATRIX *, float, float, float);

struct Pos_m3gr
{
    float x;
    float y;
};

struct Rank_m3gr
{
    int used;
    int index;
    int score;
    int time;
    int laps;
    char name[4];
    unsigned char f18;
    char pad19;
    char colour;
    char manual;
    char mirror;
    char pad1d[3];
    int car;
    Pos_m3gr p24;
    Pos_m3gr p2c;
    Pos_m3gr p34;
    int f3c;
    int f40;
    int kind;
};

struct Digits_m3gr
{
    int id;
    int step;
};

extern Digits_m3gr g_5c6344[];
extern char g_5c212c[];
extern char g_5c2120[];
extern char g_5c2130[];
extern char g_5b0334[];
extern char g_5c63a8[];
extern char g_5c63a0[];
extern char g_5b4a28[];
extern int g_5c5c20[];
extern int g_842708;

void FUN_429530(int id, float x, float y, int z, int frame);
void FUN_449ac0(unsigned short *h, unsigned short *m, unsigned short *s, unsigned short *ms, unsigned int t);
void FUN_428980(unsigned int id, int colour, const D3DXMATRIX *m);
void FUN_4289b0(unsigned int id, int colour, const D3DXMATRIX *m, int frame);
void FUN_4b17e0(int, int, int, int, int);
void FUN_42ccb0(int);
void FUN_42ca60(int);
void FUN_49a650(int);
void FUN_42cc60(float, float);
void FUN_42cc00(int, int);
void FUN_42cce0(const char *, ...);

void FUN_4b22f0(int font, const char *s, int x, int y, int z)
{
    int id = g_5c6344[font].id;
    int step = g_5c6344[font].step;
    char c = *s;
    if (!c)
        return;
    const char *p = s;
    int pos = 0;
    do
    {
        if (c >= '0' && c <= '9')
        {
            int d = c - '0';
            if (d >= 0 && d < 10)
                FUN_429530(id, (float)pos + (float)x, (float)y, z, d);
        }
        pos += step;
        c = *++p;
    } while (c);
}

void FUN_4b4010(Rank_m3gr *r, int x, int y)
{
    unsigned short tm, ts, tms, th;
    char buf[12];
    FUN_42ccb0(4);
    FUN_42ca60(2);
    FUN_49a650(0x14);
    FUN_42cc60(1.0f, 1.0f);
    FUN_42cc00(x, y);
    if (r->score <= 9999999)
        FUN_42cce0(g_5c63a8, r->score);
    else
        FUN_42cce0(g_5c63a0);
    FUN_49a650(0);
    FUN_449ac0(&th, &tm, &ts, &tms, r->time);
    sprintf(buf, g_5c212c, tm);
    int ty = y + 0x1c;
    FUN_4b22f0(4, buf, x + 0x33, ty, 4);
    sprintf(buf, g_5c2120, ts);
    FUN_4b22f0(4, buf, x + 0x55, ty, 4);
    sprintf(buf, g_5b0334, tms);
    FUN_4b22f0(4, buf, x + 0x7c, ty, 4);
    float fy = (float)ty;
    FUN_429530(0x3d0025, (float)(x + 0x4c), fy, 4, 10);
    FUN_429530(0x3d0025, (float)(x + 0x70), fy, 4, 11);
}

void FUN_4b4170(Rank_m3gr *r, int x, int y)
{
    unsigned short tm, ts, tms, th;
    char buf[12];
    FUN_42ccb0(4);
    FUN_42ca60(2);
    FUN_49a650(0x14);
    FUN_42cc60(1.0f, 1.0f);
    FUN_42cc00(x, y);
    FUN_42cce0(g_5c2130, r->laps);
    FUN_49a650(0);
    FUN_449ac0(&th, &tm, &ts, &tms, r->time);
    sprintf(buf, g_5c212c, tm);
    int ty = y + 0x1c;
    FUN_4b22f0(4, buf, x + 0x33, ty, 4);
    sprintf(buf, g_5c2120, ts);
    FUN_4b22f0(4, buf, x + 0x55, ty, 4);
    sprintf(buf, g_5b0334, tms);
    FUN_4b22f0(4, buf, x + 0x7c, ty, 4);
    float fy = (float)ty;
    FUN_429530(0x3d0025, (float)(x + 0x4c), fy, 4, 10);
    FUN_429530(0x3d0025, (float)(x + 0x70), fy, 4, 11);
}

void FUN_4b1fa0(int x, int y, Rank_m3gr *r)
{
    unsigned short ts, tms, th;
    FUN_429530(0x3d001a, 0.0f, (float)y - 240.0f + 24.0f, 4, 0);
    FUN_42ccb0(4);
    FUN_42ca60(2);
    FUN_49a650(0x14);
    FUN_42cc60(1.0f, 1.0f);
    {
    unsigned short tm;
    FUN_449ac0(&th, &tm, &ts, &tms, r->time);
    FUN_42cc00(x, y);
    FUN_42cce0(g_5c212c, tm);
    }
    FUN_42cc00(x + 0x32, y);
    FUN_42cce0(g_5c2120, ts);
    FUN_42cc00(x + 0x6a, y);
    FUN_42cce0(g_5b0334, tms);
    FUN_49a650(0);
}

#define TIME_M3GR(r, buf, font, x0, x1, x2, y)     unsigned short tm, ts, tms, th;     FUN_449ac0(&th, &tm, &ts, &tms, (r)->time);     sprintf(buf, g_5c212c, tm);     FUN_4b22f0(font, buf, x0, y, 10);     sprintf(buf, g_5c2120, ts);     FUN_4b22f0(font, buf, x1, y, 10);     sprintf(buf, g_5b0334, tms);     FUN_4b22f0(font, buf, x2, y, 10)

void FUN_4b3410(Rank_m3gr *r)
{
    char buf[12];
    D3DXMATRIX m;
    TIME_M3GR(r, buf, 2, 0x9d, 0xc5, 0xed, 0xe7);
    if (r->score <= 9999999)
        sprintf(buf, g_5c63a8, r->score);
    else
        sprintf(buf, g_5c63a0);
    FUN_4b22f0(1, buf, 0xdc, 0xc1, 10);
    FUN_429530(0x360001, 377.0f, 229.0f, 10, g_5c5c20[r->colour]);
    FUN_429530(0x360001, 332.0f, 226.0f, 10, r->manual + 10);
    if (g_842708 == 2 || g_842708 == 3)
    {
        D3DXMatrixTranslation(&m, 220.0f, -2.0f, 0.0f);
        FUN_4289b0(0x360009, 9, &m, 0);
    }
    else
        FUN_4b17e0(0xdc, -2, 9, r->car, 0x36000a);
    FUN_428980(0x36000c, 10, 0);
}

// NONMATCHING: register allocation / stack slot packing differ from the EXE (see the 4b4550 match for the shared body)
void FUN_4b35d0(Rank_m3gr *r)
{
    char buf[12];
    TIME_M3GR(r, buf, 2, 0x9d, 0xc5, 0xed, 0xe7);
    {
        char lap[12];
        sprintf(lap, g_5b4a28, r->laps);
        FUN_4b22f0(1, lap, 0x10a, 0xc1, 10);
    }
    FUN_429530(0x360001, 377.0f, 229.0f, 10, g_5c5c20[r->colour]);
    FUN_429530(0x360001, 332.0f, 226.0f, 10, r->manual + 10);
    if (g_842708 == 2 || g_842708 == 3)
    {
        D3DXMATRIX m;
        D3DXMatrixTranslation(&m, 220.0f, -2.0f, 0.0f);
        FUN_4289b0(0x360009, 9, &m, 0);
    }
    else
        FUN_4b17e0(0xdc, -2, 9, r->car, 0x36000a);
    FUN_428980(0x36000d, 10, 0);
}

extern int g_842704;
extern int g_8427dc;
extern int g_8426d8;
extern int g_78024c;
extern int g_842764[];
extern int g_8427a0[];
extern int g_5c67d8[];
extern float g_5c675c[];
extern float g_5c63ac[];
extern float g_5c63a8_m3gr[];

// NONMATCHING: register allocation / stack slot packing differ from the EXE (see the 4b4550 match for the shared body)
void FUN_4b3770(Rank_m3gr *r)
{
    char buf[12];
    D3DXMATRIX m;
    TIME_M3GR(r, buf, 1, 0xbf, 0x107, 0x157, 0xc1);
    FUN_429530(0x360001, 366.0f, 229.0f, 10, g_5c5c20[r->colour]);
    FUN_429530(0x360001, 321.0f, 226.0f, 10, r->manual + 10);
    FUN_429530(0x360001, 176.0f, 228.0f, 10, r->mirror + 12);
    if (g_842708 == 2 || g_842708 == 3)
    {
        D3DXMatrixTranslation(&m, 220.0f, -2.0f, 0.0f);
        FUN_4289b0(0x360009, 9, &m, 0);
    }
    else
        FUN_4b17e0(0xdc, -2, 9, r->car, 0x36000a);
    FUN_428980(0x36000e, 10, 0);
    int mode = g_842704;
    int n = g_8427dc;
    if (mode != 5 && (n <= 0 || g_8426d8 < 0 || g_8426d8 > 4))
        return;
    float y = 110.0f;
    if (mode != 5)
        y = 390.0f;
    int i;
    if (g_78024c == 2 || g_78024c == 3)
    {
        for (i = 0; i < n; i++)
        {
            FUN_429530(0x360002, g_5c63ac[n * 15 + i] + g_5c63a8_m3gr[n] - 17.0f, y, 10, g_5c67d8[g_842764[i]]);
            n = g_8427dc;
        }
    }
    else
    {
        for (i = 0; i < n; i++)
        {
            FUN_429530(0x360002, g_5c675c[i + n * 5] - 34.0f, y, 10, g_5c67d8[g_842764[i]]);
            if (g_8427a0[i] >= 0)
                FUN_429530(0x360002, g_5c675c[i + g_8427dc * 5], y, 10, g_8427a0[i] + 30);
            n = g_8427dc;
        }
    }
}

struct Info_m3gr
{
    int id;
    int w14;
    int w16;
    int w18;
    int w1a;
};

struct Draw_m3gr
{
    Info_m3gr info;
    float sx;
    float sy;
    char pad1c[8];
    float x;
    float y;
    int extra;
    int pad30;
    int flags;
    char pad38[0x10];
};

struct Pt_m3gr
{
    float x;
    float y;
};

extern int g_8423b0;
extern int g_84229c;
extern int g_8422a0;
extern int g_8422a4;
extern int g_8422a8;
extern int g_842398;
extern int g_842394;
extern int g_842298;
extern int g_842288[];
extern int g_5c52b8[];
extern Pt_m3gr g_5c5438[];
extern unsigned short g_5c5378[];
extern Rank_m3gr g_8423c0[11];

void FUN_4288c0(int index, int v);
void FUN_42a070(Draw_m3gr *d);
void FUN_42c2f0(Info_m3gr *out, int handle);
void FUN_42cfe0(Draw_m3gr *d, float scale);
void FUN_4bc990(int, int, int, const char *);
void FUN_4b46f0();

static __forceinline void Board_m3gr()
{
    int sel = g_84229c;
    if (sel != g_8422a0)
    {
        g_8422a4 = 4;
        g_8422a0 = sel;
        goto roll;
    }
    if (g_8422a4)
    {
    roll:
        int v = g_5c5378[sel] - g_842398 * g_8422a4;
        if (v < 0)
            v += 250;
        FUN_4288c0(g_8422a8, v);
        g_8422a4--;
    }
    else
        FUN_4288c0(g_8422a8, g_5c5378[sel]);
}

static __forceinline void Icons_m3gr(Draw_m3gr *d)
{
    for (int i = 0; i < g_842298; i++)
    {
        int k = g_842288[i];
        if (k == 0x2f)
            continue;
        int id = g_5c52b8[k];
        FUN_42cc00((int)g_5c5438[i].x, (int)g_5c5438[i].y);
        FUN_42a070(d);
        FUN_42c2f0(&d->info, id);
        d->x = g_5c5438[i].x;
        d->y = g_5c5438[i].y;
        FUN_42cfe0(d, 7.0f);
    }
}

static __forceinline void Entry_m3gr(Rank_m3gr *e)
{
    switch (e->kind)
    {
    case 0:
        FUN_4b3770(e);
        break;
    case 1:
        FUN_4b3410(e);
        break;
    case 2:
        FUN_4b35d0(e);
        break;
    }
}

void FUN_4b4550()
{
    char buf[12];
    Draw_m3gr d;
    if (!g_8423b0)
        return;
    Board_m3gr();
    Icons_m3gr(&d);
    int n = g_8426d8;
    if (n < 0)
        n = 10;
    Entry_m3gr(&g_8423c0[n]);
    sprintf(buf, g_5c2120, g_842394 / 60);
    FUN_4bc990(0, 0x230, 0x24, buf);
    FUN_42ccb0(4);
}

KEEP_FUNCTION(FUN_4b4550)

// NONMATCHING: register allocation / stack slot packing differ from the EXE (see the 4b4550 match for the shared body)
void FUN_4b4f20()
{
    char buf[12];
    Draw_m3gr d;
    FUN_4b46f0();
    if (!g_8423b0)
        return;
    Board_m3gr();
    Icons_m3gr(&d);
    int n = g_8426d8;
    Rank_m3gr *e = &g_8423c0[n < 0 ? 10 : n];
    int mode = g_842704;
    if (mode != 5 && mode != 4 && n >= 3 && n <= 4)
    {
        sprintf(buf, g_5c2130, n + 1);
        if (n >= 9)
        {
            FUN_4b22f0(0, buf, 0xda, 0x5c, 6);
            FUN_429530(0x360003, 336.0f, 103.0f, 6, 0xd);
        }
        else
        {
            FUN_4b22f0(0, buf, 0xf4, 0x5c, 6);
            FUN_429530(0x360003, 309.0f, 103.0f, 6, 0xd);
        }
    }
    Entry_m3gr(e);
    sprintf(buf, g_5c2120, g_842394 / 60);
    FUN_4bc990(0, 0x230, 0x24, buf);
    FUN_42ccb0(4);
}

KEEP_FUNCTION(FUN_4b4f20)

struct Anim_m3gr
{
    int title;
    int frame;
    int *rows;
    int *heads;
};

struct Slot_m3gr
{
    int start;
    float x;
    float y;
    float icon_x;
    float icon_y;
    float colour_x;
    float colour_y;
    float car_x;
    float car_y;
    float time_x;
    float time_y;
    float rank_x;
    float rank_y;
    float mirror_x;
    float mirror_y;
};

extern Anim_m3gr g_5c5d18[];
extern int g_84270c;
extern int g_842710;
extern int g_842714;
extern int g_842718;
extern int g_84271c;
extern int g_842720;
extern int g_842724;
extern int g_8427e4;
extern int g_8427f0;
extern int g_8427f4;
extern int g_8426ec;
extern int g_8426f0;
extern int g_8426d4;
extern int g_5c5c98[];
extern int g_5c68f8[];
extern float g_5c6284[5];
extern float g_5c6298[5];
extern Slot_m3gr g_5c5ef8[5];
extern Slot_m3gr g_5c6028[5];
extern Slot_m3gr g_5c6158[5];
extern Rank_m3gr g_842690;
extern char g_626468[];

int FUN_428460(int, int, int, int, int);
int FUN_428320(int, int, int);
int FUN_428880(int index);
void FUN_4285a0(int);
float FUN_428840(int index);
void FUN_4b1b40(int, int, int);
void FUN_4b1f40(char *dst, const char *src, unsigned int n);
void FUN_42d5c0(int a, int b, int c, float d, int e);
void FUN_42cca0(unsigned int);
const char *FUN_465eb0(int);

// NONMATCHING: loop register allocation differs (tab kept on stack instead of ebp)
void FUN_4b46f0()
{
    char name[16];
    char num[12];
    D3DXMATRIX m;
    Anim_m3gr *a = &g_5c5d18[g_842708 * 6 + g_84270c];
    if (!(g_842708 != 2 && g_842708 != 3))
    {
        if (g_842714 < 0)
        {
            if (g_8427e4)
                g_842714 = FUN_428460(0x3d001b, 4, 1, 0, 30);
            else
                g_842714 = FUN_428460(a->frame, 4, 1, 0, 30);
        }
        if (g_842710 < 0)
        {
            if (g_842708 == 2)
                g_842710 = FUN_428460(0x3d001d, 4, 1, 0, 20);
            else if (g_842708 == 3)
                g_842710 = FUN_428460(0x3d001e, 4, 1, 0, 20);
            else
                g_842710 = FUN_428460(a->title, 4, 1, 0, 20);
        }
        if (FUN_428880(g_842714) != 3)
            return;
        if (g_8427f4 < 0)
            g_8427f4 = 0;
        g_842720 = 6;
    }
    else
    {
        if (g_842714 < 0)
            g_842714 = FUN_428460(a->frame, 4, 1, 0, 30);
        if (g_842710 < 0)
            g_842710 = FUN_428320(a->title, 4, 1);
        if (FUN_428880(g_842714) == 3)
            goto run;
        return;
    }
run:
    if (g_8427e4)
    {
        if (!g_8427f0 || (g_8427f4 != 5 && g_842720 == 6))
        {
            if (FUN_428880(g_842718) == 3)
            {
                if (g_842718 >= 0)
                {
                    FUN_4285a0(g_842718);
                    FUN_4285a0(g_84271c);
                    int k = g_842720 + 1;
                    g_842718 = -1;
                    g_84271c = -1;
                    g_842720 = k;
                    if (k == 6 && g_842708 != 2 && g_842708 != 3)
                        g_842720 = -1;
                    if (g_8427f4 >= 0)
                    {
                        g_842720 = 6;
                        goto show;
                    }
                }
                goto next;
            }
        }
        if (g_842718 >= 0)
            goto draw;
    next:
        if (g_842720 < 0)
            goto draw;
        if (g_842720 <= 4)
            g_84271c = FUN_428320(a->heads[g_842720], 2, 1);
    show:
        FUN_4b1b40(g_8426ec, g_842720, 0);
        if (g_842720 == 6)
        {
            switch (g_8427f4)
            {
            case 0:
                g_842718 = FUN_428460(a->rows[6], 2, 1, 0, 0xe5);
                break;
            case 1:
            case 2:
            case 3:
                g_842718 = FUN_428460(a->rows[6], 2, 1, 0xe6, 0x30b);
                break;
            case 4:
                g_842718 = FUN_428460(a->rows[6], 2, 1, 0x30c, 0x3bf);
                break;
            }
            if (++g_8427f4 > 5)
                g_8427f4 = 5;
        }
        else
            g_842718 = FUN_428320(a->rows[g_842720], 2, 1);
    }
    else
    {
        if (g_842720 == 6)
        {
            if (g_842708 == 2)
                FUN_429530(0x3d0000, 36.0f, 8.0f, 2, 0);
            else if (g_842708 == 3)
                FUN_429530(0x3d0001, 36.0f, 8.0f, 2, 0);
        }
        else
            FUN_429530(a->heads[g_842720], 0.0f, 0.0f, 2, 0);
        if (g_8426f0 < 5)
            FUN_429530(0x3d0015, 0.0f, 0.0f, 2, 0x12a);
        else if (g_8427e4 && g_842720 >= 5)
        {
            for (int j = 0; j < 5; j++)
                FUN_429530(0x3d0016, 0.0f, g_5c6284[j], 2, 0x12a);
        }
        else
        {
            for (int j = 0; j < 5; j++)
                FUN_429530(0x3d0016, 0.0f, g_5c6298[j], 2, 0x12a);
        }
        if (g_842724 < 0 && g_8426d8 >= 0)
            g_842724 = FUN_428320(g_5c5c98[g_8426d8 % 5], 3, 0);
    }
draw:
    if ((g_8427e4 && g_842718 < 0) || g_842720 < 0)
        return;
    float t = FUN_428840(g_842718);
    Slot_m3gr *tab;
    if (g_8427e4 && g_842720 >= 5)
        tab = g_5c6158;
    else if (g_8426f0 < 5)
        tab = g_5c5ef8;
    else
        tab = g_5c6028;
    for (int i = 0; i < 5; i++)
    {
        Rank_m3gr *r = &g_8423c0[g_8426f0 / 5 * 5];
        if (g_8427e4 && g_842720 >= 5)
            r += i;
        else
            r += 4 - i;
        if (g_8427e4 && !(t >= (float)tab[i].start && 780.0f >= t))
            continue;
        FUN_42ccb0(4);
        FUN_42ca60(2);
        FUN_42cca0(0xffffff00);
        FUN_49a650(0x1a);
        FUN_42cc00((int)tab[i].x, (int)tab[i].y);
        FUN_4b1f40(name, r->name, 6);
        FUN_42cce0(g_626468, name);
        FUN_49a650(0);
        FUN_42cca0(0xffffffff);
        if (g_8426f0 >= 5)
        {
            Slot_m3gr *s = &tab[4 - i];
            sprintf(num, g_5c212c, g_8426f0 + i + 1);
            FUN_4b22f0(3, num, (int)s->rank_x, (int)s->rank_y, 3);
            FUN_429530(0x3d0026, s->rank_x + 46.0f, s->rank_y, 3, 10);
        }
        FUN_429530(0x3d0024, tab[i].colour_x, tab[i].colour_y, 3, g_5c5c20[r->colour]);
        FUN_429530(0x3d0027, tab[i].icon_x, tab[i].icon_y, 3, r->manual);
        if (g_842708 != 2 && g_842708 != 3)
            FUN_4b17e0((int)tab[i].car_x, (int)tab[i].car_y, 3, r->car, 0x3d0014);
        else
        {
            D3DXMatrixTranslation(&m, (float)(int)tab[i].car_x, (float)(int)tab[i].car_y, 0.0f);
            FUN_4289b0(0x3d0011, 3, &m, 0);
        }
        if (!(g_8427e4 && (g_842708 == 2 || g_842708 == 3)))
        {
            switch (r->kind)
            {
            case 0:
                FUN_429530(0x3d0028, tab[i].mirror_x, tab[i].mirror_y, 3, g_5c68f8[r->mirror]);
                FUN_4b1fa0((int)tab[i].time_x, (int)tab[i].time_y, r);
                break;
            case 1:
                FUN_4b4010(r, (int)tab[i].time_x, (int)tab[i].time_y);
                break;
            case 2:
                FUN_4b4170(r, (int)tab[i].time_x, (int)tab[i].time_y);
                break;
            }
        }
        else
        {
            if (i == 0)
                FUN_4b4010(r, (int)tab[i].time_x, (int)tab[i].time_y);
            else
            {
                FUN_429530(0x3d0028, tab[i].mirror_x, tab[i].mirror_y, 3, g_5c68f8[r->mirror]);
                FUN_4b1fa0((int)tab[i].time_x, (int)tab[i].time_y, r);
            }
        }
    }
    if (g_8427e4 || g_8426d8 >= 0)
        return;
    FUN_42d5c0(0x150010, 0, 0x193, 1.0f, -1);
    FUN_42ccb0(4);
    FUN_42ca60(3);
    switch (g_8426d4)
    {
    case 0:
        FUN_4b1fa0(0x144, 0x1a3, &g_842690);
        FUN_42cc00(0x32, 0x1a3);
        FUN_42cce0(FUN_465eb0(0x444));
        break;
    case 1:
        FUN_4b4010(&g_842690, 0x144, 0x1a3);
        FUN_42cc00(0x32, 0x1a3);
        FUN_42cce0(FUN_465eb0(0x445));
        break;
    case 2:
        FUN_4b4170(&g_842690, 0x144, 0x1a3);
        FUN_42cc00(0x32, 0x1a3);
        FUN_42cce0(FUN_465eb0(0x446));
        break;
    }
}
KEEP_FUNCTION(FUN_4b46f0)

struct Rec_m3gr
{
    unsigned int score : 24;
    unsigned int car : 4;
    unsigned int colour : 4;
    int time;
    unsigned int laps : 12;
    unsigned int pad : 5;
    unsigned int manual : 1;
    unsigned int mirror : 1;
    char name[4];
};

extern int g_8427e8;
extern int g_8427ec;

Rec_m3gr FUN_4f3810(int mode, int group, int index);
Rec_m3gr FUN_4f3870(int mode, int a, int b, int c, int d);
Rec_m3gr FUN_4f3910(int mode, int group, int index);

void FUN_4b1b40(int kind, int sel, int first)
{
    Rec_m3gr rec;
    int base = first / 5 * 5;
    for (int i = 0; i < 5; i++)
    {
        Rank_m3gr *e = &g_8423c0[base + i];
        e->kind = kind;
        if (sel == 5)
        {
            switch (kind)
            {
            case 0:
                rec = FUN_4f3870(g_842708, g_8427e8, g_8427ec, i, 0);
                break;
            case 1:
                rec = FUN_4f3810(g_842708, i, 0);
                break;
            case 2:
                rec = FUN_4f3910(g_842708, i, 0);
                break;
            }
        }
        else if (sel == 6)
        {
            switch (i)
            {
            case 0:
                rec = FUN_4f3810(g_842708, 0, 0);
                break;
            case 1:
                rec = FUN_4f3870(g_842708, 0, 0, 1, 0);
                break;
            case 2:
                rec = FUN_4f3870(g_842708, 1, 0, 2, 0);
                break;
            case 3:
                rec = FUN_4f3870(g_842708, 0, 1, 3, 0);
                break;
            case 4:
                rec = FUN_4f3870(g_842708, 1, 1, 4, 0);
                break;
            }
        }
        else
        {
            switch (kind)
            {
            case 0:
                rec = FUN_4f3870(g_842708, g_8427e8, g_8427ec, sel, base + i);
                break;
            case 1:
                rec = FUN_4f3810(g_842708, sel, base + i);
                break;
            case 2:
                rec = FUN_4f3910(g_842708, sel, base + i);
                break;
            }
        }
        e->score = rec.score;
        e->laps = rec.laps;
        e->index = i;
        e->used = 1;
        e->f3c = -1;
        e->f40 = -1;
        strncpy(e->name, rec.name, 4);
        e->colour = rec.colour;
        e->car = rec.car;
        e->time = rec.time;
        e->manual = rec.manual;
        e->mirror = rec.mirror;
    }
}

KEEP_FUNCTION(FUN_4b1b40)

extern int g_8426f4;
extern int g_8426f8;
extern int g_8426fc;
extern int g_8427e0;
extern Pos_m3gr g_5c5210[5];

static __forceinline void Load_m3gr(Rank_m3gr *e, Rec_m3gr *rec, int i, int kind)
{
    e->score = rec->score;
    e->laps = rec->laps;
    e->used = 1;
    e->index = i;
    e->f3c = -1;
    e->f40 = -1;
    strncpy(e->name, rec->name, 4);
    e->colour = rec->colour;
    e->car = rec->car;
    e->f18 = 0;
    e->time = rec->time;
    e->manual = rec->manual;
    e->mirror = rec->mirror;
    e->kind = kind;
}

void FUN_4b2080(Rank_m3gr *out, int mode, int group)
{
    Rec_m3gr rec;
    for (int i = 0; i < 10; i++, out++)
    {
        rec = FUN_4f3810(mode, group, i);
        Load_m3gr(out, &rec, i, 1);
    }
}

void FUN_4b2150(Rank_m3gr *out, int mode, int group)
{
    Rec_m3gr rec;
    for (int i = 0; i < 10; i++, out++)
    {
        rec = FUN_4f3910(mode, group, i);
        Load_m3gr(out, &rec, i, 2);
    }
}

void FUN_4b2220(Rank_m3gr *out, int mode, int a, int b, int c)
{
    Rec_m3gr rec;
    for (int i = 0; i < 10; i++, out++)
    {
        rec = FUN_4f3870(mode, a, b, c, i);
        Load_m3gr(out, &rec, i, 0);
    }
}

struct Board3_m3gr
{
    Rank_m3gr r[11];
    char pad318[0x330 - 0x318];
    int f0;
    int f4;
    int step;
    int from;
};

extern Board3_m3gr g_8423c0_b;

void FUN_4b3e30()
{
    g_8426ec = 1;
    g_8427e4 = 1;
    g_8423c0_b.f0 = 0;
    g_842708 = 0;
    g_84270c = 0;
    g_842710 = -1;
    g_842714 = -1;
    g_842718 = -1;
    g_84271c = -1;
    g_842720 = 0;
    g_8427e0 = 0;
    g_8427f0 = 0;
    g_8427e8 = 0;
    g_8427ec = 0;
    g_8427f4 = -1;
    FUN_4b2080(g_8423c0, 0, 0);
    g_8423c0_b.f4 = -1;
    g_8423c0_b.from = -1;
    g_8423c0_b.step = 0;
    for (int k = 0; k < 5; k++)
    {
        Rank_m3gr *e = &g_8423c0_b.r[g_8423c0_b.f0 + k];
        e->f40 = -1;
        e->p24.x = 0.0f;
        e->p24.y = -375.0f - k * 64.0f;
        e->p2c = e->p24;
        e->p34 = g_5c5210[k];
    }
}

KEEP_FUNCTION(FUN_4b3e30)

extern int g_8427f8;
extern int g_842804;
extern int g_8426e0;
extern int g_8426e4;
extern int g_8426dc;
extern int g_842728[16];
extern int g_842700;
extern int g_5c5458[];
extern int g_5c5548[][6];
extern int g_5c62ac[][2][2];
extern int g_5c6374[];
extern char g_8423b4[];
extern int g_8427fc;
extern int g_842800;
extern char g_84280c;
extern int g_780258;
extern int *g_799d18;

int FUN_450320();
int FUN_450560(int);
int FUN_44dc50(int);
int FUN_4b99d0(int *p);
char FUN_48b140();
char FUN_48b180();
char FUN_48b1a0();
int FUN_451180(int);
int FUN_45b830();
int FUN_45b840();
int FUN_4f3010(int n, Rec_m3gr *recs, int *out, int mode, int a, int b, int d, int e);
void FUN_47ee70(int *out);
int FUN_4b1680(unsigned int, int);
void FUN_4287b0(int index, const D3DXMATRIX *m);
int FUN_427700(int);

static __forceinline int Class_m3gr(int car)
{
    switch (car)
    {
    case 0:
        return 10;
    case 1:
    case 2:
    case 4:
    case 8:
        return 11;
    case 3:
    case 5:
    case 6:
    case 9:
    case 10:
    case 12:
        return 12;
    case 7:
    case 11:
    case 13:
    case 14:
        return 13;
    case 15:
        return 14;
    }
    return 15;
}

int FUN_428320_o(int, int, int);
int FUN_45b840_o();
// NONMATCHING: register allocation: EXE keeps g_780258 in ebp and the record word in eax; ours spills
void FUN_4b2370()
{
    D3DXMATRIX m;
    Rec_m3gr rec;
    int pos;
    int car = FUN_450320();
    if (car >= 16)
        car = 0;
    int track = FUN_44dc50(FUN_450560(4));
    g_8427f8 = 0x36000b;
    g_842804 = 0;
    FUN_428320_o(g_5c5458[track], 0, 0);
    g_8426f4 = -1;
    g_8426ec = g_780258;
    g_8426e0 = track;
    g_842708 = g_78024c;
    g_8427e0 = Class_m3gr(car) - 10;
    g_8427e4 = 0;
    g_8427f0 = 0;
    g_842710 = -1;
    g_842714 = -1;
    g_842718 = -1;
    g_84271c = -1;
    g_842720 = Class_m3gr(car) - 10;
    g_842724 = -1;
    g_8427f4 = -1;
    g_8426e4 = 0x78;
    int score = FUN_4b99d0(g_799d18);
    int colour = FUN_48b140();
    int time = FUN_451180(0);
    char manual = FUN_48b180();
    char mirror = FUN_48b1a0();
    if (mirror < 0)
        mirror = 0;
    rec.score = score;
    rec.name[0] = 0;
    if (g_780258 == 2)
        rec.laps = FUN_45b830() / FUN_45b840_o();
    else
        rec.laps = 0;
    rec.time = time;
    rec.colour = colour;
    rec.car = car;
    rec.manual = manual;
    rec.mirror = mirror;
    if (g_780258 || time)
    {
        FUN_4f3010(1, &rec, &pos, g_780258, g_842708, g_8427e0, manual, mirror);
        if (pos >= 10)
            pos = -1;
    }
    else
        pos = -1;
    g_8426d8 = pos;
    g_8426dc = car;
    g_8427e8 = manual;
    g_8427ec = mirror;
    g_84270c = g_5c62ac[g_8426ec][mirror][manual];
    FUN_47ee70(g_842728);
    int any = 0;
    g_8427dc = 0;
    int i;
    if (g_842708 != 2 && g_842708 != 3)
    {
        for (i = 0; i <= 4; i++)
        {
            int need = FUN_4b1680(g_8426dc, i);
            if (!g_842728[i])
            {
                any = 1;
                g_842764[g_8427dc] = FUN_44dc50(need);
                if (i == 4)
                    g_8427a0[g_8427dc] = 2;
                else
                {
                    int next = FUN_4b1680(g_8426dc, i + 1);
                    g_8427a0[g_8427dc] = next - g_5c6374[i + 1] <= need - g_5c6374[i];
                }
                g_8427dc++;
            }
        }
    }
    else
    {
        for (i = 0; i <= 15; i++)
        {
            if (!g_842728[i])
            {
                any = 1;
                g_842764[g_8427dc] = FUN_44dc50(i);
                g_8427a0[g_8427dc] = 2;
                g_8427dc++;
            }
        }
    }
    int res;
    if (pos < 5 && pos >= 0)
        if (pos < 3)
            res = pos;
        else
            res = 3;
    else if (any && !g_780258)
        res = 5;
    else
        res = 4;
    g_842704 = res;
    g_842700 = g_5c5548[track][res];
    switch (g_780258)
    {
    case 0:
        FUN_4b2220(g_8423c0, g_842708, g_8427e8, g_8427ec, g_8427e0);
        break;
    case 1:
        FUN_4b2080(g_8423c0, g_842708, g_8427e0);
        break;
    case 2:
        FUN_4b2150(g_8423c0, g_842708, g_8427e0);
        break;
    }
    Rank_m3gr *e = pos >= 0 ? &g_8423c0[pos] : &g_842690;
    strcpy(e->name, "     ");
    e->colour = colour;
    e->score = score;
    if (g_780258 == 2)
        e->laps = (short)(FUN_45b830() / FUN_45b840_o());
    else
        e->laps = 0;
    e->car = car;
    e->time = time;
    e->manual = manual;
    e->mirror = mirror;
    e->kind = g_780258;
    e->f3c = -1;
    int n = g_8426d8;
    g_8426fc = -1;
    if (n < 0)
        g_8426f0 = 5;
    else
        g_8426f0 = n / 5 * 5;
    g_8426f8 = 0;
    int k = 0;
    for (Pos_m3gr *p = g_5c5210; p < g_5c5210 + 5; p++, k++)
    {
        Rank_m3gr *r = &g_8423c0[g_8426f0 + k];
        if (r->f3c != -1)
            r->f40 = FUN_428320_o(r->f3c, 2, 0);
        else
            r->f40 = -1;
        float x = p->x;
        r->p24.x = x;
        r->p24.y = p->y - 480.0f;
        r->p2c = r->p24;
        r->p34 = *p;
        D3DXMatrixTranslation(&m, x, -r->p24.y, 0.0f);
        FUN_4287b0(r->f40, &m);
    }
    g_8422a8 = -1;
    g_8422a4 = 0;
    g_8423b0 = 0;
    strcpy(g_8423b4, "0000");
    g_8427fc = 1;
    g_842800 = 0;
    FUN_427700(0x80a2);
    g_84280c = 1;
}

KEEP_FUNCTION(FUN_4b2370)

// NONMATCHING: register allocation: EXE keeps i in esi and the output pointer in edi (same as FUN_4b07b0)
void FUN_4b0830(char *s, const char *drop)
{
    char c[2];
    int len = strlen(s);
    char buf[16];
    buf[0] = 0;
    int kept = 0;
    char *d = buf;
    for (int i = 0; i <= len; i++)
    {
        c[0] = s[i];
        c[1] = 0;
        if (kept || !strstr(drop, c))
        {
            *d++ = s[i];
            kept = 1;
            *d = 0;
        }
    }
    strcpy(s, buf);
}

extern char g_7c23e0[];
extern char g_62646c[];
extern char g_5c6388[];
extern char *g_68694c[];
extern int g_842804;

void FUN_4b0970();
int FUN_4493c0();
void FUN_4249f0(int);
void FUN_449a60(void *dst, const void *src, unsigned int n);
void FUN_4b07b0(char *s, const char *drop);
void FUN_4b08c0(char *s, const char *drop);
void FUN_4f3a80(int mode, int group, int index, Rec_m3gr rec);
void FUN_4f3950(int mode, int group, int index, Rec_m3gr rec);
void FUN_4f39e0(int mode, int a, int b, int c, int index, Rec_m3gr rec);
void FUN_4f3ad0();
char FUN_4165f0();
void FUN_480d00(char *);
void FUN_481180(char *);
void FUN_47ef10(char *);
int FUN_4536f0(int);

// NONMATCHING: stack slots of the three record return temporaries differ (case 0 temp low in the EXE)
void FUN_4b29e0()
{
    char buf[48];
    char word[32];
    Rec_m3gr rec;
    FUN_4b0970();
    if (!FUN_427700(0x80a2) && g_84280c)
    {
        g_84280c = 0;
        if (!FUN_4493c0())
            FUN_4249f0(0x158);
    }
    if (g_8427fc)
    {
        int n = g_8426d8;
        if (n < 0)
            n = 10;
        Rank_m3gr *e = &g_8423c0[n];
        FUN_449a60(e->name, g_7c23e0, 6);
        e->f18 = 0;
        strcpy(buf, e->name);
        FUN_4b07b0(buf, g_62646c);
        FUN_4b0830(buf, g_5c6388);
        FUN_4b08c0(buf, g_5c6388);
        if (buf[0])
        {
            int k = 0;
            while (g_68694c[k])
            {
                strcpy(word, g_68694c[k]);
                if (word[0])
                    word[0]--;
                if (word[1])
                    word[1]--;
                if (word[2])
                    word[2]--;
                if (word[3])
                    word[3]--;
                if (!_stricmp(buf, word))
                    break;
                k++;
            }
            if (g_68694c[k])
                strcpy(e->name, "----");
        }
        strcpy(g_8423b4, g_7c23e0);
        switch (g_8426ec)
        {
        case 0:
            rec = FUN_4f3870(g_842708, g_8427e8, g_8427ec, g_8427e0, g_8426d8);
            strncpy(rec.name, g_7c23e0, 4);
            FUN_4f39e0(g_842708, g_8427e8, g_8427ec, g_8427e0, g_8426d8, rec);
            break;
        case 1:
            rec = FUN_4f3810(g_842708, g_8427e0, g_8426d8);
            strncpy(rec.name, g_7c23e0, 4);
            FUN_4f3950(g_842708, g_8427e0, g_8426d8, rec);
            break;
        case 2:
            rec = FUN_4f3910(g_842708, g_8427e0, g_8426d8);
            strncpy(rec.name, g_7c23e0, 4);
            FUN_4f3a80(g_842708, g_8427e0, g_8426d8, rec);
            break;
        }
        FUN_4f3ad0();
        g_8427fc = 0;
        return;
    }
    switch (g_842800)
    {
    case 0:
        g_842800 = 1;
    case 1:
        g_842800++;
        break;
    case 2:
        g_842800 = 5;
        break;
    case 5:
        FUN_4165f0();
        g_842800++;
        break;
    case 6:
        g_842800 = 7;
        break;
    case 7:
        if (!g_780258)
        {
            FUN_480d00(g_7c23e0);
            FUN_481180(g_7c23e0);
            FUN_47ef10(g_7c23e0);
        }
        g_8426e4 = 0xf0;
        g_842800++;
        break;
    case 8:
        if (--g_8426e4 <= 0 || FUN_4536f0(1))
            g_842800++;
        break;
    case 9:
        g_842800 = 10;
        break;
    case 10:
        g_842800 = 11;
        break;
    case 11:
        g_842800 = 12;
        break;
    case 12:
        g_842800 = 13;
        break;
    case 13:
        g_842804 = 1;
        break;
    }
}

KEEP_FUNCTION(FUN_4b29e0)

struct Clip_m3gr
{
    int a;
    int b;
    int pad[4];
};

extern Clip_m3gr g_5c5b88[];
extern char g_5c5250[];
extern int g_8422ac;
extern int g_8422b0;
extern int g_8422b4;
extern int g_8422b8;
extern int g_8422bc;

// NONMATCHING: stack slots of the three record return temporaries differ (same as FUN_4b29e0)
void FUN_4b3a50()
{
    char word[32];
    char buf[48];
    Rec_m3gr rec;
    FUN_44dc50(FUN_450560(4));
    FUN_4285a0(g_8422bc);
    FUN_4285a0(g_8422ac);
    FUN_4285a0(g_8422b4);
    g_8422bc = -1;
    g_8422ac = -1;
    g_8422b4 = -1;
    FUN_4285a0(g_8422b8);
    g_8422b8 = FUN_428460(g_842700, 4, 1, g_5c5b88[g_842704].a, g_5c5b88[g_842704].b);
    FUN_4285a0(g_8422b0);
    int n = g_8426d8;
    if (n < 0)
        n = 10;
    Rank_m3gr *e = &g_8423c0[n];
    e->name[0] = g_5c5250[g_842288[0] * 2];
    e->name[1] = g_5c5250[g_842288[1] * 2];
    e->name[2] = g_5c5250[g_842288[2] * 2];
    e->name[3] = g_5c5250[g_842288[3] * 2];
    e->f18 = 0;
    strcpy(buf, e->name);
    FUN_4b07b0(buf, g_62646c);
    FUN_4b0830(buf, g_5c6388);
    FUN_4b08c0(buf, g_5c6388);
    if (buf[0])
    {
        int k = 0;
        while (g_68694c[k])
        {
            strcpy(word, g_68694c[k]);
            if (word[0])
                word[0]--;
            if (word[1])
                word[1]--;
            if (word[2])
                word[2]--;
            if (word[3])
                word[3]--;
            if (!_stricmp(buf, word))
                break;
            k++;
        }
        if (g_68694c[k])
            strcpy(e->name, "----");
    }
    strcpy(g_8423b4, e->name);
    if (g_8426d8 < 0)
        return;
    switch (g_8426ec)
    {
    case 0:
        rec = FUN_4f3870(g_842708, g_8427e8, g_8427ec, g_8427e0, g_8426d8);
        strncpy(rec.name, e->name, 4);
        FUN_4f39e0(g_842708, g_8427e8, g_8427ec, g_8427e0, g_8426d8, rec);
        break;
    case 1:
        rec = FUN_4f3810(g_842708, g_8427e0, g_8426d8);
        strncpy(rec.name, e->name, 4);
        FUN_4f3950(g_842708, g_8427e0, g_8426d8, rec);
        break;
    case 2:
        rec = FUN_4f3910(g_842708, g_8427e0, g_8426d8);
        strncpy(rec.name, e->name, 4);
        FUN_4f3a80(g_842708, g_8427e0, g_8426d8, rec);
        break;
    }
    FUN_4f3ad0();
}

KEEP_FUNCTION(FUN_4b3a50)

extern int g_8426f8;
extern int g_8426fc;


static __forceinline void Slide_m3gr(int k, float t)
{
    g_8423c0_b.r[k].p24.x = (g_8423c0_b.r[k].p34.x - g_8423c0_b.r[k].p2c.x) * t + g_8423c0_b.r[k].p2c.x;
    g_8423c0_b.r[k].p24.y = (g_8423c0_b.r[k].p34.y - g_8423c0_b.r[k].p2c.y) * t + g_8423c0_b.r[k].p2c.y;
}

void FUN_4b0970()
{
    if (g_8423c0_b.step < 0 || g_8423c0_b.step > 15)
    {
        g_8423c0_b.step = -1;
        return;
    }
    float t = g_8423c0_b.step * 0.06666667f;
    if (g_8423c0_b.from >= 0)
    {
        int k = g_8423c0_b.from;
        g_8423c0_b.r[k].p24.x = (g_8423c0_b.r[k].p34.x - g_8423c0_b.r[k].p2c.x) * t + g_8423c0_b.r[k].p2c.x;
        g_8423c0_b.r[k].p24.y = (g_8423c0_b.r[k].p34.y - g_8423c0_b.r[k].p2c.y) * t + g_8423c0_b.r[k].p2c.y;
        g_8423c0_b.r[k + 1].p24.x = (g_8423c0_b.r[k + 1].p34.x - g_8423c0_b.r[k + 1].p2c.x) * t + g_8423c0_b.r[k + 1].p2c.x;
        g_8423c0_b.r[k + 1].p24.y = (g_8423c0_b.r[k + 1].p34.y - g_8423c0_b.r[k + 1].p2c.y) * t + g_8423c0_b.r[k + 1].p2c.y;
        g_8423c0_b.r[k + 2].p24.x = (g_8423c0_b.r[k + 2].p34.x - g_8423c0_b.r[k + 2].p2c.x) * t + g_8423c0_b.r[k + 2].p2c.x;
        g_8423c0_b.r[k + 2].p24.y = (g_8423c0_b.r[k + 2].p34.y - g_8423c0_b.r[k + 2].p2c.y) * t + g_8423c0_b.r[k + 2].p2c.y;
        g_8423c0_b.r[k + 3].p24.x = (g_8423c0_b.r[k + 3].p34.x - g_8423c0_b.r[k + 3].p2c.x) * t + g_8423c0_b.r[k + 3].p2c.x;
        g_8423c0_b.r[k + 3].p24.y = (g_8423c0_b.r[k + 3].p34.y - g_8423c0_b.r[k + 3].p2c.y) * t + g_8423c0_b.r[k + 3].p2c.y;
        g_8423c0_b.r[k + 4].p24.x = (g_8423c0_b.r[k + 4].p34.x - g_8423c0_b.r[k + 4].p2c.x) * t + g_8423c0_b.r[k + 4].p2c.x;
        g_8423c0_b.r[k + 4].p24.y = (g_8423c0_b.r[k + 4].p34.y - g_8423c0_b.r[k + 4].p2c.y) * t + g_8423c0_b.r[k + 4].p2c.y;
        if (g_8423c0_b.step == 15)
        {
            g_8423c0_b.step = 0;
            g_8423c0_b.from = -1;
        }
    }
    else
    {
        int k = g_8423c0_b.f0;
        g_8423c0_b.r[k].p24.x = (g_8423c0_b.r[k].p34.x - g_8423c0_b.r[k].p2c.x) * t + g_8423c0_b.r[k].p2c.x;
        g_8423c0_b.r[k].p24.y = (g_8423c0_b.r[k].p34.y - g_8423c0_b.r[k].p2c.y) * t + g_8423c0_b.r[k].p2c.y;
        g_8423c0_b.r[k + 1].p24.x = (g_8423c0_b.r[k + 1].p34.x - g_8423c0_b.r[k + 1].p2c.x) * t + g_8423c0_b.r[k + 1].p2c.x;
        g_8423c0_b.r[k + 1].p24.y = (g_8423c0_b.r[k + 1].p34.y - g_8423c0_b.r[k + 1].p2c.y) * t + g_8423c0_b.r[k + 1].p2c.y;
        g_8423c0_b.r[k + 2].p24.x = (g_8423c0_b.r[k + 2].p34.x - g_8423c0_b.r[k + 2].p2c.x) * t + g_8423c0_b.r[k + 2].p2c.x;
        g_8423c0_b.r[k + 2].p24.y = (g_8423c0_b.r[k + 2].p34.y - g_8423c0_b.r[k + 2].p2c.y) * t + g_8423c0_b.r[k + 2].p2c.y;
        g_8423c0_b.r[k + 3].p24.x = (g_8423c0_b.r[k + 3].p34.x - g_8423c0_b.r[k + 3].p2c.x) * t + g_8423c0_b.r[k + 3].p2c.x;
        g_8423c0_b.r[k + 3].p24.y = (g_8423c0_b.r[k + 3].p34.y - g_8423c0_b.r[k + 3].p2c.y) * t + g_8423c0_b.r[k + 3].p2c.y;
        g_8423c0_b.r[k + 4].p24.x = (g_8423c0_b.r[k + 4].p34.x - g_8423c0_b.r[k + 4].p2c.x) * t + g_8423c0_b.r[k + 4].p2c.x;
        g_8423c0_b.r[k + 4].p24.y = (g_8423c0_b.r[k + 4].p34.y - g_8423c0_b.r[k + 4].p2c.y) * t + g_8423c0_b.r[k + 4].p2c.y;
    }
    g_8423c0_b.step++;
}

KEEP_FUNCTION(FUN_4b0970)
