// Scripted animation player (camera tracks, model nodes, events).
#include "matching.h"
#include <math.h>
#include <string.h>

struct Track_4b6cd0
{
    int used;
    int ptr;
};

struct Cam_4b6cd0
{
    float fov;
    Track_4b6cd0 t[8];
};

struct Entry_4b6cd0
{
    int kind;
    int a;
    int b;
};

struct Header_4b6cd0
{
    int f0;
    int frames;
    float rate;
};

struct Data_4b6cd0
{
    int f0;
    Header_4b6cd0 *header;
    int count;
    Entry_4b6cd0 *entries;
    int f10;
};

struct Def_4b6cd0
{
    int kind;
    Data_4b6cd0 *data;
    Entry_4b6cd0 *extra;
};

struct Item_4b6cd0
{
    unsigned int flags;
    int index;
    int kind;
    int fc;
    int f10;
    Entry_4b6cd0 *entry;
    int f18;
    int f1c;
    int f20;
};

struct Block_4b6cd0
{
    void *base;
    int f4;
};

struct Vec3_4b6cd0
{
    float x, y, z;
};

struct Bone_4b6cd0
{
    float m[16];
};

struct Obj_4b63e0;
typedef void (*Event_4b6cd0)(Obj_4b63e0 *);

struct Obj_4b63e0
{
    unsigned int flags;
    float time;
    float length;
    float pos;
    int frame;
    int ticks;
    int f18;
    int state;
    int f20;
    Event_4b6cd0 onEnd;
    int f28;
    int f2c;
    Vec3_4b6cd0 eye;
    Vec3_4b6cd0 at;
    float fov;
    float roll;
    int f50;
    int id;
    float fade;
    Def_4b6cd0 *def;
    Data_4b6cd0 *data;
    Cam_4b6cd0 *cam;
    int nitems;
    Block_4b6cd0 *itemBlock;
    Item_4b6cd0 *items;
    Item_4b6cd0 *f74;
    float f78;
    float f7c;
    int nbones;
    Block_4b6cd0 *boneBlock;
    Bone_4b6cd0 *bones;
    char pad8c[0x118 - 0x8c];
    int f118;
    int f11c;
    int f120;
};

float FUN_513650(const Track_4b6cd0 *t, float time);

void FUN_4b5180(Obj_4b63e0 *a)
{
    Cam_4b6cd0 *c = a->cam;
    if (c)
    {
        a->eye.x = FUN_513650(&c->t[0], a->time);
        a->eye.y = FUN_513650(&c->t[1], a->time);
        a->eye.z = FUN_513650(&c->t[2], a->time);
        a->at.x = FUN_513650(&c->t[3], a->time);
        a->at.y = FUN_513650(&c->t[4], a->time);
        a->at.z = FUN_513650(&c->t[5], a->time);
        float r = FUN_513650(&c->t[7], a->time);
        a->fov = (float)atan(c->fov * 0.5f / (r * 0.03937f)) * 2.0f;
        a->roll = FUN_513650(&c->t[6], a->time);
    }
}

void FUN_440cd0(int *);
void FUN_42e020(int, int, int);

void FUN_4b52e0(Obj_4b63e0 *a)
{
    if (a->boneBlock)
        FUN_440cd0((int *)&a->boneBlock);
    a->nbones = 0;
    a->bones = 0;
    if (a->nitems && a->items)
    {
        for (int i = 0; i < a->nitems; i++)
        {
            Item_4b6cd0 *it = &a->items[i];
            switch (it->kind)
            {
            case 2:
                if (it->f10)
                    FUN_440cd0(&it->fc);
                break;
            }
        }
        FUN_42e020(0, 0, 0x3c);
        if (a->itemBlock)
            FUN_440cd0((int *)&a->itemBlock);
        a->items = 0;
        a->nitems = 0;
    }
}

static inline void Fix_4b6cd0(Track_4b6cd0 *t, const Obj_4b63e0 *a)
{
    if (t->used)
        t->ptr += (int)a->data;
}

void FUN_4b5380(Cam_4b6cd0 *c, Obj_4b63e0 *a)
{
    Fix_4b6cd0(&c->t[0], a);
    Fix_4b6cd0(&c->t[1], a);
    Fix_4b6cd0(&c->t[2], a);
    Fix_4b6cd0(&c->t[3], a);
    Fix_4b6cd0(&c->t[4], a);
    Fix_4b6cd0(&c->t[5], a);
    Fix_4b6cd0(&c->t[6], a);
    Fix_4b6cd0(&c->t[7], a);
}

