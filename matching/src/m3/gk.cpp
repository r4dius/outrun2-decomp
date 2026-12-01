#include "matching.h"

struct Global_7c23e0
{
    char pad0[0x36e];
    unsigned short ranks[1];

    int FUN_4e9de0(int, unsigned int);
};

int Global_7c23e0::FUN_4e9de0(int course, unsigned int stage)
{
    switch (stage)
    {
    case 0:
        return ranks[course] & 0xf;
    case 1:
        return (ranks[course] >> 4) & 0xf;
    case 2:
        return (ranks[course] >> 8) & 0xf;
    case 3:
        return ranks[course] >> 12;
    default:
        return ranks[course] & 0xf;
    }
}

KEEP_METHOD(int, Global_7c23e0, FUN_4e9de0, (int, unsigned int))

struct Sprite_m3gk
{
    char pad0[0xa0];

    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
};

struct Text_m3gk
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void refresh();
};

struct Triple_m3gk
{
    int a;
    int b;
    int c;
};

struct Pt_m3gk
{
    float x;
    float y;
};

struct Course_m3gk
{
    char pad0[0x1c];
    int id;
    char pad20[0x78 - 0x20];
};

struct Save_m3gk
{
    char pad0[0x208];
    unsigned int flags;
};

struct Game_m3gk
{
    Save_m3gk *FUN_535ef0();
};

struct Rec_m3gk
{
    char pad0[0x10];
};

struct Menu_4ea610
{
    char pad0[0x34];
    char locked;
    char pad35[3];
    int car;
    Sprite_m3gk title;
    Sprite_m3gk frame;
    char pad17c[0x2bc - 0x17c];
    Sprite_m3gk slot[4];
    Sprite_m3gk icon[4];
    Sprite_m3gk medal[4];
    Sprite_m3gk course[15];
    Sprite_m3gk rank[15];
    Sprite_m3gk head;
    Sprite_m3gk name;
    Sprite_m3gk count;
    Sprite_m3gk tail;
    Text_m3gk text;

    void FUN_4ea610();
};

extern int g_84b7f8;
extern Course_m3gk *g_84b7d0[8];
extern Pt_m3gk g_5ce7c0[15];
extern unsigned int g_5ce950[];
extern unsigned int g_5ce954[];
extern Pt_m3gk g_69ef24[8];
extern int g_5cea18[];
extern int g_5cea90[];
extern Triple_m3gk g_5ce9c0[];
extern Triple_m3gk g_5ceb08[];
extern Triple_m3gk g_5ceb38[];
extern Triple_m3gk g_5ceb68[];
extern int g_64f080[];
extern Rec_m3gk g_84b400[];
extern Pt_m3gk g_5ce838[];
extern int g_5ceb98[];
extern char g_626468[];
extern Global_7c23e0 g_7c23e0;
extern char g_4400a7[];
extern char g_4400ae[];
extern char g_4400b2[];
extern char g_4400b3[];
extern char g_4400b8[];
extern char g_4400b9[];
extern char g_4400bb[];
extern char g_4400bc[];

Game_m3gk *FUN_4035f0();
int FUN_4ea030(int, int);
int FUN_4ea070(int, int, int);
unsigned int FUN_4f1ba0(int, Rec_m3gk *);
void FUN_42ca60(int);
void FUN_42cc60(float, float);
void FUN_42ccb0(int);
void FUN_42cca0(unsigned int);
void FUN_42c360(int);
void FUN_42cc00(int, int);
void FUN_42cdd0(const char *, ...);
const char *FUN_465eb0(int);
void FUN_48ee80(Text_m3gk *, const char *);

static __forceinline int Mode_m3gk()
{
    return (FUN_4035f0()->FUN_535ef0()->flags >> 8) & 7;
}

static __forceinline int Rank_m3gk(int course, unsigned int stage)
{
    switch (stage)
    {
    case 0:
        return g_7c23e0.ranks[course] & 0xf;
    case 1:
        return (g_7c23e0.ranks[course] >> 4) & 0xf;
    case 2:
        return (g_7c23e0.ranks[course] >> 8) & 0xf;
    case 3:
        return g_7c23e0.ranks[course] >> 12;
    default:
        return g_7c23e0.ranks[course] & 0xf;
    }
}

