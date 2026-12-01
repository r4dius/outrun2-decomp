// flags: /O2 /Ob1 /GL /Gy /arch:SSE /GS
// Lobby session list compaction.
#include "matching.h"

struct Addr_5240c0
{
    Addr_5240c0();

    int a;
    int b;
};

struct Addr_524120
{
    Addr_524120();

    int a;
    int b;
    int c;
    int d;
};

struct Session_7dbdb8
{
    int f0;
    int f4;
    Addr_5240c0 host;
    Addr_524120 addr;
    int f20;
    char pad24[0x5c];
    __int64 f80;
    char active;
    char pad89[7];
};

extern Session_7dbdb8 g_7dbdb8_sessions[];
extern int g_659930;

// NONMATCHING: ours keeps the destination counter in edx across the copies; register choice
void FUN_433690()
{
    int n = 0;
    int i;
    Session_7dbdb8 *dst;
    for (i = 0, dst = g_7dbdb8_sessions; i < g_659930; i++)
    {
        if (g_7dbdb8_sessions[i].active)
        {
            Session_7dbdb8 tmp;
            tmp = g_7dbdb8_sessions[i];
            *dst = tmp;
            n++;
            dst++;
        }
    }
    g_659930 = n;
}
