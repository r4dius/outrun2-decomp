// Game functions of the m3 share (hundred-and-twenty-eighth batch).
#include "matching.h"
#include <string.h>

struct N_4f1460
{
    char pad0[0x80];
    N_4f1460 *child;

    ~N_4f1460()
    {
        delete child;
    }
};

struct N_4f1490
{
    char pad0[0x100];
    N_4f1490 *child;

    ~N_4f1490()
    {
        delete child;
    }
};

struct N_4f1570
{
    char pad0[0x80];
    N_4f1570 *child;

    ~N_4f1570()
    {
        delete child;
    }
};

struct Cell_4f15f0
{
    ~Cell_4f15f0();
    char data[0x20];
};

struct Grid_4f1650
{
    Cell_4f15f0 cells[0x20];
    Grid_4f1650 *next;

    ~Grid_4f1650();
};

struct Cell_4f1620
{
    ~Cell_4f1620();
    char data[0x20];
};

struct Grid_4f16c0
{
    Cell_4f1620 cells[0x14];
    Grid_4f16c0 *next;

    ~Grid_4f16c0();
};

struct Chunk_4f14c0;

struct Pool_4f14c0
{
    int count;
    Chunk_4f14c0 *first;
    Chunk_4f14c0 *last;
    int lastIndex;

    int *FUN_4f14c0(int);
};

struct Elem_4f15d0;
struct Chunk_4f1730;

struct Pool_4f1730
{
    int count;
    Chunk_4f1730 *head;
    Chunk_4f1730 *tail;
    int tailIndex;

    Elem_4f15d0 *FUN_4f1730(int);
};

struct Pool_m3dx
{
    int count;
    void *first;
    void *last;
    int lastIndex;
};

struct Handler_m3dx
{
    void (*fn)(int);
    char pad4[0xc];
};

extern Pool_4f14c0 g_84d90c;
extern Pool_4f14c0 g_84d91c;
extern Pool_4f14c0 g_84d92c;
extern Pool_m3dx g_84d93c;
extern Pool_m3dx g_84d94c;
extern Pool_4f1730 g_84d95c;
extern Handler_m3dx g_71ed6c[];
void FUN_580c38(void *);

// NONMATCHING: register choice: the free(*at(i)) value and the chunk child pointer land in different registers (eax/ecx) than the EXE
void FUN_4f1860()
{
    int i;
    for (i = 0; i < g_84d91c.count; i++)
        FUN_580c38((void *)*g_84d91c.FUN_4f14c0(i));
    for (i = 0; i < g_84d90c.count; i++)
        FUN_580c38((void *)*g_84d90c.FUN_4f14c0(i));
    for (int j = 0; j < g_84d95c.count; j++)
    {
        for (i = 0; i < g_84d92c.count; i++)
        {
            int *e = g_84d92c.FUN_4f14c0(i);
            if (*e == *(int *)g_84d95c.FUN_4f1730(j))
            {
                g_71ed6c[i].fn(((int *)g_84d95c.FUN_4f1730(j))[1]);
                break;
            }
        }
    }
    delete (N_4f1460 *)g_84d90c.first;
    g_84d90c.first = 0;
    g_84d90c.last = 0;
    g_84d90c.count = 0;
    g_84d90c.lastIndex = 0;
    delete (N_4f1460 *)g_84d91c.first;
    g_84d91c.first = 0;
    g_84d91c.last = 0;
    g_84d91c.count = 0;
    g_84d91c.lastIndex = 0;
    delete (N_4f1570 *)g_84d92c.first;
    g_84d92c.first = 0;
    g_84d92c.last = 0;
    g_84d92c.count = 0;
    g_84d92c.lastIndex = 0;
    delete (Grid_4f16c0 *)g_84d94c.first;
    g_84d94c.first = 0;
    g_84d94c.last = 0;
    g_84d94c.count = 0;
    g_84d94c.lastIndex = 0;
    delete (N_4f1490 *)g_84d93c.first;
    g_84d93c.first = 0;
    g_84d93c.last = 0;
    g_84d93c.count = 0;
    g_84d93c.lastIndex = 0;
    delete (Grid_4f1650 *)g_84d95c.head;
    g_84d95c.head = 0;
    g_84d95c.tail = 0;
    g_84d95c.count = 0;
    g_84d95c.tailIndex = 0;
}
KEEP_FUNCTION(FUN_4f1860)

struct Entry_4f1ba0
{
    unsigned int key;
    unsigned int value;
    int f8;
};

struct Table_4f1ba0
{
    Entry_4f1ba0 *data;
    int *count;
};

struct Link_4f1ba0
{
    int f0;
    int f4;
    int index;
    unsigned int value;
};

int FUN_4f1260(const char *s);

// Value for a name: binary search on the name hash in a sorted table, or (without a table) the
// registered name list and its links.
// NONMATCHING: draft (0.87); typed apart from the callers' declarations so they keep the opaque call
unsigned int FUN_4f1ba0(const void *name, void *table)
{
    const char *s = (const char *)name;
    Table_4f1ba0 *t = (Table_4f1ba0 *)table;
    if (t && t->data && t->count)
    {
        unsigned int h = (unsigned int)FUN_4f1260(s);
        int hi = *t->count;
        int lo = -1;
        while (hi - lo > 1)
        {
            int mid = (hi + lo) >> 1;
            if (h > t->data[mid].key)
                lo = mid;
            else
                hi = mid;
        }
        Entry_4f1ba0 *e = &t->data[hi];
        if (h != e->key)
            return 0;
        return e->value;
    }
    for (int i = 0; i < g_84d91c.count; i++)
    {
        if (!strcmp(*(const char **)g_84d91c.FUN_4f14c0(i), s))
        {
            for (int j = 0; j < g_84d95c.count; j++)
            {
                if (((Link_4f1ba0 *)g_84d95c.FUN_4f1730(j))->index == i)
                    return ((Link_4f1ba0 *)g_84d95c.FUN_4f1730(j))->value;
            }
        }
    }
    return 0;
}
