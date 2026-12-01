// Game functions from 0x4b99e0 upwards (fiftieth batch).
#include "matching.h"
#include <stdio.h>

struct Stats_m3ax
{
    char pad0[0x74];
    char done;
    char pad75[0x98 - 0x75];
    int score;
};
Stats_m3ax *FUN_47da80();
int FUN_495800();
extern char g_5c6ff4[];
extern int g_688d60;
extern int g_688d64;
void FUN_42d280(int, int, int, int, float, int);
void FUN_4ba9d0(int, int, int, const char *, int, float);

void FUN_4bd340()
{
    char buf[0xc];
    bool flag = false;
    Stats_m3ax *s = FUN_47da80();
    if (s)
        flag = s->done == 0;
    int laps = (FUN_495800() + 5) / 6;
    sprintf(buf, g_5c6ff4, laps);
    FUN_42d280(0x2c019e, 0x1e1, 0x36, 0, 4.0f, -1);
    if (flag)
        FUN_4ba9d0(13, 0x227, 0x49, buf, 9, 1.0f);
    else
        FUN_4ba9d0(1, 0x227, 0x49, buf, 9, 1.0f);
    if (s)
    {
        laps = (s->score + 5) / 6;
        sprintf(buf, g_5c6ff4, laps);
        FUN_42d280(0x2c019e, 0x1e1, 0x54, 0, 4.0f, -1);
        if (!flag)
            FUN_4ba9d0(13, 0x227, 0x67, buf, 9, 1.0f);
        else
            FUN_4ba9d0(1, 0x227, 0x67, buf, 9, 1.0f);
        FUN_42d280(0x2c027b, g_688d60 + 0x1f5, g_688d64 + 0x67, 0, 4.0f, -1);
    }
}
KEEP_FUNCTION(FUN_4bd340)

struct Game_m3ax_4035f0
{
    void FUN_4413f0(int);
};
Game_m3ax_4035f0 *FUN_4035f0();
int FUN_416380();
void FUN_4040f0();
void FUN_414790(int);
void FUN_4285a0(int);
int FUN_4536c0(int);
int FUN_4536f0(int);
void FUN_492690(int, const char *, int, int);
void FUN_4249f0(int);
const char *FUN_465eb0(int);

struct Screen_4c5210
{
    int f0;
    int next;
    char pad8[0x740 - 8];
    int phase;
    int sound;
    char pad748[9];
    char toggle;
    char pad752[2];
    int delay;

    int FUN_4c5210();
};

int Screen_4c5210::FUN_4c5210()
{
    switch (phase)
    {
    case 2:
        next = FUN_416380();
        FUN_4040f0();
        return 1;
    case 1:
        if (!delay)
        {
            if (FUN_4536c0(1) || FUN_4536c0(4))
            {
                FUN_4285a0(sound);
                FUN_414790(-1);
                phase = 2;
                FUN_4035f0()->FUN_4413f0(1);
                FUN_4249f0(0x40);
                return 0;
            }
            if (FUN_4536f0(2) || FUN_4536f0(8))
            {
                const char *msg = FUN_465eb0(0x4b3);
                FUN_492690(0x17, msg, -1, 10);
                next = 0x2e;
                FUN_4249f0(0);
                return 4;
            }
        }
        else if (--delay == 0)
        {
            toggle = !toggle;
            phase = 0;
        }
        return 0;
    case 0:
        FUN_414790(1);
        phase = 1;
        FUN_4035f0()->FUN_4413f0(0);
        delay = 0;
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4c5210, FUN_4c5210, ())

struct Menu_m3ax_48d970
{
    void FUN_48d970(const char *, int, int, int, int, int, int, int);
    void FUN_48e260(float, float);
    void FUN_48e2a0(int);
    void FUN_48e390(int);
};

struct Cursor_m3ax_446340
{
    void FUN_446340(const char *, int, int, float, float, int);
    void FUN_446430(int);
};

struct Text_m3ax_48d0c0
{
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    void FUN_48cbe0(const char *);
};
extern char g_5cbf10[];
extern char g_5cc118[];
extern char g_6255d5[];
extern float g_692bc4;
extern float g_692bc8;
extern int g_692b2c;
extern int g_692b30;
extern signed char g_7c24cb;
extern int g_692b28;
extern int g_692c10;
extern int g_692c34;
extern int g_692c3c;
extern int g_692c40;

struct Screen_4d7780
{
    char pad0[0x34];
    Menu_m3ax_48d970 menu;
    char pad35[0x73c - 0x35];
    Cursor_m3ax_446340 cursor;
    char pad73d[0x9ac - 0x73d];
    int f9ac;
    char pad9b0[0x9bc - 0x9b0];
    Text_m3ax_48d0c0 text;

    bool FUN_4d7780();
};

bool Screen_4d7780::FUN_4d7780()
{
    int i;
    menu.FUN_48d970(g_5cbf10, 1, 2, 1, 0, 0x60, 0, 0);
    menu.FUN_48e260(g_692bc4, g_692bc8);
    menu.FUN_48e2a0(g_692b2c);
    for (i = 0x13; i <= 0x14; i++)
        menu.FUN_48e390(i);
    cursor.FUN_446340(g_5cc118, 1, 9, g_692bc4 + 68.0f, g_692bc8 + 16.0f, g_692b30);
    cursor.FUN_446430(g_7c24cb);
    f9ac++;
    text.FUN_48d0c0(g_6255d5, g_6255d5, 2, (float)g_692c40, (float)g_692c10, (float)g_692c3c, (float)g_692c34, g_692b28, 0);
    text.FUN_48cbe0(FUN_465eb0(0x296));
    return true;
}
KEEP_METHOD(bool, Screen_4d7780, FUN_4d7780, ())