struct Node_4b54e0
{
    char pad0[0x2c];
    int f2c;
    Track_4b6cd0 *tracks;
    char pad34[4];
    Node_4b54e0 *next;
};

struct Model_4b54e0
{
    char pad0[8];
    int f8;
    Node_4b54e0 *head;
};

void FUN_4b54e0(Model_4b54e0 *m, Obj_4b63e0 *a)
{
    if (m->head)
    {
        m->f8 += (int)a->data;
        m->head = (Node_4b54e0 *)((char *)m->head + (int)a->data);
        for (Node_4b54e0 *n = m->head; n; n = n->next)
        {
            if (n->f2c)
                n->f2c += (int)a->data;
            if (n->tracks)
                n->tracks = (Track_4b6cd0 *)((char *)n->tracks + (int)a->data);
            if (n->next)
                n->next = (Node_4b54e0 *)((char *)n->next + (int)a->data);
            Track_4b6cd0 *t = n->tracks;
            if (t)
            {
                Fix_4b6cd0(&t[0], a);
                Fix_4b6cd0(&t[1], a);
                Fix_4b6cd0(&t[2], a);
                Fix_4b6cd0(&t[3], a);
                Fix_4b6cd0(&t[4], a);
                Fix_4b6cd0(&t[5], a);
                Fix_4b6cd0(&t[6], a);
                Fix_4b6cd0(&t[7], a);
                Fix_4b6cd0(&t[8], a);
                Fix_4b6cd0(&t[9], a);
            }
        }
    }
}

struct Ctx_4b53f0;
struct Node_4b53f0;
void FUN_4b53f0(Ctx_4b53f0 *c, Node_4b53f0 *n);
struct Owner_4b55d0;
struct Inst_4b55d0
{
    void FUN_4b55d0(Owner_4b55d0 *owner);
};
struct Reloc_4b5630;
struct Base_4b5630;
void FUN_4b5630(Reloc_4b5630 *e, const Base_4b5630 *o);

struct Pair_4b6430
{
    int used;
    int ptr;
};

void FUN_4b6430(Obj_4b63e0 *a)
{
    Data_4b6cd0 *d = a->data;
    for (int i = 0; i < d->count; i++)
    {
        Entry_4b6cd0 *e = &d->entries[i];
        if (e->a)
            e->a += (int)d;
        if (e->b)
            e->b += (int)d;
        switch (e->kind)
        {
        case 0:
            FUN_4b5380((Cam_4b6cd0 *)e->a, a);
            break;
        case 1:
            FUN_4b53f0((Ctx_4b53f0 *)a, (Node_4b53f0 *)e->a);
            break;
        case 2:
            FUN_4b54e0((Model_4b54e0 *)e->a, a);
            ((Inst_4b55d0 *)e->b)->FUN_4b55d0((Owner_4b55d0 *)a);
            break;
        case 6:
            FUN_4b5630((Reloc_4b5630 *)e->a, (const Base_4b5630 *)a);
            break;
        case 5:
        {
            Pair_4b6430 *p = (Pair_4b6430 *)e->a;
            if (p->used)
                p->ptr += (int)a->data;
            p++;
            if (p->used)
                p->ptr += (int)a->data;
            break;
        }
        }
    }
}

void FUN_440d10(int);
void FUN_440d50(int);
void FUN_440d30();
void FUN_440d70();
void FUN_49a650(...);
extern "C" void *malloc(unsigned int);
struct Vec3_483e10;
void FUN_483e10(Vec3_483e10 *eye, Vec3_483e10 *up, int *a, int *b);
struct Ctx_4b6510;
struct Node_4b6510;
void FUN_4b6510(Ctx_4b6510 *c, Node_4b6510 *n);
void FUN_4b65b0(Item_4b6cd0 *it);

