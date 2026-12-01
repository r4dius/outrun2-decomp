// flags: /O2 /Ob1 /GL /Gy /arch:SSE /GS
// DirectSound start-up.
#include "matching.h"
#include <string.h>

struct Guid_411bd0
{
    unsigned int d1;
    unsigned short d2;
    unsigned short d3;
    unsigned char d4[8];
};

struct WaveFormat_411bd0
{
    unsigned short wFormatTag;
    unsigned short nChannels;
    unsigned int nSamplesPerSec;
    unsigned int nAvgBytesPerSec;
    unsigned short nBlockAlign;
    unsigned short wBitsPerSample;
    unsigned short cbSize;
};

struct BufferDesc_411bd0
{
    unsigned int dwSize;
    unsigned int dwFlags;
    unsigned int dwBufferBytes;
    unsigned int dwReserved;
    WaveFormat_411bd0 *lpwfxFormat;
    Guid_411bd0 guid3DAlgorithm;
};

struct Caps_42ed00
{
    unsigned int dwSize;
    unsigned int dwFlags;
    unsigned int dwMinSecondarySampleRate;
    unsigned int dwMaxSecondarySampleRate;
    unsigned int dwPrimaryBuffers;
    unsigned int dwMaxHwMixingAllBuffers;
    unsigned int rest[18];
};

struct Buffer_411bd0
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
    virtual long __stdcall GetCaps(void *);
    virtual long __stdcall GetCurrentPosition(unsigned int *, unsigned int *);
    virtual long __stdcall GetFormat(WaveFormat_411bd0 *, unsigned int, unsigned int *);
    virtual long __stdcall GetVolume(int *);
    virtual long __stdcall GetPan(int *);
    virtual long __stdcall GetFrequency(unsigned int *);
    virtual long __stdcall GetStatus(unsigned int *);
    virtual long __stdcall Initialize(void *, const BufferDesc_411bd0 *);
    virtual long __stdcall Lock(unsigned int, unsigned int, void **, unsigned int *, void **, unsigned int *, unsigned int);
    virtual long __stdcall Play(unsigned int, unsigned int, unsigned int);
    virtual long __stdcall SetCurrentPosition(unsigned int);
    virtual long __stdcall SetFormat(const WaveFormat_411bd0 *);
};

struct DirectSound_411bd0
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
    virtual long __stdcall CreateSoundBuffer(const BufferDesc_411bd0 *, Buffer_411bd0 **, void *);
    virtual long __stdcall GetCaps(Caps_42ed00 *);
    virtual long __stdcall DuplicateSoundBuffer(void *, void **);
    virtual long __stdcall SetCooperativeLevel(void *, unsigned int);
};

struct Output_411b60
{
    DirectSound_411bd0 *dsound;
    char pad4[0x100];
    int f104;
    int f108;
    int pad10c;
    double tickScale;
};

extern "C" __declspec(dllimport) int __stdcall QueryPerformanceFrequency(__int64 *);
extern "C" long __stdcall DirectSoundCreate8(const Guid_411bd0 *, DirectSound_411bd0 **, void *);

long __stdcall FUN_411b60(Output_411b60 *o, void *wnd, unsigned int level)
{
    __int64 freq;
    long hr;
    if (o->dsound)
    {
        o->dsound->Release();
        o->dsound = 0;
    }
    hr = DirectSoundCreate8(0, &o->dsound, 0);
    if (hr < 0)
        return hr;
    hr = o->dsound->SetCooperativeLevel(wnd, level);
    if (hr < 0)
        return hr;
    o->f104 = 0;
    o->f108 = 0;
    QueryPerformanceFrequency(&freq);
    o->tickScale = 1.0 / (double)freq;
    return 0;
}

long __stdcall FUN_411bd0(Output_411b60 *o, int bits, int channels, unsigned int rate)
{
    Buffer_411bd0 *primary = 0;
    if (!o->dsound)
        return 0x800401f0;
    BufferDesc_411bd0 desc;
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = 1;
    desc.dwBufferBytes = 0;
    desc.lpwfxFormat = 0;
    long hr = o->dsound->CreateSoundBuffer(&desc, &primary, 0);
    if (hr < 0)
        return hr;
    WaveFormat_411bd0 wfx;
    memset(&wfx, 0, 18);
    wfx.wFormatTag = 1;
    wfx.nChannels = channels;
    wfx.nSamplesPerSec = rate;
    wfx.wBitsPerSample = bits;
    wfx.nBlockAlign = wfx.wBitsPerSample / 8 * wfx.nChannels;
    wfx.nAvgBytesPerSec = wfx.nBlockAlign * rate;
    hr = primary->SetFormat(&wfx);
    if (hr < 0)
        return hr;
    if (primary)
        primary->Release();
    return 0;
}

struct Voice_42ed00
{
    int f0;
    int f4;
    int f8;
    int pad[3];
    int f18;
    int f1c;
    int f20;
};

struct Channel_42ed00
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
    int f1c;
    Voice_42ed00 voices[16];
};

struct Bank_42ed00
{
    int f0;
    int f4;
    int state;
    int fc;
    int f10;
};

extern Output_411b60 *g_74358c_o;
extern void *g_8a8c88;
extern char g_95b248;
extern unsigned int g_95b244;
extern Bank_42ed00 g_95a450_s[12];
extern Channel_42ed00 g_957be8[17];
extern int g_957be4;

// NONMATCHING: EXE stores the sound-enabled flag right before the GetCaps call
long FUN_42ed00()
{
    Caps_42ed00 caps;
    if (!g_74358c_o)
        return 0x80004005;
    if (FUN_411b60(g_74358c_o, g_8a8c88, 2) < 0)
        return 0x80004005;
    if (FUN_411bd0(g_74358c_o, 0x10, 2, 0xac44) < 0)
        return 0x80004005;
    g_95b248 = 1;
    caps.dwSize = 0x60;
    g_74358c_o->dsound->GetCaps(&caps);
    g_95b244 = caps.dwMaxHwMixingAllBuffers;
    int i;
    for (i = 0; i < 12; i++)
        g_95a450_s[i].state = 0;
    for (i = 0; i < 17; i++)
    {
        Channel_42ed00 *c = &g_957be8[i];
        for (int k = 0; k < 16; k++)
        {
            c->voices[k].f0 = 0;
            c->voices[k].f4 = 0;
            c->voices[k].f8 = 0x40;
            c->voices[k].f18 = 0;
            c->voices[k].f1c = 0;
            c->voices[k].f20 = -1;
        }
        c->f0 = 0;
        c->f4 = 0;
        c->f8 = 0;
        c->fc = 0;
        c->f10 = 0;
        c->f14 = 0;
        c->f18 = -1;
        c->f1c = 0;
    }
    g_957be4 = 0x41;
    return 0;
}
