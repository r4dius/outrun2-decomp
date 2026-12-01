// Memory block table and keyboard settings.
#include "matching.h"
#include <stdlib.h>
#include <string.h>

struct Block_411a50
{
    void *handle;
    void *memory;
    unsigned int size;
};
extern Block_411a50 g_8a54d0[1000];
extern int g_89f6f8;
extern unsigned int g_89f6fc;
extern unsigned int g_89f700;

void FUN_4021b0(const char *format, ...);
extern const char g_625ca0[];
extern const char g_625c74[];
extern const char g_625c40[];

int FUN_411940(unsigned int size, void **out)
{
    if (!out)
    {
        FUN_4021b0(g_625ca0);
        return 0;
    }
    unsigned int i;
    for (i = 0; i < 1000; i++)
    {
        if (!g_8a54d0[i].memory)
            break;
    }
    if (i >= 1000)
    {
        *out = 0;
        FUN_4021b0(g_625c74);
        return 0;
    }
    Block_411a50 *b = &g_8a54d0[i];
    b->memory = malloc(size);
    b->size = size;
    if (!b->memory)
    {
        FUN_4021b0(g_625c40);
        *out = 0;
        return 0;
    }
    b->handle = b->memory;
    *out = b->memory;
    g_89f6f8++;
    g_89f6fc += size;
    if (g_89f6fc > g_89f700)
        g_89f700 = g_89f6fc;
    return 1;
}
KEEP_FUNCTION(FUN_411940)

// NONMATCHING: EXE loads the size counter after the memset stores
int FUN_411a50(void *handle)
{
    unsigned int i;
    for (i = 0; i < 1000; i++)
    {
        if (g_8a54d0[i].handle == handle)
            break;
    }
    if (i >= 1000)
        return 0;
    Block_411a50 *b = &g_8a54d0[i];
    unsigned int size = b->size;
    free(b->memory);
    b->memory = 0;
    memset(b, 0, sizeof(*b));
    g_89f6f8--;
    g_89f6fc -= size;
    if (g_89f6fc > g_89f700)
        g_89f700 = g_89f6fc;
    return 1;
}
KEEP_FUNCTION(FUN_411a50)

struct Keys_403d10
{
    char pad0[0x3d0];
    int f3d0;
    int f3d4;
    int f3d8;
    int f3dc;
    char pad3e0[8];
    int f3e8;
    int f3ec;
    char pad3f0[8];
    int f3f8;
    int f3fc;
    int f400;

    bool FUN_403d10(int what, int value);
};

bool Keys_403d10::FUN_403d10(int what, int value)
{
    switch (what)
    {
    case 0:
        f3ec = value;
        return true;
    case 1:
        f3e8 = value;
        return true;
    case 2:
        f3d0 = value;
        return true;
    case 3:
        f3d4 = value;
        return true;
    case 4:
        f3f8 = value;
        return true;
    case 5:
        f3fc = value;
        return true;
    case 6:
        f3d8 = value;
        return true;
    case 7:
        f3dc = value;
        return true;
    case 8:
        f400 = value;
        return true;
    }
    return false;
}
KEEP_METHOD(bool, Keys_403d10, FUN_403d10, (int, int))
