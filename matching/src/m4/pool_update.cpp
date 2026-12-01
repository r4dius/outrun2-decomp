#include "matching.h"
// Runs the update callback of every pool item and collects the idle ones.

struct Pool_418540;

struct Item_418540
{
    int state;
    char pad4[0x18];
    void (*update)(Item_418540 *item, Pool_418540 *pool);
};

struct Pool_418540
{
    int pad0;
    unsigned int count;
    char pad8[0x58];
    Item_418540 **idle;
    int idleCount;
    int stride;
    int failed;
};

void FUN_418540(Item_418540 *item, Pool_418540 *pool)
{
    int failed = 0;
    pool->idleCount = 0;
    for (unsigned int i = 0; i < pool->count; i++, item = (Item_418540 *)((char *)item + pool->stride))
    {
        if (item->update)
        {
            item->update(item, pool);
            if (item->state & 0x80000000)
                failed++;
        }
        else if (pool->idle)
        {
            pool->idle[pool->idleCount++] = item;
        }
    }
    pool->failed = failed;
}
