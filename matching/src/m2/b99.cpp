// LAN session per-frame update.
#include "matching.h"

struct Msg_490940
{
    void *vt;
    char *data;
    int size;
    int cap;
    int pos;
    char inl[4];

    void FUN_490670();
    void FUN_491890();
};

struct Writer_490940
{
    virtual void write(char *p, int n);
};

struct Group_490940
{
    unsigned short id;
    char pad2[6];
    int state;
    int phase;
    char ready;
    char pad11[0x254 - 0x11];
    int f254;
    char pad258[0x288 - 0x258];
    int f288;
    int f28c;
    int f290;
    char pad294[0x2a0 - 0x294];
    int f2a0;
    char pad2a4[0x858 - 0x2a4];
    int f858;

    void FUN_4f4590();
    void FUN_4f4cd0(int);
    void FUN_4f4ed0(Msg_490940 *m);
    void FUN_4f4790(Msg_490940 *m);
    void FUN_4f4d80();
};

struct Session_490940
{
    char pad0[5];
    char active;
    char pad6;
    char hosting;
    char pad8[0x14 - 8];
    int count;
    Group_490940 *groups[10];
    unsigned short ids[10];
    int nids;
    Group_490940 *local;
    Group_490940 *host;
    char pad60[0x94 - 0x60];
    int f94;
    int f98;
    int f9c;
    int fa0;
    int fa4;
    int fa8;

    void FUN_454bb0(Group_490940 *g);
    Group_490940 *FUN_453ee0(struct Addr_490690 *from);
    char FUN_430770(struct Pkt_490690 *p);
    void FUN_4541f0();
};

struct Inner_490940
{
    void FUN_48f8e0();
};

struct Pad_490940
{
    unsigned FUN_56ee70();
};

struct Menu_490940
{
    void FUN_438510();
    void FUN_4305b0();
};

extern Session_490940 *g_7d68ac_s490940;
extern Session_490940 g_98a650_s490940;
extern Menu_490940 g_98ab00_s490940;
extern Menu_490940 g_988db4_s490940;
extern Pad_490940 g_659930_s490940;
extern Msg_490940 g_63d930;
extern int g_63d938;
extern short g_63d944;
extern char g_63d946;
extern unsigned g_830c04;
extern int g_830be8;
extern int g_850b18;
extern int g_7d68a4;
extern int g_7d68a8;
void FUN_454060_s();
void FUN_490810_s();
int FUN_43fa00_s();
void FUN_4f51e0_s();
void FUN_5163c0_s();
char FUN_5165f0_s(Group_490940 *g, int i);
char FUN_515800_s();
char FUN_490290_s();
char FUN_4904e0_s();

struct Screen_490940
{
    void *vt;
    int state;
    int next;
    char pad0c[8];
    char closing;

    void FUN_490690(char quiet);
    char FUN_490030(struct Pkt_490690 *p, Group_490940 *g);
    void FUN_490530(char);
    void FUN_490940();
};

