// Lobby tasks: session search and match setup.
#include "matching.h"

struct Task_48f8e0
{
    int state;
    int f4;

    void FUN_48f8e0();
};

struct Query_5282b0
{
    int FUN_5282b0(int a, int b, int c);
};

struct Svc_8c
{
    Query_5282b0 *FUN_5265c0();
    void FUN_5269b0(int);
    struct Search_526120 *FUN_526670();
};

struct Search_526120
{
    int FUN_526120(void *key);
};

struct Net_98a6fc
{
    int f0;
    Search_526120 *search;
    char pad8[0x84];
    Svc_8c *svc;
    char pad90[0x14];
    Query_5282b0 *query;
};

extern Net_98a6fc *g_98a6fc;

struct Lobby_434d20
{
    int vtbl;
    Task_48f8e0 task;
    char padc[0x16ce - 0xc];
    char ranked;
    char pad16cf[0x16d8 - 0x16cf];
    int request;
    int f16dc;
    int f16e0;

    void FUN_434d20(char ranked);
};

void Lobby_434d20::FUN_434d20(char ranked)
{
    if (request)
        return;
    this->ranked = ranked;
    f16dc = 0;
    f16e0 = 0;
    if (ranked)
    {
        if (!g_98a6fc->query)
        {
            g_98a6fc->query = g_98a6fc->svc->FUN_5265c0();
            g_98a6fc->svc->FUN_5269b0(0);
        }
        request = g_98a6fc->query->FUN_5282b0(0, 0x14, 1);
        return;
    }
    task.FUN_48f8e0();
    task.state = 1;
}

struct Pair_7dbdc0
{
    int a;
    int b;
};

struct Addr16_7dbdc8
{
    int a;
    int b;
    int c;
    int d;
};

struct Session_4359f0
{
    int f0;
    int f4;
    Pair_7dbdc0 host;
    Addr16_7dbdc8 addr;
    int port;
    char pad24[0x6c];
};

extern Session_4359f0 g_7dbdb8_list[];
extern Pair_7dbdc0 g_7dcbc8_host[1];
extern Addr16_7dbdc8 g_7dcbd0_addr[1];
extern int g_7d689c;
extern int g_7d6898;
extern char g_989328[];

struct Join_4359f0
{
    int vtbl;
    Task_48f8e0 task;
    char padc[8];
    int step;
    int f18;
    int index;
    int f20;
    int found;

    void FUN_4359f0();
};

void Join_4359f0::FUN_4359f0()
{
    int i = index;
    if (i < 0)
    {
        g_98a6fc->search = g_98a6fc->svc->FUN_526670();
        found = g_98a6fc->search->FUN_526120(g_989328);
        if (!found)
        {
            task.FUN_48f8e0();
            task.state = 7;
            task.f4 = 0xf;
            step = 1;
            return;
        }
        task.FUN_48f8e0();
        task.state = 1;
        step = 1;
        return;
    }
    g_7dcbc8_host[0] = g_7dbdb8_list[i].host;
    g_7dcbd0_addr[0] = g_7dbdb8_list[i].addr;
    g_7d689c = g_7dbdb8_list[i].port;
    g_7d6898 = 0xa1ef;
    task.FUN_48f8e0();
    task.state = 1;
    step = 2;
}
KEEP_METHOD(void, Join_4359f0, FUN_4359f0, ())
