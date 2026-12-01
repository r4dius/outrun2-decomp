// flags: /O2 /Ob1 /GL /Gy /arch:SSE /GS /EHsc
// Network lobby room polling (buffer checks and exception handling).
#include "matching.h"
#include <stdio.h>
#include <string.h>

struct Res_434000
{
    virtual ~Res_434000();

    int refs;
};

struct Ref_434000
{
    ~Ref_434000()
    {
        if (p && --p->refs == 0)
        {
            delete p;
            p = 0;
        }
    }

    Res_434000 *p;
};

struct Peer_434000 : Res_434000
{
    char type;
    char pad9[0x28 - 9];
    int f28;
    int f2c;
    char name[0x48];
    int f78;
    int f7c;
};

struct PeerRef_434000
{
    void FUN_55e5d0();

    Peer_434000 *p;
};

struct Item_434000
{
    int f0;
    int f4;
    char name[0x40];
    unsigned char b48;
    char pad49[0x50 - 0x49];
};

struct Vec_434000
{
    Item_434000 *data;
    int f8;
    int count;
};

struct List_434000
{
    List_434000();

    int f0;
    Vec_434000 vec;
};

struct Pair_434000
{
    Pair_434000();

    int a;
    int b;
};

struct Conn_434000
{
    int FUN_48c360();
    void FUN_525f80();
};

struct Rooms_434000
{
    Conn_434000 *FUN_52abb0(int a, int b, int c);
    Conn_434000 *FUN_52ae20(int a, int b, int c);
    Conn_434000 *FUN_52ac80(int a, int b, int c);
    Conn_434000 *FUN_52ad50(int a, int b, int c);
    Conn_434000 *FUN_52af90(int a, int b, int c, Pair_434000 p);
};

struct Peers_434000
{
    unsigned int FUN_563b20();
    Ref_434000 FUN_529ad0(int i);
};

struct PeersP_434000
{
    PeerRef_434000 FUN_529ad0(int i);
};

struct Factory_434000
{
    int FUN_526d10();
    Rooms_434000 *FUN_526810();
};

struct Account_434000
{
    Pair_434000 *FUN_535ef0();
};

struct Holder_434000
{
    char pad0[0xc];
    Account_434000 account;
    char pad10[0x8c - 0xd];
    Factory_434000 *factory;
    char pad90[0x10];
    Rooms_434000 *rooms;
    Peers_434000 *peers;
};

#pragma pack(push, 1)
struct Slot_434000
{
    int type;
    int f4;
    int a;
    int b;
    char name[17];
    int x;
    int y;
    char flag;
    char pad2a[6];
};
#pragma pack(pop)

struct Member_434000
{
    int f0;
    char pad4[0xc];
    int f10;
    int f14;
    char pad18[8];
    char name[0x10];
};

struct Session_434000
{
    char pad0[7];
    char online;
};

struct Profile_434000
{
    void FUN_4459f0(char queue);
};

struct Lobby_434000
{
    int pad0;
    int f4;
    char pad8[0x10];
    Slot_434000 slots[20];
    Conn_434000 *c3d8;
    List_434000 *list;
    char pad3e0[0x10];
    Member_434000 members[20];
    char pad7b0[0x16b0 - 0x7b0];
    int f16b0;
    char pad16b4;
    char b16b5;
    char pad16b6[2];
    int f16b8;
    int f16bc;
    char pad16c0[0x16cd - 0x16c0];
    char b16cd;
    char b16ce;
    char b16cf;
    int f16d0;
    Conn_434000 *c16d4;
    Conn_434000 *c16d8;
    int f16dc;
    int f16e0;
    char b16e4;

    void FUN_434000();
    bool FUN_433c40(bool stop);
    void FUN_434b10(char keep);
    void FUN_434d20(bool b);
};

extern Holder_434000 *g_98a6fc_434000;
extern char g_7d68bc;
extern char g_7d68d2;
extern char g_7d68bf;
extern char g_8360d4;
extern Session_434000 *g_7d68ac_434000;
extern int g_659934;
extern Pair_434000 g_7dbdc0_434000[];
char FUN_434dc0();
struct Room_434000;
bool __stdcall FUN_434940(Room_434000 *r, Conn_434000 **pc, int arg);
bool __stdcall FUN_4348b0(Room_434000 *r, Conn_434000 **pc, int arg);
bool __stdcall FUN_4349f0(Room_434000 *r, Conn_434000 **pc);
void __stdcall FUN_434780(Room_434000 *r, int err);
void FUN_4346a0(Room_434000 *r);
Item_434000 *FUN_434e60(Vec_434000 *v, unsigned int i);
void FUN_523200(void *p);
int FUN_465eb0(int i);
char FUN_492690(int a, const char *text, int id, int b);
Profile_434000 *FUN_4035f0(int i);

