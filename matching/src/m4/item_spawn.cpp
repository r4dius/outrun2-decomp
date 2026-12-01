#include "matching.h"
#include <string.h>
#include <stdlib.h>
// Allocates and initialises the runtime object of a scene item.

struct Entry_4b65b0
{
    int f0;
    int mode;
};

struct Item_4b6cd0
{
    unsigned int flags;
    int index;
    int kind;
    int handle;
    void *object;
    void *entry;
    Entry_4b65b0 *def;
    int f1c;
    int f20;
};

struct Object_4b65b0
{
    int flags;
    int mode;
    Entry_4b65b0 *def;
    int slot;
    int car;
    char pad14[0x5c];
};

struct Tail_4b65b0
{
    void *data;
    int f4;
};

struct Slot_4b65b0
{
    int car;
    char pad4[0x38];
};

void FUN_440d10_s(int);
void FUN_440d50_s(int);
int FUN_440d30_s();
int FUN_440d70_s();
void FUN_49a650_p(void *);
void FUN_440cc0_s(int *dst, const int *src);
int FUN_4b5a80(int mode);
int FUN_440890();
void FUN_487c30(int car, unsigned char mode);
void FUN_487d40(int car, int flag);
extern Slot_4b65b0 g_799b38[];

void FUN_4b65b0(Item_4b6cd0 *it)
{
    Tail_4b65b0 *t = 0;
    FUN_440d10_s(0);
    FUN_440d50_s(0);
    void *buf = malloc(0x78);
    Tail_4b65b0 *tail = (Tail_4b65b0 *)((char *)buf + 0x70);
    tail->data = buf;
    tail->f4 = 0;
    t = tail;
    FUN_440d30_s();
    FUN_440d70_s();
    if (!t)
        return;
    FUN_49a650_p(t);
    FUN_49a650_p(t);
    Object_4b65b0 *o = (Object_4b65b0 *)t->data;
    memset(o, 0, sizeof(*o));
    it->object = o;
    FUN_440cc0_s(&it->handle, (const int *)&t);
    Entry_4b65b0 *def = it->def;
    o->def = def;
    o->mode = FUN_4b5a80(def->mode);
    o->flags = 0x200;
    o->slot = FUN_440890();
    if (o->slot == 0x19a)
    {
        o->car = 0;
        return;
    }
    o->car = g_799b38[o->slot].car;
    FUN_487c30(o->car, o->mode);
    FUN_487d40(o->car, 0);
}
