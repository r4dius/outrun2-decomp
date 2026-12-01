// Network session state reset.
#include "matching.h"

struct Inner_48f8e0
{
    int value;
    int a4;
    int a8;

    void FUN_48f8e0();
};

struct Global_435e20
{
    void FUN_453c40();
};
extern Global_435e20 *g_7d68b0;
extern char g_7d68be;
extern char g_7d68bf;

struct Holder_437ef0
{
    char pad0[8];
    int active;
};
extern Holder_437ef0 *g_98a6fc_h;

struct Session_437ef0
{
    int pad0;
    Inner_48f8e0 task;
    char pad10[4];
    char b14;
    char b15;
    char pad16[2];
    int f18;

    void FUN_437f50();
};

// NONMATCHING: EXE loads ecx for the call before the second b14 store
void FUN_437ef0(Session_437ef0 *s)
{
    s->b14 = 0;
    s->b15 = 0;
    if (g_98a6fc_h && g_98a6fc_h->active)
    {
        s->f18 = 0;
        s->task.FUN_48f8e0();
        s->task.value = 1;
        return;
    }
    Inner_48f8e0 *t = &s->task;
    s->b14 = 0;
    g_7d68be = 0;
    g_7d68bf = 0;
    t->FUN_48f8e0();
    t->value = 2;
    s->task.a4 = 0x25;
}

void Session_437ef0::FUN_437f50()
{
    g_7d68bf = 1;
    if (g_7d68b0)
        g_7d68b0->FUN_453c40();
    FUN_437ef0(this);
}
KEEP_METHOD(void, Session_437ef0, FUN_437f50, ())
