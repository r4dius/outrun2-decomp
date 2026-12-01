// flags: /O2 /Ob1 /Gy /arch:SSE /EHsc
// Menu list item creation (exception handling).
#include "matching.h"

struct Style_48db30
{
    int f0;
};

struct Elem2_48e630
{
    virtual void v0();
    virtual void v1();
    void FUN_48f2d0(Style_48db30 *style);

    char pad[0x48c - 4];
};

struct Sprite_465160
{
    Sprite_465160();
    ~Sprite_465160();

    char pad[0xa0];
};

struct Group_48dad0
{
    int id;
    int f4;
    int f8;
    int fc;
    char pad10[0x150 - 0x10];
    Elem2_48e630 item;
    char pad5dc[4];

    __declspec(dllexport) Group_48dad0();
};

struct List_48e390
{
    int f0;
    int count;
    char pad8[0x30 - 8];
    Style_48db30 style;

    void FUN_48da80(Group_48dad0 *g) throw();
    int FUN_48e390(int value);
    int FUN_48db30(const char *text);
};

void FUN_440d50_s(int);
void FUN_440d70_s();

struct Lock_48e390
{
    Lock_48e390()
    {
        FUN_440d50_s(1);
    }
    ~Lock_48e390()
    {
        FUN_440d70_s();
    }
};
void FUN_48ee80(Elem2_48e630 *e, const char *text);

int List_48e390::FUN_48e390(int value)
{
    Lock_48e390 lock;
    Group_48dad0 *g = new Group_48dad0;
    g->id = count;
    g->f8 = 1;
    g->f4 = 1;
    g->fc = value;
    FUN_48da80(g);
    int n = ++count;
    if (n == 1)
        f0 = 0;
    return n - 1;
}
KEEP_METHOD(int, List_48e390, FUN_48e390, (int))

int List_48e390::FUN_48db30(const char *text)
{
    Lock_48e390 lock;
    Group_48dad0 *g = new Group_48dad0;
    g->id = count;
    g->f8 = 1;
    g->f4 = 1;
    g->fc = -1;
    g->item.v1();
    g->item.FUN_48f2d0(&style);
    FUN_48ee80(&g->item, text);
    FUN_48da80(g);
    int n = ++count;
    if (n == 1)
        f0 = 0;
    return n - 1;
}
KEEP_METHOD(int, List_48e390, FUN_48db30, (const char *))

struct Time_498410
{
    Time_498410();
    void FUN_4ef1e0(float t);

    float t;
    int f4;
    int f8;
};

struct Pair_498410
{
    Time_498410 *time;
    int car;
};

struct Car_498410
{
    char pad[0x10];
    unsigned char slot;
};

extern Car_498410 *g_799d18_c498410;
extern Time_498410 g_7c24f0;
extern char g_7c27d4;
extern int g_83670c;
int FUN_456d70_s();
unsigned char FUN_456d60_s();
float FUN_457a30_s(int i);
unsigned char FUN_45a0b0_s(int i);
void FUN_4eef70_s(Pair_498410 *p, int n);
void FUN_457a40_s(int i, float t);
void FUN_4ef410_s(float t);
extern "C" void *__cdecl malloc(unsigned int n);
extern "C" void __cdecl free(void *p);

// NONMATCHING: the EXE spills the time difference and the best time to stack locals before the calls (0.86)
void FUN_498410()
{
    if (!FUN_456d70_s())
        return;
    Car_498410 *car = g_799d18_c498410;
    int n = FUN_456d60_s();
    Pair_498410 *pairs = (Pair_498410 *)malloc(n * 8);
    Time_498410 *times = new Time_498410[n];
    int i;
    for (i = 0; i < n; i++)
    {
        if (i == car->slot)
            pairs[i].time = &g_7c24f0;
        else
        {
            pairs[i].time = &times[i];
            times[i].FUN_4ef1e0(FUN_457a30_s(i));
        }
        pairs[i].car = FUN_45a0b0_s(i);
    }
    FUN_4eef70_s(pairs, n);
    for (i = 0; i < n; i++)
        FUN_457a40_s(i, pairs[i].time->t);
    float cur = g_7c24f0.t;
    g_83670c = 1;
    FUN_4ef410_s(cur - FUN_457a30_s(car->slot));
    float best = pairs[car->slot].time->t;
    g_7c27d4 |= 2;
    g_7c24f0.FUN_4ef1e0(best);
    delete[] times;
    free(pairs);
}
KEEP_FUNCTION(FUN_498410)
