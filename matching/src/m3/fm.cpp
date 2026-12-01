// Game functions of the m3 share (batch fm).
#include "matching.h"

struct Count_4fd6e0
{
    int FUN_4fd6e0();
};

struct Hud_4fe290
{
    void FUN_4fe290();
};

struct Sprite_m3fm
{
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_465250();
};

struct Group_m3fm
{
    char pad0[0x28];
    int count;
    char pad2c[0x48];
};

extern int g_5e0d94[];

void FUN_424940(unsigned int);
void FUN_45bd30(int, int, int);
char FUN_43f860();
void FUN_43f8c0(int);

struct Race_4fea00
{
    char pad0[0xfc];
    int sel[0x1c];
    int lap;
    char pad170[0x14];
    float dt;
    char pad188[0x3a14 - 0x188];
    Group_m3fm groups[0x42];
    char pad57fc[0xc];
    int level;
    char pad580c[0x5c88 - 0x580c];
    Sprite_m3fm sprite;
    char pad5c89[0x5d30 - 0x5c89];
    int f5d30;
    char pad5d34[0x7604 - 0x5d34];
    int state;
    int prev;
    char pad760c[8];
    float speed;
    int frame;
    int count;
    float timer;
    char pad7624[4];
    int f7628;

    void FUN_4fea00();
};

void Race_4fea00::FUN_4fea00()
{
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
            f7628 = 0;
        }
        else if (((Count_4fd6e0 *)this)->FUN_4fd6e0())
        {
            state = 2;
            timer = 0.075f;
            frame = (groups[sel[1]].count + 8) % 6;
            count = 8;
            sprite.FUN_465860(0x2c000f, 0, 0x5a, 2, 1, 0.0f, -130.0f, 1.0f, 1.0f, 1.0f, 0);
            sprite.FUN_465970();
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
            timer = 0.075f;
            if (++frame > 6)
                frame = 0;
            if (--count <= 0)
            {
                speed = 2.0f;
                if (s - 1 >= lap)
                    state = 7;
                else
                    state = s + 1;
                timer = 0.1f;
                frame = (groups[sel[state]].count + 8) % 6;
                count = 8;
            }
        }
        break;
    case 7:
        if (((Count_4fd6e0 *)this)->FUN_4fd6e0())
        {
            state = 8;
            speed = 0.5f;
        }
        break;
    case 8:
        speed = 0.5f;
        state = 9;
        sprite.FUN_465250();
        break;
    case 9:
        if (((Count_4fd6e0 *)this)->FUN_4fd6e0())
        {
            speed = 0.73f;
            state = 0xb;
            ((Hud_4fe290 *)this)->FUN_4fe290();
            FUN_424940(0xa8);
        }
        break;
    case 11:
        if (((Count_4fd6e0 *)this)->FUN_4fd6e0())
        {
            speed = 1.77f;
            state = 0xe;
            FUN_45bd30(g_5e0d94[level], 0x3c, 0xf);
        }
        break;
    case 14:
        if (f5d30 == -1)
        {
            state = 0xf;
            if (FUN_43f860())
                FUN_43f8c0(0x22);
            else
                FUN_43f8c0(0x18);
        }
        break;
    }
    prev = state;
}
KEEP_METHOD(void, Race_4fea00, FUN_4fea00, ())
