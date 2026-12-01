// Game functions from 0x4b99e0 upwards (thirty-ninth batch).
#include "matching.h"

struct Info_m3am
{
    int id;
    char pad4[0x6c];
    float f70;
};

struct InfoI_m3am
{
    int id;
    char pad4[0x6c];
    int f70;
};

struct Ent_m3am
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
    Info_m3am *info;
    int f5c;
    int f60;
};

struct Obj_m3am
{
    char pad0[0x80];
    Ent_m3am *ent;
    char pad84[0x7660 - 0x84];
    int car;
    char pad7664[0x7690 - 0x7664];
    float f7690;
    float f7694;

    float FUN_4ff610(int, int);
};
extern int g_85b350;
extern float g_6addc4;
void FUN_45bd30(int, int, int);

struct Hook_5123e0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8(Ent_m3am *);
    Obj_m3am *obj;
    int id;
    int fc;
    float f10;

    void FUN_521930();
    void FUN_510f70(Ent_m3am *);
    void FUN_510fc0(Ent_m3am *);
    void FUN_512390();
    void FUN_5123e0();
};

void Hook_5123e0::FUN_5123e0()
{
    Obj_m3am *o;
    Ent_m3am *e;
    Info_m3am *info;
    int k;
    FUN_521930();
    o = obj;
    if (!o)
        return;
    e = o->ent;
    if (!e)
        return;
    info = e->info;
    if (!info || !o->car || info->id != id)
        return;
    k = e->kind;
    if (k == 1)
    {
        g_85b350 = 0;
        FUN_510f70(e);
        FUN_510fc0(e);
        FUN_512390();
        f10 = g_6addc4 / ((float)fc * 0.99f);
    }
    else if (k == 2 || k == 3)
        v8(e);
    k = e->kind;
    if (k == 4)
        v8(e);
    else if (k == 5 && e->f24 == 6)
        e->f34 += (int)(obj->FUN_4ff610(e->f5c, e->f60) * 70.0f);
}
KEEP_METHOD(void, Hook_5123e0, FUN_5123e0, ())

struct Hook_50f080
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8(Ent_m3am *);
    Obj_m3am *obj;
    int id;
    float fc;

    void FUN_521930();
    void FUN_50edd0(Ent_m3am *);
    void FUN_50ee20(Ent_m3am *);
    void FUN_50f080();
};

void Hook_50f080::FUN_50f080()
{
    Ent_m3am *e;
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
    if (e->info->id != id)
        return;
    k = e->kind;
    if (k == 1)
    {
        v1();
        g_85b350 = 0;
        FUN_50edd0(e);
        FUN_50ee20(e);
        fc = g_6addc4 / ((float)(e->w2 - e->w0) * 0.85f);
    }
    else if (k == 2 || k == 3)
        v8(e);
    k = e->kind;
    if (k == 4)
        v8(e);
    else if (k == 5)
    {
        v8(e);
        if (e->f24 == 6)
            e->f34 += (int)(obj->FUN_4ff610(e->f5c, e->f60) * 7e+01f);
    }
}
KEEP_METHOD(void, Hook_50f080, FUN_50f080, ())

struct Hook_50b3a0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8(Ent_m3am *);
    Obj_m3am *obj;
    int id;

    void FUN_521930();
    void FUN_5114f0(Ent_m3am *);
    void FUN_50afb0(Ent_m3am *);
    void FUN_50b350();
    void FUN_50b3a0();
};

// NONMATCHING: EXE copies the difference with movaps and adds the member from memory
void Hook_50b3a0::FUN_50b3a0()
{
    FUN_521930();
    if (obj)
    {
        Ent_m3am *e = obj->ent;
        if (e && e->info && obj->car && e->info->id == id)
        {
            int k = e->kind;
            if (k == 1)
            {
                g_85b350 = 0;
                FUN_5114f0(e);
                FUN_50afb0(e);
                FUN_50b350();
                FUN_45bd30(0x7f, 0x3c, 0xb);
            }
            else if (k == 2 || k == 3)
                v8(e);
            if (e->kind == 4)
            {
                float d = obj->f7690 - obj->f7694;
                e->info->f70 += d;
                e->f28 += g_6addc4 / ((float)(e->w2 - e->w0) * 0.9f) * d;
                v8(e);
            }
        }
    }
}
KEEP_METHOD(void, Hook_50b3a0, FUN_50b3a0, ())

struct EntI_m3am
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
    InfoI_m3am *info;
    int f5c;
    int f60;
};

struct ObjI_m3am
{
    char pad0[0x80];
    EntI_m3am *ent;
    char pad84[0x7660 - 0x84];
    int car;

    float FUN_4ff610(int, int);
};

struct Hook_511da0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8(EntI_m3am *);
    ObjI_m3am *obj;
    int id;
    int fc;
    float f10;
    int f14;
    int f18;

    void FUN_521930();
    void FUN_511b00(EntI_m3am *);
    void FUN_511b50(EntI_m3am *);
    void FUN_511d50();
    void FUN_511da0();
};

void Hook_511da0::FUN_511da0()
{
    EntI_m3am *e;
    InfoI_m3am *info;
    int k;
    FUN_521930();
    if (obj && (e = obj->ent) && (info = e->info) && obj->car && info->id == id)
    {
        k = e->kind;
        if (k == 1)
        {
            f10 = 0.0f;
            f14 = 0;
            f18 = 0;
            g_85b350 = 0;
            FUN_511b00(e);
            FUN_511b50(e);
            FUN_511d50();
            f10 = g_6addc4 / ((float)info->f70 * 0.99f);
        }
        else if (k == 2 || k == 3)
            v8(e);
        k = e->kind;
        if (k == 4)
        {
            f14++;
            v8(e);
        }
        else if (k == 5 && e->f24 == 6)
            e->f34 += (int)(obj->FUN_4ff610(e->f5c, e->f60) * 70.0f);
    }
}
KEEP_METHOD(void, Hook_511da0, FUN_511da0, ())
