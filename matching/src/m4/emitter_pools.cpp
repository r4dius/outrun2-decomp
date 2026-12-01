// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
#include <string.h>
// Particle pool set-up for two of the emitters.

struct Head_41e360
{
    int words[8];
};

struct Spark_41e360
{
    Head_41e360 head;
    char pad20[0x30];
};

struct Glow_41e910
{
    Head_41e360 head;
    char pad20[0x3c];
};

struct Pool_41e360
{
    unsigned int flags;
    int count;
    void *items;
    void (*init)();
    int f10;
    float f14[12];
    float f44;
    float f48;
    int f4c;
    void *texture;
    int f54;
    int f58;
    void *f5c;
    void *idle;
    int idleCount;
    int stride;
    int f6c;
    int f70;
    int f74;
    int f78;
    int f7c;
    float f80;
};

struct Smoke_420020
{
    Head_41e360 head;
    char pad20[0x8];
};

struct SurfaceDesc_41d6b0
{
    int Format;
    int Type;
    unsigned long Usage;
    int Pool;
    int MultiSampleType;
    unsigned long MultiSampleQuality;
    unsigned int Width;
    unsigned int Height;
};

struct Texture_41d6b0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual long __stdcall GetLevelDesc(unsigned int level, SurfaceDesc_41d6b0 *desc);
};

struct Table_41e360
{
    int pad0;
    int pad4;
    unsigned int count;
};

struct Slot_41e360
{
    Table_41e360 *table;
    char pad4[0x20];
    void ***values;
};

static inline void *Texture_41e360(Slot_41e360 *s, unsigned int i)
{
    if (i >= s->table->count)
        return 0;
    return (*s->values)[i];
}

Slot_41e360 *FUN_448810(int i);
void FUN_41e780();
void FUN_41ed00();
extern Head_41e360 g_95af54;
extern Pool_41e360 g_8a8e20;
extern Spark_41e360 g_90eb10[256];
extern Pool_41e360 g_8a8fac;
extern Glow_41e910 g_92e848[256];
extern float g_74ffd0;
extern char g_934448[];
extern int g_9154c8;
extern int g_9154cc;
extern int g_9154d0;
extern int g_9154d4;

void FUN_41e360()
{
    Spark_41e360 *p = g_90eb10;
    int n = 256;
    g_8a8e20.count = n;
    g_8a8e20.items = p;
    g_8a8e20.flags = (g_8a8e20.flags & ~5) | 2;
    do
    {
        p->head = g_95af54;
        p++;
    } while (--n);
    g_8a8e20.idle = 0;
    g_8a8e20.idleCount = 0;
    g_8a8e20.stride = sizeof(Spark_41e360);
    g_8a8e20.init = FUN_41e780;
    g_8a8e20.f44 = 0.075f;
    g_8a8e20.f48 = 0.075f;
    g_8a8e20.f10 = 0x7fff;
    g_8a8e20.f4c = -1;
    g_8a8e20.flags |= 0x80000000;
    g_8a8e20.f70 = 5;
    g_8a8e20.f74 = 6;
    g_8a8e20.texture = Texture_41e360(FUN_448810(0x57), 22);
    g_8a8e20.f54 = 0;
    g_8a8e20.f58 = 0;
}

void FUN_41e910()
{
    Glow_41e910 *p = g_92e848;
    int n = 256;
    g_8a8fac.count = n;
    g_8a8fac.items = p;
    g_8a8fac.flags = (g_8a8fac.flags & ~4) | 3;
    do
    {
        p->head = g_95af54;
        p++;
    } while (--n);
    g_8a8fac.idle = 0;
    g_8a8fac.idleCount = 0;
    g_8a8fac.stride = sizeof(Glow_41e910);
    g_8a8fac.init = FUN_41ed00;
    g_8a8fac.f44 = g_74ffd0;
    g_8a8fac.f48 = g_74ffd0;
    g_8a8fac.f10 = 0x7fff;
    g_8a8fac.flags |= 0x80000000;
    g_8a8fac.texture = Texture_41e360(FUN_448810(0x57), 24);
    g_8a8fac.f54 = 0;
    g_8a8fac.f58 = 0;
    g_9154c8 = 0;
    g_9154cc = 0;
    g_9154d0 = 0;
    g_9154d4 = 0;
    g_8a8fac.f5c = g_934448;
}

