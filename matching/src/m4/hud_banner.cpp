#include "matching.h"
// Heart-attack mode HUD: two-step banner animation (slide in, then the
// lit pair that follows the mission timer).

struct Sprite_4fcd40
{
    char pad0[0x8];
    int f8;
    char padc[0x14];
    int f20;
    char pad24[0x7c];

    void FUN_465250();
    void FUN_465290(int v);
    int FUN_4652e0();
    void FUN_465310(float x, float y, float time, int next);
    void FUN_4653c0(float x, float y, float time, int next);
    void FUN_465770(int color);
    void FUN_465970();
};

struct Timer_4fcd40
{
    char pad0[0x28];
    float end;
    float now;
};

extern const float g_5e0c78;
extern const float g_5e0c88;
extern float g_850b90;
extern float g_619a34;

struct Hud_4fcd40
{
    char pad0[0x80];
    Timer_4fcd40 *timer;
    char pad84[0x104];
    int lit;
    char pad18c[0x587c];
    Sprite_4fcd40 a;
    Sprite_4fcd40 b;
    Sprite_4fcd40 c;
    Sprite_4fcd40 d;
    char pad5c88[0x1914];
    int state;

    void FUN_4fcd40();
};

void Hud_4fcd40::FUN_4fcd40()
{
    if (state == 0)
    {
        a.FUN_465970();
        b.FUN_465970();
        a.FUN_465310(1.0f, 1.0f, 0.2f, 0);
        b.FUN_465310(1.0f, 1.0f, 0.2f, 0);
        a.FUN_4653c0(g_5e0c78 - g_850b90, -50.0f, 0.2f, 0);
        b.FUN_4653c0(g_5e0c78 - g_850b90, -50.0f, 0.2f, 0);
        state = 1;
    }
    else if (state == 1)
    {
        if (a.FUN_4652e0() && b.FUN_4652e0())
        {
            a.FUN_465250();
            b.FUN_465250();
            c.FUN_465970();
            d.FUN_465970();
            c.FUN_465310(1.0f, 1.0f, 0.2f, 0);
            d.FUN_465310(1.0f, 1.0f, 0.2f, 0);
            c.FUN_4653c0(g_5e0c78 - g_850b90, -50.0f, 0.2f, 0);
            d.FUN_4653c0(g_5e0c78 - g_850b90, -50.0f, 0.2f, 0);
            state = 2;
        }
    }
    else if (state == 2)
    {
    }
    else if (state == 3)
    {
        c.FUN_4653c0(g_5e0c88 - g_850b90, -100.0f, 0.5f, 0);
        d.FUN_4653c0(g_5e0c88 - g_850b90, -100.0f, 0.5f, 0);
    }
    else if (state == 4)
    {
        if (lit)
        {
            if (c.f8 != -1 && !c.f20)
                c.FUN_465290(1);
            if (d.f8 != -1 && !d.f20)
                d.FUN_465290(1);
        }
        else
        {
            if (c.f8 != -1 && c.f20 == 1)
                c.FUN_465290(0);
            if (d.f8 != -1 && d.f20 == 1)
                d.FUN_465290(0);
        }
        if (timer)
        {
            float t = timer->end - timer->now;
            if (t < 0.0f)
            {
                t *= -5.0f;
                int v = 255 - (int)t;
                if (v < 0)
                    v = 0;
                c.FUN_465770(((v & 0xff) | v << 8) << 8 | 0xff0000ff);
            }
        }
    }
    else if (state == 5)
    {
        c.FUN_465250();
        d.FUN_465250();
        state = 5;
    }
}
KEEP_METHOD(void, Hud_4fcd40, FUN_4fcd40, ())
