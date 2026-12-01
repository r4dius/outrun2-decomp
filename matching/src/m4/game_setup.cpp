// flags: /O2 /Ob1 /GL /Gy /EHsc
#include "matching.h"
#include <new>
// Builds the world and profile objects and loads the startup data file.

struct World_4485e0
{
    void FUN_4485e0();
};

struct Profile_4471a0
{
    Profile_4471a0();
    ~Profile_4471a0();
    static void *operator new(unsigned int size, void *where)
    {
        return where;
    }
    static void operator delete(void *p, void *where);
};

struct Inner_423f10;
struct QueueItem;

void *FUN_4239c0(const char *, const char *);
int FUN_423f10_s(Inner_423f10 **p);
int FUN_423cb0(int a, int b, int c, int d);
int FUN_423bd0(QueueItem *handle);
void FUN_4162d0();

extern int g_7b17f0;
extern char g_7b17f8[];
extern char g_7c23e0[];
extern int g_7b17fc;
extern const char g_59dce4[];
extern const char g_62563c[];

void FUN_448730()
{
    g_7b17f0 = 0;
    ((World_4485e0 *)g_7b17f8)->FUN_4485e0();
    new (g_7c23e0) Profile_4471a0;
    void *file = FUN_4239c0(g_59dce4, g_62563c);
    if (file)
    {
        int size = FUN_423f10_s((Inner_423f10 **)file);
        FUN_423cb0((int)&g_7b17fc, size, 1, (int)file);
        FUN_423bd0((QueueItem *)file);
    }
    FUN_4162d0();
}