void FUN_420110();
void FUN_4207b0();
void FUN_41f7f0();
extern Pool_41e360 g_8a9138;
extern Smoke_420020 g_904b10[1024];
extern void *g_92d818[1024];
extern int g_915210[6];
extern char g_915228[];
extern Pool_41e360 g_8a9240;
extern Smoke_420020 g_9366d8[1024];
extern void *g_954a30[1024];
extern int g_9406d8[6];
extern Pool_41e360 g_8a90b4;
extern Glow_41e910 g_954750[8];
extern float g_75005c;

void FUN_420020()
{
    g_8a9138.count = 1024;
    g_8a9138.items = g_904b10;
    g_8a9138.flags = (g_8a9138.flags & ~1) | 6;
    Smoke_420020 *p = g_904b10;
    int n = 1024;
    do
    {
        p->head = g_95af54;
        p++;
    } while (--n);
    g_8a9138.idle = g_92d818;
    g_8a9138.idleCount = 0;
    memset(g_92d818, 0, sizeof(g_92d818));
    g_915210[0] = 0;
    g_915210[1] = 0;
    g_915210[2] = 0;
    g_915210[3] = 0;
    g_915210[4] = 0;
    g_915210[5] = 0;
    g_8a9138.stride = sizeof(Smoke_420020);
    g_8a9138.init = FUN_420110;
    g_8a9138.f44 = 32.0f;
    g_8a9138.f48 = 32.0f;
    g_8a9138.f10 = 0x7fff;
    g_8a9138.f4c = -1;
    g_8a9138.flags |= 0x80000000;
    g_8a9138.f70 = 5;
    g_8a9138.f74 = 6;
    g_8a9138.f5c = g_915228;
}

void FUN_420470()
{
    g_8a9240.count = 1024;
    g_8a9240.items = g_9366d8;
    g_8a9240.flags = (g_8a9240.flags & ~1) | 6;
    Smoke_420020 *p = g_9366d8;
    int n = 1024;
    do
    {
        p->head = g_95af54;
        p++;
    } while (--n);
    g_8a9240.idle = g_954a30;
    g_8a9240.idleCount = 0;
    memset(g_954a30, 0, sizeof(g_954a30));
    g_9406d8[0] = 0;
    g_9406d8[1] = 0;
    g_9406d8[2] = 0;
    g_9406d8[3] = 0;
    g_9406d8[4] = 0;
    g_9406d8[5] = 0;
    g_8a9240.stride = sizeof(Smoke_420020);
    g_8a9240.init = FUN_4207b0;
    g_8a9240.f44 = 32.0f;
    g_8a9240.f48 = 32.0f;
    g_8a9240.f10 = 0x7fff;
    g_8a9240.f4c = -1;
    g_8a9240.flags |= 0x80000000;
    g_8a9240.f70 = 5;
    g_8a9240.f74 = 2;
    g_8a9240.f5c = g_915228;
}

void FUN_41f4b0()
{
    for (int i = 0; i < 8; i++)
        g_954750[i].head = g_95af54;
    g_8a90b4.flags = (g_8a90b4.flags & ~4) | 3;
    g_8a90b4.count = 8;
    g_8a90b4.items = g_954750;
    g_8a90b4.idle = 0;
    g_8a90b4.idleCount = 0;
    g_8a90b4.stride = sizeof(Glow_41e910);
    g_8a90b4.init = FUN_41f7f0;
    g_8a90b4.f44 = g_75005c;
    g_8a90b4.f48 = g_75005c;
    g_8a90b4.f10 = 0x7fff;
    g_8a90b4.flags |= 0x80000000;
    g_8a90b4.texture = Texture_41e360(FUN_448810(0x57), 29);
    g_8a90b4.f54 = 0;
    g_8a90b4.f58 = 0;
    g_8a90b4.f80 = -0.01f;
    g_8a90b4.f70 = 2;
    g_8a90b4.f74 = 2;
}

void FUN_420350();
extern Pool_41e360 g_8a91bc;
extern Smoke_420020 g_940750[2048];
extern void *g_9154d8[2048];
extern int g_9406f0[23];
extern int g_94074c;