// NONMATCHING: register allocation and block order differ (0.50)
void Lobby_434000::FUN_434000()
{
    char text1[256];
    char text2[256];
    if (g_7d68bc && !g_7d68d2 && !g_7d68bf && b16b5 && !c16d8 && FUN_434dc0())
        FUN_433c40(0);
    if (f4 == 1 || c3d8 || (c16d8 && !g_7d68bf))
    {
        if (g_98a6fc_434000->factory->FUN_526d10() == 2)
        {
            if (!g_98a6fc_434000->rooms)
                g_98a6fc_434000->rooms = g_98a6fc_434000->factory->FUN_526810();
            if (!list)
                list = new List_434000;
            if (f16d0 == 1)
            {
                if (!c16d4)
                    c16d4 = g_98a6fc_434000->rooms->FUN_52abb0(0, f16b8, f16bc);
                if (FUN_434940((Room_434000 *)this, &c16d4, 0))
                    f16d0 = 0;
            }
            if (f16d0 == 2)
            {
                if (!c16d4)
                    c16d4 = g_98a6fc_434000->rooms->FUN_52ae20(0, f16b8, f16bc);
                if (FUN_434940((Room_434000 *)this, &c16d4, 0))
                {
                    f16d0 = 0;
                    f16b0 = 0;
                    g_8360d4 = 1;
                    FUN_434b10(0);
                }
            }
            if (c3d8 && FUN_4348b0((Room_434000 *)this, &c3d8, (int)list))
            {
                f16b0 = list->vec.count;
                for (int i = 0; i < f16b0; i++)
                {
                    Member_434000 *m = &members[i];
                    Item_434000 *it = FUN_434e60(&list->vec, i);
                    m->f10 = it->f0;
                    m->f14 = it->f4;
                    m->f0 = FUN_434e60(&list->vec, i)->b48;
                    strcpy(m->name, FUN_434e60(&list->vec, i)->name);
                }
                List_434000 *l = list;
                if (l)
                {
                    FUN_523200(l->vec.data);
                    l->vec.data = 0;
                    l->vec.count = 0;
                    l->vec.f8 = 0;
                }
                if (!b16b5)
                    FUN_434d20(true);
            }
            if (f16d0 == 4)
            {
                if (!c16d4)
                    c16d4 = g_98a6fc_434000->rooms->FUN_52ac80(0, f16b8, f16bc);
                if (FUN_434940((Room_434000 *)this, &c16d4, 0))
                    f16d0 = 0;
            }
            if (f16d0 == 3)
            {
                if (!c16d4)
                    c16d4 = g_98a6fc_434000->rooms->FUN_52ad50(0, f16b8, f16bc);
                if (FUN_434940((Room_434000 *)this, &c16d4, 0))
                    f16d0 = 0;
            }
            if (f16d0 == 5)
            {
                if (!c16d4)
                {
                    Pair_434000 p;
                    if (g_7d68ac_434000 && g_7d68ac_434000->online)
                        p = *g_98a6fc_434000->account.FUN_535ef0();
                    else
                        p = g_7dbdc0_434000[g_659934 * 18];
                    c16d4 = g_98a6fc_434000->rooms->FUN_52af90(0, f16b8, f16bc, p);
                }
                if (FUN_434940((Room_434000 *)this, &c16d4, 0))
                    f16d0 = 0;
            }
            if (c16d8 && FUN_4349f0((Room_434000 *)this, &c16d8))
            {
                b16e4 = 0;
                b16b5 = 1;
                unsigned int n = g_98a6fc_434000->peers->FUN_563b20();
                if (n > 20)
                    n = 20;
                PeersP_434000 *peers;
                for (unsigned int i = 0; i < n; i++)
                {
                    Slot_434000 *s = &slots[i];
                    int type = ((Peer_434000 *)g_98a6fc_434000->peers->FUN_529ad0(i).p)->type;
                    peers = (PeersP_434000 *)g_98a6fc_434000->peers;
                    switch (type)
                    {
                    case 1:
                    {
                        PeerRef_434000 r = peers->FUN_529ad0(i);
                        Peer_434000 *p = r.p;
                        r.FUN_55e5d0();
                        s->type = type;
                        s->a = p->f28;
                        s->b = p->f2c;
                        strcpy(s->name, p->name);
                        s->flag = 0;
                        break;
                    }
                    case 5:
                    {
                        PeerRef_434000 r = peers->FUN_529ad0(i);
                        Peer_434000 *p = r.p;
                        r.FUN_55e5d0();
                        s->type = type;
                        s->a = p->f28;
                        s->b = p->f2c;
                        strcpy(s->name, p->name);
                        s->x = p->f78;
                        s->y = p->f7c;
                        s->flag = 0;
                        break;
                    }
                    case 4:
                    {
                        PeerRef_434000 r = peers->FUN_529ad0(i);
                        r.FUN_55e5d0();
                        b16e4 = 1;
                        break;
                    }
                    case 2:
                    {
                        b16e4 = 1;
                        PeerRef_434000 r = peers->FUN_529ad0(i);
                        Peer_434000 *p = r.p;
                        r.FUN_55e5d0();
                        sprintf(text1, (const char *)FUN_465eb0(0x28d), p->name);
                        FUN_492690(0x19, text1, -1, 10);
                        FUN_4035f0(0)->FUN_4459f0(0);
                        break;
                    }
                    case 3:
                    {
                        PeerRef_434000 r = peers->FUN_529ad0(i);
                        Peer_434000 *p = r.p;
                        r.FUN_55e5d0();
                        sprintf(text2, (const char *)FUN_465eb0(0x28e), p->name);
                        FUN_492690(0x1a, text2, -1, 10);
                        FUN_4035f0(0)->FUN_4459f0(0);
                        break;
                    }
                    }
                }
                FUN_4346a0((Room_434000 *)this);
            }
        }
    }
    if (f16dc > 1200)
        FUN_434780((Room_434000 *)this, -1);
    f16dc++;
}
KEEP_METHOD(void, Lobby_434000, FUN_434000, ())

struct Pool_433c40
{
    char pad0[0xc];
    int fc;

    Peers_434000 *FUN_5265c0();
    void FUN_5269b0(int flags);
};

struct Holder_433c40
{
    char pad0[0x8c];
    Pool_433c40 *pool;
    char pad90[0x14];
    Peers_434000 *peers;
};

extern Holder_433c40 *g_98a6fc_433c40;