// NONMATCHING: register allocation; needs FUN_4b65b0 (item in ebx, Matching 4) (0.59)
void FUN_4b66b0(Obj_4b63e0 *a)
{
    Data_4b6cd0 *d = a->data;
    if (!d)
        return;
    int n = d->count;
    if (a->def->extra)
        n++;
    a->nitems = n;
    if (!a->nitems)
        return;
    FUN_440d10(0);
    FUN_440d50(0);
    void *mem = malloc(a->nitems * sizeof(Item_4b6cd0) + sizeof(Block_4b6cd0));
    Block_4b6cd0 *b = (Block_4b6cd0 *)((Item_4b6cd0 *)mem + a->nitems);
    b->base = mem;
    b->f4 = 0;
    a->itemBlock = b;
    FUN_440d30();
    FUN_440d70();
    FUN_49a650(a->itemBlock);
    FUN_49a650(a->itemBlock);
    a->items = (Item_4b6cd0 *)a->itemBlock->base;
    int i;
    for (i = 0; i < d->count; i++)
    {
        Item_4b6cd0 *it = &a->items[i];
        Entry_4b6cd0 *e = &d->entries[i];
        it->flags = 1;
        it->index = i;
        it->kind = e->kind;
        it->f18 = e->a;
        it->entry = e;
        it->f1c = e->b;
        it->f20 = e->b;
        switch (e->kind)
        {
        case 0:
            a->cam = (Cam_4b6cd0 *)e->a;
            FUN_4b5180(a);
            FUN_483e10((Vec3_483e10 *)&a->eye, (Vec3_483e10 *)&a->at, (int *)&a->roll, (int *)&a->fov);
            break;
        case 1:
            it->f10 = it->f18;
            FUN_4b6510((Ctx_4b6510 *)a, (Node_4b6510 *)e->a);
            break;
        case 2:
            FUN_4b65b0(it);
            break;
        case 5:
            a->f74 = it;
            break;
        case 6:
            it->flags = 0x81;
            break;
        }
    }
    Entry_4b6cd0 *x = a->def->extra;
    if (x)
    {
        Item_4b6cd0 *it = &a->items[a->nitems - 1];
        it->flags = 1;
        it->index = i;
        it->kind = x->kind;
        it->f18 = x->a;
        it->entry = x;
        it->f1c = x->b;
        it->f20 = x->b;
    }
    if (a->nbones)
    {
        FUN_440d10(0);
        FUN_440d50(0);
        void *mem2 = malloc(a->nbones * sizeof(Bone_4b6cd0) + sizeof(Block_4b6cd0));
        Block_4b6cd0 *b2 = (Block_4b6cd0 *)((Bone_4b6cd0 *)mem2 + a->nbones);
        b2->base = mem2;
        b2->f4 = 0;
        a->boneBlock = b2;
        FUN_440d30();
        FUN_440d70();
        FUN_49a650(a->boneBlock);
        FUN_49a650(a->boneBlock);
        a->bones = (Bone_4b6cd0 *)a->boneBlock->base;
        memset(a->bones, 0, a->nbones * sizeof(Bone_4b6cd0));
    }
}

int FUN_51b740(int id, int which);

void FUN_4b6a70(Obj_4b63e0 *a)
{
    a->flags |= 0x1008;
    a->state = 3;
    a->onEnd = (Event_4b6cd0)FUN_51b740(a->id, 0);
    a->f28 = FUN_51b740(a->id, 1);
    a->f2c = FUN_51b740(a->id, 2);
    a->length = 0.0f;
    a->time = 0.0f;
    a->pos = 0.0f;
    a->fade = 0.0f;
    a->frame = 0;
    a->f74 = 0;
    a->f78 = 1.0f;
    a->f7c = 1.0f;
    FUN_4b66b0(a);
    a->length = (float)a->data->header->frames / a->data->header->rate;
}

struct Item_44f880;
int FUN_44f880(const Item_44f880 *it);
struct Item_44fc60;
void FUN_44fc60(Item_44fc60 *it, int *a, int *b, int *res);
int FUN_44fd80(const char *name, int arg);

