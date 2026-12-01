// Render device shutdown: releases every device object.
#include "matching.h"

struct Unknown_417e30
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};

struct Bink_414790;
extern "C" __declspec(dllimport) void __stdcall BinkClose(Bink_414790 *);

struct ShaderCache_40f4e0;
struct Alloc_440cd0;
struct Entry_42dfb0
{
    char pad[0x2c];
};

void FUN_40bd10();
void FUN_40f650(ShaderCache_40f4e0 *cache);
void FUN_440cd0(Alloc_440cd0 **pp);
void FUN_4489c0();
void FUN_413f50();
int FUN_430200(Entry_42dfb0 *e);
void FUN_429a70();
void FUN_414df0();

extern Unknown_417e30 *g_95afcc;
extern Unknown_417e30 *g_95afc4;
extern Unknown_417e30 *g_95afc8;
extern Unknown_417e30 *g_95b218_u;
extern ShaderCache_40f4e0 g_95c058;
extern Alloc_440cd0 *g_956bec;
extern Entry_42dfb0 g_956d88[0x4b];
extern Bink_414790 *g_95af18;
extern Unknown_417e30 *g_8a8c00;
extern Unknown_417e30 *g_8a8c04;
extern Unknown_417e30 *g_89a548;
extern Unknown_417e30 *g_89f680;
extern Unknown_417e30 *g_95af9c;
extern Unknown_417e30 *g_8a8c84_u;
extern Unknown_417e30 *g_955a40;

void FUN_417e30()
{
    if (g_95afcc)
    {
        g_95afcc->Release();
        g_95afcc = 0;
    }
    if (g_95afc4)
    {
        g_95afc4->Release();
        g_95afc4 = 0;
    }
    if (g_95afc8)
    {
        g_95afc8->Release();
        g_95afc8 = 0;
    }
    FUN_40bd10();
    FUN_40f650(&g_95c058);
    if (g_95b218_u)
    {
        g_95b218_u->Release();
        g_95b218_u = 0;
    }
    FUN_440cd0(&g_956bec);
    FUN_4489c0();
    FUN_413f50();
    for (int i = 0; i < 0x4b; i++)
        FUN_430200(&g_956d88[i]);
    FUN_429a70();
    FUN_414df0();
    if (g_95af18)
    {
        BinkClose(g_95af18);
        g_95af18 = 0;
    }
    if (g_8a8c00)
    {
        g_8a8c00->Release();
        g_8a8c00 = 0;
    }
    if (g_8a8c04)
    {
        g_8a8c04->Release();
        g_8a8c04 = 0;
    }
    if (g_89a548)
    {
        g_89a548->Release();
        g_89a548 = 0;
    }
    if (g_89f680)
    {
        g_89f680->Release();
        g_89f680 = 0;
    }
    if (g_95af9c)
    {
        g_95af9c->Release();
        g_95af9c = 0;
    }
    g_8a8c84_u->Release();
    g_955a40->Release();
}