// NONMATCHING: register allocation and block order differ (0.49)
bool Lobby_434000::FUN_433c40(bool stop)
{
    char text1[256];
    char text2[256];
    Lobby_434000 *self = this;
    if (!g_98a6fc_433c40->peers)
    {
        if (!g_98a6fc_433c40->pool->fc)
            return false;
        g_98a6fc_433c40->peers = g_98a6fc_433c40->pool->FUN_5265c0();
        g_98a6fc_433c40->pool->FUN_5269b0(0);
    }
    if (!g_98a6fc_433c40->peers || !g_98a6fc_433c40->pool->fc)
        return false;
    unsigned int n = g_98a6fc_433c40->peers->FUN_563b20();
    if (n > 20)
        n = 20;
    b16e4 = 0;
    for (unsigned int i = 0; i < n; i++)
    {
        Slot_434000 *s = &self->slots[i];
        self->b16cf = 1;
        Ref_434000 r = g_98a6fc_433c40->peers->FUN_529ad0(i);
        char type = ((Peer_434000 *)r.p)->type;
        PeersP_434000 *peers = (PeersP_434000 *)g_98a6fc_433c40->peers;
        if (stop)
        {
            if (type == 0x1d)
                return true;
            continue;
        }
        switch (type)
        {
        case 1:
        {
            PeerRef_434000 q = peers->FUN_529ad0(i);
            Peer_434000 *p = q.p;
            q.FUN_55e5d0();
            s->type = type;
            s->a = p->f28;
            s->b = p->f2c;
            strcpy(s->name, p->name);
            s->flag = 0;
            break;
        }
        case 5:
        {
            PeerRef_434000 q = peers->FUN_529ad0(i);
            Peer_434000 *p = q.p;
            q.FUN_55e5d0();
            s->type = type;
            s->a = p->f28;
            s->b = p->f2c;
            strcpy(s->name, p->name);
            s->x = p->f78;
            s->y = p->f7c;
            s->flag = 0;
            break;
        }
        case 4:
        {
            PeerRef_434000 q = peers->FUN_529ad0(i);
            q.FUN_55e5d0();
            self->b16e4 = 1;
            break;
        }
        case 2:
        {
            self->b16e4 = 1;
            PeerRef_434000 q = peers->FUN_529ad0(i);
            Peer_434000 *p = q.p;
            q.FUN_55e5d0();
            sprintf(text1, (const char *)FUN_465eb0(0x28d), p->name);
            FUN_492690(0x19, text1, -1, 10);
            FUN_4035f0(0)->FUN_4459f0(0);
            break;
        }
        case 3:
        {
            PeerRef_434000 q = peers->FUN_529ad0(i);
            Peer_434000 *p = q.p;
            q.FUN_55e5d0();
            sprintf(text2, (const char *)FUN_465eb0(0x28e), p->name);
            FUN_492690(0x1a, text2, -1, 10);
            FUN_4035f0(0)->FUN_4459f0(0);
            break;
        }
        case 0x1d:
            return true;
        }
    }
    FUN_4346a0((Room_434000 *)this);
    return false;
}
KEEP_METHOD(bool, Lobby_434000, FUN_433c40, (bool))

struct Addr_490690
{
    int ip;
    unsigned short port;
    short pad6;
    int alt;

    char FUN_4917a0(const int *ip, short port, short id, const int *q);
    void FUN_4917d0(struct Reply_490690 *w);
};

struct Pkt_490690
{
    char *data;
    int len;
    int cap;
    int fc;
    Addr_490690 peer;
    char buf[0x518];

    char FUN_491a90(char raw, Addr_490690 *from, int unused);
};

struct Reply_490690
{
    virtual void write(void *p, int n);
    char FUN_491b60(Addr_490690 *to, char raw, int unused);

    char *data;
    int size;
    int cap;
    int pos;
    char inl[0x14];
};

struct Note_433270
{
    void FUN_433270();

    char pad0[0x244];
    Addr_490690 addr;
    char pad250[0x870 - 0x250];
};

struct Player_7dbdd8
{
    int ip;
    char pad4[0x64];
    char ack;
    char pad69[0x90 - 0x69];
};

struct InfoRef_433320;
struct Quad_535cd0;

struct Entry_433320
{
    bool FUN_433320();
    InfoRef_433320 FUN_5277f0();
    Pair_434000 *FUN_535ef0();
    Quad_535cd0 *FUN_535cd0();
    unsigned char FUN_5274d0();
    unsigned char FUN_5274f0();
    unsigned char FUN_527540();
    unsigned char FUN_527510();

    char pad0[0x24];
    int f24;
    char pad28[0x24];
    int f4c[13];
};

struct Roster_437d40
{
    int f0;
    unsigned int count;
    Entry_433320 items[49];
    char pad[0x68];
};

struct Text_524d00
{
    void FUN_524d00(int s);
    void FUN_524cf0();
    void FUN_524cd0();
    int FUN_48c360();

    int p;
};

struct Name_56f230
{
    int FUN_570ac0();
};

struct Info_524380
{
    int FUN_524380();
    Name_56f230 *FUN_56f230();
};

struct InfoRef_55e5d0
{
    void FUN_55e5d0();

    Info_524380 *p;
};

struct Stats_433940
{
    void FUN_433940(int info);
    Name_56f230 *FUN_4339a0(int i);
    void FUN_433a00();

    int p;
};

struct Svc_5300e0
{
    InfoRef_55e5d0 FUN_5300e0();
};

struct Sess_526340
{
    char FUN_526340(Conn_434000 *res, Roster_437d40 *msg);
    int FUN_48f4e0();
};

struct Holder_432d50
{
    int f0;
    Sess_526340 *session;
    Svc_5300e0 *svc;
    char padc[0x8c - 0xc];
    Factory_434000 *factory;
};

struct Task_432d50
{
    int value;
    int a4;
    int a8;

