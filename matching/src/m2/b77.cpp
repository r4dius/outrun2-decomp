#include "matching.h"
#include <stdlib.h>

struct Info_46df50
{
    char pad0[0x30];
    short cost[5][2];
};

struct Car_46df50
{
    char pad0[4];
    unsigned int flags;
    char pad8[0x11 - 8];
    signed char course;
    char pad12[0x300 - 0x12];
    float best;
    char pad304[0x328 - 0x304];
    signed char rank;
    signed char place;
};

struct Slot_46df50
{
    Car_46df50 *car;
    char pad4[0x3c - 4];
};

extern unsigned char g_79fb48[];
extern Slot_46df50 g_799d18_r[];
extern Slot_46df50 g_79a2b8_r[];
extern Slot_46df50 g_799b38_r[];
extern int g_5b3fb0[];
extern int g_5b4028[];
unsigned char FUN_456d60();
Info_46df50 *FUN_4866c0(int);
unsigned int FUN_46e110();
void FUN_46de10();
void FUN_479420();
int __cdecl FUN_46e420(const void *pa, const void *pb);

// NONMATCHING: 0.99, the loop start stores the slot pointer before setting ebx = 8
void FUN_46df50(int *order, int *count, int *total)
{
    *total = 0;
    *count = 0;
    unsigned char n = FUN_456d60();
    if (n < 1)
        n = 1;
    else if (n > 4)
        n = 4;
    unsigned char level = n - 1;
    Slot_46df50 *s = g_799d18_r;
    int id = 8;
    do
    {
        if ((g_79fb48[id] & 3) != 2)
            goto next;
        Car_46df50 *c = s->car;
        unsigned int f = c->flags;
        if ((f & 1) && !(f & 2))
            goto next;
        c->place = 0x7f;
        if (!(f & 0x80))
            goto next;
        float base;
        int course = c->course;
        if (course == 0x1f || course == 0x27)
            base = -35.0f;
        else if (course == 0x28)
            base = -25.0f;
        else
            base = 0.0f;
        base -= 30.0f;
        if (base - 130.0f >= c->best)
            c->rank = 4;
        else if (base - 85.0f >= c->best)
            c->rank = 3;
        else if (base - 50.0f >= c->best)
            c->rank = 2;
        else if (base - 40.0f >= c->best)
            c->rank = 1;
        else if (5.0f >= c->best)
            c->rank = 0;
        else
            c->rank = 4;
        order[*count] = id;
        (*count)++;
        Info_46df50 *inf = FUN_4866c0(course);
        *total += inf->cost[c->rank][0];
        if (c->flags & 0x100)
            *total += inf->cost[c->rank][1];
        *total += g_5b3fb0[level * 5 + c->rank] + g_5b4028[level * 5 + c->rank];
    next:
        s++;
        id++;
    } while ((int)s < (int)g_79a2b8_r);
}

void FUN_46e170(int *order, int *count, unsigned int *total)
{
    unsigned int limit = FUN_46e110();
    for (int pass = 1; pass <= 4; pass++)
    {
        for (int i = 0; i < *count - pass && *total > limit; i++)
        {
            Car_46df50 *c = g_799b38_r[order[i]].car;
            if (c->rank == pass - 1)
            {
                Info_46df50 *inf = FUN_4866c0(c->course);
                *total -= inf->cost[c->rank][0];
                if (c->flags & 0x100)
                    *total -= inf->cost[c->rank][1];
                c->rank++;
                *total += inf->cost[c->rank][0];
                if (c->flags & 0x100)
                    *total += inf->cost[c->rank][1];
            }
        }
    }
}

void FUN_479500()
{
    int count;
    int total;
    int order[0x18];
    FUN_46de10();
    FUN_46df50(order, &count, &total);
    int n = count;
    qsort(order, n, 4, FUN_46e420);
    FUN_46e170(order, &count, (unsigned int *)&total);
    for (int i = 0; i < n; i++)
        g_799b38_r[order[i]].car->place = (char)n - (char)i - 1;
    FUN_479420();
}

KEEP_FUNCTION(FUN_479500)
