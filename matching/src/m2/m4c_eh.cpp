// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Online session reset (Demonware references, built with exception handling).
#include "matching.h"

struct Res_454c60
{
    virtual ~Res_454c60();

    int refs;
};

struct Name_454c60
{
    int FUN_570ac0();
};

struct Blob_454c60
{
    void *data;
    int size;
    int used;
};

struct Info_454c60
{
    Blob_454c60 *FUN_524380();
    Name_454c60 *FUN_56f230();
};

struct InfoRef_454c60
{
    Info_454c60 *p;
};

struct Text_454c60
{
    void FUN_524d00(int s);
    void FUN_524cf0();
    int FUN_48c360();

    int p;
    int f4;
};

struct Stats_454c60
{
    void FUN_433a40(void *mem, void *src, int used);
    Name_454c60 *FUN_4339a0(int i);

    Text_454c60 *p;
    int size;
    int used;
};

struct Svc_454c60
{
    InfoRef_454c60 FUN_5300e0();
};

struct Holder_454c60
{
    int f0;
    int f4;
    Svc_454c60 *svc;
};

struct Addr_454c60
{
    char FUN_4917a0(const int *ip, short port, short id, const int *q);
};

struct Link_454c60
{
    char pad0[8];
    int f8;
    char padc[0x244 - 0xc];
    Addr_454c60 addr;

    void FUN_4f4590();
    unsigned short *FUN_453fe0(int *host);
    void FUN_4f46a0(unsigned short v);
};

struct Peer_7d68e0
{
    void FUN_4f58f0();

    char pad0[0x14];
};

struct Room_63afb0
{
    void FUN_491890();

    char pad0[0x14];
    short w14;
    char b16;
    char pad17[0x530 - 0x17];
};

struct Rank_659930
{
    char FUN_56ee70();
};

#pragma pack(push, 1)
struct Global_988dc8
{
    char pad0[5];
    char b5;
    char b6;
    char host;
    char pad8[0xc];
    int f14;
    char pad18[0x54 - 0x18];
    int f54;
    Link_454c60 *link;
    Link_454c60 *hostLink;
    int f60;
    char b64;
    char pad65[3];
    int rooms[7];
    char b84;
    char b85;
    int f86;
    int f8a;
    char pad8e[2];
    int f90;
    int f94;
    int f98;
    int f9c;
    int fa0;
    int fa4;

    void FUN_454c60(int host);
    Link_454c60 *FUN_453df0();
};
#pragma pack(pop)

extern Peer_7d68e0 g_7d68e0[6];
extern Room_63afb0 g_63afb0[8];
extern int g_7d68a4;
extern int g_850b30;
extern int g_850b34;
extern int g_7d68a8;
extern int g_7d688c;
extern int g_63aa7c;
extern Rank_659930 g_659930_r;
extern int g_63d9c8[];
struct Hud_98a650;
extern Hud_98a650 *g_7d68ac_454c60;
extern Hud_98a650 g_98a650_454c60;
extern Holder_454c60 *g_98a6fc_454c60;
extern int g_7d68a0;
extern int g_7d6894;
extern int g_7d6890;
void *FUN_5231d0(unsigned int size);
void FUN_523200(void *p);

static inline void Drop_454c60(InfoRef_454c60 &r)
{
    Res_454c60 *p = (Res_454c60 *)r.p;
    if (p && --p->refs == 0)
    {
        delete p;
        r.p = 0;
    }
}

// NONMATCHING: register allocation and block order differ (0.63)
void Global_988dc8::FUN_454c60(int host)
{
    f14 = 0;
    f54 = -1;
    link = 0;
    hostLink = 0;
    f60 = 0;
    b64 = 0;
    for (Peer_7d68e0 *p = g_7d68e0; p < g_7d68e0 + 6; p++)
        p->FUN_4f58f0();
    for (int i = 0; i < 7; i++)
    {
        rooms[i] = 0;
        g_63afb0[i].w14 = 0;
        g_63afb0[i].b16 = 0;
        g_63afb0[i].FUN_491890();
    }
    g_7d68a4 = 0;
    g_850b30 = 0;
    g_850b34 = 0;
    g_7d68a8 = 0;
    g_7d688c = 0;
    g_63aa7c = 0;
    g_63afb0[7].w14 = 0;
    g_63afb0[7].b16 = 0;
    g_63afb0[7].FUN_491890();
    b84 = 0;
    b85 = 0;
    f86 = 0;
    f8a = 0;
    if (!(g_659930_r.FUN_56ee70() & 1))
        f90 = g_63d9c8[0];
    else
        f90 = g_63d9c8[f60];
    this->host = (char)host;
    f94 = 3600;
    f98 = 3600;
    f9c = 0;
    fa0 = 2;
    fa4 = -1;
    b5 = 1;
    b6 = 0;
    link = FUN_453df0();
    link->FUN_4f4590();
    if (g_7d68ac_454c60 == &g_98a650_454c60)
    {
        InfoRef_454c60 r = g_98a6fc_454c60->svc->FUN_5300e0();
        Blob_454c60 *blob = r.p->FUN_524380();
        Stats_454c60 st;
        st.size = blob->size;
        st.used = blob->used;
        Text_454c60 *mem = (Text_454c60 *)FUN_5231d0(blob->size * 8);
        st.FUN_433a40(mem, blob->data, blob->used);
        st.p = mem;
        Drop_454c60(r);
        Text_454c60 a;
        a.FUN_524d00(st.FUN_4339a0(0)->FUN_570ac0());
        InfoRef_454c60 r2 = g_98a6fc_454c60->svc->FUN_5300e0();
        Text_454c60 b;
        b.FUN_524d00(r2.p->FUN_56f230()->FUN_570ac0());
        Drop_454c60(r2);
        g_7d68a0 = b.FUN_48c360();
        g_7d6894 = a.FUN_48c360();
        link->addr.FUN_4917a0(&g_7d68a0, (short)0xa1ef, 0, &g_7d6894);
        g_7d6890 = g_7d68a0;
        b.FUN_524cf0();
        a.FUN_524cf0();
        for (int k = 0; k < st.size; k++)
            mem[k].FUN_524cf0();
        FUN_523200(mem);
    }
    else
        link->addr.FUN_4917a0(&g_7d6894, (short)0xa1ef, 0, &g_7d6894);
    if ((char)host)
    {
        hostLink = link;
        link->FUN_4f46a0(*link->FUN_453fe0(&host));
        link->f8 = 2;
    }
}
KEEP_METHOD(void, Global_988dc8, FUN_454c60, (int))
