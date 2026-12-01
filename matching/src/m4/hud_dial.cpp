#include "matching.h"
#include <math.h>
// Heart-attack mode HUD: dial markers placed around a circle.

struct Vec3_4fd4e0
{
    float x;
    float y;
    float z;
};

struct Sprite_4fd4e0
{
    char pad0[0xa0];

    void FUN_465220(int a, int b, float c);
    void FUN_465250();
    void FUN_4653c0(float x, float y, float time, int next);
    void FUN_465750(Vec3_4fd4e0 *out);
    void FUN_465860(int id, int a1, int a2, int a3, int mode, float x, float y, float sx, float sy, float alpha, int shared);
    void FUN_465970();
};

struct Hud_4fd4e0
{
    union
    {
        struct
        {
            char pad0[0x6188];
            Sprite_4fd4e0 sprites[1];
        };
        struct
        {
            char pad1[0x6908];
            struct { Sprite_4fd4e0 s[1]; } markers[1];
        };
        struct
        {
            char pad2[0x6188];
            struct { Sprite_4fd4e0 s[12]; } groups[2];
        };
    };

    void FUN_4fd4e0(int i, int mode);
};


#define SPRITE &sprites[i + 12]
// NONMATCHING: the EXE computes the angle with SSE and spills it before fcos/fsin; ours stays on x87
void Hud_4fd4e0::FUN_4fd4e0(int i, int mode)
{
    float a = 0.0f - i * 0.33069396f;
    float x = (float)cos(a) * 60.0f + 180.0f;
    float y = (float)sin(a) * 60.0f - 100.0f;
    Vec3_4fd4e0 v;
    Sprite_4fd4e0 *s;
    switch (mode)
    {
    case 0:
        s = SPRITE;
        s->FUN_465250();
        s->FUN_465860(0x2b0015, 0x3d, 0x69, 6, 3, x, y, 1.0f, 1.0f, 2.0f, 0);
        s->FUN_465220(1, 0x3b, 1.0f);
        s->FUN_465970();
        break;
    case 1:
        s = SPRITE;
        s->FUN_465250();
        s->FUN_465860(0x2b000e, -1, -1, 6, 3, x, y, 1.0f, 1.0f, 1.0f, 0);
        s->FUN_465750(&v);
        s->FUN_4653c0(v.x, v.y + 100.0f, 0.42f, 0);
        s->FUN_465970();
        break;
    case 2:
        s = SPRITE;
        s->FUN_465750(&v);
        s->FUN_4653c0(300.0f + v.x, 200.0f + v.y, 0.25f, 1);
        break;
    }
}
KEEP_METHOD(void, Hud_4fd4e0, FUN_4fd4e0, (int, int))
