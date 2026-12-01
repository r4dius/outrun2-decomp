// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Network lobby session state machine.
#include "matching.h"

struct Inner_48f8e0
{
    int value;
    int a4;
    int a8;

    void FUN_48f8e0();
};

struct Conn_436090
{
    int FUN_48c360();
    void FUN_525f80();
};

struct Session_436090
{
    int FUN_48f4e0();
    Conn_436090 *FUN_52b320(int, int, int, int);
    Conn_436090 *FUN_52b630(int, int, int, __int64, int);
    Conn_436090 *FUN_52b410(int, int, int);
    Conn_436090 *FUN_52b500(int, void *, int);
    char FUN_52b850(Conn_436090 *, int);
};

struct Matcher_436090
{
    int FUN_526d10();
    Session_436090 *FUN_526740();
};

struct Holder_436090
{
    char pad0[0x8c];
    Matcher_436090 *matcher;
    char pad90[8];
    Session_436090 *lobby;
};
extern Holder_436090 *g_98a6fc_lb;
extern int g_7d68d8;

struct Net_4940d0
{
    void FUN_4940d0();
};
extern Net_4940d0 g_65f0c0_n;

struct Lobby_436090
{
    virtual void v0();
    Inner_48f8e0 task;
    int f10;
    int state;
    Conn_436090 *join;
    int f1c;
    Conn_436090 *create;
    Conn_436090 *search;
    Conn_436090 *update;
    Conn_436090 *query;
    void *obj30;
    int f34;
    int f38;
    int f3c;
    char buf40[0x320];
    int f360;
    int f364;
    int f368;
    int f36c;
    int f370;
    int f374;
    int f378;
    int f37c;
    int f380;
    int f384;
    int f388;
    int timer;
    char pad390[4];
    char host;

    void FUN_436090();
};

void __stdcall FUN_4368d0(Lobby_436090 *l);
void __stdcall FUN_436560(Lobby_436090 *l);
void __stdcall FUN_436d40(Lobby_436090 *l);

struct Base_527dd0
{
    Base_527dd0();
    ~Base_527dd0();
    virtual void v0();
};

struct Msg_527d40 : Base_527dd0
{
    int a4;
    int a8;

    Msg_527d40(int a, int b);
};

struct Query_436c90 : Msg_527d40
{
    int c;
    int d;
    int e;
    char f;
    int pad1c[2];

    Query_436c90(int x, int y, int c_, int d_, int e_, char f_) : Msg_527d40(x, y)
    {
        c = c_;
        d = d_;
        e = e_;
        f = f_;
    }
    virtual void v0();
};

struct Conn_436c90;

struct Request_627d20
{
    virtual ~Request_627d20();
    char pad4[0x6c];
    int f70;

    static void *operator new(unsigned int size);
    Request_627d20(int id, int a, int b, int c, int d, int e, int f, int g, char h);
    void FUN_527b90(int id, int flag);
};

struct Session_436c90
{
    Conn_436c90 *FUN_52b770(int, int, Query_436c90 *);
    Conn_436c90 *FUN_52b220(int, int, Request_627d20 *, int, int);
};

struct Holder_436c90
{
    char pad0[0x98];
    Session_436c90 *lobby;
};
extern Holder_436c90 *g_98a6fc_lq;

struct Net_493db0
{
    char FUN_493db0(int);
};
extern Net_493db0 g_65f0c0_q;
extern int g_7c23fc;
extern char g_672df6;
extern int g_98aab8;
extern int g_98aabc;

// NONMATCHING: EXE spills the third field value and keeps g_7c23fc in edi
void FUN_436c90(Lobby_436090 *l)
{
    Query_436c90 q(l->f364, l->f36c, g_7c23fc, l->f38, l->f3c, g_672df6);
    l->query = (Conn_436090 *)g_98a6fc_lq->lobby->FUN_52b770(0, 0, &q);
}

// NONMATCHING: the request constructor takes its first argument in eax as well; not reproduced
void FUN_436270(Lobby_436090 *l)
{
    if (((Request_627d20 *&)l->obj30))
        delete ((Request_627d20 *&)l->obj30);
    if (g_65f0c0_q.FUN_493db0(l->f364))
        ((Request_627d20 *&)l->obj30) = new Request_627d20(l->f388, l->f378, l->f37c, l->f370, l->f374, l->f380, g_98aab8, g_98aabc, 1);
    else
        ((Request_627d20 *&)l->obj30) = new Request_627d20(l->f388, l->f378, l->f37c, l->f370, l->f374, l->f380, 0, 0, 0);
    ((Request_627d20 *&)l->obj30)->FUN_527b90(((Request_627d20 *&)l->obj30)->f70, 0);
    l->join = (Conn_436090 *)g_98a6fc_lq->lobby->FUN_52b220(0, l->f364, ((Request_627d20 *&)l->obj30), 0, 0);
}