    void FUN_48f8e0();
};

struct Stats_432d50
{
    int f0;
    Task_432d50 task;
    int f10;
    Conn_434000 *request;
    int timer;
    int resend;
    int state;

    void FUN_432d50();
};

struct Owner_433760;
extern Holder_432d50 *g_98a6fc_432d50;
extern int g_659930;
extern int g_7d68a0;
extern int g_7d6894;
extern const char g_627d4c[];
extern Player_7dbdd8 g_7dbdd8[];
void __stdcall FUN_433760(Owner_433760 *o);
void __stdcall FUN_437d40(Roster_437d40 *r);
void __stdcall FUN_433210(Roster_437d40 *r);
struct Reader_491860;
bool FUN_433300(Reader_491860 *r);
void FUN_433690();
int FUN_43fa00();

// NONMATCHING: register allocation and block order differ (0.67)
void Stats_432d50::FUN_432d50()
{
    if (!request && task.value != 1)
        return;
    if (task.value != 1)
        return;
    if (g_98a6fc_432d50->factory->FUN_526d10() == 2)
    {
        if (state == 1)
        {
            if (!request)
                FUN_433760((Owner_433760 *)this);
            if (request && request->FUN_48c360() == 2)
            {
                Roster_437d40 roster;
                FUN_437d40(&roster);
                if (g_98a6fc_432d50->session->FUN_526340(request, &roster))
                {
                    if (roster.count)
                    {
                        char num[4];
                        _snprintf(num, 4, g_627d4c, roster.count);
                        g_659930 = 0;
                        unsigned int i;
                        for (i = 0; i < roster.count; i++)
                        {
                            if (!roster.items[i].FUN_433320())
                                goto fail;
                        }
                    }
                    else
                    {
                        g_659930 = 0;
                        task.FUN_48f8e0();
                    }
                    timer = 0;
                    Stats_433940 stats;
                    InfoRef_55e5d0 a = g_98a6fc_432d50->svc->FUN_5300e0();
                    stats.FUN_433940(a.p->FUN_524380());
                    a.FUN_55e5d0();
                    Text_524d00 mine;
                    mine.FUN_524d00(stats.FUN_4339a0(0)->FUN_570ac0());
                    InfoRef_55e5d0 b = g_98a6fc_432d50->svc->FUN_5300e0();
                    Text_524d00 host;
                    host.FUN_524d00(b.p->FUN_56f230()->FUN_570ac0());
                    b.FUN_55e5d0();
                    g_7d68a0 = host.FUN_48c360();
                    g_7d6894 = mine.FUN_48c360();
                    state = 2;
                    host.FUN_524cf0();
                    mine.FUN_524cf0();
                    stats.FUN_433a00();
                    FUN_433210(&roster);
                    goto timeout;
                }
            fail:
                g_98a6fc_432d50->session->FUN_48f4e0();
                g_98a6fc_432d50->session->FUN_48f4e0();
                task.FUN_48f8e0();
                task.value = 2;
                task.a4 = 0x17;
                request->FUN_525f80();
                request = 0;
                FUN_433210(&roster);
            }
        }
        else if (state == 2)
        {
            bool waiting = false;
            if (resend > 4)
            {
                waiting = true;
                for (int i = 0; i < g_659930; i++)
                {
                    Player_7dbdd8 *p = &g_7dbdd8[i];
                    if (p->ack)
                        continue;
                    Reply_490690 w;
                    w.data = w.inl;
                    w.cap = 0x14;
                    w.pos = 0;
                    w.size = 0;
                    waiting = false;
                    Note_433270 to;
                    Note_433270 self;
                    to.FUN_433270();
                    self.FUN_433270();
                    to.addr.FUN_4917a0(&p->ip, (short)0xa1ef, 0, 0);
                    self.addr.FUN_4917a0(&g_7d68a0, (short)0xa1ef, 0, &g_7d6894);
                    int kind = 11;
                    w.write(&kind, 2);
                    char op = 0x12;
                    w.write(&op, 1);
                    self.addr.FUN_4917d0(&w);
                    w.FUN_491b60(&to.addr, 0, 0);
                }
                resend = 0;
            }
            resend += FUN_43fa00();
            if (waiting || timer > 240)
            {
                state = 3;
                return;
            }
            Addr_490690 from;
            Pkt_490690 pkt;
            from.port = 0xa1ef;
            pkt.peer.port = 0xa1ef;
            pkt.data = pkt.buf;
            pkt.cap = 0x518;
            pkt.fc = 0;
            pkt.len = 0;
            if (pkt.FUN_491a90(0, &from, 0) && FUN_433300((Reader_491860 *)&pkt))
            {
                for (int i = 0; i < g_659930; i++)
                {
                    if (from.ip == g_7dbdd8[i].ip)
                        g_7dbdd8[i].ack = 1;
                }
            }
        }
        else
        {
            FUN_433690();
            state = 0;
            task.FUN_48f8e0();
        }
    }
timeout:
    timer += FUN_43fa00();
    if (timer > 1200)
    {
        task.FUN_48f8e0();
        task.value = 2;
        task.a4 = 0x17;
        if (request)
        {
            request->FUN_525f80();
            request = 0;
        }
    }
}
KEEP_METHOD(void, Stats_432d50, FUN_432d50, ())

struct Blob_524380
{
    void *data;
    int size;
    int used;
};

struct Info_433320
{
    Blob_524380 *FUN_524380();
    Name_56f230 *FUN_56f230();
};

struct InfoRef_433320
{
    Info_433320 *p;
};

struct Stats_433a40
{
    void FUN_433a40(void *mem, void *src, int used);
    Name_56f230 *FUN_4339a0(int i);
    void FUN_433a00();

