// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
#include <stdlib.h>
// Exhaust spark bursts of the player car (rev limiter and gear shifts).

struct Matrix_41f5f0
{
    float m[16];
};

struct Engine_41f5f0
{
    char pad0[0x1644];
    float rpm;
};

struct Car_41f5f0
{
    char pad0[0xb0];
    Matrix_41f5f0 world;
    char padf0[0x1c4];
    Engine_41f5f0 *engine;
};

struct Slot_41f5f0
{
    Car_41f5f0 *car;
    char pad4[0x38];
};

struct Menu_41f5f0
{
    int FUN_55a930();
};

struct Particle_418350;
struct Spark_41f7f0;
void FUN_418350(Particle_418350 *p);
Particle_418350 *FUN_418420(int index);
void FUN_41f7f0(Spark_41f7f0 *s);
void FUN_41f870(Spark_41f7f0 *s);
void FUN_41f8f0(Spark_41f7f0 *s);
void FUN_41f970(Spark_41f7f0 *s);
float FUN_46c480();
void FUN_424940(int id);

extern Slot_41f5f0 g_799d18[];
extern Matrix_41f5f0 *g_89b564;
extern int g_89b568;
extern int g_89b56c;
extern int g_750058;
extern int g_8a9100;
extern float g_8a90d4;
extern float g_8a90d8;
extern float g_8a90dc;
extern float g_8a90ec;
extern float g_8a90f0;
extern float g_8a90f4;
extern void (*g_8a90c0)(Spark_41f7f0 *);
extern char g_915240;
extern unsigned int g_91523c;
extern unsigned int g_915238;
extern Menu_41f5f0 g_7f9460;

void FUN_41f5f0()
{
    Car_41f5f0 *car = g_799d18[0].car;
    g_8a9100 = g_750058;
    g_8a90d4 = 0.0f;
    g_8a90d8 = 0.0f;
    g_8a90dc = 0.0f;
    g_8a90ec = 0.0f;
    g_8a90f0 = 0.0f;
    g_8a90f4 = 0.0f;
    if (++g_89b568 < g_89b56c)
    {
        g_89b564++;
        *g_89b564 = car->world;
    }
    if (g_915240 == 1 && g_91523c > (unsigned int)(-1000 - (int)(car->engine->rpm * -9.5492964f)) && g_915238 >= 0xff)
    {
        for (int n = 2; n; n--)
        {
            g_8a90c0 = FUN_41f7f0;
            FUN_418350(FUN_418420(7));
            g_8a90c0 = FUN_41f8f0;
            FUN_418350(FUN_418420(7));
            g_8a90c0 = FUN_41f870;
            FUN_418350(FUN_418420(7));
            g_8a90c0 = FUN_41f970;
            FUN_418350(FUN_418420(7));
        }
        FUN_424940(0x51);
    }
    else if (g_7f9460.FUN_55a930() && FUN_46c480() > 0.0f && (rand() & 3))
    {
        if (rand() & 1)
        {
            g_8a90c0 = FUN_41f970;
            FUN_418350(FUN_418420(7));
            g_8a90c0 = FUN_41f8f0;
        }
        else
        {
            g_8a90c0 = FUN_41f8f0;
            FUN_418350(FUN_418420(7));
            g_8a90c0 = FUN_41f970;
        }
        FUN_418350(FUN_418420(7));
    }
    if (--g_89b568 >= 0)
        g_89b564--;
}
KEEP_FUNCTION(FUN_41f5f0)