// NONMATCHING: stack slot order and register choice differ; the inlined rank switch in the stage loop lays its cases out differently
void Menu_4ea610::FUN_4ea610()
{
    int sel = g_84b7f8 - 1 < 0 ? 0 : g_84b7f8 - 1;
    int id = g_84b7d0[Mode_m3gk()][sel].id;
    int idx = id;
    int done = FUN_4ea030(sel, id);
    if (id >= 30 && id < 60)
        idx = id - 30;
    else if (id == 60)
        idx = 0;
    else if (id == 61)
        idx = 15;
    int on = 0;
    if (g_84b7f8 > 0)
        on = 1;
    title.FUN_465250();
    title.FUN_465860((int)g_4400b2, on, on, 1, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    title.FUN_465970();
    frame.FUN_465250();
    frame.FUN_465860((int)g_4400b3, on, on, 3, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    frame.FUN_465970();
    unsigned int i;
    for (i = 0; i < 15; i++)
    {
        course[i].FUN_465250();
        int cid = g_84b7d0[Mode_m3gk()][i].id;
        int last = 0;
        unsigned int k;
        for (k = 0; k < g_5ce954[i]; k++)
        {
            if (Rank_m3gk(cid, k) != 7)
                last = k + 1;
        }
        if (last <= 0)
            continue;
        course[i].FUN_465860((int)g_4400ae, 0, 0, 2, 0, g_5ce7c0[i].x, g_5ce7c0[i].y, 1.0f, 1.0f, 1.0f, 0);
        course[i].FUN_465970();
        unsigned int n = g_5ce954[i];
        unsigned int sum = 0;
        for (k = 0; k < n; k++)
        {
            int v = Rank_m3gk(cid, k);
            if (v != 7)
                sum += v + 1;
        }
        int avg = sum / n - 1;
        if (avg < 0)
            if (sum)
                avg = 0;
            else
                avg = 7;
        rank[i].FUN_465250();
        if (avg == 7)
            continue;
        rank[i].FUN_465860(g_5ce9c0[avg].a, g_5ce9c0[avg].b, g_5ce9c0[avg].c, 3, 0, g_5ce7c0[i].x + 2.0f, g_5ce7c0[i].y, 1.0f, 1.0f, 1.0f, 0);
        rank[i].FUN_465970();
    }
    for (i = 0; i < 4; i++)
    {
        slot[i].FUN_465250();
        icon[i].FUN_465250();
        medal[i].FUN_465250();
    }
    unsigned int j;
    for (j = 0; j < g_5ce950[g_84b7f8]; j++)
    {
        if (j < (unsigned int)done)
        {
            slot[j].FUN_465860((int)g_4400bb, 3, 3, 3, 0, g_69ef24[j].x - 3.2e+02f, g_69ef24[j].y - 2.4e+02f, 1.0f, 1.0f, 1.0f, 0);
            slot[j].FUN_465970();
            icon[j].FUN_465860((int)g_4400b9, g_5cea18[idx], g_5cea18[idx], 2, 0, g_69ef24[j].x - 3.2e+02f, g_69ef24[j].y - 2.4e+02f, 1.0f, 1.0f, 1.0f, 0);
            icon[j].FUN_465970();
            int v = Rank_m3gk(id, j);
            if (v == 7)
                continue;
            medal[j].FUN_465860(g_5ce9c0[v].a, g_5ce9c0[v].b, g_5ce9c0[v].c, 4, 0, g_69ef24[j + 4].x - 3.2e+02f, g_69ef24[j + 4].y - 2.4e+02f, 1.0f, 1.0f, 1.0f, 0);
            medal[j].FUN_465970();
        }
        else
        {
            slot[j].FUN_465860((int)g_4400bb, 5, 5, 2, 0, g_69ef24[j].x - 3.2e+02f, g_69ef24[j].y - 2.4e+02f, 1.0f, 1.0f, 1.0f, 0);
            slot[j].FUN_465970();
        }
    }
    head.FUN_465250();
    name.FUN_465250();
    head.FUN_465860((int)g_4400b8, 3, 3, 2, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    head.FUN_465970();
    int m = Mode_m3gk() - 4;
    if (locked)
        name.FUN_465860(g_5ceb68[car].a, g_5ceb68[car].b, g_5ceb68[car].c, 2, 0, -83.0f, 148.0f, 1.0f, 1.0f, 1.0f, 0);
    else if (g_84b7f8)
        name.FUN_465860((int)g_4400a7, g_5cea90[idx], g_5cea90[idx], 2, 0, -83.0f, 148.0f, 1.0f, 1.0f, 1.0f, 0);
    else
        name.FUN_465860(g_5ceb38[m].a, g_5ceb38[m].b, g_5ceb38[m].c, 2, 0, -83.0f, 148.0f, 1.0f, 1.0f, 1.0f, 0);
    name.FUN_465970();
    tail.FUN_465250();
    tail.FUN_465860(g_5ceb08[m].a, g_5ceb08[m].b, g_5ceb08[m].c, 1, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    tail.FUN_465970();
    FUN_42ca60(9);
    FUN_42cc60(1.0f, 1.0f);
    FUN_42ccb0(5);
    FUN_42cca0(0xff3f474a);
    FUN_42c360(1);
    count.FUN_465250();
    if (locked)
    {
        unsigned int n = FUN_4f1ba0(g_64f080[car], &g_84b400[id]);
        if (n)
        {
            count.FUN_465860((int)g_4400bc, n - 1, n - 1, 3, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
            count.FUN_465970();
        }
        for (unsigned int k = 0; k < n; k++)
        {
            int r = FUN_4ea070(id, car, k);
            FUN_42cc00((int)g_5ce838[k].x, (int)g_5ce838[k].y);
            FUN_42cdd0(g_626468, FUN_465eb0(g_5ceb98[r]));
        }
        return;
    }
    if (!g_84b7f8)
    {
        Text_m3gk *t = &text;
        FUN_48ee80(t, FUN_465eb0(0x462));
        t->refresh();
        return;
    }
    int cid = g_84b7d0[Mode_m3gk()][g_84b7f8 - 1].id;
    unsigned int n = g_5ce954[j];
    int last = 0;
    for (unsigned int k = 0; k < n; k++)
    {
        if (Rank_m3gk(cid, k) != 7)
            last = k + 1;
    }
    Text_m3gk *t = &text;
    FUN_48ee80(t, FUN_465eb0(last > 0 ? 0x463 : 0x381));
    t->refresh();
}

KEEP_METHOD(void, Menu_4ea610, FUN_4ea610, ())
