// Game functions of the m3 share (batch ek).
#include "matching.h"

void FUN_429530(int id, float x, float y, int layer, int frame);

struct Hud_m3ek
{
    char pad[0x15c];
    int car;
    char pad160[0x74cc];
    int timer;

    void FUN_4fe440();
};

void Hud_m3ek::FUN_4fe440()
{
    int frames[2][30] = {{0, 1, 7, 2, 8, 6, 3, 9, 4, 5, 10, 11, 12, 14, 13, 15, 19, 18, 22, 23, 20, 16, 24, 21, 17, 26, 29, 27, 28, 25}, {0, 1, 7, 2, 8, 6, 3, 9, 4, 5, 10, 11, 12, 14, 13, 15, 19, 18, 22, 23, 20, 16, 24, 21, 17, 26, 29, 27, 28, 25}};
    if (timer > 200 && timer < 340)
        FUN_429530(0x2c004d, 500.0f, 178.0f, 3, frames[0][car]);
}
KEEP_METHOD(void, Hud_m3ek, FUN_4fe440, ())
