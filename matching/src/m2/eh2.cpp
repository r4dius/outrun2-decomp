// flags: /O2 /Ob1 /Gy /arch:SSE /EHsc
// Placement construction helpers and guarded setup (built with exception handling).
#include "matching.h"

#include <new>

struct Ref_523cf0
{
    void *p;

    Ref_523cf0(const Ref_523cf0 &other);
};

struct Ref_524d00
{
    void *p;

    Ref_524d00(const Ref_524d00 &other);
};

struct Alloc_458650
{
    void FUN_458650(Ref_523cf0 *p, const Ref_523cf0 &v);
};

void Alloc_458650::FUN_458650(Ref_523cf0 *p, const Ref_523cf0 &v)
{
    new (p) Ref_523cf0(v);
}

KEEP_METHOD(void, Alloc_458650, FUN_458650, (Ref_523cf0 *, const Ref_523cf0 &))

struct Alloc_4586a0
{
    void FUN_4586a0(Ref_524d00 *p, const Ref_524d00 &v);
};

void Alloc_4586a0::FUN_4586a0(Ref_524d00 *p, const Ref_524d00 &v)
{
    new (p) Ref_524d00(v);
}

KEEP_METHOD(void, Alloc_4586a0, FUN_4586a0, (Ref_524d00 *, const Ref_524d00 &))

struct Copy_458710
{
    void FUN_458710(Ref_523cf0 *dst, const Ref_523cf0 *src, unsigned int n);
};

void Copy_458710::FUN_458710(Ref_523cf0 *dst, const Ref_523cf0 *src, unsigned int n)
{
    for (unsigned int i = 0; i < n; i++)
        new (&dst[i]) Ref_523cf0(src[i]);
}

KEEP_METHOD(void, Copy_458710, FUN_458710, (Ref_523cf0 *, const Ref_523cf0 *, unsigned int))

struct Copy_458790
{
    void FUN_458790(Ref_524d00 *dst, const Ref_524d00 *src, unsigned int n);
};

void Copy_458790::FUN_458790(Ref_524d00 *dst, const Ref_524d00 *src, unsigned int n)
{
    for (unsigned int i = 0; i < n; i++)
        new (&dst[i]) Ref_524d00(src[i]);
}

KEEP_METHOD(void, Copy_458790, FUN_458790, (Ref_524d00 *, const Ref_524d00 *, unsigned int))

void FUN_440d50(int);
int FUN_440d70();

struct Guard_451970
{
    int pad;

    Guard_451970()
    {
        FUN_440d50(0);
    }
    ~Guard_451970()
    {
        FUN_440d70();
    }
};

extern int g_7d3a68;
extern int g_7d3a6c;
extern int g_7d3a70;
extern char g_6255d5[];
void FUN_411940(int, int *, const char *, int, const char *);

void FUN_451970()
{
    Guard_451970 guard;
    g_7d3a68 = 1;
    FUN_411940(0x7d000, &g_7d3a6c, g_6255d5, 0, g_6255d5);
    FUN_411940(0x7d000, &g_7d3a70, g_6255d5, 0, g_6255d5);
}

KEEP_FUNCTION(FUN_451970)
