// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
#include "d3d9_min.h"
// Texture size lookup through the resource handle tables.

struct SurfaceDesc_42ddf0
{
    int Format;
    int Type;
    DWORD Usage;
    int Pool;
    int MultiSampleType;
    DWORD MultiSampleQuality;
    unsigned int Width;
    unsigned int Height;
};

struct Texture_42ddf0
{
    virtual HRESULT __stdcall QueryInterface(void *, void **) = 0;
    virtual DWORD __stdcall AddRef() = 0;
    virtual DWORD __stdcall Release() = 0;
    virtual HRESULT __stdcall GetDevice(void **) = 0;
    virtual HRESULT __stdcall SetPrivateData(const void *, const void *, DWORD, DWORD) = 0;
    virtual HRESULT __stdcall GetPrivateData(const void *, void *, DWORD *) = 0;
    virtual HRESULT __stdcall FreePrivateData(const void *) = 0;
    virtual DWORD __stdcall SetPriority(DWORD) = 0;
    virtual DWORD __stdcall GetPriority() = 0;
    virtual void __stdcall PreLoad() = 0;
    virtual int __stdcall GetType() = 0;
    virtual DWORD __stdcall SetLOD(DWORD) = 0;
    virtual DWORD __stdcall GetLOD() = 0;
    virtual DWORD __stdcall GetLevelCount() = 0;
    virtual HRESULT __stdcall SetAutoGenFilterType(int) = 0;
    virtual int __stdcall GetAutoGenFilterType() = 0;
    virtual void __stdcall GenerateMipSubLevels() = 0;
    virtual HRESULT __stdcall GetLevelDesc(unsigned int, SurfaceDesc_42ddf0 *) = 0;
};

struct Table_42ddf0
{
    int type;
    int pad4;
    Texture_42ddf0 **items;
    char padc[0x2c - 0xc];
};

extern Table_42ddf0 g_956d88[];

static inline Texture_42ddf0 *Lookup_42ddf0(int id)
{
    int hi = (id >> 16) & 0xffff;
    if (hi < 0 || hi >= 0x4b)
        return 0;
    Table_42ddf0 *t = &g_956d88[hi];
    if (t->type != 2)
        return 0;
    return t->items[id & 0xffff];
}

void FUN_42ddf0(int id, float *size)
{
    SurfaceDesc_42ddf0 desc;
    Lookup_42ddf0(id)->GetLevelDesc(0, &desc);
    size[0] = (float)desc.Width;
    size[1] = (float)desc.Height;
}
