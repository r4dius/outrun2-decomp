// Sound buffer status, stop, volume, frequency and pan helpers.
#include "matching.h"

struct Buffer_412ad0
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
    virtual long __stdcall GetCaps(void *);
    virtual long __stdcall GetCurrentPosition(unsigned long *, unsigned long *);
    virtual long __stdcall GetFormat(void *, unsigned long, unsigned long *);
    virtual long __stdcall GetVolume(long *);
    virtual long __stdcall GetPan(long *);
    virtual long __stdcall GetFrequency(unsigned long *);
    virtual long __stdcall GetStatus(unsigned long *);
    virtual long __stdcall Initialize(void *, const void *);
    virtual long __stdcall Lock(unsigned long, unsigned long, void **, unsigned long *, void **, unsigned long *, unsigned long);
    virtual long __stdcall Play(unsigned long, unsigned long, unsigned long);
    virtual long __stdcall SetCurrentPosition(unsigned long);
    virtual long __stdcall SetFormat(const void *);
    virtual long __stdcall SetVolume(long);
    virtual long __stdcall SetPan(long);
    virtual long __stdcall SetFrequency(unsigned long);
    virtual long __stdcall Stop();
};

struct Voice_412ad0
{
    Buffer_412ad0 *buffer;
    char pad4[0x44];
};

struct Sound_412ad0
{
    int vptr;
    Voice_412ad0 *voices;
    unsigned long bufferSize;
    void *waveFile;
    unsigned long count;
    unsigned long flags;

    long FUN_412b60(int index, long volume);
    long FUN_412be0(int index, unsigned long frequency);
    long FUN_412c60(int index, long pan);
};

int FUN_412ad0(Sound_412ad0 *s, int index)
{
    int playing = 0;
    unsigned long status;
    if (!s->voices)
        return 0;
    status = 0;
    if (index >= 0)
    {
        if (s->voices[index].buffer)
        {
            status = 0;
            s->voices[index].buffer->GetStatus(&status);
            playing = status & 1;
        }
        return playing;
    }
    for (unsigned long i = 0; i < s->count; i++)
    {
        if (s->voices[i].buffer)
        {
            status = 0;
            s->voices[i].buffer->GetStatus(&status);
            playing |= status & 1;
        }
    }
    return playing;
}

long FUN_412930(Sound_412ad0 *s, int index)
{
    unsigned long status;
    long hr;
    if (!s->voices)
        return 0x800401f0;
    hr = 0;
    if (index >= 0)
    {
        s->voices[index].buffer->GetStatus(&status);
        if (status & 1)
            hr = s->voices[index].buffer->Stop();
        return hr;
    }
    for (unsigned long i = 0; i < s->count; i++)
    {
        s->voices[i].buffer->GetStatus(&status);
        if (status & 1)
            hr |= s->voices[i].buffer->Stop();
    }
    return hr;
}

long Sound_412ad0::FUN_412b60(int index, long value)
{
    long hr = 0;
    if (!(flags & 0x80))
        return 0x80004005;
    if (index >= 0)
        hr = voices[index].buffer->SetVolume(value);
    else
    {
        for (unsigned long i = 0; i < count; i++)
        {
            if (FUN_412ad0(this, i))
                hr |= voices[i].buffer->SetVolume(value);
        }
    }
    return hr;
}

long Sound_412ad0::FUN_412be0(int index, unsigned long value)
{
    long hr = 0;
    if (!(flags & 0x20))
        return 0x80004005;
    if (index >= 0)
        hr = voices[index].buffer->SetFrequency(value);
    else
    {
        for (unsigned long i = 0; i < count; i++)
        {
            if (FUN_412ad0(this, i))
                hr |= voices[i].buffer->SetFrequency(value);
        }
    }
    return hr;
}

long Sound_412ad0::FUN_412c60(int index, long value)
{
    long hr = 0;
    if (!(flags & 0x40))
        return 0x80004005;
    if (index >= 0)
        hr = voices[index].buffer->SetPan(value);
    else
    {
        for (unsigned long i = 0; i < count; i++)
        {
            if (FUN_412ad0(this, i))
                hr |= voices[i].buffer->SetPan(value);
        }
    }
    return hr;
}
