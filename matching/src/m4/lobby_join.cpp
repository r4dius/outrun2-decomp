// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Network lobby join requests.
#include "matching.h"
#include <string.h>

struct Inner_48f8e0
{
    int value;
    int a4;
    int a8;

    void FUN_48f8e0();
};

struct Key_438550
{
    int value;

    Key_438550(int v);
    ~Key_438550();
};

struct Addr_438550
{
    int f0;
    int f4;

    Addr_438550(const Key_438550 &key, int port);
    Addr_438550(const Addr_438550 &o);
    ~Addr_438550();
};

struct Reg_438550
{
    int value;

    Reg_438550();
};
int FUN_5349b0(const char *name, Reg_438550 *out, int flags);
extern const char g_628038[];
extern const char g_628018[];

struct Ref_438990
{
    Ref_438990() : refs(0)
    {
    }
    virtual ~Ref_438990();
    int refs;
};

struct RefPtr_438650
{
    Ref_438990 *p;

    RefPtr_438650(Ref_438990 *r) : p(r)
    {
        if (p)
            p->refs++;
    }
    ~RefPtr_438650()
    {
        if (p && --p->refs == 0)
            delete p;
    }
};

struct Tmp_438140
{
    int f0;

    Tmp_438140();
    ~Tmp_438140();
};

struct Conn_438990
{
    int FUN_48c360();
    void FUN_525f80();
    char FUN_52e380(Conn_438990 *, int);
    Conn_438990 *FUN_52e2d0(int, Tmp_438140 *);
};

struct Factory_438140
{
    int FUN_526d10();
    Conn_438990 *FUN_5264f0();
    bool FUN_526a80(Addr_438550 addr, RefPtr_438650 ref, const char *a, const char *b, int c);
};

struct Game_4f1f00
{
    int FUN_4f1f00();
};

struct Svc_438550
{
    Svc_438550(int type, Addr_438550 addr);
    static void *operator new(unsigned int size);
    static void operator delete(void *p);

    char pad0[0x5c];
};

struct Svc_438bc0;
Svc_438bc0 *FUN_438bc0();
struct Target_438860;
void FUN_438860(Target_438860 *t);
__int64 FUN_52dcf0(const char *name);

struct Scene_434b10
{
    void FUN_434b10(char keep);
};
extern Scene_434b10 g_988f40_s;
extern char g_98a5f5;
extern char g_98a654;
extern char g_7d68bc;
extern char g_7c205c[][16];
extern char g_7c20dc[][8];
extern const char g_66912c[];
extern const char g_65f480[];

struct Info_438650 : Ref_438990
{
    int f8;
    int fc;
    char pad10[0x98];

    Info_438650()
    {
        f8 = 0;
        fc = 0;
    }
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

struct Deletable_438990
{
    virtual ~Deletable_438990();
    int FUN_52d8f0();
    int FUN_52c360();
    bool FUN_52d7c0(const char *name, const char *password, RefPtr_438650 ref);
};

struct Holder_438990
{
    int f0;
    int f4;
    Game_4f1f00 *f8;
    char padc[0x80];
    Factory_438140 *f8c;
    Conn_438990 *f90;
    Deletable_438990 *f94;
};
extern Holder_438990 *g_98a6fc_j;

struct Rank_4164f0
{
    char FUN_4164f0();
    int FUN_56ee70();
};
extern Rank_4164f0 g_659930_r;
extern int g_836130;
extern int g_836134;
extern char g_7d68bd;

struct Join_438990
{
    int pad0;
    Inner_48f8e0 task;
    char pad10[8];
    int known;
    int f1c;
    __int64 id;
    char b28;
    char b29;
    char pad2a[2];
    Ref_438990 *ref;
    Conn_438990 *conn;
    char name[0x11];
    char password[0x13];
    int room;
    int f5c;
    int f60;
    char pad64[6];
    char same;