    void *p;
    int size;
    int used;
};

struct Quad_535cd0
{
    int v[4];
};

struct Slot_7dbdb8
{
    int f0;
    int f4;
    int f8;
    int fc;
    Quad_535cd0 q;
    int ip;
    int f24;
    int f28;
    int f2c;
    char name[0x11];
    char tag[0x11];
    bool b52;
    char pad53;
    int stats[13];
    char ack;
    char pad89[7];
};

struct Svc_433320
{
    InfoRef_433320 FUN_5300e0();
};

struct Holder_433320
{
    int f0;
    int f4;
    Svc_433320 *svc;
};

extern Slot_7dbdb8 g_7dbdb8[];
extern int g_659a54;
extern short g_77c32c[];
extern Holder_433320 *g_98a6fc_433320;
void *FUN_5231d0(unsigned int size);
void FUN_431ce0(Entry_433320 *e, char *out);
void FUN_431db0(Entry_433320 *e, char *out);

static inline void Drop_433320(InfoRef_433320 &r)
{
    Res_434000 *p = (Res_434000 *)r.p;
    if (p && --p->refs == 0)
    {
        delete p;
        r.p = 0;
    }
}

// NONMATCHING: register allocation and block order differ (0.51)
bool Entry_433320::FUN_433320()
{
    Slot_7dbdb8 *slot = &g_7dbdb8[g_659930];
    g_659930++;
    slot->ack = 0;
    InfoRef_433320 r = FUN_5277f0();
    Blob_524380 *blob = r.p->FUN_524380();
    Stats_433a40 st;
    st.size = blob->size;
    st.used = blob->used;
    void *mem = FUN_5231d0(blob->size * 8);
    st.FUN_433a40(mem, blob->data, blob->used);
    st.p = mem;
    Drop_433320(r);
    if (st.used < 1)
    {
        g_659930--;
        st.FUN_433a00();
        return true;
    }
    Text_524d00 a;
    a.FUN_524d00(st.FUN_4339a0(0)->FUN_570ac0());
    InfoRef_433320 r2 = FUN_5277f0();
    Text_524d00 b;
    b.FUN_524d00(r2.p->FUN_56f230()->FUN_570ac0());
    Drop_433320(r2);
    InfoRef_433320 r3 = g_98a6fc_433320->svc->FUN_5300e0();
    Text_524d00 c;
    c.FUN_524d00(r3.p->FUN_56f230()->FUN_570ac0());
    Drop_433320(r3);
    if (c.FUN_48c360() != b.FUN_48c360() && !g_77c32c[g_659a54 + f4c[12] * 3])
    {
        g_659930--;
    }
    else
    {
        slot->f0 = 0;
        slot->f4 = 0;
        Pair_434000 *pp = FUN_535ef0();
        slot->f8 = pp->a;
        slot->fc = pp->b;
        slot->q = *FUN_535cd0();
        Text_524d00 d;
        d.FUN_524cd0();
        if (c.FUN_48c360() == b.FUN_48c360())
            d.p = a.p;
        else
            d.p = b.p;
        slot->ip = d.FUN_48c360();
        slot->f24 = FUN_5274d0();
        slot->f28 = FUN_5274f0();
        slot->f2c = FUN_527540() + FUN_527510();
        FUN_431ce0(this, slot->name);
        FUN_431db0(this, slot->tag);
        slot->b52 = f24 != 0;
        for (int i = 0; i < 13; i++)
            slot->stats[i] = f4c[i];
        d.FUN_524cf0();
    }
    c.FUN_524cf0();
    b.FUN_524cf0();
    a.FUN_524cf0();
    st.FUN_433a00();
    return true;
}

struct Inner_48f8e0
{
    int value;

    void FUN_48f8e0();
};

struct Res_m3gge;

struct Store_431850
{
    void FUN_527810(Ref_434000 info);
    void FUN_5274e0(unsigned char v);
    void FUN_527500(unsigned char v);
    void FUN_527520(unsigned char v);
    void FUN_527530(unsigned char v);

    char pad0[0x24];
    int f30;
    char pad28[0x4c - 0x28];
    int stats[13];
};

struct Conn_431850
{
    Res_m3gge *FUN_5262e0(int a, Store_431850 *store);
    int FUN_48f4e0();
};

struct Factory_431850
{
    Conn_431850 *FUN_526670();
};

struct Svc_431850
{
    Ref_434000 FUN_5300e0();
};

struct Holder_431850
{
    char pad0[4];
    Conn_431850 *conn;
    Svc_431850 *svc;
    Store_431850 store;
    Factory_431850 *factory;
};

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

    void FUN_431850();
};

extern Holder_431850 *g_98a6fc_431850;
extern char g_98a700;
extern int g_77ff90;
extern int g_77ff94;
extern int g_77ff98;
extern int g_77ff9c;
extern unsigned char g_77ffa0;
extern int g_77ffa4[13];
extern int g_95ad7c;
extern int g_95ad80;
extern int g_95ad84;
extern int g_95ae88;
extern int g_95ad88[64];
extern unsigned char g_830c20[];
extern int g_77ffd8[];
void FUN_431010();
void FUN_431d40(unsigned char *src, Store_431850 *store);
void FUN_431e10(int *src, Store_431850 *store);