// NONMATCHING: LAN lobby frame update; zero register is ebp instead of ebx and the session reloads differ (0.79)
void Screen_490940::FUN_490940()
{
    if (!g_7d68ac_s490940 || !g_7d68ac_s490940->active || closing || (state != 0 && state != 1))
    {
        FUN_490690(1);
        if (closing)
            FUN_490530(1);
        g_830be8 = 0;
        return;
    }
    FUN_454060_s();
    FUN_490690(0);
    FUN_490810_s();
    g_7d68ac_s490940->local->FUN_4f4590();
    Session_490940 *s = g_7d68ac_s490940;
    if (s->hosting)
        s->local->phase = 0;
    else
    {
        Group_490940 *me = s->local;
        switch (me->phase)
        {
        case 0:
            g_830c04 += FUN_43fa00_s();
            if (g_830c04 > 6)
            {
                for (int i = 0; i < g_7d68ac_s490940->count; i++)
                {
                    Group_490940 *g = g_7d68ac_s490940->groups[i];
                    if (g->phase == 1)
                    {
                        Msg_490940 m;
                        char b;
                        m.FUN_490670();
                        b = 0x13;
                        ((Writer_490940 *)&m)->write(&b, 1);
                        b = 1;
                        if (!g->ready)
                            b = 0;
                        ((Writer_490940 *)&m)->write(&b, 1);
                        g->FUN_4f4ed0(&m);
                    }
                }
                g_830c04 %= 6;
            }
            break;
        case 1:
        {
            g_830c04 += FUN_43fa00_s();
            if (g_830c04 > 6)
                g_830c04 %= 6;
            Session_490940 *t = g_7d68ac_s490940;
            Group_490940 *l = t->local;
            int id = l->id;
            int i;
            for (i = 0; i < t->count; i++)
            {
                Group_490940 *g = t->groups[i];
                if (g != t->host && id > g->id && !g->ready)
                    break;
            }
            if (i < t->count)
            {
                t->fa8 -= FUN_43fa00_s();
                if (g_7d68ac_s490940->fa8 <= 0)
                    g_7d68ac_s490940->host->FUN_4f4cd0(0);
            }
            else
                l->phase = 0;
            break;
        }
        case 2:
        {
            if (s->nids == -1)
                break;
            for (int k = 0; k < s->nids; k++)
            {
                unsigned short id = s->ids[k];
                if (id > me->id)
                    continue;
                int i;
                for (i = 0; i < s->count; i++)
                {
                    Group_490940 *g = s->groups[i];
                    if (id == g->id && g->state)
                        break;
                }
                if (i == s->count)
                    goto done;
            }
            for (int i = 0; i < s->count; i++)
            {
                Group_490940 *g = s->groups[i];
                if (g == me)
                {
                    me->phase = 1;
                    g_7d68ac_s490940->fa8 = 0x2d0;
                    break;
                }
                if (g->phase == 1 || g->phase == 2)
                    break;
            }
            break;
        }
        }
    }
done:
    if (g_659930_s490940.FUN_56ee70() & 1)
    {
        int st = g_7d68ac_s490940->local->state;
        if (st && st != 7)
            FUN_4f51e0_s();
    }
    g_7d68ac_s490940->f94++;
    g_850b18++;
    for (int i = 0; i < g_7d68ac_s490940->count; i++)
    {
        Group_490940 *g = g_7d68ac_s490940->groups[i];
        g->f288++;
        g->f28c++;
        g->f290++;
    }
    s = g_7d68ac_s490940;
    if (s->f9c == s->local->state && s->fa0 == s->local->phase)
        s->f98++;
    else
    {
        s->f9c = s->local->state;
        g_7d68ac_s490940->fa0 = g_7d68ac_s490940->local->phase;
        g_7d68ac_s490940->f98 = 0;
    }
    if (g_7d68ac_s490940->hosting)
    {
        FUN_5163c0_s();
        for (int i = 0; i < g_7d68ac_s490940->count;)
        {
            Group_490940 *g = g_7d68ac_s490940->groups[i];
            if (g == g_7d68ac_s490940->local || FUN_5165f0_s(g, i))
                i++;
            else
                g_7d68ac_s490940->FUN_454bb0(g_7d68ac_s490940->groups[i]);
        }
    }
    else if (!FUN_515800_s())
    {
        if (g_7d68ac_s490940 == &g_98a650_s490940)
            g_98ab00_s490940.FUN_438510();
        else
            g_988db4_s490940.FUN_4305b0();
        if (state == 0 || state == 1)
        {
            ((Inner_490940 *)&state)->FUN_48f8e0();
            state = 7;
            int st = g_7d68ac_s490940->local->state;
            if (st == 0)
                next = 9;
            else
                next = (st != 7) * 2 + 8;
        }
        return;
    }
    if ((g_659930_s490940.FUN_56ee70() & 2) && (FUN_490290_s() || (g_7d68a4 > g_7d68a8 && FUN_4904e0_s())))
        g_7d68ac_s490940->FUN_4541f0();
    g_63d944 = (short)g_63d938;
    g_63d946 = 0;
    g_63d930.FUN_491890();
    char b = 0x19;
    ((Writer_490940 *)&g_63d930)->write(&b, 1);
    g_7d68ac_s490940->local->FUN_4f4790(&g_63d930);
    if (g_63d946 || g_63d938 != g_63d944)
    {
        for (int i = 0; i < g_7d68ac_s490940->count; i++)
        {
            Group_490940 *g = g_7d68ac_s490940->groups[i];
            if (g != g_7d68ac_s490940->local)
                g->FUN_4f4ed0(&g_63d930);
        }
    }
    for (int i = 0; i < g_7d68ac_s490940->count; i++)
    {
        Group_490940 *g = g_7d68ac_s490940->groups[i];
        if (g->f2a0 || (g->f858 && g->f28c > 7))
            g->FUN_4f4d80();
    }
    g_830be8++;
}
KEEP_METHOD(void, Screen_490940, FUN_490940, ())

