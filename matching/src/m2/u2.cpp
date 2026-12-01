#include "matching.h"

struct Key_487e10
{
    int pad;
    unsigned int frame;
};

struct Track_487e10
{
    char pad[0x10];
    unsigned int frame;
};

struct Sub_487e10
{
    char pad[8];
    int a;
    int b;
    int c;
};

struct Anim_487e10
{
    short pad0;
    short keys;
    short tracks;
    short pad6;
    Key_487e10 *key_list;
    Track_487e10 *track_list;
    int f10;
    int f14;
    int f18;
    Sub_487e10 *sub;
};

void FUN_487e10(Anim_487e10 *a, int id)
{
    if (a->key_list)
        a->key_list = (Key_487e10 *)((char *)a->key_list + (int)a);
    if (a->track_list)
        a->track_list = (Track_487e10 *)((char *)a->track_list + (int)a);
    if (a->f10)
        a->f10 += (int)a;
    if (a->f14)
        a->f14 += (int)a;
    if (a->f18)
        a->f18 += (int)a;
    if (a->sub)
    {
        a->sub = (Sub_487e10 *)((char *)a->sub + (int)a);
        a->sub->a += (int)a;
        a->sub->b += (int)a;
        a->sub->c += (int)a;
    }
    for (int i = 0; i < a->keys; i++)
        a->key_list[i].frame = (a->key_list[i].frame & 0xffff) | (id << 16);
    for (int j = 0; j < a->tracks; j++)
        a->track_list[j].frame = (a->track_list[j].frame & 0xffff) | (id << 16);
}

struct Def_654860
{
    int name;
    int pad;
    int id;
    int pad2;
};

extern Def_654860 g_654860[];
extern Anim_487e10 **g_82f488[];
extern Anim_487e10 *g_82f388[];
int FUN_4f1f90(int, Anim_487e10 ***);

void FUN_488b80()
{
    if (!g_654860[0].name)
        return;
    for (int i = 0; g_654860[i].name; i++)
    {
        if (FUN_4f1f90(g_654860[i].name, &g_82f488[i]))
        {
            Anim_487e10 *a = *g_82f488[i];
            g_82f388[i] = a;
            FUN_487e10(a, g_654860[i].id);
        }
    }
}

KEEP_FUNCTION(FUN_488b80)