// NONMATCHING: EXE stores the idle count with an immediate and one array zero after the flags
void FUN_420200()
{
    g_8a91bc.count = 2048;
    g_8a91bc.items = g_940750;
    g_8a91bc.flags = (g_8a91bc.flags & ~1) | 6;
    Smoke_420020 *p = g_940750;
    int n = 2048;
    do
    {
        p->head = g_95af54;
        p++;
    } while (--n);
    g_8a91bc.idle = g_9154d8;
    memset(g_9154d8, 0, sizeof(g_9154d8));
    for (int i = 0; i < 23; i++)
        g_9406f0[i] = 0;
    g_8a91bc.stride = sizeof(Smoke_420020);
    g_8a91bc.idleCount = 0;
    g_8a91bc.init = FUN_420350;
    g_8a91bc.f44 = 24.0f;
    g_8a91bc.f48 = 24.0f;
    g_8a91bc.f10 = 0x7fff;
    g_8a91bc.f4c = -1;
    g_8a91bc.flags |= 0x80000000;
    g_8a91bc.f70 = 5;
    g_8a91bc.f74 = 6;
    g_8a91bc.f5c = g_915228;
    g_94074c = 0;
}

void FUN_41dc60();
extern Pool_41e360 g_8a8ea4;
extern Spark_41e360 g_9183d8[500];
extern void *g_904340[500];
extern int g_9366c8[4];
extern int g_8fa32c[4];

void FUN_41d6b0()
{
    SurfaceDesc_41d6b0 desc;
    Texture_41d6b0 *tex = (Texture_41d6b0 *)Texture_41e360(FUN_448810(0x57), 20);
    tex->GetLevelDesc(0, &desc);
    Spark_41e360 *p = g_9183d8;
    int n = 500;
    g_8a8ea4.count = n;
    g_8a8ea4.items = p;
    g_8a8ea4.flags = (g_8a8ea4.flags & ~2) | 5;
    do
    {
        p->head = g_95af54;
        p++;
    } while (--n);
    g_8a8ea4.idle = g_904340;
    memset(g_904340, 0, sizeof(g_904340));
    g_8a8ea4.stride = sizeof(Spark_41e360);
    g_8a8ea4.idleCount = 0;
    g_8a8ea4.init = FUN_41dc60;
    g_8a8ea4.f44 = (float)desc.Width;
    g_8a8ea4.f48 = (float)desc.Height;
    g_8a8ea4.texture = tex;
    g_8a8ea4.f70 = 2;
    g_8a8ea4.f74 = 2;
    g_8a8ea4.f54 = 0;
    g_8a8ea4.f58 = 0;
    g_9366c8[0] = 0;
    g_9366c8[1] = 0;
    g_9366c8[2] = 0;
    g_9366c8[3] = 0;
    g_8a8ea4.f10 = 0x7fff;
    g_8a8ea4.flags |= 0x80000000;
    g_8a8ea4.f5c = g_934448;
    g_8fa32c[0] = -1;
    g_8fa32c[1] = -1;
    g_8fa32c[2] = -1;
    g_8fa32c[3] = -1;
}

void FUN_41d1e0();
extern Pool_41e360 g_8a8f28;
extern Glow_41e910 g_922018[512];
extern int g_95afac;

void FUN_41c420()
{
    g_95afac = 0;
    Glow_41e910 *p = g_922018;
    int n = 512;
    g_8a8f28.count = n;
    g_8a8f28.items = p;
    g_8a8f28.flags = (g_8a8f28.flags & ~4) | 3;
    do
    {
        p->head = g_95af54;
        p++;
    } while (--n);
    g_8a8f28.idle = 0;
    g_8a8f28.idleCount = 0;
    g_8a8f28.stride = sizeof(Glow_41e910);
    g_8a8f28.init = FUN_41d1e0;
    g_8a8f28.f14[0] = 0.0f;
    g_8a8f28.f14[1] = 1.0f;
    g_8a8f28.f14[2] = 0.0f;
    g_8a8f28.f14[6] = 0.01f;
    g_8a8f28.f14[7] = 0.01f;
    g_8a8f28.f14[8] = 0.01f;
    g_8a8f28.f14[3] = 0.0f;
    g_8a8f28.f14[4] = 0.02f;
    g_8a8f28.f14[5] = 0.0f;
    g_8a8f28.f14[9] = 0.01f;
    g_8a8f28.f14[10] = 0.01f;
    g_8a8f28.f14[11] = 0.01f;
    g_8a8f28.f10 = 0x7fff;
    g_8a8f28.flags |= 0x80000000;
    g_8a8f28.texture = Texture_41e360(FUN_448810(0x57), 25);
    g_8a8f28.f54 = 0;
    g_8a8f28.f58 = 0;
    g_8a8f28.f70 = 5;
    g_8a8f28.f74 = 6;
    g_8a8f28.f78 = 1;
}

