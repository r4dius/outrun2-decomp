// flags: /O2 /Ob1 /GL /Gy /arch:SSE /GS
// m3 functions built with buffer security checks.
#include "matching.h"
#include <wchar.h>
#include <string.h>

int FUN_48ff50(const unsigned char **pp);
wchar_t *FUN_581425(wchar_t *dst, const wchar_t *src);

extern int g_95ada8;
extern unsigned char g_95adac;
extern wchar_t *g_95adb0;
extern wchar_t g_95ae8c[];
extern int g_95ad98;
extern unsigned char g_95ad9c;
extern wchar_t *g_95ada0;
extern wchar_t g_95ad5c[];

int FUN_430f00(const unsigned char *s, char second, char force)
{
    wchar_t buf[16];
    int i = 0;
    int c;
    while ((c = FUN_48ff50(&s)) != 0 && i < 15)
        buf[i++] = (wchar_t)c;
    buf[i] = 0;
    if (second)
    {
        g_95ada8 = 2;
        g_95adac = force || wcscmp(buf, g_95ae8c);
        g_95adb0 = g_95ae8c;
        FUN_581425(g_95ae8c, buf);
        return g_95adac;
    }
    g_95ad98 = 1;
    g_95ad9c = force || wcscmp(buf, g_95ad5c);
    g_95ada0 = g_95ad5c;
    FUN_581425(g_95ad5c, buf);
    return g_95ad9c;
}

KEEP_FUNCTION(FUN_430f00)

struct Addr_m3gsg
{
    int ip;
    unsigned short port;
    unsigned short pad6;
    int f8;

    void FUN_491800();
};

struct Buf_m3gsg
{
    Buf_m3gsg()
    {
        data = buf;
        cap = 0x518;
        len = 0;
        pos = 0;
    }

    char *data;
    int pos;
    int cap;
    int len;
    char buf[0x518];
};

struct Writer_m3gsg : Buf_m3gsg
{
    virtual void write(const void *src, int len);

    void FUN_491b60(Addr_m3gsg *to, int a, int b);
};

struct Reader_m3gsg
{
    char *data;
    int pos;
    int cap;
    int len;
    int f10;
    unsigned short port;
    char pad16[6];
    char buf[0x518];

    char FUN_491a90(int sock, Addr_m3gsg *from, int a);
    void FUN_491860(void *dst, int count);
};

struct Inner_m3gsg
{
    void FUN_48f8e0();
};

struct Peer_m3gsg
{
    char pad0[0x20];
    int ip;
    int f24;
    int f28;
    int f2c;
    char name[0x11];
    char addr[0x11];
    char b52;
    char pad53;
    int vals[13];
    char pad88[0x90 - 0x88];
};

struct Lan_m3gsg
{
    char pad0[4];
    Inner_m3gsg timer;
    char pad5[0x14 - 0x5];
    int ticks;
    char b18;
    char pad19[3];
    Addr_m3gsg host;

    void FUN_430b40();
};

extern int g_659930;
extern Peer_m3gsg g_7dbdb8[25];

// NONMATCHING: EXE saves and restores edi (the reader argument register); 3052 does not
static void __stdcall FUN_430cb0(Lan_m3gsg *lan, Reader_m3gsg *r, Addr_m3gsg *from)
{
    Addr_m3gsg tmp;
    tmp.port = 0xa1ef;
    tmp.FUN_491800();
    {
        int key = from->ip;
        if (!lan->b18)
        {
            g_659930 = 0;
            lan->b18 = 1;
        }
        int n = g_659930;
        for (int i = 0; i < n; i++)
            if (!memcmp(&key, &g_7dbdb8[i].ip, 4))
                return;
        if (n >= 25)
            return;
        Peer_m3gsg *e = &g_7dbdb8[n];
        g_659930 = n + 1;
        e->ip = key;
        r->FUN_491860(&key, 1);
        e->f24 = *(unsigned char *)&key;
        e->f28 = 0;
        r->FUN_491860(&key, 1);
        e->f2c = *(unsigned char *)&key;
        r->FUN_491860(e->name, 0x11);
        e->name[0x10] = 0;
        r->FUN_491860(e->addr, 0x11);
        e->addr[0x10] = 0;
        r->FUN_491860(&key, 1);
        e->b52 = *(unsigned char *)&key != 0;
        r->FUN_491860(&key, 1);
        e->vals[0] = *(unsigned char *)&key;
        r->FUN_491860(&key, 1);
        e->vals[1] = *(unsigned char *)&key;
        r->FUN_491860(&key, 1);
        e->vals[2] = *(unsigned char *)&key;
        r->FUN_491860(&key, 1);
        e->vals[3] = *(unsigned char *)&key;
        r->FUN_491860(&key, 1);
        e->vals[4] = *(unsigned char *)&key;
        r->FUN_491860(&key, 1);
        e->vals[5] = *(unsigned char *)&key;
        r->FUN_491860(&key, 1);
        e->vals[6] = *(unsigned char *)&key;
        r->FUN_491860(&key, 1);
        e->vals[7] = *(unsigned char *)&key;
        r->FUN_491860(&key, 1);
        e->vals[8] = *(unsigned char *)&key;
        r->FUN_491860(&key, 1);
        e->vals[9] = *(unsigned char *)&key;
        r->FUN_491860(&key, 1);
        e->vals[10] = *(unsigned char *)&key;
        r->FUN_491860(&key, 1);
        e->vals[11] = *(unsigned char *)&key;
        r->FUN_491860(&key, 1);
        e->vals[12] = *(unsigned char *)&key;
    }
}

