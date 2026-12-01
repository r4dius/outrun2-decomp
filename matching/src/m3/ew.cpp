// Game functions of the m3 share (batch ew).
#include "matching.h"

struct Vec2_m3ew
{
    float x, y;
};

struct Sprite_m3ew
{
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_465250();
    void FUN_465290(int);
    char pad0[8];
    int frame;
    char padc[0x14];
    int visible;
    char pad24[0x74];
    Vec2_m3ew *anchor;
    int anchored;

    void Anchor(Vec2_m3ew *p)
    {
        anchor = p;
        anchored = p != 0;
    }
};

struct Car_m3ew
{
    char pad0[8];
    int state;
    char padc[0x1c];
    float score;
    float bonus;
    char pad30[0x28];
    int player;
};

extern int g_850b94;
extern int g_5e0c94[];

struct Hud_m3ew
{
    char pad0[0x80];
    Car_m3ew *car;
    char pad84[0x104];
    int paused;
    char pad18c[0x74e8 - 0x18c];
    Sprite_m3ew sprite;
    char pad7588[4];
    int forceBonus;
    int forceScore;
    float lastScore;
    float lastBonus;
    char pad759c[0x7684 - 0x759c];
    Vec2_m3ew pos;

    void FUN_4fd060(int);
    void FUN_4fd1d0();
};

void Hud_m3ew::FUN_4fd1d0()
{
    if (car)
    {
        if (car->state == 3)
        {
            lastScore = 0.0f;
            lastBonus = 0.0f;
            forceBonus = 0;
            forceScore = 0;
            g_850b94 = 0;
            sprite.FUN_465860(0x2b000f, 0x1f, 0x3c, 3, 0, pos.x, pos.y, 1.0f, 1.0f, 1.0f, 0);
            sprite.Anchor(&pos);
            sprite.FUN_465970();
        }
        else if (car->state == 4)
        {
            if (paused)
            {
                if (sprite.frame != -1 && !sprite.visible)
                    sprite.FUN_465290(1);
                return;
            }
            if (sprite.frame != -1 && sprite.visible == 1)
                sprite.FUN_465290(0);
            if (car->player)
            {
                int shown = 0;
                if (car->score - lastScore >= 4.0f || forceScore == 1)
                {
                    lastScore = car->score;
                    FUN_4fd060(1);
                    shown = 1;
                }
                if (car->bonus - lastBonus >= 0.75f || forceBonus == 1)
                {
                    lastBonus = car->bonus;
                    FUN_4fd060(0);
                    g_850b94++;
                }
                float d = car->score - car->bonus;
                if (0.0f > d)
                    d = 0.0f;
                int idx = (int)d % 7;
                if (g_850b94 > 3)
                {
                    sprite.FUN_465860(g_5e0c94[idx], 0x1f, 0x3c, 3, 0, pos.x, pos.y, 1.0f, 1.0f, 1.0f, 0);
                    sprite.Anchor(&pos);
                    sprite.FUN_465970();
                    forceBonus = 0;
                    forceScore = 0;
                    g_850b94 = 0;
                    return;
                }
                if (shown)
                {
                    sprite.FUN_465860(g_5e0c94[idx], 0x1f, 0x3c, 3, 0, pos.x, pos.y, 1.0f, 1.0f, 1.0f, 0);
                    sprite.Anchor(&pos);
                    sprite.FUN_465970();
                }
            }
        }
        else if (car->state == 5)
            sprite.FUN_465250();
    }
    forceBonus = 0;
    forceScore = 0;
}
KEEP_METHOD(void, Hud_m3ew, FUN_4fd1d0, ())
