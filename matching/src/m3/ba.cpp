// Game functions from 0x4b99e0 upwards (fifty-third batch).
#include "matching.h"

struct Cfg_m3ba_535ef0
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
};

struct Game_m3ba_4035f0
{
    Cfg_m3ba_535ef0 *FUN_535ef0();
    void FUN_440ea0(int, int, int, int, int, int, int, int);
};
Game_m3ba_4035f0 *FUN_4035f0();

struct List_m3ba_659930
{
    int FUN_48fb40(int, int, int);
};
extern List_m3ba_659930 g_659930;

struct Panel_m3ba_51c600
{
    void FUN_51c600();
    void FUN_51c440(int, int);
    void FUN_51f280(unsigned char, unsigned char, int);
};
extern char g_6255d5[];
extern char g_7d68bc;
extern int g_68fa84;
void FUN_48ee80(char *, const char *);

struct Menu_4caa10
{
    char pad0[0x34];
    int f34;
    char pad38[0xec - 0x38];
    int fec;
    char padf0[0x33c - 0xf0];
    Panel_m3ba_51c600 panel;
    char pad33d[0x26459 - 0x33d];
    char page;
    char pad2645a[0x271e0 - 0x2645a];
    char b271e0;
    char pad271e1[3];
    char name[0x40];
    char pad27224[0x27f98 - 0x27224];
    int f27f98;

    void FUN_4ca400(int, int, int);
    void FUN_4ca740();
    void FUN_4caa10();
};

void Menu_4caa10::FUN_4caa10()
{
    char p;
    b271e0 = 0;
    FUN_48ee80(name, g_6255d5);
    f34 = 0;
    panel.FUN_51c600();
    if (FUN_4035f0()->FUN_535ef0()->mode != 1)
    {
        if (f27f98 == 5)
            panel.FUN_51c440(5, 0);
        else
            panel.FUN_51c440(6, 0);
    }
    else if (fec < 2)
    {
        f27f98 = 6;
        g_68fa84 = 5;
        panel.FUN_51c440(6, 0);
    }
    else
    {
        f27f98 = 5;
        g_68fa84 = 4;
        panel.FUN_51c440(1, 0);
    }
    if (g_7d68bc)
    {
        p = page;
        if (p == 0 || p == 4 || p == 6 || p == 5)
        {
            if (fec < 2 && (p == 4 || p == 6 || p == 5))
            {
                page = 0;
                Game_m3ba_4035f0 *g = FUN_4035f0();
                g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(page, 0, 0), -1, -1, 8, 0x296);
            }
            FUN_4ca400(fec, 0, 5);
            return;
        }
    }
    FUN_4ca740();
    panel.FUN_51f280(page, (unsigned char)f34, 0);
}
KEEP_METHOD(void, Menu_4caa10, FUN_4caa10, ())

struct Info_m3ba
{
    int id;
};

struct Ent_m3ba
{
    char pad0[8];
    int kind;
    char padc[0x18];
    int f24;
    float f28;
    float f2c;
    char pad30[4];
    int f34;
    char pad38[0x20];
    Info_m3ba *info;
    int f5c;
    int f60;
};

struct Obj_m3ba
{
    char pad0[0x80];
    Ent_m3ba *ent;
    char pad84[0x7660 - 0x84];
    int car;

    float FUN_4ff610(int, int);
};

struct Com_m3ba
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};
extern float g_6addc4;
void FUN_411b20(void *);

struct Hook_508340
{
    virtual void v0();
    virtual void v1();
    Obj_m3ba *obj;
    int id;
    int fc;
    int f10;
    char pad14[4];
    int f18;
    char pad1c[8];
    int f24;
    char pad28[0x6c - 0x28];
    int f6c;
    char pad70[0xc];
    void *f7c;
    Com_m3ba *f80;

    void FUN_521930();
    void FUN_5072a0(Ent_m3ba *);
    void FUN_507950(Ent_m3ba *);
    void FUN_5072f0(Ent_m3ba *);
    void FUN_508340();
};

void Hook_508340::FUN_508340()
{
    Ent_m3ba *e;
    int k;
    FUN_521930();
    if (!obj)
        return;
    e = obj->ent;
    if (!e)
        return;
    if (!obj->car)
        return;
    if (!e->info)
        return;
    if (e->info->id != id)
        return;
    k = e->kind;
    if (k == 1)
    {
        v1();
        FUN_5072a0(e);
        f6c = 0;
        return;
    }
    if (k == 4)
    {
        FUN_507950(e);
        if (!f18)
            FUN_5072f0(e);
        return;
    }
    if (k == 5)
    {
        if (f80)
        {
            f80->Release();
            f80 = 0;
        }
        if (f7c)
        {
            FUN_411b20(f7c);
            f7c = 0;
        }
        f10 = -1;
        f24 = 0;
        fc = 0;
        if (e->f24 == 6)
        {
            float r = (e->f28 - e->f2c - g_6addc4) / (1.2531328f * g_6addc4 - g_6addc4);
            if (r > 1.0f)
                r = 1.0f;
            e->f34 += (int)(obj->FUN_4ff610(e->f5c, e->f60) * 4e+01f) - (int)(-30.0f * r);
        }
    }
}
KEEP_METHOD(void, Hook_508340, FUN_508340, ())
