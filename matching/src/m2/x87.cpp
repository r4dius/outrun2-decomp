// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"

struct Racer_477330
{
    char pad[0x20];
    float speed;
    char pad2[0x72 - 0x24];
    unsigned char color;
    unsigned char shape;
};

struct Marker_8361c0
{
    unsigned char color;
    unsigned char shape;
    short speed;
};

extern unsigned int g_83639c;
extern Marker_8361c0 g_8361c0[];
unsigned int FUN_477320();
Racer_477330 *FUN_477330(int);

void FUN_496320()
{
    g_83639c = FUN_477320();
    if (g_83639c > 100)
        g_83639c = 100;
    for (unsigned int i = 0; i < g_83639c; i++)
    {
        Racer_477330 *r = FUN_477330(i);
        g_8361c0[i].color = r->color;
        g_8361c0[i].shape = r->shape;
        g_8361c0[i].speed = (short)(r->speed * 65535.0f);
    }
}

KEEP_FUNCTION(FUN_496320)
