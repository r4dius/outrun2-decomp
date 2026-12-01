#include "matching.h"

struct Mode_444fe0
{
    int FUN_564c90();
    virtual void v0(int);
    virtual char v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct Game_444fe0
{
    char pad0[0x284];
    Mode_444fe0 *stack[0x80];
    int count;
    char pad488[0xce8 - 0x488];
    int title;
    char padcec[4];
    char has_title;
    char title_shown;

    void FUN_4430b0();
    Mode_444fe0 *FUN_443eb0(int id);
    void FUN_441200(Mode_444fe0 *m);
    int FUN_4432b0(int id);
    void FUN_4447d0(int id);
    void FUN_444fe0(int id);

    Mode_444fe0 *Current()
    {
        return stack[count - 1];
    }
};

// NONMATCHING: count increment and the following index use different registers
void Game_444fe0::FUN_444fe0(int id)
{
    FUN_4430b0();
    Mode_444fe0 *m = FUN_443eb0(id);
    if (!m)
        return;
    stack[count - 1]->v4();
    Mode_444fe0 **top = &stack[count - 1];
    m->FUN_564c90();
    (*top)->FUN_564c90();
    if (!m->v1())
    {
        FUN_441200(m);
        return;
    }
    stack[count] = m;
    count++;
    int cur = Current()->FUN_564c90();
    title = FUN_4432b0(cur);
    has_title = title != -1;
    title_shown = 0;
    FUN_4447d0(cur);
}

KEEP_METHOD(void, Game_444fe0, FUN_444fe0, (int))

struct Spawn5_440590
{
    int v[5];
};

struct Ent_440590
{
    char pad0[0xc];
    int car;
    Spawn5_440590 spawn;
    char pad24[0x3c - 0x24];
};

struct Start_59981c
{
    int id;
    char pad4[0x14];
};

extern unsigned char g_79fb48[];
extern Ent_440590 g_799b30_e[];
extern Spawn5_440590 g_59c594;
extern Start_59981c g_59981c_s[];
void FUN_49fa80(int a, char b, int c, char d, int e);
void FUN_49f7c0(int i, int v);

// NONMATCHING: the EXE keeps 0x4081 in ebp for the shared FUN_49fa80 call
void FUN_440590(char mode)
{
    int car;
    for (char i = 0; i < 4; i++)
    {
        int id = i + 8;
        g_79fb48[id] = (g_79fb48[id] & 0xe7) | 1;
        Ent_440590 *e = &g_799b30_e[id];
        e->spawn = g_59c594;
        e->car = g_59981c_s[id].id;
        if (i == 0)
        {
            switch (mode)
            {
            case 0:
                car = 6;
                break;
            case 1:
                car = 0;
                break;
            case 2:
                car = 9;
                break;
            case 3:
                car = 5;
                break;
            }
            FUN_49fa80(id, mode, car, 0, 0x4081);
        }
        else
            FUN_49fa80(id, i == mode ? 0 : car, 0, 0, 0x4081);
        FUN_49f7c0(id, 0x3c);
    }
}

KEEP_FUNCTION(FUN_440590)
