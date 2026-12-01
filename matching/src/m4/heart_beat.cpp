#include "matching.h"
#include <stdlib.h>
// Heart-attack mode: heart beat marker over the lead car.

struct Pos_495e90
{
    float x;
    float y;
};

struct Sprite_495e90
{
    void FUN_465250();
    void FUN_465860(int id, int a1, int a2, int a3, int mode, float x, float y, float sx, float sy, float alpha, int shared);
    void FUN_4653c0(float x, float y, float time, int next);
    void FUN_465970();
};

struct Camera_495e90
{
    char pad0[0x354];
    int hidden;
};

struct Mode_495e90
{
    char pad0[0x20];
    int state;
};

extern Camera_495e90 *g_79f574;
extern Mode_495e90 *g_83637c;
extern int g_836388;
extern int g_8363a0;
extern Sprite_495e90 g_8364f0;
extern Sprite_495e90 g_8363b0;
extern int g_67e76c[];
extern const float g_5b4438;
extern const float g_5c1d74;
extern const float g_5b4434;

Pos_495e90 FUN_495d90(int which);
void FUN_424940(int id);

void FUN_495e90()
{
    if (g_79f574->hidden)
        return;
    if (!g_83637c)
        return;
    int state = g_83637c->state;
    if (state == 3 || state == 2)
    {
        Pos_495e90 p = FUN_495d90(1);
        int d = g_836388 - g_8363a0;
        if (d > 500)
        {
            g_8364f0.FUN_465250();
            g_8364f0.FUN_465860(0x2b0015, 0x3d, 0x69, 5, 1, p.x, p.y, 1.0f, 1.0f, 2.0f, 0);
            g_8364f0.FUN_4653c0(210.0f, -160.0f, 0.25f, 0);
            g_8364f0.FUN_465970();
            FUN_424940(0x52);
            g_8363a0 = g_836388;
            return;
        }
        if (d < 0)
        {
            g_8364f0.FUN_465250();
            g_8364f0.FUN_465860(0x2b000e, -1, -1, 4, 1, p.x, p.y, 1.0f, 1.0f, 3.0f, 0);
            g_8364f0.FUN_465970();
            g_8363a0 = g_836388;
            return;
        }
        float f = d * g_5b4434 * g_5c1d74;
        if (!(g_5b4438 > f))
            f = g_5b4438;
        g_8363b0.FUN_465250();
        g_8363b0.FUN_465860(g_67e76c[(int)f], 0x1f, 0x3c, 3, 0, p.x, p.y, 1.0f, 1.0f, 1.0f, 0);
        g_8363b0.FUN_465970();
    }
    else if (state == 6)
    {
        Pos_495e90 p = FUN_495d90(0);
        if (abs(g_836388 - g_8363a0) > 70)
        {
            g_8364f0.FUN_465250();
            g_8364f0.FUN_465860(0x2b000e, -1, -1, 4, 1, p.x, p.y, 1.0f, 1.0f, 3.0f, 0);
            g_8364f0.FUN_465970();
            g_8363a0 = g_836388;
        }
    }
}
KEEP_FUNCTION(FUN_495e90)
