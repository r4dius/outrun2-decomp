// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Animation player pools: slot allocation and player start.

struct Item_48bd20
{
    char pad0[8];
    float end;
    char padc[0x18];
};

struct List_48bd20
{
    int count;
    Item_48bd20 *items;
};

Item_48bd20 *FUN_48bd20(List_48bd20 *l);

struct Matrix_428320
{
    float m[16];
};

struct Entry_428320
{
    char pad[0x2c];
};
extern Entry_428320 g_956d88[0x4b];

struct Player_4282b0
{
    int used;
    int active;
    int id;
    float start;
    int f10;
    int pool;
    float time;
    float end;
    float speed;
    int f24;
    Entry_428320 *owner;
    int f2c;
    Matrix_428320 matrix;
    List_48bd20 *anim;
    Item_48bd20 *last;
    int frame;
};

struct Pool_4282b0
{
    Player_4282b0 players[0x40];
};
extern Pool_4282b0 g_95e028[21];
extern int g_956500[21];
extern int g_956558[21];
extern List_48bd20 **g_9568b8[0x4b];
extern int g_95b214;

static inline List_48bd20 *GetAnim_428320(int bank, int index)
{
    if (bank < 0 || !g_9568b8[bank])
        return 0;
    return g_9568b8[bank][index];
}

static inline void Identity_428320(Matrix_428320 *out)
{
    out->m[1] = out->m[2] = out->m[3] = out->m[4] = out->m[6] = out->m[7] = out->m[8] = out->m[9] = out->m[11] = out->m[12] =
        out->m[13] = out->m[14] = 0.0f;
    out->m[0] = out->m[5] = out->m[10] = out->m[15] = 1.0f;
}

int FUN_4282b0(int pool, Player_4282b0 **out)
{
    Player_4282b0 *players = g_95e028[pool].players;
    if (g_956558[pool] >= 0x40)
        return -1;
    for (;;)
    {
        int i = g_956500[pool];
        Player_4282b0 *p = &players[i];
        g_956500[pool] = i + 1;
        if (i + 1 == 0x40)
            g_956500[pool] = 0;
        if (!p->used)
        {
            p->used = 1;
            *out = p;
            g_956558[pool]++;
            return (pool << 6) + i;
        }
    }
}

// NONMATCHING: EXE keeps the handle in a stack slot and reloads the id; this build keeps both in registers
int FUN_428320(int id, int pool, int f10)
{
    int handle = -1;
    unsigned int bank = (unsigned int)id >> 16;
    if ((int)bank >= 0x20 && (int)bank < 0x4b)
    {
        List_48bd20 *anim = GetAnim_428320(bank, id & 0xffff);
        if (!anim)
            return -1;
        Player_4282b0 *p;
        handle = FUN_4282b0(pool, &p);
        if (handle != -1)
        {
            Item_48bd20 *last = FUN_48bd20(anim);
            int frames = (int)last->end - 1;
            p->active = 1;
            p->id = id;
            p->start = 0;
            p->f10 = f10;
            p->pool = pool;
            p->f24 = 1;
            p->time = 0;
            p->end = (float)frames;
            p->speed = 1.0f;
            p->anim = anim;
            p->last = last;
            p->owner = &g_956d88[bank];
            p->f2c = -1;
            p->frame = g_95b214;
            Identity_428320(&p->matrix);
        }
    }
    return handle;
}
KEEP_FUNCTION(FUN_428320)

// NONMATCHING: same handle/id register choice as FUN_428320
int FUN_428460(int id, int pool, int f10, int start, int end)
{
    int handle = -1;
    unsigned int bank = (unsigned int)id >> 16;
    if ((int)bank >= 0x20 && (int)bank < 0x4b)
    {
        List_48bd20 *anim = GetAnim_428320(bank, id & 0xffff);
        if (!anim)
            return -1;
        Player_4282b0 *p;
        handle = FUN_4282b0(pool, &p);
        if (handle != -1)
        {
            Item_48bd20 *last = FUN_48bd20(anim);
            p->active = 1;
            p->id = id;
            p->f10 = f10;
            p->pool = pool;
            p->f24 = 1;
            p->start = (float)start;
            p->time = start >= 0 ? (float)start : 0;
            p->end = end < 0 ? last->end - 1.0f : (float)end;
            p->speed = 1.0f;
            p->anim = anim;
            p->last = last;
            p->owner = &g_956d88[bank];
            p->f2c = -1;
            p->frame = g_95b214;
            Identity_428320(&p->matrix);
        }
    }
    return handle;
}
KEEP_FUNCTION(FUN_428460)

// NONMATCHING: EXE clears the counters with ecx/edx and loads the slot pointer before the last stores
void FUN_428600()
{
    for (int i = 0; i < 21; i++)
    {
        g_956500[i] = 0;
        g_956558[i] = 0;
    }
    for (int b = 0; b < 21; b++)
    {
        for (int k = 0; k < 0x40; k++)
            g_95e028[b].players[k].used = 0;
    }
}
