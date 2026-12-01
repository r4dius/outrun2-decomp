// Best time record lookup for the record boards (FUN_51d0f0).
#include "matching.h"
#include <string.h>

struct Rec_m3rc
{
    int time;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    char b18;
    char b19;
    char name[16];
    char pad2a[2];
};

struct Packed_m3rc
{
    unsigned int q0;
    int q1;
    unsigned int q2;
    int q3;
};

struct T20_m3rc
{
    char name[16];
    unsigned char b10;
    unsigned char b11;
    char pad12[2];
    int time;
    int x;
    unsigned char flags;
    char pad1d[3];
};

struct T30_m3rc
{
    char name[16];
    unsigned char b10;
    unsigned char b11;
    char pad12[2];
    int time;
    char pad18[0x2c - 0x18];
    unsigned char flags;
    char pad2d[3];
};

struct T1c_m3rc
{
    char name[16];
    unsigned char b10;
    char pad11[3];
    int time;
    unsigned char flags;
    char pad19[3];
};

struct T58_m3rc
{
    char name[16];
    unsigned char b10;
    char pad11[3];
    int time;
    char pad18[0x54 - 0x18];
    unsigned char flags;
    char pad55[3];
};

struct Opt_m3rc
{
    char pad0[0x208];
    unsigned int diff;
};

struct Game_m3rc
{
    Opt_m3rc *FUN_535ef0();
};

struct Tables_m3rc
{
    char pad0[0x4];
    T20_m3rc t20a[100];
    T20_m3rc t20b[20];
    T20_m3rc t20c[100];
    T20_m3rc t20d[100];
    T30_m3rc t30a[200];
    T1c_m3rc t1ca[620];
    T58_m3rc t58[40];
    T30_m3rc t30b[200];
    T1c_m3rc t1cb[409];
};

extern Tables_m3rc g_7b17f8_tab;
extern char g_84b0f6;

extern char g_85b318;
extern char g_85b324;
extern int g_85b31c;
extern int g_85b320;

Game_m3rc *FUN_4035f0();
Packed_m3rc FUN_4f3910(int, int, int);
Packed_m3rc FUN_4f3810(int, int, int);
Packed_m3rc FUN_4f3870(int, int, int, int, int);

