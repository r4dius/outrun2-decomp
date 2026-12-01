#include "matching.h"

struct Vec3_b17
{
    float x, y, z;
};

struct Spot_470240
{
    int block;
    int f4;
    short line;
    signed char side;
    char padb;
    int fc;
};

struct Spawn_45d470
{
    int type;
    short line;
    signed char side;
    char pad7;
};

struct Player_45d470
{
    char pad0[0x5c];
    Spot_470240 spot;
    char pad6c[0x25e - 0x6c];
    unsigned short w25e;
};

struct Traffic_45d470
{
    char pad0[0x1c4];
    float f1c4;
    char pad1c8[0x1f4 - 0x1c8];
    int f1f4;
    char pad1f8[0x324 - 0x1f8];
    int type;
    char pad328[0xb58 - 0x328];
    int fb58;
    int fb5c;
    char padb60[0xb62 - 0xb60];
    short wb62;
    char padb64[0xb70 - 0xb64];
    short wb70;
    char padb72[0xc5c - 0xb72];
    unsigned int flags;
};

struct Slot_799b38
{
    Traffic_45d470 *car;
    char pad4[0x3c - 4];
};

extern Player_45d470 *g_799d18_p45d470;
extern Spawn_45d470 *g_7f24b8;
extern int g_7f24bc;
extern int g_7f24c0;
extern int g_7f24c4;
extern int g_7f250c;
extern int g_78024c;
extern int g_680ad4;
extern int g_680ad8;
extern unsigned char g_79fb48[];
extern Slot_799b38 g_799b38_s45d470[];
extern int g_5e0c50[];
extern int g_5e0c34[];
extern Spawn_45d470 g_644c28[][100];
extern Spawn_45d470 g_63ee68[][100];

unsigned int FUN_440370(int i);
void FUN_440110(int, int);
int FUN_44dc50(int key);
int FUN_470240(Spot_470240 *spot, int target, Vec3_b17 *out, Vec3_b17 *dir, float *w);
void FUN_46e830(Traffic_45d470 *car, int id, int model, char side, Vec3_b17 pos, Vec3_b17 dir, int w,
                Spot_470240 *spot, int f, unsigned short line, int g);

// NONMATCHING: needs FUN_440370 without /GL (globals reloaded in the loop), then two stack slots swap (0.94)
int FUN_45d470(Spawn_45d470 *e)
{
    int w;
    Player_45d470 *player = g_799d18_p45d470;
    Spot_470240 spot = player->spot;
    spot.line = e->line;
    spot.side = e->side + 1;
    int id;
    int i;
    for (i = 0; i < g_680ad8; i++)
    {
        id = g_680ad4 + i + 8;
        if (!(g_79fb48[id] & 3) && !FUN_440370(id))
            break;
    }
    if (i == g_680ad8)
        return 0;
    if (id == 0x19a)
        return 0;
    Vec3_b17 pos;
    Vec3_b17 dir;
    if (!FUN_470240(&spot, 0, &pos, &dir, (float *)&w))
    {
        g_7f24bc++;
        return 1;
    }
    FUN_440110(id, 0x59);
    Traffic_45d470 *car = g_799b38_s45d470[id].car;
    g_7f24c4++;
    int model;
    switch (e->type)
    {
    case 0:
    case 1:
        model = 0x2b;
        break;
    case 2:
        model = 0x1f;
        break;
    case 3:
    case 4:
        if (FUN_44dc50(player->spot.fc) == 0x1a)
            model = g_5e0c50[id % 7];
        else
        {
            int n = 7;
            if (g_78024c == 1)
                n = 6;
            model = g_5e0c34[id % n];
        }
        break;
    default:
        model = w;
        break;
    }
    char side;
    switch (model)
    {
    case 0x2b:
        if (g_7f24c0 & 0x80)
            side = 2;
        else
            side = id % 2;
        break;
    case 0x26:
        side = (char)id % 2;
        break;
    default:
        side = (char)id % 3;
        break;
    }
    FUN_46e830(car, id, model, side, pos, dir, w, &spot, 0, player->w25e + e->line, 1);
    car->flags |= 0x40000;
    car->type = e->type;
    car->wb62 = 0x3c;
    car->wb70 = id * 0x25;
    car->fb58 = 0x12;
    car->fb5c = 0x12;
    car->f1c4 = 0.0f;
    car->f1f4 = 0;
    if (g_7f24c0 & 0x40)
        car->flags |= 0x80000;
    return 1;
}

void FUN_45d710(int id)
{
    if (g_78024c == 1)
        g_7f24b8 = g_644c28[id & 0x3f];
    else
        g_7f24b8 = g_63ee68[id & 0x3f];
    g_7f24c0 = id;
    g_7f24bc = 0;
    g_7f24c4 = 0;
    g_7f250c = 0;
    if (!(id & 0x80))
        return;
    for (int i = 0; i < 100; i++)
    {
        Spawn_45d470 *e = &g_7f24b8[i];
        if (e->line < 0 || e->side < 0)
            break;
        if (!FUN_45d470(e))
            break;
    }
}

// NONMATCHING: offset induction variable built with lea instead of mov/shl (0.88)
void FUN_45d7a0()
{
    Player_45d470 *player = g_799d18_p45d470;
    if (!g_7f24b8 || (g_7f24c0 & 0x80) || g_7f24bc >= 100)
        return;
    for (int i = g_7f24bc; i < 100; i++)
    {
        Spawn_45d470 *e = g_7f24b8 + i;
        if (e->line < 0 || e->side < 0)
            break;
        int line = e->line;
        if (line >= player->spot.line + 0x1e)
        {
            if (line > player->spot.line + 0x32)
                break;
            if (!FUN_45d470(e))
                break;
        }
        g_7f24bc = g_7f24bc + 1;
    }
}

KEEP_FUNCTION(FUN_45d7a0)
