// Race HUD update for every game variant.
#include "matching.h"
#include <stdio.h>

struct Car_4beb00;
struct Car_4b99e0;
struct Car_4b9b40;
struct Rank_4be270;
struct Car_4bb890;
struct Obj_4bb970;
struct Car_4bd480;
struct Car_4b8f30;
struct Car_4b9010;
struct Car_4ba070;

extern int g_8447f8;
extern int g_78026c;
extern Car_4beb00 *g_799d18_car;
extern int g_842c10;
extern int g_780258;
extern int g_8446ec;
extern int g_8446d0;
extern int g_80fb14;
extern int g_844700;

void FUN_46ed20();
void FUN_429530(int id, float x, float y, int a, int b);
void FUN_4bd480(Car_4bd480 *car);
void FUN_4bd900();
void FUN_4bad20(Car_4beb00 *car);
void FUN_4bb890(Car_4bb890 *c);
void FUN_4bb640();
void FUN_45b790();
void FUN_4bcd50();
void FUN_462cd0();
void FUN_4be4b0(Car_4beb00 *car);
bool FUN_48b310();
bool FUN_48b350();
void FUN_4bb970(Obj_4bb970 *o);
int FUN_456d50();
char FUN_4957f0();
int FUN_495b20();
struct Car_4b9d80;
void FUN_4b9d80(Car_4b9d80 *car);
void FUN_4bb300();
void FUN_4b99e0(Car_4b99e0 *c0);
void FUN_456540();
void FUN_46c220();
int FUN_46c500();
void FUN_4be270(Rank_4be270 *o);
void FUN_4b9b40(Car_4b9b40 *c);
void FUN_4bd340();
void FUN_4b8f30(Car_4b8f30 *c);
void FUN_4b9010(Car_4b9010 *c);
void FUN_4b9100();
void FUN_4b9450();
void FUN_4ba070(Car_4ba070 *c);
void FUN_4bd0a0();
void FUN_4b9630();
void FUN_4bda30();
void FUN_4285a0(int index);

struct Car_4bd230
{
    char pad0[6];
    unsigned char flags6;
    char pad7[0x159];
    int f160;
    char pad164[0x60];
    float speed1c4;
    char pad1c8[0x30];
    float speed1f8;
    char pad1fc[0x48];
    int state244;
    char pad248[0xb5c];
    char boost;
    char pad_da5[0xbf];
    float limit;
    float speed;
};

struct Lap_4bd230
{
    char pad0[0x98];
    int time;
};

int FUN_495800();
Lap_4bd230 *FUN_47da80();
void FUN_4bc990(int a, int b, int c, const char *text);
void FUN_4ba9d0(int font, int x, int y, const char *text, int colour, float alpha);
void FUN_42d280(int id, int x, int y, unsigned char flags, float scale, int extra);
int FUN_428320(int id, int pool, int f10);
void FUN_428800(int index, float v);
extern const char g_5c20f4[];
extern const char g_5c63a0[];
extern const char g_5b0334[];
extern int g_688d60;
extern int g_688d64;
extern int g_7c24bc;
extern int g_844778;
extern int g_842c0c;
extern float g_688b30;
extern const float g_5b033c;
extern const float g_628304;

void FUN_4bd230(Car_4bd230 *car)
{
    char text[12];
    int score = FUN_495800();
    if (score <= 9999999)
        sprintf(text, g_5c20f4, score);
    else
        sprintf(text, g_5c63a0);
    if (!(car->state244 & 4) && !(car->state244 & 8) && !(car->state244 & 0x10) && !(car->state244 & 0x80) && car->boost <= 0 && !(car->flags6 & 1))
        FUN_4bc990(1, 0x1e1, 0x49, text);
    else
        FUN_4ba9d0(0xd, 0x1e1, 0x49, text, 9, 1.0f);
    Lap_4bd230 *lap = FUN_47da80();
    if (lap)
    {
        int t = lap->time;
        if (t <= 9999999)
            sprintf(text, g_5c20f4, t);
        else
            sprintf(text, g_5c63a0);
        FUN_4ba9d0(1, 0x1e1, 0x67, text, 9, 1.0f);
        FUN_42d280(0x2c027b, g_688d60 + 0x1e1, g_688d64 + 0x67, 0, 4.0f, -1);
    }
}

static inline bool InRange_4bcf10(int w)
{
    return w > -1500 && w < 1500;
}

