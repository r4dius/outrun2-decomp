// Game functions of the m7 share (fifth batch: lap time panel).
#include "matching.h"
#include <stdio.h>

struct Time_4bdac0
{
    unsigned int count;
    unsigned short h;
    unsigned short m;
    unsigned short s;
    unsigned short ms;
    signed char best;
    char pad[3];
};

struct Name_4bddb0
{
    signed char hi;
    signed char lo;
    char text[0x11];
};

extern Time_4bdac0 g_844710[];
extern Time_4bdac0 g_844780[];
extern Time_4bdac0 g_8446b0;
extern Time_4bdac0 g_8446d4;
extern char g_844894;
extern char g_8448a6;
extern float g_688dd0;
extern float g_688dcc;
extern float g_84491c;
extern float g_844920;
extern float g_844914;
extern float g_844918;
extern int g_780258;
extern Name_4bddb0 g_84481c_names[];
extern const char g_5c7000[];
extern const char g_5c7014[];
extern int g_5c6cf8[];

bool FUN_48b310();
bool FUN_48b350();
char FUN_465f10();
void FUN_42d280(int, int, int, int, float, int);
void FUN_429530(int, float, float, int, int);
void FUN_4ba9d0(int, int, int, const char *, int, float);
void FUN_4297f0(int);
int FUN_466d60(int, signed char *, signed char *, int);
int FUN_466d20(int);
void FUN_42ca60(int);
void FUN_42cc60(float, float);
void FUN_42ccb0(int);
void FUN_4b1f40(char *, const void *, int);
void FUN_4b9200(char *, int, int, int);
int FUN_450670();

#define PARAMS_A Time_4bdac0 *r, Time_4bdac0 *t, int py, float y, Time_4bdac0 *e, float w
#define CALL_A(r, t, py, y, e, w) FUN_4bdac0(r, t, py, y, e, w)
#define PARAMS_B int idx, int id, int alt, Time_4bdac0 *best
#define CALL_B(idx, id, alt, best) FUN_4bddb0(idx, id, alt, best)

// NONMATCHING: 0.73: LTCG passes t in edi instead of ecx in our build (r in eax matches); body allocation follows
void FUN_4bdac0(PARAMS_A)
{
    char buf[0x20];
    int x = (int)w;
    if (FUN_48b310())
    {
        int ix = (int)(y + 44.0f);
        FUN_42d280(0x2c0049, ix, x + 0xd0, 0, 5.0f, -1);
        FUN_42d280(0x2c00d4, ix, x + 0xe4, 0, 5.0f, -1);
        FUN_42d280(0x2c011a, ix, x + 0xf8, 0, 5.0f, -1);
        if (FUN_48b350() && FUN_465f10())
            FUN_42d280(0x2c009e, (int)(y + 100.0f), x + 0x94, 0, 5.0f, -1);
    }
    float fx = (float)x;
    FUN_429530(0x2c0033, y, fx, 5, 1);
    FUN_429530(0x2c0033, y, fx + 20.0f, 5, 1);
    unsigned short h = e->h;
    unsigned short m = e->m;
    unsigned short s = e->s;
    unsigned short ms = e->ms;
    if (h > 1)
    {
        m = 59;
        s = m;
        ms = 999;
    }
    sprintf(buf, g_5c7000, m, s, ms);
    int ty = py - 10;
    FUN_4ba9d0(9, ty, x + 0xa8, buf, 9, 1.0f);
    h = t->h;
    m = t->m;
    s = t->s;
    ms = t->ms;
    if (h > 1)
    {
        m = 59;
        s = m;
        ms = 999;
    }
    sprintf(buf, g_5c7000, m, s, ms);
    FUN_4ba9d0(9, ty, x + 0xbc, buf, 9, 1.0f);
    int color = r->best ? 0xff00ff00 : 0xffff0000;
    if (r->m == 0 && r->s == 0 && r->ms == 0)
        color = -1;
    FUN_4297f0(color);
    x += 0xd0;
    FUN_429530(0x2c00c1, (float)(py - 15), (float)x, 9, r->best + 10);
    FUN_429530(0x2c0033, y, fx + 40.0f, 5, 1);
    h = r->h;
    m = r->m;
    s = r->s;
    ms = r->ms;
    if (h > 0 || m >= 10)
    {
        ms = 999;
        m = 9;
        s = 59;
    }
    sprintf(buf, g_5c7014, m, s, ms);
    FUN_4ba9d0(9, py, x, buf, 9, 1.0f);
    FUN_4297f0(-1);
}

// NONMATCHING: 0.70: EXE receives id in edi and keeps px in ebp; our LTCG passes only idx (eax) and pushes id; parameter order variants change nothing
void FUN_4bddb0(PARAMS_B)
{
    Time_4bdac0 *e = &g_844710[idx];
    if (e->count == 0)
        return;
    float x;
    float y;
    int px;
    int py;
    if (idx == 0)
    {
        x = 70.0f;
        y = 4.0f;
        px = 0x66;
        py = 0x30;
    }
    else
    {
        x = 456.0f;
        y = 403.0f;
        px = 0x1eb;
        py = 0x1bf;
        if (alt)
        {
            x = 477.0f;
            px = 0x200;
        }
    }
    g_688dd0 = 189.0f;
    g_688dcc = 196.0f;
    g_84491c = 30.0f;
    g_844920 = 30.0f;
    CALL_A(&g_844780[idx], best, py, y, e, 30.0f);
    signed char hi;
    signed char lo;
    float tx;
    if (g_780258 == 7)
    {
        if (FUN_466d60(1, &hi, &lo, 0) == 0)
        {
            tx = x - 10.0f;
            hi = 0;
            lo = 0;
        }
        else
        {
            tx = x - 10.0f;
            lo--;
        }
    }
    else
    {
        if (idx == 0)
            FUN_429530(id, g_844914, g_84491c, 4, 0);
        else
            FUN_429530(id, g_844918, g_844920, 4, 0);
        tx = x;
        hi = g_84481c_names[idx].hi;
        lo = g_84481c_names[idx].lo - 1;
    }
    if (hi >= 0 && lo >= 0)
        FUN_429530(g_5c6cf8[hi], tx + 48.0f, g_688dcc + 30.0f, 5, lo);
    FUN_42ca60(7);
    FUN_42cc60(1.0f, 1.0f);
    FUN_42ccb0(5);
    char name[5];
    int ny;
    if (g_780258 == 7)
    {
        int s = FUN_466d20(1);
        if (!s)
            return;
        name[4] = 0;
        FUN_4b1f40(name, (void *)s, 4);
        ny = (int)(g_688dd0 + 24.0f);
        px += 0x20;
    }
    else
    {
        name[4] = 0;
        FUN_4b1f40(name, g_84481c_names[idx].text, 4);
        ny = (int)g_688dd0;
    }
    FUN_4b9200(name, px, ny, 0xf);
}

// NONMATCHING: 0.77: follows FUN_4bddb0's convention (id in edi)
void FUN_4be020()
{
    if (FUN_450670() <= 0)
        return;
    if (g_844894 & 4)
    {
        CALL_B(0, 0x2c0032, 0, &g_8446b0);
        if (g_8448a6)
            CALL_B(1, 0x2c0036, 1, &g_8446d4);
        return;
    }
    if (g_844894 & 1)
        CALL_B(0, 0x2c0034, 0, &g_8446b0);
    if (g_844894 & 2)
        CALL_B(1, 0x2c0035, 0, &g_8446b0);
}
KEEP_FUNCTION(FUN_4be020)
