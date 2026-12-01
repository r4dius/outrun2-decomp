// flags: /O2 /Ob1 /Gy /arch:SSE /EHsc
// String table singleton (built with exception handling).
#include "matching.h"
#include <new>

struct Elem_523df0
{
    int v;
    void FUN_523df0();
};

struct Array_45aaa0
{
    Elem_523df0 *data;
    int capacity;
    unsigned int count;

    void FUN_45aaa0();
    void FUN_45aae0(int grow);
};

struct Elem_524cf0
{
    int v;
    void FUN_524cf0();
};

struct Array_4943d0
{
    Elem_524cf0 *data;
    int capacity;
    unsigned int count;

    void FUN_4943d0();
    Elem_524cf0 &FUN_494370(const unsigned int i);
};

struct Log_494370
{
    char buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *);
extern bool g_85dea4;
extern const char g_627d88[];
extern const char g_5c1c88[];
extern const char g_627e10[];
extern const char g_6255d5[];
extern const char g_627d5c[];

Elem_524cf0 &Array_4943d0::FUN_494370(const unsigned int i)
{
    do
    {
        if (!(i < count))
        {
            Log_494370 msg;
            FUN_523fb0(msg.FUN_523e40(g_627d88, g_5c1c88, 0x68, g_627e10), g_6255d5, g_627d5c);
        }
    } while (g_85dea4);
    return data[i];
}
Elem_524cf0 &(Array_4943d0::*keep_Array_4943d0_FUN_494370)(const unsigned int) = static_cast<Elem_524cf0 &(Array_4943d0::*)(const unsigned int)>(&Array_4943d0::FUN_494370);

struct Names_494690
{
    Array_45aaa0 a;

    Names_494690()
    {
        a.data = 0;
        a.capacity = 0;
        a.count = 0;
    }
    ~Names_494690()
    {
        a.FUN_45aaa0();
    }
};

struct Ids_494690
{
    Array_4943d0 a;

    Ids_494690()
    {
        a.data = 0;
        a.capacity = 0;
        a.count = 0;
    }
    ~Ids_494690()
    {
        a.FUN_4943d0();
    }
};

struct Table_494730
{
    char b0;
    char b1;
    short w2;
    int f4;
    Names_494690 names;
    short w14;
    short w16;
    Ids_494690 ids;
    float f24;

    __declspec(dllexport) Table_494730();
    __declspec(dllexport) ~Table_494730();
};

Table_494730::~Table_494730()
{
}

struct Str_494730
{
    int v;

    Str_494730(const char *text);
    Str_494730(const Str_494730 &o);
    ~Str_494730();
    static void *operator new(unsigned int, void *p)
    {
        return p;
    }
    static void operator delete(void *, void *);
};

static __forceinline void Push_494730(Array_45aaa0 *a, const char *text)
{
    Str_494730 tmp(text);
    if (a->count == (unsigned int)a->capacity)
        a->FUN_45aae0(1);
    Str_494730 *slot = (Str_494730 *)a->data + a->count;
    new (slot) Str_494730(tmp);
    a->count++;
}

extern const char g_5c1d28[];
extern const char g_5c1d10[];
extern const char g_5c1cf8[];
extern const char g_5c1ce0[];

// NONMATCHING: the EXE stores the EH state of each temporary string after the capacity compare; 3052 stores it right after the constructor call (0.95)
Table_494730::Table_494730() : b0(0), w2(0xc02), f4(0)
{
    Array_45aaa0 *list = &names.a;
    Push_494730(list, g_5c1d28);
    Push_494730(list, g_5c1d10);
    Push_494730(list, g_5c1cf8);
    Push_494730(list, g_5c1ce0);
    w14 = 0xc02;
    f24 = 10.0f;
}

Table_494730 *FUN_494730()
{
    static Table_494730 table;
    return &table;
}

struct Sample_4862c0
{
    int v[6];
};

struct Frame_4862c0
{
    Sample_4862c0 a;
    Sample_4862c0 b;
    Sample_4862c0 c;
    Sample_4862c0 d;
    Sample_4862c0 e;
    Sample_4862c0 f;

    __forceinline Frame_4862c0 &operator=(const Frame_4862c0 &o)
    {
        a = o.a;
        b = o.b;
        c = o.c;
        d = o.d;
        e = o.e;
        f = o.f;
        return *this;
    }
};

struct Ring_4862c0
{
    int pos;
    int f4;
    int count;
    Frame_4862c0 *frames;
    int f10;
};

extern Ring_4862c0 g_64fe1c[];
unsigned int FUN_40ecb0();

void FUN_4862c0(const Frame_4862c0 *src, int id)
{
    static unsigned int phase = FUN_40ecb0() % 3;
    Ring_4862c0 *r = &g_64fe1c[id];
    r->frames[r->pos] = *src;
    if (++r->pos >= r->count)
        r->pos = 0;
}
KEEP_FUNCTION(FUN_4862c0)

struct Rect_498010
{
    int x;
    int y;
    int w;
    int h;
};

struct Text_498010
{
    char pad0[0x480];
    int f480;
    int f484;
    int f488;

    Text_498010();
    ~Text_498010();
    void FUN_48e640();
    void FUN_48ee70(int);
    void FUN_48ef40(int);
    void FUN_48ef50(float, float);
    void FUN_48ef30(int);
    void FUN_48eee0(Rect_498010 r);
    void FUN_48e530(float x, float y);
    void FUN_48f3c0();
};

