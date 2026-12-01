// Game functions from 0x482f20 upwards (third batch).
#include "matching.h"
#include <math.h>
#include <string.h>

// NONMATCHING: register allocation: the EXE pushes esi/edi after strlen and copies through ebp
void FUN_4b07b0(char *s, const char *drop)
{
    char buf[16];
    char c[2];
    char *d;
    int i;
    int len = strlen(s);
    buf[0] = 0;
    d = buf;
    for (i = 0; i <= len; i++)
    {
        c[0] = s[i];
        c[1] = 0;
        if (!strstr(drop, c))
        {
            *d++ = s[i];
            *d = 0;
        }
    }
    strcpy(s, buf);
}

// NONMATCHING: register allocation of the backward copy loop
void FUN_4b08c0(char *s, const char *drop)
{
    char c[4];
    char buf[16];
    int kept = 0;
    int i = strlen(s);
    buf[0] = 0;
    for (; i >= 0; i--)
    {
        c[0] = s[i];
        c[1] = 0;
        if (!kept && strstr(drop, c))
        {
            buf[i] = 0;
        }
        else
        {
            buf[i] = s[i];
            kept = 1;
        }
    }
    strcpy(s, buf);
}
KEEP_FUNCTION(FUN_4b08c0)

extern int g_836d0c;
extern int g_836d08;
int FUN_4b0960();
int FUN_43fa90();
void FUN_43f8c0(int);
int FUN_42df90();
int FUN_4299a0();
void FUN_440110(int, int);
void FUN_4b7630();
int FUN_43f980();
void FUN_43f990(int);

void FUN_49aa60()
{
    switch (g_836d0c)
    {
    case 1:
        if (!FUN_4b0960())
            break;
        g_836d08++;
    case 2:
        if (FUN_43fa90())
            FUN_43f8c0(0x1b);
        break;
    case 0:
        if (FUN_42df90() && FUN_4299a0())
        {
            FUN_440110(0x189, 0x16);
            FUN_440110(0x17f, 0x17);
            FUN_4b7630();
            g_836d0c++;
        }
        break;
    }
    if (FUN_43f980())
        FUN_43f990(0x1d);
}
KEEP_FUNCTION(FUN_49aa60)

extern char g_655b59;
extern char g_830364;
extern char g_830374;
extern char g_83036d;
extern char g_83036c;
extern int g_830368;
extern int g_83037c;
extern int g_830380;
void FUN_401050();
void FUN_49fa60();
void FUN_45a840();
void FUN_4276b0();
void FUN_44da00(int, int);
void FUN_4518c0();

void FUN_48b210()
{
    g_655b59 = -1;
    g_830364 = -1;
    g_830374 = -1;
    g_83036d = -1;
    g_83036c = -1;
    g_830368 = 0;
    FUN_401050();
    FUN_49fa60();
    g_83037c = 0;
    g_830380 = 0;
    g_655b59 = -1;
    g_830364 = -1;
    g_830374 = -1;
    g_83036d = -1;
    g_83036c = -1;
    FUN_45a840();
    FUN_4276b0();
    FUN_44da00(0, 0);
    FUN_4518c0();
}
KEEP_FUNCTION(FUN_48b210)

struct Game_m5a
{
    char pad0[0x518];
    int f518;
};
Game_m5a *FUN_4035f0_m5a();
int FUN_453720(int);
extern int g_844950;
extern char g_844940;
extern int g_8449f4;

struct Sel_4c1f10
{
    char pad0[8];
    unsigned char f8lo : 2;
    unsigned char f8hi : 6;
    char pad9;
    unsigned char fa;
    char padb[5];
    short f10;
    short f12;
    char pad14[5];
    char f19;
    char f1a;
    char pad1b[4];
    char f1f;
    char pad20[2];
    char f22;
    char pad23[0x1b];
    char f3e;
};

// NONMATCHING: the EXE clears the low bits of +8 in memory and keeps a zero register for the else block
void FUN_4c1f10(Sel_4c1f10 *s)
{
    s->f8lo = 0;
    s->fa &= 0xfc;
    g_844950 = 0;
    s->f1f = -1;
    s->f22 = -1;
    s->f10 = 600;
    s->f12 = 60;
    if (FUN_4035f0_m5a()->f518 <= 0 && FUN_453720(0) > 100)
        goto one;
    s->f3e = 0;
    s->f19 = 0;
    s->f1a = 0;
    g_844940 = 0;
    g_8449f4 = 3;
    return;
one:
    s->f3e = 1;
    s->f19 = 1;
    s->f1a = 1;
    g_844940 = 0;
    g_8449f4 = 3;
}
KEEP_FUNCTION(FUN_4c1f10)

struct Snd_65f0c0
{
    void FUN_4940d0();
    void FUN_493de0(int, int, int, int);
    void FUN_493e50();
};
extern Snd_65f0c0 g_65f0c0;
extern int g_7d68d8;

struct Mode_4db1e0
{
    char pad0[0x26161];
    char f26161;
    char pad26162[0x27140 - 0x26162];
    char f27140;

    void FUN_4db1e0(int, int);
};

void Mode_4db1e0::FUN_4db1e0(int a, int b)
{
    g_65f0c0.FUN_4940d0();
    char m = f26161;
    if (m == 0)
        g_65f0c0.FUN_493de0(0xe7, 1, a + 1, b);
    else if (m == 5)
        g_65f0c0.FUN_493de0(0xe7, 4, a + 1, b);
    else if (m == 4)
        g_65f0c0.FUN_493de0(0xe7, 2, a + 1, b);
    else if (m == 6)
        g_65f0c0.FUN_493de0(0xe7, 3, a + 1, b);
    f27140 = 1;
    g_7d68d8 = 0x1c;
    g_65f0c0.FUN_493e50();
}
KEEP_METHOD(void, Mode_4db1e0, FUN_4db1e0, (int, int))

struct Cam_483c10
{
    char pad0[0xa0];
    float fa0;
    float fa4;
    char pada8[4];
    float fac;
};
extern float g_740c90;
extern float g_740c8c;
float FUN_449320(float);
float FUN_449350(float);

void FUN_483c10(Cam_483c10 *c)
{
    c->fa0 = FUN_449350(FUN_449320(c->fac * 0.5f) * (g_740c90 / g_740c8c)) * 2.0f;
    float u = tanf(c->fac * 0.5f) * (g_740c8c / g_740c90) * 0.75f;
    float w = g_740c90 / g_740c8c * u;
    c->fa4 = atanf(u) * 2.0f;
    c->fa0 = atanf(w) * 2.0f;
}
KEEP_FUNCTION(FUN_483c10)
