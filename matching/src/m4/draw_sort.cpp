// Sorts the queued transparent draws by depth.
#include "matching.h"

struct Key_4499e0
{
    float key;
    int a;
    int b;
};

struct Tail_406490
{
    void *base;
    int kind;
};

extern int g_8999b4;
extern Key_4499e0 g_864f18[];

void FUN_440d10(int);
void FUN_440d50(int);
void *FUN_580253(unsigned int);
int FUN_440d30();
int FUN_440d70();
void FUN_440cd0(Tail_406490 **pp);
void FUN_4499e0(Key_4499e0 **a, int lo, int hi);

#define TEMP_ALLOC_406490(type, count, out)     do     {         FUN_440d10(0);         FUN_440d50(1);         char *p_ = (char *)FUN_580253((count) * sizeof(type) + 8);         Tail_406490 *t_ = (Tail_406490 *)(p_ + (count) * sizeof(type));         t_->base = p_;         t_->kind = 4;         out = t_;         FUN_440d30();         FUN_440d70();     } while (0)

// NONMATCHING: ecx/edx swap between the count and the entry pointer
void FUN_406490()
{
    if (g_8999b4 <= 1)
        return;
    Tail_406490 *keys;
    TEMP_ALLOC_406490(Key_4499e0 *, g_8999b4, keys);
    Key_4499e0 **order = (Key_4499e0 **)keys->base;
    if (!order)
        return;
    Tail_406490 *copy;
    TEMP_ALLOC_406490(Key_4499e0, g_8999b4, copy);
    Key_4499e0 *sorted = (Key_4499e0 *)copy->base;
    if (!sorted)
    {
        FUN_440cd0(&keys);
        return;
    }
    int n = g_8999b4;
    int i;
    for (i = 0; i < n; i++)
        order[i] = &g_864f18[i];
    FUN_4499e0(order, 0, n - 1);
    n = g_8999b4;
    for (i = 0; i < n; i++)
        sorted[i] = *order[i];
    for (i = 0; i < n; i++)
        g_864f18[i] = sorted[i];
    FUN_440cd0(&keys);
    FUN_440cd0(&copy);
}