void FUN_4bcf10(Car_4bd230 *car)
{
    char text[8];
    if (!g_7c24bc)
    {
        g_688b30 = 1.0f;
        g_844778 = 0x2c00af;
        g_842c0c = 0x2c00ae;
    }
    else
    {
        g_688b30 = g_5b033c;
        g_844778 = 0x2c00b1;
        g_842c0c = 0x2c00b0;
    }
    sprintf(text, g_5b0334, (unsigned int)(g_688b30 * car->speed1f8));
    if (car->speed > g_628304 && (car->f160 >> 16) > -1500 && (car->f160 >> 16) < 1500)
    {
        FUN_4ba9d0(0xb, 0x78, 0x191, text, 9, 1.0f);
        FUN_429530(g_842c0c, 0.0f, 0.0f, 5, 0);
        if (g_844700 < 0)
            g_844700 = FUN_428320(0x2c00cc, 5, 0);
        if (g_780258 == 1 && car->speed1c4 > car->limit)
            FUN_428800(g_844700, 6.0f);
        else
            FUN_428800(g_844700, 1.0f);
        return;
    }
    FUN_4ba9d0(2, 0x78, 0x191, text, 9, 1.0f);
    FUN_429530(g_844778, 0.0f, 0.0f, 5, 0);
    if (g_844700 >= 0)
    {
        FUN_4285a0(g_844700);
        g_844700 = -1;
    }
}

void FUN_4beb00()
{
    int mode = g_78026c;
    Car_4beb00 *car = g_799d18_car;
    if (!g_8447f8)
        return;
    if (mode == 0xd)
    {
        g_842c10 = 0;
        FUN_46ed20();
        return;
    }
    switch (g_780258)
    {
    case 1:
        if (g_8446ec)
        {
            FUN_429530(0x2c002f, 0.0f, 0.0f, 3, 0);
            FUN_4bd480((Car_4bd480 *)car);
        }
        if (mode == 0x10)
        {
            FUN_429530(0x2c002e, 0.0f, 0.0f, 3, 0);
            FUN_4bd900();
            if (g_80fb14)
            {
                FUN_4bad20(car);
                FUN_4bb890((Car_4bb890 *)car);
            }
            else
            {
                FUN_4bb640();
                FUN_4bb890((Car_4bb890 *)car);
            }
        }
        break;
    case 2:
        if (mode == 0x10)
        {
            FUN_45b790();
            FUN_429530(0x2c0030, 0.0f, 0.0f, 1, 0);
            FUN_4bcd50();
            FUN_462cd0();
            FUN_4bd900();
        }
        break;
    case 0:
    case 7:
        if (mode == 0x10)
        {
            FUN_429530(0x2c0031, 0.0f, 0.0f, 3, 0);
            FUN_4be4b0(car);
            FUN_4bd900();
            if (FUN_48b310() && FUN_48b350())
                FUN_4bb970((Obj_4bb970 *)car);
        }
        break;
    case 3:
    case 4:
        if (mode == 0x10)
        {
            if (!FUN_456d50())
                FUN_429530(0x2c004c, 0.0f, 0.0f, 3, 0);
            if (FUN_4957f0() && !FUN_495b20() && g_8446d0)
                FUN_4b9d80((Car_4b9d80 *)car);
            FUN_4bb300();
            FUN_4b99e0((Car_4b99e0 *)car);
            FUN_456540();
        }
        break;
    case 5:
        if (mode == 0x10)
        {
            FUN_429530(0x2c0030, 0.0f, 0.0f, 1, 0);
            FUN_46c220();
            if (FUN_46c500())
                FUN_4bb970((Obj_4bb970 *)car);
            FUN_4bd900();
        }
        else if (mode == 0x14)
            FUN_46c220();
        break;
    case 8:
        if (mode == 0x10)
        {
            FUN_429530(0x2c0031, 0.0f, 0.0f, 3, 0);
            FUN_4be270((Rank_4be270 *)car);
            FUN_4bd900();
        }
        break;
    case 6:
    case 9:
        if (mode == 0x10)
        {
            int m = FUN_495b20();
            FUN_429530(0x2c004c, 0.0f, 0.0f, 3, 0);
            if (m == 3 || m == 2 || m == 6)
                FUN_429530(0x2c002f, 0.0f, 0.0f, 3, 0);
            FUN_4b9b40((Car_4b9b40 *)car);
            if (FUN_4957f0())
            {
                if (m == 3 || m == 2)
                    FUN_4bd230((Car_4bd230 *)car);
                else if (m == 6)
                    FUN_4bd340();
                else if (m == 1 || m == 0)
                    FUN_4b9d80((Car_4b9d80 *)car);
            }
            FUN_4bad20(car);
        }
        break;
    }
    if (mode == 0x10)
    {
        FUN_4bcf10((Car_4bd230 *)car);
        FUN_4b8f30((Car_4b8f30 *)car);
        FUN_4b9010((Car_4b9010 *)car);
        FUN_4b9100();
        FUN_4b9450();
        FUN_4ba070((Car_4ba070 *)car);
        FUN_4bd0a0();
        FUN_4b9630();
        FUN_4bda30();
    }
    if (g_78026c != 0x10 && g_844700 >= 0)
    {
        FUN_4285a0(g_844700);
        g_844700 = -1;
    }
    g_842c10 = 1;
    FUN_46ed20();
}
KEEP_FUNCTION(FUN_4beb00)
