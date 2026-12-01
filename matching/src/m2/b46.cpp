#include "matching.h"

struct Obj_487810
{
    unsigned int index;
    int flags;
    char pad8[0x10 - 8];
    float mat[16];
    char pad50[0x68 - 0x50];
    int f68;
    int f6c;
    int f70;
    int f74;
    int f78;
    int f7c;
    int f80;
    char b84;
    char b85;
    char pad86[0x90 - 0x86];
};

struct Model_82f5f0
{
    void FUN_4ed890(float);
    char pad[0xa4];
};

extern Obj_487810 *g_79f010;
extern Model_82f5f0 g_82f5f0[];
void FUN_40a060(float *);

void FUN_487810(Obj_487810 *o)
{
    o->index = (unsigned int)((char *)o - (char *)g_79f010) / 0x90;
    g_82f5f0[o->index].FUN_4ed890(1.0f);
    FUN_40a060(o->mat);
    o->f68 = -1;
    o->f6c = -1;
    o->f70 = -1;
    o->f74 = -1;
    o->flags = 0x2800c;
    o->f78 = 0;
    o->f7c = 0;
    o->f80 = 0;
    o->b84 = 0;
    o->b85 = 0;
}

KEEP_FUNCTION(FUN_487810)

struct Quad_799b44
{
    int v[4];
};

struct Ent_799b38
{
    Obj_487810 *obj;
    int f4;
    int f8;
    Quad_799b44 fc;
    char pad1c[0x3c - 0x1c];
};

struct Spawn_59981c
{
    int id;
    char pad[0x14];
};

extern unsigned char g_79fb48[];
extern Ent_799b38 g_799b38[];
extern Quad_799b44 g_59c674;
extern Spawn_59981c g_59981c[];

// NONMATCHING: the EXE keeps the slot in eax and copies the defaults one dword at a time
int FUN_440890()
{
    int found;
    for (int i = 0x16a; i < 0x17f; i++)
    {
        found = i;
        if (!(g_79fb48[i] & 3))
        {
            g_79fb48[found] = (g_79fb48[found] & 0xe7) | 1;
            g_799b38[found].fc = g_59c674;
            g_799b38[found].f8 = 0;
            g_799b38[found].f4 = g_59981c[found].id;
            FUN_487810(g_799b38[found].obj);
            return found;
        }
    }
    return found;
}

KEEP_FUNCTION(FUN_440890)
