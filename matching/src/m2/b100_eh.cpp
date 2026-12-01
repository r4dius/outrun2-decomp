// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Online lobby login update (Demonware strings and references, built with exception handling).
#include "matching.h"
#include <string.h>

struct Addr_438de0
{
    Addr_438de0();

    int f0;
    int f4;
    int f8;
    const char *host;
};

struct BdString_438de0
{
    BdString_438de0(const char *s);
    BdString_438de0(const BdString_438de0 &s, int port);
    BdString_438de0(const BdString_438de0 &s);
    ~BdString_438de0();

    char *p;
    int len;
};

struct Conn_438de0
{
    Conn_438de0(BdString_438de0 addr, int title);
    virtual ~Conn_438de0();
    static void *operator new(unsigned int size);
    static void operator delete(void *p);

    int FUN_52d8f0();
    int FUN_52c360();
};

struct Res_438de0
{
    Res_438de0() : refs(0), f8(0), fc(0) {}
    virtual ~Res_438de0();
    static void *operator new(unsigned int size);
    static void operator delete(void *p);

    int refs;
    int f8;
    int fc;
    char pad10[0xa8 - 0x10];
};

struct Ref_438de0
{
    Ref_438de0(const Ref_438de0 &o) : p(o.p)
    {
        if (p)
            p->refs++;
    }
    void FUN_526a50(Res_438de0 *r);

    Res_438de0 *p;
};

struct Client_438de0
{
    void FUN_52d500(char *name, char *pass, int flags);
    void FUN_52d6e0(char *name, char *pass);
    void FUN_52d7c0(char *name, char *pass, Ref_438de0 res);
    void FUN_52d5f0(char *name, char *pass, char *newpass);
};

struct Online_98a6fc
{
    char pad0[0x94];
    Conn_438de0 *conn;
};

struct Inner_48f8e0
{
    void FUN_48f8e0();
};

struct Src_439270;
void FUN_439270(const Src_439270 *s);

struct Pad_438de0
{
    char FUN_4164f0();
};

extern Pad_438de0 g_659930_s438de0;
extern Online_98a6fc *g_98a6fc;
extern const char g_628038[];
extern char g_7c205c[8][16];
extern int g_98ab18;
void FUN_5349b0(const char *name, Addr_438de0 *out, int count);

struct Login_438de0
{
    void *vt;
    Inner_48f8e0 inner;
    int next;
    char pad0c[8];
    char name[0x11];
    char pass[0x11];
    char newpass[0x12];
    Ref_438de0 res;
    int timer;
    int op;
    char busy;

    void FUN_438de0();
    void FUN_439120(int code);
};

// NONMATCHING: the EXE takes the record in eax and reloads the name count after each inlined strcpy (0.47)
void FUN_4392b0(Login_438de0 *o)
{
    int found = -1;
    int i;
    for (i = 0; i < g_98ab18; i++)
    {
        if (!strcmp(o->name, g_7c205c[i]))
        {
            found = i;
            break;
        }
    }
    for (i = found; i < g_98ab18 - 1; i++)
        strcpy(g_7c205c[i], g_7c205c[i + 1]);
    for (i = g_98ab18 - 1; i < 8; i++)
        g_7c205c[i][0] = 0;
}

// NONMATCHING: the EXE passes this in esi (code on the stack); 3052 uses ecx and a zero register (0.46)
void Login_438de0::FUN_439120(int code)
{
    if (res.p)
    {
        Res_438de0 *r = res.p;
        if (r && --r->refs == 0 && res.p)
            delete res.p;
        res.p = 0;
    }
    if (g_98a6fc->conn)
    {
        delete g_98a6fc->conn;
        g_98a6fc->conn = 0;
    }
    inner.FUN_48f8e0();
    *(int *)&inner = 2;
    if (!g_659930_s438de0.FUN_4164f0())
    {
        next = 0x3e;
        op = 0;
        return;
    }
    switch (op)
    {
    case 1:
        if (code == 0x2c3)
            next = 0x2b;
        else if (code == 0x2c5)
            next = 0x2c;
        else
            next = 0x27;
        break;
    case 2:
        if (code == 0x2c0)
        {
            FUN_4392b0(this);
            inner.FUN_48f8e0();
        }
        else
            next = 0x28;
        break;
    case 4:
        next = 0x29;
        break;
    case 3:
        next = 0x2a;
        break;
    }
    op = 0;
}

// NONMATCHING: register allocation and the inlined reference release differ (0.73)
void Login_438de0::FUN_438de0()
{
    if (*(int *)&inner != 1)
        return;
    if (!g_98a6fc)
    {
        FUN_439120(0x2bc);
        return;
    }
    if (!g_98a6fc->conn)
    {
        Addr_438de0 a;
        FUN_5349b0(g_628038, &a, 1);
        BdString_438de0 s(a.host);
        BdString_438de0 t(s, 0xc02);
        g_98a6fc->conn = new Conn_438de0(t, 0x119);
    }
    if (!g_98a6fc->conn->FUN_52d8f0())
    {
        if (busy)
        {
            busy = 0;
            int st = g_98a6fc->conn->FUN_52c360();
            if (st != 0x2bc)
            {
                FUN_439120(st);
                return;
            }
            if (res.p)
            {
                if (res.p && --res.p->refs == 0 && res.p)
                    delete res.p;
                res.p = 0;
            }
            if (g_98a6fc->conn)
            {
                delete g_98a6fc->conn;
                g_98a6fc->conn = 0;
            }
            inner.FUN_48f8e0();
            if (op == 1)
            {
                op = 0;
                FUN_439270((const Src_439270 *)this);
            }
            else if (op == 2)
            {
                op = 0;
                FUN_4392b0(this);
            }
        }
        Client_438de0 *c = (Client_438de0 *)g_98a6fc->conn;
        if (op == 1)
            c->FUN_52d500(name, pass, 0);
        else if (op == 2)
            c->FUN_52d6e0(name, pass);
        else if (op == 3)
        {
            res.FUN_526a50(new Res_438de0);
            ((Client_438de0 *)g_98a6fc->conn)->FUN_52d7c0(name, pass, res);
        }
        else if (op == 4)
        {
            c->FUN_52d5f0(name, pass, newpass);
            strcpy(pass, newpass);
        }
        else
            goto timeout;
        busy = 1;
    }
timeout:
    if (timer > 0x4b0)
        FUN_439120(0x2bc);
    timer++;
}
KEEP_METHOD(void, Login_438de0, FUN_438de0, ())
