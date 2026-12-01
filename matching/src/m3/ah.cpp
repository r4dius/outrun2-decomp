// Game functions from 0x4b99e0 upwards (thirty-fourth batch).
#include "matching.h"

struct Rec_4ff490
{
    int f0;
    int laps;
    int count;
    int fc;
    int f10;
    int a[5];
    int average;
    int best[4];
    int times[5];
    int d[7];
    int f6c;
    int f70;
};

struct Race_4ff490
{
    char pad0[0x100];
    int order[27];
    int current;
    char pad170[0x3a14 - 0x170];
    Rec_4ff490 recs[8];
    char pad[0x5810 - 0x3a14 - 8 * 0x74];
    int mode;
    char pad5814[0x7610 - 0x5814];
    int last;

    void FUN_4ff490(int);
};

void Race_4ff490::FUN_4ff490(int car)
{
    int i;
    float sum;
    last = current;
    sum = 0.0f;
    for (i = 0; i <= recs[order[current]].count; i++)
        sum = (float)recs[order[car]].times[i] + sum;
    recs[order[car]].average = (int)(sum / (float)(recs[order[car]].count + 1));
    if (recs[order[car]].count >= recs[order[car]].laps - 1)
    {
        if (recs[order[car]].best[mode] == 7 || recs[order[car]].average > recs[order[car]].best[mode])
            recs[order[car]].best[mode] = recs[order[car]].average;
    }
}
KEEP_METHOD(void, Race_4ff490, FUN_4ff490, (int))

struct Entry_4ba8c0
{
    char id;
    char prevId;
    char pad2[2];
    int last;
    int score;
    char flag;
    char prevFlag;
    char pade;
    char bf;
    char b10;
    char pad11[3];
    int used;
    int human;
    char pad1c[0x38 - 0x1c];
};
extern Entry_4ba8c0 g_842aa0[];
extern int g_78026c;

struct Car_4ba8c0
{
    char pad0[0x72];
    char b72;
    char b73;
    unsigned char rank;
    char pad75[0x98 - 0x75];
    int score;
};

struct Player_4ba8c0
{
    char pad0[0x11];
    unsigned char car;
    char b12;
    char pad13[0xc36 - 0x13];
    unsigned char rank;
};
int FUN_496440();
Car_4ba8c0 *FUN_477dc0(int);
int FUN_495800();
char FUN_46c840(unsigned char);

void FUN_4ba8c0(Player_4ba8c0 *pl)
{
    int i;
    Car_4ba8c0 *c;
    if (g_78026c != 0x10)
        return;
    i = 0;
    g_842aa0[0].used = 0;
    g_842aa0[1].used = 0;
    g_842aa0[2].used = 0;
    g_842aa0[3].used = 0;
    g_842aa0[4].used = 0;
    g_842aa0[5].used = 0;
    for (; i < FUN_496440(); i++)
    {
        c = FUN_477dc0(i);
        if (c)
        {
            g_842aa0[i].prevId = g_842aa0[i].id;
            g_842aa0[i].prevFlag = g_842aa0[i].flag;
            g_842aa0[i].id = i + 1;
            g_842aa0[i].score = c->score;
            g_842aa0[i].flag = i;
            g_842aa0[i].used = 1;
            g_842aa0[i].bf = c->b72;
            g_842aa0[i].b10 = c->b73;
            g_842aa0[i].human = 0;
            g_842aa0[i].last = c->rank == FUN_496440() - 1;
        }
        else
        {
            g_842aa0[i].prevId = g_842aa0[i].id;
            g_842aa0[i].prevFlag = g_842aa0[i].flag;
            g_842aa0[i].id = i + 1;
            g_842aa0[i].score = FUN_495800();
            g_842aa0[i].flag = i;
            g_842aa0[i].used = 1;
            g_842aa0[i].bf = FUN_46c840(pl->car);
            g_842aa0[i].b10 = pl->b12;
            g_842aa0[i].human = 1;
            g_842aa0[i].last = pl->rank == FUN_496440() - 1;
        }
    }
}