void FUN_436460(Lobby_436090 *l)
{
    l->create = g_98a6fc_lb->lobby->FUN_52b320(0, l->f364, 0, 0);
}

void FUN_436510(Lobby_436090 *l)
{
    if (l->state == 1)
        l->update = g_98a6fc_lb->lobby->FUN_52b630(l->f364, l->f38, l->f3c, 0, l->f36c);
    else
        l->update = g_98a6fc_lb->lobby->FUN_52b630(l->f364, 0, 0, l->f368, l->f36c);
}

void FUN_436190(Lobby_436090 *l)
{
    if (l->join)
    {
        l->join->FUN_525f80();
        l->join = 0;
    }
    l->state = 9;
    if (l->host)
    {
        g_7d68d8 = 0;
        l->task.FUN_48f8e0();
        return;
    }
    l->task.FUN_48f8e0();
    l->task.value = 2;
    l->task.a4 = 0x2e;
}

void FUN_436880(Lobby_436090 *l)
{
    if (l->state == 2)
        l->search = g_98a6fc_lb->lobby->FUN_52b410(l->f364, l->f38, l->f3c);
    else
        l->search = g_98a6fc_lb->lobby->FUN_52b500(l->f364, l->buf40, l->f360);
}

void FUN_4361e0(Lobby_436090 *l)
{
    if (l->search)
    {
        l->search->FUN_525f80();
        l->search = 0;
    }
    if (l->update)
    {
        l->update->FUN_525f80();
        l->update = 0;
    }
    if (l->query)
    {
        l->query->FUN_525f80();
        l->query = 0;
    }
    l->state = 9;
    l->task.FUN_48f8e0();
    l->task.value = 2;
    l->task.a4 = 0x2e;
    g_65f0c0_n.FUN_4940d0();
}

void FUN_436490(Lobby_436090 *l)
{
    if (l->create && l->create->FUN_48c360() == 2)
    {
        if (g_98a6fc_lb->lobby->FUN_52b850(l->create, 0))
            l->task.FUN_48f8e0();
        else
        {
            g_98a6fc_lb->lobby->FUN_48f4e0();
            l->task.FUN_48f8e0();
            l->task.value = 2;
            l->task.a4 = 0x2e;
        }
        l->state = 9;
        l->create->FUN_525f80();
        l->create = 0;
    }
}

void FUN_4363b0(Lobby_436090 *l)
{
    if (l->join && l->join->FUN_48c360() == 2)
    {
        if (g_98a6fc_lb->lobby->FUN_52b850(l->join, 0))
        {
            if (l->host)
                g_7d68d8 = 0;
            l->task.FUN_48f8e0();
        }
        else
        {
            g_98a6fc_lb->lobby->FUN_48f4e0();
            g_98a6fc_lb->lobby->FUN_48f4e0();
            if (l->host)
            {
                g_7d68d8 = 0;
                l->task.FUN_48f8e0();
            }
            else
            {
                l->task.FUN_48f8e0();
                l->task.value = 2;
                l->task.a4 = 0x2e;
            }
        }
        l->state = 9;
        l->join->FUN_525f80();
        l->join = 0;
    }
}

// NONMATCHING: FUN_436270 takes the lobby in edi in the EXE (esi here) until FUN_436270 matches
void Lobby_436090::FUN_436090()
{
    if (state == 9)
        return;
    if (g_98a6fc_lb->matcher->FUN_526d10() == 2)
    {
        if (!g_98a6fc_lb->lobby)
            g_98a6fc_lb->lobby = g_98a6fc_lb->matcher->FUN_526740();
        if (state == 7 && !join)
            FUN_436270(this);
        FUN_4363b0(this);
        if (state == 8 && !create)
            FUN_436460(this);
        FUN_436490(this);
        if ((state == 2 || state == 4) && !search)
            FUN_436880(this);
        FUN_4368d0(this);
        if ((state == 1 || state == 3) && !update)
            FUN_436510(this);
        FUN_436560(this);
        if (state == 6 && !query)
            FUN_436c90(this);
        FUN_436d40(this);
    }
    if (timer > 0x4b0)
    {
        if (state == 7)
            FUN_436190(this);
        else
            FUN_4361e0(this);
    }
    timer++;
}
KEEP_METHOD(void, Lobby_436090, FUN_436090, ())
