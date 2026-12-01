// flags: /O2 /Ob1 /Gy /arch:SSE
// Game functions from 0x4b99e0 upwards (first batch).
#include "matching.h"
#include <string.h>

struct Obj_465250
{
    void FUN_465250();
};

struct Obj_4c5440
{
    int pad;
    Obj_465250 inner;

    void FUN_4c5440();
};

void Obj_4c5440::FUN_4c5440()
{
    inner.FUN_465250();
}
KEEP_METHOD(void, Obj_4c5440, FUN_4c5440, ())

struct Obj_4d3dd0
{
    char pad[0x18];
    Obj_465250 inner;

    void FUN_4d3dd0();
};

void Obj_4d3dd0::FUN_4d3dd0()
{
    inner.FUN_465250();
}
KEEP_METHOD(void, Obj_4d3dd0, FUN_4d3dd0, ())

struct Obj_4eb900
{
    int FUN_4eb900(int);
};

int Obj_4eb900::FUN_4eb900(int)
{
    return 1;
}
KEEP_METHOD(int, Obj_4eb900, FUN_4eb900, (int))

struct Obj_4f15d0
{
    char pad[0x10];
    int f10;
    int f14;
    int f18;
    int f1c;

    Obj_4f15d0 *FUN_4f15d0();
};

Obj_4f15d0 *Obj_4f15d0::FUN_4f15d0()
{
    f10 = 0;
    f14 = 0;
    f18 = 0;
    f1c = 0;
    return this;
}
KEEP_METHOD(Obj_4f15d0 *, Obj_4f15d0, FUN_4f15d0, ())

struct Item_4c3510
{
    int id;
    char pad4[6];
    unsigned char flags;
    char padb[0xa];
    unsigned char kind;
};
void FUN_4c2ac0(int, unsigned char);

void FUN_4c3510(Item_4c3510 *item)
{
    item->flags |= 1;
    FUN_4c2ac0(item->id, item->kind);
}
KEEP_FUNCTION(FUN_4c3510)

struct Rect_4ff680
{
    int a;
    short b0;
    short b2;
    int c;
    int d;
};

struct Obj_4ff680
{
    char pad[0x5814];
    int f5814;
    Rect_4ff680 rect;

    void FUN_4ff680();
};

void Obj_4ff680::FUN_4ff680()
{
    f5814 = 1;
Rect_4ff680 *r = &rect;
    memset(r, 0, sizeof(*r));
    r->b2 = -1;
}
KEEP_METHOD(void, Obj_4ff680, FUN_4ff680, ())

struct Key_4dfde0
{
    int a;
    int b;
    int c;
    int d;
    char e;
};

struct List_4edcf0
{
    void FUN_4edcf0(Key_4dfde0 *);
};

struct Obj_4dfde0
{
    char pad[0x1a30];
    List_4edcf0 list;
    char pad2[0x1b48 - 0x1a31];
    Key_4dfde0 key;

    void FUN_4dfde0();
};

void Obj_4dfde0::FUN_4dfde0()
{
    Key_4dfde0 *k = &key;
    memset(k, 0, 0x11);
    list.FUN_4edcf0(k);
}
KEEP_METHOD(void, Obj_4dfde0, FUN_4dfde0, ())

struct Stream_491860
{
    void FUN_491860(void *, int);
};
extern int g_7d68a4;
extern char g_850b24;

char FUN_515780(Stream_491860 *s)
{
    unsigned char v;
    s->FUN_491860(&v, 1);
    if (v == g_7d68a4)
        g_850b24 = 1;
    return 1;
}
KEEP_FUNCTION(FUN_515780)

struct Node_4ed360
{
    int f0;
    int f4;
    int f8;
    int fc;
    char pad[0x174 - 0x10];
    Node_4ed360 *next;
};

struct List_4ed360
{
    int current;
    int count;
    Node_4ed360 *head;
    char padc[0x30 - 0xc];
    char limited;
    char pad31[7];
    int limit;

    Node_4ed360 *at(int index)
    {
        int i = 0;
        for (Node_4ed360 *n = head; n; n = n->next, i++)
        {
            if (i == index)
                return n;
        }
        return 0;
    }
    void FUN_4ed300(int);
    void FUN_4ed360(int);
    void FUN_4ed8d0();
    int FUN_4ed810();
};

// NONMATCHING: register allocation of the two counters (one stays on the stack in the EXE).
int List_4ed360::FUN_4ed810()
{
    int used = 0;
    int empty = 0;
    int i;
    int n;
    for (i = 0; i < count; i++)
    {
        if (!(at(i)->f8))
            empty++;
        else
            used++;
    }
    if (!limited)
        return used;
    n = count - empty + 1;
    if (limit < n)
        n = limit;
    return n;
}
KEEP_METHOD(int, List_4ed360, FUN_4ed810, ())

void List_4ed360::FUN_4ed8d0()
{
    int i;
    for (i = 0; i < count; i++)
    {
        if (at(i)->f8 && at(i)->fc)
        {
            current = i;
            return;
        }
    }
}
KEEP_METHOD(void, List_4ed360, FUN_4ed8d0, ())

void List_4ed360::FUN_4ed300(int index)
{
    at(index)->fc = 0;
    if (index == current && index + 1 < count && at(index + 1)->fc)
        current++;
}

void List_4ed360::FUN_4ed360(int index)
{
    FUN_4ed300(index);
    at(index)->f8 = 0;
}
KEEP_METHOD(void, List_4ed360, FUN_4ed360, (int))

extern float g_5ced30[24];

struct Gauge_4ef260
{
    float value;
    int f4;
    int level;

    __declspec(dllexport) Gauge_4ef260();
    void FUN_4ef150(int);
};

// NONMATCHING: LTCG keeps the stack argument but lets the caller keep ecx across the call (3052 moves the argument to a register).
void Gauge_4ef260::FUN_4ef150(int index)
{
    float step;
    int i;
    value = g_5ced30[index] - 40.909092f;
    if (2100.0f > value)
        step = 32.0f;
    else if (2400.0f > value)
        step = 24.0f;
    else
        step = 16.0f;
    value = step * 0.0f + value;
    if (0.0f > value)
        value = 0.0f;
    for (i = 0; i < 24; i++)
    {
        if (g_5ced30[i] > value)
        {
            level = i;
            return;
        }
    }
    level = -1;
}

Gauge_4ef260::Gauge_4ef260()
{
    f4 = 0;
    FUN_4ef150(9);
}
