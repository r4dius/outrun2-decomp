// Game functions of the m3 share (hundred-and-twenty-third batch).
#include "matching.h"

struct Reader_m3ds
{
    void FUN_491860(void *dst, int size);
};

struct Sub_m3ds
{
    void FUN_491800(Reader_m3ds *s);
};

struct Item_m3ds
{
    char a[0x10];
    char a_end;
    char pad11[7];
    char b[0x10];
    char pad28[2];
    char flag;
    char pad2b;
    int f2c;
    char pad30[0x10];
    float f40;
    float f44;
    float f48;
    char c[0x10];
    char c_end;
    char pad5d[3];
    float f60;
    int f64;
    int f68;
    int f6c;
    int f70;
    int f74;
    int f78;
    int f7c;
    char pad80[8];
};

struct Code_m3ds
{
    short v;

    Code_m3ds()
    {
    }

    Code_m3ds(const Code_m3ds &o)
    {
        v = o.v;
    }
};

struct Net_m3ds;
extern Net_m3ds *g_7d68ac;
Net_m3ds **g_7d68ac_addr_ds = &g_7d68ac;

struct Track_4f4950
{
    char pad0[0xc];
    int fc;
    char pad10[8];
    int count;
    char pad1c[4];
    Item_m3ds items[4];
    char pad240[4];
    Sub_m3ds sub;
    char pad245[0xb];
    int f250;

    void FUN_4f46a0(Code_m3ds);
    void FUN_4f4950(Reader_m3ds *s);
};

void FUN_4549f0(Track_4f4950 *);

inline unsigned char get8(Reader_m3ds *s)
{
    unsigned char v;
    s->FUN_491860(&v, 1);
    return v;
}

inline float getf(Reader_m3ds *s)
{
    float v;
    s->FUN_491860(&v, 4);
    return v;
}

inline int get32(Reader_m3ds *s)
{
    int v;
    s->FUN_491860(&v, 4);
    return v;
}

void Track_4f4950::FUN_4f4950(Reader_m3ds *s)
{
    int i;
    {
        Code_m3ds id;
        s->FUN_491860(&id, 2);
        FUN_4f46a0(id);
    }
    count = get8(s);
    sub.FUN_491800(s);
    f250 = get8(s);
    fc = get8(s);
    for (i = 0; i < count; i++)
    {
        s->FUN_491860(items[i].a, 0x10);
        s->FUN_491860(items[i].b, 0x10);
        items[i].a_end = 0;
        items[i].flag = get8(s) != 0;
        items[i].f40 = getf(s);
        items[i].f44 = getf(s);
        items[i].f48 = getf(s);
        items[i].f60 = getf(s);
        items[i].f64 = get32(s);
        s->FUN_491860(items[i].c, 0x10);
        items[i].c_end = 0;
        items[i].f68 = get8(s);
        items[i].f6c = get8(s);
        items[i].f70 = get8(s);
        items[i].f74 = get8(s);
        items[i].f78 = get8(s);
        items[i].f7c = get8(s);
    }
    for (i = 0; i < count; i++)
        items[i].f2c = 0;
    if (g_7d68ac)
        FUN_4549f0(this);
}
KEEP_METHOD(void, Track_4f4950, FUN_4f4950, (Reader_m3ds *))
