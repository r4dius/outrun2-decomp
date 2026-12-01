// Race result screen setup (fills the result board globals).
#include "matching.h"

struct Course_m3rs
{
    int a;
    int b;
    int pad[2];
};

struct Board_m3rs
{
    int score;
    int time;
    int laps;
    int f6a4;
    short f6a8;
    char rank;
    char trans;
    char mirror;
    char pad15[0x18 - 0x15];
    int car2;
    char pad1c[0x34 - 0x1c];
    int f6cc;
    char pad38[0x3c - 0x38];
    int mode2;
    int pos;
    int car;
    int who;
    int f6e4;
    char pad50[0x54 - 0x50];
    int mode;
    int place;
    int f6f4;
    int f6f8;
    int f6fc;
    int f700;
    int f704;
    int kind;
    int course;
    int h[4];
    int bits;
    int f724;
    int done[15];
    int name[15];
    int tag[15];
    int count;
    int bits2;
    int f7e4;
    int trans2;
    int mirror2;
    int f7f0;
    char pad15c[0x160 - 0x15c];
    int f7f8;
    int f7fc;
    int f800;
    int none;
};

extern Board_m3rs g_842698;

int FUN_450320();
int FUN_450560(int);
int FUN_44dc50(int);
int FUN_428320(int, int, int);
int FUN_428460(int, int, int, int, int);
int FUN_4b99d0(int);
char FUN_48b140();
int FUN_451180(int);
char FUN_48b180();
char FUN_48b1a0();
void FUN_47ee70(int *);
int FUN_451350(int);
int FUN_450250(int, int);
int FUN_45b830();
int FUN_45b840();
void FUN_4249f0(int);

extern int g_780258;
extern int g_78024c;
extern int g_799d18;
extern const int g_5c62ac[][2][2];
extern const int g_5c636c;
extern const short g_5c6370;
extern int g_8422a8;
extern int g_8422a4;
extern int g_8423b0;
extern const int g_5c633c;
extern const char g_5c6340;
extern int g_8423b4;
extern char g_8423b8;
extern Course_m3rs g_5c5d18[][6];

static __forceinline int Bits_m3rs(int n)
{
    switch (n)
    {
    case 0: return 10;
    case 1: case 2: case 4: case 8: return 11;
    case 3: case 5: case 6: case 9: case 10: case 12: return 12;
    case 7: case 11: case 13: case 14: return 13;
    case 15: return 14;
    }
    return 15;
}

int FUN_45b840_o();
// NONMATCHING: the EXE evaluates the bit-count switch twice (ours shares one) and keeps 0 in edi
void FUN_4b2f00()
{
    int car = FUN_450320();
    if (car >= 0x10)
        car = 0;
    int mode = g_780258;
    int who = FUN_44dc50(FUN_450560(4));
    g_842698.f7f8 = 0x36000b;
    g_842698.none = 0;
    FUN_428320(0x37000d, 0, 0);
    g_842698.f6f4 = -1;
    g_842698.mode = mode;
    g_842698.who = who;
    g_842698.kind = g_78024c;
    g_842698.bits2 = Bits_m3rs(car) - 10;
    g_842698.f7e4 = 0;
    g_842698.f7f0 = 0;
    g_842698.h[0] = -1;
    g_842698.h[1] = -1;
    g_842698.h[2] = -1;
    g_842698.h[3] = -1;
    g_842698.bits = Bits_m3rs(car) - 10;
    g_842698.f724 = -1;
    g_842698.f6e4 = 0x78;
    int score = FUN_4b99d0(g_799d18);
    int rank = FUN_48b140();
    int time = FUN_451180(0);
    char trans = FUN_48b180();
    char mirror = FUN_48b1a0();
    if (mirror < 0)
        mirror = 0;
    g_842698.mirror2 = mirror;
    g_842698.trans2 = trans;
    g_842698.course = g_5c62ac[g_842698.mode][mirror][trans];
    g_842698.pos = -1;
    g_842698.car = car;
    int any = 0;
    FUN_47ee70(g_842698.done);
    g_842698.count = 0;
    if (g_842698.kind == 2 || g_842698.kind == 3)
    {
        for (int i = 0; i <= 15; i++)
        {
            if (g_842698.done[i] == 0)
            {
                any = 1;
                g_842698.name[g_842698.count] = FUN_44dc50(i);
                g_842698.tag[g_842698.count] = 2;
                g_842698.count++;
            }
        }
    }
    else
    {
        int prev;
        for (int i = 0; i <= 4; i++)
        {
            int r = FUN_451350(i);
            int key = i ? prev : 0;
            prev = FUN_450250(key, r);
            if (g_842698.done[i] == 0)
            {
                any = 1;
                g_842698.name[g_842698.count] = FUN_44dc50(key);
                if (i == 4)
                    g_842698.tag[g_842698.count] = 2;
                else if (r == 1)
                    g_842698.tag[g_842698.count] = 0;
                else
                    if (r == 0)
                        g_842698.tag[g_842698.count] = 1;
                    else
                        g_842698.tag[g_842698.count] = -1;
                g_842698.count++;
            }
        }
    }
    if (!any)
    {
        g_842698.none = 1;
        return;
    }
    g_842698.f6a4 = g_5c636c;
    g_842698.f704 = 5;
    g_842698.f700 = 0x370004;
    g_842698.f6a8 = g_5c6370;
    g_842698.rank = (char)rank;
    g_842698.score = score;
    if (mode == 2)
        g_842698.laps = (short)(FUN_45b830() / FUN_45b840_o());
    else
        g_842698.laps = 0;
    g_842698.time = time;
    g_842698.mirror = mirror;
    g_842698.f6cc = -1;
    g_842698.car2 = car;
    g_842698.trans = trans;
    g_842698.mode2 = mode;
    int pos = g_842698.pos;
    int p;
    if (pos >= 0 && pos < 5)
        p = 0;
    else if (pos > 5)
        p = 5;
    else if (pos < 0)
        p = 6;
    else
        p = pos - 3;
    g_842698.f6fc = -1;
    g_8422a8 = -1;
    g_842698.place = p;
    g_842698.f6f8 = 0;
    g_8422a4 = 0;
    g_8423b0 = 0;
    g_8423b4 = g_5c633c;
    g_8423b8 = g_5c6340;
    g_842698.f7fc = 0;
    g_842698.f800 = 0;
    FUN_4249f0(0x158);
    Course_m3rs *c = &g_5c5d18[g_842698.kind][g_842698.course];
    if (g_842698.kind == 2 || g_842698.kind == 3)
    {
        if (g_842698.f7e4 == 0 && g_842698.h[1] < 0)
            g_842698.h[1] = FUN_428460(c->b, 4, 1, 0, 0x1e);
        if (g_842698.h[0] < 0)
            g_842698.h[0] = FUN_428460(c->a, 4, 1, 0, 0x14);
    }
    else
    {
        if (g_842698.h[1] < 0)
            g_842698.h[1] = FUN_428460(c->b, 4, 1, 0, 0x1e);
        if (g_842698.h[0] < 0)
            g_842698.h[0] = FUN_428320(c->a, 4, 1);
    }
}

KEEP_FUNCTION(FUN_4b2f00)
