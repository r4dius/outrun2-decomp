// flags: /O2 /Ob1 /GL /Gy
// Game start-up after the window exists.
#include "matching.h"
#include "d3d9_min.h"
#include <string.h>

extern "C" __declspec(dllimport) void *__stdcall CreateThread(void *, unsigned long, DWORD(__stdcall *)(void *), void *, unsigned long, unsigned long *);
extern "C" __declspec(dllimport) int __stdcall SetThreadPriority(void *, int);

extern int g_89bdb0;
extern float g_89bda0;
extern float g_89bda4;
extern float g_89bda8;
extern float g_89bdac;
extern int g_8999b8;
extern int g_89bd5c;
extern int g_8a8ce0;
extern int g_8a8cac;
extern void *g_8a8c88;
extern IDirect3DDevice9 *g_89bd60_d;
extern void *g_89f680;
extern int g_89f684;
extern int g_89f66c;
extern int g_8999c0[0x75];
extern int g_740ca0;
extern void *g_955ad8;

int FUN_40e8f0(void *);
void FUN_404250();
void FUN_49a650();
void FUN_49a650_i(int);
void FUN_409bb0();
void FUN_4231e0(int, int, int);
void FUN_42ed00();
void FUN_403de0();
void FUN_4535f0();
void FUN_453440();
void FUN_45acb0();
void FUN_4493d0(int value);
void FUN_465df0();
void FUN_427db0();
DWORD __stdcall FUN_424090(void *);

int FUN_40e470(void *wnd)
{
    g_89bdb0 = 0;
    if (!FUN_40e8f0(wnd))
        return 0;
    g_89bda0 = 1.0f;
    g_89bda4 = 1.0f;
    g_89bda8 = 1.0f;
    g_89bdac = 1.0f;
    FUN_404250();
    g_8999b8 = 7;
    g_89bd5c = -1;
    return 1;
}

int FUN_417740()
{
    g_8a8ce0 = 0;
    g_8a8cac = 0;
    FUN_49a650();
    if (!FUN_40e470(g_8a8c88))
        return 0;
    FUN_409bb0();
    g_89bd60_d->CreateQuery(9, &g_89f680);
    g_89f684 = 0;
    g_89f66c = 0;
    FUN_4231e0(2, 1, 0x20);
    FUN_42ed00();
    FUN_403de0();
    memset(g_8999c0, 0, sizeof(g_8999c0));
    FUN_4535f0();
    FUN_49a650_i(0);
    FUN_453440();
    FUN_45acb0();
    FUN_4493d0(g_740ca0);
    FUN_465df0();
    FUN_427db0();
    g_955ad8 = CreateThread(0, 0, FUN_424090, 0, 0, 0);
    SetThreadPriority(g_955ad8, 0);
    return 1;
}
KEEP_FUNCTION(FUN_417740)
