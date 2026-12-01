// Course hit counters, track points and default replay names.
#include "matching.h"
#include <stdio.h>

struct Bonus_45e2f0;
struct Car_461850
{
    char pad0[0x5c];
    int kind;
    char pad60[0x1c];
    int f7c;
    char pad80[0xd36 - 0x80];
    signed char laps;
};

struct Slot_461850
{
    Car_461850 *car;
    char pad[0x38];
};

extern Car_461850 *g_799d18_h;
extern Slot_461850 g_79a2b8_hits[276];
extern unsigned char g_79fb68[];
extern int g_7f1c74;
extern int g_7f2428;
extern signed char g_7f1c71;
extern signed char g_7f1c70;
extern Bonus_45e2f0 g_5b0174_bonus[];
extern int g_7f24e8;
extern int g_7f8afc;
int FUN_45e2f0(Bonus_45e2f0 *b);
void FUN_487d90(int i, int v);
void FUN_487dd0(int i);

// NONMATCHING: register/slot choice in the final score expression
void FUN_461850()
{
    Car_461850 *me = g_799d18_h;
    int i;
    float hits;
    float unit;
    float score;
    for (i = 0; i < 276; i++)
    {
        if ((g_79fb68[i] & 3) == 2)
        {
            Car_461850 *c = g_79a2b8_hits[i].car;
            if (c->kind == g_7f1c74 && (g_7f2428 != 0x19 || me->laps > 0) && c->f7c == 3)
            {
                g_7f1c71++;
                FUN_487d90(1, 4);
                FUN_487dd0(1);
            }
        }
    }
    hits = (float)g_7f1c71;
    unit = 800000.0f / (float)g_7f1c70;
    FUN_45e2f0(g_5b0174_bonus);
    if (g_7f1c71 == g_7f1c70)
        score = 800000.0f;
    else
        score = hits * unit;
    g_7f8afc = (int)(score - (float)g_7f24e8);
}

struct Point_470120
{
    short x;
    short y;
    short z : 15;
    unsigned short wide : 1;
};

struct Track_804480
{
    unsigned short magic;
    short pad2;
    Point_470120 pts[1];
};

struct Out_470120
{
    float x;
    float y;
    float z;
    float width;
    int f10;
};

extern char g_804480_tracks[];
extern char g_80a670_tracks[];

// NONMATCHING: 0.92: the EXE reloads the stored width from memory for the epsilon test
bool FUN_470120(int set, int a, int b, int index, Out_470120 *out)
{
    Track_804480 *t;
    Point_470120 *p;
    if (!set)
    {
        if (b >= 6)
            return false;
        t = (Track_804480 *)(g_804480_tracks + (a * 6 + b) * 0x1030);
    }
    else
        t = (Track_804480 *)(g_80a670_tracks + (a * 12 + b) * 0x70c);
    if (t->magic == 0x4f53)
    {
    p = &t->pts[index];
    out->x = ((float)p->x * 0.000244140625f) * 1000.0f;
    out->y = ((float)p->z * 0.000244140625f) * 1000.0f;
    out->z = ((float)p->y * 0.000244140625f) * 1000.0f;
    out->width = p->wide ? -3.69116211f : 1.38403320f;
    out->f10 = 0;
    if (!(1.1920929e-07f < out->width))
        return false;
    return true;
    }
    return false;
}
KEEP_FUNCTION(FUN_470120)

extern char g_810444;
extern char g_810446;
extern char g_810447;
extern char g_80fb45;
extern char g_810450;
extern char g_813738;
extern char g_80fb44;
extern char g_813730;
extern int g_813734;
extern int g_80fb40;
extern const char *g_64e888_names[];
extern const char *g_64e87c_names[];
int FUN_43f960_r();
int FUN_416700_b(int, bool, unsigned char, unsigned char, bool, unsigned char, unsigned char);

// NONMATCHING: inlined copy of FUN_480130 with constants; store order and string selection differ
void FUN_480d00()
{
    char name[0x100];
    int course = g_810446;
    char id = g_810447;
    int season;
    FUN_43f960_r();
    season = 0;
    if (!g_810444 || g_810444 == 2)
        season = 1;
    g_80fb45 = (char)course;
    g_810450 = 0;
    g_813738 = id;
    g_80fb44 = 0;
    g_813730 = (char)season;
    g_813734 = 0;
    sprintf(name, "%s\\gc_default_%s_%s%s_%02d_%d%s.rec", "\\RecordData", season ? "cvt" : "old",
        g_64e87c_names[course], g_64e888_names[id], 0, 0, "");
    g_80fb40 = FUN_416700_b(1, g_813730 != 0, g_80fb45, g_813738, g_813734 != 0, g_80fb44, g_810450);
}