struct Line_498010
{
    int text;
    int y;
    int f8;
};

struct Info_498010
{
    Line_498010 lines[6];
};

extern int g_67ee50;
extern int g_67ee4c;
extern Info_498010 g_5c1e88[];
int FUN_465eb0(int);
void FUN_48ee80(Text_498010 *t, const char *fmt, ...);

void FUN_498010()
{
    switch (g_67ee50)
    {
    case 2:
    {
        Rect_498010 r = { -640, 0, 1280, 480 };
        Text_498010 t;
        t.FUN_48e640();
        t.FUN_48ee70(3);
        t.FUN_48ef40(9);
        t.FUN_48ef50(1.0f, 1.0f);
        t.FUN_48ef30(-1);
        t.FUN_48eee0(r);
        Line_498010 *l = &g_5c1e88[g_67ee4c].lines[0];
        t.f480 = 0x104;
        t.f484 = 0x1e;
        if (l->text >= 0)
        {
            t.FUN_48e530(320.0f, (float)l->y);
            FUN_48ee80(&t, (const char *)FUN_465eb0(l->text));
            t.FUN_48f3c0();
        }
        l = &g_5c1e88[g_67ee4c].lines[1];
        if (l->text >= 0)
        {
            t.FUN_48e530(320.0f, (float)l->y);
            FUN_48ee80(&t, (const char *)FUN_465eb0(l->text));
            t.FUN_48f3c0();
        }
        break;
    }
    }
}

struct WsaData_494790
{
    char data[0x190];
};

extern "C" __declspec(dllimport) int __stdcall WSAStartup(unsigned short version, WsaData_494790 *data);

struct Ref_494790
{
    int v;

    Ref_494790(int x);
    ~Ref_494790();
};

struct Session_564d90
{
    int FUN_564d90();
};

struct Ref_55e5d0
{
    Session_564d90 *p;

    ~Ref_55e5d0();
    Session_564d90 *operator->()
    {
        return p;
    }
};

struct Lobby_531300
{
    bool FUN_531300(Table_494730 *t);
    int FUN_4f1f00();
    void FUN_5308f0();
    Ref_55e5d0 FUN_5300e0();
};

struct Holder_494790
{
    char pad0[8];
    Lobby_531300 *lobby;
};

struct Net_85b2b0
{
    void FUN_516d10(int);
    int FUN_516dc0();
};

struct Mgr_98a650
{
    void FUN_435b90();
};

struct Pad_494790
{
    void FUN_48fc70(int);
};

struct Menu_494790
{
    int state;
    int f4;
    int f8;
    int fc;

    void FUN_48f8e0();
};

extern Holder_494790 *g_98a6fc;
extern Net_85b2b0 g_85b2b0;
extern Mgr_98a650 g_98a650;
extern Pad_494790 g_659930;
extern int g_65b51c;
extern int g_7d6894;
extern int g_659a54;
extern char g_7d68c7;
extern char g_7d68c8;
extern char g_7d68c9;
extern char g_7d68ca;
extern int g_7d68cc;
extern char g_830c30;
void FUN_491990(int);
Lobby_531300 *FUN_45ac10();

struct Start_494790
{
    int f0;
    Menu_494790 menu;
    int f14;
    char f18;
    bool f19;

    void FUN_494790();
};

void Start_494790::FUN_494790()
{
    Table_494730 *t = FUN_494730();
    if (f14 == 0 || f14 == 9)
        return;
    switch (f14)
    {
    case 1:
    {
        WsaData_494790 wsa;
        WSAStartup(0x202, &wsa);
        FUN_491990(0);
        FUN_491990(1);
        g_85b2b0.FUN_516d10(g_65b51c);
        Ref_494790 r(g_7d6894 = g_85b2b0.FUN_516dc0());
        *(Ref_494790 *)&t->ids.a.FUN_494370(0) = r;
        g_7d68c7 = 0;
        g_7d68c8 = 1;
        g_830c30 = 1;
        f14 = 0;
        menu.FUN_48f8e0();
        return;
    }
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        g_98a650.FUN_435b90();
        g_98a6fc->lobby = FUN_45ac10();
        t->b0 = 1;
        if (!g_98a6fc->lobby->FUN_531300(t))
            goto fail;
        f14 = 7;
        return;
    case 7:
        if (g_98a6fc->lobby->FUN_4f1f00() == 1)
        {
            g_98a6fc->lobby->FUN_5308f0();
            return;
        }
        f14 = 8;
        return;
    case 8:
        f19 = g_98a6fc->lobby->FUN_4f1f00() == 2;
        if (f19)
        {
            g_659a54 = g_98a6fc->lobby->FUN_5300e0().p->FUN_564d90();
            g_7d68c8 = 1;
            g_7d68ca = 1;
            f14 = 0;
            menu.FUN_48f8e0();
            return;
        }
        g_7d68c7 = 0;
        g_7d68c9 = 0;
        g_7d68ca = 0;
        f14 = 0;
        g_7d68cc = 0x23b;
        menu.FUN_48f8e0();
        menu.state = 4;
        return;
    }
    g_830c30 = 0;
    g_7d68c7 = 0;
    g_7d68c8 = 0;
fail:
    g_7d68c9 = 0;
    g_7d68ca = 0;
    f14 = 0;
    menu.FUN_48f8e0();
    g_659930.FUN_48fc70(1);
}
void (Start_494790::*keep_Start_494790_FUN_494790)() = static_cast<void (Start_494790::*)()>(&Start_494790::FUN_494790);
