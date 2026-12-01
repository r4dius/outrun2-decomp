// Game functions from 0x4b99e0 upwards (thirty-fifth batch).
#include "matching.h"
#include <stdio.h>

extern char g_5c7024[];
void FUN_450650(int *, int *);
void FUN_428980(int, int, int);
void FUN_429530(int, float, float, int, int);
void FUN_4ba9d0(int, int, int, const char *, int, float);

struct Clock_m3ai
{
    unsigned short hours;
    unsigned short days;
    unsigned short minutes;
    unsigned short seconds;
};

struct Time_m3ai_844848
{
    int used;
    Clock_m3ai clock;
    char padc[4];
};
extern Time_m3ai_844848 g_844848[];

// NONMATCHING: EXE loads the four clock words into registers before the compare
void FUN_4be150()
{
    float x;
    int count;
    int unused;
    int sounds[4];
    char buf[0x20];
    int i;
    int y;
    sounds[0] = 0x2c004a;
    sounds[1] = 0x2c0047;
    sounds[2] = 0x2c0048;
    sounds[3] = 0x2c0049;
    FUN_450650(&unused, &count);
    i = 0;
    y = 0x14c;
    x = 0.0f;
    if (count >= 0)
    {
        do
        {
            if (g_844848[i].used)
            {
                FUN_428980(sounds[i], 5, 0);
                FUN_429530(0x2c004b, 0.0f, x, 5, 1);
                unsigned short h = g_844848[i].clock.hours;
                unsigned short d = g_844848[i].clock.days;
                unsigned short m = g_844848[i].clock.minutes;
                unsigned short s = g_844848[i].clock.seconds;
                if (h > 0 || d > 0)
                {
                    m = 0x3b;
                    s = 0x3e7;
                }
                sprintf(buf, g_5c7024, m, s);
                FUN_4ba9d0(9, 0x1d7, y, buf, 9, 1.0f);
            }
            x = 17.0f + x;
            i++;
            y += 0x11;
        } while (i <= count);
    }
}
KEEP_FUNCTION(FUN_4be150)

struct Choice_m3ai_48dda0
{
    int value;
    void FUN_48dda0();
    void FUN_48dc10(int);
    void FUN_48dc60(int);
};

struct Cursor_m3ai_4467a0
{
    void FUN_4467a0();
    void FUN_446930();
    void FUN_4468a0();
};

struct Screen_4d3f80
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    char pad4[0x37c - 4];
    int f37c;
    Choice_m3ai_48dda0 choice;
    char pad384[0x9d8 - 0x384];
    Cursor_m3ai_4467a0 cursor;

    int FUN_4d3f80();
};

int Screen_4d3f80::FUN_4d3f80()
{
    choice.FUN_48dda0();
    cursor.FUN_4467a0();
    switch (v5(1))
    {
    case 0:
        switch (choice.value)
        {
        case 0:
            f37c = 3;
            return 1;
        case 1:
            f37c = 6;
            return 1;
        case 3:
            f37c = 9;
            return 1;
        case 4:
            f37c = 0xc;
            return 1;
        case 2:
            f37c = 0xf;
        }
        return 1;
    case 1:
        f37c++;
        return 2;
    case 2:
        choice.FUN_48dc10(0);
        cursor.FUN_446930();
        return 0;
    case 4:
        choice.FUN_48dc60(0);
        cursor.FUN_4468a0();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4d3f80, FUN_4d3f80, ())

struct Text_m3ai_48ca90
{
    int FUN_48ca90();
    float FUN_48cae0();
    float FUN_48cad0(float);
};

struct List_m3ai_4ecfb0
{
    void FUN_4eda60();
    void FUN_4ecfb0(char *, float, int, int, int);
    void FUN_4ed880(float);
    void FUN_4ed8a0(float);
    void FUN_4ed8c0(int);
    void FUN_4ed9b0(int, int);
    void FUN_4ed300(int);
    void FUN_4ed160(const char *, int);
    void FUN_4ed360(int);
};
extern char g_696f58[];
extern int g_696fe8;
extern char g_659952[][16];

struct Screen_4ded80
{
    char pad0[0x34];
    int count;
    List_m3ai_4ecfb0 list;
    char pad39[3];
    int f3c;
    char pad40[0x4d - 0x40];
    char b4d;
    char pad4e[0x64 - 0x4e];
    int f64;
    char pad68[0x500 - 0x68];
    Text_m3ai_48ca90 text;

    void FUN_4ded80();
};

void Screen_4ded80::FUN_4ded80()
{
    int i;
    list.FUN_4eda60();
    list.FUN_4ecfb0(g_696f58, (float)text.FUN_48ca90(), 1, 1, g_696fe8);
    list.FUN_4ed880(17.0f);
    list.FUN_4ed8a0(text.FUN_48cad0(text.FUN_48cae0() + 6.0f));
    list.FUN_4ed8c0(9);
    f64 = -40;
    b4d = 1;
    list.FUN_4ed9b0(0, 0);
    if (count > 0)
    {
        list.FUN_4ed9b0(1, 0);
        list.FUN_4ed300(1);
        for (i = 0; i < count; i++)
            list.FUN_4ed160(g_659952[i], 0x1e);
    }
    list.FUN_4ed9b0(2, 0);
    if (count >= 8)
        list.FUN_4ed360(f3c - 1);
    list.FUN_4ed9b0(8, 0);
    list.FUN_4ed9b0(3, 0);
    if (count == 0)
        list.FUN_4ed360(f3c - 1);
}
KEEP_METHOD(void, Screen_4ded80, FUN_4ded80, ())
