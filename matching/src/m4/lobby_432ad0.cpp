// Network lobby join state.
#include "matching.h"
#include <stdio.h>

struct Inner_48f8e0
{
    int value;
    int a4;
    int a8;

    void FUN_48f8e0();
};

struct Conn_432ad0
{
    int FUN_48c360();
    void FUN_525f80();
};

struct Obj_48f4e0
{
    int FUN_48f4e0();
    char FUN_526340(Conn_432ad0 *conn, int flag);
    Conn_432ad0 *FUN_526040(int flag, void *target);
};

struct Matcher_526670
{
    int FUN_526d10();
    Obj_48f4e0 *FUN_526670();
};

struct Sub_535ef0
{
    void *FUN_535ef0();
};

struct Holder_432ad0
{
    int f0;
    Obj_48f4e0 *session;
    int f8;
    Sub_535ef0 sub;
    char pad10[0x7c];
    Matcher_526670 *matcher;
};
extern Holder_432ad0 *g_98a6fc_l;
extern int g_98ab04;

struct Target_432c80
{
    char data[0x90];
};
extern Target_432c80 g_7dbdc0[];
extern const char g_627d4c[];

int FUN_43fa00();

struct Lobby_432ad0
{
    virtual void v0();
    Inner_48f8e0 task;
    int f10;
    Conn_432ad0 *conn;
    int index;
    int timer;

    void FUN_432ad0();
};

void FUN_432bf0(Lobby_432ad0 *l)
{
    if (g_98ab04 == 0 || g_98ab04 == 1)
    {
        g_98a6fc_l->session = g_98a6fc_l->matcher->FUN_526670();
        void *t = g_98a6fc_l->sub.FUN_535ef0();
        l->conn = g_98a6fc_l->session->FUN_526040(0, t);
        if (!l->conn)
        {
            l->task.FUN_48f8e0();
            return;
        }
        l->task.FUN_48f8e0();
        l->task.value = 1;
    }
}

void FUN_432c80(Lobby_432ad0 *l)
{
    if (g_98ab04 == 0 || g_98ab04 == 1)
    {
        g_98a6fc_l->session = g_98a6fc_l->matcher->FUN_526670();
        l->conn = g_98a6fc_l->session->FUN_526040(0, &g_7dbdc0[l->index]);
        if (!l->conn)
        {
            l->task.FUN_48f8e0();
            return;
        }
        l->task.FUN_48f8e0();
        l->task.value = 1;
    }
}

static inline void Fail_432ad0(Inner_48f8e0 *t)
{
    t->FUN_48f8e0();
    t->value = 2;
}

void Lobby_432ad0::FUN_432ad0()
{
    char buf[4];
    if (!conn && task.value != 1)
        return;
    if (task.value != 1)
        return;
    if (g_98a6fc_l->matcher->FUN_526d10() == 2)
    {
        if (!conn)
        {
            if (index < 0)
                FUN_432bf0(this);
            else
                FUN_432c80(this);
        }
        if (conn && conn->FUN_48c360() == 2)
        {
            if (g_98a6fc_l->session->FUN_526340(conn, 0))
                task.FUN_48f8e0();
            else
            {
                _snprintf(buf, 4, g_627d4c, g_98a6fc_l->session->FUN_48f4e0());
                task.FUN_48f8e0();
                task.value = 2;
                task.a4 = 0xc;
            }
            if (conn)
            {
                conn->FUN_525f80();
                conn = 0;
            }
            timer = 0;
        }
    }
    timer += FUN_43fa00();
    if (timer > 0x4b0)
    {
        Fail_432ad0(&task);
        task.a4 = 0xc;
        if (conn)
        {
            conn->FUN_525f80();
            conn = 0;
        }
        timer = 0;
    }
}
KEEP_METHOD(void, Lobby_432ad0, FUN_432ad0, ())
