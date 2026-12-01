// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Scales the four channels of a packed ARGB colour.

unsigned int FUN_41ff70(unsigned int color, float a, float r, float g, float b)
{
    unsigned char cr = (unsigned char)(int)(((color >> 16) & 0xff) * r);
    unsigned char ca = (unsigned char)(int)((color >> 24) * a);
    unsigned char cg = (unsigned char)(int)(((color >> 8) & 0xff) * g);
    unsigned char cb = (unsigned char)(int)((color & 0xff) * b);
    return (ca << 24) | (cr << 16) | (cg << 8) | cb;
}