struct Addr_490690
{
    int ip;
    unsigned short port;
    short pad6;
    int alt;

    char FUN_4917a0(const int *ip, short port, short id, const int *q);
};

struct Pkt_490690
{
    unsigned char *data;
    int len;
    int cap;
    int fc;
    Addr_490690 peer;
    unsigned char buf[0x800];

    char FUN_491a90(char raw, Addr_490690 *from, int unused);
};

struct Buf_490690
{
    Buf_490690()
    {
        data = inl;
        cap = 4;
        pos = 0;
        size = 0;
    }

    char *data;
    int size;
    int cap;
    int pos;
    char inl[4];
};

struct Reply_490690 : Buf_490690
{
    virtual void write(void *p, int n);
    char FUN_491b60(Addr_490690 *to, char raw, int unused);
};

extern Session_490940 g_988dc8_s490940;

// NONMATCHING: the EXE tests the FUN_490030 result against the zero register and keeps the byte local 4-aligned (0.95)
void Screen_490940::FUN_490690(char quiet)
{
    Addr_490690 from;
    Pkt_490690 p;
    p.data = p.buf;
    p.cap = 0x800;
    p.peer.port = 0xa1ef;
    p.fc = 0;
    p.len = 0;
    from.port = 0xa1ef;
    while (p.FUN_491a90(0, &from, 0))
    {
        Session_490940 *s = g_7d68ac_s490940;
        if (s == &g_988dc8_s490940 && s->active && s->hosting)
        {
            p.fc = 2;
            if (g_988dc8_s490940.FUN_430770(&p))
                continue;
            s = g_7d68ac_s490940;
            p.fc = 0;
        }
        if (!quiet)
        {
            Group_490940 *g = s->FUN_453ee0(&from);
            if (g == g_7d68ac_s490940->local)
                g = 0;
            else if (g)
            {
                g->f254 = 0;
                g->ready = 1;
            }
            if (FUN_490030(&p, g))
                continue;
        }
        if (p.data[2] == 0x11 || !p.data[3])
            continue;
        Reply_490690 m;
        Reply_490690 *pm = &m;
        char c;
        int kind = 2;
        pm->write(&kind, 2);
        c = 0x11;
        pm->write(&c, 1);
        c = 0;
        pm->write(&c, 1);
        m.FUN_491b60(&from, 0, 0);
    }
}
KEEP_METHOD(void, Screen_490940, FUN_490690, (char))

struct SockAddr_491990
{
    short family;
    unsigned short port;
    int addr;
    char zero[8];
};

