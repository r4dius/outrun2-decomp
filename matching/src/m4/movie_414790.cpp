// Bink movie texture setup.
#include "matching.h"
#include "d3d9_min.h"

struct Bink_414790
{
    unsigned int Width;
    unsigned int Height;
};

struct Unknown_414790
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};

struct Texture_414790 : Unknown_414790
{
    virtual long __stdcall GetDevice(void **);
    virtual long __stdcall SetPrivateData(const void *, const void *, unsigned long, unsigned long);
    virtual long __stdcall GetPrivateData(const void *, void *, unsigned long *);
    virtual long __stdcall FreePrivateData(const void *);
    virtual unsigned long __stdcall SetPriority(unsigned long);
    virtual unsigned long __stdcall GetPriority();
    virtual void __stdcall PreLoad();
    virtual int __stdcall GetType();
    virtual unsigned long __stdcall SetLOD(unsigned long);
    virtual unsigned long __stdcall GetLOD();
    virtual unsigned long __stdcall GetLevelCount();
    virtual long __stdcall SetAutoGenFilterType(int);
    virtual int __stdcall GetAutoGenFilterType();
    virtual void __stdcall GenerateMipSubLevels();
    virtual long __stdcall GetLevelDesc(unsigned int, void *);
    virtual long __stdcall GetSurfaceLevel(unsigned int, Unknown_414790 **);
};

extern "C" __declspec(dllimport) Bink_414790 *__stdcall BinkOpen(const char *, unsigned int);
extern "C" __declspec(dllimport) void __stdcall BinkClose(Bink_414790 *);
extern "C" __declspec(dllimport) int __stdcall BinkDX9SurfaceType(void *);
extern "C" __declspec(dllimport) void __stdcall BinkSetVolume(Bink_414790 *, unsigned int, int);

struct Obj_414710
{
    int FUN_414710();
};
extern Obj_414710 g_7c23e0_o;

extern Bink_414790 *g_95af18;
extern int g_95af1c;
extern unsigned int g_95af20;
extern unsigned int g_95af24;
extern unsigned int g_95af28;
extern unsigned int g_95af2c;
extern int g_95af30;
extern Unknown_414790 *g_8a8c00;
extern Texture_414790 *g_8a8c04;
extern IDirect3DDevice9 *g_89bd60_d;
extern const char *g_7442dc[];

unsigned int FUN_414730(unsigned int v)
{
    if (v > 0x10)
    {
        if (v > 0x40)
        {
            if (v > 0x80)
            {
                if (v > 0x100)
                    return v > 0x200 ? 0x400 : 0x200;
                return 0x100;
            }
            return 0x80;
        }
        return v > 0x20 ? 0x40 : 0x20;
    }
    if (v > 4)
        return v > 8 ? 0x10 : 8;
    if (v > 2)
        return 4;
    return v;
}

// NONMATCHING: esi/edi swapped for the movie size; EXE keeps the stored width in edi
void FUN_414790(int movie)
{
    if (movie < 2 && movie != -1)
    {
        if (g_95af18)
        {
            BinkClose(g_95af18);
            g_95af18 = 0;
        }
        g_95af18 = BinkOpen(g_7442dc[movie], 0);
        if (!g_95af18)
            return;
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
        unsigned int bw = g_95af18->Width;
        unsigned int bh = g_95af18->Height;
        unsigned int w;
        unsigned int h;
        g_95af28 = bw;
        g_95af2c = bh;
        if (g_95af30)
        {
            w = bw;
            g_95af20 = w;
            h = bh;
        }
        else
        {
            w = FUN_414730(bw);
            g_95af20 = w;
            h = FUN_414730(bh);
        }
        g_95af24 = h;
        if (g_89bd60_d->CreateTexture(w, h, 1, 0, 0x16, 1, (void **)&g_8a8c04, 0))
        {
            g_8a8c04 = 0;
            return;
        }
        if (g_8a8c04->GetSurfaceLevel(0, &g_8a8c00))
        {
            if (g_8a8c04)
            {
                g_8a8c04->Release();
                g_8a8c04 = 0;
            }
            if (g_8a8c00)
                g_8a8c00->Release();
            g_8a8c00 = 0;
            g_8a8c04 = 0;
            return;
        }
        g_95af1c = BinkDX9SurfaceType(g_8a8c00);
        BinkSetVolume(g_95af18, 0, g_7c23e0_o.FUN_414710() * 2000);
        return;
    }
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
}
KEEP_FUNCTION(FUN_414790)
