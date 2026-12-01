// Game functions of the m3 share (batch fw).
#include "matching.h"

struct Count_4fd6e0
{
    int FUN_4fd6e0();
};

struct Group_m3fw
{
    char pad0[4];
    int count;
    char pad8[0x20];
    int pick;
    char pad2c[8];
    int arr[16];
};

extern int g_5e0cd4[];
extern int g_5e0cb4[];

void FUN_424940(unsigned int);
int FUN_428320(int, int, int);

struct Race_4fd720
{
    char pad0[0x100];
    int sel[0x14];
    int f150;
    char pad154[0x30];
    float dt;
    char pad188[0x3a14 - 0x188];
    Group_m3fw groups[0x42];
    char pad57fc[0x14];
    int level;
    char pad5814[0x75f8 - 0x5814];
    int state;
    int prev;
    int f7600;
    char pad7604[0xc];
    int player;
    float speed;
    int frame;
    int count;
    float timer;

    void FUN_4fd720();
};

// NONMATCHING: case 1 with prev == 0: the EXE reloads state for 'prev = state' (ours reuses the switch value); everything else matches
void Race_4fd720::FUN_4fd720()
{
    int *g = &sel[player];
    int k = 15;
    if (groups[*g].count > 3)
        k = 10;
    if (!groups[*g].count)
    {
        state = 0;
        prev = 0;
        return;
    }
    int s = state;
    switch (s)
    {
    case 0:
        prev = 0;
        return;
    case 1:
        if (!prev)
        {
            speed = 1.0f;
            prev = state;
            return;
        }
        if (((Count_4fd6e0 *)this)->FUN_4fd6e0())
        {
            state = 2;
            timer = 0.085f;
            frame = (groups[sel[player]].arr[2] + k) % 6;
            count = k;
            FUN_424940(0xa9);
        }
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        timer -= dt;
        if (0.0f >= timer)
        {
            timer = 0.085f;
            if (++frame > 6)
                frame = 0;
            if (--count <= 0)
            {
                FUN_424940(g_5e0cd4[groups[*g].arr[s]]);
                speed = 2.0f;
                if (state - 1 >= groups[sel[player]].count)
                    state = 7;
                else
                    state++;
                timer = 0.1f;
                frame = (groups[sel[player]].arr[state + 1] + k) % 6;
                count = k;
            }
        }
        break;
    case 7:
        if (!f7600 || f150 == 1)
        {
            if (((Count_4fd6e0 *)this)->FUN_4fd6e0())
            {
                state = 9;
                speed = 1.0f;
            }
        }
        break;
    case 9:
        if (((Count_4fd6e0 *)this)->FUN_4fd6e0())
        {
            speed = 1.0f;
            state = 10;
            timer = 0.0425f;
            frame = (groups[sel[player]].pick + k) % 6;
            count = k;
        }
        break;
    case 10:
        timer -= dt;
        if (0.0f >= timer)
        {
            timer = 0.0425f;
            if (++frame > 6)
                frame = 0;
            if (--count <= 0)
            {
                speed = 2.5f;
                state = 11;
                FUN_428320(g_5e0cb4[groups[*g].pick], 9, 3);
                FUN_424940(g_5e0cd4[groups[sel[player]].pick]);
            }
        }
        break;
    case 11:
        if (((Count_4fd6e0 *)this)->FUN_4fd6e0())
        {
            speed = 1.5f;
            state = level > 0 ? 12 : 0;
        }
        break;
    case 12:
        if (((Count_4fd6e0 *)this)->FUN_4fd6e0())
        {
            if (level == 1)
                FUN_428320(0x2b0040, 7, 3);
            else if (level == 2)
                FUN_428320(0x2b0041, 7, 3);
            else if (level == 3)
                FUN_428320(0x2b0042, 7, 3);
            FUN_424940(0xdb);
            state = 13;
            speed = 0.5f;
        }
    case 13:
        if (((Count_4fd6e0 *)this)->FUN_4fd6e0())
        {
            if (level == 1)
                FUN_424940(0x1cc);
            else if (level == 2)
            {
                FUN_424940(0x1cd);
                FUN_424940(0xd9);
            }
            else if (level == 3)
            {
                FUN_424940(0x1ce);
                FUN_424940(0xda);
            }
            state = 0;
        }
        break;
    }
    prev = state;
}
KEEP_METHOD(void, Race_4fd720, FUN_4fd720, ())