extern "C" __declspec(dllimport) int __stdcall socket(int af, int type, int proto);
extern "C" __declspec(dllimport) int __stdcall setsockopt(int s, int level, int opt, const char *val, int len);
extern "C" __declspec(dllimport) unsigned short __stdcall htons(unsigned short v);
extern "C" __declspec(dllimport) unsigned short __stdcall ntohs(unsigned short v);
extern "C" __declspec(dllimport) int __stdcall bind(int s, const SockAddr_491990 *a, int len);
extern "C" __declspec(dllimport) int __stdcall ioctlsocket(int s, long cmd, unsigned long *arg);
extern "C" __declspec(dllimport) int __stdcall closesocket(int s);
extern "C" __declspec(dllimport) int __stdcall recvfrom(int s, char *buf, int len, int flags, SockAddr_491990 *from, int *fromlen);
extern "C" __declspec(dllimport) int __stdcall sendto(int s, const char *buf, int len, int flags, const SockAddr_491990 *to, int tolen);

extern int g_65b51c;
extern int g_65b520;
extern int g_65b524;
extern int g_7d6890;

// NONMATCHING: the EXE loads the socket before the port store and places the success return after the failure path (0.77)
int FUN_491990(int kind)
{
    unsigned long nb;
    SockAddr_491990 a;
    int *s = kind == 1 ? &g_65b520 : (kind == 2 ? &g_65b524 : &g_65b51c);
    if (*s != -1)
        return *s;
    *s = socket(2, 2, 0x11);
    if (*s != -1)
    {
        if (kind == 1)
        {
            int on = kind;
            if (setsockopt(*s, 0xffff, 0x20, (const char *)&on, 4))
                goto fail;
        }
        a.family = 2;
        a.port = htons(kind == 1 ? 0xa1f0 : (kind == 2) * 2 + 0xa1ef);
        a.addr = 0;
        if (bind(*s, &a, 0x10) < 0)
            goto fail;
        nb = 1;
        if (ioctlsocket(*s, 0x8004667e, &nb) >= 0)
            return *s;
    fail:
        closesocket(*s);
        *s = -1;
    }
    return -1;
}
KEEP_FUNCTION(FUN_491990)

char Pkt_490690::FUN_491a90(char raw, Addr_490690 *from, int unused)
{
    int s = FUN_491990(raw != 0);
    if (s == -1)
        return 0;
    SockAddr_491990 a;
    int alen = 0x10;
    int n = recvfrom(s, (char *)data, cap, 0, &a, &alen);
    if (n <= 0)
        return 0;
    unsigned short id = 0;
    if (!raw)
    {
        id = (unsigned short)((data[0] << 8) + data[1]);
        *(short *)data = (short)(n - 2);
    }
    if (from)
        from->FUN_4917a0(&a.addr, ntohs(a.port), id, 0);
    peer.FUN_4917a0(&a.addr, ntohs(a.port), id, 0);
    len = n;
    fc = 0;
    return 1;
}
KEEP_METHOD(char, Pkt_490690, FUN_491a90, (char, Addr_490690 *, int))

// NONMATCHING: first pass (0.79)
char Reply_490690::FUN_491b60(Addr_490690 *to, char raw, int unused)
{
    char r = 1;
    if (to)
        r = raw;
    int s = FUN_491990(r != 0);
    if (s == -1)
        return 0;
    SockAddr_491990 a;
    a.family = 2;
    if (to)
    {
        if (g_7d6890 && to->ip == g_7d6890)
        {
            a.addr = to->alt;
            a.port = htons(0xa1ef);
        }
        else
        {
            a.addr = to->ip;
            a.port = htons(to->port);
        }
    }
    else
    {
        a.addr = -1;
        a.port = htons(0xa1ef);
    }
    if (!r)
    {
        int id = 0;
        if (g_7d68ac_s490940 && g_7d68ac_s490940->local)
            id = g_7d68ac_s490940->local->id;
        data[0] = (char)(id >> 8);
        data[1] = (char)id;
    }
    int n = sendto(s, data, size, 0, &a, 0x10);
    if (!r)
        *(short *)data = (short)(size - 2);
    return n == size;
}
typedef char (Reply_490690::*Send_491b60)(Addr_490690 *, char, int);
Send_491b60 Keep_491b60()
{
    return &Reply_490690::FUN_491b60;
}
KEEP_FUNCTION(Keep_491b60)
