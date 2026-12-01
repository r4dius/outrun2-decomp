// flags: /O2 /Ob1 /GL /Gy /arch:SSE /GS /EHsc
// m3 network lobby functions built with buffer security checks and exception handling.
#include "matching.h"

struct Sync_m3gge
{
    int name;
    unsigned char changed;
    char pad5[3];
    int value;
    int padc;
};

struct Settings_m3gge
{
    void FUN_434eb0();
};

struct Net_m3gge
{
    int FUN_56ee70();
};

struct Peer_m3gge
{
    char pad0[0x5c];
    struct Opt_m3gge
    {
        char pad0[0x250];
        int f250;
    } *opt;
};

extern Settings_m3gge g_77ff90_s;
extern Net_m3gge g_659930_n;
extern char g_77ffa0;
extern int g_77ffa4;
extern int g_77ffa8;
extern int g_77ffac;
extern int g_77ffb0;
extern int g_77ffb4;
extern int g_77ffb8;
extern int g_77ffbc;
extern int g_77ffc0;
extern int g_77ffc4;
extern int g_77ffc8;
extern int g_77ffcc;
extern int g_77ffd0;
extern int g_77ffd4;
extern char g_77ffd8[];
extern int g_780070;
extern int g_78007c;
extern int g_780080;
extern int g_780084;
extern int g_780088;
extern int g_78008c;
extern int g_780090;
extern int g_780094;
extern int g_780098;
extern int g_78009c;
extern int g_7800a0;
extern int g_7800a4;
extern int g_7800a8;
extern int g_7800ac;
extern Sync_m3gge g_95ad88[16];
extern Peer_m3gge *g_7d68ac_gge;
Peer_m3gge **g_7d68ac_gge_addr_gs_gseh = &g_7d68ac_gge;
extern char g_830c40;
extern char g_830c38;
extern unsigned char g_830c20[];

int FUN_430f00(const unsigned char *s, char second, char force);

static __forceinline unsigned char Sync_m3gge_set(Sync_m3gge *e, int name, int value, char force)
{
    e->name = name;
    unsigned char c;
    if (force || value != e->value)
        c = 1;
    else
        c = 0;
    e->changed = c;
    e->value = value;
    return c;
}

int FUN_431010(char force)
{
    g_77ff90_s.FUN_434eb0();
    g_77ffa0 = (g_659930_n.FUN_56ee70() & 5) != 0;
    int any = Sync_m3gge_set(&g_95ad88[0], g_780070, (unsigned char)g_77ffa0, force);
    any |= Sync_m3gge_set(&g_95ad88[3], g_78007c, g_77ffa4, force);
    any |= Sync_m3gge_set(&g_95ad88[4], g_780080, g_77ffa8, force);
    any |= Sync_m3gge_set(&g_95ad88[6], g_780088, g_77ffac, force);
    any |= Sync_m3gge_set(&g_95ad88[5], g_780084, g_77ffb0, force);
    any |= Sync_m3gge_set(&g_95ad88[7], g_78008c, g_77ffb4, force);
    any |= Sync_m3gge_set(&g_95ad88[8], g_780090, g_77ffb8, force);
    any |= Sync_m3gge_set(&g_95ad88[9], g_780094, g_77ffbc, force);
    any |= Sync_m3gge_set(&g_95ad88[10], g_780098, g_77ffc0, force);
    any |= Sync_m3gge_set(&g_95ad88[11], g_78009c, g_77ffc4, force);
    any |= Sync_m3gge_set(&g_95ad88[12], g_7800a0, g_77ffc8, force);
    any |= Sync_m3gge_set(&g_95ad88[13], g_7800a4, g_77ffcc, force);
    any |= Sync_m3gge_set(&g_95ad88[14], g_7800a8, g_77ffd0, force);
    int v = 1;
    if (g_7d68ac_gge && g_7d68ac_gge->opt)
        v = g_7d68ac_gge->opt->f250;
    g_77ffd4 = v;
    any |= Sync_m3gge_set(&g_95ad88[15], g_7800ac, v, force);
    if (g_830c40 && g_830c38)
        any |= FUN_430f00(g_830c20, 0, force);
    return FUN_430f00((unsigned char *)g_77ffd8, 1, force) | any;
}

struct Inner_48f8e0
{
    int value;