// NONMATCHING: register allocation and block order differ (0.61)
void Lobby_4316b0::FUN_431850()
{
    g_77ff9c = 0;
    g_98a700 = 0;
    g_77ff98 = 1;
    memset(g_95ad88, 0, sizeof(g_95ad88));
    FUN_431010();
    int a = g_77ff94;
    int b = g_77ff98;
    g_95ad80 = g_77ff90 - a - b;
    g_95ad84 = b;
    g_95ae88 = g_77ff9c;
    g_95ad7c = a - g_77ff9c;
    Ref_434000 info = g_98a6fc_431850->svc->FUN_5300e0();
    g_98a6fc_431850->store.FUN_527810(info);
    g_98a6fc_431850->store.FUN_5274e0((unsigned char)g_95ad80);
    g_98a6fc_431850->store.FUN_527500((unsigned char)g_95ad7c);
    g_98a6fc_431850->store.FUN_527520((unsigned char)g_95ad84);
    g_98a6fc_431850->store.FUN_527530((unsigned char)g_95ae88);
    g_98a6fc_431850->store.f30 = g_77ffa0;
    FUN_431d40(g_830c20, &g_98a6fc_431850->store);
    FUN_431e10(g_77ffd8, &g_98a6fc_431850->store);
    g_98a6fc_431850->store.stats[0] = g_77ffa4[0];
    g_98a6fc_431850->store.stats[1] = g_77ffa4[1];
    g_98a6fc_431850->store.stats[2] = g_77ffa4[2];
    g_98a6fc_431850->store.stats[3] = g_77ffa4[3];
    g_98a6fc_431850->store.stats[4] = g_77ffa4[4];
    g_98a6fc_431850->store.stats[5] = g_77ffa4[5];
    g_98a6fc_431850->store.stats[6] = g_77ffa4[6];
    g_98a6fc_431850->store.stats[7] = g_77ffa4[7];
    g_98a6fc_431850->store.stats[8] = g_77ffa4[8];
    g_98a6fc_431850->store.stats[9] = g_77ffa4[9];
    g_98a6fc_431850->store.stats[10] = g_77ffa4[10];
    g_98a6fc_431850->store.stats[11] = g_77ffa4[11];
    g_98a6fc_431850->store.stats[12] = g_77ffa4[12];
    g_98a6fc_431850->conn = g_98a6fc_431850->factory->FUN_526670();
    host = g_98a6fc_431850->conn->FUN_5262e0(0, &g_98a6fc_431850->store);
    g_98a6fc_431850->conn->FUN_48f4e0();
    if (!host)
    {
        state.FUN_48f8e0();
        state.value = 6;
    }
    else
    {
        state.FUN_48f8e0();
        state.value = 1;
    }
}
KEEP_METHOD(void, Lobby_4316b0, FUN_431850, ())

struct Msg_437a40
{
    int f0;
    Entry_433320 user;
    char ok;
    char pad85[3];
};

struct Conn_435600
{
    char FUN_526340(Conn_434000 *res, Msg_437a40 *msg);
    int FUN_48f4e0();
};

struct Holder_435600
{
    int f0;
    Conn_435600 *conn;
    Svc_5300e0 *svc;
};

struct Join_435600
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual bool Teams();

    Task_432d50 task;
    int f10;
    int state;
    char pad18[8];
    char b20;
    char pad21[3];
    Conn_434000 *request;

    void FUN_435600();
    void FUN_491cd0();
};

extern Holder_435600 *g_98a6fc_435600;
extern Pair_434000 g_7dcbc8;
extern Quad_535cd0 g_7dcbd0;
extern int g_7d689c;
extern int g_7d6898;
extern int g_7d68d8;
void __stdcall FUN_437a40(Msg_437a40 *m);
void __stdcall FUN_435990(Msg_437a40 *m);

// NONMATCHING: register allocation and block order differ (0.74)
void Join_435600::FUN_435600()
{
    switch (state)
    {
    case 1:
        break;
    case 2:
        state = 5;
        return;
    default:
        FUN_491cd0();
        if (state == 7)
            b20 = 0;
        return;
    }
    if (!request || request->FUN_48c360() != 2)
        return;
    Msg_437a40 m;
    FUN_437a40(&m);
    if (g_98a6fc_435600->conn->FUN_526340(request, &m))
    {
        if (m.ok)
        {
            m.user.FUN_5274d0();
            int n = m.user.FUN_5274d0();
            if (Teams())
            {
                m.user.FUN_5274f0();
                n += m.user.FUN_5274f0();
            }
            if (n >= 1)
            {
                g_7dcbc8 = *m.user.FUN_535ef0();
                g_7dcbd0 = *m.user.FUN_535cd0();
                Stats_433940 st;
                InfoRef_55e5d0 r = *(InfoRef_55e5d0 *)&m.user.FUN_5277f0();
                st.FUN_433940(r.p->FUN_524380());
                r.FUN_55e5d0();
                Text_524d00 a;
                a.FUN_524d00(st.FUN_4339a0(0)->FUN_570ac0());
                InfoRef_55e5d0 r2 = *(InfoRef_55e5d0 *)&m.user.FUN_5277f0();
                Text_524d00 b;
                b.FUN_524d00(r2.p->FUN_56f230()->FUN_570ac0());
                r2.FUN_55e5d0();
                InfoRef_55e5d0 r3 = g_98a6fc_435600->svc->FUN_5300e0();
                Text_524d00 c;
                c.FUN_524d00(r3.p->FUN_56f230()->FUN_570ac0());
                r3.FUN_55e5d0();
                Text_524d00 d;
                d.FUN_524cd0();
                if (c.FUN_48c360() == b.FUN_48c360())
                    d.p = a.p;
                else
                    d.p = b.p;
                g_7d689c = d.FUN_48c360();
                g_7d6898 = 0xa1ef;
                state = 2;
                d.FUN_524cf0();
                c.FUN_524cf0();
                b.FUN_524cf0();
                a.FUN_524cf0();
                st.FUN_433a00();
                goto done;
            }
            task.FUN_48f8e0();
            task.value = 7;
            task.a4 = 5;
        }
        else
        {
            task.FUN_48f8e0();
            task.value = 7;
            task.a4 = 0xd;
        }
    }
    else
    {
        char num[4];
        _snprintf(num, 4, g_627d4c, g_98a6fc_435600->conn->FUN_48f4e0());
        task.FUN_48f8e0();
        task.value = 7;
        task.a4 = 9;
    }
    g_7d68d8 = 0x20;
done:
    request->FUN_525f80();
    request = 0;
    FUN_435990(&m);
}
KEEP_METHOD(void, Join_435600, FUN_435600, ())

