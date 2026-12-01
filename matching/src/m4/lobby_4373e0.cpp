// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Network lobby player list requests.
#include "matching.h"
#include <new>
#include <string.h>

struct Inner_48f8e0
{
    int value;
    int a4;
    int a8;

    void FUN_48f8e0();
};

struct Conn_4373e0
{
    int FUN_48c360();
    void FUN_525f80();
};

struct Session_4373e0
{
    Conn_4373e0 *FUN_52bf60(int, int, int);
    Conn_4373e0 *FUN_52be90(int, int, int);
    char FUN_52c030(Conn_4373e0 *conn, void *list);
    int FUN_48c360();
};

struct Factory_4373e0
{
    int FUN_526d10();
    Session_4373e0 *FUN_5268e0();
};

struct Holder_4373e0
{
    char pad0[0x8c];
    Factory_4373e0 *factory;
    char pad90[0xc];
    Session_4373e0 *players;
};
extern Holder_4373e0 *g_98a6fc_pl;

struct Base_5272b0
{
    Base_5272b0();
    virtual void v0();
};

struct Packet_4376c0
{
    virtual ~Packet_4376c0();
    int refs;
    char pad8[0xa0];
    unsigned int size;
    char padac[4];
    char *data;

    int release()
    {
        return --refs;
    }
};

struct PacketRef_4376c0
{
    Packet_4376c0 *p;

    PacketRef_4376c0(const PacketRef_4376c0 &o) : p(o.p)
    {
        if (p)
            p->refs++;
    }
    ~PacketRef_4376c0()
    {
        if (p && p->release() == 0)
            delete p;
    }
};

struct Entry_437280
{
    static void operator delete(void *p);

    int value;
};

struct Vector_437260
{
    Entry_437280 *first;
    Entry_437280 *last;
    Entry_437280 *end;

    void FUN_437a00(Entry_437280 *from, Entry_437280 *to);
    void clear()
    {
        FUN_437a00(first, end);
        delete first;
        first = 0;
        end = 0;
        last = 0;
    }

    Vector_437260()
    {
        first = 0;
        last = 0;
        end = 0;
    }
};

struct List_437260 : Base_5272b0
{
    Vector_437260 items;

    List_437260();
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

struct Result_4373e0 : Base_5272b0
{
    int f4;
    int f8;
    int fc;

    Result_4373e0()
    {
    }
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

List_437260::List_437260()
{
}

struct Players_4373e0
{
    int pad0;
    Inner_48f8e0 task;
    int f10;
    int state;
    int f18;
    int f1c;
    Conn_4373e0 *c20;
    Conn_4373e0 *c24;
    Conn_4373e0 *c28;
    void *f2c;
    void *f30;
    int mode;
    int timer;