    void FUN_48f8e0();
};

struct Res_m3gge
{
    int FUN_48c360();
    void FUN_525f80();
};

struct Msg_m3gge
{
    Msg_m3gge();
    ~Msg_m3gge();

    int f0;
    int f4[2];
    int fc[2];
    char tail[8];
};

struct Conn_m3gge
{
    char FUN_526340(Res_m3gge *res, Msg_m3gge *msg);
    void FUN_48f4e0();
};

struct Store_m3gge
{
    void FUN_527490(int *v);
    void FUN_5274b0(int *v);
};

struct Factory_m3gge
{
    int FUN_526d10();
};

struct Holder_m3gge
{
    char pad0[4];
    Conn_m3gge *conn;
    char pad8[4];
    Store_m3gge store;
    char padd[0x8c - 0xd];
    Factory_m3gge *factory;
};

struct Global_988dc8
{
    void FUN_454c60(int);
};

extern Holder_m3gge *g_98a6fc_gge;
extern Global_988dc8 g_98a650_gge;
extern char g_98a655;
extern char g_98a657;
extern int g_77ff90;
extern int g_77ff94;
extern int g_77ff98;
extern int g_77ff9c;
extern int g_95ad7c;
extern int g_95ad80;
extern int g_95ad84;
extern int g_95ae88;

struct Lobby_4316b0
{
    char pad0[4];
    Inner_48f8e0 state;
    int step;
    char padc[0x14 - 0xc];
    Res_m3gge *host;
    Res_m3gge *join;
    int ticks;
    int wait;
    char open;

    void FUN_4316b0();
    void FUN_431850();
    void FUN_4313c0();
};

static __forceinline void Reset_m3gge(Inner_48f8e0 *s, int v)
{
    s->FUN_48f8e0();
    s->value = v;
}

void Lobby_4316b0::FUN_4313c0()
{
    if (open && g_98a657 && g_98a655)
    {
        int t = ticks;
        ticks = t + 1;
        if (t >= 60 && !join)
        {
            if (FUN_431010(0) || g_95ad84 != g_77ff98 || g_95ad80 != g_77ff90 - g_77ff94 - g_77ff98 || g_95ae88 != g_77ff9c ||
                g_95ad7c != g_77ff94 - g_77ff9c)
            {
                ticks = 0;
                FUN_4316b0();
            }
        }
    }
    else if (!host && !join && state.value != 1)
    {
        wait = 0;
        ticks = 0;
        return;
    }
    if (state.value == 1)
    {
        if (g_98a6fc_gge->factory->FUN_526d10() == 2)
        {
            if (!host)
                FUN_431850();
            if (host && host->FUN_48c360() == 2 && !g_98a655)
            {
                Msg_m3gge msg;
                if (g_98a6fc_gge->conn->FUN_526340(host, &msg))
                {
                    g_98a6fc_gge->store.FUN_527490(msg.f4);
                    g_98a6fc_gge->store.FUN_5274b0(msg.fc);
                    open = 1;
                    g_98a650_gge.FUN_454c60(1);
                    state.FUN_48f8e0();
                }
                else
                {
                    g_98a6fc_gge->conn->FUN_48f4e0();
                    g_98a6fc_gge->conn->FUN_48f4e0();
                    if (g_98a655)
                    {
                        Reset_m3gge(&state, 7);
                        step = 10;
                    }
                    else
                    {
                        Reset_m3gge(&state, 2);
                        step = 11;
                    }
                }
                if (host)
                {
                    host->FUN_525f80();
                    host = 0;
                }
                wait = 0;
            }
        }
        if (++wait > 1200)
        {
            Reset_m3gge(&state, 2);
            step = 11;
            if (host)
            {
                host->FUN_525f80();
                host = 0;
            }
            wait = 0;
        }
    }
    if (open && g_98a657 && g_98a655 && g_98a6fc_gge->factory->FUN_526d10() == 2 && join && join->FUN_48c360() == 2)
    {
        if (!g_98a6fc_gge->conn->FUN_526340(join, 0))
        {
            g_98a6fc_gge->conn->FUN_48f4e0();
            g_98a6fc_gge->conn->FUN_48f4e0();
        }
        join->FUN_525f80();
        join = 0;
    }
}

KEEP_METHOD(void, Lobby_4316b0, FUN_4313c0, ())