struct Conn_436090
{
    int FUN_48c360();
    void FUN_525f80();
};

struct Room_432840
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
    int f1c;
    int f20;
    int f24;
    char pad28[8];
    int f30;
    int f34;
    char name[0xe8 - 0x38];
};

struct Result_432840
{
    int f0;
    int f4;
    unsigned int count;
    char padc[0x7c - 0xc];
    Room_432840 rooms[15];
    char pade74[0x7c];
};

struct Session_436d40
{
    int FUN_48f4e0();
    char FUN_52b850(Conn_436090 *c, Result_432840 *res);
};

struct Holder_436d40
{
    char pad0[0x98];
    Session_436d40 *lobby;
};

struct Server_65f0c0
{
    int f0;
    char name[0x10];
    int f14;
    int f18;
    int f1c;
    int f20;
    int f24;
    int f28;
    int f2c;
    int f30;
    int f34;
    int f38;
    int f3c;
};

struct Servers_65f0c0
{
    Server_65f0c0 s[1268];
    char pad13d00[0x1c];
    int count;
    int f13d20;
    int total;
    char pad13d28[0xc];
    char pending;
    char better;
    char pad13d36[0xa];
    int last;
    int best;

    char FUN_493db0(int id);
    char FUN_493e50();
    void FUN_493fc0(int a);
};

struct Lobby_436090
{
    virtual void v0();
    Task_432d50 task;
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
    int f368[9];
    int timer;
    char pad390[4];
    char host;
    char b395;
    char retry;
};

extern Holder_436d40 *g_98a6fc_436d40;
extern Servers_65f0c0 g_65f0c0_l;
void __stdcall FUN_432840(Result_432840 *r);
void __stdcall FUN_4328e0(Result_432840 *r);

// NONMATCHING: register allocation and block order differ (0.62)
void __stdcall FUN_436d40(Lobby_436090 *l)
{
    if (!l->query || l->query->FUN_48c360() != 2)
        return;
    g_65f0c0_l.FUN_493db0(l->f364);
    Result_432840 res;
    FUN_432840(&res);
    if (g_98a6fc_436d40->lobby->FUN_52b850(l->query, &res))
    {
        g_65f0c0_l.last = res.f4;
        unsigned int i;
        for (i = 0; i < res.count; i++)
        {
            Room_432840 *r = &res.rooms[i];
            g_65f0c0_l.s[g_65f0c0_l.count + i].f38 = r->f30;
            g_65f0c0_l.s[g_65f0c0_l.count + i].f3c = r->f34;
            g_65f0c0_l.s[g_65f0c0_l.count + i].f0 = r->f0;
            g_65f0c0_l.s[g_65f0c0_l.count + i].f14 = r->f8;
            g_65f0c0_l.s[g_65f0c0_l.count + i].f18 = r->f14;
            g_65f0c0_l.s[g_65f0c0_l.count + i].f24 = r->f10;
            g_65f0c0_l.s[g_65f0c0_l.count + i].f20 = r->fc;
            g_65f0c0_l.s[g_65f0c0_l.count + i].f28 = r->f1c;
            g_65f0c0_l.s[g_65f0c0_l.count + i].f1c = r->f18;
            g_65f0c0_l.s[g_65f0c0_l.count + i].f2c = g_65f0c0_l.total + i;
            strcpy(g_65f0c0_l.s[g_65f0c0_l.count + i].name, r->name);
            if (g_65f0c0_l.FUN_493db0(l->f364))
            {
                g_65f0c0_l.s[i].f30 = r->f20;
                g_65f0c0_l.s[i].f34 = r->f24;
            }
        }
        g_65f0c0_l.count += res.count;
        g_65f0c0_l.total += res.count;
    }
    else
    {
        g_98a6fc_436d40->lobby->FUN_48f4e0();
        g_98a6fc_436d40->lobby->FUN_48f4e0();
        g_65f0c0_l.total++;
    }
    l->query->FUN_525f80();
    l->query = 0;
    l->state = 9;
    FUN_4328e0(&res);
}
KEEP_FUNCTION(FUN_436d40)

struct Hud_98aaa0;
extern Hud_98aaa0 g_98aaa0;
void FUN_437930(Hud_98aaa0 *h);
void FUN_437880(Hud_98aaa0 *h);

static __forceinline void Copy_436560(Room_432840 *r, unsigned int i)
{
    g_65f0c0_l.s[g_65f0c0_l.count + i].f38 = r->f30;
    g_65f0c0_l.s[g_65f0c0_l.count + i].f3c = r->f34;
    g_65f0c0_l.s[g_65f0c0_l.count + i].f0 = r->f0;
    g_65f0c0_l.s[g_65f0c0_l.count + i].f14 = r->f8;
    g_65f0c0_l.s[g_65f0c0_l.count + i].f18 = r->f14;
    g_65f0c0_l.s[g_65f0c0_l.count + i].f24 = r->f10;
    g_65f0c0_l.s[g_65f0c0_l.count + i].f20 = r->fc;
    g_65f0c0_l.s[g_65f0c0_l.count + i].f28 = r->f1c;
    g_65f0c0_l.s[g_65f0c0_l.count + i].f1c = r->f18;
    g_65f0c0_l.s[g_65f0c0_l.count + i].f2c = g_65f0c0_l.total + i;
    strcpy(g_65f0c0_l.s[g_65f0c0_l.count + i].name, r->name);
}

