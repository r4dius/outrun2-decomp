// Sprite batch end states and Ogg Vorbis wave opening.
#include "matching.h"
#include "d3d9_min.h"
#include <stdio.h>

struct Sprite_429f60
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
    virtual long __stdcall GetDevice(void **);
    virtual long __stdcall GetTransform(void *);
    virtual long __stdcall SetTransform(const void *);
    virtual long __stdcall SetWorldViewRH(const void *, const void *);
    virtual long __stdcall SetWorldViewLH(const void *, const void *);
    virtual long __stdcall Begin(DWORD);
    virtual long __stdcall Draw(void *, const void *, const void *, const void *, DWORD);
    virtual long __stdcall Flush();
    virtual long __stdcall End();
};
extern Sprite_429f60 *g_95b218_s;
extern IDirect3DDevice9 *g_89bd60_d;

static inline void SetRenderStateIfChanged_429f60(DWORD state, DWORD value)
{
    DWORD cur;
    g_89bd60_d->GetRenderState(state, &cur);
    if (value != cur)
        g_89bd60_d->SetRenderState(state, value);
}

void FUN_429f60()
{
    if (g_95b218_s)
    {
        SetRenderStateIfChanged_429f60(0x14, 6);
        SetRenderStateIfChanged_429f60(0x13, 5);
        g_95b218_s->End();
    }
    SetRenderStateIfChanged_429f60(0x17, 4);
    SetRenderStateIfChanged_429f60(7, 1);
}
KEEP_FUNCTION(FUN_429f60)

struct WaveFormat_413990
{
    unsigned short wFormatTag;
    unsigned short nChannels;
    unsigned int nSamplesPerSec;
    unsigned int nAvgBytesPerSec;
    unsigned short nBlockAlign;
    unsigned short wBitsPerSample;
    unsigned short cbSize;
};

struct VorbisInfo_413990
{
    int version;
    int channels;
    int rate;
};

struct VorbisFile_413990
{
    char data[0x2d0];
};

extern const char g_62563c[];
int FUN_54b150(FILE *, VorbisFile_413990 *, char *, long);
VorbisInfo_413990 *FUN_54ab70(VorbisFile_413990 *, int);
long FUN_549b60_l(VorbisFile_413990 *, int);

struct Wave_413990
{
    virtual void v0();
    WaveFormat_413990 *format;
    int size;
    FILE *file;
    VorbisFile_413990 vf;

    long FUN_413990(const char *name, void *, int);
};

long Wave_413990::FUN_413990(const char *name, void *, int)
{
    file = fopen(name, g_62563c);
    if (!file)
        return 0x80004005;
    if (FUN_54b150(file, &vf, 0, 0) < 0)
    {
        fclose(file);
        return 0x80004005;
    }
    VorbisInfo_413990 *vi = FUN_54ab70(&vf, -1);
    format->cbSize = 0x12;
    format->wFormatTag = 1;
    format->nChannels = (unsigned short)vi->channels;
    format->wBitsPerSample = 0x10;
    format->nSamplesPerSec = vi->rate;
    format->nBlockAlign = format->nChannels * format->wBitsPerSample / 8;
    format->nAvgBytesPerSec = format->nBlockAlign * format->nSamplesPerSec;
    size = FUN_549b60_l(&vf, -1) * format->nBlockAlign;
    return 0;
}
KEEP_METHOD(long, Wave_413990, FUN_413990, (const char *, void *, int))
