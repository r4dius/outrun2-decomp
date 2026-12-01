// Game functions of the m3 share (hundred-and-thirty-first batch).
#include "matching.h"
#include <math.h>

struct Vec3_m3ea
{
    float x, y, z;
};

struct Car_m3ea
{
    char pad0[4];
    unsigned char b4;
    char pad5[0x14 - 5];
    Vec3_m3ea pos;
    char pad20[0x64 - 0x20];
    short lap;
    char pad66[0x2c8 - 0x66];
    float speed;
    char pad2cc[0xb64 - 0x2cc];
    unsigned char bb64;
    char padb65;
    short wb66;
    char padb68[0xb6c - 0xb68];
    char bb6c;
    char padb6d[0xc5c - 0xb6d];
    int fc5c;
    char padc60[0xd14 - 0xc60];
    int fd14;
    int fd18;
};

struct Slot_m3ea
{
    Car_m3ea *car;
    char pad4[0x38];
};

struct Cam_m3ea
{
    char pad0[0x140];
    float x;
    char pad144[0xc];
    float y;
    char pad154[0xc];
    float z;
};

struct Desc_m3ea
{
    int id;
    char pad4[0x7c];
    int sel[4];
};

struct Ent_m3ea
{
    char pad0[8];
    int type;
    char padc[0x58 - 0xc];
    Desc_m3ea *desc;
};

struct Race_m3ea
{
    char pad0[0x80];
    Ent_m3ea *ent;
    char pad84[0x7660 - 0x84];
    Car_m3ea *car;
};

extern Cam_m3ea *g_79f574;
extern Slot_m3ea g_799d18[24];
extern unsigned char g_79fb50[];
void FUN_4295d0(int, Vec3_m3ea *, int, int, float, int, int, int, float);
extern int g_5e5e98[];

struct Hook_50fb00
{
    int f0;
    Race_m3ea *race;
    int id;
    char padc[0x10];
    unsigned char which;
    char pad1d;
    unsigned char phase;
    char pad1f[0xd];
    int frames[3];
    char pad38[8];
    int set;

    void FUN_49a650();
    void FUN_50fb00();
};

// NONMATCHING: scheduling: the EXE finishes p.y += ... (x87 fadd/fstp) between the argument pushes of FUN_4295d0; ours before them
void Hook_50fb00::FUN_50fb00()
{
    Ent_m3ea *e;
    Desc_m3ea *d;
    int t;
    FUN_49a650();
    e = race->ent;
    if (!e)
        return;
    d = e->desc;
    if (!d)
        return;
    if (!race->car)
        return;
    if (d->id != id)
        return;
    t = e->type;
    if (t == 4 || t == 3 || t == 2 || t == 5 || t == 7)
    {
        int sel = d->sel[which];
        Car_m3ea *player = g_799d18[0].car;
        Slot_m3ea *s = &g_799d18[0x17];
        for (int i = 0x17; i > 0; s--, i--)
        {
            if ((g_79fb50[i] & 3) != 2)
                continue;
            Car_m3ea *c = s->car;
            int m = c->fc5c & 1;
            if (m != 0 && (m != 1 || (c->bb64 & 1)))
                continue;
            if (c->b4 & 1)
                continue;
            if (c->bb6c)
                continue;
            if (c->speed != 0.0f)
                continue;
            if (c->lap - player->lap >= 0x28)
                continue;
            if (c->fd14 != 2)
                continue;
            int kind = c->fd18;
            Vec3_m3ea p = c->pos;
            p.y += 2.0f;
            float scale = 1.25f;
            if (kind == sel)
            {
                float x = (float)phase * 0.033333335f;
                scale = sinf(x * 9.424778f) * 0.2f + 1.25f;
                p.y += sinf(x * 3.1415927f) * 1.5f;
            }
            else
                p.y += sinf(((float)(30 - phase) * 0.033333335f) * 3.1415927f) * 0.75f;
            FUN_4295d0(g_5e5e98[set * 3 + kind], &p, -1, c->wb66, scale, 0, 0, 1, 0.1f);
            c->wb66++;
            if (c->wb66 >= frames[kind])
                c->wb66 = 0;
        }
    }
}
KEEP_METHOD(void, Hook_50fb00, FUN_50fb00, ())
