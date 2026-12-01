// flags: /O2 /Ob1 /GL /Gy /arch:SSE /GS /EHsc
// Sound buffer creation from wave or compressed stream data.
#include "matching.h"
#include "win32_min.h"
#include <string.h>


struct WaveFormat_42f4c0
{
    unsigned short wFormatTag;
    unsigned short nChannels;
    unsigned long nSamplesPerSec;
    unsigned long nAvgBytesPerSec;
    unsigned short nBlockAlign;
    unsigned short wBitsPerSample;
    unsigned short cbSize;
};

struct Guid_42f4c0
{
    unsigned long Data1;
    unsigned short Data2;
    unsigned short Data3;
    unsigned char Data4[8];
};

struct BufferDesc_411f60
{
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwBufferBytes;
    DWORD dwReserved;
    WaveFormat_42f4c0 *lpwfxFormat;
    Guid_42f4c0 guid3DAlgorithm;
};

struct DirectSound_411f60
{
    virtual HRESULT __stdcall QueryInterface(void *, void **);
    virtual DWORD __stdcall AddRef();
    virtual DWORD __stdcall Release();
    virtual HRESULT __stdcall CreateSoundBuffer(const BufferDesc_411f60 *, IDirectSoundBuffer **, void *);
    virtual HRESULT __stdcall GetCaps(void *);
    virtual HRESULT __stdcall DuplicateSoundBuffer(IDirectSoundBuffer *, IDirectSoundBuffer **);
};

struct Manager_411f60
{
    DirectSound_411f60 *ds;
};

struct Source_411f60
{
    virtual void v0();
    virtual HRESULT Open(char *name, WaveFormat_42f4c0 *wfx, DWORD flags);
    virtual HRESULT OpenFromMemory(unsigned char *data, DWORD size, WaveFormat_42f4c0 *wfx, DWORD flags);

    WaveFormat_42f4c0 *m_pwfx;
};

struct WaveFile_413120
{
    WaveFile_413120();
    char pad[0x98];
};

struct Stream_4138b0
{
    Stream_4138b0();
    ~Stream_4138b0();
    char pad[0x2e0];
};

struct Deletable_412450;

struct C_625d3c
{
    C_625d3c(IDirectSoundBuffer *buffer, unsigned long bufferSize, Deletable_412450 *waveFile, unsigned long flags, unsigned long notifySize);
    char pad[0x38];
};

HRESULT __fastcall FUN_411f60(Manager_411f60 *mgr, DWORD notifyCount, C_625d3c **out, char *name, int type, DWORD flags,
                              Guid_42f4c0 guid, DWORD notifySize)
{
    HRESULT hr;
    IDirectSoundBuffer *buffer;
    Source_411f60 *wave;
    if (!mgr->ds)
        return 0x800401f0;
    if (!name || !out)
        return 0x80070057;
    buffer = 0;
    if (type == 1)
        wave = (Source_411f60 *)new WaveFile_413120;
    else if (type == 3)
        wave = (Source_411f60 *)new Stream_4138b0;
    else
        return 0x80070057;
    if (!wave)
        return 0x8007000e;
    wave->Open(name, 0, 1);
    DWORD size = notifyCount * notifySize;
    BufferDesc_411f60 dsbd;
    memset(&dsbd, 0, sizeof(dsbd));
    dsbd.dwSize = sizeof(dsbd);
    dsbd.dwFlags = flags | 0x10000;
    dsbd.dwBufferBytes = size;
    dsbd.guid3DAlgorithm = guid;
    dsbd.lpwfxFormat = wave->m_pwfx;
    if ((hr = mgr->ds->CreateSoundBuffer(&dsbd, &buffer, 0)) < 0)
        return hr;
    *out = new C_625d3c(buffer, size, (Deletable_412450 *)wave, flags, notifySize);
    return 0;
}

struct C_625d40
{
    C_625d40(IDirectSoundBuffer **buffers, unsigned long bufferSize, unsigned long count, Deletable_412450 *waveFile, unsigned long flags);
    char pad[0x20];
};

// NONMATCHING: EXE resets the EH state before the final delete[] of the buffer array
HRESULT __stdcall FUN_411cd0(int type, Manager_411f60 *mgr, C_625d40 **out, unsigned char *data, DWORD size, WaveFormat_42f4c0 *wfx,
                   DWORD flags, Guid_42f4c0 guid, DWORD count)
{
    HRESULT hr;
    IDirectSoundBuffer **buffers;
    Source_411f60 *wave;
    if (!mgr->ds)
        return 0x800401f0;
    if (!data || !out || count < 1)
        return 0x80070057;
    buffers = new IDirectSoundBuffer *[count];
    if (!buffers)
    {
        hr = 0x8007000e;
        goto fail;
    }
    if (type == 1)
        wave = (Source_411f60 *)new WaveFile_413120;
    else if (type == 3)
        wave = (Source_411f60 *)new Stream_4138b0;
    else
    {
        hr = 0x80070057;
        goto fail;
    }
    if (!wave)
    {
        hr = 0x8007000e;
        goto fail;
    }
    wave->OpenFromMemory(data, size, wfx, 1);
    BufferDesc_411f60 dsbd;
    memset(&dsbd, 0, sizeof(dsbd));
    dsbd.dwSize = sizeof(dsbd);
    dsbd.dwFlags = flags;
    dsbd.dwBufferBytes = size;
    dsbd.guid3DAlgorithm = guid;
    dsbd.lpwfxFormat = wfx;
    if ((hr = mgr->ds->CreateSoundBuffer(&dsbd, &buffers[0], 0)) < 0)
        goto fail;
    DWORD i;
    if ((flags & 0x200) == 0)
    {
        for (i = 1; i < count; i++)
        {
            if ((hr = mgr->ds->DuplicateSoundBuffer(buffers[0], &buffers[i])) < 0)
                goto fail;
        }
    }
    else
    {
        for (i = 1; i < count; i++)
        {
            if ((hr = mgr->ds->CreateSoundBuffer(&dsbd, &buffers[i], 0)) < 0)
                goto fail;
        }
    }
    *out = new C_625d40(buffers, size, count, (Deletable_412450 *)wave, flags);
    delete[] buffers;
    return 0;
fail:
    delete[] buffers;
    return hr;
}
