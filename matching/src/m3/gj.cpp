#include "matching.h"

struct Sprite_m3gj
{
    char pad0[0xa0];

    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
};

struct Text_m3gj
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void refresh();
};

struct Triple_m3gj
{
    int a;
    int b;
    int c;
};

struct Pt_m3gj
{
    float x;
    float y;
};

struct Entry_m3gj
{
    char pad0[0x20];
    int kind;
};

struct Save_m3gj
{
    char pad0[0x208];
    unsigned int flags;
};

struct Game_m3gj
{
    Save_m3gj *FUN_535ef0();
};

struct Map_4e95a0
{
    char pad0[0x3c];
    Sprite_m3gj title;
    Sprite_m3gj frame;
    char pad17c[0x2bc - 0x17c];
    Sprite_m3gj stage[5];
    Sprite_m3gj rank[5];
    Sprite_m3gj medal[5];
    Sprite_m3gj node[40];
    Sprite_m3gj mark[40];
    Sprite_m3gj head;
    Sprite_m3gj number;
    Sprite_m3gj tail;
    Text_m3gj text;

    bool FUN_4e90e0(int);
    void FUN_4e95a0();
};

extern int g_84b7f4;
extern int g_5ce70c[8];
extern unsigned int g_5ce6fc[8];
extern Triple_m3gj g_5ce4d8[8];
extern Triple_m3gj g_5ce508[8];
extern Triple_m3gj g_5ce538[];
extern Triple_m3gj g_5ce5a8[8];
extern Triple_m3gj g_5ce5d8[8];
extern Triple_m3gj g_5ce608[8];
extern Triple_m3gj g_5ce638[8];
extern Triple_m3gj g_5ce6a8[];
extern int g_5ce58c[];
extern Pt_m3gj *g_69e858[8];
extern Pt_m3gj g_69e2f4[10];
extern char g_7c25bc[];
extern char g_7c23e0[];
extern char g_4400a7[];

Game_m3gj *FUN_4035f0();
int FUN_4e81d0(int, void *);
unsigned int FUN_495930(int);
Entry_m3gj *FUN_4958c0(int, int);
const char *FUN_465eb0(int);
void FUN_48ee80(Text_m3gj *, const char *);

void Map_4e95a0::FUN_4e95a0()
{
    int m = (FUN_4035f0()->FUN_535ef0()->flags >> 8) & 7;
    int base = g_5ce70c[m] + g_84b7f4;
    title.FUN_465250();
    title.FUN_465860(g_5ce4d8[m].a, g_5ce4d8[m].b, g_5ce4d8[m].c, 1, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    title.FUN_465970();
    frame.FUN_465250();
    frame.FUN_465860(g_5ce508[m].a, g_5ce508[m].b, g_5ce508[m].c, 3, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    frame.FUN_465970();
    int i;
    for (i = 0; i < 40; i++)
    {
        node[i].FUN_465250();
        mark[i].FUN_465250();
    }
    for (unsigned int k = 0; k < g_5ce6fc[m]; k++)
    {
        if (!FUN_4e90e0(k))
            continue;
        node[k].FUN_465860(g_5ce608[m].a, g_5ce608[m].b, g_5ce608[m].c, 2, 0, g_69e858[m][k].x - 3.2e+02f, g_69e858[m][k].y - 2.4e+02f, 1.0f, 1.0f, 1.0f, 0);
        node[k].FUN_465970();
        int v = FUN_4e81d0(g_5ce70c[m] + k, g_7c23e0);
        if (v == 7)
            continue;
        mark[k].FUN_465860(g_5ce6a8[v].a, g_5ce6a8[v].b, g_5ce6a8[v].c, 3, 0, g_69e858[m][k].x - 3.2e+02f, g_69e858[m][k].y - 2.4e+02f, 1.0f, 1.0f, 1.0f, 0);
        mark[k].FUN_465970();
    }
    unsigned int n = FUN_495930(base);
    for (i = 0; i < 5; i++)
    {
        stage[i].FUN_465250();
        rank[i].FUN_465250();
        medal[i].FUN_465250();
    }
    for (unsigned int j = 0; j < n; j++)
    {
        int prev = 7;
        if (j > 0)
            prev = (unsigned char)g_7c25bc[base * 5 + j];
        int next = (unsigned char)g_7c25bc[base * 5 + j + 1];
        if (j != 0 && (prev == 7 || prev < 4))
        {
            stage[j].FUN_465860(g_5ce5a8[m].a, 5, 5, 2, 0, g_69e2f4[j].x - 3.2e+02f, g_69e2f4[j].y - 2.4e+02f, 1.0f, 1.0f, 1.0f, 0);
            stage[j].FUN_465970();
            FUN_4958c0(base, j + 1);
        }
        else
        {
            stage[j].FUN_465860(g_5ce5a8[m].a, g_5ce5a8[m].b, g_5ce5a8[m].c, 2, 0, g_69e2f4[j].x - 3.2e+02f, g_69e2f4[j].y - 2.4e+02f, 1.0f, 1.0f, 1.0f, 0);
            stage[j].FUN_465970();
            int r = FUN_4958c0(base, j + 1)->kind;
            rank[j].FUN_465860(g_5ce538[r].a, g_5ce538[r].b, g_5ce538[r].c, 3, 0, g_69e2f4[j].x - 3.2e+02f, g_69e2f4[j].y - 2.4e+02f, 1.0f, 1.0f, 1.0f, 0);
            rank[j].FUN_465970();
            medal[j].FUN_465860(g_5ce6a8[next].a, g_5ce6a8[next].b, g_5ce6a8[next].c, 4, 0, g_69e2f4[j + 5].x - 3.2e+02f, g_69e2f4[j + 5].y - 2.4e+02f, 1.0f, 1.0f, 1.0f, 0);
            medal[j].FUN_465970();
        }
    }
    number.FUN_465250();
    number.FUN_465860((int)g_4400a7, base + 0x1e, base + 0x1e, 2, 0, -83.0f, 148.0f, 1.0f, 1.0f, 1.0f, 0);
    number.FUN_465970();
    head.FUN_465250();
    head.FUN_465860(g_5ce638[m].a, g_5ce638[m].b, g_5ce638[m].c, 2, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    head.FUN_465970();
    tail.FUN_465250();
    tail.FUN_465860(g_5ce5d8[m].a, g_5ce5d8[m].b, g_5ce5d8[m].c, 1, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    tail.FUN_465970();
    int kind = FUN_4958c0(base, 1)->kind;
    Text_m3gj *t = &text;
    FUN_48ee80(t, FUN_465eb0(g_5ce58c[kind]));
    t->refresh();
}

KEEP_METHOD(void, Map_4e95a0, FUN_4e95a0, ())
