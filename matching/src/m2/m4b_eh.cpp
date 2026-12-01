// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Network lobby room and session handlers (built with exception handling).
#include "matching.h"

struct Inner_48f8e0
{
    int value;
    int a4;
    int a8;

    void FUN_48f8e0();
};

struct Conn_434000
{
    int FUN_48c360();
    void FUN_525f80();
    char FUN_52b0a0(Conn_434000 *, int);
    unsigned int FUN_563b20();
    void FUN_52aa20(int flags);
    Conn_434000 *FUN_5282b0(int a, int b, int c);
};

struct Factory_434000
{
    Conn_434000 *FUN_5265c0();
    void FUN_5269b0(int flags);
};

struct Holder_434000
{
    char pad0[0x8c];
    Factory_434000 *factory;
    char pad90[0x10];
    Conn_434000 *rooms;
    Conn_434000 *fa4;
};
extern Holder_434000 *g_98a6fc_r;

struct Room_434000
{
    int pad0;
    Inner_48f8e0 task;
    char pad10[0x3c8];
    Conn_434000 *c3d8;
    char pad3dc[0x16b0 - 0x3dc];
    int f16b0;
    char pad16b4[0x16cd - 0x16b4];
    char b16cd;
    char b16ce;
    char b16cf;
    int f16d0;
    Conn_434000 *c16d4;
    Conn_434000 *c16d8;
    int f16dc;
    int f16e0;
    char b16e4;

    void FUN_434b10(int flag);
};

struct Res_4349f0
{
    virtual ~Res_4349f0();

    int refs;
};

struct Ref_4349f0
{
    ~Ref_4349f0()
    {
        if (p && --p->refs == 0)
        {
            delete p;
            p = 0;
        }
    }

    Res_4349f0 *p;
};

struct Rooms_4349f0
{
    int FUN_48c360();
    bool FUN_52aa30(Conn_434000 *c);
};

struct Holder_4349f0
{
    char pad0[0xa4];
    Rooms_4349f0 *rooms;
};

struct Peer_4349f0
{
    Ref_4349f0 FUN_55e2e0();
};

extern Holder_4349f0 *g_98a6fc_4349f0;
void __stdcall FUN_434780(Room_434000 *r, int err);

// NONMATCHING: register allocation and block order differ (0.57)
bool __stdcall FUN_4349f0(Room_434000 *r, Conn_434000 **pc)
{
    bool ok = false;
    if (!*pc || (*pc)->FUN_48c360() != 2)
        return ok;
    if (r->b16cf)
    {
        r->b16cf = 0;
        Ref_4349f0 res = ((Peer_4349f0 *)r->c16d8)->FUN_55e2e0();
        r->task.FUN_48f8e0();
    }
    else if (g_98a6fc_4349f0->rooms->FUN_52aa30(*pc))
    {
        ok = true;
        r->task.FUN_48f8e0();
    }
    else
    {
        g_98a6fc_4349f0->rooms->FUN_48c360();
        g_98a6fc_4349f0->rooms->FUN_48c360();
        if (!r->b16ce)
            FUN_434780(r, -1);
    }
    r->f16e0 = 0;
    r->f16dc = 0;
    (*pc)->FUN_525f80();
    *pc = 0;
    return ok;
}
KEEP_FUNCTION(FUN_4349f0)
