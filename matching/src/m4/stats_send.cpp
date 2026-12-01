// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
#include "matching.h"
// Sends the player's race statistics to the lobby server.

struct Writer_433760;

struct Msg_433760
{
    Msg_433760(int kind, int id);
    ~Msg_433760();
    virtual void v0();

    int f4;
    int f8;
};

static inline int Clamp_433760(int v)
{
    return v >= 0 ? v : 0x7fffffff;
}

struct Stats_433760 : Msg_433760
{
    int values[13];

    Stats_433760(int v0, int v1, int v2, int v3, int v4, int v5, int v6, int v7, int v8, int v9, int v10, int v11,
                 int v12)
        : Msg_433760(1, 0x19)
    {
        values[0] = v0;
        values[1] = v1;
        values[2] = v2;
        values[3] = v3;
        values[4] = v4;
        values[5] = v5;
        values[6] = v6;
        values[7] = v7;
        values[8] = v8;
        values[9] = v9;
        values[10] = v10;
        values[11] = v11;
        values[12] = v12;
    }
    virtual void Write(Writer_433760 *w);
};

struct Session_526320
{
    int FUN_526320(Stats_433760 *msg);
};

struct Matcher_526670
{
    Session_526320 *FUN_526670();
};

struct Holder_433760
{
    int f0;
    Session_526320 *session;
    char pad8[0x84];
    Matcher_526670 *matcher;
};

struct Task_433760
{
    int value;
    int a4;
    int a8;

    void FUN_48f8e0();
};

struct Owner_433760
{
    int f0;
    Task_433760 task;
    int f10;
    int request;
};

extern Holder_433760 *g_98a6fc;
extern int g_77fff0[13];

// NONMATCHING: the EXE spills the clamped values to separate temporaries before the base constructor
void __stdcall FUN_433760(Owner_433760 *o)
{
    int v12 = Clamp_433760(g_77fff0[12]);
    int v11 = Clamp_433760(g_77fff0[11]);
    int v10 = Clamp_433760(g_77fff0[10]);
    int v9 = Clamp_433760(g_77fff0[9]);
    int v8 = Clamp_433760(g_77fff0[8]);
    int v7 = Clamp_433760(g_77fff0[7]);
    int v6 = Clamp_433760(g_77fff0[6]);
    int v5 = Clamp_433760(g_77fff0[5]);
    int v4 = Clamp_433760(g_77fff0[4]);
    int v3 = Clamp_433760(g_77fff0[3]);
    int v2 = Clamp_433760(g_77fff0[2]);
    int v1 = Clamp_433760(g_77fff0[1]);
    int v0 = Clamp_433760(g_77fff0[0]);
    Stats_433760 msg(v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12);
    g_98a6fc->session = g_98a6fc->matcher->FUN_526670();
    o->request = g_98a6fc->session->FUN_526320(&msg);
    if (!o->request)
    {
        o->task.FUN_48f8e0();
        return;
    }
    o->task.FUN_48f8e0();
    o->task.value = 1;
}
KEEP_FUNCTION(FUN_433760)