// NONMATCHING: the EXE keeps the result 1 in edi and receives the object in esi; 3052 folds the constant and uses eax (0.54)
int FUN_4b6b00(Obj_4b63e0 *a)
{
    Def_4b6cd0 *def = a->def;
    int r = 1;
    switch (a->f120)
    {
    case 0:
        if (!def->data)
        {
            a->f120 = 2;
            return 0;
        }
        a->f11c = FUN_44fd80((const char *)def->data, 9);
        a->f120 = r;
        break;
    case 1:
        if (FUN_44f880((const Item_44f880 *)a->f11c))
        {
            int size;
            FUN_44fc60((Item_44fc60 *)a->f11c, (int *)&a->data, &size, &a->f118);
            if (a->f118)
            {
                Data_4b6cd0 *d = a->data;
                d->entries = (Entry_4b6cd0 *)((char *)d->entries + (int)d);
                d->header = (Header_4b6cd0 *)((char *)d->header + (int)d);
                if (d->f10)
                    d->f10 += (int)d;
                FUN_4b6430(a);
            }
            a->f11c = 0;
            a->f120 = 2;
            return 0;
        }
        break;
    default:
        return 0;
    }
    return r;
}

struct Sub_4b5b20
{
    int f0;
    unsigned int flags;
};

struct Node_4b5b20
{
    int f0;
    float v[9];
    char pad28[4];
    int *bone;
    Track_4b6cd0 *tracks;
    char pad34[4];
    Node_4b5b20 *next;
};

struct Model_4b5b20
{
    char pad0[0xc];
    Node_4b5b20 *head;
};

struct Inst_4b5b20
{
    unsigned int flags;
    int f4;
    Model_4b5b20 *model;
    int fc;
    Sub_4b5b20 *sub;
    char pad14[0x20 - 0x14];
    float m[16];
};

void FUN_409f30();
void FUN_40a170(Bone_4b6cd0 *m);
void FUN_40a2d0(float *v);
void FUN_40a4e0(float *v);
void FUN_40a0d0(float *m);
void FUN_40a010();
void FUN_487d10(Sub_4b5b20 *s, float *m);

void FUN_4b5b20(Item_4b6cd0 *it, Obj_4b63e0 *a)
{
    Inst_4b5b20 *o = (Inst_4b5b20 *)it->f10;
    Node_4b5b20 *n = o->model->head;
    o->flags |= 0x200;
    o->sub->flags |= 0x8000;
    FUN_409f30();
    for (; n; n = n->next)
    {
        int plain = 1;
        if (n->bone)
        {
            FUN_40a170(&a->bones[n->bone[13]]);
            plain = 0;
        }
        Track_4b6cd0 *t = n->tracks;
        if (t)
        {
            for (int i = 0; i < 10; i++)
            {
                if (t[i].used)
                {
                    float v = FUN_513650(&t[i], a->time);
                    if (i == 9)
                    {
                        if (v < 0.5f)
                        {
                            o->flags &= ~0x200;
                            o->sub->flags &= ~0x8000;
                        }
                    }
                    else
                        n->v[i] = v;
                }
            }
        }
        else if (!plain)
            continue;
        FUN_40a2d0(&n->v[0]);
        FUN_40a4e0(&n->v[3]);
    }
    FUN_40a0d0(o->m);
    if (o->flags & 0x200)
        FUN_487d10(o->sub, o->m);
    FUN_40a010();
}

struct Ctx_4b5c40;
void FUN_4b5c40(Obj_4b63e0 *a, Item_4b6cd0 *it);
struct Ctx_4b5670;
struct Node_4b5670;
void FUN_4b5670(Ctx_4b5670 *ctx, Node_4b5670 *n);
void FUN_420560();

struct Cue_4b68f0
{
    int start;
    int f4;
    int size;
    int done;
    int length;
};

// NONMATCHING: the EXE dispatches the item kind through an 8-entry jump table; 3052 emits a compare chain (0.80)
void FUN_4b68f0(Obj_4b63e0 *a)
{
    for (int i = 0; i < a->nitems; i++)
    {
        Item_4b6cd0 *it = &a->items[i];
        if (!(it->flags & 1))
            continue;
        if ((a->flags & 0x40) && !(it->flags & 0x80))
            continue;
        FUN_4b5c40(a, it);
        switch (it->kind)
        {
        case 8:
        {
            Cue_4b68f0 *c = (Cue_4b68f0 *)it->f1c;
            while (c->start != -1)
            {
                if (c->start < a->frame && c->start + c->length > a->frame && !c->done)
                    FUN_420560();
                c = (Cue_4b68f0 *)((int *)c + c->size);
            }
            break;
        }
        case 1:
            FUN_4b5670((Ctx_4b5670 *)a, (Node_4b5670 *)it->f18);
            break;
        case 2:
            FUN_4b5b20(it, a);
            break;
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            break;
        }
    }
}

float FUN_4af520(float);

