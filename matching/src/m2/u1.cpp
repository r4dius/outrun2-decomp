#include "matching.h"

struct Car_4882b0
{
    char pad[0x5c];
    int segment;
    char pad60[0x248 - 0x60];
    unsigned int buttons;
    char pad24c[0x25e - 0x24c];
    unsigned short w25e;
    unsigned short w260;
};

extern int g_82f344;
extern int g_82f2f4;
extern int g_82f258;
extern int g_82f228;
extern int g_82f5a0;
extern int g_82f240;
extern int g_82f5cc;

void FUN_4882b0(Car_4882b0 *c)
{
    unsigned int pressed = c->buttons & 0x10f407c;
    int state = g_82f344;
    if (pressed && state == 0)
        g_82f344 = state = 1;
    if (state == 1)
    {
        if (++g_82f2f4 >= 0x78 && g_82f258 == 0)
        {
            g_82f258 = 1;
            g_82f228++;
        }
    }
    if (pressed == 0 && state == 1)
    {
        g_82f258 = 0;
        g_82f344 = 0;
        g_82f2f4 = 0;
        g_82f5a0 = 0;
        g_82f240 = 0;
        g_82f5cc = 0;
    }
}

struct Note_82f268
{
    int id;
    int time;
    short priority;
    short pad;
    int state;
};

struct Hint_654a30
{
    int id;
    int time;
    short priority;
    short pad;
    int course;
    int from;
    int to;
};

extern Car_4882b0 *g_799d18;
extern int g_82f2e8;
extern int g_82f2ec;
extern Note_82f268 g_82f268[8];
extern int g_780258;
extern Note_82f268 g_654b08[];
extern Note_82f268 g_6549e0[];
extern Hint_654a30 g_654a30[];
extern int g_82f374;
struct Queue_82f308
{
    Note_82f268 *list[8];
    int count;
};

extern Queue_82f308 g_82f308;
char FUN_44b7b0(int);
int FUN_44ff10();
short FUN_49b2d0();
int FUN_450160();
int FUN_450380(int);
int FUN_44c940(int);
void FUN_424940(int);
int rand();

// NONMATCHING: the EXE loads the source id before computing the slot address; registers differ.
void FUN_488130(Note_82f268 *n)
{
    int cur = g_82f2e8;
    int prev = cur - 1;
    if (prev < 0)
        prev = 7;
    Note_82f268 *p = &g_82f268[prev];
    if (p->time > 0 && p->priority >= n->priority)
        return;
    if ((cur + 1) % 8 == g_82f2ec)
        return;
    g_82f268[cur].id = n->id;
    g_82f268[cur].time = n->time;
    g_82f268[cur].priority = n->priority;
    g_82f268[g_82f2e8].state = 1;
    if (++g_82f2e8 >= 8)
        g_82f2e8 = 0;
}

void FUN_488bd0(Car_4882b0 *c)
{
    if (g_780258 != 1)
        return;
    if (FUN_450160())
        g_82f374 = 1;
    else if (g_82f374 == 1)
    {
        int gap = c->w260;
        gap -= c->w25e;
        int course = FUN_44c940(FUN_450380(8));
        for (Note_82f268 *e = g_6549e0; e->priority >= 0; e++)
        {
            if (gap > 0x28 && e->state == course)
            {
                g_82f374 = 0;
                FUN_488130(e);
                break;
            }
        }
    }
    if (g_82f308.count > 0)
    {
        FUN_488130(g_82f308.list[rand() % g_82f308.count]);
        g_82f308.count = 0;
    }
}

// NONMATCHING: 3052 keeps the queue count in a register across the list store; the EXE reloads it.
void FUN_488c90()
{
    if (g_780258 != 1 && g_780258 != 3 && g_780258 != 4)
        return;
    int n;
    if (g_82f258 == 1 && !g_82f5a0 && g_654a30[0].priority >= 0)
    {
        int course = g_82f228;
        n = g_82f308.count;
        for (Hint_654a30 *e = g_654a30; e->priority >= 0; e++)
        {
            if (e->course != -1)
            {
                if (e->course == course)
                    goto hit;
                continue;
            }
            if (e->from != -1 && e->to != -1)
            {
                if (e->from > course)
                    continue;
                if (e->to >= course)
                    goto hit;
                continue;
            }
            if (e->from > course)
                continue;
            g_82f5a0 = 1;
            if (n >= 8)
                continue;
            g_82f308.list[n] = (Note_82f268 *)e;
            n = ++g_82f308.count;
            continue;
        hit:
            FUN_488130((Note_82f268 *)e);
            g_82f5a0 = 1;
            break;
        }
    }
    else
        n = g_82f308.count;
    if (n > 0)
    {
        FUN_488130(g_82f308.list[rand() % g_82f308.count]);
        g_82f308.count = 0;
    }
}

void FUN_488220()
{
    if ((g_780258 == 1 || g_780258 == 3 || g_780258 == 4) && g_654b08[0].priority >= 0)
    {
        int a = g_82f240;
        int course = g_82f2f4;
        int b = g_82f5cc;
        for (Note_82f268 *e = g_654b08; e->priority >= 0; e++)
        {
            if (!a && e->state == course)
            {
                FUN_488130(e);
                a = 1;
            }
            else if (!b && e->state == course)
            {
                FUN_488130(e);
                b = 1;
            }
        }
        g_82f5cc = b;
        g_82f240 = a;
    }
}

void FUN_4881c0();

void FUN_488d80()
{
    Car_4882b0 *c = g_799d18;
    if (FUN_44b7b0(c->segment) && FUN_44ff10())
        return;
    if (FUN_49b2d0() > 60)
        return;
    FUN_488bd0(c);
    FUN_488c90();
    FUN_488220();
    FUN_4881c0();
    FUN_4882b0(c);
}

KEEP_FUNCTION(FUN_488d80)

struct Ghost_4810a0
{
    char data[0xfd4];
};

extern Ghost_4810a0 *g_813740;
void FUN_480bc0(Ghost_4810a0 *, int, int, char, int);
void FUN_440d90();
void FUN_416830();

void FUN_4810a0(int course, char mode)
{
    for (int i = 0; i < 15; i++)
    {
        FUN_480bc0(&g_813740[i * 2], i, course, mode, 0);
        FUN_440d90();
        FUN_480bc0(&g_813740[i * 2 + 1], i, course, mode, 1);
        FUN_440d90();
    }
    FUN_416830();
}

void FUN_481230(int, int course, char mode)
{
    FUN_4810a0(course, mode);
    FUN_440d90();
}

KEEP_FUNCTION(FUN_481230)
