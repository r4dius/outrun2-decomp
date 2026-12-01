#include "matching.h"
#include <string.h>
// Local record table: loads the five best entries of the selected course and mode.

struct Rec_4b1880
{
    unsigned int f0;
    unsigned int time;
    unsigned int f8;
    char name[4];
};

struct Entry_4b1880
{
    int used;
    int index;
    unsigned int car;
    unsigned int time;
    unsigned int f10;
    char name[6];
    unsigned char mode;
    unsigned char gear;
    unsigned char view;
    char pad1d[3];
    int course;
    char pad24[0x18];
    int sound0;
    int sound1;
    int kind;
};

extern Entry_4b1880 g_8423c0[5];

struct Snap_4b1880
{
    int group;
    int kind;
    int a;
    int b;
    int c;
    int sel;
};
extern int g_842708;
extern int g_8426ec;
extern int g_8426f0;
extern int g_8427ec;
extern int g_8427e8;
extern int g_842720;
extern int g_842710;
extern int g_842714;
extern int g_842718;
extern int g_84271c;
extern int g_8427f4;
extern int g_8427f0;
extern int g_8426f8;
extern int g_8426fc;
extern int g_84270c;
extern int g_5c62ac[];

Rec_4b1880 FUN_4f3870_s(int group, int a, int b, int c, int index);
Rec_4b1880 FUN_4f3810_s(int group, int c, int index);
Rec_4b1880 FUN_4f3910_s(int group, int c, int index);
void FUN_4285a0(int index);

// NONMATCHING: frame layout of the saved state and the loop counter differ
int FUN_4b1880(int kind, int group, int a, int b, int c, int first, int extra)
{
    Snap_4b1880 old;
    Rec_4b1880 r;
    old.group = g_842708;
    old.kind = g_8426ec;
    old.sel = g_8426f0;
    old.b = g_8427ec;
    old.a = g_8427e8;
    old.c = g_842720;
    if (first < 0)
        return g_8423c0[old.sel].index;
    if (first > 5)
        first = 0;
    if (old.c == 5)
        return 0;
    g_8426f0 = 0;
    for (Entry_4b1880 *e = g_8423c0; e < &g_8423c0[5]; e++, first++)
    {
        e->kind = kind;
        switch (kind)
        {
        case 0:
            r = FUN_4f3870_s(g_842708, a, b, c, first);
            break;
        case 1:
            r = FUN_4f3810_s(g_842708, c, first);
            break;
        case 2:
            r = FUN_4f3910_s(g_842708, c, first);
            break;
        }
        e->car = r.f0 & 0xffffff;
        e->f10 = r.f8 & 0xfff;
        e->index = first;
        e->used = 1;
        e->sound0 = -1;
        e->sound1 = -1;
        strncpy(e->name, r.name, 4);
        e->mode = (unsigned char)((r.f0 >> 28) & 0xf);
        e->time = r.time;
        e->course = (r.f0 >> 24) & 0xf;
        e->gear = (unsigned char)((r.f8 >> 17) & 1);
        e->view = (unsigned char)((r.f8 >> 18) & 1);
        e->kind = kind;
    }
    if (old.group != group || old.kind != kind || old.a != a || old.b != b)
    {
        FUN_4285a0(g_842714);
        FUN_4285a0(g_842710);
        FUN_4285a0(g_842718);
        FUN_4285a0(g_84271c);
        g_842714 = -1;
        g_842710 = -1;
        g_842718 = -1;
        g_84271c = -1;
        g_8427f4 = -1;
    }
    if (old.c != c)
    {
        FUN_4285a0(g_842718);
        FUN_4285a0(g_84271c);
        g_842718 = -1;
        g_84271c = -1;
        g_842720 = c;
    }
    g_842708 = group;
    g_8427ec = b;
    g_8426ec = kind;
    g_8427f0 = extra;
    g_8427e8 = a;
    g_8426f8 = 0;
    g_8426fc = old.sel;
    g_84270c = g_5c62ac[(b + kind * 2) * 2 + a];
    return old.sel;
}
KEEP_FUNCTION(FUN_4b1880)
