// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Particle pools: random spawn values and free slot lookup.

struct Random_4182d0
{
    int seed;
    int mul;
    int mask;
    float scale;
    float offset;
};
extern Random_4182d0 g_74e980;
extern int g_8a8ce8;

// NONMATCHING: EXE keeps the unshifted seed in a second register for the high bits
float FUN_4182d0(Random_4182d0 *r)
{
    float scale = r->scale;
    int seed = r->mul * g_8a8ce8;
    float offset = r->offset;
    int mask = r->mask;
    g_8a8ce8 = seed;
    int sum = (seed >> 16) & mask;
    for (int i = 0; i < 5; i++)
    {
        seed = (seed >> 1) & 0x7fffffff;
        sum += seed & mask;
    }
    return scale * sum - offset;
}

struct Particle_418350;
typedef void (*Spawn_418350)(Particle_418350 *, struct Pool_418350 *);

struct Particle_418350
{
    int f0;
    float v[6];
    Spawn_418350 spawn;
};

struct Pool_418350
{
    int f0;
    unsigned int count;
    char *items;
    Spawn_418350 spawn;
    int threshold;
    float base[6];
    float range[6];
    char pad44[0x1c];
    Particle_418350 **freeList;
    int freeCount;
    int stride;
    int spawned;
    char pad70[0x14];
};
extern Pool_418350 *g_95af50;
extern Pool_418350 g_8a8d18[];

void FUN_418350(Particle_418350 *p)
{
    Pool_418350 *pool = g_95af50;
    Spawn_418350 spawn = pool->spawn;
    if (!p)
        return;
    g_8a8ce8 = g_74e980.seed * g_74e980.mul;
    if (((g_8a8ce8 >> 16) & g_74e980.mask) <= pool->threshold)
    {
        p->spawn = spawn;
        p->v[0] = FUN_4182d0(&g_74e980) * pool->range[0] + pool->base[0];
        p->v[1] = FUN_4182d0(&g_74e980) * pool->range[1] + pool->base[1];
        p->v[2] = FUN_4182d0(&g_74e980) * pool->range[2] + pool->base[2];
        p->v[3] = FUN_4182d0(&g_74e980) * pool->range[3] + pool->base[3];
        p->v[4] = FUN_4182d0(&g_74e980) * pool->range[4] + pool->base[4];
        p->v[5] = FUN_4182d0(&g_74e980) * pool->range[5] + pool->base[5];
        pool->spawned++;
        spawn(p, pool);
    }
    g_74e980.seed = g_8a8ce8;
}

// NONMATCHING: EXE loads the slot count before the free list
Particle_418350 *FUN_418420(int index)
{
    unsigned int count = g_8a8d18[index].count;
    Particle_418350 **freeList = g_8a8d18[index].freeList;
    int stride = g_8a8d18[index].stride;
    char *items = g_8a8d18[index].items;
    Pool_418350 *pool = &g_8a8d18[index];
    g_95af50 = pool;
    if (freeList)
    {
        if (pool->freeCount > 0)
            return freeList[--pool->freeCount];
        return 0;
    }
    for (unsigned int i = 0; i < count; i++)
    {
        if (!((Particle_418350 *)(items + i * stride))->spawn)
            return (Particle_418350 *)(items + i * stride);
    }
    return 0;
}
