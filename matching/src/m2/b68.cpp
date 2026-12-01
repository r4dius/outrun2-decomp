#include "matching.h"

struct Log_7de418
{
    void FUN_459d10(int);
    void FUN_459f60();
};

struct Rec_7de418
{
    char pad0[0x28];
    int f28;
    int f2c;
    char pad30[0x44 - 0x30];
    int f44;
    char pad48[0x54 - 0x48];
    int f54;
    int f58;
    char pad5c[0x5e - 0x5c];
    short w5e;
    char pad60[0x64 - 0x60];
    char f64;
    char pad65[0x6c - 0x65];
};

struct Car_45a0c0
{
    char pad0[0x68];
    int f68;
    char pad6c[0x260 - 0x6c];
    unsigned short w260;
    char pad262[0x102c - 0x262];
    float f102c;
};

struct Ring_7df350
{
    char data[0x24];
};

extern Log_7de418 g_7de418_l;
extern Rec_7de418 g_7de418_r[];
extern unsigned char g_7dd138;
extern int g_7f1938;
extern int g_78026c;
extern int g_78024c;
extern Car_45a0c0 *g_799d18_l;
extern Ring_7df350 g_7df350[];
extern float g_59dccc;
void FUN_4f5b90();
int FUN_495800();
int FUN_44c940(int);
void FUN_4f5340(Ring_7df350 *, int, int, int);
void FUN_4f5c70(float, int);

void FUN_45a0b0(int v)
{
    g_7de418_l.FUN_459d10(v);
}

KEEP_FUNCTION(FUN_45a0b0)

// NONMATCHING: needs the 45a0b0/45a0c0 split; 0.78 with FUN_495800/44c940/4f5340 without /GL (fadd operand order)
void FUN_45a0c0()
{
    char c;
    if (g_78026c != 0x10 && g_78026c != 0x12)
    {
        if (g_78026c != 0x20)
        {
            int t = g_7f1938;
            g_7de418_r[g_7dd138].f2c = t;
            g_7de418_r[g_7dd138].f28 = t;
            g_7de418_r[g_7dd138].f58 = t;
            if (!(t & 3))
                FUN_4f5b90();
        }
        g_7f1938++;
        return;
    }
    g_7de418_l.FUN_459f60();
    int t = g_7f1938;
    Car_45a0c0 *car = g_799d18_l;
    g_7de418_r[g_7dd138].f2c = t;
    g_7de418_r[g_7dd138].f28 = t;
    g_7de418_r[g_7dd138].f58 = t;
    g_7de418_r[g_7dd138].f44 = car->w260;
    g_7de418_r[g_7dd138].f54 = FUN_495800();
    float v = (float)FUN_44c940(car->f68);
    switch (g_78024c)
    {
    case 0:
    case 1:
    case 4:
        c = (char)(int)((v + (double)car->f102c) * g_59dccc);
        break;
    case 2:
    case 3:
        c = (char)(int)((v + (double)car->f102c) * 12.0f);
        break;
    }
    g_7de418_r[g_7dd138].f64 = c;
    g_7de418_r[g_7dd138].w5e = car->w260;
    t = g_7f1938;
    if (!(t & 3))
    {
        FUN_4f5340(&g_7df350[(t - 4) & 0x3f], 0x90, 0, 0);
        t = g_7f1938;
    }
    if (!(t & 0x1f))
    {
        float f = car->f102c + (float)FUN_44c940(car->f68);
        FUN_4f5c70(f, g_7dd138);
        t = g_7f1938;
    }
    g_7f1938 = t + 1;
}

KEEP_FUNCTION(FUN_45a0c0)