struct Vec3_m3ah
{
    float x;
    float y;
    float z;
    Vec3_m3ah()
    {
    }
    Vec3_m3ah(float a, float b, float c)
    {
        x = a;
        y = b;
        z = c;
    }
};

struct Body_516e10
{
    int f0;
    char pad4[0xc];
    char m10[0x40];
    Vec3_m3ah v50;
    Vec3_m3ah v5c;
    Vec3_m3ah v68;
    Vec3_m3ah v74;
    Vec3_m3ah v80;
    Vec3_m3ah v8c;
    float scale[8];
    char padb8[8];
    Vec3_m3ah vc0;
    Vec3_m3ah vcc;
    Vec3_m3ah vd8;
};
void FUN_409ef0();
void FUN_40a020();
void FUN_40a0d0(void *);
void FUN_40a010();

void FUN_516e10(Body_516e10 *b)
{
    FUN_409ef0();
    FUN_40a020();
    FUN_40a0d0(b->m10);
    FUN_40a010();
    Vec3_m3ah zero(0.0f, 0.0f, 0.0f);
    b->v50 = zero;
    b->v5c = zero;
    b->v68 = zero;
    b->v74 = zero;
    b->v80 = zero;
    b->v8c = zero;
    b->vc0 = zero;
    b->f0 = 1;
    b->scale[0] = 1.0f;
    b->scale[1] = 1.0f;
    b->scale[2] = 1.0f;
    b->scale[3] = 1.0f;
    b->scale[4] = 1.0f;
    b->scale[5] = 1.0f;
    b->scale[6] = 1.0f;
    b->scale[7] = 1.0f;
    b->vcc = zero;
    b->vd8 = zero;
}
KEEP_FUNCTION(FUN_516e10)

struct Cfg_m3ah_535ef0
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
};

struct Game_m3ah_4035f0
{
    Cfg_m3ah_535ef0 *FUN_535ef0();
};
Game_m3ah_4035f0 *FUN_4035f0();

struct Item_m3ah_65f0c0
{
    int value;
    char pad4[0x10];
    int selected;
    char pad18[0x28];
};
extern Item_m3ah_65f0c0 g_65f0c0_items[];
extern char g_672df8;
extern int g_672e00;
const char *FUN_465eb0(int);
void FUN_48ee80(char *, const char *, ...);

struct Panel_m3ah_51e140
{
    void FUN_51e140(int, int, int, int, int, int, int, int, int, int, bool, int);
    void FUN_51f280(int, int, int);
};

struct Menu_4ca5e0
{
    char pad0[0x34];
    int f34;
    char pad38[0xec - 0x38];
    int fec;
    char padf0[0x33c - 0xf0];
    Panel_m3ah_51e140 panel;
    char pad33d[0x26459 - 0x33d];
    unsigned char page;
    char pad2645a[0x264fc - 0x2645a];
    char title[0x100];
    char pad265fc[0x27f90 - 0x265fc];
    int count;

    void FUN_4ca5e0();
};

// NONMATCHING: ebx/ebp swapped between the kind and the item pointer
void Menu_4ca5e0::FUN_4ca5e0()
{
    int i;
    int kind;
    const char *fmt;
    if (FUN_4035f0()->FUN_535ef0()->mode == 1 && fec != 0 && fec != 1)
        kind = 6;
    else
        kind = 1;
    for (i = 0; i < count; i++)
    {
        if (kind == 6 && page == 5)
            g_65f0c0_items[i].value = f34 + i + 1;
        panel.FUN_51e140(kind, i, 0, 0, 0, 0, 1, i, 0, 1, kind == 1, count);
    }
    panel.FUN_51f280(0, 0, 1);
    if (fec > 1)
    {
        fmt = FUN_465eb0(0x343);
        FUN_48ee80(title, fmt, g_672e00);
        if (g_672df8)
        {
            g_672df8 = 0;
            if (g_65f0c0_items[0].selected != -1)
                f34 = g_65f0c0_items[0].value - 1;
            else
                f34 = 0;
        }
    }
}
KEEP_METHOD(void, Menu_4ca5e0, FUN_4ca5e0, ())
