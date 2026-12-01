// Game functions from 0x4b99e0 upwards (forty-first batch).
#include "matching.h"

struct Info_m3ao
{
    int id;
};

struct Ent_m3ao
{
    char pad0[8];
    int kind;
    char padc[0x4c];
    Info_m3ao *info;
};

struct Obj_m3ao
{
    char pad0[0x80];
    Ent_m3ao *ent;
    char pad84[0x7660 - 0x84];
    int car;
};

struct Item_m3ao_85b368
{
    int type;
    int idx;
    char pad8[0x24];
};
extern Item_m3ao_85b368 g_85b368[];
extern int g_85b350;
extern unsigned char g_79fb48[];

struct Thing_m3ao
{
    char pad0[0x90];
    int model;
};

struct Slot_m3ao_799b38
{
    Thing_m3ao *obj;
    char pad4[0x38];
};
extern Slot_m3ao_799b38 g_799b38[];
void FUN_4295d0(int, void *, int, int, int, int, int, int, int);

struct Mark_m3ao
{
    int state;
    short w4;
    unsigned char flags;
    char b7;
    float pos[3];
};

struct Hook_5113d0
{
    int f0;
    Obj_m3ao *obj;
    int id;
    char padc[8];
    Mark_m3ao marks[1];

    void FUN_49a650();
    void FUN_5113d0();
};

void Hook_5113d0::FUN_5113d0()
{
    Ent_m3ao *e;
    int k;
    int i;
    FUN_49a650();
    e = obj->ent;
    if (!e)
        return;
    if (!e->info)
        return;
    if (!obj->car)
        return;
    if (e->info->id != id)
        return;
    k = e->kind;
    if (k != 4 && k != 3 && k != 2)
        return;
    for (i = 0; i < g_85b350; i++)
    {
        if ((g_79fb48[g_85b368[i].idx] & 3) == 2 && g_85b368[i].type == 7)
        {
            Thing_m3ao *t = g_799b38[g_85b368[i].idx].obj;
            switch (marks[i].state)
            {
            case 2:
                FUN_4295d0(0x460000, marks[i].pos, -1, 0, t->model, 0, 0, 1, 0);
                break;
            case 1:
                if (marks[i].flags & 1)
                    FUN_4295d0(0x46000a, marks[i].pos, -1, 0, t->model, 0, 0, 1, 0);
                else
                    FUN_4295d0(0x46000b, marks[i].pos, -1, 0, t->model, 0, 0, 1, 0);
                break;
            case 0:
                FUN_4295d0(0x46000b, marks[i].pos, -1, 0, t->model, 0, 0, 1, 0);
                break;
            }
        }
    }
}
KEEP_METHOD(void, Hook_5113d0, FUN_5113d0, ())

struct InfoI_m3ao
{
    int id;
    char pad4[0x6c];
    int f70;
};

struct InfoF_m3ao
{
    int id;
    char pad4[0x6c];
    float f70;
};

struct EntX_m3ao
{
    short w0;
    short w2;
    char pad4[4];
    int kind;
    char padc[0x18];
    int f24;
    float f28;
    char pad2c[8];
    int f34;
    char pad38[0x20];
    void *info;
};

struct Car_m3ao
{
    char pad0[0x2f0];
    unsigned char flags;
    char pad2f1[7];
    float f2f8;
    char pad2fc[0xd90 - 0x2fc];
    int fd90;
};

struct ObjX_m3ao
{
    char pad0[0x80];
    EntX_m3ao *ent;
    char pad84[0x7660 - 0x84];
    Car_m3ao *car;
    char pad7664[0x7690 - 0x7664];
    float f7690;
    float f7694;
};
extern float g_6addc4;

struct Hook_512060
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8(EntX_m3ao *);
    ObjX_m3ao *obj;
    int id;
    int fc;
    int f10;
    float f14;
    int f18;
    int f1c;
    int f20;

    void FUN_521930();
    void FUN_5114f0(EntX_m3ao *);
    void FUN_50afb0(EntX_m3ao *);
    void FUN_512000();
    void FUN_512060();
};

void Hook_512060::FUN_512060()
{
    EntX_m3ao *e;
    InfoI_m3ao *info;
    int k;
    FUN_521930();
    if (obj && (e = obj->ent) && (info = (InfoI_m3ao *)e->info) && obj->car && info->id == id)
    {
        k = e->kind;
        if (k == 1)
        {
            fc = 0;
            f10 = 0;
            f14 = 0.0f;
            f18 = 0;
            f1c = 0;
            f20 = 0;
            g_85b350 = 0;
            FUN_5114f0(e);
            FUN_50afb0(e);
            FUN_512000();
            f14 = g_6addc4 / (float)info->f70;
        }
        else if (k == 2 || k == 3)
            v8(e);
        k = e->kind;
        if (k == 4)
        {
            f20++;
            v8(e);
        }
        else if (k == 5 && e->f24 == 6)
        {
            int pts;
            if (f18 == fc)
                pts = 0x46;
            else
                pts = (int)((float)f18 / (float)fc * 7e+01f);
            if (f1c + f18 > info->f70)
                pts += (int)((float)(f1c - info->f70 + f18) * 0.5f);
            e->f34 += pts;
        }
    }
}
KEEP_METHOD(void, Hook_512060, FUN_512060, ())

struct Hook_511990
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8(EntX_m3ao *);
    ObjX_m3ao *obj;
    int id;

    void FUN_521930();
    void FUN_5114f0(EntX_m3ao *);
    void FUN_50afb0(EntX_m3ao *);
    void FUN_511730();
    void FUN_511760();
    void FUN_511990();
};

void Hook_511990::FUN_511990()
{
    EntX_m3ao *e;
    int k;
    FUN_521930();
    if (!obj)
        return;
    e = obj->ent;
    if (!e)
        return;
    if (!e->info)
        return;
    if (!obj->car)
        return;
    if (((InfoF_m3ao *)e->info)->id != id)
        return;
    k = e->kind;
    if (k == 1)
    {
        v1();
        g_85b350 = 0;
        FUN_5114f0(e);
        FUN_50afb0(e);
        FUN_511730();
    }
    else if (k == 2 || k == 3)
    {
        v8(e);
        FUN_511760();
    }
    if (e->kind == 4)
    {
        float d = obj->f7690 - obj->f7694;
        ((InfoF_m3ao *)e->info)->f70 += d;
        e->f28 += g_6addc4 / ((float)(e->w2 - e->w0) * 0.9f) * d;
        v8(e);
        FUN_511760();
        Car_m3ao *c = obj->car;
        if (!(c->flags & 2))
        {
            c->f2f8 = 0.0f;
            c->fd90 = 0;
        }
    }
}
KEEP_METHOD(void, Hook_511990, FUN_511990, ())