// NONMATCHING: register allocation and block order differ (0.74)
void __stdcall FUN_436560(Lobby_436090 *l)
{
    if (!l->update || l->update->FUN_48c360() != 2)
        return;
    g_65f0c0_l.FUN_493db0(l->f364);
    Result_432840 res;
    FUN_432840(&res);
    if (g_98a6fc_436d40->lobby->FUN_52b850(l->update, &res))
    {
        g_65f0c0_l.last = res.f4;
        unsigned int i;
        for (i = 0; i < res.count; i++)
        {
            Room_432840 *r = &res.rooms[i];
            Copy_436560(r, i);
            if (g_65f0c0_l.FUN_493db0(l->f364))
            {
                g_65f0c0_l.s[g_65f0c0_l.count + i].f30 = r->f20;
                g_65f0c0_l.s[g_65f0c0_l.count + i].f34 = r->f24;
            }
        }
        g_65f0c0_l.count += res.count;
        g_65f0c0_l.total += res.count;
        l->update->FUN_525f80();
        l->update = 0;
        l->state = 9;
        if (l->retry)
        {
            l->retry = 0;
            l->task.FUN_48f8e0();
            if (g_65f0c0_l.s[0].f30 | g_65f0c0_l.s[0].f34)
                FUN_437930(&g_98aaa0);
            else
                FUN_437880(&g_98aaa0);
        }
        else if (!g_65f0c0_l.FUN_493e50())
            l->task.FUN_48f8e0();
    }
    else
    {
        int e = g_98a6fc_436d40->lobby->FUN_48f4e0();
        g_98a6fc_436d40->lobby->FUN_48f4e0();
        g_65f0c0_l.total++;
        l->update->FUN_525f80();
        l->update = 0;
        l->state = 9;
        if (e == 0x194 || e == -0x194)
        {
            if (l->retry)
            {
                l->retry = 0;
                l->task.FUN_48f8e0();
                FUN_437880(&g_98aaa0);
            }
            else if (!g_65f0c0_l.FUN_493e50())
                l->task.FUN_48f8e0();
        }
        else
        {
            l->task.FUN_48f8e0();
            l->task.value = 2;
            l->task.a4 = 0x2e;
        }
    }
    FUN_4328e0(&res);
}
KEEP_FUNCTION(FUN_436560)

// NONMATCHING: register allocation and block order differ (0.75)
void __stdcall FUN_4368d0(Lobby_436090 *l)
{
    if (!l->search || l->search->FUN_48c360() != 2)
        return;
    g_65f0c0_l.FUN_493db0(l->f364);
    Result_432840 res;
    FUN_432840(&res);
    if (g_98a6fc_436d40->lobby->FUN_52b850(l->search, &res))
    {
        g_65f0c0_l.last = res.f4;
        unsigned int i;
        for (i = 0; i < res.count; i++)
        {
            Room_432840 *r = &res.rooms[i];
            Copy_436560(r, i);
            if (g_65f0c0_l.FUN_493db0(l->f364))
            {
                g_65f0c0_l.s[g_65f0c0_l.count + i].f30 = r->f20;
                g_65f0c0_l.s[g_65f0c0_l.count + i].f34 = r->f24;
            }
        }
        g_65f0c0_l.count += res.count;
        g_65f0c0_l.total += res.count;
        l->search->FUN_525f80();
        l->search = 0;
        l->state = 9;
        if (l->retry)
        {
            l->retry = 0;
            l->task.FUN_48f8e0();
            if (g_65f0c0_l.s[0].f30 | g_65f0c0_l.s[0].f34)
                FUN_437930(&g_98aaa0);
            else
                FUN_437880(&g_98aaa0);
        }
        else if (g_65f0c0_l.pending)
        {
            g_65f0c0_l.pending = 0;
            l->task.FUN_48f8e0();
            if (!res.count)
                g_65f0c0_l.s[0].f14 = 0;
            if (g_65f0c0_l.FUN_493db0(l->f364))
                g_65f0c0_l.better = g_65f0c0_l.best > g_65f0c0_l.s[0].f14;
            else
                g_65f0c0_l.FUN_493fc0(0);
        }
        else if (!g_65f0c0_l.FUN_493e50())
            l->task.FUN_48f8e0();
    }
    else
    {
        int e = g_98a6fc_436d40->lobby->FUN_48f4e0();
        g_98a6fc_436d40->lobby->FUN_48f4e0();
        g_65f0c0_l.total++;
        l->search->FUN_525f80();
        l->search = 0;
        l->state = 9;
        if (e == 0x194 || e == -0x194 || e == 0)
        {
            if (l->retry)
            {
                l->retry = 0;
                l->task.FUN_48f8e0();
                FUN_437880(&g_98aaa0);
            }
            else if (g_65f0c0_l.pending)
            {
                g_65f0c0_l.pending = 0;
                l->task.FUN_48f8e0();
                if (g_65f0c0_l.FUN_493db0(l->f364))
                    g_65f0c0_l.better = 1;
                else
                    g_65f0c0_l.FUN_493fc0(0);
            }
            else if (!g_65f0c0_l.FUN_493e50())
                l->task.FUN_48f8e0();
        }
        else
        {
            l->task.FUN_48f8e0();
            l->task.value = 2;
            l->task.a4 = 0x2e;
        }
    }
    FUN_4328e0(&res);
}
KEEP_FUNCTION(FUN_4368d0)