    void FUN_438af0(const char *n, const char *p);
    void FUN_438140();
    void FUN_438a80(int r);
};

static __forceinline void Release_438990(Ref_438990 *&r)
{
    Ref_438990 *p = r;
    if (p && --p->refs == 0)
        delete r;
    r = 0;
}

void __stdcall FUN_438990(Join_438990 *j, int code)
{
    if (j->conn)
    {
        j->conn->FUN_525f80();
        j->conn = 0;
    }
    j->b28 = 0;
    j->f60 = 0;
    j->f1c = 0;
    if (j->ref)
        Release_438990(j->ref);
    if (g_98a6fc_j)
    {
        if (g_98a6fc_j->f94)
        {
            delete g_98a6fc_j->f94;
            g_98a6fc_j->f94 = 0;
        }
        if (g_98a6fc_j->f90)
            g_98a6fc_j->f90 = 0;
    }
    if (!g_659930_r.FUN_4164f0())
    {
        j->task.FUN_48f8e0();
        j->task.value = 3;
        return;
    }
    j->task.FUN_48f8e0();
    j->task.value = 2;
    if (code != 0x2cc)
    {
        if (g_836130 == 2 && g_836134 == 3)
            j->task.a4 = 3;
        else
            j->task.a4 = 0x26;
    }
    else
        j->task.a4 = 0x2d;
}

bool __stdcall FUN_4388a0(Conn_438990 *c, int arg)
{
    if (!c || c->FUN_48c360() != 2)
        return false;
    if (!g_98a6fc_j->f90->FUN_52e380(c, arg))
    {
        g_98a6fc_j->f90->FUN_48c360();
        g_98a6fc_j->f90->FUN_48c360();
    }
    c->FUN_525f80();
    return true;
}

void Join_438990::FUN_438af0(const char *n, const char *p)
{
    g_7d68bd = 1;
    room = -1;
    same = strcmp(name, n) == 0;
    strcpy(name, n);
    strcpy(password, p);
    b28 = 0;
    b29 = 0;
    if (g_98a6fc_j && g_98a6fc_j->f8)
    {
        f5c = 0;
        f60 = 0;
        f1c = 1;
        task.FUN_48f8e0();
        task.value = 1;
        return;
    }
    FUN_438990(this, 0x2bc);
}

void Join_438990::FUN_438a80(int r)
{
    same = room == r;
    room = r;
    b28 = 0;
    b29 = 0;
    g_7d68bd = 1;
    if (g_98a6fc_j && g_98a6fc_j->f8)
    {
        f5c = 0;
        f60 = 0;
        f1c = 1;
        task.FUN_48f8e0();
        task.value = 1;
        return;
    }
    FUN_438990(this, 0x2bc);
}

KEEP_METHOD(void, Join_438990, FUN_438af0, (const char *, const char *))
KEEP_METHOD(void, Join_438990, FUN_438a80, (int))

bool FUN_438550(bool *ok)
{
    Reg_438550 reg;
    if (FUN_5349b0(g_628038, &reg, 1) == 1)
    {
        Key_438550 key(reg.value);
        Addr_438550 addr(key, 0xc02);
        g_98a6fc_j->f94 = (Deletable_438990 *)new Svc_438550(0x119, addr);
        *ok = true;
        return true;
    }
    *ok = false;
    return true;
}

// NONMATCHING: the two argument temporaries' address slots are swapped
bool __stdcall FUN_438760(Join_438990 *j, bool *ok)
{
    Reg_438550 reg;
    if (FUN_5349b0(g_628018, &reg, 1) != 1)
    {
        *ok = false;
        return true;
    }
    Key_438550 key(reg.value);
    Addr_438550 addr(key, 0xc02);
    *ok = g_98a6fc_j->f8c->FUN_526a80(addr, j->ref, g_66912c, g_65f480, 0x9cac);
    return true;
}

static inline void Assign_438650(Ref_438990 *&r, Ref_438990 *o)
{
    Ref_438990 *p = r;
    if (p && --p->refs == 0)
        delete r;
    r = o;
    if (o)
        o->refs++;
}

bool FUN_438650(Join_438990 *j)
{
    if (g_98a6fc_j->f8->FUN_4f1f00() != 2)
        return false;
    g_98a6fc_j->f8c = (Factory_438140 *)FUN_438bc0();
    Assign_438650(j->ref, new Info_438650);
    if (j->room == -1)
        return g_98a6fc_j->f94->FUN_52d7c0(j->name, j->password, j->ref);
    strcpy(j->name, g_7c205c[j->room]);
    return g_98a6fc_j->f94->FUN_52d7c0(g_7c205c[j->room], g_7c20dc[j->room], j->ref);
}

void Join_438990::FUN_438140()
{
    if (task.value == 1)
    {
        if (f1c != 0 && f1c != 8 && !g_659930_r.FUN_4164f0())
        {
            task.FUN_48f8e0();
            task.value = 3;
            return;
        }
        bool ok;
        switch (f1c)
        {
        case 1:
            if (++f60 > 3)
            {
                f1c = 2;
                f60 = 0;
            }
            break;
        case 2:
            if (g_98a6fc_j->f8->FUN_4f1f00() != 2)
            {
                FUN_438990(this, 0x2bc);
                break;
            }
            f1c = 3;
        case 3:
            if (!FUN_438550(&ok))
                break;
            if (!ok)
            {
                FUN_438990(this, 0x2bc);
                break;
            }
            f1c = 4;
        case 4:
            if (!FUN_438650(this))
                FUN_438990(this, 0x2bc);
            f1c = 5;
            break;
        case 5:
            if (g_98a6fc_j->f94->FUN_52d8f0() == 0)
            {
                int code = g_98a6fc_j->f94->FUN_52c360();
                if (code != 0x2bc)
                {
                    FUN_438990(this, code);
                    break;
                }
                f1c = (b28 != 0) + 6;
                break;
            }
            goto timeout;
        case 6:
            if (!FUN_438760(this, &ok))
                break;
            if (!ok)
            {
                FUN_438990(this, 0x2bc);
                break;
            }
            FUN_438860((Target_438860 *)this);
            f1c = 7;
        case 7:
            if (g_98a6fc_j->f8c->FUN_526d10() == 2)
            {
                if (!g_98a6fc_j->f90)
                    g_98a6fc_j->f90 = g_98a6fc_j->f8c->FUN_5264f0();
                if (!same)
                {
                    if (!conn)
                    {
                        Tmp_438140 t;
                        conn = g_98a6fc_j->f90->FUN_52e2d0(0, &t);
                    }
                    if (!FUN_4388a0(conn, 0))
                        goto timeout;
                }
                if (ref)
                    Release_438990(ref);
                if (g_98a6fc_j->f94)
                {
                    delete g_98a6fc_j->f94;
                    g_98a6fc_j->f94 = 0;
                }
                id = FUN_52dcf0(name);
                b28 = 1;
                if (g_98a6fc_j->f90)
                {
                    g_7d68bc = 1;
                    g_98a6fc_j->f90 = 0;
                }
                else
                    g_7d68bc = 1;
                f1c = 8;
                task.FUN_48f8e0();
                g_98a5f5 = 0;
                g_988f40_s.FUN_434b10(1);
                int found = -1;
                for (int i = 0; i < known; i++)
                {
                    if (strcmp(name, g_7c205c[i]) == 0)
                    {
                        found = i;
                        break;
                    }
                }
                if (found == -1)
                {
                    strcpy(g_7c205c[known], name);
                    strcpy(g_7c20dc[known], password);
                }
            }
        timeout:
            if (f5c > 0x4b0)
                FUN_438990(this, 0x2bc);
            break;
        }
        f5c++;
    }
    if (f1c == 8 && ++f5c > 0x3c)
    {
        if (!g_98a654 && g_659930_r.FUN_56ee70() == 2)
            task.FUN_48f8e0();
        f5c = 0;
    }
}
KEEP_METHOD(void, Join_438990, FUN_438140, ())