// NONMATCHING: 0.66: the EXE places the shared copy-out epilogue after the first case and reloads the record fields in case 0/1 where ours keeps them in registers
Rec_m3rc FUN_51d0f0(short net, short kind, short a3, short a4, short a5, short a6)
{
    Rec_m3rc r;
    if (net)
        return r;
    if (!g_84b0f6)
    {
        char d;
        switch (kind)
        {
        case 2:
            if (!g_85b318)
            {
                int ti = (a3 * 5 + a5) * 10 + a6;
                r.time = g_7b17f8_tab.t20a[ti].time;
                r.fc = g_7b17f8_tab.t20a[ti].x;
                r.b18 = g_7b17f8_tab.t20a[ti].flags & 1;
                r.b19 = (g_7b17f8_tab.t20a[ti].flags >> 1) & 1;
                r.f8 = g_7b17f8_tab.t20a[ti].flags >> 2;
                strncpy(r.name, g_7b17f8_tab.t20a[ti].name, 16);
                r.f14 = g_7b17f8_tab.t20a[ti].b10;
                r.f4 = g_7b17f8_tab.t20a[ti].b11;
            }
            else
            {
#define R_m3rc g_7b17f8_tab.t20b[(FUN_4035f0()->FUN_535ef0()->diff & 3) * 10 + a6]
                r.time = R_m3rc.time;
                r.fc = R_m3rc.x;
                r.b18 = R_m3rc.flags & 1;
                r.b19 = (R_m3rc.flags >> 1) & 1;
                r.f8 = R_m3rc.flags >> 2;
                strncpy(r.name, R_m3rc.name, 16);
                r.f14 = R_m3rc.b10;
#undef R_m3rc
                r.f4 = 0;
            }
            break;
        case 0:
            if (!a4)
            {
                if (!g_85b318)
                {
                    int ti = (char)((char)(((char)FUN_4035f0()->FUN_535ef0()->diff & 3) + g_85b324 * 2) * 5 + a5) * 10 + a6;
                    r.time = g_7b17f8_tab.t30a[ti].time;
                    r.fc = g_7b17f8_tab.t30a[ti].time;
                    r.b18 = g_7b17f8_tab.t30a[ti].flags & 1;
                    r.b19 = (g_7b17f8_tab.t30a[ti].flags >> 1) & 1;
                    r.f8 = g_7b17f8_tab.t30a[ti].flags >> 2;
                    strncpy(r.name, g_7b17f8_tab.t30a[ti].name, 16);
                    r.f14 = g_7b17f8_tab.t30a[ti].b10;
                    r.f4 = g_7b17f8_tab.t30a[ti].b11;
                }
                else
                {
                    int i = (a3 + g_85b324 * 2) * 10 + a6;
                    r.time = g_7b17f8_tab.t58[i].time;
                    r.fc = g_7b17f8_tab.t58[i].time;
                    r.b18 = g_7b17f8_tab.t58[i].flags & 1;
                    r.b19 = (g_7b17f8_tab.t58[i].flags >> 1) & 1;
                    r.f8 = g_7b17f8_tab.t58[i].flags >> 2;
                    strncpy(r.name, g_7b17f8_tab.t58[i].name, 16);
                    r.f14 = g_7b17f8_tab.t58[i].b10;
                    r.f4 = 0;
                }
            }
            else
            {
                int ti = (char)((char)(((char)FUN_4035f0()->FUN_535ef0()->diff & 3) + g_85b324 * 2) * 15 + a5) * 10 + a6;
                r.time = g_7b17f8_tab.t1ca[ti].time;
                r.fc = g_7b17f8_tab.t1ca[ti].time;
                r.b18 = g_7b17f8_tab.t1ca[ti].flags & 1;
                r.b19 = (g_7b17f8_tab.t1ca[ti].flags >> 1) & 1;
                r.f8 = g_7b17f8_tab.t1ca[ti].flags >> 2;
                strncpy(r.name, g_7b17f8_tab.t1ca[ti].name, 16);
                r.f14 = g_7b17f8_tab.t1ca[ti].b10;
                r.f4 = 0;
            }
            break;
        case 1:
            d = (char)FUN_4035f0()->FUN_535ef0()->diff & 3;
            if (!a4)
            {
                int ti = (char)((char)(d + g_85b324 * 2) * 5 + a5) * 10 + a6;
                r.time = g_7b17f8_tab.t30b[ti].time;
                r.fc = g_7b17f8_tab.t30b[ti].time;
                r.b18 = g_7b17f8_tab.t30b[ti].flags & 1;
                r.b19 = (g_7b17f8_tab.t30b[ti].flags >> 1) & 1;
                r.f8 = g_7b17f8_tab.t30b[ti].flags >> 2;
                strncpy(r.name, g_7b17f8_tab.t30b[ti].name, 16);
                r.f14 = g_7b17f8_tab.t30b[ti].b10;
                r.f4 = g_7b17f8_tab.t30b[ti].b11;
            }
            else
            {
                int ti = (char)((char)(d + g_85b324 * 2) * 15 + a5) * 10 + a6;
                r.time = g_7b17f8_tab.t1cb[ti].time;
                r.fc = g_7b17f8_tab.t1cb[ti].time;
                r.b18 = g_7b17f8_tab.t1cb[ti].flags & 1;
                r.b19 = (g_7b17f8_tab.t1cb[ti].flags >> 1) & 1;
                r.f8 = g_7b17f8_tab.t1cb[ti].flags >> 2;
                strncpy(r.name, g_7b17f8_tab.t1cb[ti].name, 16);
                r.f14 = g_7b17f8_tab.t1cb[ti].b10;
                r.f4 = 0;
            }
            break;
        case 3:
        {
            int ti = (a3 * 5 + a5) * 10 + a6;
            r.time = g_7b17f8_tab.t20c[ti].time;
            r.fc = g_7b17f8_tab.t20c[ti].x;
            r.b18 = g_7b17f8_tab.t20c[ti].flags & 1;
            r.b19 = (g_7b17f8_tab.t20c[ti].flags >> 1) & 1;
            r.f8 = g_7b17f8_tab.t20c[ti].flags >> 2;
            strncpy(r.name, g_7b17f8_tab.t20c[ti].name, 16);
            r.f14 = g_7b17f8_tab.t20c[ti].b10;
            r.f4 = g_7b17f8_tab.t20c[ti].b11;
            break;
        }
        case 4:
        {
            int ti = (a3 * 5 + a5) * 10 + a6;
            r.time = g_7b17f8_tab.t20d[ti].time;
            r.fc = g_7b17f8_tab.t20d[ti].x;
            r.b18 = g_7b17f8_tab.t20d[ti].flags & 1;
            r.b19 = (g_7b17f8_tab.t20d[ti].flags >> 1) & 1;
            r.f8 = g_7b17f8_tab.t20d[ti].flags >> 2;
            strncpy(r.name, g_7b17f8_tab.t20d[ti].name, 16);
            r.f14 = g_7b17f8_tab.t20d[ti].b10;
            r.f4 = g_7b17f8_tab.t20d[ti].b11;
            break;
        }
        default:
            return r;
        }
        r.f10 = 0;
        return r;
    }
    Packed_m3rc q;
    switch (kind)
    {
    case 3:
        if (!(FUN_4035f0()->FUN_535ef0()->diff & 3))
            q = FUN_4f3910(1, a5, a6);
        else
            q = FUN_4f3910(0, a5, a6);
        break;
    case 2:
        if (!g_85b318)
        {
            if (!(FUN_4035f0()->FUN_535ef0()->diff & 3))
                q = FUN_4f3810(1, a5, a6);
            else
                q = FUN_4f3810(0, a5, a6);
        }
        else if ((FUN_4035f0()->FUN_535ef0()->diff & 3) == 1)
            q = FUN_4f3810(2, a5, a6);
        else
            q = FUN_4f3810(3, a5, a6);
        break;
    case 0:
        if (!g_85b318)
        {
            if ((FUN_4035f0()->FUN_535ef0()->diff & 3) == 1)
                q = FUN_4f3870(0, g_85b31c, g_85b320, a5, a6);
            else
                q = FUN_4f3870(1, g_85b31c, g_85b320, a5, a6);
        }
        else if ((FUN_4035f0()->FUN_535ef0()->diff & 3) == 1)
            q = FUN_4f3870(2, g_85b31c, g_85b320, a5, a6);
        else
            q = FUN_4f3870(3, g_85b31c, g_85b320, a5, a6);
        break;
    }
    r.time = q.q0 & 0xffffff;
    r.fc = q.q1;
    r.f8 = q.q0 >> 28;
    r.b19 = (q.q2 >> 18) & 1;
    r.b18 = (q.q2 >> 17) & 1;
    strncpy(r.name, (char *)&q.q3, 4);
    r.name[4] = 0;
    r.f14 = (q.q2 >> 12) & 0x1f;
    r.f4 = (q.q0 >> 24) & 0xf;
    if (kind == 3)
    {
        r.f10 = q.q2 & 0xfff;
        r.time = q.q2 & 0xfff;
        return r;
    }
    r.f10 = 0;
    return r;
}
KEEP_FUNCTION(FUN_51d0f0)
