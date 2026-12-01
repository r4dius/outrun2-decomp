// Demo/cutscene item events: runs the timed events of one item up to the current frame.
#include "matching.h"
#include <string.h>

struct Ev_m3cu
{
    int frame;
    int kind;
    int size;
    int args[5];
};

struct Model_m3cu
{
    int FUN_48f4e0();
    void FUN_4f2280(int);
    void FUN_4f1d30(float);
    void FUN_4f2520();
    void FUN_4f1e30(float);
    void FUN_4ed890(float);
    void FUN_4f1e60(int);
    char pad[0xa4];
};

struct Slot_m3cu
{
    int index;
    int f4;
    int type;
};

struct Node_m3cu
{
    char pad0[0x10];
    Slot_m3cu *slot;
    char pad14[0x60 - 0x14];
    int anim;
    float rate;
    int start;
};

struct Item_m3cu
{
    unsigned int flags;
    int index;
    int kind;
    int fc;
    Node_m3cu *node;
    int f14;
    int f18;
    int f1c;
    Ev_m3cu *ev;
};

struct Obj_m3cu;
typedef void (*Hook_m3cu)(Obj_m3cu *o, Item_m3cu *it, int kind, int *args);

struct Obj_m3cu
{
    char pad0[0x10];
    int frame;
    char pad14[0x2c - 0x14];
    Hook_m3cu hook;
};

extern Model_m3cu g_82f5f0[];
extern const int g_687030[];
extern const float g_62806c;

void FUN_514f60(Slot_m3cu *s, Model_m3cu *m);
int FUN_4b5230(Obj_m3cu *o);
void FUN_4249f0(int);
void FUN_4b5af0(char *text, int pos);
int FUN_448cd0(const char *name);
void FUN_514830(Slot_m3cu *s, int id, int v);
void FUN_514800(Slot_m3cu *s, int id, int v);

// NONMATCHING: FUN_4b5230 takes the object in eax in the EXE (custom convention of its own file)
void FUN_4b5c40(Obj_m3cu *o, Item_m3cu *it)
{
    if (!it->f1c)
        return;
    Ev_m3cu *e = it->ev;
    if (!e)
        return;
    Node_m3cu *nd = it->node;
    int *args = e->args;
    while (e->frame != -1 && e->frame <= o->frame)
    {
        switch (e->kind)
        {
        case 1:
            if (it->kind == 2)
            {
                Model_m3cu *m = &g_82f5f0[nd->slot->index];
                int old = m->FUN_48f4e0();
                m->FUN_4f2280(args[0]);
                m->FUN_4f1d30((float)(args[1] - 1));
                m->FUN_4f2520();
                m->FUN_4f1d30((float)(args[1] - 1));
                m->FUN_4f1e30((float)(args[2] + args[1] - 1));
                nd->anim = args[0];
                nd->start = (int)*(float *)&args[3];
                float r = g_62806c / *(float *)&args[4];
                nd->rate = r;
                m->FUN_4ed890(r);
                m->FUN_4f1e60(nd->start);
                if (m->FUN_48f4e0() != old)
                    FUN_514f60(nd->slot, m);
                if (FUN_4b5230(o))
                    FUN_514f60(nd->slot, m);
            }
            break;
        case 2:
            if ((args[0] & 0xffff) == 0x4a9)
                FUN_4249f0(g_687030[args[0] >> 16]);
            break;
        case 4:
            FUN_4249f0(g_687030[((short *)args)[1]]);
            break;
        case 6:
        {
            char buf[0x80];
            strcpy(buf, (const char *)args[0]);
            Slot_m3cu *s = nd->slot;
            if (s->type != 0x10)
                FUN_4b5af0(buf, 5);
            if (s->type == 0xf)
                strcat(buf, "_USA");
            FUN_514830(nd->slot, FUN_448cd0(buf), args[1]);
            break;
        }
        case 7:
        {
            char buf[0x80];
            strcpy(buf, (const char *)args[0]);
            Slot_m3cu *s = nd->slot;
            if (s->type != 0x10)
                FUN_4b5af0(buf, 5);
            if (s->type == 0xf)
                strcat(buf, "_USA");
            FUN_514800(nd->slot, FUN_448cd0(buf), args[1]);
            break;
        }
        case 10:
            it->flags &= ~1;
            break;
        }
        if (o->hook)
            o->hook(o, it, e->kind, args);
        e = (Ev_m3cu *)((int *)e + e->size);
        args = e->args;
    }
    it->ev = e;
}
KEEP_FUNCTION(FUN_4b5c40)
