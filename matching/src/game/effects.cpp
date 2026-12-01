// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
#include <stdlib.h>

struct Effect
{
    unsigned int flags;
    int pad1[6];
    void (*update)(Effect *);
    int pad2;
    int lifetime;
    int pad3[4];
    int source;
    float scale;
};

struct EffectSource
{
    char pad[0x4c];
    int value;
};

extern int g_74ff84;
extern int g_74ff88;
void FUN_41dcc0(Effect *);

void FUN_41dc60(Effect *e, EffectSource *src)
{
    e->flags = 0x80000000;
    e->update = FUN_41dcc0;
    e->source = src->value;
    e->scale = 1.0f;
    e->lifetime = rand() * (g_74ff88 - g_74ff84) / 32767 + g_74ff84;
}

KEEP_FUNCTION(FUN_41dc60)


struct Effect20
{
    unsigned int flags;
    int pad1[6];
    void (*update)(Effect20 *);
    int a20;
    short w24;
    short w26;
};

void FUN_420820(Effect20 *);

inline float RandUnit()
{
    return rand() * (1.0f / 32767.0f);
}

void FUN_4207b0(Effect20 *e)
{
    e->flags = 0x80000000;
    e->update = FUN_420820;
    float r = rand() * (1.0f / 32767.0f);
    e->a20 = 0x82 - (int)(r * -30.0f);
    e->w24 = 1 - (int)(rand() * (-2.0f / 32767.0f));
    e->w26 = 0;
}

KEEP_FUNCTION(FUN_4207b0)
