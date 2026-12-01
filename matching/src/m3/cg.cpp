// Game functions of the m3 share (eighty-fifth batch).
#include "matching.h"

struct Vec3_m3cg
{
    float x, y, z;
};

struct Car_m3cg
{
    char pad0[4];
    unsigned char b4;
    char pad5[0x14 - 5];
    Vec3_m3cg pos;
    char pad20[0x64 - 0x20];
    short lap;
    char pad66[0x2c8 - 0x66];
    float speed;
    char pad2cc[0xb64 - 0x2cc];
    unsigned char bb64;
    char padb65[0xb6c - 0xb65];
    char bb6c;
    char padb6d[0xc5c - 0xb6d];
    int fc5c;
    char padc60[0xd14 - 0xc60];
    int fd14;
    int fd18;
};

struct Slot_m3cg
{
    Car_m3cg *car;
    char pad4[0x38];
};

struct Cam_m3cg
{
    char pad0[0x140];
    float x;
    char pad144[0xc];
    float y;
    char pad154[0xc];
    float z;
};

struct Desc_m3cg
{
    int id;
};

struct Ent_m3cg
{
    char pad0[8];
    int type;
    char padc[0x58 - 0xc];
    Desc_m3cg *desc;
};

struct Race_m3cg
{
    char pad0[0x80];
    Ent_m3cg *ent;
    char pad84[0x7660 - 0x84];
    Car_m3cg *car;
};

extern Cam_m3cg *g_79f574;
extern Slot_m3cg g_799d18[24];
extern unsigned char g_79fb50[];
void FUN_40ef00(Vec3_m3cg *);

struct Hook_50f910
{
    int f0;
    Race_m3cg *race;
    int id;

    void FUN_49a650();
    void FUN_50f320(Vec3_m3cg *, Vec3_m3cg *, int, int, float, int, int);
    void FUN_50f910();
};

void Hook_50f910::FUN_50f910()
{
    Ent_m3cg *e;
    Desc_m3cg *d;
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
    if (t == 4 || t == 7 || t == 3 || t == 2 || t == 5)
    {
        Vec3_m3cg dir;
        Car_m3cg *player;
        dir.x = g_79f574->x;
        player = g_799d18[0].car;
        dir.y = g_79f574->y;
        dir.z = g_79f574->z;
        FUN_40ef00(&dir);
        Slot_m3cg *s = &g_799d18[0x17];
        for (int i = 0x17; i > 0; s--, i--)
        {
            if ((g_79fb50[i] & 3) != 2)
                continue;
            Car_m3cg *c = s->car;
            int m = c->fc5c & 1;
            if (m != 0 && (m != 1 || (c->bb64 & 1)))
                continue;
            if (c->b4 & 1)
                continue;
            if (c->fd14 != 3)
                continue;
            if (c->bb6c)
                continue;
            if (c->speed != 0.0f)
                continue;
            if (c->lap - player->lap >= 0x32)
                continue;
            Vec3_m3cg p = c->pos;
            p.y += 1.5f;
            FUN_50f320(&p, &dir, c->fd18, 0, 2.0f, 1, 0);
        }
    }
}
KEEP_METHOD(void, Hook_50f910, FUN_50f910, ())