void FUN_4b6bd0(Obj_4b63e0 *a)
{
    float step = 1.0f;
    if (a->f74)
    {
        Track_4b6cd0 *t = (Track_4b6cd0 *)a->f74->f18;
        if (t[0].used)
            a->f7c = FUN_513650(&t[0], a->time);
        a->f78 = a->f7c;
        t++;
        if (t->used)
            a->f78 = FUN_513650(t, a->time);
        FUN_4af520(a->f78);
        step = a->f7c;
    }
    if (a->flags & 0x40)
        step = 0.0f;
    a->pos = step + a->pos;
    a->frame = (int)a->pos;
    a->time = a->pos * (1.0f / 60.0f);
    if (a->time > a->length)
        a->flags |= 4;
    if (a->time > a->length)
        a->time = a->length;
    FUN_4b5180(a);
    FUN_483e10((Vec3_483e10 *)&a->eye, (Vec3_483e10 *)&a->at, (int *)&a->roll, (int *)&a->fov);
    FUN_4b68f0(a);
    if (!(a->flags & 0x40))
    {
        if (a->onEnd)
            a->onEnd(a);
        if (a->flags & 2)
            a->flags &= ~2;
        if (a->flags & 4)
        {
            a->state = 5;
            if (a->flags & 0x800)
                a->state = 4;
        }
    }
}

void FUN_4b52e0(Obj_4b63e0 *a);

void FUN_4b63e0(Obj_4b63e0 *o)
{
    Def_4b6cd0 *def = o->def;
    if (o->flags && def)
    {
        if (def->kind == 1 && o->f118)
            FUN_440cd0(&o->f118);
        o->data = 0;
        FUN_4b52e0(o);
        FUN_4af520(1.0f);
        o->flags = 0;
    }
}

void FUN_44fd00();
void FUN_42ebf0();
void FUN_4489f0();
void FUN_440b20();

void FUN_4b6690(Obj_4b63e0 *o)
{
    FUN_44fd00();
    FUN_42ebf0();
    FUN_4489f0();
    FUN_4b63e0(o);
    FUN_440b20();
}
KEEP_FUNCTION(FUN_4b6690)

extern Def_4b6cd0 g_717d68[];

void FUN_4b6cd0(Obj_4b63e0 *a)
{
    a->ticks++;
    if (a->state == 1)
    {
        Def_4b6cd0 *def = &g_717d68[a->id];
        a->def = def;
        a->data = def->data;
        if (def->kind == 1)
        {
            a->state = 2;
            a->f118 = 0;
            a->f11c = 0;
            a->f120 = 0;
        }
    }
    switch (a->state)
    {
    case 1:
        FUN_4b6a70(a);
        if (a->state == 3)
            FUN_4b6bd0(a);
        break;
    case 2:
        if (!FUN_4b6b00(a))
        {
            FUN_4b6a70(a);
            FUN_4b6bd0(a);
            a->state = 3;
        }
        break;
    case 3:
        FUN_4b6bd0(a);
        break;
    case 5:
        FUN_4b63e0(a);
        a->state = 0;
        break;
    }
    if (a->flags & 1)
    {
        if (a->flags & 8)
        {
            if (a->flags & 0x1000)
            {
                float end = a->length * 60.0f;
                if ((float)a->frame > end - 20.0f)
                {
                    a->fade = (end - (float)a->frame) * 0.05f;
                    return;
                }
                if (a->fade < 1.0f)
                {
                    a->fade += 0.05f;
                    a->fade = 1.0f > a->fade ? a->fade : 1.0f;
                }
            }
            else if (a->fade > 0.0f)
            {
                a->fade -= 0.05f;
                a->fade = a->fade > 0.0f ? a->fade : 0.0f;
            }
        }
        else
            a->fade = 0.0f;
    }
}
KEEP_FUNCTION(FUN_4b6cd0)

void FUN_40ec60(int);
void FUN_401050();
int FUN_453300();
unsigned int FUN_455b20();
extern int g_842854;

void FUN_4b6e30()
{
    FUN_40ec60(-1);
    FUN_401050();
    if (FUN_453300() && FUN_455b20() <= 0)
        FUN_49a650(1);
    else
        FUN_49a650(0);
    FUN_49a650(0, 0);
    g_842854 = -1;
}
KEEP_FUNCTION(FUN_4b6e30)
