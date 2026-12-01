// Static vertex and index pools used by the immediate draw paths.
#include "matching.h"
#include <string.h>

struct Pool_405160
{
    int used;
    int size;
    int usedIndices;
    int sizeIndices;
    void *vertices;
    void *indices;
    void *extra;

    void Setup(int count, void *v, void *i, void *e)
    {
        used = 0;
        usedIndices = 0;
        size = count;
        sizeIndices = count;
        vertices = v;
        indices = i;
        extra = e;
    }
};

extern Pool_405160 g_864ef8;
extern Pool_405160 g_8612d8;
extern char g_860ed8[0x400];
extern char g_8612f8[0x3c00];
extern char g_893d30[0x4000];
extern char g_897d60[0x1800];
extern char g_87d520[0x16800];
extern char g_865520[0x18000];
extern char g_8995a0[0x400];
extern char g_864f18[0x600];
extern int g_864f14;
extern int g_8999b4;
extern int g_8999b0;

// NONMATCHING: EXE reloads the pool sizes as immediates and takes a fresh zero register
void FUN_405160()
{
    memset(&g_864ef8, 0, sizeof(g_864ef8));
    memset(g_860ed8, 0, sizeof(g_860ed8));
    memset(g_8612f8, 0, sizeof(g_8612f8));
    memset(g_893d30, 0, sizeof(g_893d30));
    memset(&g_8612d8, 0, sizeof(g_8612d8));
    memset(g_897d60, 0, sizeof(g_897d60));
    memset(g_87d520, 0, sizeof(g_87d520));
    memset(g_865520, 0, sizeof(g_865520));
    memset(g_8995a0, 0, sizeof(g_8995a0));
    memset(g_864f18, 0, sizeof(g_864f18));
    g_864ef8.Setup(0x100, g_860ed8, g_8612f8, g_893d30);
    g_8612d8.Setup(0x600, g_897d60, g_87d520, g_865520);
    g_864f14 = 0;
    g_8999b4 = 0;
    g_8999b0 = 1;
}
