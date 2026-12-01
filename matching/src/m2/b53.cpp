#include "matching.h"

struct Vec3_445ef0
{
    float x, y, z;
};

struct Game_445ef0
{
    char pad[0xda0];
    float dt;
};

struct Mover_445ef0
{
    Vec3_445ef0 pos;
    Vec3_445ef0 target;
    Vec3_445ef0 vel;
    char moving;

    void FUN_445ef0();
};

Game_445ef0 *FUN_4035f0_m2g();
void FUN_40f050(Vec3_445ef0 *, Vec3_445ef0 *, float);
void FUN_40ef10(Vec3_445ef0 *, Vec3_445ef0 *);

void Mover_445ef0::FUN_445ef0()
{
    if (!moving)
        return;
    int doneX = vel.x == 0.0f;
    int doneY = vel.y == 0.0f;
    Vec3_445ef0 step;
    FUN_40f050(&step, &vel, FUN_4035f0_m2g()->dt);
    FUN_40ef10(&pos, &step);
    if ((vel.x < 0.0f && target.x >= pos.x) || (vel.x > 0.0f && pos.x >= target.x))
        doneX = 1;
    if ((vel.y < 0.0f && target.y >= pos.y) || (vel.y > 0.0f && pos.y >= target.y))
        doneY = 1;
    if (doneX && doneY)
    {
        pos = target;
        moving = 0;
    }
}

KEEP_METHOD(void, Mover_445ef0, FUN_445ef0, ())
