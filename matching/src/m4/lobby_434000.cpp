// Network lobby room session requests.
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

void __stdcall FUN_434780(Room_434000 *r, int err)
{
    r->f16d0 = 0;
    if (r->c3d8)
    {
        r->c3d8->FUN_525f80();
        r->c3d8 = 0;
    }
    if (r->c16d4)
    {
        r->c16d4->FUN_525f80();
        r->c16d4 = 0;
    }
    if (r->c16d8)
    {
        r->c16d8->FUN_525f80();
        r->c16d8 = 0;
    }
    if (g_98a6fc_r->fa4)
        g_98a6fc_r->fa4 = 0;
    if ((r->b16cd && r->f16d0 <= 5) || r->b16ce)
    {
        r->task.FUN_48f8e0();
        return;
    }
    r->task.FUN_48f8e0();
    r->task.value = 2;
    if (err != -1)
    {
        r->task.a4 = err;
        return;
    }
    if (r->c16d8)
    {
        r->task.a4 = 0x24;
        return;
    }
    if (!r->c3d8)
    {
        switch (r->f16d0)
        {
        case 1:
            r->task.a4 = 0x1d;
            return;
        case 2:
            r->task.a4 = 0x20;
            return;
        case 3:
        case 4:
            r->task.a4 = 0x22;
            return;
        case 5:
            r->task.a4 = 0x23;
            return;
        }
    }
    r->task.a4 = 0x21;
}

bool __stdcall FUN_4348b0(Room_434000 *r, Conn_434000 **pc, int arg)
{
    if (!*pc || (*pc)->FUN_48c360() != 2)
        return false;
    if (g_98a6fc_r->rooms->FUN_52b0a0(*pc, arg))
        r->task.FUN_48f8e0();
    else
    {
        g_98a6fc_r->rooms->FUN_48c360();
        g_98a6fc_r->rooms->FUN_48c360();
        if (!r->b16cd)
            FUN_434780(r, -1);
    }
    if (*pc)
    {
        (*pc)->FUN_525f80();
        *pc = 0;
    }
    return true;
}

bool __stdcall FUN_434940(Room_434000 *r, Conn_434000 **pc, int arg)
{
    if (!*pc || (*pc)->FUN_48c360() != 2)
        return false;
    if (g_98a6fc_r->rooms->FUN_52b0a0(*pc, arg))
        r->task.FUN_48f8e0();
    else
    {
        int e = g_98a6fc_r->rooms->FUN_48c360();
        g_98a6fc_r->rooms->FUN_48c360();
        switch (e)
        {
        case 0x388:
            FUN_434780(r, 0x1e);
            break;
        case 0x389:
            FUN_434780(r, 0x1f);
            break;
        }
        if (!r->b16cd)
            FUN_434780(r, -1);
    }
    if (*pc)
    {
        (*pc)->FUN_525f80();
        *pc = 0;
    }
    return true;
}

extern char g_8360d4;

void FUN_4346a0(Room_434000 *r)
{
    unsigned int n = g_98a6fc_r->fa4->FUN_563b20();
    if (n > 20)
        n = 20;
    for (unsigned int i = 0; i < n; i++)
        g_98a6fc_r->fa4->FUN_52aa20(0);
    if (r->b16e4)
    {
        r->f16b0 = 0;
        g_8360d4 = 1;
        r->FUN_434b10(1);
    }
    if (r->b16cf && !r->c16d8)
    {
        r->b16ce = 1;
        r->f16dc = 0;
        r->f16e0 = 0;
        if (!g_98a6fc_r->fa4)
        {
            g_98a6fc_r->fa4 = g_98a6fc_r->factory->FUN_5265c0();
            g_98a6fc_r->factory->FUN_5269b0(0);
        }
        r->c16d8 = g_98a6fc_r->fa4->FUN_5282b0(0, 0x14, 1);
    }
}