void FUN_41fb10();
void FUN_41de20();
void FUN_41ee40();
extern Pool_41e360 g_74e8e0;
extern Pool_41e360 g_8a8d18[11];
extern int g_8a8ce4;
extern int g_78026c;

void FUN_41bbf0()
{
    g_8a8d18[0] = g_74e8e0;
    memcpy(&g_8a8d18[1], &g_8a8d18[0], sizeof(Pool_41e360) * 10);
    g_8a8ce4 = 0;
    FUN_41fb10();
    FUN_41c420();
    if (g_78026c != 0x18)
    {
        FUN_41d6b0();
        FUN_41de20();
        FUN_41e360();
        FUN_41e910();
        FUN_41ee40();
        FUN_41f4b0();
        FUN_420020();
        FUN_420200();
    }
    else
    {
        FUN_420470();
    }
}

struct Vec3_4208a0
{
    float x;
    float y;
    float z;

    Vec3_4208a0()
    {
    }
    Vec3_4208a0(float fx, float fy, float fz)
    {
        x = fx;
        y = fy;
        z = fz;
    }
};

struct Particle_418350;
void FUN_418350(Particle_418350 *p);
Particle_418350 *FUN_418420(int index);
void FUN_4209d0();
extern float g_74fe88;
extern unsigned int g_74fed4[4];

void FUN_4208a0(int count, const Vec3_4208a0 *pos, unsigned int color)
{
    Vec3_4208a0 vel(0.0f, 0.01f, 0.0f);
    Vec3_4208a0 spread(0.04f, 0.01f, 0.04f);
    Vec3_4208a0 size(0.01f, 0.01f, 0.01f);
    g_74fed4[0] = color;
    g_74fed4[1] = color;
    g_74fed4[2] = color;
    g_74fed4[3] = color;
    g_8a8f28.f44 = g_74fe88;
    g_8a8f28.f48 = g_74fe88;
    *(Vec3_4208a0 *)&g_8a8f28.f14[3] = vel;
    *(Vec3_4208a0 *)&g_8a8f28.f14[9] = spread;
    g_8a8f28.f10 = 0x7fff;
    *(Vec3_4208a0 *)&g_8a8f28.f14[0] = *pos;
    *(Vec3_4208a0 *)&g_8a8f28.f14[6] = size;
    g_8a8f28.init = FUN_4209d0;
    for (int i = count; i > 0; i--)
        FUN_418350(FUN_418420(4));
}
KEEP_FUNCTION(FUN_4208a0)

struct Car_41bc60
{
    char pad0[0xd18];
    int fd18;
};

struct Item_418540;
struct Pool_418540;
void FUN_418540(Item_418540 *item, Pool_418540 *pool);
void FUN_41bd50();
void FUN_41c190();
unsigned int FUN_440a50(int i);
int FUN_46c550();
void FUN_41d810();
void FUN_41df00();
void FUN_41e440();
void FUN_41e9f0();
void FUN_41ef00();
void FUN_41f5f0();
void FUN_41c570();
void FUN_41c940();
void FUN_41fb50();
void FUN_4160f0();
extern Car_41bc60 *g_799d18;

void FUN_41bc60()
{
    Car_41bc60 *car = g_799d18;
    FUN_41bd50();
    FUN_41c190();
    if (g_78026c != 0x13)
    {
        if (g_78026c == 0x18 || FUN_440a50(8))
            goto done;
        if (FUN_46c550() && car->fd18 > 0)
            goto done;
        FUN_41d810();
    }
    else if (FUN_440a50(8))
    {
        goto done;
    }
    FUN_41df00();
    FUN_41e440();
    FUN_41e9f0();
    FUN_41ef00();
    FUN_41f5f0();
    FUN_41c570();
    FUN_41c940();
    FUN_41fb50();
done:
    FUN_4160f0();
    Pool_41e360 *pool = g_8a8d18;
    for (int i = 11; i; i--, pool++)
    {
        if (pool->flags & 0x80000000)
            FUN_418540((Item_418540 *)pool->items, (Pool_418540 *)pool);
    }
}