    void FUN_4373e0();
};

struct Lobby_4370e0
{
    int pad0;
    Inner_48f8e0 task;
    int f10;
    int state;
    char pad18[0x374];
    int timer;
    char pad390[4];
    char host;
};

void FUN_437580(Players_4373e0 *p)
{
    if (p->c24)
    {
        p->c24->FUN_525f80();
        p->c24 = 0;
    }
    if (p->c20)
    {
        p->c20->FUN_525f80();
        p->c20 = 0;
    }
    if (p->c28)
    {
        p->c28->FUN_525f80();
        p->c28 = 0;
    }
    p->task.FUN_48f8e0();
    p->task.value = 2;
    p->task.a4 = 0x30;
}

void FUN_4376a0(Players_4373e0 *p)
{
    p->c24 = g_98a6fc_pl->players->FUN_52bf60(0, p->f18, p->f1c);
}

void FUN_4377c0(Players_4373e0 *p)
{
    p->c28 = g_98a6fc_pl->players->FUN_52be90(0, p->f18, p->f1c);
    if (!p->c28)
        FUN_437580(p);
}

void FUN_4370e0(Lobby_4370e0 *l)
{
    l->state = 7;
    l->timer = 0;
    if (!l->host)
    {
        l->task.FUN_48f8e0();
        l->task.value = 1;
    }
}


struct Obj_437880;
void FUN_437880(Obj_437880 *o);

bool __stdcall FUN_4377f0(Players_4373e0 *p, Conn_4373e0 **conn, void *list)
{
    if (!*conn || (*conn)->FUN_48c360() != 2)
        return false;
    bool ok = true;
    if (g_98a6fc_pl->players->FUN_52c030(*conn, list))
    {
        p->task.FUN_48f8e0();
    }
    else
    {
        ok = false;
        g_98a6fc_pl->players->FUN_48c360();
        if (p->mode == 2)
            FUN_437880((Obj_437880 *)p);
        else
            FUN_437580(p);
    }
    if (*conn)
    {
        (*conn)->FUN_525f80();
        *conn = 0;
    }
    return ok;
}

class bdLogMessage_4379b0
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *);
extern bool g_85dea4;

// bdArray<bdReference<bdLobbyFile> >::operator[] (bdArray.inl), out of line
PacketRef_4376c0 *FUN_4379b0(Vector_437260 *v, unsigned int i)
{
    do
    {
        if (!(i < (unsigned int)v->end))
        {
            bdLogMessage_4379b0 msg;
            FUN_523fb0(msg.FUN_523e40("Z:\\OR2PLUS\\Net\\DW\\WIN32\\bdCore/bdContainers/bdArray.inl",
                           "class bdReference<class bdLobbyFile> &__thiscall bdArray<class bdReference<class bdLobbyFile> >::operator [](const unsigned int)",
                           0x68, "dw/err"),
                "", "bdArray<T>::operator[], rangecheck failed");
        }
    } while (g_85dea4);
    return &((PacketRef_4376c0 *)v->first)[i];
}

extern char g_672e08[];

// NONMATCHING: EXE takes p in ebx and the packet array index in esi/edi (FUN_4379b0 custom convention)
void FUN_4376c0(Players_4373e0 *p)
{
    if (!FUN_4377f0(p, &p->c24, p->f30))
        return;
    Vector_437260 *items = &((List_437260 *)p->f30)->items;
    PacketRef_4376c0 packet = *FUN_4379b0(items, 0);
    char *buf = new char[packet.p->size];
    memcpy(buf, packet.p->data, packet.p->size);
    memcpy(g_672e08, buf, packet.p->size);
    delete buf;
    ((List_437260 *)p->f30)->items.clear();
}

struct Msg_4375d0
{
    Msg_4375d0(int type);
    virtual ~Msg_4375d0();
    void FUN_52c290(void *data, unsigned int size);
    static void *operator new(unsigned int size);
    static void operator delete(void *p);

    char pad4[0xac];
    char *data;
    int fb4;
};

struct Info_4375d0
{
    char pad0[0x100];
    unsigned int size;
};
Info_4375d0 *FUN_465f30_s();

struct Server_4375d0
{
    Conn_4373e0 *FUN_52bd00(int, const void *, Msg_4375d0 *, int, int);
};

struct Holder_4375d0
{
    char pad0[0x9c];
    Server_4375d0 *server;
};
extern Holder_4375d0 *g_98a6fc_sv;
extern void *(*g_753d2c)(unsigned int);
extern const char g_627fa8[];

void __stdcall FUN_4375d0(Players_4373e0 *p)
{
    Info_4375d0 *info = FUN_465f30_s();
    Msg_4375d0 *msg = new Msg_4375d0(0);
    msg->FUN_52c290(g_753d2c(info->size), info->size);
    memcpy(msg->data, info, info->size);
    p->c20 = g_98a6fc_sv->server->FUN_52bd00(0, g_627fa8, msg, 0, 0);
    if (!p->c20)
        FUN_437580(p);
    delete msg;
}
extern void *g_98a708_l;
extern const char g_627f8c[];
void FUN_431bf0(const char *format, ...);

// NONMATCHING: EXE passes this to FUN_4376c0 in ebx and keeps the constant 1 in esi
void Players_4373e0::FUN_4373e0()
{
    if (task.value != 1)
        return;
    if (g_98a6fc_pl->factory->FUN_526d10() == 2)
    {
        if (!g_98a6fc_pl->players)
            g_98a6fc_pl->players = g_98a6fc_pl->factory->FUN_5268e0();
        if (mode == 0)
        {
            if (!f2c)
                f2c = new Result_4373e0;
            if (!c20)
                FUN_4375d0(this);
            if (FUN_4377f0(this, &c20, f2c))
            {
                f18 = ((Result_4373e0 *)f2c)->f8;
                f1c = ((Result_4373e0 *)f2c)->fc;
                FUN_4370e0((Lobby_4370e0 *)&g_98a708_l);
            }
        }
        if (mode == 1)
        {
            if (!f30)
                f30 = new List_437260;
            if (!c24)
                FUN_4376a0(this);
            FUN_4376c0(this);
        }
        if (mode == 2)
        {
            if (!c28)
                FUN_4377c0(this);
            if (FUN_4377f0(this, &c28, 0))
            {
                FUN_431bf0(g_627f8c);
                FUN_437880((Obj_437880 *)this);
            }
        }
    }
    if (timer > 0x4b0)
        FUN_437580(this);
    timer++;
}
KEEP_METHOD(void, Players_4373e0, FUN_4373e0, ())
