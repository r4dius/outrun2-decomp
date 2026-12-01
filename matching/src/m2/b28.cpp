#include "matching.h"

struct Table_5c53e0
{
    int v[22];
};

extern int g_8422b0;
extern int g_8422b4;
extern int g_8422bc;
extern int g_8427f8;
extern int g_8422a8;
extern int g_842394;
extern int g_842808;
extern int g_842308[22];
extern int g_5c53e0[22];
int FUN_450560(int);
int FUN_44dc50(int);
int FUN_428460(int, int, int, int, int);
int FUN_428320(int, int, int);
void FUN_4288c0(int, int);

void FUN_4b0d80()
{
    FUN_44dc50(FUN_450560(4));
    g_8422b0 = FUN_428460(0x360007, 6, 1, 1, 0x1e);
    g_8422b4 = FUN_428460(g_8427f8, 0xb, 1, 1, 0x1e);
    g_8422bc = FUN_428460(0x360006, 7, 1, 1, 0x1e);
    g_842308[0] = g_5c53e0[0];
    g_842308[1] = g_5c53e0[1];
    g_842308[2] = g_5c53e0[2];
    g_842308[3] = g_5c53e0[3];
    g_842308[4] = g_5c53e0[4];
    g_842308[5] = g_5c53e0[5];
    g_842308[6] = g_5c53e0[6];
    g_842308[7] = g_5c53e0[7];
    g_842308[8] = g_5c53e0[8];
    g_842308[9] = g_5c53e0[9];
    g_842308[10] = g_5c53e0[10];
    g_842308[11] = g_5c53e0[11];
    g_842308[12] = g_5c53e0[12];
    g_842308[13] = g_5c53e0[13];
    g_842308[14] = g_5c53e0[14];
    g_842308[15] = g_5c53e0[15];
    g_842308[16] = g_5c53e0[16];
    g_842308[17] = g_5c53e0[17];
    g_842308[18] = g_5c53e0[18];
    g_842308[19] = g_5c53e0[19];
    g_842308[20] = g_5c53e0[20];
    g_842308[21] = g_5c53e0[21];
    g_842394 = 0x708;
    g_842808 = 0;
    g_8422a8 = FUN_428320(0x360008, 9, 2);
    FUN_4288c0(g_8422a8, 0);
}

KEEP_FUNCTION(FUN_4b0d80)

struct Slot_48bfe0
{
    int track;
    int sound;
    int state;
};

int FUN_46bbe0(int);
void FUN_448990(int);
int FUN_448960(int);
void FUN_448ad0(int, int);

struct Music_48bfe0
{
    char enabled;
    char pad1[3];
    int wanted[3];
    Slot_48bfe0 slots[3];

    void FUN_48bfe0();
};

// NONMATCHING: 3052 caches the constant 3 in ebx (loop count and compares) and keeps this in ebp; EXE uses immediates and keeps this in ebx
void Music_48bfe0::FUN_48bfe0()
{
    for (int i = 0; i < 3; i++)
    {
        Slot_48bfe0 *s = &slots[i];
        if (enabled && s->state == 3)
        {
            for (int k = 0; k < 3; k++)
            {
                if (wanted[k] == s->sound)
                    wanted[k] = 0x1e;
            }
            if (s->state != 0)
            {
                FUN_448990(FUN_46bbe0(s->sound));
                s->sound = 0x1e;
                s->state = 0;
            }
        }
        switch (s->state)
        {
        case 1:
            FUN_448ad0(FUN_46bbe0(s->sound), s->track);
            s->state = 2;
            break;
        case 2:
            if (FUN_448960(FUN_46bbe0(s->sound)))
                s->state = 3;
            break;
        }
    }
    for (int a = 0; a < 3; a++)
    {
        if (slots[a].state == 2)
            return;
    }
    for (int j = 0; j < 3; j++)
    {
        int v = wanted[j];
        if (v == 0x1e)
            continue;
        int k;
        for (k = 0; k < 3; k++)
        {
            if (slots[k].sound == v)
                break;
        }
        if (k < 3 && slots[k].state == 3)
            continue;
        for (int m = 0; m < 3; m++)
        {
            int n;
            for (n = 0; n < 3; n++)
            {
                if (wanted[n] == slots[m].sound)
                    break;
            }
            if (n < 3 || slots[m].state == 2)
                continue;
            Slot_48bfe0 *t = &slots[m];
            if (t->state)
            {
                FUN_448990(FUN_46bbe0(t->sound));
                t->sound = 0x1e;
                t->state = 0;
            }
            t->sound = wanted[j];
            t->state = 1;
            return;
        }
    }
}

KEEP_METHOD(void, Music_48bfe0, FUN_48bfe0, ())

struct Me_47ff60
{
    char pad[0x11];
    unsigned char course;
    char pad12[0x68 - 0x12];
    int area;
};

struct Car_47ff60
{
    char pad[0xc5c];
    unsigned int status;
};

struct Entry_47ff60
{
    Car_47ff60 *car;
    char pad[0x38];
};

struct Ghost_81373c
{
    char pad[0x30];
    char done;
    char pad31[0xfd4 - 0x31];
};

extern Me_47ff60 *g_799d18_m47ff60;
extern Entry_47ff60 g_799d18_e47ff60[5];
extern Car_47ff60 *g_799dcc;
extern Car_47ff60 *g_799e08;
extern unsigned char g_79fb53;
extern unsigned char g_79fb54;
extern Ghost_81373c *g_813740;
extern int g_80fd20;
extern int g_80fdc4;
extern int g_810128;
extern Ghost_81373c *g_81373c;
int FUN_44c940(int);
short FUN_49b2d0();
void FUN_47f260(int, int, unsigned char, Ghost_81373c *);
int FUN_451350(int);
int FUN_450250(int, int);
int FUN_450780();

void FUN_47ff60()
{
    Me_47ff60 *me = g_799d18_m47ff60;
    int lap = FUN_44c940(me->area);
    if (FUN_49b2d0() > 0x3c)
    {
        Ghost_81373c *base = g_813740;
        FUN_47f260(9, 0, me->course, base);
        FUN_47f260(10, 1, me->course, base + 1);
        Car_47ff60 *c = g_799dcc;
        g_80fd20 = 0;
        if (g_79fb53 & 3)
            c->status &= 0xffcfffff;
        c = g_799e08;
        g_80fdc4 = 0;
        if (g_79fb54 & 3)
            c->status &= 0xffcfffff;
    }
    int r = FUN_451350(lap);
    if (g_810128 == 2 && r != 2)
    {
        if (r == 0)
            g_81373c[lap].done = 0;
        else if (r == 1)
            g_81373c[lap].done = r;
        int k = FUN_450250(me->area, r);
        int count = 0;
        for (int i = 0; i < 4; i++)
        {
            if (g_799d18_e47ff60[i + 1].car->status & 0x300000)
                continue;
            Ghost_81373c *dst = &g_813740[count + k * 2];
            count++;
            FUN_47f260(i + 9, i, me->course, dst);
            if (count == 2)
                break;
            if (lap == FUN_450780() - 1)
                break;
        }
    }
    g_810128 = r;
}

KEEP_FUNCTION(FUN_47ff60)