static __forceinline void Put_m3gsg(Writer_m3gsg &w, const void *src, int len)
{
    w.write(src, len);
}

void Lan_m3gsg::FUN_430b40()
{
    int v;
    if (ticks)
    {
        if (ticks % 15 == 0)
        {
            Writer_m3gsg w;
            v = 1;
            Put_m3gsg(w, &v, 2);
            *(char *)&v = 0x1a;
            Put_m3gsg(w, &v, 1);
            w.FUN_491b60(host.ip ? &host : 0, 0, 0);
        }
        Reader_m3gsg r;
        Addr_m3gsg from;
        r.data = r.buf;
        r.cap = 0x518;
        r.port = 0xa1ef;
        r.len = 0;
        r.pos = 0;
        from.port = 0xa1ef;
        if (r.FUN_491a90(0, &from, 0) || r.FUN_491a90(1, &from, 0))
        {
            r.FUN_491860(&v, 2);
            r.FUN_491860(&v, 1);
            if (*(char *)&v == 0x1b)
                FUN_430cb0(this, &r, &from);
        }
        if (--ticks)
            return;
        if (!b18)
            g_659930 = 0;
    }
    timer.FUN_48f8e0();
}

KEEP_METHOD(void, Lan_m3gsg, FUN_430b40, ())

struct Obj244_m3gsg
{
    void FUN_4917d0(Writer_m3gsg *w);
};

struct Game_m3gsg
{
    char pad0[0x244];
    Obj244_m3gsg obj;
};

struct Session_m3gsg
{
    char pad0[5];
    char b5;
    char pad6;
    char b7;
    char pad8[0x58 - 0x8];
    Game_m3gsg *game;

    void FUN_453f80(char *a, char *b);
};

struct Net2_m3gsg
{
    int FUN_56ee70();
};

struct Writer2_m3gsg : Writer_m3gsg
{
    void FUN_491900(const char *s, int n);
};

struct Host_m3gsg
{
    char pad0[0x10];
    Addr_m3gsg from;

    void FUN_491860(void *dst, int count);
    char FUN_4307b0();
};

extern Session_m3gsg *g_7d68ac_gsg;
Session_m3gsg **g_7d68ac_gsg_addr_gs_gs = &g_7d68ac_gsg;
extern Session_m3gsg g_988dc8_gsg;
extern Net2_m3gsg g_659930_gsg;
extern char g_7c23e0[];
extern char g_65a7b8[];
extern char g_65a7a4[13];

char Host_m3gsg::FUN_4307b0()
{
    Session_m3gsg *s = g_7d68ac_gsg;
    if (s != &g_988dc8_gsg || !s->b5 || !s->b7)
        return 0;
    int v;
    FUN_491860(&v, 1);
    if (*(char *)&v != 0x1a)
        return 0;
    Writer2_m3gsg w;
    int len;
    int a;
    int b;
    len = 0;
    Put_m3gsg(w, &len, 2);
    *(char *)&v = 0x1b;
    Put_m3gsg(w, &v, 1);
    g_7d68ac_gsg->game->obj.FUN_4917d0(&w);
    g_7d68ac_gsg->FUN_453f80((char *)&a, (char *)&b);
    *(char *)&v = *(char *)&b;
    Put_m3gsg(w, &v, 1);
    *(char *)&v = *(char *)&a;
    Put_m3gsg(w, &v, 1);
    w.FUN_491900(g_7c23e0, 0x11);
    w.FUN_491900(g_65a7b8, 0x11);
    *(char *)&v = (g_659930_gsg.FUN_56ee70() & 5) != 0;
    Put_m3gsg(w, &v, 1);
    *(char *)&v = g_65a7a4[0];
    Put_m3gsg(w, &v, 1);
    *(char *)&v = g_65a7a4[1];
    Put_m3gsg(w, &v, 1);
    *(char *)&v = g_65a7a4[2];
    Put_m3gsg(w, &v, 1);
    *(char *)&v = g_65a7a4[3];
    Put_m3gsg(w, &v, 1);
    *(char *)&v = g_65a7a4[4];
    Put_m3gsg(w, &v, 1);
    *(char *)&v = g_65a7a4[5];
    Put_m3gsg(w, &v, 1);
    *(char *)&v = g_65a7a4[6];
    Put_m3gsg(w, &v, 1);
    *(char *)&v = g_65a7a4[7];
    Put_m3gsg(w, &v, 1);
    *(char *)&v = g_65a7a4[8];
    Put_m3gsg(w, &v, 1);
    *(char *)&v = g_65a7a4[9];
    Put_m3gsg(w, &v, 1);
    *(char *)&v = g_65a7a4[10];
    Put_m3gsg(w, &v, 1);
    *(char *)&v = g_65a7a4[11];
    Put_m3gsg(w, &v, 1);
    *(char *)&v = g_65a7a4[12];
    Put_m3gsg(w, &v, 1);
    int n = w.pos - 2;
    len = n > 0 ? n : 0;
    w.len = 0;
    Put_m3gsg(w, &len, 2);
    w.FUN_491b60(&from, 0, 0);
    return 1;
}

KEEP_METHOD(char, Host_m3gsg, FUN_4307b0, ())
